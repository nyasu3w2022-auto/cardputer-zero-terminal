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
unsigned pixel(const Image& image, int x, int y) {
    const auto index = (y*image.width+x)*3;
    return (static_cast<unsigned>(image.rgb[index]) << 16) |
           (static_cast<unsigned>(image.rgb[index+1]) << 8) | image.rgb[index+2];
}
void solid_crop(const Image& image, int x, int y, int width, int height,
                unsigned color, const std::string& label) {
    require(x >= 0 && y >= 0 && x+width <= image.width && y+height <= image.height,
            label + ": invalid crop");
    for (int py = y; py < y+height; ++py)
        for (int px = x; px < x+width; ++px)
            require(pixel(image,px,py) == color,
                    label + ": pixel mismatch at " + std::to_string(px) + "," + std::to_string(py));
}
void check_geometry(terminal::TerminalScreen& screen, terminal::ViewportMode mode,
                    int columns, int rows, int cw, int ch, int left, int right, int status_top) {
    terminal::Viewport viewport;
    viewport.set_mode(mode);
    require(viewport.columns() == columns && viewport.rows() == rows &&
            viewport.cell_width() == cw && viewport.cell_height() == ch,
            "Exact viewport geometry");
    require((320-columns*cw)/2 == left && left+columns*cw == right,
            "Exact centered horizontal bounds");
    require(rows*ch <= status_top && status_top+ch == 170,
            "Terminal and status must not overlap");
    terminal::TerminalModel model;
    model.feed("\x1b[?25l\x1b[48;2;17;29;43m\x1b[2J\x1b[H");
    const auto blank_cell = model.cell(24,79);
    require(blank_cell.bg.rgb.red == 17 && blank_cell.bg.rgb.green == 29 && blank_cell.bg.rgb.blue == 43,
            "Geometry fixture must color the entire virtual terminal");
    screen.render(model,viewport,true);
    const auto blank = capture(screen);
    solid_crop(blank,left,0,right-left,rows*ch,0x111d2b,"Every terminal pixel including final row/column");
    solid_crop(blank,0,0,left,170,0,"Left display border");
    solid_crop(blank,right,0,320-right,170,0,"Right display border");
    solid_crop(blank,left,rows*ch,right-left,status_top-rows*ch,0,"Mode-specific gap only");

    const auto put = [&](int row, int col, const std::string& text) {
        model.feed("\x1b[" + std::to_string(row+1) + ";" + std::to_string(col+1) + "H" + text);
    };
    put(0,0,"X");
    put(0,columns-1,"X");
    put(rows-1,0,"X");
    put(rows-1,columns-1,"X");
    put(0,columns,"\x1b[48;2;200;30;60mQ");
    put(rows,0,std::string(80,' ')); // off-viewport row must never replace the status
    model.feed("\x1b[H");
    screen.render(model,viewport,true);
    const auto automatic = capture(screen);
    bool ink = false;
    for (int y = 0; y < ch; ++y)
        for (int x = left; x < left+cw; ++x) ink |= pixel(automatic,x,y) != 0x111d2b;
    require(ink,"Boundary X oracle must contain glyph ink");
    equal_crop(automatic,left,0,automatic,right-cw,0,cw,ch,"Final visible column glyph");
    equal_crop(automatic,left,0,automatic,left,(rows-1)*ch,cw,ch,"Final visible row glyph");
    equal_crop(automatic,left,0,automatic,right-cw,(rows-1)*ch,cw,ch,"Bottom-right visible cell glyph");
    solid_crop(automatic,left+cw,(rows-1)*ch,right-left-2*cw,ch,0x111d2b,"Entire final terminal row stays visible");
    equal_crop(automatic,left,status_top,blank,left,status_top,right-left,ch,"Off-viewport row cannot overlap status");

    for (bool follow : {true,false}) {
        if (!follow) viewport.pan(0,0);
        screen.render(model,viewport,true);
        const auto actual = capture(screen);
        equal_crop(actual,left,0,automatic,left,0,right-left,rows*ch,"AUTO/MAN cannot recolor terminal cells");
        solid_crop(actual,0,0,left,170,0,"Status and terminal stay inside left border");
        solid_crop(actual,right,0,320-right,170,0,"Status and terminal stay inside right border");
        const unsigned fg = follow ? 0x87d2ff : 0xffbc70;
        const unsigned bg = follow ? 0x141920 : 0x2a1d0c;
        bool has_foreground = false, has_background = false;
        for (int y = status_top; y < 170; ++y)
            for (int x = left; x < right; ++x) {
                const auto color = pixel(actual,x,y);
                require(color == fg || color == bg,"Status band must contain only its exact AUTO/MAN colors");
                has_foreground |= color == fg;
                has_background |= color == bg;
            }
        require(has_foreground && has_background,"Status text and background must both be visible");
        solid_crop(actual,right-cw,status_top,cw,ch,bg,"Status background reaches final viewport column");
        const std::string text = std::string(follow ? "AUTO " : "MAN ") + std::to_string(columns) + "x" +
            std::to_string(rows) + " X01-" + std::to_string(columns) + " Y01-" + std::to_string(rows);
        terminal::TerminalModel oracle;
        oracle.feed(std::string("\x1b[?25l") +
            (follow ? "\x1b[38;2;135;210;255m\x1b[48;2;20;25;32m" :
                      "\x1b[38;2;255;188;112m\x1b[48;2;42;29;12m") + text + "\x1b[H");
        screen.render(oracle,viewport,true);
        const auto reference = capture(screen);
        equal_crop(actual,left,status_top,reference,left,0,static_cast<int>(text.size())*cw,ch,
                   "Exact AUTO/MAN dimension and range text");
        screen.render(model,viewport,true,std::string(100,'W'));
        const auto warning = capture(screen);
        equal_crop(warning,left,0,automatic,left,0,right-left,rows*ch,"Long status warning cannot overlap terminal");
        solid_crop(warning,0,0,left,170,0,"Long warning left border");
        solid_crop(warning,right,0,320-right,170,0,"Long warning right border");
    }
}
void check_overview(terminal::TerminalScreen& screen) {
    terminal::Viewport viewport;
    viewport.set_mode(terminal::ViewportMode::Overview80x25);
    require(viewport.columns()==80 && viewport.rows()==25 &&
            viewport.cell_width()==4 && viewport.cell_height()==6,"Overview geometry is 80x25 at 4x6");
    terminal::TerminalModel model;
    model.feed("\x1b[?25l\x1b[48;2;17;29;43m\x1b[2J\x1b[H"
               "X\x1b[1;80HX\x1b[25;1HX\x1b[25;80HX\x1b[H");
    screen.render(model,viewport,true);
    const auto actual = capture(screen);
    bool ink = false;
    for (int y=0; y<6; ++y)
        for (int x=0; x<4; ++x) ink |= pixel(actual,x,y)!=0x111d2b;
    require(ink,"Overview glyph must contain ink");
    equal_crop(actual,0,0,actual,316,0,4,6,"Overview final column");
    equal_crop(actual,0,0,actual,0,144,4,6,"Overview final row");
    equal_crop(actual,0,0,actual,316,144,4,6,"Overview bottom-right cell");
    solid_crop(actual,4,144,312,6,0x111d2b,"All 25 terminal rows stay visible");
    solid_crop(actual,0,150,320,10,0,"Overview gap before readable status");
    terminal::Viewport compact;
    const std::string text="AUTO 80x25 X01-80 Y01-25";
    terminal::TerminalModel oracle;
    oracle.feed("\x1b[?25l\x1b[38;2;135;210;255m\x1b[48;2;20;25;32m"+text);
    screen.render(oracle,compact,true);
    const auto reference=capture(screen);
    equal_crop(actual,0,160,reference,1,0,static_cast<int>(text.size())*6,10,
               "Overview status uses the readable 6x10 font");
    viewport.toggle_follow();
    screen.render(model,viewport,true);
    const auto manual=capture(screen);
    equal_crop(actual,0,0,manual,0,0,320,150,"Overview AUTO/MAN cannot alter terminal pixels");
}

