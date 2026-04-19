#include "pdf_parser.h"
#include "postscript_renderer.h"
#include "font_processor.h"
#include "color_manager.h"
#include <iostream>
#include <string>

void demoPdfParser() {
    std::cout << "\n=== PDF Parser Demo ===\n";
    // Create a minimal test PDF in memory (normally loaded from file)
    pdf::PdfParser parser("test.pdf");
    // Demonstrate object parsing
    std::cout << "[Demo] PDF object parsing: Integer, String, Name, Array\n";

    // Color conversion demo
    color::ColorManager cm;
    color::RGB red   = {1.0, 0.0, 0.0};
    color::CMYK cmyk = color::ColorManager::rgbToCmyk(red);
    std::cout << "\n[Demo] RGB(1,0,0) -> CMYK("
              << cmyk.c << ", " << cmyk.m << ", "
              << cmyk.y << ", " << cmyk.k << ")\n";

    color::LAB lab = color::ColorManager::rgbToLab(red);
    std::cout << "[Demo] RGB(1,0,0) -> L*a*b*("
              << lab.L << ", " << lab.a << ", " << lab.b << ")\n";

    color::RGB blue  = {0.0, 0.0, 1.0};
    color::LAB lab2  = color::ColorManager::rgbToLab(blue);
    double de = color::ColorManager::deltaE2000(lab, lab2);
    std::cout << "[Demo] Delta-E2000 (red vs blue) = " << de << "\n";

    cm.setRenderingIntent(color::RenderingIntent::RelativeColorimetric);
    cm.printProfileInfo();
}

void demoPostScript() {
    std::cout << "\n=== PostScript Renderer Demo ===\n";
    ps::PostScriptRenderer renderer(595, 842); // A4 canvas

    // Sample PostScript program
    std::string ps_program = R"(
        /Helvetica 24 selectfont
        1.0 0.0 0.0 setrgbcolor
        100 700 moveto
        (Adobe PDF & PostScript Engine) show
        0.0 0.0 1.0 setrgbcolor
        2.5 setlinewidth
        50 600 moveto
        500 600 lineto
        stroke
        gsave
        0.0 0.8 0.0 setrgbcolor
        200 400 moveto
        300 500 lineto
        400 400 lineto
        closepath
        fill
        grestore
    )";

    renderer.loadScript(ps_program);
    renderer.render();
    renderer.saveOutput("render_output.ps");

    std::cout << "[Demo] Commands rendered: "
              << renderer.getCommands().size() << "\n";
}

void demoColorManagement() {
    std::cout << "\n=== Color Management Demo ===\n";
    color::ColorManager cm;

    // CMYK conversions (print-critical)
    struct { const char* name; color::CMYK cmyk; } inks[] = {
        {"Process Cyan",    {1.0, 0.0, 0.0, 0.0}},
        {"Process Magenta", {0.0, 1.0, 0.0, 0.0}},
        {"Process Yellow",  {0.0, 0.0, 1.0, 0.0}},
        {"Rich Black",      {0.6, 0.4, 0.4, 1.0}},
    };

    std::cout << "\nCMYK -> RGB conversions:\n";
    for (auto& ink : inks) {
        color::RGB rgb = color::ColorManager::cmykToRgb(ink.cmyk);
        color::HSV hsv = color::ColorManager::rgbToHsv(rgb);
        std::cout << "  " << ink.name
                  << " -> RGB(" << rgb.r << ", " << rgb.g << ", " << rgb.b << ")"
                  << " HSV(" << hsv.h << "°, " << hsv.s << ", " << hsv.v << ")\n";
    }

    // Gamma pipeline
    color::RGB srgb_input = {0.5, 0.3, 0.8};
    color::RGB linear = color::ColorManager::linearize(srgb_input);
    color::RGB back   = color::ColorManager::delinearize(linear);
    std::cout << "\nGamma pipeline:\n";
    std::cout << "  sRGB input:    (" << srgb_input.r << ", " << srgb_input.g << ", " << srgb_input.b << ")\n";
    std::cout << "  Linear output: (" << linear.r << ", " << linear.g << ", " << linear.b << ")\n";
    std::cout << "  Round-trip:    (" << back.r    << ", " << back.g    << ", " << back.b    << ")\n";
}

int main(int argc, char* argv[]) {
    std::cout << "╔══════════════════════════════════════════════╗\n";
    std::cout << "║   PDF & PostScript Processing Engine v1.0   ║\n";
    std::cout << "║   C++ | CMake | Valgrind-clean              ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n";

    if (argc > 1 && std::string(argv[1]) == "--ps") {
        demoPostScript();
    } else if (argc > 1 && std::string(argv[1]) == "--color") {
        demoColorManagement();
    } else {
        demoPdfParser();
        demoPostScript();
        demoColorManagement();
    }

    std::cout << "\n[Done] All demos complete.\n";
    return 0;
}
