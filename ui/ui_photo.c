#include "ui_internal.h"

#include "SD_card.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "extra/libs/png/lodepng.h"
#include "img_converters.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>

static const char *TAG = "ui_photo";

#define IMG_MAX      32
#define BUF_W        240
#define BUF_H        284
#define MAX_SRC_W    640
#define MAX_SRC_H    640
#define CLICK_TOL   20

#define ST_IDLE      0
#define ST_DECODING  1
#define ST_READY     2
#define ST_FAIL      3

static char s_paths[IMG_MAX][512];
static char s_selected[512];
static int  s_count = 0;

static bool s_list_filled = false;
static bool s_disp_bound  = false;

static lv_obj_t *s_photo_scr  = NULL;
static lv_obj_t *s_photo_list = NULL;
static lv_obj_t *s_img = NULL;

static lv_obj_t *s_my_scr = NULL;

static lv_point_t s_press_pt;

static volatile int s_state = ST_IDLE;
static uint8_t     *s_buf = NULL;
static lv_img_dsc_t s_dsc;
static char         s_decode_path[512];
static SemaphoreHandle_t s_req = NULL;
static TaskHandle_t s_task = NULL;

static bool is_jpg_file(const char *path)
{
    const char *dot = strrchr(path, '.');
    if (dot == NULL) return false;
    return (strcasecmp(dot, ".jpg") == 0 || strcasecmp(dot, ".jpeg") == 0);
}

static bool jpg_dims(const uint8_t *d, size_t len, uint16_t *w, uint16_t *h)
{
    if (len < 4 || d[0] != 0xFF || d[1] != 0xD8) return false;
    size_t i = 2;
    while (i + 9 < len) {
        if (d[i] != 0xFF) { i++; continue; }
        uint8_t m = d[i + 1];
        if (m == 0xD8 || m == 0xD9 || (m >= 0xD0 && m <= 0xD7)) { i += 2; continue; }
        uint16_t seg = (uint16_t)((d[i + 2] << 8) | d[i + 3]);
        if (seg < 2) return false;
        if (m == 0xC0 || m == 0xC1 || m == 0xC2) {
            *h = (uint16_t)((d[i + 5] << 8) | d[i + 6]);
            *w = (uint16_t)((d[i + 7] << 8) | d[i + 8]);
            return (*w > 0 && *h > 0);
        }
        i += 2 + seg;
    }
    return false;
}

