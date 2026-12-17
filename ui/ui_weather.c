#include "ui_internal.h"

#include "esp_log.h"
#include "esp_system.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "cJSON.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *TAG = "ui_weather";

#define WEATHER_KEY   "YOUR_SENIVERSE_API_KEY"
#define WEATHER_CITY  "xiangtan"
#define WEATHER_URL   "https://api.seniverse.com/v3/weather/daily.json" \
                      "?key=" WEATHER_KEY "&location=" WEATHER_CITY \
                      "&language=zh-Hans&unit=c&days=1"
#define RESP_BUF_SIZE 2048

typedef enum {
    WS_IDLE = 0,
    WS_LOADING,
    WS_OK,
    WS_FAIL,
} wstate_t;

static volatile wstate_t s_state = WS_IDLE;

static char s_city[32] = "--";
static char s_text[32] = "--";
static int  s_low = 0, s_high = 0, s_humi = 0;

static SemaphoreHandle_t s_req = NULL;
static bool s_task_created = false;

static const char *json_str(cJSON *obj, const char *key, const char *def)
{
    if (obj == NULL) return def;
    cJSON *it = cJSON_GetObjectItem(obj, key);
    if (it == NULL || it->valuestring == NULL) return def;
    return it->valuestring;
}

static int json_int_from_str(cJSON *obj, const char *key)
{
    const char *v = json_str(obj, key, NULL);
    return (v != NULL) ? atoi(v) : 0;
}

static bool fetch_weather(void)
{
    esp_http_client_config_t cfg = {
        .url = WEATHER_URL,
        .method = HTTP_METHOD_GET,
        .timeout_ms = 12000,
        .crt_bundle_attach = esp_crt_bundle_attach,
    };

    esp_http_client_handle_t cli = esp_http_client_init(&cfg);
    if (cli == NULL) {
        ESP_LOGE(TAG, "http client init failed");
        return false;
    }

    char *buf = (char *)malloc(RESP_BUF_SIZE);
    if (buf == NULL) {
        esp_http_client_cleanup(cli);
        return false;
    }
    memset(buf, 0, RESP_BUF_SIZE);

    bool ok = false;
    esp_err_t err = esp_http_client_open(cli, 0);
    if (err == ESP_OK) {
        int content_len = esp_http_client_fetch_headers(cli);
        int status = esp_http_client_get_status_code(cli);
        int read_len = esp_http_client_read(cli, buf, RESP_BUF_SIZE - 1);

        ESP_LOGI(TAG, "http status=%d content_len=%d read=%d", status, content_len, read_len);

        if (status == 200 && read_len > 0) {
            buf[read_len] = '\0';

            cJSON *root = cJSON_Parse(buf);
            if (root == NULL) {
                ESP_LOGE(TAG, "json parse failed");
            } else {
                cJSON *results = cJSON_GetObjectItem(root, "results");
                cJSON *r0 = cJSON_GetArrayItem(results, 0);
                cJSON *loc = (r0 != NULL) ? cJSON_GetObjectItem(r0, "location") : NULL;
                cJSON *daily = (r0 != NULL) ? cJSON_GetObjectItem(r0, "daily") : NULL;
                cJSON *d0 = cJSON_GetArrayItem(daily, 0);

                if (d0 != NULL) {
                    strncpy(s_city, json_str(loc, "name", "--"), sizeof(s_city) - 1);
                    strncpy(s_text, json_str(d0, "text_day", "--"), sizeof(s_text) - 1);
                    s_low  = json_int_from_str(d0, "low");
                    s_high = json_int_from_str(d0, "high");
                    s_humi = json_int_from_str(d0, "humidity");
                    ok = true;
                    ESP_LOGI(TAG, "got: %s %s %d~%d humi=%d",
                             s_city, s_text, s_low, s_high, s_humi);
                } else {
                    ESP_LOGE(TAG, "no daily[0] in json");
                }
                cJSON_Delete(root);
            }
        }
        esp_http_client_close(cli);
    } else {
        ESP_LOGE(TAG, "http open failed: %s", esp_err_to_name(err));
    }

    free(buf);
    esp_http_client_cleanup(cli);
    return ok;
}

static void weather_task(void *arg)
{
    (void)arg;
    for (;;) {
        if (xSemaphoreTake(s_req, portMAX_DELAY) != pdTRUE) continue;

        s_state = WS_LOADING;
        bool ok = fetch_weather();
        s_state = ok ? WS_OK : WS_FAIL;

        UBaseType_t hw = uxTaskGetStackHighWaterMark(NULL);
        ESP_LOGI(TAG, "fetch %s, stack high-water: %u words left (%u bytes)",
                 ok ? "ok" : "failed",
                 (unsigned)hw, (unsigned)(hw * sizeof(StackType_t)));
    }
}

