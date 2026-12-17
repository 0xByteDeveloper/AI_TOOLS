// ============================================================================
// extract.cpp — tools/pipe — "thanos_pipe extract"
// Python tools/hardcore_extract.py'nin birebir C++ portu.
// 95 depodan TÜM algoritmik varlıkları çıkarır:
//   1) DosX .sg sözlükleri (hashes/sections/resources/netobj/generic/fake/sfx/packer-ep/net-sınıf)
//   2) SpecAbstract NFD import-hash tabloları (nfd_pe.cpp)
//   3) 5 DIE db kökünden tüm compareEP/compare desenleri
//   4) DIE crypto_signature.yar + packer_compiler_signatures.yar
//   5) K-atc rules.zip > antidebug_antivm.yar (bağımlılıksız ZIP+inflate)
//   6) master DB v3 (v2 master + cylance long/short + DIE userdb + DIE .sg EP)
// Çıktılar: hardcore_extract.json · peid_master_v3.sig · crypto_constants.sig
// ============================================================================
#include "pipe_util.hpp"
#include "pjson.hpp"
#include "ziparc.hpp"
#include <map>
#include <set>
#include <iostream>

using namespace pu;

namespace extract {

// ---------------------------------------------------------------------------
// yardımcılar (Python birebir)
// ---------------------------------------------------------------------------
// 'var NAME = [' ... '];' bloğunu köşeli-ayraç sayarak bulur.
static bool findJsArray(const std::string& name, const std::string& text, std::string& body) {
    Re re = reCompile("var\\s+" + reEscape(name) + "\\s*=\\s*\\[");
    ReMatch m = reSearch(re, text);
    if (!m.ok) return false;
    size_t i = m.end - 1;   // '[' konumu
    long depth = 0;
    size_t lim = std::min(i + 400000, text.size());
    for (size_t k = i; k < lim; ++k) {
        char c = text[k];
        if (c == '[') ++depth;
        else if (c == ']') {
            --depth;
            if (depth == 0) { body = text.substr(i + 1, k - i - 1); return true; }
        }
    }
    return false;
}
// 'const|var NAME = [' blokları için
static bool findJsArrayMarker(const std::string& name, const std::string& text, std::string& body) {
    Re re = reCompile("(?:const|var)\\s+" + reEscape(name) + "\\s*=\\s*\\[");
    ReMatch m = reSearch(re, text);
    if (!m.ok) return false;
    size_t i = m.end - 1;
    long depth = 0;
    size_t lim = std::min(i + 400000, text.size());
    for (size_t k = i; k < lim; ++k) {
        char c = text[k];
        if (c == '[') ++depth;
        else if (c == ']') {
            --depth;
            if (depth == 0) { body = text.substr(i + 1, k - i - 1); return true; }
        }
    }
    return false;
}

// köşeli parantez gövdesini üst-düzey virgüllerden böler
static std::vector<std::string> splitTop(const std::string& body) {
    std::vector<std::string> parts;
    std::string cur;
    long depth = 0;
    bool instr = false;
    size_t i = 0;
    while (i < body.size()) {
        char c = body[i];
        if (instr) {
            cur += c;
            if (c == '\\') {
                if (i + 1 < body.size()) { cur += body[i + 1]; i += 2; continue; }
                ++i; continue;
            }
            if (c == '"') instr = false;
            ++i;
            continue;
        }
        if (c == '"') { instr = true; cur += c; }
        else if (c == '[' || c == '(') { ++depth; cur += c; }
        else if (c == ']' || c == ')') { --depth; cur += c; }
        else if (c == ',' && depth == 0) { parts.push_back(pyStrip(cur)); cur.clear(); }
        else cur += c;
        ++i;
    }
    if (!pyStrip(cur).empty()) parts.push_back(pyStrip(cur));
    return parts;
}

// satır-başı yorumlarını atar, satır-sonu yorumlarını (tırnak dışını) temizler
static std::string stripComment(const std::string& tok) {
    std::vector<std::string> keep;
    size_t pos = 0;
    while (pos <= tok.size()) {
        size_t nl = tok.find('\n', pos);
        std::string ln = tok.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
        std::string s = pyStrip(ln);
        if (startsWith(s, "//")) { /* atla */ }
        else {
            size_t idx = ln.find("//");
            while (idx != std::string::npos) {
                // tırnak dışı mı? (öncesindeki " sayısı çift ise)
                size_t q = 0;
                for (size_t k = 0; k < idx; ++k) if (ln[k] == '"') ++q;
                if (q % 2 == 0) { ln = ln.substr(0, idx); break; }
                idx = ln.find("//", idx + 2);
            }
            keep.push_back(ln);
        }
        if (nl == std::string::npos) break;
        pos = nl + 1;
    }
    std::string joined;
    for (size_t i = 0; i < keep.size(); ++i) { if (i) joined += "\n"; joined += keep[i]; }
    std::string o = pyStrip(joined);
    o = pyRStrip(o, ',');
    return pyStrip(o);
}

// PEiD userdb kuralı: bayt çiftleri arası boşluk
static std::string spaced(const std::string& hexstr) {
    static const Re reWs = reCompile("\\s");
    std::string h = toUpper(reSub(reWs, "", hexstr));
    std::string o;
    size_t n = h.size() - (h.size() % 2);
    for (size_t i = 0; i < n; i += 2) { if (i) o += " "; o += h.substr(i, 2); }
    return o;
}

// unq: 'null'/'' → null; json.loads başarılıysa değer; değilse tırnak-soy
static pj::Value unq(const std::string& s) {
    std::string t = pyStrip(s);
    if (t == "null" || t.empty()) return pj::Value();
    pj::Value v;
    if (pj::loads(t, v)) return v;
    return pj::Value::str(pyStripChars(t, "\""));
}

struct DosxRow { pj::Value name, ver; std::string sigsRaw; };

static std::vector<DosxRow> parseDosxDict(const std::string& name, const std::string& text) {
    std::vector<DosxRow> rows;
    std::string body;
    if (!findJsArray(name, text, body)) return rows;
    for (const auto& entry0 : splitTop(body)) {
        std::string entry = stripComment(entry0);
        if (!startsWith(entry, "[")) continue;
        std::string inner = (endsWith(entry, "]")) ? entry.substr(1, entry.size() - 2) : entry.substr(1);
        std::vector<std::string> fields;
        for (const auto& f : splitTop(inner)) {
            std::string sc = stripComment(f);
            if (!sc.empty()) fields.push_back(sc);
        }
        if (fields.size() < 3) continue;
        std::string sigsRaw;
        for (size_t i = 2; i < fields.size(); ++i) { if (i > 2) sigsRaw += ", "; sigsRaw += fields[i]; }
        DosxRow r{unq(fields[0]), unq(fields[1]), sigsRaw};
        rows.push_back(std::move(r));
    }
    return rows;
}

// 'str' | /regex/i | [a, b] karışımını listeye döker
[[maybe_unused]] static std::vector<std::string> sigsFromRaw(const std::string& raw) {
    static const Re re = reCompile("(\"(?:[^\"\\\\]|\\\\.)*\"|/(?:[^/\\\\]|\\\\.)*/[a-z]*)");
    std::vector<std::string> out;
    for (const auto& m : reFindAll(re, raw)) out.push_back(m.g[1]);
    return out;
}

// DIE hex gösterimi: $ → ????????, . → ??, boşluk at; en az 8 hex, çift uzunluk
static std::string normSig(const std::string& hexstr) {
    static const Re reWs = reCompile("[\\s]");
    std::string h = reSub(reWs, "", hexstr);
    h = replaceAll(h, "$", "????????");
    h = replaceAll(h, ".", "??");
    static const Re reOk = reCompile("[0-9A-Fa-f?]+");
    if (!reFullMatch(reOk, h).ok || h.size() < 8 || h.size() % 2) return "";
    return toUpper(h);
}

// ---------------------------------------------------------------------------
// NFD (SpecAbstract) tablo ayrıştırıcı
// ---------------------------------------------------------------------------
struct NfdRec { std::string name, ver, opts, type, ft; long long hash64 = 0, hash32 = 0, idx = 0, hash = 0; bool two = true; };

static std::vector<NfdRec> nfdTable(const std::string& nfd, const std::string& name, int nfields,
                                    const std::map<std::string, std::string>& namesMap) {
    std::vector<NfdRec> out;
    size_t i = nfd.find(name + "[] = {");
    if (i == std::string::npos) return out;
    size_t j = nfd.find("\n};", i);
    if (j == std::string::npos) j = nfd.size();
    std::string seg = nfd.substr(i, j - i);
    static const Re re2 = reCompile("\\{\\{(.*?)\\}\\s*,\\s*(0x[0-9a-fA-F]+)\\s*,\\s*(0x[0-9a-fA-F]+)\\s*\\}");
    static const Re re3 = reCompile("\\{\\{(.*?)\\}\\s*,\\s*(-?(?:0x[0-9a-fA-F]+|\\d+))\\s*,\\s*(0x[0-9a-fA-F]+)\\s*\\}");
    static const Re reCode = reCompile("RECORD_NAME_(\\w+)");
    static const Re reNm = reCompile("RECORD_NAME_\\w+,\\s*\"([^\"]*)\"");
    static const Re reVers = reCompile("\"[^\"]*\"");
    static const Re reTyp = reCompile("RECORD_TYPE_(\\w+)");
    static const Re reFt = reCompile("FT_(\\w+)");
    for (const auto& m : reFindAll(nfields == 2 ? re2 : re3, seg)) {
        const std::string& meta = m.g[1];
        std::string cname = "?", verS = "", opts = "", typ = "", ft = "";
        ReMatch code = reSearch(reCode, meta);
        ReMatch nm = reSearch(reNm, meta);
        auto vers = reFindAll(reVers, meta);
        if (nm.ok) verS = nm.g[1];
        if (vers.size() >= 2) opts = pyStripChars(vers.back().g[0], "\"");
        ReMatch t1 = reSearch(reTyp, meta);
        if (t1.ok) typ = toLower(t1.g[1]);
        ReMatch f1 = reSearch(reFt, meta);
        if (f1.ok) ft = f1.g[1];
        if (code.ok) {
            auto it = namesMap.find(code.g[1]);
            cname = (it != namesMap.end()) ? it->second : code.g[1];
        }
        NfdRec r;
        r.name = cname; r.ver = verS; r.opts = opts; r.type = typ; r.ft = ft;
        r.two = (nfields == 2);
        if (r.two) {
            r.hash64 = strtoll(m.g[2].c_str(), nullptr, 16);
            r.hash32 = strtoll(m.g[3].c_str(), nullptr, 16);
        } else {
            // int(x, 0): 0x → hex, değilse ondalık
            const std::string& x = m.g[2];
            const char* cs = x.c_str();
            bool neg = *cs == '-'; if (neg) ++cs;
            long long v = (startsWith(cs, "0x") || startsWith(cs, "0X")) ? strtoll(cs + 2, nullptr, 16) : strtoll(cs, nullptr, 10);
            r.idx = neg ? -v : v;
            r.hash = strtoll(m.g[3].c_str(), nullptr, 16);
        }
        out.push_back(std::move(r));
    }
    return out;
}

// ---------------------------------------------------------------------------
// YARA ayrıştırıcı (crypto/compiler)
// ---------------------------------------------------------------------------
struct YaraRule { std::string rule, desc; std::vector<std::string> hex, strs; };

static std::vector<YaraRule> parseYaraFile(const std::string& path) {
    std::vector<YaraRule> rules;
    std::string txt;
    if (!readText(path, txt)) return rules;
    static const Re reRule = reCompile("rule\\s+(\\w+)\\s*(?::\\s*[^{]+)?\\{");
    static const Re reNext = reCompile("\\nrule\\s+\\w+");
    static const Re reDesc = reCompile("description\\s*=\\s*\"([^\"]*)\"");
    static const Re reHex = reCompile("\\$(\\w*)\\s*=\\s*\\{([^}]*)\\}");
    static const Re reStr = reCompile("\\$(\\w*)\\s*=\\s*\"([^\"]{4,80})\"");
    for (const auto& m : reFindAll(reRule, txt)) {
        std::string rname = m.g[1];
        size_t start = m.end;
        ReMatch nxt = reSearch(reNext, txt.substr(start));
        size_t end = nxt.ok ? start + nxt.pos : txt.size();
        std::string body = txt.substr(start, end - start);
        ReMatch d = reSearch(reDesc, body);
        std::vector<std::string> hexes, strs;
        for (const auto& hm : reFindAll(reHex, body)) {
            std::string hx = normSig(hm.g[2]);
            if (!hx.empty()) hexes.push_back(hx);
        }
        for (const auto& sm : reFindAll(reStr, body)) strs.push_back(sm.g[2]);
        if (!hexes.empty() || !strs.empty()) {
            YaraRule r{rname, d.ok ? d.g[1] : "", std::move(hexes), std::move(strs)};
            rules.push_back(std::move(r));
        }
    }
    return rules;
}

// ---------------------------------------------------------------------------
// userdb blok ayrıştırıcı (extract'in kendi biçimi — blok tabanlı)
// ---------------------------------------------------------------------------
struct SigRec { std::string name, sig, src, fmt; bool ep = false; };
static long loadUserdb(const std::string& path, const std::string& source, std::vector<SigRec>& out) {
    std::string txt;
    if (!readText(path, txt)) return 0;
    static const Re re = reCompile("\\[([^\\n]+?)\\]\\n((?:;[^\\n]*\\n)*)signature\\s*=\\s*([0-9A-Fa-f?\\s]+?)\\nep_only\\s*=\\s*(\\w+)");
    static const Re reWs = reCompile("\\s");
    static const Re reOk = reCompile("[0-9A-F?]+");
    long n = 0;
    for (const auto& m : reFindAll(re, txt)) {
        std::string name = pyStrip(m.g[1]);
        std::string hx = toUpper(reSub(reWs, "", m.g[3]));
        std::string epo = m.g[4];
        if (!reFullMatch(reOk, hx).ok || hx.size() < 8 || hx.size() % 2) continue;
        SigRec r{name, hx, source, "", epo == "true"};
        out.push_back(std::move(r));
        ++n;
    }
    return n;
}

// ---------------------------------------------------------------------------
// DIE .sg taraması
// ---------------------------------------------------------------------------
static std::vector<std::string> dieSgs(const std::string& root) {
    std::vector<std::string> out;
    walkFiles(root, out, /*skipGit=*/true);
    std::vector<std::string> sgs;
    for (auto& f : out) if (endsWith(f, ".sg")) sgs.push_back(f);
    std::sort(sgs.begin(), sgs.end());   // deterministik sıra (C++ hattı iyileştirmesi)
    return sgs;
}

static std::string sgFormat(std::string path) {
    path = replaceAll(path, "\\", "/");
    if (contains(path, "/PE/") || contains(path, "/PE_DOTNET/")) return "pe";
    if (contains(path, "/ELF/")) return "elf";
    if (contains(path, "/MACH/")) return "macho";
    if (contains(path, "/MSDOS/")) return "msdos";
    if (contains(path, "/LE/") || contains(path, "/LX/") || contains(path, "/NE/")) return "le";
    return "";
}

// ---------------------------------------------------------------------------
int run(const std::string& devDir, const std::string& freshDie, const std::string& specDir,
        const std::string& outDir, const std::string& nfdFileIn) {
    makeDirs(outDir);
    std::string dosxPath = pathJoin(devDir, "horsicq__Detect-It-Easy/db/PE/__GenericHeuristicAnalysis_By_DosX.7.sg");
    std::string nfdFile = nfdFileIn.empty() ? pathJoin(specDir, "modules/nfd_pe.cpp") : nfdFileIn;

    pj::Value report = pj::Value::object();
    std::string src;
    if (!readText(dosxPath, src)) { fprintf(stderr, "DosX .sg okunamadi: %s\n", dosxPath.c_str()); return 1; }

    // 1) DosX sözlükleri
    auto dosxHashes = parseDosxDict("dbCollectionOfHashesDict", src);
    auto dosxSections = parseDosxDict("dbCollectionOfSectionNamesDict", src);
    auto dosxResources = parseDosxDict("dbCollectionOfResourceNamesDict", src);
    auto dosxNetobj = parseDosxDict("dbCollectionOfObjectNamesDict", src);
    auto dosxGeneric = parseDosxDict("dbCollectionOfGenericSectionsDict", src);
    {
        pj::Value d = pj::Value::object();
        d.set("hashes", pj::Value::integer((long long)dosxHashes.size()));
        d.set("sections", pj::Value::integer((long long)dosxSections.size()));
        d.set("resources", pj::Value::integer((long long)dosxResources.size()));
        d.set("netobj", pj::Value::integer((long long)dosxNetobj.size()));
        d.set("generic", pj::Value::integer((long long)dosxGeneric.size()));
        report.set("dosx_dicts", std::move(d));
    }

    // fake section sözlüğü ([Name, sig] → "fake X" eşlemesi)
    std::vector<std::pair<pj::Value, std::string>> fakeSecs;
    {
        static const Re reAll = reCompile("var dbCollectionOfFakeSectionNamesDict = \\[([\\s\\S]*?)\\];\\s*\\n");
        static const Re reEnt = reCompile("\\[\\s*(\"(?:[^\"\\\\]|\\\\.)*\")\\s*,\\s*(\"(?:[^\"\\\\]|\\\\.)*\"|/(?:[^/\\\\]|\\\\.)*/[a-z]*|\\[[^\\]]*\\])\\s*\\]");
        ReMatch m = reSearch(reAll, src);
        if (m.ok) {
            for (const auto& mm : reFindAll(reEnt, m.g[1] + "]"))
                fakeSecs.push_back({unq(mm.g[1]), mm.g[2]});
        }
    }
    report.set("dosx_fake_sections", pj::Value::integer((long long)fakeSecs.size()));

    // SFX overlay desenleri
    std::vector<std::string> sfxOverlay;
    {
        std::string body;
        if (findJsArrayMarker("overlayPatterns", src, body)) {
            static const Re reQ = reCompile("\"([^\"]+)\"");
            for (const auto& m : reFindAll(reQ, body)) sfxOverlay.push_back(m.g[1]);
        }
    }
    report.set("dosx_sfx_overlay", pj::Value::integer((long long)sfxOverlay.size()));

    std::vector<std::string> sfxEp;
    {
        std::string body;
        if (findJsArrayMarker("sfxEntries", src, body)) {
            static const Re reLine = reCompile("^\"([0-9A-Fa-f$?.]+)\"");
            size_t pos = 0;
            while (pos <= body.size()) {
                size_t nl = body.find('\n', pos);
                std::string line = body.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
                std::string t = pyStrip(line);
                if (!t.empty() && !startsWith(t, "//")) {
                    ReMatch m = reMatch(reLine, t);
                    if (m.ok) sfxEp.push_back(m.g[1]);
                }
                if (nl == std::string::npos) break;
                pos = nl + 1;
            }
        }
    }
    report.set("dosx_sfx_ep", pj::Value::integer((long long)sfxEp.size()));

    // packer EP desenleri + aile bilgisi
    std::vector<std::pair<std::string, std::string>> pkEp;
    {
        static const Re reEntries = reCompile("const entries = \\[\\n([\\s\\S]*?)\\n\\s*\\];");
        static const Re reItem = reCompile("\"([0-9A-Fa-f$?.]+)\"\\s*,\\s*//\\s*samples? by:\\s*(.+)");
        ReMatch m = reSearch(reEntries, src);
        if (m.ok)
            for (const auto& mm : reFindAll(reItem, m.g[1])) pkEp.push_back({mm.g[1], pyStrip(mm.g[2])});
    }
    report.set("dosx_packer_ep", pj::Value::integer((long long)pkEp.size()));

    // .NET crypto/compression sınıfları
    std::vector<std::string> netCrypto, netComp;
    {
        static const Re reC = reCompile("const cryptoClasses = \\[([\\s\\S]*?)\\];");
        static const Re reK = reCompile("const compressionClasses = \\[([\\s\\S]*?)\\];");
        static const Re reQ = reCompile("\"([^\"]+)\"");
        ReMatch m = reSearch(reC, src);
        if (m.ok) for (const auto& q : reFindAll(reQ, m.g[1])) netCrypto.push_back(q.g[1]);
        m = reSearch(reK, src);
        if (m.ok) for (const auto& q : reFindAll(reQ, m.g[1])) netComp.push_back(q.g[1]);
    }
    {
        pj::Value d = pj::Value::object();
        d.set("crypto", pj::Value::integer((long long)netCrypto.size()));
        d.set("compression", pj::Value::integer((long long)netComp.size()));
        report.set("dosx_net_classes", std::move(d));
    }

    // 2) SpecAbstract (NFD) import-hash tabloları
    std::string nfd;
    if (!readText(nfdFile, nfd)) { fprintf(stderr, "nfd_pe.cpp okunamadi: %s\n", nfdFile.c_str()); return 1; }
    std::map<std::string, std::string> namesMap;   // dict(re.findall) — SON değer kazanır, ilk konum korunur
    {
        static const Re reN = reCompile("RECORD_NAME_(\\w+)\\s*=\\s*\"([^\"]*)\"");
        for (const auto& m : reFindAll(reN, nfd)) {
            auto it = namesMap.find(m.g[1]);
            if (it != namesMap.end()) it->second = m.g[2];
            else namesMap[m.g[1]] = m.g[2];
        }
    }
    auto nfdImporthash = nfdTable(nfd, "_PE_importhash_records", 2, namesMap);
    auto nfdArmadillo = nfdTable(nfd, "_PE_importhash_records_armadillo", 2, namesMap);
    auto nfdPoshash = nfdTable(nfd, "_PE_importpositionhash_records", 3, namesMap);
    {
        pj::Value d = pj::Value::object();
        d.set("importhash", pj::Value::integer((long long)nfdImporthash.size()));
        d.set("armadillo", pj::Value::integer((long long)nfdArmadillo.size()));
        d.set("poshash", pj::Value::integer((long long)nfdPoshash.size()));
        report.set("nfd_tables", std::move(d));
    }

    // 3) TÜM DIE .sg compareEP/compare
    std::map<std::pair<std::string, std::string>, std::set<std::string>> allEp;      // (fmt,hx) → {base}
    struct CmpKey { std::string fmt, sig, off; bool operator<(const CmpKey& o) const {
        if (fmt != o.fmt) return fmt < o.fmt;
        if (sig != o.sig) return sig < o.sig;
        return off < o.off; } };
    std::map<CmpKey, std::set<std::string>> allCmp;
    std::vector<std::pair<std::string, long>> perDbCounts;
    {
        std::vector<std::pair<std::string, std::string>> dbs = {
            {"horsicq", pathJoin(devDir, "horsicq__Detect-It-Easy/db")},
            {"0netdbg", pathJoin(devDir, "0netdbg__Detect-It-Easy/db")},
            {"JNACHO2001", pathJoin(devDir, "JNACHO2001__Detect-It-Easy/db")},
            {"sunzu94", pathJoin(devDir, "sunzu94__Detect-It-Easy/db")},
            {"DIE-fresh", pathJoin(freshDie, "db")},
        };
        static const Re reEp = reCompile("compareEP\\(\\s*\"([0-9A-Fa-f$?\\*\\.\\s]+)\"");
        static const Re reCmp = reCompile("compare\\(\\s*\"([0-9A-Fa-f$?\\*\\.\\s]+)\"\\s*,\\s*([^)]+?)\\)");
        for (const auto& db : dbs) {
            if (!isDir(db.second)) continue;
            long cnt = 0;
            for (const auto& sg : dieSgs(db.second)) {
                std::string fmt = sgFormat(sg);
                if (fmt.empty()) continue;
                std::string txt;
                if (!readText(sg, txt)) continue;
                std::string base = baseName(sg);
                base = base.substr(0, base.size() - 3);
                for (const auto& m : reFindAll(reEp, txt)) {
                    std::string hx = normSig(m.g[1]);
                    if (!hx.empty()) { allEp[{fmt, hx}].insert(base); ++cnt; }
                }
                for (const auto& m : reFindAll(reCmp, txt)) {
                    std::string hx = normSig(m.g[1]);
                    if (!hx.empty()) {
                        std::string off = m.g[2];
                        off = pyStrip(off).substr(0, 40);
                        CmpKey k{fmt, hx, off};
                        allCmp[k].insert(base);
                        ++cnt;
                    }
                }
            }
            perDbCounts.push_back({db.first, cnt});
        }
    }
    report.set("die_ep_unique", pj::Value::integer((long long)allEp.size()));
    report.set("die_cmp_unique", pj::Value::integer((long long)allCmp.size()));
    {
        pj::Value d = pj::Value::object();
        for (auto& kv : perDbCounts) d.set(kv.first, pj::Value::integer(kv.second));
        report.set("die_per_db", std::move(d));
    }

    // 4) crypto_signature.yar + packer_compiler_signatures.yar
    auto cryptoRules = parseYaraFile(pathJoin(freshDie, "yara_rules/crypto_signature.yar"));
    auto compRules = parseYaraFile(pathJoin(freshDie, "yara_rules/packer_compiler_signatures.yar"));
    report.set("crypto_rules", pj::Value::integer((long long)cryptoRules.size()));
    report.set("compiler_rules", pj::Value::integer((long long)compRules.size()));

    // 5) K-atc antidebug_antivm.yar (rules.zip içinden)
    std::vector<std::string> antidebug;
    {
        ziparc::Archive z;
        if (z.open(pathJoin(devDir, "K-atc__PEiD/data/rules.zip"))) {
            const ziparc::Entry* e = z.find("rules/Antidebug_AntiVM/antidebug_antivm.yar");
            if (e) {
                std::vector<uint8_t> raw;
                if (z.extract(*e, raw)) {
                    std::string ady = utf8Replace(std::string((const char*)raw.data(), raw.size()));
                    static const Re reS = reCompile("\\$\\w+\\s*=\\s*\"([^\"]{4,60})\"");
                    std::set<std::string> seen;
                    for (const auto& m : reFindAll(reS, ady))
                        if (seen.insert(m.g[1]).second) antidebug.push_back(m.g[1]);
                } else report.set("antidebug_error", pj::Value::str("zip extract hatasi"));
            } else report.set("antidebug_error", pj::Value::str("rules.zip icinde antidebug_antivm.yar yok"));
        } else report.set("antidebug_error", pj::Value::str("rules.zip acilamadi"));
    }
    report.set("antidebug_markers", pj::Value::integer((long long)antidebug.size()));

    // 6) master DB v3
    std::vector<SigRec> sigs;
    long n1 = loadUserdb(pathJoin(outDir, "peid_master.sig"), "master_v2", sigs);
    long n2 = loadUserdb(pathJoin(devDir, "cylance__PyPackerDetect/deps/peid/signatures_long.txt"), "cylance_long", sigs);
    long n3 = loadUserdb(pathJoin(devDir, "cylance__PyPackerDetect/deps/peid/signatures_short.txt"), "cylance_short", sigs);
    long n4 = loadUserdb(pathJoin(devDir, "horsicq__Detect-It-Easy/peid_rules/PE/userdb.txt"), "die_userdb", sigs);
    {
        pj::Value d = pj::Value::object();
        d.set("v2_master", pj::Value::integer(n1));
        d.set("cylance_long", pj::Value::integer(n2));
        d.set("cylance_short", pj::Value::integer(n3));
        d.set("die_userdb", pj::Value::integer(n4));
        report.set("merged_records", std::move(d));
    }

    const size_t MIN_DIE_SIG = 12;   // hex karakter (=6 bayt)
    long nDroppedShort = 0;
    for (const auto& kv : allEp) {
        std::string fam = *kv.second.begin();   // set: sıralı — sorted(names)[0]
        if (kv.first.second.size() < MIN_DIE_SIG) { ++nDroppedShort; continue; }
        SigRec r{"DIE " + fam, kv.first.second, "die_sg_" + kv.first.first, kv.first.first, true};
        sigs.push_back(std::move(r));
    }
    report.set("die_ep_dropped_short", pj::Value::integer(nDroppedShort));

    struct MKey { std::string fmt, sig; bool ep; bool operator<(const MKey& o) const {
        if (fmt != o.fmt) return fmt < o.fmt;
        if (sig != o.sig) return sig < o.sig;
        return ep < o.ep; } };
    struct MVal { std::string sig, fmt; bool ep; std::set<std::string> names, srcs; };
    std::map<MKey, MVal> merged;
    for (const auto& s : sigs) {
        MKey k{s.fmt.empty() ? "pe" : s.fmt, s.sig, s.ep};
        auto it = merged.find(k);
        if (it != merged.end()) { it->second.names.insert(s.name); it->second.srcs.insert(s.src); }
        else {
            MVal v{s.sig, s.fmt.empty() ? "pe" : s.fmt, s.ep, {s.name}, {s.src}};
            merged[k] = std::move(v);
        }
    }
    report.set("master_v3_unique", pj::Value::integer((long long)merged.size()));

    // ---------------------------------------------------------------------------
    // çıktılar
    // ---------------------------------------------------------------------------
    // hardcore_extract.json
    {
        pj::Value o = pj::Value::object();
        auto dumpRows = [&](const std::vector<DosxRow>& rows) {
            pj::Value a = pj::Value::array();
            for (const auto& r : rows) {
                pj::Value e = pj::Value::object();
                e.set("name", r.name);
                e.set("ver", r.ver);
                e.set("sigs_raw", pj::Value::str(r.sigsRaw));
                a.push(std::move(e));
            }
            return a;
        };
        o.set("dosx_hashes", dumpRows(dosxHashes));
        o.set("dosx_sections", dumpRows(dosxSections));
        o.set("dosx_resources", dumpRows(dosxResources));
        o.set("dosx_netobj", dumpRows(dosxNetobj));
        o.set("dosx_generic", dumpRows(dosxGeneric));
        {
            pj::Value a = pj::Value::array();
            for (auto& p : sfxOverlay) a.push(pj::Value::str(p));
            o.set("dosx_sfx_overlay", std::move(a));
        }
        {
            pj::Value a = pj::Value::array();
            for (auto& p : sfxEp) a.push(pj::Value::str(p));
            o.set("dosx_sfx_ep", std::move(a));
        }
        {
            pj::Value a = pj::Value::array();
            for (auto& p : pkEp) { pj::Value t = pj::Value::array(); t.push(pj::Value::str(p.first)); t.push(pj::Value::str(p.second)); a.push(std::move(t)); }
            o.set("dosx_packer_ep", std::move(a));
        }
        {
            pj::Value a = pj::Value::array();
            for (auto& f : fakeSecs) {
                pj::Value e = pj::Value::object();
                e.set("name", f.first);
                e.set("sig", pj::Value::str(f.second));
                a.push(std::move(e));
            }
            o.set("dosx_fake_sections", std::move(a));
        }
        {
            pj::Value a = pj::Value::array();
            for (auto& x : netCrypto) a.push(pj::Value::str(x));
            o.set("net_crypto", std::move(a));
        }
        {
            pj::Value a = pj::Value::array();
            for (auto& x : netComp) a.push(pj::Value::str(x));
            o.set("net_comp", std::move(a));
        }
        auto dumpNfd2 = [&](const std::vector<NfdRec>& rows) {
            pj::Value a = pj::Value::array();
            for (const auto& r : rows) {
                pj::Value e = pj::Value::object();
                e.set("name", pj::Value::str(r.name));
                e.set("ver", pj::Value::str(r.ver));
                e.set("opts", pj::Value::str(r.opts));
                e.set("type", pj::Value::str(r.type));
                e.set("ft", pj::Value::str(r.ft));
                e.set("hash64", pj::Value::integer(r.hash64));
                e.set("hash32", pj::Value::integer(r.hash32));
                a.push(std::move(e));
            }
            return a;
        };
        auto dumpNfd3 = [&](const std::vector<NfdRec>& rows) {
            pj::Value a = pj::Value::array();
            for (const auto& r : rows) {
                pj::Value e = pj::Value::object();
                e.set("name", pj::Value::str(r.name));
                e.set("ver", pj::Value::str(r.ver));
                e.set("opts", pj::Value::str(r.opts));
                e.set("type", pj::Value::str(r.type));
                e.set("ft", pj::Value::str(r.ft));
                e.set("idx", pj::Value::integer(r.idx));
                e.set("hash", pj::Value::integer(r.hash));
                a.push(std::move(e));
            }
            return a;
        };
        o.set("nfd_importhash", dumpNfd2(nfdImporthash));
        o.set("nfd_armadillo", dumpNfd2(nfdArmadillo));
        o.set("nfd_poshash", dumpNfd3(nfdPoshash));
        auto dumpYara = [&](const std::vector<YaraRule>& rules) {
            pj::Value a = pj::Value::array();
            for (const auto& r : rules) {
                pj::Value e = pj::Value::object();
                e.set("rule", pj::Value::str(r.rule));
                e.set("desc", pj::Value::str(r.desc));
                pj::Value h = pj::Value::array();
                for (auto& x : r.hex) h.push(pj::Value::str(x));
                e.set("hex", std::move(h));
                pj::Value s = pj::Value::array();
                for (auto& x : r.strs) s.push(pj::Value::str(x));
                e.set("strs", std::move(s));
                a.push(std::move(e));
            }
            return a;
        };
        o.set("crypto_rules", dumpYara(cryptoRules));
        o.set("comp_rules", dumpYara(compRules));
        {
            pj::Value a = pj::Value::array();
            for (auto& s : antidebug) a.push(pj::Value::str(s));
            o.set("antidebug_strs", std::move(a));
        }
        {
            pj::Value a = pj::Value::array();
            for (const auto& kv : allCmp) {
                pj::Value e = pj::Value::object();
                e.set("fmt", pj::Value::str(kv.first.fmt));
                e.set("sig", pj::Value::str(kv.first.sig));
                e.set("off", pj::Value::str(kv.first.off));
                pj::Value n = pj::Value::array();
                for (auto& x : kv.second) n.push(pj::Value::str(x));
                e.set("names", std::move(n));
                a.push(std::move(e));
            }
            o.set("all_cmp", std::move(a));
        }
        if (!writeFileStr(pathJoin(outDir, "hardcore_extract.json"), pj::dumps(o, 0))) return 1;
    }

    // peid_master_v3.sig
    {
        std::string out;
        out += "; THANOS_PLUS_HARDCORE master imza DB v3\n";
        out += fmt("; %zu ozgun imza (v2 master + cylance long/short + DIE userdb + tum DIE .sg compareEP)\n", merged.size());
        std::vector<const MVal*> order;
        for (const auto& kv : merged) order.push_back(&kv.second);
        std::sort(order.begin(), order.end(), [](const MVal* a, const MVal* b) {
            if (a->fmt != b->fmt) return a->fmt < b->fmt;
            if (a->ep != b->ep) return !a->ep && b->ep;
            return a->sig < b->sig;
        });
        for (const MVal* v : order) {
            std::vector<std::string> names(v->names.begin(), v->names.end());
            std::sort(names.begin(), names.end());
            std::string main = names.empty() ? "" : names[0];
            if (names.size() > 1) main += fmt(" |+%zu", names.size() - 1);
            out += "[" + main + "]\nsignature = " + spaced(v->sig) + "\nep_only = " + (v->ep ? "true" : "false") + "\n";
            if (v->fmt != "pe") out += "; format = " + v->fmt + "\n";
        }
        if (!writeFileStr(pathJoin(outDir, "peid_master_v3.sig"), out)) return 1;
    }

    // crypto_constants.sig
    {
        std::string out;
        out += "; THANOS_PLUS_HARDCORE — kripto sabit katmani\n";
        out += "; kaynak: DIE yara_rules/crypto_signature.yar (GPLv2, _pusher_) — 124 kural\n";
        out += "; + K-atc Crypto/ kurallari (ayni kaynak ailesi)\n";
        long n = 0;
        for (const auto& r : cryptoRules)
            for (const auto& hx : r.hex)
                if (hx.size() >= 16) { out += "[Crypto::" + r.rule + "]\nsignature = " + spaced(hx) + "\nep_only = false\n"; ++n; }
        report.set("crypto_sigs_written", pj::Value::integer(n));
        if (!writeFileStr(pathJoin(outDir, "crypto_constants.sig"), out)) return 1;
    }

    printf("%s\n", pj::dumps(report, 1).c_str());
    return 0;
}

} // namespace extract
