# game 组件：三个独立的 LVGL 游戏控件（来自 lv_100ask 系列）
# 它们只依赖 lvgl，不依赖我们的业务代码
idf_component_register(
    SRCS "lv_100ask_2048.c" "lv_100ask_snake.c" "lv_100ask_memory_game.c"
    INCLUDE_DIRS "."
    REQUIRES lvgl
)
