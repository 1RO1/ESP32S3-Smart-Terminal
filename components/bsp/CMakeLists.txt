idf_component_register(
    SRCS "st7789_driver.c" "cst816t_driver.c" "i2c_bus_lock.c"
         "sd3078.c" "rtc_time_service.c"
         "SD_card.c"
         "wifi_manager.c"
         "novel_progress.c"
    INCLUDE_DIRS "."
    REQUIRES driver esp_lcd nvs_flash fatfs sdmmc esp_wifi esp_netif esp_event
)
