#pragma once

#include <stdbool.h>
#include <input.h>

// TCA8418: 7 electrical rows x 8 columns are folded into 4 x 14 keycaps.
typedef struct {
    uint8_t id;
    bool repeating;
    uint32_t since;
    uint32_t sequence;
} AdvHeld;

typedef struct {
    uint64_t down;
    uint32_t counter;
    AdvHeld held[InputKeyMAX];
} AdvKeys;

typedef void (*AdvEmit)(InputEvent event, void* context);

void adv_key_feed(AdvKeys* keys, uint8_t raw, bool typing, uint32_t now, AdvEmit emit, void* ctx);
void adv_key_repeat(AdvKeys* keys, uint32_t now, AdvEmit emit, void* ctx);
void adv_key_cancel(AdvKeys* keys, AdvEmit emit, void* ctx);
