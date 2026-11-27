#include "platform/terminal_input.h"
#include "platform/terminal_keymap.h"

#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
using namespace terminal;
using Kind = TerminalInputEvent::Kind;

void check(bool condition, const char* expression, int line) {
    if (!condition)
        throw std::runtime_error("line " + std::to_string(line) + ": " + expression);
}
#define CHECK(expr) check(static_cast<bool>(expr), #expr, __LINE__)

struct Harness {
    std::vector<TerminalInputEvent> events;
    TerminalKeymap map;
    explicit Harness(bool cardputer = true)
        : map([this](const TerminalInputEvent& event) { events.push_back(event); }, cardputer) {}

    void raw(unsigned short type, unsigned short code, int value, std::uint64_t time) {
        input_event event{};
        event.type = type;
        event.code = code;
        event.value = value;
        map.process(event, time);
    }
    void key(unsigned short code, int value, std::uint64_t time = 0, int scan = -1) {
        if (scan >= 0) raw(EV_MSC, MSC_SCAN, scan, time);
        raw(EV_KEY, code, value, time);
    }
    void tap(unsigned short code, std::uint64_t time = 0, int scan = -1) {
        key(code, 1, time, scan);
        key(code, 0, time + 1, scan);
    }
    void local(std::size_t index, LocalAction action) const {
        CHECK(index < events.size());
        CHECK(events[index].kind == Kind::Local);
        CHECK(events[index].action == action);
        CHECK(events[index].text.empty());
        CHECK(events[index].key == VTERM_KEY_NONE);
        CHECK(events[index].modifiers == VTERM_MOD_NONE);
    }
    void text(std::size_t index, const std::string& value,
              VTermModifier modifiers = VTERM_MOD_NONE) const {
        CHECK(index < events.size());
        CHECK(events[index].kind == Kind::Text);
        CHECK(events[index].text == value);
        CHECK(events[index].modifiers == modifiers);
    }
    void special(std::size_t index, VTermKey key,
                 VTermModifier modifiers = VTERM_MOD_NONE) const {
        CHECK(index < events.size());
        CHECK(events[index].kind == Kind::Key);
        CHECK(events[index].key == key);
        CHECK(events[index].text.empty());
        CHECK(events[index].modifiers == modifiers);
    }
};

void defaults() {
    TerminalInputEvent event;
    CHECK(event.kind == Kind::Key);
    CHECK(event.key == VTERM_KEY_NONE);
    CHECK(event.modifiers == VTERM_MOD_NONE);
    CHECK(event.text.empty());
    Harness h;
    CHECK(!h.map.fn_active());
    CHECK(!h.map.sym_active());
    CHECK(!h.map.caps_lock());
    CHECK(!h.map.needs_resync());
    CHECK(h.map.modifiers() == VTERM_MOD_NONE);
}

void all_fn_actions() {
    struct Case { unsigned short raw, transformed; int scan; LocalAction action; };
    const Case cases[] = {
        {KEY_Q, KEY_PLAYPAUSE, 0x10, LocalAction::ToggleFollow},
        {KEY_W, KEY_PREVIOUSSONG, 0x11, LocalAction::PanUp},
        {KEY_A, KEY_MUTE, 0x20, LocalAction::PanLeft},
        {KEY_S, KEY_VOLUMEDOWN, 0x21, LocalAction::PanDown},
        {KEY_D, KEY_VOLUMEUP, 0x22, LocalAction::PanRight},
        {KEY_I, KEY_BRIGHTNESSUP, 0x17, LocalAction::ZoomIn},
        {KEY_U, KEY_BRIGHTNESSDOWN, 0x16, LocalAction::ZoomOut},
        {KEY_ESC, KEY_ESC, 0x40, LocalAction::Quit}
    };
    for (const auto& c : cases) {
        for (int mode = 0; mode < 3; ++mode) {
            Harness h;
            h.key(KEY_DVD, 1, 0, 0x42);
            CHECK(h.map.fn_active());
            if (mode == 0) h.tap(c.transformed, 10); // media only
            if (mode == 1) h.tap(c.raw, 10); // raw letter fallback
            if (mode == 2) h.tap(c.transformed, 10, c.scan); // public driver
            CHECK(h.events.size() == 1);
            h.local(0, c.action);
        }
    }
}

