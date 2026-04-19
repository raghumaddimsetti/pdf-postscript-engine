#pragma once
#include <string>
#include <vector>
#include <map>
#include <cstdint>

namespace font {

enum class FontType { TrueType, Type1, OpenType, CIDFont, Unknown };

struct GlyphMetrics {
    double advance_width;
    double advance_height;
    double left_bearing;
    double top_bearing;
    int width;
    int height;
};

struct GlyphBitmap {
    int width, height;
    std::vector<uint8_t> pixels; // 8-bit grayscale
};

struct FontHeader {
    std::string family_name;
    std::string full_name;
    std::string version;
    FontType type;
    bool is_bold;
    bool is_italic;
    int units_per_em;
    int ascender;
    int descender;
    int line_gap;
};

struct KerningPair {
    uint32_t left_glyph;
    uint32_t right_glyph;
    int value;
};

class FontProcessor {
public:
    FontProcessor();
    ~FontProcessor() = default;

    bool loadFont(const std::string& font_path);
    bool loadFromMemory(const std::vector<uint8_t>& data);

    FontHeader getHeader() const { return header_; }
    FontType detectFontType(const std::string& path);

    // Glyph operations
    GlyphMetrics getGlyphMetrics(uint32_t codepoint) const;
    GlyphBitmap renderGlyph(uint32_t codepoint, double size_pt, int dpi = 72);
    uint32_t charToGlyphIndex(uint32_t unicode_codepoint) const;

    // Text layout
    double measureTextWidth(const std::string& text, double size_pt) const;
    std::vector<GlyphBitmap> layoutText(const std::string& text, double size_pt, int dpi = 72);

    // Kerning
    int getKerning(uint32_t left, uint32_t right) const;

    // Color / rendering
    void setAntiAlias(bool enable) { antialias_ = enable; }
    void setHinting(bool enable) { hinting_ = enable; }

    void printFontInfo() const;

private:
    FontHeader header_;
    bool antialias_ = true;
    bool hinting_ = true;
    std::vector<uint8_t> font_data_;
    std::map<uint32_t, uint32_t> cmap_; // unicode -> glyph index
    std::map<uint32_t, GlyphMetrics> metrics_cache_;
    std::vector<KerningPair> kerning_table_;

    bool parseTrueType();
    bool parseType1();
    bool parseCMap();
    bool parseKerningTable();
    GlyphBitmap rasterizeGlyph(uint32_t glyph_index, double scale);
    void applyHinting(GlyphBitmap& bitmap);
    void applyAntiAliasing(GlyphBitmap& bitmap);
};

} // namespace font
