#include "model/terminal_model.h"
#include "model/terminal_viewport.h"
#include "platform/pty_session.h"
#include "platform/terminal_input.h"
#include "viewmodel/terminal_viewmodel.h"

#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <sys/ioctl.h>
#include <vector>

using terminal::LocalAction;
using terminal::PtySession;
using terminal::TerminalInputEvent;
using terminal::TerminalModel;
using terminal::TerminalViewModel;
using terminal::Viewport;
using terminal::ViewportMode;

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}
TerminalInputEvent local(LocalAction action) {
    TerminalInputEvent event;
    event.kind = TerminalInputEvent::Kind::Local;
    event.action = action;
    return event;
}
TerminalInputEvent key(VTermKey value, VTermModifier modifiers = VTERM_MOD_NONE) {
    TerminalInputEvent event;
    event.kind = TerminalInputEvent::Kind::Key;
    event.key = value;
    event.modifiers = modifiers;
    return event;
}
TerminalInputEvent text(const std::string& value, VTermModifier modifiers = VTERM_MOD_NONE) {
    TerminalInputEvent event;
    event.kind = TerminalInputEvent::Kind::Text;
    event.text = value;
    event.modifiers = modifiers;
    return event;
}
TerminalInputEvent hold(std::uint32_t milliseconds) {
    TerminalInputEvent event;
    event.kind = TerminalInputEvent::Kind::QuitHold;
    event.hold_elapsed_ms = milliseconds;
    return event;
}
struct Fixture {
    TerminalModel model;
    Viewport viewport;
    TerminalViewModel vm{model, viewport};
    std::string child_output;
    Fixture() {
        model.set_output_callback([this](std::string_view bytes) { child_output.append(bytes); });
    }
};
void position(const Viewport& viewport, int x, int y) {
    check(viewport.x() == x && viewport.y() == y, "unexpected viewport origin");
}
void pty_size(const PtySession& session) {
    struct winsize size{};
    check(::ioctl(session.fd(), TIOCGWINSZ, &size) == 0, "read PTY size");
    check(size.ws_col == 80 && size.ws_row == 25, "PTY must remain 80x25");
}
} // namespace

