#include "terminal_input.h"
#include "terminal_keymap.h"

#include <algorithm>
#include <array>
#include <cerrno>
#include <cctype>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <glob.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace terminal {
namespace {

constexpr std::size_t kWordBits = sizeof(unsigned long) * 8;
constexpr std::size_t kKeyWords = (KEY_CNT + kWordBits - 1) / kWordBits;
constexpr std::size_t kLedWords = (LED_CNT + kWordBits - 1) / kWordBits;
using KeyBits = std::array<unsigned long, kKeyWords>;

bool bit_set(const unsigned long* bits, unsigned int bit) {
    return (bits[bit / kWordBits] & (1UL << (bit % kWordBits))) != 0;
}

std::uint64_t monotonic_ms() {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}

std::string system_error(const std::string& operation, const std::string& path) {
    const int saved_errno = errno;
    return operation + " (" + path + "): " + std::strerror(saved_errno);
}

struct DeviceInfo {
    std::string path;
    std::string name;
    bool cardputer = false;
    int preference = 0;
};

bool inspect_device(int fd, const std::string& path, DeviceInfo& info,
                    std::string& error) {
    KeyBits keys{};
    if (::ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keys)), keys.data()) < 0) {
        error = system_error("EVIOCGBIT failed", path);
        return false;
    }
    if (!bit_set(keys.data(), KEY_A) || !bit_set(keys.data(), KEY_Q) ||
        !bit_set(keys.data(), KEY_ENTER)) {
        error = "Not an evdev keyboard with A/Q/Enter keys: " + path;
        return false;
    }
    std::array<char, 256> name{};
    if (::ioctl(fd, EVIOCGNAME(name.size()), name.data()) < 0) {
        error = system_error("EVIOCGNAME failed", path);
        return false;
    }
    name.back() = '\0';
    info.path = path;
    info.name = name.data();
    auto lower_name = info.name;
    std::transform(lower_name.begin(), lower_name.end(), lower_name.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    input_id id{};
    const bool i2c = ::ioctl(fd, EVIOCGID, &id) >= 0 && id.bustype == BUS_I2C;
    const bool named_cardputer = lower_name.find("cardputer") != std::string::npos;
    const bool named_tca = lower_name.find("tca8418") != std::string::npos;
    const bool internal_alias = path == "/dev/input/cardputer-zero-internal";
    // DVD-capable remote controls and USB media keyboards must never be
    // mistaken for the internal keyboard. Need both identity and capabilities.
    info.cardputer = bit_set(keys.data(), KEY_DVD) && bit_set(keys.data(), KEY_CD) &&
                     bit_set(keys.data(), KEY_LEFTCTRL) &&
                     (named_cardputer || (i2c && (named_tca || internal_alias)));
    info.preference = internal_alias ? 3 : (named_cardputer ? 2 : 1);
    return true;
}

bool find_internal_device(std::string& path, std::string& error) {
    std::vector<std::string> paths{ "/dev/input/cardputer-zero-internal" };
    glob_t matches{};
    if (::glob("/dev/input/event*", 0, nullptr, &matches) == 0) {
        for (std::size_t i = 0; i < matches.gl_pathc; ++i)
            paths.emplace_back(matches.gl_pathv[i]);
    }
    ::globfree(&matches);
    std::vector<DeviceInfo> candidates;
    std::string diagnostic;
    for (const auto& candidate : paths) {
        const int fd = ::open(candidate.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) {
            if (errno != ENOENT && diagnostic.empty())
                diagnostic = system_error("Cannot probe input device", candidate);
            continue;
        }
        DeviceInfo info;
        std::string probe_error;
        if (inspect_device(fd, candidate, info, probe_error) && info.cardputer)
            candidates.push_back(std::move(info));
        ::close(fd); // Probing never grabs any device.
    }
    if (candidates.empty()) {
        error = "No recognized Cardputer internal KEY_DVD/KEY_CD-capable keyboard; "
                "specify an explicit --input device for a USB keyboard";
        if (!diagnostic.empty()) error += ". " + diagnostic;
        return false;
    }
    std::stable_sort(candidates.begin(), candidates.end(),
                     [](const DeviceInfo& a, const DeviceInfo& b) {
                         return a.preference > b.preference;
                     });
    path = candidates.front().path;
    return true;
}

bool snapshot(int fd, const std::string& path, TerminalKeymap& map, std::string& error) {
    KeyBits keys{};
    if (::ioctl(fd, EVIOCGKEY(sizeof(keys)), keys.data()) < 0) {
        error = system_error("EVIOCGKEY failed", path);
        return false;
    }
    std::vector<unsigned int> pressed;
    for (unsigned int key = 0; key < KEY_CNT; ++key)
        if (bit_set(keys.data(), key)) pressed.push_back(key);
    std::array<unsigned long, kLedWords> leds{};
    // The public internal driver exposes logical Shift lock rather than a
    // caps LED; unsupported EVIOCGLED is expected and not an open failure.
    const bool have_leds = ::ioctl(fd, EVIOCGLED(sizeof(leds)), leds.data()) >= 0;
    map.synchronize(pressed, have_leds && bit_set(leds.data(), LED_CAPSL),
                    have_leds && bit_set(leds.data(), LED_NUML));
    return true;
}

} // namespace

