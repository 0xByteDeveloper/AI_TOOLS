// ============================================================================
// up_gm_sweep.cpp — GOD MOD faz-2: 70.864-repo satır taramasından üretilen
// sweep tablolarını binary üzerinde uygular.
//   kSweepHex  : frekans-doğrulanmış yeni hex imzalar (fork-ayrımı filtreli)
//   kSweepVer  : packer "isim sürüm" string merdivenleri (ASCII + UTF-16LE)
// Tablolar up_gm_sweep.inc içinde — generate_sweep.py üretir.
// ============================================================================
#include "common.hpp"
#include "up_gm_formats.hpp"
#include "up_gm_sweep.inc"
#include <cstring>
#include <cstdio>
#include <string>
#include <vector>

namespace thanos { namespace up { namespace gmd {

static bool hex2bytes(const char* hx, Bytes& out) {
    out.clear();
    size_t L = strlen(hx);
    if (L % 2) return false;
    out.reserve(L / 2);
    for (size_t i = 0; i + 1 < L; i += 2) {
        int hi = hx[i], lo = hx[i + 1];
        auto cv = [](int c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        };
        int h = cv(hi), l = cv(lo);
        if (h < 0 || l < 0) return false;
        out.push_back(uint8_t((h << 4) | l));
    }
    return !out.empty();
}

static const uint8_t* memfind(const uint8_t* hay, size_t n,
                              const uint8_t* needle, size_t m) {
    if (m == 0 || n < m) return nullptr;
    return (const uint8_t*)memmem(hay, n, needle, m);
}

std::vector<SssMatch> sweepDetect(const BinaryInfo& bin) {
    std::vector<SssMatch> out;
    const Bytes& data = bin.data;
    if (data.empty()) return out;
    auto add = [&](const char* cat, const char* name, const char* ver,
                   int conf, const std::string& ev, const char* src, uint64_t off) {
        SssMatch m;
        m.category = cat; m.name = name; m.version = ver ? ver : "";
        m.confidence = conf; m.evidence = ev; m.source = src; m.offset = off;
        out.push_back(std::move(m));
    };
    // ---- hex imza sweep'i ----
    Bytes pat;
    for (size_t i = 0; i < kSweepHexCount; ++i) {
        const SweepHex& s = kSweepHex[i];
        if (!hex2bytes(s.hex, pat) || pat.size() < 6) continue;
        const uint8_t* p = memfind(data.data(), data.size(), pat.data(), pat.size());
        if (p) {
            char ev[96];
            std::snprintf(ev, sizeof(ev), "sweep-hex %s (%s)", s.hex, s.family);
            add("PACKER", s.family, "", s.conf, ev, "gm-sweep-70k",
                uint64_t(p - data.data()));
        }
    }
    // ---- DIE/PEiD imza-DB sweep'i (special_scan çıktısı) ----
    for (size_t i = 0; i < kSweepDieCount; ++i) {
        const SweepDie& s = kSweepDie[i];
        if (!hex2bytes(s.hex, pat) || pat.size() < 8) continue;
        // dev binary'lerde yalnız uzun (ayrımsayı yüksek) imzalar
        if (data.size() > 16u * 1024 * 1024 && pat.size() < 12) continue;
        const uint8_t* p = memfind(data.data(), data.size(), pat.data(), pat.size());
        if (p) {
            char ev[128];
            std::snprintf(ev, sizeof(ev), "die-db imza %s", s.sig);
            add("PACKER", s.family, s.ver, 82, ev, "gm-sweep-diedb",
                uint64_t(p - data.data()));
        }
    }
    // ---- PackGenome K-of-N (CCS'23) — aile başına N imzadan K eşleşme ----
    if (kSweepPGCount) {
        const size_t scanEnd = (bin.overlay.present && bin.overlay.offset < data.size())
                                   ? bin.overlay.offset : data.size();
        const char* curFam = nullptr;
        size_t famStart = 0;
        auto flushPG = [&](size_t endIdx) {
            if (!curFam || endIdx <= famStart) return;
            size_t hits = 0;
            for (size_t k = famStart; k < endIdx; ++k) {
                if (!hex2bytes(kSweepPG[k].hex, pat) || pat.size() < 8) continue;
                if (memfind(data.data(), scanEnd, pat.data(), pat.size())) ++hits;
            }
            const size_t N = endIdx - famStart;
            const size_t need = (N > 10) ? (N * 7) / 10 : N;
            if (hits >= need && hits >= 1) {
                char ev[96];
                std::snprintf(ev, sizeof(ev), "K-of-N: %zu/%zu unpacking-stub imzasi",
                              hits, N);
                add("PACKER", curFam, kSweepPG[famStart].ver,
                    78 + int(std::min<size_t>(15, hits * 2)), ev,
                    "PackGenome-CCS23", 0);
            }
        };
        for (size_t i = 0; i <= kSweepPGCount; ++i) {
            const char* fam = (i < kSweepPGCount) ? kSweepPG[i].family : nullptr;
            if (fam && curFam && std::strcmp(fam, curFam) == 0) continue;
            flushPG(i);
            curFam = fam;
            famStart = i;
        }
    }
    // ---- sürüm string merdiveni (case-insensitive ASCII + UTF-16LE) ----
    if (kSweepVerCount) {
        // binary'nin küçük-harf kopyası (yalnız sürüm araması için)
        Bytes lowdata(data.size());
        for (size_t i = 0; i < data.size(); ++i)
            lowdata[i] = (data[i] >= 'A' && data[i] <= 'Z') ? uint8_t(data[i] + 32) : data[i];
        for (size_t i = 0; i < kSweepVerCount; ++i) {
            const SweepVer& s = kSweepVer[i];
            std::string v1 = std::string(s.packer) + " " + s.ver;
            std::string v2 = std::string(s.packer) + s.ver;
            for (auto& c : v1) c = (c >= 'A' && c <= 'Z') ? char(c + 32) : c;
            for (auto& c : v2) c = (c >= 'A' && c <= 'Z') ? char(c + 32) : c;
            const uint8_t* p = nullptr;
            const std::string* hitv = nullptr;
            for (int vi = 0; vi < 2 && !p; ++vi) {
                const std::string& v = (vi == 0 ? v1 : v2);
                if (v.empty()) continue;
                p = memfind(lowdata.data(), lowdata.size(),
                            (const uint8_t*)v.data(), v.size());
                if (p) hitv = &v;
            }
            if (!p) {
                // UTF-16LE (küçük harf)
                for (int vi = 0; vi < 2 && !p; ++vi) {
                    const std::string& v = (vi == 0 ? v1 : v2);
                    if (v.empty()) continue;
                    Bytes u16;
                    u16.reserve(v.size() * 2);
                    for (char c : v) { u16.push_back(uint8_t(c)); u16.push_back(0); }
                    p = memfind(lowdata.data(), lowdata.size(), u16.data(), u16.size());
                    if (p) hitv = &v;
                }
            }
            if (p) {
                char ev[128];
                std::snprintf(ev, sizeof(ev), "version-string \"%s\"", hitv->c_str());
                add("PACKER", s.packer, s.ver, 80, ev, "gm-sweep-70k",
                    uint64_t(p - lowdata.data()));
            }
        }
    }
    return out;
}

}}} // namespace thanos::up::gmd
