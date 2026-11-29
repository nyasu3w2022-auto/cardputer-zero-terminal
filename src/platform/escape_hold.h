#pragma once

#include "terminal_input.h"

#include <algorithm>
#include <chrono>
#include <cstdint>

namespace terminal {

// Input routes own the matching down/up and quarantine rules. This timer never
// creates a press from a repeat, and retains held() after completion to suppress
// terminal Escape repeats until release. All callbacks run after state updates.
class EscapeHold {
public:
    static constexpr std::uint32_t kVisibleMs = 1000;
    static constexpr std::uint32_t kQuitMs = 3000;

    static std::uint64_t clock_ms() {
        return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
    }

    void arm(std::uint64_t now_ms) {
        if (held_) return;
        ++generation_;
        held_ = true;
        visible_ = fired_ = false;
        started_ = now_ = now_ms;
        last_elapsed_ = 0;
    }

    bool held() const { return held_; }

    // Reset before notifying: close/clear from a callback cannot recurse or quit.
    void cancel(InputCallback callback) {
        const bool was_visible = visible_;
        ++generation_;
        held_ = visible_ = fired_ = false;
        started_ = now_ = 0;
        last_elapsed_ = 0;
        if (was_visible && callback) callback(progress(0));
    }

    void advance(std::uint64_t now_ms, InputCallback callback) {
        if (!held_ || fired_) return;
        now_ = std::max(now_, now_ms);
        const auto elapsed = static_cast<std::uint32_t>(
            std::min<std::uint64_t>(now_ - started_, kQuitMs));
        if (elapsed < kVisibleMs || elapsed == last_elapsed_) return;
        last_elapsed_ = elapsed;
        visible_ = true;
        fired_ = elapsed == kQuitMs;
        const auto generation = generation_;
        if (callback) callback(progress(elapsed));
        // A progress callback may close/cancel/rearm this input. Never follow
        // such a cancellation with a stale Quit action.
        if (elapsed == kQuitMs && held_ && fired_ && generation_ == generation && callback) {
            TerminalInputEvent event;
            event.kind = TerminalInputEvent::Kind::Local;
            event.action = LocalAction::Quit;
            callback(event);
        }
    }

private:
    static TerminalInputEvent progress(std::uint32_t elapsed) {
        TerminalInputEvent event;
        event.kind = TerminalInputEvent::Kind::QuitHold;
        event.hold_elapsed_ms = elapsed;
        return event;
    }

    bool held_ = false;
    bool visible_ = false;
    bool fired_ = false;
    std::uint64_t started_ = 0;
    std::uint64_t now_ = 0;
    std::uint64_t generation_ = 0;
    std::uint32_t last_elapsed_ = 0;
};

} // namespace terminal
