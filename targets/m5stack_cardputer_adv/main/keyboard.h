#pragma once

#include "keys.h"

bool adv_keyboard_start(void);
bool adv_keyboard_poll(uint32_t now, bool (*typing)(void*), AdvEmit emit, void* ctx);
