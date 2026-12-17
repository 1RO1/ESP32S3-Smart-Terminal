/*
* Copyright 2026 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#include "lvgl.h"
#include <stdio.h>
#include "gui_guider.h"
#include "events_init.h"
#include "widgets_init.h"
#include "custom.h"



lv_calendar_date_t nowadays_calendar_1_today;
lv_calendar_date_t nowadays_calendar_1_highlihted_days[1];
void setup_scr_nowadays(lv_ui *ui)
{
    //Write codes nowadays
    ui->nowadays = lv_obj_create(NULL);
    lv_obj_set_size(ui->nowadays, 240, 284);
    lv_obj_set_scrollbar_mode(ui->nowadays, LV_SCROLLBAR_MODE_OFF);

    //Write style for nowadays, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->nowadays, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->nowadays, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->nowadays, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes nowadays_calendar_1
    ui->nowadays_calendar_1 = lv_calendar_create(ui->nowadays);
    nowadays_calendar_1_today.year = 2026;
    nowadays_calendar_1_today.month = 10;
    nowadays_calendar_1_today.day = 26;
    lv_calendar_set_today_date(ui->nowadays_calendar_1, nowadays_calendar_1_today.year, nowadays_calendar_1_today.month, nowadays_calendar_1_today.day);
    lv_calendar_set_showed_date(ui->nowadays_calendar_1, nowadays_calendar_1_today.year, nowadays_calendar_1_today.month);
    nowadays_calendar_1_highlihted_days[0].year = 2026;
    nowadays_calendar_1_highlihted_days[0].month = 10;
    nowadays_calendar_1_highlihted_days[0].day = 27;
    lv_calendar_set_highlighted_dates(ui->nowadays_calendar_1, nowadays_calendar_1_highlihted_days, 1);
    lv_obj_t *nowadays_calendar_1_header = lv_calendar_header_arrow_create(ui->nowadays_calendar_1);
    lv_calendar_t *nowadays_calendar_1 = (lv_calendar_t *)ui->nowadays_calendar_1;
    lv_obj_add_event_cb(nowadays_calendar_1->btnm, nowadays_calendar_1_draw_part_begin_event_cb, LV_EVENT_DRAW_PART_BEGIN, NULL);
    lv_obj_add_event_cb(ui->nowadays_calendar_1, nowadays_calendar_1_event_handler, LV_EVENT_ALL, NULL);
    lv_obj_set_pos(ui->nowadays_calendar_1, 0, 0);
    lv_obj_set_size(ui->nowadays_calendar_1, 240, 284);

    //Write style state: LV_STATE_DEFAULT for &style_nowadays_calendar_1_main_main_default
    static lv_style_t style_nowadays_calendar_1_main_main_default;
    ui_init_style(&style_nowadays_calendar_1_main_main_default);

    lv_style_set_border_width(&style_nowadays_calendar_1_main_main_default, 1);
    lv_style_set_border_opa(&style_nowadays_calendar_1_main_main_default, 255);
    lv_style_set_border_color(&style_nowadays_calendar_1_main_main_default, lv_color_hex(0xc0c0c0));
    lv_style_set_border_side(&style_nowadays_calendar_1_main_main_default, LV_BORDER_SIDE_FULL);
    lv_style_set_bg_opa(&style_nowadays_calendar_1_main_main_default, 255);
    lv_style_set_bg_color(&style_nowadays_calendar_1_main_main_default, lv_color_hex(0xffffff));
    lv_style_set_bg_grad_dir(&style_nowadays_calendar_1_main_main_default, LV_GRAD_DIR_NONE);
    lv_style_set_shadow_width(&style_nowadays_calendar_1_main_main_default, 0);
    lv_style_set_radius(&style_nowadays_calendar_1_main_main_default, 18);
    lv_obj_add_style(ui->nowadays_calendar_1, &style_nowadays_calendar_1_main_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_nowadays_calendar_1_extra_header_main_default
    static lv_style_t style_nowadays_calendar_1_extra_header_main_default;
    ui_init_style(&style_nowadays_calendar_1_extra_header_main_default);

    lv_style_set_text_color(&style_nowadays_calendar_1_extra_header_main_default, lv_color_hex(0xffffff));
    lv_style_set_text_font(&style_nowadays_calendar_1_extra_header_main_default, &lv_font_montserratMedium_12);
    lv_style_set_text_opa(&style_nowadays_calendar_1_extra_header_main_default, 255);
    lv_style_set_bg_opa(&style_nowadays_calendar_1_extra_header_main_default, 255);
    lv_style_set_bg_color(&style_nowadays_calendar_1_extra_header_main_default, lv_color_hex(0x2195f6));
    lv_style_set_bg_grad_dir(&style_nowadays_calendar_1_extra_header_main_default, LV_GRAD_DIR_NONE);
    lv_obj_add_style(nowadays_calendar_1_header, &style_nowadays_calendar_1_extra_header_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_nowadays_calendar_1_main_items_default
    static lv_style_t style_nowadays_calendar_1_main_items_default;
    ui_init_style(&style_nowadays_calendar_1_main_items_default);

    lv_style_set_bg_opa(&style_nowadays_calendar_1_main_items_default, 0);
    lv_style_set_border_width(&style_nowadays_calendar_1_main_items_default, 1);
    lv_style_set_border_opa(&style_nowadays_calendar_1_main_items_default, 255);
    lv_style_set_border_color(&style_nowadays_calendar_1_main_items_default, lv_color_hex(0xc0c0c0));
    lv_style_set_border_side(&style_nowadays_calendar_1_main_items_default, LV_BORDER_SIDE_FULL);
    lv_style_set_text_color(&style_nowadays_calendar_1_main_items_default, lv_color_hex(0x0D3055));
    lv_style_set_text_font(&style_nowadays_calendar_1_main_items_default, &lv_font_montserratMedium_12);
    lv_style_set_text_opa(&style_nowadays_calendar_1_main_items_default, 255);
    lv_obj_add_style(lv_calendar_get_btnmatrix(ui->nowadays_calendar_1), &style_nowadays_calendar_1_main_items_default, LV_PART_ITEMS|LV_STATE_DEFAULT);

    //The custom code of nowadays.


    //Update current screen layout.
    lv_obj_update_layout(ui->nowadays);

    //Init events for screen.
    events_init_nowadays(ui);
}
