#include "system_font_fallback.h"

#include <ft2build.h>
#include FT_FREETYPE_H
#include <algorithm>
#include <array>
#include <list>
#include <map>
#include <tuple>
#include <utility>

namespace terminal {
namespace {
// Generated using Python unicodedata.normalize('NFC', base + mark), for
// U+3040..U+30FF and marks U+3099/U+309A. No model/PTY normalization occurs.
struct KanaPair { uint32_t base, mark, composed; };
constexpr KanaPair kKanaPairs[] = {
    {0x3046, 0x3099, 0x3094},
    {0x304b, 0x3099, 0x304c},
    {0x304d, 0x3099, 0x304e},
    {0x304f, 0x3099, 0x3050},
    {0x3051, 0x3099, 0x3052},
    {0x3053, 0x3099, 0x3054},
    {0x3055, 0x3099, 0x3056},
    {0x3057, 0x3099, 0x3058},
    {0x3059, 0x3099, 0x305a},
    {0x305b, 0x3099, 0x305c},
    {0x305d, 0x3099, 0x305e},
    {0x305f, 0x3099, 0x3060},
    {0x3061, 0x3099, 0x3062},
    {0x3064, 0x3099, 0x3065},
    {0x3066, 0x3099, 0x3067},
    {0x3068, 0x3099, 0x3069},
    {0x306f, 0x3099, 0x3070},
    {0x306f, 0x309a, 0x3071},
    {0x3072, 0x3099, 0x3073},
    {0x3072, 0x309a, 0x3074},
    {0x3075, 0x3099, 0x3076},
    {0x3075, 0x309a, 0x3077},
    {0x3078, 0x3099, 0x3079},
    {0x3078, 0x309a, 0x307a},
    {0x307b, 0x3099, 0x307c},
    {0x307b, 0x309a, 0x307d},
    {0x309d, 0x3099, 0x309e},
    {0x30a6, 0x3099, 0x30f4},
    {0x30ab, 0x3099, 0x30ac},
    {0x30ad, 0x3099, 0x30ae},
    {0x30af, 0x3099, 0x30b0},
    {0x30b1, 0x3099, 0x30b2},
    {0x30b3, 0x3099, 0x30b4},
    {0x30b5, 0x3099, 0x30b6},
    {0x30b7, 0x3099, 0x30b8},
    {0x30b9, 0x3099, 0x30ba},
    {0x30bb, 0x3099, 0x30bc},
    {0x30bd, 0x3099, 0x30be},
    {0x30bf, 0x3099, 0x30c0},
    {0x30c1, 0x3099, 0x30c2},
    {0x30c4, 0x3099, 0x30c5},
    {0x30c6, 0x3099, 0x30c7},
    {0x30c8, 0x3099, 0x30c9},
    {0x30cf, 0x3099, 0x30d0},
    {0x30cf, 0x309a, 0x30d1},
    {0x30d2, 0x3099, 0x30d3},
    {0x30d2, 0x309a, 0x30d4},
    {0x30d5, 0x3099, 0x30d6},
    {0x30d5, 0x309a, 0x30d7},
    {0x30d8, 0x3099, 0x30d9},
    {0x30d8, 0x309a, 0x30da},
    {0x30db, 0x3099, 0x30dc},
    {0x30db, 0x309a, 0x30dd},
    {0x30ef, 0x3099, 0x30f7},
    {0x30f0, 0x3099, 0x30f8},
    {0x30f1, 0x3099, 0x30f9},
    {0x30f2, 0x3099, 0x30fa},
    {0x30fd, 0x3099, 0x30fe},
};

bool japanese_family(const char* name) {
    if (!name) return false;
    const std::string family(name);
    return family.find(" JP") != std::string::npos ||
           family.find("SansJP") != std::string::npos ||
           family.find("Sans JP") != std::string::npos ||
           family.find("Japanese") != std::string::npos;
}

uint8_t bitmap_alpha(const FT_Bitmap& bitmap, int x, int y) {
    const auto pitch = static_cast<ptrdiff_t>(bitmap.pitch);
    const auto* row = bitmap.buffer + (pitch >= 0 ? y * pitch : (bitmap.rows - 1 - y) * -pitch);
    if (bitmap.pixel_mode == FT_PIXEL_MODE_MONO)
        return (row[x / 8] & (0x80U >> (x % 8))) ? 255 : 0;
    if (bitmap.pixel_mode == FT_PIXEL_MODE_GRAY) {
        const unsigned levels = bitmap.num_grays > 1 ? bitmap.num_grays - 1 : 255;
        return static_cast<uint8_t>(std::min(255U, (static_cast<unsigned>(row[x]) * 255U + levels / 2) / levels));
    }
    return 0;
}
} // namespace

uint32_t compose_japanese_kana(uint32_t base, uint32_t mark) {
    for (const auto& pair : kKanaPairs)
        if (pair.base == base && pair.mark == mark) return pair.composed;
    return 0;
}

struct SystemFontFallback::Impl {
    using Key = std::tuple<uint32_t, int, int, int, bool>;
    struct Entry {
        bool present = false;
        SystemGlyphMask mask;
        std::list<Key>::iterator recent;
    };
    FT_Library library = nullptr;
    FT_Face face = nullptr;
    std::string description;
    std::list<Key> recent;
    std::map<Key, Entry> cache;
    size_t rasterizations = 0, hits = 0;

