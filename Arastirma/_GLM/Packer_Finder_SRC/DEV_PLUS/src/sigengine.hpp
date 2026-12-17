// ============================================================================
// THANOS+ — sigengine.hpp / sigengine.cpp   [T — Power Stone]
// PEiD userdb imza motoru: trie eşleştirme + 3 mod + yarım-bayt joker
//
// THANOS+ v2 değişiklikleri:
//  - Token modeli (değer,maske): '??' tam joker, '?X'/'X?' yarım-bayt joker
//    (PackiD PackiD.cpp value+mask modeli, DIE/flaxa uyumlu) — v1'de yarım
//    jokerli 55+ imza sessizce bozuluyordu; artık birebir eşleşiyor.
//  - Üç ayrı trie: ep_only / tam-dosya / section_start_only (flaxa 3-ağaç modeli)
//  - Biçim kapısı: '; format = elf' etiketli imzalar yalnız ELF'de aranır
//  - Mod sistemi (PackiD MODE_* / neoz Mode::*):
//      NORMAL  → yalnız EP çapası
//      DEEP    → EP + EP bölümünün tamamı (neoz Deep)
//      HARDCORE→ EP + tüm dosya (neoz Hardcore / PEiD Hardcore)
//  - EP dosya-offset'i PackiD hizalama düzeltmesiyle hesaplanır
//    (roundDown(PointerToRawData, FileAlignment) / roundUp(SizeOfRawData) / 0x200 fallback)
//
// Kaynaklar:
//  - packing-box/peid db/__init__.py (GPL-3): trie + 3 mod
//  - neoz/peid-rs (MIT): Normal/Deep/Hardcore, first-byte bucket, VMP3 sezgiseli
//  - flaxa/peid-c (MIT): 3 ağaç + max_depth okuma uzunluğu + yarım joker
//  - mesaleh/PackiD: CHUNK (w|t)==s maske modeli, MODE_* semantiği, EP hizalama
//  - imza DB: signatures/peid_master.sig v2 (7.084 imza, 15 kaynak)
// ============================================================================
#pragma once
#include "common.hpp"
#include <unordered_map>
#include <memory>

namespace thanos {

// Token kodlama: bits 8-15 = maske (1 = joker bit), bits 0-7 = değer.
//   düz bayt 0xAB → 0x00AB   '??' → 0xFF00   '3?' → 0x0F30   '?F' → 0xF00F
// Eşleşme testi (PackiD): (b | mask) == (value | mask)
inline uint16_t tokEncode(uint8_t value, uint8_t mask) { return (uint16_t(mask) << 8) | value; }
inline bool tokMatch(uint16_t t, uint8_t b) { return (b | (t >> 8)) == ((t & 0xFF) | (t >> 8)); }

enum class ScanMode { NORMAL, DEEP, HARDCORE };

struct SigRecord {
    std::string name;
    std::vector<uint16_t> tokens;   // (değer,maske) kodlu — bkz. tokEncode
    bool epOnly = true, sectionStart = false;
    std::string fmtGate;            // '; format = elf/macho/msdos/le' etiketi ("" = her biçim)
    std::string source;
};

// Packer ailesi normalizasyonu
// (FFRI rce_label_convert.json 73 anahtar + PyPackerDetect + DIE adları + PackGenome 25)
std::string normalizeFamily(const std::string& sigName);

class SigEngine {
public:
    // userdb formatlı dosya yükle (birden çok kez çağrılabilir — DB'ler birleşir).
    // Dönen: eklenen imza sayısı (-1: dosya yok)
    int load(const std::string& path);

    // NORMAL: EP çapası (ep_only imzaları)
    std::vector<Match> matchEP(const BinaryInfo& bin) const;

    // DEEP: EP + EP'yi içeren bölümün tamamı (tüm imzalar, neoz Deep)
    std::vector<Match> matchDeep(const BinaryInfo& bin, size_t maxSection = 4 * 1024 * 1024) const;

    // HARDCORE: EP + bölüm + tüm dosya (tam-dosya imzaları; neoz Hardcore)
    std::vector<Match> matchHardcore(const BinaryInfo& bin, size_t maxScan = 16 * 1024 * 1024) const;

    // section_start_only imzaları — bölüm başlarında (flaxa 3. ağaç)
    std::vector<Match> matchSectionStarts(const BinaryInfo& bin) const;

    // THANOS_PLUS_HARDCORE: tam-dosya imzaları her modda tara (kripto sabit katmanı)
    std::vector<Match> matchFullFile(const BinaryInfo& bin, size_t maxScan = 32 * 1024 * 1024) const;

    size_t count() const { return records_.size(); }
    size_t epCount() const { return epCount_; }
    size_t fullCount() const { return fullCount_; }
    size_t secCount() const { return secCount_; }
    size_t elfCount() const { return elfCount_; }
    size_t machCount() const { return machCount_; }   // HARDCORE: Mach-O imzaları
    size_t maxDepth() const { return maxDepth_; }
    const std::vector<SigRecord>& records() const { return records_; }

private:
    struct Node {
        // anahtar: (değer,maske) token — düz bayt anahtarları çoğunluktadır
        std::unordered_map<uint16_t, std::unique_ptr<Node>> children;
        std::vector<int> matches;   // records_ indeksleri
    };
    std::unique_ptr<Node> epRoot_ = std::make_unique<Node>();
    std::unique_ptr<Node> fullRoot_ = std::make_unique<Node>();
    std::unique_ptr<Node> secRoot_ = std::make_unique<Node>();
    std::vector<SigRecord> records_;
    size_t epCount_ = 0, fullCount_ = 0, secCount_ = 0, elfCount_ = 0, machCount_ = 0, maxDepth_ = 0;
    // ilk-bayt kova optimizasyonu (neoz by_first): kök çocuk anahtar listesi
    std::vector<uint16_t> epRootKeys_, fullRootKeys_;

    void insert(const SigRecord& rec, int idx);
    // belirli offsetten trie yürüt (anahtar ön-elemeden sonra çocuklar denenir)
    void walk(const Node* root, const uint8_t* d, size_t n, size_t startOff,
              const char* label, const BinaryInfo* bin, std::vector<Match>& out) const;
    // EP-bölümü taraması (Deep/Hardcore ortak)
    void scanEntrySection(const BinaryInfo& bin, const char* label, size_t cap,
                          std::vector<Match>& out) const;
};

} // namespace thanos
