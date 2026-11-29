#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "pty_session.h"
#include "model/terminal_model.h"

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <climits>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <pty.h>
#include <pwd.h>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

namespace terminal {
namespace {
constexpr size_t kMaxQueued = 8 * 1024 * 1024;
constexpr size_t kWriteBudget = 64 * 1024;
constexpr size_t kReadBudget = 256 * 1024;
constexpr int kMaxOperations = 64;

bool replaced_environment(const std::string& item) {
    return item.compare(0, 5, "TERM=") == 0 ||
           item.compare(0, 10, "COLORTERM=") == 0 ||
           item.compare(0, 6, "LINES=") == 0 ||
           item.compare(0, 8, "COLUMNS=") == 0 ||
           item.compare(0, 5, "HOME=") == 0 ||
           item.compare(0, 4, "PWD=") == 0;
}

bool starting_home(std::string& home, std::string& error) {
    const char* configured = std::getenv("HOME");
    if (configured && *configured) home = configured;
    else {
        // Resolve account data before fork: NSS lookup is not child-side safe.
        std::vector<char> buffer(16384);
        struct passwd account{};
        struct passwd* result = nullptr;
        int status = 0;
        while ((status = ::getpwuid_r(::getuid(), &account, buffer.data(), buffer.size(), &result)) == ERANGE &&
               buffer.size() < 1024 * 1024) buffer.resize(buffer.size() * 2);
        if (status != 0 || !result || !result->pw_dir || !*result->pw_dir) {
            error = "PTY home directory lookup failed";
            if (status) error += std::string(": ") + std::strerror(status);
            return false;
        }
        home = result->pw_dir;
    }
    if (home.empty() || home.front() != '/') {
        error = "PTY HOME must be an absolute directory path";
        return false;
    }
    return true;
}

// All child-side actions below use async-signal-safe syscalls. Environment,
// argv, home, executable candidates and fallback fd bounds are prepared BEFORE fork.
[[noreturn]] void child_failed(int error_fd, int reason) {
    const char* data = reinterpret_cast<const char*>(&reason);
    size_t left = sizeof(reason);
    while (left) {
        const ssize_t count = ::write(error_fd, data, left);
        if (count > 0) { data += count; left -= static_cast<size_t>(count); }
        else if (count < 0 && errno == EINTR) continue;
        else break;
    }
    _exit(127);
}

void signal_group(pid_t group, int signal) {
    if (group > 1 && group != getpgrp()) ::kill(-group, signal);
}

bool group_alive(pid_t group) {
    if (group <= 1 || group == getpgrp()) return false;
    return ::kill(-group, 0) == 0 || errno == EPERM;
}

} // namespace

PtySession::~PtySession() { stop(); }

bool PtySession::start(const std::vector<std::string>& arguments, std::string& error) {
    error.clear();
    reap();
    if (child_pid_ > 0 || master_fd_ >= 0) {
        error = "PTY session is already active; stop it before restarting";
        return false;
    }
    std::vector<std::string> argv = arguments;
    if (argv.empty()) {
        const char* shell = std::getenv("SHELL");
        argv.emplace_back(shell && *shell ? shell : "/bin/sh");
    }
    if (argv[0].empty()) {
        error = "PTY executable name is empty";
        return false;
    }
    for (const auto& argument : argv) {
        if (argument.find('\0') != std::string::npos) {
            error = "PTY argument contains a NUL byte";
            return false;
        }
    }
    std::string home;
    if (!starting_home(home, error)) return false;
    std::vector<char*> argv_pointers;
    for (auto& argument : argv) argv_pointers.push_back(argument.data());
    argv_pointers.push_back(nullptr);

    std::vector<std::string> environment;
    for (char** item = environ; item && *item; ++item) {
        std::string value(*item);
        if (!replaced_environment(value)) environment.push_back(std::move(value));
    }
    environment.emplace_back("TERM=xterm-256color");
    environment.emplace_back("COLORTERM=truecolor");
    environment.emplace_back("LINES=25");
    environment.emplace_back("COLUMNS=80");
    environment.emplace_back("HOME=" + home);
    environment.emplace_back("PWD=" + home);
    std::vector<char*> environment_pointers;
    for (auto& item : environment) environment_pointers.push_back(item.data());
    environment_pointers.push_back(nullptr);

    std::vector<std::string> candidates;
    if (argv[0].find('/') != std::string::npos) {
        candidates.push_back(argv[0]);
    } else {
        const char* path_env = std::getenv("PATH");
        const std::string path = path_env ? path_env : "/usr/local/bin:/usr/bin:/bin";
        size_t begin = 0;
        do {
            const size_t end = path.find(':', begin);
            const std::string directory = path.substr(begin, end - begin);
            candidates.push_back((directory.empty() ? "." : directory) + "/" + argv[0]);
            if (end == std::string::npos) break;
            begin = end + 1;
        } while (true);
    }
    struct rlimit limit{};
    const rlim_t descriptor_limit = getrlimit(RLIMIT_NOFILE, &limit) == 0
        ? limit.rlim_max : static_cast<rlim_t>(65536);
    const int close_bound = descriptor_limit == RLIM_INFINITY
        ? 1048576 : static_cast<int>(std::min<rlim_t>(descriptor_limit, INT_MAX));

    // Blocking CLOEXEC pipe: a successful exec produces EOF; failures transmit
    // errno. Parent uses poll with a deadline, never an unbounded blocking read.
    int errors[2];
    if (::pipe2(errors, O_CLOEXEC) < 0) {
        error = std::string("PTY exec pipe: ") + std::strerror(errno);
        return false;
    }
    // forkpty's login_tty overwrites descriptors 0..2 in the child. A GUI
    // launched without stdio may otherwise place our error pipe there.
    for (int& descriptor : errors) {
        if (descriptor >= 3) continue;
        const int relocated = ::fcntl(descriptor, F_DUPFD_CLOEXEC, 3);
        if (relocated < 0) {
            const int reason = errno;
            ::close(errors[0]);
            ::close(errors[1]);
            error = std::string("PTY exec pipe relocation: ") + std::strerror(reason);
            return false;
        }
        ::close(descriptor);
        descriptor = relocated;
    }
    struct winsize size{};
    size.ws_row = TerminalModel::kRows;
    size.ws_col = TerminalModel::kCols;
    const pid_t pid = ::forkpty(&master_fd_, nullptr, nullptr, &size);
    if (pid < 0) {
        const int reason = errno;
        ::close(errors[0]);
        ::close(errors[1]);
        master_fd_ = -1;
        error = std::string("forkpty: ") + std::strerror(reason);
        return false;
    }
    if (pid == 0) {
        ::close(errors[0]);
        // Keep only stdin/stdout/stderr and an exec-error descriptor. Also
        // prevent the child inheriting application input/LVGL file handles.
        int report_fd = errors[1];
        if (report_fd != 3) {
            if (::dup3(report_fd, 3, O_CLOEXEC) < 0) child_failed(report_fd, errno);
            ::close(report_fd);
            report_fd = 3;
        }
        bool closed_range = false;
#ifdef SYS_close_range
        closed_range = ::syscall(SYS_close_range, 4U, UINT_MAX, 0U) == 0;
#endif
        if (!closed_range)
            for (int descriptor = 4; descriptor < close_bound; ++descriptor) ::close(descriptor);

        // A GUI host may have ignored/blocked signals. Shells must inherit
        // ordinary signal disposition (SIGCHLD included), not the host's.
        struct sigaction action{};
        action.sa_handler = SIG_DFL;
        ::sigemptyset(&action.sa_mask);
        for (int signal = 1; signal < NSIG; ++signal)
            if (signal != SIGKILL && signal != SIGSTOP) ::sigaction(signal, &action, nullptr);
        sigset_t empty;
        ::sigemptyset(&empty);
        ::sigprocmask(SIG_SETMASK, &empty, nullptr);

        // Change only the child: launcher cwd must not determine shell cwd,
        // and the GUI's own relative asset/capture paths must remain unchanged.
        if (::chdir(home.c_str()) < 0) child_failed(report_fd, errno);

        int reason = ENOENT;
        bool permission_denied = false;
        for (const auto& candidate : candidates) {
            ::execve(candidate.c_str(), argv_pointers.data(), environment_pointers.data());
            reason = errno;
            if (reason == EACCES) permission_denied = true;
            else if (reason != ENOENT && reason != ENOTDIR) break;
        }
        if ((reason == ENOENT || reason == ENOTDIR) && permission_denied) reason = EACCES;
        child_failed(report_fd, reason);
    }

    child_pid_ = pid;
    exit_code_ = -1;
    eof_ = false;
    output_queue_.clear();
    output_offset_ = queued_bytes_ = 0;
    ::close(errors[1]);
    const int flags = ::fcntl(master_fd_, F_GETFL);
    const int descriptor_flags = ::fcntl(master_fd_, F_GETFD);
    if (flags < 0 || descriptor_flags < 0 ||
        ::fcntl(master_fd_, F_SETFL, flags | O_NONBLOCK) < 0 ||
        ::fcntl(master_fd_, F_SETFD, descriptor_flags | FD_CLOEXEC) < 0) {
        const int reason = errno;
        ::close(errors[0]);
        error = std::string("PTY nonblocking setup: ") + std::strerror(reason);
        stop();
        return false;
    }

    int exec_error = 0;
    bool success = false;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (std::chrono::steady_clock::now() < deadline) {
        struct pollfd descriptor{errors[0], POLLIN | POLLHUP, 0};
        const int ready = ::poll(&descriptor, 1, 50);
        if (ready < 0) {
            if (errno == EINTR) continue;
            exec_error = errno;
            break;
        }
        if (ready == 0) continue;
        const ssize_t count = ::read(errors[0], &exec_error, sizeof(exec_error));
        if (count == 0) { success = true; break; }
        if (count == static_cast<ssize_t>(sizeof(exec_error))) break;
        if (count < 0 && errno == EINTR) continue;
        exec_error = count < 0 ? errno : EIO;
        break;
    }
    ::close(errors[0]);
    if (!success) {
        if (exec_error == 0) exec_error = ETIMEDOUT;
        error = std::string("PTY start ") + argv[0] + " in " + home + ": " + std::strerror(exec_error);
        stop();
        return false;
    }
    return true;
}

bool PtySession::flush_output() {
    if (master_fd_ < 0 || eof_) return false;
    size_t budget = kWriteBudget;
    for (int operation = 0; operation < kMaxOperations && budget && !output_queue_.empty(); ++operation) {
        const auto& front = output_queue_.front();
        const size_t amount = std::min(budget, front.size() - output_offset_);
        const ssize_t count = ::write(master_fd_, front.data() + output_offset_, amount);
        if (count > 0) {
            const size_t written = static_cast<size_t>(count);
            output_offset_ += written;
            queued_bytes_ -= written;
            budget -= written;
            if (output_offset_ == front.size()) {
                output_queue_.pop_front();
                output_offset_ = 0;
            }
        } else if (count < 0 && errno == EINTR) {
            continue;
        } else if (count == 0 || (count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))) {
            return true; // Unwritten suffix remains queued, in FIFO order.
        } else {
            // The slave may have closed, but there can still be unread master
            // output. Do not close/discard it: poll() drains before marking EOF.
            return false;
        }
    }
    return true;
}

