#include "lvgl.h"
#include "gui_guider.h"
#include "custom.h"
#include "lv_port_min.h"
#include "st7789_driver.h"
#include "app_ui.h"
#include "ui_internal.h"

#include "esp_log.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "esp_system.h"
#include "esp_sleep.h"
#include "esp_ota_ops.h"
#include "esp_app_desc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "APP";

volatile uint32_t g_ui_handler_us = 0;

lv_ui guider_ui;

static void ui_task(void *arg)
{
    (void)arg;

    lv_port_min_init();

    st7789_lcd_backlight(true);

    setup_ui(&guider_ui);

    app_ui_init();

    int64_t hsum = 0;
    int hcnt = 0;

    while (1) {

        uint32_t fc_before = g_lv_flush_count;
        int64_t h0 = esp_timer_get_time();
        lv_timer_handler();
        int64_t hdt = esp_timer_get_time() - h0;
        if (g_lv_flush_count != fc_before) {
            hsum += hdt;
            if (++hcnt >= 20) {
                g_ui_handler_us = (uint32_t)(hsum / 20);
                hsum = 0;
                hcnt = 0;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "app_main start");

    lv_port_prealloc_draw_buf();

    esp_sleep_wakeup_cause_t wc = esp_sleep_get_wakeup_cause();
    if (wc == ESP_SLEEP_WAKEUP_EXT0) {
        ESP_LOGW(TAG, "deep sleep wake by EXT0 (KEY_OK) -- key wake works");
    } else if (wc != ESP_SLEEP_WAKEUP_UNDEFINED) {
        ESP_LOGW(TAG, "wakeup cause = %d", (int)wc);
    }

    esp_ota_img_states_t st;
    const esp_partition_t *rp0 = esp_ota_get_running_partition();
    if (rp0 != NULL && esp_ota_get_state_partition(rp0, &st) == ESP_OK) {
        if (st == ESP_OTA_IMG_PENDING_VERIFY) {
            esp_err_t e = esp_ota_mark_app_valid_cancel_rollback();
            ESP_LOGW(TAG, "new firmware verified, rollback disabled (%s)", esp_err_to_name(e));
        }
    }

    esp_reset_reason_t rr = esp_reset_reason();
    ESP_LOGI(TAG, "reset reason = %d (%s)", (int)rr,
             (rr == ESP_RST_POWERON)   ? "POWERON" :
             (rr == ESP_RST_PANIC)     ? "PANIC/CRASH" :
             (rr == ESP_RST_TASK_WDT)  ? "TASK_WDT" :
             (rr == ESP_RST_INT_WDT)   ? "INT_WDT" :
             (rr == ESP_RST_SW)        ? "SOFTWARE" :
             (rr == ESP_RST_DEEPSLEEP) ? "DEEPSLEEP" : "OTHER");

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    xTaskCreatePinnedToCore(ui_task, "ui_task", 7168, NULL, 6, NULL, 1);
}
