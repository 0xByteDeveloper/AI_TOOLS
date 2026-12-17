// ============================================================================
// THANOS — entropy.hpp / entropy.cpp
// Shannon entropi + artımlı kayan pencere + yüksek-entropi bölge birleştirme
//
// Kaynaklar (docs/ANALYSIS_95_REPOS.md):
//  - omakasekim/Spinel entropy.zig (MIT)  : packed_threshold=7.2, min_packed_size=256,
//        artımlı kayan pencere O(len+win*256), findHighEntropyRegions, bütçe koruması
//  - broskieking/entropy-map (MIT)        : window=4096, step=win/4, chi-square,
//        printable/zero oranı, bölge sınıflama bantları
//  - usevel/PE-Informer (MIT)             : section entropi cache'i, 7.4 eşiği (.rsrc muaf)
// ============================================================================
#pragma once
#include "common.hpp"

namespace thanos {

struct EntropyStats {
    double entropy = 0.0;        // tüm aralık Shannon (bit/bayt, [0,8])
    double chiSquare = 0.0;      // uniformdan sapma (entropy-map)
    double printable = 0.0;      // yazdırılabilir bayt oranı
    double zeroRatio = 0.0;      // null bayt oranı
    double meanByte = 0.0;       // ortalama bayt değeri
};

struct EntropyRegion { size_t start, end; double mean, peak; };

// THANOS tarama entropi detayı (A motoru doldurur, rapor/WebGUI kullanır)
struct EntropyDetail {
    double fileEntropy = 0;
    double codeEntropy = 0;            // en yüksek exec bölüm
    std::string codeSection;
    std::vector<double> windowEntropy; // kayan pencere (grafik için)
    size_t window = 0, step = 0;
    std::vector<EntropyRegion> hotRegions;
    std::vector<EntropyRegion> gaps;   // THANOS+ v2 (entropy-map)
    double chiSquare = 0, printable = 0, zeroRatio = 0;
    // THANOS+ v2 eklemleri
    double segProfile[5] = {0,0,0,0,0};  // PacketDetector 5-parça entropi profili (log2 düzeltmesiyle)
    double blockMin = -1, blockMax = -1; // DIE-php: ilk 64×256B blok entropi min/max
    size_t analyzedBytes = 0;            // Spinel bütçe muhasebesi
};

// Tek aralık Shannon entropisi + yan istatistikler
EntropyStats entropyStats(const uint8_t* d, size_t n);

// Artımlı kayan pencere (Spinel WindowIterator port'u):
//  maliyet O(n + pencereler*256); pencere veriden küçük olmalı
std::vector<double> slidingWindowEntropy(const uint8_t* d, size_t n, size_t window, size_t step);

// Komşu/dokunan pencereleri birleştirerek yüksek-entropi bölgeleri (Spinel findHighEntropyRegions)
// THANOS+ v2 DÜZELTME: bölge 'end' her birleşen pencereyle güncellenir
// (v1'de ilk pencerenin sonunda takılı kalıyordu — çok-pencereli bölgeler kısalıyordu)
std::vector<EntropyRegion> findHighEntropyRegions(const std::vector<double>& win,
                                                  size_t window, size_t step, double threshold);

// THANOS+ v2: düşük-entropi boşlukları (entropy-map gaps: ≤threshold, en az minSpan pencere)
// — sıkıştırılmış dosyadaki hizalama/padding boşluklarını bulur
std::vector<EntropyRegion> findLowEntropyGaps(const std::vector<double>& win,
                                              size_t window, size_t step, double threshold, size_t minSpan);

// Sınıflama bantları (Spinel + entropy-map birleşimi)
const char* entropyClass(double e);   // entropy-map scan.py:162-175: "sparse" <1.0, "text/structured" <4.0, "code/structured" <6.5, "mixed" <7.2, "packed_or_encrypted" >=7.2

} // namespace thanos
