#include "platform/terminal_keymap.h"
#include "platform/pty_session.h"
#include "model/terminal_model.h"
#include "viewmodel/terminal_viewmodel.h"

#include <cerrno>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <poll.h>
#include <stdexcept>
#include <string>
#include <string_view>
#include <termios.h>
#include <thread>
#include <unistd.h>
#include <vector>

using namespace terminal;
using namespace std::string_literals;
using Clock = std::chrono::steady_clock;

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}
std::string hex(std::string_view bytes) {
    constexpr char digits[] = "0123456789abcdef";
    std::string result;
    for (unsigned char byte : bytes) {
        result += digits[byte >> 4];
        result += digits[byte & 15];
    }
    return result;
}

// No shell, IME or cooked tty: NUL, ETX, LF, CR and DEL survive unchanged.
int child_reader(size_t wanted) {
    termios mode{};
    if (::tcgetattr(STDIN_FILENO, &mode) < 0) return 91;
    ::cfmakeraw(&mode);
    if (::tcsetattr(STDIN_FILENO, TCSANOW, &mode) < 0) return 92;
    std::cout << "READY\n" << std::flush;
    if (!std::cout) return 93;
    const auto deadline = Clock::now() + std::chrono::seconds(3);
    auto quiet_until = Clock::time_point::max();
    std::string received;
    while (Clock::now() < deadline) {
        if (received.size() >= wanted && quiet_until == Clock::time_point::max())
            quiet_until = Clock::now() + std::chrono::milliseconds(150);
        if (Clock::now() >= quiet_until) {
            std::cout << "HEX:" << hex(received) << '\n' << std::flush;
            return std::cout && received.size() == wanted ? 0 : 94;
        }
        pollfd descriptor{STDIN_FILENO, POLLIN, 0};
        const int ready = ::poll(&descriptor, 1, 20);
        if (ready < 0) { if (errno == EINTR) continue; return 95; }
        if (!ready) continue;
        char buffer[4096];
        const ssize_t count = ::read(STDIN_FILENO, buffer, sizeof(buffer));
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return 96;
        received.append(buffer, static_cast<size_t>(count));
        if (received.size() > 4096) return 97;
    }
    return 98;
}