    ~Impl() {
        if (face) FT_Done_Face(face);
        if (library) FT_Done_FreeType(library);
    }

    bool open(const std::string& path, bool require_japanese) {
        FT_Face probe = nullptr;
        if (FT_New_Face(library, path.c_str(), 0, &probe)) return false;
        const FT_Long faces = std::min<FT_Long>(probe->num_faces, 64);
        FT_Done_Face(probe);
        FT_Long first_unicode = -1, japanese = -1;
        // Never assume TTC ordering. Prefer its actual Japanese Unicode face.
        for (FT_Long index = 0; index < faces; ++index) {
            if (FT_New_Face(library, path.c_str(), index, &probe)) continue;
            if (!FT_Select_Charmap(probe, FT_ENCODING_UNICODE)) {
                if (first_unicode < 0) first_unicode = index;
                if (japanese_family(probe->family_name)) japanese = index;
            }
            FT_Done_Face(probe);
            if (japanese >= 0) break;
        }
        const FT_Long selected = japanese >= 0 ? japanese : (require_japanese ? -1 : first_unicode);
        if (selected < 0 || FT_New_Face(library, path.c_str(), selected, &face)) return false;
        if (FT_Select_Charmap(face, FT_ENCODING_UNICODE)) {
            FT_Done_Face(face); face = nullptr; return false;
        }
        description = path + " [face " + std::to_string(selected) + ": " +
                      (face->family_name ? face->family_name : "unnamed") + "]";
        return true;
    }