void check_help(terminal::TerminalScreen& screen) {
    const std::vector<std::string> lines{
        "ZRTerm 1.1~preview3", "Fn+W/A/S/D  Pan; enter MAN",
        "Shift+Fn+WASD  Jump to edge", "Fn+Q        AUTO / MAN",
        "Fn+I        Larger text", "Fn+U        Smaller text",
        "Fn+F/Z/X/C  Terminal arrows", "Esc         Hold 3s to exit",
        "Fn+Esc      Exit immediately", "Fn+H / Esc  Close help"
    };
    require(lines.size()==10,"Help contains only version and nine keybinding rows");
    std::vector<Image> text_oracles;
    terminal::Viewport large;
    large.set_mode(terminal::ViewportMode::Large40x12);
    for (size_t i=0;i<lines.size();++i) {
        require(lines[i].size()<=38,"Help line fits without truncation");
        terminal::TerminalModel oracle;
        oracle.feed(std::string("\x1b[?25l\x1b[48;2;16;24;32m\x1b[2J\x1b[H")+
                    (i==0 || i==lines.size()-1 ? "\x1b[38;2;135;210;255m" : "\x1b[38;2;221;221;221m")+lines[i]);
        screen.render(oracle,large,true);
        text_oracles.push_back(capture(screen));
    }
    for (auto mode : {terminal::ViewportMode::Compact53x16,terminal::ViewportMode::Large40x12,
                      terminal::ViewportMode::Overview80x25}) {
        terminal::Viewport viewport;
        viewport.set_mode(mode);
        terminal::TerminalModel model;
        model.feed("\x1b[?25lCHILD CONTENT\x1b[4;7H");
        const auto revision=model.revision();
        screen.render(model,viewport,true,{},0,true,"1.1~preview3");
        const auto help=capture(screen);
        Image expected{320,170,std::vector<unsigned char>(320*170*3)};
        for(int y=0;y<170;++y) for(int x=0;x<320;++x) {
            auto p=(y*320+x)*3; expected.rgb[p]=16;expected.rgb[p+1]=24;expected.rgb[p+2]=32;
        }
        for(size_t i=0;i<lines.size();++i) {
            int top=7+static_cast<int>(i)*14;
            for(int y=0;y<13;++y) for(int x=0;x<static_cast<int>(lines[i].size())*8;++x)
                for(int c=0;c<3;++c)
                    expected.rgb[((top+y)*320+8+x)*3+c]=text_oracles[i].rgb[(y*320+x)*3+c];
        }
        equal_crop(help,0,0,expected,0,0,320,170,"Exact readable help including version and every binding");
        require(model.revision()==revision && model.cursor().row==3 && model.cursor().col==6,
                "Help drawing must not modify terminal cells/cursor");
        model.feed("\x1b[1;1HNEW OUTPUT WHILE HELP OPEN");
        screen.render(model,viewport,true,{},0,true,"1.1~preview3");
        equal_crop(capture(screen),0,0,help,0,0,320,170,"Help remains independent of child output");
        screen.render(model,viewport,true,{},0,true,"1.1~preview4");
        require(capture(screen).rgb!=help.rgb,"Version is dynamic, not a hardcoded help bitmap");
        screen.render(model,viewport,true,{},1000,false,"1.1~preview3");
        const auto countdown=capture(screen);
        screen.render(model,viewport,true,{},1000,true,"1.1~preview3");
        equal_crop(capture(screen),24,39,countdown,24,39,272,92,"Countdown is on top of help");
        screen.render(model,viewport,true);
        require(capture(screen).rgb!=help.rgb && model.cell(0,0).chars[0]=='N',
                "Closing help returns to the live terminal");
    }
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

    terminal::Viewport edge_view;
    edge_view.set_mode(mode);
    terminal::TerminalModel edge_model;
    edge_model.feed("\x1b[?25l\x1b[38;2;231;87;149m\x1b[48;2;17;29;43m日");
    edge_model.feed("\x1b[1;" + std::to_string(edge_view.columns()) + "H日X");
    require(edge_model.cell(0,edge_view.columns()-1).width == 2 &&
            edge_model.cell(0,edge_view.columns()).chars[0] == 0xffffffffU &&
            edge_model.cell(0,edge_view.columns()+1).chars[0] == 'X' &&
            edge_model.cell(1,0).chars[0] == 0,
            "Right-edge wide lead must continue outside the viewport, without wrapping");
    screen.render(edge_model,edge_view,true);
    const auto edge = capture(screen);
    const int right = left+edge_view.columns()*cw;
    equal_crop(edge,left,0,edge,right-cw,0,cw,ch,"Right-clipped Japanese left half");
    solid_crop(edge,right,0,320-right,ch,0,"Fullwidth right edge must not touch display border");
}
void paint(Image& image, int x, int y, int width, int height, unsigned color) {
    for (int py = y; py < y+height; ++py)
        for (int px = x; px < x+width; ++px) {
            const auto index = (py*image.width+px)*3;
            image.rgb[index] = static_cast<unsigned char>(color >> 16);
            image.rgb[index+1] = static_cast<unsigned char>(color >> 8);
            image.rgb[index+2] = static_cast<unsigned char>(color);
        }
}
Image overlay_text_oracle(terminal::TerminalScreen& screen, const std::string& text, bool accent) {
    // Exercise the unchanged terminal-cell BDF path, not the overlay's text helper.
    // Large mode supplies an independent 8x13 raster oracle even for compact UI.
    terminal::Viewport viewport;
    viewport.set_mode(terminal::ViewportMode::Large40x12);
    terminal::TerminalModel model;
    model.feed(std::string("\x1b[?25l\x1b[48;2;16;24;32m\x1b[2J\x1b[H") +
               (accent ? "\x1b[38;2;255;188;112m" : "\x1b[38;2;255;255;255m") + text);
    screen.render(model,viewport,true);
    return capture(screen);
}
void paste_overlay_text(Image& expected, const Image& oracle, size_t length, int top) {
    const int width = static_cast<int>(length)*8;
    const int left = (320-width)/2;
    for (int y = 0; y < 13; ++y)
        for (int x = 0; x < width; ++x)
            for (int c = 0; c < 3; ++c)
                expected.rgb[((top+y)*expected.width+left+x)*3+c] = oracle.rgb[(y*oracle.width+x)*3+c];
}
void check_quit_hold_overlay(terminal::TerminalScreen& screen, terminal::ViewportMode mode) {
    const std::string title = "Hold ESC to exit", cancel = "Release ESC to cancel";
    const auto title_oracle = overlay_text_oracle(screen,title,false);
    const auto cancel_oracle = overlay_text_oracle(screen,cancel,false);
    struct HoldCase {
        uint32_t elapsed_ms;
        const char* remaining_text;
        int remaining_width;
    };
    // Explicit expected values also cover rounding just before/at a tenth and
    // clamping an extreme unsigned input without elapsed-time overflow.
    const HoldCase cases[] = {
        {1000U,"2.0 s remaining",220},
        {1001U,"2.0 s remaining",220},
        {1099U,"2.0 s remaining",210},
        {1100U,"1.9 s remaining",209},
        {2000U,"1.0 s remaining",110},
        {2999U,"0.1 s remaining",1},
        {3000U,"0.0 s remaining",0},
        {3001U,"0.0 s remaining",0},
        {UINT32_MAX,"0.0 s remaining",0},
    };
    std::vector<Image> countdown_oracles;
    for (const auto& test : cases)
        countdown_oracles.push_back(overlay_text_oracle(screen,test.remaining_text,true));

    terminal::TerminalModel model;
    model.feed("\x1b[48;2;17;29;43m\x1b[38;2;231;87;149m\x1b[2J\x1b[H"
               "Terminal still running\x1b[5;3HOUTPUT UNDER THE EXIT OVERLAY"
               "\x1b[8;2HDo not erase child contents\x1b[11;4HNext line\x1b[6;8H");
    const auto revision = model.revision();
    const auto cursor = model.cursor();
    for (bool follow : {true,false}) {
        terminal::Viewport viewport;
        viewport.set_mode(mode);
        if (!follow) viewport.pan(2,1);
        const int vx = viewport.x(), vy = viewport.y();
        const bool blink_on = follow;
        for (const std::string warning : {std::string(),std::string("WARN")}) {
            screen.render(model,viewport,blink_on,warning);
            const auto baseline = capture(screen);
            for (uint32_t hidden_ms : {0U,1U,999U}) {
                screen.render(model,viewport,blink_on,warning,hidden_ms);
                const auto hidden = capture(screen);
                equal_crop(hidden,0,0,baseline,0,0,320,170,"Subthreshold hold is exactly invisible");
            }
            std::vector<unsigned char> previous_countdown;
            std::string previous_text;
            for (size_t i = 0; i < countdown_oracles.size(); ++i) {
                const auto& test = cases[i];
                const std::string label = "Hold overlay at " + std::to_string(test.elapsed_ms) + "ms";
                screen.render(model,viewport,blink_on,warning,test.elapsed_ms);
                const auto actual = capture(screen);
                Image expected = baseline;
                paint(expected,24,39,272,92,0xffffff);
                paint(expected,26,41,268,88,0x101820);
                paste_overlay_text(expected,title_oracle,title.size(),48);
                paste_overlay_text(expected,countdown_oracles[i],std::string(test.remaining_text).size(),67);
                paste_overlay_text(expected,cancel_oracle,cancel.size(),108);
                paint(expected,48,87,224,12,0xffffff);
                paint(expected,50,89,220,8,0x303a46);
                paint(expected,50,89,test.remaining_width,8,0xffbc70);
                // Whole-frame equality proves the opaque box contents, centering,
                // stable BDF size and zero pixel changes outside the box/status.
                equal_crop(actual,0,0,expected,0,0,320,170,label + ": exact entire frame");
                solid_crop(actual,50,89,test.remaining_width,8,0xffbc70,label + ": exact remaining bar");
                solid_crop(actual,50+test.remaining_width,89,220-test.remaining_width,8,
                           0x303a46,label + ": exact empty bar");
                std::vector<unsigned char> countdown;
                for (int y = 67; y < 80; ++y)
                    for (int x = 26; x < 294; ++x)
                        for (int c = 0; c < 3; ++c)
                            countdown.push_back(actual.rgb[(y*actual.width+x)*3+c]);
                if (!previous_text.empty())
                    require((countdown == previous_countdown) == (previous_text == test.remaining_text),
                            label + ": countdown glyphs must change exactly when remaining text changes");
                previous_countdown = countdown;
                previous_text = test.remaining_text;
                // A release on the next render must recover every pixel, including
                // warning text, AUTO/MAN colors, cursor and the compact final row.
                screen.render(model,viewport,blink_on,warning);
                const auto released = capture(screen);
                equal_crop(released,0,0,baseline,0,0,320,170,label + ": release restores baseline");
                require(model.revision() == revision && model.cursor().row == cursor.row &&
                        model.cursor().col == cursor.col && model.cursor_visible(),
                        label + ": rendering cannot mutate terminal state");
                require(viewport.x() == vx && viewport.y() == vy && viewport.following() == follow &&
                        viewport.mode() == mode,label + ": rendering cannot mutate viewport state");
            }
        }
    }
}

