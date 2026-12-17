// ============================================================================
// THANOS — The Heuristic ANalyzer of Obfuscation Signatures
// common.hpp — ortak tipler, dosya okuma, sonuç yapıları
//
// Kategori 12 "Packer Tespit & Analiz" (95 GitHub deposu) analizlerinden
// türetilmiş birleşik motor. Bkz. docs/ANALYSIS_95_REPOS.md
// ============================================================================
#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <tuple>
#include <algorithm>
#include <chrono>

namespace thanos {

using Bytes = std::vector<uint8_t>;

// ----------------------------------------------------------------------------
// Dosya okuma
// ----------------------------------------------------------------------------
inline bool loadFile(const std::string& path, Bytes& out) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return false; }
    out.resize((size_t)n);
    size_t rd = n ? fread(out.data(), 1, (size_t)n, f) : 0;
    fclose(f);
    return rd == (size_t)n;
}

inline std::string toLower(std::string s) {
    for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32;
    return s;
}

// ----------------------------------------------------------------------------
// Biçim tespiti (Spinel entropy.zig:58-82'den — MIT)
//   \x7FELF → ELF | MZ(+PE) → PE | 0xFEEDFACE.. → Mach-O | 0xCAFEBABE → fat Mach-O
// ----------------------------------------------------------------------------
enum class FileFormat { UNKNOWN, PE32, PE32_PLUS, ELF32, ELF64, MACHO32, MACHO64, MACHO_FAT, MSDOS, COM, OLE, ZIP };

inline FileFormat detectFormat(const Bytes& d) {
    if (d.size() < 4) return FileFormat::UNKNOWN;
    if (d[0] == 0x7F && d[1] == 'E' && d[2] == 'L' && d[3] == 'F') {
        if (d.size() > 4 && d[4] == 1) return FileFormat::ELF32;
        if (d.size() > 4 && d[4] == 2) return FileFormat::ELF64;
        return FileFormat::ELF64;
    }
    if (d[0] == 'M' && d[1] == 'Z') {
        if (d.size() >= 0x40) {
            uint32_t lfanew; memcpy(&lfanew, &d[0x3C], 4);
            if (lfanew + 4 <= d.size() && memcmp(&d[lfanew], "PE\0\0", 4) == 0) {
                uint16_t magic; memcpy(&magic, &d[lfanew + 24], 2);
                return magic == 0x20B ? FileFormat::PE32_PLUS : FileFormat::PE32;
            }
        }
        return FileFormat::MSDOS;
    }
    uint32_t m; memcpy(&m, d.data(), 4);
    if (m == 0xFEEDFACEu || m == 0xCEFAEDFEu) return FileFormat::MACHO32;
    if (m == 0xFEEDFACFu || m == 0xCFFAEDFEu) return FileFormat::MACHO64;
    // AVENGERS_PLUS_HARDCORE düzeltmesi (Spinel sections.zig:406-460): LE-okunan
    // u32, fat32 magic baytları (CA FE BA BE) için 0xBEBAFECA'dır — önceki
    // 0xCAFEBABE karşılaştırması hiçbir zaman eşleşmezdi. fat64: 0xBFBAFECA.
    if (m == 0xBEBAFECAu || m == 0xBFBAFECAu) {
        uint32_t nfat = ((uint32_t(d[4]) << 24) | (uint32_t(d[5]) << 16) | (uint32_t(d[6]) << 8) | d[7]);
        if (nfat > 0 && nfat < 45) return FileFormat::MACHO_FAT; // Java class ayrımı (Spinel)
    }
    if (m == 0xD0CF11E0u) return FileFormat::OLE;       // MSI / OLE (kurulum paketleri)
    if (d[0] == 'P' && d[1] == 'K') return FileFormat::ZIP;
    return FileFormat::UNKNOWN;
}

// ----------------------------------------------------------------------------
// Bölüm/segment bilgisi — üç biçim için ortak soyutlama
// ----------------------------------------------------------------------------
struct SectionInfo {
    std::string name;
    uint64_t vaddr = 0, vsize = 0;     // sanal adres/boyut (ELF sh_addr/sh_size, PE VirtualAddress/VirtualSize)
    uint64_t rawoff = 0, rawsize = 0;  // dosya içi konum/boyut
    uint32_t flags = 0;                // PE: Characteristics | ELF: sh_flags | MachO: flags
    double entropy = -1.0;             // doldurulur (Analiz motoru)
    // PE karakteristikleri
    bool peCode = false, peExec = false, peWrite = false, peRead = false, peUninit = false;
    bool truncated = false;            // raw aralığı dosyayı aşıyor (Spinel "truncated" bayrağı)
};

struct ImportDll { std::string name; std::vector<std::string> funcs; };

struct OverlayInfo { bool present = false; uint64_t offset = 0, size = 0; double entropy = -1.0; };

