#ifndef _CST816T_DRIVER_H_
#define _CST816T_DRIVER_H_
#include "driver/gpio.h"
#include "esp_err.h"

typedef struct
{
    gpio_num_t  scl;
    gpio_num_t  sda;
    uint32_t    fre;
    uint16_t    x_limit;
    uint16_t    y_limit;
}cst816t_cfg_t;

esp_err_t   cst816t_init(cst816t_cfg_t* cfg);

void cst816t_read(int16_t *x,int16_t *y,int *state);

void cst816t_prepare_for_sleep(void);

void cst816t_low_power(bool on);
void cst816t_prepare_for_deep_sleep(void);
void cst816t_reinit(void);

#endif
