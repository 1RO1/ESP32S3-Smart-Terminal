#include "ui_internal.h"

#include "SD_card.h"
#include "novel_progress.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static const char *TAG = "ui_novel";

extern FILE *fp;
extern char  display_buf[1200];
extern long  g_file_offset;

#define NOVEL_MAX 32

static char s_paths[NOVEL_MAX][512];
static int  s_count = 0;

static lv_point_t s_press_pt;

static lv_obj_t *s_novel_scr  = NULL;
static lv_obj_t *s_novel_list = NULL;

static bool s_list_filled = false;
static bool s_disp_bound  = false;
static char s_current_path[512] = {0};

static void show_page(void)
{
    if (guider_ui.novel_display_label_1 == NULL ||
        !lv_obj_is_valid(guider_ui.novel_display_label_1)) {
        ESP_LOGW(TAG, "display label not ready");
        return;
    }

    lv_obj_add_flag(guider_ui.novel_display_label_1, LV_OBJ_FLAG_GESTURE_BUBBLE);

    lv_obj_set_style_text_font(guider_ui.novel_display_label_1, &songti_font_16, 0);
    lv_label_set_text(guider_ui.novel_display_label_1, display_buf);
    lv_obj_scroll_to_y(guider_ui.novel_display_label_1, 0, LV_ANIM_OFF);
}

static void display_clicked(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    if (fp == NULL) {
        ESP_LOGW(TAG, "no file opened");
        return;
    }

    lv_point_t p = { 120, 0 };
    lv_indev_t *indev = lv_indev_get_act();
    if (indev != NULL) {
        lv_indev_get_point(indev, &p);
    }

    esp_err_t ret = (p.x < 120) ? novel_prev_page() : novel_next_page();
    ESP_LOGI(TAG, "turn page x=%d ret=%d", (int)p.x, (int)ret);
    show_page();

    if (ret == ESP_OK && s_current_path[0] != '\0') {
        novel_progress_save(s_current_path, g_file_offset);
    }
}

static void item_pressed(lv_event_t *e)
{
    lv_indev_t *i = lv_indev_get_act();
    if (i != NULL) {
        lv_indev_get_point(i, &s_press_pt);
    }
}

static void item_clicked(lv_event_t *e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);

    lv_indev_t *i = lv_indev_get_act();
    if (i != NULL) {
        lv_point_t p;
        lv_indev_get_point(i, &p);
        if (LV_ABS(p.x - s_press_pt.x) > 20 || LV_ABS(p.y - s_press_pt.y) > 20) {
            ESP_LOGI(TAG, "swipe detected, ignore click");
            return;
        }
    }

    if (lv_scr_act() != guider_ui.novel_list) {
        ESP_LOGW(TAG, "screen already changing, ignore click");
        return;
    }

    ESP_LOGI(TAG, "item clicked idx=%d", idx);
    if (idx < 0 || idx >= s_count) return;

    if (fp != NULL) {
        fclose(fp);
        fp = NULL;
    }
    strncpy(s_current_path, s_paths[idx], sizeof(s_current_path) - 1);
    s_current_path[sizeof(s_current_path) - 1] = '\0';

    fp = fopen(s_paths[idx], "r");
    if (fp == NULL) {
        ESP_LOGE(TAG, "open failed: %s", s_paths[idx]);
        return;
    }

    long saved_off = 0;
    if (novel_progress_load(s_paths[idx], &saved_off) == ESP_OK && saved_off > 0) {
        g_file_offset = saved_off;
        ESP_LOGI(TAG, "resume from offset %ld", saved_off);
        if (novel_read_at_offset(g_file_offset) != ESP_OK) {

            g_file_offset = 0;
            novel_read_at_offset(0);
        }
    } else {
        g_file_offset = 0;
        display_buf[0] = '\0';
        novel_read_at_offset(0);
    }
    ESP_LOGI(TAG, "open: %s", s_paths[idx]);

    ui_load_scr_animation(&guider_ui,
                          &guider_ui.novel_display, guider_ui.novel_display_del,
                          &guider_ui.novel_list_del, setup_scr_novel_display,
                          LV_SCR_LOAD_ANIM_MOVE_LEFT, 200, 0, false, true);
}

static void list_fill(void)
{
    lv_obj_t *lst = guider_ui.novel_list_list_1;
    if (lst == NULL || !lv_obj_is_valid(lst)) {
        ESP_LOGW(TAG, "list widget not ready");
        return;
    }

    lv_obj_clean(lst);
    s_count = 0;

    const sd_file_list_t *list = NULL;
    int st = ui_storage_fetch(ST_JOB_NOVEL, &list);
    if (st == 0) return;
    int n = (st == 2) ? -1 : ((list != NULL) ? list->count : -1);

    if (n <= 0) {
        lv_obj_t *txt = lv_list_add_text(lst, "No novels");
        if (txt) lv_obj_set_style_text_font(txt, &songti_font_16, 0);
        return;
    }

    for (int i = 0; i < n && i < NOVEL_MAX; i++) {
        strncpy(s_paths[i], list->files[i].full_path, sizeof(s_paths[i]) - 1);
        s_paths[i][sizeof(s_paths[i]) - 1] = '\0';

        lv_obj_t *btn = lv_list_add_btn(lst, NULL, list->files[i].name);
        if (btn == NULL) {
            ESP_LOGW(TAG, "add_btn failed at %d", i);
            continue;
        }
        lv_obj_set_style_text_font(btn, &songti_font_16, 0);
        lv_obj_add_event_cb(btn, item_pressed, LV_EVENT_PRESSED, NULL);
        lv_obj_add_event_cb(btn, item_clicked, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        s_count++;
    }
    ESP_LOGI(TAG, "list filled: %d", s_count);
}

void ui_novel_capture_page(void)
{
    s_novel_scr  = guider_ui.novel_list;
    s_novel_list = guider_ui.novel_list_list_1;
    s_list_filled = false;
    ESP_LOGI(TAG, "capture novel page: scr=%p list=%p",
             (void *)s_novel_scr, (void *)s_novel_list);
}

void ui_novel_close_file(void)
{
    if (fp != NULL) {
        fclose(fp);
        fp = NULL;
        ESP_LOGI(TAG, "novel file closed for sleep");
    }
    s_current_path[0] = '\0';
}

void ui_novel_poll(void)
{
    lv_obj_t *act = lv_scr_act();

    if (ui_page_identify(act) == PAGE_NOVEL_LIST) {
        lv_obj_t *lst = ui_page_find_list(act);

        if (lst != NULL && (!s_list_filled || lv_obj_get_child_cnt(lst) == 0)) {
            ESP_LOGI(TAG, "enter novel_list, filling ...");
            list_fill();
            s_list_filled = true;
        }
    } else {
        s_list_filled = false;
    }

    if (guider_ui.novel_display != NULL && act == guider_ui.novel_display) {
        if (!s_disp_bound) {

            lv_obj_add_event_cb(guider_ui.novel_display, display_clicked,
                                LV_EVENT_CLICKED, NULL);
            show_page();
            s_disp_bound = true;
            ESP_LOGI(TAG, "enter novel_display, bound");
        }
    } else {
        s_disp_bound = false;
    }
}
