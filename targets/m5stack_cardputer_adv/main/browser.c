// Keep one page of filenames in RAM. No guessing at file types, execution,
// creation or filesystem repair. Bytes outside printable ASCII render as dots.
#include "storage.h"
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static void list(AdvBrowser* b) {
    b->preview = b->more = b->error = false;
    b->cursor = b->count = 0;
    DIR* dir = opendir(b->path);
    if(!dir) {
        b->error = true;
        return;
    }
    unsigned skip = b->first;
    for(;;) {
        errno = 0;
        struct dirent* ent = readdir(dir);
        if(!ent) {
            b->error = errno != 0;
            break;
        }
        const char* name = ent->d_name;
        if(!strcmp(name, ".") || !strcmp(name, "..") || strchr(name, '/')) continue;
        if(skip) {
            --skip;
            continue;
        }
        if(b->count == ADV_ROWS) {
            b->more = true;
            break;
        }
        size_t len = strlen(name);
        if(len >= sizeof(b->name[0])) {
            b->error = true;
            break;
        }
        memcpy(b->name[b->count], name, len + 1);
        b->dir[b->count++] = ent->d_type == DT_DIR;
    }
    closedir(dir);
}

void adv_browser_open(AdvBrowser* b, const char* root) {
    *b = (AdvBrowser){0};
    if(strlen(root) >= sizeof(b->path)) {
        b->error = true;
        return;
    }
    strcpy(b->path, root);
    list(b);
}

static void preview(AdvBrowser* b) {
    enum { PageSize = ADV_ROWS * ADV_COLS };
    b->preview = true;
    b->error = true;
    memset(b->lines, 0, sizeof(b->lines));
    FILE* fp = fopen(b->path, "rb");
    if(!fp) return;
    if(b->page <= INT32_MAX / PageSize && fseek(fp, (long)b->page * PageSize, SEEK_SET) == 0) {
        uint8_t bytes[PageSize + 1];
        size_t n = fread(bytes, 1, sizeof(bytes), fp);
        b->more = n > PageSize;
        b->error = ferror(fp) != 0;
        for(size_t i = 0; i < n && i < PageSize; i++) {
            uint8_t ch = bytes[i];
            if(ch == '\n' || ch == '\r' || ch == '\t') ch = ' ';
            b->lines[i / ADV_COLS][i % ADV_COLS] = (ch >= 32 && ch <= 126) ? (char)ch : '.';
        }
        if(!n) strcpy(b->lines[0], "(kosong)");
    }
    fclose(fp);
}

void adv_browser_step(AdvBrowser* b, int step) {
    if(b->error || (step != 1 && step != -1)) return;
    if(b->preview) {
        if((step > 0 && b->more) || (step < 0 && b->page)) {
            b->page += step;
            preview(b);
        }
    } else if(b->cursor + step >= 0 && b->cursor + step < b->count) {
        b->cursor += step;
    } else if(step > 0 && b->more) {
        b->first += ADV_ROWS;
        list(b);
    } else if(step < 0 && b->first) {
        b->first -= ADV_ROWS;
        list(b);
        if(b->count) b->cursor = b->count - 1;
    }
}

void adv_browser_select(AdvBrowser* b) {
    if(b->preview || b->error || !b->count) return;
    const char* name = b->name[b->cursor];
    size_t base = strlen(b->path);
    if(base + 2 + strlen(name) > sizeof(b->path)) {
        b->error = true;
        return;
    }
    b->path[base] = '/';
    strcpy(b->path + base + 1, name);
    struct stat info;
    if(stat(b->path, &info) != 0) {
        b->path[base] = 0;
        b->error = true;
    } else if(S_ISDIR(info.st_mode)) {
        b->first = 0;
        list(b);
    } else if(S_ISREG(info.st_mode)) {
        b->page = 0;
        preview(b);
    } else {
        b->path[base] = 0;
        b->error = true;
    }
}

bool adv_browser_back(AdvBrowser* b, const char* root) {
    char* slash = strrchr(b->path, '/');
    if(!slash || (size_t)(slash - b->path) < strlen(root)) return false;
    *slash = 0;
    int cursor = b->cursor;
    bool file = b->preview;
    if(!file) b->first = 0;
    list(b);
    if(file && cursor < b->count) b->cursor = cursor;
    return true;
}