Image bell_oracle(const Image& baseline, const terminal::Viewport& viewport) {
    const bool overview = viewport.mode() == terminal::ViewportMode::Overview80x25;
    const int cw = overview ? 6 : viewport.cell_width();
    const int ch = overview ? 10 : viewport.cell_height();
    const int left = (320-viewport.columns()*viewport.cell_width())/2;
    const int right = left+viewport.columns()*viewport.cell_width();
    const int text_right = left+((right-left)/cw-2)*cw;
    const int sy = 170-ch, y = sy+(ch-8)/2;
    const unsigned background = viewport.following() ? 0x141920 : 0x2a1d0c;
    Image expected = baseline;
    paint(expected,text_right,sy,right-text_right,ch,background);
    paint(expected,right-9,y,8,8,0xffffff);
    paint(expected,right-8,y+1,6,6,background);
    return expected;
}

void check_visual_bell(terminal::TerminalScreen& screen, terminal::ViewportMode mode) {
    terminal::TerminalModel model;
    model.feed("\x1b[?25l\x1b[48;2;17;29;43m\x1b[2J\x1b[HCHILD CONTENT\x1b[4;7H");
    uint32_t tick = 10000U;
    for (bool follow : {true,false}) {
        terminal::Viewport viewport;
        viewport.set_mode(mode);
        if (!follow) viewport.toggle_follow();
        for (const std::string warning : {std::string(),std::string(100,'W')}) {
            const auto render = [&](uint32_t now) {
                const auto revision = model.revision();
                screen.render(model,viewport,true,warning,0,false,{},now);
                require(model.revision() == revision && model.cursor().row == 3 && model.cursor().col == 6 &&
                        model.cell(0,0).chars[0] == 'C' && viewport.following() == follow &&
                        viewport.mode() == mode && viewport.x() == 0 && viewport.y() == 0,
                        "Bell rendering cannot mutate terminal or viewport state");
                return capture(screen);
            };
            const auto baseline = render(tick);
            const auto expected = bell_oracle(baseline,viewport);
            const auto check_frame = [&](uint32_t now, bool visible, const std::string& label) {
                const auto actual = render(now);
                equal_crop(actual,0,0,visible ? expected : baseline,0,0,320,170,label);
            };
            check_frame(tick+1U,false,"Initial pre-bell render must not ring");
            model.feed("\a");
            check_frame(tick+10U,true,"BEL has the exact small status indicator");
            model.feed("\a\a");
            check_frame(tick+60U,true,"Batched repeats do not alter the pulse");
            check_frame(tick+129U,true,"Bell is still visible at 119 ms");
            check_frame(tick+130U,false,"Bell expires at 120 ms without new PTY input");
            model.feed("\a");
            check_frame(tick+131U,false,"Repeated BEL during cooldown cannot latch the indicator");
            model.feed("\a");
            check_frame(tick+249U,false,"Rate limit remains quiet at 239 ms");
            model.feed("\a");
            check_frame(tick+250U,true,"A fresh BEL retriggers at the 240 ms boundary");
            model.feed("\a");
            check_frame(tick+369U,true,"Repeated BEL cannot extend a retriggered pulse");
            model.feed("\a");
            check_frame(tick+370U,false,"Continuous BEL stream still has a quiet interval");
            check_frame(tick+1000U,false,"Consumed repeats are never queued for later");
            model.feed("\x1b]2;title\a");
            check_frame(tick+1500U,false,"OSC title BEL terminator must not light the indicator");
            require(model.title() == "title","Visual bell fixture must still accept an OSC title");
            model.feed("\a");
            check_frame(tick+2000U,true,"A later independent bell still works");
            check_frame(tick+2120U,false,"Expiry restores every pixel including a long warning");
            tick += 5000U;
        }
    }

    terminal::Viewport viewport;
    viewport.set_mode(mode);
    const uint32_t start = UINT32_MAX-59U;
    screen.render(model,viewport,true,{},0,false,{},start-1U);
    const auto baseline = capture(screen);
    const auto expected = bell_oracle(baseline,viewport);
    model.feed("\a");
    for (const uint32_t elapsed : {0U,119U,120U,121U,239U,240U,359U,360U}) {
        if (elapsed == 121U || elapsed == 239U || elapsed == 240U) model.feed("\a");
        screen.render(model,viewport,true,{},0,false,{},static_cast<uint32_t>(start+elapsed));
        const bool visible = elapsed < 120U || (elapsed >= 240U && elapsed < 360U);
        equal_crop(capture(screen),0,0,visible ? expected : baseline,0,0,320,170,
                   "Bell duration and cooldown must survive uint32 tick wrap at " + std::to_string(elapsed));
    }
}

