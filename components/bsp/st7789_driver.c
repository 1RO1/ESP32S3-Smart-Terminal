#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_commands.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_err.h"
#include "esp_log.h"
#include "nvs.h"
#include "st7789_driver.h"

#define LCD_SPI_HOST    SPI2_HOST

static const char* TAG = "st7789";

static esp_lcd_panel_io_handle_t lcd_io_handle = NULL;

static SemaphoreHandle_t    s_flush_done_sem = NULL;

static gpio_num_t   s_bl_gpio = 45;
static bool s_bl_pwm_inited = false;
static uint8_t s_bl_percent = 30;
static bool s_bl_loaded_from_nvs = false;

#define BL_PWM_MODE         LEDC_LOW_SPEED_MODE
#define BL_PWM_TIMER        LEDC_TIMER_0
#define BL_PWM_CHANNEL      LEDC_CHANNEL_0
#define BL_PWM_DUTY_RES     LEDC_TIMER_13_BIT
#define BL_PWM_FREQ_HZ      1000
#define BL_PWM_MAX_DUTY     ((1 << 13) - 1)
#define BL_NVS_NS           "display"
#define BL_NVS_KEY          "bl_pct"

static uint8_t clamp_brightness(uint8_t percent)
{
    if (percent < 10) return 10;
    if (percent > 100) return 100;
    return percent;
}

static void backlight_apply_output(uint8_t percent)
{
    if (percent > 100) percent = 100;

    if (!s_bl_pwm_inited) {
        if (percent == 0) gpio_set_level(s_bl_gpio, 0);
        else gpio_set_level(s_bl_gpio, 1);
        return;
    }

    uint32_t duty = (uint32_t)((BL_PWM_MAX_DUTY * (uint32_t)percent) / 100U);
    ledc_set_duty(BL_PWM_MODE, BL_PWM_CHANNEL, duty);
    ledc_update_duty(BL_PWM_MODE, BL_PWM_CHANNEL);
}

static void backlight_load_from_nvs_once(void)
{
    if (s_bl_loaded_from_nvs) return;
    s_bl_loaded_from_nvs = true;

    nvs_handle_t nvs = 0;
    esp_err_t err = nvs_open(BL_NVS_NS, NVS_READONLY, &nvs);
    if (err != ESP_OK) {
        return;
    }

    uint8_t stored = 0;
    err = nvs_get_u8(nvs, BL_NVS_KEY, &stored);
    nvs_close(nvs);
    if (err == ESP_OK) {
        s_bl_percent = clamp_brightness(stored);
    }
}

static void backlight_save_to_nvs(uint8_t percent)
{
    nvs_handle_t nvs = 0;
    esp_err_t err = nvs_open(BL_NVS_NS, NVS_READWRITE, &nvs);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "brightness nvs open failed: %s", esp_err_to_name(err));
        return;
    }

    err = nvs_set_u8(nvs, BL_NVS_KEY, percent);
    if (err == ESP_OK) {
        err = nvs_commit(nvs);
    }
    nvs_close(nvs);

    if (err != ESP_OK) {
        ESP_LOGW(TAG, "brightness nvs save failed: %s", esp_err_to_name(err));
    }
}

static bool notify_flush_ready(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_io_event_data_t *edata, void *user_ctx)
{
    (void)panel_io;
    (void)edata;
    (void)user_ctx;

    BaseType_t woken = pdFALSE;
    if (s_flush_done_sem != NULL) {
        xSemaphoreGiveFromISR(s_flush_done_sem, &woken);
    }
    return (woken == pdTRUE);
}

