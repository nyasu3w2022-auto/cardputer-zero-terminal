#pragma once
#include "lvgl.h"
#include "bitmap_font.h"
#include "terminal_model.h"
#include "terminal_viewport.h"
#include <string>
#include <vector>

namespace terminal {
class TerminalScreen {
public:
    TerminalScreen();
    ~TerminalScreen();
    bool load_fonts(const std::string& compact_path, const std::string& large_path, std::string& error);
    void render(const TerminalModel& model, const Viewport& viewport, bool blink_on, const std::string& warning = {});
    bool save_png(const std::string& path, std::string& error) const;
private:
    void pixel(int x, int y, uint32_t color);
    void fill(int x, int y, int w, int h, uint32_t color);
    void draw_glyph(const BitmapFont& font, const BitmapGlyph* glyph, int x, int y, int clip_left,
                    int clip_right, int clip_top, int clip_bottom, uint32_t color, bool bold);
    BitmapFont compact_font_, large_font_;
    std::vector<uint32_t> pixels_;
    lv_image_dsc_t descriptor_{};
    lv_obj_t* root_ = nullptr;
    lv_obj_t* image_ = nullptr;
};
} // namespace terminal
