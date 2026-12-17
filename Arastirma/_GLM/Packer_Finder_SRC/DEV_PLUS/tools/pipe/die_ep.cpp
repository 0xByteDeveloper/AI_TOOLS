// ============================================================================
// die_ep.cpp — tools/pipe — "thanos_pipe die-ep"
// Python tools/extract_die_ep.py'nin birebir C++ portu (v1.0'dan beri aynı
// algoritma; die_ep_sigs.txt üretir — merge-userdb girdisi).
//
// DIE .sg biçimi: her karakter bir nibble; '.' = joker nibble;
// 'text' kesimleri literal ASCII baytlar; compareEP(hex, N) → N adet ?? öneki.
// Somut-bayt oranı eşiği: toplam ≥ 6 bayt, somut ≥ 4 bayt.
// ============================================================================
#include "pipe_util.hpp"
#include <map>
#include <set>
#include <iostream>

using namespace pu;

namespace die_ep {

// 'text' → ASCII baytlar; hex çiftleri → bayt; '.' → nibble joker.
// Dönen: token listesi (her token 2 karakter: 'XX', '??', '?X', 'X?')
static std::vector<std::string> parseDieString(const std::string& s) {
    std::vector<std::string> toks;
    // parçalara ayır: ('hex'|'ascii')
    std::vector<std::pair<std::string, std::string>> parts;
    size_t i = 0;
    while (i < s.size()) {
        if (s[i] == '\'') {
            size_t j = s.find('\'', i + 1);
            if (j == std::string::npos) { parts.push_back({"hex", s.substr(i)}); break; }
            parts.push_back({"ascii", s.substr(i + 1, j - i - 1)});
            i = j + 1;
        } else {
            size_t j = s.find('\'', i);
            if (j == std::string::npos) { parts.push_back({"hex", s.substr(i)}); break; }
            parts.push_back({"hex", s.substr(i, j - i)});
            i = j;
        }
    }
    static const char* HEXD = "0123456789ABCDEF";
    for (const auto& pr : parts) {
        if (pr.first == "ascii") {
            for (char ch : pr.second) {
                char b[3]; b[0] = HEXD[((unsigned char)ch >> 4) & 0xF];
                b[1] = HEXD[(unsigned char)ch & 0xF]; b[2] = 0;
                toks.push_back(b);
            }
        } else {
            std::string content = replaceAll(pr.second, " ", "");
            for (size_t k = 0; k + 1 < content.size() || (content.size() >= 2 && k + 1 == content.size()); k += 2) {
                if (k + 1 >= content.size()) break;   // yarım bayt sarkması — son nibble atılır (DIE'de nadiren)
                char hi = content[k], lo = content[k + 1];
                auto norm = [&](char c) -> char {
                    if (c == '.') return '?';
                    if (c >= 'a' && c <= 'f') return (char)(c - 32);
                    return c;
                };
                char b[3]; b[0] = norm(hi); b[1] = norm(lo); b[2] = 0;
                toks.push_back(b);
            }
        }
    }
    return toks;
}

static bool validToken(const std::string& t) {
    if (t.size() != 2) return false;
    for (char c : t) {
        if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || c == '?') continue;
        return false;
    }
    return true;
}

struct Rec {
    std::string name;
    std::vector<std::string> sig;
    bool elf = false;
    std::string type, file;
};

static void extractRepo(const std::string& repoDir,
                         std::vector<Rec>& out,
                         std::map<std::vector<std::string>, size_t>& seen,
                         long& nTooShort) {
    auto files = globSorted(pathJoin(repoDir, "db/PE"), ".sg");
    auto elfFiles = globSorted(pathJoin(repoDir, "db/ELF"), ".sg");
    files.insert(files.end(), elfFiles.begin(), elfFiles.end());
    // Python: sorted(glob(db/PE/*.sg)) + sorted(glob(db/ELF/*.sg)) — aynı birleşim
    static const Re reMeta = reCompile("meta\\(\\s*\"([^\"]+)\"\\s*,\\s*\"([^\"]+)\"");
    static const Re reCmpEp = reCompile("(?:PE|ELF)\\.compareEP\\(\\s*\"([^\"]*)\"\\s*(?:,\\s*([^)]+?))?\\)");
    static const Re reNum = reCompile("^\\s*(\\d+)");
    for (const auto& sg : files) {
        std::string txt;
        if (!readTextIgnore(sg, txt)) continue;
        // meta satırları: meta("packer", "UPX");  meta("protector", "Name", "version");
        auto metas = reFindAll(reMeta, txt);
        std::string mtype = metas.empty() ? "" : metas[0].g[1];
        std::string mname = metas.empty() ? baseName(sg) : metas[0].g[2];
        bool isElf = contains(sg, "/db/ELF/");
        for (const auto& m : reFindAll(reCmpEp, txt)) {
            const std::string& hexstr = m.g[1];
            std::string offexpr = m.g.size() > 2 ? m.g[2] : "";
            long off = 0;
            if (!offexpr.empty()) {
                ReMatch om = reMatch(reNum, offexpr);
                if (om.ok) off = strtol(om.g[1].c_str(), nullptr, 10);
                else continue;   // karmaşık ifade (EP.compareEP iç içe) — atla
            }
            std::vector<std::string> toks = parseDieString(hexstr);
            for (long k = 0; k < off; ++k) toks.insert(toks.begin(), "??");
            std::vector<std::string> ok;
            for (auto& t : toks) if (validToken(t)) ok.push_back(t);
            toks.swap(ok);
            long concrete = 0;
            for (auto& t : toks) if (!contains(t, "?")) ++concrete;
            if ((long)toks.size() < 6 || concrete < 4) { ++nTooShort; continue; }
            while (!toks.empty() && toks.back() == "??") toks.pop_back();
            if (toks.empty()) continue;
            std::string base = baseName(sg);
            if (endsWith(base, ".sg")) base = base.substr(0, base.size() - 3);
            std::string fam = (!mname.empty() && !startsWith(mname, "(")) ? mname : (!mname.empty() ? mname : base);
            std::string name = "DIE " + fam + " [" + base + "]";
            if (!seen.count(toks)) {
                seen[toks] = out.size();
                Rec rec{name, toks, isElf, mtype, base};
                out.push_back(std::move(rec));
            }
        }
    }
}

