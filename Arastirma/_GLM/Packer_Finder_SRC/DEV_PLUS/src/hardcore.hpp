// ============================================================================
// THANOS_PLUS_HARDCORE — hardcore.hpp / hardcore.cpp
//
// 95-depo HARDCORE denetiminden çıkan TÜM eksik algoritmaların motoru:
//
//  [T+] ImportHashEngine  — DIE/SpecAbstract (NFD) import-hash kimliği
//       · getStringCustomCRC32 (CRC32C, init 0, final ~) — XBinary::getStringCustomCRC32
//       · hash32/hash64/position-hash üç modeli + 206 çift + 60 Armadillo
//         + 43 NFD + 109 DosX konum-hash kaydı (importhash_tables.inc)
//  [H+] DosXEngine — DIE __GenericHeuristicAnalysis_By_DosX.7.sg port'u:
//       · 227 girişli bölüm-adı sözlüğü (regex + dize; RegexLite)
//       · 11 kaynak-adı + 16 .NET nesne-adı sözlüğü + 9 sahte-bölüm dedektörü
//       · .NET kripto/sıkıştırma sınıfları + RunPE/AssemblyInvoke
//       · SFX (overlay magic + 19 EP deseni) + 34 packer EP deseni
//       · UPX-yaşı yapı kuralı + EP stack-op (x86/ARM/ARM64)
//       · son-bölüm EP + IAT-thunk istisnası + yapısal bölüm kontrolleri
//       · overlay kuralları (Authenticode düşümü) + gömülü PE doğrulayıcı
//         (findEmbeddedPeInRange) + kaynaklarda gömülü PE
//       · şifreli-PE kriptoanalizi (XOR/ADD/SUB anahtar uzunluğu kurtarma)
//       · DRM: Denuvo + SteamStub
//       · Manalyze: Rich sağlama + Rich-import tutarlılığı (FFRI Consideration)
//       · ELF bölüm-tablosu-yok kuralı (Malware-Triage-ELF) + Mach-O __upx
//  [N+] Go pclntab + Rust rustc-hash derleyici kimliği (FLOSS identify.py)
//  [O+] binscope compute_risk_score (0-100) + imphash + IOC dize kazıma
//       + anti-analizi işaretleyicileri (K-atc Antidebug_AntiVM 461 dize)
// ============================================================================
#pragma once
#include "common.hpp"
#include <string>
#include <vector>

namespace thanos {

// ---- T+ : import-hash motoru ------------------------------------------------
class ImportHashEngine {
public:
    EngineResult run(const BinaryInfo& bin);
    static uint32_t crc32cCustom(const char* s, size_t n);   // XBinary::getStringCustomCRC32
    static uint32_t importHash32(const BinaryInfo& bin);      // xpe.cpp:2736
    static uint64_t importHash64(const BinaryInfo& bin);      // xpe.cpp:2718
};

// ---- H+ : DosX derin sezgisel motoru ----------------------------------------
class DosXEngine {
public:
    EngineResult run(const BinaryInfo& bin);
};

// ---- N+ : derleyici kimliği (FLOSS) -----------------------------------------
struct CompilerDetect {
    std::string language;     // "Go" / "Rust"
    std::string version;
    std::string detail;       // pclntab / rustc-hash / işlev-adı fallback
    std::string toolchain;    // ek bilgi
};
CompilerDetect detectGoCompiler(const BinaryInfo& bin);
CompilerDetect detectRustCompiler(const BinaryInfo& bin);

// ---- O+ : risk skoru + IOC + anti-analiz ------------------------------------
struct RiskReport {
    int score = 0;                 // 0-100 (binscope compute_risk_score)
    std::string breakdown;
    std::vector<Finding> iocFindings;       // IOC dizeleri (URL/IP/registry/API)
    std::vector<Finding> antiFindings;      // anti-analizi işaretleyicileri (info)
    std::vector<std::string> cryptoUsed;    // kripto sabit isabetleri (T+ katmanı)
};
RiskReport computeRisk(const BinaryInfo& bin, const std::vector<EngineResult>& engines,
                       const std::vector<Finding>& cryptoFindings);

// ---- yardımcılar (entropy.cpp'e bağlanan HARDCORE uzantıları) ---------------
// DosX calculateStructuredDataEntropy — ≥4MB aralıklar için Shannon-içbükeylik
// sınırlarıyla örnekleme: tam taramayı atlar yalnızca bant dışındaysa
double structuredDataEntropy(const uint8_t* d, size_t off, size_t size, size_t fileSize,
                             double* measuredSizeOut = nullptr);

// DosX scanBufferForEncryptedPe — XOR/ADD/SUB şifreli gömülü PE bulucu.
// Dönüş: "" yok, aksi halde "XOR-XNOR" / "ADD-SUB" / "SUB-REV" + aday ofset.
std::string scanForEncryptedPe(const uint8_t* d, size_t n, size_t* hitOffset = nullptr);

// DosX findEmbeddedPeInRange — doğrulanmış gömülü PE ofseti (-1: yok)
int64_t findEmbeddedPeInRange(const uint8_t* d, size_t n, uint64_t rangeOff,
                              uint64_t rangeSize, uint64_t searchSize);

// PE kaynak adı yürüyüşü (DosX resource sözlüğü için)
std::vector<std::string> peResourceNames(const BinaryInfo& bin, size_t maxCount = 256);

} // namespace thanos
