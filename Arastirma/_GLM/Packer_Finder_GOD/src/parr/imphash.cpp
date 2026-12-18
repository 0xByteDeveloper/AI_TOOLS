// ============================================================================
// PackerFinderGOD v1.1.0 — parr/imphash.cpp  [PARITY RESTORATION — motor 2/13]
// DEV_PLUS hardcore.cpp bölüm 1 portu: import-hash kimliği.
// XBinary::getStringCustomCRC32 (Formats xbinary.cpp:19288) — CRC32C, init 0, final ~.
// Tablolar: NFD _PE_importhash_records (206 çift + 60 Armadillo + 181 konum).
// ============================================================================
#include "engines.hpp"
#include "tables/importhash_tables.inc"
#include <cstdio>
#include <cstring>
#include <unordered_map>

namespace parr {


// XBinary::getStringCustomCRC32 (Formats xbinary.cpp:19288) — birebir port
//   CRC32C (Castagnoli, ters polinom 0x82f63b78), init 0 (NOT ~0!), final ~
uint32_t crc32cCustom(const char* s, size_t n) {
    uint32_t r = 0;
    for (size_t i = 0; i < n; ++i) {
        r ^= (uint8_t)s[i];
        for (int k = 0; k < 8; ++k)
            r = (r & 1) ? ((r >> 1) ^ 0x82f63b78u) : (r >> 1);
    }
    return ~r;
}

// XPE::getImportHash32 (xpe.cpp:2736): crc32c(concat(Lib+Func) tüm importlar))
static uint32_t importHash32(const BinaryInfo& bin) {
    std::string all;
    for (const auto& dll : bin.imports)
        for (const auto& f : dll.funcs) all += dll.name + f;
    return crc32cCustom(all.data(), all.size());
}

// XPE::getImportHash64 (xpe.cpp:2718): topla(crc32c("Lib Func"))
static uint64_t importHash64(const BinaryInfo& bin) {
    uint64_t sum = 0;
    for (const auto& dll : bin.imports)
        for (const auto& f : dll.funcs) {
            std::string rec = dll.name + " " + f;
            sum += crc32cCustom(rec.data(), rec.size());
        }
    return sum;
}

ImpHashTableStats imphashTableStats(int which) {
    ImpHashTableStats st = {0, 0};
    if (which == 0) {
        st.count = importhash::kPairsN;
        for (size_t i = 0; i < importhash::kPairsN; ++i) {
            const auto& e = importhash::kPairs[i];
            if (!e.name || !e.name[0] || e.type < 0 || e.type > 2) ++st.bad;
        }
    } else if (which == 1) {
        st.count = importhash::kArmadilloN;
        for (size_t i = 0; i < importhash::kArmadilloN; ++i) {
            const auto& e = importhash::kArmadillo[i];
            if (!e.name || !e.ver || !e.ver[0]) ++st.bad;
        }
    } else {
        st.count = importhash::kPosN;
        for (size_t i = 0; i < importhash::kPosN; ++i) {
            const auto& e = importhash::kPos[i];
            if (!e.name || e.idx > 31) ++st.bad;
        }
    }
    return st;
}

ImpHashOut imphashAnalyze(const BinaryInfo& bin) {
    ImpHashOut out;
    EngineResult& r = out.result;
    r.stone = 'T';
    r.key = "importhash";
    r.name = "import-hash kimligi (NFD/DosX)";
    double t0 = nowMs();
    int score = 0;
    auto add = [&](const char* id, const char* title, std::string d, Sev sev, std::string fam = "", const char* src = "") {
        r.findings.push_back({id, title, d, sev, fam, src});
        score += sev == Sev::CRITICAL ? 30 : sev == Sev::HIGH ? 20 : sev == Sev::MEDIUM ? 10 : 4;
    };

    if (!bin.isPE || bin.imports.empty()) {
        r.verdict = Verdict::UNKNOWN;
        r.ms = nowMs() - t0;
        return out;
    }

    // ---- hash64+hash32 çiftleri (NFD _PE_importhash_records: 206 kayıt) ----
    out.h64 = importHash64(bin);
    out.h32 = importHash32(bin);
    {
        char det[160];
        snprintf(det, sizeof det, "hash64=%llx hash32=%08x (crc32c-custom)",
                 (unsigned long long)out.h64, out.h32);
        bool hit = false;
        for (size_t i = 0; i < importhash::kPairsN; ++i) {
            if (importhash::kPairs[i].h64 == out.h64 && importhash::kPairs[i].h32 == out.h32) {
                const char* typeStr = importhash::kPairs[i].type == 0 ? "packer" : importhash::kPairs[i].type == 1 ? "cryptor" : "protector";
                add("T.IMPORTHASH_PAIR", "Import-hash eşleşmesi (çift)",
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
                if (importhash::kArmadillo[i].h64 == out.h64 && importhash::kArmadillo[i].h32 == out.h32) {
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
                if (importhash::kPos[i].idx >= 0 && (int)di != importhash::kPos[i].idx) continue;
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
    return out;
}

} // namespace parr
