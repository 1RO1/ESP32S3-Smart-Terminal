#include "ui_internal.h"
#include "esp_log.h"

static lv_obj_t *s_last_scr = NULL;

static void watch_cb(lv_timer_t *t)
{
    (void)t;

    lv_obj_t *act = lv_scr_act();
    if (act != s_last_scr) {
        ui_storage_reset();
        s_last_scr = act;
    }

    ui_novel_poll();
    ui_photo_poll();
    ui_wifi_poll();
    ui_time_poll();
    ui_nowadays_poll();
    ui_fast_setting_poll();
    ui_weather_poll();
    ui_video_poll();
    ui_game_poll();
    ui_ota_poll();
    ui_onenet_poll();
    ui_power_poll();
}

void ui_bind_start(void)
{
    ui_storage_init();
    ui_power_init();
    lv_timer_create(watch_cb, 200, NULL);
}
