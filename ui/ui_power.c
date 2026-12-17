#include "ui_internal.h"

#include "st7789_driver.h"
#include "cst816t_driver.h"
#include "SD_card.h"
#include "rtc_time_service.h"
#include "wifi_manager.h"
#include "onenet_ota.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "driver/gpio.h"
#include "driver/rtc_io.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stdbool.h>

static const char *TAG = "ui_power";

#define KEY_OK_GPIO     GPIO_NUM_7
#define KEY_UP_GPIO     GPIO_NUM_6
#define KEY_DOWN_GPIO   GPIO_NUM_5

#define DIM_MS        15000
#define OFF_MS        30000
#define SLEEP_MS      60000
#define DIM_PERCENT   20
#define LONG_PRESS_MS 3000

static bool     s_inited    = false;
static bool     s_dimmed    = false;
static bool     s_off       = false;
static uint32_t s_idle_ms   = 0;
static uint32_t s_sleep_count = 0;
static uint32_t s_ok_hold_ms = 0;
static uint8_t  s_saved_brightness = 60;

static bool any_key_pressed(void)
{
    return (gpio_get_level(KEY_OK_GPIO)   == 1) ||
           (gpio_get_level(KEY_UP_GPIO)   == 1) ||
           (gpio_get_level(KEY_DOWN_GPIO) == 1);
}

static void backlight_apply_idle_state(int level)
{
    switch (level) {
    case 0:
        if (s_off) {
            st7789_lcd_backlight(true);
            s_off = false;
        }
        if (s_dimmed) {
            st7789_lcd_set_brightness_temp(s_saved_brightness);
            s_dimmed = false;
        }
        break;

    case 1:
        if (!s_dimmed && !s_off) {
            st7789_lcd_set_brightness_temp(DIM_PERCENT);
            s_dimmed = true;
            ESP_LOGI(TAG, "idle %us -> dim %u%%",
                     (unsigned)(DIM_MS / 1000), (unsigned)DIM_PERCENT);
        }
        break;

    case 2:
        if (!s_off) {
            st7789_lcd_backlight(false);
            s_off = true;
            ESP_LOGI(TAG, "idle %us -> backlight off", (unsigned)(OFF_MS / 1000));
        }
        break;

    default:
        break;
    }
}

static void peripherals_prepare_for_sleep(bool for_deep_sleep)
{
    ui_novel_close_file();

    if (for_deep_sleep) {
        cst816t_prepare_for_deep_sleep();
        wifi_manager_stop();
    } else {
        cst816t_low_power(true);
    }

    SD_card_deinit();
    rtc_time_service_prepare_for_sleep();
    ESP_LOGI(TAG, "peripherals prepared (deep=%d)", (int)for_deep_sleep);
}

static void peripherals_resume_after_light_sleep(void)
{
    esp_err_t sd = SD_card_init();
    ESP_LOGI(TAG, "SD remount: %s", esp_err_to_name(sd));

    cst816t_low_power(false);

    esp_err_t rtc = rtc_time_service_init_shared_i2c();
    if (rtc == ESP_OK) {
        rtc_time_service_boot_sync_system_from_rtc();
    }
    ESP_LOGI(TAG, "peripherals resumed (rtc=%s)", esp_err_to_name(rtc));
}

static void restore_display_after_wake(void)
{
    st7789_driver_deinit(true);
    st7789_driver_init();

    st7789_lcd_backlight(true);
    s_off = false;
    s_dimmed = false;

    lv_obj_invalidate(lv_scr_act());
    lv_refr_now(NULL);
}

static void enter_deep_sleep(void)
{
    ESP_LOGW(TAG, "long press %u ms -> deep sleep (press KEY_OK to wake)",
             (unsigned)s_ok_hold_ms);

    st7789_lcd_backlight(false);

    vTaskDelay(pdMS_TO_TICKS(200));

    peripherals_prepare_for_sleep(true);

    rtc_gpio_init(KEY_OK_GPIO);
    rtc_gpio_set_direction(KEY_OK_GPIO, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pullup_dis(KEY_OK_GPIO);
    rtc_gpio_pulldown_en(KEY_OK_GPIO);

    esp_sleep_enable_ext0_wakeup(KEY_OK_GPIO, 1);

    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);

    esp_deep_sleep_start();
}

