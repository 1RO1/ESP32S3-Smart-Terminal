#include "ui_internal.h"

#include "SD_card.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_app_desc.h"
#include "esp_system.h"
#include "esp_timer.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static const char *TAG = "ui_ota";

#define OTA_DIR      "/sdcard/firmware"
#define OTA_MAX      16
#define CHUNK_SIZE   4096

static volatile int s_wstate = 0;
static volatile int s_pct    = 0;
static char  s_paths[OTA_MAX][512];
static int   s_count = 0;
static TaskHandle_t s_task = NULL;

static lv_obj_t *s_switch_btn = NULL;
static char      s_switch_msg[64] = {0};
static int64_t   s_switch_msg_us = 0;

static char s_fw_name[48] = {0};

void ui_fw_name_set(const char *name)
{
    if (name == NULL) { s_fw_name[0] = '\0'; return; }

    const char *slash = strrchr(name, '/');
    snprintf(s_fw_name, sizeof(s_fw_name), "%s", (slash != NULL) ? slash + 1 : name);
}

const char *ui_fw_name_get(void)
{
    return s_fw_name;
}

static lv_obj_t *s_list = NULL;
static lv_obj_t *s_prog = NULL;
static bool      s_filled = false;

static void ota_write_task(void *arg)
{
    char *path = (char *)arg;
    uint8_t *buf = NULL;
    FILE *f = NULL;
    esp_ota_handle_t handle = 0;
    bool begun = false;

    ESP_LOGI(TAG, "write start: %s", path);
    s_wstate = 1;
    s_pct = 0;

    const esp_partition_t *upd = esp_ota_get_next_update_partition(NULL);
    if (upd == NULL) {
        ESP_LOGE(TAG, "no update partition");
        goto fail;
    }
    ESP_LOGI(TAG, "target: %s @0x%x size %u KB",
             upd->label, (unsigned)upd->address, (unsigned)(upd->size / 1024));

    f = fopen(path, "rb");
    if (f == NULL) { ESP_LOGE(TAG, "open failed"); goto fail; }

    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (fsize <= 0 || (uint32_t)fsize > upd->size) {
        ESP_LOGE(TAG, "bad size %ld (partition %u)", fsize, (unsigned)upd->size);
        goto fail;
    }

    buf = (uint8_t *)malloc(CHUNK_SIZE);
    if (buf == NULL) { ESP_LOGE(TAG, "no mem"); goto fail; }

    esp_err_t err = esp_ota_begin(upd, OTA_WITH_SEQUENTIAL_WRITES, &handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_ota_begin: %s", esp_err_to_name(err));
        goto fail;
    }
    begun = true;

    long written = 0;
    while (written < fsize) {
        size_t n = fread(buf, 1, CHUNK_SIZE, f);
        if (n == 0) break;
        err = esp_ota_write(handle, buf, n);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "esp_ota_write: %s", esp_err_to_name(err));
            goto fail;
        }
        written += (long)n;
        s_pct = (int)(written * 100 / fsize);
    }

    err = esp_ota_end(handle);
    begun = false;
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_ota_end: %s", esp_err_to_name(err));
        goto fail;
    }

    fclose(f);
    free(buf);
    s_pct = 100;
    s_wstate = 2;
    ui_fw_name_set(path);
    ESP_LOGI(TAG, "image written to %s, waiting for user to switch", upd->label);
    s_task = NULL;
    vTaskDelete(NULL);

fail:
    if (begun) esp_ota_abort(handle);
    if (buf) free(buf);
    if (f) fclose(f);
    s_wstate = 3;
    ESP_LOGE(TAG, "write failed (running firmware untouched)");
    s_task = NULL;
    vTaskDelete(NULL);
}

static bool standby_has_valid_app(const esp_partition_t *p)
{
    if (p == NULL) return false;
    esp_app_desc_t desc;
    return (esp_ota_get_partition_description(p, &desc) == ESP_OK);
}

static void show_switch_result(const char *text)
{
    snprintf(s_switch_msg, sizeof(s_switch_msg), "%.40s", text);
    s_switch_msg_us = esp_timer_get_time();
}

