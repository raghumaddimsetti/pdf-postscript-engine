# PDF & PostScript Processing Engine

A C++17 document processing engine implementing core **PDF** and **PostScript** rendering workflows — including font processing, color management (CMYK/ICC), and rasterization pipelines.

Built to demonstrate systems-level C++ skills aligned with Adobe's print technology stack.

---

## Features

| Module | Description |
|---|---|
| **PDF Parser** | Parses PDF headers, XRef tables, object streams, page trees |
| **PostScript Renderer** | Tokenizes and executes PostScript programs (moveto, lineto, curveto, fill, stroke, text, gsave/grestore, CTM transforms) |
| **Font Processor** | TrueType & Type1 font loading, glyph metrics, kerning, anti-aliased rendering |
| **Color Manager** | RGB↔CMYK↔L\*a\*b\*↔XYZ conversions, ICC profile pipeline, gamma correction, CIE Delta-E 2000 |

---

## Tech Stack

- **Language:** C++17
- **Build:** CMake 3.16+
- **Platforms:** Linux, Windows (MSVC), Embedded (ARM cross-compile)
- **Profiling:** Valgrind Memcheck, Helgrind, Callgrind

---

## Build

```bash
# Linux / macOS
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
./pdf_engine

# Debug build (with AddressSanitizer)
cmake .. -DCMAKE_BUILD_TYPE=Debug
make -j$(nproc)
./pdf_engine
```

### Windows (MSVC)
```powershell
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022"
cmake --build . --config Release
.\Release\pdf_engine.exe
```

### Cross-compile for ARM (Embedded)
```bash
cmake .. -DCMAKE_TOOLCHAIN_FILE=../cmake/arm-toolchain.cmake
make -j$(nproc)
```

---

## Valgrind Profiling

```bash
cd build && cmake .. -DCMAKE_BUILD_TYPE=Debug && make

# Memory leak check
make memcheck

# Thread race detection
make helgrind

# CPU performance profiling
make callgrind
kcachegrind callgrind.out   # visualize
```

---

## Project Structure

```
pdf-postscript-engine/
├── include/
│   ├── pdf_parser.h          # PDF object model, XRef, page tree
│   ├── postscript_renderer.h # PS graphics state, operator dispatch
│   ├── font_processor.h      # TrueType/Type1 glyph engine
│   └── color_manager.h       # ICC, CMYK, CIE color pipelines
├── src/
│   ├── main.cpp              # Demo entry point
│   ├── pdf_parser.cpp
│   ├── postscript_renderer.cpp
│   └── color_manager.cpp
├── CMakeLists.txt
└── README.md
```

---

## Sample Output

```
╔══════════════════════════════════════════════╗
║   PDF & PostScript Processing Engine v1.0   ║
╚══════════════════════════════════════════════╝

[PdfParser] PDF Version: 1.7
[PdfParser] XRef table: 42 entries
[PdfParser] Parse complete. Pages: 10

[PS Renderer] Tokenized: 28 tokens
[PS Renderer] Draw text "Adobe PDF & PostScript Engine" at (100, 700)
[PS Renderer] Rasterizing path (3 pts, fill)

[Demo] RGB(1,0,0) -> CMYK(0, 1, 1, 0)
[Demo] RGB(1,0,0) -> L*a*b*(53.23, 80.11, 67.22)
[Demo] Delta-E2000 (red vs blue) = 52.88
```

---

## Key Algorithms

- **PostScript interpreter:** Stack-based operator dispatch with graphics state stack (gsave/grestore)
- **Bezier rasterization:** De Casteljau subdivision approximated as polyline segments
- **sRGB ↔ XYZ ↔ L\*a\*b\*:** IEC 61966-2-1 matrix + CIE standard observer
- **CIE Delta-E 2000:** Full CIEDE2000 implementation for perceptual color difference
- **ICC rendering intents:** Perceptual, RelativeColorimetric, Saturation, AbsoluteColorimetric

---

## Author

**Maddimsetti Raghu Sai** — [linkedin.com/in/raghusai1](https://linkedin.com/in/raghusai1)
