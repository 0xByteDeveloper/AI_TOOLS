// ============================================================================
// THANOS — analyzer.hpp / analyzer.cpp
// [A — Space Stone] Entropi motoru
// [N — Time Stone]  Metadata motoru (Rich header + linker + version info)
//
// Kaynaklar:
//  A: Spinel entropy.zig (MIT) — 7.2 eşiği, min 256 bayt, pencere 1024/step 256,
//     bölge birleştirme; entropy-map (MIT) — chi2/printable/zero, 6.8/7.2/7.4/7.7 bantları;
//     PE-Informer (MIT) — 7.4 eşiği, .rsrc muafiyeti; DIE protector kuralları —
//     Zprotect>7.6, Themida>=7.5, VMProtect>7.6, DosX tüm-görüntü>7.3
//  N: PE-Informer PEParser.cpp (MIT) — Rich çözümü (hatası düzeltildi) + CompId 3849 tablo +
//     linker fallback tablosu; DIE getVersionStringInfo/getManifest davranışı
// ============================================================================
#pragma once
#include "common.hpp"
#include "entropy.hpp"

namespace thanos {

class EntropyEngine {
public:
    // hem motoru çalıştırır hem BinaryInfo bölüm entropilerini doldurur (H/S/N bunları okur)
    EngineResult run(BinaryInfo& bin, EntropyDetail& detail);
};

class MetadataEngine {
public:
    EngineResult run(const BinaryInfo& bin);
    // Rich girişlerinden linker/toolchain metni (PE-Informer GetLinkerString)
    static std::string linkerFromRich(const BinaryInfo& bin);
    static std::string linkerFromFallback(const BinaryInfo& bin);
};

} // namespace thanos
