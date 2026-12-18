// ============================================================================
// PackerFinderGOD — sig/sigengine.hpp
// DEV_PLUS sigengine'inin PFGOD portu. Trie tabanlı (değer,maske) imza motoru:
// peid_master_v3.sig / die_fmt_sigs.sig / die_ep_sigs.sig / crypto_constants.sig
// INI-benzeri userdb biçimi ([Aile] + signature/ep_only/format satırları).
//
// DÜZELTMELER:
//  [J]  Güven skoru: `60 + min(30, token*2)` token SAYISINA bağlanmıştı —
//       çok-wildcard imza da yüksek alıyordu. Yeni formül SOMUT BİT sayısına
//       (fixedBits) bağlı özgüllük skoru üretir VE bu skor "gerçek olasılık"
//       iddiası taşımaz (docs/ENGINEERING.md §güven).
//  [J-2] "; format = le" kapısı MSDOS'a bağlanmıştı; LE/LX ayrı biçim olarak
//       algılanır ve gerçek kapıyla eşleşir. BİLİNMEYEN biçim etiketleri
//       sessizce GEÇİLMEZ: kayıt reddedilir ve `db validate` raporunda görünür.
// ============================================================================
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace pfg { namespace sig {

enum class BinFmt { UNKNOWN, PE, ELF, MACHO, MSDOS, COM, LE_LX, ZIP, DEX };

// taranacak ikili bağlamı (bağımsız tutmak için parser'a derlenmez)
struct BinCtx {
    const uint8_t* d = nullptr;
    size_t n = 0;
    BinFmt fmt = BinFmt::UNKNOWN;
    bool isPE = false, isELF = false, isMachO = false;
    uint64_t entryFileOff = UINT64_MAX;    // (size_t)-1 karşılığı: geçersiz
    uint64_t msdosEntryOff = UINT64_MAX;
    struct Sec { size_t rawoff = 0, rawsize = 0; };
    std::vector<Sec> sections;
    int entrySection = -1;
};

struct SigRecord {
    std::string name;
    std::vector<uint16_t> tokens;   // (değer<<8)|maske; tam joker = 0xFF00 kodlu
    bool epOnly = true;
    bool sectionStart = false;
    std::string fmtGate;            // "", "pe", "elf", "macho", "msdos", "le", "com"
    std::string src;                // "; src=" provenance
    size_t fixedBits = 0;           // [J] somut bit sayısı (maske==0 → 8, yarım → 4)
    int index = 0;
};

struct Match {
    std::string name;       // ham imza adı
    std::string family;     // normalize aile
    double specificity = 0; // [J] özgüllük skoru 0..100 (olay olasılığı DEĞİL)
    size_t offset = 0;
    size_t length = 0;
    std::string label;      // "EP imzası" / "bölüm taraması" ...
};

struct Node {
    std::unordered_map<uint16_t, std::unique_ptr<Node>> children;
    std::vector<int> matches;
};

struct LoadStats {
    int loaded = 0;
    int rejectedShortConcrete = 0;   // somut bayt < 6 kalkanı
    int rejectedBadToken = 0;
    int rejectedUnknownFmtGate = 0;   // [J-2] bilinmeyen format etiketi
    int rejectedEmptyAfterTrim = 0;
    int rejectedImportBoilerplate = 0;   // [PFGOD-J] tam-dosya KERNEL32 kalıbı imzaları
    int ep = 0, sec = 0, full = 0, elf = 0, macho = 0;
    size_t maxDepth = 0;
};

class SigEngine {
public:
    int load(const std::string& path);          // kayıt sayısı; -1 = dosya yok
    const LoadStats& stats() const { return st_; }

    std::vector<Match> matchEP(const BinCtx& bin) const;
    std::vector<Match> matchSectionStarts(const BinCtx& bin) const;
    std::vector<Match> matchDeep(const BinCtx& bin, size_t maxSection) const;
    std::vector<Match> matchFullFile(const BinCtx& bin, size_t maxScan) const;

    static std::string normalizeFamily(const std::string& sigName);
    // token düzeni (DEV_PLUS/PEiD uyumlu): (maske<<8) | değer.
    //   somut bayt 0x4D  → tokEncode(0x4D, 0x00) = 0x004D (maske 0x00 → yalnız 0x4D eşleşir)
    //   tam joker '??'   → tokEncode(0x00, 0xFF) = 0xFF00 (trie sentineli ile uyumlu)
    //   yarım '?X'       → değer=lo, maske=0x0F (düşük nibble bilinir)
    //   yarım 'X?'       → değer=hi<<4, maske=0xF0 (yüksek nibble bilinir)
    static uint16_t tokEncode(uint8_t val, uint8_t mask) { return (uint16_t)(((uint16_t)mask << 8) | val); }
    static bool tokMatch(uint16_t t, uint8_t b) {
        uint8_t mask = (uint8_t)(t >> 8);
        uint8_t val  = (uint8_t)(t & 0xFF);
        return ((b ^ val) & mask) == 0;   // maske 0x00 = tam somut, 0xFF = tam joker
    }
    // [J] özgüllük skoru: somut bit + uzunluğa dayalı; olasılık iddiası YOK
    static double specificity(const SigRecord& r);

private:
    void insert(const SigRecord& rec);
    void walk(const Node* root, const uint8_t* d, size_t n, size_t startOff,
              const char* label, const BinCtx* bin, std::vector<Match>& out) const;
    bool fmtOk(const SigRecord& r, const BinCtx& bin) const;

    std::vector<SigRecord> records_;
    std::unique_ptr<Node> epRoot_{new Node};
    std::unique_ptr<Node> secRoot_{new Node};
    std::unique_ptr<Node> fullRoot_{new Node};
    std::vector<uint16_t> fullRootKeys_, epRootKeys_;
    LoadStats st_;
};

}} // namespace pfg::sig
