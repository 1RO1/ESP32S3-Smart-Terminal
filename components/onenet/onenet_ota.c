#include "onenet_ota.h"
#include "onenet_token.h"

#include "esp_log.h"
#include "esp_http_client.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_app_desc.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "cJSON.h"

#include "esp_rom_md5.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static const char *TAG = "onenet";

#define HTTP_BUF_SIZE   4096
#define CHUNK_SIZE      4096
#define TOKEN_LEN       300
#define URL_LEN         320
#define RESP_LEN        512
#define WORKER_STACK    8192

static volatile onenet_state_t s_state = ONENET_IDLE;
static volatile onenet_err_t   s_err   = ONENET_ERR_NONE;
static volatile int            s_progress = 0;
static volatile bool           s_busy = false;

static int  s_tid    = 0;
static int  s_size   = 0;
static int  s_task_status = 0;
static char s_target[40] = {0};
static char s_msg[64]    = "等待操作";
static char s_last_resp[RESP_LEN + 1] = {0};
static char s_md5[33] = {0};
static bool s_resp_truncated = false;

static void set_status(onenet_state_t st, onenet_err_t er, const char *msg)
{
    s_state = st;
    s_err   = er;
    if (msg != NULL) {
        strncpy(s_msg, msg, sizeof(s_msg) - 1);
        s_msg[sizeof(s_msg) - 1] = '\0';
    }
}

static void get_app_version(char *out, size_t len)
{
    const esp_app_desc_t *d = esp_app_get_description();
    if (d != NULL) {
        strncpy(out, d->version, len - 1);
        out[len - 1] = '\0';
    } else {
        strncpy(out, "1.0.0", len - 1);
        out[len - 1] = '\0';
    }
}

static void make_token(char *token, size_t len)
{

    memset(token, 0, len);

    dev_token_generate(token, SIG_METHOD_SHA256, ONENET_TOKEN_EXP,
                       ONENET_PRODUCT_ID, NULL, ONENET_ACCESS_KEY);
}

static esp_err_t http_evt(esp_http_client_event_t *e)
{
    if (e->event_id == HTTP_EVENT_ON_DATA && e->data_len > 0) {
        size_t cur = strlen(s_last_resp);
        size_t n   = (size_t)e->data_len;

        if (cur + n > RESP_LEN) {
            s_resp_truncated = true;
            n = RESP_LEN - cur;
        }
        if (n > 0) {
            memcpy(s_last_resp + cur, e->data, n);
            s_last_resp[cur + n] = '\0';
        }
    }
    return ESP_OK;
}

static void report_status(int tid, int step)
{
    if (tid <= 0) return;

    char url[URL_LEN];
    snprintf(url, sizeof(url), "http://%s/fuse-ota/%s/%s/%d/status",
             ONENET_API_HOST, ONENET_PRODUCT_ID, ONENET_DEVICE_NAME, tid);

    char token[TOKEN_LEN];
    make_token(token, sizeof(token));

    char body[32];
    snprintf(body, sizeof(body), "{\"step\":%d}", step);

    esp_http_client_config_t cfg = {
        .url         = url,
        .timeout_ms  = ONENET_HTTP_TIMEOUT_MS,
        .buffer_size = HTTP_BUF_SIZE,
    };
    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    if (c == NULL) return;

    esp_http_client_set_method(c, HTTP_METHOD_POST);
    esp_http_client_set_header(c, "Content-Type", "application/json");
    esp_http_client_set_header(c, "Authorization", token);
    esp_http_client_set_post_field(c, body, strlen(body));

    esp_err_t r = esp_http_client_perform(c);
    if (r != ESP_OK) {
        ESP_LOGW(TAG, "status(tid=%d,step=%d) failed: %s", tid, step, esp_err_to_name(r));
    }
    esp_http_client_cleanup(c);
}

