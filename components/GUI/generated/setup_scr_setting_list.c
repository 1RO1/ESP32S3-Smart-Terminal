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



void setup_scr_setting_list(lv_ui *ui)
{
    //Write codes setting_list
    ui->setting_list = lv_obj_create(NULL);
    lv_obj_set_size(ui->setting_list, 240, 284);
    lv_obj_set_scrollbar_mode(ui->setting_list, LV_SCROLLBAR_MODE_OFF);

    //Write style for setting_list, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->setting_list, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->setting_list, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->setting_list, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes setting_list_list_1
    ui->setting_list_list_1 = lv_list_create(ui->setting_list);
    ui->setting_list_list_1_item0 = lv_list_add_btn(ui->setting_list_list_1, LV_SYMBOL_WIFI, "wifi");
    ui->setting_list_list_1_item1 = lv_list_add_btn(ui->setting_list_list_1, LV_SYMBOL_HOME, "时间设置");
    ui->setting_list_list_1_item2 = lv_list_add_btn(ui->setting_list_list_1, LV_SYMBOL_LOOP, "OTA升级");
    lv_obj_set_pos(ui->setting_list_list_1, 0, 44);
    lv_obj_set_size(ui->setting_list_list_1, 240, 240);
    lv_obj_set_scrollbar_mode(ui->setting_list_list_1, LV_SCROLLBAR_MODE_OFF);

    //Write style state: LV_STATE_DEFAULT for &style_setting_list_list_1_main_main_default
    static lv_style_t style_setting_list_list_1_main_main_default;
    ui_init_style(&style_setting_list_list_1_main_main_default);

    lv_style_set_pad_top(&style_setting_list_list_1_main_main_default, 0);
    lv_style_set_pad_left(&style_setting_list_list_1_main_main_default, 0);
    lv_style_set_pad_right(&style_setting_list_list_1_main_main_default, 0);
    lv_style_set_pad_bottom(&style_setting_list_list_1_main_main_default, 0);
    lv_style_set_bg_opa(&style_setting_list_list_1_main_main_default, 255);
    lv_style_set_bg_color(&style_setting_list_list_1_main_main_default, lv_color_hex(0xffffff));
    lv_style_set_bg_grad_dir(&style_setting_list_list_1_main_main_default, LV_GRAD_DIR_NONE);
    lv_style_set_border_width(&style_setting_list_list_1_main_main_default, 1);
    lv_style_set_border_opa(&style_setting_list_list_1_main_main_default, 255);
    lv_style_set_border_color(&style_setting_list_list_1_main_main_default, lv_color_hex(0xe1e6ee));
    lv_style_set_border_side(&style_setting_list_list_1_main_main_default, LV_BORDER_SIDE_FULL);
    lv_style_set_radius(&style_setting_list_list_1_main_main_default, 3);
    lv_style_set_shadow_width(&style_setting_list_list_1_main_main_default, 0);
    lv_obj_add_style(ui->setting_list_list_1, &style_setting_list_list_1_main_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_setting_list_list_1_main_scrollbar_default
    static lv_style_t style_setting_list_list_1_main_scrollbar_default;
    ui_init_style(&style_setting_list_list_1_main_scrollbar_default);

    lv_style_set_radius(&style_setting_list_list_1_main_scrollbar_default, 3);
    lv_style_set_bg_opa(&style_setting_list_list_1_main_scrollbar_default, 255);
    lv_style_set_bg_color(&style_setting_list_list_1_main_scrollbar_default, lv_color_hex(0xffffff));
    lv_style_set_bg_grad_dir(&style_setting_list_list_1_main_scrollbar_default, LV_GRAD_DIR_NONE);
    lv_obj_add_style(ui->setting_list_list_1, &style_setting_list_list_1_main_scrollbar_default, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_setting_list_list_1_extra_btns_main_default
    static lv_style_t style_setting_list_list_1_extra_btns_main_default;
    ui_init_style(&style_setting_list_list_1_extra_btns_main_default);

    lv_style_set_pad_top(&style_setting_list_list_1_extra_btns_main_default, 10);
    lv_style_set_pad_left(&style_setting_list_list_1_extra_btns_main_default, 10);
    lv_style_set_pad_right(&style_setting_list_list_1_extra_btns_main_default, 10);
    lv_style_set_pad_bottom(&style_setting_list_list_1_extra_btns_main_default, 10);
    lv_style_set_border_width(&style_setting_list_list_1_extra_btns_main_default, 0);
    lv_style_set_text_color(&style_setting_list_list_1_extra_btns_main_default, lv_color_hex(0x000000));
    lv_style_set_text_font(&style_setting_list_list_1_extra_btns_main_default, &lv_font_SourceHanSerifSC_Regular_16);
    lv_style_set_text_opa(&style_setting_list_list_1_extra_btns_main_default, 255);
    lv_style_set_radius(&style_setting_list_list_1_extra_btns_main_default, 8);
    lv_style_set_bg_opa(&style_setting_list_list_1_extra_btns_main_default, 255);
    lv_style_set_bg_color(&style_setting_list_list_1_extra_btns_main_default, lv_color_hex(0xffffff));
    lv_style_set_bg_grad_dir(&style_setting_list_list_1_extra_btns_main_default, LV_GRAD_DIR_NONE);
    lv_obj_add_style(ui->setting_list_list_1_item2, &style_setting_list_list_1_extra_btns_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_add_style(ui->setting_list_list_1_item1, &style_setting_list_list_1_extra_btns_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_add_style(ui->setting_list_list_1_item0, &style_setting_list_list_1_extra_btns_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_setting_list_list_1_extra_texts_main_default
    static lv_style_t style_setting_list_list_1_extra_texts_main_default;
    ui_init_style(&style_setting_list_list_1_extra_texts_main_default);

    lv_style_set_pad_top(&style_setting_list_list_1_extra_texts_main_default, 5);
    lv_style_set_pad_left(&style_setting_list_list_1_extra_texts_main_default, 5);
    lv_style_set_pad_right(&style_setting_list_list_1_extra_texts_main_default, 5);
    lv_style_set_pad_bottom(&style_setting_list_list_1_extra_texts_main_default, 5);
    lv_style_set_border_width(&style_setting_list_list_1_extra_texts_main_default, 0);
    lv_style_set_text_color(&style_setting_list_list_1_extra_texts_main_default, lv_color_hex(0x0D3055));
    lv_style_set_text_font(&style_setting_list_list_1_extra_texts_main_default, &lv_font_montserratMedium_25);
    lv_style_set_text_opa(&style_setting_list_list_1_extra_texts_main_default, 255);
    lv_style_set_radius(&style_setting_list_list_1_extra_texts_main_default, 3);
    lv_style_set_transform_width(&style_setting_list_list_1_extra_texts_main_default, 0);
    lv_style_set_bg_opa(&style_setting_list_list_1_extra_texts_main_default, 255);
    lv_style_set_bg_color(&style_setting_list_list_1_extra_texts_main_default, lv_color_hex(0xffffff));
    lv_style_set_bg_grad_dir(&style_setting_list_list_1_extra_texts_main_default, LV_GRAD_DIR_NONE);

    //Write codes setting_list_label_1
    ui->setting_list_label_1 = lv_label_create(ui->setting_list);
    lv_label_set_text(ui->setting_list_label_1, "设置列表");
    lv_label_set_long_mode(ui->setting_list_label_1, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->setting_list_label_1, 0, 6);
    lv_obj_set_size(ui->setting_list_label_1, 240, 38);

    //Write style for setting_list_label_1, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->setting_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->setting_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->setting_list_label_1, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->setting_list_label_1, &lv_font_SourceHanSerifSC_Regular_24, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->setting_list_label_1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->setting_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->setting_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->setting_list_label_1, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->setting_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->setting_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->setting_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->setting_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->setting_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->setting_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //The custom code of setting_list.


    //Update current screen layout.
    lv_obj_update_layout(ui->setting_list);

    //Init events for screen.
    events_init_setting_list(ui);
}
