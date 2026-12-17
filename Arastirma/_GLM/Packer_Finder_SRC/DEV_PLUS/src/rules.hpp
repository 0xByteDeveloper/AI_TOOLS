// ============================================================================
// THANOS — rules.hpp / rules.cpp   [S — Mind Stone]
// Kural motoru: THANOS kural biçimi (YARA-esinli, satır tabanlı)
//
// Biçim:
//   RULE <id>
//     TYPE packer|protector|installer|cryptor|obfuscator|dotnet|sfx|generic|compiler
//     FAMILY <ad>
//     DESC "açıklama"
//     REF "kaynak url/repo"
//     SCORE <0.0-1.0>            (güven katkısı)
//     HEX ep { 60 BE ?? 8D }     EP'den itibaren (?? = joker bayt)
//     HEX any { ... }            dosyanın herhangi bir yerinde
//     HEX overlay { ... }        overlay başından itibaren
//     TEXT any "UPX!"            ASCII metin (her yerde)
//     TEXT wide "ConfuserEx"     UTF-16LE metin
//     REQUIRE any | all | <N>    kaç dizgi eşleşmeli (default any)
//     COND pe|elf|macho          biçim koşulu
//     COND arch32|arch64
//     COND net | notnet          .NET / native
//     COND imports_le N          toplam import ≤ N
//     COND sections_contain "UPX" bölüm adlarında geçiyorsa
//     COND entropy_ge X          maks. exec-bölüm entropisi ≥ X
//     COND overlay_present
//
// Kaynak fikirler: horsicq/DIE .sg kuralları (MIT, docs'da alıntılanan gerçek
// desenler), PackGenome koşul yapısı (pe.is_32bit/overlay/dotnet),
// binscope marker listesi, de4dot .NET obfuscator imleri.
// ============================================================================
#pragma once
#include "common.hpp"

namespace thanos {

struct Rule {
    std::string id, family, desc, ref;
    std::string type = "generic";
    double score = 0.8;
    int require = 1;              // 0 = all
    // dizgiler
    struct Str { bool hex; std::string anchor; std::vector<uint16_t> tokens; std::string text; };
    std::vector<Str> strs;
    // koşullar
    int fmtCond = 0;              // 0=any 1=pe 2=elf 3=macho
    int archCond = 0;             // 0=any 1=32 2=64
    int netCond = 0;              // 0=any 1=net 2=notnet
    int importsLe = -1;
    std::string sectionsContain;
    double entropyGe = -1.0;
    bool overlayPresent = false, overlaySet = false;
    // AVENGERS (packgenome RuleAnalysis.py:53-84): dizgiler overlay ÖNCESİ ile
    // sınırlanır — "pe.overlay.offset==0 or for N of ($*): (@ < pe.overlay.offset)"
    bool overlayAvoid = false;
};

class RuleEngine {
public:
    int load(const std::string& path);      // kural sayısı / -1 hata
    // bin: entropi motoru bölüm entropilerini doldurmuş olmalı
    EngineResult run(const BinaryInfo& bin);
    size_t count() const { return rules_.size(); }
private:
    std::vector<Rule> rules_;
    static bool matchAt(const uint8_t* d, size_t n, size_t off, const std::vector<uint16_t>& pat);
    static size_t findAny(const uint8_t* d, size_t n, const std::vector<uint16_t>& pat, size_t from = 0);
};

} // namespace thanos
