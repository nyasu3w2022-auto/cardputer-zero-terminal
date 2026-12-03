#include "terminal_viewmodel.h"
#include <algorithm>

namespace terminal {
bool TerminalViewModel::handle(const TerminalInputEvent& event) {
    if (event.kind == TerminalInputEvent::Kind::QuitHold) {
        // Keep the backend's absolute hold progress, even while help is open.
        quit_hold_elapsed_ms_ = std::min<std::uint32_t>(event.hold_elapsed_ms, 3000);
        return false;
    }
    if (event.kind == TerminalInputEvent::Kind::Local && event.action == LocalAction::Quit)
        return true;
    if (event.kind == TerminalInputEvent::Kind::Local && event.action == LocalAction::ToggleHelp) {
        help_visible_ = !help_visible_;
        return false;
    }
    if (help_visible_) {
        if (event.kind == TerminalInputEvent::Kind::Key && event.key == VTERM_KEY_ESCAPE &&
            event.modifiers == VTERM_MOD_NONE)
            help_visible_ = false;
        // Closing help must not reset Esc hold: the same press can still quit.
        return false;
    }
    if (event.kind == TerminalInputEvent::Kind::Local) {
        switch (event.action) {
            case LocalAction::ToggleFollow: viewport_.toggle_follow(); break;
            case LocalAction::PanUp: viewport_.pan(0, -1); break;
            case LocalAction::PanLeft: viewport_.pan(-1, 0); break;
            case LocalAction::PanDown: viewport_.pan(0, 1); break;
            case LocalAction::PanRight: viewport_.pan(1, 0); break;
            case LocalAction::JumpTop: viewport_.jump_to_edge(ViewportEdge::Top); break;
            case LocalAction::JumpLeft: viewport_.jump_to_edge(ViewportEdge::Left); break;
            case LocalAction::JumpBottom: viewport_.jump_to_edge(ViewportEdge::Bottom); break;
            case LocalAction::JumpRight: viewport_.jump_to_edge(ViewportEdge::Right); break;
            case LocalAction::ZoomIn: viewport_.zoom_in(); break;
            case LocalAction::ZoomOut: viewport_.zoom_out(); break;
            case LocalAction::ToggleHelp: // Handled before modal input filtering.
            case LocalAction::Quit: break;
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
