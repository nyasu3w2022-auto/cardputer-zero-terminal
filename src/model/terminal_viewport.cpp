#include "terminal_viewport.h"
#include "terminal_model.h"

#include <algorithm>
#include <cstdint>

namespace terminal {

int Viewport::x() const { return x_; }
int Viewport::y() const { return y_; }
int Viewport::columns() const {
    if (mode_ == ViewportMode::Overview80x25) return 80;
    return mode_ == ViewportMode::Compact53x16 ? 53 : 40;
}
int Viewport::rows() const {
    if (mode_ == ViewportMode::Overview80x25) return 25;
    return mode_ == ViewportMode::Compact53x16 ? 16 : 12;
}
int Viewport::cell_width() const {
    if (mode_ == ViewportMode::Overview80x25) return 4;
    return mode_ == ViewportMode::Compact53x16 ? 6 : 8;
}
int Viewport::cell_height() const {
    if (mode_ == ViewportMode::Overview80x25) return 6;
    return mode_ == ViewportMode::Compact53x16 ? 10 : 13;
}
bool Viewport::following() const { return following_; }
ViewportMode Viewport::mode() const { return mode_; }
void Viewport::toggle_follow() { following_ = !following_; }

void Viewport::set_mode(ViewportMode mode) {
    if (mode_ != ViewportMode::Overview80x25 && mode == ViewportMode::Overview80x25) {
        saved_x_ = x_;
        saved_y_ = y_;
    } else if (mode_ == ViewportMode::Overview80x25 && mode != ViewportMode::Overview80x25 && !following_) {
        x_ = saved_x_;
        y_ = saved_y_;
    }
    mode_ = mode;
    clamp();
}

void Viewport::zoom_in() {
    if (mode_ == ViewportMode::Overview80x25) set_mode(ViewportMode::Compact53x16);
    else if (mode_ == ViewportMode::Compact53x16) set_mode(ViewportMode::Large40x12);
}

void Viewport::zoom_out() {
    if (mode_ == ViewportMode::Large40x12) set_mode(ViewportMode::Compact53x16);
    else if (mode_ == ViewportMode::Compact53x16) set_mode(ViewportMode::Overview80x25);
}

void Viewport::clamp() {
    x_ = std::clamp(x_, 0, std::max(0, TerminalModel::kCols - columns()));
    y_ = std::clamp(y_, 0, std::max(0, TerminalModel::kRows - rows()));
}

void Viewport::pan(int dx, int dy) {
    if (mode_ == ViewportMode::Overview80x25) return;
    following_ = false;
    // Extreme injected deltas must not overflow before clamping.
    x_ = static_cast<int>(std::clamp<int64_t>(static_cast<int64_t>(x_) + dx,
        0, TerminalModel::kCols - columns()));
    y_ = static_cast<int>(std::clamp<int64_t>(static_cast<int64_t>(y_) + dy,
        0, TerminalModel::kRows - rows()));
}

void Viewport::jump_to_edge(ViewportEdge edge) {
    if (mode_ == ViewportMode::Overview80x25) return;
    following_ = false;
    switch (edge) {
        case ViewportEdge::Top: y_ = 0; break;
        case ViewportEdge::Left: x_ = 0; break;
        case ViewportEdge::Bottom: y_ = TerminalModel::kRows - rows(); break;
        case ViewportEdge::Right: x_ = TerminalModel::kCols - columns(); break;
    }
}

void Viewport::follow_cursor(int col, int row, bool visible) {
    if (mode_ == ViewportMode::Overview80x25 || !following_ || !visible) return;
    col = std::clamp(col, 0, TerminalModel::kCols - 1);
    row = std::clamp(row, 0, TerminalModel::kRows - 1);
    const int horizontal_margin = mode_ == ViewportMode::Compact53x16 ? 5 : 4;
    constexpr int vertical_margin = 2;
    if (col < x_ + horizontal_margin)
        x_ = col - horizontal_margin;
    else if (col >= x_ + columns() - horizontal_margin)
        x_ = col - columns() + horizontal_margin + 1;
    if (row < y_ + vertical_margin)
        y_ = row - vertical_margin;
    else if (row >= y_ + rows() - vertical_margin)
        y_ = row - rows() + vertical_margin + 1;
    clamp();
}

} // namespace terminal