    bool rasterize(uint32_t cp, int width, int height, int ascent, bool bold, SystemGlyphMask& mask) {
        // Limits protect the standalone API; normal terminal spans are 6/12 or 8/16.
        if (width <= 0 || height <= 0 || width > 64 || height > 64 || ascent < 0 || ascent > height)
            return false;
        const FT_UInt index = FT_Get_Char_Index(face, cp);
        if (!index) return false; // Never use FreeType's .notdef glyph.
        const bool mark = cp == 0x3099 || cp == 0x309a;
        const int nominal = height <= 10 ? 8 : 13;
        for (int size = nominal; size >= 1; --size) {
            if (FT_Set_Pixel_Sizes(face, 0, static_cast<FT_UInt>(size))) continue;
            ++rasterizations;
            if (FT_Load_Glyph(face, index, FT_LOAD_RENDER | FT_LOAD_TARGET_NORMAL)) continue;
            const auto& bitmap = face->glyph->bitmap;
            if (bitmap.pixel_mode != FT_PIXEL_MODE_GRAY && bitmap.pixel_mode != FT_PIXEL_MODE_MONO)
                return false;
            const int bw = static_cast<int>(bitmap.width), bh = static_cast<int>(bitmap.rows);
            if (!bitmap.buffer || !bw || !bh) return false;
            const int advance = static_cast<int>((face->glyph->advance.x + 32) / 64);
            // Center the logical advance box, not the ink: punctuation retains bearings.
            // A nonspacing Japanese mark instead sits near its base's right/top edge.
            const int x = mark ? width - bw - (bold ? 1 : 0) - 1 :
                                 (width - advance) / 2 + face->glyph->bitmap_left;
            const int y = mark ? 1 : ascent - face->glyph->bitmap_top;
            if (x < 0 || y < 0 || x + bw + (bold ? 1 : 0) > width || y + bh > height)
                continue; // Uniformly reduce outline size, never stretch or crop the ink.
            mask.width = width; mask.height = height; mask.pixel_size = size;
            mask.alpha.assign(static_cast<size_t>(width * height), 0);
            // Own all coverage before the next FT_Load_Glyph invalidates its slot.
            for (int row = 0; row < bh; ++row) {
                for (int column = 0; column < bw; ++column) {
                    const uint8_t alpha = bitmap_alpha(bitmap, column, row);
                    auto& pixel = mask.alpha[static_cast<size_t>((y + row) * width + x + column)];
                    pixel = std::max(pixel, alpha);
                    if (bold) {
                        auto& adjacent = mask.alpha[static_cast<size_t>((y + row) * width + x + column + 1)];
                        adjacent = std::max(adjacent, alpha);
                    }
                }
            }
            return true;
        }
        return false;
    }
};

SystemFontFallback::SystemFontFallback() = default;
SystemFontFallback::~SystemFontFallback() = default;

bool SystemFontFallback::load(const std::string& path, std::string& error) {
    disable();
    auto candidate = std::make_unique<Impl>();
    if (FT_Init_FreeType(&candidate->library)) {
        error = "Cannot initialize FreeType system-font fallback"; return false;
    }
    bool opened = false;
    if (!path.empty()) opened = candidate->open(path, false);
    else {
        // Fixed, bounded list of installed Noto filenames; no recursive directory scan
        // or fontconfig dependency, and no font downloads or bundled font additions.
        constexpr const char* paths[] = {
            "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
            "/usr/share/fonts/opentype/noto/NotoSansCJK-Medium.ttc",
            "/usr/share/fonts/opentype/noto/NotoSansCJKjp-Regular.otf",
            "/usr/share/fonts/opentype/noto/NotoSansCJKjp-Medium.otf",
            "/usr/share/fonts/opentype/noto/NotoSansJP-Regular.otf",
            "/usr/share/fonts/opentype/noto/NotoSansJP-Medium.otf",
            "/usr/share/fonts/truetype/noto/NotoSansJP-Regular.ttf",
        };
        for (const auto* filename : paths) {
            if (candidate->open(filename, true)) { opened = true; break; }
        }
    }
    if (!opened) {
        error = path.empty() ? "No installed Noto Japanese Unicode font found" :
                               "Cannot open Unicode system font: " + path;
        return false;
    }
    impl_ = std::move(candidate);
    error.clear();
    return true;
}

void SystemFontFallback::disable() { impl_.reset(); }
bool SystemFontFallback::enabled() const { return impl_ && impl_->face; }
std::string SystemFontFallback::description() const { return impl_ ? impl_->description : std::string{}; }
size_t SystemFontFallback::cache_size() const { return impl_ ? impl_->cache.size() : 0; }
size_t SystemFontFallback::cache_hit_count() const { return impl_ ? impl_->hits : 0; }
size_t SystemFontFallback::rasterization_count() const { return impl_ ? impl_->rasterizations : 0; }

const SystemGlyphMask* SystemFontFallback::glyph(uint32_t cp, int width, int height, int ascent, bool bold) {
    if (!enabled()) return nullptr;
    const Impl::Key key(cp, width, height, ascent, bold);
    auto existing = impl_->cache.find(key);
    if (existing != impl_->cache.end()) {
        ++impl_->hits;
        impl_->recent.splice(impl_->recent.begin(), impl_->recent, existing->second.recent);
        return existing->second.present ? &existing->second.mask : nullptr;
    }
    if (impl_->cache.size() >= kCacheLimit) {
        impl_->cache.erase(impl_->recent.back());
        impl_->recent.pop_back();
    }
    impl_->recent.push_front(key);
    Impl::Entry entry;
    entry.recent = impl_->recent.begin();
    entry.present = impl_->rasterize(cp, width, height, ascent, bold, entry.mask);
    const auto added = impl_->cache.emplace(key, std::move(entry));
    return added.first->second.present ? &added.first->second.mask : nullptr;
}

} // namespace terminal
