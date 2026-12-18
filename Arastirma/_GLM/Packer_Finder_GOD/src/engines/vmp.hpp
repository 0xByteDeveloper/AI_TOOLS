// ============================================================================
// PackerFinderGOD — engines/vmp.hpp
// VMProtect uzman motoru — MVP_GOD_SSS_TIER_PACKER_FINDER vmpdet5'inin
// KANIT-ÜRETİCİ yeniden yazımı (TUI kodu değil, motor).
//
// DÜZELTİLEN HATALAR (denetim maddeleri):
//  [A] PE ayrıştırma artık pedetect::PeFile (sınırlar-önce) — burada ESNA
//      ham bellek erişimi yoktur; vmpdet5'in `e + 24 > n` taşması bu motorda
//      yaşayamaz çünkü motor ham bayt erişimi yapmaz.
//  [E] Import iskeleti analizi PeFile'ın is64?8:4 DOĞRU genişlikli okumasından
//      gelir (vmpdet5 8 sabit okuyordu → PE32'de import sayıları yanlıştı).
//  [G] "VMProtect DEGIL" kesin olumsuz kararı KALDIRILDI: motor yalnız kanıt
//      üretir; karar fusion'undadır ve hata/bilinmeyen ayrı tutulur.
//
// KORUNAN DEĞER (vmpdet5 GOD STATE):
//  - 4 aile kapısı (T32E/T32D/T64E/T64D) + 310 profilli CİPA (detektor_db5.h,
//    kullanıcının GERÇEK Test_32/64 exe+dll corpusundan, K2 kanıt seviyesi)
//  - standart-olmayan bölüm profilleri + sınıf sistemi (PURE/BIG1/SEC3...)
//  - katman analizi (çift .vmp0 = double-protect), UPX-dış katman
//  - UPX kuyruk araması (kod/gömülü sabitlerin FP'sini önleyen bölge kısıtı)
//  - vmpdet5 PACKER_TABLO diğer aileler (Themida/Enigma/ASPack/... bölge-kısıtlı)
// ============================================================================
#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include "../core/evidence.hpp"
#include "../core/verdicts.hpp"

namespace pedetect { struct PeInfo; }

namespace pfg { namespace vmp {

struct VmpResult {
    bool hasVmpSections = false;
    std::string vmpSections;          // ".vmp0,.vmp1"
    int family = -1;                   // 0=T32E 1=T32D 2=T64E 3=T64D
    std::string familyName;            // "32-bit EXE (i386)"
    std::string chipVersion;           // "Ultimate 3.9.4" (cipa eşleşmesi, boş=yok)
    std::string chipEdition;
    std::string chipBuildType;         // "Pack"/"HEPSI"/"Move_Ultra"...
    double chipExact = false;          // birebir boyut eşleşmesi
    bool layered = false;              // çift .vmp0 (double-protect)
    std::vector<DetectionEvidence> evidence;
};

// PeInfo üzerinden VMProtect odaklı kanıt üretimi.
VmpResult analyze(const pedetect::PeInfo& pe, const std::vector<uint8_t>& data);

// Diğer aileler: vmpdet5 PACKER_TABLO portu (bölge-kısıtlı dizgi araması).
// UPX dahil; NSIS/Inno "installer" kategorisiyle, VMProtect kaynak işaretleri
// "motor kanıtı değil" notuyla döner.
std::vector<DetectionEvidence> packerTableScan(const pedetect::PeInfo& pe,
                                               const std::vector<uint8_t>& data);

}} // namespace pfg::vmp
