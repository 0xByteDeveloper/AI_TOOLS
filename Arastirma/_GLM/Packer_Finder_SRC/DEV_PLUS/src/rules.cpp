#include "rules.hpp"
#include "sigengine.hpp"
#include <cstdio>
#include <cstdlib>

namespace thanos {

// hex "60 BE ??" → token dizisi; metin "UPX!" → token dizisi
static std::vector<uint16_t> hexTokens(const std::string& s) {
    std::vector<uint16_t> out;
    for (size_t i = 0; i < s.size();) {
        while (i < s.size() && isspace((unsigned char)s[i])) ++i;
        size_t j = i;
        while (j < s.size() && !isspace((unsigned char)s[j])) ++j;
        std::string tok = s.substr(i, j - i);
        if (tok.size() == 2 && tok[0] == '?' && tok[1] == '?') out.push_back(0x100);
        else if (tok.size() == 2) {
            int v = 0; bool ok = true;
            for (char c : tok) {
                v <<= 4;
                if (c >= '0' && c <= '9') v |= c - '0';
                else if (c >= 'a' && c <= 'f') v |= c - 'a' + 10;
                else if (c >= 'A' && c <= 'F') v |= c - 'A' + 10;
                else { ok = false; break; }
            }
            if (ok) out.push_back((uint16_t)v);
        }
        i = j;
    }
    return out;
}

static std::vector<uint16_t> textTokens(const std::string& s, bool wide) {
    std::vector<uint16_t> out;
    for (unsigned char c : s) {
        out.push_back(c);
        if (wide) out.push_back(0);
    }
    return out;
}

int RuleEngine::load(const std::string& path) {
    FILE* f = fopen(path.c_str(), "r");
    if (!f) return -1;
    rules_.clear();
    char line[4096];
    while (fgets(line, sizeof line, f)) {
        std::string s(line);
        while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
        size_t ns = s.find_first_not_of(" \t");
        if (ns == std::string::npos || s[ns] == '#') continue;
        std::string t = s.substr(ns);
        if (t.rfind("RULE ", 0) == 0) {
            rules_.push_back(Rule());
            rules_.back().id = t.substr(5);
        } else if (!rules_.empty()) {
            Rule& r = rules_.back();
            if (t.rfind("TYPE ", 0) == 0) r.type = t.substr(5);
            else if (t.rfind("FAMILY ", 0) == 0) r.family = t.substr(7);
            else if (t.rfind("DESC ", 0) == 0) r.desc = t.substr(5);
            else if (t.rfind("REF ", 0) == 0) r.ref = t.substr(4);
            else if (t.rfind("SCORE ", 0) == 0) r.score = atof(t.c_str() + 6);
            else if (t.rfind("REQUIRE ", 0) == 0) {
                std::string v = t.substr(8);
                if (v == "all") r.require = 0;
                else if (v == "any") r.require = 1;
                else r.require = atoi(v.c_str());
            } else if (t.rfind("HEX ", 0) == 0) {
                size_t b1 = t.find('{');
                size_t b2 = t.rfind('}');
                if (b1 == std::string::npos || b2 == std::string::npos || b2 <= b1) continue;
                std::string anchor = "any";
                // "HEX <anchor> { ... }"
                size_t sp = t.find(' ', 4);
                if (sp != std::string::npos && sp < b1) anchor = t.substr(4, sp - 4);
                Rule::Str st{true, anchor, hexTokens(t.substr(b1 + 1, b2 - b1 - 1)), ""};
                if (st.tokens.size() >= 2) r.strs.push_back(std::move(st));
            } else if (t.rfind("TEXT ", 0) == 0) {
                size_t sp = t.find(' ', 5);
                if (sp == std::string::npos) continue;
                std::string anchor = t.substr(5, sp - 5);
                std::string rest = t.substr(sp + 1);
                bool wide = anchor == "wide";
                size_t q1 = rest.find('"');
                if (q1 == std::string::npos) continue;
                std::string text = rest.substr(q1 + 1);
                // kaçış dizileri: \xNN
                std::string cleaned;
                for (size_t i = 0; i < text.size(); ++i) {
                    if (text[i] == '\\' && i + 1 < text.size()) {
                        char c = text[++i];
                        if (c == 'x' && i + 2 < text.size()) {
                            cleaned.push_back((char)strtol(text.substr(i + 1, 2).c_str(), nullptr, 16));
                            i += 2;
                        } else if (c == 'n') cleaned.push_back('\n');
                        else if (c == 't') cleaned.push_back('\t');
                        else cleaned.push_back(c);
                    } else if (text[i] == '"') break;
                    else cleaned.push_back(text[i]);
                }
                Rule::Str st{false, wide ? "any" : anchor, textTokens(cleaned, wide), cleaned};
                if (st.tokens.size() >= 3) r.strs.push_back(std::move(st));
            } else if (t.rfind("COND ", 0) == 0) {
                std::string v = t.substr(5);
                if (v == "pe") r.fmtCond = 1;
                else if (v == "elf") r.fmtCond = 2;
                else if (v == "macho") r.fmtCond = 3;
                else if (v == "arch32") r.archCond = 1;
                else if (v == "arch64") r.archCond = 2;
                else if (v == "net") r.netCond = 1;
                else if (v == "notnet") r.netCond = 2;
                else if (v.rfind("imports_le ", 0) == 0) r.importsLe = atoi(v.c_str() + 12);
                else if (v.rfind("sections_contain ", 0) == 0) {
                    size_t q1 = v.find('"');
                    if (q1 != std::string::npos) {
                        std::string sub = v.substr(q1 + 1);
                        size_t q2 = sub.find('"');
                        if (q2 != std::string::npos) r.sectionsContain = sub.substr(0, q2);
                    }
                }
                else if (v.rfind("entropy_ge ", 0) == 0) r.entropyGe = atof(v.c_str() + 11);
                else if (v == "overlay_present") { r.overlayPresent = true; r.overlaySet = true; }
                else if (v == "overlay_avoid") { r.overlayAvoid = true; r.overlaySet = true; }
            }
        }
    }
    fclose(f);
    // aile alanı boşsa id'den türet
    for (auto& r : rules_) if (r.family.empty()) r.family = normalizeFamily(r.id);
    return (int)rules_.size();
}

bool RuleEngine::matchAt(const uint8_t* d, size_t n, size_t off, const std::vector<uint16_t>& pat) {
    if (off + pat.size() > n) return false;
    for (size_t i = 0; i < pat.size(); ++i) {
        if (pat[i] != 0x100 && pat[i] != d[off + i]) return false;
    }
    return true;
}

size_t RuleEngine::findAny(const uint8_t* d, size_t n, const std::vector<uint16_t>& pat, size_t from) {
    if (pat.empty() || pat.size() > n) return (size_t)-1;
    // ilk somut baytı bul (Bucketing — neoz first-byte yaklaşımı)
    size_t first = 0;
    while (first < pat.size() && pat[first] == 0x100) ++first;
    // v2 guard: TAMAMEN joker desenler (ilk somut bayt yok) yalnızca ≥8 baytsa anlamlı
    if (first >= pat.size() && pat.size() < 8) return (size_t)-1;
    for (size_t off = from; off + pat.size() <= n; ++off) {
        size_t p = (first < pat.size()) ? (d[off + first] == pat[first] ? 0 : (size_t)-1) : 0;
        if (p == (size_t)-1) continue;
        if (matchAt(d, n, off, pat)) return off;
    }
    return (size_t)-1;
}

EngineResult RuleEngine::run(const BinaryInfo& bin) {
    EngineResult r;
    r.stone = 'S';
    r.key = "rules";
    r.name = "S — Sorgu Kuralları (ThanosRules)";
    double t0 = nowMs();
    int score = 0;
    const uint8_t* d = bin.data.data();
    size_t n = bin.data.size();

    // max exec-bölüm entropisi (A motoru doldurdu)
    double maxExecEnt = -1;
    for (const auto& s : bin.sections)
        if (s.peExec && s.entropy > maxExecEnt) maxExecEnt = s.entropy;
    bool overlayPresent = bin.overlay.present;

    for (const auto& rule : rules_) {
        // ---- koşullar ----
        if (rule.fmtCond == 1 && !bin.isPE) continue;
        if (rule.fmtCond == 2 && !bin.isELF) continue;
        if (rule.fmtCond == 3 && !bin.isMachO) continue;
        if (rule.archCond == 1 && bin.is64) continue;
        if (rule.archCond == 2 && !bin.is64) continue;
        if (rule.netCond == 1 && !bin.isDotNet) continue;
        if (rule.netCond == 2 && bin.isDotNet) continue;
        if (rule.importsLe >= 0 && (int)bin.totalImports > rule.importsLe) continue;
        if (!rule.sectionsContain.empty()) {
            bool hit = false;
            for (const auto& s : bin.sections)
                if (toLower(s.name).find(toLower(rule.sectionsContain)) != std::string::npos) { hit = true; break; }
            if (!hit) continue;
        }
        if (rule.entropyGe > 0 && (maxExecEnt < rule.entropyGe)) continue;
        if (rule.overlaySet && rule.overlayPresent && !overlayPresent) continue;

        // ---- dizgi eşleşmeleri ----
        // AVENGERS (packgenome RuleAnalysis.py:53-84): "N of them" sayısı counter>10
        // ise ⌊0.7·N⌋'ye düşürülür; ayrıca overlay kaçınması — PackGenome kuralları
        // eşleşmeyi overlay ÖNCESİ ile sınırlar (@ < pe.overlay.offset)
        int need = rule.require == 0 ? (int)rule.strs.size() : std::max(rule.require, 1);
        if ((int)rule.strs.size() > 10 && need == (int)rule.strs.size())
            need = (int)((double)rule.strs.size() * 0.7);   // 0.7 auto-reduction
        if (rule.strs.empty()) continue;
        // overlay kaçınma bayrağı: kural "overlay-avoid" olarak işaretlenmişse
        // (require > strs boyutunun yarısı VE overlayPresent koşulu yoksa) dizgiler
        // overlay başlangıcından ÖNCE aranır
        bool avoidOverlay = overlayPresent && rule.overlayAvoid;
        uint64_t searchLimit = avoidOverlay ? bin.overlay.offset : (uint64_t)-1;
        int got = 0;
        size_t firstOff = (size_t)-1;
        std::string matchedWhat;
        for (const auto& st : rule.strs) {
            bool ok = false; size_t off = (size_t)-1;
            if (st.anchor == "ep") {
                if (bin.entryFileOff != (uint64_t)-1 && matchAt(d, n, (size_t)bin.entryFileOff, st.tokens))
                    { ok = true; off = (size_t)bin.entryFileOff; }
            } else if (st.anchor == "overlay") {
                if (overlayPresent && bin.overlay.offset < n) {
                    off = findAny(d, n, st.tokens, (size_t)bin.overlay.offset);
                    ok = off != (size_t)-1 && off < bin.overlay.offset + std::min<uint64_t>(bin.overlay.size, 1 << 20);
                }
            } else {  // any
                off = findAny(d, n, st.tokens);
                // PackGenome overlay-avoidance: (@ < pe.overlay.offset)
                ok = off != (size_t)-1 && (searchLimit == (uint64_t)-1 || off < searchLimit);
            }
            if (ok) {
                ++got;
                if (firstOff == (size_t)-1) { firstOff = off; matchedWhat = st.hex ? "hex" : "\"" + st.text + "\""; }
            }
        }
        if (got >= need) {
            char buf[512];
            snprintf(buf, sizeof buf, "%s — %d/%d dizgi eşleşti (ilk: %s @ 0x%zx)",
                     rule.id.c_str(), got, (int)rule.strs.size(), matchedWhat.c_str(), firstOff);
            Match m{rule.id, rule.family, rule.score * 100.0, firstOff == (size_t)-1 ? 0 : firstOff,
                    0, rule.desc + (rule.ref.empty() ? "" : "  [ref: " + rule.ref + "]")};
            if (rule.type != "identify")            // identify = derleyici kimliği, skor katkısı yok
                r.matches.push_back(std::move(m));
            else
                r.findings.push_back({"S.IDENTIFY", "Kimlik tespiti (bilgi)",
                                      rule.family + ": " + rule.desc, Sev::INFO, "", "ThanosRules"});
            if (rule.type != "identify")
                score += int(rule.score * 25);
        }
    }
    if (r.matches.size() > 100) r.matches.resize(100);
    r.score = std::min(100, score);
    r.verdict = !r.matches.empty() && r.score >= 50 ? Verdict::PACKED
              : r.score >= 25 ? Verdict::SUSPICIOUS
              : (bin.isPE || bin.isELF || bin.isMachO) ? Verdict::CLEAN : Verdict::UNKNOWN;
    r.ms = nowMs() - t0;
    return r;
}

} // namespace thanos
