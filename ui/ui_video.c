#include "ui_internal.h"

#include "esp_log.h"
#include "SD_card.h"
#include "lv_port_min.h"
#include "img_converters.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *TAG = "ui_video";

#define VID_MAX 16

#define BUF_W 240
#define BUF_H 284

static char s_paths[VID_MAX][512];
static int  s_count = 0;
static bool s_list_filled = false;

static lv_obj_t *s_video_scr  = NULL;
static lv_obj_t *s_video_list = NULL;

static volatile bool s_playing = false;
static volatile int  s_ready = -1;
static volatile int  s_displayed = -1;
static volatile int  s_frames = 0;
static volatile int  s_fps = 0;
static volatile int  s_dec_ms = 0;
static volatile int  s_shown = 0;
static volatile int  s_ui_fps = 0;
static volatile int  s_ui_interval_ms = 0;

static uint8_t *s_buf[2] = { NULL, NULL };
static lv_img_dsc_t s_dsc[2];
static TaskHandle_t s_task = NULL;
static FILE *s_fp = NULL;

static lv_obj_t *s_img = NULL;
static lv_obj_t *s_info = NULL;
static lv_obj_t *s_my_scr = NULL;

static bool jpeg_get_dims(const uint8_t *d, size_t len, uint16_t *w, uint16_t *h)
{
    if (len < 4 || d[0] != 0xFF || d[1] != 0xD8) return false;

    size_t i = 2;
    while (i + 9 < len) {
        if (d[i] != 0xFF) { i++; continue; }
        uint8_t m = d[i + 1];
        if (m == 0xD8 || m == 0xD9) { i += 2; continue; }
        if (m >= 0xD0 && m <= 0xD7) { i += 2; continue; }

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

static size_t read_one_frame(FILE *fp, uint8_t *out, size_t cap)
{
    int c;
    size_t n = 0;

    while ((c = fgetc(fp)) != EOF) {
        if (c == 0xFF) {
            int c2 = fgetc(fp);
            if (c2 == 0xD8) {
                int c3 = fgetc(fp);
                if (c3 == 0xFF) {
                    out[0] = 0xFF; out[1] = 0xD8; out[2] = 0xFF;
                    n = 3;
                    break;
                }
                if (c3 != EOF) ungetc(c3, fp);
            } else if (c2 != EOF) {
                ungetc(c2, fp);
            }
        }
    }
    if (n == 0) return 0;

    int prev = 0xFF;
    while (n < cap) {
        c = fgetc(fp);
        if (c == EOF) break;
        out[n++] = (uint8_t)c;
        if (prev == 0xFF && c == 0xD9) return n;
        prev = c;
    }
    return 0;
}

static void video_task(void *arg)
{
    (void)arg;

    const size_t jpg_cap = 64 * 1024;
    uint8_t *jpg = (uint8_t *)heap_caps_malloc(jpg_cap, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (jpg == NULL) {
        ESP_LOGE(TAG, "no mem for jpg buf");
        s_playing = false;
        vTaskDelete(NULL);
        return;
    }

    int frame_cnt = 0;
    int64_t t0 = esp_timer_get_time();
    int64_t dec_sum_us = 0;

    int64_t next_deadline_us = esp_timer_get_time();
    const int64_t frame_interval_us = 1000000LL / 30;

    while (s_playing) {
        size_t len = read_one_frame(s_fp, jpg, jpg_cap);
        if (len == 0) {

            fseek(s_fp, 0, SEEK_SET);
            frame_cnt = 0;
            t0 = esp_timer_get_time();
            len = read_one_frame(s_fp, jpg, jpg_cap);
            if (len == 0) break;
        }

        uint16_t w = 0, h = 0;
        if (!jpeg_get_dims(jpg, len, &w, &h)) {
            ESP_LOGW(TAG, "bad jpeg header, skip");
            continue;
        }
        if (w > BUF_W || h > BUF_H) {
            static bool warned = false;
            if (!warned) {
                warned = true;
                ESP_LOGW(TAG, "frame %ux%u > %ux%u, skip this file resolution", w, h, BUF_W, BUF_H);
            }
            s_playing = false;
            break;
        }

        int idx = (s_displayed == 0) ? 1 : 0;

        if (idx == s_displayed) {
            int wait_ms = 0;
            while (s_displayed == idx && s_playing && wait_ms < 200) {
                vTaskDelay(pdMS_TO_TICKS(2));
                wait_ms += 2;
            }
            if (!s_playing) break;
        } else {
            s_ready = -1;
        }

        uint8_t *out = s_buf[idx];
        int64_t dec_start = esp_timer_get_time();
        if (!jpg2rgb565(jpg, len, &out, &w, &h, JPG_SCALE_NONE)) {
            ESP_LOGW(TAG, "decode failed, skip frame");
            continue;
        }
        int64_t dec_us = esp_timer_get_time() - dec_start;
        dec_sum_us += dec_us;

        s_dsc[idx].header.always_zero = 0;
        s_dsc[idx].header.cf = LV_IMG_CF_TRUE_COLOR;
        s_dsc[idx].header.w = w;
        s_dsc[idx].header.h = h;
        s_dsc[idx].data_size = (uint32_t)w * h * 2;
        s_dsc[idx].data = s_buf[idx];

        s_ready = idx;
        frame_cnt++;
        s_frames = frame_cnt;

        if ((frame_cnt % 30) == 0) {
            int64_t dt = esp_timer_get_time() - t0;
            if (dt > 0) s_fps = (int)(30LL * 1000000LL / dt);
            s_dec_ms = (int)(dec_sum_us / 30000);
            dec_sum_us = 0;
            t0 = esp_timer_get_time();
            ESP_LOGI(TAG, "decode fps≈%d, avg decode %d ms, shown=%d",
                     s_fps, s_dec_ms, s_shown);
        }

        next_deadline_us += frame_interval_us;
        int64_t now_us = esp_timer_get_time();
        if (next_deadline_us > now_us) {
            int wait_ms = (int)((next_deadline_us - now_us) / 1000);
            if (wait_ms > 0) vTaskDelay(pdMS_TO_TICKS(wait_ms));
        } else {

            next_deadline_us = now_us;
        }
    }

    free(jpg);
    ESP_LOGI(TAG, "decode task exit");
    s_task = NULL;
    vTaskDelete(NULL);
}

static void video_stop(void)
{
    s_playing = false;

    int waited = 0;
    while (s_task != NULL && waited < 500) {
        vTaskDelay(pdMS_TO_TICKS(10));
        waited += 10;
    }
    if (s_fp != NULL) {
        fclose(s_fp);
        s_fp = NULL;
    }
    s_ready = -1;
    s_displayed = -1;
    ESP_LOGI(TAG, "stopped");
}

static bool video_start(const char *path)
{
    video_stop();

    if (s_buf[0] == NULL) {
        s_buf[0] = (uint8_t *)heap_caps_malloc(BUF_W * BUF_H * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    }
    if (s_buf[1] == NULL) {
        s_buf[1] = (uint8_t *)heap_caps_malloc(BUF_W * BUF_H * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    }
    if (s_buf[0] == NULL || s_buf[1] == NULL) {
        ESP_LOGE(TAG, "no mem for frame buffers");
        return false;
    }

    s_fp = fopen(path, "rb");
    if (s_fp == NULL) {
        ESP_LOGE(TAG, "open failed: %s", path);
        return false;
    }

    s_ready = -1;
    s_displayed = -1;
    s_frames = 0;
    s_fps = 0;
    s_playing = true;

    if (xTaskCreatePinnedToCore(video_task, "video", 8192, NULL, 5, &s_task, 0) != pdPASS) {
        ESP_LOGE(TAG, "task create failed");
        s_playing = false;
        fclose(s_fp);
        s_fp = NULL;
        return false;
    }
    ESP_LOGI(TAG, "start: %s", path);
    return true;
}

static void item_clicked(lv_event_t *e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    if (idx < 0 || idx >= s_count) return;

    if (lv_scr_act() != guider_ui.video_list) return;

    strncpy(s_paths[VID_MAX - 1], s_paths[idx], sizeof(s_paths[0]) - 1);
    ESP_LOGI(TAG, "item %d chosen: %s", idx, s_paths[VID_MAX - 1]);

    ui_load_scr_animation(&guider_ui,
                          &guider_ui.video_display, guider_ui.video_display_del,
                          &guider_ui.video_list_del, setup_scr_video_display,
                          LV_SCR_LOAD_ANIM_MOVE_LEFT, 200, 0, false, true);

    s_my_scr = guider_ui.video_display;
    ESP_LOGI(TAG, "video_display captured: %p", (void *)s_my_scr);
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
    int st = ui_storage_fetch(ST_JOB_VIDEO, &list);
    if (st == 0) return;
    int n = (st == 2) ? -1 : ((list != NULL) ? list->count : -1);

    if (n <= 0) {
        lv_obj_t *txt = lv_list_add_text(lst, "No videos");
        if (txt) lv_obj_set_style_text_font(txt, &songti_font_16, 0);
        return;
    }

    for (int i = 0; i < n && i < VID_MAX - 1; i++) {
        strncpy(s_paths[i], list->files[i].full_path, sizeof(s_paths[i]) - 1);
        s_paths[i][sizeof(s_paths[i]) - 1] = '\0';

        lv_obj_t *btn = lv_list_add_btn(lst, NULL, list->files[i].name);
        if (btn == NULL) continue;
        lv_obj_set_style_text_font(btn, &songti_font_16, 0);
        lv_obj_add_event_cb(btn, item_clicked, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        s_count++;
    }
    ESP_LOGI(TAG, "list filled: %d", s_count);
}

static void ensure_widgets(lv_obj_t *act)
{
    if (s_img == NULL || !lv_obj_is_valid(s_img) ||
        lv_obj_get_parent(s_img) != act) {
        s_my_scr = act;
        s_img = lv_img_create(act);
        lv_obj_center(s_img);

        lv_obj_add_flag(s_img, LV_OBJ_FLAG_GESTURE_BUBBLE);
        lv_obj_clear_flag(s_img, LV_OBJ_FLAG_SCROLLABLE);
        ESP_LOGI(TAG, "img widget created");
    }
    if (s_info == NULL || !lv_obj_is_valid(s_info)) {
        s_info = lv_label_create(act);
        lv_obj_set_pos(s_info, 0, 264);
        lv_obj_set_size(s_info, 240, 20);
        lv_obj_set_style_text_align(s_info, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_set_style_text_color(s_info, lv_color_hex(0x000000), 0);
        lv_obj_set_style_text_font(s_info, &lv_font_montserratMedium_16, 0);
        lv_label_set_text(s_info, "");
    }
}

static lv_timer_t *s_present_timer = NULL;

static void present_cb(lv_timer_t *t)
{
    (void)t;

    if (s_my_scr == NULL || lv_scr_act() != s_my_scr) {
        return;
    }

    int idx = s_ready;
    if (idx < 0) return;
    s_ready = -1;

    if (s_img != NULL && lv_obj_is_valid(s_img) &&
        lv_obj_check_type(s_img, &lv_img_class) &&
        lv_obj_get_parent(s_img) == s_my_scr) {

        static lv_coord_t last_w = -1, last_h = -1;
        lv_coord_t w = s_dsc[idx].header.w;
        lv_coord_t h = s_dsc[idx].header.h;

        lv_img_set_src(s_img, &s_dsc[idx]);

        if (w != last_w || h != last_h) {
            lv_obj_center(s_img);
            last_w = w;
            last_h = h;
        }
    }
    s_displayed = idx;

    static int64_t last_present_us = 0;
    int64_t now_us = esp_timer_get_time();
    if (last_present_us != 0) {
        static int64_t sum_us = 0;
        static int cnt = 0;
        sum_us += (now_us - last_present_us);
        if (++cnt >= 30) {
            ESP_LOGI(TAG, "ui frame interval avg %d ms, flush avg %d us",
                     (int)(sum_us / 30000), (int)g_lv_flush_us);
            sum_us = 0;
            cnt = 0;
        }
    }
    last_present_us = now_us;

    s_shown++;
    static int64_t last_us = 0;
    static int shown_in_window = 0;
    shown_in_window++;
    int64_t now = esp_timer_get_time();
    if (last_us == 0) last_us = now;
    if (now - last_us >= 1000000LL) {
        s_ui_fps = (int)(shown_in_window * 1000000LL / (now - last_us));
        shown_in_window = 0;
        last_us = now;
    }
}

void ui_video_capture_page(void)
{
    s_video_scr  = guider_ui.video_list;
    s_video_list = guider_ui.video_list_list_1;
    s_list_filled = false;
    ESP_LOGI(TAG, "capture video page: scr=%p list=%p",
             (void *)s_video_scr, (void *)s_video_list);
}

bool ui_video_is_active(void)
{
    return s_playing && (s_my_scr != NULL);
}

void ui_video_poll(void)
{
    lv_obj_t *act = lv_scr_act();

    if (ui_page_identify(act) == PAGE_VIDEO_LIST) {
        lv_obj_t *lst = ui_page_find_list(act);

        if (lst != NULL && (!s_list_filled || lv_obj_get_child_cnt(lst) == 0)) {
            ESP_LOGI(TAG, "enter video_list, filling ...");
            list_fill();
            s_list_filled = true;
        }
    } else {
        s_list_filled = false;
    }

    if (s_my_scr != NULL && act == s_my_scr) {
        ensure_widgets(act);

        if (!s_playing && s_fp == NULL && s_task == NULL && s_paths[VID_MAX - 1][0] != '\0') {
            video_start(s_paths[VID_MAX - 1]);
        }

        if (s_present_timer == NULL) {
            s_present_timer = lv_timer_create(present_cb, 16, NULL);
            ESP_LOGI(TAG, "present timer created (20ms)");
        }

        if (s_info != NULL && lv_obj_is_valid(s_info)) {
            char txt[48];
            if (s_playing) {
                snprintf(txt, sizeof(txt), "%dfps d%d f%d h%d",
                         s_ui_fps, s_dec_ms,
                         (int)(g_lv_flush_us / 1000),
                         (int)(g_ui_handler_us / 1000));
            } else {
                snprintf(txt, sizeof(txt), "paused");
            }
            const char *cur = lv_label_get_text(s_info);
            if (cur == NULL || strcmp(cur, txt) != 0) {
                lv_label_set_text(s_info, txt);
            }
        }
    } else {

        if (s_playing || s_fp != NULL || s_task != NULL) {
            video_stop();
        }
        s_img = NULL;
        s_info = NULL;
        s_my_scr = NULL;
        s_paths[VID_MAX - 1][0] = '\0';
    }
}
