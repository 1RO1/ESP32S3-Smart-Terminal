#include "wifi_manager.h"
#include <stdio.h>
#include "esp_log.h"
#include <string.h>
#include "esp_netif.h"
#include "esp_wifi.h"
#include "esp_event.h"

#define TAG     "wifi_manager"

#define MAX_CONNECT_RETRY   6
static int sta_connect_count = 0;

static p_wifi_state_callback    wifi_state_cb = NULL;

static bool is_sta_connected = false;
static volatile bool s_wifi_enabled = false;
static bool s_wifi_inited = false;

static void event_handler(void* arg, esp_event_base_t event_base,int32_t event_id, void* event_data)
{
    if(event_base == WIFI_EVENT)
    {
        switch (event_id)
        {
        case WIFI_EVENT_STA_START:
        {
            wifi_mode_t mode;
            esp_wifi_get_mode(&mode);
            if(mode == WIFI_MODE_STA)
                esp_wifi_connect();
            break;
        }
        case WIFI_EVENT_STA_CONNECTED:{

            ESP_LOGI(TAG, "Connected to AP");
            break;
        }
        case WIFI_EVENT_STA_DISCONNECTED:
            if(is_sta_connected)
            {
                if(wifi_state_cb)
                    wifi_state_cb(WIFI_STATE_DISCONNECTED);
                is_sta_connected = false;
            }
            if(sta_connect_count < MAX_CONNECT_RETRY)
            {
                wifi_mode_t mode;
                esp_wifi_get_mode(&mode);
                if(mode == WIFI_MODE_STA)
                    esp_wifi_connect();
                sta_connect_count++;
            }
            ESP_LOGI(TAG,"connect to the AP fail,retry now");
            break;
        default:
            break;
        }
    }
    if(event_base == IP_EVENT)
    {
        switch(event_id)
        {
            case IP_EVENT_STA_GOT_IP:
                ESP_LOGI(TAG,"Get ip address");
                is_sta_connected = true;
                sta_connect_count = 0;
                if(wifi_state_cb)
                    wifi_state_cb(WIFI_STATE_CONNECTED);
                break;
            default:break;
        }
    }
}

void wifi_manager_init(p_wifi_state_callback f)
{

    if (s_wifi_inited) {
        wifi_state_cb = f;
        return;
    }
    s_wifi_inited = true;

    esp_err_t ev_ret = esp_event_loop_create_default();
    if (ev_ret != ESP_OK && ev_ret != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "create event loop failed: %s", esp_err_to_name(ev_ret));
        return;
    }

    esp_err_t netif_ret = esp_netif_init();
    if (netif_ret != ESP_OK && netif_ret != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "esp_netif_init failed: %s", esp_err_to_name(netif_ret));
        return;
    }

    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT,ESP_EVENT_ANY_ID,&event_handler,NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT,IP_EVENT_STA_GOT_IP,&event_handler,NULL));

    wifi_state_cb = f;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA) );
    ESP_ERROR_CHECK(esp_wifi_start() );
    s_wifi_enabled = true;

    ESP_LOGI(TAG, "wifi_init finished.");
}

esp_err_t wifi_manager_connect(const char* ssid,const char* password)
{
    s_wifi_enabled = true;
    esp_wifi_start();
    sta_connect_count = 0;
    wifi_config_t wifi_config =
    {
        .sta =
        {
	        .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    snprintf((char*)wifi_config.sta.ssid,31,"%s",ssid);
    snprintf((char*)wifi_config.sta.password,63,"%s",password);

    esp_err_t disc_ret = esp_wifi_disconnect();
    if (disc_ret != ESP_OK && disc_ret != ESP_ERR_WIFI_NOT_CONNECT) {
        ESP_LOGW(TAG, "disconnect: %s", esp_err_to_name(disc_ret));
    }
    wifi_mode_t mode;
    esp_wifi_get_mode(&mode);
    if(mode != WIFI_MODE_STA)
    {
        ESP_ERROR_CHECK(esp_wifi_stop());
        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
        esp_wifi_start();
    }
    else
    {
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
        esp_wifi_connect();
    }
    return ESP_OK;
}

void wifi_manager_stop(void)
{
    ESP_LOGI(TAG, "Stopping WiFi...");
    s_wifi_enabled = false;
    esp_wifi_stop();
    ESP_LOGI(TAG, "WiFi stopped (esp_restart will reset it)");
}

void wifi_manager_start(void)
{
    ESP_LOGI(TAG, "Restarting WiFi...");
    s_wifi_enabled = true;
    esp_wifi_start();
    esp_wifi_connect();
    ESP_LOGI(TAG, "WiFi restart initiated");
}

bool wifi_manager_is_enabled(void)
{
    return s_wifi_enabled;
}