void q_zoom_quit_are_one_shot() {
    for (auto code : {KEY_PLAYPAUSE, KEY_BRIGHTNESSUP, KEY_BRIGHTNESSDOWN, KEY_ESC}) {
        Harness h;
        h.key(KEY_DVD, 1);
        h.key(code, 1, 10);
        h.key(code, 1, 20); // duplicate down
        h.key(code, 2, 500);
        h.key(code, 2, 560);
        h.map.advance(5000);
        CHECK(h.events.size() == 1);
        h.key(code, 0, 5001);
        h.key(code, 1, 5002);
        CHECK(h.events.size() == 2);
    }
}

void media_without_fn_and_usb_safety() {
    Harness h;
    for (auto code : {KEY_PLAYPAUSE, KEY_PREVIOUSSONG, KEY_MUTE, KEY_VOLUMEDOWN,
                      KEY_VOLUMEUP, KEY_BRIGHTNESSUP, KEY_BRIGHTNESSDOWN})
        h.tap(code);
    CHECK(h.events.empty());
    h.tap(KEY_Q, 20);
    h.text(0, "q");
    Harness usb(false);
    usb.key(KEY_DVD, 1, 0, 0x42);
    CHECK(!usb.map.fn_active());
    usb.tap(KEY_Q, 1, 0x10);
    usb.tap(KEY_W, 2, 0x11);
    usb.tap(KEY_PREVIOUSSONG, 3, 0x11);
    CHECK(usb.events.size() == 2);
    usb.text(0, "q");
    usb.text(1, "w");
}

void release_capture_no_leaks() {
    Harness h;
    h.key(KEY_DVD, 1);
    h.key(KEY_PLAYPAUSE, 1, 10, 0x10);
    h.key(KEY_DVD, 0, 20, 0x42);
    h.key(KEY_PLAYPAUSE, 2, 500, 0x10);
    h.key(KEY_PLAYPAUSE, 0, 501, 0x10);
    h.map.advance(2000);
    CHECK(h.events.size() == 1);
    h.local(0, LocalAction::ToggleFollow);
    h.tap(KEY_Q, 2001, 0x10);
    h.text(1, "q");

    Harness pan;
    pan.key(KEY_DVD, 1);
    pan.key(KEY_PREVIOUSSONG, 1, 10, 0x11);
    pan.key(KEY_DVD, 0, 20, 0x42);
    pan.map.advance(460);
    CHECK(pan.events.size() == 2);
    pan.local(1, LocalAction::PanUp);
    // Variant release code changes after Fn release: scan still identifies W.
    pan.key(KEY_W, 0, 461, 0x11);
    pan.map.advance(5000);
    CHECK(pan.events.size() == 2);
    pan.tap(KEY_W, 5001, 0x11);
    pan.text(2, "w");
}

void terminal_capture_if_fn_changes_mid_hold() {
    Harness h;
    h.key(KEY_C, 1, 0, 0x34);
    h.key(KEY_DVD, 1, 10, 0x42);
    h.key(KEY_C, 2, 500, 0x34);
    h.key(KEY_C, 0, 501, 0x34);
    CHECK(h.events.size() == 2);
    h.text(0, "c");
    h.text(1, "c");
    h.key(KEY_ESC, 1, 502, 0x40);
    h.local(2, LocalAction::Quit);

    Harness escape;
    escape.key(KEY_ESC, 1);
    escape.key(KEY_DVD, 1, 10);
    escape.key(KEY_ESC, 2, 500);
    escape.special(0, VTERM_KEY_ESCAPE);
    escape.special(1, VTERM_KEY_ESCAPE);
}

void kernel_repeat_never_runs_timer() {
    Harness h;
    h.key(KEY_DVD, 1);
    h.key(KEY_MUTE, 1, 10);
    h.key(KEY_MUTE, 2, 300);
    h.map.advance(460);
    h.map.advance(1000);
    CHECK(h.events.size() == 2);
    h.key(KEY_MUTE, 2, 1060);
    CHECK(h.events.size() == 3);
    for (std::size_t i = 0; i < h.events.size(); ++i) h.local(i, LocalAction::PanLeft);
    h.key(KEY_MUTE, 0, 1061);
    h.map.advance(5000);
    CHECK(h.events.size() == 3);
}

