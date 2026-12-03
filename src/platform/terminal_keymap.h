#pragma once

#include "terminal_input.h"
#include "escape_hold.h"

#include <array>
#include <cstdint>
#include <linux/input.h>
#include <vector>

namespace terminal {

// Pure translator: no fd, ioctl, LVGL, SDL, or libvterm runtime calls.
// Cardputer profile understands the public v5 driver: KEY_DVD = logical Fn,
// KEY_CD = logical Sym, and MSC_SCAN = row*16+column. These are NOT physical
// modifier states: the driver implements hold/oneshot/lock itself.
// Conventional profile treats neither KEY_DVD nor KEY_CD as a modifier.
// Ordinary text is ASCII US (Shift XOR Caps for letters). Cardputer Sym
// payloads use a v5-specific evdev-code/scan-to-printed-symbol table, not their
// generic Linux names. Capture the decoded glyph on keydown for repeats after
// Sym release. USB profiles retain normal US semantics. No XKB/IME/compose.
class TerminalKeymap {
public:
    explicit TerminalKeymap(InputCallback callback = {}, bool cardputer = true);
    void set_callback(InputCallback callback);
    void set_cardputer(bool cardputer);
    // Gate normal input while help is visible. Safe from an input callback;
    // does not cancel EscapeHold or reactivate keys when the gate closes.
    void set_modal(bool modal);

    // now_ms must use one monotonic clock for process() and advance(). Test
    // code can supply a synthetic clock. MSC_SCAN is consumed by the next KEY
    // event only (never carried past SYN_REPORT). Out-of-order times clamp.
    void process(const input_event& event, std::uint64_t now_ms);
    void advance(std::uint64_t now_ms);
    void set_repeat_timing(std::uint64_t delay_ms, std::uint64_t period_ms);

    // Snapshot from EVIOCGKEY and (when supported) EVIOCGLED. Initializes
    // modifiers, caps, sym without emitting input. Ordinary keys already held
    // at open/resync are quarantined until released, preventing phantom local
    // actions/repeats. Use after needs_resync() at SYN_REPORT after SYN_DROPPED.
    void synchronize(const std::vector<unsigned int>& pressed_keys,
                     bool caps_lock = false, bool num_lock = false);
    void clear();
    bool needs_resync() const;
    bool fn_active() const;
    bool sym_active() const;
    bool caps_lock() const;
    VTermModifier modifiers() const;

private:
    enum class RepeatSource { Undecided, Kernel, Timer };
    struct Press {
        bool down = false;
        bool quarantined = false;
        bool local = false;
        bool repeatable = false; // recognized non-Esc terminal payload or local pan
        bool escape_hold = false;
        LocalAction action = LocalAction::ToggleFollow;
        unsigned int terminal_code = KEY_RESERVED;
        char symbol = 0;
        int scan = -1;
        RepeatSource repeat_source = RepeatSource::Undecided;
        std::uint64_t next_repeat = 0;
    };

    void emit(const TerminalInputEvent& event);
    void emit_press(const Press& press);
    bool is_modifier(unsigned int code) const;
    bool local_action(unsigned int code, int scan, LocalAction& action) const;
    unsigned int terminal_code(unsigned int code, int scan) const;
    std::uint64_t update_time(std::uint64_t now_ms);

    InputCallback callback_;
    bool cardputer_ = true;
    bool modal_ = false;
    std::array<Press, KEY_CNT> presses_{};
    bool caps_ = false;
    bool num_ = false;
    int pending_scan_ = -1;
    bool dropping_ = false;
    bool needs_resync_ = false;
    std::uint64_t now_ = 0;
    std::uint64_t repeat_delay_ = 450;
    std::uint64_t repeat_period_ = 60;
    EscapeHold escape_hold_;
};

} // namespace terminal
