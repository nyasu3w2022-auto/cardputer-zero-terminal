#include "system_font_fallback.h"

#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void test_composition() {
    using terminal::compose_japanese_kana;
    // Canonical pairs in the K/S/T/H rows of each syllabary, including irregular
    // chi/tsu spacing. Independent expectations cover all 58 generated pairs.
    constexpr uint32_t voiced_bases[] = {
        0x304b,0x304d,0x304f,0x3051,0x3053,0x3055,0x3057,0x3059,0x305b,0x305d,
        0x305f,0x3061,0x3064,0x3066,0x3068,0x306f,0x3072,0x3075,0x3078,0x307b,
        0x30ab,0x30ad,0x30af,0x30b1,0x30b3,0x30b5,0x30b7,0x30b9,0x30bb,0x30bd,
        0x30bf,0x30c1,0x30c4,0x30c6,0x30c8,0x30cf,0x30d2,0x30d5,0x30d8,0x30db,
    };
    for (uint32_t base : voiced_bases)
        require(compose_japanese_kana(base,0x3099) == base+1, "Voiced kana canonical composition wrong");
    for (uint32_t base : {0x306fU,0x3072U,0x3075U,0x3078U,0x307bU,
                          0x30cfU,0x30d2U,0x30d5U,0x30d8U,0x30dbU})
        require(compose_japanese_kana(base,0x309a) == base+2, "Semi-voiced kana canonical composition wrong");
    constexpr std::array<std::array<uint32_t,3>,8> exceptions{{
        {{0x3046,0x3099,0x3094}}, {{0x309d,0x3099,0x309e}},
        {{0x30a6,0x3099,0x30f4}}, {{0x30fd,0x3099,0x30fe}},
        {{0x30ef,0x3099,0x30f7}}, {{0x30f0,0x3099,0x30f8}},
        {{0x30f1,0x3099,0x30f9}}, {{0x30f2,0x3099,0x30fa}},
    }};
    for (const auto& pair : exceptions)
        require(compose_japanese_kana(pair[0],pair[1]) == pair[2], "Exceptional canonical kana composition wrong");
    require(compose_japanese_kana(0x304c,0x3099) == 0, "Already voiced kana must not compose again");
    require(compose_japanese_kana('a',0x3099) == 0, "Non-Japanese composition is out of scope");
    require(compose_japanese_kana(0x304b,0x0301) == 0, "General accent shaping is out of scope");
    require(compose_japanese_kana(0x304b,0x309a) == 0, "Unsupported handakuten pair must not compose");
    require(compose_japanese_kana(0xff76,0xff9e) == 0, "Compatibility normalization must not occur");
    size_t found = 0;
    for (uint32_t base = 0x3040; base < 0x3100; ++base)
        for (uint32_t mark : {0x3099U,0x309aU})
            if (compose_japanese_kana(base,mark)) ++found;
    require(found == 58, "Expected exactly 58 canonical kana pairs");
}

struct Bounds { int left, right, top, bottom; };
Bounds check_mask(const terminal::SystemGlyphMask* mask, int width, int height, int nominal) {
    require(mask, "Required Japanese glyph missing");
    require(mask->width == width && mask->height == height, "Mask must use full allocated cell span");
    require(mask->alpha.size() == static_cast<size_t>(width*height), "Mask storage dimensions mismatch");
    require(mask->pixel_size >= 1 && mask->pixel_size <= nominal, "Outline size must fit uniformly without upscaling");
    Bounds bounds{width,-1,height,-1};
    bool intermediate = false;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const auto alpha = mask->alpha[static_cast<size_t>(y*width+x)];
            if (!alpha) continue;
            intermediate |= alpha != 255;
            bounds.left = std::min(bounds.left,x); bounds.right = std::max(bounds.right,x);
            bounds.top = std::min(bounds.top,y); bounds.bottom = std::max(bounds.bottom,y);
        }
    }
    require(bounds.right >= bounds.left && bounds.bottom >= bounds.top, "Glyph mask must have nonempty ink");
    require(bounds.left >= 0 && bounds.right < width && bounds.top >= 0 && bounds.bottom < height,
            "All coverage must fit within the allocated span");
    require(intermediate, "Noto mask should retain grayscale coverage rather than thresholding");
    return bounds;
}