void timer_repeat_never_doubles_late_kernel() {
    Harness h;
    h.key(KEY_DVD, 1);
    h.key(KEY_VOLUMEUP, 1, 10);
    h.map.advance(459);
    CHECK(h.events.size() == 1);
    h.map.advance(460);
    CHECK(h.events.size() == 2);
    h.key(KEY_VOLUMEUP, 2, 461); // late kernel loses repeat ownership
    h.map.advance(519);
    CHECK(h.events.size() == 2);
    h.key(KEY_VOLUMEUP, 2, 520);
    h.map.advance(520);
    CHECK(h.events.size() == 3);
    h.map.advance(5000); // no catch-up burst
    CHECK(h.events.size() == 4);
    h.key(KEY_VOLUMEUP, 0, 5001);
    h.map.advance(6000);
    CHECK(h.events.size() == 4);
    for (std::size_t i = 0; i < h.events.size(); ++i) h.local(i, LocalAction::PanRight);
}

void repeat_timing_and_multikey() {
    Harness h;
    h.map.set_repeat_timing(100, 20);
    h.key(KEY_DVD, 1);
    h.key(KEY_PREVIOUSSONG, 1, 10);
    h.key(KEY_VOLUMEDOWN, 1, 11);
    h.map.advance(110);
    CHECK(h.events.size() == 3);
    h.local(2, LocalAction::PanUp);
    h.map.advance(111);
    CHECK(h.events.size() == 4);
    h.local(3, LocalAction::PanDown);
    h.key(KEY_PREVIOUSSONG, 0, 112);
    h.map.advance(131);
    CHECK(h.events.size() == 5);
    h.local(4, LocalAction::PanDown);
    h.map.advance(1); // time never rewinds
    CHECK(h.events.size() == 5);
}

void terminal_repeat_and_orphans() {
    Harness h;
    h.key(KEY_Q, 2);
    h.key(KEY_PLAYPAUSE, 2);
    CHECK(h.events.empty());
    h.key(KEY_C, 1, 10);
    h.key(KEY_C, 1, 11);
    h.key(KEY_C, 2, 500);
    h.key(KEY_C, 0, 501);
    h.key(KEY_C, 2, 502);
    h.map.advance(2000);
    CHECK(h.events.size() == 2);
    h.text(0, "c");
    h.text(1, "c");
}

void fn_terminal_arrows_ctrl_c() {
    Harness h;
    h.key(KEY_LEFTCTRL, 1);
    h.tap(KEY_C, 10, 0x34);
    h.text(0, "c", VTERM_MOD_CTRL);
    h.key(KEY_DVD, 1, 20, 0x42);
    const unsigned short physical[] = {KEY_F, KEY_Z, KEY_X, KEY_C};
    const unsigned short translated[] = {KEY_UP, KEY_LEFT, KEY_DOWN, KEY_RIGHT};
    const int scans[] = {0x23, 0x32, 0x33, 0x34};
    const VTermKey expected[] = {VTERM_KEY_UP, VTERM_KEY_LEFT, VTERM_KEY_DOWN, VTERM_KEY_RIGHT};
    for (int i = 0; i < 4; ++i) h.tap(translated[i], 30 + i * 2, scans[i]);
    for (int i = 0; i < 4; ++i) h.tap(physical[i], 50 + i * 2, scans[i]);
    CHECK(h.events.size() == 9);
    for (int i = 0; i < 8; ++i) h.special(1 + i, expected[i % 4], VTERM_MOD_CTRL);
}

