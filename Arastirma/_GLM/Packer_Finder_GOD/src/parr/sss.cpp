// ============================================================================
// PackerFinderGOD v1.1.0 — parr/sss.cpp  [PARITY RESTORATION — motor 5/13]
// SSS PROTECTOR motoru: .NET koruyucu parmak izleri (de4dot 22-obfuscator
// tablosu, ConfuserEx sabitleri, .NET Reactor, SmartAssembly, Eazfuscator),
// UPX PackHeader + %251 sağlaması, VMProtect VMENTER, Themida 1.x/2.x/3.x,
// Enigma EVB magic, MoleBox XOR-değişmezleri, SecuROM "AddD"/SafeDisc,
// klasik packer EP/section taramaları. (DEV_PLUS sss_engine.cpp PE-koruyucu
// katmanının birebir portu.)
// ============================================================================
#include "sss_core.hpp"

namespace parr {
namespace sss {

static bool upxValidFormat(uint8_t fmt) {
    if (fmt >= 129 && fmt <= 142) return fmt != 130;
    return fmt >= 1 && fmt <= 46 && fmt != 6 && fmt != 11 && fmt != 13 && fmt != 17 && fmt != 38 && fmt != 41;
}
// UPX geçerli sıkıştırma yöntemi (packer_c.cpp:54-56)
static bool upxValidMethod(uint8_t m) {
    return (m >= 2 && m <= 10) || m == 14;
}

// ---------------------------------------------------------------------------
// .NET koruyucu ASCII parmak izleri [CFX/EAZ/NTR/SMA/D4] — Kaynak: de4dot/de4dot
//   (22 obfuscator kaydı, Deobfuscator.cs tespit dizileri — verbatim)
// ---------------------------------------------------------------------------
struct DotNetSig { const char* needle; const char* name; const char* cat; const char* src; int conf; bool utf16; };
static const DotNetSig kDotNetSigs[] = {
    // ConfuserEx / Confuser
    {"ConfusedByAttribute",        "ConfuserEx",           "CFX", "Confuser.Core ConfuserEngine.cs:303", 92, false},
    {"Confuser.Runtime",           "ConfuserEx",           "CFX", "Confuser.Runtime ad alanı", 88, false},
    {"ConfuserEx 1.0.0",           "ConfuserEx",           "CFX", "ConfuserEngine.cs:37 sürüm dizisi", 95, true},
    {"koi",                        "ConfuserEx Compressor","CFX", "Compressor.cs:317 modül adı 'koi'", 70, false},
    {"integrity.pk",               "neo-ConfuserEx Integrity", "CFX", "neo-ConfuserEx IntegrityRuntimeInjector.cs:78", 90, false},
    // .NET Reactor
    {"#GUlD",                      ".NET Reactor 4.x",     "NTR", "de4dot dr4 Deobfuscator.cs:211", 92, false},
    {"#Blop",                      ".NET Reactor 4.x",     "NTR", "de4dot dr4 Deobfuscator.cs:211", 92, false},
    {"nr_nli",                     ".NET Reactor 3.x native","NTR", "de4dot dr3 DecrypterType.cs:86", 90, false},
    {"nr_startup",                 ".NET Reactor 3.x native","NTR", "de4dot dr3 DecrypterType.cs:89", 90, false},
    {"CS$0$0004",                  ".NET Reactor 3.x",     "NTR", "de4dot dr3 DecrypterType.cs:65", 80, false},
    {"CS$0$0005",                  ".NET Reactor 3.x",     "NTR", "de4dot dr3 DecrypterType.cs:65", 80, false},
    {"Cor_Enable_Profiling",       ".NET Reactor 4.1-4.4", "NTR", "de4dot dr4 MethodsDecrypter.cs", 75, true},
    {"COR_ENABLE_PROFILING",       "ConfuserEx AntiDebug", "CFX", "Confuser AntiDebug.Safe.cs", 75, true},
    {"is tampered",                ".NET Reactor Anti-Tamper", "NTR", "NETReactorSlayer AntiManipulationPatcher.cs:49", 88, true},
    {"Debugger Detected",          ".NET Reactor Anti-Debug",  "NTR", "NETReactorSlayer AntiManipulationPatcher.cs:49", 85, true},
    {"Eziriz",                     ".NET Reactor",         "NTR", "Eziriz telif dizisi", 80, true},
    {"costura.metadata",           "Costura (gömülü DLL)", "D4",  "NETReactorSlayer CosturaDumper.cs", 85, false},
    {"Costura.AssemblyLoader",     "Costura (gömülü DLL)", "D4",  "NETReactorSlayer CosturaDumper.cs", 90, false},
    // SmartAssembly
    {"SmartAssembly.Attributes.PoweredByAttribute", "SmartAssembly", "SMA", "de4dot SmartAssembly/Deobfuscator.cs:132", 95, false},
    {"Powered by {smartassembly}", "SmartAssembly 1.x-4.x", "SMA", "de4dot SmartAssembly/Deobfuscator.cs:165", 95, true},
    {"Powered by SmartAssembly",   "SmartAssembly 5.x",    "SMA", "de4dot SmartAssembly/Deobfuscator.cs:159", 95, true},
    {"SmartAssembly.HouseOfCards.Strings", "SmartAssembly Strings", "SMA", "de4dot StringEncoderClassFinder.cs", 92, false},
    {"SmartAssembly.SmartExceptionsCore", "SmartAssembly Exceptions", "SMA", "red-gate SmartExceptionsCore", 92, false},
    {"SmartAssembly.StringsEncoding.Strings", "SmartAssembly Encoding", "SMA", "de4dot StringEncoderClassFinder.cs:59", 92, false},
    {"{SmartExceptions}",          "SmartAssembly",        "SMA", "red-gate .saproj res: adları", 88, false},
    // Eazfuscator
    {"ExecuteVMPosition",          "Eazfuscator.NET VM",   "EAZ", "EazyDevirt MethodDiscovery.cs:137", 90, false},
    {"GetVMResourceStream",        "Eazfuscator.NET VM",   "EAZ", "EazyDevirt GetVMStreamPattern.cs:14", 90, false},
    {"GetVMMethodCryptoKey",       "Eazfuscator.NET VM",   "EAZ", "EazyDevirt MethodDiscovery.cs:204", 90, false},
    {"#A,A,",                      "Eazfuscator manifest", "EAZ", "EazFixer AssemblyResolver.cs:83", 82, false},
    // Diğer obfuscatorlar (de4dot kayıt defteri — verbatim)
    {"SecureTeam.Attributes.ObfuscatedByCliSecureAttribute", "Agile.NET/CliSecure", "D4", "de4dot Agile_NET:172", 95, false},
    {"SecureTeam.Attributes.ObfuscatedByAgileDotNetAttribute", "Agile.NET/CliSecure", "D4", "de4dot Agile_NET:172", 95, false},
    {"BabelObfuscatorAttribute",   "Babel .NET",           "D4", "de4dot Babel_NET:153", 95, false},
    {"BabelAttribute",             "Babel .NET",           "D4", "de4dot Babel_NET:153", 92, false},
    {"#Babel",                     "Babel .NET (stream)",  "D4", "de4dot Babel_NET:125 metadata akışı", 95, false},
    {"ObfuscatedByGoliath",        "Goliath.NET",          "D4", "de4dot Goliath_NET:134", 95, false},
    {"#GOLIATH",                   "Goliath.NET (stream)", "D4", "de4dot Goliath_NET:111", 95, false},
    {"DotfuscatorAttribute",       "Dotfuscator",          "D4", "de4dot Dotfuscator:77", 95, false},
    {"CryptoObfuscator.ProtectedWithCryptoObfuscatorAttribute", "Crypto Obfuscator", "D4", "de4dot CryptoObfuscator:134", 95, false},
    {"Protected with Crypto Obfuscator", "Crypto Obfuscator", "D4", "de4dot CryptoObfuscator:162", 92, true},
    {"NineRays.Decompiler.NotDecompile", "Spices.Net",      "D4", "de4dot Spices_Net:125", 95, false},
    {"NineRays.Obfuscator.Evaluation", "Spices.Net",        "D4", "de4dot Spices_Net:126", 95, false},
    {"Xenocode.Client.Attributes.AssemblyAttributes.ProcessedByXenocode", "Xenocode", "D4", "de4dot Xenocode:77", 95, false},
    {"Xenocode.User.Attributes.AssemblyAttributes.ProcessedByXenoCode", "Xenocode", "D4", "de4dot Xenocode:79", 95, false},
    {"____KILL",                   "CodeVeil",             "D4", "de4dot CodeVeil:127", 92, false},
    {"ZYXDNGuarder",               "DNGuard HVM",          "D4", "de4dot Unknown/ScanTypes:69", 90, true},
    {"YanoAttribute",              "Yano Obfuscator",      "D4", "de4dot Unknown/ScanTypes:79", 90, false},
    {"ILProtector",                "ILProtector",          "D4", "ILProtector pazarlama dizisi", 80, true},
    {"MaxtoCode",                  "MaxtoCode",            "D4", "de4dot MaxtoCode", 80, false},
    {"Babel",                      "Babel .NET",           "D4", "de4dot Babel_NET:125 akış adı", 60, false},
    {"KoiVM",                      "KoiVM",                "CFX", "KoiVM.Confuser eklentisi", 90, false},
    {"Powered by Goliath",         "Goliath.NET",          "D4", "de4dot Goliath_NET:148", 90, true},
    {"Powered by Babel",           "Babel .NET",           "D4", "de4dot Babel sürüm dizisi", 88, true},
    // P03 el denetimi (D4 kümesi) — 2026-12-10
    {"DarksVM",                    "DarksVM (KoiVM mod)",  "CFX", "0x25bit/KoiVM-modded KoiVM.Runtime/DarksVM.cs:16", 88, false},
    {"LoGiCdotNet",                "LoGiC.NET",            "D4",  "lamle25/LoGiC.NET-Deobfuscator Protections/Watermark.cs:15 filigranı", 92, false},
    {"UnXorToString",              "XUnion",               "D4",  "miso-xyz/GruMinion XUnion/Deobfuscators/4.0.0.cs:242 yöntem adı", 88, false},
    {"GetDelegateForPtr",          "XUnion (proxy çağrı)","D4",  "miso-xyz/GruMinion XUnion/Deobfuscators/4.0.0.cs:277 proxy", 80, false},
    // P04 el denetimi (NotPrab listesi kapsama) — 2026-12-10
    {"protected by an evaluation version of Dotwall Obfuscator", "DotWall (eval)", "D4", "NicolasBZN/DotWall-Deobfuscator Form1.cs:172 deneme filigranı", 95, true},
    {"MemeVM.Runtime",             "MemeVM",               "D4",  "CodeVirtualZ/MemeVM MemeVM.Runtime/Entry.cs:5 ad alanı", 90, false},
};

// ConfuserEx kripto sabitleri (dword taraması) — Confuser.Runtime kaynaklarından
struct DotNetConst { uint32_t val; const char* name; const char* src; int conf; };
static const DotNetConst kDotNetConsts[] = {
    {0x3DBB2819u, "ConfuserEx Anti-Tamper/Compressor anahtar çizelgesi", "Confuser.Runtime/AntiTamper.Normal.cs:44", 92},
    {0x3DDB2819u, "ConfuserEx akış şifre sabiti", "Confuser.Runtime/Compressor.cs:27", 88},
    {0x6FFF61u,   "ConfuserEx Compressor durum tohumu", "Compressor.cs:150", 88},
    {0x143FC089u, "ConfuserEx Compressor anahtar çizelgesi", "Compressor.cs:16", 88},
    {0x444D56FBu, "ConfuserEx Compressor anahtar çizelgesi", "Compressor.cs:17", 88},
    {0x08A5CB7u,  "ConfuserEx Compressor son XOR", "Compressor.cs:39", 88},
    {0x21412321u, "ConfuserEx Constants CFGCtx çarpanı", "Constant.cs:77", 85},
    {0xDEADDE4Du, "Eazfuscator CryptoStreamV3 XOR", "EazyDevirt CryptoStreamV3.cs:10", 88},
};

// ConfuserEx JIT-hook qword işaretleyicileri (AntiTamper.JIT.cs — derlenmiş hâlde
// qword sabit olarak görünür)
static const char* kConfuserQwords[] = {
    "6D 5F 70 44 61 74 61 00",  // 0x0061746144705f6d "m_pData."
    "63 6C 72 6A 69 74 2E 64",  // "clrjit.d" (+ "ll")
    "6D 73 63 6F 72 6A 69 74",  // "mscorjit"
    "67 65 74 4A 69 74 00 00",  // "getJit"
};

// ---------------------------------------------------------------------------
// Anti-analizi yapısal işaretleyicileri [VMP] — Kaynak: strivexjun/XAntiDebug
// ---------------------------------------------------------------------------

static void scanDotNet(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    // .NET mi? (parsers.cpp dd[14] ComDescriptor) — değilse yalnız MPRESS .NET
    if (!bin.isDotNet) return;
    // 1) ASCII/UTF-16 parmak izi tablosu
    for (const auto& s : kDotNetSigs) {
        int64_t off = s.utf16 ? findUtf16(cx.d, cx.n, s.needle)
                              : findAscii(cx.d, cx.n, s.needle);
        if (off >= 0) {
            std::string ev = std::string(s.utf16 ? "UTF-16 dize: \"" : "dize: \"") + s.needle + "\"";
            add(s.cat, s.name, "", s.conf, ev, s.src, (uint64_t)off);
        }
    }
    // 2) Kripto sabitleri (ConfuserEx/Eazfuscator dword'ları)
    for (const auto& c : kDotNetConsts) {
        // dword taraması — hizasız da olabilir
        for (size_t i = 0; i + 4 <= cx.n; ++i) {
            if (rd32(cx.d + i) == c.val) {
                char buf[48];
                snprintf(buf, sizeof buf, "sabit 0x%08X @0x%llX", c.val, (unsigned long long)i);
                add("CFX", c.name, "", c.conf, buf, c.src, i);
                break;
            }
        }
    }
    // 3) ConfuserEx JIT-hook qword işaretleyicileri
    for (const char* q : kConfuserQwords) {
        int64_t off = findPat(cx.d, cx.n, q);
        if (off >= 0)
            add("CFX", "ConfuserEx Anti-Tamper (JIT)", "", 88,
                std::string("qword desen: ") + q, "Confuser.Runtime/AntiTamper.JIT.cs:78-108", (uint64_t)off);
    }
    // 4) MPRESS .NET (native LZMAT kabuk + .NET metadata)
    bool mpress = false;
    for (const auto& s : bin.sections)
        if (s.name == ".MPRESS1" || s.name == ".MPRESS2") mpress = true;
    if (mpress)
        add("D4", "MPRESS (.NET native kabuk)", "", 92, ".MPRESS1/.MPRESS2 bölümleri",
            "de4dot MPRESS/Deobfuscator.cs:30-31");
    // 5) de4dot sürüm damgaları (#US içinde UTF-16)
    static const struct { const char* s; const char* n; } verStrs[] = {
        {"ConfuserEx 2.0.0", "ConfuserEx 2.x"},
    };
    for (auto& v : verStrs) {
        int64_t off = findUtf16(cx.d, cx.n, v.s);
        if (off >= 0) add("CFX", v.n, "2.0.0", 95, std::string("sürüm dizesi: ") + v.s,
                          "ConfusedByAttribute ctor arg", (uint64_t)off);
    }
}

// ---- UPX PackHeader yapısal doğrulaması [UPX] ------------------------------
// Kaynak: upx/src/packhead.cpp:191-294 (decodePackHeaderFromBuf) + pefile.cpp:3406-3456
static void scanUpx(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    bool hasUpxSections = false;
    for (const auto& s : bin.sections)
        if (s.name.rfind("UPX", 0) == 0) hasUpxSections = true;
    bool hasPatchedSections = false;
    for (const auto& s : bin.sections)
        if (s.name == ".dosx" || s.name == ".fish" || s.name == ".code") hasPatchedSections = true;

    // PackHeader arama aralıkları: PE'de UPX1 ham verisinin son 64 baytı
    // (pefile.cpp:3418), yedek UPX2 ham başı; her biçimde dosya kuyruğu
    std::vector<std::pair<size_t, size_t>> ranges;
    if (bin.isPE) {
        for (const auto& s : bin.sections) {
            if (s.name.rfind("UPX", 0) == 0 && s.rawsize >= 64 && s.rawoff + s.rawsize <= cx.n)
                ranges.push_back({(size_t)(s.rawoff + s.rawsize - 64), 64});
        }
        for (const auto& s : bin.sections)
            if (s.name.rfind("UPX", 0) == 0 && s.rawsize >= 64 && s.rawoff + 64 <= cx.n)
                ranges.push_back({(size_t)s.rawoff, 64});   // eski sürümler: UPX2 başı
    }
    if (cx.n >= 64) ranges.push_back({cx.n - 64, 64});          // evrensel kuyruk (p_unix.cpp:87)
    if (cx.n >= 8192) ranges.push_back({cx.n - 8192, 8192});     // geniş kuyruk araması

    // 1. geçiş: GEÇERLİ PackHeader (sağlama + sürüm/biçim/yöntem aralıkları)
    int64_t phOff = -1, rawOff = -1;
    uint8_t phVersion = 0, phFormat = 0, phMethod = 0, phLevel = 0;
    for (auto& r : ranges) {
        for (size_t i = r.first; i + 32 <= r.first + r.second && i + 32 <= cx.n; ++i) {
            if (memcmp(cx.d + i, "UPX!", 4) != 0) continue;
            if (rawOff < 0) rawOff = (int64_t)i;
            uint8_t v = cx.d[i + 4], f = cx.d[i + 5], m = cx.d[i + 6], l = cx.d[i + 7];
            unsigned sum = 0;
            for (size_t k = 4; k < 31; ++k) sum += cx.d[i + k];
            bool chk = (sum % 251) == cx.d[i + 31];
            bool verOk = v >= 8 && v <= 14;              // packer.h:124 + pefile.h:48
            bool fmtOk = upxValidFormat(f);
            bool mthOk = upxValidMethod(m);
            bool lvlOk = l >= 1 && l <= 10;
            if (chk && verOk && fmtOk && mthOk && lvlOk) {
                phOff = (int64_t)i; phVersion = v; phFormat = f; phMethod = m; phLevel = l;
                break;
            }
        }
        if (phOff >= 0) break;
    }
    int64_t infoOff = findAscii(cx.d, cx.n, "$Info: This file is packed with the UPX");
    int64_t idOff = findAscii(cx.d, cx.n, "$Id: UPX ");

    if (phOff >= 0) {
        char ver[64], ev[192];
        snprintf(ver, sizeof ver, "header v%u, biçim %u, yöntem %u", phVersion, phFormat, phMethod);
        snprintf(ev, sizeof ev,
                 "PackHeader @0x%llX doğrulandı (sağlama %%251 OK, sürüm %u, biçim %u, yöntem %u, düzey %u)",
                 (unsigned long long)phOff, phVersion, phFormat, phMethod, phLevel);
        add("UPX", "UPX (yapısal doğrulama)", ver, 98, ev, "upx packhead.cpp:191-294");
    } else if (rawOff >= 0) {
        char ev[128];
        snprintf(ev, sizeof ev, "PackHeader magic @0x%llX (sağlama başarısız — bozuk/hileli?)",
                 (unsigned long long)rawOff);
        add("UPX", "UPX (magic; başlık sağlaması başarısız)", "", 70, ev, "upx packhead.cpp");
    } else if (infoOff >= 0 || idOff >= 0) {
        add("UPX", "UPX ($Info/$Id işaretleyici)", "", 90,
            "$Info/$Id dizisi", "upx packer.cpp:709-724", (uint64_t)(infoOff >= 0 ? infoOff : idOff));
    }
    if (hasUpxSections && phOff < 0 && rawOff < 0 && infoOff < 0 && idOff < 0)
        add("UPX", "UPX (bölüm adları)", "", 85, "UPX0/UPX1/UPX2 bölümleri", "upx pefile.cpp:2831-2840");
    if (hasPatchedSections) {
        int64_t p = findAscii(cx.d, cx.n, "UPX");   // işaretleyici kalıntısı
        if (p >= 0)
            add("UPX", "UPX (yamalanmış — UPX-Patcher izi)", "", 88,
                ".dosx/.fish/.code bölümleri + kalıntı 'UPX'", "DosX-dev/UPX-Patcher MainModule.vb:57-70");
    }
}

// ---- VMProtect [VMP] — NoVmp/JonathanSalwan/Mergen madenciliği -------------
static void scanVmprotect(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    int vmpSecs = 0;
    for (const auto& s : bin.sections)
        if (s.name.rfind(".vmp", 0) == 0) ++vmpSecs;
    if (vmpSecs)
        add("VMP", "VMProtect", "", 95,
            std::to_string(vmpSecs) + " adet .vmp* bölümü", "NoVmp vtil_lifter.hpp:25", 0);

    // VMENTER buluş sezgisi (NoVmp main.cpp:148-204): yürütülebilir bölümdeki E9/E8
    // farklı bir yürütülebilir bölüme atlar ve hedef PUSH imm32 + CALL rel32 ile başlar
    if (bin.isPE && bin.sections.size() >= 2) {
        int64_t hit = -1;
        for (size_t si = 0; si < bin.sections.size() && hit < 0; ++si) {
            const auto& scn = bin.sections[si];
            if (!scn.peExec || scn.rawsize < 8 || scn.rawoff + scn.rawsize > cx.n) continue;
            size_t start = (size_t)scn.rawoff, len = (size_t)scn.rawsize;
            for (size_t i = start; i + 5 + 8 <= start + len; ++i) {
                uint8_t op = cx.d[i];
                if (op != 0xE9 && op != 0xE8) continue;
                int32_t rel; memcpy(&rel, cx.d + i + 1, 4);
                uint64_t jmpRva = scn.vaddr + (i - start) + 5 + (uint64_t)(int64_t)rel;
                // hedef farklı yürütülebilir bölümde mi?
                for (const auto& dst : bin.sections) {
                    if (&dst == &scn || !dst.peExec) continue;
                    if (jmpRva < dst.vaddr || jmpRva >= dst.vaddr + dst.vsize) continue;
                    uint64_t inSec = jmpRva - dst.vaddr;
                    if (dst.rawsize < inSec + 8 || dst.rawoff + dst.rawsize > cx.n) break;
                    size_t toff = (size_t)(dst.rawoff + inSec);
                    if (cx.d[toff] == 0x68 && cx.d[toff + 5] == 0xE8) {  // PUSH imm32; CALL
                        hit = (int64_t)i;
                        add("VMP", "VMProtect VMENTER (davranışsal)", "", 90,
                            "EP-yakını E8/E9 → PUSH imm32;CALL zinciri", "NoVmp main.cpp:190-192", i);
                        break;
                    }
                    break;
                }
                if (hit >= 0) break;
            }
        }
    }
    // SDK işaretleyicileri (VMProtectSDK.h:23-38 — korumalı çıktıda genelde silik)
    static const char* sdkSigs[] = {"VMProtectBeginUltra", "VMProtectBeginVirtualization",
                                    "VMProtectBeginMutation", "VMProtectIsProtected"};
    for (const char* s : sdkSigs) {
        int64_t off = findAscii(cx.d, cx.n, s);
        if (off >= 0) { add("VMP", "VMProtect SDK", "", 92, std::string("SDK dizesi: ") + s,
                            "VMProtectSDK.h:23-38", (uint64_t)off); break; }
    }
    // ELF: iki rastgele-ad AX bölümü (JonathanSalwan örneklerinden — vmp_binaries)
    if (bin.isELF) {
        int axShort = 0;
        for (const auto& s : bin.sections) {
            if ((s.flags & 0x4 /*SHF_EXECINSTR*/) && s.name.size() && s.name[0] == '.' &&
                s.name.size() <= 4 && s.name != ".text" && s.name != ".init" && s.name != ".plt")
                ++axShort;
        }
        if (axShort >= 2)
            add("VMP", "VMProtect (ELF yapısal)", "", 80,
                "2+ kısa rastgele adlı AX bölümü (shstrtab ardı)", "JonathanSalwan vmp_binaries örnekleri");
    }
}

// ---- Themida / WinLicense [THM] — unlicense/Magicmida/Themidie -------------
static void scanThemida(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    // 3.x: .themida / .winlice bölümü (unlicense version_detection.py:23-25)
    for (const auto& s : bin.sections) {
        if (s.name == ".themida" || s.name == ".winlice")
            add("THM", "Themida/WinLicense 3.x", "", 95, "bölüm: " + s.name,
                "unlicense version_detection.py:23-25");
        if (s.name == "Themida " || s.name == "Themida\x20")
            add("THM", "Themida (eski 'Themida ' bölümü)", "", 92, "bölüm adı 'Themida ' (son boşluklu)",
                "Magicmida Themida.pas:670 ANCIENT_NAME");
        if (s.name == ".taggant")
            add("THM", "Themida/WinLicense .taggant", "", 85, "bölüm: .taggant", "Themida ekosistemi");
    }
    // 2.x import imzası: tam 2 modül {kernel32, comctl32} × 2 işlev {lstrcpy, InitCommonControls}
    if (bin.imports.size() == 2) {
        bool k32 = false, c32 = false;
        for (auto& d : bin.imports) {
            std::string l = toLower(d.name);
            if (l.find("kernel32") != std::string::npos) k32 = true;
            if (l.find("comctl32") != std::string::npos) c32 = true;
        }
        if (k32 && c32 && bin.totalImports == 2)
            add("THM", "Themida 2.x (import tablosu imzası)", "", 93,
                "tam 2 import: kernel32+comctl32 / 2 işlev", "unlicense version_detection.py:30-36");
    }
    // 2.x bölüm-başı bayt desenleri (unlicense :40-49)
    static const char* t2a = "56 50 53 E8 01 00 00 00 CC 58";
    static const char* t2b = "83 EC 04 50 53 E8 01 00 00 00 CC 58";
    for (const auto& s : bin.sections) {
        if (s.rawoff + 12 <= cx.n && s.rawsize >= 12) {
            if (matchPat(cx.d, cx.n, (size_t)s.rawoff, t2a) || matchPat(cx.d, cx.n, (size_t)s.rawoff, t2b))
                add("THM", "Themida 2.x (bölüm başı imzası)", "", 92,
                    "bölüm başında push/call $+1;int3 deseni", "unlicense version_detection.py:40-49", s.rawoff);
        }
    }
    // 2.x bölüm düzeni: son bölüm VSz=RSz=0x1000 + sondan bir önceki VSz=0x1000
    if (bin.sections.size() >= 2) {
        const auto& last = bin.sections[bin.sections.size() - 1];
        const auto& prev = bin.sections[bin.sections.size() - 2];
        if (last.vsize == 0x1000 && last.rawsize == 0x1000 && prev.vsize == 0x1000)
            add("THM", "Themida 2.x (bölüm düzeni)", "", 85,
                "son 2 bölüm 0x1000 hizalı işaret bölümü", "Magicmida Themida.pas:628-630");
    }
    // VM girişi: lock cmpxchg (x86 F0 0F B1 4C / x64 F0 0F B1 0C)
    int64_t off = findPat(cx.d, cx.n, "F0 0F B1 4C");
    if (off < 0) off = findPat(cx.d, cx.n, "F0 0F B1 0C");
    if (off >= 0)
        add("THM", "Themida VM girişi (lock cmpxchg)", "", 88,
            "VM dispatch lock cmpxchg deseni", "Magicmida Themida.pas:1389 / Themida64.pas:577", (uint64_t)off);
    // Themida özel-durum işleyicisi: mov eax,[ebx+CONTEXT._Eip] (8B 83 B8 00)
    off = findPat(cx.d, cx.n, "8B 83 B8 00");
    if (off >= 0)
        add("THM", "Themida istisna işleyicisi", "", 85, "mov eax,[ebx+CONTEXT.Eip]",
            "Magicmida Themida.pas:994", (uint64_t)off);
}

// ---- Enigma / EVB [ENG] — evbunpack/evb-extractor ---------------------------
static void scanEnigma(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    for (const auto& s : bin.sections) {
        if (s.name == ".enigma1" || s.name == ".enigma2") {
            std::string ev = "bölüm: " + s.name;
            if (s.name == ".enigma1" && s.vsize == 0x1000)
                ev += " (VSz=0x1000 — EVB VFS işareti)";
            add("ENG", "Enigma Protector / Enigma Virtual Box", "", 95, ev,
                "evbunpack __main__.py:275-323");
        }
    }
    int64_t off = findPat(cx.d, cx.n, "45 56 42 00");   // EVB\x00 (evbunpack const.py:2)
    if (off >= 0)
        add("ENG", "Enigma Virtual Box konteyner", "", 92, "EVB\\0 magic", "evbunpack const.py:2", (uint64_t)off);
    off = findUtf16(cx.d, cx.n, "%DEFAULT FOLDER%");
    if (off >= 0)
        add("ENG", "Enigma Virtual Box VFS kökü", "", 85, "%DEFAULT FOLDER% UTF-16",
            "evbunpack __main__.py:14", (uint64_t)off);
    off = findUtf16Ci(cx.d, cx.n, "enigma");
    if (off >= 0)
        add("ENG", "Enigma Protector", "", 70, "'enigma' dizesi", "Enigma ekosistemi", (uint64_t)off);
}

// ---- MoleBox [KPE] — sudachen/Molebox XOR-değişmezleri ----------------------
static void scanMolebox(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    if (!bin.isPE || bin.sections.empty()) return;
    // Son ham-verili bölümün hizalı sonunda 8 bayt: sign[0]^sign[1] değişmezi
    // (metastab.c:745-748 — yükleyici denetimi)
    uint32_t fileAlign = bin.fileAlignment ? bin.fileAlignment : 0x200;
    for (int si = (int)bin.sections.size() - 1; si >= 0; --si) {
        const auto& s = bin.sections[si];
        if (!s.rawsize) continue;
        uint64_t end = (s.rawoff + s.rawsize + fileAlign - 1) & ~(uint64_t)(fileAlign - 1);
        if (end + 8 > cx.n) end = s.rawoff + s.rawsize;   // hizalama dosyayı aşarsa
        if (end + 8 > cx.n) continue;
        uint32_t a = rd32(cx.d + (size_t)end), b = rd32(cx.d + (size_t)end + 4);
        uint32_t x = a ^ b;
        if (x == 0x1F040E15u) {   // XOJU^MANJ (stbinfo.h:6)
            add("KPE", "MoleBox 4.x", "", 93, "XOR-değişmez 0x1F040E15 (XOJU^MANJ)",
                "sudachen/Molebox stbinfo.h:6 + metastab.c:745", end);
        } else if (x == 0x7114004Fu) {   // MOLE^BOX4 (eski stbinfo.h:5)
            add("KPE", "MoleBox (eski)", "", 93, "XOR-değişmez 0x7114004F (MOLE^BOX4)",
                "sudachen/Molebox stbinfo.h:5", end);
        }
        break;   // yalnız son ham-verili bölüm
    }
    int64_t off = findAscii(cx.d, cx.n, "STELPACK");
    if (off >= 0)
        add("KPE", "MoleBox SVFS paketi", "", 85, "STELPACK imzası", "Molebox layout.h:69-82", (uint64_t)off);
    // DOS e_res (0x1C) STB_INFO işaretçisi (wfile.cpp:1058)
    if (cx.n >= 0x20) {
        uint32_t eRes = rd32(cx.d + 0x1C);
        if (eRes && eRes + 8 < cx.n) {
            uint32_t a = rd32(cx.d + eRes), b = rd32(cx.d + eRes + 4);
            uint32_t x = a ^ b;
            if (x == 0x1F040E15u || x == 0x7114004Fu)
                add("KPE", "MoleBox (DOS e_res işaretçisi)", "", 95, "e_res@0x1C → STB_INFO",
                    "Molebox wfile.cpp:1058", eRes);
        }
    }
}

// ---- SecuROM / SafeDisc [KPE] — SecuROMLoader/SafeDiscShim ------------------
static void scanDrm(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    // SecuROM "AddD" sürüm imzası (SecuROM345Patching.cpp:62-88)
    int64_t off = findPat(cx.d, cx.n, "41 64 64 44 03 00 00 00 ?? 2E ?? ?? 2E ?? ?? 00");
    if (off >= 0) {
        // sürüm çözümle: "X.YY.ZZ" @+8
        std::string ver;
        if (off + 16 <= (int64_t)cx.n) {
            const uint8_t* p = cx.d + off + 8;
            if (p[0] >= '0' && p[0] <= '9')
                ver = std::to_string(p[0] - '0') + "." + std::string((char*)p + 2, 2) + "." + std::string((char*)p + 5, 2);
        }
        add("KPE", "SecuROM", ver.empty() ? "" : ver, 95, "\"AddD\" sürüm imzası bloğu",
            "SecuROMLoader SecuROM345Patching.cpp:62", (uint64_t)off);
    }
    for (const auto& s : bin.sections) {
        if (s.name == ".cms_t")
            add("KPE", "SecuROM (.cms_t)", "", 92, "bölüm: .cms_t",
                "SecuROMLoader SecuROM345Patching.cpp:224");
        if (s.name == ".cms_d" || s.name == ".cms_e")
            add("KPE", "SecuROM", "", 85, "bölüm: " + s.name, "SecuROM ekosistemi");
    }
    // SafeDisc: sürüme göre adlandırılan geçici yükleyiciler (SafeDiscShim.sdb.xml:8-42)
    static const struct { const char* n; const char* v; } sdTmp[] = {
        {"~ef7194.tmp", "2.00-2.4x"}, {"~f51e43.tmp", "2.5x"}, {"~f39a36.tmp", "2.6x"},
        {"~f1d055.tmp", "2.7x"}, {"~e5d141.tmp", "2.8x-3.10"}, {"~fad052.tmp", "3.15"}, {"~e5.0001", "3.20+"},
    };
    for (auto& t : sdTmp) {
        int64_t o = findAscii(cx.d, cx.n, t.n);
        if (o < 0) o = findUtf16(cx.d, cx.n, t.n);
        if (o >= 0) {
            add("KPE", "SafeDisc", t.v, 90, std::string("yükleyici adı: ") + t.n,
                "SafeDiscShim.sdb.xml:8-42", (uint64_t)o);
            break;
        }
    }
    // secdrv aygıt dizesi
    off = findAscii(cx.d, cx.n, "\\\\.\\Secdrv");
    if (off >= 0)
        add("KPE", "SafeDisc (secdrv)", "", 90, "\\\\.\\Secdrv aygıt adı", "SafeDiscShim hooks.cpp:53-54", (uint64_t)off);
}
static void scanClassicPackers(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    // PECompact: pec1 @0x1C8 + pec2 @0x1F0 (unipacker packer_signatures.yar:60-70)
    if (cx.n > 0x1F4) {
        bool p1 = memcmp(cx.d + 0x1C8, "pec1", 4) == 0;
        bool p2 = memcmp(cx.d + 0x1F0, "pec2", 4) == 0;
        if (p1 && p2)
            add("KPE", "PECompact 2", "", 93, "pec1@0x1C8 + pec2@0x1F0",
                "unipacker packer_signatures.yar:60-70", 0x1C8);
        else if (p1 || p2)
            add("KPE", "PECompact", "", 80, p1 ? "pec1@0x1C8" : "pec2@0x1F0",
                "unipacker packer_signatures.yar:60-70", p1 ? 0x1C8 : 0x1F0);
    }
    int64_t off = findAscii(cx.d, cx.n, "PECompact2");
    if (off >= 0)
        add("KPE", "PECompact 2", "", 88, "'PECompact2' dizisi", "unipacker yar:67", (uint64_t)off);
    // FSG EP imzaları (unipacker yar:40-58 — 10 desen)
    static const char* fsgPats[] = {
        "BB D0 01 40 ?? BF ?? 10 40 ?? BE",
        "EB 01 ?? EB 02 ?? ?? ?? 80 ?? ?? 00",
        "87 25 ?? ?? ?? ?? 61 94 55 A4 B6 80 FF 13",
    };
    if (bin.entryFileOff != (uint64_t)-1 && bin.entryFileOff + 32 <= cx.n) {
        for (const char* p : fsgPats) {
            if (matchPat(cx.d, cx.n, (size_t)bin.entryFileOff, p)) {
                add("KPE", "FSG", "", 90, std::string("EP deseni: ") + p,
                    "unipacker packer_signatures.yar:40-58", bin.entryFileOff);
                break;
            }
        }
        // MEW EP deseni (unipacker yar:93-102)
        if (matchPat(cx.d, cx.n, (size_t)bin.entryFileOff,
                     "50 72 6F 63 41 64 64 72 65 73 73 00 E9") ||
            (bin.entryFileOff + 8 <= cx.n && memcmp(cx.d + bin.entryFileOff, "MEW", 3) == 0))
            add("KPE", "MEW", "", 90, "ProcAddress+E9 EP deseni",
                "unipacker packer_signatures.yar:93-102", bin.entryFileOff);
        // Upack EP deseni (unipacker yar:72-80)
        if (matchPat(cx.d, cx.n, (size_t)bin.entryFileOff, "0B 01 ?? ?? ?? ?? ?? ?? ?? ?? 00 10 00 00 00 02 00 00"))
            add("KPE", "Upack", "", 88, "Upack EP deseni", "unipacker packer_signatures.yar:72-80",
                bin.entryFileOff);
    }
    // Bölüm adları — SSS kesin tablosu (DosX sözlüğünü tamamlar)
    for (const auto& s : bin.sections) {
        struct SecRule { const char* n; const char* packer; int c; const char* src; };
        static const SecRule rules[] = {
            {".aspack", "ASPack", 95, "unipacker yar:29-38"}, {".adata", "ASPack/ASProtect", 80, "unipacker yar:29-38"},
            {".petite", "PEtite", 92, "unipacker yar:82-91"}, {".MPRESS1", "MPRESS", 92, "unipacker yar:116-125"},
            {".MPRESS2", "MPRESS", 92, "unipacker yar:116-125"}, {".yzpack", "YZPack", 90, "unipacker yar:105-114"},
            {".text1", "Armadillo (CopyMem II)", 78, "Armadillo ekosistemi"},
            {".ecrypt", "ExeCryptor", 90, "ExeCryptor bölüm düzeni"},
            {".sforce", "StarForce", 88, "StarForce ekosistemi"},
            {".perplex", "Perplex PE-protector", 85, "Perplex README"},
            {".seau", "SeauSFX", 80, "Seau SFX"},
            {".svmp", "Simple VM (SVMProtector)", 80, "SVMProtector"},
            {".taz", "PESpin", 80, "PESpin"},
            {".tsuarch", "TSULoader", 80, "TSU arch"},
            {".gemfi", "GEMFi loader", 75, "GEMFi"},
            {".bang", "BANG packer", 75, "BANG"},
            {".seau", "Seau", 75, "Seau"},
            {".spack", "Simple Pack", 78, "SPack"},
            {".ndata", "NSIS (veri bölümü)", 85, "NSIS çıktı düzeni"},
        };
        for (auto& r : rules) {
            if (s.name == r.n) {
                add("KPE", r.packer, "", r.c, "bölüm: " + s.name, r.src);
                break;
            }
        }
    }
}
// ===========================================================================
// ELF / MACH-O KATMANI [UPX/VMP/EMU]
//   (UPX PackHeader doğrulaması scanUpx'ta birleşik yürütülür — kopya rapor yok)
// ===========================================================================
static void scanElf(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    // bölüm tablosu yok + yürütülebilir → UPX/soygu işareti (v4 hardcore'da da var — SSS özetler)
    // NOT: yalnız bölüm-bilgisi ayrıştırılmış ELF'te raporlanır (hafif yolda güvenli)
    if (bin.isELF && bin.elfSectionInfoValid && !bin.entryInSectionTable)
        add("EMU", "ELF bölüm tablosu yok (paketlenmiş)", "", 75,
            "e_shnum=0 / shoff geçersiz — UPX/unpacker çıktısı tipik",
            "Malware-Triage-ELF kuralı + upx lopped-header");
}

} // namespace sss

SssResult sssRun(const BinaryInfo& bin) {
    SssResult res;
    res.ran = true;
    if (bin.data.empty()) return res;
    sss::ScanCtx cx;
    cx.init(bin.data.data(), bin.data.size(), &bin);
    std::vector<SssMatch> all;
    sss::Adder add{&all};
    std::vector<std::string> layers;
    layers.push_back(bin.isPE ? (bin.is64 ? "PE64" : "PE32") :
                    bin.isELF ? (bin.is64 ? "ELF64" : "ELF32") :
                    bin.isMachO ? "Mach-O" : "dosya");
    if (bin.isPE) {
        layers.push_back(bin.isDotNet ? ".NET" : "native");
        sss::scanDotNet(cx, bin, add);
        sss::scanUpx(cx, bin, add);
        sss::scanVmprotect(cx, bin, add);
        sss::scanThemida(cx, bin, add);
        sss::scanEnigma(cx, bin, add);
        sss::scanMolebox(cx, bin, add);
        sss::scanDrm(cx, bin, add);
        sss::scanClassicPackers(cx, bin, add);
    } else if (bin.isELF) {
        sss::scanElf(cx, bin, add);
        sss::scanUpx(cx, bin, add);
        sss::scanVmprotect(cx, bin, add);
    } else if (!bin.isMachO) {
        sss::scanUpx(cx, bin, add);
    }
    sss::score(res, all, layers);
    return res;
}

} // namespace parr
