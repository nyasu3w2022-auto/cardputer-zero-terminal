#include "terminal_screen.h"

#include <algorithm>
#include "src/misc/cache/instance/lv_image_cache.h"
#include <cstdio>
#include <png.h>
#include <filesystem>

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

bool TerminalScreen::load_fonts(const std::string& compact, const std::string& large, std::string& error,
                                const std::string& overview) {
    const auto overview_path = overview.empty() ?
        (std::filesystem::path(compact).parent_path()/"4x6.bdf").string() : overview;
    return compact_font_.load(compact, 6, 10, error) && large_font_.load(large, 8, 13, error) &&
        overview_font_.load(overview_path, 4, 6, error);
}

bool TerminalScreen::load_system_font(const std::string& path, std::string& error) {
    return system_font_.load(path, error);
}
void TerminalScreen::disable_system_font() { system_font_.disable(); }
std::string TerminalScreen::system_font_description() const { return system_font_.description(); }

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

void TerminalScreen::draw_system_glyph(const SystemGlyphMask& mask, int x, int y,
    int left, int right, int top, int bottom, uint32_t color) {
    for (int py = std::max({y, top, 0}); py < std::min({y + mask.height, bottom, kHeight}); ++py) {
        for (int px = std::max({x, left, 0}); px < std::min({x + mask.width, right, kWidth}); ++px) {
            const unsigned alpha = mask.alpha[static_cast<size_t>((py-y)*mask.width+px-x)];
            if (!alpha) continue;
            auto& destination = pixels_[py*kWidth+px];
            uint32_t blended = 0xff000000U;
            for (unsigned shift : {0U, 8U, 16U}) {
                const unsigned foreground = (color >> shift) & 255U;
                const unsigned background = (destination >> shift) & 255U;
                blended |= ((foreground*alpha + background*(255U-alpha) + 127U) / 255U) << shift;
            }
            destination = blended;
        }
    }
}

void TerminalScreen::draw_quit_hold_overlay(uint32_t elapsed_ms) {
    if (elapsed_ms < 1000U) return;
    // This transient UI never touches terminal cells or the mode-specific status.
    // Use the existing 8x13 BDF in both modes, independent of system-font support.
    constexpr int x = 24, y = 39, width = 272, height = 92;
    constexpr uint32_t background = 0xff101820U, foreground = 0xffffffffU;
    constexpr uint32_t accent = 0xffffbc70U, track = 0xff303a46U;
    const uint32_t remaining_ms = 3000U - std::min(elapsed_ms, 3000U);
    const uint32_t remaining_tenths = (remaining_ms + 99U) / 100U;
    fill(x,y,width,height,foreground);
    fill(x+2,y+2,width-4,height-4,background);
    const auto centered_text = [&](const std::string& text, int top, uint32_t color) {
        const int left = (kWidth - static_cast<int>(text.size())*8)/2;
        for (size_t i = 0; i < text.size(); ++i)
            draw_glyph(large_font_,large_font_.glyph(static_cast<uint8_t>(text[i])),
                       left+static_cast<int>(i)*8,top,x+2,x+width-2,top,top+13,color,false);
    };
    centered_text("Hold ESC to exit",48,foreground);
    char countdown[32];
    std::snprintf(countdown,sizeof(countdown),"%u.%u s remaining",
                  static_cast<unsigned>(remaining_tenths/10U),
                  static_cast<unsigned>(remaining_tenths%10U));
    centered_text(countdown,67,accent);
    // The bar represents the same remaining two seconds as the adjacent text.
    // Round up to retain one visible pixel until the hold is actually complete.
    constexpr int bar_x = 48, bar_y = 87, bar_width = 224, bar_height = 12;
    constexpr int inner_width = bar_width-4;
    const int remaining_width = static_cast<int>((remaining_ms*inner_width+1999U)/2000U);
    fill(bar_x,bar_y,bar_width,bar_height,foreground);
    fill(bar_x+2,bar_y+2,inner_width,bar_height-4,track);
    fill(bar_x+2,bar_y+2,remaining_width,bar_height-4,accent);
    centered_text("Release ESC to cancel",108,foreground);
}

void TerminalScreen::draw_help(const std::string& version) {
    // Local UI only: never feed an ANSI help page into the child's terminal.
    // Always use readable 8x13 BDF glyphs, even over the 4x6 overview.
    constexpr uint32_t background = 0xff101820U, foreground = 0xffddddddU;
    constexpr uint32_t accent = 0xff87d2ffU;
    fill(0,0,kWidth,kHeight,background);
    const std::vector<std::string> lines{
        "ZRTerm " + version,
        "Fn+W/A/S/D  Pan; enter MAN",
        "Shift+Fn+WASD  Jump to edge",
        "Fn+Q        AUTO / MAN",
        "Fn+I        Larger text",
        "Fn+U        Smaller text",
        "Fn+F/Z/X/C  Terminal arrows",
        "Esc         Hold 3s to exit",
        "Fn+Esc      Exit immediately",
        "Fn+H / Esc  Close help"
    };
    for (size_t row = 0; row < lines.size(); ++row) {
        const int y = 7 + static_cast<int>(row)*14;
        const auto color = row == 0 || row == lines.size()-1 ? accent : foreground;
        for (size_t col = 0; col < std::min<size_t>(38,lines[row].size()); ++col)
            draw_glyph(large_font_,large_font_.glyph(static_cast<uint8_t>(lines[row][col])),
                       8+static_cast<int>(col)*8,y,8,312,y,y+13,color,false);
    }
}

