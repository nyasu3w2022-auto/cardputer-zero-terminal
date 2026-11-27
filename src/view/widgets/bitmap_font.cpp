#include "bitmap_font.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace terminal {

bool BitmapFont::load(const std::string& path, int cell_width, int cell_height, std::string& error) {
    glyphs_.clear();
    cell_width_ = cell_width;
    cell_height_ = cell_height;
    ascent_ = 0;
    std::ifstream input(path);
    if (!input) { error = "Cannot open BDF font: " + path; return false; }
    BitmapGlyph current;
    int encoding = -1;
    bool in_bitmap = false;
    std::string line;
    try {
        while (std::getline(input, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            std::istringstream words(line);
            std::string token;
            words >> token;
            if (token == "FONT_ASCENT") words >> ascent_;
            else if (token == "STARTCHAR") { current = {}; encoding = -1; in_bitmap = false; }
            else if (token == "ENCODING") words >> encoding;
            else if (token == "DWIDTH") words >> current.advance;
            else if (token == "BBX") {
                words >> current.width >> current.height >> current.x_offset >> current.y_offset;
                if (current.width < 0 || current.width > 32 || current.height < 0 || current.height > 64)
                    throw std::runtime_error("Invalid glyph bounding box");
            }
            else if (token == "BITMAP") in_bitmap = true;
            else if (token == "ENDCHAR") {
                if (current.rows.size() != static_cast<size_t>(current.height))
                    throw std::runtime_error("Invalid glyph bitmap height");
                if (encoding >= 0) glyphs_[static_cast<uint32_t>(encoding)] = std::move(current);
                in_bitmap = false;
            }
            else if (in_bitmap && !token.empty()) {
                if (token.size() > 8) throw std::runtime_error("Glyph wider than 32 bits");
                const int padding = static_cast<int>(token.size() * 4) - current.width;
                if (padding < 0) throw std::runtime_error("Invalid bitmap row width");
                current.rows.push_back(static_cast<uint32_t>(std::stoul(token, nullptr, 16)) >> padding);
            }
        }
        if (ascent_ <= 0 || ascent_ > cell_height_) throw std::runtime_error("Invalid font ascent");
        for (uint32_t c = 32; c <= 126; ++c) {
            const auto* g = find(c);
            if (!g || g->advance != cell_width_) throw std::runtime_error("Font is not the requested fixed-width ASCII font");
        }
    }
    catch (const std::exception& ex) {
        glyphs_.clear();
        error = "Invalid BDF " + path + ": " + ex.what();
        return false;
    }
    error.clear();
    return true;
}

const BitmapGlyph* BitmapFont::find(uint32_t codepoint) const {
    const auto it = glyphs_.find(codepoint);
    return it == glyphs_.end() ? nullptr : &it->second;
}

const BitmapGlyph* BitmapFont::glyph(uint32_t codepoint) const {
    if (const auto* g = find(codepoint)) return g;
    return find('?');
}

} // namespace terminal
