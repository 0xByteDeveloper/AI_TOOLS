// ============================================================================
// gen_inc.cpp — tools/pipe — "thanos_pipe gen-inc"
// Python tools/hardcore_gen_inc.py'nin birebir C++ portu.
// hardcore_extract.json → C++ .inc tabloları + imza dosyaları:
//   importhash_tables.inc  (T+ motoru: NFD çiftleri + Armadillo + konum-hash + DosX)
//   dosx_tables.inc        (H+ motoru: bölüm/kaynak/.NET/sahte-bölüm/SFX/EP/anti/derleyici)
//   peid_master_v3.sig     (PE'ye ayrıştırılmış master)
//   die_fmt_sigs.sig       (elf/macho/msdos/le EP desenleri + sabit-ofset compare)
// ============================================================================
#include "pipe_util.hpp"
#include "pjson.hpp"
#include <map>
#include <set>
#include <iostream>

using namespace pu;

namespace gen_inc {

// ---------------------------------------------------------------------------
// cstr — Python cstr() birebir: None → nullptr; literal "\uXXXX" → "\xNN"
// (düşük bayt); \ ve " kaçışı; trigraf koruması '??' → '?\?'
// ---------------------------------------------------------------------------
static std::string cstr(const pj::Value& v) {
    if (v.isNull()) return "nullptr";
    const std::string& s = v.asString();
    std::string out;
    size_t i = 0;
    auto isHex = [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
    };
    while (i < s.size()) {
        if (s[i] == '\\' && i + 5 < s.size() && s[i + 1] == 'u' &&
            isHex(s[i + 2]) && isHex(s[i + 3]) && isHex(s[i + 4]) && isHex(s[i + 5])) {
            unsigned cp = 0;
            for (int k = 0; k < 4; ++k) {
                char h = s[i + 2 + k]; cp <<= 4;
                if (h >= '0' && h <= '9') cp |= (unsigned)(h - '0');
                else if (h >= 'a' && h <= 'f') cp |= (unsigned)(h - 'a' + 10);
                else cp |= (unsigned)(h - 'A' + 10);
            }
            char b[8]; snprintf(b, sizeof b, "\\x%02x", cp & 0xFF);   // Python: düşük bayt
            out += b;
            i += 6;
            continue;
        }
        char c = s[i];
        if (c == '\\') out += "\\\\";
        else if (c == '"') out += "\\\"";
        else out += c;
        ++i;
    }
    std::string res = "\"" + out + "\"";
    res = replaceAll(res, "??", "?\\?");
    return res;
}

// cstr(std::string) kısayolu
static std::string cstr(const std::string& s) { return cstr(pj::Value::str(s)); }

// ---------------------------------------------------------------------------
// die_notation_to_hex — DIE imza gösterimi (hex + 'ASCII') → düz hex
// ---------------------------------------------------------------------------
static std::string dieNotationToHex(const std::string& pat) {
    std::vector<std::string> out;
    size_t i = 0;
    auto isHx = [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
    };
    while (i < pat.size()) {
        char c = pat[i];
        if (c == '\'') {
            size_t j = pat.find('\'', i + 1);
            if (j == std::string::npos) return "";
            for (size_t k = i + 1; k < j; ++k) {
                char b[3];
                b[0] = "0123456789ABCDEF"[((unsigned char)pat[k] >> 4) & 0xF];
                b[1] = "0123456789ABCDEF"[(unsigned char)pat[k] & 0xF];
                b[2] = 0;
                out.push_back(b);
            }
            i = j + 1;
        } else if (isHx(c) && i + 1 < pat.size() && (isHx(pat[i + 1]) || pat[i + 1] == '?')) {
            out.push_back(std::string() + (char)toupper(c) + (char)toupper(pat[i + 1]));
            i += 2;
        } else if (c == '?') {
            if (i + 1 < pat.size() && pat[i + 1] == '?') { out.push_back("??"); i += 2; }
            else { out.push_back("?"); i += 1; }
        } else if (c == '$' || c == '.') {
            out.push_back(c == '$' ? "????????" : "??");
            i += 1;
        } else {
            i += 1;
        }
    }
    std::string h;
    for (auto& t : out) h += t;
    static const Re reOk = reCompile("[0-9A-F?]+");
    if (!reFullMatch(reOk, h).ok || h.size() < 8 || h.size() % 2) return "";
    return h;
}

// sigs_raw → token listesi ('str' | /re/i)
static std::vector<std::string> sigsOf(const std::string& raw) {
    static const Re re = reCompile("(\"(?:[^\"\\\\]|\\\\.)*\"|/(?:[^/\\\\]|\\\\.)*/[a-z]*)");
    std::vector<std::string> out;
    for (const auto& m : reFindAll(re, raw)) out.push_back(m.g[1]);
    return out;
}

static std::string spacedHex(const std::string& hexstr) {
    static const Re reWs = reCompile("\\s");
    std::string h = toUpper(reSub(reWs, "", hexstr));
    std::string o;
    size_t n = h.size() - (h.size() % 2);
    for (size_t i = 0; i < n; i += 2) { if (i) o += " "; o += h.substr(i, 2); }
    return o;
}

static int typeCode(const std::string& t) {
    if (t == "packer") return 0;
    if (t == "cryptor") return 1;
    if (t == "protector") return 2;
    if (t == "protection") return 3;
    return 0;
}
static long long idx32(long long v) { return v > 0x7FFFFFFF ? v - 0x100000000LL : v; }

int run(const std::string& sigDir) {
    pj::Value d;
    {
        std::string txt;
        if (!readText(pathJoin(sigDir, "hardcore_extract.json"), txt)) {
            fprintf(stderr, "hardcore_extract.json okunamadi\n"); return 1;
        }
        std::string err;
        if (!pj::loads(txt, d, &err)) { fprintf(stderr, "JSON hatasi: %s\n", err.c_str()); return 1; }
    }

    std::vector<std::string> L;

    // -------------------------------------------------------------------------
    // importhash_tables.inc
    // -------------------------------------------------------------------------
    L.clear();
    L.push_back("// THANOS_PLUS_HARDCORE — import-hash tabloları (otomatik üretim)");
    L.push_back("// Kaynaklar: SpecAbstract nfd_pe.cpp (MIT) + DosX __GenericHeuristicAnalysis_By_DosX.7.sg");
    L.push_back("// Hash algoritması: XBinary::getStringCustomCRC32 — CRC32C (poly 0x82f63b78, init 0, final ~)");
    L.push_back("//   hash32  = crc32c(concat(\"Lib\"+\"Func\" tüm importlar))     [xpe.cpp:2736]");
    L.push_back("//   hash64  = topla(crc32c(\"Lib Func\"))                      [xpe.cpp:2718]");
    L.push_back("//   posHash = crc32c(concat(Funcs)) DLL başına, DLL indexi   [xpe.cpp:3321]");
    L.push_back("#pragma once");
    L.push_back("namespace thanos { namespace importhash {");
    L.push_back("");
    L.push_back("// {isim, sürüm, tip(0=packer,1=cryptor,2=protector), hash64, hash32}");
    L.push_back("struct PairRec { const char* name; const char* ver; int type; uint64_t h64; uint32_t h32; };");
    L.push_back("inline const PairRec kPairs[] = {");
    long n = 0;
    for (const auto& r : *d["nfd_importhash"].arr) {
        char line[512];
        snprintf(line, sizeof line, "  {%s, %s, %d, 0x%llx, 0x%08llx},  // NFD",
                 cstr(r["name"]).c_str(), cstr(r["ver"].isNull() ? pj::Value::str("") : r["ver"]).c_str(),
                 typeCode(r["type"].asString()),
                 (unsigned long long)r["hash64"].asInt(), (unsigned long long)r["hash32"].asInt());
        L.push_back(line);
        ++n;
    }
    L.push_back("};");
    L.push_back("inline const size_t kPairsN = " + std::to_string(n) + ";");
    L.push_back("");
    L.push_back("// Armadillo (hash64,hash32) çiftleri — SpecAbstract _PE_importhash_records_armadillo");
    L.push_back("inline const PairRec kArmadillo[] = {");
    n = 0;
    for (const auto& r : *d["nfd_armadillo"].arr) {
        char line[512];
        snprintf(line, sizeof line, "  {%s, %s, 2, 0x%llx, 0x%08llx},  // NFD-armadillo",
                 cstr(r["name"]).c_str(), cstr(r["ver"].isNull() ? pj::Value::str("") : r["ver"]).c_str(),
                 (unsigned long long)r["hash64"].asInt(), (unsigned long long)r["hash32"].asInt());
        L.push_back(line);
        ++n;
    }
    L.push_back("};");
    L.push_back("inline const size_t kArmadilloN = " + std::to_string(n) + ";");
    L.push_back("");
    L.push_back("// {isim, sürüm, tip, dllIndex(-1=herhangi), posHash} — NFD _PE_importpositionhash_records");
    L.push_back("struct PosRec { const char* name; const char* ver; int type; int idx; uint32_t hash; };");
    L.push_back("inline const PosRec kPos[] = {");
    n = 0;
    for (const auto& r : *d["nfd_poshash"].arr) {
        char line[512];
        snprintf(line, sizeof line, "  {%s, %s, %d, %lld, 0x%08llx},  // NFD-pos",
                 cstr(r["name"]).c_str(), cstr(r["ver"].isNull() ? pj::Value::str("") : r["ver"]).c_str(),
                 typeCode(r["type"].asString()), idx32(r["idx"].asInt()),
                 (unsigned long long)r["hash"].asInt());
        L.push_back(line);
        ++n;
    }
    L.push_back("");
    // DosX hash dict
    static const Re reHash = reCompile("0x[0-9a-fA-F]+");
    static const Re reIdx = reCompile("^(-?\\d+)");
    long n2 = 0;
    for (const auto& r : *d["dosx_hashes"].arr) {
        std::vector<long long> hs;
        std::string raw = r["sigs_raw"].asString();
        for (const auto& hm : reFindAll(reHash, raw)) hs.push_back(strtoll(hm.g[0].c_str(), nullptr, 16));
        long long idx = -1;
        ReMatch im = reMatch(reIdx, pyStrip(raw));
        if (im.ok) idx = strtoll(im.g[1].c_str(), nullptr, 10);
        for (long long h : hs) {
            char line[512];
            snprintf(line, sizeof line, "  {%s, %s, %s, %lld, 0x%08llx},  // DosX",
                     cstr(r["name"]).c_str(), cstr(r["ver"].isNull() ? pj::Value::str("") : r["ver"]).c_str(),
                     "0", idx32(idx), (unsigned long long)(uint32_t)h);
            L.push_back(line);
            ++n2;
        }
    }
    L.push_back("};");
    L.push_back("inline const size_t kPosN = " + std::to_string(n + n2) + ";");
    L.push_back("");
    L.push_back("}} // namespace");
    {
        std::string out;
        for (size_t i = 0; i < L.size(); ++i) { out += L[i]; out += "\n"; }
        if (!writeFileStr(pathJoin(sigDir, "importhash_tables.inc"), out)) return 1;
    }
    {
        long dosxHashCount = 0;
        for (const auto& r : *d["dosx_hashes"].arr)
            dosxHashCount += (long)reFindAll(reHash, r["sigs_raw"].asString()).size();
        printf("importhash_tables.inc: %zu pairs + %zu armadillo + %zu pos\n",
               d["nfd_importhash"].arr->size(), d["nfd_armadillo"].arr->size(),
               d["nfd_poshash"].arr->size() + dosxHashCount);
    }

    // -------------------------------------------------------------------------
    // dosx_tables.inc
    // -------------------------------------------------------------------------
    L.clear();
    L.push_back("// THANOS_PLUS_HARDCORE — DosX .sg sözlük tabloları (otomatik üretim)");
    L.push_back("// Kaynak: DIE db/PE/__GenericHeuristicAnalysis_By_DosX.7.sg (DosX, GPL-2.0)");
    L.push_back("#pragma once");
    L.push_back("namespace thanos { namespace dosx {");
    L.push_back("");
    L.push_back("// Bölüm adı sözlüğü: {isim, sürüm, desen (string veya mini-regex), regexMi}");
    L.push_back("struct NameSig { const char* name; const char* ver; const char* pat; bool isRe; };");
    L.push_back("inline const NameSig kSections[] = {");
    auto dumpNameSig = [&](const pj::Value& rows) {
        long cnt = 0;
        for (const auto& r : *rows.arr) {
            for (const auto& s : sigsOf(r["sigs_raw"].asString())) {
                char line[1024];
                if (s[0] == '/') {
                    snprintf(line, sizeof line, "  {%s, %s, %s, true},",
                             cstr(r["name"]).c_str(),
                             cstr(r["ver"].isNull() ? pj::Value::str("") : r["ver"]).c_str(),
                             cstr(s).c_str());
                } else {
                    pj::Value v;
                    if (!pj::loads(s, v)) continue;   // olmaması gerekir — sadakat için atla
                    snprintf(line, sizeof line, "  {%s, %s, %s, false},",
                             cstr(r["name"]).c_str(),
                             cstr(r["ver"].isNull() ? pj::Value::str("") : r["ver"]).c_str(),
                             cstr(v).c_str());
                }
                L.push_back(line);
                ++cnt;
            }
        }
        return cnt;
    };
    long nSections = dumpNameSig(d["dosx_sections"]);
    L.push_back("};");
    L.push_back("inline const size_t kSectionsN = " + std::to_string(nSections) + ";");
    L.push_back("");
    L.push_back("// Kaynak adı sözlüğü");
    L.push_back("inline const NameSig kResources[] = {");
    long nResources = dumpNameSig(d["dosx_resources"]);
    L.push_back("};");
    L.push_back("inline const size_t kResourcesN = " + std::to_string(nResources) + ";");
    L.push_back("");
    L.push_back("// .NET nesne adı sözlüğü (kod yürütmede yer alan meta veri adları)");
    L.push_back("inline const NameSig kNetObjects[] = {");
    long nNetobj = dumpNameSig(d["dosx_netobj"]);
    L.push_back("};");
    L.push_back("inline const size_t kNetObjectsN = " + std::to_string(nNetobj) + ";");
    L.push_back("");
    L.push_back("// Sahte-bölüm dedektörü: küçük harfli aracı adları = sahte iz");
    L.push_back("inline const NameSig kFakeSections[] = {");
    long nFake = 0;
    for (const auto& r : *d["dosx_fake_sections"].arr) {
        std::string sigSrc = r["sig"].isNull() ? "" : r["sig"].asString();
        for (const auto& s : sigsOf(sigSrc)) {
            char line[1024];
            std::string fname = "fake " + (r["name"].isNull() ? std::string("") : r["name"].asString());
            if (s[0] == '/') {
                snprintf(line, sizeof line, "  {%s, nullptr, %s, true},", cstr(fname).c_str(), cstr(s).c_str());
                L.push_back(line); ++nFake;
            } else {
                pj::Value v;
                if (!pj::loads(s, v)) continue;
                snprintf(line, sizeof line, "  {%s, nullptr, %s, false},", cstr(fname).c_str(), cstr(v).c_str());
                L.push_back(line); ++nFake;
            }
        }
    }
    L.push_back("};");
    L.push_back("inline const size_t kFakeSectionsN = " + std::to_string(nFake) + ";");
    L.push_back("");
    L.push_back("// .NET kripto/sıkıştırma sınıfları (System.Security.Cryptography / System.IO.Compression)");
    {
        std::string a = "inline const char* kNetCryptoClasses[] = {";
        bool first = true;
        for (const auto& x : *d["net_crypto"].arr) { if (!first) a += ", "; a += cstr(x); first = false; }
        a += "};";
        L.push_back(a);
        std::string b = "inline const char* kNetCompressionClasses[] = {";
        first = true;
        for (const auto& x : *d["net_comp"].arr) { if (!first) b += ", "; b += cstr(x); first = false; }
        b += "};";
        L.push_back(b);
    }
    L.push_back("");
    L.push_back("// SFX overlay magic desenleri (DIE gösterimi → hex)");
    L.push_back("struct HexPat { const char* name; const char* hex; };");
    L.push_back("inline const HexPat kSfxOverlay[] = {");
    long nSfxOv = 0;
    for (const auto& p : *d["dosx_sfx_overlay"].arr) {
        std::string h = dieNotationToHex(p.asString());
        if (!h.empty()) {
            std::string label = replaceAll(p.asString(), "\"", "");
            label = label.substr(0, std::min((size_t)20, label.size()));
            char line[512];
            snprintf(line, sizeof line, "  {\"SFX overlay (%s)\", %s},", label.c_str(), cstr(h).c_str());
            L.push_back(line);
            ++nSfxOv;
        }
    }
    L.push_back("};");
    L.push_back("inline const size_t kSfxOverlayN = " + std::to_string(nSfxOv) + ";");
    L.push_back("");
    // SFX EP + packer EP
    auto hexpatList = [&](const pj::Value& pats, const char* arr) -> long {
        L.push_back(std::string("inline const HexPat ") + arr + "[] = {");
        long cnt = 0;
        for (const auto& p : *pats.arr) {
            bool isTuple = p.isArr() && p.arr->size() >= 1;
            std::string pat = isTuple ? (*p.arr)[0].asString() : p.asString();
            std::string h = dieNotationToHex(pat);
            if (!h.empty()) {
                std::string label = (isTuple && p.arr->size() > 1)
                                    ? (*p.arr)[1].asString().substr(0, std::min((size_t)28, (*p.arr)[1].asString().size()))
                                    : "EP pattern";
                char line[512];
                snprintf(line, sizeof line, "  {%s, %s},", cstr(label).c_str(), cstr(h).c_str());
                L.push_back(line);
                ++cnt;
            }
        }
        L.push_back("};");
        L.push_back(std::string("inline const size_t ") + arr + "N = " + std::to_string(cnt) + ";");
        return cnt;
    };
    long n1 = hexpatList(d["dosx_sfx_ep"], "kSfxEP");
    long nPkp = hexpatList(d["dosx_packer_ep"], "kPackerEP");
    L.push_back("");
    L.push_back("// Anti-analizi dize işaretleyicileri (K-atc rules.zip Antidebug_AntiVM — 461 dize)");
    L.push_back("inline const char* kAntiAnalysis[] = {");
    long nAnti = 0;
    for (const auto& s : *d["antidebug_strs"].arr) {
        size_t len = s.asString().size();
        if (3 < len && len < 70) { L.push_back("  " + cstr(s) + ","); ++nAnti; }
    }
    L.push_back("};");
    L.push_back("inline const size_t kAntiAnalysisN = " + std::to_string(nAnti) + ";");
    L.push_back("");
    L.push_back("// Derleyici/paketleyici YARA desenleri (DIE packer_compiler_signatures.yar)");
    L.push_back("inline const HexPat kCompilerHex[] = {");
    long nCompH = 0;
    for (const auto& r : *d["comp_rules"].arr)
        for (const auto& h : *r["hex"].arr)
            if (h.asString().size() >= 16) {
                char line[512];
                snprintf(line, sizeof line, "  {%s, %s},", cstr(r["rule"]).c_str(), cstr(h).c_str());
                L.push_back(line);
                ++nCompH;
            }
    L.push_back("};");
    L.push_back("inline const size_t kCompilerHexN = " + std::to_string(nCompH) + ";");
    L.push_back("inline const char* kCompilerStrs[][2] = {");
    long nCompS = 0;
    for (const auto& r : *d["comp_rules"].arr)
        for (const auto& s : *r["strs"].arr) {
            char line[1024];
            snprintf(line, sizeof line, "  {%s, %s},", cstr(r["rule"]).c_str(), cstr(s).c_str());
            L.push_back(line);
            ++nCompS;
        }
    L.push_back("};");
    L.push_back("inline const size_t kCompilerStrsN = " + std::to_string(nCompS) + ";");
    L.push_back("");
    L.push_back("}} // namespace");
    {
        std::string out;
        for (size_t i = 0; i < L.size(); ++i) { out += L[i]; out += "\n"; }
        if (!writeFileStr(pathJoin(sigDir, "dosx_tables.inc"), out)) return 1;
    }
    // Python aracının stdout'u 'n' değişkenini yeniden kullanır: sfxov alanı aslında
    // kCompilerHex sayısını basar (31) — birebir sadakat için aynen korunur.
    printf("dosx_tables.inc: sections=%d resources=%d netobj=%d fake=%d sfxov=%d sfxep=%d pkep=%d anti=%d compH=%d compS=%d\n",
           (int)d["dosx_sections"].arr->size(), (int)d["dosx_resources"].arr->size(),
           (int)d["dosx_netobj"].arr->size(), (int)d["dosx_fake_sections"].arr->size(),
           (int)nCompH, (int)n1, (int)nPkp, 0, 0, 0);

    // -------------------------------------------------------------------------
    // peid_master_v3.sig (PE) + die_fmt_sigs.sig (çok-biçimli)
    // -------------------------------------------------------------------------
    std::string txt;
    if (!readText(pathJoin(sigDir, "peid_master_v3.sig"), txt)) { fprintf(stderr, "peid_master_v3.sig yok\n"); return 1; }
    struct Block { std::string name, sig, ep, fmt; };
    std::vector<Block> blocks;
    {
        static const Re reBlk = reCompile("\\[([^\\n]+?)\\]\\nsignature = ([0-9A-F? ]+?)\\nep_only = (true|false)\\n(?:; format = (\\w+)\\n)?");
        for (const auto& m : reFindAll(reBlk, txt))
            blocks.push_back({m.g[1], m.g[2], m.g[3], m.g[4]});
    }
    std::vector<Block> peOut;
    std::map<std::string, std::vector<Block>> fmtOut;
    for (const auto& b : blocks) {
        if (!b.fmt.empty() && b.fmt != "pe") fmtOut[b.fmt].push_back(b);
        else peOut.push_back(b);
    }
    {
        std::string out;
        out += fmt("; THANOS_PLUS_HARDCORE master PE imza DB v3 — %zu PE imzasi\n", peOut.size());
        out += "; v2 master (7.084) + cylance long/short + DIE userdb + tum DIE .sg PE compareEP\n";
        for (const auto& b : peOut)
            out += "[" + b.name + "]\nsignature = " + spacedHex(b.sig) + "\nep_only = " + b.ep + "\n";
        if (!writeFileStr(pathJoin(sigDir, "peid_master_v3.sig"), out)) return 1;
    }
    {
        std::string out;
        size_t total = 0;
        for (auto& kv : fmtOut) total += kv.second.size();
        out += fmt("; THANOS_PLUS_HARDCORE — DIE .sg cok-bicimli EP desenleri — %zu imza\n", total);
        for (const auto& kv : fmtOut) {   // std::map → anahtar sıralı (Python sorted(items))
            out += fmt("; ---- format = %s (%zu) ----\n", kv.first.c_str(), kv.second.size());
            for (const auto& b : kv.second)
                out += "[" + b.name + "]\nsignature = " + spacedHex(b.sig) + "\nep_only = " + b.ep + "\n; format = " + kv.first + "\n";
        }
        // sabit-ofsetli compare() desenleri
        long nCmp = 0;
        auto isDigits = [](const std::string& s) {
            if (s.empty()) return false;
            for (char c : s) if (!(c >= '0' && c <= '9')) return false;
            return true;
        };
        for (const auto& c : *d["all_cmp"].arr) {
            std::string off = c["off"].asString();
            std::string stripped = off;
            if (!stripped.empty() && stripped[0] == '-') stripped = stripped.substr(1);
            if (isDigits(stripped) || startsWith(off, "0x")) {
                std::string nm = c["names"].arr->empty() ? "" : (*c["names"].arr)[0].asString();
                nm = nm.substr(0, std::min((size_t)48, nm.size()));
                std::string offShort = off.substr(0, std::min((size_t)10, off.size()));
                out += "[DIE " + nm + " @" + offShort + "]\nsignature = " + spacedHex(c["sig"].asString())
                     + "\nep_only = false\n; format = " + c["fmt"].asString() + "\n";
                ++nCmp;
            }
        }
        if (!writeFileStr(pathJoin(sigDir, "die_fmt_sigs.sig"), out)) return 1;
        printf("peid_master_v3.sig (PE): %zu\n", peOut.size());
        std::string fmtStr = "{";
        bool first = true;
        for (auto& kv : fmtOut) {
            if (!first) fmtStr += ", ";
            fmtStr += "'" + kv.first + "': " + std::to_string(kv.second.size());
            first = false;
        }
        fmtStr += "}";
        printf("die_fmt_sigs.sig: %s +%ld const-offset cmp\n", fmtStr.c_str(), nCmp);
    }
    return 0;
}

} // namespace gen_inc
