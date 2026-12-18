// ============================================================================
// PackerFinderGOD v1.1.0 — engines/parr_run.cpp  [PARITY RESTORATION KÖPRÜSÜ]
// 13 parr motorunun çıktısını pfg::DetectionEvidence'ye çevirir.
// İLKELER:
//  * Kanıt merkezlilik: motorlar yalnız KANIT üretir; karar fusion'dadır.
//  * [DZ-FUSION] uyumu: tüm parr kanıtları provenance="K3" (miras bankası) →
//    aynı kaynaktan gelen motorlar birbirini ÇAPRAZ DOĞRULAYAMAZ; v1.0.0
//    motorlarından (evren/sig/vmp, farklı provenance) gelen bağımsız kanıtla
//    doğrulanabilir.
//  * correlationGroup semantik gruplama: aynı aile/gözlem farklı parr
//    motorlarında tekrar sayılmaz.
// ============================================================================
#include "parr_run.hpp"
#include "scanner.hpp"
#include "../core/evidence.hpp"
#include "../core/util.hpp"
#include "../parr/engines.hpp"
#include "../parr/parse.hpp"
#include "../parr/up_formats.hpp"
#include <algorithm>
#include <map>
#include <set>
#include <cstdio>

namespace pfg {

using parr::Sev;

// ---- yardımcılar ------------------------------------------------------------
Cat catFromName(const std::string& fam);   // scanner.cpp tanımı

static std::string toHexL(uint64_t v) {
    char b[32];
    snprintf(b, sizeof b, "%llx", (unsigned long long)v);
    return b;
}

static std::string parrToLower(std::string s) {
    for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32;
    return s;
}

// "VMProtect 3.x" → "VMProtect"; "ConfuserEx 1.0.0" → "ConfuserEx"
static std::string famNorm(const std::string& name) {
    size_t cut = name.size();
    for (size_t i = 0; i < name.size(); ++i) {
        char c = name[i];
        if (c == ' ' && i + 1 < name.size() && name[i+1] >= '0' && name[i+1] <= '9') { cut = i; break; }
        if (c == ' ' && i + 2 < name.size() && name[i+1] == 'v' && name[i+2] >= '0' && name[i+2] <= '9') { cut = i; break; }
    }
    std::string r = name.substr(0, cut);
    while (!r.empty() && (r.back() == ' ' || r.back() == '(')) r.pop_back();
    return r;
}

// DEEP kategorisi → pfg kategorisi
static Cat catFromDeep(const std::string& c) {
    if (c == "VMP" || c == "THM" || c == "ENG" || c == "KPE" || c == "DRX") return Cat::PROTECTOR;
    if (c == "CFX" || c == "EAZ" || c == "NTR" || c == "SMA" || c == "D4") return Cat::OBFUSCATOR;
    if (c == "UPX" || c == "EMU" || c == "PYC" || c == "A3X" || c == "SRB") return Cat::PACKER;
    if (c == "KUR") return Cat::INSTALLER;
    return Cat::FORMAT;   // ASR/JS/JVM/WXA/OYN/DEV/IOT/...
}

static int sevScore(Sev s) {
    switch (s) {
        case Sev::CRITICAL: return 95;
        case Sev::HIGH:     return 85;
        case Sev::MEDIUM:   return 55;
        case Sev::LOW:      return 30;
        default:            return 10;
    }
}

// bölüm entropisi doldur (dosx şifreli-PE/heur .rsrc kuralları buna bakar)
static void fillEntropies(parr::BinaryInfo& bin) {
    for (auto& s : bin.sections) {
        if (!s.rawsize) continue;
        double ms = 0;
        s.entropy = parr::structuredDataEntropy(bin.data.data(), s.rawoff,
                                                std::min<uint64_t>(s.rawsize, 4u << 20),
                                                bin.data.size(), &ms);
    }
}

std::vector<std::string> parrPlanLines(const std::vector<std::string>& families) {
    std::vector<std::string> out;
    parr::PlanOut po = parr::planBuild(families);
    for (const auto& f : po.families) {
        out.push_back("plan: " + f.key + " (" + f.plantype + ") — " +
                      std::to_string(f.stages.size()) + " asama");
        if (!f.warn.empty()) out.push_back("  UYARI: " + f.warn);
        for (const auto& st : f.stages)
            out.push_back("  " + st.id + " " + st.title + " → " + st.action);
        for (const auto& t : po.tools)
            out.push_back("  arac: " + t.name + " (" + t.role + ")");
        break;   // ana aile grafi yeter; ek aileler not edilir
    }
    for (size_t i = 1; i < po.families.size(); ++i)
        out.push_back("plan (ek aile): " + po.families[i].key);
    if (po.families.empty()) out.push_back("plan: " + po.notes);
    return out;
}

// ---- ana köprü --------------------------------------------------------------
void runParrEngines(DetectionReport& rep, const uint8_t* d, size_t n,
                    const ScanOptions& opt) {
    (void)opt;
    if (n < 16) return;

    parr::Bytes bytes(d, d + n);
    parr::BinaryInfo bin;
    parr::parseBinary(rep.path, bytes, bin);
    fillEntropies(bin);

    std::set<std::string> detectedFamilies;

    auto pushSss = [&](const char* engine, const parr::SssResult& r) {
        int idx = 0;
        for (const auto& m : r.matches) {
            DetectionEvidence e;
            e.ruleId = "PARR-" + std::string(engine) + "-" + std::to_string(++idx);
            e.engine = engine;
            e.family = famNorm(m.name);
            e.category = catFromDeep(m.category);
            e.description = m.name + (m.version.empty() ? "" : (" v" + m.version)) +
                            " — " + m.evidence + " [kaynak: " + m.source + "]";
            e.rawScore = m.confidence;
            e.correlationGroup = "parr:" + parrToLower(e.family.empty() ? m.category : e.family);
            e.provenance = "K3";
            e.fileOffset = m.offset;
            rep.evidence.push_back(e);
            if (!e.family.empty()) detectedFamilies.insert(e.family);
            if (idx >= 24) break;   // kanıt bütçesi
        }
    };

    auto pushFindings = [&](const char* engine, const std::vector<parr::Finding>& fs) {
        int idx = 0;
        for (const auto& f : fs) {
            DetectionEvidence e;
            e.ruleId = "PARR-" + std::string(engine) + "-" + std::to_string(++idx);
            e.engine = engine;
            e.family = famNorm(f.family);
            e.category = f.family.empty() ? Cat::GENERIC : catFromName(f.family);
            e.description = f.title + ": " + f.detail + " [kaynak: " + f.source + "]";
            e.rawScore = sevScore(f.sev);
            e.correlationGroup = e.family.empty()
                ? ("parr:" + std::string(engine) + ":" + f.id)
                : ("parr:" + parrToLower(e.family));
            e.provenance = "K3";
            rep.evidence.push_back(e);
            if (!e.family.empty()) detectedFamilies.insert(e.family);
            if (idx >= 24) break;
        }
    };

    // ---- [5] sss (protector) + [6] sssf (format/kurulum)
    parr::SssResult rs = parr::sssRun(bin);
    if (rs.ran) pushSss("sss", rs);
    parr::SssResult rf = parr::sssfRun(bin);
    if (rf.ran) pushSss("sssf", rf);

    // ---- [4] dosx
    parr::EngineResult rdx = parr::dosxAnalyze(bin);
    pushFindings("dosx", rdx.findings);

    // ---- [7] heur
    parr::EngineResult rh = parr::heurAnalyze(bin);
    pushFindings("heur", rh.findings);

    // ---- [10] forensics
    parr::ForensicsOut fo = parr::forensicsRun(bin);
    pushFindings("forensics", fo.findings);

    // ---- [2] imphash
    parr::ImpHashOut ri = parr::imphashAnalyze(bin);
    if (bin.isPE && !bin.imports.empty()) {
        char buf[96];
        snprintf(buf, sizeof buf, "import-hash: h64=%llx h32=%08x",
                 (unsigned long long)ri.h64, ri.h32);
        rep.notes.push_back({"imphash", buf});
        pushFindings("imphash", ri.result.findings);
    }

    // ---- [1] rich (compid kimliği) — COMPILER bağlamı, aile iddiası YOK
    parr::RichOut rr = parr::richAnalyze(bin);
    if (rr.hasRich) {
        rep.notes.push_back({"rich", rr.buildLine});
        DetectionEvidence e;
        e.ruleId = "PARR-RICH-001";
        e.engine = "rich";
        e.category = Cat::COMPILER;
        e.description = "Rich header: " + std::to_string(rr.entries) +
                        " girişi, anahtar 0x" + toHexL(rr.key) +
                        (rr.toolset.empty() ? "" : (", en sık: " + rr.toolset));
        e.rawScore = 25;
        e.correlationGroup = "compiler:rich";      // v1.0.0 compiler grubuyla birleşir
        e.provenance = "K3";
        rep.evidence.push_back(e);
    }

    // ---- [8] auth (YAPISAL analiz — doğrulama iddiası yok)
    parr::AuthenticodeInfo ac = parr::authAnalyze(bin);
    if (ac.present) {
        std::string det = ac.parsed
            ? ("imzalayan: " + (ac.signerCN.empty() ? ac.signerO : ac.signerCN) +
               " | veren: " + ac.issuerCN + " | seri: " + ac.serialHex.substr(0, 24) +
               " | " + ac.notBefore + " → " + ac.notAfter)
            : ("yapı çözülemedi: " + ac.parseError);
        rep.notes.push_back({"authenticode",
            "imza mevcut (" + std::to_string((unsigned)ac.rawSize) + " bayt) — " + det +
            " — NOT: YAPISAL analizdir; kripografik doğrulama yapılmaz"});
    }

    // ---- [9] floss (Go/Rust derleyici göstergeleri + kod çözücü adayları)
    {
        parr::CompilerDetect g = parr::flossDetectGo(bin);
        if (!g.language.empty()) {
            DetectionEvidence e;
            e.ruleId = "PARR-FLOSS-GO";
            e.engine = "floss";
            e.family = "Go";
            e.category = Cat::COMPILER;
            e.description = "Go " + g.version + " (" + g.detail + ")";
            e.rawScore = 35;
            e.correlationGroup = "compiler:go";
            e.provenance = "K3";
            rep.evidence.push_back(e);
        }
        parr::CompilerDetect ru = parr::flossDetectRust(bin);
        if (!ru.language.empty()) {
            DetectionEvidence e;
            e.ruleId = "PARR-FLOSS-RUST";
            e.engine = "floss";
            e.family = "Rust";
            e.category = Cat::COMPILER;
            e.description = "Rust " + ru.version + " (" + ru.detail + ")";
            e.rawScore = 35;
            e.correlationGroup = "compiler:rust";
            e.provenance = "K3";
            rep.evidence.push_back(e);
        }
        auto cands = parr::flossDecoderCandidates(bin);
        if (!cands.empty() && cands[0].score >= 0.5)
            rep.notes.push_back({"floss",
                "kod cozucu aday penceresi @0x" + toHexL((uint64_t)cands[0].offset) +
                " skor " + std::to_string(cands[0].score).substr(0, 4) +
                " (nzxor=" + std::to_string(cands[0].nzxor) + ")"});
        auto gss = parr::flossGoStackStrings(bin);
        if (gss.size() >= 3)
            rep.notes.push_back({"floss", std::to_string(gss.size()) + " Go stack-string deseni"});
    }

    // ---- [3] malfam (yalnız --deep: tam-dosya dizi taraması)
    if (opt.deep && n > 64 && n < 512u * 1024 * 1024) {
        auto hits = parr::malfamScan(d, n, 3, 6);
        for (const auto& h : hits) {
            DetectionEvidence e;
            e.ruleId = "PARR-MALFAM-" + parrToLower(h.family).substr(0, 24);
            e.engine = "malfam";
            e.family = h.family;
            e.category = Cat::GENERIC;
            e.description = "kötücül aile göstergeleri: " + h.family + " (" +
                            std::to_string(h.hits) + "+ dizgi eşleşmesi; DIE malware_analisys.yar)";
            e.rawScore = 85;
            e.correlationGroup = "parr:malfam:" + parrToLower(h.family);
            e.provenance = "K3";
            rep.evidence.push_back(e);
        }
    }

    // ---- plan notu (tespit edilen aileler için unpack grafi)
    if (!detectedFamilies.empty()) {
        for (const auto& ln : parrPlanLines({detectedFamilies.begin(), detectedFamilies.end()}))
            rep.notes.push_back({"unpack-plan", ln});
    }
}

} // namespace pfg