static void switch_boot_partition(void)
{
    const esp_partition_t *run = esp_ota_get_running_partition();
    const esp_partition_t *upd = esp_ota_get_next_update_partition(NULL);

    if (upd == NULL) {
        ESP_LOGE(TAG, "no standby partition");
        show_switch_result("切换失败: 没有备用分区");
        return;
    }

    bool valid = standby_has_valid_app(upd);
    if (!valid) {
        ESP_LOGW(TAG, "%s has no valid app, refuse to switch", upd->label);
        show_switch_result("切换失败: 备用分区没有有效固件");
        return;
    }

    esp_err_t err = esp_ota_set_boot_partition(upd);
    ESP_LOGI(TAG, "esp_ota_set_boot_partition(%s) -> %s",
             upd->label, esp_err_to_name(err));
    if (err != ESP_OK) {
        char m[64];
        snprintf(m, sizeof(m), "切换失败: %s", esp_err_to_name(err));
        show_switch_result(m);
        return;
    }

    ESP_LOGI(TAG, "switch %s -> %s, rebooting", (run != NULL) ? run->label : "?",
             upd->label);

    show_switch_result("切换成功，正在重启...");

    vTaskDelay(pdMS_TO_TICKS(500));
    esp_restart();
}

static void switch_clicked(lv_event_t *e)
{
    (void)e;
    switch_boot_partition();
}

static void item_clicked(lv_event_t *e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    if (idx < 0 || idx >= s_count) return;
    if (s_wstate == 1) { ESP_LOGW(TAG, "busy"); return; }
    if (s_task != NULL) { ESP_LOGW(TAG, "task alive"); return; }

    ESP_LOGI(TAG, "chosen: %s", s_paths[idx]);
    s_wstate = 1;
    s_pct = 0;
    if (xTaskCreatePinnedToCore(ota_write_task, "ota", 8192, s_paths[idx], 5, &s_task, 0) != pdPASS) {
        ESP_LOGE(TAG, "task create failed");
        s_task = NULL;
        s_wstate = 3;
    }
}

