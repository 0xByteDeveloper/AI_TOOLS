// args.hpp — Python argparse'in kullanilan alt kumesi icin C++ karsiligi.
// Desteklenen: konumsal arguman(lar) (nargs + / tek), --secenek deger (str/int/double),
// --bayrak (store_true), --opt=deger, choices dogrulama, -h/--help, --version.
// argparse gibi hata durumunda kullanimi stderr'e yazip exit(2) yapar.
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace jt {

class ArgParser {
public:
    struct Opt {
        std::string name;        // "--max"
        char shortName = 0;      // desteklenmez, bos
        std::string help;
        std::string type;        // "str" | "int" | "double" | "flag" | "choice"
        std::string def;         // kayit: "100"
        bool hasDefault = false;
        bool append = false;     // action="append"
        std::vector<std::string> choices;
        std::string metavar;
        bool required = false;
    };

    std::string prog;
    std::string desc;
    std::vector<Opt> opts;
    // konumsallar
    struct Pos { std::string name; std::string help; bool multi = false; bool required = true; };
    std::vector<Pos> positionals;

    explicit ArgParser(std::string p, std::string d = "") : prog(std::move(p)), desc(std::move(d)) {}

    ArgParser& add(const std::string& name, const std::string& type, const std::string& def = "",
                   bool hasDef = false, const std::string& help = "",
                   const std::vector<std::string>& choices = {}, bool append = false,
                   const std::string& metavar = "") {
        Opt o;
        o.name = name; o.type = type; o.def = def; o.hasDefault = hasDef;
        o.help = help; o.choices = choices; o.append = append; o.metavar = metavar;
        o.required = (type == "pos" || type == "posmulti");
        opts.push_back(o);
        return *this;
    }
    ArgParser& addPos(const std::string& name, const std::string& help = "", bool multi = false) {
        Pos p{name, help, multi, true};
        positionals.push_back(p);
        Opt o; o.name = name; o.type = multi ? "posmulti" : "pos"; o.help = help; o.required = true;
        opts.push_back(o);
        return *this;
    }

    // --- erisim (parse sonrasi) ---
    bool has(const std::string& name) const { return vals.count(name) && !vals.at(name).empty(); }
    bool hasFlag(const std::string& name) const { return flags.count(name) && flags.at(name); }
    std::string get(const std::string& name) const { return vals.count(name) ? vals.at(name) : ""; }
    std::string getOr(const std::string& name, const std::string& def) const {
        auto it = vals.find(name);
        if (it == vals.end() || it->second.empty()) return def;
        return it->second;
    }
    long long getInt(const std::string& name) const { return llGet(get(name)); }
    long long getIntOr(const std::string& name, long long def) const {
        std::string v = get(name);
        if (v.empty()) return def;
        return llGet(v);
    }
    double getDbl(const std::string& name) const { return atof(get(name).c_str()); }
    double getDblOr(const std::string& name, double def) const {
        std::string v = get(name);
        return v.empty() ? def : atof(v.c_str());
    }
    std::vector<std::string> getList(const std::string& name) const {  // action="append"
        auto it = lists.find(name);
        return it == lists.end() ? std::vector<std::string>{} : it->second;
    }

    void error(const std::string& msg) const {
        fprintf(stderr, "kullanim: %s [-h] [--version] [secenekler] ...\n%s\nHATA: %s\n",
                prog.c_str(), desc.c_str(), msg.c_str());
        exit(2);
    }

    void parse(int argc, char** argv, const std::string& version = "") {
        std::vector<std::string> pos;
        for (int i = 1; i < argc; i++) args_.push_back(argv[i]);
        size_t i = 0;
        while (i < args_.size()) {
            std::string a = args_[i];
            if (a == "-h" || a == "--help") { printHelp(); exit(0); }
            if (a == "--version" && !version.empty()) { printf("%s %s\n", prog.c_str(), version.c_str()); exit(0); }
            if (a.size() > 2 && a[0] == '-' && a[1] == '-') {
                std::string name = a.substr(0, a.find('='));
                std::string inlineVal;
                bool hasInline = false;
                if (a.find('=') != std::string::npos) { inlineVal = a.substr(a.find('=') + 1); hasInline = true; }
                const Opt* o = findOpt(name);
                if (!o) error("bilinmeyen secenek: " + name);
                if (o->type == "flag") {
                    flags[name.substr(2)] = true;
                    i++;
                } else if (o->append) {
                    if (!hasInline) { if (i + 1 >= args_.size()) error(name + " deger istiyor"); inlineVal = args_[++i]; }
                    lists[name.substr(2)].push_back(inlineVal);
                    i++;
                } else {
                    std::string v;
                    if (hasInline) v = inlineVal;
                    else { if (i + 1 >= args_.size()) error(name + " deger istiyor"); v = args_[++i]; }
                    validate(*o, v);
                    vals[name.substr(2)] = v;
                    i++;
                }
            } else {
                pos.push_back(a);
                i++;
            }
        }
        // konumsallari dagit
        size_t minPos = 0, multiIdx = (size_t)-1;
        for (size_t k = 0; k < positionals.size(); k++) {
            if (positionals[k].multi) multiIdx = k;
            else minPos++;
        }
        if (multiIdx == (size_t)-1) {
            if (pos.size() != minPos) {
                if (pos.size() < minPos) error("eksik arguman(lar)");
                error("fazla arguman: " + pos[minPos]);
            }
            for (size_t k = 0; k < pos.size(); k++) vals[positionals[k].name] = pos[k];
        } else {
            if (pos.size() < minPos) error("eksik arguman(lar)");
            size_t before = multiIdx;
            for (size_t k = 0; k < before && k < pos.size(); k++) vals[positionals[k].name] = pos[k];
            std::vector<std::string> rest(pos.begin() + std::min(before, pos.size()), pos.end());
            if (!rest.empty()) lists[positionals[multiIdx].name] = rest;
            size_t after = positionals.size() - multiIdx - 1;
            if (rest.size() < after) error("eksik arguman(lar)");
        }
        // varsayilanlar
        for (auto& o : opts) {
            std::string key = (o.type == "flag") ? o.name.substr(2) : o.name.substr(2);
            if (o.type == "flag") { if (!flags.count(key)) flags[key] = false; continue; }
            if (o.append) { if (!lists.count(key)) lists[key] = {}; continue; }
            if (o.type == "pos" || o.type == "posmulti") continue;
            if (!vals.count(key) && o.hasDefault) vals[key] = o.def;
        }
    }

    void printHelp() const {
        printf("kullanim: %s [-h]", prog.c_str());
        for (auto& p : positionals) printf(" %s%s", p.multi ? "[" : "", p.name.c_str());
        printf(" ...\n\n%s\n\nsecenekler:\n  -h, --help  bu yardimi goster\n", desc.c_str());
        for (auto& o : opts) {
            if (o.type == "pos" || o.type == "posmulti") continue;  // usage satırında zaten basıldı
            std::string line = "  " + o.name;
            if (o.type != "flag") {
                std::string mv = o.metavar;
                if (mv.empty()) {  // argparse paritesi: dest.upper(), tire -> alt çizgi
                    mv = o.name.substr(2);
                    for (auto& c : mv) c = (c == '-') ? '_' : (char)toupper((unsigned char)c);
                }
                line += " " + mv;
            }
            std::string h = o.help;
            if (o.hasDefault && !o.def.empty()) h += " (varsayilan: " + o.def + ")";
            printf("%-28s %s\n", line.c_str(), h.c_str());
        }
    }

private:
    std::vector<std::string> args_;
    std::map<std::string, std::string> vals;
    std::map<std::string, bool> flags;
    std::map<std::string, std::vector<std::string>> lists;

    static long long llGet(const std::string& s) { return strtoll(s.c_str(), nullptr, 10); }
    const Opt* findOpt(const std::string& name) const {
        for (auto& o : opts) if (o.name == name) return &o;
        return nullptr;
    }
    void validate(const Opt& o, const std::string& v) const {
        if (o.type == "int") {
            if (v.empty() || !std::all_of(v.begin(), v.end(), [](char c){ return isdigit((unsigned char)c) || c=='-' || c=='+'; }))
                error(o.name + " tamsayi bekliyordu: " + v);
        } else if (o.type == "double") {
            char* end = nullptr;
            strtod(v.c_str(), &end);
            if (end == v.c_str() || (end && *end)) error(o.name + " sayi bekliyordu: " + v);
        } else if (o.type == "choice") {
            bool ok = false;
            for (auto& c : o.choices) if (c == v) { ok = true; break; }
            if (!ok) error(o.name + " secimi gecersiz: " + v);
        }
    }
};

}  // namespace jt