void modifiers_caps_and_ctrl_case() {
    Harness h(false);
    h.tap(KEY_A);
    h.key(KEY_LEFTSHIFT, 1, 10);
    h.tap(KEY_A, 20);
    h.tap(KEY_1, 30);
    h.tap(KEY_LEFTBRACE, 40);
    h.tap(KEY_CAPSLOCK, 50);
    CHECK(h.map.caps_lock());
    h.tap(KEY_A, 60);
    h.key(KEY_LEFTSHIFT, 0, 70);
    h.tap(KEY_A, 80);
    h.key(KEY_LEFTCTRL, 1, 90);
    h.tap(KEY_C, 100);
    h.key(KEY_RIGHTCTRL, 1, 110);
    h.key(KEY_LEFTCTRL, 0, 120);
    h.key(KEY_RIGHTALT, 1, 130);
    h.tap(KEY_C, 140);
    h.key(KEY_RIGHTCTRL, 0, 150);
    h.tap(KEY_C, 160);
    CHECK(h.events.size() == 9);
    h.text(0, "a");
    h.text(1, "A", VTERM_MOD_SHIFT);
    h.text(2, "!", VTERM_MOD_SHIFT);
    h.text(3, "{", VTERM_MOD_SHIFT);
    h.text(4, "a", VTERM_MOD_SHIFT);
    h.text(5, "A");
    h.text(6, "c", VTERM_MOD_CTRL);
    h.text(7, "c", static_cast<VTermModifier>(VTERM_MOD_CTRL | VTERM_MOD_ALT));
    h.text(8, "C", VTERM_MOD_ALT);
}

void caps_repeat_and_led() {
    Harness h(false);
    h.key(KEY_CAPSLOCK, 1);
    h.key(KEY_CAPSLOCK, 2, 500);
    h.key(KEY_CAPSLOCK, 1, 501);
    CHECK(h.map.caps_lock());
    h.tap(KEY_A, 510);
    h.text(0, "A");
    h.raw(EV_LED, LED_CAPSL, 0, 520);
    h.tap(KEY_A, 530);
    h.text(1, "a");
    h.key(KEY_CAPSLOCK, 0, 540);
    h.tap(KEY_CAPSLOCK, 550);
    CHECK(h.map.caps_lock());
}

void sym_transformed_punctuation_and_locked_shift() {
    Harness h;
    h.key(KEY_CD, 1, 0, 0x43);
    CHECK(h.map.sym_active());
    const unsigned short punctuation[] = {
        KEY_LEFTBRACE, KEY_RIGHTBRACE, KEY_SEMICOLON, KEY_APOSTROPHE,
        KEY_GRAVE, KEY_BACKSLASH, KEY_COMMA, KEY_DOT, KEY_SLASH,
        KEY_KPASTERISK, KEY_KPMINUS, KEY_KPPLUS, KEY_KP1, KEY_KP9
    };
    const std::string expected = "[];'`\\,./*-+19";
    for (std::size_t i = 0; i < sizeof(punctuation) / sizeof(punctuation[0]); ++i)
        h.tap(punctuation[i], 10 + i * 2);
    CHECK(h.events.size() == expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) h.text(i, expected.substr(i, 1));
    for (auto unknown : {KEY_NUMLOCK, KEY_SCROLLLOCK, KEY_MUHENKAN, KEY_ZENKAKUHANKAKU,
                         KEY_RO, KEY_KATAKANA, KEY_HIRAGANA, KEY_HENKAN,
                         KEY_KATAKANAHIRAGANA, KEY_RESERVED})
        h.tap(unknown, 100);
    CHECK(h.events.size() == expected.size());
    h.key(KEY_CD, 0, 200, 0x43);
    CHECK(!h.map.sym_active());
    // Public driver's shift lock is a persistent logical Shift press.
    h.key(KEY_LEFTSHIFT, 1, 210, 0x41);
    h.tap(KEY_A, 220);
    h.tap(KEY_B, 230);
    h.text(expected.size(), "A", VTERM_MOD_SHIFT);
    h.text(expected.size() + 1, "B", VTERM_MOD_SHIFT);
    h.key(KEY_LEFTSHIFT, 0, 240, 0x41);
}

