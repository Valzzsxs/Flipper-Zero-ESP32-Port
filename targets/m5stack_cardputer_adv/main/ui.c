#include "ui.h"
#include <stdio.h>
#include <assets_icons.h>
#include <canvas_i.h>
#include <view_i.h>

static void open_app(void* context, uint32_t index) {
    AdvUi* ui = context;
    ui->screen = (AdvScreen)index;
    if(ui->screen == AdvFiles) {
        ui->mounted = adv_sd_mount();
        if(ui->mounted) adv_browser_open(&ui->browser, ADV_SD_ROOT);
    }
    ui->dirty = true;
}

void adv_ui_init(AdvUi* ui) {
    *ui = (AdvUi){.brightness = 100, .dirty = true};
    ui->canvas = canvas_init();
    canvas_frame_set(ui->canvas, 0, 0, 128, 64);
    ui->menu = submenu_alloc();
    submenu_set_header(ui->menu, "Cardputer ADV");
    submenu_add_item(ui->menu, "Berkas microSD", AdvFiles, open_app, ui);
    submenu_add_item(ui->menu, "Catatan RAM", AdvNote, open_app, ui);
    submenu_add_item(ui->menu, "Stopwatch", AdvStopwatch, open_app, ui);
    submenu_add_item(ui->menu, "Kecerahan", AdvDisplay, open_app, ui);
    submenu_add_item(ui->menu, "Info perangkat", AdvAbout, open_app, ui);
}

bool adv_ui_typing(void* context) {
    return ((AdvUi*)context)->screen == AdvNote;
}

static uint64_t elapsed(const AdvUi* ui) {
    return ui->elapsed + (ui->running ? ui->now - ui->started : 0);
}

static void back(AdvUi* ui) {
    if(ui->screen == AdvFiles && ui->mounted) {
        if(adv_browser_back(&ui->browser, ADV_SD_ROOT)) return;
        adv_sd_unmount();
        ui->mounted = false;
    }
    ui->screen = (ui->screen == AdvMenu || ui->screen == AdvHome) ? AdvHome : AdvMenu;
}

void adv_ui_input(InputEvent e, void* context) {
    AdvUi* ui = context;
    if(e.type == InputTypeText) {
        if(ui->screen != AdvNote) return;
        if(e.key == '\b' && ui->used) ui->note[--ui->used] = 0;
        if(e.key >= 32 && e.key <= 126 && ui->used < sizeof(ui->note) - 1)
            ui->note[ui->used++] = (char)e.key;
        ui->dirty = true;
        return;
    }
    if(e.type != InputTypeShort && e.type != InputTypeRepeat) return;
    ui->dirty = true;
    if(e.key == InputKeyBack) {
        back(ui);
        return;
    }
    bool ok = e.key == InputKeyOk;
    bool plus = e.key == InputKeyRight || e.key == InputKeyUp;
    int step = (e.key == InputKeyRight || e.key == InputKeyDown) ? 1 : -1;
    switch(ui->screen) {
    case AdvHome:
        if(ok) ui->screen = AdvMenu;
        else if(e.key == InputKeyDown) open_app(ui, AdvFiles);
        else if(e.key == InputKeyRight) open_app(ui, AdvNote);
        break;
    case AdvMenu:
        if(e.key == InputKeyLeft) e.key = InputKeyUp;
        if(e.key == InputKeyRight) e.key = InputKeyDown;
        view_input(submenu_get_view(ui->menu), &e);
        break;
    case AdvFiles:
        if(ok && (!ui->mounted || ui->browser.error)) {
            if(ui->mounted) adv_sd_unmount();
            open_app(ui, AdvFiles);
        } else if(ui->mounted) {
            if(ok) adv_browser_select(&ui->browser);
            else adv_browser_step(&ui->browser, step);
        }
        break;
    case AdvNote:
        if(ok) back(ui);
        break;
    case AdvStopwatch:
        if(ok) {
            ui->elapsed = elapsed(ui);
            ui->started = ui->now;
            ui->running = !ui->running;
        } else if(!ui->running && e.key == InputKeyLeft) {
            ui->elapsed = 0;
        }
        break;
    case AdvDisplay:
        if(ok) back(ui);
        else if(plus && ui->brightness < 100) ui->brightness += 10;
        else if(!plus && ui->brightness > 10) ui->brightness -= 10;
        break;
    case AdvAbout:
        if(ok) back(ui);
        break;
    }
}

static void heading(Canvas* c, const char* title) {
    canvas_set_font(c, FontPrimary);
    canvas_draw_str(c, 2, 10, title);
    canvas_draw_line(c, 0, 13, 127, 13);
    canvas_set_font(c, FontSecondary);
}

