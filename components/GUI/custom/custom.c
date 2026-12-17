/*
* Copyright 2023 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/


/*********************
 *      INCLUDES
 *********************/
#include <stdio.h>
#include <stdint.h>
#include "lvgl.h"
#include "custom.h"

/* 全字库（5242 个汉字）。
 * 静态界面文字用 Gui Guider 生成的小字库就够，
 * 但 SD 卡文件名 / 小说正文是任意汉字，必须用全字库。
 * 这个字体文件放在 custom/ 目录下，custom.mk 会自动编译，Gui Guider 不会动它。 */
LV_FONT_DECLARE(songti_font_16);

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

/**********************
 *  STATIC VARIABLES
 **********************/

/**
 * 在某个界面里找第一个 List 控件
 *
 * 不依赖 Gui Guider 生成出来的成员名（ui->novel_list_list_1），
 * 所以在 Gui Guider 里给 List 改名、或者重新拖一个 List，这里都不用改。
 */
lv_obj_t *ui_find_list(lv_obj_t *scr)
{
    if (scr == NULL) return NULL;

    uint32_t cnt = lv_obj_get_child_cnt(scr);
    for (uint32_t i = 0; i < cnt; i++) {
        lv_obj_t *child = lv_obj_get_child(scr, i);
        if (lv_obj_check_type(child, &lv_list_class)) {
            return child;
        }
    }
    return NULL;
}

/**
 * 用一组字符串填充 List 控件
 *
 * 只管"加几项、写什么字、点了干什么"：
 * 字体、字号、行高、圆角、边框、背景全部来自 Gui Guider 里 List 控件的 Button 样式，
 * 加进来的每一项会自动套用。
 *
 * @param list     List 控件（用 ui_find_list() 从界面里拿到）
 * @param texts    字符串数组
 * @param count    数量
 * @param on_click 点击回调（可为 NULL），item 序号会通过 user_data 传进去：
 *                 int idx = (int)(intptr_t)lv_event_get_user_data(e);
 */
void ui_list_fill_texts(lv_obj_t *list, const char *const *texts, int count,
                        lv_event_cb_t on_click)
{
    if (list == NULL || texts == NULL || count <= 0) return;

    lv_obj_clean(list); /* 先清掉 Gui Guider 生成的静态项 */

    /* 行间距：Gui Guider 的样式面板里没有 pad_row 这一项，只能代码设 */
    lv_obj_set_style_pad_row(list, 4, 0);

    for (int i = 0; i < count; i++) {
        lv_obj_t *btn = lv_list_add_btn(list, NULL, texts[i]);
        if (btn == NULL) continue;

        /* 中文用全字库，避免 Gui Guider 子集字库缺字 */
        lv_obj_set_style_text_font(btn, &songti_font_16, 0);

        if (on_click != NULL) {
            lv_obj_add_event_cb(btn, on_click, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        }
    }
}

/**
 * List 空的时候显示一行提示
 */
void ui_list_show_empty(lv_obj_t *list, const char *text)
{
    if (list == NULL || text == NULL) return;

    lv_obj_clean(list);
    lv_obj_t *label = lv_list_add_text(list, text);
    if (label != NULL) {
        lv_obj_set_style_text_font(label, &songti_font_16, 0);
    }
}

/**
 * Create a demo application
 */

void custom_init(lv_ui *ui)
{
    (void)ui;

    /* 这里留空。
     * 需要"开机就做一次"的事情放这里，比如：
     *   - 把某些界面控件预先准备好
     *   - 注册全局事件
     * 列表数据这类依赖"界面已创建"的动作不要放这里（界面是懒加载的），
     * 应该在拿到数据、准备切屏时再调 ui_list_fill_texts()。 */
}
