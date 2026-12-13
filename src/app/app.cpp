/* Derived from M5Stack's CardputerZero Template. SPDX-License-Identifier: MIT */
#include "app.h"
#include "asset_manager.h"
#include "logger.h"
#include "pty_session.h"
#include "terminal_input.h"
#include "terminal_model.h"
#include "terminal_screen.h"
#include "terminal_viewmodel.h"
#include "terminal_viewport.h"
#include <chrono>
#include <csignal>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#if USE_DESKTOP
#include "desktop_simulator_frame.h"
#else
#if APP_USE_DRM
#include "src/drivers/display/drm/lv_linux_drm.h"
#else
#include "src/drivers/display/fb/lv_linux_fbdev.h"
#endif
#endif
#ifndef APP_FRAMEBUFFER_DEVICE
#define APP_FRAMEBUFFER_DEVICE "/dev/fb0"
#endif
#ifndef APP_DRM_DEVICE
#define APP_DRM_DEVICE "/dev/dri/card0"
#endif
#ifndef APP_DRM_CONNECTOR_ID
#define APP_DRM_CONNECTOR_ID -1
#endif
#ifndef APP_KEY_INPUT_DEVICE
#define APP_KEY_INPUT_DEVICE ""
#endif
#ifndef APP_VERSION
#define APP_VERSION "1.1"
#endif

