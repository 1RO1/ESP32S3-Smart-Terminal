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



void setup_scr_photo_display(lv_ui *ui)
{
    //Write codes photo_display
    ui->photo_display = lv_obj_create(NULL);
    lv_obj_set_size(ui->photo_display, 240, 284);
    lv_obj_set_scrollbar_mode(ui->photo_display, LV_SCROLLBAR_MODE_OFF);

    //Write style for photo_display, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->photo_display, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->photo_display, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->photo_display, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);


    //The custom code of photo_display.


    //Update current screen layout.
    lv_obj_update_layout(ui->photo_display);

    //Init events for screen.
    events_init_photo_display(ui);
}
