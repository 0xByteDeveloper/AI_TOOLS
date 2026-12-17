#include "entropy.hpp"
#include <cmath>
#include <cstdio>

namespace thanos {

EntropyStats entropyStats(const uint8_t* d, size_t n) {
    EntropyStats s;
    if (!n) return s;
    uint64_t hist[256] = {0};
    uint64_t sum = 0;
    for (size_t i = 0; i < n; ++i) { hist[d[i]]++; sum += d[i]; }
    double H = 0.0;
    for (int i = 0; i < 256; ++i) {
        if (!hist[i]) continue;
        double p = double(hist[i]) / double(n);
        H -= p * std::log2(p);
    }
    s.entropy = H;
    s.meanByte = double(sum) / double(n);
    // chi-square: E=uniform=n/256 (entropy-map scan.py yaklaşımı)
    double e = double(n) / 256.0, chi = 0.0;
    for (int i = 0; i < 256; ++i) {
        double diff = double(hist[i]) - e;
        chi += diff * diff / e;
    }
    s.chiSquare = chi;
    uint64_t pr = 0, zr = 0;
    for (size_t i = 0; i < n; ++i) {
        uint8_t c = d[i];
        if ((c >= 0x20 && c < 0x7F) || c == '\t' || c == '\n' || c == '\r') pr++;
        if (c == 0) zr++;
    }
    s.printable = double(pr) / double(n);
    s.zeroRatio = double(zr) / double(n);
    return s;
}

std::vector<double> slidingWindowEntropy(const uint8_t* d, size_t n, size_t window, size_t step) {
    std::vector<double> out;
    if (!n || !step || window == 0 || window > n) return out;
    size_t count = (n - window) / step + 1;                 // Spinel count() kapalı formu
    out.reserve(count);
    uint64_t hist[256] = {0};
    size_t off = 0;
    bool loaded = false;
    for (size_t w = 0; w < count; ++w) {
        if (!loaded || step > window) {
            // AVENGERS düzeltmesi (Spinel entropy.zig:141-151 — reload yolu):
            // step > window iken artımlı güncelleme iki pencerenin de dışındaki
            // baytları okurdu → taze yükleme yap (delta < w değilse reload)
            memset(hist, 0, sizeof(hist));
            for (size_t i = 0; i < window; ++i) hist[d[off + i]]++;
            loaded = true;
        } else {
            // artımlı: ayrılanları düş, girenleri ekle (Spinel WindowIterator.next)
            size_t prev = off - step;
            for (size_t i = 0; i < step; ++i) { hist[d[prev + i]]--; hist[d[off - step + window + i]]++; }
        }
        double H = 0.0;
        for (int i = 0; i < 256; ++i) {
            if (!hist[i]) continue;
            double p = double(hist[i]) / double(window);
            H -= p * std::log2(p);
        }
        out.push_back(H);
        off += step;
    }
    return out;
}

std::vector<EntropyRegion> findHighEntropyRegions(const std::vector<double>& win,
                                                  size_t window, size_t step, double threshold) {
    std::vector<EntropyRegion> regs;
    bool in = false;
    double sum = 0.0; size_t cnt = 0, startIdx = 0; double peak = 0.0;
    size_t curEnd = 0;                                  // v2: her pencereyle güncellenen gerçek son
    for (size_t i = 0; i < win.size(); ++i) {
        size_t start = i * step;
        bool hot = win[i] >= threshold;
        if (hot && !in) {
            in = true; sum = win[i]; cnt = 1; startIdx = i; peak = win[i];
            curEnd = start + window;
        } else if (hot) {
            // AVENGERS (Spinel entropy.zig:232): yalnız DEĞME/çakışma durumunda
            // birleştir — boşluklu ardışık pencereler ayrı bölgelerdir
            if (start > curEnd) {
                regs.push_back({ startIdx * step, curEnd, sum / double(cnt), peak });
                in = true; sum = win[i]; cnt = 1; startIdx = i; peak = win[i];
                curEnd = start + window;
            } else {
                sum += win[i]; cnt++; if (win[i] > peak) peak = win[i];
                curEnd = start + window;                    // Spinel cur_end güncellemesi
            }
        } else if (in) {
            regs.push_back({ startIdx * step, curEnd, sum / double(cnt), peak });
            in = false;
        }
    }
    if (in) regs.push_back({ startIdx * step, curEnd, sum / double(cnt), peak });
    return regs;
}

std::vector<EntropyRegion> findLowEntropyGaps(const std::vector<double>& win,
                                              size_t window, size_t step, double threshold, size_t minSpan) {
    std::vector<EntropyRegion> regs;
    bool in = false;
    double sum = 0.0; size_t cnt = 0, startIdx = 0; double peak = 0.0;
    size_t curEnd = 0;
    auto flush = [&]() {
        if (cnt >= minSpan)
            regs.push_back({ startIdx * step, curEnd, sum / double(cnt), peak });
    };
    for (size_t i = 0; i < win.size(); ++i) {
        size_t start = i * step;
        bool cold = win[i] <= threshold;
        if (cold && !in) {
            in = true; sum = win[i]; cnt = 1; startIdx = i; peak = win[i];
            curEnd = start + window;
        } else if (cold) {
            sum += win[i]; cnt++; if (win[i] > peak) peak = win[i];
            curEnd = start + window;
        } else if (in) {
            flush(); in = false;
        }
    }
    if (in) flush();
    return regs;
}

const char* entropyClass(double e) {
    // AVENGERS (entropy-map scan.py:162-175): 6.5 bandı + "mixed" sınıfı
    if (e < 1.0) return "sparse";
    if (e < 4.0) return "text/structured";
    if (e < 6.5) return "code/structured";
    if (e < 7.2) return "mixed";
    return "packed_or_encrypted";
}

} // namespace thanos
