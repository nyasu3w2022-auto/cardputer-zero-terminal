#pragma once

namespace terminal {

enum class ViewportMode { Compact53x16, Large40x12, Overview80x25 };
enum class ViewportEdge { Top, Left, Bottom, Right };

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
    // Saturating steps: Overview80x25 < Compact53x16 < Large40x12.
    void zoom_in();
    void zoom_out();
    void pan(int dx, int dy);
    // Change only the selected axis and enter MAN, even already at the edge.
    // Like pan, Overview is a no-op preserving follow and the saved MAN origin.
    void jump_to_edge(ViewportEdge edge);
    void follow_cursor(int col, int row, bool visible = true);

private:
    void clamp();
    int x_ = 0;
    int y_ = 0;
    // Overview has no movable origin; retain the previous one for MAN return.
    int saved_x_ = 0;
    int saved_y_ = 0;
    bool following_ = true;
    ViewportMode mode_ = ViewportMode::Compact53x16;
};

} // namespace terminal
