#include "platform/pty_session.h"

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <sys/ioctl.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <termios.h>
#include <thread>
#include <unistd.h>
#include <vector>

using terminal::PtySession;
using namespace std::string_literals;
using Clock = std::chrono::steady_clock;

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}
std::string self_path() {
    char buffer[4096];
    const ssize_t count = ::readlink("/proc/self/exe", buffer, sizeof(buffer));
    check(count > 0 && count < static_cast<ssize_t>(sizeof(buffer)), "read /proc/self/exe");
    return std::string(buffer, static_cast<size_t>(count));
}
bool write_all(int descriptor, std::string_view bytes) {
    while (!bytes.empty()) {
        const ssize_t count = ::write(descriptor, bytes.data(), bytes.size());
        if (count > 0) bytes.remove_prefix(static_cast<size_t>(count));
        else if (count < 0 && errno == EINTR) continue;
        else return false;
    }
    return true;
}
uint64_t hash_bytes(std::string_view bytes, uint64_t hash = 14695981039346656037ULL) {
    for (const unsigned char byte : bytes) { hash ^= byte; hash *= 1099511628211ULL; }
    return hash;
}
std::string wait_until(PtySession& session, const std::function<bool(const std::string&)>& done, int timeout_ms = 5000) {
    std::string output;
    const auto deadline = Clock::now() + std::chrono::milliseconds(timeout_ms);
    do {
        output += session.poll();
        if (done(output)) return output;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    } while (Clock::now() < deadline);
    throw std::runtime_error("PTY timeout; collected " + std::to_string(output.size()) + " bytes: " + output.substr(0, 256));
}
std::string drain(PtySession& session) {
    return wait_until(session, [&](const std::string&) { return session.eof() && !session.running(); });
}

// A real exec'd child, independent of Python and /usr/bin utilities. Raw mode
// allows testing binary data including NUL, Ctrl+C and CR without tty cooking.
int child_reader(size_t wanted) {
    struct termios mode{};
    if (::tcgetattr(STDIN_FILENO, &mode) < 0) return 91;
    ::cfmakeraw(&mode);
    if (::tcsetattr(STDIN_FILENO, TCSANOW, &mode) < 0) return 92;
    struct winsize size{};
    if (::ioctl(STDIN_FILENO, TIOCGWINSZ, &size) < 0) return 93;
    if (!write_all(STDOUT_FILENO, "READY:" + std::to_string(size.ws_row) + ":" + std::to_string(size.ws_col) + "\n")) return 94;
    std::this_thread::sleep_for(std::chrono::milliseconds(250));
    uint64_t hash = 14695981039346656037ULL;
    size_t received = 0;
    char buffer[4096];
    while (received < wanted) {
        const ssize_t count = ::read(STDIN_FILENO, buffer, std::min(sizeof(buffer), wanted - received));
        if (count > 0) {
            hash = hash_bytes(std::string_view(buffer, static_cast<size_t>(count)), hash);
            received += static_cast<size_t>(count);
        } else if (count < 0 && errno == EINTR) continue;
        else return 95;
    }
    if (!write_all(STDOUT_FILENO, "DONE:" + std::to_string(received) + ":" + std::to_string(hash) + "\n")) return 96;
    return 0;
}
int child_output() {
    struct termios mode{};
    if (::tcgetattr(STDIN_FILENO, &mode) < 0) return 91;
    ::cfmakeraw(&mode);
    if (::tcsetattr(STDIN_FILENO, TCSANOW, &mode) < 0) return 92;
    for (int i = 0; i < 128; ++i)
        if (!write_all(STDOUT_FILENO, std::string(8192, static_cast<char>('A' + i % 26)))) return 93;
    return 23;
}

int child_foreground() {
    int ready[2];
    if (::pipe(ready) < 0) return 91;
    const pid_t leaf = ::fork();
    if (leaf < 0) return 92;
    if (leaf == 0) {
        ::close(ready[0]);
        if (::setpgid(0, 0) < 0) _exit(93);
        ::signal(SIGHUP, SIG_IGN);
        ::signal(SIGTERM, SIG_IGN);
        write_all(ready[1], "R");
        ::close(ready[1]);
        for (;;) ::pause();
    }
    ::close(ready[1]);
    char marker;
    if (::read(ready[0], &marker, 1) != 1) return 94;
    ::close(ready[0]);
    if (::tcsetpgrp(STDIN_FILENO, leaf) < 0) return 95;
    if (!write_all(STDOUT_FILENO, "LEAF:" + std::to_string(leaf) + "\n")) return 96;
    for (;;) ::pause(); // root dies on HUP; leaf deliberately does not
}
}