struct TerminalEvdevInput::Impl {
    int fd = -1;
    bool grabbed = false;
    bool event_clock_monotonic = false;
    std::string path;
    std::string name;
    std::string error;
    TerminalKeymap map;
};

TerminalEvdevInput::TerminalEvdevInput() : impl_(std::make_unique<Impl>()) {}
TerminalEvdevInput::~TerminalEvdevInput() { close(); }

bool TerminalEvdevInput::open(const std::string& device, InputCallback callback,
                              std::string& error, bool grab) {
    close();
    error.clear();
    impl_->error.clear();
    std::string path = device;
    if (path.empty() && !find_internal_device(path, error)) {
        impl_->error = error;
        return false;
    }
    impl_->path = path;
    impl_->fd = ::open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (impl_->fd < 0) {
        error = system_error("Cannot open evdev keyboard", path);
        impl_->error = error;
        return false;
    }
    DeviceInfo info;
    if (!inspect_device(impl_->fd, path, info, error)) {
        impl_->error = error;
        close();
        return false;
    }
    if (grab && ::ioctl(impl_->fd, EVIOCGRAB, 1) < 0) {
        error = system_error("Required exclusive EVIOCGRAB failed", path);
        impl_->error = error;
        close();
        return false;
    }
    impl_->grabbed = grab;
    impl_->name = info.name;
    impl_->map.set_cardputer(info.cardputer);
    impl_->map.set_repeat_timing(450, 60);
    // Kernel and fallback timing may use the device's configured repeat
    // cadence, but no global repeat settings are changed by this application.
    unsigned int repeat[2]{};
    if (::ioctl(impl_->fd, EVIOCGREP, repeat) >= 0 && repeat[0] && repeat[1])
        impl_->map.set_repeat_timing(repeat[0], repeat[1]);
    int clock = CLOCK_MONOTONIC;
    impl_->event_clock_monotonic = ::ioctl(impl_->fd, EVIOCSCLOCKID, &clock) >= 0;
    if (!snapshot(impl_->fd, path, impl_->map, error)) {
        impl_->error = error;
        close();
        return false;
    }
    impl_->map.set_callback(std::move(callback));
    return true;
}

void TerminalEvdevInput::poll() {
    if (!active()) return;
    // Bound each poll to avoid starving rendering under continuous input.
    // Events left in the kernel remain queued for the next poll. In that case
    // do NOT advance fallback timers ahead of pending repeats/releases.
    constexpr int kMaxEvents = 4096;
    for (int count = 0; count < kMaxEvents; ++count) {
        input_event event{};
        const auto bytes = ::read(impl_->fd, &event, sizeof(event));
        if (bytes == static_cast<ssize_t>(sizeof(event))) {
            const auto current = monotonic_ms();
            const auto event_ms = impl_->event_clock_monotonic && event.time.tv_sec >= 0 &&
                                  event.time.tv_usec >= 0
                ? static_cast<std::uint64_t>(event.time.tv_sec) * 1000 +
                  static_cast<std::uint64_t>(event.time.tv_usec) / 1000
                : current;
            impl_->map.process(event, std::min(event_ms, current));
            if (!active()) return; // Callback may have closed the input.
            if (impl_->map.needs_resync() &&
                !snapshot(impl_->fd, impl_->path, impl_->map, impl_->error)) {
                close();
                return;
            }
            continue;
        }
        if (bytes < 0 && errno == EINTR) continue;
        if (bytes < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            impl_->map.advance(monotonic_ms());
            return;
        }
        if (bytes < 0) impl_->error = system_error("evdev read failed", impl_->path);
        else if (bytes == 0) impl_->error = "evdev keyboard disconnected: " + impl_->path;
        else impl_->error = "Short evdev event read: " + impl_->path;
        close();
        return;
    }
}

void TerminalEvdevInput::set_modal(bool modal) {
    impl_->map.set_modal(modal);
}

void TerminalEvdevInput::close() {
    if (impl_->fd >= 0) {
        if (impl_->grabbed) ::ioctl(impl_->fd, EVIOCGRAB, 0);
        ::close(impl_->fd); // Closing releases the grab even if ioctl fails.
    }
    impl_->fd = -1;
    impl_->grabbed = false;
    impl_->event_clock_monotonic = false;
    impl_->path.clear();
    impl_->name.clear();
    impl_->map.clear();
    impl_->map.set_callback({});
    // Retain last_error until the next open() so poll failures are observable.
}

bool TerminalEvdevInput::active() const { return impl_->fd >= 0; }
std::string TerminalEvdevInput::device_name() const { return impl_->name; }
std::string TerminalEvdevInput::last_error() const { return impl_->error; }

} // namespace terminal
