// ============================================================================
// PackerFinderGOD — core/evidence.hpp
// KANIT MERKEZLİ MODEL — master prompt §7'nin çekirdek gereksinimi.
// Hiçbir motor "PACKED/CLEAN" kararı vermez; her motor KANIT üretir.
// correlationGroup (Bug K): aynı yapısal bulgunun farklı motorlarda TEKRAR
// sayılmasını engelleyen anahtar. Örn. ".vmp0 bölümü" bulgusu:
//   entropy motoru      → correlationGroup="sec:.vmp0"
//   section-heuristik    → correlationGroup="sec:.vmp0"
//   VMP motoru          → correlationGroup="sec:.vmp0"
// → fusion üç bağımsız kanıt DEĞİL, TEK kanıt grubu sayar.
// ============================================================================
#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include "../core/verdicts.hpp"

namespace pfg {

struct DetectionEvidence {
    // kimlik
    std::string ruleId;        // "VMP-SECTION-001", "SIG-PEID-1234", "TLS-S01" ...
    std::string engine;        // üreten motor: "evren", "sig", "tls", "vmp", "entropy", ...
    std::string family;        // önerilen aile ("VMProtect", "UPX", "" (ailesiz))
    Cat         category = Cat::GENERIC;

    // konum (biliniyorsa)
    uint64_t fileOffset = UINT64_MAX;   // UINT64_MAX = bilinmiyor
    uint64_t rva        = UINT64_MAX;

    // açıklama
    std::string description;   // TR insan-okur bulgu
    std::string pattern;       // eşleşen desen/bölüm adı (varsa)

    // skorlama — KALİBRE EDİLMEMİŞ ham değer; gerçek olasılık İDİASINDA BULUNULMAZ
    double rawScore = 0;       // 0..100 motor-özel özgüllük skoru
    // correlationGroup: aynı kaynaktan gelen kanıtlar aynı grupta birleşir
    std::string correlationGroup;
    // kanıt seviyesi (evren DB'sinden): "K1" kaynak-satır-kanıtlı, "K2" gerçek çıktı, "K3" miras
    std::string provenance;    // "" / "K1" / "K2" / "K3" / "sig-db" / "unverified"
    // negatif kanıt mı? (ör. "reloc VAR → StripFixups KAPALI" gibi çürütme)
    bool negative = false;
};

struct DetectionReport {
    // hedef
    std::string path;
    std::string fileType;       // "PE32+", "ELF64", "ZIP/APK", "Mach-O", "DEX", ...
    std::string architecture;   // "x86", "x64", "arm", ...
    uint64_t    fileSize = 0;

    // nihai karar (fusion üretir)
    Verdict     verdict = Verdict::UNKNOWN;
    std::string primaryFamily;     // en güçlü aile
    std::string primaryCategory;   // catStr(primary)
    std::string primaryDetail;     // kararın özet gerekçesi
    double      confidence = 0;     // 0..100 KALİBRE EDİLMEMİŞ özgüllük (olay olasılığı değil)

    // kanıtlar
    std::vector<DetectionEvidence> evidence;
    std::vector<DetectionEvidence> negativeEvidence;

    // sınırlamalar / bilinmeyenler (dürüst raporlama)
    std::vector<std::string> limitations;

    // ek analizler (JSON'a serileştirilir)
    std::vector<std::pair<std::string, std::string>> notes; // ("tls", "TLS bulundu ...")

    // hata durumu ayrıntısı (verdict == ERROR/UNSUPPORTED iken dolu)
    std::string error;
};

inline void addEvidence(DetectionReport& r, DetectionEvidence e) {
    if (e.negative) r.negativeEvidence.push_back(std::move(e));
    else            r.evidence.push_back(std::move(e));
}

} // namespace pfg
