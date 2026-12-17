#include "ui_internal.h"

#include "esp_log.h"
#include <string.h>

static const char *TAG = "ui_wifi";

static lv_obj_t *s_bound_btn1 = NULL;
static lv_obj_t *s_hint = NULL;

static void ensure_hint_label(lv_obj_t *scr, lv_obj_t *btn1)
{
    if (s_hint != NULL && lv_obj_is_valid(s_hint)) return;

    s_hint = lv_label_create(scr);
    lv_obj_set_size(s_hint, 240, 22);

    lv_coord_t y = lv_obj_get_y(btn1) + lv_obj_get_height(btn1) + 6;
    if (y + 22 > 284) y = 284 - 24;
    lv_obj_set_pos(s_hint, 0, y);
    lv_obj_set_style_text_align(s_hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(s_hint, lv_color_hex(0x000000), 0);
    lv_obj_set_style_text_font(s_hint, &lv_font_montserratMedium_16, 0);
    lv_label_set_text(s_hint, "");
    ESP_LOGI(TAG, "hint label created");
}

static void update_ui_from_state(void)
{
    const char *btn_txt = "connect";
    const char *hint    = "";

    switch (ui_net_state()) {
    case UI_NET_CONNECTED:
        btn_txt = "connected";
        hint    = "have connected";
        break;
    case UI_NET_CONNECTING:
        btn_txt = "connecting";
        hint    = "connecting...";
        break;
    case UI_NET_ON:
        btn_txt = "connect";
        hint    = "wifi on, not connected";
        break;
    case UI_NET_OFF:
    default:
        btn_txt = "connect";
        hint    = "";
        break;
    }

    if (guider_ui.wifi_setting_btn_1_label != NULL &&
        lv_obj_is_valid(guider_ui.wifi_setting_btn_1_label)) {
        const char *cur = lv_label_get_text(guider_ui.wifi_setting_btn_1_label);
        if (cur == NULL || strcmp(cur, btn_txt) != 0) {
            lv_label_set_text(guider_ui.wifi_setting_btn_1_label, btn_txt);
        }
    }

    if (s_hint != NULL && lv_obj_is_valid(s_hint) &&
        lv_obj_check_type(s_hint, &lv_label_class)) {
        const char *cur = lv_label_get_text(s_hint);
        if (cur == NULL || strcmp(cur, hint) != 0) {
            lv_label_set_text(s_hint, hint);
        }
    }
}

static void connect_clicked(lv_event_t *e)
{
    (void)e;
    if (guider_ui.wifi_setting_ta_1 == NULL || guider_ui.wifi_setting_ta_2 == NULL) {
        ESP_LOGW(TAG, "textarea not ready");
        return;
    }

    const char *ssid = lv_textarea_get_text(guider_ui.wifi_setting_ta_1);
    const char *pwd  = lv_textarea_get_text(guider_ui.wifi_setting_ta_2);
    ESP_LOGI(TAG, "connect clicked, ssid='%s'", (ssid != NULL) ? ssid : "");

    if (ssid == NULL || ssid[0] == '\0') {
        ESP_LOGW(TAG, "ssid empty");
        return;
    }

    ui_net_connect(ssid, pwd);
}

static void cancel_clicked(lv_event_t *e)
{
    (void)e;
    ui_load_scr_animation(&guider_ui,
                          &guider_ui.setting_list, guider_ui.setting_list_del,
                          &guider_ui.wifi_setting_del, setup_scr_setting_list,
                          LV_SCR_LOAD_ANIM_MOVE_RIGHT, 200, 0, false, true);
}

void ui_wifi_poll(void)
{
    lv_obj_t *act = lv_scr_act();

    if (guider_ui.wifi_setting == NULL || act != guider_ui.wifi_setting) {
        s_bound_btn1 = NULL;
        s_hint = NULL;
        return;
    }

    lv_obj_t *btn1 = guider_ui.wifi_setting_btn_1;
    if (btn1 == NULL || !lv_obj_is_valid(btn1)) return;
    if (lv_obj_get_screen(btn1) != act) return;

    ensure_hint_label(act, btn1);
    update_ui_from_state();

    if (btn1 == s_bound_btn1) return;

    lv_obj_t *btn2 = guider_ui.wifi_setting_btn_2;
    lv_obj_add_event_cb(btn1, connect_clicked, LV_EVENT_CLICKED, NULL);
    if (btn2 != NULL && lv_obj_is_valid(btn2) && lv_obj_get_screen(btn2) == act) {
        lv_obj_add_event_cb(btn2, cancel_clicked, LV_EVENT_CLICKED, NULL);
    }

    if (guider_ui.wifi_setting_ta_1 != NULL &&
        lv_obj_is_valid(guider_ui.wifi_setting_ta_1)) {
        const char *cur = lv_textarea_get_text(guider_ui.wifi_setting_ta_1);
        if (cur == NULL || cur[0] == '\0') {
            char saved[33];
            if (ui_net_get_saved_ssid(saved, sizeof(saved))) {
                lv_textarea_set_text(guider_ui.wifi_setting_ta_1, saved);
                ESP_LOGI(TAG, "restored saved ssid: '%s'", saved);
            }
        }
    }

    s_bound_btn1 = btn1;
    ESP_LOGI(TAG, "wifi_setting bound");
}
