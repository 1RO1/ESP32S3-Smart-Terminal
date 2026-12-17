# jpeg 组件：把 MJPEG 的每一帧（JPEG）解码成 RGB565
# 解码用 ESP32-S3 ROM 里的 tjpgd（不占 flash，速度快）
idf_component_register(
    SRCS "esp_jpg_decode.c" "to_bmp.c"
    INCLUDE_DIRS "."
    REQUIRES esp_rom
)