void all_standard_keys() {
    Harness h(false);
    const std::pair<unsigned short, VTermKey> cases[] = {
        {KEY_ENTER, VTERM_KEY_ENTER}, {KEY_TAB, VTERM_KEY_TAB},
        {KEY_BACKSPACE, VTERM_KEY_BACKSPACE}, {KEY_ESC, VTERM_KEY_ESCAPE},
        {KEY_UP, VTERM_KEY_UP}, {KEY_DOWN, VTERM_KEY_DOWN},
        {KEY_LEFT, VTERM_KEY_LEFT}, {KEY_RIGHT, VTERM_KEY_RIGHT},
        {KEY_HOME, VTERM_KEY_HOME}, {KEY_END, VTERM_KEY_END},
        {KEY_PAGEUP, VTERM_KEY_PAGEUP}, {KEY_PAGEDOWN, VTERM_KEY_PAGEDOWN},
        {KEY_DELETE, VTERM_KEY_DEL}, {KEY_INSERT, VTERM_KEY_INS}
    };
    h.key(KEY_RIGHTSHIFT, 1);
    std::size_t index = 0;
    for (const auto& c : cases) {
        h.tap(c.first, 10);
        h.special(index++, c.second, VTERM_MOD_SHIFT);
    }
    const unsigned short fkeys[] = {KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6,
                                    KEY_F7, KEY_F8, KEY_F9, KEY_F10, KEY_F11, KEY_F12};
    for (int i = 0; i < 12; ++i) {
        h.tap(fkeys[i], 20);
        h.special(index++, static_cast<VTermKey>(VTERM_KEY_FUNCTION(i + 1)), VTERM_MOD_SHIFT);
    }
    h.tap(KEY_KP7, 30);
    h.special(index++, VTERM_KEY_KP_7, VTERM_MOD_SHIFT);
    h.tap(KEY_KPENTER, 40);
    h.special(index++, VTERM_KEY_KP_ENTER, VTERM_MOD_SHIFT);
    CHECK(h.events.size() == index);
}

void snapshots_quarantine_and_modifiers() {
    Harness h;
    h.map.synchronize({KEY_DVD, KEY_CD, KEY_LEFTSHIFT, KEY_RIGHTCTRL, KEY_LEFTALT,
                       KEY_PLAYPAUSE, KEY_PREVIOUSSONG}, true);
    CHECK(h.map.fn_active());
    CHECK(h.map.sym_active());
    CHECK(h.map.caps_lock());
    CHECK(h.map.modifiers() == (VTERM_MOD_SHIFT | VTERM_MOD_CTRL | VTERM_MOD_ALT));
    h.key(KEY_PLAYPAUSE, 1);
    h.key(KEY_PLAYPAUSE, 2, 500);
    h.key(KEY_PREVIOUSSONG, 2, 501);
    h.map.advance(10000);
    CHECK(h.events.empty());
    h.key(KEY_PLAYPAUSE, 0, 10001);
    h.key(KEY_CD, 0, 10002);
    h.tap(KEY_PLAYPAUSE, 10003);
    h.local(0, LocalAction::ToggleFollow);
    h.key(KEY_DVD, 0, 10005);
    h.key(KEY_LEFTSHIFT, 0, 10006);
    h.key(KEY_RIGHTCTRL, 0, 10007);
    h.key(KEY_LEFTALT, 0, 10008);
    h.tap(KEY_C, 10009);
    h.text(1, "C");
}

void syn_dropped_resync_no_ghosts() {
    Harness h;
    h.key(KEY_DVD, 1);
    h.key(KEY_VOLUMEDOWN, 1, 10, 0x21);
    h.raw(EV_SYN, SYN_DROPPED, 0, 20);
    CHECK(!h.map.fn_active());
    h.key(KEY_PLAYPAUSE, 1, 30, 0x10);
    h.raw(EV_LED, LED_CAPSL, 1, 40);
    h.map.advance(1000);
    CHECK(h.events.size() == 1);
    CHECK(!h.map.needs_resync());
    h.raw(EV_SYN, SYN_REPORT, 0, 1001);
    CHECK(h.map.needs_resync());
    h.key(KEY_Q, 1, 1002);
    h.map.advance(2000);
    CHECK(h.events.size() == 1);
    h.map.synchronize({KEY_DVD, KEY_VOLUMEDOWN, KEY_LEFTCTRL}, false);
    CHECK(!h.map.needs_resync());
    CHECK(h.map.fn_active());
    CHECK(!h.map.caps_lock());
    h.key(KEY_VOLUMEDOWN, 2, 2001);
    h.map.advance(3000);
    CHECK(h.events.size() == 1);
    h.key(KEY_VOLUMEDOWN, 0, 3001, 0x21);
    h.tap(KEY_VOLUMEDOWN, 3002, 0x21);
    CHECK(h.events.size() == 2);
    h.local(1, LocalAction::PanDown);
}

