// ============================================================================
// PackerFinderGOD v1.1.0 — parr/dosx.cpp  [PARITY RESTORATION — motor 4/13]
// DEV_PLUS hardcore.cpp bölüm 2 portu: DosX derin sezgisel motoru
// (DIE db/PE/__GenericHeuristicAnalysis_By_DosX.7.sg, GPL-2.0 kaynaklı
// otomatik üretilmiş tablolarla). Bölüm sözlüğü (284 giriş), SFX,
// gömülü/şifreli PE (KPA kriptoanalizi), DRM (Denuvo/SteamStub),
// UPX-yaşı yapı, EP desenleri, overlay adli kuralları.
// Port notu: forensics/auth/floss çağrıları artık BAĞIMSIZ motorlardır
// (parr/forensics.cpp, parr/auth.cpp, parr/floss.cpp) — bu motor saf DosX'tir.
// ============================================================================
#include "engines.hpp"
#include "tables/dosx_tables.inc"
#include "regexlite.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <functional>

namespace parr {


// ============================================================================
// DosX calculateEntropyBounds (14982-15046) — Shannon içbükeyliğiyle kesin sınırlar
// ============================================================================
static void entropyBounds(double knownH, size_t knownSz, size_t totalSz,
                          double* lo, double* hi) {
    if (!(knownH >= 0 && knownH <= 8) || knownSz == 0 || totalSz == 0 || knownSz > totalSz) {
        *lo = 0; *hi = 8; return;
    }
    double w = (double)knownSz / (double)totalSz;
    if (w == 1.0) { *lo = *hi = knownH; return; }
    double uw = 1.0 - w;
    double mixH = -(w * std::log(w) + uw * std::log(uw)) / std::log(2.0);
    *lo = w * knownH;
    *hi = std::min(8.0, mixH + w * knownH + uw * 8.0);
}

double structuredDataEntropy(const uint8_t* d, size_t off, size_t size, size_t fileSize,
                             double* measuredSizeOut) {
    if (measuredSizeOut) *measuredSizeOut = (double)size;
    if (off >= fileSize || size == 0 || off + size > fileSize) return 0;
    auto ent = [&](size_t o, size_t n) {
        uint32_t hist[256] = {0};
        for (size_t i = 0; i < n; ++i) hist[d[o + i]]++;
        double H = 0;
        for (int i = 0; i < 256; ++i)
            if (hist[i]) { double p = (double)hist[i] / n; H -= p * std::log2(p); }
        return H;
    };
    if (size >= 0x400000) {                       // ≥4MiB: DosX örnekleme
        double preview = ent(off, 0x10000);
        size_t measured = preview <= 1.8 ? size / 4 : preview >= 7.9 ? size * 15 / 16 : 0;
        if (measured > 0) {
            double mH = ent(off, measured);
            double lo, hi;
            entropyBounds(mH, measured, size, &lo, &hi);
            if (lo > 7.4 || hi <= 7.0) {          // bant dışı → erken kesin karar
                if (measuredSizeOut) *measuredSizeOut = (double)measured;
                return lo > 7.4 ? lo : hi;
            }
        }
    }
    return ent(off, size);                        // tam tarama (bant içi veya küçük)
}

// ============================================================================
// DosX verifyEncryptedPeSignature (15652) + anahtar-ofset tabloları (15634)
// ============================================================================
static const int encPeKey0[]  = {0,40,40,42,40,40,42,42,40,45,40,44,48,52,42,45,48,51,54,57,40};
static const int encPeKey1[]  = {0,40,41,40,41,41,43,43,41,46,41,45,49,40,43,46,49,52,55,58,41};
static const int encPeLfa0[]  = {0,40,40,42,40,40,42,46,44,42,40,49,48,47,46,45,44,43,42,41,40};
static const int encPeLfa1[]  = {0,40,41,40,41,41,43,40,45,43,41,50,49,48,47,46,45,44,43,42,41};
static const int encPeLfa2[]  = {0,40,40,41,42,42,44,41,46,44,42,40,50,49,48,47,46,45,44,43,42};

static bool verifyEncryptedPeSignature(const uint8_t* buf, size_t bufLen, size_t mzOff,
                                       uint64_t maxLfa, int keyLen, int mode) {
    // DosX 15652 — KPA (known-plaintext) doğrulaması:
    // DOS başlığının 40..40+keyLen alanı düz metinde SIFIRDIR → şifreli bayt = anahtar.
    if (mzOff + 0x40 >= bufLen || mzOff + 40 + keyLen >= bufLen) return false;
    auto decAt = [&](size_t p) -> int {   // p: MZ'ye göreli konum; düz baytı döndürür
        uint8_t c = buf[mzOff + p];
        uint8_t k = buf[mzOff + 40 + ((p - 40 + (size_t)keyLen * 8) % (size_t)keyLen)];
        if (mode == 0) return c ^ k;
        if (mode == 1) return (int)((c - k) & 0xFF);
        return (int)((k - c) & 0xFF);
    };
    auto zdec = [&](size_t cipherAt, size_t keySrcAt) -> int {
        uint8_t c = buf[mzOff + cipherAt], z = buf[mzOff + keySrcAt];
        if (mode == 0) return c ^ z;
        if (mode == 1) return (c - z) & 0xFF;
        return (z - c) & 0xFF;
    };
    int lfa2 = zdec(0x3E, encPeLfa2[keyLen]);
    if (((uint32_t)lfa2 << 16) >= maxLfa) return false;
    int lfa1 = zdec(0x3D, encPeLfa1[keyLen]);
    int lfa0 = zdec(0x3C, encPeLfa0[keyLen]);
    uint32_t lfanew = (uint32_t)(lfa0 | (lfa1 << 8) | (lfa2 << 16));
    if (lfanew <= 0x40 || lfanew >= maxLfa) return false;

    size_t peOff = mzOff + lfanew;
    if (peOff + 0x19 >= bufLen) return false;
    if (decAt(lfanew + 0) != 0x50) return false; // 'P'
    if (decAt(lfanew + 1) != 0x45) return false; // 'E'
    if (decAt(lfanew + 2) != 0x00) return false; // \0
    if (decAt(lfanew + 3) != 0x00) return false; // \0
    int m1 = decAt(lfanew + 0x18), m2 = decAt(lfanew + 0x19);
    int magic = m1 | (m2 << 8);
    if (magic != 0x010B && magic != 0x020B) return false;
    int s1 = decAt(lfanew + 0x06), s2 = decAt(lfanew + 0x07);
    int nsec = s1 | (s2 << 8);
    if (nsec == 0 || nsec > 48) return false;
    int c1 = decAt(lfanew + 0x16), c2 = decAt(lfanew + 0x17);
    return (c1 | (c2 << 8)) & 0x0002;            // EXECUTABLE_IMAGE
}

// DosX scanBufferForEncryptedPe (15761) — JS fallback gövdesinin birebir çevirisi
std::string scanForEncryptedPe(const uint8_t* d, size_t n, size_t* hitOffset) {
    if (n < 0x100) return "";
    size_t maxSearch = n - 0x100;
    for (size_t off = 0; off < maxSearch; ++off) {
        uint8_t c3 = d[off + 3], cLfaMsb = d[off + 0x3F];
        uint32_t cand = 0;
        auto tryKey = [&](int klen, size_t z3, size_t zL) {
            if (c3 == d[off + z3] && cLfaMsb == d[off + zL]) cand |= (1u << klen);
        };
        tryKey(1, 40, 40);
        if (c3 == d[off + 41]) { if (cLfaMsb == d[off + 41]) cand |= 1u << 2;
                                  if (cLfaMsb == d[off + 44]) cand |= 1u << 19; }
        if (c3 == d[off + 42]) { if (cLfaMsb == d[off + 42]) cand |= 1u << 3;
                                  if (cLfaMsb == d[off + 50]) cand |= 1u << 13; }
        if (c3 == d[off + 43]) { if (cLfaMsb == d[off + 43]) cand |= (1u<<3)|(1u<<4)|(1u<<9)|(1u<<19);
                                  if (cLfaMsb == d[off + 47]) cand |= 1u << 8; }
        if (c3 == d[off + 45]) { if (cLfaMsb == d[off + 45]) cand |= 1u << 6;
                                  if (cLfaMsb == d[off + 42]) cand |= 1u << 7;
                                  if (cLfaMsb == d[off + 49]) cand |= 1u << 14; }
        if (c3 == d[off + 47] && cLfaMsb == d[off + 41]) cand |= 1u << 11;
        if (c3 == d[off + 48]) { if (cLfaMsb == d[off + 45]) cand |= 1u << 9;
                                  if (cLfaMsb == d[off + 48]) cand |= 1u << 15; }
        if (c3 == d[off + 51]) { if (cLfaMsb == d[off + 51]) cand |= 1u << 12;
                                  if (cLfaMsb == d[off + 47]) cand |= 1u << 16; }
        if (c3 == d[off + 54] && cLfaMsb == d[off + 46]) cand |= 1u << 17;
        if (c3 == d[off + 57] && cLfaMsb == d[off + 45]) cand |= 1u << 18;
        if (!cand) continue;

        uint8_t cM = d[off], cZ = d[off + 1];
        if (cM == 0x4D && cZ == 0x5A) continue;   // zaten açık MZ
        uint8_t kXorM = cM ^ 0x4D, kXorZ = cZ ^ 0x5A;
        uint8_t kAddM = (uint8_t)(cM - 0x4D), kAddZ = (uint8_t)(cZ - 0x5A);
        uint8_t kRevM = (uint8_t)(cM + 0x4D), kRevZ = (uint8_t)(cZ + 0x5A);
        uint64_t maxLfa = n - off - 0x20;
        for (int klen = 1; klen <= 20; ++klen) {
            if (!(cand & (1u << klen))) continue;
            if (off + (size_t)encPeKey0[klen] >= n || off + (size_t)encPeKey1[klen] >= n) continue;
            uint8_t k0 = d[off + encPeKey0[klen]], k1 = d[off + encPeKey1[klen]];
            if (k0 == kXorM && k1 == kXorZ) {
                if (verifyEncryptedPeSignature(d, n, off, maxLfa, klen, 0)) {
                    if (hitOffset) *hitOffset = off;
                    return "XOR-XNOR";
                }
            }
            if (k0 == kAddM && k1 == kAddZ) {
                if (verifyEncryptedPeSignature(d, n, off, maxLfa, klen, 1)) {
                    if (hitOffset) *hitOffset = off;
                    return "ADD-SUB";
                }
            }
            if (k0 == kRevM && k1 == kRevZ) {
                if (verifyEncryptedPeSignature(d, n, off, maxLfa, klen, 2)) {
                    if (hitOffset) *hitOffset = off;
                    return "SUB-REV";
                }
            }
        }
    }
    return "";
}

// ============================================================================
// DosX findEmbeddedPeInRange (18112) — doğrulanmış gömülü PE araması
// ============================================================================
static bool peCompareAt(const uint8_t* d, size_t n, size_t at, const char* magic, size_t len) {
    return at + len <= n && memcmp(d + at, magic, len) == 0;
}

int64_t findEmbeddedPeInRange(const uint8_t* d, size_t n, uint64_t rangeOff,
                              uint64_t rangeSize, uint64_t searchSize) {
    if (rangeSize < 0x80 || rangeOff >= n) return -1;
    uint64_t rangeEnd = std::min<uint64_t>(rangeOff + rangeSize, n);
    uint64_t searchEnd = std::min<uint64_t>(rangeOff + std::min(rangeSize, searchSize), n);
    uint64_t next = rangeOff;
    for (int cand = 0; cand < 32 && next + 2 <= searchEnd; ++cand) {
        const uint8_t* p = (const uint8_t*)memchr(d + next, 'M', searchEnd - next);
        while (p && (size_t)(p - d) + 1 < searchEnd && p[1] != 'Z')
            p = (const uint8_t*)memchr(p + 1, 'M', searchEnd - (p - d) - 1);
        if (!p || (size_t)(p - d) + 1 >= searchEnd) break;
        uint64_t candOff = (uint64_t)(p - d);
        if (candOff + 0x40 > rangeEnd) break;
        uint32_t lfa; memcpy(&lfa, d + candOff + 0x3C, 4);
        uint64_t ntOff = candOff + lfa;
        if (lfa >= 0x40 && lfa <= 0x4000 && ntOff + 0x18 <= rangeEnd &&
            peCompareAt(d, n, ntOff, "PE\0\0", 4)) {
            uint16_t nsec; memcpy(&nsec, d + ntOff + 6, 2);
            uint16_t optSize; memcpy(&optSize, d + ntOff + 20, 2);
            uint64_t optOff = ntOff + 0x18;
            uint64_t secTableEnd = optOff + optSize + (uint64_t)nsec * 0x28;
            bool layoutOk = nsec > 0 && nsec <= 96 && optSize >= 0x60 && secTableEnd <= rangeEnd;
            uint16_t magic = 0;
            if (layoutOk) memcpy(&magic, d + optOff, 2);
            if (layoutOk && (magic == 0x10B || magic == 0x20B) &&
                optSize >= (magic == 0x20B ? 0x70 : 0x60)) {
                uint32_t sizeOfImage, sizeOfHeaders;
                memcpy(&sizeOfImage, d + optOff + 0x38, 4);
                memcpy(&sizeOfHeaders, d + optOff + 0x3C, 4);
                bool dataPresent = false;
                bool secOk = sizeOfHeaders >= secTableEnd - candOff &&
                             sizeOfHeaders <= rangeEnd - candOff &&
                             sizeOfImage >= sizeOfHeaders;
                for (uint16_t s = 0; s < nsec && secOk; ++s) {
                    uint64_t sh = optOff + optSize + (uint64_t)s * 0x28;
                    uint32_t vsize, vaddr, rsize, roff;
                    memcpy(&vsize, d + sh + 0x08, 4);
                    memcpy(&vaddr, d + sh + 0x0C, 4);
                    memcpy(&rsize, d + sh + 0x10, 4);
                    memcpy(&roff, d + sh + 0x14, 4);
                    secOk = (uint64_t)vaddr + std::max(vsize, rsize) <= sizeOfImage;
                    if (rsize == 0 || !secOk) continue;
                    secOk = roff >= secTableEnd - candOff && candOff + roff + rsize <= rangeEnd;
                    dataPresent = true;
                }
                if (dataPresent && secOk) return (int64_t)candOff;
            }
        }
        next = candOff + 2;
    }
    return -1;
}

// ============================================================================
// PE kaynak adı yürüyüşü — .rsrc dizin ağacından adları toplar
// ============================================================================
std::vector<std::string> peResourceNames(const BinaryInfo& bin, size_t maxCount) {
    std::vector<std::string> out;
    if (!bin.isPE || bin.data.size() < 0x200) return out;
    int rsrc = -1;
    for (size_t i = 0; i < bin.sections.size(); ++i)
        if (toLower(bin.sections[i].name) == ".rsrc") { rsrc = (int)i; break; }
    if (rsrc < 0) return out;
    const SectionInfo& s = bin.sections[rsrc];
    if (s.rawoff >= bin.data.size()) return out;
    uint64_t base = s.rawoff, end = std::min<uint64_t>(s.rawoff + s.rawsize, bin.data.size());
    auto rd16 = [&](uint64_t o) { uint16_t v = 0; if (o + 2 <= end) memcpy(&v, &bin.data[o], 2); return v; };
    auto rd32 = [&](uint64_t o) { uint32_t v = 0; if (o + 4 <= end) memcpy(&v, &bin.data[o], 4); return v; };
    std::function<void(uint64_t, int)> walk = [&](uint64_t dirOff, int depth) {
        if (depth > 4 || out.size() >= maxCount) return;
        if (dirOff + 16 > end) return;
        uint16_t nNamed = rd16(dirOff + 12), nId = rd16(dirOff + 14);
        for (uint16_t e = 0; e < nNamed + nId && out.size() < maxCount; ++e) {
            uint64_t ent = dirOff + 16 + (uint64_t)e * 8;
            if (ent + 8 > end) return;
            uint32_t nameOff = rd32(ent);
            if (nameOff & 0x80000000u) {
                uint64_t no = base + (nameOff & 0x7FFFFFFFu);
                if (no + 2 <= end) {
                    uint16_t len = rd16(no);
                    std::string nm;
                    for (uint16_t k = 0; k < len && no + 4 + (uint64_t)k * 2 + 2 <= end; ++k) {
                        uint16_t w; memcpy(&w, &bin.data[no + 4 + (size_t)k * 2], 2);
                        nm += (w < 128 && w >= 32) ? (char)w : '?';
                    }
                    if (!nm.empty()) out.push_back(nm);
                }
            }
            uint32_t off = rd32(ent + 4);
            if (off & 0x80000000u) walk(base + (off & 0x7FFFFFFFu), depth + 1);
        }
    };
    walk(base, 0);
    return out;
}

// ============================================================================
// [H+] DosXEngine — DIE __GenericHeuristicAnalysis_By_DosX.7.sg portu
// ============================================================================
EngineResult dosxAnalyze(const BinaryInfo& bin) {
    EngineResult r;
    r.stone = 'H';
    r.key = "dosx";
    r.name = "DosX derin sezgisel (DIE .sg motoru)";
    double t0 = nowMs();
    int score = 0;
    auto add = [&](const char* id, const char* title, std::string d, Sev sev, std::string fam = "", const char* src = "") {
        r.findings.push_back({id, title, d, sev, fam, src});
        score += sev == Sev::CRITICAL ? 30 : sev == Sev::HIGH ? 20 : sev == Sev::MEDIUM ? 10 : 4;
    };

    if (bin.isELF && !bin.entryInSectionTable)
        add("H.ELF_NO_SHTAB", "ELF bölüm tablosu yok", "e_shoff/e_shnum sıfır — UPX'li ELF'in klasik görünümü (file: 'no section header')", Sev::HIGH, "UPX", "Malware-Triage-ELF");

    if (bin.isMachO)
        for (const auto& s : bin.sections) {
            if (toLower(s.name) == "__upx")
                add("H.MACHO_UPX_SEC", "Mach-O __upx segmenti", "UPX paketli Mach-O", Sev::HIGH, "UPX", "binscope");
            else if (toLower(s.name) == "__packed")
                add("H.MACHO_PACKED_SEC", "Mach-O __packed segmenti", "paketleyici segmenti", Sev::HIGH, "", "binscope");
        }

    if (bin.isPE) {
        // ---- bölüm adı sözlüğü (DosX 284 giriş + regex) ----
        {
            const dosx::NameSig* exclusion = nullptr;
            const dosx::NameSig* hit = nullptr;
            std::string hitSection;
            for (size_t i = 0; i < dosx::kSectionsN; ++i) {
                const auto& e = dosx::kSections[i];
                bool matched = false;
                for (const auto& s : bin.sections) {
                    if (e.isRe) {
                        RegexLite re;
                        std::string pat = e.pat;
                        bool ic = false;
                        auto close = pat.rfind('/');
                        if (close != std::string::npos && close > 0) {
                            std::string flags = pat.substr(close + 1);
                            ic = flags.find('i') != std::string::npos;
                            pat = pat.substr(1, close - 1);
                        } else pat = pat.substr(1, pat.size() > 1 ? pat.size() - 2 : 0);
                        if (re.compile(pat, ic) && re.match(s.name)) matched = true;
                    } else if (s.name == e.pat) {
                        matched = true;
                    } else {
                        if (toLower(s.name) == toLower(std::string(e.pat ? e.pat : ""))) matched = true;
                    }
                    if (matched) { hitSection = s.name; break; }
                }
                if (matched) {
                    if (e.name == nullptr) { exclusion = &e; break; }   // hariç tutma
                    if (!hit) hit = &e;
                }
            }
            if (!exclusion && hit) {
                std::string ver = hit->ver && hit->ver[0] ? std::string(" v") + hit->ver : "";
                add("H.DOSX_SECTION_DICT", "DosX bölüm adı sözlüğü eşleşmesi",
                    std::string(hit->name) + ver + " — bölüm: " + hitSection, Sev::HIGH, hit->name, "DIE-DosX .sg");
            }
            // sahte bölüm dedektörü (3284)
            for (size_t i = 0; i < dosx::kFakeSectionsN; ++i) {
                const auto& e = dosx::kFakeSections[i];
                for (const auto& s : bin.sections) {
                    bool m = false;
                    if (e.isRe) {
                        RegexLite re;
                        std::string pat = e.pat;
                        bool ic = false;
                        auto close = pat.rfind('/');
                        if (close != std::string::npos && close > 0) {
                            ic = pat.substr(close + 1).find('i') != std::string::npos;
                            pat = pat.substr(1, close - 1);
                        }
                        if (re.compile(pat, ic) && re.match(s.name)) m = true;
                    } else if (toLower(s.name) == toLower(std::string(e.pat ? e.pat : ""))) m = true;
                    if (m) {
                        add("H.FAKE_SECTION", "Sahte packer bölüm adı",
                            std::string(e.name) + " — bölüm: " + s.name + " (küçük harf sahtekârlık izi)", Sev::MEDIUM, "", "DIE-DosX");
                        break;
                    }
                }
            }
        }

        // ---- kaynak adı sözlüğü (DosX 11 giriş) ----
        {
            auto names = peResourceNames(bin, 256);
            for (size_t i = 0; i < dosx::kResourcesN; ++i) {
                const auto& e = dosx::kResources[i];
                for (const auto& rn : names) {
                    bool m = false;
                    if (e.isRe) {
                        RegexLite re;
                        std::string pat = e.pat;
                        bool ic = false;
                        auto close = pat.rfind('/');
                        if (close != std::string::npos && close > 0) {
                            ic = pat.substr(close + 1).find('i') != std::string::npos;
                            pat = pat.substr(1, close - 1);
                        }
                        if (re.compile(pat, ic) && re.match(rn)) m = true;
                    } else if (toLower(rn).find(toLower(std::string(e.pat ? e.pat : ""))) != std::string::npos) m = true;
                    if (m) {
                        std::string ver = e.ver && e.ver[0] ? std::string(" v") + e.ver : "";
                        add("H.DOSX_RESOURCE", "Kaynak adı sözlüğü eşleşmesi",
                            std::string(e.name) + ver + " — kaynak: " + rn, Sev::MEDIUM, e.name, "DIE-DosX .sg");
                        break;
                    }
                }
            }
        }

        // ---- SFX tespiti (DosX 2559): overlay magic + EP desenleri + _winzip_ ----
        bool isSfx = false;
        {
            if (bin.overlay.present && !bin.isDLL) {
                for (size_t i = 0; i < dosx::kSfxOverlayN; ++i) {
                    const char* hx = dosx::kSfxOverlay[i].hex;
                    size_t hlen = strlen(hx) / 2;
                    if (bin.overlay.offset + hlen > bin.data.size()) continue;
                    bool ok = true;
                    for (size_t k = 0; k < hlen && ok; ++k) {
                        char hb[3] = {hx[k*2], hx[k*2+1], 0};
                        uint8_t want = (uint8_t)strtoul(hb, nullptr, 16);
                        if (bin.data[bin.overlay.offset + k] != want) ok = false;
                    }
                    if (ok) {
                        add("H.SFX_OVERLAY", "SFX arşiv deseni overlay'de", dosx::kSfxOverlay[i].name, Sev::LOW, "SFX", "DIE-DosX");
                        isSfx = true;
                        break;
                    }
                }
            }
            for (const auto& s : bin.sections)
                if (s.name == "_winzip_") { add("H.SFX_WINZIP", "WinZip SFX bölümü", "_winzip_", Sev::LOW, "WinZip SFX", "DIE-DosX"); isSfx = true; }
        }

        // ---- EP desen taraması: SFX EP (19) + packer EP (34) — DosX compareEP ----
        if (bin.entryFileOff != (uint64_t)-1 && bin.entryFileOff + 64 <= bin.data.size() && !bin.isDotNet) {
            const uint8_t* ep = &bin.data[bin.entryFileOff];
            auto patMatch = [&](const char* hx) {
                size_t n = strlen(hx) / 2;
                for (size_t k = 0; k < n; ++k) {
                    if (hx[k*2] == '?' || hx[k*2+1] == '?') continue;   // joker
                    char hb[3] = {hx[k*2], hx[k*2+1], 0};
                    uint8_t want = (uint8_t)strtoul(hb, nullptr, 16);
                    if (ep[k] != want) return false;
                }
                return true;
            };
            for (size_t i = 0; i < dosx::kSfxEPN; ++i)
                if (patMatch(dosx::kSfxEP[i].hex)) {
                    add("H.SFX_EP", "SFX tarzı giriş noktası deseni", dosx::kSfxEP[i].name, Sev::LOW, "SFX", "DIE-DosX");
                    isSfx = true; break;
                }
            for (size_t i = 0; i < dosx::kPackerEPN; ++i)
                if (patMatch(dosx::kPackerEP[i].hex)) {
                    add("H.DOSX_EP_PATTERN", "Packer tarzı EP deseni", std::string("samples by ") + dosx::kPackerEP[i].name, Sev::MEDIUM, dosx::kPackerEP[i].name, "DIE-DosX .sg");
                    break;
                }
        }
        if (isSfx)
            r.findings.push_back({"H.-SFX_SUMMARY", "SFX (kendi-açılan arşiv)", "kurulum paketi değil packer taraması bağlamı", Sev::INFO, "SFX", "DIE-DosX"});

        // ---- UPX-yaşı yapı kuralı (DosX 2699): 3 bölüm + bayrak deseni + import ----
        if (bin.sections.size() == 3) {
            const auto& s0 = bin.sections[0], & s1 = bin.sections[1], & s2 = bin.sections[2];
            bool structOk = s0.rawsize == 0 && s1.rawsize != 0 && s2.rawsize != 0 &&
                            s0.peWrite && s0.peExec && s1.peWrite && s1.peExec &&
                            !s2.peWrite && (s2.peRead);
            if (structOk) {
                bool impOk = false;
                for (const auto& dll : bin.imports) {
                    std::string l = toLower(dll.name);
                    bool isK32 = l == "kernel32.dll" || l == "kernel32";
                    if (!isK32) continue;
                    bool hasGPA = false, hasVP = false, hasLLA = false, hasEP = false;
                    for (const auto& f : dll.funcs) {
                        if (f == "GetProcAddress") hasGPA = true;
                        if (f == "VirtualProtect") hasVP = true;
                        if (f == "LoadLibraryA") hasLLA = true;
                        if (f == "ExitProcess" || f == "CopyContext") hasEP = true;
                    }
                    if (hasGPA && (hasVP || hasLLA) && hasEP) impOk = true;
                }
                add("H.UPX_LIKE_STRUCTURE", "UPX-yaşı bölüm düzeni",
                    std::string("3 bölüm: raw=0 RWX / RWX / R") + (impOk ? " + IAT UPX-deseni" : ""),
                    Sev::HIGH, "UPX", "DIE-DosX .sg");
            }
        }

        // ---- EP stack-op kuralı (DosX 2734): x86/ARM/ARM64 ----
        if (bin.entryFileOff != (uint64_t)-1 && bin.entryFileOff < bin.data.size()) {
            uint8_t op = bin.data[bin.entryFileOff];
            std::string armArch = bin.arch;
            bool isArm = armArch.find("arm") != std::string::npos;
            bool isArm64 = armArch.find("aarch64") != std::string::npos || armArch.find("arm64") != std::string::npos;
            if (!isArm && !isArm64) {
                if (op == 0x60) add("H.EP_PUSHAL", "EP PUSHAL ile başlıyor", "60 — packer stub kalıbı (UPX ailesi)", Sev::MEDIUM, "", "DIE-DosX");
                else if (op == 0x9C) add("H.EP_PUSHF", "EP PUSHF ile başlıyor", "9C — packer stub kalıbı", Sev::MEDIUM, "", "DIE-DosX");
                else if (op == 0x61) add("H.EP_POPA", "EP POPA ile başlıyor", "61 — unpacking stub sonu", Sev::MEDIUM, "", "DIE-DosX");
            } else if (isArm64) {
                if (op == 0xA8 || op == 0xA9) add("H.EP_ARM64_LDP", "EP LDP ile başlıyor (ARM64)", "yığın geri-yükleme — stub kalıbı", Sev::LOW, "", "DIE-DosX");
            } else {
                uint32_t iw = 0;
                if (bin.entryFileOff + 4 <= bin.data.size()) memcpy(&iw, &bin.data[bin.entryFileOff], 4);
                if ((iw & 0x0FFF0000) == 0x08BD0000 || (iw >> 16) == 0xE8BD || (iw >> 16) == 0xE92D || (iw >> 16) == 0xE89B)
                    add("H.EP_ARM_STACKOP", "EP ARM yığın işlemi ile başlıyor", "POP/STMDB/LDMIA — stub kalıbı", Sev::LOW, "", "DIE-DosX");
            }
        }

        // ---- son-bölüm EP + IAT-thunk istisnası (DosX 2776) ----
        if (bin.sections.size() > 1 && bin.entrySection == (int)bin.sections.size() - 1) {
            bool isThunk = false;
            if (bin.entryFileOff != (uint64_t)-1 && bin.entryFileOff + 6 <= bin.data.size()) {
                const uint8_t* ep = &bin.data[bin.entryFileOff];
                if ((ep[0] == 0xFF && (ep[1] == 0x25 || ep[1] == 0x15))) {
                    uint32_t tgt; memcpy(&tgt, ep + 2, 4);
                    uint64_t iatRva = 0, iatSize = 0;
                    if (bin.data.size() > 0x40) {
                        uint32_t lfa; memcpy(&lfa, &bin.data[0x3C], 4);
                        if (lfa + 0x18 + 0x60 < bin.data.size()) {
                            uint16_t optSize; memcpy(&optSize, &bin.data[lfa + 0x14], 2);
                            uint64_t opt = lfa + 0x18;
                            bool plus = bin.is64;
                            uint64_t iatDir = opt + (plus ? 0xE0 : 0xD8);
                            if (iatDir + 8 <= bin.data.size()) {
                                memcpy(&iatRva, &bin.data[iatDir], 4);
                                memcpy(&iatSize, &bin.data[iatDir + 4], 4);
                            }
                        }
                    }
                    uint64_t rva = (uint64_t)tgt - bin.imageBase;
                    if (iatRva && iatSize >= 4 && rva >= iatRva && rva + 4 <= iatRva + iatSize)
                        isThunk = true;
                }
            }
            if (!isThunk && bin.entrySection >= 0 && bin.entrySection < (int)bin.sections.size())
                add("H.LAST_SECTION_EP", "EP son bölümde", bin.sections[bin.entrySection].name + " — packer stub deseni (IAT-thunk istisnası dışında)", Sev::MEDIUM, "", "DIE-DosX .sg");
        }

        // ---- yapısal bölüm kontrolleri (DosX 3380): çakışma/öteleme/kesişme ----
        {
            bool has0 = false, has1 = false;
            for (const auto& s : bin.sections) { if (s.name == "0") has0 = true; if (s.name == "1") has1 = true; }
            if (has0 && has1)
                add("H.SECNAME_01_COLLISION", "'0'/'1' bölüm adı çakışması", "DosX getSectionNameCollision", Sev::LOW, "", "DIE-DosX");
            int dupOff = 0, overlap = 0;
            for (size_t i = 0; i < bin.sections.size(); ++i) {
                if (!bin.sections[i].rawsize) continue;
                for (size_t j = i + 1; j < bin.sections.size(); ++j) {
                    if (!bin.sections[j].rawsize) continue;
                    const auto& a = bin.sections[i], & b = bin.sections[j];
                    if (a.rawoff == b.rawoff) ++dupOff;
                    else if (a.rawoff < b.rawoff + b.rawsize && b.rawoff < a.rawoff + a.rawsize) ++overlap;
                }
            }
            if (dupOff)
                add("H.DUP_RAW_OFFSET", "Yinelenen bölüm ham-ofseti", std::to_string(dupOff) + " çift — hizalama hilesi", Sev::LOW, "", "DIE-DosX");
            if (overlap)
                add("H.OVERLAPPING_RAW", "Kesişen bölüm ham aralıkları", std::to_string(overlap) + " çift — paketleyici/overlay hilesi", Sev::MEDIUM, "", "DIE-DosX");
            for (const auto& s : bin.sections)
                if (s.peExec && s.rawsize == 0 && s.vsize > 0x1000)
                    add("H.EXEC_ZERO_RAW", "Çalıştırılabilir ham-verisiz bölüm", s.name + " — bellekte genişleyen kod (unpacking alanı)", Sev::MEDIUM, "", "DIE-DosX");
        }

        // ---- overlay kuralları (DosX 3654): Authenticode düşümü + gömülü PE ----
        if (bin.overlay.present && bin.overlay.size > 0) {
            uint64_t payload = bin.overlay.size;
            if (bin.securityDirPresent && bin.securityDirOff >= bin.overlay.offset)
                payload = bin.securityDirOff - bin.overlay.offset;
            uint64_t searchSz = std::min<uint64_t>(payload, 2 * 1024 * 1024);
            int64_t emb = findEmbeddedPeInRange(bin.data.data(), bin.data.size(), bin.overlay.offset, payload, searchSz);
            if (emb >= 0)
                add("H.EMBEDDED_PE_OVERLAY", "Doğrulanmış gömülü PE overlay'de",
                    "ofset " + std::to_string(emb) + " — dropper/katmanlı yük", Sev::HIGH, "", "DIE-DosX .sg");
            else {
                uint64_t imageBody = bin.sizeOfImage ? bin.sizeOfImage : bin.data.size() - bin.overlay.size;
                if (payload > imageBody && !isSfx)
                    add("H.STRANGE_OVERLAY", "Overlay görüntü gövdesinden büyük",
                        std::to_string(payload) + " bayt payload — paket yükü", Sev::MEDIUM, "", "DIE-DosX");
                else if (payload > 150 && !isSfx && bin.overlay.offset < bin.data.size()) {
                    double ms = 0;
                    double H = structuredDataEntropy(bin.data.data(), bin.overlay.offset,
                                                     std::min<uint64_t>(payload, 4*1024*1024), bin.data.size(), &ms);
                    if (H > 7.0)
                        add("H.STRANGE_OVERLAY", "Şüpheli overlay (yüksek entropi)",
                            "H=" + std::to_string(H).substr(0, 5) + ", payload=" + std::to_string(payload) + "B", Sev::MEDIUM, "", "DIE-DosX");
                }
            }
            if (!isSfx && (payload > 1024 * 1024 || (bin.data.size() && payload * 5 > bin.data.size())))
                add("H.OVERLAY_LARGE", "Büyük overlay", "payload=" + std::to_string(payload) + "B (>1MB veya >%20 — packlab eşiği)", Sev::LOW, "", "packlab");
        }

        // ---- kaynaklarda gömülü PE (DosX 3670) ----
        {
            int rsrcIdx = -1;
            for (size_t i = 0; i < bin.sections.size(); ++i)
                if (toLower(bin.sections[i].name) == ".rsrc") { rsrcIdx = (int)i; break; }
            if (rsrcIdx >= 0) {
                const auto& s = bin.sections[rsrcIdx];
                if (s.rawsize >= 0x80 && s.rawoff < bin.data.size()) {
                    uint64_t searchSz = std::min<uint64_t>(s.rawsize, 0x200000);
                    int64_t emb = findEmbeddedPeInRange(bin.data.data(), bin.data.size(), s.rawoff, s.rawsize, searchSz);
                    if (emb >= 0)
                        add("H.EMBEDDED_PE_RSRC", "Doğrulanmış gömülü PE kaynaklarda",
                            "ofset " + std::to_string(emb) + " — RunPE/katmanlı yük", Sev::HIGH, "", "DIE-DosX .sg");
                }
            }
        }

        // ---- .NET kripto/RunPE sezgileri (DosX 2413-2534) ----
        if (bin.isDotNet) {
            auto contains = [&](const char* needle, bool utf16) {
                std::string nd(needle);
                if (!utf16) return std::search(bin.data.begin(), bin.data.end(), nd.begin(), nd.end()) != bin.data.end();
                std::string u16;
                for (char c : nd) { u16 += c; u16 += '\0'; }
                return std::search(bin.data.begin(), bin.data.end(), u16.begin(), u16.end()) != bin.data.end();
            };
            for (const char* p : dosx::kNetCryptoClasses)
                if (contains(p, false)) {
                    add("H.NET_CRYPTO_CLASS", ".NET kripto sınıfı kullanımda", std::string(p) + " (System.Security.Cryptography) — cryptor göstergesi", Sev::MEDIUM, "", "DIE-DosX");
                    break;
                }
            for (const char* p : dosx::kNetCompressionClasses)
                if (contains(p, false)) {
                    r.findings.push_back({"H.-NET_COMPRESSION", ".NET sıkıştırma sınıfı", std::string(p) + " (System.IO.Compression)", Sev::INFO, "", "DIE-DosX"});
                    break;
                }
            bool runpe = contains("RunPE", false) || contains("PELoader", false) || contains("CMemoryExecute", false) ||
                         (contains("WriteProcessMemory", true) && contains("VirtualAllocEx", true));
            if (runpe)
                add("H.NET_RUNPE", ".NET RunPE deseni", "bellekten ikili çalıştırma (process hollowing)", Sev::HIGH, "", "DIE-DosX .sg");
            for (size_t i = 0; i < dosx::kNetObjectsN; ++i) {
                const auto& e = dosx::kNetObjects[i];
                if (e.isRe || !e.pat) continue;
                if (contains(e.pat, false)) {
                    std::string ver = e.ver && e.ver[0] ? std::string(" v") + e.ver : "";
                    add("H.NET_PACKER_OBJECT", ".NET packer nesne adı",
                        std::string(e.name) + ver + " — nesne: " + e.pat, Sev::HIGH, e.name, "DIE-DosX .sg");
                    break;
                }
            }
        }

        // ---- şifreli gömülü PE taraması (DosX 15761) — kriptoanaliz ----
        {
            size_t scanned = 0;
            size_t hitOff = 0;
            const size_t BUDGET = 8 * 1024 * 1024;
            std::string algo;
            auto tryRange = [&](uint64_t off, uint64_t size) {
                if (!algo.empty() || scanned >= BUDGET || off >= bin.data.size()) return;
                uint64_t len = std::min<uint64_t>({size, BUDGET - scanned, bin.data.size() - off});
                if (len < 0x100) return;
                algo = scanForEncryptedPe(&bin.data[off], (size_t)len, &hitOff);
                if (!algo.empty()) hitOff += off;
                scanned += len;
            };
            if (bin.overlay.present) tryRange(bin.overlay.offset, bin.overlay.size);
            if (algo.empty())
                for (const auto& s : bin.sections)
                    if (s.peExec && s.entropy > 7.2) { tryRange(s.rawoff, s.rawsize); if (!algo.empty()) break; }
            if (!algo.empty())
                add("H.ENCRYPTED_PE", "Şifreli gömülü PE tespit edildi (kriptoanaliz)",
                    "algoritma: " + algo + " — anahtar uzunluğu kurtarıldı (DOS-header KPA), ofset " + std::to_string(hitOff),
                    Sev::CRITICAL, "", "DIE-DosX .sg (scanBufferForEncryptedPe)");
        }

        // ---- DRM tespiti (DosX 3922-3950) ----
        {
            bool denuvoDll = false;
            for (const auto& dll : bin.imports) {
                std::string l = toLower(dll.name);
                if (l == "core.dll" || l == "activation.dll" || l == "activation64.dll") denuvoDll = true;
            }
            bool hasEcode = false;
            for (const auto& s : bin.sections) {
                std::string l = toLower(s.name);
                if (l == ".ecode" || l == ".etext") hasEcode = true;
            }
            if (denuvoDll || (bin.sections.size() > 10 && bin.totalImports > 10 && hasEcode))
                add("H.DENUVO", "Denuvo DRM düzeni", "Activation DLL / .ecode+.etext yapısı", Sev::HIGH, "Denuvo", "DIE-DosX .sg");
            if (bin.entryFileOff != (uint64_t)-1 && bin.entryFileOff + 5 <= bin.data.size() &&
                !memcmp(&bin.data[bin.entryFileOff], "\xE8\x00\x00\x00\x00", 5) &&
                !bin.sections.empty() && bin.sections.back().name == ".bind")
                add("H.STEAMSTUB", "SteamStub DRM düzeni", "EP E800000000 + .bind bölümü", Sev::HIGH, "SteamStub", "DIE-DosX .sg");
        }

        // ---- Rich sağlama tutarlılığı (Manalyze/FFRI) ----
        if (bin.hasRich && bin.richEntries.size() >= 2) {
            uint64_t countSum = 0;
            for (auto& [c, b, cnt] : bin.richEntries) countSum += cnt;
            if (countSum == 0)
                add("H.RICH_BROKEN", "Rich header tutarsız", "giriş sayımları sıfır — Rich header bozuk/sahte", Sev::LOW, "", "Manalyze/FFRI");
            if (bin.totalImports > 0 && countSum > 0 && countSum + 1 < bin.totalImports / 2)
                add("H.RICH_IMPORT_MISMATCH", "Rich/import sayısı uyumsuz",
                    "Rich toplam " + std::to_string(countSum) + " < gerçek import " +
                    std::to_string(bin.totalImports) + "'in yarısı — sahte/bozuk Rich",
                    Sev::LOW, "", "Manalyze/FFRI PackerDetectorConsideration");
        }
        if (bin.hasResources && bin.rsrcSectionSize > bin.data.size())
            add("H.BROKEN_RESOURCE", "Kaynak boyutu dosyadan büyük",
                "rsrc=" + std::to_string(bin.rsrcSectionSize) + " > dosya=" +
                std::to_string(bin.data.size()), Sev::MEDIUM, "", "Manalyze/FFRI");
    }

    r.score = std::min(100, score);
    bool strong = false;
    for (auto& f : r.findings) if (f.sev == Sev::HIGH || f.sev == Sev::CRITICAL) strong = true;
    r.verdict = strong ? Verdict::PACKED : r.score >= 20 ? Verdict::SUSPICIOUS : Verdict::CLEAN;
    r.ms = nowMs() - t0;
    return r;
}

} // namespace parr
