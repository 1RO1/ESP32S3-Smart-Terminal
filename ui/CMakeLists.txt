idf_component_register(
    SRCS "lv_port_min.c"

         "ui_bind.c"
         "ui_page.c"
         "ui_clock.c"
         "ui_nowadays.c"
         "ui_novel.c"
         "ui_photo.c"
         "ui_video.c"
         "ui_weather.c"
         "ui_wifi.c"
         "ui_time.c"
         "ui_fast_setting.c"
         "ui_net.c"
         "ui_game.c"
         "ui_ota.c"
         "ui_power.c"
         "ui_storage.c"
         "ui_onenet.c"
    INCLUDE_DIRS "."
    REQUIRES lvgl GUI bsp game jpeg onenet
             lwip esp_wifi esp_netif
             esp_http_client json esp-tls mbedtls
             esp_timer app_update esp_hw_support
)