void scan_consumption_and_routing() {
    Harness h;
    h.key(KEY_DVD, 1, 0, 0x42);
    // Physical identity is useful when a translated media code differs.
    h.tap(KEY_NEXTSONG, 10, 0x10);
    h.local(0, LocalAction::ToggleFollow);
    h.raw(EV_MSC, MSC_SCAN, 0x10, 20);
    h.raw(EV_SYN, SYN_REPORT, 0, 20);
    h.tap(KEY_NEXTSONG, 21);
    CHECK(h.events.size() == 1);
    h.raw(EV_MSC, MSC_SCAN, 0x10, 30);
    h.key(KEY_PLAYPAUSE, 0, 30); // scan consumed even for release
    h.tap(KEY_NEXTSONG, 31);
    CHECK(h.events.size() == 1);
}

void malformed_and_callback_reentrancy() {
    Harness h;
    h.raw(EV_KEY, KEY_MAX + 1, 1, 0);
    h.key(KEY_A, 3, 0);
    h.key(KEY_A, -1, 0);
    h.raw(EV_REL, REL_X, 1, 0);
    CHECK(h.events.empty());
    int emitted = 0;
    TerminalKeymap map;
    map.set_callback([&](const TerminalInputEvent&) {
        ++emitted;
        map.clear();
        map.set_callback({});
    });
    input_event event{};
    event.type = EV_KEY;
    event.code = KEY_A;
    event.value = 1;
    map.process(event, 0);
    map.process(event, 10);
    CHECK(emitted == 1);
}

void evdev_failure_and_cleanup_without_devices() {
    TerminalEvdevInput input;
    CHECK(!input.active());
    CHECK(input.device_name().empty());
    input.poll();
    input.close();
    std::string error;
    CHECK(!input.open("/no/such/cardputer-terminal-test-device", {}, error));
    CHECK(!error.empty());
    CHECK(input.last_error() == error);
    CHECK(!input.active());
    // Not an input device: exercises fd cleanup after ioctl failure.
    CHECK(!input.open("/dev/null", {}, error));
    CHECK(!error.empty());
    CHECK(!input.active());
    input.close();
    input.close();
    input.poll();
}

} // namespace

int main() {
    const std::pair<const char*, std::function<void()>> tests[] = {
        {"safe defaults", defaults},
        {"all Fn raw/media/scan actions", all_fn_actions},
        {"Q/zoom/quit one shot", q_zoom_quit_are_one_shot},
        {"media and USB isolation", media_without_fn_and_usb_safety},
        {"release capture", release_capture_no_leaks},
        {"terminal route capture", terminal_capture_if_fn_changes_mid_hold},
        {"kernel repeat ownership", kernel_repeat_never_runs_timer},
        {"fallback repeat ownership", timer_repeat_never_doubles_late_kernel},
        {"repeat timing and multikey", repeat_timing_and_multikey},
        {"terminal repeat and orphans", terminal_repeat_and_orphans},
        {"Fn arrows versus Ctrl+C", fn_terminal_arrows_ctrl_c},
        {"modifiers and Caps", modifiers_caps_and_ctrl_case},
        {"Caps repeat and LED", caps_repeat_and_led},
        {"Sym punctuation and Shift lock", sym_transformed_punctuation_and_locked_shift},
        {"all standard keys", all_standard_keys},
        {"initial snapshot quarantine", snapshots_quarantine_and_modifiers},
        {"SYN_DROPPED resync", syn_dropped_resync_no_ghosts},
        {"scan consumption", scan_consumption_and_routing},
        {"invalid events and callback mutation", malformed_and_callback_reentrancy},
        {"evdev failure cleanup", evdev_failure_and_cleanup_without_devices}
    };
    int passed = 0;
    for (const auto& test : tests) {
        try {
            test.second();
            ++passed;
            std::cout << "PASS " << test.first << '\n';
        } catch (const std::exception& e) {
            std::cerr << "FAIL " << test.first << ": " << e.what() << '\n';
            return 1;
        }
    }
    std::cout << passed << " input tests passed (no LVGL or input device required)\n";
    return 0;
}