namespace app {
namespace {
volatile std::sig_atomic_t stop_requested = 0;
void stop_signal(int) { stop_requested = 1; }
struct Options {
    bool demo = false, large = false, grab = true, help = false;
    bool overview = false, show_help = false;
    bool japanese_demo = false, no_system_font = false;
    int duration_ms = 0;
    std::string input = APP_KEY_INPUT_DEVICE;
    std::string framebuffer = APP_FRAMEBUFFER_DEVICE, drm = APP_DRM_DEVICE;
    std::string system_font;
    std::string capture, state_file;
    std::vector<std::string> command;
};
void help() {
    std::cout << "ZRTerm " APP_VERSION "\n"
        "Usage: zrterm [options] [-- command [args...]]\n"
        "  --input PATH       Explicit evdev keyboard (auto-detect by default)\n"
        "  --no-grab          Do not exclusively grab keyboard (media keys may leak)\n"
        "  --large            Start in 40x12 mode (default: 53x16)\n"
        "  --overview         Start in full 80x25 overview (tiny text)\n"
        "  --show-help        Start with the on-screen help open\n"
        "  --fb PATH          Framebuffer device in fbdev builds\n"
        "  --drm PATH         DRM device in DRM builds\n"
        "  --demo             Deterministic ANSI demonstration, without a child shell\n"
        "  --japanese-demo    Japanese fallback comparison, without a child shell\n"
        "  --no-system-font   Disable missing-glyph fallback (old BDF rendering)\n"
        "  --system-font PATH Use this existing font instead of automatic Noto lookup\n"
        "  --capture FILE     Save final native 320x170 frame as PNG\n"
        "  --quit-after MS    Exit after duration (testing)\n"
        "  --state-file FILE  Save final viewport/cursor state as JSON (testing)\n"
        "  --help             Show help without opening display/input\n"
        "Device: Fn+H help; Fn+Q follow; Fn+W/A/S/D pan; Fn+I/U larger/smaller.\n"
        "Shift+Fn+W/A/S/D jumps to the top/left/bottom/right edge in MAN.\n"
        "Sizes: 80x25 <-> 53x16 <-> 40x12 (stops at each end; no repeat).\n"
        "Desktop: hold Right Alt as Fn, or use the clickable virtual keyboard.\n"
        "Short ESC goes to the child; hold unmodified ESC for 3 seconds to exit.\n"
        "After 1 second: exit countdown overlay. Release ESC to cancel.\n"
        "In help, Fn+H or short ESC closes help without sending a child key.\n"
        "Fn+Esc exits immediately, including while help is open.\n"
        "Ctrl+C and Fn+F/Z/X/C go to the child terminal.\n";
}
bool parse(int argc, char** argv, Options& result, std::string& error) {
    for (int i=1; i<argc; ++i) {
        const std::string arg(argv[i]);
        if (arg == "--") {
            for (++i; i<argc; ++i) result.command.emplace_back(argv[i]);
            break;
        }
        if (arg == "--help" || arg == "-h") result.help = true;
        else if (arg == "--demo") result.demo = true;
        else if (arg == "--japanese-demo") { result.demo = true; result.japanese_demo = true; }
        else if (arg == "--large") { result.large = true; result.overview = false; }
        else if (arg == "--overview") { result.overview = true; result.large = false; }
        else if (arg == "--show-help") result.show_help = true;
        else if (arg == "--no-grab") result.grab = false;
        else if (arg == "--no-system-font") result.no_system_font = true;
        else if (arg == "--input" || arg == "--fb" || arg == "--drm" || arg == "--capture" || arg == "--state-file" || arg == "--quit-after" || arg == "--system-font") {
            if (i+1 >= argc) { error = "Missing value for " + arg; return false; }
            const std::string value(argv[++i]);
            if (arg == "--input") result.input = value;
            else if (arg == "--fb") result.framebuffer = value;
            else if (arg == "--drm") result.drm = value;
            else if (arg == "--capture") result.capture = value;
            else if (arg == "--state-file") result.state_file = value;
            else if (arg == "--system-font") result.system_font = value;
            else {
                try {
                    size_t used = 0; result.duration_ms = std::stoi(value,&used);
                    if (used != value.size() || result.duration_ms <= 0) throw std::invalid_argument("duration");
                } catch (...) { error = "--quit-after requires a positive integer"; return false; }
            }
        } else { error = "Unknown option: " + arg; return false; }
    }
    if (!result.capture.empty() && !result.duration_ms) result.duration_ms = 150;
    if (result.demo && !result.command.empty()) { error = "--demo cannot be combined with a child command"; return false; }
    return true;
}
std::string demo_screen() {
    std::string bytes = "\x1b[2J\x1b[H\x1b[?25l";
    const std::vector<std::string> rows = {
        "ZRTerm - virtual 80x25",
        "\x1b[36mABCDEFGHIJKLMNOPQRSTUVWXYZ abcdefghijklmnopqrstuvwxyz 0123456789\x1b[0m",
        "0O 1lI 2Z 5S 6G 8B [] {} () <> / \\ | _ - + =", "",
        "user@cardputerzero:~$ stty size", "25 80", "", "#include <stdio.h>", "", "int main(void) {",
        "    const char *name = \"Cardputer Zero\";",
        "    printf(\"Hello, %s!\\n\", name);", "    return 0;", "}", "",
        "\x1b[32mFn+Q\x1b[0m toggles cursor following (AUTO / MAN).",
        "\x1b[32mFn+W/A/S/D\x1b[0m pans locally. The child cursor does not move.",
        "\x1b[32mFn+I/U\x1b[0m zooms: 80x25 <-> 53x16 <-> 40x12. PTY stays 80x25.",
        "\x1b[32mFn+F/Z/X/C\x1b[0m sends ordinary arrows to the child.",
        "\x1b[32mFn+H\x1b[0m help; Fn+Esc exits; hold ESC 3s (release cancels).", "",
        "The right side of this 80-column line is outside the initial viewport. 0123456789",
        "user@cardputerzero:~$ ", "", ""
    };
    for (size_t r=0; r<rows.size(); ++r)
        bytes += "\x1b[" + std::to_string(r+1) + ";1H" + rows[r];
    return bytes + "\x1b[23;22H\x1b[?25h";
}
std::string japanese_demo_screen() {
    std::string bytes = "\x1b[2J\x1b[H\x1b[?25l";
    const std::vector<std::string> rows = {
        "ZRTerm - Japanese font trial",
        "ASCII: ABC xyz 0123456789 / | [] {}",
        "CJK: 日本語 漢字 本 語 日 字",
        "Kana: あいうえお カキクケコ",
        "Marks: が ぱ / か\u3099 は\u309a",
        "Halfwidth: ｱｲｳｴｵ ｶﾞ ﾊﾟ",
        "\x1b[36mColor: 日本語 あいうえお\x1b[0m",
        "\x1b[1mBold: 漢字 が ぱ\x1b[0m",
        "\x1b[4mUnderline: 日本語\x1b[0m",
        "Detail: 鬱 龍 鷹 齋 、。！？",
        "Fn+I/U: zoom; Fn+H: help",
        "Fn+Esc: exit"
    };
    for (size_t r=0; r<rows.size(); ++r)
        bytes += "\x1b[" + std::to_string(r+1) + ";1H" + rows[r];
    return bytes + "\x1b[H\x1b[?25l";
}
}

int Application::run(int argc, char** argv) {
    Options options;
    std::string error;
    if (!parse(argc,argv,options,error)) { std::cerr << error << '\n'; help(); return 2; }
    if (options.help) { help(); return 0; }
    logger::Logger::init(); logger::Logger::set_tag("zrterm");
    lv_init(); stop_requested = 0;
    std::signal(SIGINT,stop_signal); std::signal(SIGTERM,stop_signal); std::signal(SIGHUP,stop_signal);
    AssetManager assets;
#if USE_DESKTOP
    DesktopSimulatorFrame frame(assets);
    auto* display = frame.display();
#else
#if APP_USE_DRM
    auto* display = lv_linux_drm_create();
    if (display && lv_linux_drm_set_file(display,options.drm.c_str(),APP_DRM_CONNECTOR_ID) != LV_RESULT_OK) {
        lv_display_delete(display); display = nullptr;
    }
#else
    auto* display = lv_linux_fbdev_create();
    if (display && lv_linux_fbdev_set_file(display,options.framebuffer.c_str()) != LV_RESULT_OK) {
        lv_display_delete(display); display = nullptr;
    }
#endif
#endif
    if (!display) { std::cerr << "Display initialization failed\n"; return 1; }
    if (lv_display_get_horizontal_resolution(display) < 320 || lv_display_get_vertical_resolution(display) < 170) {
        std::cerr << "Display must provide at least 320x170 pixels\n"; return 1;
    }
    terminal::TerminalModel model;
    terminal::Viewport viewport;
    if (options.large) viewport.set_mode(terminal::ViewportMode::Large40x12);
    if (options.overview) viewport.set_mode(terminal::ViewportMode::Overview80x25);
    terminal::TerminalViewModel view_model(model,viewport);
    terminal::PtySession pty;
    terminal::TerminalEvdevInput input;
    bool running = true;
    std::string warning;
    bool fatal_error = false;
    const auto callback = [&](const terminal::TerminalInputEvent& event) {
        if (view_model.handle(event)) running = false;
#if USE_DESKTOP
        frame.set_terminal_modal(view_model.help_visible());
#else
        input.set_modal(view_model.help_visible());
#endif
    };
#if USE_DESKTOP
    frame.set_terminal_input_callback(callback);
#else
    if (!input.open(options.input,callback,error,options.grab)) {
        std::cerr << "Keyboard initialization failed: " << error << '\n';
        if (!options.demo) return 1;
        warning = "NO INPUT";
    }
    if (!options.grab) warning = "NO GRAB";
#endif
    if (options.show_help) {
        terminal::TerminalInputEvent help_event;
        help_event.kind = terminal::TerminalInputEvent::Kind::Local;
        help_event.action = terminal::LocalAction::ToggleHelp;
        callback(help_event);
    }
    terminal::TerminalScreen screen;
    const auto compact = assets.resolve("fonts/6x10.bdf"), large = assets.resolve("fonts/8x13.bdf");
    const auto overview = assets.resolve("fonts/4x6.bdf");
    if (!screen.load_fonts(compact.string(),large.string(),error,overview.string())) { std::cerr << error << '\n'; return 1; }
    if (options.no_system_font) screen.disable_system_font();
    else if (!screen.load_system_font(options.system_font,error)) {
        std::cerr << "System font fallback unavailable: " << error << '\n';
        if (warning.empty()) warning = "NO FONT";
    } else std::cerr << "System font fallback: " << screen.system_font_description() << '\n';
    if (options.demo) model.feed(options.japanese_demo ? japanese_demo_screen() : demo_screen());
    else {
        if (!pty.start(options.command,error)) { std::cerr << error << '\n'; return 1; }
        model.set_output_callback([&](std::string_view bytes) {
            if (!pty.write(bytes)) {
                warning = "PTY ERROR"; running = false; fatal_error = true;
                std::cerr << "PTY write failed: closed transport or queue limit exceeded\n";
            }
        });
    }
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    auto next_frame = start;
    auto child_exit = Clock::time_point{};
    while (running && !stop_requested) {
#if USE_DESKTOP
        if (!frame.process_events()) break;
#else
        input.poll();
        if (!input.active() && !options.demo) {
            warning = "INPUT LOST"; running = false; fatal_error = true;
            std::cerr << "Keyboard input failed: " << input.last_error() << '\n';
        }
#endif
        if (!options.demo) {
            const auto bytes = pty.poll();
            if (!bytes.empty()) model.feed(bytes);
            if (!pty.running()) {
                if (child_exit == Clock::time_point{}) child_exit = Clock::now();
                if (pty.eof() || Clock::now()-child_exit > std::chrono::milliseconds(250)) running = false;
            }
        }
        const auto now = Clock::now();
        if (now >= next_frame || !running) {
            model.flush_damage(); view_model.update_follow();
            const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now-start).count();
            screen.render(model,viewport,(elapsed/500)%2 == 0,warning,view_model.quit_hold_elapsed_ms(),
                          view_model.help_visible(),APP_VERSION,static_cast<uint32_t>(elapsed));
            next_frame = now + std::chrono::milliseconds(33);
        }
        lv_timer_handler();
        if (options.duration_ms && now-start >= std::chrono::milliseconds(options.duration_ms)) break;
        lv_delay_ms(5);
    }
    model.flush_damage(); view_model.update_follow();
    const auto final_elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-start).count();
    screen.render(model,viewport,true,warning,view_model.quit_hold_elapsed_ms(),view_model.help_visible(),APP_VERSION,
                  static_cast<uint32_t>(final_elapsed));
    int result = fatal_error ? 1 : 0;
    if (!options.capture.empty() && !screen.save_png(options.capture,error)) { std::cerr << error << '\n'; result = 1; }
    if (!options.state_file.empty()) {
        std::ofstream state(options.state_file);
        const auto cursor = model.cursor();
        state << "{\"terminal_columns\":80,\"terminal_rows\":25,\"columns\":" << viewport.columns()
            << ",\"rows\":" << viewport.rows() << ",\"x\":" << viewport.x() << ",\"y\":" << viewport.y()
            << ",\"follow\":" << (viewport.following()?"true":"false") << ",\"cursor_col\":" << cursor.col
            << ",\"cursor_row\":" << cursor.row
            << ",\"help_visible\":" << (view_model.help_visible()?"true":"false")
            << ",\"quit_hold_elapsed_ms\":" << view_model.quit_hold_elapsed_ms() << "}\n";
        if (!state) { std::cerr << "Could not write state file\n"; result = 1; }
    }
    model.set_output_callback({}); input.close();
    if (!options.demo && !pty.running() && pty.exit_code() != 0 && result == 0) result = pty.exit_code();
    pty.stop();
    return result;
}
} // namespace app
