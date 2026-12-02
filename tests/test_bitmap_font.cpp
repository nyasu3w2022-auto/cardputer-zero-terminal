#include "bitmap_font.h"
#include <iostream>
#include <stdexcept>

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
int main() {
    try {
        for (const auto& size : {std::pair<int,int>{4,6}, {6,10}, {8,13}}) {
            terminal::BitmapFont font;
            std::string error;
            const auto name = std::to_string(size.first) + "x" + std::to_string(size.second) + ".bdf";
            require(font.load(std::string(FONT_ROOT) + "/" + name, size.first, size.second, error), error.c_str());
            for (uint32_t c = 32; c <= 126; ++c) {
                const auto* g = font.find(c);
                require(g && g->advance == size.first, "ASCII glyph missing or non-fixed width");
                require(g->rows.size() == static_cast<size_t>(g->height), "Bitmap row count mismatch");
            }
            require(font.glyph(0x10ffff) == font.find('?'), "Unsupported glyph must use fallback");
            require(font.find(0x2500), "Horizontal box-drawing glyph missing");
        }
        terminal::BitmapFont missing;
        std::string error;
        require(!missing.load("/no-such-font.bdf", 6, 10, error), "Missing font must fail");
        std::cout << "Bitmap font tests passed\n";
        return 0;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
