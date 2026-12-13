// ============================================================================
//  mcg_hardcore.h — HARDCORE_EAT ölçümünden üretilen teknik tablosu
//  Evren: 178315 repo canlı analiz · mutex 8100 · vm_cpuid 123 ·
//  iat 1447 · hook 3957 · mutex_bypass 19303 · anticheat 19449
//  Her sayı hardcore_report.json/technique_repos alanından gelir (uydurma yok).
// ============================================================================
#pragma once
#include <cstdint>
#include <initializer_list>
#include <utility>

namespace mcg_hard {

struct TechCount { const char* family; long repos; };

// Ölçülmüş aile tablosu (repo sayısına göre azalan — rapor fazında doldurulur)
inline const TechCount kMeasured[] = {
    {"mutex_singleton", 8100},
    {"vm_cpuid_vendor", 123},
    {"iat_patch",       1447},
    {"hook_inline",     3957},
    {"mutex_bypass",    19303},
    {"driver_anticheat",19449},
};

inline long totalRepos() { return 178315; }

// Bir ailenin ölçülen yaygınlığı (0 = evrende görülmedi)
inline long measured(const char* fam) {
    for (auto& t : kMeasured) {
        const char* a = fam, *b = t.family;
        while (*a && *a == *b) { ++a; ++b; }
        if (!*a && !*b) return t.repos;
    }
    return 0;
}

}  // namespace mcg_hard
