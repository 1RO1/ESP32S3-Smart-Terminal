#include "ui_internal.h"

#include "st7789_driver.h"
#include "wifi_manager.h"
#include "esp_log.h"
#include <stdio.h>
#include <string.h>

static const char *TAG = "ui_fast";

static lv_obj_t *s_bound_btn1 = NULL;
static lv_obj_t *s_hint_wifi = NULL;
static lv_obj_t *s_hint_sync = NULL;
static bool      s_syncing = false;

static lv_obj_t *create_hint_above(lv_obj_t *scr, lv_obj_t *btn)
{
    lv_obj_t *lab = lv_label_create(scr);

    lv_coord_t x = lv_obj_get_x(btn);
    lv_coord_t y = lv_obj_get_y(btn) - 20;
    lv_coord_t w = lv_obj_get_width(btn);
    if (y < 0) y = 0;

    lv_obj_set_pos(lab, x, y);
    lv_obj_set_size(lab, w, 20);
    lv_obj_set_style_text_align(lab, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(lab, lv_color_hex(0x000000), 0);
    lv_obj_set_style_text_font(lab, &lv_font_montserratMedium_16, 0);
    lv_label_set_text(lab, "");
    return lab;
}

static void label_set_if_differs(lv_obj_t *lab, const char *txt)
{
    if (lab == NULL || !lv_obj_is_valid(lab)) return;
    if (!lv_obj_check_type(lab, &lv_label_class)) return;

    const char *cur = lv_label_get_text(lab);
    if (cur != NULL && strcmp(cur, txt) == 0) return;
    lv_label_set_text(lab, txt);
}

static void update_hint_wifi(void)
{
    const char *txt = "";
    switch (ui_net_state()) {
    case UI_NET_CONNECTED:  txt = "connected";     break;
    case UI_NET_CONNECTING: txt = "connecting..."; break;
    case UI_NET_ON:         txt = "wifi on";       break;
    case UI_NET_OFF:        txt = "wifi off";      break;
    default: break;
    }
    label_set_if_differs(s_hint_wifi, txt);
}

static void update_hint_sync(void)
{
    const char *txt = "";

    if (ui_net_sync_inflight()) {
        txt = "syncing";
    } else {
        int age_ms = 999999;
        int res = ui_net_sync_result(&age_ms);
        if (res != 0 && age_ms < 5000) {
            txt = (res == 1) ? "ok" : "failure";
        }
    }
    label_set_if_differs(s_hint_sync, txt);
}

static void slider_changed(lv_event_t *e)
{
    int v = (int)lv_slider_get_value(lv_event_get_target(e));
    st7789_lcd_set_brightness((uint8_t)v);
    ESP_LOGI(TAG, "brightness -> %d%%", v);
}

static void wifi_toggle(lv_event_t *e)
{
    if (s_syncing) return;

    lv_obj_t *btn = lv_event_get_target(e);
    bool on = lv_obj_has_state(btn, LV_STATE_CHECKED);
    ESP_LOGI(TAG, "wifi toggle -> %s", on ? "ON" : "OFF");
    ui_net_set_wifi(on);
}

static void sync_clicked(lv_event_t *e)
{
    (void)e;
    ESP_LOGI(TAG, "sync pressed");
    ui_net_request_sync();
}

static void weather_btn_update(void)
{
    lv_obj_t *label = guider_ui.fast_setting_btn_3_label;
    if (label == NULL || !lv_obj_is_valid(label)) return;

    char buf[40];
    ui_weather_get_summary(buf, sizeof(buf));

    const char *cur = lv_label_get_text(label);
    if (cur != NULL && strcmp(cur, buf) == 0) return;

    lv_obj_set_style_text_font(label, &songti_font_16, 0);
    lv_label_set_text(label, buf);
    ESP_LOGI(TAG, "weather button -> \"%s\"", buf);
}

void ui_fast_setting_poll(void)
{
    lv_obj_t *act = lv_scr_act();

    if (guider_ui.fast_setting == NULL || act != guider_ui.fast_setting) {

        s_bound_btn1 = NULL;
        s_hint_wifi = NULL;
        s_hint_sync = NULL;
        return;
    }

    lv_obj_t *btn1 = guider_ui.fast_setting_btn_1;
    if (btn1 == NULL || !lv_obj_is_valid(btn1)) return;
    if (lv_obj_get_screen(btn1) != act) return;

    lv_obj_t *btn2 = guider_ui.fast_setting_btn_2;

    {
        bool wifi_on = ui_net_is_wifi_on();
        bool checked = lv_obj_has_state(btn1, LV_STATE_CHECKED);
        if (wifi_on != checked) {
            s_syncing = true;
            if (wifi_on) lv_obj_add_state(btn1, LV_STATE_CHECKED);
            else         lv_obj_clear_state(btn1, LV_STATE_CHECKED);
            s_syncing = false;
        }
    }
    update_hint_wifi();
    update_hint_sync();
    weather_btn_update();

    if (btn1 == s_bound_btn1) return;

    if (s_hint_wifi == NULL || !lv_obj_is_valid(s_hint_wifi)) {
        s_hint_wifi = create_hint_above(act, btn1);
        ESP_LOGI(TAG, "wifi hint created above btn_1");
    }
    if (btn2 != NULL && lv_obj_is_valid(btn2) && lv_obj_get_screen(btn2) == act) {
        if (s_hint_sync == NULL || !lv_obj_is_valid(s_hint_sync)) {
            s_hint_sync = create_hint_above(act, btn2);
            ESP_LOGI(TAG, "sync hint created above btn_2");
        }
    }

    lv_obj_add_event_cb(btn1, wifi_toggle, LV_EVENT_VALUE_CHANGED, NULL);
    if (btn2 != NULL && lv_obj_is_valid(btn2) && lv_obj_get_screen(btn2) == act) {
        lv_obj_add_event_cb(btn2, sync_clicked, LV_EVENT_CLICKED, NULL);
    }

    lv_obj_t *btn3 = guider_ui.fast_setting_btn_3;
    if (btn3 != NULL && lv_obj_is_valid(btn3) && lv_obj_get_screen(btn3) == act) {

    }

    lv_obj_t *slider = guider_ui.fast_setting_slider_1;
    if (slider != NULL && lv_obj_is_valid(slider) && lv_obj_get_screen(slider) == act) {
        lv_obj_add_event_cb(slider, slider_changed, LV_EVENT_VALUE_CHANGED, NULL);
        lv_slider_set_value(slider, st7789_lcd_get_brightness(), LV_ANIM_OFF);
    }

    s_bound_btn1 = btn1;
    ESP_LOGI(TAG, "fast_setting bound");
}
