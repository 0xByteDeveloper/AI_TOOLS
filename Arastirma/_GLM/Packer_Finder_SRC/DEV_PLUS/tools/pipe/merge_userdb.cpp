// ============================================================================
// merge_userdb.cpp — tools/pipe — "thanos_pipe merge-userdb"
// Python tools/merge_userdb.py v2'nin birebir C++ portu.
// Kategori 12'deki TÜM PEiD imza DB'lerini tek master'da birleştirir:
//   * yarım-bayt (nibble) joker '?X'/'X?' KORUNUR (v1'de sessizce atılıyordu)
//   * FFRI-kanıtlı FP kara listesi (yodas_Protector_v1033)
//   * ELF imzaları '; format = elf' etiketiyle
//   * fatrolls UPXSignatures.h (ARTeam) + DIE .sg compareEP çıkarımı
//   * K-atc peid.yar — rules.zip İÇİNDEN okunur (bağımlılıksız ZIP+inflate)
// ============================================================================
#include "pipe_util.hpp"
#include "pjson.hpp"
#include "ziparc.hpp"
#include <iostream>
#include <map>
#include <set>

using namespace pu;

namespace merge_userdb {

struct Src { std::string path, label; int prio; std::string lic; };

static const std::vector<Src> SRC_USERDB(const std::string& DEV) {
    return {
        {pathJoin(DEV, "packing-box__peid/src/peid/db/userdb.txt"), "packing-box/peid", 10, "GPL-3.0 (BobSoft/PEiDTab/ExeinfoPe/PEV)"},
        {pathJoin(DEV, "neoz__peid-rs/userdb.txt"), "neoz/peid-rs", 9, "userdb, BobSoft 2023 rev"},
        {pathJoin(DEV, "horsicq__Detect-It-Easy/peid_rules/PE/packer.userdb.txt"), "horsicq/DIE peid_rules", 8, "MIT"},
        {pathJoin(DEV, "horsicq__Detect-It-Easy/peid_rules/PE/protector.userdb.txt"), "horsicq/DIE peid_rules", 8, "MIT"},
        {pathJoin(DEV, "horsicq__Detect-It-Easy/peid_rules/PE/protection.userdb.txt"), "horsicq/DIE peid_rules", 8, "MIT"},
        {pathJoin(DEV, "horsicq__Detect-It-Easy/peid_rules/PE/installer.userdb.txt"), "horsicq/DIE peid_rules", 8, "MIT"},
        {pathJoin(DEV, "horsicq__Detect-It-Easy/peid_rules/PE/compiler.userdb.txt"), "horsicq/DIE peid_rules", 8, "MIT"},
        {pathJoin(DEV, "horsicq__Detect-It-Easy/peid_rules/PE/file_format.userdb.txt"), "horsicq/DIE peid_rules", 8, "MIT"},
        {pathJoin(DEV, "horsicq__Detect-It-Easy/peid_rules/PE/joiner.userdb.txt"), "horsicq/DIE peid_rules", 8, "MIT"},
        {pathJoin(DEV, "horsicq__Detect-It-Easy/peid_rules/PE/overlay.userdb.txt"), "horsicq/DIE peid_rules", 8, "MIT"},
        {pathJoin(DEV, "horsicq__Detect-It-Easy/peid_rules/PE/sfx_archive.userdb.txt"), "horsicq/DIE peid_rules", 8, "MIT"},
        {pathJoin(DEV, "wesinator__PEiD-signature-improved/userdb.ini"), "wesinator/PEiD-signature-improved", 7, "cleaned userdb"},
        {pathJoin(DEV, "AidoWedo__PEid-Updated-Userdb/userdb.txt"), "AidoWedo/PEid-Updated-Userdb", 6, "SANS update"},
        {pathJoin(DEV, "wolfram77web__app-peid/userdb.txt"), "wolfram77web/app-peid", 5, "PEiD v0.95 original"},
        {pathJoin(DEV, "ynadji__peid/userdb.txt"), "ynadji/peid", 5, "BobSoft lineage"},
        {pathJoin(DEV, "libcrack__python-peid/data/userdb.txt"), "libcrack/python-peid", 4, "SANS jclausing"},
        {pathJoin(DEV, "cylance__PyPackerDetect/deps/peid/signatures_short.txt"), "cylance/PyPackerDetect short", 3, "AGPL-3.0"},
        {pathJoin(DEV, "cylance__PyPackerDetect/deps/peid/signatures_long.txt"), "cylance/PyPackerDetect long", 2, "AGPL-3.0"},
        // ---- v2: v1'de hiç alınmamış kaynaklar ----
        {pathJoin(DEV, "mesaleh__PackiD/userdb.txt"), "mesaleh/PackiD", 4, "özgün PackiD DB (4.319)"},
        {pathJoin(DEV, "tavris__Python-PEiD/data/UserDB.TXT"), "tavris/Python-PEiD UserDB", 5, "Neil HippieKiller/BobSoft"},
        {pathJoin(DEV, "tavris__Python-PEiD/data/userdb.txt"), "tavris/Python-PEiD userdb", 4, "SANS hattı"},
    };
}

struct UdbRec { std::string name; std::vector<std::string> sig; bool ep = false, sec = false; std::string fmt = "pe"; };

static bool hexre2(const std::string& t) {   // ^[0-9A-Fa-f?]{2}$
    if (t.size() != 2) return false;
    for (char c : t) {
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f') || c == '?')) return false;
    }
    return true;
}
static bool isNibble(const std::string& t) { // ^[0-9A-F]\?|\?[0-9A-F]$ (re.match → baştan)
    auto hx = [](char c) { return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F'); };
    if (t.size() == 2 && hx(t[0]) && t[1] == '?') return true;
    if (t.size() == 2 && t[0] == '?' && hx(t[1])) return true;
    return false;
}
static bool isBlacklisted(const std::string& name) {
    static const Re rx = reCompile("yodas_Protector_v1033", /*icase=*/true);
    return (bool)reSearch(rx, name);
}
static bool anyTokenNibble(const std::vector<std::string>& toks) {
    for (const auto& t : toks) if (isNibble(t)) return true;
    return false;
}
static std::vector<std::string> canonTokens(std::vector<std::string> t) {
    while (!t.empty() && t.back() == "??") t.pop_back();
    return t;
}

// PEiD userdb ayrıştırıcı — v2 semantiği: geçersiz tokenli satır ATILIR (v1 kaydırıyordu)
static std::pair<std::vector<UdbRec>, long> parseUserdb(const std::string& path) {
    std::vector<UdbRec> out;
    long bad = 0;
    std::string txt;
    if (!readTextIgnore(path, txt)) return {out, bad};
    static const Re reFmt = reCompile(";\\s*format\\s*=\\s*(\\w+)");
    static const Re reSig = reCompile("signature\\s*=\\s*(.*)");
    static const Re reEp  = reCompile("ep_only\\s*=\\s*(\\w+)");
    static const Re reSec = reCompile("section_start_only\\s*=\\s*(\\w+)");

    std::string name, fmt = "pe";
    std::vector<std::string> sig;
    bool hasName = false, epOnly = false, secStart = false, sigEmpty = true;
    auto flush = [&]() {
        if (hasName && !sigEmpty) {
            UdbRec r; r.name = pyStrip(name); r.sig = sig; r.ep = epOnly; r.sec = secStart; r.fmt = fmt;
            out.push_back(std::move(r));
        }
        name.clear(); sig.clear(); hasName = false; epOnly = false; secStart = false; fmt = "pe"; sigEmpty = true;
    };
    size_t pos = 0;
    while (pos <= txt.size()) {
        size_t nl = txt.find('\n', pos);
        std::string line = txt.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
        // Python: for line in f → satır sonu \n kalır ama s=line.strip() → temiz
        std::string s = pyStrip(line);
        if (!s.empty()) {
            if (s[0] == ';') {
                ReMatch m = reMatch(reFmt, s);
                if (m.ok) fmt = toLower(m.g[1]);
            } else if (s.front() == '[' && s.back() == ']') {
                flush();
                name = s.substr(1, s.size() - 2);
                hasName = true;
            } else if (hasName) {
                ReMatch m = reMatch(reSig, s);
                if (m.ok) {
                    auto toks = pySplitWs(m.g[1]);
                    bool good = !toks.empty();
                    for (auto& t : toks) { t = toUpper(t); if (!hexre2(t)) good = false; }
                    if (!good) { bad += 1; sig.clear(); sigEmpty = true; }
                    else { for (auto& t : toks) sig.push_back(t); sigEmpty = false; }
                } else if ((m = reMatch(reEp, s)).ok) {
                    std::string v = toLower(m.g[1]);
                    epOnly = (v == "true" || v == "1" || v == "yes");
                } else if ((m = reMatch(reSec, s)).ok) {
                    std::string v = toLower(m.g[1]);
                    secStart = (v == "true" || v == "1" || v == "yes");
                }
            }
        }
        if (nl == std::string::npos) break;
        pos = nl + 1;
    }
    flush();
    return {out, bad};
}

// UPXSignatures.h: çiftler halinde "hex" ardından "[name]"
static std::vector<UdbRec> parseFatrolls(const std::string& path) {
    std::vector<UdbRec> out;
    std::string txt;
    if (!readTextIgnore(path, txt)) return out;
    static const Re reQ = reCompile("\"([^\"]*)\"");
    auto items = reFindAll(reQ, txt);
    for (size_t i = 0; i + 1 < items.size(); i += 2) {
        std::string hx = pyStrip(items[i].g[1]), nm = pyStrip(items[i + 1].g[1]);
        if (hx.empty() || !startsWith(nm, "[")) continue;
        hx = replaceAll(hx, " ", "");
        if (hx.size() % 2) continue;
        bool ok = !hx.empty();
        for (char c : hx)
            if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f') || c == '?')) { ok = false; break; }
        if (!ok) continue;
        std::vector<std::string> toks;
        for (size_t k = 0; k < hx.size(); k += 2) toks.push_back(toUpper(hx.substr(k, 2)));
        std::string name = pyStripChars(nm, "[]");
        UdbRec r; r.name = "UPX stub " + name + " (ARTeam)"; r.sig = toks; r.ep = true; r.fmt = "pe";
        out.push_back(std::move(r));
    }
    return out;
}

// K-atc peid.yar — pe.entry_point koşullu kuralları userdb'ye çevirir
struct YarResult { std::vector<UdbRec> recs; long conv = 0, skipped = 0, total = 0; };
static YarResult parsePeidYar(const std::string& text) {
    YarResult yr;
    static const Re reRule = reCompile("rule\\s+([\\w:]+)\\s*(?::\\s*[\\w\\s]+)?\\{([\\s\\S]*?)\\n\\}");
    static const Re reStr = reCompile("\\$(\\w+)\\s*=\\s*\\{([^}]*)\\}");
    for (const auto& m : reFindAll(reRule, text)) {
        const std::string& rname = m.g[1];
        const std::string& body = m.g[2];
        yr.total++;
        std::vector<std::pair<std::string, std::vector<std::string>>> hexstrs;
        bool ok = true;
        for (const auto& sm : reFindAll(reStr, body)) {
            auto toks = pySplitWs(pyStrip(sm.g[2]));
            for (auto& t : toks) t = toUpper(t);
            bool good = !toks.empty();
            for (auto& t : toks) if (!hexre2(t)) good = false;
            if (good) hexstrs.push_back({sm.g[1], toks});
            else ok = false;
        }
        // condition: satır sonu kadar — boşluk-normalize
        std::string cond;
        size_t cp = body.find("condition:");
        if (cp != std::string::npos) {
            std::string rest = body.substr(cp + 9);
            auto parts = pySplitWs(rest);
            for (size_t i = 0; i < parts.size(); ++i) { if (i) cond += " "; cond += parts[i]; }
        }
        if (!ok || hexstrs.empty()) { yr.skipped++; continue; }
        static const Re reAt = reCompile("\\$\\w+\\s+at\\s+pe\\.entry_point");
        std::string name = replaceAll(rname, "_", " ");
        name = pyStrip(name);
        if ((bool)reSearch(reAt, cond) && hexstrs.size() == 1) {
            UdbRec r; r.name = name; r.sig = hexstrs[0].second; r.ep = true; r.fmt = "pe";
            yr.recs.push_back(std::move(r)); yr.conv++;
        } else if (contains(cond, "for any of ($*)") && contains(cond, "pe.entry_point")) {
            for (auto& hs : hexstrs) {
                UdbRec r; r.name = name; r.sig = hs.second; r.ep = true; r.fmt = "pe";
                yr.recs.push_back(std::move(r));
            }
            yr.conv++;
        } else yr.skipped++;
    }
    return yr;
}

// ---------------------------------------------------------------------------
struct MergedRec {
    std::string name, source, fmt;
    std::vector<std::string> sig;
    bool ep = false, sec = false;
    int prio = 0;
    std::string license;
    std::vector<std::string> aliases;
};
struct MergeKey { std::vector<std::string> toks; std::string fmt; bool operator<(const MergeKey& o) const {
    if (toks != o.toks) return toks < o.toks;
        return fmt < o.fmt; } };

int run(const std::string& devDir, const std::string& thanosDir,
        const std::string& yaraZip) {
    std::string outDir = pathJoin(thanosDir, "signatures");
    makeDirs(outDir);
    std::string dieEpSrc = pathJoin(outDir, "die_ep_sigs.txt");
    std::string fatrollsSrc = pathJoin(devDir, "fatrolls__UpxPackerDetector/UPXSignatures.h");

    std::map<MergeKey, size_t> index;
    std::vector<MergedRec> merged;
    long totalParsed = 0, dupMerged = 0, fpBlacklisted = 0, nibbleKept = 0;
    pj::Value sources = pj::Value::array();

    auto add = [&](const UdbRec& rec, const std::string& src, int prio, const std::string& lic) {
        if (isBlacklisted(rec.name)) { fpBlacklisted++; return; }
        totalParsed++;
        MergeKey key{canonTokens(rec.sig), rec.fmt.empty() ? "pe" : rec.fmt};
        if (key.toks.empty()) return;
        if (anyTokenNibble(key.toks)) nibbleKept++;
        auto it = index.find(key);
        if (it != index.end()) {
            MergedRec& e = merged[it->second];
            if (prio > e.prio) { e.aliases.push_back(e.name); e.name = rec.name; e.prio = prio; e.source = src; }
            else e.aliases.push_back(rec.name);
            if (rec.ep) e.ep = true;
            if (rec.sec) e.sec = true;
            dupMerged++;
            return;
        }
        MergedRec e;
        e.name = rec.name; e.sig = key.toks; e.ep = rec.ep; e.sec = rec.sec;
        e.fmt = rec.fmt.empty() ? "pe" : rec.fmt; e.source = src; e.prio = prio; e.license = lic;
        index[key] = merged.size();
        merged.push_back(std::move(e));
    };

    for (const auto& src : SRC_USERDB(devDir)) {
        if (!pathExists(src.path)) { printf("  !! yok, atlandi: %s\n", src.path.c_str()); continue; }
        auto pr = parseUserdb(src.path);
        size_t before = merged.size();
        for (auto& r : pr.first) add(r, src.label, src.prio, src.lic);
        pj::Value s = pj::Value::object();
        s.set("label", pj::Value::str(src.label));
        s.set("file", pj::Value::str(baseName(src.path)));
        s.set("parsed", pj::Value::integer((long long)pr.first.size()));
        s.set("bad_blocks", pj::Value::integer(pr.second));
        s.set("new_unique", pj::Value::integer((long long)(merged.size() - before)));
        s.set("priority", pj::Value::integer(src.prio));
        s.set("license", pj::Value::str(src.lic));
        sources.push(std::move(s));
        printf("  %-42s ayristirilan=%5zu  yeni-ozgun=%5zu\n", src.label.c_str(), pr.first.size(), merged.size() - before);
    }

    if (pathExists(fatrollsSrc)) {
        auto recs = parseFatrolls(fatrollsSrc);
        size_t before = merged.size();
        for (auto& r : recs) add(r, "fatrolls/UpxPackerDetector (ARTeam)", 6, "UPX stub EP imzaları");
        pj::Value s = pj::Value::object();
        s.set("label", pj::Value::str("fatrolls/UpxPackerDetector"));
        s.set("parsed", pj::Value::integer((long long)recs.size()));
        s.set("new_unique", pj::Value::integer((long long)(merged.size() - before)));
        sources.push(std::move(s));
        printf("  %-42s ayristirilan=%5zu  yeni-ozgun=%5zu\n", "fatrolls/UpxPackerDetector (ARTeam)", recs.size(), merged.size() - before);
    }

    if (pathExists(dieEpSrc)) {
        auto pr = parseUserdb(dieEpSrc);
        size_t before = merged.size();
        for (auto& r : pr.first) add(r, "DIE .sg compareEP (4 fork)", 7, "MIT — horsicq/0netdbg/JNACHO2001/sunzu94");
        pj::Value s = pj::Value::object();
        s.set("label", pj::Value::str("DIE .sg compareEP çıkarımı"));
        s.set("parsed", pj::Value::integer((long long)pr.first.size()));
        s.set("new_unique", pj::Value::integer((long long)(merged.size() - before)));
        sources.push(std::move(s));
        printf("  %-42s ayristirilan=%5zu  yeni-ozgun=%5zu\n", "DIE .sg compareEP (4 fork)", pr.first.size(), merged.size() - before);
    }

    // K-atc peid.yar — rules.zip içinden (bağımlılıksız ZIP okuma)
    if (pathExists(yaraZip)) {
        ziparc::Archive z;
        if (z.open(yaraZip)) {
            const ziparc::Entry* e = z.find("rules/Packers/peid.yar");
            if (e) {
                std::vector<uint8_t> raw;
                if (z.extract(*e, raw)) {
                    std::string text = pu::utf8Ignore(pu::translateNewlines(std::string((const char*)raw.data(), raw.size())));
                    YarResult yr = parsePeidYar(text);
                    size_t before = merged.size();
                    for (auto& r : yr.recs) add(r, "K-atc/PEiD peid2yara (11 kaynak)", 1, "YARA rules by Jaume Martin");
                    pj::Value s = pj::Value::object();
                    s.set("label", pj::Value::str("K-atc/PEiD peid.yar"));
                    s.set("parsed", pj::Value::integer((long long)yr.recs.size()));
                    s.set("rules_total", pj::Value::integer(yr.total));
                    s.set("rules_converted", pj::Value::integer(yr.conv));
                    s.set("rules_skipped", pj::Value::integer(yr.skipped));
                    s.set("new_unique", pj::Value::integer((long long)(merged.size() - before)));
                    sources.push(std::move(s));
                    printf("  K-atc/PEiD peid.yar kural=%ld cevrilen=%ld yeni-ozgun=%zu\n",
                           yr.total, yr.conv, merged.size() - before);
                }
            } else printf("  !! rules.zip icinde peid.yar yok\n");
        } else printf("  !! rules.zip acilamadi: %s\n", yaraZip.c_str());
    }

    static const char* FAM[] = {"vmprotect","upx","aspack","themida","winlicense","enigma","mpress","pecompact","pec2",
        "nspack","petite","fsg","mew","rlpack","upack","obsidium","pelock","telock","armadillo",
        "molebox","neolite","expressor","exe32pack","jdpack","bero","packman","yoda","pespin",
        "starforce","svkp","wwpack","asprotect","nsis","installshield","autoit",
        "confuserex","smartassembly","reactor","eazfuscator","agile","babel","crypto","execryptor",
        "asprotect","safedisc","securom","acprotect","zprotect"};

    // Counter — ekleme sırası korunur, most_common: sayı DESC (kararlı)
    std::vector<std::pair<std::string, long>> famCounter;
    auto famBump = [&](const std::string& f) {
        for (auto& kv : famCounter) if (kv.first == f) { kv.second++; return; }
        famCounter.push_back({f, 1});
    };
    for (const auto& e : merged) {
        std::string low = toLower(e.name);
        bool found = false;
        for (const char* f : FAM) {
            if (contains(low, f)) { famBump(f); found = true; break; }
        }
        if (!found) famBump("(diğer)");
    }
    std::stable_sort(famCounter.begin(), famCounter.end(),
                     [](const auto& a, const auto& b) { return a.second > b.second; });

    long epCount = 0, secCount = 0, elfCount = 0, maxLen = 0;
    for (const auto& e : merged) {
        if (e.ep) epCount++;
        if (e.sec) secCount++;
        if (e.fmt == "elf") elfCount++;
        if ((long)e.sig.size() > maxLen) maxLen = (long)e.sig.size();
    }

    std::string master = pathJoin(outDir, "peid_master.sig");
    std::string out;
    out += "; ======================================================================\n";
    out += "; THANOS+ Master PEiD Signature Database v2\n";
    out += "; Packer Tespit & Analiz kategorisindeki 95 GitHub deposundan birleştirildi\n";
    out += fmt("; Toplam özgün imza: %zu  (EP: %ld, tam-dosya: %zu, bölüm-başı: %ld, ELF: %ld)\n",
               merged.size(), epCount, merged.size() - epCount - secCount, secCount, elfCount);
    out += fmt("; En uzun imza: %ld bayt · Yarım-bayt jokerli imza: %ld\n", maxLen, nibbleKept);
    out += "; Üretim: tools/pipe/merge_userdb.cpp (thanos_pipe merge-userdb) — Python'sız\n";
    out += "; Biçim: klasik PEiD userdb + '?X'/'X?' yarım-bayt joker (PackiD/DIE uyumlu)\n";
    out += "; FP kara listesi: FFRI kanıtlı imzalar çıkarıldı (yodas_Protector_v1033)\n";
    out += "; ----------------------------------------------------------------------\n";
    for (size_t i = 0; i < sources.arr->size(); ++i) {
        const pj::Value& s = (*sources.arr)[i];
        out += fmt("; kaynak: %s  (ayrıştırılan=%lld, yeni-özgün=%lld)\n",
                   s["label"].asString().c_str(), s["parsed"].asInt(), s["new_unique"].asInt());
    }
    out += "; ======================================================================\n\n";
    std::vector<const MergedRec*> order;
    for (const auto& e : merged) order.push_back(&e);
    std::stable_sort(order.begin(), order.end(),
                     [](const MergedRec* a, const MergedRec* b) { return toUpper(a->name) < toUpper(b->name); });
    for (const MergedRec* e : order) {
        out += "[" + e->name + "]\n";
        out += "; src=" + e->source + "\n";
        out += "signature = ";
        for (size_t i = 0; i < e->sig.size(); ++i) { if (i) out += " "; out += e->sig[i]; }
        out += "\n";
        out += std::string("ep_only = ") + (e->ep ? "true" : "false") + "\n";
        if (e->sec) out += "section_start_only = true\n";
        if (e->fmt != "pe") out += "; format = " + e->fmt + "\n";
        out += "\n";
    }
    if (!writeFileStr(master, out)) { fprintf(stderr, "yazilamadi: %s\n", master.c_str()); return 1; }

    pj::Value stats = pj::Value::object();
    stats.set("version", pj::Value::integer(2));
    stats.set("total_unique", pj::Value::integer((long long)merged.size()));
    stats.set("ep_only", pj::Value::integer(epCount));
    stats.set("section_start", pj::Value::integer(secCount));
    stats.set("full_file", pj::Value::integer((long long)merged.size() - epCount - secCount));
    stats.set("elf_sigs", pj::Value::integer(elfCount));
    stats.set("max_sig_len", pj::Value::integer(maxLen));
    stats.set("dup_merged", pj::Value::integer(dupMerged));
    stats.set("total_parsed", pj::Value::integer(totalParsed));
    stats.set("fp_blacklisted", pj::Value::integer(fpBlacklisted));
    stats.set("nibble_wildcard_sigs", pj::Value::integer(nibbleKept));
    pj::Value fams = pj::Value::object();
    for (auto& kv : famCounter) fams.set(kv.first, pj::Value::integer(kv.second));
    stats.set("families", std::move(fams));
    stats.set("sources", std::move(sources));
    if (!writeFileStr(pathJoin(outDir, "master_stats.json"), pj::dumps(stats, 1))) return 1;   // Python json.dump: sondaki \n YOK

    printf("\n=== MASTER DB v2: %zu ozgun imza ===\n", merged.size());
    printf("  EP-anchored : %ld\n", epCount);
    printf("  tam-dosya   : %zu\n", merged.size() - epCount - secCount);
    printf("  bolum-basi  : %ld\n", secCount);
    printf("  ELF imzasi  : %ld\n", elfCount);
    printf("  en uzun     : %ld bayt\n", maxLen);
    printf("  yarim-joker : %ld imza (v1'de bozuluyordu — artık korunur)\n", nibbleKept);
    printf("  FP kara liste: %ld kayıt çıkarıldı\n", fpBlacklisted);
    printf("  dedup       : %ld (toplam ayrıştırılan %ld)\n", dupMerged, totalParsed);
    struct stat st; stat(master.c_str(), &st);
    printf("  boyut       : %.2f MB\n", st.st_size / 1024.0 / 1024.0);
    return 0;
}

} // namespace merge_userdb
