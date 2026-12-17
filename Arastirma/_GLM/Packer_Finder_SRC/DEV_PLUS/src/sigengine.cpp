#include "sigengine.hpp"
#include <cstdio>
#include <cctype>

namespace thanos {

// ----------------------------------------------------------------------------
// Aile normalizasyonu — THANOS+ v2
// Kaynaklar: PyPackerDetect PackerSectionNameDetector (75), FFRI rce_label_convert.json
// (73 anahtarın tamamı), DIE meta adları, PackGenome 25 aile, neoz section_db,
// radoi-teodor/detect-it-easy-php DB adları
// ----------------------------------------------------------------------------
static const struct { const char* needle; const char* family; } FAMILY_DICT[] = {
    {"vmprotect", "VMProtect"}, {"vmp", "VMProtect"},
    {"upx", "UPX"}, {"upolyx", "UPolyX"}, {"upack", "Upack"}, {"winupack", "Upack"},
    {"(win)upack", "Upack"}, {"upack mutant", "Upack"},
    {"aspack", "ASPack"}, {"asprotect", "ASProtect"}, {"adata", "ASPack"},
    {"themida", "Themida"}, {"winlic", "WinLicense"}, {"winlice", "WinLicense"},
    {"enigma", "Enigma Protector"}, {"enigmaprot", "Enigma Protector"},
    {"mpress", "MPRESS"}, {"pecompact", "PECompact"}, {"pec2", "PECompact"},
    {"nspack", "NSPack"}, {"nsp", "NSPack"},
    {"petite", "Petite"}, {"fsg", "FSG"}, {"mew", "MEW"},
    {"rlpack", "RLPack"}, {"obsidium", "Obsidium"}, {"pelock", "PELock"},
    {"telock", "TELock"}, {"armadillo", "Armadillo"}, {"molebox", "MoleBox"},
    {"neolite", "NeoLite"}, {"expressor", "eXpressor"}, {"exe32pack", "exe32pack"},
    {"jdpack", "JDPack"}, {"jdprotect", "JDPack"}, {"bero", "BeRoEXEPacker"},
    {"packman", "Packman"}, {"yoda", "Yoda"}, {"pespin", "PESpin"}, {"spin", "PESpin"},
    {"starforce", "StarForce"}, {"svkp", "SVKP"}, {"wwpack", "WWPack"}, {"wwp32", "WWPack32"},
    {"pebundle", "PEBundle"}, {"pepack", "PEPack"}, {"pelocknt", "PELock"},
    {"epack", "EPack"}, {"acprotect", "ACProtect"}, {"anticrack", "ACProtect"},
    {"zprotect", "ZProtect"}, {"execryptor", "EXECryptor"}, {"execrypt", "EXECryptor"},
    {"asr crypt", "AR Crypt"}, {"safedisc", "SafeDisc"}, {"securom", "SecuROM"},
    {"confuserex", "ConfuserEx"}, {"confuser", "ConfuserEx"},
    {"smartassembly", "SmartAssembly"}, {"reactor", ".NET Reactor"},
    {"eazfuscator", "Eazfuscator"}, {"agile", "Agile.NET"}, {"clisecure", "Agile.NET"},
    {"babelobf", "Babel"}, {"babel", "Babel"}, {"crypto obfuscator", "Crypto Obfuscator"},
    {"spices", "Spices.Net"}, {"goliath", "Goliath.NET"}, {"dotnetsvc", ".NET (svc)"},
    {"dnguard", "DNGuard"}, {"dotfuscator", "Dotfuscator"}, {"skater", "Skater"},
    {"dotnetz", ".NETZ"}, {"netshrink", ".netshrink"},
    {"crypter", "Unknown Crypter"}, {"protector", "Unknown Protector"},
    {"packer", "Unknown Packer"}, {"joiner", "Joiner"}, {"bundle", "Bundler"},
    {"nsis", "NSIS"}, {"nullsoft", "NSIS"}, {"installshield", "InstallShield"},
    {"inno setup", "Inno Setup"}, {"inno", "Inno Setup"}, {"wise", "Wise Installer"},
    {"autoit", "AutoIt"}, {"autohotkey", "AutoHotKey"},
    {"7-zip", "7-Zip SFX"}, {"winzip", "WinZip SFX"},
    {"winrar", "WinRAR SFX"}, {"rar sfx", "WinRAR SFX"},
    {"krunchy", "kkrunchy"}, {"kkrun", "kkrunchy"},
    {"msvc", "MSVC"}, {"visual c", "MSVC"}, {"delphi", "Delphi"}, {"borland", "Borland"},
    {"mingw", "MinGW"}, {"gcc", "GCC"}, {"rust", "Rust"}, {"go compiler", "Go"},
    {"golang", "Go"}, {"nim", "Nim"}, {"autohotkey", "AutoHotKey"},
    {"pyinstaller", "PyInstaller"}, {"py2exe", "py2exe"}, {"cx_freeze", "cx_Freeze"},
    {"pyarmor", "PyArmor"}, {"nuitka", "Nuitka"},
    {"upx scrambler", "UPX Scrambler"}, {"upx-shit", "UPX-Shit"}, {"upxfreak", "UPXFreak"},
    {"upx-lock", "UPX-Lock"}, {"upxcrypter", "UPXcrypter"}, {"upx$hit", "UPX$HiT"},
    {"upx protector", "UPX Protector"}, {"upx inline", "UPX Inline"},
    {"upxmutanter", "UPX"}, {"upx mutanter", "UPX"},
    {"mpress", "MPRESS"}, {"mpress", "MPRESS"},
    {"molebox", "MoleBox"}, {"thinstall", "Thinstall"}, {"boxedapp", "BoxedApp"},
    {"enigmavb", "Enigma Virtual Box"}, {"enigma virtual box", "Enigma Virtual Box"},
    {"xvolkolak", "XVolkolak"}, {"vpacker", "VPacker"}, {"xpack", "XPack"},
    {"simple pack", "Simple Pack"}, {"spack", "Simple Pack"},
    {"rpcrypt", "RPCrypt"}, {"rcryptor", "RPCrypt"},
    {"pcguard", "PCGuard"}, {"pc guard", "PCGuard"}, {"pcshrink", "PCShrink"},
    {"hasp", "Hasp HL/SRM"}, {"tinstall", "TInstall"}, {"tsetup", "TSetup"},
    {"privateexe", "Private EXE Protector"}, {"private exe", "Private EXE Protector"},
    {"pe Diminisher", "PEDiminisher"}, {"fishpe", "FishPE Packer"}, {"fish pe", "FishPE Packer"},
    {"shiva", "Shiva"}, {"elfcrypt", "ELFCrypt"}, {"burneye", "Burneye"},
    {"morpheus", "Morpheus ELF Encryptor"},
    {"msvbvm", "Visual Basic"}, {"visual basic", "Visual Basic"}, {"vb5", "Visual Basic"},
    {"vb6", "Visual Basic"}, {"masm", "MASM"}, {"tasm", "TASM"}, {"nasm", "NASM"},
    {"watcom", "Watcom"}, {"purebasic", "PureBasic"}, {"fpc", "FreePascal"},
    {"freepascal", "FreePascal"}, {"lazarus", "Lazarus"}, {"fasm", "FASM"},
    {"intel c++", "Intel C++"}, {"codewarrior", "CodeWarrior"}, {"pellesc", "PellesC"},
    {"zig", "Zig"}, {"swift", "Swift"}, {"clang", "Clang/LLVM"}, {"llvm", "Clang/LLVM"},
    {"watcom", "Watcom"}, {"turbolinker", "Turbo Linker"}, {"turbo linker", "Turbo Linker"},
};

std::string normalizeFamily(const std::string& sigName) {
    std::string low = toLower(sigName);
    // THANOS_PLUS_HARDCORE: DIE .sg turevi adlar - "DIE compiler_Go.4" -> "Go"
    // (FFRI derleyici-imzasi tuglaminin yakalanabilmesi icin)
    // THANOS_PLUS_HARDCORE: DIE turevi adlarda derleyici ailesi cozumle
    // "DIE Go.4" / "DIE Go [compiler_Go.4]" / "DIE compiler_Go.4" → "Go"
    if (low.rfind("die ", 0) == 0 || low.find("[compiler_") != std::string::npos ||
        low.find("compiler_") != std::string::npos) {
        if (low.find("compiler_go") != std::string::npos || low.rfind("die go", 0) == 0) return "Go";
        if (low.find("compiler_rust") != std::string::npos || low.rfind("die rust", 0) == 0) return "Rust";
        if (low.find("compiler_mingw") != std::string::npos || low.find("compiler_gcc") != std::string::npos) return "GCC";
        if (low.find("compiler_delphi") != std::string::npos || low.find("compiler_borland") != std::string::npos) return "Delphi";
    }
    if (low.rfind("die compiler_", 0) == 0) {
        std::string c = low.substr(13);
        size_t dot = c.find('.');
        if (dot != std::string::npos) c = c.substr(0, dot);
        for (auto& ch : c) if (ch == '_') ch = ' ';
        std::string up;
        bool w = true;
        for (char ch : c) { if (w && ch >= 'a' && ch <= 'z') ch -= 32; w = ch == ' ' || ch == '-'; up += ch; }
        return up;
    }
    if (low.rfind("die ", 0) == 0) low = low.substr(4);
    // AVENGERS (95-depo denetimi): FFRI rce_label_convert.json artık eş adları
    if (low.find("vfp&exenc") != std::string::npos || low.find("vfpexenc") != std::string::npos) return "vfpexeNc";
    if (low.find("1337 exe crypter") != std::string::npos || low.find("exe cryptor") != std::string::npos) return "EXE Cryptor";
    if (low.find("stelth pe") != std::string::npos) return "Stealth PE";
    if (low.find("berio") != std::string::npos) return "BeRo";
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

// ----------------------------------------------------------------------------
// userdb yükleme — v2: (değer,maske) tokenler + biçim etiketi
// ----------------------------------------------------------------------------
static bool hexToken(const std::string& t, uint16_t& out) {
    if (t.size() != 2) return false;
    auto nib = [](char c, int& v) -> bool {
        if (c >= '0' && c <= '9') { v = c - '0'; return true; }
        if (c >= 'a' && c <= 'f') { v = c - 'a' + 10; return true; }
        if (c >= 'A' && c <= 'F') { v = c - 'A' + 10; return true; }
        return false;
    };
    // tam joker
    if (t[0] == '?' && t[1] == '?') { out = tokEncode(0x00, 0xFF); return true; }
    int hi = -1, lo = -1;
    bool hiW = t[0] == '?', loW = t[1] == '?';
    if (!hiW && !nib(t[0], hi)) return false;
    if (!loW && !nib(t[1], lo)) return false;
    if (hiW && loW) { out = tokEncode(0x00, 0xFF); return true; }   // '??' (tekrar, güvenlik)
    uint8_t val = 0, mask = 0;
    if (hiW)      { val = uint8_t((lo & 0xF));            mask = 0xF0; }  // '?X'
    else if (loW) { val = uint8_t((hi & 0xF) << 4);       mask = 0x0F; }  // 'X?'
    else          { val = uint8_t((hi << 4) | lo);        mask = 0x00; }  // 'XX'
    out = tokEncode(val, mask);
    return true;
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
        while (!toks.empty() && toks.back() == tokEncode(0x00, 0xFF)) toks.pop_back();
        if (toks.empty()) return;
        // THANOS_PLUS_HARDCORE FP korumasi: somut (joker-olmayan) bayt < 6 → reddet.
        // ("tElock 1.0 E9????FF" = 2 somut bayt — Go EP'sinde bile eslesir; DOS "60" = 1 bayt)
        size_t concrete = 0;
        for (uint16_t t : toks)
            if ((t >> 8) == 0x00) ++concrete;              // maske 0 = tamamen somut
            else if ((t >> 8) != 0xFF) ++concrete;         // yarim joker = kismen somut
        if (concrete < 6) return;
        SigRecord rec{name, toks, epOnly, secStart, fmtGate, src.empty() ? "master" : src};
        int idx = (int)records_.size();
        if (rec.epOnly) ++epCount_; else if (rec.sectionStart) ++secCount_; else ++fullCount_;
        if (rec.fmtGate == "elf") ++elfCount_;
        else if (rec.fmtGate == "macho") ++machCount_;
        maxDepth_ = std::max(maxDepth_, toks.size());
        records_.push_back(std::move(rec));
        insert(records_.back(), idx);
    };

    char line[16384];
    while (fgets(line, sizeof line, f)) {
        std::string s(line);
        while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
        // AVENGERS (neoz db/parser.rs:48): UTF-8 BOM'u soy — BOM'lu userdb
        // kayıtların ilk satırı sessizce düşürülüyordu
        if (s.size() >= 3 && (unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB &&
            (unsigned char)s[2] == 0xBF)
            s.erase(0, 3);
        if (s.empty() || s[0] == ';') {
            if (s.rfind("; src=", 0) == 0) src = s.substr(6);
            else if (s.rfind("; format", 0) == 0) {
                size_t eq = s.find('=');
                if (eq != std::string::npos) {
                    std::string fv = toLower(s.substr(eq + 1));
                    // bash/CR budama + ÖNDEN boşluk (THANOS_PLUS_HARDCORE düzeltmesi:
                    // "; format = elf" → " elf" oluyordu → kapı hiç eşleşmiyordu)
                    while (!fv.empty() && (fv.back() == ' ' || fv.back() == '\r' || fv.back() == '\n')) fv.pop_back();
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
                    // AVENGERS (neoz db/parser.rs:173-174): tek '?' tam joker sayılır
                    if (tok == "?") newToks.push_back(tokEncode(0x00, 0xFF));
                    else if (!hexToken(tok, t)) badTok = true;  // v2: bozuk token → imza reddi
                    else newToks.push_back(t);
                }
                i = j;
            }
            if (badTok) { toks.clear(); }  // neoz/PackiD davranışı: kayıt tümüyle atılır (bayt kaydırma YOK)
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
    // kök anahtar listeleri (ilk-bayt kova — neoz by_first)
    auto collect = [](Node* r, std::vector<uint16_t>& keys) {
        keys.clear();
        for (auto& kv : r->children) keys.push_back(kv.first);
    };
    collect(epRoot_.get(), epRootKeys_);
    collect(fullRoot_.get(), fullRootKeys_);
    return (int)records_.size();
}

void SigEngine::insert(const SigRecord& rec, int idx) {
    Node* root = rec.sectionStart ? secRoot_.get() : (rec.epOnly ? epRoot_.get() : fullRoot_.get());
    Node* cur = root;
    for (uint16_t t : rec.tokens) {
        auto it = cur->children.find(t);
        if (it == cur->children.end())
            it = cur->children.emplace(t, std::make_unique<Node>()).first;
        cur = it->second.get();
    }
    cur->matches.push_back(idx);
}

// Belirli offsetten yürü: her düğümde çocuklar (değer,maske) testiyle denenir.
void SigEngine::walk(const Node* root, const uint8_t* d, size_t n, size_t startOff,
                     const char* label, const BinaryInfo* bin, std::vector<Match>& out) const {
    // biçim kapısı: imza '; format = x' etiketliyse yalnız o biçimde eşleşir
    auto fmtOk = [&](const SigRecord& r) {
        if (r.fmtGate.empty()) return true;
        if (!bin) return false;
        if (r.fmtGate == "elf")    return bin->isELF;
        if (r.fmtGate == "macho")  return bin->isMachO;
        if (r.fmtGate == "msdos")  return bin->fmt == FileFormat::MSDOS;
        if (r.fmtGate == "le")     return bin->fmt == FileFormat::MSDOS;   // LE/LX — MSDOS kapısı
        if (r.fmtGate == "pe")     return bin->isPE;
        return true;
    };
    if (startOff >= n) return;
    struct Frame { const Node* node; size_t next; };
    std::vector<Frame> stack;
    // kök: eşleşen tüm çocuk anahtarları
    for (const auto& kv : root->children) {
        if (kv.first == 0xFF00 || tokMatch(kv.first, d[startOff])) {   // 0xFF00 = tam joker
            for (int m : kv.second->matches) {
                const SigRecord& r = records_[m];
                if (!fmtOk(r)) continue;
                out.push_back({r.name, normalizeFamily(r.name),
                               60.0 + std::min(30.0, r.tokens.size() * 2.0),
                               startOff, r.tokens.size(), label});
            }
            stack.push_back({kv.second.get(), startOff + 1});
        }
    }
    while (!stack.empty()) {
        Frame fr = stack.back(); stack.pop_back();
        if (fr.next >= n || fr.node->children.empty()) continue;
        uint8_t b = d[fr.next];
        for (const auto& kv : fr.node->children) {
            if (!(kv.first == 0xFF00 || tokMatch(kv.first, b))) continue;
            for (int m : kv.second->matches) {
                const SigRecord& r = records_[m];
                if (!fmtOk(r)) continue;
                out.push_back({r.name, normalizeFamily(r.name),
                               60.0 + std::min(30.0, r.tokens.size() * 2.0),
                               startOff, r.tokens.size(), label});
            }
            if (fr.next + 1 < n) stack.push_back({kv.second.get(), fr.next + 1});
        }
    }
}

std::vector<Match> SigEngine::matchEP(const BinaryInfo& bin) const {
    std::vector<Match> out;
    const auto& d = bin.data;
    // AVENGERS (packing-box exe/msdos.py:24-43): MS-DOS EP hesabı —
    // header_size*16 + (CS << 4) + IP; MSDOS/LE kapılı imzalar artık ateşlenebilir
    size_t epOff = (size_t)-1;
    if (bin.fmt == FileFormat::MSDOS || bin.fmt == FileFormat::COM) {
        if (bin.msdosEntryOff != (uint64_t)-1 && bin.msdosEntryOff < d.size())
            epOff = (size_t)bin.msdosEntryOff;
    } else if (bin.entryFileOff != (uint64_t)-1 && bin.entryFileOff < d.size()) {
        epOff = (size_t)bin.entryFileOff;
    }
    if (epOff == (size_t)-1) return out;
    walk(epRoot_.get(), d.data(), d.size(), epOff,
         "EP imzası (peid_master v3)", &bin, out);
    return out;
}

void SigEngine::scanEntrySection(const BinaryInfo& bin, const char* label, size_t cap,
                                 std::vector<Match>& out) const {
    const auto& d = bin.data;
    if (bin.entrySection < 0 || (size_t)bin.entrySection >= bin.sections.size()) return;
    const auto& s = bin.sections[(size_t)bin.entrySection];
    if (!s.rawsize || s.rawoff >= d.size()) return;
    size_t lim = std::min<uint64_t>({s.rawsize, cap, d.size() - s.rawoff});
    for (size_t off = s.rawoff; off + 1 < s.rawoff + lim; ++off) {
        size_t before = out.size();
        walk(epRoot_.get(), d.data(), d.size(), off, label, &bin, out);
        walk(fullRoot_.get(), d.data(), d.size(), off, label, &bin, out);
        if (out.size() > before && out.size() > 4000) break;   // aşırı eşleşme koruması
    }
}

std::vector<Match> SigEngine::matchDeep(const BinaryInfo& bin, size_t maxSection) const {
    std::vector<Match> out = matchEP(bin);
    scanEntrySection(bin, "bölüm taraması (Deep)", maxSection, out);
    return out;
}

std::vector<Match> SigEngine::matchHardcore(const BinaryInfo& bin, size_t maxScan) const {
    std::vector<Match> out = matchDeep(bin);
    const auto& d = bin.data;
    size_t lim = std::min(d.size(), maxScan);
    for (size_t off = 0; off + 1 < lim; ++off) {
        // ilk-bayt kova: hiçbir kök anahtarı uymuyorsa hızlı geç
        uint8_t b = d[off];
        bool anyKey = false;
        for (uint16_t k : fullRootKeys_) if (k == 0xFF00 || tokMatch(k, b)) { anyKey = true; break; }
        if (!anyKey) continue;
        size_t before = out.size();
        walk(fullRoot_.get(), d.data(), d.size(), off, "tam-dosya imzası (Hardcore)", &bin, out);
        if (out.size() > before) {
            for (size_t i = before; i < out.size(); ) {
                if (out[i].length <= 4) out.erase(out.begin() + i);   // çok kısa full imza = gürültü
                else ++i;
            }
        }
        if (out.size() > 2000) break;
    }
    if (out.size() > 2000) out.resize(2000);
    return out;
}

// THANOS_PLUS_HARDCORE: tam-dosya imzaları her modda (kripto sabit katmanı ve
// DIE çok-biçimli desenler için). Yalnız fullRoot_ taranır; EP imzaları karışmaz.
std::vector<Match> SigEngine::matchFullFile(const BinaryInfo& bin, size_t maxScan) const {
    std::vector<Match> out;
    const auto& d = bin.data;
    size_t n = std::min(d.size(), maxScan);
    if (!n) return out;
    // ilk-bayt kova ön-elemesi (neoz by_first): aday ofsetleri hızla filtrele
    for (size_t off = 0; off + 1 < n; ++off) {
        uint8_t b = d[off];
        bool anyKey = false;
        for (uint16_t k : fullRootKeys_) if (k == 0xFF00 || tokMatch(k, b)) { anyKey = true; break; }
        if (!anyKey) continue;
        walk(fullRoot_.get(), d.data(), n, off, "tam-dosya imzası", &bin, out);
        if (out.size() > 512) break;
    }
    if (out.size() > 512) out.resize(512);
    return out;
}

std::vector<Match> SigEngine::matchSectionStarts(const BinaryInfo& bin) const {
    std::vector<Match> out;
    const auto& d = bin.data;
    for (const auto& s : bin.sections) {
        if (!s.rawsize || s.rawoff >= d.size()) continue;
        walk(secRoot_.get(), d.data(), d.size(), (size_t)s.rawoff,
             "bölüm-başı imzası", &bin, out);
    }
    return out;
}

} // namespace thanos
