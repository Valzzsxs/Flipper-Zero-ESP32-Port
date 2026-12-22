#include "keyboard.h"
#include <driver/i2c_master.h>
#include <boards/board.h>
#include <esp_log.h>

static i2c_master_bus_handle_t bus;
static i2c_master_dev_handle_t keyboard;
static AdvKeys keys;

static bool read_reg(uint8_t reg, uint8_t* value) {
    return i2c_master_transmit_receive(keyboard, &reg, 1, value, 1, 30) == ESP_OK;
}

static bool write_reg(uint8_t reg, uint8_t value) {
    const uint8_t data[] = {reg, value};
    return i2c_master_transmit(keyboard, data, sizeof(data), 30) == ESP_OK;
}

enum { KeyInterrupt = 1, Overflow = 8, FifoSize = 10 };

static bool flush_fifo(void) {
    for(unsigned i = 0; i < FifoSize; ++i) {
        uint8_t raw;
        if(!read_reg(TCA8418_REG_KEY_EVENT_A, &raw)) return false;
        if(!raw) break;
    }
    return write_reg(TCA8418_REG_INT_STAT, Overflow | KeyInterrupt);
}

bool adv_keyboard_start(void) {
    const i2c_master_bus_config_t config = {
        .i2c_port = KB_I2C_PORT,
        .sda_io_num = KB_PIN_SDA,
        .scl_io_num = KB_PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    const i2c_device_config_t device = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = KB_I2C_ADDR,
        .scl_speed_hz = KB_I2C_FREQ_HZ,
    };
    if(!bus && i2c_new_master_bus(&config, &bus) != ESP_OK) return false;
    if(!keyboard && i2c_master_bus_add_device(bus, &device, &keyboard) != ESP_OK) return false;

    // Same 7 x 8 electrical matrix as M5Cardputer. DEBOUNCE_DIS is active high.
    static const uint8_t setup[][2] = {
        {TCA8418_REG_KP_GPIO1, 0x7f}, {TCA8418_REG_KP_GPIO2, 0xff},
        {TCA8418_REG_KP_GPIO3, 0},    {TCA8418_REG_DEBOUNCE1, 0},
        {TCA8418_REG_DEBOUNCE2, 0},   {TCA8418_REG_DEBOUNCE3, 0},
        {TCA8418_REG_CFG, TCA8418_CFG_KE_IEN | (1U << 3)}, // key and overflow status
    };
    for(size_t i = 0; i < sizeof(setup) / sizeof(setup[0]); ++i) {
        if(!write_reg(setup[i][0], setup[i][1])) return false;
    }
    uint8_t rows;
    return read_reg(TCA8418_REG_KP_GPIO1, &rows) && rows == 0x7f && flush_fifo();
}

bool adv_keyboard_poll(uint32_t now, bool (*typing)(void*), AdvEmit emit, void* ctx) {
    uint8_t status, count;
    if(!read_reg(TCA8418_REG_INT_STAT, &status)) goto fault;
    if(status & Overflow) {
        adv_key_cancel(&keys, emit, ctx);
        return flush_fifo();
    }
    if(!read_reg(TCA8418_REG_KEY_LCK_EC, &count)) goto fault;
    count &= 0x0f;
    if(count > FifoSize) goto fault;
    for(unsigned n = 0; n < count; ++n) {
        uint8_t raw;
        if(!read_reg(TCA8418_REG_KEY_EVENT_A, &raw)) goto fault;
        if(!raw) break;
        adv_key_feed(&keys, raw, typing(ctx), now, emit, ctx);
    }
    if((status & KeyInterrupt) && !write_reg(TCA8418_REG_INT_STAT, KeyInterrupt)) goto fault;
    adv_key_repeat(&keys, now, emit, ctx);
    return true;

fault:
    adv_key_cancel(&keys, emit, ctx);
    return false;
}
