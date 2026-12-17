// ============================================================================
// THANOS — fusion.hpp / fusion.cpp   [O — Soul Stone]
// Füzyon motoru: 5 tespit motorunun (T-H-A-N-S) sonucunu tek kararda birleştirir.
//
// Bilimsel dayanak (docs/ANALYSIS_95_REPOS.md §FFRI):
//  - FFRI/PackerDetectorConsideration: tek sezgisel araçlar %80-95 TPR'de kalırken
//    OR-ensemble %95.9 TPR verir → "biri kaçırdığını öbürü yakalar" mimarisi
//  - FFRI/PackerDetectionToolEvaluation: ham PEiD imzaları temiz dosyalarda %54.8 FPR
//    → tam-dosya imzaları düşük, EP imzaları yüksek ağırlıklı
//  - packlab verdict eşikleri: ≥70 packed-likely, ≥35 suspicious
//  - binscope ağırlık modeli: imza×15, W+X +15, entropy×10...
// ============================================================================
#pragma once
#include "common.hpp"
#include "entropy.hpp"
#include "sigengine.hpp"
#include "rules.hpp"

namespace thanos {

struct FusionOut {
    Verdict verdict = Verdict::UNKNOWN;
    std::string family, familyCandidates, type;
    int confidence = 0, packedScore = 0;
    std::vector<std::pair<char, std::string>> engineVotes;   // (stone, verdict) — WebGUI matrisi
    std::string summary;
};

class FusionEngine {
public:
    // rSig/rHeur/rEnt/rMeta/rRules: T H A N S sonuçları; detail: entropi detayı
    // HARDCORE: rImpHash (T+ import-hash) ve rDosX (H+ DosX derin sezgisel) ek oylar
    FusionOut run(const BinaryInfo& bin, const EntropyDetail& detail,
                  const EngineResult& rSig, const EngineResult& rHeur,
                  const EngineResult& rEnt, const EngineResult& rMeta,
                  const EngineResult& rRules,
                  const EngineResult& rImpHash = EngineResult{},
                  const EngineResult& rDosX = EngineResult{},
                  const EngineResult& rSss = EngineResult{});   // GOD MOD SSS TIER (Ω)
};

// tam tarama orkestrasyonu (main/http tarafından çağrılır)
class Thanos {
public:
    struct Config {
        std::string sigdb = "signatures/peid_master_v3.sig";   // HARDCORE v3
        std::string fmtSigdb = "signatures/die_fmt_sigs.sig";    // HARDCORE: ELF/Mach-O/MSDOS/LE
        std::string cryptoSigdb = "signatures/crypto_constants.sig"; // HARDCORE: kripto sabitleri
        std::string harvestSigdb = "signatures/harvest_master.sig"; // v5.0: DEEP full-sweep hasatı
        std::string rules = "signatures/thanos_rules.conf";
        // THANOS+ v2: 3-mod tarama (PackiD MODE_* / neoz Mode::*)
        //   NORMAL   → yalnız EP çapası (hızlı)
        //   DEEP     → EP + EP bölümünün tamamı
        //   HARDCORE → EP + bölüm + tüm dosya (yavaş, FP riskli)
        ScanMode mode = ScanMode::NORMAL;
        bool deepScan = false;       // geri uyumluluk: true → HARDCORE
    };
    bool init(const Config& cfg, std::string* err = nullptr);
    ScanResult scanFile(const std::string& path, EntropyDetail* outDetail = nullptr);
    ScanResult scanBuffer(const std::string& name, const Bytes& data, EntropyDetail* outDetail = nullptr);
    size_t sigCount() const { return sig_.count(); }
    size_t sigElfCount() const { return sig_.elfCount(); }
    size_t sigMachCount() const { return sig_.machCount(); }      // HARDCORE
    size_t cryptoCount() const { return cryptoSigs_.count(); }    // HARDCORE
    size_t ruleCount() const { return rules_.count(); }
    size_t harvestCount() const { return harvestCount_; }        // v5.0: hasat imzaları (T içinde)
    const Config& config() const { return cfg_; }

private:
    Config cfg_;
    SigEngine sig_;   // dolayısıyla sigengine.hpp dahil edilir
    SigEngine cryptoSigs_;   // HARDCORE: ayrı trie — kripto sabit katmanı
    size_t harvestCount_ = 0;   // v5.0: harvest_master.sig'den yüklenen imza sayısı
    RuleEngine rules_;
    bool ok_ = false;
    ScanResult scanInternal(const std::string& path, const Bytes& data, EntropyDetail& detail);
};

} // namespace thanos