static int do_check(int *out_tid, char *out_target, size_t target_len, int *out_size)
{
    char ver[40];
    get_app_version(ver, sizeof(ver));

    char url[URL_LEN];
    snprintf(url, sizeof(url),
             "http://%s/fuse-ota/%s/%s/check?type=%d&version=%s",
             ONENET_API_HOST, ONENET_PRODUCT_ID, ONENET_DEVICE_NAME,
             ONENET_OTA_TYPE, ver);

    char token[TOKEN_LEN];
    make_token(token, sizeof(token));

    s_last_resp[0] = '\0';
    s_resp_truncated = false;

    esp_http_client_config_t cfg = {
        .url           = url,
        .timeout_ms    = ONENET_HTTP_TIMEOUT_MS,
        .buffer_size   = HTTP_BUF_SIZE,
        .event_handler = http_evt,
    };
    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    if (c == NULL) {
        set_status(ONENET_FAIL, ONENET_ERR_INTERNAL, "HTTP 初始化失败");
        return 2;
    }

    esp_http_client_set_method(c, HTTP_METHOD_GET);
    esp_http_client_set_header(c, "Content-Type", "application/json");
    esp_http_client_set_header(c, "Authorization", token);

    esp_err_t r = esp_http_client_perform(c);
    int http_code = esp_http_client_get_status_code(c);
    esp_http_client_cleanup(c);

    if (r != ESP_OK) {
        set_status(ONENET_FAIL, ONENET_ERR_NET, "连接失败(网络/超时)");
        return 2;
    }
    if (http_code != 200) {
        char m[48];
        snprintf(m, sizeof(m), "HTTP %d", http_code);
        set_status(ONENET_FAIL, ONENET_ERR_NET, m);
        return 2;
    }
    if (s_resp_truncated) {
        set_status(ONENET_FAIL, ONENET_ERR_INTERNAL, "响应太长被截断");
        return 2;
    }

    cJSON *root = cJSON_Parse(s_last_resp);
    if (root == NULL) {
        set_status(ONENET_FAIL, ONENET_ERR_INTERNAL, "响应解析失败");
        return 2;
    }

    cJSON *code_js = cJSON_GetObjectItem(root, "code");
    int code = (code_js != NULL) ? (int)cJSON_GetNumberValue(code_js) : -1;

    if (code != 0) {
        ESP_LOGW(TAG, "check failed: code=%d resp=%s", code, s_last_resp);
    }

    if (code == 12012) {
        cJSON_Delete(root);
        set_status(ONENET_NO_UPDATE, ONENET_ERR_NO_TASK, "已是最新版本");
        return 1;
    }
    if (code != 0) {
        char m[48];
        if (code == 10001)      snprintf(m, sizeof(m), "设备不存在(code=10001)");
        else if (code == 10401) snprintf(m, sizeof(m), "鉴权失败(code=10401)");
        else                    snprintf(m, sizeof(m), "平台错误(code=%d)", code);
        set_status(ONENET_FAIL, ONENET_ERR_AUTH, m);
        cJSON_Delete(root);
        return 2;
    }

    cJSON *data      = cJSON_GetObjectItem(root, "data");
    cJSON *target_js = (data != NULL) ? cJSON_GetObjectItem(data, "target") : NULL;
    cJSON *tid_js    = (data != NULL) ? cJSON_GetObjectItem(data, "tid")    : NULL;
    cJSON *size_js   = (data != NULL) ? cJSON_GetObjectItem(data, "size")   : NULL;
    cJSON *st_js     = (data != NULL) ? cJSON_GetObjectItem(data, "status") : NULL;
    cJSON *md5_js    = (data != NULL) ? cJSON_GetObjectItem(data, "md5")    : NULL;

    if (target_js == NULL || tid_js == NULL) {
        cJSON_Delete(root);
        set_status(ONENET_NO_UPDATE, ONENET_ERR_NO_TASK, "已是最新版本");
        return 1;
    }

    const char *target = cJSON_GetStringValue(target_js);
    int tid  = (int)cJSON_GetNumberValue(tid_js);
    int size = (size_js != NULL) ? (int)cJSON_GetNumberValue(size_js) : 0;
    int tst  = (st_js   != NULL) ? (int)cJSON_GetNumberValue(st_js)   : 0;
    s_task_status = tst;

    const char *md5s = (md5_js != NULL) ? cJSON_GetStringValue(md5_js) : NULL;
    if (md5s != NULL) {
        snprintf(s_md5, sizeof(s_md5), "%s", md5s);
    } else {
        s_md5[0] = '\0';
    }

    if (out_tid    != NULL) *out_tid = tid;
    if (out_size   != NULL) *out_size = size;
    if (out_target != NULL) {
        snprintf(out_target, target_len, "%s", (target != NULL) ? target : "?");
    }

    cJSON_Delete(root);
    return 0;
}

static void check_task(void *arg)
{
    (void)arg;

    int rc = do_check(&s_tid, s_target, sizeof(s_target), &s_size);

    if (rc == 0) {
        char m[80];
        snprintf(m, sizeof(m), "发现新版本 %.20s", s_target);
        set_status(ONENET_READY, ONENET_ERR_NONE, m);

    } else {
        s_tid = 0;
        s_size = 0;
        s_target[0] = '\0';

    }

    s_busy = false;
    vTaskDelete(NULL);
}

typedef struct {
    bool                 begun;
    bool                 failed;
    esp_ota_handle_t     handle;
    const esp_partition_t *part;
    int                  total;
    int                  expected;
    md5_context_t        md5;
} dl_ctx_t;