void test_loaded_font(terminal::SystemFontFallback& font, bool japanese) {
    require(font.enabled() && !font.description().empty(), "Loaded font needs a diagnostic description");
    if (japanese) {
        require(font.description().find("JP") != std::string::npos ||
                font.description().find("Japanese") != std::string::npos, "Autodiscovery must choose a Japanese face");
    }
    // Real JP Noto path samples: 日/本/語/漢 plus dense 鬱 and Japanese marks.
    constexpr uint32_t samples[] = {0x65e5,0x672c,0x8a9e,0x6f22,0x9b31,0x304c,0x30d1,0x3099,0x309a};
    for (const auto& mode : {std::array<int,4>{12,10,8,8}, {16,13,11,13}}) {
        const int width=mode[0], height=mode[1], ascent=mode[2], nominal=mode[3];
        for (uint32_t cp : samples) {
            for (bool bold : {false,true}) {
                const auto* mask = font.glyph(cp,width,height,ascent,bold);
                const auto bounds = check_mask(mask,width,height,nominal);
                if (cp == 0x3099 || cp == 0x309a) {
                    require(bounds.left >= width/2 && bounds.top <= 2, "Japanese mark must overlay at right/top, not negative bearing");
                    require(bounds.right < width-1, "Japanese mark should retain a right margin, including bold");
                }
                const auto coverage = mask->alpha;
                const size_t count = font.rasterization_count(), hits = font.cache_hit_count();
                const auto* again = font.glyph(cp,width,height,ascent,bold);
                require(again == mask && again->alpha == coverage, "Cache hit must retain owned grayscale mask");
                require(font.rasterization_count() == count && font.cache_hit_count() == hits+1,
                        "Cached glyph must not re-rasterize");
            }
        }
        for (uint32_t cp : {0x3001U,0x3002U}) {
            const auto bounds = check_mask(font.glyph(cp,width,height,ascent,false),width,height,nominal);
            require(bounds.left < width/2 && bounds.top >= height/2,
                    "Punctuation bearings must stay low/left, not centered by ink");
        }
        // Each geometry/ascent/style is a distinct key; valid alternate metrics
        // must not accidentally reuse the original mask.
        const auto* original = font.glyph(0x65e5,width,height,ascent,false);
        const auto original_bytes = original->alpha;
        const auto count = font.rasterization_count();
        check_mask(font.glyph(0x65e5,width,height,ascent-1,false),width,height,nominal);
        require(font.rasterization_count() > count, "Ascent must participate in cache key");
        require(original->alpha == original_bytes, "FreeType slot reuse must not overwrite owned masks");
        check_mask(font.glyph(0x3099,width/2,height,ascent,true),width/2,height,nominal);
        // Precomposed and decomposed selection must address the exact same mask.
        const auto* precomposed = font.glyph(0x304c,width,height,ascent,false);
        const auto* selected = font.glyph(terminal::compose_japanese_kana(0x304b,0x3099),width,height,ascent,false);
        require(precomposed == selected, "Canonical display selection must equal precomposed glyph");
    }
    const size_t before_miss = font.cache_size(), count = font.rasterization_count();
    require(!font.glyph(0x10ffff,12,10,8,false), "Unknown Unicode must reject .notdef");
    require(font.cache_size() == before_miss+1, "Unknown glyph must be negatively cached");
    const size_t hits = font.cache_hit_count();
    require(!font.glyph(0x10ffff,12,10,8,false), "Cached unknown glyph must remain absent");
    require(font.cache_hit_count() == hits+1 && font.rasterization_count() == count,
            "Negative cache hit must not rasterize or grow cache");
    require(!font.glyph(0x65e5,0,10,8,false), "Invalid zero-width geometry must fail safely");
    require(!font.glyph(0x65e5,1000000,10,8,false), "Unbounded geometry must fail safely");

    // Recent success survives >256 misses; old negative entry is eventually evicted.
    require(font.glyph(0x65e5,12,10,8,false), "Need cached success for LRU test");
    const size_t stable_count = font.rasterization_count();
    for (uint32_t i=0; i<300; ++i) {
        require(!font.glyph(0xf0000+i,12,10,8,false), "Private-use negative eviction sample unexpectedly covered");
        require(font.glyph(0x65e5,12,10,8,false), "Recent positive entry must survive eviction");
        require(font.cache_size() <= terminal::SystemFontFallback::kCacheLimit, "Cache must never grow above 256 including misses");
    }
    require(font.cache_size() == 256 && font.rasterization_count() == stable_count,
            "LRU bound or recent-hit rasterization behavior incorrect");
    const auto old_hits = font.cache_hit_count();
    require(!font.glyph(0x10ffff,12,10,8,false), "Evicted unknown remains absent");
    require(font.cache_hit_count() == old_hits, "Old negative entry should have been evicted");
    require(!font.glyph(0x10ffff,12,10,8,false), "Reinserted negative cache failed");
    require(font.cache_hit_count() == old_hits+1, "Reinserted negative result must cache");
}
} // namespace

int main(int argc, char** argv) {
    try {
        test_composition();
        terminal::SystemFontFallback font;
        std::string error = "stale";
        require(!font.enabled() && font.description().empty() && font.cache_size() == 0,
                "Constructor must leave FreeType/font unopened");
        require(!font.glyph(0x65e5,12,10,8,false), "Disabled fallback must not render");
        require(!font.load("/no-such-zrterm-system-font.ttf",error) && !error.empty(), "Explicit missing path must report failure");
        require(!font.enabled() && font.cache_size() == 0, "Failed load must leave fallback disabled");
        const std::string path = argc > 1 ? argv[1] : "";
        if (!font.load(path,error)) {
            if (!path.empty()) throw std::runtime_error(error);
            std::cout << "SKIP: installed Noto Japanese font unavailable: " << error << '\n';
            std::cout << "System font failure/composition tests passed (font-dependent tests skipped)\n";
            return 0;
        }
        require(error.empty(), "Successful load must clear stale error");
        std::cout << "System font: " << font.description() << '\n';
        test_loaded_font(font,path.empty());
        for (int i=0; i<16; ++i) {
            require(font.load(path,error), "Reload should succeed and release previous FreeType resources");
            require(font.cache_size() == 0 && font.rasterization_count() == 0 && font.cache_hit_count() == 0,
                    "Reload must reset font-dependent cache and statistics");
            check_mask(font.glyph(0x6f22,16,13,11,true),16,13,13);
            font.disable();
            font.disable();
            require(!font.enabled() && font.cache_size() == 0 && font.description().empty(), "Disable must release resources idempotently");
        }
        require(font.load(path,error), "Final reload failed");
        require(font.glyph(0x65e5,12,10,8,false), "Final loaded glyph unavailable");
        require(!font.load("/no-such-zrterm-system-font.ttf",error), "Reloading nonexistent file must fail");
        require(!font.enabled() && font.cache_size() == 0, "Failed reload must release old face/cache");
        std::cout << "System font tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "System font test failure: " << e.what() << '\n';
        return 1;
    }
}
