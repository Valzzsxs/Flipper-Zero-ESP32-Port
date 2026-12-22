#include "keys.h"
#include <boards/board.h>
#include <string.h>

static const char plain[4][15] = {
    "\x60" "1234567890-=\b",
    "\tqwertyuiop[]\\",
    "\0\0asdfghjkl;'\n",
    "\0\0\0zxcvbnm,./ ",
};

static const char shifted[4][15] = {
    "~!@#$%^&*()_+\b",
    "\tQWERTYUIOP{}|",
    "\0\0ASDFGHJKL:\"\n",
    "\0\0\0ZXCVBNM<>? ",
};

enum { KeyEsc = 1, KeyFn = 3, KeyShift = 7 };
enum { HoldMs = 450, RepeatMs = 130 };

static uint64_t key_bit(uint8_t id) {
    unsigned n = id - 1;
    if(!id || n / 10 >= 7 || n % 10 >= 8) return 0;
    return UINT64_C(1) << (8 * (n / 10) + n % 10);
}

static InputKey navigation(uint8_t id, bool typing, bool fn, bool shift) {
    if(id == KB_ADV_KEY_OK) return InputKeyOk;
    if(id == KeyEsc && (!typing || (!shift && !fn))) return InputKeyBack;
    if(id == KB_ADV_KEY_BACK && !typing) return InputKeyBack;
    if(typing && !fn) return InputKeyMAX;
    switch(id) {
    case KB_ADV_KEY_LEFT: return InputKeyLeft;
    case KB_ADV_KEY_RIGHT: return InputKeyRight;
    case KB_ADV_KEY_UP: return InputKeyUp;
    case KB_ADV_KEY_DOWN: return InputKeyDown;
    default: return InputKeyMAX;
    }
}

static InputEvent event(InputKey key, InputType type, uint32_t sequence) {
    return (InputEvent){
        .key = key,
        .type = type,
        .sequence_source = INPUT_SEQUENCE_SOURCE_KEYBOARD,
        .sequence_counter = sequence,
    };
}

void adv_key_feed(AdvKeys* keys, uint8_t raw, bool typing, uint32_t now, AdvEmit emit, void* ctx) {
    uint8_t id = raw & TCA8418_KEY_ID_MASK;
    uint64_t bit = key_bit(id);
    if(!bit) return;
    if(!(raw & TCA8418_KEY_PRESS_MASK)) {
        keys->down &= ~bit;
        // Release the action that was pressed, even if Fn or the view changed.
        for(InputKey key = InputKeyUp; key < InputKeyMAX; ++key) {
            AdvHeld* h = &keys->held[key];
            if(h->id != id) continue;
            if(!h->repeating) emit(event(key, InputTypeShort, h->sequence), ctx);
            emit(event(key, InputTypeRelease, h->sequence), ctx);
            h->id = 0;
            break;
        }
        return;
    }
    if(keys->down & bit) return;
    keys->down |= bit;
    bool fn = (keys->down & key_bit(KeyFn)) != 0;
    bool shift = (keys->down & key_bit(KeyShift)) != 0;
    InputKey key = navigation(id, typing, fn, shift);
    if(key != InputKeyMAX) {
        AdvHeld* h = &keys->held[key];
        if(h->id) return;
        *h = (AdvHeld){.id = id, .since = now, .sequence = ++keys->counter};
        emit(event(key, InputTypePress, h->sequence), ctx);
    } else if(typing) {
        unsigned n = id - 1;
        unsigned row = n % 10 % 4;
        unsigned col = 2 * (n / 10) + (n % 10) / 4;
        char ch = shift ? shifted[row][col] : plain[row][col];
        if(ch) emit(event((InputKey)ch, InputTypeText, ++keys->counter), ctx);
    }
}

void adv_key_repeat(AdvKeys* keys, uint32_t now, AdvEmit emit, void* ctx) {
    for(InputKey key = InputKeyUp; key < InputKeyMAX; ++key) {
        AdvHeld* h = &keys->held[key];
        if(!h->id || key == InputKeyBack || key == InputKeyOk) continue;
        if(now - h->since < (h->repeating ? RepeatMs : HoldMs)) continue;
        h->repeating = true;
        h->since = now;
        emit(event(key, InputTypeRepeat, h->sequence), ctx);
    }
}

void adv_key_cancel(AdvKeys* keys, AdvEmit emit, void* ctx) {
    // A missing release after an I2C fault must never turn into a click.
    for(InputKey key = InputKeyUp; key < InputKeyMAX; ++key) {
        AdvHeld* h = &keys->held[key];
        if(h->id) emit(event(key, InputTypeRelease, h->sequence), ctx);
    }
    memset(keys->held, 0, sizeof(keys->held));
    keys->down = 0;
}
