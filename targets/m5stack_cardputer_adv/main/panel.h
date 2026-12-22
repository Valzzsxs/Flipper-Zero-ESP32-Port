#pragma once

#include <esp_err.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t id;
    unsigned bars;
    unsigned home;
    unsigned mhz;
} AdvLcdTest;

// These calls all run on the single UI task.
esp_err_t adv_backlight_on(void);
const char* adv_backlight_state(void);
void adv_brightness(unsigned percent);
esp_err_t adv_panel_start(void);
esp_err_t adv_panel_last_error(void);
AdvLcdTest adv_panel_check_home(void);
void adv_panel_fault(esp_err_t err) __attribute__((noreturn));

#ifdef __cplusplus
}
#endif
