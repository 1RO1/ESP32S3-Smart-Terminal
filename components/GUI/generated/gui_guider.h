/*
* Copyright 2026 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#ifndef GUI_GUIDER_H
#define GUI_GUIDER_H
#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

typedef struct
{
  
	lv_obj_t *clock_screen;
	bool clock_screen_del;
	lv_obj_t *clock_screen_cont_2;
	lv_obj_t *clock_screen_label_date;
	lv_obj_t *clock_screen_label_time;
	lv_obj_t *nowadays;
	bool nowadays_del;
	lv_obj_t *nowadays_calendar_1;
	lv_obj_t *fast_setting;
	bool fast_setting_del;
	lv_obj_t *fast_setting_btn_1;
	lv_obj_t *fast_setting_btn_1_label;
	lv_obj_t *fast_setting_btn_2;
	lv_obj_t *fast_setting_btn_2_label;
	lv_obj_t *fast_setting_slider_1;
	lv_obj_t *fast_setting_label_1;
	lv_obj_t *fast_setting_btn_3;
	lv_obj_t *fast_setting_btn_3_label;
	lv_obj_t *weather_screen;
	bool weather_screen_del;
	lv_obj_t *weather_screen_label_1;
	lv_obj_t *weather_screen_label_2;
	lv_obj_t *weather_screen_label_3;
	lv_obj_t *weather_screen_label_4;
	lv_obj_t *menu_list;
	bool menu_list_del;
	lv_obj_t *menu_list_carousel_1;
	lv_obj_t *menu_list_carousel_1_novel;
	lv_obj_t *menu_list_carousel_1_video;
	lv_obj_t *menu_list_carousel_1_photo;
	lv_obj_t *menu_list_carousel_1_setting;
	lv_obj_t *menu_list_carousel_1_game;
	lv_obj_t *menu_list_img_1;
	lv_obj_t *menu_list_label_1;
	lv_obj_t *menu_list_img_2;
	lv_obj_t *menu_list_label_2;
	lv_obj_t *menu_list_img_3;
	lv_obj_t *menu_list_label_3;
	lv_obj_t *menu_list_img_4;
	lv_obj_t *menu_list_label_4;
	lv_obj_t *menu_list_img_5;
	lv_obj_t *menu_list_label_5;
	lv_obj_t *novel_display;
	bool novel_display_del;
	lv_obj_t *novel_display_label_1;
	lv_obj_t *novel_display_spangroup_1;
	lv_span_t *novel_display_spangroup_1_span;
	lv_obj_t *novel_list;
	bool novel_list_del;
	lv_obj_t *novel_list_list_1;
	lv_obj_t *novel_list_label_1;
	lv_obj_t *video_list;
	bool video_list_del;
	lv_obj_t *video_list_list_1;
	lv_obj_t *video_list_label_1;
	lv_obj_t *video_display;
	bool video_display_del;
	lv_obj_t *photo_list;
	bool photo_list_del;
	lv_obj_t *photo_list_list_1;
	lv_obj_t *photo_list_label_1;
	lv_obj_t *photo_display;
	bool photo_display_del;
	lv_obj_t *setting_list;
	bool setting_list_del;
	lv_obj_t *setting_list_list_1;
	lv_obj_t *setting_list_list_1_item0;
	lv_obj_t *setting_list_list_1_item1;
	lv_obj_t *setting_list_list_1_item2;
	lv_obj_t *setting_list_label_1;
	lv_obj_t *time_setting;
	bool time_setting_del;
	lv_obj_t *time_setting_label_1;
	lv_obj_t *time_setting_ta_1;
	lv_obj_t *time_setting_label_2;
	lv_obj_t *time_setting_label_3;
	lv_obj_t *time_setting_label_4;
	lv_obj_t *time_setting_ta_2;
	lv_obj_t *time_setting_ta_3;
	lv_obj_t *time_setting_ta_4;
	lv_obj_t *time_setting_label_5;
	lv_obj_t *time_setting_label_6;
	lv_obj_t *time_setting_label_7;
	lv_obj_t *time_setting_ta_5;
	lv_obj_t *time_setting_ta_6;
	lv_obj_t *time_setting_btn_1;
	lv_obj_t *time_setting_btn_1_label;
	lv_obj_t *time_setting_btn_2;
	lv_obj_t *time_setting_btn_2_label;
	lv_obj_t *wifi_setting;
	bool wifi_setting_del;
	lv_obj_t *wifi_setting_label_1;
	lv_obj_t *wifi_setting_ta_1;
	lv_obj_t *wifi_setting_label_2;
	lv_obj_t *wifi_setting_label_3;
	lv_obj_t *wifi_setting_ta_2;
	lv_obj_t *wifi_setting_btn_1;
	lv_obj_t *wifi_setting_btn_1_label;
	lv_obj_t *wifi_setting_btn_2;
	lv_obj_t *wifi_setting_btn_2_label;
	lv_obj_t *ota_setting;
	bool ota_setting_del;
	lv_obj_t *ota_setting_label_1;
	lv_obj_t *ota_setting_list_1;
	lv_obj_t *ota_setting_list_1_item0;
	lv_obj_t *ota_setting_list_1_item1;
	lv_obj_t *ota_setting_list_1_item2;
	lv_obj_t *local_ota;
	bool local_ota_del;
	lv_obj_t *local_ota_label_1;
	lv_obj_t *out_ota;
	bool out_ota_del;
	lv_obj_t *out_ota_label_1;
	lv_obj_t *out_ota_label_2;
	lv_obj_t *out_ota_label_3;
	lv_obj_t *out_ota_btn_1;
	lv_obj_t *out_ota_btn_1_label;
	lv_obj_t *out_ota_label_4;
	lv_obj_t *ota_change;
	bool ota_change_del;
	lv_obj_t *ota_change_label_1;
	lv_obj_t *ota_change_label_2;
	lv_obj_t *ota_change_label_3;
	lv_obj_t *ota_change_btn_1;
	lv_obj_t *ota_change_btn_1_label;
	lv_obj_t *ota_change_btn_2;
	lv_obj_t *ota_change_btn_2_label;
	lv_obj_t *ota_change_label_4;
	lv_obj_t *game_list;
	bool game_list_del;
	lv_obj_t *game_list_list_1;
	lv_obj_t *game_list_label_1;
	lv_obj_t *game_display;
	bool game_display_del;
	lv_obj_t *g_kb_top_layer;
}lv_ui;

typedef void (*ui_setup_scr_t)(lv_ui * ui);

void ui_init_style(lv_style_t * style);

void ui_load_scr_animation(lv_ui *ui, lv_obj_t ** new_scr, bool new_scr_del, bool * old_scr_del, ui_setup_scr_t setup_scr,
                           lv_scr_load_anim_t anim_type, uint32_t time, uint32_t delay, bool is_clean, bool auto_del);

void ui_animation(void * var, int32_t duration, int32_t delay, int32_t start_value, int32_t end_value, lv_anim_path_cb_t path_cb,
                       uint16_t repeat_cnt, uint32_t repeat_delay, uint32_t playback_time, uint32_t playback_delay,
                       lv_anim_exec_xcb_t exec_cb, lv_anim_start_cb_t start_cb, lv_anim_ready_cb_t ready_cb, lv_anim_deleted_cb_t deleted_cb);


void init_scr_del_flag(lv_ui *ui);

void setup_ui(lv_ui *ui);

void init_keyboard(lv_ui *ui);

extern lv_ui guider_ui;


void setup_scr_clock_screen(lv_ui *ui);
void setup_scr_nowadays(lv_ui *ui);
void setup_scr_fast_setting(lv_ui *ui);
void setup_scr_weather_screen(lv_ui *ui);
void setup_scr_menu_list(lv_ui *ui);
void setup_scr_novel_display(lv_ui *ui);
void setup_scr_novel_list(lv_ui *ui);
void setup_scr_video_list(lv_ui *ui);
void setup_scr_video_display(lv_ui *ui);
void setup_scr_photo_list(lv_ui *ui);
void setup_scr_photo_display(lv_ui *ui);
void setup_scr_setting_list(lv_ui *ui);
void setup_scr_time_setting(lv_ui *ui);
void setup_scr_wifi_setting(lv_ui *ui);
void setup_scr_ota_setting(lv_ui *ui);
void setup_scr_local_ota(lv_ui *ui);
void setup_scr_out_ota(lv_ui *ui);
void setup_scr_ota_change(lv_ui *ui);
void setup_scr_game_list(lv_ui *ui);
void setup_scr_game_display(lv_ui *ui);

LV_IMG_DECLARE(_IMAGE_48_240x284);

LV_IMG_DECLARE(_IMAGE_48_240x284);
LV_IMG_DECLARE(_book_96_alpha_96x96);
LV_IMG_DECLARE(_video_96_alpha_96x96);
LV_IMG_DECLARE(_camera_96_alpha_96x96);
LV_IMG_DECLARE(_briefcase_96_alpha_96x96);
LV_IMG_DECLARE(_gamepad_96_alpha_96x96);

LV_FONT_DECLARE(lv_font_montserratMedium_22)
LV_FONT_DECLARE(lv_font_montserratMedium_30)
LV_FONT_DECLARE(lv_font_montserratMedium_12)
LV_FONT_DECLARE(lv_font_montserratMedium_16)
LV_FONT_DECLARE(lv_font_SourceHanSerifSC_Regular_18)
LV_FONT_DECLARE(lv_font_SourceHanSerifSC_Regular_24)
LV_FONT_DECLARE(lv_font_Amiko_Regular_12)
LV_FONT_DECLARE(lv_font_SourceHanSerifSC_Regular_16)
LV_FONT_DECLARE(lv_font_montserratMedium_25)
LV_FONT_DECLARE(lv_font_SourceHanSerifSC_Regular_20)


#ifdef __cplusplus
}
#endif
#endif