int main(int argc, char** argv) {
    if (argc == 3 && std::string(argv[1]) == "--child-reader")
        return child_reader(static_cast<size_t>(std::stoull(argv[2])));
    if (argc == 2 && std::string(argv[1]) == "--child-output") return child_output();
    if (argc == 2 && std::string(argv[1]) == "--child-foreground") return child_foreground();

    const std::vector<std::pair<std::string, std::function<void()>>> tests{
        {"forkpty shell size environment and exit status", [] {
            PtySession session;
            std::string error;
            check(session.eof() && !session.running() && session.exit_code() == -1, "inactive defaults");
            check(session.start({"/bin/sh", "-c", "stty size; printf 'ENV:%s:%s:%s:%s\\n' \"$TERM\" \"$COLORTERM\" \"$LINES\" \"$COLUMNS\"; printf 'shell output\\n'; exit 7"}, error), error);
            check((::fcntl(session.fd(), F_GETFL) & O_NONBLOCK) != 0, "nonblocking master");
            check((::fcntl(session.fd(), F_GETFD) & FD_CLOEXEC) != 0, "close-on-exec master");
            const std::string output = drain(session);
            check(output.find("25 80") != std::string::npos, "stty size must be 25 80");
            check(output.find("ENV:xterm-256color:truecolor:25:80") != std::string::npos, "child environment");
            check(output.find("shell output") != std::string::npos && session.exit_code() == 7, "output and status retained");
            check(session.fd() == -1 && !session.write("after EOF"), "EOF closes and refuses writes");
        }},
        {"interactive shell input and FIFO text", [] {
            PtySession session;
            std::string error;
            check(session.start({"/bin/sh", "-c", "stty -echo; printf READY; IFS= read -r line; printf 'REPLY:%s\\n' \"$line\""}, error), error);
            const auto ready = wait_until(session, [](const std::string& text) { return text.find("READY") != std::string::npos; });
            check(session.write("hello ") && session.write("shell\n"), "enqueue shell input");
            const auto output = ready + drain(session);
            check(output.find("REPLY:hello shell") != std::string::npos && session.exit_code() == 0, "shell input reaches PTY");
        }},
        {"binary partial writes queued losslessly and queue overflow atomic", [] {
            PtySession session;
            std::string error;
            std::string data(512 * 1024, '\0');
            for (size_t i = 0; i < data.size(); ++i) data[i] = static_cast<char>((i * 31 + i / 97) & 255);
            const std::string first = "BEGIN\0chunk"s;
            const std::string last = "END\0tail"s;
            const std::string combined = first + data + last;
            check(session.start({self_path(), "--child-reader", std::to_string(combined.size())}, error), error);
            const std::string ready = wait_until(session, [](const std::string& text) { return text.find("READY:25:80\n") != std::string::npos; });
            const auto begin = Clock::now();
            check(session.write(first) && session.write(data), "accept data exceeding kernel queue");
            check(!session.write(std::string(8 * 1024 * 1024 + 1, 'X')), "oversized enqueue rejected atomically");
            check(session.write(last), "append after rejected write");
            check(Clock::now() - begin < std::chrono::milliseconds(200), "write must not wait for sleeping child");
            const std::string output = ready + drain(session);
            check(output.find("DONE:" + std::to_string(combined.size()) + ":" + std::to_string(hash_bytes(combined))) != std::string::npos,
                "partial-write binary checksum and FIFO order");
            check(session.exit_code() == 0, "reader child succeeded");
        }},
        {"bounded drain and trailing child output", [] {
            PtySession session;
            std::string error;
            check(session.start({self_path(), "--child-output"}, error), error);
            std::string output;
            const auto deadline = Clock::now() + std::chrono::seconds(5);
            while ((!session.eof() || session.running()) && Clock::now() < deadline) {
                const auto chunk = session.poll();
                check(chunk.size() <= 256 * 1024, "poll drain is bounded");
                output += chunk;
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            check(session.eof() && !session.running(), "large output completes");
            check(output.size() == 128 * 8192, "all trailing output retained after exit");
            for (int i = 0; i < 128; ++i)
                check(output.substr(static_cast<size_t>(i) * 8192, 8192) == std::string(8192, static_cast<char>('A' + i % 26)), "output bytes and order");
            check(session.exit_code() == 23, "large output exit status");
        }},
        {"exec errors invalid arguments and restart", [] {
            PtySession session;
            std::string error;
            check(!session.start({"/definitely/no/such/executable"}, error) && !error.empty(), "exec error reported synchronously");
            check(session.eof() && !session.running() && session.fd() == -1, "failed exec cleaned");
            check(!session.start({std::string("bad\0name", 8)}, error), "NUL arguments rejected");
            check(session.start({"sh", "-c", "printf PATH_OK"}, error), error);
            check(drain(session).find("PATH_OK") != std::string::npos, "PATH lookup works");
            check(session.start({"/bin/sh", "-c", "exit 4"}, error), error);
            drain(session); check(session.exit_code() == 4, "restart status resets");
        }},
        {"exclusive session and bounded signal escalation cleanup", [] {
            PtySession session;
            std::string error;
            check(session.start({"/bin/sh", "-c", "trap '' HUP TERM; printf READY; while :; do sleep 1; done"}, error), error);
            wait_until(session, [](const std::string& text) { return text.find("READY") != std::string::npos; });
            check(!session.start({"/bin/sh"}, error) && !error.empty(), "active session cannot be replaced");
            const auto start = Clock::now();
            session.stop();
            check(Clock::now() - start < std::chrono::seconds(1), "cleanup is bounded");
            check(!session.running() && session.eof() && session.fd() == -1, "child reaped and descriptor closed");
            check(session.exit_code() == 128 + SIGKILL, "ignored HUP/TERM escalated to KILL");
            session.stop(); // Idempotent, and must never signal the parent group.
        }},
        {"foreground group killed even after shell exits", [] {
            // Adopt this specific orphan so the test can prove/reap its exit
            // rather than relying on container PID 1's zombie handling.
            check(::prctl(PR_SET_CHILD_SUBREAPER, 1) == 0, "enable test subreaper");
            PtySession session;
            std::string error;
            check(session.start({self_path(), "--child-foreground"}, error), error);
            const auto output = wait_until(session, [](const std::string& text) { return text.find("LEAF:") != std::string::npos && text.find('\n') != std::string::npos; });
            const auto begin = output.find("LEAF:") + 5;
            const pid_t leaf = static_cast<pid_t>(std::stoi(output.substr(begin)));
            session.stop();
            int status = 0;
            const auto deadline = Clock::now() + std::chrono::seconds(1);
            pid_t reaped = 0;
            do {
                reaped = ::waitpid(leaf, &status, WNOHANG);
                if (reaped == leaf) break;
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            } while (Clock::now() < deadline);
            if (reaped != leaf) { ::kill(leaf, SIGKILL); ::waitpid(leaf, &status, 0); }
            ::prctl(PR_SET_CHILD_SUBREAPER, 0);
            check(reaped == leaf && WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL,
                "ignoring foreground job must be killed/reaped despite root HUP exit");
            check(!session.running() && session.exit_code() == 128 + SIGHUP, "root HUP status preserved");
        }},
        {"signal exit code", [] {
            PtySession session;
            std::string error;
            check(session.start({"/bin/sh", "-c", "kill -TERM $$"}, error), error);
            drain(session);
            check(session.exit_code() == 128 + SIGTERM, "signal mapped to 128+signal");
        }},
        {"empty argv uses SHELL", [] {
            const char* old = std::getenv("SHELL");
            const bool had_shell = old != nullptr;
            const std::string previous = old ? old : "";
            ::setenv("SHELL", "/bin/sh", 1);
            PtySession session;
            std::string error;
            const bool started = session.start({}, error);
            if (had_shell) ::setenv("SHELL", previous.c_str(), 1); else ::unsetenv("SHELL");
            check(started, error);
            check(session.write("stty size; printf EMPTY_OK; exit 0\n"), "default shell input");
            const auto output = drain(session);
            check(output.find("25 80") != std::string::npos && output.find("EMPTY_OK") != std::string::npos, "default shell executes");
        }}
    };
    int failures = 0;
    for (const auto& test : tests) {
        try { test.second(); std::cout << "PASS " << test.first << '\n'; }
        catch (const std::exception& error) { ++failures; std::cerr << "FAIL " << test.first << ": " << error.what() << '\n'; }
    }
    std::cout << tests.size() - static_cast<size_t>(failures) << "/" << tests.size() << " PTY tests passed\n";
    return failures ? 1 : 0;
}
