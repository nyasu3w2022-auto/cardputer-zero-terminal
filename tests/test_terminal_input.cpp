#include "platform/terminal_input.h"
#include "platform/terminal_keymap.h"

#include <functional>
#include <iostream>
#include <limits>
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
    void hold(std::size_t index, std::uint32_t elapsed) const {
        CHECK(index < events.size());
        CHECK(events[index].kind == Kind::QuitHold);
        CHECK(events[index].hold_elapsed_ms == elapsed);
        CHECK(events[index].key == VTERM_KEY_NONE);
        CHECK(events[index].modifiers == VTERM_MOD_NONE);
        CHECK(events[index].text.empty());
    }
};

void defaults() {
    TerminalInputEvent event;
    CHECK(event.kind == Kind::Key);
    CHECK(event.key == VTERM_KEY_NONE);
    CHECK(event.modifiers == VTERM_MOD_NONE);
    CHECK(event.text.empty());
    CHECK(event.hold_elapsed_ms == 0);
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
        {KEY_H, KEY_HELP, 0x25, LocalAction::ToggleHelp},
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

struct DirectionCase {
    unsigned short raw, transformed;
    int scan;
    LocalAction pan, jump;
    char text;
};
const DirectionCase direction_cases[] = {
    {KEY_W, KEY_PREVIOUSSONG, 0x11, LocalAction::PanUp, LocalAction::JumpTop, 'w'},
    {KEY_A, KEY_MUTE, 0x20, LocalAction::PanLeft, LocalAction::JumpLeft, 'a'},
    {KEY_S, KEY_VOLUMEDOWN, 0x21, LocalAction::PanDown, LocalAction::JumpBottom, 's'},
    {KEY_D, KEY_VOLUMEUP, 0x22, LocalAction::PanRight, LocalAction::JumpRight, 'd'}
};

void shift_fn_jumps_all_paths_and_press_orders() {
    for (const auto& c : direction_cases) {
        // Raw and transformed codes, each with and without actual v5 scans.
        for (int mode = 0; mode < 4; ++mode) {
            const auto code = mode % 2 == 0 ? c.raw : c.transformed;
            const auto scan = mode < 2 ? -1 : c.scan;
            for (auto shift : {KEY_LEFTSHIFT, KEY_RIGHTSHIFT}) {
                for (bool shift_first : {false, true}) {
                    Harness h;
                    h.key(shift_first ? shift : KEY_DVD, 1, 0);
                    h.key(shift_first ? KEY_DVD : shift, 1, 1);
                    CHECK(h.map.fn_active());
                    CHECK(h.map.modifiers() == VTERM_MOD_SHIFT);
                    h.key(code, 2, 9, scan); // orphan repeat never creates an edge
                    h.key(code, 1, 10, scan);
                    h.key(code, 1, 11, scan); // duplicate down does not retrigger
                    h.key(code, 2, 460, scan); // kernel repeat is always ignored
                    h.map.advance(460);
                    h.map.advance(5000); // neither timer nor catch-up emits
                    CHECK(h.events.size() == 1);
                    h.local(0, c.jump);
                    h.key(code, 0, 5001, scan);
                    h.key(code, 2, 5002, scan);
                    h.key(code, 1, 5003, scan); // release permits one fresh edge
                    h.key(code, 2, 5500, scan);
                    h.map.advance(10000);
                    CHECK(h.events.size() == 2);
                    h.local(1, c.jump);
                }
            }
        }
    }
}

void shift_fn_matrix_identity_and_changed_release() {
    for (const auto& c : direction_cases) {
        Harness h;
        h.key(KEY_DVD, 1, 0, 0x42);
        h.key(KEY_LEFTSHIFT, 1, 1, 0x41);
        // An unrelated translated name must still route by matrix identity.
        h.key(KEY_NEXTSONG, 1, 10, c.scan);
        h.local(0, c.jump);
        h.key(KEY_LEFTSHIFT, 0, 20, 0x41);
        h.key(KEY_DVD, 0, 21, 0x42);
        h.key(c.raw, 2, 500, c.scan);
        h.key(c.transformed, 2, 560, c.scan);
        h.map.advance(5000);
        h.key(c.raw, 0, 5001, c.scan); // scan releases the original NEXTSONG
        h.key(KEY_NEXTSONG, 2, 5002, c.scan);
        h.map.advance(10000);
        CHECK(h.events.size() == 1);
        h.tap(c.raw, 10001, c.scan);
        CHECK(h.events.size() == 2);
        h.text(1, std::string(1, c.text));
    }
}

void shift_fn_jump_capture_after_modifier_changes() {
    for (const auto& c : direction_cases) {
        for (int mode = 0; mode < 4; ++mode) {
            const auto code = mode % 2 == 0 ? c.raw : c.transformed;
            const auto scan = mode < 2 ? -1 : c.scan;
            for (auto shift : {KEY_LEFTSHIFT, KEY_RIGHTSHIFT}) {
                for (bool shift_first : {false, true}) {
                    Harness h;
                    h.key(KEY_DVD, 1);
                    h.key(shift, 1, 1);
                    h.key(code, 1, 10, scan);
                    h.key(shift_first ? shift : KEY_DVD, 0, 20);
                    h.key(code, 2, 500, scan);
                    h.map.advance(1000);
                    h.key(shift_first ? KEY_DVD : shift, 0, 1001);
                    // Scan-bearing variants may switch the reported Linux code.
                    const auto changed_code = scan >= 0 ? c.raw : code;
                    h.key(changed_code, 2, 1100, scan);
                    h.map.advance(5000);
                    h.key(KEY_DVD, 1, 5001);
                    h.key(shift, 1, 5002);
                    h.key(changed_code, 2, 5500, scan);
                    h.map.advance(10000);
                    CHECK(h.events.size() == 1);
                    h.local(0, c.jump); // never becomes pan or ordinary text
                    h.key(changed_code, 0, 10001, scan);
                    h.tap(code, 10010, scan);
                    h.local(1, c.jump);
                    h.key(KEY_DVD, 0, 10020);
                    h.key(shift, 0, 10021);
                    h.tap(c.raw, 10030, scan);
                    h.text(2, std::string(1, c.text));
                    CHECK(h.events.size() == 3);
                }
            }
        }
    }
}

void fn_pan_capture_remains_repeatable_when_shift_changes() {
    for (const auto& c : direction_cases) {
        for (int mode = 0; mode < 4; ++mode) {
            const auto code = mode % 2 == 0 ? c.raw : c.transformed;
            const auto scan = mode < 2 ? -1 : c.scan;
            for (bool kernel : {false, true}) {
                Harness h;
                h.key(KEY_DVD, 1);
                h.key(code, 1, 10, scan);
                h.key(KEY_RIGHTSHIFT, 1, 20);
                if (kernel) h.key(code, 2, 100, scan);
                h.map.advance(460);
                CHECK(h.events.size() == 2);
                h.key(code, 2, 461, scan); // late kernel cannot double timer
                CHECK(h.events.size() == (kernel ? 3U : 2U));
                h.key(KEY_DVD, 0, 470);
                h.key(KEY_RIGHTSHIFT, 0, 471);
                if (kernel) h.key(code, 2, 520, scan);
                h.map.advance(520);
                const auto count = kernel ? 4U : 3U;
                CHECK(h.events.size() == count);
                for (std::size_t i = 0; i < count; ++i) h.local(i, c.pan);
                const auto changed_code = scan >= 0 ? c.raw : code;
                h.key(changed_code, 0, 521, scan);
                h.key(code, 2, 522, scan);
                h.map.advance(5000);
                CHECK(h.events.size() == count);
                h.key(KEY_DVD, 1, 5001);
                h.key(KEY_RIGHTSHIFT, 1, 5002);
                h.tap(code, 5010, scan);
                h.local(count, c.jump); // only a new down chooses the new layer
                CHECK(h.events.size() == count + 1);
            }
        }
    }
}

void shift_fn_caps_is_not_shift_and_logical_lock_works() {
    for (const auto& c : direction_cases) {
        for (int mode = 0; mode < 4; ++mode) {
            const auto code = mode % 2 == 0 ? c.raw : c.transformed;
            const auto scan = mode < 2 ? -1 : c.scan;
            Harness h;
            h.tap(KEY_CAPSLOCK);
            h.key(KEY_DVD, 1, 2);
            CHECK(h.map.caps_lock());
            CHECK(h.map.modifiers() == VTERM_MOD_NONE);
            h.key(code, 1, 10, scan);
            h.map.advance(460);
            CHECK(h.events.size() == 2);
            h.local(0, c.pan);
            h.local(1, c.pan);
            h.key(code, 0, 461, scan);
            h.key(KEY_LEFTSHIFT, 1, 470, 0x41);
            h.tap(code, 480, scan); // Shift+Caps still jumps, not XOR casing
            h.local(2, c.jump);
            h.key(KEY_LEFTSHIFT, 0, 490, 0x41);
            h.tap(code, 500, scan);
            h.local(3, c.pan);
            CHECK(h.events.size() == 4);

            // A driver Shift lock is just a persistent logical Shift. Snapshot
            // quarantine applies to old payloads, not newly pressed chords.
            Harness locked;
            locked.map.synchronize({KEY_DVD, KEY_LEFTSHIFT}, true);
            locked.tap(code, 10, scan);
            locked.tap(code, 20, scan);
            locked.map.advance(5000);
            CHECK(locked.events.size() == 2);
            locked.local(0, c.jump);
            locked.local(1, c.jump);
        }
    }
    Harness dual;
    dual.key(KEY_DVD, 1);
    dual.key(KEY_LEFTSHIFT, 1, 1);
    dual.key(KEY_RIGHTSHIFT, 1, 2);
    dual.key(KEY_LEFTSHIFT, 0, 3);
    dual.tap(KEY_W, 10);
    dual.local(0, LocalAction::JumpTop);
    dual.key(KEY_RIGHTSHIFT, 0, 20);
    dual.tap(KEY_W, 30);
    dual.local(1, LocalAction::PanUp);
    CHECK(dual.events.size() == 2);
}

void shift_fn_preserves_other_chords_and_sym() {
    for (auto shift : {KEY_LEFTSHIFT, KEY_RIGHTSHIFT}) {
        Harness h;
        h.key(KEY_DVD, 1);
        h.key(shift, 1, 1);
        h.key(KEY_LEFTCTRL, 1, 2);
        h.key(KEY_RIGHTALT, 1, 3);
        const std::pair<unsigned short, LocalAction> others[] = {
            {KEY_Q, LocalAction::ToggleFollow}, {KEY_PLAYPAUSE, LocalAction::ToggleFollow},
            {KEY_I, LocalAction::ZoomIn}, {KEY_BRIGHTNESSUP, LocalAction::ZoomIn},
            {KEY_U, LocalAction::ZoomOut}, {KEY_BRIGHTNESSDOWN, LocalAction::ZoomOut},
            {KEY_H, LocalAction::ToggleHelp}, {KEY_HELP, LocalAction::ToggleHelp},
            {KEY_ESC, LocalAction::Quit}
        };
        std::size_t index = 0;
        for (const auto& c : others) {
            h.key(c.first, 1, 10 + index * 2);
            h.key(c.first, 2, 11 + index * 2);
            h.key(c.first, 0, 12 + index * 2);
            h.local(index++, c.second);
        }
        for (const auto& c : direction_cases) {
            h.tap(c.raw, 100 + index * 2, c.scan);
            h.local(index++, c.jump); // Ctrl/Alt do not alter local jumps
        }
        h.tap(KEY_C, 200, 0x34);
        const auto mods = static_cast<VTermModifier>(VTERM_MOD_SHIFT | VTERM_MOD_CTRL | VTERM_MOD_ALT);
        h.special(index++, VTERM_KEY_RIGHT, mods);
        h.map.advance(5000);
        CHECK(h.events.size() == index);
    }
    const unsigned short sym_codes[] = {KEY_NUMLOCK, KEY_KP1, KEY_KP2, KEY_KP3};
    const std::string glyphs = "`;:'";
    for (int mode = 0; mode < 4; ++mode) {
        Harness sym;
        sym.key(KEY_LEFTSHIFT, 1, 0, 0x41);
        sym.key(KEY_CD, 1, 1, 0x43);
        // Even an inconsistent snapshot with both layer modifiers cannot turn
        // an identified Sym glyph into a local edge jump.
        sym.key(KEY_DVD, 1, 2, 0x42);
        std::size_t index = 0;
        for (const auto& c : direction_cases) {
            const auto code = mode % 2 == 0 ? c.raw : sym_codes[index];
            const auto scan = mode < 2 ? -1 : c.scan;
            sym.tap(code, 10 + index * 2, scan);
            sym.text(index, glyphs.substr(index, 1));
            ++index;
        }
        CHECK(sym.events.size() == index);
        CHECK(sym.map.modifiers() == VTERM_MOD_SHIFT);
    }
}

void shift_fn_modal_jump_holds_never_leak() {
    for (const auto& c : direction_cases) {
        for (int mode = 0; mode < 4; ++mode) {
            const auto code = mode % 2 == 0 ? c.raw : c.transformed;
            const auto scan = mode < 2 ? -1 : c.scan;
            for (bool preexisting : {false, true}) {
                Harness h;
                h.key(KEY_DVD, 1);
                h.key(KEY_LEFTSHIFT, 1, 1);
                if (preexisting) h.key(code, 1, 10, scan);
                h.map.set_modal(true);
                h.key(code, 1, 20, scan);
                h.key(code, 2, 500, scan);
                h.map.advance(1000);
                const auto count = preexisting ? 1U : 0U;
                CHECK(h.events.size() == count);
                if (preexisting) h.local(0, c.jump);
                h.map.set_modal(false);
                h.key(KEY_DVD, 0, 1010);
                h.key(KEY_LEFTSHIFT, 0, 1011);
                h.key(code, 1, 1020, scan);
                h.key(scan >= 0 ? c.raw : code, 2, 1030, scan);
                h.map.advance(5000);
                CHECK(h.events.size() == count); // help close cannot unquarantine
                h.key(scan >= 0 ? c.raw : code, 0, 5001, scan);
                h.tap(c.raw, 5010, scan);
                h.text(count, std::string(1, c.text));
                h.key(KEY_DVD, 1, 5020);
                h.key(KEY_RIGHTSHIFT, 1, 5021);
                h.tap(code, 5030, scan);
                h.local(count + 1, c.jump);
                CHECK(h.events.size() == count + 2);
            }
        }
    }
}

void shift_fn_conventional_usb_and_plain_shift_safety() {
    for (auto shift : {KEY_LEFTSHIFT, KEY_RIGHTSHIFT}) {
        for (bool cardputer : {false, true}) {
            Harness h(cardputer);
            h.key(shift, 1);
            if (!cardputer) {
                h.key(KEY_DVD, 1, 1, 0x42);
                h.key(KEY_CD, 1, 2, 0x43);
            }
            CHECK(!h.map.fn_active());
            std::size_t index = 0;
            for (const auto& c : direction_cases) {
                h.tap(c.raw, 10 + index * 2, c.scan);
                h.text(index++, std::string(1, static_cast<char>(c.text - 'a' + 'A')), VTERM_MOD_SHIFT);
                h.tap(c.transformed, 30 + index * 2, c.scan);
                // Matrix scans may be meaningful only in a Cardputer Fn layer.
                CHECK(h.events.size() == index);
            }
            h.map.advance(5000);
            CHECK(h.events.size() == index);
        }
    }
}

void q_zoom_quit_are_one_shot() {
    for (auto code : {KEY_PLAYPAUSE, KEY_BRIGHTNESSUP, KEY_BRIGHTNESSDOWN,
                      KEY_I, KEY_U, KEY_HELP, KEY_H, KEY_ESC}) {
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
                      KEY_VOLUMEUP, KEY_BRIGHTNESSUP, KEY_BRIGHTNESSDOWN, KEY_HELP})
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
    usb.tap(KEY_HELP, 4, 0x25);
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
    const std::string expected = "!@#$%^&*(~[+;=";
    for (std::size_t i = 0; i < sizeof(punctuation) / sizeof(punctuation[0]); ++i)
        h.tap(punctuation[i], 10 + i * 2);
    CHECK(h.events.size() == expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) h.text(i, expected.substr(i, 1));
    h.tap(KEY_RESERVED, 100);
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

// Independent fixture: published v5 DTS layer-1 codes and printed key legends.
// Includes the Japanese/lock codes previously discarded by the application.
struct SymCase { unsigned short base, code; int scan; char text; };
const SymCase sym_cases[] = {
    {KEY_1, KEY_LEFTBRACE, 0x44, '!'}, {KEY_2, KEY_RIGHTBRACE, 0x00, '@'},
    {KEY_3, KEY_SEMICOLON, 0x01, '#'}, {KEY_4, KEY_APOSTROPHE, 0x02, '$'},
    {KEY_5, KEY_GRAVE, 0x03, '%'}, {KEY_6, KEY_BACKSLASH, 0x04, '^'},
    {KEY_7, KEY_COMMA, 0x05, '&'}, {KEY_8, KEY_DOT, 0x06, '*'},
    {KEY_9, KEY_SLASH, 0x07, '('}, {KEY_0, KEY_MUHENKAN, 0x08, ')'},
    {KEY_Q, KEY_KPASTERISK, 0x10, '~'}, {KEY_W, KEY_NUMLOCK, 0x11, '`'},
    {KEY_E, KEY_SCROLLLOCK, 0x12, '_'}, {KEY_R, KEY_KP7, 0x13, '-'},
    {KEY_T, KEY_KP8, 0x14, '+'}, {KEY_Y, KEY_KP9, 0x15, '='},
    {KEY_U, KEY_KPMINUS, 0x16, '['}, {KEY_I, KEY_KP4, 0x17, ']'},
    {KEY_O, KEY_KP5, 0x18, '{'}, {KEY_P, KEY_KP6, 0x19, '}'},
    {KEY_A, KEY_KP1, 0x20, ';'}, {KEY_S, KEY_KP2, 0x21, ':'},
    {KEY_D, KEY_KP3, 0x22, '\''}, {KEY_G, KEY_KP0, 0x24, '"'},
    {KEY_H, KEY_KPDOT, 0x25, '<'}, {KEY_J, KEY_ZENKAKUHANKAKU, 0x26, '>'},
    {KEY_K, KEY_102ND, 0x27, '\\'}, {KEY_L, KEY_RO, 0x28, '|'},
    {KEY_V, KEY_KATAKANA, 0x35, ','}, {KEY_B, KEY_HIRAGANA, 0x36, '.'},
    {KEY_N, KEY_HENKAN, 0x37, '/'}, {KEY_M, KEY_KATAKANAHIRAGANA, 0x38, '?'}
};

void sym_full_v5_layout() {
    for (int mode = 0; mode < 4; ++mode) {
        Harness h;
        if (mode != 3) h.key(KEY_CD, 1, 0, 0x43);
        std::size_t index = 0;
        for (const auto& c : sym_cases) {
            // Public driver, code-only, raw fallback, and oneshot-ended codes.
            const auto code = mode == 2 ? c.base : c.code;
            const auto scan = mode == 1 ? -1 : c.scan;
            h.tap(code, 10 + index * 2, scan);
            h.text(index++, std::string(1, c.text));
        }
        CHECK(h.events.size() == index);
        CHECK(!h.map.caps_lock());
    }
}

void sym_release_repeat_capture() {
    for (const auto& c : sym_cases) {
        Harness h;
        h.key(KEY_CD, 1, 0, 0x43);
        h.key(c.code, 1, 10, c.scan);
        h.key(KEY_CD, 0, 20, 0x43);
        h.key(c.code, 2, 500, c.scan);
        h.key(c.base, 2, 560, c.scan); // changed release/repeat code variant
        h.key(c.base, 0, 570, c.scan);
        h.key(c.code, 2, 600, c.scan); // orphan must not emit
        CHECK(h.events.size() == 3);
        for (std::size_t i = 0; i < 3; ++i) h.text(i, std::string(1, c.text));
        h.tap(c.base, 610, c.scan);
        CHECK(h.events.size() == 4);
        CHECK(h.events.back().text != std::string(1, c.text));
    }
}

void sym_modifiers_and_usb_isolation() {
    Harness h;
    h.key(KEY_CD, 1);
    h.key(KEY_LEFTSHIFT, 1);
    h.tap(KEY_CAPSLOCK);
    h.key(KEY_LEFTCTRL, 1);
    h.key(KEY_LEFTALT, 1);
    const auto expected_mods = static_cast<VTermModifier>(VTERM_MOD_CTRL | VTERM_MOD_ALT);
    h.tap(KEY_RO, 10, 0x28);
    h.tap(KEY_NUMLOCK, 20, 0x11);
    h.text(0, "|", expected_mods);
    h.text(1, "`", expected_mods);
    CHECK(h.events.size() == 2);

    Harness usb(false);
    usb.key(KEY_CD, 1, 0, 0x43);
    usb.tap(KEY_LEFTBRACE, 10, 0x44);
    usb.tap(KEY_COMMA, 20, 0x05);
    usb.tap(KEY_SLASH, 30, 0x07);
    usb.tap(KEY_NUMLOCK, 40, 0x11);
    usb.tap(KEY_RO, 50, 0x28);
    usb.tap(KEY_KP7, 60, 0x13);
    usb.text(0, "["); usb.text(1, ","); usb.text(2, "/");
    usb.special(3, VTERM_KEY_KP_7);
    CHECK(usb.events.size() == 4);
}

void sym_vterm_output_bytes() {
    VTerm* term = vterm_new(25, 80);
    CHECK(term != nullptr);
    std::string bytes;
    vterm_output_set_callback(term, [](const char* data, size_t size, void* user) {
        static_cast<std::string*>(user)->append(data, size);
    }, &bytes);
    TerminalKeymap map([&](const TerminalInputEvent& e) {
        CHECK(e.kind == Kind::Text && e.text.size() == 1);
        vterm_keyboard_unichar(term, static_cast<unsigned char>(e.text[0]), e.modifiers);
    });
    std::string expected;
    for (const auto& c : sym_cases) {
        input_event scan{}; scan.type = EV_MSC; scan.code = MSC_SCAN; scan.value = c.scan;
        input_event key{}; key.type = EV_KEY; key.code = c.code; key.value = 1;
        map.process(scan, 0); map.process(key, 0);
        key.value = 0; map.process(scan, 1); map.process(key, 1);
        expected += c.text;
    }
    CHECK(bytes == expected);
    CHECK(bytes.find(",./?") != std::string::npos);
    vterm_free(term);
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

void escape_hold_exact_boundaries() {
    for (bool cardputer : {false, true}) {
        Harness h(cardputer);
        h.key(KEY_ESC, 1, 42);
        CHECK(h.events.size() == 1);
        h.special(0, VTERM_KEY_ESCAPE);
        h.map.advance(42 + 999);
        CHECK(h.events.size() == 1);
        h.map.advance(42 + 1000);
        CHECK(h.events.size() == 2);
        h.hold(1, 1000);
        h.map.advance(42 + 1000);
        h.map.advance(42 + 998); // neither duplicate nor backwards time emits
        CHECK(h.events.size() == 2);
        h.map.advance(42 + 2999);
        CHECK(h.events.size() == 3);
        h.hold(2, 2999);
        h.map.advance(42 + 3000);
        CHECK(h.events.size() == 5);
        h.hold(3, 3000);
        h.local(4, LocalAction::Quit);
        h.key(KEY_ESC, 2, 4000);
        h.key(KEY_ESC, 1, 4001);
        h.map.advance(10000);
        CHECK(h.events.size() == 5); // completed hold cannot flood Esc or Quit
        h.key(KEY_ESC, 0, 10001);
        CHECK(h.events.size() == 6);
        h.hold(5, 0);
        h.map.advance(20000);
        CHECK(h.events.size() == 6);
    }
}

void escape_hold_short_and_cancel_rearm() {
    for (auto elapsed : {0U, 999U, 1000U, 2999U}) {
        Harness h;
        h.key(KEY_ESC, 1, 10);
        h.map.advance(10 + elapsed);
        h.key(KEY_ESC, 0, 10 + elapsed);
        const std::size_t expected = elapsed < 1000 ? 1 : 3;
        CHECK(h.events.size() == expected);
        if (elapsed >= 1000) {
            h.hold(1, elapsed);
            h.hold(2, 0);
        }
        const auto start = 20 + elapsed;
        h.key(KEY_ESC, 1, start);
        h.special(expected, VTERM_KEY_ESCAPE);
        h.map.advance(start + 999);
        CHECK(h.events.size() == expected + 1);
        h.map.advance(start + 1000);
        h.hold(expected + 1, 1000);
        h.map.advance(start + 3000);
        h.hold(expected + 2, 3000);
        h.local(expected + 3, LocalAction::Quit);
        CHECK(h.events.size() == expected + 4);
    }
    Harness queued_release;
    queued_release.key(KEY_ESC, 1, 0);
    queued_release.key(KEY_ESC, 0, 3000);
    queued_release.map.advance(4000);
    CHECK(queued_release.events.size() == 1); // drain release before polling
}

void escape_hold_repeat_duplicate_and_orphan() {
    Harness h;
    h.key(KEY_ESC, 0, 0);
    h.key(KEY_ESC, 2, 1);
    h.map.advance(10000);
    CHECK(h.events.empty());
    h.key(KEY_ESC, 1, 10010);
    h.key(KEY_ESC, 1, 10999);
    h.key(KEY_ESC, 2, 11000);
    h.map.advance(11009);
    CHECK(h.events.size() == 1);
    h.map.advance(11010);
    h.hold(1, 1000); // duplicates/repeats did not restart the original press
    h.key(KEY_ESC, 2, 12000);
    h.map.advance(13010);
    CHECK(h.events.size() == 4);
    h.hold(2, 3000);
    h.local(3, LocalAction::Quit);
}

void escape_hold_modified_never_arms() {
    const std::pair<unsigned short, VTermModifier> modifiers[] = {
        {KEY_LEFTSHIFT, VTERM_MOD_SHIFT}, {KEY_RIGHTSHIFT, VTERM_MOD_SHIFT},
        {KEY_LEFTCTRL, VTERM_MOD_CTRL}, {KEY_RIGHTCTRL, VTERM_MOD_CTRL},
        {KEY_LEFTALT, VTERM_MOD_ALT}, {KEY_RIGHTALT, VTERM_MOD_ALT}
    };
    for (bool cardputer : {false, true}) {
        for (const auto& modifier : modifiers) {
            Harness h(cardputer);
            h.key(modifier.first, 1, 0);
            h.key(KEY_ESC, 1, 10);
            h.key(KEY_ESC, 2, 500);
            h.map.advance(5000);
            CHECK(h.events.size() == 2);
            h.special(0, VTERM_KEY_ESCAPE, modifier.second);
            h.special(1, VTERM_KEY_ESCAPE, modifier.second);
            h.key(modifier.first, 0, 5001);
            h.map.advance(10000); // modifier release cannot retroactively arm
            h.key(KEY_ESC, 2, 10001);
            h.special(2, VTERM_KEY_ESCAPE);
            CHECK(h.events.size() == 3);
        }
    }
}

void escape_hold_modifier_mid_hold_capture() {
    for (auto modifier : {KEY_LEFTSHIFT, KEY_RIGHTSHIFT, KEY_LEFTCTRL, KEY_RIGHTCTRL,
                          KEY_LEFTALT, KEY_RIGHTALT, KEY_DVD, KEY_CD, KEY_LEFTMETA,
                          KEY_CAPSLOCK}) {
        for (auto elapsed : {999U, 1000U, 2999U}) {
            Harness h;
            h.key(KEY_ESC, 1, 0);
            h.map.advance(elapsed);
            h.key(modifier, 1, elapsed);
            std::size_t expected = elapsed < 1000 ? 1 : 3;
            CHECK(h.events.size() == expected);
            if (elapsed >= 1000) h.hold(2, 0);
            h.key(KEY_ESC, 2, 3000);
            h.special(expected, VTERM_KEY_ESCAPE, h.map.modifiers());
            h.key(modifier, 0, 3001);
            h.map.advance(10000);
            CHECK(h.events.size() == expected + 1);
            h.key(KEY_ESC, 2, 10001);
            h.special(expected + 1, VTERM_KEY_ESCAPE);
        }
    }
}

void escape_hold_snapshot_quarantine() {
    for (const auto& keys : {std::vector<unsigned int>{KEY_ESC},
                             std::vector<unsigned int>{KEY_DVD, KEY_ESC}}) {
        Harness h;
        h.map.synchronize(keys);
        h.key(KEY_ESC, 1, 0);
        h.key(KEY_ESC, 2, 1000);
        h.map.advance(10000);
        CHECK(h.events.empty());
        h.key(KEY_ESC, 0, 10001);
        h.key(KEY_DVD, 0, 10002);
        h.key(KEY_ESC, 1, 10003);
        h.map.advance(11003);
        CHECK(h.events.size() == 2);
        h.special(0, VTERM_KEY_ESCAPE);
        h.hold(1, 1000);
    }
}

void escape_hold_dropped_and_resync_cancel() {
    for (auto elapsed : {999U, 1000U, 2999U}) {
        Harness h;
        h.key(KEY_ESC, 1, 0, 0x40);
        h.map.advance(elapsed);
        h.raw(EV_SYN, SYN_DROPPED, 0, elapsed);
        const std::size_t expected = elapsed < 1000 ? 1 : 3;
        CHECK(h.events.size() == expected);
        if (elapsed >= 1000) h.hold(2, 0);
        h.key(KEY_ESC, 1, 3000, 0x40);
        h.key(KEY_ESC, 2, 3001, 0x40);
        h.map.advance(5000);
        CHECK(h.events.size() == expected);
        h.raw(EV_SYN, SYN_REPORT, 0, 5001);
        CHECK(h.map.needs_resync());
        h.map.synchronize({KEY_ESC});
        h.key(KEY_ESC, 1, 5002);
        h.key(KEY_ESC, 2, 6000);
        h.map.advance(10000);
        CHECK(h.events.size() == expected);
        h.key(KEY_ESC, 0, 10001);
        h.key(KEY_ESC, 1, 10002);
        h.map.advance(13002);
        h.special(expected, VTERM_KEY_ESCAPE);
        h.hold(expected + 1, 3000); // delayed poll emits final once, no catch-up
        h.local(expected + 2, LocalAction::Quit);
        CHECK(h.events.size() == expected + 3);
    }
    Harness snapshot;
    snapshot.key(KEY_ESC, 1, 0);
    snapshot.map.advance(1000);
    snapshot.map.synchronize({KEY_ESC});
    snapshot.hold(2, 0);
    snapshot.map.advance(10000);
    CHECK(snapshot.events.size() == 3);
}

void escape_hold_clear_and_profile_cancel() {
    for (int method = 0; method < 4; ++method) {
        for (auto elapsed : {999U, 1000U}) {
            Harness h;
            h.key(KEY_ESC, 1, 0);
            h.map.advance(elapsed);
            if (method == 0) h.map.clear();
            if (method == 1) h.map.set_cardputer(false);
            if (method == 2) h.map.synchronize({});
            if (method == 3) h.map.set_callback({});
            const std::size_t expected = elapsed < 1000 ? 1 : 3;
            CHECK(h.events.size() == expected);
            if (elapsed >= 1000) h.hold(2, 0);
            h.map.clear(); // repeat cleanup must not emit another cancellation
            h.key(KEY_ESC, 2, 3000);
            h.map.advance(10000);
            CHECK(h.events.size() == expected);
        }
    }
}

void escape_hold_monotonic_and_overflow_safe() {
    Harness h;
    h.map.advance(5000);
    h.key(KEY_ESC, 1, 4000); // clamped press starts at 5000
    h.map.advance(5999);
    CHECK(h.events.size() == 1);
    h.map.advance(6000);
    h.hold(1, 1000);
    h.map.advance(3000);
    CHECK(h.events.size() == 2);
    h.map.advance(7999);
    h.hold(2, 2999);
    h.map.advance(8000);
    h.hold(3, 3000);
    h.local(4, LocalAction::Quit);

    Harness max;
    const auto end = std::numeric_limits<std::uint64_t>::max();
    max.key(KEY_ESC, 1, end - 3000);
    max.map.advance(end - 2001);
    CHECK(max.events.size() == 1);
    max.map.advance(end - 2000);
    max.hold(1, 1000);
    max.map.advance(end - 1);
    max.hold(2, 2999);
    max.map.advance(end);
    max.hold(3, 3000);
    max.local(4, LocalAction::Quit);
    max.map.advance(end);
    CHECK(max.events.size() == 5);
}

void escape_hold_callback_cancellation_no_stale_quit() {
    TerminalKeymap map;
    std::vector<TerminalInputEvent> events;
    map.set_callback([&](const TerminalInputEvent& event) {
        events.push_back(event);
        if (event.kind == Kind::QuitHold && event.hold_elapsed_ms == 3000) {
            map.clear();
            map.set_callback({});
        }
    });
    input_event event{};
    event.type = EV_KEY; event.code = KEY_ESC; event.value = 1;
    map.process(event, 0);
    map.advance(3000);
    CHECK(events.size() == 3); // initial Esc, final progress, cancellation
    CHECK(events[0].kind == Kind::Key);
    CHECK(events[1].kind == Kind::QuitHold && events[1].hold_elapsed_ms == 3000);
    CHECK(events[2].kind == Kind::QuitHold && events[2].hold_elapsed_ms == 0);
    map.advance(10000);
    CHECK(events.size() == 3);

    // Shared timer used by SDL/virtual keys follows the same boundary contract.
    EscapeHold timer;
    events.clear();
    InputCallback callback = [&](const TerminalInputEvent& e) { events.push_back(e); };
    timer.arm(100);
    timer.arm(900); // a duplicate cannot restart a live timer
    timer.advance(1099, callback);
    CHECK(events.empty());
    timer.advance(1100, callback);
    timer.advance(1100, callback);
    timer.advance(50, callback);
    CHECK(events.size() == 1 && events[0].hold_elapsed_ms == 1000);
    timer.cancel(callback); // focus loss / pointer release / input detach
    timer.cancel(callback);
    timer.advance(10000, callback);
    CHECK(events.size() == 2 && events[1].hold_elapsed_ms == 0);
    CHECK(!timer.held());
}

void help_physical_capture_and_sym_unchanged() {
    for (int mode = 0; mode < 4; ++mode) {
        Harness h;
        h.key(KEY_DVD, 1, 0, 0x42);
        const auto code = mode % 2 == 0 ? KEY_H : KEY_HELP;
        const auto scan = mode < 2 ? -1 : 0x25;
        h.key(code, 1, 10, scan);
        h.key(code, 1, 11, scan);
        h.key(KEY_DVD, 0, 20, 0x42);
        h.key(code, 2, 500, scan);
        h.map.advance(1000);
        CHECK(h.events.size() == 1);
        h.local(0, LocalAction::ToggleHelp);
        // Scan-bearing drivers may change back to the raw code on release.
        h.key(scan >= 0 ? KEY_H : code, 0, 1001, scan);
        h.tap(KEY_H, 1010, 0x25);
        h.text(1, "h");
        CHECK(h.events.size() == 2);
    }
    Harness physical;
    physical.key(KEY_DVD, 1);
    physical.tap(KEY_NEXTSONG, 10, 0x25); // matrix identity wins over Linux name
    physical.local(0, LocalAction::ToggleHelp);
    physical.tap(KEY_F11, 20);
    physical.tap(KEY_F12, 30);
    physical.special(1, static_cast<VTermKey>(VTERM_KEY_FUNCTION(11)));
    physical.special(2, static_cast<VTermKey>(VTERM_KEY_FUNCTION(12)));

    for (int mode = 0; mode < 4; ++mode) {
        Harness sym;
        if (mode != 3) sym.key(KEY_CD, 1, 0, 0x43);
        const auto code = mode == 2 ? KEY_H : KEY_KPDOT;
        const auto scan = mode == 1 ? -1 : 0x25;
        sym.key(code, 1, 10, scan);
        sym.key(KEY_CD, 0, 20, 0x43);
        sym.key(code, 2, 500, scan);
        sym.key(code, 0, 501, scan);
        CHECK(sym.events.size() == 2);
        sym.text(0, "<");
        sym.text(1, "<");
    }
}

void modal_quarantines_preexisting_holds() {
    Harness h;
    h.key(KEY_C, 1, 0, 0x34);
    h.key(KEY_DVD, 1, 10, 0x42);
    h.key(KEY_PREVIOUSSONG, 1, 20, 0x11);
    h.text(0, "c");
    h.local(1, LocalAction::PanUp);
    h.map.set_modal(true);
    h.map.set_modal(true); // idempotent, no events or timer reset
    h.key(KEY_C, 2, 500, 0x34);
    h.key(KEY_PREVIOUSSONG, 2, 510, 0x11);
    h.map.advance(1000);
    CHECK(h.events.size() == 2);
    h.map.set_modal(false);
    h.key(KEY_C, 1, 1010, 0x34); // duplicate down cannot reclaim ownership
    h.key(KEY_C, 2, 1020, 0x34);
    h.key(KEY_PREVIOUSSONG, 2, 1030, 0x11);
    h.map.advance(5000);
    CHECK(h.events.size() == 2);
    h.key(KEY_C, 0, 5001, 0x34);
    h.key(KEY_W, 0, 5002, 0x11); // release with changed raw code
    h.tap(KEY_PREVIOUSSONG, 5010, 0x11);
    h.local(2, LocalAction::PanUp);
    h.key(KEY_DVD, 0, 5020, 0x42);
    h.tap(KEY_C, 5030, 0x34);
    h.text(3, "c");
    CHECK(h.events.size() == 4);

    // A timer-owned pan is just as inert as a kernel-owned pan after entry.
    Harness timer;
    timer.key(KEY_DVD, 1);
    timer.key(KEY_MUTE, 1, 10, 0x20);
    timer.map.advance(460);
    CHECK(timer.events.size() == 2);
    timer.map.set_modal(true);
    timer.map.advance(1000);
    timer.map.set_modal(false);
    timer.map.advance(2000);
    timer.key(KEY_MUTE, 2, 2010, 0x20);
    CHECK(timer.events.size() == 2);
    timer.key(KEY_MUTE, 0, 2020, 0x20);
    timer.key(KEY_MUTE, 1, 2030, 0x20);
    timer.map.advance(2480);
    CHECK(timer.events.size() == 4);
}

void modal_new_holds_and_modifier_tracking() {
    Harness h;
    h.map.set_modal(true);
    h.key(KEY_LEFTSHIFT, 1, 0, 0x41);
    h.key(KEY_CD, 1, 1, 0x43);
    CHECK(h.map.modifiers() == VTERM_MOD_SHIFT);
    CHECK(h.map.sym_active());
    h.key(KEY_KPDOT, 1, 10, 0x25); // modal Sym+H must neither help nor type
    h.key(KEY_CD, 0, 20, 0x43);
    h.key(KEY_LEFTSHIFT, 0, 21, 0x41);
    h.key(KEY_A, 1, 30, 0x20);
    h.key(KEY_ENTER, 1, 40);
    h.key(KEY_DVD, 1, 50, 0x42);
    CHECK(h.map.fn_active());
    h.key(KEY_PREVIOUSSONG, 1, 60, 0x11);
    h.key(KEY_BRIGHTNESSUP, 1, 70, 0x17);
    h.key(KEY_BRIGHTNESSDOWN, 1, 80, 0x16);
    h.key(KEY_PLAYPAUSE, 1, 90, 0x10);
    h.map.advance(1000);
    CHECK(h.events.empty());
    h.map.set_modal(false);
    for (auto code : {KEY_KPDOT, KEY_A, KEY_ENTER, KEY_PREVIOUSSONG,
                      KEY_BRIGHTNESSUP, KEY_BRIGHTNESSDOWN, KEY_PLAYPAUSE}) {
        h.key(code, 1, 1010);
        h.key(code, 2, 1020);
    }
    h.map.advance(5000);
    CHECK(h.events.empty());
    h.key(KEY_H, 0, 5001, 0x25);
    h.key(KEY_A, 0, 5002, 0x20);
    h.key(KEY_ENTER, 0, 5003);
    h.key(KEY_W, 0, 5004, 0x11);
    h.key(KEY_I, 0, 5005, 0x17);
    h.key(KEY_U, 0, 5006, 0x16);
    h.key(KEY_Q, 0, 5007, 0x10);
    h.tap(KEY_I, 5010, 0x17);
    h.tap(KEY_U, 5020, 0x16);
    h.local(0, LocalAction::ZoomIn);
    h.local(1, LocalAction::ZoomOut);
    h.key(KEY_DVD, 0, 5030, 0x42);
    h.tap(KEY_H, 5040, 0x25);
    h.tap(KEY_ENTER, 5050);
    h.text(2, "h");
    h.special(3, VTERM_KEY_ENTER);
    CHECK(h.events.size() == 4);

    // Quarantine does not reset logical locks or disappear on resynchronizing.
    h.map.set_modal(true);
    h.map.synchronize({KEY_DVD, KEY_LEFTSHIFT});
    CHECK(h.map.fn_active());
    CHECK(h.map.modifiers() == VTERM_MOD_SHIFT);
    h.tap(KEY_I, 6000, 0x17);
    CHECK(h.events.size() == 4);
}

void modal_help_close_is_reentrant_and_one_shot() {
    Harness h;
    bool visible = false;
    h.map.set_callback([&](const TerminalInputEvent& event) {
        h.events.push_back(event);
        if (event.kind == Kind::Local && event.action == LocalAction::ToggleHelp)
            visible = !visible;
        h.map.set_modal(visible); // exact synchronous application contract
    });
    h.key(KEY_DVD, 1, 0, 0x42);
    h.key(KEY_H, 1, 10, 0x25);
    CHECK(visible);
    h.local(0, LocalAction::ToggleHelp);
    h.key(KEY_H, 1, 11, 0x25);
    h.key(KEY_H, 2, 500, 0x25);
    h.key(KEY_DVD, 0, 510, 0x42);
    h.key(KEY_H, 2, 520, 0x25);
    h.key(KEY_H, 0, 530, 0x25);
    h.key(KEY_H, 1, 540, 0x25); // ordinary H is captured by help
    h.key(KEY_DVD, 1, 550, 0x42);
    h.key(KEY_HELP, 1, 560); // translated, no-MSC Fn+H closes help
    CHECK(!visible);
    h.local(1, LocalAction::ToggleHelp);
    h.key(KEY_HELP, 1, 561);
    h.key(KEY_HELP, 2, 1000);
    h.key(KEY_H, 2, 1010, 0x25); // prior modal H must not reactivate
    h.key(KEY_DVD, 0, 1020, 0x42);
    h.key(KEY_HELP, 2, 1030);
    h.map.advance(5000);
    CHECK(h.events.size() == 2);
    h.key(KEY_HELP, 0, 5001);
    h.key(KEY_H, 0, 5002, 0x25);
    h.tap(KEY_H, 5010, 0x25);
    h.text(2, "h");
    CHECK(h.events.size() == 3);
}

void modal_plain_escape_closes_but_keeps_hold() {
    for (bool cardputer : {false, true}) {
        Harness h(cardputer);
        bool visible = true;
        h.map.set_modal(visible);
        h.map.set_callback([&](const TerminalInputEvent& event) {
            h.events.push_back(event);
            if (event.kind == Kind::Key && event.key == VTERM_KEY_ESCAPE)
                visible = false;
            h.map.set_modal(visible);
        });
        h.key(KEY_ESC, 1, 10, 0x40);
        CHECK(!visible);
        h.special(0, VTERM_KEY_ESCAPE); // VM consumes this close, not the PTY
        h.key(KEY_ESC, 1, 11, 0x40);
        h.key(KEY_ESC, 2, 500, 0x40);
        h.map.advance(1009);
        CHECK(h.events.size() == 1);
        h.map.advance(1010);
        h.hold(1, 1000);
        h.map.set_modal(true);
        h.map.set_modal(false); // setting the gate must not cancel progress
        CHECK(h.events.size() == 2);
        h.map.advance(3009);
        h.hold(2, 2999);
        h.map.advance(3010);
        h.hold(3, 3000);
        h.local(4, LocalAction::Quit);
        h.key(KEY_ESC, 2, 4000, 0x40);
        h.map.advance(5000);
        CHECK(h.events.size() == 5);
        h.key(KEY_ESC, 0, 5001, 0x40);
        h.hold(5, 0);
        h.tap(KEY_ESC, 5010, 0x40);
        h.special(6, VTERM_KEY_ESCAPE); // a new post-close tap is ordinary
        CHECK(h.events.size() == 7);
    }
}

void modal_escape_quit_and_repeat_ownership() {
    Harness h;
    h.map.set_modal(true);
    h.key(KEY_DVD, 1, 0, 0x42);
    h.key(KEY_ESC, 1, 10, 0x40);
    h.key(KEY_ESC, 1, 11, 0x40);
    h.key(KEY_ESC, 2, 500, 0x40);
    h.map.advance(5000);
    CHECK(h.events.size() == 1);
    h.local(0, LocalAction::Quit);
    h.key(KEY_ESC, 0, 5001, 0x40);
    h.key(KEY_DVD, 0, 5002, 0x42);
    h.key(KEY_LEFTCTRL, 1, 5010);
    h.key(KEY_ESC, 1, 5020, 0x40); // modified Esc is not a help close
    h.map.advance(9000);
    CHECK(h.events.size() == 1);
    h.map.set_modal(false);
    h.key(KEY_LEFTCTRL, 0, 9010);
    h.key(KEY_ESC, 2, 9020, 0x40);
    h.map.advance(13000);
    CHECK(h.events.size() == 1);
    h.key(KEY_ESC, 0, 13001, 0x40);

    Harness hold;
    hold.map.set_modal(true);
    hold.key(KEY_ESC, 1, 0);
    hold.map.advance(1000);
    hold.special(0, VTERM_KEY_ESCAPE);
    hold.hold(1, 1000);
    hold.map.advance(3000); // QuitHold and Quit bypass a still-open gate
    hold.hold(2, 3000);
    hold.local(3, LocalAction::Quit);
    hold.key(KEY_ESC, 0, 3001);
    hold.hold(4, 0);

    Harness cancelled;
    cancelled.map.set_modal(true);
    cancelled.key(KEY_ESC, 1, 0);
    cancelled.map.set_modal(false);
    cancelled.key(KEY_LEFTSHIFT, 1, 10); // existing cancellation behavior stays
    cancelled.key(KEY_LEFTSHIFT, 0, 20);
    cancelled.key(KEY_ESC, 2, 500);
    cancelled.map.advance(5000);
    CHECK(cancelled.events.size() == 1); // never leak Esc after timer cancellation
}

void ordinary_text_fallback_timing_and_release() {
    for (bool cardputer : {false, true}) {
        Harness h(cardputer);
        h.map.set_repeat_timing(450, 60);
        h.key(KEY_A, 1, 10);
        h.key(KEY_A, 1, 11); // duplicate down must not restart the delay
        h.map.advance(459);
        CHECK(h.events.size() == 1);
        h.map.advance(460);
        CHECK(h.events.size() == 2);
        h.map.advance(460);
        h.map.advance(100); // neither same-time nor backwards polling repeats
        h.map.advance(519);
        CHECK(h.events.size() == 2);
        h.map.advance(520);
        h.map.advance(580);
        CHECK(h.events.size() == 4);
        for (std::size_t i = 0; i < h.events.size(); ++i) h.text(i, "a");
        h.key(KEY_A, 0, 640); // queued release wins over a due timer
        h.map.advance(640);
        h.key(KEY_A, 2, 641);
        h.map.advance(10000);
        CHECK(h.events.size() == 4);
        h.key(KEY_A, 1, 10010);
        h.map.advance(10459);
        CHECK(h.events.size() == 5);
        h.map.advance(10460);
        CHECK(h.events.size() == 6);
        h.text(5, "a");
    }
    Harness configured;
    configured.map.set_repeat_timing(100, 20);
    configured.key(KEY_1, 1, 10);
    configured.map.advance(109);
    CHECK(configured.events.size() == 1);
    configured.map.advance(110);
    configured.map.advance(129);
    CHECK(configured.events.size() == 2);
    configured.map.advance(130);
    CHECK(configured.events.size() == 3);
    for (std::size_t i = 0; i < 3; ++i) configured.text(i, "1");
}

void ordinary_repeat_single_owner_and_no_catchup() {
    for (auto code : {KEY_A, KEY_BACKSPACE, KEY_UP}) {
        const auto verify = [code](const Harness& h) {
            for (std::size_t i = 0; i < h.events.size(); ++i) {
                if (code == KEY_A) h.text(i, "a");
                else h.special(i, code == KEY_BACKSPACE ? VTERM_KEY_BACKSPACE : VTERM_KEY_UP);
            }
        };
        Harness kernel;
        kernel.key(code, 2, 0); // orphan cannot claim ownership
        kernel.key(code, 1, 10);
        kernel.key(code, 2, 300); // kernel wins before the timer deadline
        kernel.map.advance(460);
        kernel.map.advance(1000);
        CHECK(kernel.events.size() == 2);
        kernel.key(code, 2, 1060);
        CHECK(kernel.events.size() == 3);
        kernel.key(code, 0, 1061);
        kernel.map.advance(5000);
        CHECK(kernel.events.size() == 3);
        verify(kernel);

        Harness timer;
        timer.key(code, 1, 10);
        timer.map.advance(460); // timer wins this entire hold
        timer.key(code, 2, 461);
        CHECK(timer.events.size() == 2);
        timer.key(code, 2, 520);
        timer.map.advance(520);
        CHECK(timer.events.size() == 3);
        timer.map.advance(5000); // stalled polling emits once, not a burst
        CHECK(timer.events.size() == 4);
        timer.map.advance(5000);
        timer.map.advance(1);
        timer.map.advance(5059);
        CHECK(timer.events.size() == 4);
        timer.map.advance(5060);
        CHECK(timer.events.size() == 5);
        timer.key(code, 0, 5061);
        timer.key(code, 2, 5062);
        timer.map.advance(10000);
        CHECK(timer.events.size() == 5);
        verify(timer);
    }
}

void ordinary_special_and_keypad_fallback() {
    const std::pair<unsigned short, VTermKey> keys[] = {
        {KEY_BACKSPACE, VTERM_KEY_BACKSPACE}, {KEY_ENTER, VTERM_KEY_ENTER},
        {KEY_TAB, VTERM_KEY_TAB}, {KEY_UP, VTERM_KEY_UP},
        {KEY_LEFT, VTERM_KEY_LEFT}, {KEY_DOWN, VTERM_KEY_DOWN}, {KEY_RIGHT, VTERM_KEY_RIGHT},
        {KEY_HOME, VTERM_KEY_HOME}, {KEY_END, VTERM_KEY_END},
        {KEY_PAGEUP, VTERM_KEY_PAGEUP}, {KEY_PAGEDOWN, VTERM_KEY_PAGEDOWN},
        {KEY_DELETE, VTERM_KEY_DEL}, {KEY_INSERT, VTERM_KEY_INS},
        {KEY_F1, static_cast<VTermKey>(VTERM_KEY_FUNCTION(1))},
        {KEY_F12, static_cast<VTermKey>(VTERM_KEY_FUNCTION(12))},
        {KEY_KP7, VTERM_KEY_KP_7}, {KEY_KPENTER, VTERM_KEY_KP_ENTER},
        {KEY_KPPLUS, VTERM_KEY_KP_PLUS}, {KEY_KPSLASH, VTERM_KEY_KP_DIVIDE}
    };
    for (const auto& c : keys) {
        Harness h(false); // USB keypad keeps libvterm keypad semantics
        h.key(c.first, 1, 10);
        h.map.advance(460);
        h.map.advance(520);
        CHECK(h.events.size() == 3);
        for (std::size_t i = 0; i < 3; ++i) h.special(i, c.second);
        h.key(c.first, 0, 580);
        h.map.advance(5000);
        CHECK(h.events.size() == 3);
    }
}

void terminal_fallback_captured_layers_and_live_modifiers() {
    const unsigned short physical[] = {KEY_F, KEY_Z, KEY_X, KEY_C};
    const unsigned short translated[] = {KEY_UP, KEY_LEFT, KEY_DOWN, KEY_RIGHT};
    const int scans[] = {0x23, 0x32, 0x33, 0x34};
    const VTermKey expected[] = {VTERM_KEY_UP, VTERM_KEY_LEFT, VTERM_KEY_DOWN, VTERM_KEY_RIGHT};
    for (int i = 0; i < 4; ++i) {
        for (int mode = 0; mode < 4; ++mode) {
            Harness h;
            const auto code = mode % 2 == 0 ? physical[i] : translated[i];
            const auto scan = mode < 2 ? -1 : scans[i];
            h.key(KEY_DVD, 1, 0, 0x42);
            h.key(code, 1, 10, scan);
            h.key(KEY_DVD, 0, 20, 0x42);
            h.map.advance(460);
            h.key(scan >= 0 ? physical[i] : code, 2, 461, scan);
            h.map.advance(520);
            CHECK(h.events.size() == 3);
            for (std::size_t n = 0; n < 3; ++n) h.special(n, expected[i]);
            h.key(scan >= 0 ? physical[i] : code, 0, 580, scan);
            h.map.advance(5000);
            CHECK(h.events.size() == 3);
        }
    }
    for (const auto& c : sym_cases) {
        for (int mode = 0; mode < 3; ++mode) {
            Harness h;
            const auto code = mode == 2 ? c.base : c.code;
            const auto scan = mode == 1 ? -1 : c.scan;
            h.key(KEY_CD, 1, 0, 0x43);
            h.key(KEY_LEFTSHIFT, 1, 1);
            h.key(code, 1, 10, scan);
            h.key(KEY_CD, 0, 20, 0x43);
            h.map.advance(460);
            h.key(KEY_LEFTSHIFT, 0, 470);
            h.key(scan >= 0 ? c.base : code, 2, 520, scan);
            h.map.advance(520);
            CHECK(h.events.size() == 3);
            for (std::size_t n = 0; n < 3; ++n) h.text(n, std::string(1, c.text));
            h.key(scan >= 0 ? c.base : code, 0, 580, scan);
            h.map.advance(5000);
            CHECK(h.events.size() == 3);
        }
    }
    Harness normal;
    normal.key(KEY_C, 1, 10, 0x34);
    normal.key(KEY_DVD, 1, 20, 0x42);
    normal.map.advance(460);
    normal.text(1, "c"); // a held text key never turns into Fn+C/right
    normal.key(KEY_DVD, 0, 470, 0x42);
    normal.key(KEY_LEFTSHIFT, 1, 480);
    normal.map.advance(520);
    normal.text(2, "C", VTERM_MOD_SHIFT);
    normal.key(KEY_LEFTCTRL, 1, 530);
    normal.key(KEY_RIGHTALT, 1, 540);
    normal.map.advance(580);
    normal.text(3, "c", static_cast<VTermModifier>(VTERM_MOD_SHIFT | VTERM_MOD_CTRL | VTERM_MOD_ALT));
    normal.key(KEY_LEFTSHIFT, 0, 590);
    normal.key(KEY_LEFTCTRL, 0, 591);
    normal.key(KEY_RIGHTALT, 0, 592);
    normal.map.advance(640);
    normal.text(4, "c");
    CHECK(normal.events.size() == 5); // modifier holds themselves never repeat
}

void ordinary_fallback_quarantine_and_release() {
    for (auto code : {KEY_A, KEY_BACKSPACE, KEY_UP}) {
        for (int method = 0; method < 4; ++method) {
            for (bool timer_started : {false, true}) {
                Harness h;
                if (method == 3) h.map.set_modal(true); // new modal hold
                h.key(code, 1, 10);
                if (timer_started) h.map.advance(460);
                const std::size_t before = method == 3 ? 0U : (timer_started ? 2U : 1U);
                CHECK(h.events.size() == before);
                const auto cancel_time = timer_started ? 461U : 20U;
                if (method == 0) h.map.synchronize({static_cast<unsigned int>(code)});
                if (method == 1) h.raw(EV_SYN, SYN_DROPPED, 0, cancel_time);
                if (method >= 2) h.map.set_modal(true);
                h.map.advance(1000);
                if (method == 1) {
                    h.key(code, 1, 1001);
                    h.raw(EV_SYN, SYN_REPORT, 0, 1002);
                    CHECK(h.map.needs_resync());
                    h.key(code, 2, 1003);
                    h.map.advance(1100);
                    h.map.synchronize({static_cast<unsigned int>(code)});
                }
                if (method >= 2) h.map.set_modal(false);
                h.key(code, 1, 1200); // duplicate cannot undo quarantine
                h.key(code, 2, 1201);
                h.map.advance(5000);
                CHECK(h.events.size() == before);
                h.key(code, 0, 5001);
                h.key(code, 1, 5010);
                h.map.advance(5460);
                CHECK(h.events.size() == before + 2);
                if (code == KEY_A) h.text(before + 1, "a");
                else h.special(before + 1, code == KEY_BACKSPACE ? VTERM_KEY_BACKSPACE : VTERM_KEY_UP);
                h.key(code, 0, 5461);
                h.map.advance(10000);
                CHECK(h.events.size() == before + 2);
            }
        }
    }
}

void ordinary_fallback_callback_cancellation_and_exclusions() {
    for (int method = 0; method < 4; ++method) {
        Harness h;
        h.map.set_callback([&](const TerminalInputEvent& event) {
            h.events.push_back(event);
            if (h.events.size() != 3) return; // first due repeat cancels both holds
            if (method == 0) h.map.clear();
            if (method == 1) h.map.set_modal(true);
            if (method == 2) h.map.set_cardputer(false);
            if (method == 3) h.map.set_callback({});
        });
        h.key(KEY_A, 1, 10);
        h.key(KEY_B, 1, 10);
        h.map.advance(460);
        CHECK(h.events.size() == 3); // cancellation prevents the later B callback
        h.map.advance(10000);
        CHECK(h.events.size() == 3);
        h.text(2, "a");
    }
    Harness unknown;
    for (auto code : {KEY_RESERVED, KEY_UNKNOWN, KEY_NEXTSONG, KEY_HELP}) {
        unknown.key(code, 1, 10);
        unknown.key(code, 2, 300);
    }
    unknown.map.advance(460);
    unknown.map.advance(5000);
    CHECK(unknown.events.empty());
    // Unknown held codes cannot become eligible when Fn activates later.
    unknown.key(KEY_DVD, 1, 5010);
    unknown.map.advance(10000);
    CHECK(unknown.events.empty());
    Harness escape;
    escape.key(KEY_LEFTCTRL, 1);
    escape.key(KEY_ESC, 1, 10); // modified Esc retains kernel-only behavior
    escape.map.advance(460);
    CHECK(escape.events.size() == 1);
    escape.key(KEY_ESC, 2, 500);
    CHECK(escape.events.size() == 2);
    escape.map.advance(5000);
    CHECK(escape.events.size() == 2);
    escape.special(0, VTERM_KEY_ESCAPE, VTERM_MOD_CTRL);
    escape.special(1, VTERM_KEY_ESCAPE, VTERM_MOD_CTRL);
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
    input.set_modal(true);
    input.set_modal(false); // public gate is safe before open / after failure
}

} // namespace

int main() {
    const std::pair<const char*, std::function<void()>> tests[] = {
        {"safe defaults", defaults},
        {"all Fn raw/media/scan actions", all_fn_actions},
        {"Shift+Fn jumps all paths and press orders", shift_fn_jumps_all_paths_and_press_orders},
        {"Shift+Fn matrix identity and changed release", shift_fn_matrix_identity_and_changed_release},
        {"Shift+Fn edge ownership across modifier changes", shift_fn_jump_capture_after_modifier_changes},
        {"Fn pan repeat ownership across Shift changes", fn_pan_capture_remains_repeatable_when_shift_changes},
        {"Shift+Fn excludes Caps and supports logical lock", shift_fn_caps_is_not_shift_and_logical_lock_works},
        {"Shift+Fn preserves other chords and Sym", shift_fn_preserves_other_chords_and_sym},
        {"modal jump holds never leak", shift_fn_modal_jump_holds_never_leak},
        {"Shift+Fn USB and plain Shift safety", shift_fn_conventional_usb_and_plain_shift_safety},
        {"Q/zoom/help/quit one shot", q_zoom_quit_are_one_shot},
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
        {"all v5 Sym printed symbols", sym_full_v5_layout},
        {"Sym release and repeat capture", sym_release_repeat_capture},
        {"Sym modifiers and USB isolation", sym_modifiers_and_usb_isolation},
        {"Sym libvterm output bytes", sym_vterm_output_bytes},
        {"all standard keys", all_standard_keys},
        {"initial snapshot quarantine", snapshots_quarantine_and_modifiers},
        {"SYN_DROPPED resync", syn_dropped_resync_no_ghosts},
        {"scan consumption", scan_consumption_and_routing},
        {"invalid events and callback mutation", malformed_and_callback_reentrancy},
        {"Esc hold exact boundaries and one-shot", escape_hold_exact_boundaries},
        {"Esc hold short/cancel/rearm", escape_hold_short_and_cancel_rearm},
        {"Esc hold duplicate/repeat/orphan", escape_hold_repeat_duplicate_and_orphan},
        {"modified Esc never arms", escape_hold_modified_never_arms},
        {"Esc hold mid-modifier route capture", escape_hold_modifier_mid_hold_capture},
        {"Esc held-at-open quarantine", escape_hold_snapshot_quarantine},
        {"Esc SYN_DROPPED/resync cancellation", escape_hold_dropped_and_resync_cancel},
        {"Esc clear/profile cancellation", escape_hold_clear_and_profile_cancel},
        {"Esc monotonic/overflow safety", escape_hold_monotonic_and_overflow_safe},
        {"Esc callback cancellation and shared timer", escape_hold_callback_cancellation_no_stale_quit},
        {"help physical capture and unchanged Sym+H", help_physical_capture_and_sym_unchanged},
        {"modal preexisting hold quarantine", modal_quarantines_preexisting_holds},
        {"modal new holds and logical modifiers", modal_new_holds_and_modifier_tracking},
        {"modal reentrant Fn+H edge ownership", modal_help_close_is_reentrant_and_one_shot},
        {"modal Esc close preserves long hold", modal_plain_escape_closes_but_keeps_hold},
        {"modal Esc/Fn+Esc/hold and repeat ownership", modal_escape_quit_and_repeat_ownership},
        {"evdev failure cleanup", evdev_failure_and_cleanup_without_devices},
        {"ordinary text fallback timing and release", ordinary_text_fallback_timing_and_release},
        {"ordinary repeat single owner and no catch-up", ordinary_repeat_single_owner_and_no_catchup},
        {"ordinary special/keypad fallback", ordinary_special_and_keypad_fallback},
        {"terminal fallback captured layers and live modifiers", terminal_fallback_captured_layers_and_live_modifiers},
        {"ordinary fallback quarantine and release", ordinary_fallback_quarantine_and_release},
        {"ordinary fallback callback cancellation and exclusions", ordinary_fallback_callback_cancellation_and_exclusions}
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
