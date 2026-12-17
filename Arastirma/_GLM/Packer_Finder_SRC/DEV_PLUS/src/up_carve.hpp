// ============================================================================
// AVENGERS_PLUS_HARDCORE — up_carve.hpp
// Gömülü nesne ÇIKARIMI (unpack yolu).
// Kaynaklar:
//   broskieking/entropy-map entropymap/carve.py — 18 magic + doğrulayıcılar +
//     boyut çözücüler (PNG IEND yürüyüşü, ZIP EOCD+comment, JPEG EOI) +
//     bilinmeyen boyutta sonraki vuruşa kadar miras (carve.py:171-175)
//   neoz/peid-rs fileinfo.rs:139-224 — genişletilmiş magic kümesi
//     (BMP/WebP/WAV/AVI/MP4/MP3/Ogg/FLAC/WASM/TTF/OTF/WOFF/WOFF2)
// ============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace thanos { namespace up {

struct CarvedObject {
    std::string kind;      // "PNG image", "PE executable", ...
    std::string ext;       // "png", "exe", ...
    size_t offset = 0;
    size_t size = 0;       // çözülen veya miras alınan boyut
    bool sizeResolved = false;
    bool valid = true;     // doğrulayıcı geçti
};

struct CarveReport {
    std::vector<CarvedObject> objects;
    size_t extracted = 0;          // diske yazılan
    std::string outDir;
    std::string detail;
};

// Tarama: 64MiB sınıra kadar magic arar, boyutları çözer, miras uygular.
// offset==0 (kapsayıcının kendisi) atlanır (entropy-map carve.py:163).
CarveReport carve_objects(const uint8_t* d, size_t n);

// Çıkarma: her nesneyi <outDir>/<sıra>_<offset>.<ext> olarak yazar.
size_t carve_extract(const CarveReport& rep, const uint8_t* d, size_t n,
                     const std::string& outDir);

// ---- metin sınıflama (neoz fileinfo.rs:227-481 alt kümesi — statik) ----
// UTF-8/16 BOM, satır-sonu sayımı, shebang, JSON/XML/HTML kaynak tespiti.
struct TextClass {
    bool isText = false;
    std::string encoding;     // "utf8" | "utf8-bom" | "utf16le" | "utf16be" | "ascii"
    std::string lineEndings;  // "lf" | "crlf" | "cr" | "mixed"
    std::string shebang;      // "#!/usr/bin/python" ...
    std::string sourceLang;   // "json" | "xml" | "html" | "yaml" | "toml" | "python" | "js" ...
    double printableRatio = 0.0;
};
TextClass classify_text(const uint8_t* d, size_t n);

}} // namespace
