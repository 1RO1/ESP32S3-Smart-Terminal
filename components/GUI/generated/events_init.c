/*
* Copyright 2026 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#include "events_init.h"
#include <stdio.h>
#include "lvgl.h"

#if LV_USE_GUIDER_SIMULATOR && LV_USE_FREEMASTER
#include "freemaster_client.h"
#endif


static void clock_screen_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_TOP:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.menu_list, guider_ui.menu_list_del, &guider_ui.clock_screen_del, setup_scr_menu_list, LV_SCR_LOAD_ANIM_MOVE_TOP, 300, 200, false, true);
            break;
        }
        case LV_DIR_BOTTOM:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.fast_setting, guider_ui.fast_setting_del, &guider_ui.clock_screen_del, setup_scr_fast_setting, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
            break;
        }
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.nowadays, guider_ui.nowadays_del, &guider_ui.clock_screen_del, setup_scr_nowadays, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_clock_screen (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->clock_screen, clock_screen_event_handler, LV_EVENT_ALL, ui);
}

static void nowadays_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_LEFT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.clock_screen, guider_ui.clock_screen_del, &guider_ui.nowadays_del, setup_scr_clock_screen, LV_SCR_LOAD_ANIM_MOVE_LEFT, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_nowadays (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->nowadays, nowadays_event_handler, LV_EVENT_ALL, ui);
}

static void fast_setting_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_TOP:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.clock_screen, guider_ui.clock_screen_del, &guider_ui.fast_setting_del, setup_scr_clock_screen, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

static void fast_setting_btn_1_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_LONG_PRESSED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.wifi_setting, guider_ui.wifi_setting_del, &guider_ui.fast_setting_del, setup_scr_wifi_setting, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    case LV_EVENT_CLICKED:
    {
        lv_obj_set_style_bg_color(guider_ui.fast_setting_btn_1, lv_color_hex(0x7d7a7f), LV_PART_MAIN);
        break;
    }
    default:
        break;
    }
}

static void fast_setting_btn_2_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_LONG_PRESSED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.time_setting, guider_ui.time_setting_del, &guider_ui.fast_setting_del, setup_scr_time_setting, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

static void fast_setting_btn_3_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_LONG_PRESSED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.weather_screen, guider_ui.weather_screen_del, &guider_ui.fast_setting_del, setup_scr_weather_screen, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

void events_init_fast_setting (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->fast_setting, fast_setting_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->fast_setting_btn_1, fast_setting_btn_1_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->fast_setting_btn_2, fast_setting_btn_2_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->fast_setting_btn_3, fast_setting_btn_3_event_handler, LV_EVENT_ALL, ui);
}

static void weather_screen_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.fast_setting, guider_ui.fast_setting_del, &guider_ui.weather_screen_del, setup_scr_fast_setting, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_weather_screen (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->weather_screen, weather_screen_event_handler, LV_EVENT_ALL, ui);
}

static void menu_list_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_BOTTOM:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.clock_screen, guider_ui.clock_screen_del, &guider_ui.menu_list_del, setup_scr_clock_screen, LV_SCR_LOAD_ANIM_MOVE_BOTTOM, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

static void menu_list_img_1_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.novel_list, guider_ui.novel_list_del, &guider_ui.menu_list_del, setup_scr_novel_list, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

static void menu_list_label_1_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.novel_list, guider_ui.novel_list_del, &guider_ui.menu_list_del, setup_scr_novel_list, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

static void menu_list_img_2_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.video_list, guider_ui.video_list_del, &guider_ui.menu_list_del, setup_scr_video_list, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

static void menu_list_label_2_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.video_list, guider_ui.video_list_del, &guider_ui.menu_list_del, setup_scr_video_list, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

static void menu_list_img_3_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.photo_list, guider_ui.photo_list_del, &guider_ui.menu_list_del, setup_scr_photo_list, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

static void menu_list_label_3_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.photo_list, guider_ui.photo_list_del, &guider_ui.menu_list_del, setup_scr_photo_list, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

static void menu_list_img_4_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.setting_list, guider_ui.setting_list_del, &guider_ui.menu_list_del, setup_scr_setting_list, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

static void menu_list_label_4_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.setting_list, guider_ui.setting_list_del, &guider_ui.menu_list_del, setup_scr_setting_list, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

static void menu_list_img_5_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.game_list, guider_ui.game_list_del, &guider_ui.menu_list_del, setup_scr_game_list, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

static void menu_list_label_5_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.game_list, guider_ui.game_list_del, &guider_ui.menu_list_del, setup_scr_game_list, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

void events_init_menu_list (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->menu_list, menu_list_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->menu_list_img_1, menu_list_img_1_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->menu_list_label_1, menu_list_label_1_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->menu_list_img_2, menu_list_img_2_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->menu_list_label_2, menu_list_label_2_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->menu_list_img_3, menu_list_img_3_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->menu_list_label_3, menu_list_label_3_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->menu_list_img_4, menu_list_img_4_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->menu_list_label_4, menu_list_label_4_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->menu_list_img_5, menu_list_img_5_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->menu_list_label_5, menu_list_label_5_event_handler, LV_EVENT_ALL, ui);
}

static void novel_display_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.novel_list, guider_ui.novel_list_del, &guider_ui.novel_display_del, setup_scr_novel_list, LV_SCR_LOAD_ANIM_NONE, 200, 0, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_novel_display (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->novel_display, novel_display_event_handler, LV_EVENT_ALL, ui);
}

static void novel_list_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.menu_list, guider_ui.menu_list_del, &guider_ui.novel_list_del, setup_scr_menu_list, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 200, 0, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_novel_list (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->novel_list, novel_list_event_handler, LV_EVENT_ALL, ui);
}

static void video_list_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.menu_list, guider_ui.menu_list_del, &guider_ui.video_list_del, setup_scr_menu_list, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_video_list (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->video_list, video_list_event_handler, LV_EVENT_ALL, ui);
}

static void video_display_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.video_list, guider_ui.video_list_del, &guider_ui.video_display_del, setup_scr_video_list, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_video_display (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->video_display, video_display_event_handler, LV_EVENT_ALL, ui);
}

static void photo_list_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.menu_list, guider_ui.menu_list_del, &guider_ui.photo_list_del, setup_scr_menu_list, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_photo_list (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->photo_list, photo_list_event_handler, LV_EVENT_ALL, ui);
}

static void photo_display_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        lv_obj_clear_flag(guider_ui.photo_display, LV_OBJ_FLAG_SCROLLABLE);
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.photo_list, guider_ui.photo_list_del, &guider_ui.photo_display_del, setup_scr_photo_list, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_photo_display (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->photo_display, photo_display_event_handler, LV_EVENT_ALL, ui);
}

static void setting_list_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.menu_list, guider_ui.menu_list_del, &guider_ui.setting_list_del, setup_scr_menu_list, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 200, 0, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

static void setting_list_list_1_item0_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.wifi_setting, guider_ui.wifi_setting_del, &guider_ui.setting_list_del, setup_scr_wifi_setting, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

static void setting_list_list_1_item1_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.time_setting, guider_ui.time_setting_del, &guider_ui.setting_list_del, setup_scr_time_setting, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

static void setting_list_list_1_item2_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.ota_setting, guider_ui.ota_setting_del, &guider_ui.setting_list_del, setup_scr_ota_setting, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

void events_init_setting_list (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->setting_list, setting_list_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->setting_list_list_1_item0, setting_list_list_1_item0_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->setting_list_list_1_item1, setting_list_list_1_item1_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->setting_list_list_1_item2, setting_list_list_1_item2_event_handler, LV_EVENT_ALL, ui);
}

static void time_setting_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        lv_obj_clear_flag(guider_ui.time_setting_ta_6, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(guider_ui.time_setting_ta_5, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(guider_ui.time_setting_ta_4, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(guider_ui.time_setting_ta_3, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(guider_ui.time_setting_ta_2, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(guider_ui.time_setting_ta_1, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(guider_ui.time_setting, LV_OBJ_FLAG_SCROLLABLE);
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.setting_list, guider_ui.setting_list_del, &guider_ui.time_setting_del, setup_scr_setting_list, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

static void time_setting_btn_2_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.setting_list, guider_ui.setting_list_del, &guider_ui.time_setting_del, setup_scr_setting_list, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

void events_init_time_setting (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->time_setting, time_setting_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->time_setting_btn_2, time_setting_btn_2_event_handler, LV_EVENT_ALL, ui);
}

static void wifi_setting_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        lv_obj_clear_flag(guider_ui.wifi_setting_ta_2, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(guider_ui.wifi_setting_ta_1, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(guider_ui.wifi_setting, LV_OBJ_FLAG_SCROLLABLE);
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.setting_list, guider_ui.setting_list_del, &guider_ui.wifi_setting_del, setup_scr_setting_list, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

static void wifi_setting_btn_2_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.setting_list, guider_ui.setting_list_del, &guider_ui.wifi_setting_del, setup_scr_setting_list, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

void events_init_wifi_setting (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->wifi_setting, wifi_setting_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->wifi_setting_btn_2, wifi_setting_btn_2_event_handler, LV_EVENT_ALL, ui);
}

static void ota_setting_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.setting_list, guider_ui.setting_list_del, &guider_ui.ota_setting_del, setup_scr_setting_list, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

static void ota_setting_list_1_item0_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.out_ota, guider_ui.out_ota_del, &guider_ui.ota_setting_del, setup_scr_out_ota, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

static void ota_setting_list_1_item1_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.local_ota, guider_ui.local_ota_del, &guider_ui.ota_setting_del, setup_scr_local_ota, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

static void ota_setting_list_1_item2_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.ota_change, guider_ui.ota_change_del, &guider_ui.ota_setting_del, setup_scr_ota_change, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

void events_init_ota_setting (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->ota_setting, ota_setting_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->ota_setting_list_1_item0, ota_setting_list_1_item0_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->ota_setting_list_1_item1, ota_setting_list_1_item1_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->ota_setting_list_1_item2, ota_setting_list_1_item2_event_handler, LV_EVENT_ALL, ui);
}

static void local_ota_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.ota_setting, guider_ui.ota_setting_del, &guider_ui.local_ota_del, setup_scr_ota_setting, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_local_ota (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->local_ota, local_ota_event_handler, LV_EVENT_ALL, ui);
}

static void out_ota_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.ota_setting, guider_ui.ota_setting_del, &guider_ui.out_ota_del, setup_scr_ota_setting, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_out_ota (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->out_ota, out_ota_event_handler, LV_EVENT_ALL, ui);
}

static void ota_change_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.ota_setting, guider_ui.ota_setting_del, &guider_ui.ota_change_del, setup_scr_ota_setting, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

static void ota_change_btn_2_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.ota_setting, guider_ui.ota_setting_del, &guider_ui.ota_change_del, setup_scr_ota_setting, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false, true);
        break;
    }
    default:
        break;
    }
}

void events_init_ota_change (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->ota_change, ota_change_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->ota_change_btn_2, ota_change_btn_2_event_handler, LV_EVENT_ALL, ui);
}

static void game_list_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.menu_list, guider_ui.menu_list_del, &guider_ui.game_list_del, setup_scr_menu_list, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_game_list (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->game_list, game_list_event_handler, LV_EVENT_ALL, ui);
}

static void game_display_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.game_list, guider_ui.game_list_del, &guider_ui.game_display_del, setup_scr_game_list, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 200, false, true);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_game_display (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->game_display, game_display_event_handler, LV_EVENT_ALL, ui);
}


void events_init(lv_ui *ui)
{

}