bool PtySession::write(std::string_view bytes) {
    if (master_fd_ < 0 || eof_) return false;
    if (bytes.size() > kMaxQueued - queued_bytes_) return false;
    if (!bytes.empty()) {
        output_queue_.emplace_back(bytes);
        queued_bytes_ += bytes.size();
    }
    return flush_output();
}

std::string PtySession::poll() {
    std::string result;
    if (master_fd_ < 0) { reap(); return result; }
    flush_output();
    char buffer[8192];
    size_t remaining = kReadBudget;
    for (int operation = 0; operation < kMaxOperations && remaining; ++operation) {
        const ssize_t count = ::read(master_fd_, buffer, std::min(remaining, sizeof(buffer)));
        if (count > 0) {
            result.append(buffer, static_cast<size_t>(count));
            remaining -= static_cast<size_t>(count);
        } else if (count < 0 && errno == EINTR) {
            continue;
        } else if (count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            break;
        } else {
            // Linux PTY EOF is usually EIO, rather than a zero-length read.
            close_master();
            break;
        }
    }
    if (master_fd_ >= 0) flush_output();
    reap();
    return result;
}

void PtySession::close_master() {
    if (master_fd_ >= 0) ::close(master_fd_);
    master_fd_ = -1;
    eof_ = true;
    output_queue_.clear();
    output_offset_ = queued_bytes_ = 0;
}

