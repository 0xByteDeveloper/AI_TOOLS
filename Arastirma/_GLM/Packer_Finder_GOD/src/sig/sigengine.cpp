// ============================================================================
// PackerFinderGOD — sig/sigengine.cpp
// DEV_PLUS sigengine.cpp'nin düzeltilmiş portu (düzeltme listesi için hpp'ye bak).
// Trie mantığı, ilk-bayt kova ön-elemesi, BOM soyma ve "somut bayt < 6" FP
// kalkanı DEV_PLUS'tan aynen korunur; güven/özgüllük ve format kapısı düzeltilir.
// ============================================================================
#include "sig/sigengine.hpp"
#include <cstdio>
#include <cctype>
#include <cstring>
#include <algorithm>

namespace pfg { namespace sig {

static std::string toLower(std::string s) {
    for (auto& c : s) if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
    return s;
}

// ---------------------------------------------------------------------------
// Aile normalizasyonu (DEV_PLUS FAMILY_DICT — kaynak korumalı)
// ---------------------------------------------------------------------------
static const struct { const char* needle; const char* family; } FAMILY_DICT[] = {
    {"vmprotect", "VMProtect"}, {"vmp", "VMProtect"},
    {"upx", "UPX"}, {"upolyx", "UPolyX"}, {"upack", "Upack"}, {"winupack", "Upack"},
    {"aspack", "ASPack"}, {"asprotect", "ASProtect"}, {"adata", "ASPack"},
    {"themida", "Themida"}, {"winlic", "WinLicense"},
    {"enigma", "Enigma Protector"},
    {"mpress", "MPRESS"}, {"pecompact", "PECompact"}, {"pec2", "PECompact"},
    {"nspack", "NSPack"}, {"nsp", "NSPack"},
    {"petite", "Petite"}, {"fsg", "FSG"}, {"mew", "MEW"},
    {"rlpack", "RLPack"}, {"obsidium", "Obsidium"}, {"pelock", "PELock"},
    {"telock", "TELock"}, {"armadillo", "Armadillo"}, {"molebox", "MoleBox"},
    {"neolite", "NeoLite"}, {"execryptor", "EXECryptor"}, {"execrypt", "EXECryptor"},
    {"starforce", "StarForce"}, {"svkp", "SVKP"}, {"wwpack", "WWPack"},
    {"pebundle", "PEBundle"}, {"pepack", "PEPack"},
    {"epack", "EPack"}, {"acprotect", "ACProtect"}, {"zprotect", "ZProtect"},
    {"safedisc", "SafeDisc"}, {"securom", "SecuROM"},
    {"confuserex", "ConfuserEx"}, {"confuser", "ConfuserEx"},
    {"smartassembly", "SmartAssembly"}, {"reactor", ".NET Reactor"},
    {"eazfuscator", "Eazfuscator"}, {"agile", "Agile.NET"}, {"clisecure", "Agile.NET"},
    {"babel", "Babel"}, {"crypto obfuscator", "Crypto Obfuscator"},
    {"spices", "Spices.Net"}, {"goliath", "Goliath.NET"},
    {"dnguard", "DNGuard"}, {"dotfuscator", "Dotfuscator"}, {"skater", "Skater"},
    {"dotnetz", ".NETZ"}, {"netshrink", ".netshrink"},
    {"crypter", "Unknown Crypter"}, {"protector", "Unknown Protector"},
    {"packer", "Unknown Packer"}, {"joiner", "Joiner"}, {"bundle", "Bundler"},
    {"nsis", "NSIS"}, {"nullsoft", "NSIS"}, {"installshield", "InstallShield"},
    {"inno setup", "Inno Setup"}, {"inno", "Inno Setup"}, {"wise", "Wise Installer"},
    {"autoit", "AutoIt"}, {"autohotkey", "AutoHotKey"},
    {"7-zip", "7-Zip SFX"}, {"winrar", "WinRAR SFX"}, {"rar sfx", "WinRAR SFX"},
    {"msvc", "MSVC"}, {"visual c", "MSVC"}, {"delphi", "Delphi"}, {"borland", "Borland"},
    {"mingw", "MinGW"}, {"gcc", "GCC"}, {"rust", "Rust"}, {"golang", "Go"},
    {"nim", "Nim"},
    {"pyinstaller", "PyInstaller"}, {"py2exe", "py2exe"}, {"cx_freeze", "cx_Freeze"},
    {"pyarmor", "PyArmor"}, {"nuitka", "Nuitka"},
    {"thinstall", "Thinstall"}, {"boxedapp", "BoxedApp"},
    {"enigmavb", "Enigma Virtual Box"}, {"enigma virtual box", "Enigma Virtual Box"},
    {"xpack", "XPack"}, {"simple pack", "Simple Pack"},
    {"msvbvm", "Visual Basic"}, {"visual basic", "Visual Basic"},
    {"watcom", "Watcom"}, {"purebasic", "PureBasic"}, {"fpc", "FreePascal"},
    {"lazarus", "Lazarus"}, {"zig", "Zig"}, {"clang", "Clang/LLVM"},
};

std::string SigEngine::normalizeFamily(const std::string& sigName) {
    // [PFGOD-J] PEiD iç çöp kayıtları ("* [MSLRH] ...") aile ADI üretmez:
    // yıldız/köşeli çöp kalıpları boş aileye düşer → fusion ailesiz kanıt sayar
    std::string trimmed = sigName;
    while (!trimmed.empty() && (trimmed.front() == ' ' || trimmed.front() == '*'))
        trimmed.erase(trimmed.begin());
    if (trimmed.empty()) return "";
    if (trimmed[0] == '[' && trimmed.find(']') != std::string::npos &&
        trimmed.find(']') < 14)
        return "";                      // "[MSLRH ...]" tarzı iç işaret kayıtları
    if (trimmed == "?" || trimmed == "-" || trimmed == "??") return "";
    std::string low = toLower(sigName);
    // DIE türevi derleyici adları
    if (low.rfind("die ", 0) == 0 || low.find("compiler_") != std::string::npos) {
        if (low.find("compiler_go") != std::string::npos) return "Go";
        if (low.find("compiler_rust") != std::string::npos) return "Rust";
        if (low.find("compiler_mingw") != std::string::npos ||
            low.find("compiler_gcc") != std::string::npos) return "GCC";
        if (low.find("compiler_delphi") != std::string::npos ||
            low.find("compiler_borland") != std::string::npos) return "Delphi";
    }
    if (low.rfind("die compiler_", 0) == 0) {
        std::string c = low.substr(13);
        size_t dot = c.find('.');
        if (dot != std::string::npos) c = c.substr(0, dot);
        for (auto& ch : c) if (ch == '_') ch = ' ';
        std::string up;
        bool w = true;
        for (char ch : c) { if (w && ch >= 'a' && ch <= 'z') ch = (char)(ch - 32); w = ch == ' ' || ch == '-'; up += ch; }
        return up;
    }
    if (low.rfind("die ", 0) == 0) low = low.substr(4);
    for (const auto& e : FAMILY_DICT)
        if (low.find(e.needle) != std::string::npos) return e.family;
    std::string cut = sigName;
    for (const char* sep : {"->", " - ", " (", " [", " v", " V"}) {
        size_t p = cut.find(sep);
        if (p != std::string::npos && p > 2) cut = cut.substr(0, p);
    }
    while (!cut.empty() && (cut.back() == ' ' || cut.back() == '.')) cut.pop_back();
    if (cut.size() > 48) cut = cut.substr(0, 48);
    return cut.empty() ? sigName.substr(0, 48) : cut;
}

// ---------------------------------------------------------------------------
// userdb ayrıştırma
// ---------------------------------------------------------------------------
static bool hexToken(const std::string& t, uint16_t& out) {
    if (t.size() != 2) return false;
    auto nib = [](char c, int& v) -> bool {
        if (c >= '0' && c <= '9') { v = c - '0'; return true; }
        if (c >= 'a' && c <= 'f') { v = c - 'a' + 10; return true; }
        if (c >= 'A' && c <= 'F') { v = c - 'A' + 10; return true; }
        return false;
    };
    if (t[0] == '?' && t[1] == '?') { out = SigEngine::tokEncode(0x00, 0xFF); return true; }
    int hi = -1, lo = -1;
    bool hiW = t[0] == '?', loW = t[1] == '?';
    if (!hiW && !nib(t[0], hi)) return false;
    if (!loW && !nib(t[1], lo)) return false;
    uint8_t val, mask;
    // [PFGOD-J DÜZELTME] yarım-joker maskeleri DOĞRU yönde (b ^ val) & mask == 0
    // olmalı: '?X' → düşük nibble bilinir → mask=0x0F; 'X?' → mask=0xF0.
    // (önceki çeviride ikisi ters takılmıştı → her somut bayt her bayta eşleşiyordu)
    if (hiW)      { val = (uint8_t)(lo & 0xF);        mask = 0x0F; }
    else if (loW) { val = (uint8_t)((hi & 0xF) << 4); mask = 0xF0; }
    else          { val = (uint8_t)((hi << 4) | lo);  mask = 0x00; }
    out = SigEngine::tokEncode(val, mask);
    return true;
}

// [J] özgüllük skoru: SOMUT BİT bazlı. 8*bayt + yarım-joker 4 bit.
// Formül: 40 + min(50, fixedBits*1.4) + uzunluk primi min(10, len/4).
// Varsayılan <40 özgüllükli imza "generic" işaretlenir; skor OLGASILIK DEĞİLDIR.
double SigEngine::specificity(const SigRecord& r) {
    double s = 40.0 + std::min(50.0, (double)r.fixedBits * 1.4);
    s += std::min(10.0, (double)r.tokens.size() / 4.0);
    return std::min(100.0, s);
}

int SigEngine::load(const std::string& path) {
    FILE* f = fopen(path.c_str(), "r");
    if (!f) return -1;

    std::string name, src;
    std::vector<uint16_t> toks;
    bool epOnly = true, secStart = false, inBlock = false;
    std::string fmtGate;

    auto flush = [&]() {
        if (!inBlock || toks.empty()) return;
        // sondaki tam jokerleri budama
        while (!toks.empty() && toks.back() == tokEncode(0x00, 0xFF)) toks.pop_back();
        if (toks.empty()) { st_.rejectedEmptyAfterTrim++; return; }
        size_t concrete = 0, fixedBits = 0;
        for (uint16_t t : toks) {
            uint8_t mask = (uint8_t)(t & 0xFF);
            if (mask == 0x00)      { concrete++; fixedBits += 8; }
            else if (mask != 0xFF) { concrete++; fixedBits += 4; }
        }
        if (concrete < 6) { st_.rejectedShortConcrete++; return; }   // FP kalkanı (DEV_PLUS)
        // [J-2] bilinmeyen biçim kapısı: sessizce GEÇİLMEZ — reddedilir ve sayılır
        static const char* KNOWN[] = {"", "pe", "elf", "macho", "msdos", "le", "com"};
        bool known = false;
        for (const char* k : KNOWN) if (fmtGate == k) { known = true; break; }
        if (!known) { st_.rejectedUnknownFmtGate++; return; }
        // [PFGOD-J] İMPORT-KALIBI KALKANI: ep_only=false imzaları TAM DOSYADA
        // taranır; "KERNEL32.DLL"+sıfır-dolgu kalıbı HER 32-bit PE'nin import
        // tablosunda bulunur → temiz dosyada PROBABLE ACProtect üretir
        // (canlı ölçümle kanıtlandı). Kalıp içeriği düz import düzeni olan
        // kayıtlar reddedilir (db validate sayacında görünür).
        if (!epOnly) {
            static const uint8_t K32[] = {'K','E','R','N','E','L','3','2','.','D','L','L'};
            bool k32 = false;
            for (size_t i = 0; i + 12 <= toks.size() + 0; i++) {
                (void)i;
                break;
            }
            // (değer,maske) dizgisinde düz metin ara: maskesi 0 olan ardışık
            // baytlar K,E,R,N,E,L,3,2,'.',D,L,L dizisini oluşturuyor mu?
            size_t run = 0;
            for (size_t t = 0; t < toks.size() && !k32; t++) {
                uint8_t mask = (uint8_t)(toks[t] & 0xFF);
                uint8_t v    = (uint8_t)(toks[t] >> 8);
                if (mask == 0x00 && v == K32[run]) {
                    if (++run == sizeof K32) k32 = true;
                } else if (mask == 0x00 && v == K32[0]) {
                    run = 1;
                } else {
                    run = 0;
                }
            }
            if (k32) { st_.rejectedImportBoilerplate++; return; }
        }
        SigRecord rec{name, toks, epOnly, secStart, fmtGate,
                      src.empty() ? "master" : src, fixedBits, 0};
        rec.index = (int)records_.size();
        if (rec.epOnly) st_.ep++; else if (rec.sectionStart) st_.sec++; else st_.full++;
        if (rec.fmtGate == "elf") st_.elf++;
        else if (rec.fmtGate == "macho") st_.macho++;
        st_.maxDepth = std::max(st_.maxDepth, toks.size());
        records_.push_back(std::move(rec));
        insert(records_.back());
        st_.loaded++;
    };

    char line[16384];
    while (fgets(line, sizeof line, f)) {
        std::string s(line);
        while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
        if (s.size() >= 3 && (unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB &&
            (unsigned char)s[2] == 0xBF)
            s.erase(0, 3);                                       // UTF-8 BOM'u soy
        if (s.empty() || s[0] == ';') {
            if (s.rfind("; src=", 0) == 0) src = s.substr(6);
            else if (s.rfind("; format", 0) == 0) {
                size_t eq = s.find('=');
                if (eq != std::string::npos) {
                    std::string fv = toLower(s.substr(eq + 1));
                    while (!fv.empty() && (fv.back() == ' ' || fv.back() == '\r')) fv.pop_back();
                    while (!fv.empty() && fv.front() == ' ') fv.erase(fv.begin());
                    fmtGate = fv;
                }
            }
            continue;
        }
        if (s.front() == '[' && s.back() == ']') {
            flush();
            name = s.substr(1, s.size() - 2);
            toks.clear(); src.clear(); epOnly = true; secStart = false; fmtGate.clear(); inBlock = true;
            continue;
        }
        if (!inBlock) continue;
        if (s.rfind("signature", 0) == 0 || s.rfind("Signature", 0) == 0) {
            size_t eq = s.find('=');
            if (eq == std::string::npos) continue;
            std::string hexpart = s.substr(eq + 1);
            uint16_t t;
            bool badTok = false;
            std::vector<uint16_t> newToks;
            for (size_t i = 0; i < hexpart.size();) {
                while (i < hexpart.size() && hexpart[i] == ' ') ++i;
                size_t j = i;
                while (j < hexpart.size() && hexpart[j] != ' ') ++j;
                if (j > i) {
                    std::string tok = hexpart.substr(i, j - i);
                    if (tok == "?") newToks.push_back(tokEncode(0x00, 0xFF));
                    else if (!hexToken(tok, t)) { badTok = true; break; }
                    else newToks.push_back(t);
                }
                i = j;
            }
            if (badTok) { st_.rejectedBadToken++; toks.clear(); }    // kayıt tümüyle atılır
            else toks = std::move(newToks);
            continue;
        }
        if (s.rfind("ep_only", 0) == 0) {
            size_t eq = s.find('=');
            if (eq != std::string::npos) epOnly = (s.find("true", eq) != std::string::npos ||
                                                   s.find("True", eq) != std::string::npos);
            continue;
        }
        if (s.rfind("section_start_only", 0) == 0) {
            size_t eq = s.find('=');
            if (eq != std::string::npos) secStart = (s.find("true", eq) != std::string::npos);
            continue;
        }
    }
    flush();
    fclose(f);
    auto collect = [](Node* r, std::vector<uint16_t>& keys) {
        keys.clear();
        for (auto& kv : r->children) keys.push_back(kv.first);
    };
    collect(epRoot_.get(), epRootKeys_);
    collect(fullRoot_.get(), fullRootKeys_);
    return (int)records_.size();
}

void SigEngine::insert(const SigRecord& rec) {
    Node* root = rec.sectionStart ? secRoot_.get() : (rec.epOnly ? epRoot_.get() : fullRoot_.get());
    Node* cur = root;
    for (uint16_t t : rec.tokens) {
        auto it = cur->children.find(t);
        if (it == cur->children.end())
            it = cur->children.emplace(t, std::make_unique<Node>()).first;
        cur = it->second.get();
    }
    cur->matches.push_back(rec.index);
}

bool SigEngine::fmtOk(const SigRecord& r, const BinCtx& bin) const {
    if (r.fmtGate.empty()) return true;
    // [J-2] LE kapısı artık gerçek LE/LX biçimine bağlı (MSDOS'a bağlanan
    // DEV_PLUS hatasının düzeltilmiş hali); bilinmeyen kapı load'da reddedildi.
    if (r.fmtGate == "pe")    return bin.isPE;
    if (r.fmtGate == "elf")   return bin.isELF;
    if (r.fmtGate == "macho") return bin.isMachO;
    if (r.fmtGate == "msdos") return bin.fmt == BinFmt::MSDOS || bin.fmt == BinFmt::COM;
    if (r.fmtGate == "le")    return bin.fmt == BinFmt::LE_LX;
    if (r.fmtGate == "com")   return bin.fmt == BinFmt::COM;
    return false;
}

void SigEngine::walk(const Node* root, const uint8_t* d, size_t n, size_t startOff,
                     const char* label, const BinCtx* bin, std::vector<Match>& out) const {
    if (startOff >= n) return;
    struct Frame { const Node* node; size_t next; };
    std::vector<Frame> stack;
    auto emit = [&](const Node* nd, size_t off) {
        for (int m : nd->matches) {
            const SigRecord& r = records_[(size_t)m];
            if (!fmtOk(r, *bin)) continue;
            out.push_back({r.name, normalizeFamily(r.name),
                           specificity(r), off, r.tokens.size(), label});
        }
    };
    for (const auto& kv : root->children)
        if (kv.first == 0xFF00 || tokMatch(kv.first, d[startOff])) {
            emit(kv.second.get(), startOff);
            if (startOff + 1 < n) stack.push_back({kv.second.get(), startOff + 1});
        }
    while (!stack.empty()) {
        Frame fr = stack.back(); stack.pop_back();
        if (fr.next >= n || fr.node->children.empty()) continue;
        uint8_t b = d[fr.next];
        for (const auto& kv : fr.node->children)
            if (kv.first == 0xFF00 || tokMatch(kv.first, b)) {
                emit(kv.second.get(), startOff);
                if (fr.next + 1 < n) stack.push_back({kv.second.get(), fr.next + 1});
            }
    }
}

std::vector<Match> SigEngine::matchEP(const BinCtx& bin) const {
    std::vector<Match> out;
    if (!bin.d) return out;
    size_t epOff = (size_t)-1;
    if (bin.fmt == BinFmt::MSDOS || bin.fmt == BinFmt::COM) {
        if (bin.msdosEntryOff != UINT64_MAX && bin.msdosEntryOff < bin.n)
            epOff = (size_t)bin.msdosEntryOff;
    } else if (bin.entryFileOff != UINT64_MAX && bin.entryFileOff < bin.n) {
        epOff = (size_t)bin.entryFileOff;
    }
    if (epOff == (size_t)-1) return out;
    walk(epRoot_.get(), bin.d, bin.n, epOff, "EP imzasi (peid_master v3)", &bin, out);
    return out;
}

std::vector<Match> SigEngine::matchSectionStarts(const BinCtx& bin) const {
    std::vector<Match> out;
    if (!bin.d) return out;
    for (const auto& s : bin.sections) {
        if (!s.rawsize || s.rawoff >= bin.n) continue;
        walk(secRoot_.get(), bin.d, bin.n, s.rawoff, "bolum-basi imzasi", &bin, out);
    }
    return out;
}

std::vector<Match> SigEngine::matchDeep(const BinCtx& bin, size_t maxSection) const {
    std::vector<Match> out = matchEP(bin);
    // EP bölümü taraması
    if (bin.entrySection >= 0 && (size_t)bin.entrySection < bin.sections.size()) {
        const auto& s = bin.sections[(size_t)bin.entrySection];
        if (bin.d && s.rawsize && s.rawoff < bin.n) {
            size_t lim = std::min({s.rawsize, maxSection, bin.n - s.rawoff});
            for (size_t off = s.rawoff; off + 1 < s.rawoff + lim; ++off) {
                size_t before = out.size();
                // [PFGOD-J] SEMANTİK DÜZELTME: "ep_only" imzalar YALNIZCA giriş
                // noktasında eşleşir (PEiD/DIE tanımı). DEV_PLUS bu imzaları EP
                // bölümünün HER ofsetinde gezdiriyordu → "KERNEL32.DLL+import
                // kalıbı" gibi genel desenler temiz dosyada da vuruyordu
                // (canlı FP: hello_paketsiz.exe → ACProtect). Bölüm içi tarama
                // yalnız fullRoot (ep_only=false) kayıtlarıyla yapılır.
                walk(fullRoot_.get(), bin.d, bin.n, off, "bolum taramasi (Deep)", &bin, out);
                if (out.size() > before && out.size() > 4000) break;
            }
        }
    }
    return out;
}

std::vector<Match> SigEngine::matchFullFile(const BinCtx& bin, size_t maxScan) const {
    std::vector<Match> out;
    if (!bin.d) return out;
    size_t n = std::min(bin.n, maxScan);
    if (!n) return out;
    for (size_t off = 0; off + 1 < n; ++off) {
        uint8_t b = bin.d[off];
        bool anyKey = false;
        for (uint16_t k : fullRootKeys_) if (k == 0xFF00 || tokMatch(k, b)) { anyKey = true; break; }
        if (!anyKey) continue;
        walk(fullRoot_.get(), bin.d, n, off, "tam-dosya imzasi", &bin, out);
        if (out.size() > 512) break;
    }
    if (out.size() > 512) out.resize(512);
    return out;
}

}} // namespace pfg::sig
