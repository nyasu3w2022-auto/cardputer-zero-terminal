#pragma once
#include "lvgl.h"
#include "bitmap_font.h"
#include "system_font_fallback.h"
#include "terminal_model.h"
#include "terminal_viewport.h"
#include <string>
#include <vector>

namespace terminal {
class TerminalScreen {
public:
    TerminalScreen();
    ~TerminalScreen();
    bool load_fonts(const std::string& compact_path, const std::string& large_path, std::string& error,
                    const std::string& overview_path = {});
    bool load_system_font(const std::string& path, std::string& error);
    void disable_system_font();
    std::string system_font_description() const;
    // now_ms is a wrapping monotonic millisecond tick. Bells pulse for 120 ms,
    // at most once per 240 ms; repeats never extend or queue a pulse. Help and
    // visible quit countdowns consume bells and cancel any active pulse.
    void render(const TerminalModel& model, const Viewport& viewport, bool blink_on,
                const std::string& warning = {}, uint32_t quit_hold_elapsed_ms = 0,
                bool help_visible = false, const std::string& version = {},
                uint32_t now_ms = lv_tick_get());
    bool save_png(const std::string& path, std::string& error) const;
private:
    void pixel(int x, int y, uint32_t color);
    void fill(int x, int y, int w, int h, uint32_t color);
    void draw_glyph(const BitmapFont& font, const BitmapGlyph* glyph, int x, int y, int clip_left,
                    int clip_right, int clip_top, int clip_bottom, uint32_t color, bool bold);
    void draw_system_glyph(const SystemGlyphMask& mask, int x, int y, int clip_left,
                           int clip_right, int clip_top, int clip_bottom, uint32_t color);
    void draw_quit_hold_overlay(uint32_t elapsed_ms);
    void draw_help(const std::string& version);
    BitmapFont compact_font_, large_font_, overview_font_;
    SystemFontFallback system_font_;
    std::vector<uint32_t> pixels_;
    lv_image_dsc_t descriptor_{};
    lv_obj_t* root_ = nullptr;
    lv_obj_t* image_ = nullptr;
    uint64_t last_bell_count_ = 0;
    uint32_t bell_started_ms_ = 0;
    bool bell_started_ = false;
    bool bell_active_ = false;
};
} // namespace terminal
