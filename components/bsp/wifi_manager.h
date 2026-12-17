#ifndef _WIFI_MANAGER_H_
#define _WIFI_MANAGER_H_
#include <stdbool.h>
#include "esp_err.h"
#include "esp_wifi.h"

typedef enum
{
    WIFI_STATE_CONNECTED,
    WIFI_STATE_DISCONNECTED,
}WIFI_STATE;

typedef void(*p_wifi_state_callback)(WIFI_STATE state);

void wifi_manager_init(p_wifi_state_callback f);

esp_err_t wifi_manager_connect(const char* ssid,const char* password);

void wifi_manager_stop(void);

void wifi_manager_start(void);

bool wifi_manager_is_enabled(void);

#endif
