// Dedicated Cardputer ADV display path. Draw a hardware test before starting
// Furi, allocating a menu, mounting any card or opening the keyboard bus.
#include "panel.h"
#include <driver/gpio.h>
#include <driver/ledc.h>
#include <driver/spi_master.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <boards/board.h>
#include <furi_hal_display.h>
#include <string.h>

#define TAG "ADV2"
#define TRY(call) do { esp_err_t e_ = (call); if(e_ != ESP_OK) return e_; } while(0)
#define LCD_W BOARD_LCD_H_RES
#define LCD_H BOARD_LCD_V_RES
#define BL_ON (!BOARD_LCD_BL_ACTIVE_LOW)
#define LCD_CS BOARD_PIN_LCD_CS
#define LCD_DC BOARD_PIN_LCD_DC
#define LCD_RST BOARD_PIN_LCD_RST

enum { Width = 232, Height = 116, X0 = (LCD_W - Width) / 2, Y0 = (LCD_H - Height) / 2 };
_Static_assert(LCD_W == 240 && LCD_H == 135, "Cardputer ADV panel only");
_Static_assert(BOARD_LCD_SPI_HOST != BOARD_SD_SPI_HOST, "LCD needs a dedicated SPI host");

static spi_device_handle_t lcd;
static esp_err_t lcd_error = ESP_ERR_INVALID_STATE;
static bool pwm;
static uint16_t line[LCD_W];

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

// This SPI host belongs solely to the display. CS stays asserted across the
// command, its parameters and every chunk of RAMWR. No ISR or DMA handshake.
static esp_err_t send_bytes(const uint8_t* bytes, size_t size) {
    while(size) {
        size_t n = size > 64 ? 64 : size;
        // The ESP32-S3 FIFO is written in whole words. Supply a padded word
        // for short commands without reading past a one-byte parameter.
        uint32_t tail = 0;
        spi_transaction_t t = {.length = n * 8, .tx_buffer = bytes};
        if(n < sizeof(tail)) {
            memcpy(&tail, bytes, n);
            t.tx_buffer = &tail;
        }
        TRY(spi_device_polling_transmit(lcd, &t));
        size -= n;
        bytes += n;
    }
    return ESP_OK;
}

static esp_err_t command(uint8_t cmd, const uint8_t* bytes, size_t size) {
    TRY(gpio_set_level(LCD_DC, 0));
    TRY(send_bytes(&cmd, 1));
    TRY(gpio_set_level(LCD_DC, 1));
    return send_bytes(bytes, size);
}

static esp_err_t init_panel(void) {
    TRY(gpio_set_level(LCD_RST, 0));
    vTaskDelay(pdMS_TO_TICKS(25));
    TRY(gpio_set_level(LCD_RST, 1));
    vTaskDelay(pdMS_TO_TICKS(150));
    TRY(gpio_set_level(LCD_CS, 0));
    TRY(command(0x01, NULL, 0)); // SWRESET
    vTaskDelay(pdMS_TO_TICKS(150));
    TRY(command(0x11, NULL, 0)); // SLPOUT
    vTaskDelay(pdMS_TO_TICKS(150));
    const uint8_t orientation = (BOARD_LCD_SWAP_XY ? 0x20 : 0) |
        (BOARD_LCD_MIRROR_X ? 0x40 : 0) | (BOARD_LCD_MIRROR_Y ? 0x80 : 0) |
        (BOARD_LCD_COLOR_ORDER_BGR ? 0x08 : 0);
    TRY(command(0x36, &orientation, 1));
    TRY(command(0x3a, (uint8_t[]){0x55}, 1)); // RGB565, high byte first
    TRY(command(0xb0, (uint8_t[]){0x00, 0xc0}, 2)); // RAMCTRL
    TRY(command(BOARD_LCD_INVERT_COLOR ? 0x21 : 0x20, NULL, 0));
    TRY(command(0x38, NULL, 0)); // IDMOFF
    TRY(command(0x13, NULL, 0)); // NORON
    TRY(command(0x29, NULL, 0)); // DISPON
    vTaskDelay(pdMS_TO_TICKS(30));
    return ESP_OK;
}

