#include "ui_internal.h"

#include "esp_log.h"
#include "lv_100ask_2048.h"
#include "lv_100ask_snake.h"
#include "lv_100ask_memory_game.h"

#include <string.h>
#include <stdio.h>

static const char *TAG = "ui_game";

typedef enum {
    GAME_NONE = 0,
    GAME_2048,
    GAME_SNAKE,
    GAME_MEMORY,
} game_id_t;

static bool s_list_filled = false;

static lv_obj_t *s_my_scr    = NULL;
static lv_obj_t *s_game_obj  = NULL;
static lv_obj_t *s_score_lab = NULL;
static game_id_t s_current   = GAME_NONE;
static int       s_last_score = -1;
static int       s_mismatch_ms = 0;

static void update_score(void)
{
    if (s_score_lab == NULL || !lv_obj_is_valid(s_score_lab)) return;
    if (!lv_obj_check_type(s_score_lab, &lv_label_class)) return;
    if (lv_obj_get_parent(s_score_lab) != s_my_scr) return;

    char buf[32];
    int score = -1;

    if (s_current == GAME_2048 && s_game_obj != NULL) {
        score = (int)lv_100ask_2048_get_score(s_game_obj);
        snprintf(buf, sizeof(buf), "SCORE %d", score);
    } else if (s_current == GAME_SNAKE && s_game_obj != NULL) {
        score = (int)lv_100ask_snake_get_score(s_game_obj);
        snprintf(buf, sizeof(buf), "SCORE %d", score);
    } else {
        snprintf(buf, sizeof(buf), "memory");
    }

    if (score == s_last_score) return;
    s_last_score = score;
    lv_label_set_text(s_score_lab, buf);
}

static void back_clicked(lv_event_t *e)
{
    (void)e;
    ESP_LOGI(TAG, "back");

    ui_load_scr_animation(&guider_ui,
                          &guider_ui.game_list, guider_ui.game_list_del,
                          &guider_ui.game_display_del, setup_scr_game_list,
                          LV_SCR_LOAD_ANIM_MOVE_RIGHT, 200, 0, false, true);
    s_my_scr = NULL;
    s_game_obj = NULL;
    s_score_lab = NULL;
    s_current = GAME_NONE;
}

static void snake_gesture(lv_event_t *e)
{
    if (s_current != GAME_SNAKE || s_game_obj == NULL) return;
    lv_indev_t *i = lv_indev_get_act();
    if (i == NULL) return;

    lv_dir_t d = lv_indev_get_gesture_dir(i);
    lv_indev_wait_release(i);
    lv_100ask_snake_set_dir(s_game_obj, d);
    ESP_LOGI(TAG, "snake dir %d", (int)d);
}

