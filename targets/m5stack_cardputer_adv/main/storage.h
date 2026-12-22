#pragma once

#include <stdbool.h>
#include <stdint.h>

#define ADV_SD_ROOT "/sdcard"
#define ADV_ROWS 4
#define ADV_COLS 20

typedef struct {
    char path[384];
    char name[ADV_ROWS][256];
    bool dir[ADV_ROWS];
    int count;
    int cursor;
    unsigned first;
    bool more;
    bool preview;
    bool error;
    unsigned page;
    char lines[ADV_ROWS][ADV_COLS + 1];
} AdvBrowser;

bool adv_sd_mount(void);
void adv_sd_unmount(void);
void adv_browser_open(AdvBrowser* b, const char* root);
void adv_browser_step(AdvBrowser* b, int step);
void adv_browser_select(AdvBrowser* b);
bool adv_browser_back(AdvBrowser* b, const char* root);
