#include "keys.h"
#include "storage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static InputEvent events[32];
static int count;
static AdvKeys keys;

static void receive(InputEvent e, void* ctx) {
    assert(!ctx);
    assert(count < 32 && e.sequence_source == INPUT_SEQUENCE_SOURCE_KEYBOARD);
    events[count++] = e;
}

static void feed(uint8_t raw, bool text, uint32_t at) {
    adv_key_feed(&keys, raw, text, at, receive, NULL);
}

static void test_keyboard(void) {
    unsigned valid = 0;
    for(int id = 0; id < 128; ++id) {
        count = 0;
        feed(id | 128, true, 0);
        if(keys.down) ++valid;
        if(!id || id > 68 || ((id - 1) % 10 >= 8)) assert(!keys.down && !count);
        feed(id, true, 1);
        assert(!keys.down);
    }
    assert(valid == 56);
    const uint8_t nav[] = {57, 58, 64, 54, 67, 1, 65};
    for(int i = 0; i < 7; ++i) {
        count = 0;
        feed(nav[i] | 128, false, 3);
        feed(nav[i] | 128, false, 4);
        feed(nav[i], true, 5);
        feed(nav[i], true, 6);
        assert(count == 3 && events[0].key == (i == 6 ? InputKeyBack : (InputKey)i));
        assert(events[0].type == InputTypePress && events[1].type == InputTypeShort);
        assert(events[2].type == InputTypeRelease && events[0].sequence == events[2].sequence);
    }
    count = 0;
    const uint8_t text[] = {12, 13, 17, 23, 57, 54, 58, 64, 68, 65, 13, 13};
    for(unsigned i = 0; i < sizeof(text); ++i) {
        feed(text[i] | 128, true, 8);
        feed(text[i], true, 9);
        assert(events[i].type == InputTypeText && events[i].key == (InputKey)"wasd;,./ \baa"[i]);
    }
    feed(135, true, 10); feed(141, true, 11); feed(13, true, 12); feed(7, true, 13);
    assert(events[count-1].key == 'A');
    count = 0;
    feed(131, true, 1);
    feed(185, true, UINT32_MAX - 300);
    feed(3, true, 0);
    adv_key_repeat(&keys, 150, receive, NULL);
    adv_key_repeat(&keys, 151, receive, NULL);
    feed(57, true, 153);
    assert(count == 3 && events[0].key == InputKeyUp && events[1].type == InputTypeRepeat);
    assert(events[2].type == InputTypeRelease);
    count = 0;
    feed(135, true, 0); feed(195, false, 1);
    adv_key_cancel(&keys, receive, NULL);
    feed(67, false, 3);
    assert(count == 2 && events[1].type == InputTypeRelease && !keys.down);
}

static void test_browser(const char* root) {
    AdvBrowser b;
    adv_browser_open(&b, "/path/that/does/not/exist");
    assert(b.error);
    adv_browser_open(&b, root);
    assert(!b.error && b.count == 4 && b.more);
    for(int k = 0; k < 4; ++k) adv_browser_step(&b, 1);
    assert(b.first == 4 && b.count == 2 && !b.more);
    adv_browser_step(&b, -1);
    assert(b.cursor == 3 && !b.first);
    adv_browser_open(&b, root);
    for(int k = 0; k < 6 && !b.dir[b.cursor]; ++k) adv_browser_step(&b, 1);
    assert(b.dir[b.cursor]);
    adv_browser_select(&b);
    assert(!b.error && b.count == 1 && !b.preview);
    adv_browser_select(&b);
    assert(b.preview && !b.error && b.more && b.lines[0][0] == 'A');
    adv_browser_step(&b, 1);
    assert(!b.more && !strcmp(b.lines[0], "B. "));
    adv_browser_step(&b, -1);
    assert(!b.page && b.more);
    assert(adv_browser_back(&b, root) && !b.preview);
    assert(adv_browser_back(&b, root) && !strcmp(b.path, root));
    assert(!adv_browser_back(&b, root));
}

int main(int argc, char** argv) {
    assert(argc == 2);
    test_keyboard();
    test_browser(argv[1]);
    puts("Cardputer ADV keys and microSD browser: OK");
}
