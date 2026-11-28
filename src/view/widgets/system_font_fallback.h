#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace terminal {

// Display-only canonical Japanese kana + dakuten/handakuten composition.
// Returns zero for unsupported pairs. This is deliberately not general shaping.
uint32_t compose_japanese_kana(uint32_t base, uint32_t mark);

struct SystemGlyphMask {
    int width = 0, height = 0;
    int pixel_size = 0; // Actual fitted uniform outline size, useful for diagnostics.
    std::vector<uint8_t> alpha; // Full allocated cell span, row-major; no colors.
};

class SystemFontFallback {
public:
    static constexpr size_t kCacheLimit = 256;
    SystemFontFallback();
    ~SystemFontFallback();
    SystemFontFallback(const SystemFontFallback&) = delete;
    SystemFontFallback& operator=(const SystemFontFallback&) = delete;

    // Empty path tries known installed Noto Japanese filenames, without fontconfig.
    // Opens FreeType only here; failure leaves this fallback disabled.
    bool load(const std::string& path, std::string& error);
    void disable();
    bool enabled() const;
    std::string description() const;

    // A null result is negatively cached. Pointer remains valid until eviction,
    // reload or disable; consume immediately before another glyph lookup.
    // U+3099/U+309A use nonspacing top-right placement within the base cell.
    const SystemGlyphMask* glyph(uint32_t codepoint, int cell_width, int cell_height,
                                 int ascent, bool bold);
    size_t cache_size() const;
    size_t cache_hit_count() const;
    size_t rasterization_count() const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace terminal