static void list_fill(lv_obj_t *lst)
{
    lv_obj_clean(lst);
    s_count = 0;

    const sd_file_list_t *list = NULL;
    int st = ui_storage_fetch(ST_JOB_FIRMWARE, &list);
    if (st == 0) return;
    int n = (st == 2) ? -1 : ((list != NULL) ? list->count : -1);

    if (n <= 0) {
        lv_obj_t *t = lv_list_add_text(lst, "no firmware");
        if (t) lv_obj_set_style_text_font(t, &songti_font_16, 0);
        return;
    }

    for (int i = 0; i < n && i < OTA_MAX; i++) {
        strncpy(s_paths[i], list->files[i].full_path, sizeof(s_paths[i]) - 1);
        s_paths[i][sizeof(s_paths[i]) - 1] = '\0';

        lv_obj_t *btn = lv_list_add_btn(lst, NULL, list->files[i].name);
        if (btn == NULL) continue;
        lv_obj_set_style_text_font(btn, &songti_font_16, 0);
        lv_obj_add_event_cb(btn, item_clicked, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        s_count++;
    }
}

static void poll_local_ota(lv_obj_t *act)
{
    if (s_prog == NULL || !lv_obj_is_valid(s_prog) || lv_obj_get_parent(s_prog) != act) {
        s_prog = lv_label_create(act);
        lv_obj_set_pos(s_prog, 4, 42);
        lv_obj_set_size(s_prog, 232, 36);
        lv_obj_set_style_text_color(s_prog, lv_color_hex(0x000000), 0);
        lv_obj_set_style_text_font(s_prog, &songti_font_16, 0);
        lv_label_set_text(s_prog, "");

        s_list = lv_list_create(act);
        lv_obj_set_pos(s_list, 4, 82);
        lv_obj_set_size(s_list, 232, 196);
        s_filled = false;
        }

    if (s_list != NULL && lv_obj_is_valid(s_list) &&
        (!s_filled || lv_obj_get_child_cnt(s_list) == 0)) {
        list_fill(s_list);
        s_filled = true;
    }

    if (s_prog == NULL || !lv_obj_is_valid(s_prog)) return;
    char buf[96];
    switch (s_wstate) {
    case 1: snprintf(buf, sizeof(buf), "写入中 %d%%（不要断电）", s_pct); break;
    case 2: snprintf(buf, sizeof(buf), "下载好了\n请前往「切换分区」进行更新"); break;
    case 3: snprintf(buf, sizeof(buf), "写入失败（原固件未受影响）"); break;
    default: buf[0] = '\0'; break;
    }
    const char *cur = lv_label_get_text(s_prog);
    if (cur == NULL || strcmp(cur, buf) != 0) lv_label_set_text(s_prog, buf);
}

static void poll_ota_change(lv_obj_t *act)
{
    const esp_partition_t *run = esp_ota_get_running_partition();
    const esp_partition_t *upd = esp_ota_get_next_update_partition(NULL);

    char buf[96];

    esp_app_desc_t sd;
    bool has_app = (upd != NULL) &&
                   (esp_ota_get_partition_description(upd, &sd) == ESP_OK);

    if (guider_ui.ota_change_label_2 != NULL &&
        lv_obj_get_parent(guider_ui.ota_change_label_2) == act) {
        snprintf(buf, sizeof(buf), "当前分区   :    %s",
                 (run != NULL) ? run->label : "?");
        if (strcmp(lv_label_get_text(guider_ui.ota_change_label_2), buf) != 0)
            lv_label_set_text(guider_ui.ota_change_label_2, buf);
    }

    if (guider_ui.ota_change_label_3 != NULL &&
        lv_obj_get_parent(guider_ui.ota_change_label_3) == act) {
        snprintf(buf, sizeof(buf), "可选分区   :    %s%s",
                 (upd != NULL) ? upd->label : "?",
                 has_app ? "" : " (空)");
        if (strcmp(lv_label_get_text(guider_ui.ota_change_label_3), buf) != 0)
            lv_label_set_text(guider_ui.ota_change_label_3, buf);
    }

    if (guider_ui.ota_change_label_4 != NULL &&
        lv_obj_get_parent(guider_ui.ota_change_label_4) == act) {

        bool show_msg = (s_switch_msg[0] != '\0') &&
                        ((esp_timer_get_time() - s_switch_msg_us) < 3000000LL);

        if (show_msg) {
            snprintf(buf, sizeof(buf), "%s", s_switch_msg);
            lv_obj_set_style_text_color(guider_ui.ota_change_label_4,
                                        lv_color_hex(0xD32F2F), 0);
        } else if (!has_app) {
            snprintf(buf, sizeof(buf), "备份区:无固件");
            lv_obj_set_style_text_color(guider_ui.ota_change_label_4,
                                        lv_color_hex(0x666666), 0);
        } else {

            const char *nm = ui_fw_name_get();
            if (nm != NULL && nm[0] != '\0') {
                snprintf(buf, sizeof(buf), "备份区:%.18s", nm);
            } else {
                snprintf(buf, sizeof(buf), "备份区:%.14s.bin", sd.project_name);
            }
            lv_obj_set_style_text_color(guider_ui.ota_change_label_4,
                                        lv_color_hex(0x000000), 0);
        }

        lv_obj_set_style_text_font(guider_ui.ota_change_label_4, &songti_font_16, 0);
        if (strcmp(lv_label_get_text(guider_ui.ota_change_label_4), buf) != 0)
            lv_label_set_text(guider_ui.ota_change_label_4, buf);
    }

    if (guider_ui.ota_change_btn_1 != NULL &&
        lv_obj_is_valid(guider_ui.ota_change_btn_1) &&
        lv_obj_get_parent(guider_ui.ota_change_btn_1) == act &&
        s_switch_btn != guider_ui.ota_change_btn_1) {

        lv_obj_add_event_cb(guider_ui.ota_change_btn_1, switch_clicked, LV_EVENT_CLICKED, NULL);
        s_switch_btn = guider_ui.ota_change_btn_1;

        s_switch_msg[0] = '\0';
    }
}

bool ui_ota_is_busy(void)
{
    return (s_wstate == 1);
}

void ui_ota_poll(void)
{
    lv_obj_t *act = lv_scr_act();
    ui_page_t page = ui_page_identify(act);

    if (page == PAGE_LOCAL_OTA) {
        poll_local_ota(act);
    } else {
        s_prog = NULL;
        s_list = NULL;
    }

    if (page == PAGE_OTA_CHANGE) {
        poll_ota_change(act);
    } else {
        s_switch_btn = NULL;
    }
}
