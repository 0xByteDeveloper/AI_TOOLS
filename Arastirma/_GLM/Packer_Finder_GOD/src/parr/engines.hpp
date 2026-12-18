// ============================================================================
// PackerFinderGOD v1.1.0 — parr/engines.hpp  [PARITY RESTORATION]
// 13 geri-kazandırılmış motorun tek API'si. Motor gövdeleri DEV_PLUS /
// Packer_Finder_SRC kaynaklarından portlanmıştır; her motor bağımsız .cpp'dir.
// ============================================================================
#pragma once
#include "common.hpp"
#include <string>
#include <vector>

namespace parr {

// ---- [1] rich — Rich Header compid kimliği (PE-Informer tablosu) -----------
struct RichOut {
    bool hasRich = false;
    uint32_t key = 0;
    size_t entries = 0;
    std::vector<std::string> products;   // "MSLINK 14.29 (VS2022 17.4)" ...
    std::string buildLine;                // insan-okur özet
    std::string toolset;                  // en sık compid'in "[C++] VS2022 ..." satırı
};
RichOut richAnalyze(const BinaryInfo& bin);
const char* richLookup(uint32_t compid);          // 3849 girişli tablo
size_t richTableSize();

// ---- [2] imphash — DIE/NFD import-hash kimliği ------------------------------
struct ImpHashOut {
    uint64_t h64 = 0;
    uint32_t h32 = 0;
    EngineResult result;                 // bulgular (eşleşme varsa HIGH)
};
ImpHashOut imphashAnalyze(const BinaryInfo& bin);
uint32_t crc32cCustom(const char* s, size_t n);   // XBinary::getStringCustomCRC32

// tablo bütünlük istatistikleri (testler için; 0=pairs, 1=armadillo, 2=pos)
struct ImpHashTableStats { size_t count; size_t bad; };
ImpHashTableStats imphashTableStats(int which);

// ---- [3] malfam — kötücül aile göstergeleri (514 aile × 2803 dizgi) ---------
struct MalFamHit { std::string family; int hits; };
std::vector<MalFamHit> malfamScan(const uint8_t* d, size_t n, int threshold = 3,
                                  size_t maxFamilies = 8);
size_t malfamFamilyCount();
size_t malfamStringCount();
// tablo bütünlüğü: bad = geçersiz aile sayısı (ad/dizgi sayısı/uzunluk sınırları)
int malfamTableBadCount();

// ---- [4] dosx — DosX derin sezgisel (DIE .sg portu) -------------------------
EngineResult dosxAnalyze(const BinaryInfo& bin);
std::string scanForEncryptedPe(const uint8_t* d, size_t n, size_t* hitOffset = nullptr);
int64_t findEmbeddedPeInRange(const uint8_t* d, size_t n, uint64_t rangeOff,
                              uint64_t rangeSize, uint64_t searchSize);
std::vector<std::string> peResourceNames(const BinaryInfo& bin, size_t maxCount = 256);
double structuredDataEntropy(const uint8_t* d, size_t off, size_t size, size_t fileSize,
                             double* measuredSizeOut = nullptr);

// ---- [5] sss — SSS protector motoru (de4dot/Themida/Enigma/MoleBox/UPX/VMP) -
SssResult sssRun(const BinaryInfo& bin);

// ---- [6] sssf — SSS format/kurulum motoru (installer/Python/AutoIt/biçimler)
SssResult sssfRun(const BinaryInfo& bin);

// ---- [7] heur — pe-anomaly/PyPackerDetect/packlab kuralları -----------------
EngineResult heurAnalyze(const BinaryInfo& bin);

// ---- [8] auth — Authenticode yapı analizi (doğrulama iddiası YOK) -----------
struct AuthenticodeInfo {
    bool present = false;
    uint64_t rawSize = 0;
    bool parsed = false;
    std::string signerCN, signerO, issuerCN;
    std::string notBefore, notAfter;
    std::string serialHex;
    std::string parseError;
};
AuthenticodeInfo authAnalyze(const BinaryInfo& bin);

// ---- [9] floss — FLOSS-tarzı kod çözücü adayları + dizgiler -----------------
struct DecoderCandidate {
    size_t offset = 0;
    double score = 0.0;
    int nzxor = 0, shifts = 0, movs = 0, tightLoops = 0;
};
struct ExtractedString {
    std::string value;
    size_t offset = 0;
    std::string origin;
};
std::vector<DecoderCandidate> flossDecoderCandidates(const BinaryInfo& bin);
std::vector<ExtractedString> flossGoStackStrings(const BinaryInfo& bin);

// ---- [9b] Go/Rust derleyici göstergeleri (FLOSS identify.py) ----------------
struct CompilerDetect {
    std::string language;     // "Go" / "Rust"
    std::string version;
    std::string detail;
    std::string toolchain;
};
CompilerDetect flossDetectGo(const BinaryInfo& bin);
CompilerDetect flossDetectRust(const BinaryInfo& bin);

// ---- [10] forensics — adli bulgular (Enigma/VMP2/Arxan/RCryptor/...) --------
struct ForensicsOut {
    std::vector<Finding> findings;
    std::string netFramework;
    std::string enigmaVersion;
    std::string nuitkaVersion;
    std::string vbMode;
    std::string machoToolchain;
    std::string elfCompiler;
    std::string apkFrameworks;
    std::string licenseOptions;
};
ForensicsOut forensicsRun(const BinaryInfo& bin);

// ---- [11] plan — unpack plan grafı + araç envanteri -------------------------
struct PlanStage { std::string id, title, action, src; };
struct PlanFamily { std::string key, cat, plantype, warn; std::vector<PlanStage> stages; };
struct PlanTool { std::string id, name, role, use, packs, src; };
struct PlanOut {
    std::vector<PlanFamily> families;    // tespit edilen aileye eşleşen graf(lar)
    std::vector<PlanTool> tools;         // ilgili araçlar
    std::string notes;
};
PlanOut planBuild(const std::vector<std::string>& detectedFamilies);
size_t planGraphCount();
size_t planToolCount();

// ---- [12] upx_elf — UPX-ELF tam statik açıcı (NRV2B/D/E) --------------------
struct UpxElfOut {
    bool ok = false;
    std::string error;
    std::vector<uint8_t> unpacked;       // açılmış ELF ( bellekte)
    std::string info;                    // "NRV2B ELF64 → 3 bölüm kurtarıldı"
    std::string method;
    uint32_t originalSize = 0;
};
UpxElfOut upxElfUnpack(const uint8_t* d, size_t n);

// ---- [14] upx_pe — UPX-PE TAM statik açıcı ("upx -d" bayt-özdeşi) ----------
// [PARITY 14/14] DEV_PLUS up_upx_pe.cpp portu: PackHeader doğrulaması (u_adler)
// + imports/relocs/exports rekonstruksiyonu + overlay taşıma.
struct UpxPeOut {
    bool ok = false;
    std::string error;
    std::vector<uint8_t> unpacked;       // açılmış PE (bellekte)
    std::string info;                    // "yontem=2 (NRV2) ... -> N bayt"
    std::string method;
    uint32_t originalSize = 0;
};
UpxPeOut upxPeUnpack(const uint8_t* d, size_t n);

// ---- [13] formats — asar/wxapkg çıkarıcıları --------------------------------
struct FormatExtract {
    bool ok = false;
    std::string error;
    std::string kind;                    // "asar" / "wxapkg"
    std::vector<std::pair<std::string, std::vector<uint8_t>>> files;  // (ad, içerik)
    std::string info;
};
FormatExtract formatsAsarExtract(const uint8_t* d, size_t n);
FormatExtract formatsWxapkgExtract(const uint8_t* d, size_t n);

} // namespace parr