// ----------------------------------------------------------------------------
// Ayrıştırılmış ikili — tüm motorların okuduğu ortak yapı
// THANOS+ v2: PE başlık anomalileri için ek alanlar (DosX/DIE EnhancedHeuristics,
// binscope koruma bayrakları, PackiD hizalama düzeltmeleri, neoz imphash girdileri)
// ----------------------------------------------------------------------------
struct BinaryInfo {
    std::string path;
    Bytes data;
    FileFormat fmt = FileFormat::UNKNOWN;
    bool is64 = false, isPE = false, isELF = false, isMachO = false, isDotNet = false, isDLL = false;
    std::string arch;                     // x86 / x64 / arm / aarch64 / ...
    uint64_t entryRva = 0;                // PE: AddressOfEntryPoint RVA, ELF: e_entry
    uint64_t entryFileOff = (uint64_t)-1; // EP'nin dosya içi karşılığı (-1: bulunamadı/orphan)
    int entrySection = -1;                // EP'yi içeren bölüm indeksi
    bool entryInSectionTable = false;     // ELF: bölüm tablosu var mı (UPX-ELF'de yoktur)
    std::vector<SectionInfo> sections;
    std::vector<ImportDll> imports;
    size_t totalImports = 0;
    OverlayInfo overlay;
    bool hasRich = false;
    uint32_t richKey = 0;
    std::vector<std::tuple<uint32_t, uint16_t, uint32_t>> richEntries; // (compid, build, count)
    std::string linkerString;
    bool hasTLS = false; size_t tlsCallbacks = 0;
    bool hasDebugDir = false; std::string pdbPath;
    std::vector<std::pair<std::string, std::string>> versionInfo;   // VS_VERSIONINFO dizeleri
    std::string manifest;
    uint32_t timestamp = 0;
    uint16_t subsystem = 0, dllChars = 0;
    std::string error;                    // ayrıştırma hatası (yine de taramaya devam edilir)
    // ELF ek alanları
    std::string elfComment;               // .comment içeriği (GCC/LDC imzaları)
    std::vector<std::string> neededLibs;
    // ---- THANOS+ v2: PE başlık detayları (DosX anomalileri + binscope korumalar) ----
    uint16_t machine = 0;
    uint64_t imageBase = 0;               // ImageBase (0x400000 exe / 0x10000000 dll olağan)
    uint32_t sizeOfImage = 0, sizeOfHeaders = 0, sizeOfCode = 0;
    uint32_t sizeOfInitData = 0, sizeOfUninitData = 0;
    uint32_t sectionAlignment = 0, fileAlignment = 0;
    uint32_t checksum = 0, computedChecksum = 0;
    uint16_t sizeOfOptHeader = 0;
    uint8_t  majorLinker = 0, minorLinker = 0;
    uint32_t baseOfCode = 0;
    bool relocsPresent = false; size_t relocCount = 0;
    bool securityDirPresent = false; uint64_t securityDirOff = 0, securityDirSize = 0;
    bool hasResources = false; size_t rsrcSectionSize = 0;
    size_t duplicateSectionNames = 0;
    size_t emptySectionNames = 0;
    // binscope koruma bayrakları (PE DllCharacteristics)
    bool aslrOn = false, nxOn = false, cfgOn = false, sehOff = false;
    // ELF dinamik
    bool elfExecStack = false;            // PT_GNU_STACK X bayrağı (binscope ExecStack)
    bool elfPIE = false, elfRelro = false, elfStripped = false;
    bool elfHasInterp = false;            // PT_INTERP mevcut (binscope PIE=ET_DYN∧interp)
    std::string elfInterpreter;           // PT_INTERP dizgisi (binscope analyzer.rs:1305)
    bool elfSectionInfoValid = false;    // e_shoff/e_shnum okundu (SSS güvenlik kilidi)
    std::string imphash;                  // Mandiant imphash (neoz rs referansı — fusion.cpp)
    // ---- AVENGERS_PLUS_HARDCORE (95-depo denetimi) yeni alanlar ----
    // neoz/peid-rs binary.rs:170-227 — .NET COR20/CLI başlık detayı
    bool netCor20Present = false;
    std::string netRuntimeVersion;        // "v4.0.30319" (BSJB meta verisinden)
    bool netILOnly = false, net32Bit = false, netStrongName = false, netNativeEP = false;
    // neoz authenticode.rs — b.securityDir* zaten var; Mach-O koruma bayrakları
    bool machoPIE = false, machoNoHeapExec = false, machoAllowStackExec = false;
    std::string machoUuid;                // LC_UUID
    // binscope analyzer.rs:1063 — import parmak izi ("lib!sym" birleşimi SHA-256)
    std::string importFingerprint;
    // MS-DOS EP (packing-box exe/msdos.py:24-43)
    uint64_t msdosEntryOff = (uint64_t)-1;
    bool highEntropyVA = false;           // PE DllCharacteristics 0x0020 (binscope)
};

