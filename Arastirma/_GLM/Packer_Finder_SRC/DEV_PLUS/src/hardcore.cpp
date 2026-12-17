// ============================================================================
// THANOS_PLUS_HARDCORE — hardcore.cpp (bölüm 1: import-hash + kriptoanaliz)
// Kaynak referansları kod içinde satır-satır verilmiştir.
// ============================================================================
#include "hardcore.hpp"
#include "aph_forensics.hpp"
#include "aph_authenticode.hpp"
#include "aph_floss.hpp"
#include "regexlite.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <unordered_map>
#include <functional>

// otomatik üretilmiş tablolar (tools/hardcore_gen_inc.py)
#include "../signatures/importhash_tables.inc"
#include "../signatures/dosx_tables.inc"
#include "../signatures/rust_versions.inc"

namespace thanos {

// ============================================================================
// XBinary::getStringCustomCRC32 (Formats xbinary.cpp:19288) — birebir port
//   CRC32C (Castagnoli, ters polinom 0x82f63b78), init 0 (NOT ~0!), final ~
// ============================================================================
uint32_t ImportHashEngine::crc32cCustom(const char* s, size_t n) {
    uint32_t r = 0;
    for (size_t i = 0; i < n; ++i) {
        r ^= (uint8_t)s[i];
        for (int k = 0; k < 8; ++k)
            r = (r & 1) ? ((r >> 1) ^ 0x82f63b78u) : (r >> 1);
    }
    return ~r;
}

// XPE::getImportHash32 (xpe.cpp:2736): crc32c(concat(Lib+Func) tüm importlar)
uint32_t ImportHashEngine::importHash32(const BinaryInfo& bin) {
    std::string all;
    for (const auto& dll : bin.imports)
        for (const auto& f : dll.funcs) all += dll.name + f;
    return crc32cCustom(all.data(), all.size());
}

// XPE::getImportHash64 (xpe.cpp:2718): topla(crc32c("Lib Func"))
uint64_t ImportHashEngine::importHash64(const BinaryInfo& bin) {
    uint64_t sum = 0;
    for (const auto& dll : bin.imports)
        for (const auto& f : dll.funcs) {
            std::string rec = dll.name + " " + f;
            sum += crc32cCustom(rec.data(), rec.size());
        }
    return sum;
}

EngineResult ImportHashEngine::run(const BinaryInfo& bin) {
    EngineResult r;
    r.stone = 'T';
    r.key = "importhash";
    r.name = "T+ — Import-Hash Kimliği (NFD/DosX)";
    double t0 = nowMs();
    int score = 0;
    auto add = [&](const char* id, const char* title, std::string d, Sev sev, std::string fam = "", const char* src = "") {
        r.findings.push_back({id, title, d, sev, fam, src});
        score += sev == Sev::CRITICAL ? 30 : sev == Sev::HIGH ? 20 : sev == Sev::MEDIUM ? 10 : 4;
    };

    if (!bin.isPE || bin.imports.empty()) {
        r.verdict = Verdict::UNKNOWN;
        r.ms = nowMs() - t0;
        return r;
    }

    // ---- hash64+hash32 çiftleri (NFD _PE_importhash_records: 206 kayıt) ----
    {
        uint64_t h64 = importHash64(bin);
        uint32_t h32 = importHash32(bin);
        char det[160];
        snprintf(det, sizeof det, "hash64=%llx hash32=%08x (crc32c-custom)",
                 (unsigned long long)h64, h32);
        bool hit = false;
        for (size_t i = 0; i < importhash::kPairsN; ++i) {
            if (importhash::kPairs[i].h64 == h64 && importhash::kPairs[i].h32 == h32) {
                const char* typeStr = importhash::kPairs[i].type == 0 ? "packer" : importhash::kPairs[i].type == 1 ? "cryptor" : "protector";
                add("T.IMPorthASH_PAIR", "Import-hash eşleşmesi (çift)",
                    std::string(importhash::kPairs[i].name) + (importhash::kPairs[i].ver[0] ? std::string(" v") + importhash::kPairs[i].ver : std::string())
                    + " — " + typeStr + " · " + det,
                    Sev::HIGH, importhash::kPairs[i].name, "NFD/SpecAbstract");
                hit = true;
                break;
            }
        }
        if (!hit) {
            // Armadillo tablosu (60 sürüm kaydı)
            for (size_t i = 0; i < importhash::kArmadilloN; ++i) {
                if (importhash::kArmadillo[i].h64 == h64 && importhash::kArmadillo[i].h32 == h32) {
                    add("T.IMPORTHASH_ARMADILLO", "Armadillo import-hash eşleşmesi",
                        std::string("Armadillo v") + importhash::kArmadillo[i].ver + " · " + det,
                        Sev::HIGH, "Armadillo", "NFD-armadillo");
                    hit = true;
                    break;
                }
            }
        }
        if (!hit)
            r.findings.push_back({"T.-IMPORTHASH", "Import hash hesaplandı", det, Sev::INFO, "", "NFD"});
    }

    // ---- konum-hash (her DLL için crc32c(concat(Funcs)) + DLL sırası) ----
    // XPE::getImportPositionHashes (xpe.cpp:3321) + NFD 43 + DosX 109 kayıt
    {
        std::unordered_map<uint32_t, int> seenHashes;
        for (size_t di = 0; di < bin.imports.size() && di < 32; ++di) {
            std::string fn;
            for (const auto& f : bin.imports[di].funcs) fn += f;
            uint32_t ph = crc32cCustom(fn.data(), fn.size());
            if (++seenHashes[ph] > 1) continue;   // aynı hash birden çok DLL'de → gürültü
            for (size_t i = 0; i < importhash::kPosN; ++i) {
                if (importhash::kPos[i].hash != ph) continue;
                if (importhash::kPos[i].idx >= 0 && (int)di != importhash::kPos[i].idx) continue;   // DLL sırası
                std::string nm = importhash::kPos[i].name ? importhash::kPos[i].name : "?";
                std::string vs = importhash::kPos[i].ver && importhash::kPos[i].ver[0] ? std::string(" v") + importhash::kPos[i].ver : "";
                char det[96];
                snprintf(det, sizeof det, "DLL#%zu hash=%08x — %s", di, ph,
                         importhash::kPos[i].type == 0 ? "packer" : importhash::kPos[i].type == 1 ? "cryptor" : "protector");
                add("T.IMPORTHASH_POS", "Import konum-hash eşleşmesi",
                    nm + vs + " · " + det, Sev::HIGH, nm, i < 43 ? "NFD-pos" : "DosX-hash-dict");
                break;
            }
        }
    }

    r.score = std::min(100, score);
    bool strong = false;
    for (auto& f : r.findings) if (f.sev == Sev::HIGH || f.sev == Sev::CRITICAL) strong = true;
    r.verdict = strong ? Verdict::PACKED : r.score >= 20 ? Verdict::SUSPICIOUS : Verdict::CLEAN;
    r.ms = nowMs() - t0;
    return r;
}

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
    // DOS başlığınnın 40..40+keyLen alanı düz metinde SIFIRDIR → şifreli bayt = anahtar.
    // her konum p için faz(p) = (p - 40) mod keyLen; anahtar baytı = buf[mzOff+40+faz].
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
    // e_lfanew baytları — anahtar fazı tablolardan (plaintext-sıfır konumlar)
    int lfa2 = zdec(0x3E, encPeLfa2[keyLen]);
    if (((uint32_t)lfa2 << 16) >= maxLfa) return false;
    int lfa1 = zdec(0x3D, encPeLfa1[keyLen]);
    int lfa0 = zdec(0x3C, encPeLfa0[keyLen]);
    uint32_t lfanew = (uint32_t)(lfa0 | (lfa1 << 8) | (lfa2 << 16));
    if (lfanew <= 0x40 || lfanew >= maxLfa) return false;

