#include "terminal_screen.h"
#include "terminal_model.h"
#include "terminal_viewport.h"
#include <png.h>
#include <unistd.h>
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}
struct Image {
    int width, height;
    std::vector<unsigned char> rgb;
};
Image capture(const terminal::TerminalScreen& screen) {
    static unsigned counter = 0;
    struct Temporary {
        std::string path;
        ~Temporary() { std::remove(path.c_str()); }
    } file{"/tmp/zrterm-rendering-" + std::to_string(getpid()) + "-" +
           std::to_string(counter++) + ".png"};
    std::string error;
    if (!screen.save_png(file.path, error))
        throw std::runtime_error("save_png failed: " + error);
    struct Decoder {
        png_image image{};
        ~Decoder() { png_image_free(&image); }
    } decoder;
    auto& png = decoder.image;
    png.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_file(&png, file.path.c_str()))
        throw std::runtime_error("PNG open failed: " + std::string(png.message));
    png.format = PNG_FORMAT_RGB;
    require(png.width == 320 && png.height == 170, "Unexpected PNG dimensions");
    Image result{static_cast<int>(png.width), static_cast<int>(png.height),
                 std::vector<unsigned char>(PNG_IMAGE_SIZE(png))};
    if (!png_image_finish_read(&png, nullptr, result.rgb.data(), 0, nullptr))
        throw std::runtime_error("PNG decode failed: " + std::string(png.message));
    return result;
}
void equal_crop(const Image& a, int ax, int ay, const Image& b, int bx, int by,
                int width, int height, const std::string& label) {
    require(ax >= 0 && ay >= 0 && bx >= 0 && by >= 0 &&
            ax+width <= a.width && ay+height <= a.height &&
            bx+width <= b.width && by+height <= b.height, label + ": invalid crop");
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            for (int c = 0; c < 3; ++c)
                require(a.rgb[((ay+y)*a.width+ax+x)*3+c] ==
                        b.rgb[((by+y)*b.width+bx+x)*3+c],
                        label + ": pixel mismatch at " + std::to_string(x) + "," + std::to_string(y));
}
void check_cursor(terminal::TerminalScreen& screen, terminal::ViewportMode mode) {
    terminal::Viewport viewport;
    viewport.set_mode(mode);
    const int cw = viewport.cell_width(), ch = viewport.cell_height();
    const int left = (320-viewport.columns()*cw)/2;
    terminal::TerminalModel model;
    model.feed("\x1b[?25l日X\x1b[2;1H\x1b[7m日\x1b[0mX"
               "\x1b[3;1H日X\x1b[1;2H\x1b[?25h");
    require(model.cell(0,0).width == 2 && model.cell(0,1).chars[0] == 0xffffffffU,
            "Wide-cell fixture must contain a continuation");
    require(model.cursor().row == 0 && model.cursor().col == 1 && model.cursor_visible(),
            "Cursor must be visible on the wide continuation");
    screen.render(model, viewport, true);
    const auto on = capture(screen);
    equal_crop(on,left,0,on,left,ch,2*cw,ch,"Wide cursor must equal SGR reverse");
    equal_crop(on,left+2*cw,0,on,left+2*cw,2*ch,cw,ch,"Cursor must not invert following X");
    screen.render(model, viewport, false);
    const auto off = capture(screen);
    equal_crop(off,left,0,off,left,2*ch,3*cw,ch,"Blink-off cursor must equal normal row");
    model.feed("\x1b[?25l");
    screen.render(model, viewport, true);
    const auto hidden = capture(screen);
    equal_crop(hidden,left,0,off,left,0,3*cw,ch,"Hidden cursor must equal blink-off");
}
void check_clipping(terminal::TerminalScreen& screen, terminal::ViewportMode mode) {
    terminal::Viewport viewport;
    viewport.set_mode(mode);
    const int cw = viewport.cell_width(), ch = viewport.cell_height();
    const int left = (320-viewport.columns()*cw)/2;
    terminal::TerminalModel model;
    model.feed("\x1b[?25lA日本語B");
    require(model.cell(0,1).width == 2 && model.cell(0,2).chars[0] == 0xffffffffU,
            "Clipping fixture must start with A and a wide Japanese character");
    screen.render(model, viewport, true);
    const auto baseline = capture(screen);
    bool ink = false;
    for (int y = 0; y < ch; ++y)
        for (int x = left+2*cw; x < left+3*cw; ++x)
            ink |= baseline.rgb[(y*320+x)*3] != 0;
    require(ink, "Japanese right-half crop must contain actual glyph ink");
    viewport.pan(2,0);
    require(viewport.x() == 2 && !viewport.following(), "Pan must start at continuation column");
    screen.render(model, viewport, true);
    const auto panned = capture(screen);
    // Compare terminal cells only: AUTO/MAN status text and colors intentionally differ.
    equal_crop(baseline,left+2*cw,0,panned,left,0,cw,ch,"Left-clipped Japanese right half");
}
} // namespace

int main() {
    lv_init();
    auto* display = lv_display_create(320,170);
    if (!display) {
        std::cerr << "Rendering test failure: LVGL display allocation failed\n";
        lv_deinit();
        return 1;
    }
    int result = 0;
    try {
        terminal::TerminalScreen screen;
        std::string error;
        if (!screen.load_fonts(std::string(FONT_ROOT)+"/6x10.bdf", std::string(FONT_ROOT)+"/8x13.bdf", error))
            throw std::runtime_error("BDF load failed: " + error);
        const terminal::ViewportMode modes[] = {terminal::ViewportMode::Compact50x15,
                                                terminal::ViewportMode::Large40x12};
        for (auto mode : modes) check_cursor(screen,mode);
        std::cout << "BDF wide-cursor tests passed in compact and large modes\n";
        if (!screen.load_system_font("",error)) {
            std::cout << "SKIP: Noto Japanese fallback tests: " << error << '\n';
        } else {
            std::cout << "System font: " << screen.system_font_description() << '\n';
            for (auto mode : modes) {
                check_clipping(screen,mode);
                check_cursor(screen,mode);
            }
            std::cout << "Japanese clipping and wide-cursor tests passed in both modes\n";
        }
    } catch (const std::exception& e) {
        std::cerr << "Rendering test failure: " << e.what() << '\n';
        result = 1;
    }
    // Screen objects are destroyed before the display; no buffers, flushes, or timers.
    lv_display_delete(display);
    lv_deinit();
    return result;
}
