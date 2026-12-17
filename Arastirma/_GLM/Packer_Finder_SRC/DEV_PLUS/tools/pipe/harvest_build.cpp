// ============================================================================
// harvest_build.cpp — tools/pipe — "thanos_pipe harvest-build"
//
// DEEP FULL-SWEEP (70.866 depo) hasat bilgi tabanını THANOS varlıklarına
// dönüştürür — Python'sız tam C++ üretim hattının yeni halkası:
//
//   GİRDİ (hasat kökü — pipeline.py çıktısı):
//     kb/files_index*.jsonl  — yüksek-değerli dosya indeksi (repo/kategori/
//                              yol/sha256/etiket)  [etiket: yara|peid|sig|src|db]
//     kb/files/<aa>/<sha256> — dosyaların TAM içerikleri (içerik-öncelikli dedup)
//     kb/signals*.jsonl      — satır-düzeyi sinyaller (k/t/r/c/p/n/h)
//     state*.jsonl           — depo başına süpürme durumu
//     repos.tsv              — depo → kategori eşlemesi
//
//   ÇIKTI:
//     signatures/harvest_master.sig  — userdb biçiminde yeni imza DB'si
//                                      (YARA hex/ascii dizeleri + depolardan
//                                      userdb girişleri; mevcut master'lara
//                                      karşı desen-düzeyi dedup ile)
//     signatures/harvest_names.inc   — motor-gömme ad tablosu (yeni packer
//                                      belirteçleri; ≥2 depo teyitli)
//     signatures/harvest_stats.json  — süpürme istatistikleri (test + belge)
//
// FP korumaları (üretim zamanı):
//   * desen ≥ 8 bayt TOPLAM ve ≥ 6 SOMUT bayt (yükleyici de zorunlu kılar)
//   * joker oranı ≤ %60, desen ≤ 256 bayt
//   * aile eşlemesi başarısız (packer-ilgisiz) kurallar ATILIR
//   * mevcut peid_master / peid_master_v3 / die_fmt_sigs / die_ep_sigs
//     desenleriyle birebir çakışanlar ATILIR
// ============================================================================
#include "pipe_util.hpp"
#include "pjson.hpp"
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>

using namespace pu;