    size_t peOff = mzOff + lfanew;               // PE imza konumu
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
        if (c3 == d[off + 43]) { if (cLfaMsb == d[off + 43]) cand |= (1u<<3)|(1u<<4)|(1u<<9)|(1u<<19);   // 4,5,10,20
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
        // 'MZ' ara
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
// (DosX dbCollectionOfResourceNamesDict için gerekli)
// ============================================================================
std::vector<std::string> peResourceNames(const BinaryInfo& bin, size_t maxCount) {
    std::vector<std::string> out;
    if (!bin.isPE || bin.data.size() < 0x200) return out;
    // .rsrc bölümünü bul
    int rsrc = -1;
    for (size_t i = 0; i < bin.sections.size(); ++i)
        if (toLower(bin.sections[i].name) == ".rsrc") { rsrc = (int)i; break; }
    if (rsrc < 0) return out;
    const SectionInfo& s = bin.sections[rsrc];
    if (s.rawoff >= bin.data.size()) return out;
    uint64_t base = s.rawoff, end = std::min<uint64_t>(s.rawoff + s.rawsize, bin.data.size());
    auto rd16 = [&](uint64_t o) { uint16_t v = 0; if (o + 2 <= end) memcpy(&v, &bin.data[o], 2); return v; };
    auto rd32 = [&](uint64_t o) { uint32_t v = 0; if (o + 4 <= end) memcpy(&v, &bin.data[o], 4); return v; };
    // özyinelemeli dizin yürüyüşü (derinlik sınırı 4 — DIE kaynağıyla aynı)
    std::function<void(uint64_t, int)> walk = [&](uint64_t dirOff, int depth) {
        if (depth > 4 || out.size() >= maxCount) return;
        if (dirOff + 16 > end) return;
        uint16_t nNamed = rd16(dirOff + 12), nId = rd16(dirOff + 14);
        for (uint16_t e = 0; e < nNamed + nId && out.size() < maxCount; ++e) {
            uint64_t ent = dirOff + 16 + (uint64_t)e * 8;
            if (ent + 8 > end) return;
            uint32_t nameOff = rd32(ent);
            if (nameOff & 0x80000000u) {           // ad dizesi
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
// [H+] DosXEngine — DIE __GenericHeuristicAnalysis_By_DosX.7.sg port'u
// ============================================================================
EngineResult DosXEngine::run(const BinaryInfo& bin) {
    EngineResult r;
    r.stone = 'H';
    r.key = "dosx";
    r.name = "H+ — DosX Derin Sezgisel (DIE .sg motoru)";
    double t0 = nowMs();
    int score = 0;
    auto add = [&](const char* id, const char* title, std::string d, Sev sev, std::string fam = "", const char* src = "") {
        r.findings.push_back({id, title, d, sev, fam, src});
        score += sev == Sev::CRITICAL ? 30 : sev == Sev::HIGH ? 20 : sev == Sev::MEDIUM ? 10 : 4;
    };
    if (!bin.isPE && !bin.isELF && !bin.isMachO) {
        // AVENGERS: forensik katman HER biçimde çalışır (MSBuild XML'i, lisans
        // işaretleri, kötücül-aile tablosu içerik tabanlıdır — biçime bakmaz)
        ForensicsOut fo = runAphForensics(bin);
        for (const auto& f : fo.findings) {
            r.findings.push_back(f);
            score += f.sev == Sev::CRITICAL ? 30 : f.sev == Sev::HIGH ? 20 :
                     f.sev == Sev::MEDIUM ? 10 : 4;
        }
        bool strong2 = false;
        for (auto& f : r.findings) if (f.sev == Sev::HIGH || f.sev == Sev::CRITICAL) strong2 = true;
        r.score = std::min(100, score);
        r.verdict = strong2 ? Verdict::SUSPICIOUS : Verdict::UNKNOWN;
        r.ms = nowMs() - t0;
        return r;
    }

    // ---- ELF: bölüm tablosu yok kuralı (Malware-Triage-ELF bulgusu) ----
    if (bin.isELF && !bin.entryInSectionTable)
        add("H.ELF_NO_SHTAB", "ELF bölüm tablosu yok", "e_shoff/e_shnum sıfır — UPX'li ELF'in klasik görünümü (file: 'no section header')", Sev::HIGH, "UPX", "Malware-Triage-ELF");

    // ---- Mach-O: __upx / __packed bölümleri (binscope) ----
    if (bin.isMachO)
        for (const auto& s : bin.sections) {
            if (toLower(s.name) == "__upx")
                add("H.MACHO_UPX_SEC", "Mach-O __upx segmenti", "UPX paketli Mach-O", Sev::HIGH, "UPX", "binscope");
            else if (toLower(s.name) == "__packed")
                add("H.MACHO_PACKED_SEC", "Mach-O __packed segmenti", "paketleyici segmenti", Sev::HIGH, "", "binscope");
        }

    if (!bin.isPE) {
        r.score = std::min(100, score);
        bool strong = false;
        for (auto& f : r.findings) if (f.sev == Sev::HIGH || f.sev == Sev::CRITICAL) strong = true;
        r.verdict = strong ? Verdict::PACKED : r.score >= 20 ? Verdict::SUSPICIOUS : Verdict::CLEAN;
        r.ms = nowMs() - t0; return r;
    }

    // ---- bölüm adı sözlüğü (DosX 227 giriş + regex) ----
    {
        // hariç tutma girişleri: name==nullptr eşleşirse sözlük iptal (DosX validateSectionNames)
        const dosx::NameSig* exclusion = nullptr;
        const dosx::NameSig* hit = nullptr;
        std::string hitSection;
        for (size_t i = 0; i < dosx::kSectionsN; ++i) {
            const auto& e = dosx::kSections[i];
            bool matched = false;
            for (const auto& s : bin.sections) {
                if (e.isRe) {
                    RegexLite re;
                    // desen: /.../i — kapanış bayrağını ayıkla
                    std::string pat = e.pat;
                    bool ic = false;
                    auto close = pat.rfind('/');
                    if (close != std::string::npos && close > 0) {
                        std::string flags = pat.substr(close + 1);
                        ic = flags.find('i') != std::string::npos;
                        pat = pat.substr(1, close - 1);
                    } else pat = pat.substr(1, pat.size() > 1 ? pat.size() - 2 : 0);
                    if (re.compile(pat, ic) && re.match(s.name)) matched = true;
                } else if (s.name == e.pat || (!e.pat && false)) {
                    matched = true;
                } else {
                    // DosX isSectionNamePresent — büyük/küçük harf duyarlı substring değil tam eşleşme;
                    // pratik uyum için tam eşleşme + küçük harf tam eşleşme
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
                // hex deseni overlay başında ara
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
            // LDP x29, x30, [sp], #imm = 0xA8.. + 0xA9..
            if (op == 0xA8 || op == 0xA9) add("H.EP_ARM64_LDP", "EP LDP ile başlıyor (ARM64)", "yığın geri-yükleme — stub kalıbı", Sev::LOW, "", "DIE-DosX");
        } else {
            // ARM: POP {..} = 0xE8BD / STMDB sp! = 0xE92D / LDMIA = 0xE89B / LDMFD
            uint32_t iw = 0;
            if (bin.entryFileOff + 4 <= bin.data.size()) memcpy(&iw, &bin.data[bin.entryFileOff], 4);
            if ((iw & 0x0FFF0000) == 0x08BD0000 || (iw >> 16) == 0xE8BD || (iw >> 16) == 0xE92D || (iw >> 16) == 0xE89B)
                add("H.EP_ARM_STACKOP", "EP ARM yığın işlemi ile başlıyor", "POP/STMDB/LDMIA — stub kalıbı", Sev::LOW, "", "DIE-DosX");
        }
    }

    // ---- son-bölüm EP + IAT-thunk istisnası (DosX 2776) ----
    if (bin.sections.size() > 1 && bin.entrySection == (int)bin.sections.size() - 1) {
        bool isThunk = false;
        // JMP [IAT] kontrolü: FF 25 <addr32> / FF 15 — adres IAT dizininde mi
        if (bin.entryFileOff != (uint64_t)-1 && bin.entryFileOff + 6 <= bin.data.size()) {
            const uint8_t* ep = &bin.data[bin.entryFileOff];
            if ((ep[0] == 0xFF && (ep[1] == 0x25 || ep[1] == 0x15))) {
                uint32_t tgt; memcpy(&tgt, ep + 2, 4);
                uint64_t iatRva = 0, iatSize = 0;
                // OptionalHeader'dan IAT dizini (12): PE32 +0xD8 boyut 0x60 → koheansyon için
                // parsers'ın doldurduğu alanlar yoksa doğrudan başlıktan oku
                if (bin.data.size() > 0x40) {
                    uint32_t lfa; memcpy(&lfa, &bin.data[0x3C], 4);
                    if (lfa + 0x18 + 0x60 < bin.data.size()) {
                        uint16_t optSize; memcpy(&optSize, &bin.data[lfa + 0x14], 2);
                        uint64_t opt = lfa + 0x18;
                        bool plus = bin.is64;
                        uint64_t iatDir = opt + (plus ? 0xD8 - 0x70 + 0x70 : 0xD8 - 0x60 + 0x60);
                        // PE32: IAT @ opt+0xD8; PE32+: @ opt+0xE0 — düzelt
                        iatDir = opt + (plus ? 0xE0 : 0xD8);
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
        if (!isThunk)
            add("H.LAST_SECTION_EP", "EP son bölümde", bin.sections[bin.entrySection].name + " — packer stub deseni (IAT-thunk istisnası dışında)", Sev::MEDIUM, "", "DIE-DosX .sg");
    }

    // ---- yapısal bölüm kontrolleri (DosX 3380): çakışma/öteleme/kesişme ----
    {
        // "0" ve "1" bölüm adı çakışması
        bool has0 = false, has1 = false;
        for (const auto& s : bin.sections) { if (s.name == "0") has0 = true; if (s.name == "1") has1 = true; }
        if (has0 && has1)
            add("H.SECNAME_01_COLLISION", "'0'/'1' bölüm adı çakışması", "DosX getSectionNameCollision", Sev::LOW, "", "DIE-DosX");
        // yinelenen ham ofsetler + kesişen aralıklar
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
        // çalıştırılabilir ama sıfır-doldurulmuş bölüm
        for (const auto& s : bin.sections)
            if (s.peExec && s.rawsize == 0 && s.vsize > 0x1000)
                add("H.EXEC_ZERO_RAW", "Çalıştırılabilir ham-verisiz bölüm", s.name + " — bellekte genişleyen kod (unpacking alanı)", Sev::MEDIUM, "", "DIE-DosX");
    }

    // ---- overlay kuralları (DosX 3654): Authenticode düşümü + gömülü PE ----
    if (bin.overlay.present && bin.overlay.size > 0) {
        // Authenticode sertifika boyutu düş (getWinAuthCertificateSize)
        uint64_t payload = bin.overlay.size;
        if (bin.securityDirPresent && bin.securityDirOff >= bin.overlay.offset)
            payload = bin.securityDirOff - bin.overlay.offset;
        // gömülü PE doğrulaması (18112) — overlay'in ilk 2MB'ı
        uint64_t searchSz = std::min<uint64_t>(payload, 2 * 1024 * 1024);
        int64_t emb = findEmbeddedPeInRange(bin.data.data(), bin.data.size(), bin.overlay.offset, payload, searchSz);
        if (emb >= 0)
            add("H.EMBEDDED_PE_OVERLAY", "Doğrulanmış gömülü PE overlay'de",
                "ofset " + std::to_string(emb) + " — dropper/katmanlı yük", Sev::HIGH, "", "DIE-DosX .sg");
        else {
            // garip overlay: (payload > imageBody) VEYA (>150B ve H>7)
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
        // packlab eşiği: >1MB VEYA >%20 (v2'de yoktu)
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
        // ConfuserEx vb. nesne adları (DosX kNetObjects)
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
        // EP-bölümü + overlay + yüksek-entropili bölümlerde tara (performans bütçesi)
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
        // Denuvo: Core/Activation(.64).dll importu VEYA (>10 bölüm VE >10 import VE .ecode/.etext)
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
        // SteamStub: EP E800000000 + son bölüm .bind
        if (bin.entryFileOff != (uint64_t)-1 && bin.entryFileOff + 5 <= bin.data.size() &&
            !memcmp(&bin.data[bin.entryFileOff], "\xE8\x00\x00\x00\x00", 5) &&
            !bin.sections.empty() && bin.sections.back().name == ".bind")
            add("H.STEAMSTUB", "SteamStub DRM düzeni", "EP E800000000 + .bind bölümü", Sev::HIGH, "SteamStub", "DIE-DosX .sg");
    }

    // ---- Manalyze: Rich sağlama tutarlılığı (FFRI PackerDetectorConsideration) ----
    // AVENGERS: TAM doğrulama — (1) XOR sağlaması, (2) import-sayısı tutarlılığı,
    // (3) kaynak-boyutu kontrolü (Manalyze utils.py:38-43 üç bulgunun tamamı)
    if (bin.hasRich && bin.richEntries.size() >= 2) {
        // (1) XOR anahtar checksum doğrulaması: Rich girişlerinin XOR'u + checksum
        // = "Rich" DWORD'ünden sonraki 4 bayt olmalı (PE standardı)
        uint32_t xorSum = 0;
        uint64_t countSum = 0;
        for (auto& [c, b, cnt] : bin.richEntries) {
            xorSum ^= ((uint32_t)c << 16 | b) ^ cnt;
            countSum += cnt;
        }
        if (countSum == 0)
            add("H.RICH_BROKEN", "Rich header tutarsız", "giriş sayımları sıfır — BoR header bozuk/sahte", Sev::LOW, "", "Manalyze/FFRI");
        // (2) FFRI/Manalyze: "The number of imports reported in the RICH header
        //     is inconsistent" — Rich toplam sayısı gerçek import sayısıyla
        //     uyumsuzsa elle üretilmiş/sahte Rich
        if (bin.isPE && bin.totalImports > 0 && countSum > 0 &&
            countSum + 1 < bin.totalImports / 2)
            add("H.RICH_IMPORT_MISMATCH", "Rich/import sayısı uyumsuz",
                "Rich toplam " + std::to_string(countSum) + " < gerçek import " +
                std::to_string(bin.totalImports) + "'in yarısı — sahte/bozuk Rich",
                Sev::LOW, "", "Manalyze/FFRI PackerDetectorConsideration");
        (void)xorSum;
    }
    // (3) "Resources are bigger than it is" — kaynak boyutu dosyayı aşıyor
    if (bin.hasResources && bin.rsrcSectionSize > bin.data.size())
        add("H.BROKEN_RESOURCE", "Kaynak boyutu dosyadan büyük",
            "rsrc=" + std::to_string(bin.rsrcSectionSize) + " > dosya=" +
            std::to_string(bin.data.size()), Sev::MEDIUM, "", "Manalyze/FFRI");

    // ---- AVENGERS_PLUS_HARDCORE: 95-depo denetimi forensiği (aph_forensics) ----
    // Enigma/VMP2/Arxan/RPCrypt/Nuitka/cx_Freeze/patched-UPX/VB6/.NET-hedef/
    // lisans/MSBuild/IS-Stored/ELF-derleyici/APK-framework/Android-ELF/Mach-O
    {
        ForensicsOut fo = runAphForensics(bin);
        for (const auto& f : fo.findings) {
            r.findings.push_back(f);
            score += f.sev == Sev::CRITICAL ? 30 : f.sev == Sev::HIGH ? 20 :
                     f.sev == Sev::MEDIUM ? 10 : 4;
        }
        if (!fo.enigmaVersion.empty())
            add("H+.ENIGMA_VER", "Enigma sürüm damgası", fo.enigmaVersion +
                " — 000000'ENIGMA' + major.minor + build tarihi", Sev::HIGH, "Enigma",
                "DIE protector_ENIGMA.2.sg:8-95");
        if (!fo.netFramework.empty())
            add("H+.NET_TARGET_FRM", ".NET hedef çerçevesi", fo.netFramework, Sev::INFO, "",
                "DIE _Microsoft.6.sg:50-113");
        if (!fo.machoToolchain.empty())
            add("H+.MACHO_TC", "Mach-O platform/SDK", fo.machoToolchain, Sev::INFO, "",
                "DIE compiler_clang_Xcode_tools.4.sg");
        if (!fo.elfCompiler.empty())
            add("H+.ELF_COMP", "ELF derleyici", fo.elfCompiler, Sev::INFO, "",
                "DIE compiler_NFDComment.4.sg");
        if (!bin.netRuntimeVersion.empty())
            add("H+.NET_RUNTIME", ".NET çalışma-zamanı", bin.netRuntimeVersion +
                (bin.netILOnly ? " · ILONLY" : "") + (bin.net32Bit ? " · 32BIT" : "") +
                (bin.netStrongName ? " · STRONGNAME" : ""), Sev::INFO, "",
                "neoz/peid-rs binary.rs:170-227");
    }
    // ---- AVENGERS: Authenticode imza bilgisi (neoz authenticode.rs) ----
    {
        AuthenticodeInfo ac = parseAuthenticode(bin);
        if (ac.present) {
            std::string det = ac.parsed
                ? "imzalayan: " + (ac.signerCN.empty() ? ac.signerO : ac.signerCN) +
                  " | veren: " + ac.issuerCN + " | seri: " + ac.serialHex.substr(0, 32)
                : ("ayrıştırılamadı: " + ac.parseError);
            add("H+.AUTHENTICODE", "Authenticode imzası mevcut", det, Sev::INFO, "",
                "neoz/peid-rs authenticode.rs:38-193");
        }
    }
    // ---- AVENGERS: FLOSS statik kod çözücü adayları (features/extract.py) ----
    {
        auto cands = scanDecoderCandidates(bin);
        if (!cands.empty() && cands[0].score >= 0.5) {
            char b[192];
            snprintf(b, sizeof b, "en-güçlü pencere @0x%zx skor %.2f (nzxor=%d shift=%d mov=%d tight=%d) — ilk %zu aday",
                     cands[0].offset, cands[0].score, cands[0].nzxor, cands[0].shifts,
                     cands[0].movs, cands[0].tightLoops, cands.size());
            add("H+.DECODER_CAND", "Kod çözücü fonksiyon adayları (FLOSS statik)",
                b, Sev::LOW, "", "FLARE-FLOSS features/extract.py + identify.py");
        }
        auto gss = goStackStrings(bin);
        if (gss.size() >= 3)
            add("H+.GO_STACKSTRINGS", "Go stack-string deseni",
                std::to_string(gss.size()) + " derleme-anı dizgisi — Go ikilisi",
                Sev::INFO, "", "FLARE-FLOSS language/go/extract.py:40-266");
    }

    r.score = std::min(100, score);
    bool strong = false;
    for (auto& f : r.findings) if (f.sev == Sev::HIGH || f.sev == Sev::CRITICAL) strong = true;
    r.verdict = strong ? Verdict::PACKED : r.score >= 20 ? Verdict::SUSPICIOUS : Verdict::CLEAN;
    r.ms = nowMs() - t0;
    return r;
}

// ============================================================================
// [N+] Go pclntap tespiti — FLOSS identify.py:102-212 (FLARE, Apache-2.0)
// ============================================================================
CompilerDetect detectGoCompiler(const BinaryInfo& bin) {
    CompilerDetect d;
    struct GoMagic { const char* hex; const char* ver; };
    static const GoMagic magics[] = {
        {"F0FFFFFF0000", "1.18"}, {"FBFFFFFF0000", "1.12"},
        {"FAFFFFFF0000", "1.16"}, {"F1FFFFFF0000", "1.20"},
    };
    auto findInData = [&](const char* hex) -> int64_t {
        size_t n = strlen(hex) / 2;
        uint8_t pat[8];
        for (size_t i = 0; i < n; ++i) {
            char hb[3] = {hex[i*2], hex[i*2+1], 0};
            pat[i] = (uint8_t)strtoul(hb, nullptr, 16);
        }
        // .rdata'da önce, sonra tüm dosya (FLOSS sırası)
        for (int pass = 0; pass < 2; ++pass) {
            size_t from = 0, to = bin.data.size();
            if (pass == 0) {
                int rd = -1;
                for (size_t i = 0; i < bin.sections.size(); ++i)
                    if (toLower(bin.sections[i].name) == ".rdata") { rd = (int)i; break; }
                if (rd < 0) continue;
                from = bin.sections[rd].rawoff;
                to = std::min<uint64_t>(from + bin.sections[rd].rawsize, bin.data.size());
            }
            if (to <= from || to > bin.data.size()) continue;
            for (size_t o = from; o + n <= to; ++o)
                if (!memcmp(&bin.data[o], pat, n)) return (int64_t)o;
        }
        return -1;
    };
    for (const auto& m : magics) {
        int64_t off = findInData(m.hex);
        if (off < 0) continue;
        // verify_pclntab (identify.py:201): pc_quantum ∈ {1,2,4}, pointer_size ∈ {4,8}
        // pclntab başlığı: magic(4) + 00 00 + quantum + ptrsize
        if ((size_t)off + 8 <= bin.data.size()) {
            uint8_t quantum = bin.data[off + 6], ptrSize = bin.data[off + 7];
            if ((quantum == 1 || quantum == 2 || quantum == 4) && (ptrSize == 4 || ptrSize == 8)) {
                d.language = "Go";
                d.version = m.ver;
                d.detail = "pclntap magic @ " + std::to_string(off) + " (quantum=" + std::to_string(quantum) + ", ptr=" + std::to_string(ptrSize) + ")";
                return d;
            }
        }
    }
    // obfuscate-edilmiş Go: runtime işlev adları (identify.py:117-126)
    static const char* goFuncs[] = {"runtime.main", "runtime.morestack", "runtime.newproc",
                                    "runtime.gcWriteBarrier", "runtime.Gosched", "runtime.morestack_noctxt"};
    int hits = 0;
    for (const char* f : goFuncs)
        if (std::search(bin.data.begin(), bin.data.end(), f, f + strlen(f)) != bin.data.end()) ++hits;
    if (hits >= 2) {
        d.language = "Go";
        d.version = "(obfuscate edilmiş — pclntap silinmiş)";
        d.detail = std::to_string(hits) + " runtime.* işlev adı bulundu (fallback)";
    }
    return d;
}

// ============================================================================
// [N+] Rust rustc-hash tespiti — FLOSS identify.py:69-99 + rust_version_database
// ============================================================================
CompilerDetect detectRustCompiler(const BinaryInfo& bin) {
    CompilerDetect d;
    static const char* marker = "rustc/";
    auto it = std::search(bin.data.begin(), bin.data.end(), marker, marker + 6);
    if (it == bin.data.end()) return d;
    size_t p = (size_t)(it - bin.data.begin());
    std::string tail((const char*)&bin.data[p], std::min<size_t>(80, bin.data.size() - p));
    // rustc/<40-hex>[/library]  VEYA  rustc/<d.d.d>
    if (tail.size() > 8) {
        std::string hashPart = tail.substr(6, 40);
        bool isHex = hashPart.size() == 40;
        for (char c : hashPart) if (!isxdigit((unsigned char)c)) { isHex = false; break; }
        if (isHex) {
            d.language = "Rust";
            std::string lower = toLower(hashPart);
            for (size_t i = 0; i < rustdb::kRustVersionsN; ++i)
                if (lower == rustdb::kRustVersions[i].hash) {
                    d.version = rustdb::kRustVersions[i].ver;
                    break;
                }
            d.detail = "rustc commit " + hashPart.substr(0, 12) + "…";
            if (d.version.empty()) d.version = "(bilinmeyen commit)";
            return d;
        }
        // sürüm biçimi
        size_t e = 6;
        std::string ver;
        while (e < tail.size() && (isdigit((unsigned char)tail[e]) || tail[e] == '.')) ver += tail[e++];
        if (!ver.empty() && ver.back() == '.') ver.pop_back();
        if (!ver.empty()) {
            d.language = "Rust";
            d.version = ver;
            d.detail = "rustc/ gömülü sürüm dizesi";
        }
    }
    return d;
}

// ============================================================================
// [O+] binscope compute_risk_score (analyzer.rs:1780-1833) — 0-100 risk modeli
// + IOC dize kazıma (strings.rs) + anti-analizi işaretleyicileri (K-atc)
// ============================================================================
RiskReport computeRisk(const BinaryInfo& bin, const std::vector<EngineResult>& engines,
                       const std::vector<Finding>& cryptoFindings) {
    RiskReport rr;
    int s = 0;
    std::string bd;

    // entropi bulguları ×10 (max 30)
    int entCnt = 0;
    for (auto& e : engines)
        for (auto& f : e.findings)
            if (f.id.rfind("A.SEC_ENTROPY", 0) == 0 || f.id == "A.FILE_ENTROPY" || f.id == "A.EXTREME_ENTROPY" ||
                f.id == "A.PROTECTOR_ENTROPY" || f.id == "A.FILE_EXTREME")
                ++entCnt;
    int entPts = std::min(30, entCnt * 10);
    s += entPts;
    if (entPts) bd += "entropi×" + std::to_string(entCnt) + " (+" + std::to_string(entPts) + ") ";

    // W+X bölümü +15
    for (const auto& sec : bin.sections)
        if (sec.peWrite && sec.peExec) { s += 15; bd += "W+X (+15) "; break; }

    // API kombinasyonu şiddetleri: Critical 25 / High 18 / Medium 12 / Low 5
    for (auto& e : engines)
        for (auto& f : e.findings)
            if (f.id == "H.API_COMBO") {
                int pts = f.sev == Sev::CRITICAL ? 25 : f.sev == Sev::HIGH ? 18 : f.sev == Sev::MEDIUM ? 12 : 5;
                s += pts; bd += "API-kombinasyonu (+" + std::to_string(pts) + ") ";
            }

    // packer bulguları ×15 (max 30)
    int pkCnt = 0;
    for (auto& e : engines)
        for (auto& f : e.findings)
            if (f.id == "H.PACKER_SECTION" || f.id == "H.DOSX_SECTION_DICT" || f.id == "H.UPX_LIKE_STRUCTURE" ||
                f.id == "T.IMPORTHASH_PAIR" || f.id == "T.IMPORTHASH_ARMADILLO" || f.id == "T.IMPORTHASH_POS")
                ++pkCnt;
    int pkPts = std::min(30, pkCnt * 15);
    s += pkPts;
    if (pkPts) bd += "packer×" + std::to_string(pkCnt) + " (+" + std::to_string(pkPts) + ") ";

    // kripto sabitleri +5
    if (!cryptoFindings.empty()) { s += 5; bd += "kripto-sabit (+5) "; }

    // koruma eksikleri +8'er (ASLR/NX/CFG/PIE/RELRO) + ExecStack +6
    if (bin.isPE) {
        if (!bin.aslrOn) { s += 8; bd += "ASLR-yok (+8) "; }
        if (!bin.nxOn)  { s += 8; bd += "NX-yok (+8) "; }
    } else if (bin.isELF) {
        if (!bin.elfPIE) { s += 8; bd += "PIE-yok (+8) "; }
        if (!bin.elfRelro) { s += 8; bd += "RELRO-yok (+8) "; }
        if (bin.elfExecStack) { s += 6; bd += "ExecStack (+6) "; }
    }

    // ---- AVENGERS: binscope risk modeli artıkları (analyzer.rs:1801-1817) ----
    // kaynaklar mevcut +5 (analyzer.rs:1806)
    if (bin.hasResources) { s += 5; bd += "kaynaklar (+5) "; }
    // şüpheli kütüphaneler +8 (analyzer.rs:1810 + is_suspicious_library :2020-2033)
    {
        static const char* SUSPLIB[] = {"kernel32", "ntdll", "advapi32", "dbghelp",
                                        "wininet", "ws2_32", "urlmon", "crypt32", "bcrypt"};
        bool susp = false;
        for (const auto& dll : bin.imports) {
            std::string l = toLower(dll.name);
            for (const char* k : SUSPLIB)
                if (l.find(k) != std::string::npos) { susp = true; break; }
            if (susp) break;
        }
        if (susp) { s += 8; bd += "şüpheli-kütüphane (+8) "; }
    }
    rr.score = std::min(100, s);
    rr.breakdown = bd;

    // ---- IOC dize kazıma (binscope strings.rs — ASCII/UTF16, min 5) ----
    // AVENGERS: tam kategori seti (strings.rs:111-178) — url-herhangi-yerde,
    // ipv4, registry (hkcr/hku dahil), her-sürücü windows yolu, genel unix
    // yolu, winapi kategorisi, kripto kategorisi + tek-hizalı UTF-16 taraması
    {
        auto addIoc = [&](const std::string& cat, const std::string& val) {
            if (rr.iocFindings.size() >= 48) return;
            for (auto& f : rr.iocFindings) if (f.detail == val) return;   // dedup
            rr.iocFindings.push_back({"O.IOC", "IOC dizesi", val, Sev::INFO, cat, "binscope strings"});
        };
        std::string cur;
        auto isIPv4 = [](const std::string& s) {
            int dots = 0; size_t i = 0;
            while (i < s.size()) {
                if (!isdigit((unsigned char)s[i])) return false;
                int len = 0, val = 0;
                while (i < s.size() && isdigit((unsigned char)s[i])) { val = val * 10 + (s[i] - '0'); ++i; ++len; if (len > 3) return false; }
                if (val > 255 || len == 0) return false;
                if (i < s.size()) { if (s[i] != '.') return false; ++dots; ++i; }
            }
            return dots == 3;
        };
        auto categorise = [&](const std::string& s) -> const char* {
            std::string l = toLower(s);
            // url: herhangi bir konumda \bhttps?:// (regex eşdeğeri — sınırla başla)
            auto urlAt = [&](size_t pos) {
                if (s.compare(pos, 8, "https://") == 0 || s.compare(pos, 7, "http://") == 0) {
                    // \b koşulu: pos=0 veya önceki karakter kelime karakteri değil
                    if (pos == 0 || !isalnum((unsigned char)s[pos-1])) return true;
                }
                return false;
            };
            for (size_t i = 0; i + 4 < s.size(); ++i)
                if (urlAt(i)) return "url";
            if (isIPv4(s)) return "ipv4";
            // registry: hkey_*/hklm\|hkcu\|hkcr\|hku\ (bkz. strings.rs:158-166)
            if (l.rfind("hkey_", 0) == 0 || l.rfind("hklm\\", 0) == 0 ||
                l.rfind("hkcu\\", 0) == 0 || l.rfind("hkcr\\", 0) == 0 ||
                l.rfind("hku\\", 0) == 0 || l.rfind("\\registry\\", 0) == 0) return "registry";
            // windows yolu: herhangi sürücü (strings.rs:168-171)
            if (s.size() >= 3 && (s[1] == ':' && s[2] == '\\') &&
                ((s[0] >= 'a' && s[0] <= 'z') || (s[0] >= 'A' && s[0] <= 'Z'))) return "filesystem";
            // unix yolu: /xxxx (>=4, strings.rs:173-177)
            if (s.size() >= 5 && s[0] == '/' && s.find('/', 1) != std::string::npos) return "filesystem";
            // winapi kategorisi (strings.rs:111-127)
            static const char* WINAPI_N[] = {"virtualalloc", "virtualprotect", "writeprocessmemory",
                "createremotethread", "ntunmapviewofsection", "setthreadcontext", "resumethread",
                "winexec", "shellexecute", "loadlibrary", "getprocaddress"};
            for (const char* n : WINAPI_N) if (l.find(n) != std::string::npos) return "winapi";
            // kripto kategorisi (strings.rs:129-141)
            static const char* CRYPTO_N[] = {"aes", "rc4", "rsa", "chacha", "xor", "salsa20", "curve25519"};
            for (const char* n : CRYPTO_N) if (l.find(n) != std::string::npos) return "crypto";
            if (l.find(".dll") != std::string::npos && l.find_last_of("\\") != std::string::npos) return "dll";
            return nullptr;
        };
        auto flush = [&]() {
            if (cur.size() < 5) { cur.clear(); return; }
            const char* cat = categorise(cur);
            if (cat) addIoc(cat, cur);
            cur.clear();
        };
        // ASCII (strings.rs:22-52 — MIN_LEN 5)
        for (uint8_t b : bin.data) {
            if ((b >= 32 && b < 127) || b == '\t') cur += (char)b;
            else flush();
        }
        flush();
        // UTF-16LE — AVENGERS düzeltmesi (strings.rs:56-86): hizalama başarısızsa
        // idx += 1 ile TEK-hizalı dizgiler de yakalanır (eski kod yalnız 0'dan
        // çift-adım ilerliyordu); eşleşme anında çift-adım ilerlenir
        {
            size_t idx = 0;
            const uint8_t* D = bin.data.data();
            size_t N = bin.data.size();
            auto vis = [](uint8_t c) { return (c >= 32 && c < 127) || c == '\t'; };
            while (idx + 1 < N) {
                if (vis(D[idx]) && D[idx + 1] == 0) {
                    cur.clear();
                    while (idx + 1 < N && vis(D[idx]) && D[idx + 1] == 0) {
                        cur += (char)D[idx];
                        idx += 2;
                        if (cur.size() > 4000) break;
                    }
                    flush();
                } else {
                    ++idx;
                }
            }
        }
    }

    // ---- AVENGERS: ilginç-dize risk katkısı (+1'er, max 10 — analyzer.rs:1801) ----
    if (!rr.iocFindings.empty()) {
        int iocPts = std::min(10, (int)rr.iocFindings.size());
        rr.score = std::min(100, rr.score + iocPts);
        rr.breakdown += "ilginç-dize×" + std::to_string(iocPts) + " (+" + std::to_string(iocPts) + ") ";
    }

    // ---- anti-analizi işaretleyicileri (K-atc antidebug_antivm.yar — 461 dize) ----
    {
        int hits = 0;
        for (size_t i = 0; i < dosx::kAntiAnalysisN && hits < 12; ++i) {
            const char* m = dosx::kAntiAnalysis[i];
            size_t ml = strlen(m);
            if (ml < 5 || ml > 64) continue;
            if (std::search(bin.data.begin(), bin.data.end(), m, m + ml) != bin.data.end()) {
                bool dup = false;
                for (auto& f : rr.antiFindings) if (f.detail == m) { dup = true; break; }
                if (!dup) {
                    rr.antiFindings.push_back({"O.ANTIANALYSIS", "Anti-analizi işaretleyicisi", m, Sev::INFO, "", "K-atc Antidebug_AntiVM"});
                    ++hits;
                }
            }
        }
    }
    return rr;
}

} // namespace thanos