esp_err_t st7789_driver_hw_init(st7789_cfg_t* cfg)
{

    spi_bus_config_t buscfg = {
        .sclk_io_num = cfg->clk,
        .mosi_io_num = cfg->mosi,
        .miso_io_num = -1,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .flags = SPICOMMON_BUSFLAG_MASTER ,
        .max_transfer_sz = cfg->width * cfg->height * sizeof(uint16_t),
     };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_SPI_HOST, &buscfg, SPI_DMA_CH_AUTO));

    if (s_flush_done_sem == NULL) {
        s_flush_done_sem = xSemaphoreCreateBinary();
        if (s_flush_done_sem == NULL) {
            ESP_LOGE(TAG, "flush semaphore create failed");
            return ESP_ERR_NO_MEM;
        }
    }

    s_bl_gpio = cfg->bl;
    backlight_load_from_nvs_once();

    gpio_config_t bl_gpio_cfg =
    {
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .intr_type = GPIO_INTR_DISABLE,
        .pin_bit_mask = (1ULL<<cfg->bl)
    };
    gpio_config(&bl_gpio_cfg);

    ledc_timer_config_t ledc_timer = {
        .speed_mode = BL_PWM_MODE,
        .duty_resolution = BL_PWM_DUTY_RES,
        .timer_num = BL_PWM_TIMER,
        .freq_hz = BL_PWM_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ledc_channel_config_t ledc_channel = {
        .gpio_num = cfg->bl,
        .speed_mode = BL_PWM_MODE,
        .channel = BL_PWM_CHANNEL,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = BL_PWM_TIMER,
        .duty = 0,
        .hpoint = 0,
    };
    if (ledc_timer_config(&ledc_timer) == ESP_OK &&
        ledc_channel_config(&ledc_channel) == ESP_OK) {
        s_bl_pwm_inited = true;
        ESP_LOGI(TAG, "Backlight PWM init ok, gpio=%d, freq=%dHz", (int)cfg->bl, BL_PWM_FREQ_HZ);
        backlight_apply_output(s_bl_percent);
    } else {
        s_bl_pwm_inited = false;
        ESP_LOGW(TAG, "Backlight PWM init failed, fallback digital on");
        backlight_apply_output(s_bl_percent);
    }

    if(cfg->rst > 0)
    {
        gpio_config_t rst_gpio_cfg =
        {
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .mode = GPIO_MODE_OUTPUT,
            .intr_type = GPIO_INTR_DISABLE,
            .pin_bit_mask = BIT(cfg->rst)
        };
        gpio_config(&rst_gpio_cfg);
    }

    esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = cfg->dc,
        .cs_gpio_num = cfg->cs,
        .pclk_hz = cfg->spi_fre,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .spi_mode = 0,
        .trans_queue_depth = 20,
        .on_color_trans_done = notify_flush_ready,
        .user_ctx = cfg->cb_param,
        .flags = {
            .sio_mode = 0,
        },
    };

    ESP_LOGI(TAG,"create esp_lcd_new_panel");
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_SPI_HOST, &io_config, &lcd_io_handle));

    if(cfg->rst > 0)
    {
        gpio_set_level(cfg->rst,0);
        vTaskDelay(pdMS_TO_TICKS(20));
        gpio_set_level(cfg->rst,1);
        vTaskDelay(pdMS_TO_TICKS(20));
    }
    esp_lcd_panel_io_tx_param(lcd_io_handle,LCD_CMD_SWRESET,NULL,0);
    vTaskDelay(pdMS_TO_TICKS(150));
    esp_lcd_panel_io_tx_param(lcd_io_handle,LCD_CMD_SLPOUT,NULL,0);
    vTaskDelay(pdMS_TO_TICKS(200));

    esp_lcd_panel_io_tx_param(lcd_io_handle, LCD_CMD_COLMOD,
                              (uint8_t[]){0x55}, 1);

    esp_lcd_panel_io_tx_param(lcd_io_handle, 0xB0,
                              (uint8_t[]){0x00, 0xF0}, 2);

    esp_lcd_panel_io_tx_param(lcd_io_handle,LCD_CMD_INVON,NULL,0);
    esp_lcd_panel_io_tx_param(lcd_io_handle,LCD_CMD_NORON,NULL,0);
    uint8_t spin_type = 0;
    switch(cfg->spin)
    {
        case 0:
            spin_type = 0x00;
            break;
        case 1:
            spin_type = 0x60;
            break;
        case 2:
            spin_type = 0xC0;
            break;
        case 3:
            spin_type = 0xA0;
            break;
        default:break;
    }
    esp_lcd_panel_io_tx_param(lcd_io_handle,LCD_CMD_MADCTL,(uint8_t[]) {spin_type,}, 1);
    vTaskDelay(pdMS_TO_TICKS(150));
    esp_lcd_panel_io_tx_param(lcd_io_handle,LCD_CMD_DISPON,NULL,0);
    vTaskDelay(pdMS_TO_TICKS(300));
    return ESP_OK;
}

