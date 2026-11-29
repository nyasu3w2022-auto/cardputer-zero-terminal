#pragma once

#include <sys/types.h>

#include <cstddef>
#include <deque>
#include <string>
#include <string_view>
#include <vector>

namespace terminal {

// Single-threaded Linux PTY owner. There is deliberately no resize API.
class PtySession {
public:
    PtySession() = default;
    ~PtySession();
    PtySession(const PtySession&) = delete;
    PtySession& operator=(const PtySession&) = delete;

    // All children start in HOME (account home if HOME is unset/empty).
    // HOME/PWD are synchronized; the parent's working directory is unchanged.
    // Invalid/inaccessible home is a startup error, never a silent cwd fallback.
    bool start(const std::vector<std::string>& argv, std::string& error);
    // At most 256 KiB drained per call; output after child exit is still read.
    std::string poll();
    // True means all bytes accepted into the FIFO, not synchronous delivery.
    // An 8 MiB queue limit returns false WITHOUT accepting any of this call.
    // Closed sessions and fatal transport errors also return false.
    bool write(std::string_view bytes);
    bool running();
    bool eof() const;
    // -1 until known; normal exit status, or 128 + terminating signal.
    int exit_code() const;
    void stop();
    int fd() const;

private:
    bool flush_output();
    void close_master();
    void reap();
    bool wait_for_exit(int milliseconds, pid_t foreground, pid_t shell_group);

    int master_fd_ = -1;
    pid_t child_pid_ = -1;
    bool eof_ = true;
    int exit_code_ = -1;
    std::deque<std::string> output_queue_;
    size_t output_offset_ = 0;
    size_t queued_bytes_ = 0;
};

} // namespace terminal
