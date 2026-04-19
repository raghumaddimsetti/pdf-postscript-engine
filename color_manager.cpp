#include "color_manager.h"
#include <cmath>
#include <iostream>
#include <fstream>
#include <algorithm>

namespace color {

ColorManager::ColorManager() {
    std::cout << "[ColorManager] Initialized (sRGB default)\n";
}

// ── Static color space conversions ────────────────────────────────────────────

RGB ColorManager::cmykToRgb(const CMYK& c) {
    return {
        (1.0 - c.c) * (1.0 - c.k),
        (1.0 - c.m) * (1.0 - c.k),
        (1.0 - c.y) * (1.0 - c.k)
    };
}

CMYK ColorManager::rgbToCmyk(const RGB& rgb) {
    double k = 1.0 - std::max({rgb.r, rgb.g, rgb.b});
    if (k >= 1.0) return {0, 0, 0, 1};
    return {
        (1.0 - rgb.r - k) / (1.0 - k),
        (1.0 - rgb.g - k) / (1.0 - k),
        (1.0 - rgb.b - k) / (1.0 - k),
        k
    };
}

RGB ColorManager::applyGamma(const RGB& rgb, double gamma) {
    auto g = [gamma](double v) { return std::pow(std::max(0.0, v), 1.0 / gamma); };
    return {g(rgb.r), g(rgb.g), g(rgb.b)};
}

RGB ColorManager::removeGamma(const RGB& rgb, double gamma) {
    auto g = [gamma](double v) { return std::pow(std::max(0.0, v), gamma); };
    return {g(rgb.r), g(rgb.g), g(rgb.b)};
}

RGB ColorManager::linearize(const RGB& rgb) {
    // sRGB to linear light
    auto lin = [](double v) -> double {
        if (v <= 0.04045) return v / 12.92;
        return std::pow((v + 0.055) / 1.055, 2.4);
    };
    return {lin(rgb.r), lin(rgb.g), lin(rgb.b)};
}

RGB ColorManager::delinearize(const RGB& rgb) {
    // Linear light to sRGB
    auto delin = [](double v) -> double {
        v = std::max(0.0, std::min(1.0, v));
        if (v <= 0.0031308) return 12.92 * v;
        return 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
    };
    return {delin(rgb.r), delin(rgb.g), delin(rgb.b)};
}

XYZ ColorManager::rgbToXyz(const RGB& rgb, const std::string& illuminant) {
    // sRGB -> linear -> XYZ D65
    RGB lin = linearize(rgb);
    // sRGB to XYZ D65 matrix (IEC 61966-2-1)
    return {
        lin.r * 0.4124564 + lin.g * 0.3575761 + lin.b * 0.1804375,
        lin.r * 0.2126729 + lin.g * 0.7151522 + lin.b * 0.0721750,
        lin.r * 0.0193339 + lin.g * 0.1191920 + lin.b * 0.9503041
    };
}

double ColorManager::labF(double t) {
    const double delta = 6.0 / 29.0;
    if (t > delta * delta * delta)
        return std::cbrt(t);
    return t / (3.0 * delta * delta) + 4.0 / 29.0;
}

double ColorManager::labFInv(double t) {
    const double delta = 6.0 / 29.0;
    if (t > delta) return t * t * t;
    return 3.0 * delta * delta * (t - 4.0 / 29.0);
}

LAB ColorManager::xyzToLab(const XYZ& xyz, const std::string&) {
    // D65 reference white
    const double Xn = 0.95047, Yn = 1.00000, Zn = 1.08883;
    double fx = labF(xyz.X / Xn);
    double fy = labF(xyz.Y / Yn);
    double fz = labF(xyz.Z / Zn);
    return {
        116.0 * fy - 16.0,
        500.0 * (fx - fy),
        200.0 * (fy - fz)
    };
}

LAB ColorManager::rgbToLab(const RGB& rgb) {
    return xyzToLab(rgbToXyz(rgb));
}

RGB ColorManager::labToRgb(const LAB& lab) {
    const double Xn = 0.95047, Yn = 1.00000, Zn = 1.08883;
    double fy = (lab.L + 16.0) / 116.0;
    XYZ xyz = {
        Xn * labFInv(fy + lab.a / 500.0),
        Yn * labFInv(fy),
        Zn * labFInv(fy - lab.b / 200.0)
    };
    // XYZ D65 to linear sRGB
    double rl =  xyz.X * 3.2404542 - xyz.Y * 1.5371385 - xyz.Z * 0.4985314;
    double gl = -xyz.X * 0.9692660 + xyz.Y * 1.8760108 + xyz.Z * 0.0415560;
    double bl =  xyz.X * 0.0556434 - xyz.Y * 0.2040259 + xyz.Z * 1.0572252;
    return delinearize({rl, gl, bl});
}

HSV ColorManager::rgbToHsv(const RGB& rgb) {
    double maxc = std::max({rgb.r, rgb.g, rgb.b});
    double minc = std::min({rgb.r, rgb.g, rgb.b});
    double v = maxc;
    if (maxc == 0) return {0, 0, v};
    double s = (maxc - minc) / maxc;
    double rc = (maxc - rgb.r) / (maxc - minc);
    double gc = (maxc - rgb.g) / (maxc - minc);
    double bc = (maxc - rgb.b) / (maxc - minc);
    double h;
    if      (rgb.r == maxc) h = bc - gc;
    else if (rgb.g == maxc) h = 2.0 + rc - bc;
    else                    h = 4.0 + gc - rc;
    h = std::fmod(h / 6.0, 1.0);
    if (h < 0) h += 1.0;
    return {h * 360.0, s, v};
}

RGB ColorManager::hsvToRgb(const HSV& hsv) {
    if (hsv.s == 0) return {hsv.v, hsv.v, hsv.v};
    double h = hsv.h / 60.0;
    int i = (int)h;
    double f = h - i;
    double p = hsv.v * (1 - hsv.s);
    double q = hsv.v * (1 - hsv.s * f);
    double t = hsv.v * (1 - hsv.s * (1 - f));
    switch (i % 6) {
        case 0: return {hsv.v, t, p};
        case 1: return {q, hsv.v, p};
        case 2: return {p, hsv.v, t};
        case 3: return {p, q, hsv.v};
        case 4: return {t, p, hsv.v};
        default: return {hsv.v, p, q};
    }
}

double ColorManager::deltaE2000(const LAB& l1, const LAB& l2) {
    // CIE Delta-E 2000 formula
    auto deg = [](double r) { return r * 180.0 / M_PI; };
    auto rad = [](double d) { return d * M_PI / 180.0; };

    double C1 = std::sqrt(l1.a*l1.a + l1.b*l1.b);
    double C2 = std::sqrt(l2.a*l2.a + l2.b*l2.b);
    double Cb = (C1 + C2) / 2.0;
    double Cb7 = std::pow(Cb, 7.0);
    double G = 0.5 * (1.0 - std::sqrt(Cb7 / (Cb7 + std::pow(25.0, 7.0))));

    double a1p = l1.a * (1.0 + G), a2p = l2.a * (1.0 + G);
    double C1p = std::sqrt(a1p*a1p + l1.b*l1.b);
    double C2p = std::sqrt(a2p*a2p + l2.b*l2.b);

    auto hprime = [&](double a, double b) -> double {
        if (a == 0 && b == 0) return 0;
        double h = deg(std::atan2(b, a));
        return h < 0 ? h + 360 : h;
    };
    double h1p = hprime(a1p, l1.b);
    double h2p = hprime(a2p, l2.b);

    double dLp = l2.L - l1.L;
    double dCp = C2p - C1p;
    double dhp;
    if (C1p * C2p == 0)    dhp = 0;
    else if (std::abs(h2p - h1p) <= 180) dhp = h2p - h1p;
    else if (h2p - h1p > 180)  dhp = h2p - h1p - 360;
    else                        dhp = h2p - h1p + 360;
    double dHp = 2.0 * std::sqrt(C1p * C2p) * std::sin(rad(dhp / 2.0));

    double Lbp = (l1.L + l2.L) / 2.0;
    double Cbp = (C1p + C2p) / 2.0;
    double Hbp = (C1p*C2p == 0) ? h1p + h2p :
                 (std::abs(h1p - h2p) <= 180) ? (h1p + h2p) / 2.0 :
                 (h1p + h2p < 360) ? (h1p + h2p + 360) / 2.0 : (h1p + h2p - 360) / 2.0;

    double T = 1 - 0.17*std::cos(rad(Hbp-30)) + 0.24*std::cos(rad(2*Hbp))
                 + 0.32*std::cos(rad(3*Hbp+6)) - 0.20*std::cos(rad(4*Hbp-63));

    double SL = 1 + 0.015 * std::pow(Lbp - 50, 2) / std::sqrt(20 + std::pow(Lbp-50, 2));
    double SC = 1 + 0.045 * Cbp;
    double SH = 1 + 0.015 * Cbp * T;
    double Cbp7 = std::pow(Cbp, 7.0);
    double RC = 2.0 * std::sqrt(Cbp7 / (Cbp7 + std::pow(25.0, 7.0)));
    double dt = 30.0 * std::exp(-std::pow((Hbp - 275.0) / 25.0, 2));
    double RT = -std::sin(rad(2.0 * dt)) * RC;

    double dE = std::sqrt(
        std::pow(dLp / SL, 2) +
        std::pow(dCp / SC, 2) +
        std::pow(dHp / SH, 2) +
        RT * (dCp / SC) * (dHp / SH));
    return dE;
}

void ColorManager::setRenderingIntent(RenderingIntent intent) {
    intent_ = intent;
    const char* names[] = {"Perceptual","RelativeColorimetric","Saturation","AbsoluteColorimetric"};
    std::cout << "[ColorManager] Rendering intent: " << names[(int)intent] << "\n";
}

void ColorManager::printProfileInfo() const {
    std::cout << "=== Color Manager ===\n";
    std::cout << "  Input profile:  " << (input_profile_.is_loaded  ? input_profile_.profile_name  : "sRGB (default)") << "\n";
    std::cout << "  Output profile: " << (output_profile_.is_loaded ? output_profile_.profile_name : "sRGB (default)") << "\n";
    const char* intents[] = {"Perceptual","RelativeColorimetric","Saturation","AbsoluteColorimetric"};
    std::cout << "  Intent: " << intents[(int)intent_] << "\n";
}

} // namespace color
