#ifndef _ST7789_DRIVER_H_
#define _ST7789_DRIVER_H_
#include "driver/gpio.h"
#include "esp_err.h"

typedef void(*lcd_flush_done_cb)(void* param);

typedef struct
{
    gpio_num_t  mosi;
    gpio_num_t  clk;
    gpio_num_t  cs;
    gpio_num_t  dc;
    gpio_num_t  rst;
    gpio_num_t  bl;
    uint32_t    spi_fre;
    uint16_t    width;
    uint16_t    height;
    uint8_t     spin;
    lcd_flush_done_cb   done_cb;
    void*       cb_param;
}st7789_cfg_t;

#define LCD_WIDTH   240
#define LCD_HEIGHT  284

esp_err_t st7789_driver_hw_init(st7789_cfg_t* cfg);

esp_err_t st7789_driver_init(void);

void st7789_flush(int x1,int x2,int y1,int y2,void *data);

void st7789_lcd_backlight(bool enable);
void st7789_lcd_set_brightness(uint8_t percent);
uint8_t st7789_lcd_get_brightness(void);

void st7789_lcd_set_brightness_temp(uint8_t percent);

void st7789_driver_deinit(bool sleep_mode);

#endif
