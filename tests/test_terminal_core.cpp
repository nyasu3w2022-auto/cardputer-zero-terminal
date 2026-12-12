#include "model/terminal_model.h"
#include "model/terminal_viewport.h"

#include <climits>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using terminal::TerminalModel;
using terminal::Viewport;
using terminal::ViewportEdge;
using terminal::ViewportMode;

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}
void position(const Viewport& viewport, int x, int y) {
    check(viewport.x() == x && viewport.y() == y,
        "viewport position expected " + std::to_string(x) + "," + std::to_string(y) +
        " got " + std::to_string(viewport.x()) + "," + std::to_string(viewport.y()));
}
void rgb(VTermColor color, int red, int green, int blue) {
    check(VTERM_COLOR_IS_RGB(&color), "colour must be normalized RGB");
    check(color.rgb.red == red && color.rgb.green == green && color.rgb.blue == blue,
        "unexpected RGB value");
}
void cursor(const TerminalModel& model, int row, int col) {
    check(model.cursor().row == row && model.cursor().col == col, "unexpected cursor position");
}
}

int main() {
    const std::vector<std::pair<std::string, std::function<void()>>> tests{
        {"viewport defaults and compact margins", [] {
            Viewport view;
            position(view, 0, 0);
            check(view.following() && view.mode() == ViewportMode::Compact53x16, "compact following default");
            check(view.columns() == 53 && view.rows() == 16 && view.cell_width() == 6 && view.cell_height() == 10,
                "compact dimensions");
            view.follow_cursor(47, 13); position(view, 0, 0);
            view.follow_cursor(48, 14); position(view, 1, 1);
            view.follow_cursor(60, 20); position(view, 13, 7);
            view.follow_cursor(25, 11); position(view, 13, 7); // not continuously centered
            view.follow_cursor(18, 9); position(view, 13, 7); // exactly 5 columns / 2 rows from origin
            view.follow_cursor(17, 8); position(view, 12, 6);
        }},
        {"viewport clamps every edge and extreme pan delta", [] {
            Viewport view;
            view.follow_cursor(79, 24); position(view, 27, 9);
            view.follow_cursor(0, 0); position(view, 0, 0);
            view.pan(INT_MAX, INT_MAX); position(view, 27, 9);
            check(!view.following(), "pan disables follow");
            view.pan(INT_MIN, INT_MIN); position(view, 0, 0);
            view.pan(0, 0); check(!view.following(), "zero pan is still manual");
        }},
        {"edge jumps preserve the other axis and enter MAN in movable modes", [] {
            for (const auto mode : {ViewportMode::Compact53x16, ViewportMode::Large40x12}) {
                for (const bool initially_following : {false, true}) {
                    struct Jump { ViewportEdge edge; int x, y; };
                    Viewport view;
                    view.set_mode(mode);
                    const Jump jumps[]{
                        {ViewportEdge::Top, 10, 0},
                        {ViewportEdge::Left, 0, 5},
                        {ViewportEdge::Bottom, 10, TerminalModel::kRows - view.rows()},
                        {ViewportEdge::Right, TerminalModel::kCols - view.columns(), 5}
                    };
                    for (const auto& jump : jumps) {
                        view.pan(10 - view.x(), 5 - view.y());
                        if (initially_following) view.toggle_follow();
                        view.jump_to_edge(jump.edge);
                        position(view, jump.x, jump.y);
                        check(!view.following() && view.mode() == mode, "jump enters MAN without zoom");
                        view.follow_cursor(79, 24);
                        position(view, jump.x, jump.y);
                        for (int repeat = 0; repeat < 3; ++repeat) {
                            view.jump_to_edge(jump.edge);
                            position(view, jump.x, jump.y);
                            check(!view.following(), "repeated jump is idempotent MAN");
                        }
                        view.toggle_follow();
                        view.jump_to_edge(jump.edge);
                        position(view, jump.x, jump.y);
                        check(!view.following(), "AUTO jump already at edge still enters MAN");
                    }
                }
            }
        }},
        {"overview edge jumps preserve AUTO MAN and saved origin", [] {
            for (const auto return_mode : {ViewportMode::Compact53x16, ViewportMode::Large40x12}) {
                for (const bool initially_following : {false, true}) {
                    Viewport view;
                    view.set_mode(return_mode);
                    view.pan(20, 8);
                    if (initially_following) view.toggle_follow();
                    view.set_mode(ViewportMode::Overview80x25);
                    for (const auto edge : {ViewportEdge::Top, ViewportEdge::Left,
                            ViewportEdge::Bottom, ViewportEdge::Right}) {
                        for (int repeat = 0; repeat < 3; ++repeat) {
                            view.jump_to_edge(edge);
                            position(view, 0, 0);
                            check(view.following() == initially_following &&
                                  view.mode() == ViewportMode::Overview80x25,
                                "overview jump preserves mode and follow state");
                        }
                    }
                    // Switching AUTO to MAN only after the no-ops exposes the
                    // saved origin too, without an automatic cursor follow.
                    if (initially_following) view.toggle_follow();
                    view.set_mode(return_mode);
                    position(view, 20, 8);
                    check(!view.following(), "overview jumps cannot overwrite saved MAN origin");
                }
            }
        }},
        {"manual mode and no implicit resume", [] {
            TerminalModel model;
            Viewport view;
            view.pan(10, 5);
            model.feed("\x1b[25;80H");
            view.follow_cursor(model.cursor().col, model.cursor().row, model.cursor_visible());
            position(view, 10, 5);
            model.send_text("normal typing");
            model.feed("\x1b[Hupdated\x1b[25;80H");
            view.follow_cursor(model.cursor().col, model.cursor().row);
            position(view, 10, 5);
            check(!view.following() && model.cell(0, 0).chars[0] == 'u', "manual content keeps updating");
            view.toggle_follow(); position(view, 10, 5);
            view.follow_cursor(79, 24); position(view, 27, 9);
            view.toggle_follow(); view.follow_cursor(0, 0); position(view, 27, 9);
        }},
        {"zoom preserves manual origin and follow state", [] {
            Viewport view;
            view.pan(20, 8);
            view.set_mode(ViewportMode::Large40x12);
            position(view, 20, 8);
            check(!view.following(), "zoom must not resume follow");
            check(view.columns() == 40 && view.rows() == 12 && view.cell_width() == 8 && view.cell_height() == 13,
                "large dimensions");
            view.pan(100, 100); position(view, 40, 13);
            view.set_mode(ViewportMode::Compact53x16); position(view, 27, 9);
            view.set_mode(ViewportMode::Compact53x16); position(view, 27, 9);
            view.toggle_follow();
            view.set_mode(ViewportMode::Large40x12);
            check(view.following(), "following survives zoom");
            view.follow_cursor(79, 24); position(view, 40, 13);
            view.follow_cursor(35, 14); position(view, 31, 12);
        }},
        {"all three viewport geometries and direct mode changes", [] {
            Viewport view;
            struct Geometry { ViewportMode mode; int columns, rows, width, height; };
            const Geometry geometries[]{
                {ViewportMode::Overview80x25, 80, 25, 4, 6},
                {ViewportMode::Large40x12, 40, 12, 8, 13},
                {ViewportMode::Compact53x16, 53, 16, 6, 10}
            };
            for (const auto& geometry : geometries) {
                view.set_mode(geometry.mode);
                check(view.mode() == geometry.mode && view.columns() == geometry.columns &&
                      view.rows() == geometry.rows && view.cell_width() == geometry.width &&
                      view.cell_height() == geometry.height, "direct mode geometry");
                check(view.following(), "direct mode change preserves AUTO");
                position(view, 0, 0);
            }
        }},
        {"three mode zoom steps saturate instead of cycling", [] {
            Viewport view;
            view.zoom_out(); check(view.mode() == ViewportMode::Overview80x25, "compact out to overview");
            for (int i = 0; i < 3; ++i) {
                view.zoom_out();
                check(view.mode() == ViewportMode::Overview80x25, "overview lower saturation");
            }
            view.zoom_in(); check(view.mode() == ViewportMode::Compact53x16, "overview in to compact");
            view.zoom_in(); check(view.mode() == ViewportMode::Large40x12, "compact in to large");
            for (int i = 0; i < 3; ++i) {
                view.zoom_in();
                check(view.mode() == ViewportMode::Large40x12, "large upper saturation");
            }
            view.zoom_out(); check(view.mode() == ViewportMode::Compact53x16, "large out to compact");
            view.zoom_out(); check(view.mode() == ViewportMode::Overview80x25, "compact out to overview again");
            check(view.following(), "zoom preserves AUTO");
        }},
        {"overview restores manual origin and clamps to destination", [] {
            Viewport view;
            view.pan(20, 8);
            view.zoom_out(); position(view, 0, 0);
            check(!view.following(), "entering overview preserves MAN");
            view.set_mode(ViewportMode::Overview80x25);
            view.zoom_out();
            view.pan(INT_MAX, INT_MIN); position(view, 0, 0);
            view.zoom_in(); position(view, 20, 8);
            check(!view.following(), "leaving overview preserves MAN");
            view.set_mode(ViewportMode::Large40x12);
            view.pan(INT_MAX, INT_MAX); position(view, 40, 13);
            view.set_mode(ViewportMode::Overview80x25); position(view, 0, 0);
            view.set_mode(ViewportMode::Large40x12); position(view, 40, 13);
            view.set_mode(ViewportMode::Overview80x25);
            view.set_mode(ViewportMode::Compact53x16); position(view, 27, 9);
            view.set_mode(ViewportMode::Overview80x25);
            view.set_mode(ViewportMode::Large40x12); position(view, 27, 9);
            check(!view.following(), "direct transitions preserve MAN");
        }},
        {"overview pan and follow are no-ops without changing follow state", [] {
            Viewport view;
            view.follow_cursor(79, 24); position(view, 27, 9);
            view.set_mode(ViewportMode::Overview80x25); position(view, 0, 0);
            for (const int delta : {0, 1, -1, INT_MAX, INT_MIN}) {
                view.pan(delta, delta);
                view.follow_cursor(delta, delta);
                view.follow_cursor(delta, delta, false);
                position(view, 0, 0);
                check(view.following(), "overview pan cannot disable AUTO");
            }
            view.toggle_follow();
            view.pan(INT_MAX, INT_MIN); view.pan(0, 0);
            view.follow_cursor(79, 24); position(view, 0, 0);
            check(!view.following(), "overview pan preserves MAN too");
            view.set_mode(ViewportMode::Compact53x16); position(view, 27, 9);
        }},
        {"AUTO leaving overview follows the caller's current cursor", [] {
            Viewport view;
            view.follow_cursor(79, 24); position(view, 27, 9);
            view.zoom_out(); position(view, 0, 0);
            view.follow_cursor(79, 24); position(view, 0, 0);
            view.zoom_in(); position(view, 0, 0);
            check(view.following(), "overview round trip preserves AUTO");
            view.follow_cursor(79, 24, false); position(view, 0, 0);
            view.follow_cursor(79, 24); position(view, 27, 9);
            view.set_mode(ViewportMode::Overview80x25);
            view.set_mode(ViewportMode::Large40x12); position(view, 0, 0);
            view.follow_cursor(0, 0); position(view, 0, 0);
            view.follow_cursor(79, 24); position(view, 40, 13);
        }},
        {"large margins and hidden cursor suppress follow", [] {
            Viewport view;
            view.set_mode(ViewportMode::Large40x12);
            view.follow_cursor(35, 9); position(view, 0, 0);
            view.follow_cursor(36, 10); position(view, 1, 1);
            view.follow_cursor(79, 24, false); position(view, 1, 1);
            view.follow_cursor(INT_MAX, INT_MAX); position(view, 40, 13);
            view.follow_cursor(INT_MIN, INT_MIN); position(view, 0, 0);
        }},
        {"cursor visibility and batched final position", [] {
            TerminalModel model;
            Viewport view;
            check(model.cursor_visible(), "cursor initially visible");
            model.feed("\x1b[?25l\x1b[25;80H");
            check(!model.cursor_visible(), "DEC hide cursor");
            view.follow_cursor(model.cursor().col, model.cursor().row, model.cursor_visible());
            position(view, 0, 0);
            model.feed("\x1b[?25h\x1b[25;80H\x1b[1;1H");
            check(model.cursor_visible(), "DEC show cursor");
            view.follow_cursor(model.cursor().col, model.cursor().row, model.cursor_visible());
            position(view, 0, 0);
            cursor(model, 0, 0);
        }},
        {"ANSI movement erase and revisions", [] {
            TerminalModel model;
            const auto before = model.revision();
            model.feed("abc\x1b[2;3HZ");
            check(model.cell(0, 0).chars[0] == 'a' && model.cell(1, 2).chars[0] == 'Z', "ANSI cursor write");
            cursor(model, 1, 3);
            check(model.revision() > before, "revision advances on output");
            model.feed("\x1b[1;2H\x1b[K");
            check(model.cell(0, 0).chars[0] == 'a' && model.cell(0, 1).chars[0] == 0, "erase line tail");
            model.feed("\x1b[2J\x1b[999;999H");
            check(model.cell(1, 2).chars[0] == 0, "erase screen");
            cursor(model, 24, 79);
            const auto clean = model.revision();
            model.flush_damage(); model.feed("");
            check(model.revision() == clean, "clean flush must not manufacture damage");
            bool threw = false;
            try { model.cell(25, 0); } catch (const std::out_of_range&) { threw = true; }
            check(threw, "out-of-range cell guarded");
        }},
        {"indexed and truecolour SGR with attributes", [] {
            TerminalModel model;
            const auto blank = model.cell(0, 0);
            rgb(blank.fg, 224, 224, 224); rgb(blank.bg, 0, 0, 0);
            check(VTERM_COLOR_IS_DEFAULT_FG(&blank.fg) && VTERM_COLOR_IS_DEFAULT_BG(&blank.bg), "default flags preserved");
            model.feed("\x1b[38;5;196;48;5;21;1;3;4;7mX\x1b[0m"
                       "\x1b[38;2;12;34;56;48;2;78;90;123mY\x1b[0mZ");
            const auto x = model.cell(0, 0), y = model.cell(0, 1), z = model.cell(0, 2);
            rgb(x.fg, 255, 0, 0); rgb(x.bg, 0, 0, 255);
            check(x.attrs.bold && x.attrs.italic && x.attrs.underline && x.attrs.reverse, "SGR attributes preserved");
            rgb(y.fg, 12, 34, 56); rgb(y.bg, 78, 90, 123);
            check(!y.attrs.reverse && !y.attrs.bold, "SGR reset");
            rgb(z.fg, 224, 224, 224); rgb(z.bg, 0, 0, 0);
        }},
        {"split UTF8 and combining/wide characters", [] {
            TerminalModel model;
            model.feed("\xe6"); model.feed("\x97"); model.feed("\xa5");
            check(model.cell(0, 0).chars[0] == 0x65e5 && model.cell(0, 0).width == 2, "split Japanese glyph");
            check(model.cell(0, 1).chars[0] == UINT32_MAX, "wide continuation");
            model.feed("e\xcc"); model.feed("\x81");
            const auto combining = model.cell(0, 2);
            check(combining.chars[0] == 'e' && combining.chars[1] == 0x301, "combining acute");
            model.feed("\xf0\x9f"); model.feed("\x98\x80");
            check(model.cell(0, 3).chars[0] == 0x1f600, "split supplementary Unicode");
        }},
        {"Japanese combining kana width is independent of receive boundaries", [] {
            const std::string text = "か\u3099は\u309aX";
            const auto verify = [](const TerminalModel& model) {
                const auto voiced = model.cell(0, 0), semi = model.cell(0, 2);
                check(voiced.width == 2 && voiced.chars[0] == 0x304b && voiced.chars[1] == 0x3099,
                    "dakuten must remain in its base's two cells");
                check(semi.width == 2 && semi.chars[0] == 0x306f && semi.chars[1] == 0x309a,
                    "handakuten must remain in its base's two cells");
                check(model.cell(0, 1).chars[0] == UINT32_MAX &&
                      model.cell(0, 3).chars[0] == UINT32_MAX, "exactly one continuation per kana");
                check(model.cell(0, 4).chars[0] == 'X', "combining marks must not move following ASCII");
                cursor(model, 0, 5);
            };
            for (size_t split = 0; split <= text.size(); ++split) {
                TerminalModel model;
                model.feed(std::string_view(text).substr(0, split));
                model.feed(std::string_view(text).substr(split));
                verify(model);
            }
            TerminalModel bytewise;
            for (const char& byte : text) bytewise.feed(std::string_view(&byte, 1));
            verify(bytewise);
        }},
        {"alternate screen restoration", [] {
            TerminalModel model;
            model.feed("PRIMARY\x1b[3;4H\x1b[?1049h\x1b[HALT");
            check(model.alternate_screen(), "alternate enabled");
            check(model.cell(0, 0).chars[0] == 'A', "alternate content");
            model.feed("\x1b[?1049l");
            check(!model.alternate_screen(), "alternate disabled");
            check(model.cell(0, 0).chars[0] == 'P' && model.cell(0, 6).chars[0] == 'Y', "primary restored");
            cursor(model, 2, 3);
        }},
        {"fixed 80x25 wrap scroll and size replies", [] {
            TerminalModel model;
            std::string output;
            model.set_output_callback([&](std::string_view bytes) { output.append(bytes); });
            check(TerminalModel::kCols == 80 && TerminalModel::kRows == 25, "virtual size stays 80x25");
            model.feed(std::string(53, 'A') + "B");
            check(model.cell(0, 52).chars[0] == 'A' && model.cell(0, 53).chars[0] == 'B' &&
                  model.cell(1, 0).chars[0] == 0, "compact column 53 must not wrap the virtual terminal");
            cursor(model, 0, 54);
            model.feed("\x1b[16;1HR\x1b[17;1HS");
            check(model.cell(15, 0).chars[0] == 'R' && model.cell(16, 0).chars[0] == 'S',
                  "compact row 16 must not scroll the virtual terminal");
            model.feed("\x1b[25;80HZQ");
            check(model.cell(23, 79).chars[0] == 'Z' && model.cell(24, 0).chars[0] == 'Q', "80 column wrapping scroll");
            cursor(model, 24, 1);
            model.feed("\x1b[18t\x1b[6n");
            check(output == "\x1b[8;25;80t\x1b[25;2R", "fixed size and position reports");
            output.clear();
            model.feed("\x1b[8;12;40t\x1b[18t");
            check(output == "\x1b[8;25;80t", "application window request cannot resize");
        }},
        {"REP must not wrap one column early and is chunk independent", [] {
            // ncurses emits a repeated run followed by its final corner cell.
            // 1 literal + 14 repeats leave column 80 available for the last '-'.
            const std::string text = "\x1b[2J\x1b[12;65H-\x1b[14b-";
            const auto verify = [](TerminalModel& model) {
                for (int col = 64; col < 80; ++col)
                    check(model.cell(11, col).chars[0] == '-', "REP corner must remain in the rightmost column");
                check(model.cell(12, 0).chars[0] == 0, "REP corner must not appear at next line's left edge");
                cursor(model, 11, 79);
                model.feed("X");
                check(model.cell(12, 0).chars[0] == 'X', "a character after the actual last cell must wrap normally");
            };
            for (size_t split = 0; split <= text.size(); ++split) {
                TerminalModel model;
                model.feed(std::string_view(text).substr(0, split));
                model.feed(std::string_view(text).substr(split));
                verify(model);
            }
            TerminalModel bytewise;
            for (const char& byte : text) bytewise.feed(std::string_view(&byte, 1));
            verify(bytewise);
        }},
        {"REP final-row corner does not scroll before the last cell", [] {
            TerminalModel model;
            model.feed("TOP\x1b[25;65H-\x1b[14b-");
            check(model.cell(0, 0).chars[0] == 'T', "final corner alone must not scroll the screen");
            check(model.cell(24, 79).chars[0] == '-' && model.cell(24, 0).chars[0] == 0,
                  "final-row corner belongs at column 80, not column 1");
            cursor(model, 24, 79);
            model.feed("X");
            check(model.cell(23, 79).chars[0] == '-' && model.cell(24, 0).chars[0] == 'X',
                  "normal scrolling happens only on the following printable character");
        }},
        {"REP fullwidth run leaves the final two cells available", [] {
            // Keep libvterm's existing column-distance REP policy; this checks
            // only delayed wrap after a fitted two-cell glyph, not all wide REP.
            const std::string text = "\x1b[12;75H日\x1b[2b語";
            for (size_t split = 0; split <= text.size(); ++split) {
                TerminalModel model;
                model.feed(std::string_view(text).substr(0, split));
                model.feed(std::string_view(text).substr(split));
                for (int col = 74; col < 78; col += 2)
                    check(model.cell(11, col).chars[0] == 0x65e5 && model.cell(11, col).width == 2,
                          "repeated Japanese glyph retains two-cell width");
                check(model.cell(11, 78).chars[0] == 0x8a9e && model.cell(11, 79).chars[0] == UINT32_MAX,
                      "final Japanese glyph fits at the right edge rather than wrapping early");
                check(model.cell(12, 0).chars[0] == 0, "no premature fullwidth wrap");
            }
        }},
        {"REP actual last cell and disabled autowrap retain existing behavior", [] {
            TerminalModel wrapped;
            wrapped.feed("\x1b[12;65H-\x1b[15bX");
            check(wrapped.cell(11, 79).chars[0] == '-' && wrapped.cell(12, 0).chars[0] == 'X',
                  "REP filling column 80 still arms normal delayed wrap");
            TerminalModel no_wrap;
            no_wrap.feed("\x1b[?7l\x1b[12;65H-\x1b[14b-X");
            check(no_wrap.cell(11, 79).chars[0] == 'X' && no_wrap.cell(12, 0).chars[0] == 0,
                  "disabled autowrap overwrites the last cell without wrapping");
            cursor(no_wrap, 11, 79);
            for (const auto rep : {"\x1b[b", "\x1b[0b", "\x1b[1b"}) {
                TerminalModel default_count;
                default_count.feed(std::string("\x1b[12;78H-") + rep + "-");
                for (int col = 77; col < 80; ++col)
                    check(default_count.cell(11, col).chars[0] == '-', "default/zero REP repeats once without early wrap");
                check(default_count.cell(12, 0).chars[0] == 0, "default REP corner stays in its row");
            }
            TerminalModel attributes;
            attributes.feed("\x1b[12;65H-\x1b[14b\x1b[31m-");
            check(attributes.cell(11, 79).chars[0] == '-' && attributes.cell(12, 0).chars[0] == 0,
                  "SGR between REP and the corner must not change placement");
            TerminalModel before_edge;
            before_edge.feed("\x1b[12;65H-\x1b[13b-X");
            check(before_edge.cell(11, 78).chars[0] == '-' && before_edge.cell(11, 79).chars[0] == 'X' &&
                  before_edge.cell(12, 0).chars[0] == 0, "REP before the boundary leaves remaining cells writable");
            TerminalModel clamped;
            clamped.feed("\x1b[12;79H-\x1b[1000bX");
            check(clamped.cell(11, 79).chars[0] == '-' && clamped.cell(12, 0).chars[0] == 'X',
                  "oversized ASCII REP retains libvterm's bounded row-clamping policy");
        }},
        {"terminal keys modifiers and application mode", [] {
            TerminalModel model;
            std::string output;
            model.set_output_callback([&](std::string_view bytes) { output.append(bytes); });
            model.send_key(VTERM_KEY_UP); check(output == "\x1b[A", "normal up"); output.clear();
            model.feed("\x1b[?1h");
            model.send_key(VTERM_KEY_LEFT); check(output == "\x1bOD", "application cursor left"); output.clear();
            model.send_key(VTERM_KEY_RIGHT, VTERM_MOD_CTRL); check(output == "\x1b[1;5C", "control arrow"); output.clear();
            model.send_key(VTERM_KEY_TAB, VTERM_MOD_SHIFT); check(output == "\x1b[Z", "shift tab"); output.clear();
            model.send_text("cC", VTERM_MOD_CTRL); check(output == std::string(2, '\x03'), "Ctrl+C upper/lower"); output.clear();
            model.send_text("x", VTERM_MOD_ALT); check(output == "\x1bx", "Alt prefix"); output.clear();
            model.send_text("日本"); check(output == "日本", "UTF8 text input"); output.clear();
            model.send_text("日", VTERM_MOD_ALT); check(output == "\x1b日", "Alt Unicode prefix"); output.clear();
            model.send_key(VTERM_KEY_ENTER); model.send_key(VTERM_KEY_BACKSPACE);
            check(output == "\r\x7f", "enter and DEL"); output.clear();
            model.feed("\x1b[20h"); model.send_key(VTERM_KEY_ENTER);
            check(output == "\r\n", "newline mode");
        }},
        {"Shift Space emits ordinary space without CSI-u", [] {
            TerminalModel model;
            std::string output;
            model.set_output_callback([&](std::string_view bytes) { output.append(bytes); });
            model.send_text(" ", VTERM_MOD_SHIFT);
            model.send_text(" ", VTERM_MOD_SHIFT);
            check(output == "  ", "Shift Space and repeat must be plain spaces"); output.clear();
            model.send_text("A B日本", VTERM_MOD_SHIFT);
            check(output == "A B日本", "shifted mixed text remains intact"); output.clear();
            model.send_text(" ", static_cast<VTermModifier>(VTERM_MOD_SHIFT | VTERM_MOD_ALT));
            check(output == "\x1b ", "Alt Space retains ESC prefix"); output.clear();
            model.send_text(" ", static_cast<VTermModifier>(VTERM_MOD_SHIFT | VTERM_MOD_CTRL));
            check(output == std::string(1, '\0'), "Ctrl Space retains NUL"); output.clear();
            model.send_key(VTERM_KEY_TAB, VTERM_MOD_SHIFT);
            check(output == "\x1b[Z", "Shift Tab is not normalized to plain Tab");
        }},
        {"legacy Ctrl ASCII letters include I J M with Shift and Alt", [] {
            TerminalModel model;
            std::string output;
            model.set_output_callback([&](std::string_view bytes) { output.append(bytes); });
            for (const int extra : {0, static_cast<int>(VTERM_MOD_SHIFT),
                    static_cast<int>(VTERM_MOD_ALT),
                    static_cast<int>(VTERM_MOD_SHIFT | VTERM_MOD_ALT)}) {
                const auto modifiers = static_cast<VTermModifier>(VTERM_MOD_CTRL | extra);
                for (char letter = 'a'; letter <= 'z'; ++letter) {
                    const char control = static_cast<char>(letter & 0x1f);
                    const std::string expected = (extra & VTERM_MOD_ALT) ?
                        std::string("\x1b") + control : std::string(1, control);
                    for (const char text : {letter, static_cast<char>(letter - 'a' + 'A')}) {
                        output.clear();
                        model.send_text(std::string(1, text), modifiers);
                        check(output == expected, "legacy Ctrl letter: " + std::string(1, text));
                    }
                }
            }
        }},
        {"legacy Ctrl punctuation Space and digit aliases preserve binary NUL and DEL", [] {
            TerminalModel model;
            std::string output;
            model.set_output_callback([&](std::string_view bytes) { output.append(bytes); });
            struct Alias { char text; unsigned char control; };
            const Alias aliases[]{
                {' ', 0x00}, {'@', 0x00}, {'`', 0x00}, {'2', 0x00},
                {'[', 0x1b}, {'{', 0x1b}, {'3', 0x1b},
                {'\\', 0x1c}, {'|', 0x1c}, {'4', 0x1c},
                {']', 0x1d}, {'}', 0x1d}, {'5', 0x1d},
                {'^', 0x1e}, {'~', 0x1e}, {'6', 0x1e},
                {'_', 0x1f}, {'/', 0x1f}, {'7', 0x1f},
                {'?', 0x7f}, {'8', 0x7f}
            };
            for (const int extra : {0, static_cast<int>(VTERM_MOD_SHIFT),
                    static_cast<int>(VTERM_MOD_ALT),
                    static_cast<int>(VTERM_MOD_SHIFT | VTERM_MOD_ALT)}) {
                const auto modifiers = static_cast<VTermModifier>(VTERM_MOD_CTRL | extra);
                for (const auto& alias : aliases) {
                    output.clear();
                    const std::string expected = (extra & VTERM_MOD_ALT) ?
                        std::string("\x1b") + static_cast<char>(alias.control) :
                        std::string(1, static_cast<char>(alias.control));
                    model.send_text(std::string(1, alias.text), modifiers);
                    check(output == expected, "legacy Ctrl alias: " + std::string(1, alias.text));
                }
            }
            output.clear();
            model.send_text("2ajm?", VTERM_MOD_CTRL);
            check(output == std::string("\0\x01\x0a\x0d\x7f", 5),
                "NUL must not truncate a mixed control-byte sequence");
        }},
        {"Ctrl compatibility does not reinterpret ordinary text or unmapped combinations", [] {
            TerminalModel model;
            std::string output;
            model.set_output_callback([&](std::string_view bytes) { output.append(bytes); });
            const std::string ordinary = "@`[]{}\\|^~_/?2345678";
            model.send_text(ordinary); check(output == ordinary, "ordinary Sym glyphs unchanged");
            output.clear();
            model.send_text(ordinary, VTERM_MOD_SHIFT);
            check(output == ordinary, "shifted text already contains its glyphs");
            output.clear();
            model.send_text("j", VTERM_MOD_ALT); check(output == "\x1bj", "Alt J unchanged");
            output.clear();
            model.send_text("1", VTERM_MOD_CTRL);
            check(output == "\x1b[49;5u", "no invented control byte for Ctrl 1");
            output.clear();
            model.send_text("日", VTERM_MOD_CTRL);
            check(output == "\x1b[26085;5u", "non-ASCII Ctrl encoding unchanged");
        }},
        {"special-key modifier encodings remain distinct from Ctrl text compatibility", [] {
            TerminalModel model;
            std::string output;
            model.set_output_callback([&](std::string_view bytes) { output.append(bytes); });
            struct KeyCase { VTermKey key; VTermModifier modifiers; const char* expected; };
            const KeyCase cases[]{
                {VTERM_KEY_ENTER, VTERM_MOD_CTRL, "\x1b[13;5u"},
                {VTERM_KEY_ENTER, VTERM_MOD_SHIFT, "\x1b[13;2u"},
                {VTERM_KEY_TAB, VTERM_MOD_CTRL, "\x1b[9;5u"},
                {VTERM_KEY_TAB, VTERM_MOD_SHIFT, "\x1b[Z"},
                {VTERM_KEY_TAB, static_cast<VTermModifier>(VTERM_MOD_SHIFT | VTERM_MOD_CTRL), "\x1b[1;6Z"},
                {VTERM_KEY_BACKSPACE, VTERM_MOD_CTRL, "\x1b[127;5u"},
                {VTERM_KEY_ESCAPE, VTERM_MOD_CTRL, "\x1b[27;5u"},
                {VTERM_KEY_UP, VTERM_MOD_CTRL, "\x1b[1;5A"},
                {static_cast<VTermKey>(VTERM_KEY_FUNCTION(1)), VTERM_MOD_CTRL, "\x1b[1;5P"},
                {VTERM_KEY_DEL, VTERM_MOD_CTRL, "\x1b[3;5~"}
            };
            for (const auto& item : cases) {
                output.clear();
                model.send_key(item.key, item.modifiers);
                check(output == item.expected, "special-key modifiers must not be blanket-stripped");
            }
            output.clear();
            model.feed("\x1b[20h");
            model.send_key(VTERM_KEY_ENTER, VTERM_MOD_CTRL);
            check(output == "\r\n", "existing newline mode behavior with Ctrl Enter");
            output.clear();
            model.send_text("m", VTERM_MOD_CTRL);
            check(output == "\r", "Ctrl M text remains one CR even in newline mode");
            output.clear();
            model.feed("\x1b[?1h\x1b=");
            model.send_key(VTERM_KEY_UP);
            model.send_key(VTERM_KEY_UP, VTERM_MOD_CTRL);
            model.send_key(VTERM_KEY_KP_1);
            check(output == "\x1bOA\x1b[1;5A\x1bOq", "application cursor and keypad modes unchanged");
        }},
        {"split title OSC and malformed text replacement", [] {
            TerminalModel model;
            model.feed("\x1b]2;日本"); model.feed(" shell\x1b"); model.feed("\\");
            check(model.title() == "日本 shell", "fragmented UTF8 OSC title");
            std::string output;
            model.set_output_callback([&](std::string_view bytes) { output.append(bytes); });
            model.send_text(std::string("\xff" "A", 2));
            check(output == "\xef\xbf\xbd" "A", "invalid keyboard UTF8 replaces safely");
            model.set_output_callback({}); model.send_key(VTERM_KEY_UP);
        }}
    };
    int failures = 0;
    for (const auto& test : tests) {
        try { test.second(); std::cout << "PASS " << test.first << '\n'; }
        catch (const std::exception& error) {
            ++failures; std::cerr << "FAIL " << test.first << ": " << error.what() << '\n';
        }
    }
    std::cout << tests.size() - static_cast<size_t>(failures) << "/" << tests.size() << " core tests passed\n";
    return failures ? 1 : 0;
}
