#pragma once
#include "terminal_model.h"
#include "terminal_viewport.h"
#include "terminal_input.h"

namespace terminal {
class TerminalViewModel {
public:
    TerminalViewModel(TerminalModel& model, Viewport& viewport) : model_(model), viewport_(viewport) {}
    bool handle(const TerminalInputEvent& event); // true requests application shutdown
    void update_follow();
    bool help_visible() const { return help_visible_; }
    std::uint32_t quit_hold_elapsed_ms() const { return quit_hold_elapsed_ms_; }
private:
    TerminalModel& model_;
    Viewport& viewport_;
    bool help_visible_ = false;
    std::uint32_t quit_hold_elapsed_ms_ = 0;
};
} // namespace terminal
