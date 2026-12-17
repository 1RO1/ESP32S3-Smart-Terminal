#include "ui_internal.h"

#include "rtc_time_service.h"
#include "esp_log.h"
#include <time.h>
#include <stdio.h>
#include <stdlib.h>

static const char *TAG = "ui_time";

static lv_obj_t *s_scr = NULL;

static void get_fields(lv_obj_t *f[6])
{
    f[0] = guider_ui.time_setting_ta_1;
    f[1] = guider_ui.time_setting_ta_2;
    f[2] = guider_ui.time_setting_ta_3;
    f[3] = guider_ui.time_setting_ta_4;
    f[4] = guider_ui.time_setting_ta_5;
    f[5] = guider_ui.time_setting_ta_6;
}

static void fill_current_time(void)
{
    time_t now = time(NULL);
    struct tm t;
    localtime_r(&now, &t);

    int vals[6] = {
        t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
        t.tm_hour, t.tm_min, t.tm_sec,
    };

    lv_obj_t *f[6];
    get_fields(f);
    char buf[8];
    for (int i = 0; i < 6; i++) {
        if (f[i] != NULL && lv_obj_is_valid(f[i])) {
            snprintf(buf, sizeof(buf), "%d", vals[i]);
            lv_textarea_set_text(f[i], buf);
        }
    }
    ESP_LOGI(TAG, "filled current time %04d-%02d-%02d %02d:%02d:%02d",
             vals[0], vals[1], vals[2], vals[3], vals[4], vals[5]);
}

static void apply_clicked(lv_event_t *e)
{
    (void)e;

    lv_obj_t *f[6];
    get_fields(f);
    if (f[0] == NULL) {
        ESP_LOGW(TAG, "textarea not ready");
        return;
    }

    int v[6];
    for (int i = 0; i < 6; i++) {
        v[i] = (f[i] != NULL) ? atoi(lv_textarea_get_text(f[i])) : 0;
    }

    ESP_LOGI(TAG, "apply %04d-%02d-%02d %02d:%02d:%02d",
             v[0], v[1], v[2], v[3], v[4], v[5]);

    esp_err_t ret = rtc_time_service_set_manual_and_sync(v[0], v[1], v[2],
                                                         v[3], v[4], v[5]);
    ESP_LOGI(TAG, "rtc set ret=%d", (int)ret);

    if (guider_ui.time_setting_label_1 != NULL) {
        lv_obj_set_style_text_font(guider_ui.time_setting_label_1, &songti_font_16, 0);
        lv_label_set_text(guider_ui.time_setting_label_1,
                          (ret == ESP_OK) ? "设置成功" : "设置失败");
    }
}

static void cancel_clicked(lv_event_t *e)
{
    (void)e;
    ui_load_scr_animation(&guider_ui,
                          &guider_ui.setting_list, guider_ui.setting_list_del,
                          &guider_ui.time_setting_del, setup_scr_setting_list,
                          LV_SCR_LOAD_ANIM_MOVE_RIGHT, 200, 0, false, true);
}

void ui_time_poll(void)
{
    if (guider_ui.time_setting == NULL) {
        s_scr = NULL;
        return;
    }
    if (guider_ui.time_setting == s_scr) return;

    s_scr = guider_ui.time_setting;

    if (guider_ui.time_setting_btn_1 != NULL) {
        lv_obj_add_event_cb(guider_ui.time_setting_btn_1, apply_clicked,
                            LV_EVENT_CLICKED, NULL);
    }
    if (guider_ui.time_setting_btn_2 != NULL) {
        lv_obj_add_event_cb(guider_ui.time_setting_btn_2, cancel_clicked,
                            LV_EVENT_CLICKED, NULL);
    }
    fill_current_time();
    ESP_LOGI(TAG, "time_setting created, bound");
}