int main() {
    const std::vector<std::pair<std::string, std::function<void()>>> tests{
        {"help defaults hidden and toggle emits no child bytes or cell changes", [] {
            Fixture f;
            check(!f.vm.help_visible(), "help initially hidden");
            f.model.feed("LIVE");
            // Opening help is not a follow/zoom operation either.
            f.model.feed("\x1b[25;80H");
            const auto revision = f.model.revision();
            position(f.viewport, 0, 0);
            check(!f.vm.handle(local(LocalAction::ToggleHelp)), "help must not quit");
            check(f.vm.help_visible(), "first toggle opens help");
            position(f.viewport, 0, 0);
            check(!f.vm.handle(local(LocalAction::ToggleHelp)), "closing help must not quit");
            check(!f.vm.help_visible(), "second toggle closes help");
            check(f.child_output.empty(), "ToggleHelp is local only");
            check(f.model.cell(0, 0).chars[0] == 'L' && f.model.cell(0, 3).chars[0] == 'E',
                "help must not paint into terminal cells");
            check(f.model.revision() == revision, "help does not mutate terminal revision");
        }},
        {"help suppresses text keys Q and all other local navigation", [] {
            Fixture f;
            f.viewport.pan(10, 5);
            f.vm.handle(local(LocalAction::ToggleHelp));
            check(!f.vm.handle(text("qQ?日本")), "text is swallowed rather than quit");
            f.vm.handle(text("c", VTERM_MOD_CTRL));
            for (const auto value : {VTERM_KEY_UP, VTERM_KEY_ENTER, VTERM_KEY_TAB, VTERM_KEY_BACKSPACE})
                check(!f.vm.handle(key(value)), "keys are swallowed rather than quit");
            for (const auto action : {LocalAction::ToggleFollow, LocalAction::PanUp, LocalAction::PanLeft,
                    LocalAction::PanDown, LocalAction::PanRight, LocalAction::ZoomIn, LocalAction::ZoomOut,
                    LocalAction::JumpTop, LocalAction::JumpLeft, LocalAction::JumpBottom, LocalAction::JumpRight})
                check(!f.vm.handle(local(action)), "local navigation is swallowed");
            check(f.vm.help_visible(), "ordinary input cannot dismiss help");
            position(f.viewport, 10, 5);
            check(!f.viewport.following() && f.viewport.mode() == ViewportMode::Compact53x16,
                "modal navigation cannot mutate viewport or MAN state");
            check(f.child_output.empty(), "modal input cannot reach child");
            f.vm.handle(local(LocalAction::ToggleHelp));
            check(!f.vm.help_visible(), "help toggle remains active while modal");
        }},
        {"only unmodified Escape closes help and consumes the key", [] {
            Fixture f;
            f.vm.handle(local(LocalAction::ToggleHelp));
            for (const auto modifier : {VTERM_MOD_SHIFT, VTERM_MOD_CTRL, VTERM_MOD_ALT}) {
                check(!f.vm.handle(key(VTERM_KEY_ESCAPE, modifier)), "modified Esc must not quit");
                check(f.vm.help_visible(), "modified Esc cannot dismiss help");
            }
            check(!f.vm.handle(key(VTERM_KEY_ESCAPE)), "Esc closes help without quit");
            check(!f.vm.help_visible(), "plain Esc closes help");
            check(f.child_output.empty(), "closing Esc is consumed");
            f.vm.handle(key(VTERM_KEY_ESCAPE));
            check(f.child_output == "\x1b", "Esc outside help keeps existing terminal behavior");
        }},
        {"Escape dismissal retains the same hold timer through three second quit", [] {
            Fixture f;
            f.vm.handle(hold(1000));
            f.vm.handle(local(LocalAction::ToggleHelp));
            check(f.vm.quit_hold_elapsed_ms() == 1000, "opening help retains hold progress");
            f.vm.handle(hold(1600));
            check(f.vm.help_visible() && f.vm.quit_hold_elapsed_ms() == 1600, "timer advances during help");
            f.vm.handle(key(VTERM_KEY_ESCAPE));
            check(!f.vm.help_visible() && f.vm.quit_hold_elapsed_ms() == 1600,
                "closing help cannot clear backend hold progress");
            f.vm.handle(hold(2999));
            check(f.vm.quit_hold_elapsed_ms() == 2999, "same Esc hold continues after dismissal");
            check(!f.vm.handle(hold(3000)), "timer event itself does not synthesize quit");
            check(f.vm.handle(local(LocalAction::Quit)), "backend's completed hold requests quit");
            check(f.child_output.empty(), "hold and dismissed Esc emit no terminal bytes");
        }},
        {"hold updates cancel and cap while help is visible", [] {
            Fixture f;
            f.vm.handle(local(LocalAction::ToggleHelp));
            f.vm.handle(hold(std::numeric_limits<std::uint32_t>::max()));
            check(f.vm.quit_hold_elapsed_ms() == 3000, "hold display caps at three seconds");
            f.vm.handle(hold(0));
            check(f.vm.quit_hold_elapsed_ms() == 0 && f.vm.help_visible(), "backend release clears progress only");
            check(f.child_output.empty(), "timer is local only");
        }},
        {"Quit including Fn Escape action always wins over modal help", [] {
            Fixture f;
            check(f.vm.handle(local(LocalAction::Quit)), "Quit outside help");
            f.vm.handle(local(LocalAction::ToggleHelp));
            // Both Fn+Esc and completed plain-Esc holds arrive as Local Quit.
            check(f.vm.handle(local(LocalAction::Quit)), "Fn Esc Quit while help is visible");
            check(f.vm.help_visible(), "Quit does not unnecessarily mutate help state");
            f.vm.handle(hold(3000));
            check(f.vm.handle(local(LocalAction::Quit)), "completed Esc hold Quit while help is visible");
            check(f.child_output.empty(), "Quit actions never reach child");
        }},
        {"normal terminal text keys and modifier behavior are unchanged", [] {
            Fixture f;
            f.vm.handle(text("qQ日本"));
            f.vm.handle(key(VTERM_KEY_UP));
            f.vm.handle(text("c", VTERM_MOD_CTRL));
            f.vm.handle(text("x", VTERM_MOD_ALT));
            f.vm.handle(key(VTERM_KEY_TAB, VTERM_MOD_SHIFT));
            check(f.child_output == "qQ日本\x1b[A\x03\x1b" "x\x1b[Z", "normal terminal bytes unchanged");
            f.child_output.clear();
            f.model.feed("\x1b[?1h");
            f.vm.handle(key(VTERM_KEY_LEFT));
            check(f.child_output == "\x1bOD", "application cursor mode unchanged");
        }},
        {"child output keeps updating model and follow behind overlay", [] {
            Fixture f;
            f.model.feed("OLD");
            f.vm.handle(local(LocalAction::ToggleHelp));
            const auto revision = f.model.revision();
            f.model.feed("\x1b[HNEW\x1b[25;80H");
            f.vm.update_follow();
            check(f.vm.help_visible() && f.model.revision() > revision, "live child output does not dismiss overlay");
            check(f.model.cell(0, 0).chars[0] == 'N' && f.model.cell(0, 2).chars[0] == 'W',
                "terminal cells retain live child output");
            position(f.viewport, 27, 9);
            f.vm.handle(key(VTERM_KEY_ESCAPE));
            check(f.model.cell(0, 0).chars[0] == 'N', "dismissing overlay cannot restore stale terminal cells");
            check(f.child_output.empty(), "overlay never sends screen contents to child");
        }},
        {"viewmodel zoom traverses three modes without resizing terminal or PTY", [] {
            Fixture f;
            PtySession session;
            std::string error;
            check(session.start({"/bin/sh", "-c", "IFS= read -r line"}, error), error);
            const int descriptor = session.fd();
            pty_size(session);
            struct Step { LocalAction action; ViewportMode mode; int columns, rows; };
            const Step steps[]{
                {LocalAction::ZoomOut, ViewportMode::Overview80x25, 80, 25},
                {LocalAction::ZoomOut, ViewportMode::Overview80x25, 80, 25},
                {LocalAction::ZoomIn, ViewportMode::Compact53x16, 53, 16},
                {LocalAction::ZoomIn, ViewportMode::Large40x12, 40, 12},
                {LocalAction::ZoomIn, ViewportMode::Large40x12, 40, 12},
                {LocalAction::ZoomOut, ViewportMode::Compact53x16, 53, 16},
                {LocalAction::ZoomOut, ViewportMode::Overview80x25, 80, 25}
            };
            f.model.feed("\x1b[25;80HX\x1b[25;80H");
            for (const auto& step : steps) {
                check(!f.vm.handle(local(step.action)), "zoom must not quit");
                check(f.viewport.mode() == step.mode && f.viewport.columns() == step.columns &&
                      f.viewport.rows() == step.rows, "three mode zoom order and dimensions");
                check(f.viewport.following(), "zoom preserves AUTO");
                if (step.mode == ViewportMode::Overview80x25) position(f.viewport, 0, 0);
                else if (step.mode == ViewportMode::Compact53x16) position(f.viewport, 27, 9);
                else position(f.viewport, 40, 13);
                check(f.model.cell(24, 79).chars[0] == 'X', "zoom cannot alter terminal backing cells");
                check(f.child_output.empty(), "zoom itself sends no child bytes");
                f.model.feed("\x1b[18t");
                check(f.child_output == "\x1b[8;25;80t", "terminal reports fixed size in every viewport mode");
                f.child_output.clear();
                check(session.fd() == descriptor && session.running(), "zoom cannot replace or close PTY");
                pty_size(session);
            }
        }},
        {"viewmodel overview pan preserves AUTO and manual origin returns", [] {
            Fixture f;
            f.model.feed("\x1b[25;80H");
            f.vm.handle(local(LocalAction::ZoomOut));
            for (const auto action : {LocalAction::PanUp, LocalAction::PanLeft,
                    LocalAction::PanDown, LocalAction::PanRight})
                f.vm.handle(local(action));
            position(f.viewport, 0, 0);
            check(f.viewport.following(), "overview local pan must not turn off AUTO");
            f.vm.handle(local(LocalAction::ZoomIn)); position(f.viewport, 27, 9);
            f.viewport.pan(-7, -1); position(f.viewport, 20, 8);
            f.vm.handle(local(LocalAction::ZoomOut)); position(f.viewport, 0, 0);
            f.model.feed("\x1b[H");
            f.vm.handle(local(LocalAction::ZoomIn)); position(f.viewport, 20, 8);
            check(!f.viewport.following(), "manual round trip retains origin despite current cursor");
        }},
        {"viewmodel routes all edge jumps preserving the other axis and model", [] {
            for (const auto mode : {ViewportMode::Compact53x16, ViewportMode::Large40x12}) {
                for (const bool initially_following : {false, true}) {
                    struct Jump { LocalAction action; int x, y; };
                    const Jump jumps[]{
                        {LocalAction::JumpTop, 10, 0},
                        {LocalAction::JumpLeft, 0, 5},
                        {LocalAction::JumpBottom, 10, mode == ViewportMode::Compact53x16 ? 9 : 13},
                        {LocalAction::JumpRight, mode == ViewportMode::Compact53x16 ? 27 : 40, 5}
                    };
                    for (const auto& jump : jumps) {
                        Fixture f;
                        f.viewport.set_mode(mode);
                        f.viewport.pan(10, 5);
                        if (initially_following) f.viewport.toggle_follow();
                        f.model.feed("LIVE\x1b[25;80H");
                        const auto revision = f.model.revision();
                        for (int repeat = 0; repeat < 3; ++repeat) {
                            check(!f.vm.handle(local(jump.action)), "edge jump must not quit");
                            position(f.viewport, jump.x, jump.y);
                            check(!f.viewport.following() && f.viewport.mode() == mode,
                                "edge jump enters MAN without zoom, including repeats");
                            f.vm.update_follow();
                            position(f.viewport, jump.x, jump.y);
                        }
                        // The selected edge is already reached, but AUTO must
                        // still be disabled before handle's update_follow.
                        f.viewport.toggle_follow();
                        f.vm.handle(local(jump.action));
                        position(f.viewport, jump.x, jump.y);
                        check(!f.viewport.following(), "AUTO jump at edge still enters MAN");
                        check(f.model.cursor().row == 24 && f.model.cursor().col == 79 &&
                              f.model.cursor_visible(), "jumps must not move or hide terminal cursor");
                        check(f.model.revision() == revision && f.model.cell(0, 0).chars[0] == 'L' &&
                              f.model.cell(0, 3).chars[0] == 'E', "jumps cannot modify model cells or revision");
                        check(f.child_output.empty(), "jumps send no child bytes");
                    }
                }
            }
        }},
        {"viewmodel overview jumps preserve follow state and saved MAN origin", [] {
            for (const auto return_mode : {ViewportMode::Compact53x16, ViewportMode::Large40x12}) {
                for (const bool initially_following : {false, true}) {
                    Fixture f;
                    f.viewport.set_mode(return_mode);
                    f.viewport.pan(20, 8);
                    if (initially_following) f.viewport.toggle_follow();
                    f.viewport.set_mode(ViewportMode::Overview80x25);
                    f.model.feed("\x1b[25;80H");
                    for (const auto action : {LocalAction::JumpTop, LocalAction::JumpLeft,
                            LocalAction::JumpBottom, LocalAction::JumpRight}) {
                        for (int repeat = 0; repeat < 3; ++repeat) {
                            check(!f.vm.handle(local(action)), "overview jump must not quit");
                            position(f.viewport, 0, 0);
                            check(f.viewport.following() == initially_following &&
                                  f.viewport.mode() == ViewportMode::Overview80x25,
                                "overview jump leaves AUTO or MAN unchanged");
                        }
                    }
                    if (initially_following) f.vm.handle(local(LocalAction::ToggleFollow));
                    f.viewport.set_mode(return_mode);
                    f.vm.update_follow();
                    position(f.viewport, 20, 8);
                    check(!f.viewport.following() && f.child_output.empty(),
                        "overview jump preserves saved MAN origin and sends no bytes");
                }
            }
        }},
        {"help suppresses edge jumps in every mode without changing AUTO MAN or saved origin", [] {
            for (const auto mode : {ViewportMode::Compact53x16, ViewportMode::Large40x12,
                    ViewportMode::Overview80x25}) {
                for (const bool initially_following : {false, true}) {
                    Fixture f;
                    f.viewport.pan(20, 8);
                    if (initially_following) f.viewport.toggle_follow();
                    f.viewport.set_mode(mode);
                    f.model.feed("LIVE\x1b[25;80H");
                    const auto revision = f.model.revision();
                    f.vm.handle(local(LocalAction::ToggleHelp));
                    for (const auto action : {LocalAction::JumpTop, LocalAction::JumpLeft,
                            LocalAction::JumpBottom, LocalAction::JumpRight}) {
                        for (int repeat = 0; repeat < 3; ++repeat) {
                            check(!f.vm.handle(local(action)), "modal jump must not quit");
                            if (mode == ViewportMode::Overview80x25) position(f.viewport, 0, 0);
                            else position(f.viewport, 20, 8);
                            check(f.vm.help_visible() && f.viewport.mode() == mode &&
                                  f.viewport.following() == initially_following,
                                "help swallows jumps without changing viewport state");
                        }
                    }
                    check(f.child_output.empty() && f.model.revision() == revision &&
                          f.model.cursor().row == 24 && f.model.cursor().col == 79,
                        "modal jumps cannot change terminal or send bytes");
                    f.vm.handle(local(LocalAction::ToggleHelp));
                    if (mode == ViewportMode::Overview80x25) {
                        if (initially_following) f.viewport.toggle_follow();
                        f.viewport.set_mode(ViewportMode::Compact53x16);
                        position(f.viewport, 20, 8);
                    }
                }
            }
        }},
        {"edge jumps leave a connected real PTY and terminal cursor unchanged in every mode", [] {
            Fixture f;
            PtySession session;
            std::string error;
            check(session.start({"/bin/sh", "-c", "IFS= read -r line"}, error), error);
            const int descriptor = session.fd();
            f.model.set_output_callback([&](std::string_view bytes) {
                f.child_output.append(bytes);
                check(session.write(bytes), "accept terminal bytes into connected PTY");
            });
            f.model.feed("LIVE\x1b[25;80H");
            const auto revision = f.model.revision();
            for (const auto mode : {ViewportMode::Compact53x16, ViewportMode::Large40x12,
                    ViewportMode::Overview80x25}) {
                f.viewport.set_mode(mode);
                for (const auto action : {LocalAction::JumpTop, LocalAction::JumpLeft,
                        LocalAction::JumpBottom, LocalAction::JumpRight}) {
                    check(!f.vm.handle(local(action)), "connected jump must not quit");
                    check(f.child_output.empty(), "local jumps must never write to connected PTY");
                    check(session.fd() == descriptor && session.running(), "jumps cannot replace or close PTY");
                    pty_size(session);
                    check(TerminalModel::kCols == 80 && TerminalModel::kRows == 25 &&
                          f.model.cursor().row == 24 && f.model.cursor().col == 79 &&
                          f.model.cursor_visible(), "jumps preserve virtual dimensions and cursor");
                    check(f.model.revision() == revision && f.model.cell(0, 0).chars[0] == 'L' &&
                          f.model.cell(0, 3).chars[0] == 'E', "jumps leave terminal content unchanged");
                }
            }
        }}
    };
    int failures = 0;
    for (const auto& test : tests) {
        try { test.second(); std::cout << "PASS " << test.first << '\n'; }
        catch (const std::exception& error) {
            ++failures;
            std::cerr << "FAIL " << test.first << ": " << error.what() << '\n';
        }
    }
    std::cout << tests.size() - static_cast<size_t>(failures) << "/" << tests.size()
              << " viewmodel tests passed\n";
    return failures ? 1 : 0;
}