static void draw_files(AdvUi* ui) {
    Canvas* c = ui->canvas;
    AdvBrowser* b = &ui->browser;
    if(!ui->mounted || b->error) {
        heading(c, "microSD");
        canvas_draw_str(c, 2, 29, ui->mounted ? "Gagal membaca" : "Kartu tidak terbaca");
        canvas_draw_str(c, 2, 43, "Gunakan FAT32");
        canvas_draw_str(c, 2, 59, "Enter  Coba lagi");
        return;
    }

    char text[32];
    const char* path = strrchr(b->path, '/') + 1;
    if(b->preview)
        snprintf(text, sizeof(text), "%.10s  #%u", path, b->page + 1);
    else
        snprintf(text, sizeof(text), "/%.12s  %u", path, b->count ? b->first + b->cursor + 1 : 0);
    heading(c, text);
    canvas_set_font(c, FontKeyboard);
    if(!b->count) canvas_draw_str(c, 2, 29, "(kosong)");
    for(int i = 0; i < ADV_ROWS; ++i) {
        int y = 24 + i * 12;
        if(b->preview) {
            canvas_draw_str(c, 3, y, b->lines[i]);
        } else if(i < b->count) {
            if(i == b->cursor) {
                canvas_draw_rbox(c, 0, y - 9, 128, 12, 2);
                canvas_set_color(c, ColorWhite);
            }
            snprintf(text, sizeof(text), "%c%.19s", b->dir[i] ? '/' : ' ', b->name[i]);
            canvas_draw_str(c, 2, y, text);
            canvas_set_color(c, ColorBlack);
        }
    }
}

void adv_ui_render(AdvUi* ui) {
    Canvas* c = ui->canvas;
    char text[48];
    canvas_reset(c);
    if(!ui->keyboard_ok) {
        heading(c, "Keyboard TCA8418");
        canvas_draw_str(c, 2, 31, "I2C belum siap");
        canvas_draw_str(c, 2, 47, "Mencoba lagi...");
    } else switch(ui->screen) {
    case AdvHome:
        heading(c, "Flipper");
        canvas_draw_str_aligned(c, 126, 10, AlignRight, AlignBottom, "Cardputer ADV");
        canvas_draw_icon(c, 3, 15, &I_passport_happy1_46x49);
        canvas_set_font(c, FontPrimary);
        canvas_draw_str(c, 57, 28, "Enter");
        canvas_set_font(c, FontSecondary);
        canvas_draw_str(c, 57, 39, "Buka menu");
        canvas_draw_line(c, 57, 44, 123, 44);
        canvas_draw_str(c, 57, 57, "Esc   Kembali");
        break;
    case AdvMenu:
        view_draw(submenu_get_view(ui->menu), c);
        break;
    case AdvFiles:
        draw_files(ui);
        break;
    case AdvNote:
        snprintf(text, sizeof(text), "Catatan RAM   %u/80", ui->used);
        heading(c, text);
        canvas_set_font(c, FontKeyboard);
        for(unsigned i = 0; i < ADV_ROWS; ++i) {
            snprintf(text, sizeof(text), "%.20s", ui->note + i * ADV_COLS);
            canvas_draw_str(c, 3, 24 + 12 * i, text);
        }
        if(ui->used < 80) canvas_draw_box(c, 3 + (ui->used % 20) * 6, 26 + (ui->used / 20) * 12, 5, 1);
        break;
    case AdvStopwatch: {
        heading(c, "Stopwatch");
        uint64_t t = elapsed(ui) / 100;
        snprintf(text, sizeof(text), "%02u:%02u.%u", (unsigned)(t / 600 % 10000),
                 (unsigned)(t / 10 % 60), (unsigned)(t % 10));
        canvas_set_font(c, FontBigNumbers);
        canvas_draw_str_aligned(c, 64, 38, AlignCenter, AlignBottom, text);
        canvas_set_font(c, FontSecondary);
        canvas_draw_str(c, 3, 56, ui->running ? "Enter  Jeda" : "Enter  Mulai     Kiri  Reset");
        break;
    }
    case AdvDisplay:
        heading(c, "Kecerahan");
        snprintf(text, sizeof(text), "%u%%", ui->brightness);
        canvas_draw_str_aligned(c, 64, 26, AlignCenter, AlignBottom, text);
        canvas_draw_frame(c, 11, 31, 106, 11);
        canvas_draw_box(c, 14, 34, ui->brightness, 5);
        canvas_draw_str(c, 10, 57, "Kiri -    Kanan +    Enter");
        break;
    case AdvAbout:
        heading(c, "Info perangkat");
        canvas_draw_str(c, 3, 25, "ESP32-S3  /  8 MB flash");
        canvas_draw_str(c, 3, 37, "ST7789V2  /  240 x 135");
        snprintf(text, sizeof(text), "Heap bebas   %lu KiB", (unsigned long)ui->heap_kb);
        canvas_draw_str(c, 3, 49, text);
        snprintf(text, sizeof(text), "Aktif   %lu detik", (unsigned long)(ui->now / 1000));
        canvas_draw_str(c, 3, 61, text);
        break;
    }
    canvas_commit(c);
    ui->dirty = false;
}