static void enter_light_sleep(void)
{
    ESP_LOGI(TAG, "idle %us -> light sleep; keys: 5=%d 6=%d 7=%d",
             (unsigned)(SLEEP_MS / 1000),
             gpio_get_level(KEY_DOWN_GPIO),
             gpio_get_level(KEY_UP_GPIO),
             gpio_get_level(KEY_OK_GPIO));

    st7789_lcd_backlight(false);
    s_off = true;

    vTaskDelay(pdMS_TO_TICKS(200));

    peripherals_prepare_for_sleep(false);

    rtc_gpio_init(KEY_OK_GPIO);
    rtc_gpio_set_direction(KEY_OK_GPIO, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pullup_dis(KEY_OK_GPIO);
    rtc_gpio_pulldown_en(KEY_OK_GPIO);

    esp_sleep_enable_ext0_wakeup(KEY_OK_GPIO, 1);

    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);

    int64_t t0 = esp_timer_get_time();
    esp_light_sleep_start();
    int64_t dt_ms = (esp_timer_get_time() - t0) / 1000;
    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();

    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_EXT0);
    rtc_gpio_deinit(KEY_OK_GPIO);
    {
        gpio_config_t cfg = {
            .pin_bit_mask  = BIT64(KEY_OK_GPIO),
            .mode          = GPIO_MODE_INPUT,
            .pull_up_en    = GPIO_PULLUP_DISABLE,
            .pull_down_en  = GPIO_PULLDOWN_ENABLE,
            .intr_type     = GPIO_INTR_DISABLE,
        };
        gpio_config(&cfg);
    }

    s_sleep_count++;
    s_idle_ms = 0;

    peripherals_resume_after_light_sleep();
    restore_display_after_wake();

    ESP_LOGI(TAG, "woke after %d ms (cause=%d)", (int)dt_ms, (int)cause);
}

void ui_power_init(void)
{
    if (s_inited) return;

    gpio_config_t cfg = {
        .pin_bit_mask = BIT64(KEY_OK_GPIO) | BIT64(KEY_UP_GPIO) | BIT64(KEY_DOWN_GPIO),
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&cfg);

    uint8_t cur = st7789_lcd_get_brightness();
    s_saved_brightness = (cur <= 25) ? 60 : cur;

    s_idle_ms = 0;
    s_inited = true;

    ESP_LOGI(TAG, "ready: keys 5/6/7, dim %us / off %us / sleep %us, brightness %u%%",
             (unsigned)(DIM_MS / 1000), (unsigned)(OFF_MS / 1000),
             (unsigned)(SLEEP_MS / 1000), (unsigned)s_saved_brightness);
}

void ui_power_poll(void)
{
    if (!s_inited) return;

    if (gpio_get_level(KEY_OK_GPIO) == 1) {
        s_ok_hold_ms += 200;
        if (s_ok_hold_ms == 3000) {
            ESP_LOGW(TAG, "KEY_OK held 3s, release to enter deep sleep");
        }
    } else {
        if (s_ok_hold_ms >= LONG_PRESS_MS) {
            enter_deep_sleep();
        }
        s_ok_hold_ms = 0;
    }

    uint32_t touch_idle = lv_disp_get_inactive_time(NULL);
    bool active = any_key_pressed() || (touch_idle < 1000);

    onenet_state_t onenet_st = onenet_ota_state();
    if (ui_video_is_active() || ui_ota_is_busy() ||
        onenet_st == ONENET_CHECKING || onenet_st == ONENET_DOWNLOADING ||
        ui_photo_is_busy() || ui_net_sync_inflight() ||
        ui_net_state() == UI_NET_CONNECTING) {
        active = true;
    }

    if (active) {
        s_idle_ms = 0;
        backlight_apply_idle_state(0);
        return;
    }

    s_idle_ms += 200;

    if (s_idle_ms >= SLEEP_MS) {

        if (any_key_pressed()) {
            s_idle_ms = 0;
            return;
        }
        enter_light_sleep();
        return;
    }

    if (s_idle_ms >= OFF_MS) {
        backlight_apply_idle_state(2);
        return;
    }

    if (s_idle_ms >= DIM_MS) {
        backlight_apply_idle_state(1);
        return;
    }
}
