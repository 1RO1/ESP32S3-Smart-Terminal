#ifndef _UI_INTERNAL_H_
#define _UI_INTERNAL_H_

#include "lvgl.h"
#include "SD_card.h"
#include "gui_guider.h"
#include "custom.h"

#ifdef __cplusplus
extern "C" {
#endif

extern lv_ui guider_ui;

LV_FONT_DECLARE(songti_font_16);

typedef enum {
    PAGE_UNKNOWN = 0,
    PAGE_NOVEL_LIST,
    PAGE_VIDEO_LIST,
    PAGE_PHOTO_LIST,
    PAGE_GAME_LIST,
    PAGE_SETTING_LIST,
    PAGE_LOCAL_OTA,
    PAGE_OTA_CHANGE,
    PAGE_OUT_OTA,
} ui_page_t;

ui_page_t ui_page_identify(lv_obj_t *scr);
lv_obj_t *ui_page_find_list(lv_obj_t *scr);

#define UI_NOVEL_DIR   "/sdcard/novels"
#define UI_VIDEO_DIR   "/sdcard/videos"
#define UI_IMG_DIR     "/sdcard/images"

void ui_novel_poll(void);
void ui_photo_poll(void);
bool ui_photo_is_busy(void);
void ui_wifi_poll(void);
void ui_time_poll(void);
void ui_nowadays_poll(void);
void ui_fast_setting_poll(void);
void ui_weather_poll(void);

bool ui_weather_get_summary(char *buf, size_t len);
void ui_weather_refresh(void);
void ui_video_poll(void);
void ui_game_poll(void);
void ui_ota_poll(void);
void ui_onenet_poll(void);

void ui_fw_name_set(const char *name);
const char *ui_fw_name_get(void);
void ui_power_poll(void);
void ui_power_init(void);
void ui_novel_close_file(void);

bool ui_video_is_active(void);
bool ui_ota_is_busy(void);

void ui_photo_capture_page(void);
void ui_video_capture_page(void);
void ui_novel_capture_page(void);

typedef enum {
    UI_NET_OFF = 0,
    UI_NET_ON,
    UI_NET_CONNECTING,
    UI_NET_CONNECTED,
} ui_net_state_t;

ui_net_state_t ui_net_state(void);
bool ui_net_is_wifi_on(void);
bool ui_net_set_wifi(bool on);
bool ui_net_get_saved_ssid(char *buf, size_t len);
int  ui_net_sync_result(int *age_ms);
bool ui_net_sync_inflight(void);
void ui_net_start(void);
bool ui_net_request_sync(void);
bool ui_net_connect(const char *ssid, const char *pwd);

void ui_clock_start(void);

void ui_bind_start(void);

typedef enum {
    ST_JOB_NONE = 0,
    ST_JOB_NOVEL,
    ST_JOB_IMAGE,
    ST_JOB_VIDEO,
    ST_JOB_FIRMWARE,
} st_job_t;
void ui_storage_init(void);
int  ui_storage_fetch(int job, const sd_file_list_t **out);
void ui_storage_reset(void);

#ifdef __cplusplus
}
#endif

#endif
