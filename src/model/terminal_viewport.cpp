#include "terminal_viewport.h"
#include "terminal_model.h"

#include <algorithm>
#include <cstdint>

namespace terminal {

int Viewport::x() const { return x_; }
int Viewport::y() const { return y_; }
int Viewport::columns() const { return mode_ == ViewportMode::Compact50x15 ? 50 : 40; }
int Viewport::rows() const { return mode_ == ViewportMode::Compact50x15 ? 15 : 12; }
int Viewport::cell_width() const { return mode_ == ViewportMode::Compact50x15 ? 6 : 8; }
int Viewport::cell_height() const { return mode_ == ViewportMode::Compact50x15 ? 10 : 13; }
bool Viewport::following() const { return following_; }
ViewportMode Viewport::mode() const { return mode_; }
void Viewport::toggle_follow() { following_ = !following_; }

void Viewport::set_mode(ViewportMode mode) {
    mode_ = mode;
    clamp();
}

void Viewport::clamp() {
    x_ = std::clamp(x_, 0, TerminalModel::kCols - columns());
    y_ = std::clamp(y_, 0, TerminalModel::kRows - rows());
}

void Viewport::pan(int dx, int dy) {
    following_ = false;
    // Extreme injected deltas must not overflow before clamping.
    x_ = static_cast<int>(std::clamp<int64_t>(static_cast<int64_t>(x_) + dx,
        0, TerminalModel::kCols - columns()));
    y_ = static_cast<int>(std::clamp<int64_t>(static_cast<int64_t>(y_) + dy,
        0, TerminalModel::kRows - rows()));
}

void Viewport::follow_cursor(int col, int row, bool visible) {
    if (!following_ || !visible) return;
    col = std::clamp(col, 0, TerminalModel::kCols - 1);
    row = std::clamp(row, 0, TerminalModel::kRows - 1);
    const int horizontal_margin = mode_ == ViewportMode::Compact50x15 ? 5 : 4;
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
