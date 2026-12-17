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



void setup_scr_menu_list(lv_ui *ui)
{
    //Write codes menu_list
    ui->menu_list = lv_obj_create(NULL);
    lv_obj_set_size(ui->menu_list, 240, 284);
    lv_obj_set_scrollbar_mode(ui->menu_list, LV_SCROLLBAR_MODE_OFF);

    //Write style for menu_list, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->menu_list, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->menu_list, lv_color_hex(0xfafafa), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->menu_list, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes menu_list_carousel_1
    ui->menu_list_carousel_1 = lv_carousel_create(ui->menu_list);
    lv_carousel_set_element_width(ui->menu_list_carousel_1, 150);
    lv_obj_set_size(ui->menu_list_carousel_1, 240, 284);
    ui->menu_list_carousel_1_novel = lv_carousel_add_element(ui->menu_list_carousel_1, 0);
    ui->menu_list_carousel_1_video = lv_carousel_add_element(ui->menu_list_carousel_1, 1);
    ui->menu_list_carousel_1_photo = lv_carousel_add_element(ui->menu_list_carousel_1, 2);
    ui->menu_list_carousel_1_setting = lv_carousel_add_element(ui->menu_list_carousel_1, 3);
    ui->menu_list_carousel_1_game = lv_carousel_add_element(ui->menu_list_carousel_1, 4);
    lv_obj_set_pos(ui->menu_list_carousel_1, 0, 0);
    lv_obj_set_size(ui->menu_list_carousel_1, 240, 284);
    lv_obj_set_scrollbar_mode(ui->menu_list_carousel_1, LV_SCROLLBAR_MODE_OFF);

    //Write style for menu_list_carousel_1, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->menu_list_carousel_1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->menu_list_carousel_1, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->menu_list_carousel_1, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->menu_list_carousel_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->menu_list_carousel_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for menu_list_carousel_1, Part: LV_PART_SCROLLBAR, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->menu_list_carousel_1, 0, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->menu_list_carousel_1, 0, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_menu_list_carousel_1_extra_element_items_default
    static lv_style_t style_menu_list_carousel_1_extra_element_items_default;
    ui_init_style(&style_menu_list_carousel_1_extra_element_items_default);

    lv_style_set_bg_opa(&style_menu_list_carousel_1_extra_element_items_default, 0);
    lv_style_set_outline_width(&style_menu_list_carousel_1_extra_element_items_default, 0);
    lv_style_set_border_width(&style_menu_list_carousel_1_extra_element_items_default, 0);
    lv_style_set_radius(&style_menu_list_carousel_1_extra_element_items_default, 5);
    lv_style_set_shadow_width(&style_menu_list_carousel_1_extra_element_items_default, 0);
    lv_obj_add_style(ui->menu_list_carousel_1_game, &style_menu_list_carousel_1_extra_element_items_default, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_add_style(ui->menu_list_carousel_1_setting, &style_menu_list_carousel_1_extra_element_items_default, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_add_style(ui->menu_list_carousel_1_photo, &style_menu_list_carousel_1_extra_element_items_default, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_add_style(ui->menu_list_carousel_1_video, &style_menu_list_carousel_1_extra_element_items_default, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_add_style(ui->menu_list_carousel_1_novel, &style_menu_list_carousel_1_extra_element_items_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_FOCUSED for &style_menu_list_carousel_1_extra_element_items_focused
    static lv_style_t style_menu_list_carousel_1_extra_element_items_focused;
    ui_init_style(&style_menu_list_carousel_1_extra_element_items_focused);

    lv_style_set_bg_opa(&style_menu_list_carousel_1_extra_element_items_focused, 0);
    lv_style_set_outline_width(&style_menu_list_carousel_1_extra_element_items_focused, 0);
    lv_style_set_border_width(&style_menu_list_carousel_1_extra_element_items_focused, 0);
    lv_style_set_radius(&style_menu_list_carousel_1_extra_element_items_focused, 5);
    lv_style_set_shadow_width(&style_menu_list_carousel_1_extra_element_items_focused, 0);
    lv_obj_add_style(ui->menu_list_carousel_1_game, &style_menu_list_carousel_1_extra_element_items_focused, LV_PART_MAIN|LV_STATE_FOCUSED);
    lv_obj_add_style(ui->menu_list_carousel_1_setting, &style_menu_list_carousel_1_extra_element_items_focused, LV_PART_MAIN|LV_STATE_FOCUSED);
    lv_obj_add_style(ui->menu_list_carousel_1_photo, &style_menu_list_carousel_1_extra_element_items_focused, LV_PART_MAIN|LV_STATE_FOCUSED);
    lv_obj_add_style(ui->menu_list_carousel_1_video, &style_menu_list_carousel_1_extra_element_items_focused, LV_PART_MAIN|LV_STATE_FOCUSED);
    lv_obj_add_style(ui->menu_list_carousel_1_novel, &style_menu_list_carousel_1_extra_element_items_focused, LV_PART_MAIN|LV_STATE_FOCUSED);



    //Write codes menu_list_img_1
    ui->menu_list_img_1 = lv_img_create(ui->menu_list_carousel_1_novel);
    lv_img_set_src(ui->menu_list_img_1, &_book_96_alpha_96x96);
    lv_img_set_pivot(ui->menu_list_img_1, 50,50);
    lv_img_set_angle(ui->menu_list_img_1, 0);
    lv_obj_set_pos(ui->menu_list_img_1, 27, 76);
    lv_obj_set_size(ui->menu_list_img_1, 96, 96);
    lv_obj_add_flag(ui->menu_list_img_1, LV_OBJ_FLAG_CLICKABLE);

    //Write style for menu_list_img_1, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_img_recolor_opa(ui->menu_list_img_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_img_opa(ui->menu_list_img_1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->menu_list_img_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->menu_list_img_1, true, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes menu_list_label_1
    ui->menu_list_label_1 = lv_label_create(ui->menu_list_carousel_1_novel);
    lv_label_set_text(ui->menu_list_label_1, "小说");
    lv_label_set_long_mode(ui->menu_list_label_1, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->menu_list_label_1, 0, 184);
    lv_obj_set_size(ui->menu_list_label_1, 150, 24);

    //Write style for menu_list_label_1, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->menu_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->menu_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->menu_list_label_1, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->menu_list_label_1, &lv_font_SourceHanSerifSC_Regular_24, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->menu_list_label_1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->menu_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->menu_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->menu_list_label_1, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->menu_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->menu_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->menu_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->menu_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->menu_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->menu_list_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);



    //Write codes menu_list_img_2
    ui->menu_list_img_2 = lv_img_create(ui->menu_list_carousel_1_video);
    lv_img_set_src(ui->menu_list_img_2, &_video_96_alpha_96x96);
    lv_img_set_pivot(ui->menu_list_img_2, 50,50);
    lv_img_set_angle(ui->menu_list_img_2, 0);
    lv_obj_set_pos(ui->menu_list_img_2, 27, 76);
    lv_obj_set_size(ui->menu_list_img_2, 96, 96);
    lv_obj_add_flag(ui->menu_list_img_2, LV_OBJ_FLAG_CLICKABLE);

    //Write style for menu_list_img_2, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_img_recolor_opa(ui->menu_list_img_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_img_opa(ui->menu_list_img_2, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->menu_list_img_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->menu_list_img_2, true, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes menu_list_label_2
    ui->menu_list_label_2 = lv_label_create(ui->menu_list_carousel_1_video);
    lv_label_set_text(ui->menu_list_label_2, "视频");
    lv_label_set_long_mode(ui->menu_list_label_2, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->menu_list_label_2, 0, 184);
    lv_obj_set_size(ui->menu_list_label_2, 150, 24);

    //Write style for menu_list_label_2, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->menu_list_label_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->menu_list_label_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->menu_list_label_2, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->menu_list_label_2, &lv_font_SourceHanSerifSC_Regular_24, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->menu_list_label_2, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->menu_list_label_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->menu_list_label_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->menu_list_label_2, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->menu_list_label_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->menu_list_label_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->menu_list_label_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->menu_list_label_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->menu_list_label_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->menu_list_label_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);



    //Write codes menu_list_img_3
    ui->menu_list_img_3 = lv_img_create(ui->menu_list_carousel_1_photo);
    lv_img_set_src(ui->menu_list_img_3, &_camera_96_alpha_96x96);
    lv_img_set_pivot(ui->menu_list_img_3, 50,50);
    lv_img_set_angle(ui->menu_list_img_3, 0);
    lv_obj_set_pos(ui->menu_list_img_3, 27, 76);
    lv_obj_set_size(ui->menu_list_img_3, 96, 96);
    lv_obj_add_flag(ui->menu_list_img_3, LV_OBJ_FLAG_CLICKABLE);

    //Write style for menu_list_img_3, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_img_recolor_opa(ui->menu_list_img_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_img_opa(ui->menu_list_img_3, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->menu_list_img_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->menu_list_img_3, true, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes menu_list_label_3
    ui->menu_list_label_3 = lv_label_create(ui->menu_list_carousel_1_photo);
    lv_label_set_text(ui->menu_list_label_3, "图片");
    lv_label_set_long_mode(ui->menu_list_label_3, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->menu_list_label_3, 0, 184);
    lv_obj_set_size(ui->menu_list_label_3, 150, 24);

    //Write style for menu_list_label_3, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->menu_list_label_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->menu_list_label_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->menu_list_label_3, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->menu_list_label_3, &lv_font_SourceHanSerifSC_Regular_24, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->menu_list_label_3, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->menu_list_label_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->menu_list_label_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->menu_list_label_3, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->menu_list_label_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->menu_list_label_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->menu_list_label_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->menu_list_label_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->menu_list_label_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->menu_list_label_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);



    //Write codes menu_list_img_4
    ui->menu_list_img_4 = lv_img_create(ui->menu_list_carousel_1_setting);
    lv_img_set_src(ui->menu_list_img_4, &_briefcase_96_alpha_96x96);
    lv_img_set_pivot(ui->menu_list_img_4, 50,50);
    lv_img_set_angle(ui->menu_list_img_4, 0);
    lv_obj_set_pos(ui->menu_list_img_4, 27, 76);
    lv_obj_set_size(ui->menu_list_img_4, 96, 96);
    lv_obj_add_flag(ui->menu_list_img_4, LV_OBJ_FLAG_CLICKABLE);

    //Write style for menu_list_img_4, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_img_recolor_opa(ui->menu_list_img_4, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_img_opa(ui->menu_list_img_4, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->menu_list_img_4, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->menu_list_img_4, true, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes menu_list_label_4
    ui->menu_list_label_4 = lv_label_create(ui->menu_list_carousel_1_setting);
    lv_label_set_text(ui->menu_list_label_4, "设置");
    lv_label_set_long_mode(ui->menu_list_label_4, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->menu_list_label_4, 0, 184);
    lv_obj_set_size(ui->menu_list_label_4, 150, 24);

    //Write style for menu_list_label_4, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->menu_list_label_4, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->menu_list_label_4, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->menu_list_label_4, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->menu_list_label_4, &lv_font_SourceHanSerifSC_Regular_24, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->menu_list_label_4, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->menu_list_label_4, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->menu_list_label_4, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->menu_list_label_4, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->menu_list_label_4, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->menu_list_label_4, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->menu_list_label_4, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->menu_list_label_4, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->menu_list_label_4, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->menu_list_label_4, 0, LV_PART_MAIN|LV_STATE_DEFAULT);



    //Write codes menu_list_img_5
    ui->menu_list_img_5 = lv_img_create(ui->menu_list_carousel_1_game);
    lv_img_set_src(ui->menu_list_img_5, &_gamepad_96_alpha_96x96);
    lv_img_set_pivot(ui->menu_list_img_5, 50,50);
    lv_img_set_angle(ui->menu_list_img_5, 0);
    lv_obj_set_pos(ui->menu_list_img_5, 27, 76);
    lv_obj_set_size(ui->menu_list_img_5, 96, 96);
    lv_obj_add_flag(ui->menu_list_img_5, LV_OBJ_FLAG_CLICKABLE);

    //Write style for menu_list_img_5, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_img_recolor_opa(ui->menu_list_img_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_img_opa(ui->menu_list_img_5, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->menu_list_img_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->menu_list_img_5, true, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes menu_list_label_5
    ui->menu_list_label_5 = lv_label_create(ui->menu_list_carousel_1_game);
    lv_label_set_text(ui->menu_list_label_5, "游戏");
    lv_label_set_long_mode(ui->menu_list_label_5, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->menu_list_label_5, 0, 184);
    lv_obj_set_size(ui->menu_list_label_5, 150, 24);

    //Write style for menu_list_label_5, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->menu_list_label_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->menu_list_label_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->menu_list_label_5, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->menu_list_label_5, &lv_font_SourceHanSerifSC_Regular_24, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->menu_list_label_5, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->menu_list_label_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->menu_list_label_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->menu_list_label_5, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->menu_list_label_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->menu_list_label_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->menu_list_label_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->menu_list_label_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->menu_list_label_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->menu_list_label_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //The custom code of menu_list.


    //Update current screen layout.
    lv_obj_update_layout(ui->menu_list);

    //Init events for screen.
    events_init_menu_list(ui);
}
