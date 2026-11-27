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
private:
    TerminalModel& model_;
    Viewport& viewport_;
};
} // namespace terminal
