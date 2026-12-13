#include "terminal_model.h"

#include <new>
#include <stdexcept>
#include <utility>

namespace terminal {
namespace {

// libvterm 0.3.3 has separate GL and high-byte UTF-8 decoders. A chunk
// beginning with ASCII and ending mid-codepoint can leave a partial scalar in
// the wrong decoder. Only pass complete trailing UTF-8 scalars to libvterm;
// its ANSI parser still owns all escape/CSI/OSC fragmentation and state.
size_t incomplete_utf8_tail(std::string_view bytes) {
    if (bytes.empty()) return 0;
    size_t begin = bytes.size() - 1;
    unsigned continuations = 0;
    while ((static_cast<unsigned char>(bytes[begin]) & 0xc0) == 0x80) {
        if (begin == 0 || ++continuations > 3) return 0;
        --begin;
    }
    const auto lead = static_cast<unsigned char>(bytes[begin]);
    const size_t expected = lead >= 0xc2 && lead <= 0xdf ? 2 :
        lead >= 0xe0 && lead <= 0xef ? 3 : lead >= 0xf0 && lead <= 0xf4 ? 4 : 0;
    const size_t available = bytes.size() - begin;
    return expected > available ? available : 0;
}

// Traditional terminal Ctrl characters. libvterm deliberately distinguishes
// Ctrl+I/J/M/[ with CSI-u; ordinary CLI programs expect the corresponding C0
// byte instead. Keep this list explicit: not every ASCII Ctrl combination has
// a legacy representation. Digit/punctuation aliases follow xterm's US layout.
bool legacy_control_character(uint32_t scalar, uint32_t& control) {
    if ((scalar >= 'a' && scalar <= 'z') || (scalar >= 'A' && scalar <= 'Z')) {
        control = scalar & 0x1f;
        return true;
    }
    switch (scalar) {
    case ' ': case '@': case '`': case '2': control = 0x00; return true;
    case '[': case '{': case '3': control = 0x1b; return true;
    case '\\': case '|': case '4': control = 0x1c; return true;
    case ']': case '}': case '5': control = 0x1d; return true;
    case '^': case '~': case '6': control = 0x1e; return true;
    case '_': case '/': case '7': control = 0x1f; return true;
    case '?': case '8': control = 0x7f; return true;
    default: return false;
    }
}

// Decode Unicode scalar values without locale-dependent conversion. Invalid or
// incomplete text arguments yield U+FFFD. PTY feed(), in contrast, is streaming
// UTF-8 and retains incomplete sequences across feed() calls.
uint32_t next_scalar(std::string_view text, size_t& offset) {
    const auto first = static_cast<unsigned char>(text[offset++]);
    if (first < 0x80) return first;
    int count = 0;
    uint32_t scalar = 0, minimum = 0;
    if (first >= 0xc2 && first <= 0xdf) {
        count = 1; scalar = first & 0x1f; minimum = 0x80;
    } else if (first >= 0xe0 && first <= 0xef) {
        count = 2; scalar = first & 0x0f; minimum = 0x800;
    } else if (first >= 0xf0 && first <= 0xf4) {
        count = 3; scalar = first & 0x07; minimum = 0x10000;
    } else {
        return 0xfffd;
    }
    for (int i = 0; i < count; ++i) {
        if (offset >= text.size()) return 0xfffd;
        const auto byte = static_cast<unsigned char>(text[offset]);
        if ((byte & 0xc0) != 0x80) return 0xfffd;
        ++offset;
        scalar = (scalar << 6) | (byte & 0x3f);
    }
    if (scalar < minimum || scalar > 0x10ffff ||
        (scalar >= 0xd800 && scalar <= 0xdfff)) return 0xfffd;
    return scalar;
}

} // namespace

TerminalModel::TerminalModel() {
    term_ = vterm_new(kRows, kCols);
    if (!term_) throw std::bad_alloc();
    vterm_set_utf8(term_, 1);
    screen_ = vterm_obtain_screen(term_);
    if (!screen_) {
        vterm_free(term_);
        term_ = nullptr;
        throw std::bad_alloc();
    }
    static const VTermScreenCallbacks callbacks{
        &TerminalModel::on_damage, &TerminalModel::on_move,
        &TerminalModel::on_cursor, &TerminalModel::on_property,
        &TerminalModel::on_bell, nullptr, nullptr, nullptr, nullptr
    };
    vterm_screen_set_callbacks(screen_, &callbacks, this);
    vterm_output_set_callback(term_, &TerminalModel::on_output, this);
    static const VTermStateFallbacks fallbacks{
        nullptr, &TerminalModel::on_csi, nullptr, nullptr, nullptr, nullptr, nullptr
    };
    vterm_screen_set_unrecognised_fallbacks(screen_, &fallbacks, this);
    vterm_screen_enable_altscreen(screen_, 1);
    vterm_screen_set_damage_merge(screen_, VTERM_DAMAGE_SCREEN);
    VTermColor foreground{}, background{};
    vterm_color_rgb(&foreground, 224, 224, 224);
    vterm_color_rgb(&background, 0, 0, 0);
    vterm_screen_set_default_colors(screen_, &foreground, &background);
    vterm_screen_reset(screen_, 1);
    vterm_state_get_cursorpos(vterm_obtain_state(term_), &cursor_);
}

TerminalModel::~TerminalModel() {
    if (term_) vterm_free(term_);
}

void TerminalModel::feed(std::string_view bytes) {
    if (bytes.empty()) { flush_damage(); return; }
    std::string joined;
    if (!pending_utf8_.empty()) {
        joined = std::move(pending_utf8_);
        joined.append(bytes.data(), bytes.size());
        bytes = joined;
    }
    const size_t trailing = incomplete_utf8_tail(bytes);
    pending_utf8_.assign(bytes.data() + bytes.size() - trailing, trailing);
    bytes.remove_suffix(trailing);
    while (!bytes.empty()) {
        const size_t consumed = vterm_input_write(term_, bytes.data(), bytes.size());
        if (consumed == 0) throw std::runtime_error("libvterm input made no progress");
        bytes.remove_prefix(consumed);
    }
    flush_damage();
}

void TerminalModel::send_key(VTermKey key, VTermModifier modifiers) {
    // Reject negative enums too: libvterm's lookup assumes nonnegative keys.
    if (static_cast<int>(key) < 0) return;
    vterm_keyboard_key(term_, key, modifiers);
}

void TerminalModel::send_text(std::string_view utf8, VTermModifier modifiers) {
    size_t offset = 0;
    while (offset < utf8.size()) {
        uint32_t scalar = next_scalar(utf8, offset);
        // Shift+Space is an ordinary space, not libvterm's CSI-u encoding.
        // Normalize per character; retain Ctrl/Alt and other keys' modifiers.
        auto scalar_modifiers = scalar == ' ' ?
            static_cast<VTermModifier>(modifiers & ~VTERM_MOD_SHIFT) : modifiers;
        uint32_t control = 0;
        if ((scalar_modifiers & VTERM_MOD_CTRL) && legacy_control_character(scalar, control)) {
            scalar = control;
            // The byte already includes Ctrl/Shift. Keep Alt's ESC prefix, but
            // don't let libvterm re-encode the control byte as a CSI-u sequence.
            scalar_modifiers = static_cast<VTermModifier>(
                scalar_modifiers & ~(VTERM_MOD_CTRL | VTERM_MOD_SHIFT));
        }
        // libvterm 0.3.3's Alt-only branch uses %c, truncating Unicode.
        // Preserve its normal ESC-prefix semantics without truncation.
        if (scalar >= 0x80 && (scalar_modifiers & VTERM_MOD_ALT) && !(scalar_modifiers & VTERM_MOD_CTRL)) {
            vterm_keyboard_key(term_, VTERM_KEY_ESCAPE, VTERM_MOD_NONE);
            vterm_keyboard_unichar(term_, scalar,
                static_cast<VTermModifier>(scalar_modifiers & ~VTERM_MOD_ALT));
        } else {
            vterm_keyboard_unichar(term_, scalar, scalar_modifiers);
        }
    }
}

void TerminalModel::set_output_callback(std::function<void(std::string_view)> callback) {
    output_ = std::move(callback);
}

VTermScreenCell TerminalModel::cell(int row, int col) const {
    if (row < 0 || row >= kRows || col < 0 || col >= kCols)
        throw std::out_of_range("terminal cell outside 80x25 screen");
    VTermScreenCell result{};
    vterm_screen_get_cell(screen_, VTermPos{row, col}, &result);
    const uint8_t fg_defaults = result.fg.type & VTERM_COLOR_DEFAULT_MASK;
    const uint8_t bg_defaults = result.bg.type & VTERM_COLOR_DEFAULT_MASK;
    vterm_screen_convert_color_to_rgb(screen_, &result.fg);
    vterm_screen_convert_color_to_rgb(screen_, &result.bg);
    result.fg.type |= fg_defaults;
    result.bg.type |= bg_defaults;
    return result;
}

VTermPos TerminalModel::cursor() const { return cursor_; }
bool TerminalModel::cursor_visible() const { return cursor_visible_; }
uint64_t TerminalModel::revision() const { return revision_; }
uint64_t TerminalModel::bell_count() const { return bell_count_; }
bool TerminalModel::alternate_screen() const { return alternate_screen_; }
void TerminalModel::flush_damage() { vterm_screen_flush_damage(screen_); }
std::string TerminalModel::title() const { return title_; }

int TerminalModel::on_damage(VTermRect, void* user) {
    ++static_cast<TerminalModel*>(user)->revision_;
    return 1;
}

int TerminalModel::on_move(VTermRect, VTermRect, void* user) {
    ++static_cast<TerminalModel*>(user)->revision_;
    return 1;
}

int TerminalModel::on_cursor(VTermPos pos, VTermPos, int visible, void* user) {
    auto& model = *static_cast<TerminalModel*>(user);
    model.cursor_ = pos;
    model.cursor_visible_ = visible != 0;
    ++model.revision_;
    return 1;
}

int TerminalModel::on_property(VTermProp property, VTermValue* value, void* user) {
    auto& model = *static_cast<TerminalModel*>(user);
    switch (property) {
    case VTERM_PROP_CURSORVISIBLE:
        model.cursor_visible_ = value->boolean != 0;
        break;
    case VTERM_PROP_ALTSCREEN:
        model.alternate_screen_ = value->boolean != 0;
        break;
    case VTERM_PROP_TITLE: {
        const auto fragment = value->string;
        if (fragment.initial) model.pending_title_.clear();
        // Avoid unlimited allocation from an untrusted OSC stream.
        constexpr size_t limit = 4096;
        const size_t remaining = limit - model.pending_title_.size();
        if (fragment.str && fragment.len && remaining)
            model.pending_title_.append(fragment.str,
                fragment.len < remaining ? fragment.len : remaining);
        if (fragment.final) model.title_ = model.pending_title_;
        break;
    }
    default:
        break;
    }
    ++model.revision_;
    return 1;
}

int TerminalModel::on_bell(void* user) {
    auto& model = *static_cast<TerminalModel*>(user);
    ++model.bell_count_;
    ++model.revision_;
    return 1;
}

void TerminalModel::on_output(const char* bytes, size_t length, void* user) {
    auto& model = *static_cast<TerminalModel*>(user);
    if (model.output_) model.output_(std::string_view(bytes, length));
}

int TerminalModel::on_csi(const char* leader, const long args[], int count,
    const char* intermediate, char command, void* user) {
    if (command != 't' || (leader && *leader) || (intermediate && *intermediate) || count < 1)
        return 0;
    // XTWINOPS size-report only. All resize/window-manipulation requests are
    // deliberately ignored; no output can change the fixed virtual size.
    if (count == 1 && CSI_ARG(args[0]) == 18) {
        constexpr std::string_view reply = "\x1b[8;25;80t";
        on_output(reply.data(), reply.size(), user);
    }
    return 1;
}

} // namespace terminal
