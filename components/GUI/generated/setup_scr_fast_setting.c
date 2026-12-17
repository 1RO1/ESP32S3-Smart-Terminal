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



void setup_scr_fast_setting(lv_ui *ui)
{
    //Write codes fast_setting
    ui->fast_setting = lv_obj_create(NULL);
    lv_obj_set_size(ui->fast_setting, 240, 284);
    lv_obj_set_scrollbar_mode(ui->fast_setting, LV_SCROLLBAR_MODE_OFF);

    //Write style for fast_setting, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->fast_setting, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->fast_setting, lv_color_hex(0x364965), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->fast_setting, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui->fast_setting, &_IMAGE_48_240x284, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui->fast_setting, 16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui->fast_setting, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes fast_setting_btn_1
    ui->fast_setting_btn_1 = lv_btn_create(ui->fast_setting);
    ui->fast_setting_btn_1_label = lv_label_create(ui->fast_setting_btn_1);
    lv_label_set_text(ui->fast_setting_btn_1_label, "wifi");
    lv_label_set_long_mode(ui->fast_setting_btn_1_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->fast_setting_btn_1_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->fast_setting_btn_1, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->fast_setting_btn_1_label, LV_PCT(100));
    lv_obj_set_pos(ui->fast_setting_btn_1, 10, 49);
    lv_obj_set_size(ui->fast_setting_btn_1, 100, 50);
    lv_obj_add_flag(ui->fast_setting_btn_1, LV_OBJ_FLAG_CHECKABLE);

    //Write style for fast_setting_btn_1, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->fast_setting_btn_1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->fast_setting_btn_1, lv_color_hex(0x7D7A7F), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->fast_setting_btn_1, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->fast_setting_btn_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->fast_setting_btn_1, 16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->fast_setting_btn_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->fast_setting_btn_1, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->fast_setting_btn_1, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->fast_setting_btn_1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->fast_setting_btn_1, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for fast_setting_btn_1, Part: LV_PART_MAIN, State: LV_STATE_CHECKED.
    lv_obj_set_style_bg_opa(ui->fast_setting_btn_1, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(ui->fast_setting_btn_1, lv_color_hex(0x296ca3), LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_bg_grad_dir(ui->fast_setting_btn_1, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_border_width(ui->fast_setting_btn_1, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_radius(ui->fast_setting_btn_1, 16, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_shadow_width(ui->fast_setting_btn_1, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_color(ui->fast_setting_btn_1, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_font(ui->fast_setting_btn_1, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_opa(ui->fast_setting_btn_1, 255, LV_PART_MAIN|LV_STATE_CHECKED);

    //Write codes fast_setting_btn_2
    ui->fast_setting_btn_2 = lv_btn_create(ui->fast_setting);
    ui->fast_setting_btn_2_label = lv_label_create(ui->fast_setting_btn_2);
    lv_label_set_text(ui->fast_setting_btn_2_label, "sync");
    lv_label_set_long_mode(ui->fast_setting_btn_2_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->fast_setting_btn_2_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->fast_setting_btn_2, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->fast_setting_btn_2_label, LV_PCT(100));
    lv_obj_set_pos(ui->fast_setting_btn_2, 130, 49);
    lv_obj_set_size(ui->fast_setting_btn_2, 100, 50);

    //Write style for fast_setting_btn_2, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->fast_setting_btn_2, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->fast_setting_btn_2, lv_color_hex(0x296ca3), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->fast_setting_btn_2, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->fast_setting_btn_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->fast_setting_btn_2, 16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->fast_setting_btn_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->fast_setting_btn_2, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->fast_setting_btn_2, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->fast_setting_btn_2, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->fast_setting_btn_2, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes fast_setting_slider_1
    ui->fast_setting_slider_1 = lv_slider_create(ui->fast_setting);
    lv_slider_set_range(ui->fast_setting_slider_1, 0, 100);
    lv_slider_set_mode(ui->fast_setting_slider_1, LV_SLIDER_MODE_NORMAL);
    lv_slider_set_value(ui->fast_setting_slider_1, 50, LV_ANIM_OFF);
    lv_obj_set_pos(ui->fast_setting_slider_1, 41, 204);
    lv_obj_set_size(ui->fast_setting_slider_1, 156, 8);

    //Write style for fast_setting_slider_1, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->fast_setting_slider_1, 60, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->fast_setting_slider_1, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->fast_setting_slider_1, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->fast_setting_slider_1, 8, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_outline_width(ui->fast_setting_slider_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->fast_setting_slider_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for fast_setting_slider_1, Part: LV_PART_INDICATOR, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->fast_setting_slider_1, 255, LV_PART_INDICATOR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->fast_setting_slider_1, lv_color_hex(0x2195f6), LV_PART_INDICATOR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->fast_setting_slider_1, LV_GRAD_DIR_NONE, LV_PART_INDICATOR|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->fast_setting_slider_1, 8, LV_PART_INDICATOR|LV_STATE_DEFAULT);

    //Write style for fast_setting_slider_1, Part: LV_PART_KNOB, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->fast_setting_slider_1, 255, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->fast_setting_slider_1, lv_color_hex(0x2195f6), LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->fast_setting_slider_1, LV_GRAD_DIR_NONE, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->fast_setting_slider_1, 8, LV_PART_KNOB|LV_STATE_DEFAULT);

    //Write codes fast_setting_label_1
    ui->fast_setting_label_1 = lv_label_create(ui->fast_setting);
    lv_label_set_text(ui->fast_setting_label_1, "lightness");
    lv_label_set_long_mode(ui->fast_setting_label_1, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->fast_setting_label_1, 66, 228);
    lv_obj_set_size(ui->fast_setting_label_1, 100, 23);

    //Write style for fast_setting_label_1, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->fast_setting_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->fast_setting_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->fast_setting_label_1, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->fast_setting_label_1, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->fast_setting_label_1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->fast_setting_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->fast_setting_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->fast_setting_label_1, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->fast_setting_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->fast_setting_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->fast_setting_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->fast_setting_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->fast_setting_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->fast_setting_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes fast_setting_btn_3
    ui->fast_setting_btn_3 = lv_btn_create(ui->fast_setting);
    ui->fast_setting_btn_3_label = lv_label_create(ui->fast_setting_btn_3);
    lv_label_set_text(ui->fast_setting_btn_3_label, "weather");
    lv_label_set_long_mode(ui->fast_setting_btn_3_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->fast_setting_btn_3_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->fast_setting_btn_3, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->fast_setting_btn_3_label, LV_PCT(100));
    lv_obj_set_pos(ui->fast_setting_btn_3, 10, 121);
    lv_obj_set_size(ui->fast_setting_btn_3, 220, 50);

    //Write style for fast_setting_btn_3, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->fast_setting_btn_3, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->fast_setting_btn_3, lv_color_hex(0x296ca3), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->fast_setting_btn_3, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->fast_setting_btn_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->fast_setting_btn_3, 16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->fast_setting_btn_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->fast_setting_btn_3, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->fast_setting_btn_3, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->fast_setting_btn_3, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->fast_setting_btn_3, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //The custom code of fast_setting.


    //Update current screen layout.
    lv_obj_update_layout(ui->fast_setting);

    //Init events for screen.
    events_init_fast_setting(ui);
}
