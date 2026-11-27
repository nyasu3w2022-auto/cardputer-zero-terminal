#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace terminal {

struct BitmapGlyph {
    int width = 0, height = 0, x_offset = 0, y_offset = 0, advance = 0;
    std::vector<uint32_t> rows; // bit width-1 is the leftmost pixel
};

class BitmapFont {
public:
    bool load(const std::string& path, int cell_width, int cell_height, std::string& error);
    const BitmapGlyph* find(uint32_t codepoint) const;
    const BitmapGlyph* glyph(uint32_t codepoint) const;
    int ascent() const { return ascent_; }
    int cell_width() const { return cell_width_; }
    int cell_height() const { return cell_height_; }
private:
    int ascent_ = 0, cell_width_ = 0, cell_height_ = 0;
    std::unordered_map<uint32_t, BitmapGlyph> glyphs_;
};

} // namespace terminal