static esp_err_t dl_evt(esp_http_client_event_t *e)
{
    dl_ctx_t *c = (dl_ctx_t *)e->user_data;
    if (c == NULL) return ESP_OK;

    switch (e->event_id) {
    case HTTP_EVENT_ON_DATA:
        if (e->data_len <= 0) break;

        if (!c->begun) {

            esp_err_t err = esp_ota_begin(c->part, OTA_WITH_SEQUENTIAL_WRITES, &c->handle);
            if (err != ESP_OK) {
                ESP_LOGE(TAG, "esp_ota_begin: %s", esp_err_to_name(err));
                c->failed = true;
                break;
            }
            c->begun = true;
            esp_rom_md5_init(&c->md5);
        }

        if (esp_ota_write(c->handle, e->data, e->data_len) != ESP_OK) {
            ESP_LOGE(TAG, "esp_ota_write failed");
            c->failed = true;
            break;
        }

        esp_rom_md5_update(&c->md5, e->data, (uint32_t)e->data_len);

        c->total += e->data_len;
        if (c->expected > 0) {
            s_progress = (int)((int64_t)c->total * 100 / c->expected);
        } else {
            s_progress = 50;
        }
        break;

    case HTTP_EVENT_ERROR:
        ESP_LOGE(TAG, "http error event");
        c->failed = true;
        break;

    default:
        break;
    }
    return ESP_OK;
}

static void download_task(void *arg)
{
    (void)arg;

    int tid = 0, size = 0;
    char target[40] = {0};
    int rc = do_check(&tid, target, sizeof(target), &size);

    if (rc != 0) {
        if (rc == 1) {
            set_status(ONENET_NO_UPDATE, ONENET_ERR_NO_TASK, "任务已失效，请重新检查");
        }
        s_busy = false;
        vTaskDelete(NULL);
        return;
    }

    s_tid  = tid;
    s_size = size;
    if (target[0] != '\0') {
        strncpy(s_target, target, sizeof(s_target) - 1);
        s_target[sizeof(s_target) - 1] = '\0';
    }

    const esp_partition_t *upd = esp_ota_get_next_update_partition(NULL);
    if (upd == NULL) {
        set_status(ONENET_FAIL, ONENET_ERR_FLASH, "没有备用分区");
        s_busy = false;
        vTaskDelete(NULL);
        return;
    }
    ESP_LOGI(TAG, "write %d bytes -> %s @0x%x", s_size, upd->label, (unsigned)upd->address);

    if (s_size > 0 && (uint32_t)s_size > upd->size) {
        set_status(ONENET_FAIL, ONENET_ERR_FLASH, "固件比分区大");
        s_busy = false;
        vTaskDelete(NULL);
        return;
    }

    char url[URL_LEN];
    snprintf(url, sizeof(url), "http://%s/fuse-ota/%s/%s/%d/download",
             ONENET_API_HOST, ONENET_PRODUCT_ID, ONENET_DEVICE_NAME, s_tid);

    char token[TOKEN_LEN];
    make_token(token, sizeof(token));

    dl_ctx_t ctx = {0};
    ctx.part     = upd;
    ctx.expected = s_size;

    esp_http_client_config_t cfg = {
        .url           = url,
        .timeout_ms    = ONENET_HTTP_TIMEOUT_MS,
        .buffer_size   = HTTP_BUF_SIZE,
        .event_handler = dl_evt,
        .user_data     = &ctx,
        .max_redirection_count = 5,
    };
    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    if (c == NULL) {
        set_status(ONENET_FAIL, ONENET_ERR_INTERNAL, "HTTP 初始化失败");
        goto done;
    }

    esp_http_client_set_method(c, HTTP_METHOD_GET);
    esp_http_client_set_header(c, "Authorization", token);

    esp_http_client_set_header(c, "Accept", "*/*");
    esp_http_client_set_header(c, "User-Agent", "ESP32S3-OTA");

    esp_err_t r = esp_http_client_perform(c);
    int http_code = esp_http_client_get_status_code(c);
    esp_http_client_cleanup(c);

    if (r != ESP_OK) {
        set_status(ONENET_FAIL, ONENET_ERR_NET, "下载连接失败");
        goto done;
    }
    if (http_code != 200) {
        char m[48];
        snprintf(m, sizeof(m), "下载失败 HTTP %d", http_code);
        set_status(ONENET_FAIL, ONENET_ERR_NET, m);
        goto done;
    }
    if (ctx.total == 0) {
        char m[64];
        if (s_task_status >= 3) {
            snprintf(m, sizeof(m), "任务已完成(status=%d),请重建任务", s_task_status);
        } else {
            snprintf(m, sizeof(m), "服务器返回空响应");
        }
        set_status(ONENET_FAIL, ONENET_ERR_NET, m);
        goto done;
    }
    if (ctx.failed || !ctx.begun) {
        if (ctx.begun) esp_ota_abort(ctx.handle);
        set_status(ONENET_FAIL, ONENET_ERR_FLASH, "写入失败");
        goto done;
    }

    if (s_size > 0 && ctx.total != s_size) {
        ESP_LOGE(TAG, "size mismatch: got %d, expected %d", ctx.total, s_size);
        esp_ota_abort(ctx.handle);
        char m[48];
        snprintf(m, sizeof(m), "大小不符(%d/%d)", ctx.total, s_size);
        set_status(ONENET_FAIL, ONENET_ERR_IMAGE, m);
        goto done;
    }

    if (s_md5[0] != '\0') {
        uint8_t digest[16];
        esp_rom_md5_final(digest, &ctx.md5);

        char hex[33];
        for (int i = 0; i < 16; i++) {
            snprintf(hex + i * 2, 3, "%02x", digest[i]);
        }

        if (strcasecmp(hex, s_md5) != 0) {
            ESP_LOGE(TAG, "md5 mismatch: got %s, expect %s", hex, s_md5);
            char m[80];
            snprintf(m, sizeof(m), "MD5校验失败(固件损坏)");
            esp_ota_abort(ctx.handle);
            set_status(ONENET_FAIL, ONENET_ERR_IMAGE, m);
            goto done;
        }
        ESP_LOGI(TAG, "md5 ok: %s", hex);
    }

    esp_err_t err = esp_ota_end(ctx.handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_ota_end: %s", esp_err_to_name(err));
        set_status(ONENET_FAIL, ONENET_ERR_IMAGE, "固件校验失败");
        goto done;
    }

    {
        esp_app_desc_t desc;
        esp_err_t derr = esp_ota_get_partition_description(upd, &desc);
        if (derr == ESP_OK) {
            ESP_LOGI(TAG, "image in %s: %s v%s",
                     upd->label, desc.project_name, desc.version);
        } else {
            ESP_LOGW(TAG, "cannot read image desc: %s", esp_err_to_name(derr));
        }

    }

    ESP_LOGI(TAG, "written to %s (%d bytes)", upd->label, ctx.total);

    s_progress = 100;

    set_status(ONENET_DONE, ONENET_ERR_NONE, "已下载至备用区");
    report_status(s_tid, 100);

done:
    s_busy = false;
    vTaskDelete(NULL);
}

