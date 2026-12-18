// ============================================================================
// PackerFinderGOD — fusion/fusion.cpp
// ============================================================================
#include "fusion/fusion.hpp"
#include <algorithm>

namespace pfg {

FusionDecision fuse(DetectionReport& rep) {
    FusionDecision d;

    // ---- [K] korelasyon gruplama: aynı gruptan yalnız EN İYİ kanıt ----------
    std::map<std::string, const DetectionEvidence*> best;
    for (const auto& e : rep.evidence) {
        if (e.negative) continue;
        std::string key = e.correlationGroup.empty() ? e.ruleId : e.correlationGroup;
        auto it = best.find(key);
        if (it == best.end() || it->second->rawScore < e.rawScore) best[key] = &e;
    }

    // ---- kategori aile puanları (bağımsız gruplar üzerinden) ----------------
    struct FamAgg { double score = 0; int groups = 0; const DetectionEvidence* top = nullptr; };
    std::map<std::string, FamAgg> fam;       // aile → toplam
    std::map<Cat, double> catScore;          // kategori → en iyi grup puanı toplamı
    double genericScore = 0;
    int positiveGroups = 0;

    for (auto& [key, e] : best) {
        positiveGroups++;
        // [PFGOD-K] BAĞLAM KATEGORİLERİ (compiler/format/tls) AİLE iddiası
        // ÜRETMEZ: "Delphi %100" gibi birincil aile raporları engellenir.
        // Bunlar bilgi notudur; packer/protector puanlamasına girmez.
        if (e->category == Cat::COMPILER || e->category == Cat::FORMAT ||
            e->category == Cat::TLS) {
            catScore[e->category] += e->rawScore;
            continue;
        }
        FamAgg& fa = fam[e->family.empty() ? std::string("(ailesiz)") : e->family];
        fa.score += e->rawScore;
        fa.groups++;
        if (!fa.top || fa.top->rawScore < e->rawScore) fa.top = e;
        if (e->category == Cat::GENERIC) genericScore += e->rawScore;
        else catScore[e->category] += e->rawScore;
    }

    // ---- negatif kanıt dengesi ----------------------------------------------
    double negTotal = 0;
    for (const auto& e : rep.negativeEvidence) negTotal += e.rawScore;

    // ---- ana aile seçimi ----------------------------------------------------
    const DetectionEvidence* primary = nullptr;
    double primaryScore = 0;
    for (auto& [name, fa] : fam) {
        if (name == "(ailesiz)") continue;
        double w = fa.score;
        if (primary == nullptr || w > primaryScore) { primary = fa.top; primaryScore = w; }
    }

    // ---- karar [G] ------------------------------------------------------------
    bool hasError = (rep.verdict == Verdict::ERROR || rep.verdict == Verdict::UNSUPPORTED);
    if (hasError) {
        d.verdict = rep.verdict;   // hata/biçim ayrımı fusion'dan ÖNCE konur, korunur
        d.primaryDetail = rep.error;
        return d;
    }

    double strong = 0;   // aile taşıyan (packer/protector/obfuscator/crypter) grup toplamı
    for (auto& [c, s] : catScore)
        if (c == Cat::PACKER || c == Cat::PROTECTOR || c == Cat::OBFUSCATOR || c == Cat::CRYPTER)
            strong = std::max(strong, s);

    // [PFGOD-J] ÇAPRAZ DOĞRULAMA: DETECTED için aile kanıtının >=2 BAĞIMSIZ
    // motordan gelmesi gerekir. Tek bir motorun (ör. yalnız sig-DB) tam skorlu
    // imzası en fazla PROBABLE üretir — tek kaynaklı PEiD imzaları temiz
    // dosyalarda da tam skor üretebildiği için (canlı ölçümle kanıtlandı).
    // [DZ-FUSION] "BAĞIMSIZ" artık yalnız motor ADI değil; iki kanıt şunlardan
    // herhangi birini paylaşıyorsa aynı kaynak sayılır ve çapraz doğrulamaya
    // ikinci kez GİRMEZ: (a) correlationGroup — aynı altta yatan gözlem,
    // (b) provenance — aynı kanıt zinciri/DB (ör. ikisi de "sig-db"),
    // (c) engine adı. Önceki kod yalnız (c)'yi kontrol ediyordu → aynı DB'den
    // iki motor tam skor verince yanlış "kesin" kararı üretiyordu.
    int primaryEngines = 0;
    {
        std::vector<const DetectionEvidence*> indep;
        for (const auto& e2 : rep.evidence) {
            if (e2.negative || e2.family.empty()) continue;
            if (e2.family != (primary ? primary->family : "")) continue;
            if (e2.category == Cat::COMPILER || e2.category == Cat::FORMAT || e2.category == Cat::TLS)
                continue;
            bool dup = false;
            for (const auto* a : indep) {
                if (a->engine == e2.engine) { dup = true; break; }
                if (!a->correlationGroup.empty() && a->correlationGroup == e2.correlationGroup) { dup = true; break; }
                if (!a->provenance.empty() && a->provenance == e2.provenance) { dup = true; break; }
            }
            if (!dup) indep.push_back(&e2);
        }
        primaryEngines = (int)indep.size();
    }
    if (primary && primaryScore >= 90 && strong >= 90 && primaryEngines >= 2) {
        d.verdict = Verdict::DETECTED;
        d.primaryFamily = primary->family;
        d.primaryCategory = catStr(primary->category);
        d.confidence = std::min(100.0, std::min(100.0, primaryScore) + std::min(8.0, (double)positiveGroups * 2));
        d.reasons.push_back("kesin kanit + capraz dogrulama (" + std::to_string(primaryEngines) +
                           " bagimsiz motor): " + primary->ruleId + " (" + primary->engine + ")");
    } else if (primary && primaryScore >= 90 && primaryEngines == 1) {
        d.verdict = Verdict::PROBABLE;
        d.primaryFamily = primary->family;
        d.primaryCategory = catStr(primary->category);
        d.confidence = std::min(100.0, primaryScore);
        d.reasons.push_back("tek-motor kaynagi: capraz dogrulama YOK (sadece " + primary->engine + ")");
    } else if (primary && primaryScore >= 75) {
        d.verdict = Verdict::PROBABLE;
        d.primaryFamily = primary->family;
        d.primaryCategory = catStr(primary->category);
        d.confidence = std::min(100.0, primaryScore);
        d.reasons.push_back("guclu kanit: " + primary->ruleId + " (tek basina kesin degil)");
    } else if (primaryScore >= 55 || genericScore >= 110) {
        d.verdict = Verdict::SUSPICIOUS;
        d.primaryFamily = primary ? primary->family : "";
        d.primaryCategory = primary ? catStr(primary->category) : catStr(Cat::GENERIC);
        // suphe kararinin kendisi belirsiz tasir: ozgulluk tavanı 70 (100 DEGIL)
        d.confidence = std::min(70.0, std::max(primaryScore, genericScore));
        d.reasons.push_back("yalnizca yapisal/sezgisel bulgular — aile atfi zayif");
    } else if (positiveGroups == 0) {
        // analiz TAMAMLANDI, kanıt yok → gerçek negatif (hata DEĞİL)
        d.verdict = Verdict::NOT_DETECTED;
        d.confidence = 0;
        d.reasons.push_back("tum motorlar calisti; bilinen packer/protector kaniti yok");
        if (negTotal > 0) d.reasons.push_back("negatif kanitlar da destekliyor (standart yapi)");
    } else {
        d.verdict = Verdict::UNKNOWN;
        d.confidence = std::min(50.0, std::max(primaryScore, genericScore));
        d.reasons.push_back("kanitlar zayif/celiskili — karar verilemedi");
    }

    // negatif denge kararı düşürebilir (ama asla POSITIVE'a çevirmez)
    if (d.verdict == Verdict::SUSPICIOUS && negTotal >= 60) {
        d.verdict = Verdict::UNKNOWN;
        d.reasons.push_back("negatif kanitlar sezgisel bulguyu dengeledi");
    }
    if (primary) d.primaryDetail = primary->description;
    return d;
}

} // namespace pfg
