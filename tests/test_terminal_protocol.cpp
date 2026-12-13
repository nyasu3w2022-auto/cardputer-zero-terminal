#include "model/terminal_model.h"
#include "platform/pty_session.h"

#include <cerrno>
#include <chrono>
#include <iostream>
#include <poll.h>
#include <stdexcept>
#include <string>
#include <string_view>
#include <termios.h>
#include <thread>
#include <unistd.h>

using namespace terminal;
using Clock = std::chrono::steady_clock;

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}
bool emit(std::string_view bytes) {
    while (!bytes.empty()) {
        const auto count = ::write(STDOUT_FILENO, bytes.data(), bytes.size());
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return false;
        bytes.remove_prefix(static_cast<size_t>(count));
    }
    return true;
}
bool reply_is(std::string_view expected) {
    std::string received;
    const auto deadline = Clock::now() + std::chrono::seconds(2);
    while (received.size() < expected.size() && Clock::now() < deadline) {
        pollfd descriptor{STDIN_FILENO, POLLIN, 0};
        const int ready = ::poll(&descriptor, 1, 20);
        if (ready < 0 && errno == EINTR) continue;
        if (ready < 0) return false;
        if (!ready) continue;
        char bytes[256];
        const auto count = ::read(STDIN_FILENO, bytes, sizeof(bytes));
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return false;
        received.append(bytes, static_cast<size_t>(count));
    }
    return received == expected;
}

// A real raw PTY child, not an IME-specific shim. Overlay transactions mirror
// the save/CUP/no-wrap/draw/restore pattern used by ordinary CLI overlays.
int protocol_child() {
    termios mode{};
    if (::tcgetattr(STDIN_FILENO, &mode) < 0) return 90;
    ::cfmakeraw(&mode);
    if (::tcsetattr(STDIN_FILENO, TCSANOW, &mode) < 0) return 91;
    if (!emit("\x1b" "c\x1b[6;4H\x1b[6n") || !reply_is("\x1b[6;4R")) return 92;
    for (const auto text : {"[a]", "[ab]", "[abc]"}) {
        if (!emit(std::string("\x1b[s\x1b[6;4H\x1b[?7l") + text +
                  "\x1b[?7h\x1b[u\x1b[6n") || !reply_is("\x1b[6;4R")) return 93;
        if (!emit("\x1b[s\x1b[6;4H\x1b[?7l         \x1b[?7h\x1b[u\x1b[6n") ||
            !reply_is("\x1b[6;4R")) return 94;
    }
    if (!emit("\x1b[5;20r\x1b[?6h\x1b[2;3H\x1b[6n") ||
        !reply_is("\x1b[2;3R")) return 95;
    if (!emit("\x1b[?6l\x1b[6;4H\x1b[6n") || !reply_is("\x1b[6;4R")) return 96;
    if (!emit("\x1b[?5h\x1b[?1049hALT\x1b" "c\x1b[6n") ||
        !reply_is("\x1b[1;1R")) return 97;
    // In-order pipelined responses travel through the same FIFO as keys.
    if (!emit("\x1b[5n\x1b[18t\x1b[6n") ||
        !reply_is("\x1b[0n\x1b[8;25;80t\x1b[1;1R")) return 98;
    if (!emit("\x1b[?1049hNEW\x1b[?1049l\x1b[HSUCCESS")) return 99;
    return 0;
}

void run_protocol(bool bytewise) {
    PtySession session;
    std::string error;
    check(session.start({"/proc/self/exe", "--child"}, error), error);
    TerminalModel model;
    bool accepted = true;
    size_t responses = 0;
    model.set_output_callback([&](std::string_view bytes) {
        ++responses;
        accepted = session.write(bytes) && accepted;
    });
    const auto deadline = Clock::now() + std::chrono::seconds(8);
    while (Clock::now() < deadline) {
        const auto bytes = session.poll();
        if (bytewise) {
            for (const char byte : bytes) model.feed(std::string_view(&byte, 1));
        } else {
            model.feed(bytes);
        }
        if (!session.running() && session.eof()) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    check(session.eof() && !session.running(), "protocol child must finish within deadline");
    check(session.exit_code() == 0, "protocol child exit=" + std::to_string(session.exit_code()));
    check(accepted && responses >= 13, "all terminal replies must be accepted by PTY FIFO");
    check(!model.alternate_screen(), "RIS and later alternate cycle leave main screen selected");
    const std::string expected = "SUCCESS";
    for (size_t col = 0; col < expected.size(); ++col) {
        const auto cell = model.cell(0, static_cast<int>(col));
        check(cell.chars[0] == static_cast<unsigned char>(expected[col]), "main screen sentinel");
        check(!cell.attrs.reverse, "RIS clears full-screen reverse in rendered cells");
    }
    session.stop();
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--child") return protocol_child();
    int failures = 0;
    for (const bool bytewise : {false, true}) {
        const std::string name = bytewise ? "bytewise" : "bulk";
        try {
            run_protocol(bytewise);
            std::cout << "PASS terminal protocol -> real raw PTY " << name << '\n';
        } catch (const std::exception& error) {
            ++failures;
            std::cerr << "FAIL " << name << ": " << error.what() << '\n';
        }
    }
    return failures ? 1 : 0;
}
