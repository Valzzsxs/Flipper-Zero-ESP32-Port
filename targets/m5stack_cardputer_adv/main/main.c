#include "keyboard.h"
#include "panel.h"
#include "ui.h"
#include <esp_log.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

static AdvUi ui;
static const char* const tag = "ADV3";

static void check_lcd(void) {
    esp_err_t err = adv_panel_last_error();
    if(err != ESP_OK) adv_panel_fault(err);
}

void app_main(void) {
    esp_err_t err = adv_backlight_on();
    if(err != ESP_OK) adv_panel_fault(err);
    ESP_LOGI(tag, "1 GPIO38=%s, reset=%d", adv_backlight_state(), (int)esp_reset_reason());
    err = adv_panel_start();
    if(err != ESP_OK) adv_panel_fault(err);
    ESP_LOGI(tag, "RGBW test complete");
    vTaskDelay(pdMS_TO_TICKS(1800));

    ESP_LOGI(tag, "Starting Canvas");
    adv_ui_init(&ui);
    check_lcd();
    // Show the home screen before the first I2C transaction.
    ui.keyboard_ok = true;
    adv_ui_render(&ui);
    check_lcd();
    const AdvLcdTest lcd = adv_panel_check_home();
    ESP_LOGI(tag, "Home submitted, starting TCA8418");
    ui.keyboard_ok = adv_keyboard_start();
    ui.dirty = !ui.keyboard_ok;
    ESP_LOGI(tag, "Keyboard %s", ui.keyboard_ok ? "ready" : "offline");

    unsigned last_brightness = 100;
    uint64_t retry = esp_timer_get_time() / 1000 + 1500;
    uint64_t last_refresh = 0;
    uint64_t heartbeat = 0;
    while(true) {
        ui.now = esp_timer_get_time() / 1000;
        if(ui.now >= heartbeat) {
            ESP_LOGI(tag, "running %lus LCD=%06lx bars=%u/4 home=%u/2 SPI=%uMHz "
                     "GPIO38=%s keyboard=%s screen=%u heap=%lu",
                     (unsigned long)(ui.now / 1000), (unsigned long)lcd.id, lcd.bars,
                     lcd.home, lcd.mhz, adv_backlight_state(), ui.keyboard_ok ? "ok" : "offline",
                     (unsigned)ui.screen, (unsigned long)esp_get_free_heap_size());
            heartbeat = ui.now + 5000;
        }
        bool online = ui.keyboard_ok;
        if(online) {
            ui.keyboard_ok = adv_keyboard_poll((uint32_t)ui.now, adv_ui_typing, adv_ui_input, &ui);
        } else if(ui.now >= retry) {
            ui.keyboard_ok = adv_keyboard_start();
            retry = ui.now + 1500;
        }
        if(online != ui.keyboard_ok) {
            ESP_LOGI(tag, "TCA8418 %s", ui.keyboard_ok ? "ready" : "offline");
            ui.dirty = true;
        }
        if(ui.brightness != last_brightness) {
            adv_brightness(ui.brightness);
            last_brightness = ui.brightness;
        }
        if(ui.screen == AdvStopwatch && ui.running && ui.now / 100 != last_refresh / 100)
            ui.dirty = true;
        if(ui.screen == AdvAbout && ui.now / 1000 != last_refresh / 1000)
            ui.dirty = true;
        if(ui.dirty) {
            ui.heap_kb = esp_get_free_heap_size() / 1024;
            adv_ui_render(&ui);
            check_lcd();
            last_refresh = ui.now;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
