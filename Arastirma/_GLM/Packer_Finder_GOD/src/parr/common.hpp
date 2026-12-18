// ============================================================================
// PackerFinderGOD v1.1.0 — parr/common.hpp  [PARITY RESTORATION]
// DEV_PLUS (Packer_Finder_SRC) common.hpp'in geri-kazandırma portu: motorların
// ortak BinaryInfo/SssMatch/SssResult tipleri. Alan adları birebir korunur
// (DEV_PLUS motor kodu bunlara erişir); yalnız KULLANILMAYAN sonuç
// yapıları (ScanResult/EngineResult) v1.0.0 kanıt modeli nedeniyle çıkarıldı.
// Kaynak lisans notları: PE-Informer MIT, DIE GPL-2.0, Spinel MIT (bkz. docs).
// ============================================================================
#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <string>
#include <vector>
#include <memory>
#include <tuple>
#include <algorithm>
#include <chrono>

namespace parr {

using Bytes = std::vector<uint8_t>;

inline std::string toLower(std::string s) {
    for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32;
    return s;
}

// ----------------------------------------------------------------------------
// Biçim tespiti (Spinel entropy.zig:58-82 — MIT; fat-magic bayt-sırası düzeltmesi
// AVENGERS_PLUS_HARDCORE: 0xBEBAFECA)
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
    // fat magic baytları (CA FE BA BE) LE-okunan u32 olarak 0xBEBAFECA'dır
    if (m == 0xBEBAFECAu || m == 0xBFBAFECAu) {
        uint32_t nfat = ((uint32_t(d[4]) << 24) | (uint32_t(d[5]) << 16) | (uint32_t(d[6]) << 8) | d[7]);
        if (nfat > 0 && nfat < 45) return FileFormat::MACHO_FAT;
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
    uint64_t vaddr = 0, vsize = 0;     // sanal adres/boyut
    uint64_t rawoff = 0, rawsize = 0;  // dosya içi konum/boyut
    uint32_t flags = 0;                 // PE: Characteristics | ELF: sh_flags | MachO: flags
    double entropy = -1.0;              // doldurulur (analiz katmanı)
    bool peCode = false, peExec = false, peWrite = false, peRead = false, peUninit = false;
    bool truncated = false;             // raw aralığı dosyayı aşıyor (Spinel "truncated")
};

struct ImportDll { std::string name; std::vector<std::string> funcs; };

struct OverlayInfo { bool present = false; uint64_t offset = 0, size = 0; double entropy = -1.0; };

// ----------------------------------------------------------------------------
// Ayrıştırılmış ikili — tüm parr motorlarının okuduğu ortak yapı (DEV_PLUS portu)
// ----------------------------------------------------------------------------
struct BinaryInfo {
    std::string path;
    Bytes data;
    FileFormat fmt = FileFormat::UNKNOWN;
    bool is64 = false, isPE = false, isELF = false, isMachO = false, isDotNet = false, isDLL = false;
    std::string arch;
    uint64_t entryRva = 0;
    uint64_t entryFileOff = (uint64_t)-1;
    int entrySection = -1;
    bool entryInSectionTable = false;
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
    std::vector<std::pair<std::string, std::string>> versionInfo;
    std::string manifest;
    uint32_t timestamp = 0;
    uint16_t subsystem = 0, dllChars = 0;
    std::string error;
    std::string elfComment;
    std::vector<std::string> neededLibs;
    // ---- PE başlık detayları (DosX anomalileri + binscope korumaları) ----
    uint16_t machine = 0;
    uint64_t imageBase = 0;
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
    bool aslrOn = false, nxOn = false, cfgOn = false, sehOff = false;
    // ELF dinamik
    bool elfExecStack = false;
    bool elfPIE = false, elfRelro = false, elfStripped = false;
    bool elfHasInterp = false;
    std::string elfInterpreter;
    bool elfSectionInfoValid = false;
    std::string imphash;
    // .NET COR20/CLI başlık detayı
    bool netCor20Present = false;
    std::string netRuntimeVersion;
    bool netILOnly = false, net32Bit = false, netStrongName = false, netNativeEP = false;
    // Mach-O
    bool machoPIE = false, machoNoHeapExec = false, machoAllowStackExec = false;
    std::string machoUuid;
    std::string importFingerprint;
    uint64_t msdosEntryOff = (uint64_t)-1;
    bool highEntropyVA = false;
};

// ----------------------------------------------------------------------------
// Seviye + bulgu (heur/forensics/auth motorlarının çıktısı)
// ----------------------------------------------------------------------------
enum class Sev { INFO, LOW, MEDIUM, HIGH, CRITICAL };
inline const char* sevStr(Sev s) {
    switch (s) { case Sev::INFO: return "info"; case Sev::LOW: return "low"; case Sev::MEDIUM: return "medium";
                 case Sev::HIGH: return "high"; default: return "critical"; }
}

struct Finding {
    std::string id;
    std::string title;
    std::string detail;
    Sev sev = Sev::INFO;
    std::string family;
    std::string source;
};

// ----------------------------------------------------------------------------
// Motor sonuçları (DEV_PLUS EngineResult modeli — köprü katmanı bunları
// pfg::DetectionEvidence'ye çevirir)
// ----------------------------------------------------------------------------
enum class Verdict { CLEAN, SUSPICIOUS, PACKED, UNKNOWN };
inline const char* verdictStr(Verdict v) {
    switch (v) { case Verdict::CLEAN: return "CLEAN"; case Verdict::SUSPICIOUS: return "SUSPICIOUS";
                 case Verdict::PACKED: return "PACKED"; default: return "UNKNOWN"; }
}

struct Match {
    std::string name;
    std::string family;
    double confidence = 0.0;
    size_t offset = 0, length = 0;
    std::string detail;
};

struct EngineResult {
    char stone = '?';                    // T H A N S (O = füzyonun kendisi)
    std::string key;                     // "importhash", "dosx", ...
    std::string name;                    // "T+ — Import-Hash Kimliği (NFD/DosX)"
    Verdict verdict = Verdict::UNKNOWN;
    int score = 0;                       // 0-100 motor içi skor
    std::vector<Match> matches;
    std::vector<Finding> findings;
    double ms = 0.0;
};

// ----------------------------------------------------------------------------
// SSS eşleşme/sonuç (sss_engine.cpp portlarının çıktısı)
// ----------------------------------------------------------------------------
struct SssMatch {
    std::string category;   // DEEP kodu: VMP THM ENG CFX EAZ NTR SMA D4 UPX KPE EMU DRX PYC ASR JS JVM A3X KUR WXA IOT DEV OYN SRB
    std::string name;
    std::string version;
    int confidence = 0;
    std::string evidence;
    std::string source;
    uint64_t offset = 0;
};

struct SssResult {
    bool ran = false;
    std::vector<SssMatch> matches;
    std::string chain;
    std::string primary;
    int packedScore = 0;
    size_t categories = 0;
};

inline double nowMs() {
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

} // namespace parr
