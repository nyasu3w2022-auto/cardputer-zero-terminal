#include "terminal_keymap.h"

#include <algorithm>
#include <utility>

namespace terminal {
namespace {

bool is_pan(LocalAction action) {
    return action == LocalAction::PanUp || action == LocalAction::PanLeft ||
           action == LocalAction::PanDown || action == LocalAction::PanRight;
}

// The v5 Sym layer deliberately uses spare evdev codes; their Linux names
// (NumLock, Japanese conversion, numeric keypad, etc.) are NOT their legends.
// Pair the published DTS's layer-1 codes with the template's printed layout.
// Never apply this translation to a conventional USB keyboard profile.
char cardputer_symbol(unsigned int code, int scan, bool sym_active) {
    struct Symbol { int scan; unsigned int base, translated; char text; };
    static constexpr Symbol symbols[] = {
        {0x44, KEY_1, KEY_LEFTBRACE, '!'}, {0x00, KEY_2, KEY_RIGHTBRACE, '@'},
        {0x01, KEY_3, KEY_SEMICOLON, '#'}, {0x02, KEY_4, KEY_APOSTROPHE, '$'},
        {0x03, KEY_5, KEY_GRAVE, '%'}, {0x04, KEY_6, KEY_BACKSLASH, '^'},
        {0x05, KEY_7, KEY_COMMA, '&'}, {0x06, KEY_8, KEY_DOT, '*'},
        {0x07, KEY_9, KEY_SLASH, '('}, {0x08, KEY_0, KEY_MUHENKAN, ')'},
        {0x10, KEY_Q, KEY_KPASTERISK, '~'}, {0x11, KEY_W, KEY_NUMLOCK, '`'},
        {0x12, KEY_E, KEY_SCROLLLOCK, '_'}, {0x13, KEY_R, KEY_KP7, '-'},
        {0x14, KEY_T, KEY_KP8, '+'}, {0x15, KEY_Y, KEY_KP9, '='},
        {0x16, KEY_U, KEY_KPMINUS, '['}, {0x17, KEY_I, KEY_KP4, ']'},
        {0x18, KEY_O, KEY_KP5, '{'}, {0x19, KEY_P, KEY_KP6, '}'},
        {0x20, KEY_A, KEY_KP1, ';'}, {0x21, KEY_S, KEY_KP2, ':'},
        {0x22, KEY_D, KEY_KP3, '\''}, {0x24, KEY_G, KEY_KP0, '"'},
        {0x25, KEY_H, KEY_KPDOT, '<'}, {0x26, KEY_J, KEY_ZENKAKUHANKAKU, '>'},
        {0x27, KEY_K, KEY_102ND, '\\'}, {0x28, KEY_L, KEY_RO, '|'},
        {0x35, KEY_V, KEY_KATAKANA, ','}, {0x36, KEY_B, KEY_HIRAGANA, '.'},
        {0x37, KEY_N, KEY_HENKAN, '/'}, {0x38, KEY_M, KEY_KATAKANAHIRAGANA, '?'}
    };
    for (const auto& symbol : symbols) {
        if (scan >= 0 && scan != symbol.scan) continue;
        // Translated codes are evidence of Sym even after oneshot/lock changes.
        // The raw-code fallback requires logical Sym and a matching position.
        if (code == symbol.translated || (sym_active && code == symbol.base))
            return symbol.text;
    }
    return 0;
}

// Convert only known v5 physical matrix positions. Never apply to USB scans.
unsigned int physical_letter(int scan) {
    switch (scan) {
    case 0x10: return KEY_Q;
    case 0x11: return KEY_W;
    case 0x16: return KEY_U;
    case 0x17: return KEY_I;
    case 0x20: return KEY_A;
    case 0x21: return KEY_S;
    case 0x22: return KEY_D;
    case 0x23: return KEY_F;
    case 0x25: return KEY_H;
    case 0x32: return KEY_Z;
    case 0x33: return KEY_X;
    case 0x34: return KEY_C;
    case 0x40: return KEY_ESC;
    default: return KEY_RESERVED;
    }
}

VTermKey special_key(unsigned int code) {
    if (code >= KEY_F1 && code <= KEY_F10)
        return static_cast<VTermKey>(VTERM_KEY_FUNCTION(1 + code - KEY_F1));
    if (code == KEY_F11) return static_cast<VTermKey>(VTERM_KEY_FUNCTION(11));
    if (code == KEY_F12) return static_cast<VTermKey>(VTERM_KEY_FUNCTION(12));
    switch (code) {
    case KEY_ENTER: return VTERM_KEY_ENTER;
    case KEY_TAB: return VTERM_KEY_TAB;
    case KEY_BACKSPACE: return VTERM_KEY_BACKSPACE;
    case KEY_ESC: return VTERM_KEY_ESCAPE;
    case KEY_UP: return VTERM_KEY_UP;
    case KEY_DOWN: return VTERM_KEY_DOWN;
    case KEY_LEFT: return VTERM_KEY_LEFT;
    case KEY_RIGHT: return VTERM_KEY_RIGHT;
    case KEY_HOME: return VTERM_KEY_HOME;
    case KEY_END: return VTERM_KEY_END;
    case KEY_PAGEUP: return VTERM_KEY_PAGEUP;
    case KEY_PAGEDOWN: return VTERM_KEY_PAGEDOWN;
    case KEY_INSERT: return VTERM_KEY_INS;
    case KEY_DELETE: return VTERM_KEY_DEL;
    default: return VTERM_KEY_NONE;
    }
}

VTermKey keypad_key(unsigned int code) {
    switch (code) {
    case KEY_KP0: return VTERM_KEY_KP_0;
    case KEY_KP1: return VTERM_KEY_KP_1;
    case KEY_KP2: return VTERM_KEY_KP_2;
    case KEY_KP3: return VTERM_KEY_KP_3;
    case KEY_KP4: return VTERM_KEY_KP_4;
    case KEY_KP5: return VTERM_KEY_KP_5;
    case KEY_KP6: return VTERM_KEY_KP_6;
    case KEY_KP7: return VTERM_KEY_KP_7;
    case KEY_KP8: return VTERM_KEY_KP_8;
    case KEY_KP9: return VTERM_KEY_KP_9;
    case KEY_KPASTERISK: return VTERM_KEY_KP_MULT;
    case KEY_KPPLUS: return VTERM_KEY_KP_PLUS;
    case KEY_KPMINUS: return VTERM_KEY_KP_MINUS;
    case KEY_KPDOT: return VTERM_KEY_KP_PERIOD;
    case KEY_KPCOMMA: return VTERM_KEY_KP_COMMA;
    case KEY_KPSLASH: return VTERM_KEY_KP_DIVIDE;
    case KEY_KPENTER: return VTERM_KEY_KP_ENTER;
    case KEY_KPEQUAL: return VTERM_KEY_KP_EQUAL;
    default: return VTERM_KEY_NONE;
    }
}

char ascii_us(unsigned int code, bool shift, bool caps) {
    struct Letter { unsigned int key; char ch; };
    static constexpr Letter letters[] = {
        {KEY_A, 'a'}, {KEY_B, 'b'}, {KEY_C, 'c'}, {KEY_D, 'd'},
        {KEY_E, 'e'}, {KEY_F, 'f'}, {KEY_G, 'g'}, {KEY_H, 'h'},
        {KEY_I, 'i'}, {KEY_J, 'j'}, {KEY_K, 'k'}, {KEY_L, 'l'},
        {KEY_M, 'm'}, {KEY_N, 'n'}, {KEY_O, 'o'}, {KEY_P, 'p'},
        {KEY_Q, 'q'}, {KEY_R, 'r'}, {KEY_S, 's'}, {KEY_T, 't'},
        {KEY_U, 'u'}, {KEY_V, 'v'}, {KEY_W, 'w'}, {KEY_X, 'x'},
        {KEY_Y, 'y'}, {KEY_Z, 'z'}
    };
    for (const auto& item : letters)
        if (item.key == code)
            return shift != caps ? static_cast<char>(item.ch - 'a' + 'A') : item.ch;
    if (code >= KEY_1 && code <= KEY_0) {
        static constexpr char plain[] = "1234567890";
        static constexpr char shifted[] = "!@#$%^&*()";
        return (shift ? shifted : plain)[code - KEY_1];
    }
    switch (code) {
    case KEY_SPACE: return ' ';
    case KEY_MINUS: return shift ? '_' : '-';
    case KEY_EQUAL: return shift ? '+' : '=';
    case KEY_LEFTBRACE: return shift ? '{' : '[';
    case KEY_RIGHTBRACE: return shift ? '}' : ']';
    case KEY_SEMICOLON: return shift ? ':' : ';';
    case KEY_APOSTROPHE: return shift ? '"' : '\'';
    case KEY_GRAVE: return shift ? '~' : '`';
    case KEY_BACKSLASH: case KEY_102ND: return shift ? '|' : '\\';
    case KEY_COMMA: return shift ? '<' : ',';
    case KEY_DOT: return shift ? '>' : '.';
    case KEY_SLASH: return shift ? '?' : '/';
    // Cardputer Sym keypad codes are printable symbols/numbers, not an
    // actual hardware numeric keypad. Shift does not reinterpret KP digits.
    case KEY_KP0: return '0'; case KEY_KP1: return '1';
    case KEY_KP2: return '2'; case KEY_KP3: return '3';
    case KEY_KP4: return '4'; case KEY_KP5: return '5';
    case KEY_KP6: return '6'; case KEY_KP7: return '7';
    case KEY_KP8: return '8'; case KEY_KP9: return '9';
    case KEY_KPASTERISK: return '*'; case KEY_KPPLUS: return '+';
    case KEY_KPMINUS: return '-'; case KEY_KPDOT: return '.';
    case KEY_KPCOMMA: return ','; case KEY_KPSLASH: return '/';
    case KEY_KPEQUAL: return '=';
    default: return 0;
    }
}

} // namespace

TerminalKeymap::TerminalKeymap(InputCallback callback, bool cardputer)
    : callback_(std::move(callback)), cardputer_(cardputer) {}

void TerminalKeymap::set_callback(InputCallback callback) {
    escape_hold_.cancel(callback_);
    callback_ = std::move(callback);
}

void TerminalKeymap::set_cardputer(bool cardputer) {
    clear();
    cardputer_ = cardputer;
}

void TerminalKeymap::set_modal(bool modal) {
    modal_ = modal;
    if (!modal) return;
    // Preserve physical/logical modifiers, but transfer every current payload
    // hold to the overlay until release. The independent Esc timer keeps
    // running, including when its down synchronously closes the overlay.
    for (unsigned int code = 0; code < KEY_CNT; ++code) {
        auto& press = presses_[code];
        if (press.down && (!is_modifier(code) || press.symbol))
            press.quarantined = true;
    }
}

void TerminalKeymap::clear() {
    presses_ = {};
    caps_ = num_ = false;
    pending_scan_ = -1;
    dropping_ = needs_resync_ = false;
    now_ = 0;
    escape_hold_.cancel(callback_);
}

void TerminalKeymap::synchronize(const std::vector<unsigned int>& keys,
                                 bool caps_lock, bool num_lock) {
    clear();
    caps_ = caps_lock;
    num_ = num_lock;
    for (const auto code : keys) {
        if (code >= KEY_CNT) continue;
        presses_[code].down = true;
        presses_[code].quarantined = true;
    }
}

void TerminalKeymap::set_repeat_timing(std::uint64_t delay, std::uint64_t period) {
    repeat_delay_ = std::max<std::uint64_t>(delay, 1);
    repeat_period_ = std::max<std::uint64_t>(period, 1);
}

bool TerminalKeymap::needs_resync() const { return needs_resync_; }
bool TerminalKeymap::fn_active() const { return cardputer_ && presses_[KEY_DVD].down; }
bool TerminalKeymap::sym_active() const { return cardputer_ && presses_[KEY_CD].down; }
bool TerminalKeymap::caps_lock() const { return caps_; }

VTermModifier TerminalKeymap::modifiers() const {
    int result = VTERM_MOD_NONE;
    if (presses_[KEY_LEFTSHIFT].down || presses_[KEY_RIGHTSHIFT].down)
        result |= VTERM_MOD_SHIFT;
    if (presses_[KEY_LEFTCTRL].down || presses_[KEY_RIGHTCTRL].down)
        result |= VTERM_MOD_CTRL;
    if (presses_[KEY_LEFTALT].down || presses_[KEY_RIGHTALT].down)
        result |= VTERM_MOD_ALT;
    return static_cast<VTermModifier>(result);
}

bool TerminalKeymap::is_modifier(unsigned int code) const {
    switch (code) {
    case KEY_LEFTSHIFT: case KEY_RIGHTSHIFT:
    case KEY_LEFTCTRL: case KEY_RIGHTCTRL:
    case KEY_LEFTALT: case KEY_RIGHTALT:
    case KEY_LEFTMETA: case KEY_RIGHTMETA:
    case KEY_CAPSLOCK: case KEY_NUMLOCK: case KEY_SCROLLLOCK:
        return true;
    case KEY_DVD: case KEY_CD: return cardputer_;
    default: return false;
    }
}

bool TerminalKeymap::local_action(unsigned int code, int scan,
                                  LocalAction& action) const {
    if (!fn_active()) return false;
    const auto physical = physical_letter(scan);
    // Sym and Fn layers are mutually exclusive in the public driver. Require
    // logical Fn even for media codes; plain USB media keys never pan/quit.
    if (physical != KEY_RESERVED) code = physical;
    // Capture the logical Shift layer at keydown (including driver Shift lock),
    // never CapsLock. Jumps are deliberately absent from is_pan(), so the
    // captured action remains a press-only edge even after modifiers change.
    const bool shift = (modifiers() & VTERM_MOD_SHIFT) != 0;
    switch (code) {
    case KEY_Q: case KEY_PLAYPAUSE: action = LocalAction::ToggleFollow; return true;
    case KEY_W: case KEY_PREVIOUSSONG:
        action = shift ? LocalAction::JumpTop : LocalAction::PanUp; return true;
    case KEY_A: case KEY_MUTE:
        action = shift ? LocalAction::JumpLeft : LocalAction::PanLeft; return true;
    case KEY_S: case KEY_VOLUMEDOWN:
        action = shift ? LocalAction::JumpBottom : LocalAction::PanDown; return true;
    case KEY_D: case KEY_VOLUMEUP:
        action = shift ? LocalAction::JumpRight : LocalAction::PanRight; return true;
    case KEY_I: case KEY_BRIGHTNESSUP: action = LocalAction::ZoomIn; return true;
    case KEY_U: case KEY_BRIGHTNESSDOWN: action = LocalAction::ZoomOut; return true;
    case KEY_H: case KEY_HELP: action = LocalAction::ToggleHelp; return true;
    case KEY_ESC: action = LocalAction::Quit; return true;
    default: return false;
    }
}

unsigned int TerminalKeymap::terminal_code(unsigned int code, int scan) const {
    if (!fn_active()) return code;
    // The normal driver already transforms these; also support a scan-bearing
    // driver that supplies ordinary letters while reporting logical Fn.
    const auto physical = physical_letter(scan);
    if (physical != KEY_RESERVED) code = physical;
    switch (code) {
    case KEY_F: return KEY_UP;
    case KEY_Z: return KEY_LEFT;
    case KEY_X: return KEY_DOWN;
    case KEY_C: return KEY_RIGHT;
    default: return code;
    }
}

void TerminalKeymap::emit(const TerminalInputEvent& event) {
    // Copy permits a callback to call close()/set_callback() safely.
    const auto callback = callback_;
    if (callback) callback(event);
}

void TerminalKeymap::emit_press(const Press& press) {
    TerminalInputEvent event;
    if (press.local) {
        event.kind = TerminalInputEvent::Kind::Local;
        event.action = press.action;
        emit(event);
        return;
    }
    event.modifiers = modifiers();
    if (press.symbol) {
        // A Sym glyph is already a complete character, not an unshifted US key.
        // Keep terminal Ctrl/Alt, but don't shift the glyph a second time.
        event.modifiers = static_cast<VTermModifier>(event.modifiers & ~VTERM_MOD_SHIFT);
        event.kind = TerminalInputEvent::Kind::Text;
        event.text.assign(1, press.symbol);
        emit(event);
        return;
    }
    event.key = special_key(press.terminal_code);
    if (event.key == VTERM_KEY_NONE && !cardputer_)
        event.key = keypad_key(press.terminal_code);
    if (event.key != VTERM_KEY_NONE) {
        event.kind = TerminalInputEvent::Kind::Key;
        emit(event);
        return;
    }
    const bool shift = (event.modifiers & VTERM_MOD_SHIFT) != 0;
    char ch = ascii_us(press.terminal_code, shift, caps_);
    // libvterm represents Ctrl+lowercase letters as legacy control bytes.
    // Caps/Shift must not turn Ctrl+C into uppercase CSI-u instead of ETX.
    if ((event.modifiers & VTERM_MOD_CTRL) && ch >= 'A' && ch <= 'Z')
        ch = static_cast<char>(ch - 'A' + 'a');
    if (ch == 0) return;
    event.kind = TerminalInputEvent::Kind::Text;
    event.text.assign(1, ch);
    emit(event);
}

std::uint64_t TerminalKeymap::update_time(std::uint64_t now_ms) {
    now_ = std::max(now_, now_ms);
    return now_;
}

void TerminalKeymap::process(const input_event& event, std::uint64_t now_ms) {
    const auto now = update_time(now_ms);
    if (event.type == EV_SYN && event.code == SYN_DROPPED) {
        // The remainder of this frame and all intervening frames are invalid.
        // No repeats or actions may be emitted until the caller snapshots.
        clear();
        now_ = now;
        dropping_ = true;
        return;
    }
    if (dropping_) {
        if (event.type == EV_SYN && event.code == SYN_REPORT) {
            dropping_ = false;
            needs_resync_ = true;
        }
        return;
    }
    if (needs_resync_) return;
    if (event.type == EV_SYN && event.code == SYN_REPORT) {
        pending_scan_ = -1;
        return;
    }
    if (event.type == EV_MSC && event.code == MSC_SCAN) {
        pending_scan_ = cardputer_ ? event.value : -1;
        return;
    }
    if (event.type == EV_LED) {
        if (event.code == LED_CAPSL) caps_ = event.value != 0;
        if (event.code == LED_NUML) num_ = event.value != 0;
        return;
    }
    if (event.type != EV_KEY) return;
    const int scan = pending_scan_;
    pending_scan_ = -1;
    if (event.code >= KEY_CNT || event.value < 0 || event.value > 2) return;
    unsigned int captured_code = event.code;
    // Public v5 saves the translated code until release, but a scan-bearing
    // variant may change the released/repeated code when Fn changes. Match
    // the original physical key first; never leave its pan timer latched.
    if (cardputer_ && scan >= 0 && event.value != 1) {
        for (unsigned int code = 0; code < KEY_CNT; ++code) {
            if (presses_[code].down && presses_[code].scan == scan) {
                captured_code = code;
                break;
            }
        }
    }
    auto& press = presses_[captured_code];
    if (event.value == 0) {
        const bool escape = press.escape_hold;
        press = {};
        if (escape) escape_hold_.cancel(callback_);
        return;
    }
    if (event.value == 2) {
        // A repeat without the matching down is stale/lost input, not a new
        // shortcut. Quarantined keys stay inert until a complete release.
        if (!press.down || press.quarantined || (is_modifier(captured_code) && !press.symbol)) return;
        if (press.escape_hold && escape_hold_.held()) return;
        if (press.local && !press.repeatable) return;
        if (press.repeatable) {
            if (press.repeat_source == RepeatSource::Timer) return;
            press.repeat_source = RepeatSource::Kernel;
        }
        emit_press(press);
        return;
    }
    if (press.down) return; // Duplicate value=1 is not a fresh press.
    press.down = true;
    press.scan = scan;
    press.symbol = cardputer_ ? cardputer_symbol(event.code, scan, sym_active()) : 0;
    if (is_modifier(event.code) && !press.symbol) {
        // NumLock/ScrollLock Sym payloads must reach the text route above,
        // not become locks. Actual logical Shift/Fn/Sym remain modifiers.
        if (event.code == KEY_CAPSLOCK) caps_ = !caps_;
        if (event.code == KEY_NUMLOCK && !cardputer_) num_ = !num_;
        escape_hold_.cancel(callback_);
        return;
    }
    press.local = !press.symbol && local_action(event.code, scan, press.action);
    press.terminal_code = terminal_code(event.code, scan);
    // Internal keyboards may supply only down/up, without kernel repeats.
    // Apply the same single-owner fallback used by pans to terminal payloads.
    // Esc keeps its separate hold policy; modifiers and unknown codes do not repeat.
    press.repeatable = press.local ? is_pan(press.action) :
        press.terminal_code != KEY_ESC &&
        (press.symbol || special_key(press.terminal_code) != VTERM_KEY_NONE ||
         (!cardputer_ && keypad_key(press.terminal_code) != VTERM_KEY_NONE) ||
         ascii_us(press.terminal_code, false, false) != 0);
    press.next_repeat = now + repeat_delay_;
    press.escape_hold = !press.local && !press.symbol && press.terminal_code == KEY_ESC &&
        modifiers() == VTERM_MOD_NONE && !fn_active() && !sym_active() &&
        !presses_[KEY_LEFTMETA].down && !presses_[KEY_RIGHTMETA].down;
    if (modal_) {
        // Capture ownership before the callback can reentrantly close help.
        // Only help/quit shortcuts and the first plain Esc reach the VM.
        press.quarantined = true;
        const bool allowed = press.escape_hold || (press.local &&
            (press.action == LocalAction::ToggleHelp || press.action == LocalAction::Quit));
        if (!allowed) return;
    }
    if (press.escape_hold) escape_hold_.arm(now);
    emit_press(press);
}

void TerminalKeymap::advance(std::uint64_t now_ms) {
    const auto now = update_time(now_ms);
    if (dropping_ || needs_resync_) return;
    escape_hold_.advance(now, callback_);
    for (auto& press : presses_) {
        if (!press.down || press.quarantined || !press.repeatable ||
            press.repeat_source == RepeatSource::Kernel || now < press.next_repeat)
            continue;
        // Once timer won this hold, ignore kernel value=2 for that hold. Once
        // kernel won, never run this timer. This avoids phase-offset double
        // repeats even when kernel starts late. Emit at most once/poll (no
        // burst/catch-up after suspend or a stalled UI).
        press.repeat_source = RepeatSource::Timer;
        press.next_repeat = now + repeat_period_;
        emit_press(press);
    }
}

} // namespace terminal
