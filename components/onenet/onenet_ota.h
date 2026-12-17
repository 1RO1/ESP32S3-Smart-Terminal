#ifndef _ONENET_OTA_H_
#define _ONENET_OTA_H_

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#define ONENET_PRODUCT_ID   "YOUR_ONENET_PRODUCT_ID"
#define ONENET_DEVICE_NAME  "YOUR_ONENET_DEVICE_NAME"
#define ONENET_ACCESS_KEY   "YOUR_ONENET_ACCESS_KEY"

#define ONENET_API_HOST     "iot-api.heclouds.com"

#define ONENET_OTA_TYPE     2

#define ONENET_TOKEN_EXP    1924833600u

#define ONENET_EXPECTED_PROJECT  "my_watch"

#define ONENET_HTTP_TIMEOUT_MS  10000

typedef enum {
    ONENET_IDLE = 0,
    ONENET_CHECKING,
    ONENET_READY,
    ONENET_DOWNLOADING,
    ONENET_DONE,
    ONENET_NO_UPDATE,
    ONENET_FAIL,
} onenet_state_t;

typedef enum {
    ONENET_ERR_NONE = 0,
    ONENET_ERR_NO_WIFI,
    ONENET_ERR_NET,
    ONENET_ERR_AUTH,
    ONENET_ERR_PARAM,
    ONENET_ERR_NO_TASK,
    ONENET_ERR_IMAGE,
    ONENET_ERR_FLASH,
    ONENET_ERR_INTERNAL,
} onenet_err_t;

esp_err_t onenet_ota_check_start(void);

esp_err_t onenet_ota_download_start(void);

onenet_state_t onenet_ota_state(void);

int onenet_ota_progress(void);

const char *onenet_ota_target_version(void);

const char *onenet_ota_message(void);

void onenet_ota_reset(void);

#endif
