#include "ui_internal.h"

#include "wifi_manager.h"
#include "rtc_time_service.h"

#include "esp_log.h"
#include "esp_sntp.h"
#include "esp_wifi.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <time.h>
#include <stdio.h>
#include <string.h>

static const char *TAG = "ui_net";

#define REQ_CONNECT   1
#define REQ_SYNC      2
#define REQ_WIFI_ON   3
#define REQ_WIFI_OFF  4

static SemaphoreHandle_t s_req = NULL;
static volatile int      s_pending = 0;
static char              s_ssid[33] = {0};
static char              s_pwd[65]  = {0};

static volatile ui_net_state_t s_state = UI_NET_OFF;
static volatile bool s_wifi_on     = false;

static volatile int     s_sync_result    = 0;
static volatile int64_t s_sync_result_us = 0;
static volatile bool    s_sync_inflight  = false;
static bool          s_wifi_inited = false;
static bool          s_sntp_inited = false;

ui_net_state_t ui_net_state(void)   { return s_state; }
bool           ui_net_is_wifi_on(void) { return s_wifi_on; }

static void set_sync_result(int r)
{
    s_sync_result_us = esp_timer_get_time();
    s_sync_result    = r;
    s_sync_inflight  = false;
}

bool ui_net_sync_inflight(void)
{
    return s_sync_inflight;
}

int ui_net_sync_result(int *age_ms)
{
    if (age_ms != NULL) {
        int64_t d = esp_timer_get_time() - s_sync_result_us;
        *age_ms = (d < 0) ? 0 : (int)(d / 1000);
    }
    return s_sync_result;
}

static void on_wifi_state(WIFI_STATE state)
{
    if (state == WIFI_STATE_CONNECTED) {
        ESP_LOGI(TAG, "wifi connected");
        s_state = UI_NET_CONNECTED;

        s_pending = REQ_SYNC;
        if (s_req != NULL) xSemaphoreGive(s_req);
    } else if (state == WIFI_STATE_DISCONNECTED) {
        ESP_LOGW(TAG, "wifi disconnected");
        s_state = s_wifi_on ? UI_NET_ON : UI_NET_OFF;
    }
}

static bool do_ntp_sync(void)
{
    if (s_state != UI_NET_CONNECTED) {
        ESP_LOGW(TAG, "not connected, skip ntp");
        return false;
    }

    ESP_LOGI(TAG, "ntp sync start");

    if (!s_sntp_inited) {
        esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);
        esp_sntp_setservername(0, "ntp.aliyun.com");
        esp_sntp_setservername(1, "cn.pool.ntp.org");
        esp_sntp_setservername(2, "pool.ntp.org");
        esp_sntp_init();
        s_sntp_inited = true;
    } else {
        esp_sntp_restart();
    }

    bool ok = false;
    for (int i = 0; i < 50; i++) {
        if (esp_sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) {
            ok = true;
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(200));
    }

    if (!ok) {
        ESP_LOGW(TAG, "ntp timeout");
        set_sync_result(2);
        return false;
    }

    time_t t_now = time(NULL);
    struct tm t;
    localtime_r(&t_now, &t);
    ESP_LOGI(TAG, "ntp ok: %04d-%02d-%02d %02d:%02d:%02d",
             t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
             t.tm_hour, t.tm_min, t.tm_sec);

    esp_err_t ret = rtc_time_service_sync_rtc_from_system();
    ESP_LOGI(TAG, "write to RTC: %s", esp_err_to_name(ret));

    set_sync_result(1);
    return true;
}

static void ensure_wifi_init(void)
{
    if (s_wifi_inited) return;
    wifi_manager_init(on_wifi_state);
    s_wifi_inited = true;
    ESP_LOGI(TAG, "wifi manager init");
}

static void net_task(void *arg)
{
    (void)arg;

    for (;;) {
        if (xSemaphoreTake(s_req, portMAX_DELAY) != pdTRUE) continue;

        int action = s_pending;
        s_pending = 0;

        switch (action) {
        case REQ_WIFI_ON:
            ensure_wifi_init();
            wifi_manager_start();
            s_wifi_on = true;
            s_state = UI_NET_ON;
            ESP_LOGI(TAG, "wifi ON");
            break;

        case REQ_WIFI_OFF:
            if (s_wifi_inited) wifi_manager_stop();
            s_wifi_on = false;
            s_state = UI_NET_OFF;
            ESP_LOGI(TAG, "wifi OFF");
            break;

        case REQ_CONNECT:
            ensure_wifi_init();
            ESP_LOGI(TAG, "connecting to '%s'", s_ssid);
            s_wifi_on = true;
            s_state = UI_NET_CONNECTING;
            wifi_manager_connect(s_ssid, s_pwd);
            break;

        case REQ_SYNC:
            do_ntp_sync();
            break;

        default:
            break;
        }
    }
}

bool ui_net_get_saved_ssid(char *buf, size_t len)
{
    if (buf == NULL || len == 0) return false;
    buf[0] = '\0';
    if (!s_wifi_inited) return false;

    wifi_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    if (esp_wifi_get_config(WIFI_IF_STA, &cfg) != ESP_OK) return false;
    if (cfg.sta.ssid[0] == '\0') return false;

    strncpy(buf, (const char *)cfg.sta.ssid, len - 1);
    buf[len - 1] = '\0';
    return true;
}

void ui_net_start(void)
{
    if (s_req == NULL) {
        s_req = xSemaphoreCreateBinary();
    }
    static bool task_created = false;
    if (!task_created && s_req != NULL) {
        xTaskCreate(net_task, "net_task", 8192, NULL, 4, NULL);
        task_created = true;
        ESP_LOGI(TAG, "net task created");
    }
}

bool ui_net_connect(const char *ssid, const char *pwd)
{
    if (ssid == NULL || ssid[0] == '\0') return false;
    ui_net_start();
    if (s_req == NULL) return false;

    strncpy(s_ssid, ssid, sizeof(s_ssid) - 1);
    s_ssid[sizeof(s_ssid) - 1] = '\0';
    if (pwd != NULL) {
        strncpy(s_pwd, pwd, sizeof(s_pwd) - 1);
        s_pwd[sizeof(s_pwd) - 1] = '\0';
    } else {
        s_pwd[0] = '\0';
    }

    s_pending = REQ_CONNECT;
    xSemaphoreGive(s_req);
    ESP_LOGI(TAG, "connect requested: '%s'", s_ssid);
    return true;
}

bool ui_net_set_wifi(bool on)
{
    ui_net_start();
    if (s_req == NULL) return false;
    s_pending = on ? REQ_WIFI_ON : REQ_WIFI_OFF;
    xSemaphoreGive(s_req);
    ESP_LOGI(TAG, "wifi switch request: %s", on ? "ON" : "OFF");
    return true;
}

bool ui_net_request_sync(void)
{
    if (s_req == NULL) {
        ESP_LOGW(TAG, "net not started");
        return false;
    }
    if (s_state != UI_NET_CONNECTED) {
        ESP_LOGW(TAG, "sync fail: wifi not connected");
        set_sync_result(2);
        return false;
    }
    s_sync_inflight = true;
    s_pending = REQ_SYNC;
    xSemaphoreGive(s_req);
    ESP_LOGI(TAG, "manual ntp sync requested");
    return true;
}
