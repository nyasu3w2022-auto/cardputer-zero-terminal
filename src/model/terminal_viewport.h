#pragma once

namespace terminal {

enum class ViewportMode { Compact50x15, Large40x12 };

// Pure viewport policy. No PTY, terminal, drawing, timer or input side effects.
class Viewport {
public:
    int x() const;
    int y() const;
    int columns() const;
    int rows() const;
    int cell_width() const;
    int cell_height() const;
    bool following() const;
    ViewportMode mode() const;

    void toggle_follow();
    // Neither mode changes nor toggles infer a cursor. The caller follows the
    // final cursor once per drawing cycle, and after a local toggle/zoom.
    void set_mode(ViewportMode mode);
    void pan(int dx, int dy);
    void follow_cursor(int col, int row, bool visible = true);

private:
    void clamp();
    int x_ = 0;
    int y_ = 0;
    bool following_ = true;
    ViewportMode mode_ = ViewportMode::Compact50x15;
};

} // namespace terminal
