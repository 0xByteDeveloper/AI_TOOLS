// ============================================================================
// PackerFinderGOD — fusion/fusion.hpp + .cpp
// KANIT BİRLEŞTİRME + KARAR MOTORU.
//
// [K] DÜZELTME (DEV_PLUS fusion.cpp `min(99, score + agree*5)` şişirmesi):
//   Aynı yapısal bulgunun (ör. .vmp0 bölümü) entropy/section/sss/rule
//   motorlarında TEKRAR puanlanması yasaktır: kanıtlar correlationGroup'a
//   göre gruplanır, her gruptan EN YÜKSEK ham skor bir kez sayılır.
//   "agree*5" tarzı bağımsızlık varsayımı kaldırıldı.
// [G] KARAR DURUMLARI: DETECTED/PROBABLE/SUSPICIOUS/NOT_DETECTED/UNKNOWN/
//   ERROR/UNSUPPORTED — hata asla tespitsizlik sayılmaz.
// [kalibrasyon] confidence = özgüllük skoru (0..100). GERÇEK OLGASILIK
//   iddiası taşımaz; kalibrasyon ROADMAP'te gerçek corpus ile yapılacak.
// ============================================================================
#pragma once
#include <string>
#include <vector>
#include <map>
#include "../core/evidence.hpp"

namespace pfg {

struct FusionDecision {
    Verdict verdict = Verdict::UNKNOWN;
    std::string primaryFamily;
    std::string primaryCategory;    // "protector"/"packer"/...
    std::string primaryDetail;
    double confidence = 0;           // özgüllük skoru — olasılık DEĞİL
    std::vector<std::string> reasons;
};

FusionDecision fuse(DetectionReport& rep);

} // namespace pfg
