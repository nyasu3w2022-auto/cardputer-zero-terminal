#include "terminal_screen.h"

#include <algorithm>
#include "src/misc/cache/instance/lv_image_cache.h"
#include <cstdio>
#include <png.h>

namespace terminal {
namespace {
constexpr int kWidth = 320, kHeight = 170;
uint32_t rgb(const VTermColor& color, uint32_t fallback) {
    if (!VTERM_COLOR_IS_RGB(&color)) return fallback;
    return 0xff000000U | (static_cast<uint32_t>(color.rgb.red) << 16) |
        (static_cast<uint32_t>(color.rgb.green) << 8) | color.rgb.blue;
}
}

TerminalScreen::TerminalScreen() : pixels_(kWidth * kHeight, 0xff000000U) {
    root_ = lv_obj_create(nullptr);
    lv_obj_remove_style_all(root_);
    lv_obj_set_size(root_, kWidth, kHeight);
    lv_obj_set_style_bg_color(root_, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(root_, LV_OPA_COVER, 0);
    lv_obj_remove_flag(root_, LV_OBJ_FLAG_SCROLLABLE);
    descriptor_.header.magic = LV_IMAGE_HEADER_MAGIC;
    descriptor_.header.cf = LV_COLOR_FORMAT_XRGB8888;
    descriptor_.header.w = kWidth;
    descriptor_.header.h = kHeight;
    descriptor_.header.stride = kWidth * sizeof(uint32_t);
    descriptor_.data_size = pixels_.size() * sizeof(uint32_t);
    descriptor_.data = reinterpret_cast<const uint8_t*>(pixels_.data());
    image_ = lv_image_create(root_);
    lv_image_set_src(image_, &descriptor_);
    lv_obj_set_pos(image_, 0, 0);
    lv_obj_remove_flag(image_, LV_OBJ_FLAG_SCROLLABLE);
    lv_screen_load(root_);
}

TerminalScreen::~TerminalScreen() {
    if (root_) {
        if (lv_screen_active() == root_) lv_screen_load(lv_obj_create(nullptr));
        lv_obj_delete(root_);
    }
    lv_image_cache_drop(&descriptor_);
}

bool TerminalScreen::load_fonts(const std::string& compact, const std::string& large, std::string& error) {
    return compact_font_.load(compact, 6, 10, error) && large_font_.load(large, 8, 13, error);
}

void TerminalScreen::pixel(int x, int y, uint32_t color) {
    if (x >= 0 && x < kWidth && y >= 0 && y < kHeight) pixels_[y*kWidth+x] = color;
}
void TerminalScreen::fill(int x, int y, int w, int h, uint32_t color) {
    for (int py = std::max(0,y); py < std::min(kHeight,y+h); ++py)
        for (int px = std::max(0,x); px < std::min(kWidth,x+w); ++px) pixel(px,py,color);
}
void TerminalScreen::draw_glyph(const BitmapFont& font, const BitmapGlyph* glyph, int x, int y,
    int left, int right, int top, int bottom, uint32_t color, bool bold) {
    if (!glyph) return;
    const int gx0 = x + glyph->x_offset;
    const int gy0 = y + font.ascent() - glyph->y_offset - glyph->height;
    for (int gy = 0; gy < glyph->height; ++gy) {
        const int py = gy0 + gy;
        if (py < top || py >= bottom) continue;
        for (int gx = 0; gx < glyph->width; ++gx) {
            if (!(glyph->rows[gy] & (1U << (glyph->width-1-gx)))) continue;
            const int px = gx0+gx;
            if (px >= left && px < right) pixel(px,py,color);
            if (bold && px+1 >= left && px+1 < right) pixel(px+1,py,color);
        }
    }
}

void TerminalScreen::render(const TerminalModel& model, const Viewport& viewport, bool blink_on,
                            const std::string& warning) {
    std::fill(pixels_.begin(), pixels_.end(), 0xff000000U);
    const auto& font = viewport.mode() == ViewportMode::Compact50x15 ? compact_font_ : large_font_;
    const int cw = viewport.cell_width(), ch = viewport.cell_height();
    const int left = (kWidth - viewport.columns()*cw)/2;
    const int right = left + viewport.columns()*cw;
    const int bottom = viewport.rows()*ch;
    const auto cursor = model.cursor();
    for (int r = 0; r < viewport.rows(); ++r) {
        const int vr = viewport.y()+r;
        // Include the preceding lead cell so a wide character can be clipped correctly.
        for (int vc = std::max(0, viewport.x()-1); vc < viewport.x()+viewport.columns(); ++vc) {
            const auto cell = model.cell(vr,vc);
            if (cell.width == 0 || cell.chars[0] == 0xffffffffU) continue;
            const int cells = std::max(1, static_cast<int>(cell.width));
            const int x = left + (vc-viewport.x())*cw, y = r*ch;
            if (x+cells*cw <= left) continue;
            uint32_t fg = rgb(cell.fg,0xffddddddU), bg = rgb(cell.bg,0xff000000U);
            if (cell.attrs.reverse) std::swap(fg,bg);
            if (model.cursor_visible() && blink_on && cursor.row==vr && cursor.col>=vc && cursor.col<vc+cells)
                std::swap(fg,bg);
            fill(std::max(left,x),y,std::min(right,x+cells*cw)-std::max(left,x),ch,bg);
            if (!cell.attrs.conceal && (!cell.attrs.blink || blink_on)) {
                for (int i=0; i<VTERM_MAX_CHARS_PER_CELL && cell.chars[i]; ++i) {
                    const auto* glyph = i ? font.find(cell.chars[i]) : font.glyph(cell.chars[i]);
                    draw_glyph(font,glyph,x,y,std::max(left,x),std::min(right,x+cells*cw),y,y+ch,fg,cell.attrs.bold);
                }
                if (cell.attrs.underline) fill(std::max(left,x),y+ch-1,std::min(right,x+cells*cw)-std::max(left,x),1,fg);
                if (cell.attrs.strike) fill(std::max(left,x),y+ch/2,std::min(right,x+cells*cw)-std::max(left,x),1,fg);
            }
        }
    }
    char status[128];
    std::snprintf(status,sizeof(status),"%s %dx%d X%02d-%02d Y%02d-%02d",viewport.following()?"AUTO":"MAN",
        viewport.columns(),viewport.rows(),viewport.x()+1,viewport.x()+viewport.columns(),
        viewport.y()+1,viewport.y()+viewport.rows());
    std::string text(status);
    const bool cursor_outside = cursor.col < viewport.x() || cursor.col >= viewport.x()+viewport.columns() ||
        cursor.row < viewport.y() || cursor.row >= viewport.y()+viewport.rows();
    if (cursor_outside) {
        char position[32]; std::snprintf(position,sizeof(position)," C%02d,%02d",cursor.col+1,cursor.row+1);
        text += position;
    }
    if (!warning.empty()) text += " " + warning;
    text.resize(std::min(text.size(), static_cast<size_t>(viewport.columns())));
    const int sy = kHeight-ch;
    // Color the UI status band only; never change the child's ANSI palette.
    // Keep the mode-specific background even when warning text takes priority.
    const uint32_t status_bg = viewport.following() ? 0xff141920U : 0xff2a1d0cU;
    const uint32_t status_fg = viewport.following() ? 0xff87d2ffU : 0xffffbc70U;
    fill(left,sy,right-left,ch,status_bg);
    for (size_t i=0; i<text.size(); ++i)
        draw_glyph(font,font.glyph(static_cast<uint8_t>(text[i])),left+static_cast<int>(i)*cw,sy,left,right,sy,kHeight,
                   warning.empty()?status_fg:0xffffbc70U,false);
    lv_image_cache_drop(&descriptor_);
    lv_obj_invalidate(image_);
}

bool TerminalScreen::save_png(const std::string& path, std::string& error) const {
    std::vector<uint8_t> bytes(pixels_.size()*3);
    for (size_t i=0; i<pixels_.size(); ++i) {
        bytes[i*3] = static_cast<uint8_t>(pixels_[i] >> 16);
        bytes[i*3+1] = static_cast<uint8_t>(pixels_[i] >> 8);
        bytes[i*3+2] = static_cast<uint8_t>(pixels_[i]);
    }
    png_image image{};
    image.version = PNG_IMAGE_VERSION; image.width=kWidth; image.height=kHeight; image.format=PNG_FORMAT_RGB;
    if (!png_image_write_to_file(&image,path.c_str(),0,bytes.data(),0,nullptr)) {
        error = image.message; return false;
    }
    error.clear(); return true;
}
} // namespace terminal
