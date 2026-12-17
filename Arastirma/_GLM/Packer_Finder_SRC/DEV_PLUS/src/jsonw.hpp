// ============================================================================
// THANOS — jsonw.hpp — bağımlılıksız JSON yazıcı + ScanResult serileştirme
// ============================================================================
#pragma once
#include "sss_engine.hpp"
#include "common.hpp"
#include "entropy.hpp"
#include "fusion.hpp"
#include <sstream>
#include <cstdio>

namespace thanos {

inline std::string jstr(const std::string& s) {
    std::string o = "\"";
    for (char c : s) {
        switch (c) {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            case '\t': o += "\\t"; break;
            default:
                if ((unsigned char)c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); o += b; }
                else o += c;
        }
    }
    return o + "\"";
}
inline std::string jnum(double v) {
    char b[64];
    if (v == (long long)v) snprintf(b, sizeof b, "%lld", (long long)v);
    else snprintf(b, sizeof b, "%.3f", v);
    return b;
}

inline void serializeMatches(std::ostringstream& o, const std::vector<Match>& ms, int limit = 50) {
    o << "[";
    for (size_t i = 0; i < ms.size() && i < (size_t)limit; ++i) {
        const auto& m = ms[i];
        o << (i ? "," : "") << "{\"name\":" << jstr(m.name) << ",\"family\":" << jstr(m.family)
          << ",\"confidence\":" << jnum(m.confidence) << ",\"offset\":" << m.offset
          << ",\"length\":" << m.length << ",\"detail\":" << jstr(m.detail) << "}";
    }
    o << "]";
}

inline void serializeFindings(std::ostringstream& o, const std::vector<Finding>& fs) {
    o << "[";
    for (size_t i = 0; i < fs.size(); ++i) {
        const auto& f = fs[i];
        o << (i ? "," : "") << "{\"id\":" << jstr(f.id) << ",\"title\":" << jstr(f.title)
          << ",\"detail\":" << jstr(f.detail) << ",\"sev\":" << jstr(sevStr(f.sev))
          << ",\"family\":" << jstr(f.family) << ",\"source\":" << jstr(f.source) << "}";
    }
    o << "]";
}

inline void serializeEngine(std::ostringstream& o, const EngineResult& e) {
    o << "{\"stone\":\"" << e.stone << "\",\"key\":" << jstr(e.key) << ",\"name\":" << jstr(e.name)
      << ",\"verdict\":" << jstr(verdictStr(e.verdict)) << ",\"score\":" << e.score
      << ",\"ms\":" << jnum(e.ms) << ",\"matches\":";
    serializeMatches(o, e.matches);
    o << ",\"findings\":";
    serializeFindings(o, e.findings);
    o << "}";
}

