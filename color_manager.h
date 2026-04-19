#pragma once
#include <vector>
#include <string>
#include <array>
#include <cstdint>

namespace color {

// ── Color space representations ──────────────────────────────────────────────
struct RGB  { double r, g, b; };         // 0.0 – 1.0
struct CMYK { double c, m, y, k; };      // 0.0 – 1.0
struct LAB  { double L, a, b; };         // CIE L*a*b*
struct XYZ  { double X, Y, Z; };
struct HSV  { double h, s, v; };

// ── ICC Profile (simplified) ──────────────────────────────────────────────────
struct ICCProfile {
    std::string profile_name;
    std::string color_space;          // "RGB ", "CMYK", "Lab "
    std::string connection_space;     // "XYZ ", "Lab "
    std::vector<uint8_t> raw_data;
    bool is_loaded = false;
};

// ── Rendering intent (ISO 32000) ──────────────────────────────────────────────
enum class RenderingIntent {
    Perceptual,
    RelativeColorimetric,
    Saturation,
    AbsoluteColorimetric
};

class ColorManager {
public:
    ColorManager();
    ~ColorManager() = default;

    // ICC profile operations
    bool loadInputProfile(const std::string& path);
    bool loadOutputProfile(const std::string& path);
    void setRenderingIntent(RenderingIntent intent);

    // Color space conversions
    static RGB  cmykToRgb(const CMYK& cmyk);
    static CMYK rgbToCmyk(const RGB& rgb);
    static XYZ  rgbToXyz(const RGB& rgb, const std::string& illuminant = "D65");
    static LAB  xyzToLab(const XYZ& xyz, const std::string& illuminant = "D65");
    static LAB  rgbToLab(const RGB& rgb);
    static RGB  labToRgb(const LAB& lab);
    static HSV  rgbToHsv(const RGB& rgb);
    static RGB  hsvToRgb(const HSV& hsv);

    // Gamma correction
    static RGB applyGamma(const RGB& rgb, double gamma = 2.2);
    static RGB removeGamma(const RGB& rgb, double gamma = 2.2);
    static RGB linearize(const RGB& rgb);    // sRGB -> linear
    static RGB delinearize(const RGB& rgb);  // linear -> sRGB

    // ICC-based transform (profile-to-profile)
    RGB applyICCTransform(const RGB& input);
    CMYK applyICCTransformCMYK(const CMYK& input);

    // Delta-E color difference (CIE 2000)
    static double deltaE2000(const LAB& lab1, const LAB& lab2);

    // Gamut check
    bool isInGamut(const LAB& lab) const;
    LAB  gamutMap(const LAB& lab) const;

    // Lookup table generation
    void buildLUT(int grid_size = 17);
    RGB  applyLUT(const RGB& input) const;

    void printProfileInfo() const;

private:
    ICCProfile input_profile_;
    ICCProfile output_profile_;
    RenderingIntent intent_ = RenderingIntent::Perceptual;
    std::vector<RGB> lut_; // 3D LUT flattened
    int lut_size_ = 0;

    bool loadICCProfile(const std::string& path, ICCProfile& profile);
    XYZ  adaptWhitePoint(const XYZ& xyz,
                         const std::string& src_illuminant,
                         const std::string& dst_illuminant);
    static std::array<double, 9> getSRGBMatrix();
    static double labF(double t);
    static double labFInv(double t);
};

} // namespace color
