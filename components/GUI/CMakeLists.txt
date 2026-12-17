# GUI 组件：Gui Guider 生成的界面 + 字体 + 图片 + 自定义代码
#
# 注意：这里的 GLOB 是在"CMake 配置阶段"扫一次文件。
#   GG 重新生成代码、新增 setup_scr_xxx.c 之后，必须执行一次
#     idf.py reconfigure
#   否则新文件不会参与编译，链接时会报:
#     undefined reference to 'setup_scr_xxx'
#
#   （试过加 CONFIGURE_DEPENDS 让 cmake 自动重扫，但 ESP-IDF 的
#     component 属性生成会因为它的语法告警而失败，所以只能手动 reconfigure）
file(GLOB_RECURSE srcs
                    *.c
                    custom/*.c
                    generated/*.c
                    generated/guider_customer_fonts/*.c
                    generated/guider_fonts/*.c
                    generated/images/*.c
                    )

# Gui Guider 顺带导出的 MicroPython 文件，ESP-IDF 里不用
list(FILTER srcs EXCLUDE REGEX ".*[\\\\/]MicroPython[\\\\/].*")
# 备份文件不算源码
list(FILTER srcs EXCLUDE REGEX ".*\\.bak$")

set(include_dirs
    custom
    generated
    generated/guider_customer_fonts
    generated/guider_fonts
    generated/images
)

# 只需要 lvgl：GUI 的界面代码、字体、图片都是自包含的
idf_component_register(
    SRCS ${srcs}
    INCLUDE_DIRS ${include_dirs}
    REQUIRES lvgl
)
