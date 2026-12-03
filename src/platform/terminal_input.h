#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vterm.h>

namespace terminal {

enum class LocalAction {
    ToggleFollow, PanUp, PanLeft, PanDown, PanRight, ZoomIn, ZoomOut, Quit,
    ToggleHelp,
    JumpTop, JumpLeft, JumpBottom, JumpRight
};

struct TerminalInputEvent {
    enum class Kind { Local, Key, Text, QuitHold };
    Kind kind = Kind::Key;
    LocalAction action = LocalAction::ToggleFollow;
    VTermKey key = VTERM_KEY_NONE;
    VTermModifier modifiers = VTERM_MOD_NONE;
    std::string text;
    // Absolute elapsed time from the original plain Esc down. Visible from
    // 1000ms, capped at 3000ms; zero cancels previously visible progress.
    std::uint32_t hold_elapsed_ms = 0;
};

using InputCallback = std::function<void(const TerminalInputEvent&)>;

// Single-threaded, nonblocking raw evdev input. No SDL or LVGL dependency.
// Empty device selects only a recognized Cardputer/TCA8418 internal keyboard;
// an explicit path also permits a conventional US-layout USB keyboard.
// Grab is required by default; grab=false is an explicit degraded mode that
// cannot prevent another process from reacting to media/brightness events.
class TerminalEvdevInput {
public:
    TerminalEvdevInput();
    ~TerminalEvdevInput();
    TerminalEvdevInput(const TerminalEvdevInput&) = delete;
    TerminalEvdevInput& operator=(const TerminalEvdevInput&) = delete;

    bool open(const std::string& device, InputCallback callback,
              std::string& error, bool grab = true);
    void poll();
    // Call synchronously after the VM handles an event that may change help.
    // Captured normal keys stay suppressed until released; Esc hold survives.
    void set_modal(bool modal);
    void close();
    bool active() const;
    std::string device_name() const;
    // Also reports asynchronous read/disconnect/resynchronization failures.
    std::string last_error() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace terminal
