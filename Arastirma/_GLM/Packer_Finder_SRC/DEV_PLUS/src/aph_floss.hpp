// ============================================================================
// AVENGERS_PLUS_HARDCORE — aph_floss.hpp
// FLOSS'ın STATİK taşınabilir parçaları (emülatörsüz):
//   1) Kod çözücü-fonksiyon adayı puanlaması — features/extract.py:50-365 +
//      identify.py:84-133 (nzxor/shift/mov sayımları + security-cookie filtresi
//      + tight-loop tespiti + ağırlıklı skor + ilk-20)
//   2) Go stack-string çıkarımı — language/go/extract.py:40-130
//      (amd64: 48 BA/B8, 81 78/79 08, 66 81 78/79 0C, 80 78/79 0E
//       i386:  81 F9/38/7D 00/3B, 66 81 F9/7B/78/7D, 80 7B/7D/F8/78)
// Kaynak: detect-it-easy-software/detect-it-easy (= FLARE-FLOSS yeniden paketi)
// ============================================================================
#pragma once
#include "common.hpp"
#include <string>
#include <vector>

namespace thanos {

struct DecoderCandidate {
    size_t offset = 0;         // pencere başlangıcı
    double score = 0.0;        // ağırlıklı 0..1
    int nzxor = 0, shifts = 0, movs = 0, tightLoops = 0;
};
struct ExtractedString {
    std::string value;
    size_t offset = 0;
    std::string origin;        // "go-amd64" / "go-i386" / "winapi" ...
};

// Kod çözücü adayları: yürütülebilir bölümleri 4KiB pencerelerde tarar.
std::vector<DecoderCandidate> scanDecoderCandidates(const BinaryInfo& bin);

// Go stack-string'leri (FLOSS statik desenleri — tam bayt dizisi birebir).
std::vector<ExtractedString> goStackStrings(const BinaryInfo& bin);

} // namespace
