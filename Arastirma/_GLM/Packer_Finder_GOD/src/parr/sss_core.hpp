// ============================================================================
// PackerFinderGOD v1.1.0 — parr/sss_core.hpp  [PARITY RESTORATION — motor 5/6 çekirdek]
// DEV_PLUS sss_engine.cpp ortak çekirdeği: SINIR pencere yönetimi (ScanCtx),
// desen bulucular, Adder kanıt sözleşmesi ve GÖSTERGE TABLOLARI.
// Kaynaklar: 62 klonlanmış deponun satır-satır madenciliği
// (de4dot/ConfuserEx/NoVmp/upx/SecuROM/SafeDisc/innoextract/pycdc/Hermes...).
// ============================================================================
#pragma once
#include "common.hpp"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <algorithm>

namespace parr {
namespace sss {

static inline uint16_t rd16(const uint8_t* p) { uint16_t v; memcpy(&v, p, 2); return v; }
static inline uint32_t rd32(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }
static inline uint64_t rd64(const uint8_t* p) { uint64_t v; memcpy(&v, p, 8); return v; }
static inline uint32_t be32(const uint8_t* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}

// "41 64 64 44 ?? 2E" biçimli onaltılı desen (?? joker) — off konumunda eşleşir mi
static bool matchPat(const uint8_t* d, size_t n, size_t off, const char* hex) {
    size_t pos = off;
    const char* s = hex;
    while (*s) {
        while (*s == ' ') ++s;
        if (!*s) break;
        if (s[0] == '?' && s[1] == '?') { ++pos; s += 2; }
        else {
            if (pos >= n) return false;
            unsigned hv;
            if (sscanf(s, "%2x", &hv) != 1) return false;
            if (d[pos] != (uint8_t)hv) return false;
            ++pos; s += 2;
        }
        if (pos > n) return false;
    }
    return true;
}

// Desen uzunluğu (bayt)
static size_t patLen(const char* hex) {
    size_t n = 0; const char* s = hex;
    while (*s) {
        while (*s == ' ') ++s;
        if (!*s) break;
        ++n; s += (s[0] == '?' && s[1] == '?') ? 2 : 2;
    }
    return n;
}

// İlk eşleşme (limit: taranacak maksimum bayt; 0 = tümü)
static int64_t findPat(const uint8_t* d, size_t n, const char* hex, size_t limit = 0) {
    size_t L = patLen(hex);
    if (!L || L > n) return -1;
    size_t lim = limit && limit < n ? limit : n;
    for (size_t i = 0; i + L <= lim; ++i)
        if (matchPat(d, n, i, hex)) return (int64_t)i;
    return -1;
}

static int64_t findAscii(const uint8_t* d, size_t n, const char* needle, size_t limit = 0) {
    size_t L = strlen(needle);
    if (!L || L > n) return -1;
    size_t lim = limit && limit < n ? limit : n;
    for (size_t i = 0; i + L <= lim; ++i)
        if (memcmp(d + i, needle, L) == 0) return (int64_t)i;
    return -1;
}

// UTF-16LE dize araması (kaynak: myAut2Exe modCamoGet / evbunpack UTF-16 taramaları)
static int64_t findUtf16(const uint8_t* d, size_t n, const char* needle, size_t limit = 0) {
    size_t L = strlen(needle);
    if (!L || L * 2 > n) return -1;
    size_t lim = limit && limit < n ? limit : n;
    for (size_t i = 0; i + L * 2 <= lim; ++i) {
        bool ok = true;
        for (size_t k = 0; k < L; ++k)
            if (d[i + 2 * k] != (uint8_t)needle[k] || d[i + 2 * k + 1] != 0) { ok = false; break; }
        if (ok) return (int64_t)i;
    }
    return -1;
}

// UTF-16LE dize araması — büyük/küçük harf duyarsız
[[maybe_unused]] static int64_t findUtf16Ci(const uint8_t* d, size_t n, const char* needle, size_t limit = 0) {
    auto lo = [](char c) { return (c >= 'A' && c <= 'Z') ? char(c + 32) : c; };
    size_t L = strlen(needle);
    if (!L || L * 2 > n) return -1;
    size_t lim = limit && limit < n ? limit : n;
    for (size_t i = 0; i + L * 2 <= lim; ++i) {
        bool ok = true;
        for (size_t k = 0; k < L; ++k)
            if (lo((char)d[i + 2 * k]) != lo(needle[k]) || d[i + 2 * k + 1] != 0) { ok = false; break; }
        if (ok) return (int64_t)i;
    }
    return -1;
}

// ---------------------------------------------------------------------------
// Tarama penceresi yönetimi — büyük dosyalar için baş+kuyruk+PE-bölümleri
// (Kaynak: PyPackerDetect/entropy-map tarama bütçesi yaklaşımı)
// ---------------------------------------------------------------------------
struct ScanCtx {
    const uint8_t* d = nullptr;
    size_t n = 0;
    bool full = true;              // tüm dosya taranabilir
    std::vector<std::pair<size_t, size_t>> windows;  // [başlangıç, uzunluk)

