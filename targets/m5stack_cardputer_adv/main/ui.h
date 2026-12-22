#pragma once

#include "keys.h"
#include "storage.h"
#include <modules/submenu.h>

typedef enum {
    AdvHome,
    AdvMenu,
    AdvFiles,
    AdvNote,
    AdvStopwatch,
    AdvDisplay,
    AdvAbout,
} AdvScreen;

typedef struct {
    Canvas* canvas;
    Submenu* menu;
    AdvScreen screen;
    bool dirty;
    bool keyboard_ok;
    bool mounted;
    AdvBrowser browser;
    char note[ADV_COLS * ADV_ROWS + 1];
    unsigned used;
    unsigned brightness;
    uint64_t now;
    uint64_t elapsed;
    uint64_t started;
    bool running;
    uint32_t heap_kb;
} AdvUi;

void adv_ui_init(AdvUi* ui);
bool adv_ui_typing(void* context);
void adv_ui_input(InputEvent event, void* context);
void adv_ui_render(AdvUi* ui);
