// ============================================================================
// PackerFinderGOD v1.1.0 — parr/plan.cpp  [PARITY RESTORATION — motor 11/13]
// Unpack plan grafı + araç envanteri: DEEP FULL-SWEEP hasadından üretilmiş
// knowledge/unpack_graphs.inc + tool_inventory.inc tabloları. Her aşamanın
// SATIR KANITI (repo:dosya:satır) gerçek hasat kaydından gelir.
// ============================================================================
#include "engines.hpp"
#include <cstring>
#include <vector>
#include <string>

#include "tables/unpack_graphs.inc"
#include "tables/tool_inventory.inc"


namespace parr {

// aile-adı → graf anahtarı eşleşmesi (önek/alt dize, büyük-küçük duyarsız)
static bool famMatch(const std::string& detected, const char* key) {
    if (!key) return false;
    std::string d = toLower(detected), k = toLower(key);
    if (d == k) return true;
    // "VMProtect 3.x" → "VMProtect"; "de4dot .NET"; "Kurulum" ("Inno Setup" vs.)
    if (k == "devirt vm") return d.find("devirt") != std::string::npos ||
                                  d.find("novmp") != std::string::npos;
    if (k == "emülatör" || k == "emulatör") return d.find("emu") != std::string::npos;
    if (k == "android") return d.find("jiagu") != std::string::npos ||
                                d.find("bangcle") != std::string::npos ||
                                d.find("ijiami") != std::string::npos ||
                                d.find("legu") != std::string::npos;
    if (k == "kurulum") return d.find("inno") != std::string::npos ||
                                d.find("nsis") != std::string::npos ||
                                d.find("installshield") != std::string::npos ||
                                d.find("msi") != std::string::npos;
    if (k == "wxapkg") return d.find("wxapkg") != std::string::npos ||
                               d.find("wechat") != std::string::npos;
    if (k == "firmware iot") return d.find("trx") != std::string::npos ||
                                     d.find("uimage") != std::string::npos;
    if (k == "pyinstaller") return d.find("pyinstaller") != std::string::npos;
    if (k == "javascript") return d.find("javascript") != std::string::npos ||
                                   d.find("obfuscator.io") != std::string::npos;
    if (k == "upx") return d.find("upx") != std::string::npos;
    if (k == "themida") return d.find("themida") != std::string::npos ||
                                d.find("winlicen") != std::string::npos;
    if (k == "enigma") return d.find("enigma") != std::string::npos;
    if (k == "confuserex") return d.find("confuser") != std::string::npos ||
                                   d.find("cfx") != std::string::npos;
    // genel önek kuralı: tespit adı graf anahtarını içerir
    return d.find(k) != std::string::npos;
}

size_t planGraphCount() { return (size_t)up::kFamilyCount; }
size_t planToolCount() { return sizeof(up::kTools) / sizeof(up::kTools[0]); }

PlanOut planBuild(const std::vector<std::string>& detectedFamilies) {
    PlanOut out;
    for (int i = 0; i < up::kFamilyCount; ++i) {
        const up::KFamily* f = up::kFamilies[i];
        bool match = false;
        for (const auto& d : detectedFamilies)
            if (famMatch(d, f->key)) { match = true; break; }
        if (!match) continue;
        PlanFamily pf;
        pf.key = f->key ? f->key : "";
        pf.cat = f->cat ? f->cat : "";
        pf.plantype = f->plantype ? f->plantype : "";
        pf.warn = f->warn ? f->warn : "";
        for (int s = 0; s < f->nstages; ++s) {
            const up::KStage& st = f->stages[s];
            PlanStage ps;
            ps.id = st.id ? st.id : "";
            ps.title = st.title ? st.title : "";
            ps.action = st.action ? st.action : "";
            ps.src = st.src ? st.src : "";
            pf.stages.push_back(std::move(ps));
        }
        out.families.push_back(std::move(pf));
    }
    // araçlar: plan türüne göre ilgili anahtarlar
    std::string planTypes;
    for (auto& f : out.families) planTypes += f.plantype + ";";
    for (size_t t = 0; t < sizeof(up::kTools) / sizeof(up::kTools[0]); ++t) {
        const up::KTool& k = up::kTools[t];
        bool relevant = planTypes.find("dinamik") != std::string::npos ||
                        planTypes.find("devirt") != std::string::npos;
        if (!relevant) {
            // statik planlarda yalnız statik-roll araçlar (upx/dump-aracı değil)
            std::string role = k.role ? k.role : "";
            if (role.find("dump") != std::string::npos ||
                role.find("hata ayıklama") != std::string::npos ||
                role.find("anti-anti-debug") != std::string::npos) continue;
        }
        PlanTool pt;
        pt.id = k.id ? k.id : "";
        pt.name = k.name ? k.name : "";
        pt.role = k.role ? k.role : "";
        pt.use = k.use ? k.use : "";
        pt.packs = k.packs ? k.packs : "";
        pt.src = k.src ? k.src : "";
        if (out.tools.size() < 12) out.tools.push_back(std::move(pt));
    }
    if (out.families.empty())
        out.notes = "tespit edilen aile için plan grafi yok — genel UPX/statik kurallari gecerli";
    else {
        out.notes = std::to_string(out.families.size()) + " aile plan grafi (" +
                    std::to_string(out.tools.size()) + " arac envanteri; her asama satir-kanitli)";
    }
    return out;
}

} // namespace parr
