// ============================================================================
// THANOS — heuristics.hpp / heuristics.cpp   [H — Reality Stone]
// Yapısal sezgisel motor: PE/ELF/Mach-O bölüm & EP & import & overlay analizi
//
// Kaynaklar (docs/ANALYSIS_95_REPOS.md):
//  - cylance/PyPackerDetect (AGPL-3 — davranış yeniden implementasyonu, kod kopyası DEĞİL):
//      BadEntryPointSectionDetector (acceptable/alt/delphi/driver listeleri, overlap tespiti),
//      LowImportCountDetector (≤10, mscoree/.NET guard),
//      PackerSectionNameDetector (56 girişli sözlük), NonStandardSectionNameDetector (74 beyaz liste)
//  - songshiyu777/pe-anomaly (MIT): 9 kural — virtual-section, RWX, sparse-imports,
//      orphan-entry, packer-entry-section, entry-in-non-code, tls-callbacks,
//      size-mismatch, many-exec-sections
//  - 1v4mp1r3/binary-packer-analysis-lab (packlab): overlay eşiği (>1MiB ∥ >%20), imports==0
//  - omakasekim/Spinel (MIT): ELF "UPX! ilk 4KiB + bölüm tablosu yok" kuralı, .vmp+digit kuralı
//  - usevel/PE-Informer (MIT): ".text yoksa packer" kuralı
// ============================================================================
#pragma once
#include "common.hpp"

namespace thanos {

class HeuristicsEngine {
public:
    EngineResult run(const BinaryInfo& bin);
};

} // namespace thanos
