#include "lv_port_min.h"

#include "lvgl.h"
#include "st7789_driver.h"
#include "cst816t_driver.h"
#include "i2c_bus_lock.h"

#include "esp_log.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "lv_port";

#define DRAW_LINES  40

static lv_disp_draw_buf_t s_draw_buf;
static lv_disp_drv_t      s_disp_drv;
static lv_color_t        *s_buf1 = NULL;
static lv_color_t        *s_buf2 = NULL;

static esp_timer_handle_t s_tick_timer = NULL;

static lv_indev_drv_t     s_indev_drv;
static bool               s_touch_ok = false;

volatile uint32_t g_lv_flush_count = 0;
volatile uint32_t g_lv_flush_us   = 0;
static uint32_t   s_flush_us_sum  = 0;
static uint32_t   s_flush_us_n    = 0;
static uint32_t s_fps_frames = 0;
static uint32_t s_fps_last_ms = 0;

void lv_port_set_full_refresh(bool on)
{
    uint8_t v = on ? 1 : 0;
    if (s_disp_drv.full_refresh == v) return;
    s_disp_drv.full_refresh = v;
    ESP_LOGW(TAG, "full_refresh -> %d", (int)v);
}

static void disp_flush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *px)
{
    int64_t t0 = esp_timer_get_time();
    st7789_flush(area->x1, area->x2 + 1, area->y1, area->y2 + 1, px);
    s_flush_us_sum += (uint32_t)(esp_timer_get_time() - t0);
    s_flush_us_n++;

    lv_disp_flush_ready(drv);

    g_lv_flush_count++;
    if (s_flush_us_n >= 20) {
        g_lv_flush_us = s_flush_us_sum / s_flush_us_n;
        s_flush_us_sum = 0;
        s_flush_us_n = 0;
    }
}

static void indev_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    (void)drv;

    if (!s_touch_ok) {
        data->state = LV_INDEV_STATE_REL;
        return;
    }

    int16_t x = 0, y = 0;
    int state = 0;

    cst816t_read(&x, &y, &state);

    x = LCD_WIDTH - 1 - x;

    y -= 20;

    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= LCD_WIDTH)  x = LCD_WIDTH - 1;
    if (y >= LCD_HEIGHT) y = LCD_HEIGHT - 1;

    data->point.x = x;
    data->point.y = y;
    data->state = (state != 0) ? LV_INDEV_STATE_PR : LV_INDEV_STATE_REL;
}

static void tick_cb(void *arg)
{
    (void)arg;
    lv_tick_inc(1);
}

static lv_color_t *s_buf_prealloc = NULL;
static uint32_t    s_px_prealloc  = 0;

void lv_port_prealloc_draw_buf(void)
{
    if (s_buf_prealloc != NULL) return;

    size_t need = (size_t)LCD_WIDTH * LCD_HEIGHT * sizeof(lv_color_t);

    s_buf_prealloc = heap_caps_malloc(need, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    if (s_buf_prealloc != NULL) {
        s_px_prealloc = (uint32_t)LCD_WIDTH * LCD_HEIGHT;
    }
}

void lv_port_min_init(void)
{

    lv_init();

    ESP_ERROR_CHECK(st7789_driver_init());

    uint32_t total_px = (uint32_t)LCD_WIDTH * LCD_HEIGHT;
    size_t need_full = (size_t)total_px * sizeof(lv_color_t);
    size_t biggest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);

    uint32_t px_count = total_px;
    bool full_mode = true;

    if (s_buf_prealloc != NULL && s_px_prealloc == total_px) {
        s_buf1 = s_buf_prealloc;
        s_buf_prealloc = NULL;
        ESP_LOGI(TAG, "using preallocated full-screen buffer");
    }

    if (s_buf1 == NULL) {
      s_buf1 = heap_caps_malloc(need_full, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    }
    if (s_buf1 == NULL) {

        uint32_t lines = (uint32_t)((biggest / 2) / (LCD_WIDTH * sizeof(lv_color_t)));
        if (lines > (uint32_t)LCD_HEIGHT / 2) lines = (uint32_t)LCD_HEIGHT / 2;
        if (lines < 10) lines = 10;

        px_count = (uint32_t)LCD_WIDTH * lines;
        size_t need_half = px_count * sizeof(lv_color_t);
        ESP_LOGW(TAG, "full-screen buffer unavailable, use %u-line x2 (%u KB each)",
                 (unsigned)lines, (unsigned)(need_half / 1024));

        s_buf1 = heap_caps_malloc(need_half, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
        s_buf2 = heap_caps_malloc(need_half, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
        if (s_buf1 == NULL || s_buf2 == NULL) {

            if (s_buf2 != NULL) { heap_caps_free(s_buf2); s_buf2 = NULL; }
            if (s_buf1 == NULL) {
                s_buf1 = heap_caps_malloc(need_half, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
            }
            if (s_buf1 == NULL) {
                ESP_LOGE(TAG, "no draw buffer at all (%u KB)", (unsigned)(need_half / 1024));
                return;
            }
            ESP_LOGW(TAG, "single half buffer only");
        }
        full_mode = false;
    }

    lv_disp_draw_buf_init(&s_draw_buf, s_buf1, s_buf2, px_count);

    lv_disp_drv_init(&s_disp_drv);
    s_disp_drv.hor_res      = LCD_WIDTH;
    s_disp_drv.ver_res      = LCD_HEIGHT;
    s_disp_drv.draw_buf     = &s_draw_buf;
    s_disp_drv.flush_cb     = disp_flush;
    s_disp_drv.full_refresh = full_mode ? 1 : 0;
    lv_disp_drv_register(&s_disp_drv);

    ESP_LOGI(TAG, "draw buffer: %u px (%u KB), %s",
             (unsigned)px_count, (unsigned)(px_count * 2 / 1024),
             full_mode ? "FULL refresh" : "partial refresh");

    bsp_i2c_bus_lock_init();

    cst816t_cfg_t touch_cfg = {
        .scl     = GPIO_NUM_18,
        .sda     = GPIO_NUM_17,
        .fre     = 400 * 1000,
        .x_limit = LCD_WIDTH,
        .y_limit = LCD_HEIGHT,
    };
    if (cst816t_init(&touch_cfg) == ESP_OK) {
        s_touch_ok = true;
        ESP_LOGI(TAG, "touch ready (cst816t)");
    } else {
        ESP_LOGW(TAG, "touch init failed, display only");
    }

    lv_indev_drv_init(&s_indev_drv);
    s_indev_drv.type    = LV_INDEV_TYPE_POINTER;
    s_indev_drv.read_cb = indev_read_cb;
    lv_indev_drv_register(&s_indev_drv);

    const esp_timer_create_args_t args = {
        .callback = tick_cb,
        .name     = "lv_tick",
    };
    esp_timer_create(&args, &s_tick_timer);
    esp_timer_start_periodic(s_tick_timer, 1000);

    ESP_LOGI(TAG, "display ready: %dx%d, draw buffer %u px x2", LCD_WIDTH, LCD_HEIGHT, (unsigned)px_count);
}