static bool decode_png_to_rgb565(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        ESP_LOGE(TAG, "open failed: %s", path);
        return false;
    }

    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (len <= 0) {
        fclose(f);
        return false;
    }

    uint8_t *in = (uint8_t *)heap_caps_malloc((size_t)len, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (in == NULL) {
        ESP_LOGE(TAG, "no mem for file (%ld bytes)", len);
        fclose(f);
        return false;
    }
    size_t rd = fread(in, 1, (size_t)len, f);
    fclose(f);
    if (rd != (size_t)len) {
        free(in);
        ESP_LOGE(TAG, "short read");
        return false;
    }

    if (is_jpg_file(path)) {
        uint16_t jw = 0, jh = 0;
        if (!jpg_dims(in, (size_t)len, &jw, &jh)) {
            free(in);
            ESP_LOGE(TAG, "bad jpg header");
            return false;
        }

        jpg_scale_t scale = JPG_SCALE_NONE;
        if (jw > BUF_W || jh > BUF_H) scale = JPG_SCALE_2X;

        uint8_t *out = s_buf;
        uint16_t ow = 0, oh = 0;
        bool ok = jpg2rgb565(in, (size_t)len, &out, &ow, &oh, scale);
        free(in);
        if (!ok || ow == 0 || oh == 0) {
            ESP_LOGE(TAG, "jpg decode failed");
            return false;
        }
        if (ow > BUF_W || oh > BUF_H) {
            ESP_LOGW(TAG, "jpg still too big after scale: %ux%u", ow, oh);
            return false;
        }
        s_dsc.header.always_zero = 0;
        s_dsc.header.cf = LV_IMG_CF_TRUE_COLOR;
        s_dsc.header.w = ow;
        s_dsc.header.h = oh;
        s_dsc.data_size = (uint32_t)ow * oh * 2;
        s_dsc.data = s_buf;
        ESP_LOGI(TAG, "decoded jpg %s -> %ux%u (src %ux%u, scale %d)",
                 path, ow, oh, jw, jh, (int)scale);
        return true;
    }

    unsigned w = 0, h = 0;
    uint8_t *rgba = NULL;
    unsigned err = lodepng_decode32(&rgba, &w, &h, in, (size_t)len);
    free(in);

    if (err != 0) {
        ESP_LOGE(TAG, "png decode failed: %s (%u)", lodepng_error_text(err), err);
        if (rgba != NULL) free(rgba);
        return false;
    }
    if (w == 0 || h == 0) {
        ESP_LOGW(TAG, "bad size %ux%u", w, h);
        free(rgba);
        return false;
    }
    if (w > MAX_SRC_W || h > MAX_SRC_H) {
        ESP_LOGW(TAG, "image %ux%u too big (max %dx%d)", w, h, MAX_SRC_W, MAX_SRC_H);
        free(rgba);
        return false;
    }

    unsigned tw = w, th = h;
    if (w > BUF_W || h > BUF_H) {

        uint32_t sx = (uint32_t)BUF_W * 1000u / w;
        uint32_t sy = (uint32_t)BUF_H * 1000u / h;
        uint32_t sc = (sx < sy) ? sx : sy;
        tw = (unsigned)((uint64_t)w * sc / 1000u);
        th = (unsigned)((uint64_t)h * sc / 1000u);
        if (tw == 0) tw = 1;
        if (th == 0) th = 1;
        ESP_LOGI(TAG, "scale %ux%u -> %ux%u", w, h, tw, th);
    }
    if (tw > BUF_W) tw = BUF_W;
    if (th > BUF_H) th = BUF_H;

    uint8_t *out = s_buf;
    for (unsigned ty = 0; ty < th; ty++) {
        unsigned sy = (th == h) ? ty : (unsigned)((uint64_t)ty * h / th);
        const uint8_t *row = rgba + (size_t)sy * w * 4;
        uint8_t *dst = out + (size_t)ty * tw * 2;
        for (unsigned tx = 0; tx < tw; tx++) {
            unsigned sx = (tw == w) ? tx : (unsigned)((uint64_t)tx * w / tw);
            const uint8_t *px = row + (size_t)sx * 4;
            unsigned r = px[0], g = px[1], b = px[2], a = px[3];
            if (a < 255) {
                r = (r * a + 255u * (255u - a)) / 255u;
                g = (g * a + 255u * (255u - a)) / 255u;
                b = (b * a + 255u * (255u - a)) / 255u;
            }
            uint16_t c = (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
            dst[0] = (uint8_t)(c >> 8);
            dst[1] = (uint8_t)(c & 0xFF);
            dst += 2;
        }
    }
    free(rgba);

    s_dsc.header.always_zero = 0;
    s_dsc.header.cf = LV_IMG_CF_TRUE_COLOR;
    s_dsc.header.w = (uint16_t)tw;
    s_dsc.header.h = (uint16_t)th;
    s_dsc.data_size = (uint32_t)tw * th * 2;
    s_dsc.data = s_buf;

    ESP_LOGI(TAG, "decoded %s -> %ux%u (src %ux%u)", path, tw, th, w, h);
    return true;
}

static void photo_task(void *arg)
{
    (void)arg;
    for (;;) {
        if (xSemaphoreTake(s_req, portMAX_DELAY) != pdTRUE) continue;

        s_state = ST_DECODING;
        bool ok = decode_png_to_rgb565(s_decode_path);
        s_state = ok ? ST_READY : ST_FAIL;

        UBaseType_t hw = uxTaskGetStackHighWaterMark(NULL);
        ESP_LOGI(TAG, "decode %s, stack left %u bytes",
                 ok ? "ok" : "failed", (unsigned)hw);
    }
}

static void show_ready_frame(void)
{

    if (s_my_scr == NULL || lv_scr_act() != s_my_scr) return;
    if (s_img == NULL || !lv_obj_is_valid(s_img)) return;
    if (!lv_obj_check_type(s_img, &lv_img_class)) return;
    if (lv_obj_get_parent(s_img) != s_my_scr) return;

    static lv_coord_t last_w = -1, last_h = -1;
    lv_img_set_src(s_img, &s_dsc);
    if (s_dsc.header.w != last_w || s_dsc.header.h != last_h) {
        lv_obj_center(s_img);
        last_w = s_dsc.header.w;
        last_h = s_dsc.header.h;
    }
}

static void start_decode(const char *path)
{
    if (s_buf == NULL) {
        s_buf = (uint8_t *)heap_caps_malloc(BUF_W * BUF_H * 2,
                                            MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (s_buf == NULL) {
            ESP_LOGE(TAG, "no mem for frame buffer");
            s_state = ST_FAIL;
            return;
        }
    }
    if (s_req == NULL) {
        s_req = xSemaphoreCreateBinary();
    }
    if (s_req == NULL) {
        s_state = ST_FAIL;
        return;
    }
    if (s_task == NULL) {
        if (xTaskCreatePinnedToCore(photo_task, "photo", 6144, NULL, 3, &s_task, 0) != pdPASS) {
            s_task = NULL;
            s_state = ST_FAIL;
            return;
        }
    }

    strncpy(s_decode_path, path, sizeof(s_decode_path) - 1);
    s_decode_path[sizeof(s_decode_path) - 1] = '\0';
    s_state = ST_DECODING;
    xSemaphoreGive(s_req);
    ESP_LOGI(TAG, "decode requested: %s", s_decode_path);
}

static void item_pressed(lv_event_t *e)
{
    lv_indev_t *i = lv_indev_get_act();
    if (i != NULL) lv_indev_get_point(i, &s_press_pt);
}

static void item_clicked(lv_event_t *e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);

    lv_indev_t *i = lv_indev_get_act();
    if (i != NULL) {
        lv_point_t p;
        lv_indev_get_point(i, &p);
        if (LV_ABS(p.x - s_press_pt.x) > CLICK_TOL ||
            LV_ABS(p.y - s_press_pt.y) > CLICK_TOL) {
            ESP_LOGI(TAG, "swipe detected, ignore click");
            return;
        }
    }
    if (lv_scr_act() != guider_ui.photo_list) return;
    if (idx < 0 || idx >= s_count) return;

    strncpy(s_selected, s_paths[idx], sizeof(s_selected) - 1);
    s_selected[sizeof(s_selected) - 1] = '\0';

    ui_load_scr_animation(&guider_ui,
                          &guider_ui.photo_display, guider_ui.photo_display_del,
                          &guider_ui.photo_list_del, setup_scr_photo_display,
                          LV_SCR_LOAD_ANIM_MOVE_LEFT, 200, 0, false, true);

    s_my_scr = guider_ui.photo_display;
    s_disp_bound = false;
    ESP_LOGI(TAG, "photo_display captured: %p", (void *)s_my_scr);
}

static void list_fill(void)
{
    lv_obj_t *lst = ui_page_find_list(lv_scr_act());
    if (lst == NULL) {
        ESP_LOGW(TAG, "no lv_list on this screen");
        return;
    }

    lv_obj_clean(lst);
    s_count = 0;

    const sd_file_list_t *list = NULL;
    int st = ui_storage_fetch(ST_JOB_IMAGE, &list);
    if (st == 0) return;
    int n = (st == 2) ? -1 : ((list != NULL) ? list->count : -1);

    if (n <= 0) {
        lv_obj_t *txt = lv_list_add_text(lst, "No images");
        if (txt) lv_obj_set_style_text_font(txt, &songti_font_16, 0);
        return;
    }

    for (int i = 0; i < n && i < IMG_MAX; i++) {
        strncpy(s_paths[i], list->files[i].full_path, sizeof(s_paths[i]) - 1);
        s_paths[i][sizeof(s_paths[i]) - 1] = '\0';

        lv_obj_t *btn = lv_list_add_btn(lst, NULL, list->files[i].name);
        if (btn == NULL) continue;
        lv_obj_set_style_text_font(btn, &songti_font_16, 0);
        lv_obj_add_event_cb(btn, item_pressed, LV_EVENT_PRESSED, NULL);
        lv_obj_add_event_cb(btn, item_clicked, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        s_count++;
    }
    ESP_LOGI(TAG, "list filled: %d", s_count);
}

void ui_photo_capture_page(void)
{
    s_photo_scr  = guider_ui.photo_list;
    s_photo_list = guider_ui.photo_list_list_1;
    s_list_filled = false;
    ESP_LOGI(TAG, "capture photo page: scr=%p list=%p",
             (void *)s_photo_scr, (void *)s_photo_list);
}

bool ui_photo_is_busy(void)
{
    return (s_state == ST_DECODING);
}

void ui_photo_poll(void)
{
    lv_obj_t *act = lv_scr_act();

    if (ui_page_identify(act) == PAGE_PHOTO_LIST) {
        lv_obj_t *lst = ui_page_find_list(act);

        if (lst != NULL && (!s_list_filled || lv_obj_get_child_cnt(lst) == 0)) {
            ESP_LOGI(TAG, "enter photo_list, filling ...");
            list_fill();
            s_list_filled = true;
        }
    } else {
        s_list_filled = false;
    }

    if (s_my_scr != NULL && act == s_my_scr) {
        if (!s_disp_bound) {

            if (s_img == NULL || !lv_obj_is_valid(s_img) ||
                !lv_obj_check_type(s_img, &lv_img_class)) {
                s_my_scr = act;
                s_img = lv_img_create(act);
                lv_obj_center(s_img);
                lv_obj_add_flag(s_img, LV_OBJ_FLAG_GESTURE_BUBBLE);
                lv_obj_clear_flag(s_img, LV_OBJ_FLAG_SCROLLABLE);
                ESP_LOGI(TAG, "img widget created");
            }

            if (s_selected[0] != '\0' && s_state != ST_DECODING) {
                if (s_state == ST_READY && strcmp(s_decode_path, s_selected) != 0) {
                    s_state = ST_IDLE;
                }
                if (s_state != ST_READY) {
                    start_decode(s_selected);
                }
            }
            s_disp_bound = true;
            ESP_LOGI(TAG, "enter photo_display");
        }

        if (s_state == ST_READY) {
            s_state = ST_IDLE;
            show_ready_frame();
        }
    } else {
        s_disp_bound = false;
        s_img = NULL;
        s_my_scr = NULL;

    }
}