esp_err_t onenet_ota_check_start(void)
{
    if (s_busy) {
        ESP_LOGW(TAG, "busy, ignore check");
        return ESP_ERR_INVALID_STATE;
    }
    s_busy = true;
    s_tid = 0;
    s_size = 0;
    s_target[0] = '\0';
    s_last_resp[0] = '\0';
    set_status(ONENET_CHECKING, ONENET_ERR_NONE, "正在检查更新");

    if (xTaskCreatePinnedToCore(check_task, "onenet_chk", WORKER_STACK, NULL, 4, NULL, 0) != pdPASS) {
        s_busy = false;
        set_status(ONENET_FAIL, ONENET_ERR_INTERNAL, "创建任务失败");
        return ESP_FAIL;
    }
    return ESP_OK;
}

esp_err_t onenet_ota_download_start(void)
{
    if (s_busy) {
        ESP_LOGW(TAG, "busy, ignore download");
        return ESP_ERR_INVALID_STATE;
    }
    if (s_state != ONENET_READY && s_state != ONENET_FAIL) {
        ESP_LOGW(TAG, "not ready (state=%d)", (int)s_state);
        return ESP_ERR_INVALID_STATE;
    }
    s_busy = true;
    s_progress = 0;
    set_status(ONENET_DOWNLOADING, ONENET_ERR_NONE, "正在下载");

    if (xTaskCreatePinnedToCore(download_task, "onenet_dl", WORKER_STACK, NULL, 4, NULL, 0) != pdPASS) {
        s_busy = false;
        set_status(ONENET_FAIL, ONENET_ERR_INTERNAL, "创建任务失败");
        return ESP_FAIL;
    }
    return ESP_OK;
}

onenet_state_t onenet_ota_state(void)    { return s_state; }
int            onenet_ota_progress(void) { return s_progress; }

const char *onenet_ota_target_version(void) { return s_target; }
const char *onenet_ota_message(void)        { return s_msg; }

void onenet_ota_reset(void)
{
    if (s_busy) return;
    s_tid = 0;
    s_size = 0;
    s_target[0] = '\0';
    s_progress = 0;
    set_status(ONENET_IDLE, ONENET_ERR_NONE, "等待操作");
}