void profile_test(bool cardputer) {
    struct Case { const char* name; unsigned short key; int modifiers; std::string bytes; int scan = -1; };
    const std::vector<Case> cases{
        {"Ctrl+I", KEY_I, VTERM_MOD_CTRL, "\t"},
        {"Ctrl+J", KEY_J, VTERM_MOD_CTRL, "\n"},
        {"Ctrl+M", KEY_M, VTERM_MOD_CTRL, "\r"},
        {"Ctrl+C", KEY_C, VTERM_MOD_CTRL, "\x03"},
        {"Ctrl+Space", KEY_SPACE, VTERM_MOD_CTRL, "\0"s},
        {"Ctrl+[", static_cast<unsigned short>(cardputer ? KEY_KPMINUS : KEY_LEFTBRACE),
            VTERM_MOD_CTRL, "\x1b", cardputer ? 0x16 : -1},
        {"Ctrl+2", KEY_2, VTERM_MOD_CTRL, "\0"s},
        {"Ctrl+3", KEY_3, VTERM_MOD_CTRL, "\x1b"},
        {"Ctrl+4", KEY_4, VTERM_MOD_CTRL, "\x1c"},
        {"Ctrl+5", KEY_5, VTERM_MOD_CTRL, "\x1d"},
        {"Ctrl+6", KEY_6, VTERM_MOD_CTRL, "\x1e"},
        {"Ctrl+7", KEY_7, VTERM_MOD_CTRL, "\x1f"},
        {"Ctrl+8", KEY_8, VTERM_MOD_CTRL, "\x7f"},
        {"Enter", KEY_ENTER, 0, "\r"},
        {"Tab", KEY_TAB, 0, "\t"},
        {"Shift+Space", KEY_SPACE, VTERM_MOD_SHIFT, " "},
        {"Shift+Tab", KEY_TAB, VTERM_MOD_SHIFT, "\x1b[Z"},
        {"Ctrl+Left", KEY_LEFT, VTERM_MOD_CTRL, "\x1b[1;5D"},
        {"Ctrl+Alt+J", KEY_J, VTERM_MOD_CTRL | VTERM_MOD_ALT, "\x1b\n"}
    };
    std::string expected;
    for (const auto& item : cases) expected += item.bytes;
    // Caps on/off x Shift on/off x kernel/timer x initial plus two repeats.
    expected += std::string(2 * 2 * 2 * 3, '\n');
    PtySession session;
    std::string error;
    check(session.start({"/proc/self/exe", "--child", std::to_string(expected.size())}, error), error);
    try {
        const auto deadline = Clock::now() + std::chrono::seconds(5);
        std::string output;
        const auto wait = [&](auto done) {
            do {
                output += session.poll();
                if (done()) return;
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            } while (Clock::now() < deadline);
            throw std::runtime_error("PTY deadline exceeded; output=" + output);
        };
        wait([&] { return output == "READY\n"; });
        TerminalModel model;
        Viewport viewport;
        TerminalViewModel viewmodel(model, viewport);
        std::string sent, prefix;
        bool accepted = true;
        model.set_output_callback([&](std::string_view bytes) {
            sent.append(bytes.data(), bytes.size());
            accepted = session.write(bytes) && accepted;
        });
        TerminalKeymap map([&](const TerminalInputEvent& event) {
            check(!viewmodel.handle(event), "keyboard input must not request shutdown");
        }, cardputer);
        map.set_repeat_timing(40, 10);
        std::uint64_t now = 0;
        const auto event = [&](unsigned short type, unsigned short code, int value) {
            input_event input{};
            input.type = type; input.code = code; input.value = value;
            map.process(input, ++now);
        };
        const auto key = [&](unsigned short code, int value) { event(EV_KEY, code, value); };
        const auto tap = [&](unsigned short code) { key(code, 1); key(code, 0); };
        const auto modifiers = [&](int mask, int value) {
            if (mask & VTERM_MOD_CTRL) key(KEY_LEFTCTRL, value);
            if (mask & VTERM_MOD_ALT) key(KEY_LEFTALT, value);
            if (mask & VTERM_MOD_SHIFT) key(KEY_LEFTSHIFT, value);
        };
        const auto exact = [&](const std::string& name) {
            check(accepted && sent == prefix, name + ": expected=" + hex(prefix) + " got=" + hex(sent));
        };
        for (const auto& item : cases) {
            modifiers(item.modifiers, 1);
            if (item.scan >= 0) event(EV_MSC, MSC_SCAN, item.scan);
            tap(item.key);
            modifiers(item.modifiers, 0);
            prefix += item.bytes;
            exact(item.name);
        }
        for (bool caps : {false, true}) {
            if (caps) tap(KEY_CAPSLOCK);
            for (bool shift : {false, true}) {
                const int mask = VTERM_MOD_CTRL | (shift ? VTERM_MOD_SHIFT : 0);
                modifiers(mask, 1);
                for (bool kernel : {true, false}) {
                    key(KEY_J, 1);
                    if (kernel) { key(KEY_J, 2); key(KEY_J, 2); }
                    map.advance(now += 40);
                    map.advance(now += 10);
                    if (!kernel) key(KEY_J, 2); // Timer ownership suppresses kernel duplicates.
                    prefix += std::string(3, '\n');
                    exact("Caps/Shift Ctrl+J repeats");
                    key(KEY_J, 0);
                    key(KEY_J, 2); // A stale repeat after release must also stay silent.
                    map.advance(now += 1000);
                    exact("Ctrl+J release stops all bytes");
                }
                modifiers(mask, 0);
            }
            if (caps) tap(KEY_CAPSLOCK);
        }
        check(prefix == expected, "all planned keyboard cases executed");
        wait([&] { return session.eof() && !session.running(); });
        check(output == "READY\nHEX:" + hex(expected) + "\n", "raw child byte mismatch: " + output);
        check(session.exit_code() == 0, "raw child must exit successfully");
        session.stop();
    } catch (...) {
        session.stop();
        throw;
    }
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 3 && std::string(argv[1]) == "--child")
        return child_reader(static_cast<size_t>(std::stoull(argv[2])));
    int failures = 0;
    for (bool cardputer : {true, false}) {
        const std::string name = cardputer ? "cardputer=true" : "cardputer=false";
        try { profile_test(cardputer); std::cout << "PASS keyboard -> raw PTY " << name << '\n'; }
        catch (const std::exception& error) {
            ++failures;
            std::cerr << "FAIL " << name << ": " << error.what() << '\n';
        }
    }
    return failures ? 1 : 0;
}