void PtySession::reap() {
    if (child_pid_ <= 0) return;
    int status = 0;
    for (int attempts = 0; attempts < kMaxOperations; ++attempts) {
        const pid_t result = ::waitpid(child_pid_, &status, WNOHANG);
        if (result == child_pid_) {
            if (WIFEXITED(status)) exit_code_ = WEXITSTATUS(status);
            else if (WIFSIGNALED(status)) exit_code_ = 128 + WTERMSIG(status);
            child_pid_ = -1;
            return;
        }
        if (result < 0 && errno == EINTR) continue;
        if (result < 0 && errno == ECHILD) child_pid_ = -1;
        return;
    }
}

bool PtySession::running() { reap(); return child_pid_ > 0; }
bool PtySession::eof() const { return eof_; }
int PtySession::exit_code() const { return exit_code_; }
int PtySession::fd() const { return master_fd_; }

bool PtySession::wait_for_exit(int milliseconds, pid_t foreground, pid_t shell_group) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds);
    do {
        reap();
        if (child_pid_ <= 0 && !group_alive(foreground) && !group_alive(shell_group)) return true;
        ::poll(nullptr, 0, 5);
    } while (std::chrono::steady_clock::now() < deadline);
    reap();
    return child_pid_ <= 0 && !group_alive(foreground) && !group_alive(shell_group);
}

