#include "ui_internal.h"

#include <string.h>

typedef struct {
    const char *title;
    ui_page_t   page;
} page_map_t;

static const page_map_t k_page_map[] = {
    { "小说列表", PAGE_NOVEL_LIST },
    { "视频列表", PAGE_VIDEO_LIST },
    { "图片列表", PAGE_PHOTO_LIST },
    { "游戏列表", PAGE_GAME_LIST },
    { "可用升级文件", PAGE_LOCAL_OTA },
    { "切换分区", PAGE_OTA_CHANGE },
    { "ONENET云平台升级", PAGE_OUT_OTA },
    { "设置",     PAGE_SETTING_LIST },
};

ui_page_t ui_page_identify(lv_obj_t *scr)
{
    if (scr == NULL) return PAGE_UNKNOWN;

    uint32_t n = lv_obj_get_child_cnt(scr);
    for (uint32_t i = 0; i < n; i++) {
        lv_obj_t *c = lv_obj_get_child(scr, i);
        if (c == NULL || !lv_obj_check_type(c, &lv_label_class)) continue;

        const char *t = lv_label_get_text(c);
        if (t == NULL) continue;

        for (size_t k = 0; k < sizeof(k_page_map) / sizeof(k_page_map[0]); k++) {
            if (strcmp(t, k_page_map[k].title) == 0) {
                return k_page_map[k].page;
            }
        }
    }
    return PAGE_UNKNOWN;
}

lv_obj_t *ui_page_find_list(lv_obj_t *scr)
{
    if (scr == NULL) return NULL;

    uint32_t n = lv_obj_get_child_cnt(scr);
    for (uint32_t i = 0; i < n; i++) {
        lv_obj_t *c = lv_obj_get_child(scr, i);
        if (c == NULL) continue;
        if (!lv_obj_check_type(c, &lv_list_class)) continue;
        return c;
    }
    return NULL;
}