esp_err_t st7789_driver_init(void)
{
    st7789_cfg_t cfg = {
        .bl      = GPIO_NUM_45,
        .clk     = GPIO_NUM_12,
        .cs      = GPIO_NUM_13,
        .dc      = GPIO_NUM_10,
        .mosi    = GPIO_NUM_11,
        .rst     = GPIO_NUM_14,
        .spi_fre = 80 * 1000 * 1000,
        .width   = LCD_WIDTH,
        .height  = LCD_HEIGHT,
        .spin    = 2,
        .done_cb = NULL,
        .cb_param = NULL,
    };
    return st7789_driver_hw_init(&cfg);
}

void st7789_flush(int x1,int x2,int y1,int y2,void *data)
{

    if (lcd_io_handle == NULL) {
        return;
    }
    if (x2 <= x1 || y2 <= y1) {
        return;
    }

    int y_offset = 36;
    y1 += y_offset;
    y2 += y_offset;

    esp_lcd_panel_io_tx_param(lcd_io_handle, LCD_CMD_CASET, (uint8_t[]) {
        (x1 >> 8) & 0xFF,
        x1 & 0xFF,
        ((x2 - 1) >> 8) & 0xFF,
        (x2 - 1) & 0xFF,
    }, 4);
    esp_lcd_panel_io_tx_param(lcd_io_handle, LCD_CMD_RASET, (uint8_t[]) {
        (y1 >> 8) & 0xFF,
        y1 & 0xFF,
        ((y2 - 1) >> 8) & 0xFF,
        (y2 - 1) & 0xFF,
    }, 4);

    if (s_flush_done_sem != NULL) {
        while (xSemaphoreTake(s_flush_done_sem, 0) == pdTRUE) {
        }
    }

    size_t len = (x2 - x1) * (y2 - y1) * 2;

    esp_err_t tx_err = esp_lcd_panel_io_tx_color(lcd_io_handle, LCD_CMD_RAMWR, data, len);
    if (tx_err != ESP_OK) {
        ESP_LOGE(TAG, "tx_color failed: %s (len=%u, area %d,%d ~ %d,%d)",
                 esp_err_to_name(tx_err), (unsigned)len, x1, y1, x2, y2);
        return;
    }

    if (s_flush_done_sem != NULL) {
        if (xSemaphoreTake(s_flush_done_sem, pdMS_TO_TICKS(100)) != pdTRUE) {
            ESP_LOGW(TAG, "flush timeout");
        }
    }
}

void st7789_lcd_backlight(bool enable)
{
    if(enable)
    {
        backlight_apply_output(s_bl_percent);
    }
    else
    {
        backlight_apply_output(0);
    }
}

void st7789_lcd_set_brightness(uint8_t percent)
{
    percent = clamp_brightness(percent);
    if (percent != s_bl_percent) {
        s_bl_percent = percent;
        backlight_save_to_nvs(s_bl_percent);
    }
    backlight_apply_output(s_bl_percent);
}

void st7789_lcd_set_brightness_temp(uint8_t percent)
{
    percent = clamp_brightness(percent);
    backlight_apply_output(percent);
}

uint8_t st7789_lcd_get_brightness(void)
{
    return s_bl_percent;
}

void st7789_driver_deinit(bool sleep_mode)
{

    if (s_bl_gpio != -1) {
        backlight_apply_output(0);
    }

    if (lcd_io_handle != NULL) {

        esp_lcd_panel_io_tx_param(lcd_io_handle, 0x28, NULL, 0);
        vTaskDelay(pdMS_TO_TICKS(20));
        esp_lcd_panel_io_tx_param(lcd_io_handle, 0x10, NULL, 0);
        vTaskDelay(pdMS_TO_TICKS(120));

        if (sleep_mode) {

            esp_lcd_panel_io_del(lcd_io_handle);
            lcd_io_handle = NULL;

            spi_bus_free(LCD_SPI_HOST);

            ESP_LOGI(TAG, "ST7789 deinit done (All resources & SPI bus freed for sleep)");
        } else {
            ESP_LOGI(TAG, "ST7789 display off, waiting for esp_restart");
        }
    }
}