static void set_label(lv_obj_t *lab, lv_obj_t *act, const char *txt)
{
    if (lab == NULL || !lv_obj_is_valid(lab)) return;
    if (!lv_obj_check_type(lab, &lv_label_class)) return;
    if (lv_obj_get_screen(lab) != act) return;

    const char *cur = lv_label_get_text(lab);
    if (cur != NULL && strcmp(cur, txt) == 0) return;
    lv_label_set_text(lab, txt);
}

static bool s_font_ready = false;

static void ensure_cjk_font(lv_obj_t *act)
{
    if (s_font_ready) return;

    lv_obj_t *labs[4] = {
        guider_ui.weather_screen_label_1,
        guider_ui.weather_screen_label_2,
        guider_ui.weather_screen_label_3,
        guider_ui.weather_screen_label_4,
    };
    for (int i = 0; i < 4; i++) {
        if (labs[i] == NULL || !lv_obj_is_valid(labs[i])) continue;
        if (!lv_obj_check_type(labs[i], &lv_label_class)) continue;
        if (lv_obj_get_screen(labs[i]) != act) continue;
        lv_obj_set_style_text_font(labs[i], &songti_font_16, 0);
    }
    s_font_ready = true;
    ESP_LOGI(TAG, "cjk font applied to weather labels");
}

static void update_labels(lv_obj_t *act)
{
    char buf[64];
    ensure_cjk_font(act);

    switch (s_state) {
    case WS_OK:
        snprintf(buf, sizeof(buf), "城市：%s", s_city);
        set_label(guider_ui.weather_screen_label_1, act, buf);

        snprintf(buf, sizeof(buf), "天气：%s", s_text);
        set_label(guider_ui.weather_screen_label_2, act, buf);

        snprintf(buf, sizeof(buf), "温度：%d~%dC", s_low, s_high);
        set_label(guider_ui.weather_screen_label_3, act, buf);

        snprintf(buf, sizeof(buf), "湿度：%d%%", s_humi);
        set_label(guider_ui.weather_screen_label_4, act, buf);
        break;

    case WS_LOADING:
        set_label(guider_ui.weather_screen_label_2, act, "天气：loading...");
        break;

    case WS_FAIL:
        set_label(guider_ui.weather_screen_label_2, act, "天气：get failed");
        break;

    case WS_IDLE:
    default:
        if (ui_net_state() != UI_NET_CONNECTED) {
            set_label(guider_ui.weather_screen_label_2, act, "天气：wait wifi");
        }
        break;
    }
}

bool ui_weather_get_summary(char *buf, size_t len)
{
    if (buf == NULL || len == 0) return false;

    switch (s_state) {
    case WS_OK:
        snprintf(buf, len, "%s %dC", s_city, (s_low + s_high) / 2);
        return true;

    case WS_LOADING:
        snprintf(buf, len, "loading...");
        return false;

    case WS_FAIL:
        snprintf(buf, len, "get failed");
        return false;

    default:
        snprintf(buf, len, "wait wifi");
        return false;
    }
}

void ui_weather_poll(void)
{
    lv_obj_t *act = lv_scr_act();

    if (guider_ui.weather_screen == NULL || act != guider_ui.weather_screen) {
        s_font_ready = false;
        return;
    }

    if (s_req == NULL) {
        s_req = xSemaphoreCreateBinary();
    }
    if (s_req != NULL && !s_task_created) {

        xTaskCreatePinnedToCore(weather_task, "weather", 6144, NULL, 3, NULL, 0);
        s_task_created = true;
        ESP_LOGI(TAG, "worker created");
    }

    if (s_state == WS_IDLE && s_req != NULL) {
        if (ui_net_state() != UI_NET_CONNECTED) {
            static bool warned = false;
            if (!warned) {
                warned = true;
                ESP_LOGW(TAG, "waiting for wifi connected before fetching");
            }
        } else {
            s_state = WS_LOADING;
            xSemaphoreGive(s_req);
            ESP_LOGI(TAG, "first fetch requested");
        }
    }

    static bool once = false;
    if (!once) {
        once = true;
        ESP_LOGI(TAG, "poll running on weather_screen, state=%d, free_heap=%u",
                 (int)s_state, (unsigned)esp_get_free_heap_size());
    }

    update_labels(act);
}

void ui_weather_refresh(void)
{
    if (s_req == NULL) return;
    s_state = WS_LOADING;
    xSemaphoreGive(s_req);
    ESP_LOGI(TAG, "refresh requested");
}
