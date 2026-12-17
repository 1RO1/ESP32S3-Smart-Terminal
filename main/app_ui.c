#include "app_ui.h"

#include "ui_internal.h"

#include "SD_card.h"
#include "rtc_time_service.h"
#include "esp_log.h"
#include <sys/time.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static const char *TAG = "app_ui";

static int month_index(const char *m)
{
    static const char *names[] = {"Jan","Feb","Mar","Apr","May","Jun",
                                  "Jul","Aug","Sep","Oct","Nov","Dec"};
    for (int i = 0; i < 12; i++) {
        if (strncmp(m, names[i], 3) == 0) return i;
    }
    return 0;
}

static time_t build_timestamp(void)
{
    char mon[8] = {0};
    int day = 1, year = 2024, hour = 0, min = 0, sec = 0;
    if (sscanf(__DATE__, "%3s %d %d", mon, &day, &year) != 3) return 0;
    if (sscanf(__TIME__, "%d:%d:%d", &hour, &min, &sec) != 3) return 0;

    struct tm t;
    memset(&t, 0, sizeof(t));
    t.tm_year = year - 1900;
    t.tm_mon  = month_index(mon);
    t.tm_mday = day;
    t.tm_hour = hour;
    t.tm_min  = min;
    t.tm_sec  = sec;
    return mktime(&t);
}

static bool system_time_set_to(time_t ts)
{
    if (ts <= 0) return false;
    struct timeval tv;
    tv.tv_sec  = ts;
    tv.tv_usec = 0;
    settimeofday(&tv, NULL);
    return true;
}

void app_ui_init(void)
{

    esp_err_t sd = SD_card_init();
    if (sd == ESP_OK) {
        ESP_LOGI(TAG, "SD card mounted");
    } else {
        ESP_LOGW(TAG, "SD card init failed: %s", esp_err_to_name(sd));
    }

    esp_err_t rtc = rtc_time_service_init_shared_i2c();
    if (rtc == ESP_OK) {
        if (rtc_time_service_boot_sync_system_from_rtc() == ESP_OK) {
            ESP_LOGI(TAG, "system time synced from RTC");
        } else {
            ESP_LOGW(TAG, "rtc boot sync failed");
        }
    } else {
        ESP_LOGW(TAG, "rtc init failed: %s", esp_err_to_name(rtc));
    }

    {
        time_t now = time(NULL);
        time_t build_ts = build_timestamp();
        struct tm t;
        localtime_r(&now, &t);

        if (build_ts > 0 && now < build_ts - 86400) {
            ESP_LOGW(TAG, "RTC invalid (%04d-%02d-%02d %02d:%02d), using build time",
                     t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
                     t.tm_hour, t.tm_min);
            if (system_time_set_to(build_ts)) {
                rtc_time_service_sync_rtc_from_system();
                time_t after = time(NULL);
                struct tm a2;
                localtime_r(&after, &a2);
                ESP_LOGI(TAG, "time set to %04d-%02d-%02d %02d:%02d, written to RTC",
                         a2.tm_year + 1900, a2.tm_mon + 1, a2.tm_mday,
                         a2.tm_hour, a2.tm_min);
            }
        } else {
            ESP_LOGI(TAG, "RTC time ok: %04d-%02d-%02d %02d:%02d",
                     t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
                     t.tm_hour, t.tm_min);
        }
    }

    ui_clock_start();

    ui_bind_start();

    if (sd == ESP_OK && sd_scan_target_dir(UI_NOVEL_DIR, ".txt") == ESP_OK) {
        sd_file_list_t *l = sd_get_file_list();
        ESP_LOGI(TAG, "self-check: %s has %d .txt", UI_NOVEL_DIR,
                 (l != NULL) ? l->count : -1);
    }
}
