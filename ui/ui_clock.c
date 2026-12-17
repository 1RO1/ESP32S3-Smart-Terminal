#include "ui_internal.h"
#include "rtc_time_service.h"
#include "esp_log.h"
#include <time.h>
#include <stdio.h>
#include <string.h>

static void set_label_if_differs(lv_obj_t *label, const char *want)
{
    if (label == NULL || !lv_obj_is_valid(label)) return;
    if (!lv_obj_check_type(label, &lv_label_class)) return;

    lv_obj_t *cont = guider_ui.clock_screen_cont_2;
    if (cont == NULL || !lv_obj_is_valid(cont)) return;
    if (lv_obj_get_parent(label) != cont) return;
    if (lv_obj_get_screen(cont) != lv_scr_act()) return;

    const char *cur = lv_label_get_text(label);
    if (cur != NULL && strcmp(cur, want) == 0) return;

    lv_label_set_text(label, want);
}

static void clock_timer_cb(lv_timer_t *t)
{
    (void)t;

    time_t now = time(NULL);
    struct tm tm_now;
    localtime_r(&now, &tm_now);

    char want_time[8];
    snprintf(want_time, sizeof(want_time), "%02d:%02d",
             tm_now.tm_hour, tm_now.tm_min);

    char want_date[40];
    snprintf(want_date, sizeof(want_date), "%d\n%d/%d",
             tm_now.tm_year + 1900, tm_now.tm_mon + 1, tm_now.tm_mday);

    set_label_if_differs(guider_ui.clock_screen_label_time, want_time);
    set_label_if_differs(guider_ui.clock_screen_label_date, want_date);
}

void ui_clock_start(void)
{

    lv_timer_create(clock_timer_cb, 20, NULL);
}
