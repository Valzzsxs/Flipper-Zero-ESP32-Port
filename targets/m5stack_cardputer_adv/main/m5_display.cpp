// Use the manufacturer's Cardputer ADV setup for reset, LCD power settings,
// orientation and the bidirectional serial data line. Keep the UI in C.
#include <M5GFX.h>
#include <boards/board.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <furi_hal_display.h>
#include "panel.h"

namespace {
constexpr const char* tag = "ADV3";
constexpr int W = BOARD_LCD_H_RES, H = BOARD_LCD_V_RES;
constexpr int sw = 232, sh = 116, left = (W - sw) / 2, top = (H - sh) / 2;
constexpr int rows = 8;
static_assert(W == 240 && H == 135 && BOARD_LCD_SPI_HOST == SPI3_HOST);

// M5GFX with swapBytes=true accepts native (host-endian) RGB565 samples.
constexpr uint16_t paper = __builtin_bswap16(BOARD_LCD_FG_COLOR);
constexpr uint16_t ink = __builtin_bswap16(BOARD_LCD_BG_COLOR);
constexpr uint16_t bars[] = {0xf800, 0x07e0, 0x001f, 0xffff};
alignas(4) uint16_t pixels[W * rows];
M5GFX lcd;
AdvLcdTest result{};
esp_err_t error = ESP_ERR_INVALID_STATE;
int ink_x = -1, ink_y = -1;

bool near_color(uint16_t a, uint16_t b) {
    // RAMRD can round the least significant channel bits during conversion.
    return ((a ^ b) & 0xe71c) == 0;
}

void test_pattern() {
    auto* panel = lcd.panel();
    result.id = panel->readCommand(0x04, 0, 3) & 0xffffff;
    result.mhz = panel->getBus()->getClock() / 1000000;
    // Independent of the Canvas buffer and of the keyboard and SD card.
    lcd.fillScreen(ink);
    lcd.setTextSize(2);
    lcd.setTextColor(bars[3], ink);
    lcd.setCursor(18, 9);
    lcd.print("CARDPUTER ADV  R3");
    for(int i = 0; i < 4; ++i)
        lcd.fillRect(i * W / 4, 32, W / 4, H - 32, bars[i]);
    lcd.waitDMA();
    vTaskDelay(pdMS_TO_TICKS(45));
    result.bars = 0;
    unsigned samples[4];
    for(int i = 0; i < 4; ++i) {
        samples[i] = lcd.readPixel((2 * i + 1) * W / 8, 85);
        result.bars += near_color(samples[i], bars[i]);
    }
    ESP_LOGI(tag, "M5GFX LCD=%06lx SPI=%uMHz bars=%u/4 RGBW=%04x,%04x,%04x,%04x",
             (unsigned long)result.id, result.mhz, result.bars, samples[0], samples[1],
             samples[2], samples[3]);
}
} // namespace

esp_err_t adv_panel_start(void) {
    m5gfx::detect_config_t cfg{};
    cfg.fixed_board = m5gfx::board_M5CardputerADV;
    lcd.setDetectConfig(cfg);
    if(!lcd.init() || !lcd.panel() || !lcd.panel()->getBus()) return ESP_FAIL;
    // Keep the proven R2 GPIO path at 100%. M5GFX only owns display data now.
    lcd.panel()->setLight(nullptr);
    esp_err_t err = adv_backlight_on();
    if(err != ESP_OK) return err;
    lcd.setColorDepth(16);
    lcd.setRotation(0); // ADV profile already applies the 90 degree offset
    if(lcd.width() != W || lcd.height() != H) return ESP_ERR_INVALID_SIZE;
    lcd.setSwapBytes(true);
    auto* bus = lcd.panel()->getBus();
    bus->setReadClock(4000000);
    test_pattern();
    if(result.bars != 4) {
        // A mismatch may be limited to reads. Retry once at conservative
        // clocks and still proceed to the desktop on write-only panels.
        ESP_LOGW(tag, "Retrying display test at 10 MHz");
        bus->setClock(10000000);
        bus->setReadClock(2000000);
        lcd.startWrite();
        lcd.writeCommand(0x11); // SLPOUT
        lcd.endWrite();
        vTaskDelay(pdMS_TO_TICKS(150));
        lcd.setColorDepth(16);
        lcd.setRotation(0);
        lcd.startWrite();
        lcd.writeCommand(0x29); // DISPON
        lcd.endWrite();
        vTaskDelay(pdMS_TO_TICKS(35));
        test_pattern();
    }
    return error = ESP_OK;
}

void furi_hal_display_commit(const uint8_t* data, uint32_t size) {
    if(error != ESP_OK) return;
    if(!data || size != 1024) {
        error = ESP_ERR_INVALID_SIZE;
        return;
    }
    ink_x = ink_y = -1;
    lcd.startWrite();
    for(int y0 = 0; y0 < H; y0 += rows) {
        const int n = H - y0 < rows ? H - y0 : rows;
        for(int dy = 0; dy < n; ++dy) {
            int y = y0 + dy;
            uint16_t* line = pixels + W * dy;
            for(int x = 0; x < W; ++x) line[x] = paper;
            if(y < top || y >= top + sh) continue;
            const int sy = (y - top) * 64 / sh;
            const uint8_t* page = data + 128 * (sy / 8);
            for(int x = 0; x < sw; ++x) {
                if(page[x * 128 / sw] & (1u << (sy % 8))) {
                    line[left + x] = ink;
                    if(ink_x < 0) {
                        ink_x = left + x;
                        ink_y = y;
                    }
                }
            }
        }
        lcd.pushImage(0, y0, W, n, pixels);
        lcd.waitDMA();
    }
    lcd.endWrite();
}

AdvLcdTest adv_panel_check_home(void) {
    // Sample the margin and an actual set bit in the first desktop frame.
    // Results stay in the heartbeat in case USB was opened late.
    const unsigned a = lcd.readPixel(1, 1);
    const unsigned b = ink_x >= 0 ? lcd.readPixel(ink_x, ink_y) : 0xffff;
    result.home = near_color(a, paper) + (ink_x >= 0 && near_color(b, ink));
    ESP_LOGI(tag, "home=%u/2 paper=%04x ink=%04x", result.home, a, b);
    return result;
}

esp_err_t adv_panel_last_error(void) {
    return error;
}