namespace harvest_build {

// yerel satır-ayırıcı (pipe_util'da yok)
static inline void splitLinesOf(const std::string& text, std::vector<std::string>& out) {
    out.clear();
    std::string cur;
    for (char c : text) {
        if (c == '\n') { if (!cur.empty() && cur.back() == '\r') cur.pop_back(); out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    if (!cur.empty()) { if (cur.back() == '\r') cur.pop_back(); out.push_back(cur); }
}
#define splitLines splitLinesOf
#define trim pyStrip

// ---------------------------------------------------------------------------
// Packer aile sözlüğü — sınıflandırma + ilgililik kapısı
// (sigengine.cpp FAMILY_DICT + DEEP Çin koruyucu ekosistemi + .NET obfuscator
//  ad alanı — madencilik kaynaklı genişletme)
// ---------------------------------------------------------------------------
static const struct { const char* needle; const char* family; const char* cat; } FAM[] = {
    // --- native koruyucular ---
    {"vmprotect", "VMProtect", "VMP"}, {"vmp0", "VMProtect", "VMP"}, {"vmp1", "VMProtect", "VMP"},
    {"vmp2", "VMProtect", "VMP"}, {".vmp", "VMProtect", "VMP"}, {"vmenter", "VMProtect", "VMP"},
    {"themida", "Themida", "THM"}, {"winlicense", "WinLicense", "THM"}, {"winlice", "WinLicense", "THM"},
    {".themida", "Themida", "THM"}, {".winlice", "WinLicense", "THM"},
    {"enigma", "Enigma Protector", "ENG"}, {"enigmavb", "Enigma Virtual Box", "ENG"},
    {"%default folder%", "Enigma Virtual Box", "ENG"},
    {"aspack", "ASPack", "KPE"}, {"asprotect", "ASProtect", "KPE"}, {".adata", "ASPack", "KPE"},
    {"armadillo", "Armadillo", "KPE"}, {".armadillo", "Armadillo", "KPE"},
    {"execryptor", "EXECryptor", "KPE"}, {"exe-cryptor", "EXECryptor", "KPE"},
    {"pecompact", "PECompact", "KPE"}, {"pec1", "PECompact", "KPE"}, {"pec2", "PECompact", "KPE"},
    {"petite", "Petite", "KPE"}, {".petite", "Petite", "KPE"},
    {"telock", "tElock", "KPE"}, {".telock", "tElock", "KPE"},
    {"mpress", "MPRESS", "KPE"}, {".mpress1", "MPRESS", "KPE"}, {".mpress2", "MPRESS", "KPE"},
    {"nspack", "NSPack", "KPE"}, {"upack", "Upack", "KPE"}, {"fsg", "FSG", "KPE"},
    {"mew", "MEW", "KPE"}, {"molebox", "MoleBox", "KPE"}, {"neolite", "NeoLite", "KPE"},
    {"pelock", "PELock", "KPE"}, {"svkp", "SVKP", "KPE"}, {"pespin", "PESpin", "KPE"},
    {"starforce", "StarForce", "KPE"}, {"safedisc", "SafeDisc", "KPE"}, {"securom", "SecuROM", "KPE"},
    {"hackshield", "HackShield", "KPE"}, {"obsidium", "Obsidium", "KPE"},
    {"zprotect", "ZProtect", "KPE"}, {"acprotect", "ACProtect", "KPE"},
    {"wwpack", "WWPack", "KPE"}, {"pebundle", "PEBundle", "KPE"}, {"pepack", "PEPack", "KPE"},
    {"rlpack", "RLPack", "KPE"}, {"epack", "EPack", "KPE"}, {"upolyx", "UPolyX", "UPX"},
    {"xpack", "XPack", "KPE"}, {"vpacker", "VPacker", "KPE"}, {"beropacker", "BeRo", "KPE"},
    {"yoda", "Yoda Protector", "KPE"}, {"jdpack", "JDPack", "KPE"},
    {"upx", "UPX", "UPX"}, {"ultimate packer", "UPX", "UPX"}, {"$info: this file is packed", "UPX", "UPX"},
    {"upx0", "UPX", "UPX"}, {"upx1", "UPX", "UPX"}, {"upx2", "UPX", "UPX"}, {"upx!", "UPX", "UPX"},
    {"lzma", "LZMA", "KPE"}, {"lzmat", "LZMAT", "KPE"},
    {"sfx", "SFX Archive", "KUR"}, {"self-extract", "SFX Archive", "KUR"},
    // --- .NET ---
    {"confuserex", "ConfuserEx", "CFX"}, {"confuser", "ConfuserEx", "CFX"},
    {"confusedbyattribute", "ConfuserEx", "CFX"}, {"confuser.runtime", "ConfuserEx", "CFX"},
    {"eazfuscator", "Eazfuscator", "EAZ"}, {"executevmposition", "Eazfuscator", "EAZ"},
    {"net reactor", ".NET Reactor", "NTR"}, {"nr_nli", ".NET Reactor", "NTR"},
    {"nr_startup", ".NET Reactor", "NTR"}, {"#guld", ".NET Reactor", "NTR"}, {"#blop", ".NET Reactor", "NTR"},
    {"smartassembly", "SmartAssembly", "SMA"}, {"poweredbyattribute", "SmartAssembly", "SMA"},
    {"houseofcards", "SmartAssembly", "SMA"}, {"smartexceptions", "SmartAssembly", "SMA"},
    {"de4dot", "de4dot (.NET)", "D4"}, {"dnspy", "dnSpy (.NET)", "D4"},
    {"agile.net", "Agile.NET", "D4"}, {"clisecure", "Agile.NET", "D4"},
    {"babelobfuscator", "Babel", "D4"}, {"#babel", "Babel", "D4"},
    {"goliath", "Goliath.NET", "D4"}, {"#goliath", "Goliath.NET", "D4"},
    {"dotfuscator", "Dotfuscator", "D4"}, {"crypto obfuscator", "Crypto Obfuscator", "D4"},
    {"spices.net", "Spices.Net", "D4"}, {"xenocode", "Xenocode", "D4"},
    {"codeveil", "CodeVeil", "D4"}, {"dnguard", "DNGuard", "D4"},
    {"zyxdnguarder", "DNGuard", "D4"}, {"ilprotector", "ILProtector", "D4"},
    {"maxtocode", "MaxtoCode", "D4"}, {"yano", "Yano", "D4"},
    {"obfuscar", "Obfuscar", "D4"}, {"dotnetz", ".NETZ", "D4"},
    {"netshrink", ".netshrink", "D4"}, {"skater", "Skater", "D4"},
    // --- Python ---
    {"pyinstaller", "PyInstaller", "PYC"}, {"pyi-", "PyInstaller", "PYC"},
    {"pyarmor", "PyArmor", "PYC"}, {"__pyarmor__", "PyArmor", "PYC"},
    {"pytransform", "PyArmor", "PYC"}, {"py2exe", "py2exe", "PYC"},
    {"nuitka", "Nuitka", "PYC"}, {"pyz", "PYZ", "PYC"},
    {"pythonscript", "py2exe", "PYC"}, {"mei\x0c\x0b\n\x0b\x0e", "PyInstaller", "PYC"},
    {"_meipass", "PyInstaller", "PYC"}, {"meipass2", "PyInstaller", "PYC"},
    // --- Electron / Node / JS ---
    {"electron ", "Electron", "ASR"}, {"electron-", "Electron", "ASR"}, {"electron/", "Electron", "ASR"},
    {"app.asar", "Electron", "ASR"},
    {"asar", "ASAR", "ASR"}, {"bytenode", "bytenode", "ASR"},
    {"jsc", "V8 JSC", "ASR"}, {"hermes", "Hermes", "ASR"},
    {"hbc", "Hermes", "ASR"}, {"jsfuck", "JSFuck", "JS"},
    {"obfuscator.io", "obfuscator.io", "JS"}, {"_0x", "obfuscator.io", "JS"},
    {"jjencode", "jjencode", "JS"}, {"aaencode", "aaencode", "JS"},
    {"eval(function(p,a,c,k,e,", "Dean Edwards packer", "JS"}, {"webpack", "webpack", "JS"},
    {"__webpack_require__", "webpack", "JS"},
    // --- Java / Android ---
    {"cafebabe", "Java Class", "JVM"}, {"allatori", "Allatori", "JVM"},
    {"zelix", "Zelix KlassMaster", "JVM"}, {"proguard", "ProGuard", "JVM"},
    {"dasho", "DashO", "JVM"}, {"stringer", "Stringer", "JVM"},
    {"dex\n035", "DEX", "DRX"}, {".dex", "DEX", "DRX"}, {"dex2", "dex2jar", "DRX"}, {"dexdump", "DEX", "DRX"}, {"dexhunter", "DexHunter", "DRX"}, {"odex", "ODEX", "DRX"}, {"apk", "APK", "DRX"},
    // --- Çin Android koruyucuları (DEEP kat.13) ---
    {"libjiagu", "360 Jiagu", "DRX"}, {"jiagu", "360 Jiagu", "DRX"},
    {"360jiagu", "360 Jiagu", "DRX"}, {"qihoo", "360 Jiagu", "DRX"}, {"360加固", "360 Jiagu", "DRX"}, {"bangcle", "Bangcle", "DRX"},
    {"libsecexe", "Bangcle", "DRX"}, {"libsecmain", "Bangcle", "DRX"},
    {"secneo", "Bangcle/SecNeo", "DRX"}, {"ijiami", "Ijiami", "DRX"},
    {"librsprotect", "Ijiami", "DRX"}, {"libexecmain", "Ijiami", "DRX"},
    {"libshell", "Ijiami", "DRX"},
    {"legu", "Tencent Legu", "DRX"}, {"libshella", "Tencent Legu", "DRX"},
    {"libtup", "Tencent Legu", "DRX"}, {"libtprt", "Tencent Legu", "DRX"},
    {"libbugly", "Tencent Legu", "DRX"},
    {"baiduprotect", "Baidu", "DRX"}, {"libbaiduprotect", "Baidu", "DRX"},
    {"nesec", "Yidun (NetEase)", "DRX"}, {"libnesec", "Yidun (NetEase)", "DRX"},
    {"yidun", "Yidun (NetEase)", "DRX"}, {"netease", "Yidun (NetEase)", "DRX"},
    {"dexhelper", "Dingxiang", "DRX"}, {"libdexhelper", "Dingxiang", "DRX"},
    {"dingxiang", "Dingxiang", "DRX"}, {"mobisec", "Mobisec", "DRX"},
    {"nagain", "Nagain", "DRX"}, {"naga", "Nagain", "DRX"},
    {"payegis", "PayEgis", "DRX"}, {"aliprotect", "Alibaba", "DRX"},
    {"tencent", "Tencent Legu", "DRX"}, {"baidu", "Baidu", "DRX"},
    {"qihoo", "360 Jiagu", "DRX"}, {"梆梆", "Bangcle", "DRX"},
    {"爱加密", "Ijiami", "DRX"}, {"加固", "Android Jiagu", "DRX"},
    {"娜迦", "Nagain", "DRX"}, {"网易易盾", "Yidun (NetEase)", "DRX"},
    {"顶象", "Dingxiang", "DRX"}, {"腾讯", "Tencent Legu", "DRX"},
    // --- AutoIt / kurulum / betik paketleri ---
    {"autoit", "AutoIt", "A3X"}, {"au3", "AutoIt", "A3X"}, {"a3x", "AutoIt", "A3X"},
    {"nsis", "NSIS", "KUR"}, {"nullsoft", "NSIS", "KUR"},
    {"inno setup", "Inno Setup", "KUR"}, {"inno", "Inno Setup", "KUR"},
    {"installshield", "InstallShield", "KUR"}, {"wise", "Wise Installer", "KUR"},
    {"msi", "MSI", "KUR"}, {"winrar sfx", "WinRAR SFX", "KUR"},
    {"7-zip sfx", "7-Zip SFX", "KUR"}, {"7z sfx", "7-Zip SFX", "KUR"},
    {"autohotkey", "AutoHotKey", "A3X"},
    // --- wxapkg / WeChat ---
    {"wxapkg", "wxapkg", "WXA"}, {"v1mmwx", "wxapkg (şifreli)", "WXA"},
    {"wechat", "WeChat", "WXA"}, {"微信", "WeChat", "WXA"}, {"小程序", "WeChat Mini-Program", "WXA"},
    // --- firmware / oyun ---
    {"trx", "TRX Firmware", "IOT"}, {"uimage", "U-Boot uImage", "IOT"},
    {"squashfs", "SquashFS", "IOT"}, {"cramfs", "CramFS", "IOT"},
    {"jffs2", "JFFS2", "IOT"}, {"yaffs", "YAFFS", "IOT"}, {"binwalk", "Binwalk Magic", "IOT"},
    {"unityfs", "Unity", "OYN"}, {"unity", "Unity", "OYN"},
    {"global-metadata", "Unity IL2CPP", "OYN"}, {"il2cpp", "Unity IL2CPP", "OYN"},
    {"renpy", "RenPy", "OYN"}, {"rpyc", "RenPy", "OYN"}, {"rpa-", "RenPy", "OYN"},
    {"rgssad", "RPG Maker", "OYN"}, {"godot", "Godot", "OYN"}, {"gdpc", "Godot", "OYN"},
    {"unreal", "Unreal", "OYN"},
    // --- genel ---
    {"crypter", "Unknown Crypter", "KPE"}, {"packer", "Unknown Packer", "KPE"},
    {"packed", "Unknown Packer", "KPE"}, {"protector", "Unknown Protector", "KPE"},
    {"obfuscator", "Unknown Obfuscator", "JS"}, {"obfuscated", "Unknown Obfuscator", "JS"},
    {"virtualiz", "Virtualized", "DEV"}, {"devirtual", "Devirtualized", "DEV"},
};
static const size_t FAM_N = sizeof(FAM) / sizeof(FAM[0]);

// needle araması: küçük harf içerik + SINIR denetimi.
// Saf [a-z0-9] needle'lar yalnız kelime-başında eşleşir (kelime içi
// "fraMEWork"→mew, "HasPacker"→aspack yanlış atamalarını engeller).
static bool containsWord(const std::string& lowText, const std::string& needle) {
    bool pureAlnum = !needle.empty();
    for (char c : needle)
        if (!isalnum((unsigned char)c)) { pureAlnum = false; break; }
    size_t pos = 0;
    while ((pos = lowText.find(needle, pos)) != std::string::npos) {
        if (!pureAlnum) return true;
        bool prevOk = pos == 0 || !isalnum((unsigned char)lowText[pos - 1]);
        if (prevOk) return true;
        ++pos;
    }
    return false;
}

static bool famFrom(const std::string& lowText, std::string& famOut, std::string& catOut) {
    for (size_t i = 0; i < FAM_N; ++i) {
        if (containsWord(lowText, FAM[i].needle)) {
            famOut = FAM[i].family; catOut = FAM[i].cat; return true;
        }
    }
    return false;
}

// ---------------------------------------------------------------------------
// FP KALKANI 2 — API-adı görünümlü ASCII desenler.
// YARA kurallarındaki $str = "kernel32", "GetCurrentProcess" gibi Win32 API
// adları packer'a özgü DEĞİLDİR: Windows-ilişkili her ikilide (Go ELF'leri
// dahil) bulunur ve 8-bayt imzaya dönüşünce yanlış pozitif üretir.
// Kural: 8-32 bayt, tamamen [A-Za-z0-9_.] karakterlerinden oluşan desenler:
//   * genel sistem sözcüğü içeriyorsa (kernel32/debugger/process/...) RED,
//   * yoksa ve saf-alfanumerikse (API-adı biçimi) RED.
// ("MEI\x0C..." gibi kontrol baytlı ya da "UPX!" gibi noktalama içeren
//  gerçek magic'ler ve jokerli yapısal desenler etkilenmez.)
// ---------------------------------------------------------------------------
static bool asciiNameLike(const std::string& norm) {
    if (norm.size() < 16 || norm.size() > 64) return false;   // 8..32 bayt
    std::string decoded;
    decoded.reserve(norm.size() / 2);
    auto hv = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (size_t i = 0; i + 1 < norm.size(); i += 2) {
        char h1 = norm[i], h2 = norm[i + 1];
        if (h1 == '?' || h2 == '?') return false;              // joker → yapısal desen
        int a = hv(h1), b = hv(h2);
        if (a < 0 || b < 0) return false;
        unsigned char ch = (unsigned char)((a << 4) | b);
        if (!(isalnum(ch) || ch == '_' || ch == '.')) return false;  // kontrol/noktalama → gerçek imza
        decoded += char(ch);
    }
    std::string low = toLower(decoded);
    static const char* GEN[] = {
        "kernel32", "user32", "ntdll", "msvcrt", "advapi32", "ole32", "oleaut32",
        "shell32", "wininet", "crypt32", "ws2_32", "gdi32", "microsoft",
        "windows", "system32", "software\\", "debugger", "debug", "getcurrent",
        "process", "thread", "module", "virtual", "memory", "create", "load",
        "library", "exception", "runtime", "assembly", "delegate", "marshal",
        "pipe", "remote", "system", "registry", "service", "driver", "device",
    };
    for (const char* g : GEN)
        if (low.find(g) != std::string::npos) return true;
    bool pureAlnum = true;
    for (char c : decoded)
        if (!isalnum((unsigned char)c)) { pureAlnum = false; break; }
    return pureAlnum;   // 8-32 bayt saf-alfanumerik → API-adı benzeri
}

// ---------------------------------------------------------------------------
// userdb çözümleyici (mevcut DB'ler + hasat peid/sig dosyaları için)
// ---------------------------------------------------------------------------
struct UserdbEntry { std::string name, sig, src; bool epOnly = true; std::string fmt; };

static std::string normSig(const std::string& sig) {
    // "60 BE ?? ?? 8D" → "60BE????8D" (karşılaştırma anahtarı)
    std::string o;
    for (char c : sig) {
        if (c == ' ' || c == '\t') continue;
        o += char(toupper((unsigned char)c));
    }
    return o;
}

static void parseUserdb(const std::string& text, std::vector<UserdbEntry>& out) {
    std::string name, sig, src, fmt;
    bool epOnly = true, inBlock = false;
    std::vector<std::string> lines;
    splitLines(text, lines);
    auto flush = [&]() {
        if (inBlock && !name.empty() && !sig.empty()) {
            UserdbEntry e; e.name = name; e.sig = normSig(sig);
            e.epOnly = epOnly; e.src = src; e.fmt = fmt;
            out.push_back(e);
        }
        name.clear(); sig.clear(); src.clear(); fmt.clear(); epOnly = true; inBlock = false;
    };
    for (auto& raw : lines) {
        std::string s = trim(raw);
        if (s.empty()) continue;
        if (s[0] == ';') {
            if (s.rfind("; src=", 0) == 0) src = s.substr(6);
            else if (s.rfind("; format", 0) == 0) {
                size_t eq = s.find('=');
                if (eq != std::string::npos) fmt = toLower(trim(s.substr(eq + 1)));
            }
            continue;
        }
        if (s.front() == '[' && s.back() == ']') { flush(); name = s.substr(1, s.size() - 2); inBlock = true; continue; }
        size_t eq = s.find('=');
        if (eq != std::string::npos) {
            std::string k = toLower(trim(s.substr(0, eq))), v = trim(s.substr(eq + 1));
            if (k == "signature") sig = v;
            else if (k == "ep_only") epOnly = (v == "true" || v == "1" || v == "yes");
        }
    }
    flush();
}

// ---------------------------------------------------------------------------
// YARA kural çözümleyici
// ---------------------------------------------------------------------------
struct YaraStr { bool isHex = true; std::string raw; };   // raw: hex-dizi veya ascii
struct YaraRule { std::string name, meta, cond; std::vector<YaraStr> strs; };

static void parseYara(const std::string& text, std::vector<YaraRule>& out) {
    // satır satır: 'rule' başlangıcı → parantez derinliği ile blok sonu
    std::vector<std::string> lines;
    splitLines(text, lines);
    bool inRule = false; int depth = 0;
    std::string name, meta, cond;
    std::vector<YaraStr> strs;
    bool inStrings = false;
    std::string hexPending;   // çok satırlı { ... } hex bloğu biriktirici
    bool inHexBlock = false;
    auto flush = [&]() {
        if (inRule && !name.empty()) {
            YaraRule r; r.name = name; r.meta = meta; r.cond = cond; r.strs = strs;
            out.push_back(r);
        }
        inRule = false; depth = 0; name.clear(); meta.clear(); cond.clear(); strs.clear(); inStrings = false;
        inHexBlock = false; hexPending.clear();
    };
    for (auto& raw : lines) {
        std::string s = trim(raw);
        if (s.empty()) continue;
        if (inHexBlock) {
            hexPending += " " + s;
            if (s.find('}') != std::string::npos) {
                YaraStr y; y.isHex = true;
                size_t e = hexPending.find('}');
                y.raw = hexPending.substr(0, e);
                strs.push_back(y);
                inHexBlock = false; hexPending.clear();
            }
            continue;
        }
        if (!inRule) {
            // (private |global )*rule İsim [: etiketler] {
            static const std::regex re(R"(^(?:private\s+|global\s+)*rule\s+([A-Za-z_][\w]*)[^{]*\{)",
                                       std::regex::optimize);
            std::smatch m;
            if (std::regex_search(s, m, re)) {
                inRule = true;
                name = m[1].str();
                depth = int(std::count(s.begin(), s.end(), '{')) - int(std::count(s.begin(), s.end(), '}'));
                if (depth <= 0 && s.find('}') != std::string::npos) { flush(); }
                continue;
            }
            continue;
        }
        depth += int(std::count(s.begin(), s.end(), '{')) - int(std::count(s.begin(), s.end(), '}'));
        if (depth <= 0) { flush(); continue; }
        std::string low = toLower(s);
        if (low == "strings:") { inStrings = true; continue; }
        if (low == "condition:") { inStrings = false; continue; }
        if (inStrings) {
            // $a = { XX ?? 3F } (tek VEYA çok satır) | $s = "ascii"
            static const std::regex rOpen(R"re(\$\w+\s*=\s*\{)re", std::regex::optimize);
            static const std::regex rStr(R"re(\$\w+\s*=\s*"((?:[^"\\]|\\.)*)")re", std::regex::optimize);
            std::smatch m;
            if (std::regex_search(s, m, rOpen)) {
                std::string rest = s.substr(m.position() + m.length());
                size_t e = rest.find('}');
                if (e != std::string::npos) {
                    YaraStr y; y.isHex = true; y.raw = rest.substr(0, e);
                    strs.push_back(y);
                } else {
                    inHexBlock = true; hexPending = rest;
                }
                continue;
            }
            if (std::regex_search(s, m, rStr)) { YaraStr y; y.isHex = false; y.raw = m[1].str(); strs.push_back(y); }
        } else if (low.rfind("meta:", 0) == 0 || inStrings == false) {
            // meta satırları (description=...) ve condition gövdesi toplanır
            if (low.find("description") != std::string::npos || low.find("author") != std::string::npos)
                meta += " " + s;
            else if (low.find("condition") == std::string::npos && depth > 0)
                cond += " " + s;   // condition gövdesi (çok satırlı)
        }
        if (low.find("condition:") != std::string::npos) inStrings = false;
    }
    flush();
}

// YARA hex-dizisi → userdb deseni. Başarısız → boş dize.
//   kabul: 2-hex / ?? / ?X / X? tokenler; [N] sabit-atlaması → N joker;
//   (A|B) alternatifi → en uzun dal; 8..256 bayt; somut ≥ 6; joker ≤ %%60
static std::string yaraHexToSig(const std::string& hexRaw, size_t* nBytes, size_t* nConcrete) {
    std::string tokens;   // aralıklı userdb deseni
    size_t nb = 0, nc = 0;
    std::string h = hexRaw;
    // yorumları atla (/* */)
    size_t cs;
    while ((cs = h.find("/*")) != std::string::npos) {
        size_t ce = h.find("*/", cs + 2);
        if (ce == std::string::npos) { h.resize(cs); break; }
        h.erase(cs, ce - cs + 2);
    }
    // alternatifleri en uzun dala indir: (AA BB | CC DD EE) → CC DD EE
    size_t ap;
    int altsDone = 0;
    while ((ap = h.find('(')) != std::string::npos && altsDone < 64) {
        size_t cp = h.find(')', ap);
        if (cp == std::string::npos) return "";
        std::string inner = h.substr(ap + 1, cp - ap - 1);
        // en uzun dal (| ile bölünmüşlerden en uzunu)
        std::string best;
        {
            std::vector<std::string> parts;
            std::string cur;
            for (char c : inner) {
                if (c == '|') { parts.push_back(cur); cur.clear(); }
                else cur += c;
            }
            parts.push_back(cur);
            for (auto& p : parts) {
                std::string t = pyStrip(p);
                if (t.size() > best.size()) best = t;
            }
        }
        h = h.substr(0, ap) + " " + best + " " + h.substr(cp + 1);
        ++altsDone;
    }
    std::vector<std::string> parts = pySplitWs(h);
    for (auto& p0 : parts) {
        std::string p = trim(p0);
        if (p.empty()) continue;
        // sabit atlama [N] → N tam joker
        if (p.size() >= 3 && p.front() == '[' && p.back() == ']') {
            std::string num = p.substr(1, p.size() - 2);
            bool dig = !num.empty() && num.find_first_not_of("0123456789") == std::string::npos;
            if (!dig) return "";   // [N-M] değişken atlama → desteklenmez
            int n = atoi(num.c_str());
            if (n < 1 || n > 64) return "";
            for (int i = 0; i < n; ++i) { tokens += "?? "; ++nb; }
            continue;
        }
        if (p.size() == 2 && p[0] == '?' && p[1] == '?') { tokens += "?? "; ++nb; continue; }
        if (p.size() == 2 && p[0] == '?') { tokens += p + " "; ++nb; ++nc; continue; }   // ?X yarım
        if (p.size() == 2 && p[1] == '?') { tokens += p + " "; ++nb; ++nc; continue; }   // X? yarım
        if (p.size() == 2 && isxdigit((unsigned char)p[0]) && isxdigit((unsigned char)p[1])) {
            tokens += p + " "; ++nb; ++nc; continue;
        }
        return "";   // bilinmeyen token
    }
    *nBytes = nb; *nConcrete = nc;
    if (nb < 8 || nb > 256) return "";
    if (nc < 6) return "";
    if (nb - nc > nb * 6 / 10) return "";   // joker > %60
    return trim(tokens);
}

// ascii dize → userdb hex deseni (\xNN kaçışları dahil)
static std::string asciiToSig(const std::string& s, size_t* nBytes, size_t* nConcrete) {
    if (s.size() < 4 || s.size() > 1024) return "";
    std::string bytes;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '\\' && i + 1 < s.size()) {
            char n = s[i + 1];
            if (n == 'x' && i + 3 < s.size()) {
                auto hv = [](char ch) -> int {
                    if (ch >= '0' && ch <= '9') return ch - '0';
                    if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
                    if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
                    return -1;
                };
                int hi = hv(s[i + 2]), lo = i + 3 < s.size() ? hv(s[i + 3]) : -1;
                if (hi >= 0 && lo >= 0) { bytes += char((hi << 4) | lo); i += 3; continue; }
                return "";
            }
            if (n == 'n') { bytes += '\n'; i += 1; continue; }
            if (n == 't') { bytes += '\t'; i += 1; continue; }
            if (n == 'r') { bytes += '\r'; i += 1; continue; }
            if (n == '\\') { bytes += '\\'; i += 1; continue; }
            if (n == '"') { bytes += '"'; i += 1; continue; }
            return "";
        }
        bytes += c;
    }
    if (bytes.size() < 8 || bytes.size() > 256) return "";
    for (unsigned char c : bytes)
        if (c < 32 && c != '\n' && c != '\t' && c != '\r') return "";
    std::string o;
    char b[4];
    for (unsigned char c : bytes) { snprintf(b, sizeof b, "%02X ", c); o += b; }
    *nBytes = bytes.size(); *nConcrete = bytes.size();
    return trim(o);
}

// ---------------------------------------------------------------------------
// Çalıştırıcı
// ---------------------------------------------------------------------------
struct FileIdx { std::string repo, cat, path, sha, tag; long long size; };

static std::string shaPath(const std::string& kb, const std::string& sha) {
    return pathJoin(pathJoin(pathJoin(kb, "kb/files"), sha.substr(0, 2)), sha);
}

int run(const std::string& kb, const std::string& outDir, const std::string& engineSrc) {
    // çıktı kökünü garanti et
    mkDirPortable(outDir.c_str());
    // ---- 0) süpürme durumu -------------------------------------------------
    long long stOk = 0, stDead = 0, stToobig = 0, stEmpty = 0, stBadtar = 0, stErr = 0, stSlow = 0, stOther = 0;
    long long totalRepos = 0;
    {
        std::vector<std::string> files;
        if (listDir(kb, files)) {
            for (auto& f : files) {
                if (f.rfind("state", 0) == 0 && f.find(".jsonl") != std::string::npos) {
                    std::string txt;
                    if (readText(pathJoin(kb, f), txt)) {
                        std::vector<std::string> lines; splitLines(txt, lines);
                        for (auto& ln : lines) {
                            if (ln.empty()) continue;
                            pj::Value v; std::string err;
                            if (!pj::loads(ln, v, &err) || !v.isObj()) continue;
                            std::string st = v.has("st") && v["st"].isStr() ? v["st"].asString() : "";
                            if (st == "ok") ++stOk;
                            else if (st == "dead") ++stDead;
                            else if (st == "toobig") ++stToobig;
                            else if (st == "empty") ++stEmpty;
                            else if (st == "badtar") ++stBadtar;
                            else if (st == "err") ++stErr;
                            else if (st == "slow") ++stSlow;
                            else if (!st.empty()) ++stOther;
                        }
                    }
                }
            }
        }
        std::string tsv;
        if (readText(pathJoin(kb, "repos.tsv"), tsv)) {
            std::vector<std::string> lines; splitLines(tsv, lines);
            for (auto& ln : lines) if (!trim(ln).empty()) ++totalRepos;
        }
    }
    printf("[harvest] süpürme durumu: toplam=%lld ok=%lld dead=%lld toobig=%lld empty=%lld badtar=%lld slow=%lld err=%lld\n",
           totalRepos, stOk, stDead, stToobig, stEmpty, stBadtar, stSlow, stErr);

    // ---- 1) mevcut imzalar (dedup tabanı) ----------------------------------
    std::unordered_set<std::string> existingSigs;
    size_t existingCount = 0;
    {
        std::vector<std::string> dbs = {
            pathJoin(outDir, "peid_master.sig"), pathJoin(outDir, "peid_master_v3.sig"),
            pathJoin(outDir, "die_fmt_sigs.sig"), pathJoin(outDir, "crypto_constants.sig"),
        };
        for (auto& db : dbs) {
            std::string txt;
            if (!readText(db, txt)) continue;
            std::vector<UserdbEntry> es; parseUserdb(txt, es);
            for (auto& e : es) { existingSigs.insert(e.sig); ++existingCount; }
        }
        // die_ep_sigs.txt: "isim<TAB>hex" satırları
        std::string de;
        if (readText(pathJoin(outDir, "die_ep_sigs.txt"), de)) {
            std::vector<std::string> lines; splitLines(de, lines);
            for (auto& ln : lines) {
                size_t t = ln.find('\t');
                if (t != std::string::npos) existingSigs.insert(normSig(ln.substr(t + 1)));
            }
        }
    }
    printf("[harvest] dedup tabanı: %zu mevcut imza\n", existingSigs.size());

    // ---- 2) yüksek-değerli dosya indeksi ------------------------------------
    std::vector<FileIdx> idx;
    std::unordered_map<std::string, FileIdx> bySha;   // sha → ilk kaynak
    {
        std::vector<std::string> files;
        if (listDir(pathJoin(kb, "kb"), files)) {
            for (auto& f : files) {
                if (f.rfind("files_index", 0) == 0 && f.find(".jsonl") != std::string::npos) {
                    std::string txt;
                    if (!readText(pathJoin(pathJoin(kb, "kb"), f), txt)) continue;
                    std::vector<std::string> lines; splitLines(txt, lines);
                    for (auto& ln : lines) {
                        if (ln.empty()) continue;
                        pj::Value v; std::string err;
                        if (!pj::loads(ln, v, &err) || !v.isObj()) continue;
                        FileIdx fi;
                        fi.repo = v.has("r") ? v["r"].asString() : "";
                        fi.cat  = v.has("c") ? v["c"].asString() : "";
                        fi.path = v.has("p") ? v["p"].asString() : "";
                        fi.sha  = v.has("s") ? v["s"].asString() : "";
                        fi.tag  = v.has("t") ? v["t"].asString() : "";
                        fi.size = v.has("z") ? v["z"].asInt() : 0;
                        if (fi.sha.size() != 64) continue;
                        idx.push_back(fi);
                        if (!bySha.count(fi.sha)) bySha[fi.sha] = fi;
                    }
                }
            }
        }
    }
    printf("[harvest] HV dosya indeksi: %zu kayıt / %zu benzersiz içerik\n", idx.size(), bySha.size());

    // ---- 3) imza üretimi: yara + peid + sig etiketli benzersiz dosyalar -----
    struct OutSig { std::string name, sig, src, fmt; bool epOnly; };
    std::vector<OutSig> outSigs;
    std::unordered_set<std::string> outSeen;
    long long yaraRulesSeen = 0, yaraRulesKept = 0, yaraStrsKept = 0, userdbEntriesSeen = 0, userdbKept = 0, fpBlacklisted = 0;
    std::map<std::string, long long> famCount;

    for (auto& kv : bySha) {
        const FileIdx& fi = kv.second;
        if (fi.tag != "yara" && fi.tag != "peid" && fi.tag != "sig") continue;
        std::string txt;
        if (!readText(shaPath(kb, kv.first), txt)) continue;
        if (txt.size() > 4u * 1024 * 1024) continue;

        if (fi.tag == "yara") {
            std::vector<YaraRule> rules; parseYara(txt, rules);
            for (auto& r : rules) {
                ++yaraRulesSeen;
                // aile: önce kural ADI + İLK dize (en keskin sinyal), sonra meta
                std::string fam, cat;
                bool famOk = false;
                {
                    std::string primary = toLower(r.name);
                    if (!r.strs.empty()) primary += " " + toLower(r.strs[0].raw);
                    famOk = famFrom(primary, fam, cat);
                }
                if (!famOk)
                    famOk = famFrom(toLower(r.name + " " + r.meta), fam, cat);
                if (!famOk) {
                    // son şans: tüm dizeler (packer-imzalı karma kurallar)
                    std::string all = toLower(r.name);
                    for (auto& s : r.strs) all += " " + toLower(s.raw);
                    famOk = famFrom(all, fam, cat);
                }
                if (!famOk) continue;   // packer-ilgisiz kural
                bool epOnly = toLower(r.cond).find("entrypoint") != std::string::npos;
                std::string fmt;
                {
                    std::string allLow = toLower(r.meta + " " + r.cond);
                    if (allLow.find("elf.") != std::string::npos) fmt = "elf";
                    else if (allLow.find("macho.") != std::string::npos) fmt = "macho";
                }
                int used = 0;
                for (auto& s : r.strs) {
                    if (used >= 3) break;
                    std::string sig; size_t nb = 0, nc = 0;
                    if (s.isHex) sig = yaraHexToSig(s.raw, &nb, &nc);
                    else sig = asciiToSig(s.raw, &nb, &nc);
                    if (sig.empty()) continue;
                    std::string norm = normSig(sig);
                    if (existingSigs.count(norm) || outSeen.count(norm)) continue;
                    if (asciiNameLike(norm)) { ++fpBlacklisted; continue; }   // API-adı FP kalkanı
                    outSeen.insert(norm);
                    OutSig o;
                    o.name = fam + " [" + r.name + "]";
                    o.sig = sig; o.src = fi.repo; o.fmt = fmt; o.epOnly = epOnly;
                    outSigs.push_back(o);
                    ++used; ++yaraStrsKept; ++famCount[fam];
                }
                ++yaraRulesKept;
            }
        } else {
            // userdb biçimli dosya (peid / sig etiketli)
            std::vector<UserdbEntry> es; parseUserdb(txt, es);
            for (auto& e : es) {
                ++userdbEntriesSeen;
                if (e.sig.size() < 16) continue;
                // FFRI-kanıtlı FP kara listesi (merge_userdb ile aynı)
                if (toLower(e.name).find("yodas_protector_v1033") != std::string::npos) {
                    ++fpBlacklisted; continue;
                }
                std::string fam, cat;
                if (!famFrom(toLower(e.name), fam, cat)) {
                    // derleyici imzaları (MSVC/Delphi...) aile kapısı dışı — atla
                    continue;
                }
                if (existingSigs.count(e.sig) || outSeen.count(e.sig)) continue;
                // somut bayt sayımı (FP koruması — yükleyici kadar katı)
                size_t nb = 0, nc = 0;
                for (size_t i = 0; i + 1 < e.sig.size(); i += 2) {
                    ++nb;
                    if (e.sig[i] != '?' || e.sig[i + 1] != '?') ++nc;
                }
                if (nb < 8 || nb > 256 || nc < 6) continue;
                if (nb - nc > nb * 6 / 10) continue;
                if (asciiNameLike(e.sig)) { ++fpBlacklisted; continue; }   // API-adı FP kalkanı
                outSeen.insert(e.sig);
                OutSig o;
                o.name = fam + " (" + e.name.substr(0, 48) + ")";
                o.sig = e.sig; o.src = fi.repo; o.fmt = e.fmt; o.epOnly = e.epOnly;
                outSigs.push_back(o);
                ++userdbKept; ++famCount[fam];
            }
        }
    }
    printf("[harvest] API-adı FP kalkanı: %lld desen reddedildi\n", fpBlacklisted);
    printf("[harvest] YARA: %lld kural görüldü / %lld aile-eşleşmiş / %zd desen çıkarıldı\n",
           yaraRulesSeen, yaraRulesKept, outSigs.size() - (size_t)userdbKept);
    printf("[harvest] userdb: %lld giriş görüldü / %lld yeni\n", userdbEntriesSeen, userdbKept);

    // ---- 4) sinyallerden ad tablosu (≥2 depo teyitli yeni belirteçler) ------
    // motor kaynaklarındaki bilinen dizeler (dedup tabanı)
    std::unordered_set<std::string> knownTokens;
    {
        std::vector<std::string> srcs = { engineSrc,
            pathJoin(dirName(engineSrc), "sigengine.cpp"),
            pathJoin(dirName(engineSrc), "heuristics.cpp"),
            pathJoin(dirName(engineSrc), "hardcore.cpp"),
            pathJoin(dirName(engineSrc), "rules.cpp") };
        static const std::regex reTok(R"(["']([^"'\\\n]{4,64})["'])");
        for (auto& sf : srcs) {
            std::string txt;
            if (!readText(sf, txt)) continue;
            auto begin = std::sregex_iterator(txt.begin(), txt.end(), reTok);
            for (auto it = begin; it != std::sregex_iterator(); ++it)
                knownTokens.insert(it->str(1));
        }
    }
    struct TokInfo { std::string fam, cat; std::set<std::string> repos; };
    std::map<std::string, TokInfo> tokens;
    long long sigLines = 0;
    {
        std::vector<std::string> files;
        if (listDir(pathJoin(kb, "kb"), files)) {
            for (auto& f : files) {
                if (f.rfind("signals", 0) == 0 && f.find(".jsonl") != std::string::npos) {
                    std::string txt;
                    if (!readText(pathJoin(pathJoin(kb, "kb"), f), txt)) continue;
                    std::vector<std::string> lines; splitLines(txt, lines);
                    for (auto& ln : lines) {
                        if (ln.empty()) continue;
                        ++sigLines;
                        pj::Value v; std::string err;
                        if (!pj::loads(ln, v, &err) || !v.isObj()) continue;
                        std::string k = v.has("k") ? v["k"].asString() : "";
                        if (k != "magic" && k != "name_cmp" && k != "section") continue;
                        std::string t = v.has("t") ? v["t"].asString() : "";
                        std::string repo = v.has("r") ? v["r"].asString() : "";
                        if (t.empty() || repo.empty()) continue;
                        static const std::regex reQ(R"(["']([^"'\\]{4,64})["'])");
                        auto begin = std::sregex_iterator(t.begin(), t.end(), reQ);
                        for (auto it = begin; it != std::sregex_iterator(); ++it) {
                            std::string tok = it->str(1);
                            // URL/benzeri çöp belirteçleri atla
                            if (tok.find("://") != std::string::npos || tok.find("www.") == 0) continue;
                            if (tok.size() > 48) continue;
                            std::string low = toLower(tok);
                            // FP KALKANI: sözlük kelimeleri / genel uzantılar belirteç OLAMAZ.
                            // ("packed" → "unpacked" içinde eşleşir; ".apk"/"asar" temiz
                            //  dosyalarda yaygın — bunlar tespit kanıtı değildir.)
                            static const std::unordered_set<std::string> TOKEN_STOP = {
                                "packed","packer","packers","packing","pack","packs",
                                "protector","protection","protect","protected",
                                "crypter","crypt","crypted","encrypted","encryption",
                                "obfuscator","obfuscated","obfuscate","obfuscation",
                                "installer","installation","install","installed",
                                "compression","compressed","compress","archive",
                                "archiver","entropy","detection","detector","detect",
                                "signature","signatures","unpack","unpacker",
                                "unpacking","unpacked","wrapper","runtime","loader",
                                "downloader","injector","binder","patch","patcher",
                                "sfx","msi","zip","rar","tar","gz","bz2","xz","7z",
                                "apk","jar","dex","asar","aab","exe","dll","class",
                                "war","ear","deb","rpm","bin","txt","log","dat","py",
                                "js","ts","json","xml","html","css","png","jpg","pdf",
                                "doc","java","python","javascript","node","nodejs",
                                "die","packed.","the","and","for","with","file",
                                "files","data","test","demo","sample","example",
                                "version","string","strings","name","names","pack",
                                "protected_","virtualized","virtualization","vm",
                                "protect_","__packed","packed_",
                            };
                            if (TOKEN_STOP.count(low)) continue;
                            // ".apk" gibi nokta-uzantı görünümlü kısa belirteçler
                            if (tok[0] == '.' && tok.size() <= 6 && TOKEN_STOP.count(low.substr(1)))
                                continue;
                            std::string fam, cat;
                            if (!famFrom(low, fam, cat)) continue;
                            if (knownTokens.count(tok)) continue;
                            // yalnız anlamlı belirteçler: harf ile başla
                            if (!isalpha((unsigned char)tok[0]) && tok[0] != '.' && tok[0] != '#')
                                continue;
                            auto& ti = tokens[tok];
                            ti.fam = fam; ti.cat = cat;
                            ti.repos.insert(repo);
                        }
                    }
                }
            }
        }
    }
    // ≥2 depo teyidi
    std::vector<std::pair<std::string, TokInfo*>> nameTable;
    for (auto& kv : tokens)
        if (kv.second.repos.size() >= 2) nameTable.push_back({kv.first, &kv.second});
    std::sort(nameTable.begin(), nameTable.end(),
              [](auto& a, auto& b) { return a.second->repos.size() > b.second->repos.size(); });
    printf("[harvest] belirteçler: %zu aday / %zu aday ≥2 depo teyitli (%lld sinyal satırı)\n",
           tokens.size(), nameTable.size(), sigLines);

    // ---- 5) yazım: harvest_master.sig --------------------------------------
    std::string master;
    master += "; ======================================================================\n";
    master += "; THANOS v5.0 — HARVEST Master Signature DB (DEEP FULL-SWEEP)\n";
    master += "; 70.866 depoluk DEEP listesinin tam süpürülmesinden hasat edildi\n";
    {
        char b[512];
        snprintf(b, sizeof b,
                 "; Süpürme: %lld depo (ok %lld, dead %lld, toobig %lld, empty %lld, slow %lld)\n",
                 totalRepos, stOk, stDead, stToobig, stEmpty, stSlow);
        master += b;
        snprintf(b, sizeof b,
                 "; Yeni imza: %zu (YARA %lld + userdb %lld) · Yeni belirteç: %zu\n",
                 outSigs.size(), yaraStrsKept, userdbKept, nameTable.size());
        master += b;
    }
    master += "; Üretim: tools/pipe/harvest_build.cpp (thanos_pipe harvest-build) — Python'sız\n";
    master += "; Biçim: klasik PEiD userdb (T motoru + Ω HARVEST katmanı yükler)\n";
    master += "; FP koruması: ≥8 bayt desen, ≥6 somut bayt, joker ≤%%60, aile kapısı\n";
    master += "; ======================================================================\n";
    std::sort(outSigs.begin(), outSigs.end(), [](const OutSig& a, const OutSig& b) {
        if (a.name != b.name) return a.name < b.name;
        return a.sig < b.sig;
    });
    for (auto& o : outSigs) {
        master += "\n[" + o.name + "]\n";
        master += "signature = " + o.sig + "\n";
        if (!o.epOnly) master += "ep_only = false\n";
        if (!o.fmt.empty()) master += "; format = " + o.fmt + "\n";
        master += "; src=" + o.src + "\n";
    }
    if (!writeFileStr(pathJoin(outDir, "harvest_master.sig"), master)) {
        fprintf(stderr, "yazılamadı: %s\n", pathJoin(outDir, "harvest_master.sig").c_str());
        return 1;
    }

    // ---- 6) yazım: harvest_names.inc ----------------------------------------
    std::string inc;
    inc += "// =====================================================================\n";
    inc += "// harvest_names.inc — OTOMATİK ÜRETİM (thanos_pipe harvest-build)\n";
    inc += "// DEEP FULL-SWEEP: sinyal madenciliğinden çıkarılan yeni packer\n";
    inc += "// belirteçleri — her belirtek ≥2 farklı depoda teyitli, motor\n";
    inc += "// kaynaklarında zaten mevcut olanlar ayıklanmıştır.\n";
    inc += "// sss_engine.cpp içinde kHarvestNames olarak gömülür.\n";
    inc += "// =====================================================================\n";
    {
        char b[512];
        snprintf(b, sizeof b, "// Süpürme: %lld depo · %lld sinyal satırı · %zu yeni belirteç\n",
                 totalRepos, sigLines, nameTable.size());
        inc += b;
    }
    inc += "static const struct HarvestName { const char* token; const char* family; const char* cat; int repos; } kHarvestNames[] = {\n";
    for (auto& kv : nameTable) {
        std::string tok = kv.first, fam = kv.second->fam, cat = kv.second->cat;
        // C++ dize kaçışı
        auto esc = [](const std::string& x) {
            std::string r;
            for (char c : x) {
                if (c == '\\' || c == '"') r += '\\';
                if ((unsigned char)c >= 32 && (unsigned char)c < 127) r += c;
            }
            return r;
        };
        inc += "    {\"" + esc(tok) + "\", \"" + esc(fam) + "\", \"" + esc(cat) + "\", " +
               std::to_string((int)kv.second->repos.size()) + "},\n";
    }
    inc += "};\n";
    if (!writeFileStr(pathJoin(outDir, "harvest_names.inc"), inc)) {
        fprintf(stderr, "yazılamadı: %s\n", pathJoin(outDir, "harvest_names.inc").c_str());
        return 1;
    }

    // ---- 7) yazım: harvest_stats.json ---------------------------------------
    pj::Value st = pj::Value::object();
    st.set("total_repos", pj::Value::integer(totalRepos));
    st.set("ok", pj::Value::integer(stOk)); st.set("dead", pj::Value::integer(stDead));
    st.set("toobig", pj::Value::integer(stToobig));
    st.set("empty", pj::Value::integer(stEmpty));
    st.set("badtar", pj::Value::integer(stBadtar)); st.set("slow", pj::Value::integer(stSlow));
    st.set("err", pj::Value::integer(stErr)); st.set("other", pj::Value::integer(stOther));
    st.set("hv_files_indexed", pj::Value::integer((long long)idx.size()));
    st.set("hv_files_unique", pj::Value::integer((long long)bySha.size()));
    st.set("signal_lines", pj::Value::integer(sigLines));
    st.set("yara_rules_seen", pj::Value::integer(yaraRulesSeen));
    st.set("yara_rules_family_matched", pj::Value::integer(yaraRulesKept));
    st.set("yara_strings_kept", pj::Value::integer(yaraStrsKept));
    st.set("userdb_entries_seen", pj::Value::integer(userdbEntriesSeen));
    st.set("userdb_kept", pj::Value::integer(userdbKept));
    st.set("fp_blacklisted", pj::Value::integer(fpBlacklisted));
    st.set("harvest_sigs", pj::Value::integer((long long)outSigs.size()));
    st.set("harvest_names", pj::Value::integer((long long)nameTable.size()));
    st.set("existing_dedup_base", pj::Value::integer((long long)existingCount));
    pj::Value fams = pj::Value::object();
    for (auto& kv : famCount) fams.set(kv.first, pj::Value::integer(kv.second));
    st.set("families", fams);
    if (!writeFileStr(pathJoin(outDir, "harvest_stats.json"), pj::dumps(st, 1))) {
        fprintf(stderr, "yazılamadı: %s\n", pathJoin(outDir, "harvest_stats.json").c_str());
        return 1;
    }

    printf("[harvest] YAZILDI:\n");
    printf("  %s (%zu imza)\n", pathJoin(outDir, "harvest_master.sig").c_str(), outSigs.size());
    printf("  %s (%zu belirteç)\n", pathJoin(outDir, "harvest_names.inc").c_str(), nameTable.size());
    printf("  %s\n", pathJoin(outDir, "harvest_stats.json").c_str());
    return 0;
}

} // namespace harvest_build
