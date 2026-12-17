idf_component_register(
    SRCS "main.c"
         "app_ui.c"
    INCLUDE_DIRS "."
    REQUIRES ui lvgl GUI bsp nvs_flash esp_timer
)
