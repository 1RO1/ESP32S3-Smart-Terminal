#ifndef _LV_PORT_MIN_H_
#define _LV_PORT_MIN_H_

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void lv_port_min_init(void);

extern volatile uint32_t g_lv_flush_count;
extern volatile uint32_t g_lv_flush_us;
extern volatile uint32_t g_ui_handler_us;

void lv_port_set_full_refresh(bool on);

void lv_port_prealloc_draw_buf(void);

#ifdef __cplusplus
}
#endif

#endif