    void init(const uint8_t* data, size_t size, const BinaryInfo* bin) {
        d = data; n = size;
        if (size <= 32 * 1024 * 1024) { windows.push_back({0, size}); return; }
        full = false;
        windows.push_back({0, 8 * 1024 * 1024});
        if (size > 8 * 1024 * 1024) windows.push_back({size - 8 * 1024 * 1024, 8 * 1024 * 1024});
        if (bin) {
            for (const auto& s : bin->sections) {
                if (s.rawoff < size && s.rawsize) {
                    size_t off = (size_t)s.rawoff, len = (size_t)std::min<uint64_t>(s.rawsize, size - s.rawoff);
                    if (len > 4 * 1024 * 1024) len = 4 * 1024 * 1024;   // bölüm başına 4MB bütçe
                    if (len) windows.push_back({off, len});
                }
            }
        }
    }
    // Pencere sınırlı arama: herhangi bir pencerede bulunca döner
    int64_t findAscii(const uint8_t* dd, size_t nn, const char* needle) const {
        if (full) return sss::findAscii(dd, nn, needle);
        for (auto& w : windows) {
            int64_t r = sss::findAscii(dd + w.first, w.second, needle);
            if (r >= 0) return r + (int64_t)w.first;
        }
        return -1;
    }
};

// ---- kanıt ekleme sözleşmesi -----------------------------------------------
struct Adder {
    std::vector<SssMatch>* out;
    void operator()(const std::string& cat, const std::string& name, const std::string& ver, int conf,
                    const std::string& ev, const std::string& src, uint64_t off = 0) {
        SssMatch m;
        m.category = cat; m.name = name; m.version = ver; m.confidence = conf;
        m.evidence = ev; m.source = src; m.offset = off;
        out->push_back(std::move(m));
    }
};

// ---- puanlama (DEV_PLUS SssEngine::run taşıması) ---------------------------
inline void score(SssResult& res, std::vector<SssMatch>& all,
                  std::vector<std::string>& layers) {
    auto isPackerCat = [](const std::string& c) {
        return c == "VMP" || c == "THM" || c == "ENG" || c == "CFX" || c == "EAZ" ||
               c == "NTR" || c == "SMA" || c == "D4" || c == "UPX" || c == "KPE" ||
               c == "EMU" || c == "PYC" || c == "ASR" || c == "JS" || c == "A3X" || c == "DEV";
    };
    int best = 0; std::string primary;
    std::vector<std::string> cats;
    for (const auto& m : all) {
        if (m.confidence > best) { best = m.confidence; primary = m.name; }
        bool seen = false;
        for (auto& c : cats) if (c == m.category) { seen = true; break; }
        if (!seen) cats.push_back(m.category);
    }
    int packerBest = 0;
    size_t packerHits = 0;
    for (const auto& m : all) {
        if (!isPackerCat(m.category)) continue;
        if (m.confidence > packerBest) packerBest = m.confidence;
        if (m.confidence >= 70) ++packerHits;
    }
    res.packedScore = packerBest;
    if (packerHits >= 2 && res.packedScore < 98) res.packedScore = std::min(100, res.packedScore + 4);
    if (packerHits >= 4 && res.packedScore < 100) res.packedScore = std::min(100, res.packedScore + 3);
    res.matches = std::move(all);
    res.primary = primary;
    res.categories = cats.size();
    for (const auto& m : res.matches) {
        if (isPackerCat(m.category) && m.confidence >= 85) {
            layers.push_back(m.name);
            break;
        }
    }
    std::string chain;
    for (size_t i = 0; i < layers.size(); ++i) chain += (i ? " > " : "") + layers[i];
    res.chain = chain;
}

} // namespace sss
} // namespace parr
