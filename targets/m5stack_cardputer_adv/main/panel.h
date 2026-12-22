#pragma once

#include <esp_err.h>
#include <stdint.h>

// Local UI only. Called from app_main, which owns both the LCD and backlight.
esp_err_t adv_backlight_on(void);
const char* adv_backlight_state(void);
void adv_brightness(unsigned percent);
esp_err_t adv_panel_start(void);
esp_err_t adv_panel_last_error(void);
void adv_panel_fault(esp_err_t err) __attribute__((noreturn));
