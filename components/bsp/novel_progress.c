#include "novel_progress.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_crc.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "PROGRESS";

#define NVS_NAMESPACE  "novel_prog"

static void filepath_to_nvs_key(const char *filepath, char *key_out, size_t key_size)
{

    uint32_t hash = esp_crc32_le(0, (const uint8_t *)filepath, strlen(filepath));
    snprintf(key_out, key_size, "bk_%08lX", (unsigned long)hash);
}

esp_err_t novel_progress_save(const char *novel_path, long offset)
{

    char key[16] = {0};
    filepath_to_nvs_key(novel_path, key, sizeof(key));

    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS打开失败: %s", esp_err_to_name(err));
        return err;
    }

    err = nvs_set_i32(handle, key, (int32_t)offset);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }

    nvs_close(handle);

    if (err == ESP_OK) {
        ESP_LOGI(TAG, "✅ 保存进度: \"%s\" key[%s] offset=%ld", novel_path, key, offset);
    } else {
        ESP_LOGE(TAG, "保存进度失败: %s", esp_err_to_name(err));
    }
    return err;
}

esp_err_t novel_progress_load(const char *novel_path, long *offset)
{

    char key[16] = {0};
    filepath_to_nvs_key(novel_path, key, sizeof(key));

    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        *offset = 0;
        ESP_LOGW(TAG, "NVS打开失败，从头开始阅读");
        return err;
    }

    int32_t stored_offset = 0;
    err = nvs_get_i32(handle, key, &stored_offset);

    if (err == ESP_ERR_NVS_NOT_FOUND) {

        *offset = 0;
        ESP_LOGI(TAG, "📖 首次阅读: \"%s\"，从头开始", novel_path);
    } else if (err == ESP_OK) {
        *offset = (long)stored_offset;
        ESP_LOGI(TAG, "📖 恢复进度: \"%s\" key[%s] offset=%ld", novel_path, key, *offset);
    } else {
        *offset = 0;
        ESP_LOGE(TAG, "读取进度失败: %s", esp_err_to_name(err));
    }

    nvs_close(handle);
    return err;
}