// ----------------------------------------------------------------------------
// Motor sonuçları
// ----------------------------------------------------------------------------
enum class Verdict { CLEAN, SUSPICIOUS, PACKED, UNKNOWN };
inline const char* verdictStr(Verdict v) {
    switch (v) { case Verdict::CLEAN: return "CLEAN"; case Verdict::SUSPICIOUS: return "SUSPICIOUS";
                 case Verdict::PACKED: return "PACKED"; default: return "UNKNOWN"; }
}

enum class Sev { INFO, LOW, MEDIUM, HIGH, CRITICAL };
inline const char* sevStr(Sev s) {
    switch (s) { case Sev::INFO: return "info"; case Sev::LOW: return "low"; case Sev::MEDIUM: return "medium";
                 case Sev::HIGH: return "high"; default: return "critical"; }
}

struct Finding {
    std::string id;          // "H.PACKER_SECTION", "A.ENTROPY_HIGH" ...
    std::string title;
    std::string detail;
    Sev sev = Sev::INFO;
    std::string family;      // packer ailesi ipucu (varsa)
    std::string source;      // hangi kaynak projeden türetildi ("PyPackerDetect", "pe-anomaly" ...)
};

struct Match {
    std::string name;        // imza/kural adı
    std::string family;
    double confidence = 0.0;
    size_t offset = 0, length = 0;
    std::string detail;
};

// 5 tespit motorundan her biri bunu üretir; Füzyon (O) birleştirir
struct EngineResult {
    char stone = '?';                    // T H A N S (O = füzyonun kendisi)
    std::string key;                     // "signature", "heuristics", "entropy", "metadata", "rules"
    std::string name;                    // "T — Tespit İmzaları (PEiD Master)"
    Verdict verdict = Verdict::UNKNOWN;
    int score = 0;                       // 0-100 motor içi skor
    std::vector<Match> matches;
    std::vector<Finding> findings;
    double ms = 0.0;
};

// ----------------------------------------------------------------------------
// GOD MOD SSS TIER — DEEP list (24 kategori / 62 amiral gemisi depo) madenciliğinden
// türetilmiş en-üst-düzey packer tespit sonucu (sss_engine.cpp)
// ----------------------------------------------------------------------------
struct SssMatch {
    std::string category;   // DEEP kodu: VMP THM ENG CFX EAZ NTR SMA D4 UPX KPE EMU DRX PYC ASR JS JVM A3X KUR WXA IOT DEV OYN SRB
    std::string name;       // "VMProtect 3.x", "ConfuserEx 1.0.0", ...
    std::string version;    // sürüm ayırt etme (mümkünse)
    int confidence = 0;     // 0-100
    std::string evidence;   // eşleşme kanıtı
    std::string source;     // madencilik kaynağı ("NoVmp", "de4dot", "innoextract", ...)
    uint64_t offset = 0;
};

struct SssResult {
    bool ran = false;
    std::vector<SssMatch> matches;
    std::string chain;      // katman zinciri: "PE > .NET > ConfuserEx"
    std::string primary;    // en güçlü tespit adı
    int packedScore = 0;    // 0-100 füzyon katkısı
    size_t categories = 0;  // kapsanan DEEP kategorisi sayısı
};

struct ScanResult {
    std::string path, fileName;
    size_t fileSize = 0;
    std::string sha256;                  // hızlı SHA-256 (fusion.cpp)
    std::string fmt;
    BinaryInfo bin;
    SssResult sss;                       // GOD MOD SSS TIER (Ω motoru)
    EngineResult eSssView;               // Ω motorunun rapor görünümü (fusion doldurur)
    EngineResult eSig, eHeur, eEnt, eMeta, eRules;   // T H A N S
    // THANOS_PLUS_HARDCORE ek motorları
    EngineResult eImpHash;               // T+ — import-hash kimliği (NFD/DosX)
    EngineResult eDosX;                  // H+ — DosX derin sezgisel (DIE .sg)
    int riskScore = 0;                   // O+ — binscope 0-100 risk modeli
    std::string riskBreakdown;
    std::vector<Finding> iocFindings;    // O+ — IOC dizeleri (binscope strings.rs)
    std::vector<Finding> antiFindings;   // O+ — anti-analizi işaretleyicileri (K-atc)
    // Füzyon (O — Soul)
    Verdict verdict = Verdict::UNKNOWN;
    std::string family, familyCandidates;
    int confidence = 0, packedScore = 0;
    std::vector<Finding> allFindings;
    std::string summary;
    double ms = 0.0;
    std::string error;
    struct EntropyReport {               // ileriye dönük alan (A motoru doldurur)
        double fileEntropy = 0, codeEntropy = -1, chi2 = 0, printable = 0, zero = 0;
    } entropy;
};

inline double nowMs() {
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

} // namespace thanos
