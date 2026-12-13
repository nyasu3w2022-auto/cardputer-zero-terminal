#pragma once

#include <vterm.h>

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

namespace terminal {

// Single-threaded terminal state; callbacks must not re-enter this instance.
class TerminalModel {
public:
    static constexpr int kRows = 25;
    static constexpr int kCols = 80;

    TerminalModel();
    ~TerminalModel();
    TerminalModel(const TerminalModel&) = delete;
    TerminalModel& operator=(const TerminalModel&) = delete;

    void feed(std::string_view bytes);
    void send_key(VTermKey key, VTermModifier modifiers = VTERM_MOD_NONE);
    void send_text(std::string_view utf8, VTermModifier modifiers = VTERM_MOD_NONE);
    // Views passed to the callback are valid only for the duration of the call.
    void set_output_callback(std::function<void(std::string_view)> callback);

    // Palette/default colours are resolved to RGB, with default colour flags
    // preserved. Blank cells have chars[0]==0; wide continuations == UINT32_MAX.
    // Throws std::out_of_range for coordinates outside the fixed screen.
    VTermScreenCell cell(int row, int col) const;
    VTermPos cursor() const;
    bool cursor_visible() const;
    uint64_t revision() const;
    // Lifetime event count, independent of screen damage and terminal resets.
    uint64_t bell_count() const;
    bool alternate_screen() const;
    void flush_damage();
    std::string title() const;

private:
    static int on_damage(VTermRect, void*);
    static int on_move(VTermRect, VTermRect, void*);
    static int on_cursor(VTermPos, VTermPos, int, void*);
    static int on_property(VTermProp, VTermValue*, void*);
    static int on_bell(void*);
    static void on_output(const char*, size_t, void*);
    static int on_csi(const char*, const long[], int, const char*, char, void*);

    VTerm* term_ = nullptr;
    VTermScreen* screen_ = nullptr;
    VTermPos cursor_{0, 0};
    bool cursor_visible_ = true;
    bool alternate_screen_ = false;
    uint64_t revision_ = 0;
    uint64_t bell_count_ = 0;
    std::string title_;
    std::string pending_title_;
    std::string pending_utf8_;
    std::function<void(std::string_view)> output_;
};

} // namespace terminal