void PtySession::stop() {
    // Get the foreground job while the master still proves ownership of this
    // PTY. An interactive shell's foreground job can use a different group.
    const pid_t foreground = master_fd_ >= 0 ? ::tcgetpgrp(master_fd_) : -1;
    const pid_t shell_group = child_pid_;
    signal_group(foreground, SIGHUP);
    if (shell_group > 0 && shell_group != foreground) signal_group(shell_group, SIGHUP);
    close_master();
    if (child_pid_ <= 0 && !group_alive(foreground)) return;
    // Avoid killing the host's process group if forkpty failed before setsid.
    // The direct PID fallback also covers that early-child failure window.
    if (child_pid_ > 0) ::kill(child_pid_, SIGHUP);
    if (wait_for_exit(100, foreground, shell_group)) return;
    signal_group(foreground, SIGTERM);
    signal_group(shell_group, SIGTERM);
    if (child_pid_ > 0) ::kill(child_pid_, SIGTERM);
    if (wait_for_exit(150, foreground, shell_group)) return;
    signal_group(foreground, SIGKILL);
    signal_group(shell_group, SIGKILL);
    if (child_pid_ > 0) ::kill(child_pid_, SIGKILL);
    wait_for_exit(150, foreground, shell_group); // Bounded even for uninterruptible I/O.
}

} // namespace terminal
