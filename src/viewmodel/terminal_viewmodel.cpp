#include "terminal_viewmodel.h"
#include <algorithm>

namespace terminal {
bool TerminalViewModel::handle(const TerminalInputEvent& event) {
    if (event.kind == TerminalInputEvent::Kind::QuitHold) {
        quit_hold_elapsed_ms_ = std::min<std::uint32_t>(event.hold_elapsed_ms, 3000);
    } else if (event.kind == TerminalInputEvent::Kind::Local) {
        switch (event.action) {
            case LocalAction::ToggleFollow: viewport_.toggle_follow(); break;
            case LocalAction::PanUp: viewport_.pan(0, -1); break;
            case LocalAction::PanLeft: viewport_.pan(-1, 0); break;
            case LocalAction::PanDown: viewport_.pan(0, 1); break;
            case LocalAction::PanRight: viewport_.pan(1, 0); break;
            case LocalAction::ZoomIn: viewport_.set_mode(ViewportMode::Large40x12); break;
            case LocalAction::ZoomOut: viewport_.set_mode(ViewportMode::Compact53x16); break;
            case LocalAction::Quit: return true;
        }
        update_follow();
    } else if (event.kind == TerminalInputEvent::Kind::Key) {
        model_.send_key(event.key, event.modifiers);
    } else if (event.kind == TerminalInputEvent::Kind::Text) {
        model_.send_text(event.text, event.modifiers);
    }
    return false;
}
void TerminalViewModel::update_follow() {
    const auto cursor = model_.cursor();
    viewport_.follow_cursor(cursor.col, cursor.row, model_.cursor_visible());
}
} // namespace terminal
