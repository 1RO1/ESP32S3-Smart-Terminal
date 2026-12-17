#include "ui_internal.h"

#include "onenet_ota.h"
#include "esp_log.h"
#include "esp_app_desc.h"
#include "esp_ota_ops.h"

#include <stdio.h>
#include <string.h>

static const char *TAG = "ui_onenet";

static lv_obj_t *s_bound_btn = NULL;

#define HINT_DEFAULT  "设备将从OneNET云平台\n自动检测并下载新版本"

static void set_label_text(lv_obj_t *label, const char *text)
{
    if (label == NULL || !lv_obj_is_valid(label) || text == NULL) return;
    const char *cur = lv_label_get_text(label);
    if (cur != NULL && strcmp(cur, text) == 0) return;
    lv_label_set_text(label, text);
}

static void set_btn_text(lv_obj_t *btn, const char *text)
{
    if (btn == NULL || !lv_obj_is_valid(btn)) return;
    lv_obj_t *label = lv_obj_get_child(btn, 0);
    if (label == NULL) return;
    set_label_text(label, text);
}

static void btn_clicked(lv_event_t *e)
{
    (void)e;

    onenet_state_t st = onenet_ota_state();

    if (st == ONENET_CHECKING || st == ONENET_DOWNLOADING) {
        ESP_LOGW(TAG, "busy, ignore click (state=%d)", (int)st);
        return;
    }

    if (st == ONENET_READY) {

        ESP_LOGI(TAG, "start download of %s", onenet_ota_target_version());
        onenet_ota_download_start();
        return;
    }

    if (!ui_net_is_wifi_on() ||
        (ui_net_state() != UI_NET_CONNECTED)) {
        ESP_LOGW(TAG, "wifi not connected, refuse to check");

        return;
    }

    ESP_LOGI(TAG, "start check update");
    if (st == ONENET_DONE) {

        onenet_ota_reset();
    }
    onenet_ota_check_start();
}

void ui_onenet_poll(void)
{

    lv_obj_t *act = lv_scr_act();

    if (ui_page_identify(act) != PAGE_OUT_OTA) {
        s_bound_btn = NULL;
        return;
    }

    lv_obj_t *btn = guider_ui.out_ota_btn_1;
    if (btn == NULL || !lv_obj_is_valid(btn)) return;
    if (lv_obj_get_parent(btn) != act) return;

    if (s_bound_btn != btn) {
        const esp_app_desc_t *d = esp_app_get_description();
        char buf[64];
        snprintf(buf, sizeof(buf), "      当前版本:  %s",
                 (d != NULL && d->version[0] != '\0') ? d->version : "unknown");
        set_label_text(guider_ui.out_ota_label_2, buf);

        lv_obj_set_style_text_font(guider_ui.out_ota_label_2, &songti_font_16, 0);
        lv_obj_set_style_text_font(guider_ui.out_ota_label_3, &songti_font_16, 0);
        lv_obj_set_style_text_font(guider_ui.out_ota_label_4, &songti_font_16, 0);
        if (guider_ui.out_ota_btn_1_label != NULL) {
            lv_obj_set_style_text_font(guider_ui.out_ota_btn_1_label, &songti_font_16, 0);
        }

        lv_obj_add_event_cb(btn, btn_clicked, LV_EVENT_CLICKED, NULL);
        s_bound_btn = btn;
        ESP_LOGI(TAG, "out_ota page ready, button bound");
    }

    onenet_state_t st = onenet_ota_state();
    const char *ver = onenet_ota_target_version();
    char status[64];
    char hint[128];
    const char *btn_txt = "检查并升级";
    bool hint_is_default = true;

    switch (st) {
    case ONENET_IDLE:
        snprintf(status, sizeof(status), "      状态: 等待操作");
        btn_txt = "检查并升级";
        break;

    case ONENET_CHECKING:
        snprintf(status, sizeof(status), "      状态: 连接中...");
        btn_txt = "连接中...";
        break;

    case ONENET_READY:
        snprintf(status, sizeof(status), "      状态: 发现新版本 %s", ver);
        btn_txt = "下载更新";
        snprintf(hint, sizeof(hint), "已连接，按下按键进行下载");
        hint_is_default = false;
        break;

    case ONENET_DOWNLOADING:
        snprintf(status, sizeof(status), "      状态: 下载中 %d%%", onenet_ota_progress());
        snprintf(hint, sizeof(hint), "正在下载，请不要断电");
        hint_is_default = false;
        {
            static char s_btn_buf[32];
            snprintf(s_btn_buf, sizeof(s_btn_buf), "下载中 %d%%", onenet_ota_progress());
            set_btn_text(btn, s_btn_buf);
        }

        set_label_text(guider_ui.out_ota_label_3, status);
        set_label_text(guider_ui.out_ota_label_4, hint);
        return;

    case ONENET_DONE:
        snprintf(status, sizeof(status), "      状态: 下载完成");
        btn_txt = "已完成";
        snprintf(hint, sizeof(hint), "已下载至备用区\n请前往切换分区页进行升级");
        hint_is_default = false;
        break;

    case ONENET_NO_UPDATE:
        snprintf(status, sizeof(status), "      状态: 已是最新版本");
        btn_txt = "重新检查";
        break;

    case ONENET_FAIL:
    default:
        snprintf(status, sizeof(status), "      状态: %s", onenet_ota_message());
        btn_txt = "重试";
        snprintf(hint, sizeof(hint), "连接失败，请检查网络或稍后重试");
        hint_is_default = false;
        break;
    }

    if ((st == ONENET_IDLE || st == ONENET_NO_UPDATE) &&
        (!ui_net_is_wifi_on() || ui_net_state() != UI_NET_CONNECTED)) {
        snprintf(hint, sizeof(hint), "请先在设置里连接 WiFi");
        hint_is_default = false;
    }

    set_label_text(guider_ui.out_ota_label_3, status);
    set_btn_text(btn, btn_txt);
    set_label_text(guider_ui.out_ota_label_4, hint_is_default ? HINT_DEFAULT : hint);
}
