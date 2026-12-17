#include "ui_internal.h"

#include "esp_log.h"
#include <time.h>

static const char *TAG = "ui_calendar";

static bool s_updated = false;

void ui_nowadays_poll(void)
{
    lv_obj_t *act = lv_scr_act();

    if (guider_ui.nowadays != NULL && act == guider_ui.nowadays) {
        if (!s_updated && guider_ui.nowadays_calendar_1 != NULL &&
            lv_obj_is_valid(guider_ui.nowadays_calendar_1)) {

            time_t now = time(NULL);
            struct tm t;
            localtime_r(&now, &t);

            uint32_t y = (uint32_t)(t.tm_year + 1900);
            uint32_t m = (uint32_t)(t.tm_mon + 1);
            uint32_t d = (uint32_t)t.tm_mday;

            lv_calendar_set_today_date(guider_ui.nowadays_calendar_1, y, m, d);
            lv_calendar_set_showed_date(guider_ui.nowadays_calendar_1, y, m);

            s_updated = true;
            ESP_LOGI(TAG, "calendar set to %04u-%02u-%02u",
                     (unsigned)y, (unsigned)m, (unsigned)d);
        }
    } else {
        s_updated = false;
    }
}