void check_bell_overlays(terminal::TerminalScreen& screen, terminal::ViewportMode mode) {
    terminal::TerminalModel model;
    model.feed("\x1b[?25lCHILD CONTENT\x1b[4;7H");
    uint32_t tick = 100000U;
    for (bool follow : {true,false}) {
        terminal::Viewport viewport;
        viewport.set_mode(mode);
        if (!follow) viewport.toggle_follow();
        for (bool help : {true,false}) {
            const uint32_t hold_ms = help ? 0U : 1000U;
            const auto render = [&](uint32_t now, bool modal) {
                screen.render(model,viewport,true,"WARN",modal ? hold_ms : 0U,modal && help,"1.1.1~preview2",now);
                return capture(screen);
            };
            const auto normal = render(tick,false);
            const auto overlay = render(tick+1U,true);
            const auto indicator = bell_oracle(normal,viewport);
            model.feed("\a\a");
            equal_crop(render(tick+10U,true),0,0,overlay,0,0,320,170,"Bells cannot change help or ESC countdown pixels");
            equal_crop(render(tick+20U,false),0,0,normal,0,0,320,170,"Closing an overlay cannot replay pending bells");
            equal_crop(render(tick+400U,false),0,0,normal,0,0,320,170,"Bells suppressed in an overlay are not queued");
            model.feed("\a");
            equal_crop(render(tick+500U,false),0,0,indicator,0,0,320,170,"A fresh post-overlay bell is visible");
            equal_crop(render(tick+510U,true),0,0,overlay,0,0,320,170,"Opening an overlay cancels an active pulse");
            equal_crop(render(tick+520U,false),0,0,normal,0,0,320,170,"Dismissing an overlay does not resume a canceled pulse");
            const auto revision = model.revision();
            equal_crop(render(tick+1000U,false),0,0,normal,0,0,320,170,"Canceled pulse stays off without PTY input");
            require(model.revision() == revision && model.bell_count() != 0 && model.cursor().row == 3 &&
                    model.cursor().col == 6 && model.cell(0,0).chars[0] == 'C' && viewport.following() == follow,
                    "Bell overlay handling preserves terminal and AUTO/MAN state");
            tick += 2000U;
        }
    }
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
        check_geometry(screen,terminal::ViewportMode::Compact53x16,53,16,6,10,1,319,160);
        check_geometry(screen,terminal::ViewportMode::Large40x12,40,12,8,13,0,320,157);
        std::cout << "Exact compact/large geometry, boundary cells and AUTO/MAN status tests passed\n";
        check_overview(screen);
        check_help(screen);
        check_cursor(screen,terminal::ViewportMode::Overview80x25);
        std::cout << "Exact 80x25 boundary/status/cursor and readable help tests passed in all three modes\n";
        const terminal::ViewportMode modes[] = {terminal::ViewportMode::Compact53x16,
                                                terminal::ViewportMode::Large40x12};
        for (auto mode : modes) check_cursor(screen,mode);
        std::cout << "BDF wide-cursor tests passed in compact and large modes\n";
        for (auto mode : modes) check_quit_hold_overlay(screen,mode);
        std::cout << "Opaque ESC countdown, exact BDF text/bar pixels and cancellation tests passed in both modes\n";
        for (auto mode : {terminal::ViewportMode::Compact53x16,terminal::ViewportMode::Large40x12,
                          terminal::ViewportMode::Overview80x25}) {
            check_visual_bell(screen,mode);
            check_bell_overlays(screen,mode);
        }
        std::cout << "Visual BEL timing, cooldown, tick wrap, AUTO/MAN and overlay consumption tests passed in all three modes\n";
        if (!screen.load_system_font("",error)) {
            std::cout << "SKIP: Noto Japanese fallback tests: " << error << '\n';
        } else {
            std::cout << "System font: " << screen.system_font_description() << '\n';
            for (auto mode : modes) {
                check_clipping(screen,mode);
                check_cursor(screen,mode);
            }
            check_cursor(screen,terminal::ViewportMode::Overview80x25);
            std::cout << "Japanese clipping and wide-cursor tests passed (including Overview cursor)\n";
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
