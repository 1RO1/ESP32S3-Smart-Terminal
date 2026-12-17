#ifndef _IMG_CONVERTERS_H_
#define _IMG_CONVERTERS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "esp_jpg_decode.h"

typedef size_t (* jpg_out_cb)(void * arg, size_t index, const void* data, size_t len);

bool jpg2rgb565(const uint8_t *src, size_t src_len, uint8_t ** out,uint16_t* width,uint16_t* height, jpg_scale_t scale);

#ifdef __cplusplus
}
#endif

#endif
