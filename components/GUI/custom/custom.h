/*
* Copyright 2023 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#ifndef __CUSTOM_H_
#define __CUSTOM_H_
#ifdef __cplusplus
extern "C" {
#endif

#include "gui_guider.h"

void custom_init(lv_ui *ui);

/* ---- 列表填充工具（不依赖 Gui Guider 生成的成员名）---- */

/** 在界面里找第一个 List 控件 */
lv_obj_t *ui_find_list(lv_obj_t *scr);

/** 用一组字符串填充 List；on_click 可为 NULL，序号通过 user_data 传入 */
void ui_list_fill_texts(lv_obj_t *list, const char *const *texts, int count,
                        lv_event_cb_t on_click);

/** List 空的时候显示一行提示 */
void ui_list_show_empty(lv_obj_t *list, const char *text);


#ifdef __cplusplus
}
#endif
#endif /* EVENT_CB_H_ */