static void build_game_ui(lv_obj_t *scr, game_id_t g)
{
    if (scr == NULL || !lv_obj_is_valid(scr)) return;

    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    const int TOP_H = 30;
    const int MARGIN = 4;

    s_score_lab = lv_label_create(scr);
    lv_obj_set_pos(s_score_lab, MARGIN, 6);
    lv_obj_set_width(s_score_lab, 110);
    lv_obj_set_style_text_align(s_score_lab, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_style_text_color(s_score_lab, lv_color_hex(0x000000), 0);
    lv_obj_set_style_text_font(s_score_lab, &lv_font_montserratMedium_16, 0);
    lv_label_set_text(s_score_lab, "");

    lv_obj_t *btn = lv_btn_create(scr);
    lv_obj_set_pos(btn, 240 - MARGIN - 64, 4);
    lv_obj_set_size(btn, 64, 24);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x2196F3), 0);
    lv_obj_set_style_radius(btn, 6, 0);
    lv_obj_add_event_cb(btn, back_clicked, LV_EVENT_CLICKED, NULL);

    lv_obj_t *btn_lab = lv_label_create(btn);
    lv_obj_set_style_text_font(btn_lab, &songti_font_16, 0);
    lv_obj_set_style_text_color(btn_lab, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(btn_lab, "退出");
    lv_obj_center(btn_lab);

    lv_obj_t *area = lv_obj_create(scr);
    lv_obj_set_pos(area, MARGIN, TOP_H);
    lv_obj_set_size(area, 240 - 2 * MARGIN, 284 - TOP_H - MARGIN);
    lv_obj_set_style_bg_opa(area, 0, 0);
    lv_obj_set_style_border_width(area, 0, 0);
    lv_obj_set_style_pad_all(area, 0, 0);
    lv_obj_clear_flag(area, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_update_layout(area);

    s_current = g;
    s_last_score = -1;

    switch (g) {
    case GAME_2048:

        while (lv_obj_remove_event_cb_with_user_data(scr, NULL, &guider_ui)) {

        }
        ESP_LOGI(TAG, "removed GG gesture cb on game_display (2048)");

        s_game_obj = lv_100ask_2048_create(area);
        if (s_game_obj) {
            lv_100ask_2048_set_new_game(s_game_obj);
        }
        break;

    case GAME_SNAKE:

        while (lv_obj_remove_event_cb_with_user_data(scr, NULL, &guider_ui)) {

        }
        ESP_LOGI(TAG, "removed GG gesture cb on game_display (snake)");

        s_game_obj = lv_100ask_snake_create(area);
        if (s_game_obj) {
            lv_100ask_snake_new_game(s_game_obj);
        }

        lv_obj_add_event_cb(scr, snake_gesture, LV_EVENT_GESTURE, NULL);
        break;

    case GAME_MEMORY:
        s_game_obj = lv_100ask_memory_game_create(area);
        if (s_game_obj) {

            lv_obj_set_style_pad_all(s_game_obj, 0, 0);
            lv_obj_set_style_pad_row(s_game_obj, 0, 0);
            lv_obj_set_style_pad_column(s_game_obj, 0, 0);
            lv_obj_set_size(s_game_obj, 224, 240);
            lv_obj_center(s_game_obj);

            lv_100ask_memory_game_set_map(s_game_obj, 4, 4);
            lv_obj_add_flag(s_game_obj, LV_OBJ_FLAG_GESTURE_BUBBLE);
        }
        break;

    default:
        break;
    }

    update_score();
    ESP_LOGI(TAG, "game %d built on scr %p (area %dx%d)",
             (int)g, (void *)scr, 240 - 2 * MARGIN, 284 - TOP_H - MARGIN);
}

static void item_clicked(lv_event_t *e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    ESP_LOGI(TAG, "game item %d", idx);

    game_id_t g = GAME_NONE;
    switch (idx) {
    case 0: g = GAME_2048;   break;
    case 1: g = GAME_SNAKE;  break;
    case 2: g = GAME_MEMORY; break;
    default: return;
    }

    ui_load_scr_animation(&guider_ui,
                          &guider_ui.game_display, guider_ui.game_display_del,
                          &guider_ui.game_list_del, setup_scr_game_display,
                          LV_SCR_LOAD_ANIM_MOVE_LEFT, 200, 0, false, true);

    s_my_scr = guider_ui.game_display;
    s_mismatch_ms = 0;
    build_game_ui(s_my_scr, g);
}

static void list_fill(lv_obj_t *lst)
{
    lv_obj_clean(lst);

    static const char *names[] = { "2048", "snake", "memory" };
    for (int i = 0; i < 3; i++) {
        lv_obj_t *btn = lv_list_add_btn(lst, NULL, names[i]);
        if (btn == NULL) continue;
        lv_obj_set_style_text_font(btn, &songti_font_16, 0);
        lv_obj_add_event_cb(btn, item_clicked, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    }
    ESP_LOGI(TAG, "game list filled: 3");
}

void ui_game_poll(void)
{
    lv_obj_t *act = lv_scr_act();

    if (s_my_scr != NULL) {
        if (act == s_my_scr) {
            s_mismatch_ms = 0;
            update_score();
        } else {
            s_mismatch_ms += 200;
            if (s_mismatch_ms >= 600) {
                ESP_LOGI(TAG, "left game page, drop refs");
                s_my_scr = NULL;
                s_game_obj = NULL;
                s_score_lab = NULL;
                s_current = GAME_NONE;
                s_mismatch_ms = 0;
            }
        }
    }

    if (ui_page_identify(act) == PAGE_GAME_LIST) {
        lv_obj_t *lst = ui_page_find_list(act);
        if (lst != NULL && (!s_list_filled || lv_obj_get_child_cnt(lst) == 0)) {
            list_fill(lst);
            s_list_filled = true;
        }
    } else {
        s_list_filled = false;
    }
}
