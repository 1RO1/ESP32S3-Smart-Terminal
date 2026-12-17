idf_component_register(
    SRCS "onenet_token.c"
         "onenet_ota.c"
    INCLUDE_DIRS "."
    REQUIRES mbedtls esp_http_client json app_update esp_rom
)