void TerminalScreen::render(const TerminalModel& model, const Viewport& viewport, bool blink_on,
                            const std::string& warning, uint32_t quit_hold_elapsed_ms,
                            bool help_visible, const std::string& version, uint32_t now_ms) {
    const auto bell_count = model.bell_count();
    const bool new_bell = bell_count != last_bell_count_ && bell_count != 0;
    last_bell_count_ = bell_count;
    // Unsigned subtraction handles tick wrap. Repeated BELs are consumed, not
    // accumulated: even a continuous stream leaves a quiet interval per pulse.
    const uint32_t bell_elapsed = now_ms - bell_started_ms_;
    if (bell_active_ && bell_elapsed >= 120U) bell_active_ = false;
    if (help_visible || quit_hold_elapsed_ms >= 1000U) bell_active_ = false;
    else if (new_bell && (!bell_started_ || bell_elapsed >= 240U)) {
        bell_started_ms_ = now_ms;
        bell_started_ = true;
        bell_active_ = true;
    }
    std::fill(pixels_.begin(), pixels_.end(), 0xff000000U);
    const bool overview = viewport.mode() == ViewportMode::Overview80x25;
    const auto& font = overview ? overview_font_ :
        (viewport.mode() == ViewportMode::Compact53x16 ? compact_font_ : large_font_);
    const int cw = viewport.cell_width(), ch = viewport.cell_height();
    const int left = (kWidth - viewport.columns()*cw)/2;
    const int right = left + viewport.columns()*cw;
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
                if (!system_font_.enabled()) {
                    // Exact original pipeline, including '?' and omitted missing marks.
                    for (int i=0; i<VTERM_MAX_CHARS_PER_CELL && cell.chars[i]; ++i) {
                        const auto* glyph = i ? font.find(cell.chars[i]) : font.glyph(cell.chars[i]);
                        draw_glyph(font,glyph,x,y,std::max(left,x),std::min(right,x+cells*cw),y,y+ch,fg,cell.attrs.bold);
                    }
                } else if (cell.chars[0]) {
                    const int clip_left = std::max(left,x), clip_right = std::min(right,x+cells*cw);
                    const auto* base = font.find(cell.chars[0]);
                    bool fallback_base = false;
                    int consumed_mark = -1;
                    if (base) {
                        // BDF wins, unchanged, even when a composed system glyph exists.
                        draw_glyph(font,base,x,y,clip_left,clip_right,y,y+ch,fg,cell.attrs.bold);
                    } else {
                        const SystemGlyphMask* mask = nullptr;
                        const uint32_t composed = VTERM_MAX_CHARS_PER_CELL > 1 ?
                            compose_japanese_kana(cell.chars[0], cell.chars[1]) : 0;
                        if (composed) {
                            mask = system_font_.glyph(composed,cells*cw,ch,font.ascent(),cell.attrs.bold);
                            if (mask) consumed_mark = 1;
                        }
                        if (!mask)
                            mask = system_font_.glyph(cell.chars[0],cells*cw,ch,font.ascent(),cell.attrs.bold);
                        if (mask) {
                            draw_system_glyph(*mask,x,y,clip_left,clip_right,y,y+ch,fg);
                            fallback_base = true;
                        } else {
                            draw_glyph(font,font.glyph(cell.chars[0]),x,y,clip_left,clip_right,y,y+ch,fg,cell.attrs.bold);
                        }
                    }
                    // FreeType is not a general shaper. Only Japanese canonical pairs
                    // above and nonspacing dakuten/handakuten below are supported.
                    // Other missing accents remain omitted, as in the old renderer.
                    for (int i=1; i<VTERM_MAX_CHARS_PER_CELL && cell.chars[i]; ++i) {
                        if (i == consumed_mark) continue;
                        if (const auto* mark = font.find(cell.chars[i])) {
                            draw_glyph(font,mark,x,y,clip_left,clip_right,y,y+ch,fg,cell.attrs.bold);
                        } else if ((base || fallback_base) &&
                                   (cell.chars[i] == 0x3099 || cell.chars[i] == 0x309a)) {
                            if (const auto* mark = system_font_.glyph(cell.chars[i],cells*cw,ch,font.ascent(),cell.attrs.bold))
                                draw_system_glyph(*mark,x,y,clip_left,clip_right,y,y+ch,fg);
                        }
                    }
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
    // Overview text is deliberately tiny; its status remains readable at 6x10.
    const auto& status_font = overview ? compact_font_ : font;
    const int status_cw = overview ? 6 : cw, status_ch = overview ? 10 : ch;
    // Reserve only the last two status character slots during the pulse. This
    // never covers terminal cells or AUTO/MAN, and restores long warnings intact.
    const int text_right = right - (bell_active_ ? 2*status_cw : 0);
    text.resize(std::min(text.size(), static_cast<size_t>((text_right-left)/status_cw)));
    const int sy = kHeight-status_ch;
    // Color the UI status band only; never change the child's ANSI palette.
    // Keep the mode-specific background even when warning text takes priority.
    const uint32_t status_bg = viewport.following() ? 0xff141920U : 0xff2a1d0cU;
    const uint32_t status_fg = viewport.following() ? 0xff87d2ffU : 0xffffbc70U;
    fill(left,sy,right-left,status_ch,status_bg);
    for (size_t i=0; i<text.size(); ++i)
        draw_glyph(status_font,status_font.glyph(static_cast<uint8_t>(text[i])),left+static_cast<int>(i)*status_cw,sy,left,text_right,sy,kHeight,
                   warning.empty()?status_fg:0xffffbc70U,false);
    if (bell_active_) {
        // A small neutral outline, not an inversion of the mode's status colors.
        const int y = sy + (status_ch-8)/2;
        fill(right-9,y,8,8,0xffffffffU);
        fill(right-8,y+1,6,6,status_bg);
    }
    if (help_visible) draw_help(version);
    draw_quit_hold_overlay(quit_hold_elapsed_ms);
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