inline std::string scanResultJson(const ScanResult& r, const EntropyDetail* ent = nullptr) {
    std::ostringstream o;
    o << "{";
    o << "\"file\":" << jstr(r.fileName) << ",\"path\":" << jstr(r.path)
      << ",\"size\":" << r.fileSize << ",\"sha256\":" << jstr(r.sha256)
      << ",\"format\":" << jstr(r.fmt) << ",\"arch\":" << jstr(r.bin.arch)
      << ",\"dotnet\":" << (r.bin.isDotNet ? "true" : "false")
      << ",\"is_dll\":" << (r.bin.isDLL ? "true" : "false")
      << ",\"entry_section\":" << r.bin.entrySection
      << ",\"timestamp\":" << r.bin.timestamp
      << ",\"verdict\":" << jstr(verdictStr(r.verdict))
      << ",\"family\":" << jstr(r.family) << ",\"family_candidates\":" << jstr(r.familyCandidates)
      << ",\"confidence\":" << r.confidence << ",\"score\":" << r.packedScore
      << ",\"summary\":" << jstr(r.summary)
      << ",\"risk_score\":" << r.riskScore << ",\"risk_breakdown\":" << jstr(r.riskBreakdown)
      << ",\"error\":" << jstr(r.error)
      << ",\"time_ms\":" << jnum(r.ms);
    // motorlar
    o << ",\"engines\":{";
    o << "\"T\":"; serializeEngine(o, r.eSig);
    o << ",\"H\":"; serializeEngine(o, r.eHeur);
    o << ",\"A\":"; serializeEngine(o, r.eEnt);
    o << ",\"N\":"; serializeEngine(o, r.eMeta);
    o << ",\"S\":"; serializeEngine(o, r.eRules);
    o << ",\"T+\":"; serializeEngine(o, r.eImpHash);   // HARDCORE: import-hash
    o << ",\"H+\":"; serializeEngine(o, r.eDosX);      // HARDCORE: DosX derin sezgisel
    o << ",\"Ω\":"; serializeEngine(o, r.eSssView);    // v5.0: GOD MOD SSS TIER
    o << "}";
    // oylar
    o << ",\"votes\":[";
    {
        const EngineResult* engs[8] = {&r.eSig, &r.eHeur, &r.eEnt, &r.eMeta, &r.eRules, &r.eImpHash, &r.eDosX, &r.eSssView};
        for (int i = 0; i < 8; ++i) {
            const EngineResult* e = engs[i];
            std::string lbl = e->key == "importhash" ? "T+" : e->key == "dosx" ? "H+"
                            : e->key == "sss" ? "\xCE\xA9" : std::string(1, e->stone);
            o << (i ? "," : "") << "[\"" << lbl << "\"," << jstr(verdictStr(e->verdict)) << "]";
        }
    }
    o << "]";
    // GOD MOD SSS TIER (Ω) — DEEP 24 kategori
    o << ",\"sss\":" << sssReportJson(r.sss);
    // HARDCORE: IOC + anti-analizi
    o << ",\"ioc\":[";
    for (size_t i = 0; i < r.iocFindings.size(); ++i) {
        const auto& f = r.iocFindings[i];
        o << (i ? "," : "") << "{\"cat\":" << jstr(f.family) << ",\"value\":" << jstr(f.detail) << "}";
    }
    o << "]";
    o << ",\"anti_analysis\":[";
    for (size_t i = 0; i < r.antiFindings.size(); ++i) {
        const auto& f = r.antiFindings[i];
        o << (i ? "," : "") << jstr(f.detail);
    }
    o << "]";
    // bölümler
    o << ",\"sections\":[";
    for (size_t i = 0; i < r.bin.sections.size(); ++i) {
        const auto& s = r.bin.sections[i];
        std::string flags;
        if (s.peRead) flags += "R";
        if (s.peWrite) flags += "W";
        if (s.peExec) flags += "X";
        o << (i ? "," : "") << "{\"name\":" << jstr(s.name)
          << ",\"vaddr\":" << s.vaddr << ",\"vsize\":" << s.vsize
          << ",\"rawoff\":" << s.rawoff << ",\"rawsize\":" << s.rawsize
          << ",\"entropy\":" << (s.entropy < 0 ? std::string("-1") : jnum(s.entropy)) << ",\"flags\":" << jstr(flags)
          << ",\"truncated\":" << (s.truncated ? "true" : "false") << "}";
    }
    o << "]";
    // importlar
    o << ",\"imports\":{\"dlls\":" << r.bin.imports.size() << ",\"functions\":" << r.bin.totalImports << ",\"list\":[";
    for (size_t i = 0; i < r.bin.imports.size() && i < 64; ++i)
        o << (i ? "," : "") << "{\"dll\":" << jstr(r.bin.imports[i].name)
          << ",\"count\":" << r.bin.imports[i].funcs.size() << "}";
    o << "]}";
    // rich
    o << ",\"rich\":{\"present\":" << (r.bin.hasRich ? "true" : "false")
      << ",\"entries\":" << r.bin.richEntries.size()
      << ",\"linker\":" << jstr(r.bin.linkerString) << "}";
    // overlay
    o << ",\"overlay\":{\"present\":" << (r.bin.overlay.present ? "true" : "false")
      << ",\"offset\":" << r.bin.overlay.offset << ",\"size\":" << r.bin.overlay.size
      << ",\"entropy\":" << (r.bin.overlay.entropy < 0 ? std::string("-1") : jnum(r.bin.overlay.entropy)) << "}";
    // pdb & version info
    o << ",\"pdb\":" << jstr(r.bin.pdbPath) << ",\"version_info\":[";
    for (size_t i = 0; i < r.bin.versionInfo.size(); ++i)
        o << (i ? "," : "") << "[" << jstr(r.bin.versionInfo[i].first) << "," << jstr(r.bin.versionInfo[i].second) << "]";
    o << "]";
    // entropi detayı
    if (ent) {
        o << ",\"entropy_detail\":{\"file\":" << jnum(ent->fileEntropy)
          << ",\"max_code\":" << jnum(ent->codeEntropy) << ",\"code_section\":" << jstr(ent->codeSection)
          << ",\"chi2\":" << jnum(ent->chiSquare) << ",\"printable\":" << jnum(ent->printable)
          << ",\"zero\":" << jnum(ent->zeroRatio)
          << ",\"window\":" << ent->window << ",\"step\":" << ent->step
          << ",\"seg_profile\":[";                          // v2: PacketDetector 5-parça
        for (int i = 0; i < 5; ++i) o << (i ? "," : "") << jnum(ent->segProfile[i]);
        o << "],\"block_min\":" << (ent->blockMin < 0 ? "-1" : jnum(ent->blockMin))
          << ",\"block_max\":" << (ent->blockMax < 0 ? "-1" : jnum(ent->blockMax))
          << ",\"budget_used\":" << ent->analyzedBytes
          << ",\"profile\":[";
        // profili en fazla 2048 noktaya örnekle
        const auto& p = ent->windowEntropy;
        if (!p.empty()) {
            size_t stride = std::max<size_t>(1, p.size() / 2048);
            bool first = true;
            for (size_t i = 0; i < p.size(); i += stride) {
                o << (first ? "" : ",") << jnum(p[i]);
                first = false;
            }
        }
        o << "],\"hot_regions\":[";
        for (size_t i = 0; i < ent->hotRegions.size() && i < 64; ++i)
            o << (i ? "," : "") << "{\"start\":" << ent->hotRegions[i].start
              << ",\"end\":" << ent->hotRegions[i].end
              << ",\"mean\":" << jnum(ent->hotRegions[i].mean)
              << ",\"peak\":" << jnum(ent->hotRegions[i].peak) << "}";
        o << "],\"gaps\":[";                                  // v2: entropy-map boşlukları
        for (size_t i = 0; i < ent->gaps.size() && i < 32; ++i)
            o << (i ? "," : "") << "{\"start\":" << ent->gaps[i].start
              << ",\"end\":" << ent->gaps[i].end
              << ",\"mean\":" << jnum(ent->gaps[i].mean) << "}";
        o << "]}";
    }
    // v2: imphash + koruma bayrakları + PE başlık özeti (MCP/kevin4562 alan taksonomisi)
    o << ",\"imphash\":" << jstr(r.bin.imphash)
      << ",\"protections\":{\"aslr\":" << (r.bin.aslrOn ? "true" : "false")
      << ",\"nx\":" << (r.bin.nxOn ? "true" : "false")
      << ",\"cfg\":" << (r.bin.cfgOn ? "true" : "false")
      << ",\"no_seh\":" << (r.bin.sehOff ? "true" : "false")
      << ",\"exec_stack_elf\":" << (r.bin.elfExecStack ? "true" : "false")
      << ",\"pie_elf\":" << (r.bin.elfPIE ? "true" : "false")
      << ",\"relro_elf\":" << (r.bin.elfRelro ? "true" : "false")
      << ",\"stripped_elf\":" << (r.bin.elfStripped ? "true" : "false") << "}"
      << ",\"linker_version\":" << jnum(r.bin.majorLinker * 10 + r.bin.minorLinker)
      << ",\"needed_libs\":[";
    for (size_t i = 0; i < r.bin.neededLibs.size() && i < 16; ++i)
        o << (i ? "," : "") << jstr(r.bin.neededLibs[i]);
    o << "]";
    o << "}";
    return o.str();
}

} // namespace thanos