static esp_err_t set_window(void) {
    const unsigned x = BOARD_LCD_GAP_X, y = BOARD_LCD_GAP_Y;
    const unsigned right = x + LCD_W - 1, bottom = y + LCD_H - 1;
    const uint8_t cols[] = {x >> 8, x & 255, right >> 8, right & 255};
    const uint8_t rows[] = {y >> 8, y & 255, bottom >> 8, bottom & 255};
    TRY(command(0x2a, cols, sizeof(cols)));
    TRY(command(0x2b, rows, sizeof(rows)));
    return command(0x2c, NULL, 0);
}

static esp_err_t paint(const uint8_t* data) {
    TRY(set_window());
    if(!data) {
        // Little-endian storage of the ST7789's big-endian pixel bytes.
        const uint16_t colors[] = {0x00f8, 0xe007, 0x1f00, 0xffff};
        for(unsigned x = 0; x < LCD_W; ++x) line[x] = colors[x * 4 / LCD_W];
    }
    for(unsigned y = 0; y < LCD_H; ++y) {
        if(data) {
            for(unsigned x = 0; x < LCD_W; ++x) line[x] = BOARD_LCD_FG_COLOR;
            if(y >= Y0 && y < Y0 + Height) {
                unsigned sy = (y - Y0) * 64 / Height;
                const uint8_t* page = data + 128 * (sy / 8);
                for(unsigned x = 0; x < Width; ++x)
                    if(page[x * 128 / Width] & (1u << (sy % 8))) line[X0 + x] = BOARD_LCD_BG_COLOR;
            }
        }
        TRY(send_bytes((const uint8_t*)line, sizeof(line)));
    }
    return ESP_OK;
}

static esp_err_t frame(const uint8_t* data) {
    TRY(spi_device_acquire_bus(lcd, portMAX_DELAY));
    esp_err_t err = gpio_set_level(LCD_CS, 0);
    if(err == ESP_OK) err = paint(data);
    gpio_set_level(LCD_CS, 1);
    spi_device_release_bus(lcd);
    return err;
}

esp_err_t adv_panel_start(void) {
    TRY(output(LCD_CS, 1));
    TRY(output(LCD_DC, 1));
    TRY(output(LCD_RST, 1));
    const spi_bus_config_t bus = {
        .mosi_io_num = BOARD_PIN_LCD_MOSI,
        .miso_io_num = -1,
        .sclk_io_num = BOARD_PIN_LCD_SCLK,
        .quadwp_io_num = -1, .quadhd_io_num = -1,
        .max_transfer_sz = 64,
    };
    const spi_device_interface_config_t dev = {
        .mode = 0,
        .clock_speed_hz = 20000000,
        .spics_io_num = -1,
        .queue_size = 1,
        .flags = SPI_DEVICE_HALFDUPLEX,
    };
    TRY(spi_bus_initialize(BOARD_LCD_SPI_HOST, &bus, SPI_DMA_DISABLED));
    TRY(spi_bus_add_device(BOARD_LCD_SPI_HOST, &dev, &lcd));
    ESP_LOGI(TAG, "2 SPI ready, ST7789 reset");
    esp_err_t err = init_panel();
    gpio_set_level(LCD_CS, 1);
    if(err != ESP_OK) return err;
    lcd_error = frame(NULL);
    return lcd_error;
}

void furi_hal_display_commit(const uint8_t* data, uint32_t size) {
    if(lcd_error != ESP_OK) return;
    lcd_error = (data && size == 1024) ? frame(data) : ESP_ERR_INVALID_SIZE;
}

esp_err_t adv_panel_last_error(void) {
    return lcd_error;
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
