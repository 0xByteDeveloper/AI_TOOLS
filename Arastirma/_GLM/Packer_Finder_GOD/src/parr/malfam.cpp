// ============================================================================
// PackerFinderGOD v1.1.0 — parr/malfam.cpp  [PARITY RESTORATION — motor 3/13]
// Kötücül aile göstergeleri: DIE yara_rules/malware_analisys.yar (536 kural)
// hasadından üretilmiş 514 aile × 2803 dizgi tablosu.
// Eşik: aile başına >=3 dizgi eşleşmesi (güvenli alt küme).
// ============================================================================
#include "engines.hpp"
#include "tables/malware_families.inc"
#include <cstring>

namespace parr {


static int64_t findBytesIn(const uint8_t* d, size_t n, const void* pat, size_t plen) {
    if (plen == 0 || n < plen) return -1;
    const uint8_t* p = (const uint8_t*)pat;
    for (size_t i = 0; i + plen <= n; ++i)
        if (d[i] == p[0] && memcmp(d + i, p, plen) == 0) return (int64_t)i;
    return -1;
}

size_t malfamFamilyCount() { return (size_t)malwarefam::kFamilyCount; }

size_t malfamStringCount() {
    size_t total = 0;
    for (int i = 0; i < malwarefam::kFamilyCount; ++i)
        total += (size_t)malwarefam::kFamilies[i].nstr;
    return total;
}

int malfamTableBadCount() {
    // kriterler MOTORUN gerçek davranışıyla hizalı: ad dolu; 1..6 dizgi;
    // taranabilir (uzunluk 6..96) EN AZ BIR dizgi mevcut. (Tabloda bilinçli
    // olarak >96 dizgiler de vardır — motor bunları atlar; "kötü" sayılmaz.)
    int bad = 0;
    for (int i = 0; i < malwarefam::kFamilyCount; ++i) {
        const auto& fam = malwarefam::kFamilies[i];
        if (!fam.name || !fam.name[0]) { ++bad; continue; }
        if (fam.nstr < 1 || fam.nstr > 6) { ++bad; continue; }
        bool scannable = false;
        for (int k = 0; k < fam.nstr; ++k) {
            size_t L = strlen(fam.strs[k].s);
            if (L >= 6 && L <= 96) { scannable = true; break; }
        }
        if (!scannable) ++bad;
    }
    return bad;
}

std::vector<MalFamHit> malfamScan(const uint8_t* d, size_t n, int threshold, size_t maxFamilies) {
    std::vector<MalFamHit> out;
    if (n <= 64 || n > 512 * 1024 * 1024) return out;
    for (int i = 0; i < malwarefam::kFamilyCount && out.size() < maxFamilies; ++i) {
        const auto& fam = malwarefam::kFamilies[i];
        int hits = 0;
        for (int k = 0; k < fam.nstr; ++k) {
            const char* s = fam.strs[k].s;
            size_t sl = strlen(s);
            if (sl < 6 || sl > 96) continue;
            if (findBytesIn(d, n, s, sl) >= 0) ++hits;
            if (hits >= threshold) break;
        }
        if (hits >= threshold)
            out.push_back({fam.name, hits});
    }
    return out;
}

} // namespace parr
