// ============================================================================
// PackerFinderGOD — core/util.hpp
// Ortak yardımcılar: dosya okuma, entropi, hizalı arama, dizgi listesi.
// ============================================================================
#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>
#include "../core/byteview.hpp"

namespace pfg {

inline bool readFile(const std::string& path, std::vector<uint8_t>& out, std::string& err) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) { err = "dosya acilamadi"; return false; }
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); err = "seek hatasi"; return false; }
    long n = ftell(f);
    if (n < 0) { fclose(f); err = "boyut hatasi"; return false; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); err = "seek hatasi"; return false; }
    out.resize((size_t)n);
    size_t rd = n ? fread(out.data(), 1, (size_t)n, f) : 0;
    fclose(f);
    if (rd != (size_t)n) { err = "okuma hatasi (eksik bayt)"; return false; }
    return true;
}

inline std::string toLower(std::string s) {
    for (auto& c : s) if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
    return s;
}

// Shannon entropisi (bit/bayt). n==0 → 0.
// 2 MB üstü girdilerde 8 baytta bir örnekleme yapılır (hız; hassasiyet yeterli).
inline double shannon(const uint8_t* p, size_t n) {
    if (!n) return 0.0;
    unsigned cnt[256] = {0};
    const size_t step = (n > (2u << 20)) ? 8 : 1;
    size_t total = 0;
    for (size_t i = 0; i < n; i += step) { cnt[p[i]]++; total++; }
    double H = 0.0;
    for (unsigned i = 0; i < 256; i++) {
        if (!cnt[i]) continue;
        double pr = (double)cnt[i] / (double)total;
        H -= pr * std::log2(pr);
    }
    return H;
}

inline double shannon(const std::vector<uint8_t>& v) { return shannon(v.data(), v.size()); }

// BINTROPY (IEEE 4140989 paketleme kutusu eşikleri) — 256 bayt blok bazlı:
// yarı-sıfır bloklar (≥128 NUL) istatistik dışı. Eşikler: ort >= 6.677,
// en-yüksek >= 7.199 (bintropy THRESHOLD'leri).
inline double bintropyBlockAvg(const uint8_t* p, size_t n, double* highestOut = nullptr) {
    if (highestOut) *highestOut = 0.0;
    if (n < 256) return 0.0;
    double sum = 0; size_t cnt = 0; double hi = 0;
    for (size_t off = 0; off + 256 <= n; off += 256) {
        unsigned zeros = 0;
        for (size_t i = 0; i < 256; i++) if (p[off + i] == 0) zeros++;
        if (zeros >= 128) continue;             // yarı-sıfır blok atla
        double H = shannon(p + off, 256);
        sum += H; cnt++;
        if (H > hi) hi = H;
    }
    if (highestOut) *highestOut = hi;
    return cnt ? sum / (double)cnt : 0.0;
}

// Bayt dizgisi arama — [bas, son) bölgesinde ilk eşleşme. Bulunamazsa (size_t)-1.
inline size_t findBytes(const uint8_t* d, size_t n, size_t bas, size_t son,
                        const void* needle, size_t nl) {
    if (!nl || son > n || bas >= son || son - bas < nl) return (size_t)-1;
    if (son > n) son = n;
    const uint8_t* nd = (const uint8_t*)needle;
    for (size_t i = bas; i + nl <= son; i++)
        if (d[i] == nd[0] && memcmp(d + i, nd, nl) == 0) return i;
    return (size_t)-1;
}
inline bool bytesIn(const uint8_t* d, size_t n, const char* s) {
    return findBytes(d, n, 0, n, s, strlen(s)) != (size_t)-1;
}

// ASCII dizgi listesi (en az minLen, kaçırmak için cap ile sınırlı)
inline void extractStrings(const uint8_t* d, size_t n, size_t minLen,
                           std::vector<std::pair<size_t, std::string>>& out, size_t cap = 8192) {
    std::string cur;
    size_t curStart = 0;
    for (size_t i = 0; i < n && out.size() < cap; i++) {
        uint8_t c = d[i];
        if (c >= 0x20 && c < 0x7F) {
            if (cur.empty()) curStart = i;
            cur.push_back((char)c);
        } else {
            if (cur.size() >= minLen) out.push_back({curStart, cur});
            cur.clear();
        }
    }
    if (cur.size() >= minLen && out.size() < cap) out.push_back({curStart, cur});
}

inline std::string fmtKb(uint64_t n) {
    char b[48];
    if (n >= (1ull << 20)) snprintf(b, sizeof b, "%.2f MB", (double)n / (1ull << 20));
    else if (n >= 1024)     snprintf(b, sizeof b, "%.1f KB", (double)n / 1024.0);
    else                    snprintf(b, sizeof b, "%llu B", (unsigned long long)n);
    return b;
}

} // namespace pfg
