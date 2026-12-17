# Copyright 2026 NXP
# NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
# accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
# activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
# comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
# terms, then you may not retain, install, activate or otherwise use the software.

import SDL
import utime as time
import usys as sys
import lvgl as lv
import lodepng as png
import ustruct
import fs_driver

lv.init()
SDL.init(w=240,h=284)

# Register SDL display driver.
disp_buf1 = lv.disp_draw_buf_t()
buf1_1 = bytearray(240*284*4)
disp_buf1.init(buf1_1, None, len(buf1_1)//4)
disp_drv = lv.disp_drv_t()
disp_drv.init()
disp_drv.draw_buf = disp_buf1
disp_drv.flush_cb = SDL.monitor_flush
disp_drv.hor_res = 240
disp_drv.ver_res = 284
disp_drv.register()

# Regsiter SDL mouse driver
indev_drv = lv.indev_drv_t()
indev_drv.init()
indev_drv.type = lv.INDEV_TYPE.POINTER
indev_drv.read_cb = SDL.mouse_read
indev_drv.register()

fs_drv = lv.fs_drv_t()
fs_driver.fs_register(fs_drv, 'Z')

# Below: Taken from https://github.com/lvgl/lv_binding_micropython/blob/master/driver/js/imagetools.py#L22-L94

COLOR_SIZE = lv.color_t.__SIZE__
COLOR_IS_SWAPPED = hasattr(lv.color_t().ch,'green_h')

class lodepng_error(RuntimeError):
    def __init__(self, err):
        if type(err) is int:
            super().__init__(png.error_text(err))
        else:
            super().__init__(err)

# Parse PNG file header
# Taken from https://github.com/shibukawa/imagesize_py/blob/ffef30c1a4715c5acf90e8945ceb77f4a2ed2d45/imagesize.py#L63-L85

def get_png_info(decoder, src, header):
    # Only handle variable image types

    if lv.img.src_get_type(src) != lv.img.SRC.VARIABLE:
        return lv.RES.INV

    data = lv.img_dsc_t.__cast__(src).data
    if data == None:
        return lv.RES.INV

    png_header = bytes(data.__dereference__(24))

    if png_header.startswith(b'\211PNG\r\n\032\n'):
        if png_header[12:16] == b'IHDR':
            start = 16
        # Maybe this is for an older PNG version.
        else:
            start = 8
        try:
            width, height = ustruct.unpack(">LL", png_header[start:start+8])
        except ustruct.error:
            return lv.RES.INV
    else:
        return lv.RES.INV

    header.always_zero = 0
    header.w = width
    header.h = height
    header.cf = lv.img.CF.TRUE_COLOR_ALPHA

    return lv.RES.OK

def convert_rgba8888_to_bgra8888(img_view):
    for i in range(0, len(img_view), lv.color_t.__SIZE__):
        ch = lv.color_t.__cast__(img_view[i:i]).ch
        ch.red, ch.blue = ch.blue, ch.red

# Read and parse PNG file

def open_png(decoder, dsc):
    img_dsc = lv.img_dsc_t.__cast__(dsc.src)
    png_data = img_dsc.data
    png_size = img_dsc.data_size
    png_decoded = png.C_Pointer()
    png_width = png.C_Pointer()
    png_height = png.C_Pointer()
    error = png.decode32(png_decoded, png_width, png_height, png_data, png_size)
    if error:
        raise lodepng_error(error)
    img_size = png_width.int_val * png_height.int_val * 4
    img_data = png_decoded.ptr_val
    img_view = img_data.__dereference__(img_size)

    if COLOR_SIZE == 4:
        convert_rgba8888_to_bgra8888(img_view)
    else:
        raise lodepng_error("Error: Color mode not supported yet!")

    dsc.img_data = img_data
    return lv.RES.OK

# Above: Taken from https://github.com/lvgl/lv_binding_micropython/blob/master/driver/js/imagetools.py#L22-L94

decoder = lv.img.decoder_create()
decoder.info_cb = get_png_info
decoder.open_cb = open_png

def anim_x_cb(obj, v):
    obj.set_x(v)

def anim_y_cb(obj, v):
    obj.set_y(v)

def anim_width_cb(obj, v):
    obj.set_width(v)

def anim_height_cb(obj, v):
    obj.set_height(v)

def anim_img_zoom_cb(obj, v):
    obj.set_zoom(v)

def anim_img_rotate_cb(obj, v):
    obj.set_angle(v)

global_font_cache = {}
def test_font(font_family, font_size):
    global global_font_cache
    if font_family + str(font_size) in global_font_cache:
        return global_font_cache[font_family + str(font_size)]
    if font_size % 2:
        candidates = [
            (font_family, font_size),
            (font_family, font_size-font_size%2),
            (font_family, font_size+font_size%2),
            ("montserrat", font_size-font_size%2),
            ("montserrat", font_size+font_size%2),
            ("montserrat", 16)
        ]
    else:
        candidates = [
            (font_family, font_size),
            ("montserrat", font_size),
            ("montserrat", 16)
        ]
    for (family, size) in candidates:
        try:
            if eval(f'lv.font_{family}_{size}'):
                global_font_cache[font_family + str(font_size)] = eval(f'lv.font_{family}_{size}')
                if family != font_family or size != font_size:
                    print(f'WARNING: lv.font_{family}_{size} is used!')
                return eval(f'lv.font_{family}_{size}')
        except AttributeError:
            try:
                load_font = lv.font_load(f"Z:MicroPython/lv_font_{family}_{size}.fnt")
                global_font_cache[font_family + str(font_size)] = load_font
                return load_font
            except:
                if family == font_family and size == font_size:
                    print(f'WARNING: lv.font_{family}_{size} is NOT supported!')

global_image_cache = {}
def load_image(file):
    global global_image_cache
    if file in global_image_cache:
        return global_image_cache[file]
    try:
        with open(file,'rb') as f:
            data = f.read()
    except:
        print(f'Could not open {file}')
        sys.exit()

    img = lv.img_dsc_t({
        'data_size': len(data),
        'data': data
    })
    global_image_cache[file] = img
    return img

def calendar_event_handler(e,obj):
    code = e.get_code()

    if code == lv.EVENT.VALUE_CHANGED:
        source = e.get_current_target()
        date = lv.calendar_date_t()
        if source.get_pressed_date(date) == lv.RES.OK:
            source.set_highlighted_dates([date], 1)

def spinbox_increment_event_cb(e, obj):
    code = e.get_code()
    if code == lv.EVENT.SHORT_CLICKED or code == lv.EVENT.LONG_PRESSED_REPEAT:
        obj.increment()
def spinbox_decrement_event_cb(e, obj):
    code = e.get_code()
    if code == lv.EVENT.SHORT_CLICKED or code == lv.EVENT.LONG_PRESSED_REPEAT:
        obj.decrement()

def digital_clock_cb(timer, obj, current_time, show_second, use_ampm):
    hour = int(current_time[0])
    minute = int(current_time[1])
    second = int(current_time[2])
    ampm = current_time[3]
    second = second + 1
    if second == 60:
        second = 0
        minute = minute + 1
        if minute == 60:
            minute = 0
            hour = hour + 1
            if use_ampm:
                if hour == 12:
                    if ampm == 'AM':
                        ampm = 'PM'
                    elif ampm == 'PM':
                        ampm = 'AM'
                if hour > 12:
                    hour = hour % 12
    hour = hour % 24
    if use_ampm:
        if show_second:
            obj.set_text("%d:%02d:%02d %s" %(hour, minute, second, ampm))
        else:
            obj.set_text("%d:%02d %s" %(hour, minute, ampm))
    else:
        if show_second:
            obj.set_text("%d:%02d:%02d" %(hour, minute, second))
        else:
            obj.set_text("%d:%02d" %(hour, minute))
    current_time[0] = hour
    current_time[1] = minute
    current_time[2] = second
    current_time[3] = ampm

def analog_clock_cb(timer, obj):
    datetime = time.localtime()
    hour = datetime[3]
    if hour >= 12: hour = hour - 12
    obj.set_time(hour, datetime[4], datetime[5])

def datetext_event_handler(e, obj):
    code = e.get_code()
    target = e.get_target()
    if code == lv.EVENT.FOCUSED:
        if obj is None:
            bg = lv.layer_top()
            bg.add_flag(lv.obj.FLAG.CLICKABLE)
            obj = lv.calendar(bg)
            scr = target.get_screen()
            scr_height = scr.get_height()
            scr_width = scr.get_width()
            obj.set_size(int(scr_width * 0.8), int(scr_height * 0.8))
            datestring = target.get_text()
            year = int(datestring.split('/')[0])
            month = int(datestring.split('/')[1])
            day = int(datestring.split('/')[2])
            obj.set_showed_date(year, month)
            highlighted_days=[lv.calendar_date_t({'year':year, 'month':month, 'day':day})]
            obj.set_highlighted_dates(highlighted_days, 1)
            obj.align(lv.ALIGN.CENTER, 0, 0)
            lv.calendar_header_arrow(obj)
            obj.add_event_cb(lambda e: datetext_calendar_event_handler(e, target), lv.EVENT.ALL, None)
            scr.update_layout()

def datetext_calendar_event_handler(e, obj):
    code = e.get_code()
    target = e.get_current_target()
    if code == lv.EVENT.VALUE_CHANGED:
        date = lv.calendar_date_t()
        if target.get_pressed_date(date) == lv.RES.OK:
            obj.set_text(f"{date.year}/{date.month}/{date.day}")
            bg = lv.layer_top()
            bg.clear_flag(lv.obj.FLAG.CLICKABLE)
            bg.set_style_bg_opa(lv.OPA.TRANSP, 0)
            target.delete()

def ta_event_cb(e,kb):
    code = e.get_code()
    ta = e.get_target()
    if code == lv.EVENT.FOCUSED:
        kb.keyboard_set_textarea(ta)
        kb.move_foreground()
        kb.clear_flag(lv.obj.FLAG.HIDDEN)

    if code == lv.EVENT.DEFOCUSED:
        kb.keyboard_set_textarea(None)
        kb.move_background()
        kb.add_flag(lv.obj.FLAG.HIDDEN)

# Create clock_screen
clock_screen = lv.obj()
g_kb_clock_screen = lv.zh_keyboard(clock_screen, test_font("SourceHanSerifSC_Regular", 18))
g_kb_clock_screen.add_event_cb(lambda e: ta_event_cb(e, g_kb_clock_screen), lv.EVENT.ALL, None)
g_kb_clock_screen.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_clock_screen.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen.set_size(240, 284)
clock_screen.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for clock_screen, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
clock_screen.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create clock_screen_cont_2
clock_screen_cont_2 = lv.obj(clock_screen)
clock_screen_cont_2.set_pos(0, 0)
clock_screen_cont_2.set_size(240, 284)
clock_screen_cont_2.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for clock_screen_cont_2, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
clock_screen_cont_2.set_style_border_width(2, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_cont_2.set_style_border_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_cont_2.set_style_border_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_cont_2.set_style_border_side(lv.BORDER_SIDE.FULL, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_cont_2.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_cont_2.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_cont_2.set_style_bg_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_cont_2.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_cont_2.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_cont_2.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_cont_2.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_cont_2.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_cont_2.set_style_bg_img_src("B:MicroPython/_IMAGE_48_240x284.bin", lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_cont_2.set_style_bg_img_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_cont_2.set_style_bg_img_recolor_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_cont_2.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
# Create clock_screen_label_date
clock_screen_label_date = lv.label(clock_screen_cont_2)
clock_screen_label_date.set_text("2026\n10/18")
clock_screen_label_date.set_long_mode(lv.label.LONG.WRAP)
clock_screen_label_date.set_width(lv.pct(100))
clock_screen_label_date.set_pos(13, 3)
clock_screen_label_date.set_size(77, 44)
# Set style for clock_screen_label_date, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
clock_screen_label_date.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_date.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_date.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_date.set_style_text_font(test_font("montserratMedium", 22), lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_date.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_date.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_date.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_date.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_date.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_date.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_date.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_date.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_date.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_date.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create clock_screen_label_time
clock_screen_label_time = lv.label(clock_screen_cont_2)
clock_screen_label_time.set_text("13:14")
clock_screen_label_time.set_long_mode(lv.label.LONG.WRAP)
clock_screen_label_time.set_width(lv.pct(100))
clock_screen_label_time.set_pos(137, 6)
clock_screen_label_time.set_size(87, 44)
# Set style for clock_screen_label_time, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
clock_screen_label_time.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_time.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_time.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_time.set_style_text_font(test_font("montserratMedium", 33), lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_time.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_time.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_time.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_time.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_time.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_time.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_time.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_time.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_time.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_label_time.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create clock_screen_spangroup_1
clock_screen_spangroup_1 = lv.spangroup(clock_screen)
clock_screen_spangroup_1.set_align(lv.TEXT_ALIGN.LEFT)
clock_screen_spangroup_1.set_overflow(lv.SPAN_OVERFLOW.CLIP)
clock_screen_spangroup_1.set_mode(lv.SPAN_MODE.BREAK)
# create spans
clock_screen_spangroup_1.set_pos(20, 92)
clock_screen_spangroup_1.set_size(200, 100)
clock_screen_spangroup_1.refr_mode()
# Set style for clock_screen_spangroup_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
clock_screen_spangroup_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_spangroup_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_spangroup_1.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_spangroup_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_spangroup_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_spangroup_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_spangroup_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
clock_screen_spangroup_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

clock_screen.update_layout()
# Create fast_setting
fast_setting = lv.obj()
g_kb_fast_setting = lv.zh_keyboard(fast_setting, test_font("SourceHanSerifSC_Regular", 18))
g_kb_fast_setting.add_event_cb(lambda e: ta_event_cb(e, g_kb_fast_setting), lv.EVENT.ALL, None)
g_kb_fast_setting.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_fast_setting.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting.set_size(240, 284)
fast_setting.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for fast_setting, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
fast_setting.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting.set_style_bg_color(lv.color_hex(0x364965), lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting.set_style_bg_img_src("B:MicroPython/_IMAGE_48_240x284.bin", lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting.set_style_bg_img_opa(16, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting.set_style_bg_img_recolor_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create fast_setting_btn_1
fast_setting_btn_1 = lv.btn(fast_setting)
fast_setting_btn_1_label = lv.label(fast_setting_btn_1)
fast_setting_btn_1_label.set_text("wifi")
fast_setting_btn_1_label.set_long_mode(lv.label.LONG.WRAP)
fast_setting_btn_1_label.set_width(lv.pct(100))
fast_setting_btn_1_label.align(lv.ALIGN.CENTER, 0, 0)
fast_setting_btn_1.set_style_pad_all(0, lv.STATE.DEFAULT)
fast_setting_btn_1.set_pos(10, 49)
fast_setting_btn_1.set_size(100, 50)
# Set style for fast_setting_btn_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
fast_setting_btn_1.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_1.set_style_bg_color(lv.color_hex(0x296ca3), lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_1.set_style_radius(16, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_1.set_style_text_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_1.set_style_text_font(test_font("montserratMedium", 16), lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create fast_setting_btn_2
fast_setting_btn_2 = lv.btn(fast_setting)
fast_setting_btn_2_label = lv.label(fast_setting_btn_2)
fast_setting_btn_2_label.set_text("sync")
fast_setting_btn_2_label.set_long_mode(lv.label.LONG.WRAP)
fast_setting_btn_2_label.set_width(lv.pct(100))
fast_setting_btn_2_label.align(lv.ALIGN.CENTER, 0, 0)
fast_setting_btn_2.set_style_pad_all(0, lv.STATE.DEFAULT)
fast_setting_btn_2.set_pos(130, 49)
fast_setting_btn_2.set_size(100, 50)
# Set style for fast_setting_btn_2, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
fast_setting_btn_2.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_2.set_style_bg_color(lv.color_hex(0x296ca3), lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_2.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_2.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_2.set_style_radius(16, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_2.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_2.set_style_text_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_2.set_style_text_font(test_font("montserratMedium", 16), lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_2.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_2.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create fast_setting_slider_1
fast_setting_slider_1 = lv.slider(fast_setting)
fast_setting_slider_1.set_range(0, 100)
fast_setting_slider_1.set_mode(lv.slider.MODE.NORMAL)
fast_setting_slider_1.set_value(50, lv.ANIM.OFF)
fast_setting_slider_1.set_pos(41, 204)
fast_setting_slider_1.set_size(156, 8)
# Set style for fast_setting_slider_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
fast_setting_slider_1.set_style_bg_opa(60, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_slider_1.set_style_bg_color(lv.color_hex(0x2195f6), lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_slider_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_slider_1.set_style_radius(8, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_slider_1.set_style_outline_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_slider_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for fast_setting_slider_1, Part: lv.PART.INDICATOR, State: lv.STATE.DEFAULT.
fast_setting_slider_1.set_style_bg_opa(255, lv.PART.INDICATOR|lv.STATE.DEFAULT)
fast_setting_slider_1.set_style_bg_color(lv.color_hex(0x2195f6), lv.PART.INDICATOR|lv.STATE.DEFAULT)
fast_setting_slider_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.INDICATOR|lv.STATE.DEFAULT)
fast_setting_slider_1.set_style_radius(8, lv.PART.INDICATOR|lv.STATE.DEFAULT)

# Set style for fast_setting_slider_1, Part: lv.PART.KNOB, State: lv.STATE.DEFAULT.
fast_setting_slider_1.set_style_bg_opa(255, lv.PART.KNOB|lv.STATE.DEFAULT)
fast_setting_slider_1.set_style_bg_color(lv.color_hex(0x2195f6), lv.PART.KNOB|lv.STATE.DEFAULT)
fast_setting_slider_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.KNOB|lv.STATE.DEFAULT)
fast_setting_slider_1.set_style_radius(8, lv.PART.KNOB|lv.STATE.DEFAULT)

# Create fast_setting_label_1
fast_setting_label_1 = lv.label(fast_setting)
fast_setting_label_1.set_text("lightness")
fast_setting_label_1.set_long_mode(lv.label.LONG.WRAP)
fast_setting_label_1.set_width(lv.pct(100))
fast_setting_label_1.set_pos(66, 228)
fast_setting_label_1.set_size(100, 23)
# Set style for fast_setting_label_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
fast_setting_label_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_label_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_label_1.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_label_1.set_style_text_font(test_font("montserratMedium", 16), lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_label_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_label_1.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_label_1.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_label_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_label_1.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_label_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_label_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_label_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_label_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_label_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create fast_setting_btn_3
fast_setting_btn_3 = lv.btn(fast_setting)
fast_setting_btn_3_label = lv.label(fast_setting_btn_3)
fast_setting_btn_3_label.set_text("weather")
fast_setting_btn_3_label.set_long_mode(lv.label.LONG.WRAP)
fast_setting_btn_3_label.set_width(lv.pct(100))
fast_setting_btn_3_label.align(lv.ALIGN.CENTER, 0, 0)
fast_setting_btn_3.set_style_pad_all(0, lv.STATE.DEFAULT)
fast_setting_btn_3.set_pos(10, 121)
fast_setting_btn_3.set_size(220, 50)
# Set style for fast_setting_btn_3, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
fast_setting_btn_3.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_3.set_style_bg_color(lv.color_hex(0x296ca3), lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_3.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_3.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_3.set_style_radius(16, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_3.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_3.set_style_text_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_3.set_style_text_font(test_font("montserratMedium", 16), lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_3.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
fast_setting_btn_3.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)

fast_setting.update_layout()
# Create weather_screen
weather_screen = lv.obj()
g_kb_weather_screen = lv.zh_keyboard(weather_screen, test_font("SourceHanSerifSC_Regular", 18))
g_kb_weather_screen.add_event_cb(lambda e: ta_event_cb(e, g_kb_weather_screen), lv.EVENT.ALL, None)
g_kb_weather_screen.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_weather_screen.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen.set_size(240, 284)
weather_screen.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for weather_screen, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
weather_screen.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create weather_screen_label_1
weather_screen_label_1 = lv.label(weather_screen)
weather_screen_label_1.set_text("城市：")
weather_screen_label_1.set_long_mode(lv.label.LONG.WRAP)
weather_screen_label_1.set_width(lv.pct(100))
weather_screen_label_1.set_pos(20, 50)
weather_screen_label_1.set_size(56, 24)
# Set style for weather_screen_label_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
weather_screen_label_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_1.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_1.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_1.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_1.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_1.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create weather_screen_label_2
weather_screen_label_2 = lv.label(weather_screen)
weather_screen_label_2.set_text("天气：")
weather_screen_label_2.set_long_mode(lv.label.LONG.WRAP)
weather_screen_label_2.set_width(lv.pct(100))
weather_screen_label_2.set_pos(20, 100)
weather_screen_label_2.set_size(56, 24)
# Set style for weather_screen_label_2, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
weather_screen_label_2.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_2.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_2.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_2.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_2.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_2.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_2.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_2.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_2.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_2.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_2.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_2.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_2.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_2.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create weather_screen_label_3
weather_screen_label_3 = lv.label(weather_screen)
weather_screen_label_3.set_text("温度：")
weather_screen_label_3.set_long_mode(lv.label.LONG.WRAP)
weather_screen_label_3.set_width(lv.pct(100))
weather_screen_label_3.set_pos(20, 150)
weather_screen_label_3.set_size(56, 24)
# Set style for weather_screen_label_3, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
weather_screen_label_3.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_3.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_3.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_3.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_3.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_3.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_3.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_3.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_3.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_3.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_3.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_3.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_3.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_3.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create weather_screen_label_4
weather_screen_label_4 = lv.label(weather_screen)
weather_screen_label_4.set_text("湿度：")
weather_screen_label_4.set_long_mode(lv.label.LONG.WRAP)
weather_screen_label_4.set_width(lv.pct(100))
weather_screen_label_4.set_pos(20, 200)
weather_screen_label_4.set_size(56, 24)
# Set style for weather_screen_label_4, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
weather_screen_label_4.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_4.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_4.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_4.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_4.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_4.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_4.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_4.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_4.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_4.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_4.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_4.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_4.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
weather_screen_label_4.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

weather_screen.update_layout()
# Create menu_list
menu_list = lv.obj()
g_kb_menu_list = lv.zh_keyboard(menu_list, test_font("SourceHanSerifSC_Regular", 18))
g_kb_menu_list.add_event_cb(lambda e: ta_event_cb(e, g_kb_menu_list), lv.EVENT.ALL, None)
g_kb_menu_list.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_menu_list.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list.set_size(240, 284)
menu_list.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for menu_list, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
menu_list.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list.set_style_bg_color(lv.color_hex(0xfafafa), lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create menu_list_carousel_1
menu_list_carousel_1 = lv.carousel(menu_list)
menu_list_carousel_1.set_element_width(150)
menu_list_carousel_1.set_size(240, 284)
menu_list_carousel_1_novel = menu_list_carousel_1.add_element(0)
menu_list_carousel_1_video = menu_list_carousel_1.add_element(1)
menu_list_carousel_1_photo = menu_list_carousel_1.add_element(2)
menu_list_carousel_1_setting = menu_list_carousel_1.add_element(3)
menu_list_carousel_1_game = menu_list_carousel_1.add_element(4)
menu_list_carousel_1.set_pos(0, 0)
menu_list_carousel_1.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for menu_list_carousel_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
menu_list_carousel_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_carousel_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_carousel_1.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_carousel_1.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_carousel_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
# Set style for menu_list_carousel_1, Part: lv.PART.SCROLLBAR, State: lv.STATE.DEFAULT.
menu_list_carousel_1.set_style_bg_opa(0, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
menu_list_carousel_1.set_style_radius(0, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
# Set style for menu_list_carousel_1, Part: lv.PART.ITEMS, State: lv.STATE.DEFAULT.
style_menu_list_carousel_1_extra_element_items_default = lv.style_t()
style_menu_list_carousel_1_extra_element_items_default.init()
style_menu_list_carousel_1_extra_element_items_default.set_shadow_width(0)
style_menu_list_carousel_1_extra_element_items_default.set_bg_opa(0)
style_menu_list_carousel_1_extra_element_items_default.set_outline_width(0)
style_menu_list_carousel_1_extra_element_items_default.set_border_width(0)
style_menu_list_carousel_1_extra_element_items_default.set_radius(5)
menu_list_carousel_1_game.add_style(style_menu_list_carousel_1_extra_element_items_default, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_carousel_1_setting.add_style(style_menu_list_carousel_1_extra_element_items_default, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_carousel_1_photo.add_style(style_menu_list_carousel_1_extra_element_items_default, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_carousel_1_video.add_style(style_menu_list_carousel_1_extra_element_items_default, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_carousel_1_novel.add_style(style_menu_list_carousel_1_extra_element_items_default, lv.PART.MAIN|lv.STATE.DEFAULT)
# Set style for menu_list_carousel_1, Part: lv.PART.ITEMS, State: lv.STATE.FOCUSED.
style_menu_list_carousel_1_extra_element_items_focused = lv.style_t()
style_menu_list_carousel_1_extra_element_items_focused.init()
style_menu_list_carousel_1_extra_element_items_focused.set_bg_opa(0)
style_menu_list_carousel_1_extra_element_items_focused.set_outline_width(0)
style_menu_list_carousel_1_extra_element_items_focused.set_border_width(0)
style_menu_list_carousel_1_extra_element_items_focused.set_radius(5)
style_menu_list_carousel_1_extra_element_items_focused.set_shadow_width(0)
menu_list_carousel_1_game.add_style(style_menu_list_carousel_1_extra_element_items_focused, lv.PART.MAIN|lv.STATE.FOCUSED)
menu_list_carousel_1_setting.add_style(style_menu_list_carousel_1_extra_element_items_focused, lv.PART.MAIN|lv.STATE.FOCUSED)
menu_list_carousel_1_photo.add_style(style_menu_list_carousel_1_extra_element_items_focused, lv.PART.MAIN|lv.STATE.FOCUSED)
menu_list_carousel_1_video.add_style(style_menu_list_carousel_1_extra_element_items_focused, lv.PART.MAIN|lv.STATE.FOCUSED)
menu_list_carousel_1_novel.add_style(style_menu_list_carousel_1_extra_element_items_focused, lv.PART.MAIN|lv.STATE.FOCUSED)

# Create menu_list_img_1
menu_list_img_1 = lv.img(menu_list_carousel_1_novel)
menu_list_img_1.set_src("B:MicroPython/_book_96_alpha_96x96.bin")
menu_list_img_1.add_flag(lv.obj.FLAG.CLICKABLE)
menu_list_img_1.set_pivot(50,50)
menu_list_img_1.set_angle(0)
menu_list_img_1.set_pos(27, 76)
menu_list_img_1.set_size(96, 96)
menu_list_img_1.add_flag(lv.obj.FLAG.CLICKABLE)
# Set style for menu_list_img_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
menu_list_img_1.set_style_img_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_img_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_img_1.set_style_clip_corner(True, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create menu_list_label_1
menu_list_label_1 = lv.label(menu_list_carousel_1_novel)
menu_list_label_1.set_text("小说")
menu_list_label_1.set_long_mode(lv.label.LONG.WRAP)
menu_list_label_1.set_width(lv.pct(100))
menu_list_label_1.set_pos(0, 184)
menu_list_label_1.set_size(150, 24)
# Set style for menu_list_label_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
menu_list_label_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_1.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_1.set_style_text_font(test_font("SourceHanSerifSC_Regular", 24), lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_1.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_1.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_1.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create menu_list_img_2
menu_list_img_2 = lv.img(menu_list_carousel_1_video)
menu_list_img_2.set_src("B:MicroPython/_video_96_alpha_96x96.bin")
menu_list_img_2.add_flag(lv.obj.FLAG.CLICKABLE)
menu_list_img_2.set_pivot(50,50)
menu_list_img_2.set_angle(0)
menu_list_img_2.set_pos(27, 76)
menu_list_img_2.set_size(96, 96)
menu_list_img_2.add_flag(lv.obj.FLAG.CLICKABLE)
# Set style for menu_list_img_2, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
menu_list_img_2.set_style_img_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_img_2.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_img_2.set_style_clip_corner(True, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create menu_list_label_2
menu_list_label_2 = lv.label(menu_list_carousel_1_video)
menu_list_label_2.set_text("视频")
menu_list_label_2.set_long_mode(lv.label.LONG.WRAP)
menu_list_label_2.set_width(lv.pct(100))
menu_list_label_2.set_pos(0, 184)
menu_list_label_2.set_size(150, 24)
# Set style for menu_list_label_2, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
menu_list_label_2.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_2.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_2.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_2.set_style_text_font(test_font("SourceHanSerifSC_Regular", 24), lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_2.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_2.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_2.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_2.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_2.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_2.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_2.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_2.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_2.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_2.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create menu_list_img_3
menu_list_img_3 = lv.img(menu_list_carousel_1_photo)
menu_list_img_3.set_src("B:MicroPython/_camera_96_alpha_96x96.bin")
menu_list_img_3.add_flag(lv.obj.FLAG.CLICKABLE)
menu_list_img_3.set_pivot(50,50)
menu_list_img_3.set_angle(0)
menu_list_img_3.set_pos(27, 76)
menu_list_img_3.set_size(96, 96)
menu_list_img_3.add_flag(lv.obj.FLAG.CLICKABLE)
# Set style for menu_list_img_3, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
menu_list_img_3.set_style_img_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_img_3.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_img_3.set_style_clip_corner(True, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create menu_list_label_3
menu_list_label_3 = lv.label(menu_list_carousel_1_photo)
menu_list_label_3.set_text("图片")
menu_list_label_3.set_long_mode(lv.label.LONG.WRAP)
menu_list_label_3.set_width(lv.pct(100))
menu_list_label_3.set_pos(0, 184)
menu_list_label_3.set_size(150, 24)
# Set style for menu_list_label_3, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
menu_list_label_3.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_3.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_3.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_3.set_style_text_font(test_font("SourceHanSerifSC_Regular", 24), lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_3.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_3.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_3.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_3.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_3.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_3.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_3.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_3.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_3.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_3.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create menu_list_img_4
menu_list_img_4 = lv.img(menu_list_carousel_1_setting)
menu_list_img_4.set_src("B:MicroPython/_briefcase_96_alpha_96x96.bin")
menu_list_img_4.add_flag(lv.obj.FLAG.CLICKABLE)
menu_list_img_4.set_pivot(50,50)
menu_list_img_4.set_angle(0)
menu_list_img_4.set_pos(27, 76)
menu_list_img_4.set_size(96, 96)
menu_list_img_4.add_flag(lv.obj.FLAG.CLICKABLE)
# Set style for menu_list_img_4, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
menu_list_img_4.set_style_img_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_img_4.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_img_4.set_style_clip_corner(True, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create menu_list_label_4
menu_list_label_4 = lv.label(menu_list_carousel_1_setting)
menu_list_label_4.set_text("设置")
menu_list_label_4.set_long_mode(lv.label.LONG.WRAP)
menu_list_label_4.set_width(lv.pct(100))
menu_list_label_4.set_pos(0, 184)
menu_list_label_4.set_size(150, 24)
# Set style for menu_list_label_4, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
menu_list_label_4.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_4.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_4.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_4.set_style_text_font(test_font("SourceHanSerifSC_Regular", 24), lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_4.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_4.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_4.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_4.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_4.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_4.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_4.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_4.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_4.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_4.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create menu_list_img_5
menu_list_img_5 = lv.img(menu_list_carousel_1_game)
menu_list_img_5.set_src("B:MicroPython/_gamepad_96_alpha_96x96.bin")
menu_list_img_5.add_flag(lv.obj.FLAG.CLICKABLE)
menu_list_img_5.set_pivot(50,50)
menu_list_img_5.set_angle(0)
menu_list_img_5.set_pos(27, 76)
menu_list_img_5.set_size(96, 96)
menu_list_img_5.add_flag(lv.obj.FLAG.CLICKABLE)
# Set style for menu_list_img_5, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
menu_list_img_5.set_style_img_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_img_5.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_img_5.set_style_clip_corner(True, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create menu_list_label_5
menu_list_label_5 = lv.label(menu_list_carousel_1_game)
menu_list_label_5.set_text("游戏")
menu_list_label_5.set_long_mode(lv.label.LONG.WRAP)
menu_list_label_5.set_width(lv.pct(100))
menu_list_label_5.set_pos(0, 184)
menu_list_label_5.set_size(150, 24)
# Set style for menu_list_label_5, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
menu_list_label_5.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_5.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_5.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_5.set_style_text_font(test_font("SourceHanSerifSC_Regular", 24), lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_5.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_5.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_5.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_5.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_5.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_5.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_5.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_5.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_5.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
menu_list_label_5.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

menu_list.update_layout()
# Create novel_display
novel_display = lv.obj()
g_kb_novel_display = lv.zh_keyboard(novel_display, test_font("SourceHanSerifSC_Regular", 18))
g_kb_novel_display.add_event_cb(lambda e: ta_event_cb(e, g_kb_novel_display), lv.EVENT.ALL, None)
g_kb_novel_display.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_novel_display.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display.set_size(240, 284)
novel_display.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for novel_display, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
novel_display.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display.set_style_bg_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create novel_display_label_1
novel_display_label_1 = lv.label(novel_display)
novel_display_label_1.set_text("　这个理由无法让雷蒙德信服：\n　　“可你编故事的时候也经常会用‘一百多年前’‘几百年前’‘很久以前’来让大家无法证实。”\n　　“所以才要找你爸爸确认啊！”卢米安一脸“这下知道我为什么要找你爸爸”的表情。\n　　“也是……”雷蒙德接受了这个解释，可总觉得有哪里不对。\n　　两人离开广场，往村庄深处走去时，雷蒙德终于醒悟过来：\n　　“可你为什么要确认这么一个传说是真的还是假的？”\n　　“巫师啊，那可是巫师啊！我们要是能确认他曾经住在哪栋房屋内，后来被埋葬在了哪里，说不定可以发现他的秘密，让自己也获得超越普通人的神奇力量。”卢米安说着像是谎言的实话。\n　　雷蒙德果然露出了一脸“你不要骗我”的表情：\n　　“那些故事大部分都是编来吓小孩的，怎么可能是真的？\n　　“而且，追寻巫师的力量可是会被投进裁判所的！”\n　　因蒂斯共和国位于这个世界的北大陆，处于正统地位的神灵是“永恒烈阳”和“蒸汽与机械之神”，两者的教会瓜分了几乎所有民众的信仰，并且不允许同处北大陆的鲁恩王国的“黑夜女神”教会、“风暴之主”教会，费内波特王国的“大地母神”教会，伦堡等中南诸国的“知识与智慧之神”教会，弗萨克帝国的“战神”教会进来传教。\n　　而“永恒烈阳”教会的宗教裁判所一向让民众们畏惧，不知多少异端、异教徒被关了进去，遭受残酷的对待。\n　　卢米安哈哈笑了起来：\n　　“你现在担心这个干什么？你自己也说了，那些传说绝大部分都是编的，找到巫师遗留的可能几乎没有。\n　　“再说，就算真找到了巫师的遗留，我们也不是一定要继承那种禁忌的力量，完全可以交给教会，换取他们的奖赏，嗯，作为一个巫师，陪葬品里肯定有不少财宝。”\n　　卢米安口中的教会指的是“永恒烈阳”教会，因为他们所在的科尔杜村没有“蒸汽与机械之神”教会——这往往集中在各个大城市和有工厂的地方。\n　　见雷蒙德听得怦然心动，卢米安暗自“啧”了一声，补了一句：\n　　“难道你真的想去当牧羊人？”\n")
novel_display_label_1.set_long_mode(lv.label.LONG.WRAP)
novel_display_label_1.set_width(lv.pct(100))
novel_display_label_1.set_pos(0, 0)
novel_display_label_1.set_size(240, 272)
novel_display_label_1.add_flag(lv.obj.FLAG.SCROLLABLE)
# Set style for novel_display_label_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
novel_display_label_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_label_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_label_1.set_style_text_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_label_1.set_style_text_font(test_font("montserratMedium", 16), lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_label_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_label_1.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_label_1.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_label_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_label_1.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_label_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_label_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_label_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_label_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_label_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create novel_display_spangroup_1
novel_display_spangroup_1 = lv.spangroup(novel_display)
novel_display_spangroup_1.set_align(lv.TEXT_ALIGN.LEFT)
novel_display_spangroup_1.set_overflow(lv.SPAN_OVERFLOW.CLIP)
novel_display_spangroup_1.set_mode(lv.SPAN_MODE.BREAK)
# create spans
novel_display_spangroup_1_span = novel_display_spangroup_1.new_span()
novel_display_spangroup_1_span.set_text("19")
novel_display_spangroup_1_span.style.set_text_color(lv.color_hex(0xffffff))
novel_display_spangroup_1_span.style.set_text_decor(lv.TEXT_DECOR.NONE)
novel_display_spangroup_1_span.style.set_text_font(test_font("Amiko_Regular", 12))
novel_display_spangroup_1_span = novel_display_spangroup_1.new_span()
novel_display_spangroup_1_span.set_text(":")
novel_display_spangroup_1_span.style.set_text_color(lv.color_hex(0xfdfdfd))
novel_display_spangroup_1_span.style.set_text_decor(lv.TEXT_DECOR.NONE)
novel_display_spangroup_1_span.style.set_text_font(test_font("montserratMedium", 12))
novel_display_spangroup_1_span = novel_display_spangroup_1.new_span()
novel_display_spangroup_1_span.set_text("45")
novel_display_spangroup_1_span.style.set_text_color(lv.color_hex(0xffffff))
novel_display_spangroup_1_span.style.set_text_decor(lv.TEXT_DECOR.NONE)
novel_display_spangroup_1_span.style.set_text_font(test_font("Amiko_Regular", 12))
novel_display_spangroup_1.set_pos(198, 269)
novel_display_spangroup_1.set_size(39, 8)
novel_display_spangroup_1.refr_mode()
# Set style for novel_display_spangroup_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
novel_display_spangroup_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_spangroup_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_spangroup_1.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_spangroup_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_spangroup_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_spangroup_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_spangroup_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_display_spangroup_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

novel_display.update_layout()
# Create novel_list
novel_list = lv.obj()
g_kb_novel_list = lv.zh_keyboard(novel_list, test_font("SourceHanSerifSC_Regular", 18))
g_kb_novel_list.add_event_cb(lambda e: ta_event_cb(e, g_kb_novel_list), lv.EVENT.ALL, None)
g_kb_novel_list.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_novel_list.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list.set_size(240, 284)
novel_list.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for novel_list, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
novel_list.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create novel_list_list_1
novel_list_list_1 = lv.list(novel_list)
novel_list_list_1.set_pos(0, 44)
novel_list_list_1.set_size(240, 240)
novel_list_list_1.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for novel_list_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
novel_list_list_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_list_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_list_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_list_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_list_1.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_list_1.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_list_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_list_1.set_style_border_width(1, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_list_1.set_style_border_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_list_1.set_style_border_color(lv.color_hex(0xe1e6ee), lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_list_1.set_style_border_side(lv.BORDER_SIDE.FULL, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_list_1.set_style_radius(3, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_list_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for novel_list_list_1, Part: lv.PART.SCROLLBAR, State: lv.STATE.DEFAULT.
novel_list_list_1.set_style_radius(3, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
novel_list_list_1.set_style_bg_opa(255, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
novel_list_list_1.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
novel_list_list_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
# Set style for novel_list_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
style_novel_list_list_1_extra_btns_main_default = lv.style_t()
style_novel_list_list_1_extra_btns_main_default.init()
style_novel_list_list_1_extra_btns_main_default.set_pad_top(10)
style_novel_list_list_1_extra_btns_main_default.set_pad_left(10)
style_novel_list_list_1_extra_btns_main_default.set_pad_right(10)
style_novel_list_list_1_extra_btns_main_default.set_pad_bottom(10)
style_novel_list_list_1_extra_btns_main_default.set_border_width(0)
style_novel_list_list_1_extra_btns_main_default.set_text_color(lv.color_hex(0x000000))
style_novel_list_list_1_extra_btns_main_default.set_text_font(test_font("SourceHanSerifSC_Regular", 16))
style_novel_list_list_1_extra_btns_main_default.set_text_opa(255)
style_novel_list_list_1_extra_btns_main_default.set_radius(8)
style_novel_list_list_1_extra_btns_main_default.set_bg_opa(255)
style_novel_list_list_1_extra_btns_main_default.set_bg_color(lv.color_hex(0xffffff))
style_novel_list_list_1_extra_btns_main_default.set_bg_grad_dir(lv.GRAD_DIR.NONE)

# Set style for novel_list_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
style_novel_list_list_1_extra_texts_main_default = lv.style_t()
style_novel_list_list_1_extra_texts_main_default.init()
style_novel_list_list_1_extra_texts_main_default.set_pad_top(5)
style_novel_list_list_1_extra_texts_main_default.set_pad_left(5)
style_novel_list_list_1_extra_texts_main_default.set_pad_right(5)
style_novel_list_list_1_extra_texts_main_default.set_pad_bottom(5)
style_novel_list_list_1_extra_texts_main_default.set_border_width(0)
style_novel_list_list_1_extra_texts_main_default.set_text_color(lv.color_hex(0x000000))
style_novel_list_list_1_extra_texts_main_default.set_text_font(test_font("SourceHanSerifSC_Regular", 16))
style_novel_list_list_1_extra_texts_main_default.set_text_opa(255)
style_novel_list_list_1_extra_texts_main_default.set_radius(3)
style_novel_list_list_1_extra_texts_main_default.set_transform_width(0)
style_novel_list_list_1_extra_texts_main_default.set_bg_opa(255)
style_novel_list_list_1_extra_texts_main_default.set_bg_color(lv.color_hex(0xffffff))
style_novel_list_list_1_extra_texts_main_default.set_bg_grad_dir(lv.GRAD_DIR.NONE)

# Create novel_list_label_1
novel_list_label_1 = lv.label(novel_list)
novel_list_label_1.set_text("小说列表")
novel_list_label_1.set_long_mode(lv.label.LONG.WRAP)
novel_list_label_1.set_width(lv.pct(100))
novel_list_label_1.set_pos(0, 6)
novel_list_label_1.set_size(240, 38)
# Set style for novel_list_label_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
novel_list_label_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_label_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_label_1.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_label_1.set_style_text_font(test_font("SourceHanSerifSC_Regular", 24), lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_label_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_label_1.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_label_1.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_label_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_label_1.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_label_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_label_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_label_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_label_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
novel_list_label_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

novel_list.update_layout()
# Create video_list
video_list = lv.obj()
g_kb_video_list = lv.zh_keyboard(video_list, test_font("SourceHanSerifSC_Regular", 18))
g_kb_video_list.add_event_cb(lambda e: ta_event_cb(e, g_kb_video_list), lv.EVENT.ALL, None)
g_kb_video_list.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_video_list.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
video_list.set_size(240, 284)
video_list.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for video_list, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
video_list.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
video_list.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create video_list_list_1
video_list_list_1 = lv.list(video_list)
video_list_list_1.set_pos(0, 44)
video_list_list_1.set_size(240, 240)
video_list_list_1.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for video_list_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
video_list_list_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_list_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_list_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_list_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_list_1.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_list_1.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_list_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_list_1.set_style_border_width(1, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_list_1.set_style_border_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_list_1.set_style_border_color(lv.color_hex(0xe1e6ee), lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_list_1.set_style_border_side(lv.BORDER_SIDE.FULL, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_list_1.set_style_radius(3, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_list_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for video_list_list_1, Part: lv.PART.SCROLLBAR, State: lv.STATE.DEFAULT.
video_list_list_1.set_style_radius(3, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
video_list_list_1.set_style_bg_opa(255, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
video_list_list_1.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
video_list_list_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
# Set style for video_list_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
style_video_list_list_1_extra_btns_main_default = lv.style_t()
style_video_list_list_1_extra_btns_main_default.init()
style_video_list_list_1_extra_btns_main_default.set_pad_top(10)
style_video_list_list_1_extra_btns_main_default.set_pad_left(10)
style_video_list_list_1_extra_btns_main_default.set_pad_right(10)
style_video_list_list_1_extra_btns_main_default.set_pad_bottom(10)
style_video_list_list_1_extra_btns_main_default.set_border_width(0)
style_video_list_list_1_extra_btns_main_default.set_text_color(lv.color_hex(0x000000))
style_video_list_list_1_extra_btns_main_default.set_text_font(test_font("SourceHanSerifSC_Regular", 16))
style_video_list_list_1_extra_btns_main_default.set_text_opa(255)
style_video_list_list_1_extra_btns_main_default.set_radius(8)
style_video_list_list_1_extra_btns_main_default.set_bg_opa(255)
style_video_list_list_1_extra_btns_main_default.set_bg_color(lv.color_hex(0xffffff))
style_video_list_list_1_extra_btns_main_default.set_bg_grad_dir(lv.GRAD_DIR.NONE)

# Set style for video_list_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
style_video_list_list_1_extra_texts_main_default = lv.style_t()
style_video_list_list_1_extra_texts_main_default.init()
style_video_list_list_1_extra_texts_main_default.set_pad_top(5)
style_video_list_list_1_extra_texts_main_default.set_pad_left(5)
style_video_list_list_1_extra_texts_main_default.set_pad_right(5)
style_video_list_list_1_extra_texts_main_default.set_pad_bottom(5)
style_video_list_list_1_extra_texts_main_default.set_border_width(0)
style_video_list_list_1_extra_texts_main_default.set_text_color(lv.color_hex(0x0D3055))
style_video_list_list_1_extra_texts_main_default.set_text_font(test_font("montserratMedium", 12))
style_video_list_list_1_extra_texts_main_default.set_text_opa(255)
style_video_list_list_1_extra_texts_main_default.set_radius(3)
style_video_list_list_1_extra_texts_main_default.set_transform_width(0)
style_video_list_list_1_extra_texts_main_default.set_bg_opa(255)
style_video_list_list_1_extra_texts_main_default.set_bg_color(lv.color_hex(0xffffff))
style_video_list_list_1_extra_texts_main_default.set_bg_grad_dir(lv.GRAD_DIR.NONE)

# Create video_list_label_1
video_list_label_1 = lv.label(video_list)
video_list_label_1.set_text("视频列表")
video_list_label_1.set_long_mode(lv.label.LONG.WRAP)
video_list_label_1.set_width(lv.pct(100))
video_list_label_1.set_pos(0, 6)
video_list_label_1.set_size(240, 38)
# Set style for video_list_label_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
video_list_label_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_label_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_label_1.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_label_1.set_style_text_font(test_font("SourceHanSerifSC_Regular", 24), lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_label_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_label_1.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_label_1.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_label_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_label_1.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_label_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_label_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_label_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_label_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
video_list_label_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

video_list.update_layout()
# Create video_display
video_display = lv.obj()
g_kb_video_display = lv.zh_keyboard(video_display, test_font("SourceHanSerifSC_Regular", 18))
g_kb_video_display.add_event_cb(lambda e: ta_event_cb(e, g_kb_video_display), lv.EVENT.ALL, None)
g_kb_video_display.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_video_display.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
video_display.set_size(240, 284)
video_display.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for video_display, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
video_display.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
video_display.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
video_display.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)

video_display.update_layout()
# Create photo_list
photo_list = lv.obj()
g_kb_photo_list = lv.zh_keyboard(photo_list, test_font("SourceHanSerifSC_Regular", 18))
g_kb_photo_list.add_event_cb(lambda e: ta_event_cb(e, g_kb_photo_list), lv.EVENT.ALL, None)
g_kb_photo_list.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_photo_list.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list.set_size(240, 284)
photo_list.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for photo_list, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
photo_list.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create photo_list_list_1
photo_list_list_1 = lv.list(photo_list)
photo_list_list_1.set_pos(0, 44)
photo_list_list_1.set_size(240, 240)
photo_list_list_1.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for photo_list_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
photo_list_list_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_list_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_list_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_list_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_list_1.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_list_1.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_list_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_list_1.set_style_border_width(1, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_list_1.set_style_border_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_list_1.set_style_border_color(lv.color_hex(0xe1e6ee), lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_list_1.set_style_border_side(lv.BORDER_SIDE.FULL, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_list_1.set_style_radius(3, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_list_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for photo_list_list_1, Part: lv.PART.SCROLLBAR, State: lv.STATE.DEFAULT.
photo_list_list_1.set_style_radius(3, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
photo_list_list_1.set_style_bg_opa(255, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
photo_list_list_1.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
photo_list_list_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
# Set style for photo_list_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
style_photo_list_list_1_extra_btns_main_default = lv.style_t()
style_photo_list_list_1_extra_btns_main_default.init()
style_photo_list_list_1_extra_btns_main_default.set_pad_top(10)
style_photo_list_list_1_extra_btns_main_default.set_pad_left(10)
style_photo_list_list_1_extra_btns_main_default.set_pad_right(10)
style_photo_list_list_1_extra_btns_main_default.set_pad_bottom(10)
style_photo_list_list_1_extra_btns_main_default.set_border_width(0)
style_photo_list_list_1_extra_btns_main_default.set_text_color(lv.color_hex(0x000000))
style_photo_list_list_1_extra_btns_main_default.set_text_font(test_font("SourceHanSerifSC_Regular", 16))
style_photo_list_list_1_extra_btns_main_default.set_text_opa(255)
style_photo_list_list_1_extra_btns_main_default.set_radius(8)
style_photo_list_list_1_extra_btns_main_default.set_bg_opa(255)
style_photo_list_list_1_extra_btns_main_default.set_bg_color(lv.color_hex(0xffffff))
style_photo_list_list_1_extra_btns_main_default.set_bg_grad_dir(lv.GRAD_DIR.NONE)

# Set style for photo_list_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
style_photo_list_list_1_extra_texts_main_default = lv.style_t()
style_photo_list_list_1_extra_texts_main_default.init()
style_photo_list_list_1_extra_texts_main_default.set_pad_top(5)
style_photo_list_list_1_extra_texts_main_default.set_pad_left(5)
style_photo_list_list_1_extra_texts_main_default.set_pad_right(5)
style_photo_list_list_1_extra_texts_main_default.set_pad_bottom(5)
style_photo_list_list_1_extra_texts_main_default.set_border_width(0)
style_photo_list_list_1_extra_texts_main_default.set_text_color(lv.color_hex(0x0D3055))
style_photo_list_list_1_extra_texts_main_default.set_text_font(test_font("montserratMedium", 12))
style_photo_list_list_1_extra_texts_main_default.set_text_opa(255)
style_photo_list_list_1_extra_texts_main_default.set_radius(3)
style_photo_list_list_1_extra_texts_main_default.set_transform_width(0)
style_photo_list_list_1_extra_texts_main_default.set_bg_opa(255)
style_photo_list_list_1_extra_texts_main_default.set_bg_color(lv.color_hex(0xffffff))
style_photo_list_list_1_extra_texts_main_default.set_bg_grad_dir(lv.GRAD_DIR.NONE)

# Create photo_list_label_1
photo_list_label_1 = lv.label(photo_list)
photo_list_label_1.set_text("图片列表")
photo_list_label_1.set_long_mode(lv.label.LONG.WRAP)
photo_list_label_1.set_width(lv.pct(100))
photo_list_label_1.set_pos(0, 6)
photo_list_label_1.set_size(240, 38)
# Set style for photo_list_label_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
photo_list_label_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_label_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_label_1.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_label_1.set_style_text_font(test_font("SourceHanSerifSC_Regular", 24), lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_label_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_label_1.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_label_1.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_label_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_label_1.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_label_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_label_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_label_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_label_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_list_label_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

photo_list.update_layout()
# Create photo_display
photo_display = lv.obj()
g_kb_photo_display = lv.zh_keyboard(photo_display, test_font("SourceHanSerifSC_Regular", 18))
g_kb_photo_display.add_event_cb(lambda e: ta_event_cb(e, g_kb_photo_display), lv.EVENT.ALL, None)
g_kb_photo_display.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_photo_display.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
photo_display.set_size(240, 284)
photo_display.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for photo_display, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
photo_display.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
photo_display.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
photo_display.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)

photo_display.update_layout()
# Create setting_list
setting_list = lv.obj()
g_kb_setting_list = lv.zh_keyboard(setting_list, test_font("SourceHanSerifSC_Regular", 18))
g_kb_setting_list.add_event_cb(lambda e: ta_event_cb(e, g_kb_setting_list), lv.EVENT.ALL, None)
g_kb_setting_list.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_setting_list.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list.set_size(240, 284)
setting_list.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for setting_list, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
setting_list.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create setting_list_list_1
setting_list_list_1 = lv.list(setting_list)
setting_list_list_1_item0 = setting_list_list_1.add_btn(lv.SYMBOL.WIFI, "wifi")
setting_list_list_1_item1 = setting_list_list_1.add_btn(lv.SYMBOL.HOME, "时间设置")
setting_list_list_1_item2 = setting_list_list_1.add_btn(lv.SYMBOL.LOOP, "OTA升级")
setting_list_list_1.set_pos(0, 44)
setting_list_list_1.set_size(240, 240)
setting_list_list_1.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for setting_list_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
setting_list_list_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_list_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_list_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_list_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_list_1.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_list_1.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_list_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_list_1.set_style_border_width(1, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_list_1.set_style_border_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_list_1.set_style_border_color(lv.color_hex(0xe1e6ee), lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_list_1.set_style_border_side(lv.BORDER_SIDE.FULL, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_list_1.set_style_radius(3, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_list_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for setting_list_list_1, Part: lv.PART.SCROLLBAR, State: lv.STATE.DEFAULT.
setting_list_list_1.set_style_radius(3, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
setting_list_list_1.set_style_bg_opa(255, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
setting_list_list_1.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
setting_list_list_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
# Set style for setting_list_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
style_setting_list_list_1_extra_btns_main_default = lv.style_t()
style_setting_list_list_1_extra_btns_main_default.init()
style_setting_list_list_1_extra_btns_main_default.set_pad_top(10)
style_setting_list_list_1_extra_btns_main_default.set_pad_left(10)
style_setting_list_list_1_extra_btns_main_default.set_pad_right(10)
style_setting_list_list_1_extra_btns_main_default.set_pad_bottom(10)
style_setting_list_list_1_extra_btns_main_default.set_border_width(0)
style_setting_list_list_1_extra_btns_main_default.set_text_color(lv.color_hex(0x000000))
style_setting_list_list_1_extra_btns_main_default.set_text_font(test_font("SourceHanSerifSC_Regular", 16))
style_setting_list_list_1_extra_btns_main_default.set_text_opa(255)
style_setting_list_list_1_extra_btns_main_default.set_radius(8)
style_setting_list_list_1_extra_btns_main_default.set_bg_opa(255)
style_setting_list_list_1_extra_btns_main_default.set_bg_color(lv.color_hex(0xffffff))
style_setting_list_list_1_extra_btns_main_default.set_bg_grad_dir(lv.GRAD_DIR.NONE)
setting_list_list_1_item2.add_style(style_setting_list_list_1_extra_btns_main_default, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_list_1_item1.add_style(style_setting_list_list_1_extra_btns_main_default, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_list_1_item0.add_style(style_setting_list_list_1_extra_btns_main_default, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for setting_list_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
style_setting_list_list_1_extra_texts_main_default = lv.style_t()
style_setting_list_list_1_extra_texts_main_default.init()
style_setting_list_list_1_extra_texts_main_default.set_pad_top(5)
style_setting_list_list_1_extra_texts_main_default.set_pad_left(5)
style_setting_list_list_1_extra_texts_main_default.set_pad_right(5)
style_setting_list_list_1_extra_texts_main_default.set_pad_bottom(5)
style_setting_list_list_1_extra_texts_main_default.set_border_width(0)
style_setting_list_list_1_extra_texts_main_default.set_text_color(lv.color_hex(0x0D3055))
style_setting_list_list_1_extra_texts_main_default.set_text_font(test_font("montserratMedium", 25))
style_setting_list_list_1_extra_texts_main_default.set_text_opa(255)
style_setting_list_list_1_extra_texts_main_default.set_radius(3)
style_setting_list_list_1_extra_texts_main_default.set_transform_width(0)
style_setting_list_list_1_extra_texts_main_default.set_bg_opa(255)
style_setting_list_list_1_extra_texts_main_default.set_bg_color(lv.color_hex(0xffffff))
style_setting_list_list_1_extra_texts_main_default.set_bg_grad_dir(lv.GRAD_DIR.NONE)

# Create setting_list_label_1
setting_list_label_1 = lv.label(setting_list)
setting_list_label_1.set_text("设置列表")
setting_list_label_1.set_long_mode(lv.label.LONG.WRAP)
setting_list_label_1.set_width(lv.pct(100))
setting_list_label_1.set_pos(0, 6)
setting_list_label_1.set_size(240, 38)
# Set style for setting_list_label_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
setting_list_label_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_label_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_label_1.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_label_1.set_style_text_font(test_font("SourceHanSerifSC_Regular", 24), lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_label_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_label_1.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_label_1.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_label_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_label_1.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_label_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_label_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_label_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_label_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
setting_list_label_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

setting_list.update_layout()
# Create time_setting
time_setting = lv.obj()
g_kb_time_setting = lv.zh_keyboard(time_setting, test_font("SourceHanSerifSC_Regular", 18))
g_kb_time_setting.add_event_cb(lambda e: ta_event_cb(e, g_kb_time_setting), lv.EVENT.ALL, None)
g_kb_time_setting.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_time_setting.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting.set_size(240, 284)
time_setting.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for time_setting, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
time_setting.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create time_setting_label_1
time_setting_label_1 = lv.label(time_setting)
time_setting_label_1.set_text("时间设置")
time_setting_label_1.set_long_mode(lv.label.LONG.WRAP)
time_setting_label_1.set_width(lv.pct(100))
time_setting_label_1.set_pos(0, 10)
time_setting_label_1.set_size(240, 31)
time_setting_label_1.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for time_setting_label_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
time_setting_label_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_1.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_1.set_style_text_font(test_font("SourceHanSerifSC_Regular", 24), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_1.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_1.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_1.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create time_setting_ta_1
time_setting_ta_1 = lv.textarea(time_setting)
time_setting_ta_1.set_text("2026")
time_setting_ta_1.set_placeholder_text("")
time_setting_ta_1.set_password_bullet("*")
time_setting_ta_1.set_password_mode(False)
time_setting_ta_1.set_one_line(False)
time_setting_ta_1.set_accepted_chars("")
time_setting_ta_1.set_max_length(32)
time_setting_ta_1.add_event_cb(lambda e: ta_event_cb(e, g_kb_time_setting), lv.EVENT.ALL, None)
time_setting_ta_1.set_pos(9, 59)
time_setting_ta_1.set_size(62, 37)
# Set style for time_setting_ta_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
time_setting_ta_1.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_text_letter_space(2, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_text_align(lv.TEXT_ALIGN.LEFT, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_bg_color(lv.color_hex(0xdedcdc), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_border_width(2, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_border_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_border_color(lv.color_hex(0xe6e6e6), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_border_side(lv.BORDER_SIDE.FULL, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_pad_top(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_pad_right(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_pad_left(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_radius(4, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for time_setting_ta_1, Part: lv.PART.SCROLLBAR, State: lv.STATE.DEFAULT.
time_setting_ta_1.set_style_bg_opa(255, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_bg_color(lv.color_hex(0x2195f6), lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_1.set_style_radius(0, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)

# Create time_setting_label_2
time_setting_label_2 = lv.label(time_setting)
time_setting_label_2.set_text("年")
time_setting_label_2.set_long_mode(lv.label.LONG.WRAP)
time_setting_label_2.set_width(lv.pct(100))
time_setting_label_2.set_pos(71, 68)
time_setting_label_2.set_size(32, 18)
time_setting_label_2.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for time_setting_label_2, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
time_setting_label_2.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_2.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_2.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_2.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_2.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_2.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_2.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_2.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_2.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_2.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_2.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_2.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_2.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_2.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create time_setting_label_3
time_setting_label_3 = lv.label(time_setting)
time_setting_label_3.set_text("月")
time_setting_label_3.set_long_mode(lv.label.LONG.WRAP)
time_setting_label_3.set_width(lv.pct(100))
time_setting_label_3.set_pos(146, 68)
time_setting_label_3.set_size(24, 20)
time_setting_label_3.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for time_setting_label_3, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
time_setting_label_3.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_3.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_3.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_3.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_3.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_3.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_3.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_3.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_3.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_3.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_3.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_3.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_3.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_3.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create time_setting_label_4
time_setting_label_4 = lv.label(time_setting)
time_setting_label_4.set_text("日")
time_setting_label_4.set_long_mode(lv.label.LONG.WRAP)
time_setting_label_4.set_width(lv.pct(100))
time_setting_label_4.set_pos(204, 68)
time_setting_label_4.set_size(38, 22)
time_setting_label_4.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for time_setting_label_4, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
time_setting_label_4.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_4.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_4.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_4.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_4.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_4.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_4.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_4.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_4.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_4.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_4.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_4.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_4.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_4.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create time_setting_ta_2
time_setting_ta_2 = lv.textarea(time_setting)
time_setting_ta_2.set_text("12")
time_setting_ta_2.set_placeholder_text("")
time_setting_ta_2.set_password_bullet("*")
time_setting_ta_2.set_password_mode(False)
time_setting_ta_2.set_one_line(False)
time_setting_ta_2.set_accepted_chars("")
time_setting_ta_2.set_max_length(32)
time_setting_ta_2.add_event_cb(lambda e: ta_event_cb(e, g_kb_time_setting), lv.EVENT.ALL, None)
time_setting_ta_2.set_pos(103, 59)
time_setting_ta_2.set_size(40, 35)
# Set style for time_setting_ta_2, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
time_setting_ta_2.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_text_letter_space(2, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_bg_color(lv.color_hex(0xdedcdc), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_border_width(2, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_border_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_border_color(lv.color_hex(0xe6e6e6), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_border_side(lv.BORDER_SIDE.FULL, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_pad_top(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_pad_right(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_pad_left(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_radius(4, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for time_setting_ta_2, Part: lv.PART.SCROLLBAR, State: lv.STATE.DEFAULT.
time_setting_ta_2.set_style_bg_opa(255, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_bg_color(lv.color_hex(0x2195f6), lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_2.set_style_radius(0, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)

# Create time_setting_ta_3
time_setting_ta_3 = lv.textarea(time_setting)
time_setting_ta_3.set_text("12")
time_setting_ta_3.set_placeholder_text("")
time_setting_ta_3.set_password_bullet("*")
time_setting_ta_3.set_password_mode(False)
time_setting_ta_3.set_one_line(False)
time_setting_ta_3.set_accepted_chars("")
time_setting_ta_3.set_max_length(32)
time_setting_ta_3.add_event_cb(lambda e: ta_event_cb(e, g_kb_time_setting), lv.EVENT.ALL, None)
time_setting_ta_3.set_pos(170, 59)
time_setting_ta_3.set_size(40, 35)
# Set style for time_setting_ta_3, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
time_setting_ta_3.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_text_letter_space(2, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_bg_color(lv.color_hex(0xdedcdc), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_border_width(2, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_border_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_border_color(lv.color_hex(0xe6e6e6), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_border_side(lv.BORDER_SIDE.FULL, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_pad_top(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_pad_right(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_pad_left(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_radius(4, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for time_setting_ta_3, Part: lv.PART.SCROLLBAR, State: lv.STATE.DEFAULT.
time_setting_ta_3.set_style_bg_opa(255, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_bg_color(lv.color_hex(0x2195f6), lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_3.set_style_radius(0, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)

# Create time_setting_ta_4
time_setting_ta_4 = lv.textarea(time_setting)
time_setting_ta_4.set_text("12")
time_setting_ta_4.set_placeholder_text("")
time_setting_ta_4.set_password_bullet("*")
time_setting_ta_4.set_password_mode(False)
time_setting_ta_4.set_one_line(False)
time_setting_ta_4.set_accepted_chars("")
time_setting_ta_4.set_max_length(32)
time_setting_ta_4.add_event_cb(lambda e: ta_event_cb(e, g_kb_time_setting), lv.EVENT.ALL, None)
time_setting_ta_4.set_pos(20, 129)
time_setting_ta_4.set_size(40, 35)
# Set style for time_setting_ta_4, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
time_setting_ta_4.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_text_letter_space(2, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_bg_color(lv.color_hex(0xdedcdc), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_border_width(2, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_border_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_border_color(lv.color_hex(0xe6e6e6), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_border_side(lv.BORDER_SIDE.FULL, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_pad_top(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_pad_right(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_pad_left(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_radius(4, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for time_setting_ta_4, Part: lv.PART.SCROLLBAR, State: lv.STATE.DEFAULT.
time_setting_ta_4.set_style_bg_opa(255, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_bg_color(lv.color_hex(0x2195f6), lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_4.set_style_radius(0, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)

# Create time_setting_label_5
time_setting_label_5 = lv.label(time_setting)
time_setting_label_5.set_text("时")
time_setting_label_5.set_long_mode(lv.label.LONG.WRAP)
time_setting_label_5.set_width(lv.pct(100))
time_setting_label_5.set_pos(63, 137)
time_setting_label_5.set_size(30, 20)
time_setting_label_5.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for time_setting_label_5, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
time_setting_label_5.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_5.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_5.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_5.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_5.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_5.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_5.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_5.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_5.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_5.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_5.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_5.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_5.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_5.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create time_setting_label_6
time_setting_label_6 = lv.label(time_setting)
time_setting_label_6.set_text("秒")
time_setting_label_6.set_long_mode(lv.label.LONG.WRAP)
time_setting_label_6.set_width(lv.pct(100))
time_setting_label_6.set_pos(204, 137)
time_setting_label_6.set_size(28, 20)
time_setting_label_6.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for time_setting_label_6, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
time_setting_label_6.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_6.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_6.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_6.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_6.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_6.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_6.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_6.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_6.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_6.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_6.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_6.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_6.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_6.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create time_setting_label_7
time_setting_label_7 = lv.label(time_setting)
time_setting_label_7.set_text("分")
time_setting_label_7.set_long_mode(lv.label.LONG.WRAP)
time_setting_label_7.set_width(lv.pct(100))
time_setting_label_7.set_pos(137, 137)
time_setting_label_7.set_size(29, 21)
time_setting_label_7.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for time_setting_label_7, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
time_setting_label_7.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_7.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_7.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_7.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_7.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_7.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_7.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_7.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_7.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_7.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_7.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_7.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_7.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_label_7.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create time_setting_ta_5
time_setting_ta_5 = lv.textarea(time_setting)
time_setting_ta_5.set_text("12")
time_setting_ta_5.set_placeholder_text("")
time_setting_ta_5.set_password_bullet("*")
time_setting_ta_5.set_password_mode(False)
time_setting_ta_5.set_one_line(False)
time_setting_ta_5.set_accepted_chars("")
time_setting_ta_5.set_max_length(32)
time_setting_ta_5.add_event_cb(lambda e: ta_event_cb(e, g_kb_time_setting), lv.EVENT.ALL, None)
time_setting_ta_5.set_pos(93, 129)
time_setting_ta_5.set_size(40, 35)
# Set style for time_setting_ta_5, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
time_setting_ta_5.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_text_letter_space(2, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_bg_color(lv.color_hex(0xdedcdc), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_border_width(2, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_border_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_border_color(lv.color_hex(0xe6e6e6), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_border_side(lv.BORDER_SIDE.FULL, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_pad_top(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_pad_right(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_pad_left(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_radius(4, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for time_setting_ta_5, Part: lv.PART.SCROLLBAR, State: lv.STATE.DEFAULT.
time_setting_ta_5.set_style_bg_opa(255, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_bg_color(lv.color_hex(0x2195f6), lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_5.set_style_radius(0, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)

# Create time_setting_ta_6
time_setting_ta_6 = lv.textarea(time_setting)
time_setting_ta_6.set_text("12")
time_setting_ta_6.set_placeholder_text("")
time_setting_ta_6.set_password_bullet("*")
time_setting_ta_6.set_password_mode(False)
time_setting_ta_6.set_one_line(False)
time_setting_ta_6.set_accepted_chars("")
time_setting_ta_6.set_max_length(32)
time_setting_ta_6.add_event_cb(lambda e: ta_event_cb(e, g_kb_time_setting), lv.EVENT.ALL, None)
time_setting_ta_6.set_pos(166, 129)
time_setting_ta_6.set_size(40, 35)
# Set style for time_setting_ta_6, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
time_setting_ta_6.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_text_letter_space(2, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_bg_color(lv.color_hex(0xdedcdc), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_border_width(2, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_border_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_border_color(lv.color_hex(0xe6e6e6), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_border_side(lv.BORDER_SIDE.FULL, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_pad_top(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_pad_right(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_pad_left(4, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_radius(4, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for time_setting_ta_6, Part: lv.PART.SCROLLBAR, State: lv.STATE.DEFAULT.
time_setting_ta_6.set_style_bg_opa(255, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_bg_color(lv.color_hex(0x2195f6), lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
time_setting_ta_6.set_style_radius(0, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)

# Create time_setting_btn_1
time_setting_btn_1 = lv.btn(time_setting)
time_setting_btn_1_label = lv.label(time_setting_btn_1)
time_setting_btn_1_label.set_text("确定")
time_setting_btn_1_label.set_long_mode(lv.label.LONG.WRAP)
time_setting_btn_1_label.set_width(lv.pct(100))
time_setting_btn_1_label.align(lv.ALIGN.CENTER, 0, 0)
time_setting_btn_1.set_style_pad_all(0, lv.STATE.DEFAULT)
time_setting_btn_1.set_pos(14, 195)
time_setting_btn_1.set_size(82, 39)
time_setting_btn_1.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for time_setting_btn_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
time_setting_btn_1.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_1.set_style_bg_color(lv.color_hex(0x529ace), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_1.set_style_radius(13, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_1.set_style_text_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_1.set_style_text_font(test_font("SourceHanSerifSC_Regular", 16), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create time_setting_btn_2
time_setting_btn_2 = lv.btn(time_setting)
time_setting_btn_2_label = lv.label(time_setting_btn_2)
time_setting_btn_2_label.set_text("取消")
time_setting_btn_2_label.set_long_mode(lv.label.LONG.WRAP)
time_setting_btn_2_label.set_width(lv.pct(100))
time_setting_btn_2_label.align(lv.ALIGN.CENTER, 0, 0)
time_setting_btn_2.set_style_pad_all(0, lv.STATE.DEFAULT)
time_setting_btn_2.set_pos(146, 195)
time_setting_btn_2.set_size(82, 39)
time_setting_btn_2.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for time_setting_btn_2, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
time_setting_btn_2.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_2.set_style_bg_color(lv.color_hex(0xd41836), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_2.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_2.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_2.set_style_radius(13, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_2.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_2.set_style_text_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_2.set_style_text_font(test_font("SourceHanSerifSC_Regular", 16), lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_2.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
time_setting_btn_2.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)

time_setting.update_layout()
# Create wifi_setting
wifi_setting = lv.obj()
g_kb_wifi_setting = lv.zh_keyboard(wifi_setting, test_font("SourceHanSerifSC_Regular", 18))
g_kb_wifi_setting.add_event_cb(lambda e: ta_event_cb(e, g_kb_wifi_setting), lv.EVENT.ALL, None)
g_kb_wifi_setting.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_wifi_setting.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting.set_size(240, 284)
wifi_setting.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for wifi_setting, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
wifi_setting.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create wifi_setting_label_1
wifi_setting_label_1 = lv.label(wifi_setting)
wifi_setting_label_1.set_text("wifi设置")
wifi_setting_label_1.set_long_mode(lv.label.LONG.WRAP)
wifi_setting_label_1.set_width(lv.pct(100))
wifi_setting_label_1.set_pos(0, 4)
wifi_setting_label_1.set_size(240, 31)
wifi_setting_label_1.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for wifi_setting_label_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
wifi_setting_label_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_1.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_1.set_style_text_font(test_font("SourceHanSerifSC_Regular", 24), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_1.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_1.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_1.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create wifi_setting_ta_1
wifi_setting_ta_1 = lv.textarea(wifi_setting)
wifi_setting_ta_1.set_text("test")
wifi_setting_ta_1.set_placeholder_text("")
wifi_setting_ta_1.set_password_bullet("*")
wifi_setting_ta_1.set_password_mode(False)
wifi_setting_ta_1.set_one_line(True)
wifi_setting_ta_1.set_accepted_chars("")
wifi_setting_ta_1.set_max_length(32)
wifi_setting_ta_1.add_event_cb(lambda e: ta_event_cb(e, g_kb_wifi_setting), lv.EVENT.ALL, None)
wifi_setting_ta_1.set_pos(0, 53)
wifi_setting_ta_1.set_size(240, 40)
# Set style for wifi_setting_ta_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
wifi_setting_ta_1.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_text_letter_space(2, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_border_width(2, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_border_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_border_color(lv.color_hex(0xe6e6e6), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_border_side(lv.BORDER_SIDE.FULL, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_pad_top(4, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_pad_right(4, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_pad_left(4, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_radius(4, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for wifi_setting_ta_1, Part: lv.PART.SCROLLBAR, State: lv.STATE.DEFAULT.
wifi_setting_ta_1.set_style_bg_opa(255, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_bg_color(lv.color_hex(0x2195f6), lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
wifi_setting_ta_1.set_style_radius(0, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)

# Create wifi_setting_label_2
wifi_setting_label_2 = lv.label(wifi_setting)
wifi_setting_label_2.set_text("wifi名称：")
wifi_setting_label_2.set_long_mode(lv.label.LONG.WRAP)
wifi_setting_label_2.set_width(lv.pct(100))
wifi_setting_label_2.set_pos(3, 35)
wifi_setting_label_2.set_size(240, 18)
wifi_setting_label_2.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for wifi_setting_label_2, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
wifi_setting_label_2.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_2.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_2.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_2.set_style_text_font(test_font("SourceHanSerifSC_Regular", 16), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_2.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_2.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_2.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_2.set_style_text_align(lv.TEXT_ALIGN.LEFT, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_2.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_2.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_2.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_2.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_2.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_2.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create wifi_setting_label_3
wifi_setting_label_3 = lv.label(wifi_setting)
wifi_setting_label_3.set_text("wifi密码：")
wifi_setting_label_3.set_long_mode(lv.label.LONG.WRAP)
wifi_setting_label_3.set_width(lv.pct(100))
wifi_setting_label_3.set_pos(0, 96)
wifi_setting_label_3.set_size(240, 18)
wifi_setting_label_3.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for wifi_setting_label_3, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
wifi_setting_label_3.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_3.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_3.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_3.set_style_text_font(test_font("SourceHanSerifSC_Regular", 16), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_3.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_3.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_3.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_3.set_style_text_align(lv.TEXT_ALIGN.LEFT, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_3.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_3.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_3.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_3.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_3.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_label_3.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create wifi_setting_ta_2
wifi_setting_ta_2 = lv.textarea(wifi_setting)
wifi_setting_ta_2.set_text("test")
wifi_setting_ta_2.set_placeholder_text("")
wifi_setting_ta_2.set_password_bullet("*")
wifi_setting_ta_2.set_password_mode(False)
wifi_setting_ta_2.set_one_line(True)
wifi_setting_ta_2.set_accepted_chars("")
wifi_setting_ta_2.set_max_length(32)
wifi_setting_ta_2.add_event_cb(lambda e: ta_event_cb(e, g_kb_wifi_setting), lv.EVENT.ALL, None)
wifi_setting_ta_2.set_pos(0, 114)
wifi_setting_ta_2.set_size(240, 40)
# Set style for wifi_setting_ta_2, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
wifi_setting_ta_2.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_text_letter_space(2, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_border_width(2, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_border_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_border_color(lv.color_hex(0xe6e6e6), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_border_side(lv.BORDER_SIDE.FULL, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_pad_top(4, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_pad_right(4, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_pad_left(4, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_radius(4, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for wifi_setting_ta_2, Part: lv.PART.SCROLLBAR, State: lv.STATE.DEFAULT.
wifi_setting_ta_2.set_style_bg_opa(255, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_bg_color(lv.color_hex(0x2195f6), lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
wifi_setting_ta_2.set_style_radius(0, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)

# Create wifi_setting_btn_1
wifi_setting_btn_1 = lv.btn(wifi_setting)
wifi_setting_btn_1_label = lv.label(wifi_setting_btn_1)
wifi_setting_btn_1_label.set_text("连接")
wifi_setting_btn_1_label.set_long_mode(lv.label.LONG.WRAP)
wifi_setting_btn_1_label.set_width(lv.pct(100))
wifi_setting_btn_1_label.align(lv.ALIGN.CENTER, 0, 0)
wifi_setting_btn_1.set_style_pad_all(0, lv.STATE.DEFAULT)
wifi_setting_btn_1.set_pos(12, 165)
wifi_setting_btn_1.set_size(82, 39)
wifi_setting_btn_1.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for wifi_setting_btn_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
wifi_setting_btn_1.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_1.set_style_bg_color(lv.color_hex(0x529ace), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_1.set_style_radius(13, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_1.set_style_text_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_1.set_style_text_font(test_font("SourceHanSerifSC_Regular", 16), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create wifi_setting_btn_2
wifi_setting_btn_2 = lv.btn(wifi_setting)
wifi_setting_btn_2_label = lv.label(wifi_setting_btn_2)
wifi_setting_btn_2_label.set_text("取消")
wifi_setting_btn_2_label.set_long_mode(lv.label.LONG.WRAP)
wifi_setting_btn_2_label.set_width(lv.pct(100))
wifi_setting_btn_2_label.align(lv.ALIGN.CENTER, 0, 0)
wifi_setting_btn_2.set_style_pad_all(0, lv.STATE.DEFAULT)
wifi_setting_btn_2.set_pos(148, 165)
wifi_setting_btn_2.set_size(82, 39)
wifi_setting_btn_2.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for wifi_setting_btn_2, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
wifi_setting_btn_2.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_2.set_style_bg_color(lv.color_hex(0xd41836), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_2.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_2.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_2.set_style_radius(13, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_2.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_2.set_style_text_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_2.set_style_text_font(test_font("SourceHanSerifSC_Regular", 16), lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_2.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
wifi_setting_btn_2.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)

wifi_setting.update_layout()
# Create ota_setting
ota_setting = lv.obj()
g_kb_ota_setting = lv.zh_keyboard(ota_setting, test_font("SourceHanSerifSC_Regular", 18))
g_kb_ota_setting.add_event_cb(lambda e: ta_event_cb(e, g_kb_ota_setting), lv.EVENT.ALL, None)
g_kb_ota_setting.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_ota_setting.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting.set_size(240, 284)
ota_setting.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for ota_setting, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
ota_setting.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create ota_setting_label_1
ota_setting_label_1 = lv.label(ota_setting)
ota_setting_label_1.set_text("OTA升级选项")
ota_setting_label_1.set_long_mode(lv.label.LONG.WRAP)
ota_setting_label_1.set_width(lv.pct(100))
ota_setting_label_1.set_pos(0, 4)
ota_setting_label_1.set_size(240, 38)
ota_setting_label_1.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for ota_setting_label_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
ota_setting_label_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_label_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_label_1.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_label_1.set_style_text_font(test_font("SourceHanSerifSC_Regular", 24), lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_label_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_label_1.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_label_1.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_label_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_label_1.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_label_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_label_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_label_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_label_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_label_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create ota_setting_list_1
ota_setting_list_1 = lv.list(ota_setting)
ota_setting_list_1_item0 = ota_setting_list_1.add_btn(lv.SYMBOL.UPLOAD, "ONENET云平台")
ota_setting_list_1_item1 = ota_setting_list_1.add_btn(lv.SYMBOL.SD_CARD, "本地升级")
ota_setting_list_1_item2 = ota_setting_list_1.add_btn(lv.SYMBOL.SETTINGS, "切换分区")
ota_setting_list_1.set_pos(0, 44)
ota_setting_list_1.set_size(240, 240)
ota_setting_list_1.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for ota_setting_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
ota_setting_list_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_list_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_list_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_list_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_list_1.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_list_1.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_list_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_list_1.set_style_border_width(1, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_list_1.set_style_border_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_list_1.set_style_border_color(lv.color_hex(0xe1e6ee), lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_list_1.set_style_border_side(lv.BORDER_SIDE.FULL, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_list_1.set_style_radius(3, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_list_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for ota_setting_list_1, Part: lv.PART.SCROLLBAR, State: lv.STATE.DEFAULT.
ota_setting_list_1.set_style_radius(3, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
ota_setting_list_1.set_style_bg_opa(255, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
ota_setting_list_1.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
ota_setting_list_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
# Set style for ota_setting_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
style_ota_setting_list_1_extra_btns_main_default = lv.style_t()
style_ota_setting_list_1_extra_btns_main_default.init()
style_ota_setting_list_1_extra_btns_main_default.set_pad_top(10)
style_ota_setting_list_1_extra_btns_main_default.set_pad_left(10)
style_ota_setting_list_1_extra_btns_main_default.set_pad_right(10)
style_ota_setting_list_1_extra_btns_main_default.set_pad_bottom(10)
style_ota_setting_list_1_extra_btns_main_default.set_border_width(0)
style_ota_setting_list_1_extra_btns_main_default.set_text_color(lv.color_hex(0x000000))
style_ota_setting_list_1_extra_btns_main_default.set_text_font(test_font("SourceHanSerifSC_Regular", 16))
style_ota_setting_list_1_extra_btns_main_default.set_text_opa(255)
style_ota_setting_list_1_extra_btns_main_default.set_radius(8)
style_ota_setting_list_1_extra_btns_main_default.set_bg_opa(255)
style_ota_setting_list_1_extra_btns_main_default.set_bg_color(lv.color_hex(0xffffff))
style_ota_setting_list_1_extra_btns_main_default.set_bg_grad_dir(lv.GRAD_DIR.NONE)
ota_setting_list_1_item2.add_style(style_ota_setting_list_1_extra_btns_main_default, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_list_1_item1.add_style(style_ota_setting_list_1_extra_btns_main_default, lv.PART.MAIN|lv.STATE.DEFAULT)
ota_setting_list_1_item0.add_style(style_ota_setting_list_1_extra_btns_main_default, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for ota_setting_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
style_ota_setting_list_1_extra_texts_main_default = lv.style_t()
style_ota_setting_list_1_extra_texts_main_default.init()
style_ota_setting_list_1_extra_texts_main_default.set_pad_top(5)
style_ota_setting_list_1_extra_texts_main_default.set_pad_left(5)
style_ota_setting_list_1_extra_texts_main_default.set_pad_right(5)
style_ota_setting_list_1_extra_texts_main_default.set_pad_bottom(5)
style_ota_setting_list_1_extra_texts_main_default.set_border_width(0)
style_ota_setting_list_1_extra_texts_main_default.set_text_color(lv.color_hex(0x0D3055))
style_ota_setting_list_1_extra_texts_main_default.set_text_font(test_font("montserratMedium", 12))
style_ota_setting_list_1_extra_texts_main_default.set_text_opa(255)
style_ota_setting_list_1_extra_texts_main_default.set_radius(3)
style_ota_setting_list_1_extra_texts_main_default.set_transform_width(0)
style_ota_setting_list_1_extra_texts_main_default.set_bg_opa(255)
style_ota_setting_list_1_extra_texts_main_default.set_bg_color(lv.color_hex(0xffffff))
style_ota_setting_list_1_extra_texts_main_default.set_bg_grad_dir(lv.GRAD_DIR.NONE)

ota_setting.update_layout()
# Create local_ota
local_ota = lv.obj()
g_kb_local_ota = lv.zh_keyboard(local_ota, test_font("SourceHanSerifSC_Regular", 18))
g_kb_local_ota.add_event_cb(lambda e: ta_event_cb(e, g_kb_local_ota), lv.EVENT.ALL, None)
g_kb_local_ota.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_local_ota.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
local_ota.set_size(240, 284)
local_ota.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for local_ota, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
local_ota.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
local_ota.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
local_ota.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create local_ota_label_1
local_ota_label_1 = lv.label(local_ota)
local_ota_label_1.set_text("可用升级文件")
local_ota_label_1.set_long_mode(lv.label.LONG.WRAP)
local_ota_label_1.set_width(lv.pct(100))
local_ota_label_1.set_pos(0, 4)
local_ota_label_1.set_size(240, 38)
local_ota_label_1.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for local_ota_label_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
local_ota_label_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
local_ota_label_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
local_ota_label_1.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
local_ota_label_1.set_style_text_font(test_font("SourceHanSerifSC_Regular", 24), lv.PART.MAIN|lv.STATE.DEFAULT)
local_ota_label_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
local_ota_label_1.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
local_ota_label_1.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
local_ota_label_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
local_ota_label_1.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
local_ota_label_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
local_ota_label_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
local_ota_label_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
local_ota_label_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
local_ota_label_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

local_ota.update_layout()
# Create out_ota
out_ota = lv.obj()
g_kb_out_ota = lv.zh_keyboard(out_ota, test_font("SourceHanSerifSC_Regular", 18))
g_kb_out_ota.add_event_cb(lambda e: ta_event_cb(e, g_kb_out_ota), lv.EVENT.ALL, None)
g_kb_out_ota.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_out_ota.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
out_ota.set_size(240, 284)
out_ota.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for out_ota, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
out_ota.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
out_ota.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
out_ota.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create out_ota_label_1
out_ota_label_1 = lv.label(out_ota)
out_ota_label_1.set_text("ONENET云平台升级")
out_ota_label_1.set_long_mode(lv.label.LONG.WRAP)
out_ota_label_1.set_width(lv.pct(100))
out_ota_label_1.set_pos(0, 4)
out_ota_label_1.set_size(240, 38)
out_ota_label_1.add_flag(lv.obj.FLAG.GESTURE_BUBBLE)
# Set style for out_ota_label_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
out_ota_label_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
out_ota_label_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
out_ota_label_1.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
out_ota_label_1.set_style_text_font(test_font("SourceHanSerifSC_Regular", 24), lv.PART.MAIN|lv.STATE.DEFAULT)
out_ota_label_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
out_ota_label_1.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
out_ota_label_1.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
out_ota_label_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
out_ota_label_1.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
out_ota_label_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
out_ota_label_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
out_ota_label_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
out_ota_label_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
out_ota_label_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

out_ota.update_layout()
# Create ota_change
ota_change = lv.obj()
g_kb_ota_change = lv.zh_keyboard(ota_change, test_font("SourceHanSerifSC_Regular", 18))
g_kb_ota_change.add_event_cb(lambda e: ta_event_cb(e, g_kb_ota_change), lv.EVENT.ALL, None)
g_kb_ota_change.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_ota_change.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
ota_change.set_size(240, 284)
ota_change.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for ota_change, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
ota_change.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)

ota_change.update_layout()
# Create game_list
game_list = lv.obj()
g_kb_game_list = lv.zh_keyboard(game_list, test_font("SourceHanSerifSC_Regular", 18))
g_kb_game_list.add_event_cb(lambda e: ta_event_cb(e, g_kb_game_list), lv.EVENT.ALL, None)
g_kb_game_list.add_flag(lv.obj.FLAG.HIDDEN)
g_kb_game_list.set_style_text_font(test_font("SourceHanSerifSC_Regular", 18), lv.PART.MAIN|lv.STATE.DEFAULT)
game_list.set_size(240, 284)
game_list.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for game_list, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
game_list.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
game_list.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)

# Create game_list_list_1
game_list_list_1 = lv.list(game_list)
game_list_list_1.set_pos(0, 44)
game_list_list_1.set_size(240, 240)
game_list_list_1.set_scrollbar_mode(lv.SCROLLBAR_MODE.OFF)
# Set style for game_list_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
game_list_list_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_list_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_list_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_list_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_list_1.set_style_bg_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_list_1.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_list_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_list_1.set_style_border_width(1, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_list_1.set_style_border_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_list_1.set_style_border_color(lv.color_hex(0xe1e6ee), lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_list_1.set_style_border_side(lv.BORDER_SIDE.FULL, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_list_1.set_style_radius(3, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_list_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

# Set style for game_list_list_1, Part: lv.PART.SCROLLBAR, State: lv.STATE.DEFAULT.
game_list_list_1.set_style_radius(3, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
game_list_list_1.set_style_bg_opa(255, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
game_list_list_1.set_style_bg_color(lv.color_hex(0xffffff), lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
game_list_list_1.set_style_bg_grad_dir(lv.GRAD_DIR.NONE, lv.PART.SCROLLBAR|lv.STATE.DEFAULT)
# Set style for game_list_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
style_game_list_list_1_extra_btns_main_default = lv.style_t()
style_game_list_list_1_extra_btns_main_default.init()
style_game_list_list_1_extra_btns_main_default.set_pad_top(10)
style_game_list_list_1_extra_btns_main_default.set_pad_left(10)
style_game_list_list_1_extra_btns_main_default.set_pad_right(10)
style_game_list_list_1_extra_btns_main_default.set_pad_bottom(10)
style_game_list_list_1_extra_btns_main_default.set_border_width(0)
style_game_list_list_1_extra_btns_main_default.set_text_color(lv.color_hex(0x000000))
style_game_list_list_1_extra_btns_main_default.set_text_font(test_font("SourceHanSerifSC_Regular", 16))
style_game_list_list_1_extra_btns_main_default.set_text_opa(255)
style_game_list_list_1_extra_btns_main_default.set_radius(8)
style_game_list_list_1_extra_btns_main_default.set_bg_opa(255)
style_game_list_list_1_extra_btns_main_default.set_bg_color(lv.color_hex(0xffffff))
style_game_list_list_1_extra_btns_main_default.set_bg_grad_dir(lv.GRAD_DIR.NONE)

# Set style for game_list_list_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
style_game_list_list_1_extra_texts_main_default = lv.style_t()
style_game_list_list_1_extra_texts_main_default.init()
style_game_list_list_1_extra_texts_main_default.set_pad_top(5)
style_game_list_list_1_extra_texts_main_default.set_pad_left(5)
style_game_list_list_1_extra_texts_main_default.set_pad_right(5)
style_game_list_list_1_extra_texts_main_default.set_pad_bottom(5)
style_game_list_list_1_extra_texts_main_default.set_border_width(0)
style_game_list_list_1_extra_texts_main_default.set_text_color(lv.color_hex(0x0D3055))
style_game_list_list_1_extra_texts_main_default.set_text_font(test_font("montserratMedium", 12))
style_game_list_list_1_extra_texts_main_default.set_text_opa(255)
style_game_list_list_1_extra_texts_main_default.set_radius(3)
style_game_list_list_1_extra_texts_main_default.set_transform_width(0)
style_game_list_list_1_extra_texts_main_default.set_bg_opa(255)
style_game_list_list_1_extra_texts_main_default.set_bg_color(lv.color_hex(0xffffff))
style_game_list_list_1_extra_texts_main_default.set_bg_grad_dir(lv.GRAD_DIR.NONE)

# Create game_list_label_1
game_list_label_1 = lv.label(game_list)
game_list_label_1.set_text("游戏列表")
game_list_label_1.set_long_mode(lv.label.LONG.WRAP)
game_list_label_1.set_width(lv.pct(100))
game_list_label_1.set_pos(0, 6)
game_list_label_1.set_size(240, 38)
# Set style for game_list_label_1, Part: lv.PART.MAIN, State: lv.STATE.DEFAULT.
game_list_label_1.set_style_border_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_label_1.set_style_radius(0, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_label_1.set_style_text_color(lv.color_hex(0x000000), lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_label_1.set_style_text_font(test_font("SourceHanSerifSC_Regular", 24), lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_label_1.set_style_text_opa(255, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_label_1.set_style_text_letter_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_label_1.set_style_text_line_space(0, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_label_1.set_style_text_align(lv.TEXT_ALIGN.CENTER, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_label_1.set_style_bg_opa(0, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_label_1.set_style_pad_top(0, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_label_1.set_style_pad_right(0, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_label_1.set_style_pad_bottom(0, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_label_1.set_style_pad_left(0, lv.PART.MAIN|lv.STATE.DEFAULT)
game_list_label_1.set_style_shadow_width(0, lv.PART.MAIN|lv.STATE.DEFAULT)

game_list.update_layout()

def clock_screen_event_handler(e):
    code = e.get_code()
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.TOP == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(menu_list, lv.SCR_LOAD_ANIM.MOVE_TOP, 300, 200, False)
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.BOTTOM == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(fast_setting, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
clock_screen.add_event_cb(lambda e: clock_screen_event_handler(e), lv.EVENT.ALL, None)

def fast_setting_event_handler(e):
    code = e.get_code()
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.TOP == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(clock_screen, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
fast_setting.add_event_cb(lambda e: fast_setting_event_handler(e), lv.EVENT.ALL, None)

def fast_setting_btn_1_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.LONG_PRESSED):
        pass
        lv.scr_load_anim(wifi_setting, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
fast_setting_btn_1.add_event_cb(lambda e: fast_setting_btn_1_event_handler(e), lv.EVENT.ALL, None)

def fast_setting_btn_2_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.LONG_PRESSED):
        pass
        lv.scr_load_anim(time_setting, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
fast_setting_btn_2.add_event_cb(lambda e: fast_setting_btn_2_event_handler(e), lv.EVENT.ALL, None)

def fast_setting_btn_3_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.LONG_PRESSED):
        pass
        lv.scr_load_anim(weather_screen, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
fast_setting_btn_3.add_event_cb(lambda e: fast_setting_btn_3_event_handler(e), lv.EVENT.ALL, None)

def weather_screen_event_handler(e):
    code = e.get_code()
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.RIGHT == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(fast_setting, lv.SCR_LOAD_ANIM.MOVE_RIGHT, 300, 200, False)
weather_screen.add_event_cb(lambda e: weather_screen_event_handler(e), lv.EVENT.ALL, None)

def menu_list_event_handler(e):
    code = e.get_code()
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.BOTTOM == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(clock_screen, lv.SCR_LOAD_ANIM.MOVE_BOTTOM, 300, 200, False)
menu_list.add_event_cb(lambda e: menu_list_event_handler(e), lv.EVENT.ALL, None)

def menu_list_img_1_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(novel_list, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
menu_list_img_1.add_event_cb(lambda e: menu_list_img_1_event_handler(e), lv.EVENT.ALL, None)

def menu_list_label_1_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(novel_list, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
menu_list_label_1.add_event_cb(lambda e: menu_list_label_1_event_handler(e), lv.EVENT.ALL, None)

def menu_list_img_2_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(video_list, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
menu_list_img_2.add_event_cb(lambda e: menu_list_img_2_event_handler(e), lv.EVENT.ALL, None)

def menu_list_label_2_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(video_list, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
menu_list_label_2.add_event_cb(lambda e: menu_list_label_2_event_handler(e), lv.EVENT.ALL, None)

def menu_list_img_3_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(photo_list, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
menu_list_img_3.add_event_cb(lambda e: menu_list_img_3_event_handler(e), lv.EVENT.ALL, None)

def menu_list_label_3_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(photo_list, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
menu_list_label_3.add_event_cb(lambda e: menu_list_label_3_event_handler(e), lv.EVENT.ALL, None)

def menu_list_img_4_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(setting_list, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
menu_list_img_4.add_event_cb(lambda e: menu_list_img_4_event_handler(e), lv.EVENT.ALL, None)

def menu_list_label_4_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(setting_list, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
menu_list_label_4.add_event_cb(lambda e: menu_list_label_4_event_handler(e), lv.EVENT.ALL, None)

def menu_list_img_5_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(game_list, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
menu_list_img_5.add_event_cb(lambda e: menu_list_img_5_event_handler(e), lv.EVENT.ALL, None)

def menu_list_label_5_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(game_list, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
menu_list_label_5.add_event_cb(lambda e: menu_list_label_5_event_handler(e), lv.EVENT.ALL, None)

def novel_display_event_handler(e):
    code = e.get_code()
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.RIGHT == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(clock_screen, lv.SCR_LOAD_ANIM.NONE, 200, 0, False)
novel_display.add_event_cb(lambda e: novel_display_event_handler(e), lv.EVENT.ALL, None)

def novel_list_event_handler(e):
    code = e.get_code()
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.RIGHT == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(menu_list, lv.SCR_LOAD_ANIM.MOVE_RIGHT, 200, 0, False)
novel_list.add_event_cb(lambda e: novel_list_event_handler(e), lv.EVENT.ALL, None)

def video_list_event_handler(e):
    code = e.get_code()
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.RIGHT == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(menu_list, lv.SCR_LOAD_ANIM.MOVE_RIGHT, 300, 200, False)
video_list.add_event_cb(lambda e: video_list_event_handler(e), lv.EVENT.ALL, None)

def photo_list_event_handler(e):
    code = e.get_code()
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.RIGHT == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(menu_list, lv.SCR_LOAD_ANIM.MOVE_RIGHT, 300, 200, False)
photo_list.add_event_cb(lambda e: photo_list_event_handler(e), lv.EVENT.ALL, None)

def setting_list_event_handler(e):
    code = e.get_code()
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.RIGHT == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(menu_list, lv.SCR_LOAD_ANIM.MOVE_RIGHT, 200, 0, False)
setting_list.add_event_cb(lambda e: setting_list_event_handler(e), lv.EVENT.ALL, None)

def setting_list_list_1_item1_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(wifi_setting, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
setting_list_list_1_item1.add_event_cb(lambda e: setting_list_list_1_item1_event_handler(e), lv.EVENT.ALL, None)

def setting_list_list_1_item2_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(time_setting, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
setting_list_list_1_item2.add_event_cb(lambda e: setting_list_list_1_item2_event_handler(e), lv.EVENT.ALL, None)

def setting_list_list_1_item3_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(ota_setting, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
setting_list_list_1_item3.add_event_cb(lambda e: setting_list_list_1_item3_event_handler(e), lv.EVENT.ALL, None)

def time_setting_event_handler(e):
    code = e.get_code()
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.RIGHT == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(setting_list, lv.SCR_LOAD_ANIM.MOVE_RIGHT, 300, 200, False)
    if (code == lv.EVENT.SCREEN_LOADED):
        pass
        time_setting_ta_6.clear_flag(lv.obj.FLAG.SCROLLABLE)
        time_setting_ta_5.clear_flag(lv.obj.FLAG.SCROLLABLE)
        time_setting_ta_4.clear_flag(lv.obj.FLAG.SCROLLABLE)
        time_setting_ta_3.clear_flag(lv.obj.FLAG.SCROLLABLE)
        time_setting_ta_2.clear_flag(lv.obj.FLAG.SCROLLABLE)
        time_setting_ta_1.clear_flag(lv.obj.FLAG.SCROLLABLE)
        time_setting.clear_flag(lv.obj.FLAG.SCROLLABLE)
time_setting.add_event_cb(lambda e: time_setting_event_handler(e), lv.EVENT.ALL, None)

def time_setting_btn_2_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(setting_list, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
time_setting_btn_2.add_event_cb(lambda e: time_setting_btn_2_event_handler(e), lv.EVENT.ALL, None)

def wifi_setting_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.SCREEN_LOADED):
        pass
        wifi_setting_ta_2.clear_flag(lv.obj.FLAG.SCROLLABLE)
        wifi_setting_ta_1.clear_flag(lv.obj.FLAG.SCROLLABLE)
        wifi_setting.clear_flag(lv.obj.FLAG.SCROLLABLE)
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.RIGHT == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(setting_list, lv.SCR_LOAD_ANIM.MOVE_RIGHT, 300, 200, False)
wifi_setting.add_event_cb(lambda e: wifi_setting_event_handler(e), lv.EVENT.ALL, None)

def wifi_setting_btn_2_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(setting_list, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
wifi_setting_btn_2.add_event_cb(lambda e: wifi_setting_btn_2_event_handler(e), lv.EVENT.ALL, None)

def ota_setting_event_handler(e):
    code = e.get_code()
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.RIGHT == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(setting_list, lv.SCR_LOAD_ANIM.MOVE_RIGHT, 300, 200, False)
ota_setting.add_event_cb(lambda e: ota_setting_event_handler(e), lv.EVENT.ALL, None)

def ota_setting_list_1_item1_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(out_ota, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
ota_setting_list_1_item1.add_event_cb(lambda e: ota_setting_list_1_item1_event_handler(e), lv.EVENT.ALL, None)

def ota_setting_list_1_item2_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(local_ota, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
ota_setting_list_1_item2.add_event_cb(lambda e: ota_setting_list_1_item2_event_handler(e), lv.EVENT.ALL, None)

def ota_setting_list_1_item3_event_handler(e):
    code = e.get_code()
    if (code == lv.EVENT.CLICKED):
        pass
        lv.scr_load_anim(ota_change, lv.SCR_LOAD_ANIM.FADE_ON, 300, 200, False)
ota_setting_list_1_item3.add_event_cb(lambda e: ota_setting_list_1_item3_event_handler(e), lv.EVENT.ALL, None)

def local_ota_event_handler(e):
    code = e.get_code()
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.RIGHT == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(ota_setting, lv.SCR_LOAD_ANIM.MOVE_RIGHT, 300, 200, False)
local_ota.add_event_cb(lambda e: local_ota_event_handler(e), lv.EVENT.ALL, None)

def out_ota_event_handler(e):
    code = e.get_code()
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.RIGHT == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(ota_setting, lv.SCR_LOAD_ANIM.MOVE_RIGHT, 300, 200, False)
out_ota.add_event_cb(lambda e: out_ota_event_handler(e), lv.EVENT.ALL, None)

def ota_change_event_handler(e):
    code = e.get_code()
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.RIGHT == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(ota_setting, lv.SCR_LOAD_ANIM.MOVE_RIGHT, 300, 200, False)
ota_change.add_event_cb(lambda e: ota_change_event_handler(e), lv.EVENT.ALL, None)

def game_list_event_handler(e):
    code = e.get_code()
    indev = lv.indev_get_act()
    gestureDir = lv.DIR.NONE
    if indev is not None: gestureDir = indev.get_gesture_dir()
    if (code == lv.EVENT.GESTURE and lv.DIR.RIGHT == gestureDir):
        if indev is not None: indev.wait_release()
        pass
        lv.scr_load_anim(menu_list, lv.SCR_LOAD_ANIM.MOVE_RIGHT, 300, 200, False)
game_list.add_event_cb(lambda e: game_list_event_handler(e), lv.EVENT.ALL, None)

# content from custom.py

# Load the default screen
lv.scr_load(clock_screen)

while SDL.check():
    time.sleep_ms(5)

