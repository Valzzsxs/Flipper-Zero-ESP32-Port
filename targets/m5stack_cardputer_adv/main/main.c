#include "keyboard.h"
#include "ui.h"
#include <driver/ledc.h>
#include <esp_log.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <boards/board.h>
#include <furi_hal_display.h>

static AdvUi ui;

static void backlight_init(void) {
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));
    const ledc_channel_config_t channel = {
        .gpio_num = BOARD_PIN_LCD_BL,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .flags.output_invert = BOARD_LCD_BL_ACTIVE_LOW,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&channel));
}

void app_main(void) {
    ESP_LOGI("ADV", "Cardputer ADV / local desktop");
    backlight_init();
    furi_hal_display_init();
    adv_ui_init(&ui);
    unsigned last_brightness = 0;
    uint64_t retry = 0;
    uint64_t last_refresh = 0;

    while(true) {
        ui.now = esp_timer_get_time() / 1000;
        bool online = ui.keyboard_ok;
        if(online)
            ui.keyboard_ok = adv_keyboard_poll((uint32_t)ui.now, adv_ui_typing, adv_ui_input, &ui);
        else if(ui.now >= retry) {
            ui.keyboard_ok = adv_keyboard_start();
            retry = ui.now + 1500;
        }
        if(online != ui.keyboard_ok) {
            ESP_LOGI("ADV", "TCA8418 %s", ui.keyboard_ok ? "ready" : "offline");
            ui.dirty = true;
        }
        if(ui.brightness != last_brightness) {
            ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, ui.brightness * 255 / 100));
            ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
            last_brightness = ui.brightness;
        }
        if(ui.screen == AdvStopwatch && ui.running && ui.now / 100 != last_refresh / 100)
            ui.dirty = true;
        if(ui.screen == AdvAbout && ui.now / 1000 != last_refresh / 1000)
            ui.dirty = true;
        if(ui.dirty) {
            ui.heap_kb = esp_get_free_heap_size() / 1024;
            adv_ui_render(&ui);
            last_refresh = ui.now;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
