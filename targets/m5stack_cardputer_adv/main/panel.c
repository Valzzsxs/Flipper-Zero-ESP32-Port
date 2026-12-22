// Keep the working R2 backlight path independent of panel communication.
#include "panel.h"
#include <driver/gpio.h>
#include <driver/ledc.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <boards/board.h>

#define TAG "ADV3"
#define TRY(call) do { esp_err_t e_ = (call); if(e_ != ESP_OK) return e_; } while(0)
#define BL_ON (!BOARD_LCD_BL_ACTIVE_LOW)

static bool pwm;

static esp_err_t output(int pin, int level) {
    TRY(gpio_reset_pin(pin));
    TRY(gpio_set_level(pin, level));
    return gpio_set_direction(pin, GPIO_MODE_OUTPUT);
}

esp_err_t adv_backlight_on(void) {
    // Restore the normal GPIO route even if a previous app used PWM.
    pwm = false;
    TRY(output(BOARD_PIN_LCD_BL, BL_ON));
    // Keep the input sampler active for the USB diagnostics while driving BL.
    return gpio_set_direction(BOARD_PIN_LCD_BL, GPIO_MODE_INPUT_OUTPUT);
}

const char* adv_backlight_state(void) {
    if(pwm) return "PWM";
    return gpio_get_level(BOARD_PIN_LCD_BL) ? "HIGH" : "LOW";
}

static esp_err_t start_pwm(unsigned duty) {
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    TRY(ledc_timer_config(&timer));
    const ledc_channel_config_t channel = {
        .gpio_num = BOARD_PIN_LCD_BL,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .duty = duty,
        .flags.output_invert = BOARD_LCD_BL_ACTIVE_LOW,
    };
    return ledc_channel_config(&channel);
}

void adv_brightness(unsigned percent) {
    if(!pwm && percent == 100) return;
    if(percent < 10 || percent > 100) return;
    unsigned duty = percent * 255 / 100;
    esp_err_t err;
    if(!pwm) {
        err = start_pwm(duty);
        pwm = err == ESP_OK;
    } else {
        err = ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
        if(err == ESP_OK) err = ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    }
    if(err != ESP_OK) {
        ESP_LOGW(TAG, "PWM unavailable (%s), restoring GPIO38", esp_err_to_name(err));
        adv_backlight_on();
    }
}

void adv_panel_fault(esp_err_t err) {
    adv_backlight_on();
    while(true) {
        ESP_LOGE(TAG, "LCD init/transfer failed: %s", esp_err_to_name(err));
        for(unsigned blink = 0; blink < 2; ++blink) {
            gpio_set_level(BOARD_PIN_LCD_BL, !BL_ON);
            vTaskDelay(pdMS_TO_TICKS(180));
            gpio_set_level(BOARD_PIN_LCD_BL, BL_ON);
            vTaskDelay(pdMS_TO_TICKS(180));
        }
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