int run(const std::string& devDir, const std::string& masterFile, const std::string& outFile) {
    long nTooShort = 0;
    std::vector<Rec> recs;                        // ekleme sırası KORUNUR (Python dict gibi)
    std::map<std::vector<std::string>, size_t> seen;
    const char* repos[] = {"horsicq__Detect-It-Easy", "0netdbg__Detect-It-Easy",
                           "JNACHO2001__Detect-It-Easy", "sunzu94__Detect-It-Easy"};
    for (const char* repo : repos) {
        std::string d = pathJoin(devDir, repo);
        if (isDir(pathJoin(d, "db"))) {
            size_t before = recs.size();
            extractRepo(d, recs, seen, nTooShort);
            printf("  %s: +%zu ozgun (toplam %zu)\n", repo, recs.size() - before, recs.size());
        }
    }
    long nElf = 0, nPe = 0;
    for (const auto& r : recs) (r.elf ? nElf : nPe)++;
    printf("  PE desen: %ld  ELF desen: %ld  (cok kisa atlanan: %ld)\n", nPe, nElf, nTooShort);

    // mevcut master DB ile dedup (kanonik anahtar: sondaki ?? atılmış dizi)
    std::set<std::vector<std::string>> master;
    if (pathExists(masterFile)) {
        std::string txt;
        if (readText(masterFile, txt)) {
            static const Re reSig = reCompile("signature\\s*=\\s*(.*)");
            std::string cur;
            size_t pos = 0;
            while (pos < txt.size()) {
                size_t nl = txt.find('\n', pos);
                std::string line = pyStrip(txt.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos));
                ReMatch m = reMatch(reSig, line);
                if (m.ok) {
                    std::vector<std::string> t;
                    for (auto& x : pySplitWs(m.g[1])) t.push_back(toUpper(x));
                    while (!t.empty() && t.back() == "??") t.pop_back();
                    master.insert(t);
                }
                pos = (nl == std::string::npos) ? txt.size() : nl + 1;
            }
        }
    }
    long dup = 0;
    std::string out;
    out += "; ======================================================================\n";
    out += "; THANOS+ — DIE .sg compareEP deseni çıkarımı\n";
    out += fmt("; %zu özgün EP deseni (PE: %ld, ELF: %ld)\n", recs.size(), nPe, nElf);
    out += "; Kaynak: horsicq/Detect-It-Easy + fork'ları (0netdbg, JNACHO2001, sunzu94)\n";
    out += "; Biçim: userdb — '?X'/'X?' yarım-bayt joker (PackiD/DIE uyumlu)\n";
    out += "; ======================================================================\n\n";
    std::vector<const Rec*> order;
    for (const auto& r : recs) order.push_back(&r);
    std::stable_sort(order.begin(), order.end(), [](const Rec* a, const Rec* b) { return a->name < b->name; });
    for (const Rec* r : order) {
        std::vector<std::string> key = r->sig;
        while (!key.empty() && key.back() == "??") key.pop_back();
        if (master.count(key)) { ++dup; continue; }
        out += "[" + r->name + "]\n";
        out += "; src=DIE " + r->file + " (" + r->type + ")\n";
        out += "signature = ";
        for (size_t i = 0; i < r->sig.size(); ++i) { if (i) out += " "; out += r->sig[i]; }
        out += "\nep_only = true\n";
        out += std::string("; format = ") + (r->elf ? "elf" : "pe") + "\n\n";
    }
    if (!writeFileStr(outFile, out)) { fprintf(stderr, "yazilamadi: %s\n", outFile.c_str()); return 1; }
    printf("  master'da zaten var (atlandi): %ld\n", dup);
    printf("  yeni yazilan: %zu\n", recs.size() - (size_t)dup);
    printf("  dosya: %s\n", outFile.c_str());
    return 0;
}

} // namespace die_ep
