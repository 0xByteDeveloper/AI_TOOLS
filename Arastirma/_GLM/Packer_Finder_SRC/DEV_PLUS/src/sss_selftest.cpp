// ============================================================================
// THANOS_PLUS_HARDCORE_FULL_C++ v5.0 — GOD MOD SSS TIER öz-denetimi
// sss_selftest.cpp — her DEEP kategorisi için sentetik varlık üretir,
// SssEngine'i çalıştırır ve beklenen tespiti doğrular (Python'sız test).
//
// Kullanım: thanos sss --selftest
// ============================================================================
#include "sss_engine.hpp"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace thanos {
namespace sssselftest {

using Bytes = std::vector<uint8_t>;

static void ensure(Bytes& b, size_t need) { if (b.size() < need) b.resize(need, 0); }
static void put16(Bytes& b, size_t off, uint16_t v) { ensure(b, off + 2); memcpy(b.data() + off, &v, 2); }
static void put32(Bytes& b, size_t off, uint32_t v) { ensure(b, off + 4); memcpy(b.data() + off, &v, 4); }
static void be32(Bytes& b, size_t off, uint32_t v) { ensure(b, off + 4);
    b[off] = (uint8_t)(v >> 24); b[off+1] = (uint8_t)(v >> 16);
    b[off+2] = (uint8_t)(v >> 8); b[off+3] = (uint8_t)v; }
static void append(Bytes& b, const void* d, size_t n) {
    const uint8_t* p = (const uint8_t*)d;
    b.insert(b.end(), p, p + n);
}
static void appendStr(Bytes& b, const char* s) { append(b, s, strlen(s)); }
static void appendUtf16(Bytes& b, const char* s) {
    for (const char* p = s; *p; ++p) { b.push_back((uint8_t)*p); b.push_back(0); }
}
static void appendBe32(Bytes& b, uint32_t v) {
    b.push_back((uint8_t)(v >> 24)); b.push_back((uint8_t)(v >> 16));
    b.push_back((uint8_t)(v >> 8)); b.push_back((uint8_t)v);
}
static void pad(Bytes& b, size_t n, uint8_t v = 0) { b.insert(b.end(), n, v); }

// ---- minimal PE üretici (bölüm adları + .NET bayrağı + ComDescriptor) ------
static Bytes makePe(std::vector<std::string> sectionNames, bool dotNet = false,
                    uint32_t entryRva = 0x1000) {
    Bytes pe;
    const size_t lfanew = 0x80, optOff = lfanew + 24, secOff = optOff + 240;
    size_t total = secOff + sectionNames.size() * 40;
    pe.resize(std::max<size_t>(0x400, total), 0);   // TÜM yazmalar sınır içinde
    // DOS
    pe[0] = 'M'; pe[1] = 'Z';
    put32(pe, 0x3C, 0x80);
    // PE @0x80
    memcpy(pe.data() + lfanew, "PE\0\0", 4);
    put16(pe, lfanew + 4, 0x8664);            // AMD64
    put16(pe, lfanew + 6, (uint16_t)sectionNames.size());
    put16(pe, lfanew + 20, 240);              // opt header size (PE32+)
    put16(pe, optOff, 0x20B);                 // PE32+ magic
    put32(pe, optOff + 16, entryRva);         // AddressOfEntryPoint
    put32(pe, optOff + 36, 0x200);            // FileAlignment
    // DataDirectory[14] = ComDescriptor → .NET
    const size_t ddBase = optOff + 112;
    if (dotNet) { put32(pe, ddBase + 14*8, 0x5000); put32(pe, ddBase + 14*8 + 4, 0x100); }
    // bölümler
    uint32_t rawPtr = 0x400;
    for (size_t i = 0; i < sectionNames.size(); ++i) {
        const auto& nm = sectionNames[i];
        size_t sh = secOff + i * 40;
        memcpy(pe.data() + sh, nm.c_str(), std::min<size_t>(8, nm.size()));
        put32(pe, sh + 8, 0x1000);            // VirtualSize
        put32(pe, sh + 12, 0x1000 + (uint32_t)i * 0x1000);   // VirtualAddress
        put32(pe, sh + 16, 0x200);            // SizeOfRawData
        put32(pe, sh + 20, rawPtr);           // PointerToRawData
        put32(pe, sh + 36, 0x60000020);       // R+W+X + code
        rawPtr += 0x400;
    }
    // bölüm verisi için alan ayır (her bölüm 0x400 adımda)
    size_t end = rawPtr;
    if (pe.size() < end) pad(pe, end - pe.size(), 0xCC);
    return pe;
}

// ---- DEX üretici (frida-dexdump doğrulamasından geçen minimal başlık) ------
static Bytes makeDex(const char* version = "035") {
    Bytes d(0x200, 0);
    memcpy(d.data(), "dex\n", 4);
    memcpy(d.data() + 4, version, 3);
    d[7] = 0;
    put32(d, 0x20, 0x200);      // fileSize
    put32(d, 0x24, 0x70);       // headerSize
    put32(d, 0x28, 0x12345678); // endianTag
    put32(d, 0x34, 0x100);      // mapOff
    // ids ofsetleri (0x70 ≤ off < fileSize)
    put32(d, 0x3C, 0x70); put32(d, 0x44, 0x80); put32(d, 0x4C, 0x90);
    put32(d, 0x54, 0xA0); put32(d, 0x5C, 0xB0);
    // map list @0x100: 2 kayıt; kayıt 0: tip 0x1000 (map_list), ofset 0x100
    put32(d, 0x100, 2);
    put16(d, 0x104, 0x1000); put32(d, 0x108, 0x100);
    put16(d, 0x110, 0x0002); put32(d, 0x114, 0x80);
    return d;
}

// ---- ZIP üretici (depolama yöntemi — walkZip uyumlu) -----------------------
struct ZEntry { std::string name; Bytes data; };
static Bytes makeZip(const std::vector<ZEntry>& entries) {
    Bytes z;
    for (const auto& e : entries) {
        Bytes lh(30, 0);
        put32(lh, 0, 0x04034B50);
        put16(lh, 8, 0);            // method=store
        put32(lh, 18, (uint32_t)e.data.size());  // csize
        put32(lh, 22, (uint32_t)e.data.size());  // usize
        put16(lh, 26, (uint16_t)e.name.size());
        put16(lh, 28, 0);
        append(z, lh.data(), lh.size());
        appendStr(z, e.name.c_str());
        append(z, e.data.data(), e.data.size());
    }
    return z;
}

// ---- test vakaları ----------------------------------------------------------
struct Case {
    std::string name;          // vaka adı
    Bytes data;                // varlık
    std::string expectCat;     // beklenen DEEP kategorisi ("*" = herhangi)
    std::string expectSub;     // beklenen tespit adı alt-dizesi
    int minConf;               // beklenen en düşük güven
};

static std::vector<Case> buildCases() {
    std::vector<Case> cs;

    // [UPX] — PE UPX bölümleri (yapısal doğrulama gerçek upx ikilisiyle v4 testlerinde;
    // burada bölüm-adı + $Info dizesi yolu)
    {
        Bytes pe = makePe({"UPX0", "UPX1", "UPX2"});
        const char* info = "$Info: This file is packed with the UPX executable packer http://upx.sf.net $";
        appendStr(pe, info);
        pad(pe, 16);
        cs.push_back({"UPX PE ($Info + bölümler)", std::move(pe), "UPX", "UPX", 85});
    }
    // [UPX] — yamalanmış (UPX-Patcher izleri)
    {
        Bytes pe = makePe({".dosx", ".fish", ".code"});
        appendStr(pe, "UPX!");
        cs.push_back({"UPX yamalanmış (.dosx/.fish)", std::move(pe), "UPX", "yamalanmış", 85});
    }
    // [VMP] — VMProtect bölümleri
    {
        Bytes pe = makePe({".text", ".rdata", ".vmp0", ".vmp1", ".vmp2"});
        cs.push_back({"VMProtect .vmp* bölümleri", std::move(pe), "VMP", "VMProtect", 95});
    }
    // [VMP] — anti-debug syscall stub
    {
        Bytes pe = makePe({".text"});
        const uint8_t stub[] = {0xB8, 0x36, 0x00, 0x00, 0x00, 0x4C, 0x8B, 0xD1, 0x0F, 0x05, 0xC3};
        append(pe, stub, sizeof stub);
        cs.push_back({"Anti-debug syscall stub", std::move(pe), "VMP", "Anti-debug", 80});
    }
    // [THM] — Themida 3.x bölümü
    {
        Bytes pe = makePe({".text", ".rdata", ".themida"});
        cs.push_back({"Themida 3.x (.themida)", std::move(pe), "THM", "Themida", 95});
    }
    // [THM] — Themida 2.x bölüm-başı imzası
    {
        Bytes pe = makePe({".text", ".data", ".taggant"});
        // ilk bölümün ham verisi (0x400) 56 50 53 E8 01 00 00 00 CC 58 ile başlasın
        const uint8_t sig[] = {0x56, 0x50, 0x53, 0xE8, 0x01, 0x00, 0x00, 0x00, 0xCC, 0x58};
        if (pe.size() < 0x410) pad(pe, 0x410 - pe.size());
        memcpy(pe.data() + 0x400, sig, sizeof sig);
        cs.push_back({"Themida 2.x bölüm-başı imzası", std::move(pe), "THM", "Themida 2.x", 92});
    }
    // [ENG] — Enigma bölümleri + EVB magic
    {
        Bytes pe = makePe({".text", ".enigma1", ".enigma2"});
        const char* evb = "EVB\0";
        append(pe, evb, 4);
        appendUtf16(pe, "%DEFAULT FOLDER%");
        cs.push_back({"Enigma Virtual Box", std::move(pe), "ENG", "Enigma", 95});
    }
    // [KPE] — MoleBox XOR-değişmezi
    {
        Bytes pe = makePe({".text", ".data"});
        // son bölüm raw sonu 0x800+0x200=0xA00 (0x200 hizalı) → işaret @0xA00
        // sign[0]^sign[1] == 0x1F040E15 (XOJU^MANJ)
        if (pe.size() < 0xA08) pad(pe, 0xA08 - pe.size());
        uint32_t a = 0x554A4F58u, b = 0x4A4E414Du;   // XOR = 0x1F040E15
        put32(pe, 0xA00, a); put32(pe, 0xA04, b);
        cs.push_back({"MoleBox 4.x XOR-değişmezi", std::move(pe), "KPE", "MoleBox", 93});
    }
    // [KPE] — SecuROM "AddD" sürüm imzası
    {
        Bytes pe = makePe({".text", ".cms_t"});
        const uint8_t addd[] = {'A','d','d','D', 0x03,0x00,0x00,0x00, '7', 0x2E, '1','1', 0x2E, '0','4', 0x00};
        append(pe, addd, sizeof addd);
        cs.push_back({"SecuROM AddD imzası", std::move(pe), "KPE", "SecuROM", 95});
    }
    // [KPE] — PECompact sabit ofset
    {
        Bytes b(0x200, 0);
        memcpy(b.data() + 0x1C8, "pec1", 4);
        memcpy(b.data() + 0x1F0, "pec2", 4);
        cs.push_back({"PECompact 2 (pec1@0x1C8)", std::move(b), "KPE", "PECompact", 93});
    }
    // [KUR] — Inno Setup (Inno @0x30 + rDlPtS02 offset tablosu)
    {
        Bytes b(0x200, 0);
        put32(b, 0x30, 0x6F6E6E49u);            // "Inno"
        put32(b, 0x34, 0x80); put32(b, 0x38, ~0x80u);   // offset tablosu @0x80
        const char id[] = "rDlPtS02\x87\x65\x56\x78";
        memcpy(b.data() + 0x80, id, 12);
        cs.push_back({"Inno Setup loader", std::move(b), "KUR", "Inno Setup", 95});
    }
    // [KUR] — Inno setup-data sürüm dizesi
    {
        Bytes b;
        appendStr(b, "Inno Setup Setup Data (5.5.0)");
        cs.push_back({"Inno Setup data 5.5.0", std::move(b), "KUR", "Inno Setup", 95});
    }
    // [KUR] — NSIS
    {
        Bytes b(0x100, 0);
        put32(b, 0x80, 0xDEADBEEFu);
        memcpy(b.data() + 0x84, "NullsoftInst", 12);
        cs.push_back({"NSIS NullsoftInst", std::move(b), "KUR", "Nullsoft", 90});
    }
    // [KUR] — InstallShield CAB
    {
        Bytes b;
        const char iscab[] = {'I','S','c','(', 0x02, 0x00, 0x01, 0x00, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
        append(b, iscab, 20);
        cs.push_back({"InstallShield CAB", std::move(b), "KUR", "InstallShield", 93});
    }
    // [KUR] — MSI (OLE + kodlanmış _Tables akış adı)
    {
        Bytes b(0x800, 0);
        uint64_t cfb = 0xE11AB1A1E011CFD0ull;
        memcpy(b.data(), &cfb, 8);
        // _Tables kodlanmış dizisi (lessmsi OleStorageTests vektörü)
        const uint16_t tables[] = {0x4840, 0x3F7F, 0x4164, 0x422F, 0x4836};
        memcpy(b.data() + 0x600, tables, sizeof tables);
        cs.push_back({"MSI _Tables akışı", std::move(b), "KUR", "MSI", 95});
    }
    // [KUR] — WinRAR SFX
    {
        Bytes b;
        appendStr(b, "REM junk\r\n;The following comment contains SFX script commands\r\nSetup=app.exe\r\n");
        cs.push_back({"WinRAR SFX betiği", std::move(b), "KUR", "WinRAR SFX", 92});
    }
    // [CFX] — ConfuserEx .NET
    {
        Bytes pe = makePe({".text", ".rsrc"}, true);
        appendStr(pe, "ConfusedByAttribute");
        appendUtf16(pe, "ConfuserEx 1.0.0");
        appendStr(pe, "Confuser.Runtime");
        cs.push_back({"ConfuserEx 1.0.0 .NET", std::move(pe), "CFX", "ConfuserEx", 92});
    }
    // [NTR] — .NET Reactor bozuk akış adları
    {
        Bytes pe = makePe({".text"}, true);
        appendStr(pe, "#GUlD");
        appendStr(pe, "#Blop");
        cs.push_back({".NET Reactor #GUlD/#Blop", std::move(pe), "NTR", ".NET Reactor", 92});
    }
    // [SMA] — SmartAssembly
    {
        Bytes pe = makePe({".text"}, true);
        appendUtf16(pe, "Powered by {smartassembly}");
        appendStr(pe, "SmartAssembly.HouseOfCards.Strings");
        cs.push_back({"SmartAssembly", std::move(pe), "SMA", "SmartAssembly", 92});
    }
    // [D4] — de4dot kayıt defteri (Babel akışı)
    {
        Bytes pe = makePe({".text"}, true);
        appendStr(pe, "#Babel");
        cs.push_back({"Babel .NET (#Babel akışı)", std::move(pe), "D4", "Babel", 95});
    }
    // [D4] — MPRESS .NET
    {
        Bytes pe = makePe({".MPRESS1", ".MPRESS2"}, true);
        cs.push_back({"MPRESS .NET", std::move(pe), "D4", "MPRESS", 92});
    }
    // [D4] — Dotfuscator
    {
        Bytes pe = makePe({".text"}, true);
        appendStr(pe, "DotfuscatorAttribute");
        cs.push_back({"Dotfuscator", std::move(pe), "D4", "Dotfuscator", 95});
    }
    // [PYC] — PyInstaller MEI cookie + TOC (2.1+ biçimi)
    {
        Bytes b;
        // TOC: 2 kayıt — 's' (EP) + 'z' (PYZ)
        auto tocEntry = [](Bytes& out, const char* nm, char type) {
            size_t nameLen = strlen(nm);
            uint32_t entrySize = (uint32_t)(25 + nameLen);
            appendBe32(out, entrySize);
            appendBe32(out, 1);       // entryPos
            appendBe32(out, 0x10);    // cmprsdDataSize
            appendBe32(out, 0x20);    // uncmprsdDataSize
            out.push_back(0);         // cmprsFlag
            out.push_back((uint8_t)type);
            appendStr(out, nm);
        };
        size_t tocStart = 0;
        tocEntry(b, "main", 's');
        tocEntry(b, "pyz", 'z');
        size_t tocLen = b.size();
        // cookie 88 bayt
        size_t cookiePos = b.size();
        const char mei[] = {'M','E','I',0x0C,0x0B,0x0A,0x0B,0x0E};
        append(b, mei, 8);
        appendBe32(b, (uint32_t)(tocLen + 88));  // lengthofPackage = tüm dosya
        appendBe32(b, (uint32_t)tocStart);       // toc: overlayPos(0)'a göre TOC başlangıcı
        appendBe32(b, (uint32_t)tocLen);         // tocLen
        appendBe32(b, 39);                       // pyver 3.9
        char lib[64] = {0};
        strcpy(lib, "python39.dll");
        append(b, lib, 64);
        cs.push_back({"PyInstaller MEI + TOC", std::move(b), "PYC", "PyInstaller", 96});
    }
    // [PYC] — py2exe
    {
        Bytes pe = makePe({".text", ".rsrc"});
        appendUtf16(pe, "PYTHONSCRIPT");
        const uint8_t magic[] = {0x12, 0x34, 0x56, 0x78};
        append(pe, magic, 4);
        cs.push_back({"py2exe PYTHONSCRIPT", std::move(pe), "PYC", "py2exe", 92});
    }
    // [PYC] — PyArmor
    {
        Bytes pe = makePe({".text"});
        appendStr(pe, "__pyarmor__");
        appendStr(pe, "pytransform.dll");
        cs.push_back({"PyArmor", std::move(pe), "PYC", "PyArmor", 92});
    }
    // [PYC] — bağımsız pyc (2.7)
    {
        Bytes b;
        const uint8_t m[] = {0x03, 0xF3, 0x0D, 0x0A};   // 0x0A0DF303
        append(b, m, 4);
        pad(b, 12);
        cs.push_back({"Python 2.7 pyc magic", std::move(b), "PYC", "Python bytecode", 96});
    }
    // [PYC] — PYZ
    {
        Bytes b;
        appendStr(b, "PYZ\0");
        put32(b, 4, 0x0A0D0D61);   // pyc magic 3.10
        put32(b, 8, 0x40);
        pad(b, 0x60);
        cs.push_back({"PYZ arşivi", std::move(b), "PYC", "PYZ", 94});
    }
    // [A3X] — AutoIt
    {
        Bytes b(0x100, 0);
        const uint8_t sig[16] = {0xA3,0x48,0x4B,0xBE,0x98,0x6C,0x4A,0xA9,
                                 0x99,0x4C,0x53,0x0A,0x86,0xD6,0x48,0x7D};
        memcpy(b.data() + 0x20, sig, 16);
        memcpy(b.data() + 0x30, "AU3!EA06", 8);
        cs.push_back({"AutoIt A3X (EA06)", std::move(b), "A3X", "AutoIt", 92});
    }
    // [A3X] — AutoIt EOF işaretleyicisi + betik gövdesi
    {
        Bytes b;
        appendStr(b, ">>>AUTOIT SCRIPT<<<\x03\x54\x52");
        memcpy(b.data() + b.size() - 0, "", 0);
        pad(b, 8, 0);
        appendStr(b, "AU3!EA05");
        cs.push_back({"AutoIt EOF EA05", std::move(b), "A3X", "AutoIt", 94});
    }
    // [DRX] — geçerli DEX
    {
        cs.push_back({"Android DEX 035", makeDex("035"), "DRX", "DEX", 88});
        cs.push_back({"Android DEX 039", makeDex("039"), "DRX", "DEX", 88});
    }
    // [DRX] — APK (360 Jiagu + Bangcle + DEX)
    {
        Bytes manifest(64, 0);
        manifest[0] = 0x03; manifest[1] = 0x00; manifest[2] = 0x08; manifest[3] = 0x00;  // AXML
        Bytes dummySo(64, 0x90);
        Bytes apk = makeZip({
            {"AndroidManifest.xml", manifest},
            {"classes.dex", makeDex("035")},
            {"resources.arsc", Bytes{0x02, 0x00, 0x0C, 0x00}},
            {"lib/arm64-v8a/libjiagu_art.so", dummySo},
            {"lib/arm64-v8a/libsecexe.so", dummySo},
        });
        cs.push_back({"APK + 360/Bangcle SO", std::move(apk), "DRX", "360 Jiagu", 95});
    }
    // [DRX] — ODEX
    {
        Bytes b;
        appendStr(b, "dey\n036\0");
        put32(b, 8, 0x28);
        pad(b, 0x28, 0);
        cs.push_back({"Android ODEX", std::move(b), "DRX", "ODEX", 95});
    }
    // [ASR] — Hermes bytecode
    {
        Bytes b;
        const uint8_t magic[] = {0xC6,0x1F,0xBC,0x03,0xC1,0x03,0x19,0x1F};
        append(b, magic, 8);
        put32(b, 8, 84);
        pad(b, 0x60);
        cs.push_back({"Hermes HBC v84", std::move(b), "ASR", "Hermes", 96});
    }
    // [ASR] — bytenode JSC
    {
        Bytes b;
        b.push_back(0x01); b.push_back(0x02);
        b.push_back(0xDE); b.push_back(0xC0);
        pad(b, 20);
        cs.push_back({"bytenode V8 JSC", std::move(b), "ASR", "bytenode", 93});
    }
    // [ASR] — Electron asar
    {
        Bytes b;
        put32(b, 0, 4);
        put32(b, 4, 48);             // headerSize (< n)
        put32(b, 8, 16);             // payload len (< n)
        put32(b, 12, 36);            // jsonLen (< headerSize)
        // (put32 zaten 16 baytı doldurdu — ekstra pad YOK, JSON @16)
        appendStr(b, "{\"files\":{\"app\":{\"offset\":\"0\",\"size\":16}}}");
        pad(b, 8, 0);                // doldurma
        cs.push_back({"Electron asar", std::move(b), "ASR", "asar", 96});
    }
    // [JVM] — Java class (Java 8)
    {
        Bytes b;
        const uint8_t m[] = {0xCA,0xFE,0xBA,0xBE, 0x00,0x00, 0x00,0x34};
        append(b, m, 8);
        pad(b, 32);
        cs.push_back({"Java 8 class", std::move(b), "JVM", "Java class", 95});
    }
    // [JVM] — JAR + Allatori
    {
        Bytes mf;
        appendStr(mf, "Manifest-Version: 1.0\r\nCreated-By: Allatori Obfuscator\r\n");
        Bytes cls;
        const uint8_t m[] = {0xCA,0xFE,0xBA,0xBE, 0,0, 0,0x34};
        append(cls, m, 8);
        pad(cls, 16);
        Bytes jar = makeZip({{"META-INF/MANIFEST.MF", mf}, {"Main.class", cls}});
        cs.push_back({"JAR + Allatori", std::move(jar), "JVM", "Allatori", 85});
    }
    // [WXA] — wxapkg
    {
        Bytes b;
        b.push_back(0xBE);             // 0  firstMark
        appendBe32(b, 0);              // 1-4  info1
        appendBe32(b, 19);             // 5-8  indexInfoLength (4+7+4+4=19)
        appendBe32(b, 64);             // 9-12 bodyInfoLength
        b.push_back(0xED);             // 13 lastMark
        appendBe32(b, 1);              // 14-17 fileCount
        appendBe32(b, 7);              // 18-21 nameLen
        appendStr(b, "/app.js");       // 22-28 name
        appendBe32(b, 40);             // offset
        appendBe32(b, 64);             // size
        pad(b, 104, 0);                // gövde
        cs.push_back({"wxapkg paketi", std::move(b), "WXA", "wxapkg", 96});
    }
    // [WXA] — şifreli wxapkg (V1MMWX)
    {
        Bytes b;
        appendStr(b, "V1MMWX");
        pad(b, 128, 0xAB);
        cs.push_back({"şifreli wxapkg V1MMWX", std::move(b), "WXA", "ŞİFRELİ", 94});
    }
    // [OYN] — UnityFS
    {
        Bytes b;
        const char unitySig[] = {'U','n','i','t','y','F','S','\0'};
        append(b, unitySig, 8);
        const char uv[] = "5.x.x";
        append(b, uv, 6);              // '5.x.x\0'
        const char ur[] = "2019.4.1f1";
        append(b, ur, 11);             // sürüm + null
        pad(b, 32, 0);
        cs.push_back({"Unity bundle", std::move(b), "OYN", "Unity", 96});
    }
    // [OYN] — IL2CPP metadata v24
    {
        Bytes b;
        put32(b, 0, 0xFAB11BAFu);
        put32(b, 4, 24);
        pad(b, 0x100);
        cs.push_back({"IL2CPP metadata v24", std::move(b), "OYN", "IL2CPP", 96});
    }
    // [OYN] — RenPy RPYC
    {
        Bytes b;
        appendStr(b, "RENPY RPC2");
        put32(b, 10, 1); put32(b, 14, 26); put32(b, 18, 32);
        put32(b, 22, 0);
        pad(b, 64);
        cs.push_back({"RenPy RPYC", std::move(b), "OYN", "RenPy", 95});
    }
    // [OYN] — RPG Maker RGSSAD
    {
        Bytes b;
        appendStr(b, "RGSSAD\0");
        b.push_back(1);
        pad(b, 32);
        cs.push_back({"RPG Maker RGSSAD", std::move(b), "OYN", "RGSSAD", 93});
    }
    // [OYN] — Godot PCK
    {
        Bytes b;
        appendStr(b, "GDPC");
        put32(b, 4, 2);
        pad(b, 32);
        cs.push_back({"Godot PCK", std::move(b), "OYN", "Godot", 93});
    }
    // [IOT] — TRX
    {
        Bytes b;
        appendStr(b, "HDR0");
        put32(b, 4, 0x100);
        pad(b, 64);
        cs.push_back({"TRX firmware", std::move(b), "IOT", "TRX", 88});
    }
    // [IOT] — uImage
    {
        Bytes b;
        const uint8_t m[] = {0x27, 0x05, 0x19, 0x56};
        append(b, m, 4);
        pad(b, 64);
        cs.push_back({"U-Boot uImage", std::move(b), "IOT", "uImage", 88});
    }
    // [IOT] — SquashFS
    {
        Bytes b;
        appendStr(b, "hsqs");
        put32(b, 4, 100);
        pad(b, 120);
        cs.push_back({"SquashFS", std::move(b), "IOT", "SquashFS", 88});
    }
    // [IOT] — JFFS2
    {
        Bytes b;
        const uint8_t m[] = {0x85, 0x19, 0x01, 0xE0};
        append(b, m, 4);
        pad(b, 32);
        cs.push_back({"JFFS2", std::move(b), "IOT", "JFFS2", 88});
    }
    // [JS] — obfuscator.io
    {
        Bytes b;
        appendStr(b, "var _0x4e2a=['\\x48\\x65\\x6c\\x6c\\x6f'];"
                     "(function(_0x1a2b,_0x3c4d){var _0x5e6f=function(_0x7a8b){"
                     "while(--_0x7a8b){_0x1a2b.push(_0x1a2b.shift());}}"
                     "}(_0x4e2a,0x1a4));"
                     "function _0x9c0d(_0x1e2f,_0x3a4b){var _0x5c6d=_0x4e2a[_0x1e2f-0x0];"
                     "return _0x5c6d;}"
                     "console['log'](_0x9c0d(0x1));");
        cs.push_back({"obfuscator.io", std::move(b), "JS", "obfuscator.io", 93});
    }
    // [JS] — JSFuck
    {
        Bytes b;
        appendStr(b, "[]()[!+][][(![]+[])[+!+[]]");
        cs.push_back({"JSFuck", std::move(b), "JS", "JSFuck", 95});
    }
    // [JS] — Dean Edwards packer
    {
        Bytes b;
        appendStr(b, "eval(function(p,a,c,k,e,d){e=function(c){return c.toString(36)};if(!''.replace(/^/,String)){");
        cs.push_back({"Dean Edwards packer", std::move(b), "JS", "Packer", 93});
    }
    // [JS] — webpack
    {
        Bytes b;
        appendStr(b, "(function(){var __webpack_modules__={42:function(module,exports,__webpack_require__){}};})();");
        cs.push_back({"webpack bundle", std::move(b), "JS", "webpack", 90});
    }
    // [EMU] — bölüm tablosu olmayan yürütülebilir ELF
    {
        Bytes elf(0x200, 0);
        elf[0] = 0x7F; elf[1] = 'E'; elf[2] = 'L'; elf[3] = 'F'; elf[4] = 2;
        put16(elf, 0x10, 2);         // ET_EXEC
        put16(elf, 0x3C, 0);         // e_shnum = 0
        put32(elf, 0x20, 0);         // e_shoff = 0 (ELF64 shoff 0x28 ama 32 yazdık — 0x28 de 0)
        cs.push_back({"ELF shnum=0", std::move(elf), "EMU", "bölüm tablosu yok", 75});
    }
    // [ASR] — Electron PE
    {
        Bytes pe = makePe({".text", ".rdata", ".rsrc"});
        appendUtf16(pe, "app.asar");
        appendUtf16(pe, "electron.exe");
        cs.push_back({"Electron PE (app.asar)", std::move(pe), "ASR", "Electron", 85});
    }
    // [EAZ] — Eazfuscator VM işaretleyicileri
    {
        Bytes pe = makePe({".text"}, true);
        appendStr(pe, "ExecuteVMPosition");
        appendStr(pe, "GetVMResourceStream");
        cs.push_back({"Eazfuscator VM", std::move(pe), "EAZ", "Eazfuscator", 90});
    }
    // [DRX] — Virbox Protector 16-bayt sabit başlığı (DEEP full-sweep keşfi)
    {
        Bytes b;
        appendStr(b, "\x7B\xFF\x4B\x99\x09\x85\x08\x67\xE5\x21\xF6\x73\xCE\x09\xDF\x5A");
        appendStr(b, "virbox-encrypted-payload-payload-payload-payload");
        cs.push_back({"Virbox Protector başlığı", std::move(b), "DRX", "Virbox", 90});
    }
    // ---- v5.0: DEEP FULL-SWEEP hasat katmanı (dinamik — tablo değişse de çalışır) ----
    // [HRV-1] — en çok teyitli hasat belirteci
    {
        std::string fam, cat;
        std::string tok = SssEngine::harvestTopToken(&fam, &cat);
        if (!tok.empty()) {
            Bytes b;
            appendStr(b, "MZpaddingpaddingpaddingpaddingpadding ");
            appendStr(b, tok.c_str());
            appendStr(b, " padding-tail-padding-tail");
            cs.push_back({std::string("hasat belirteci ('") + tok.substr(0, 16) + "')", std::move(b),
                          cat, fam, 52});
        }
    }
    // [HRV-2] — harvest_master.sig'in ilk imzasından sentetik eşleşme
    {
        std::string fam;
        std::vector<uint8_t> pat;
        if (SssEngine::harvestFirstSig(&fam, &pat) && !fam.empty()) {
            Bytes withPad;
            appendStr(withPad, "MZpadpadpad");
            withPad.insert(withPad.end(), pat.begin(), pat.end());
            appendStr(withPad, "tailpadtailpad");
            cs.push_back({"hasat imzası (" + fam.substr(0, 24) + ")", std::move(withPad),
                          "*", fam, 70});
        }
    }
    return cs;
}

int run() {
    auto cases = buildCases();
    int pass = 0, fail = 0;
    printf("\n=== THANOS v5.0 — GOD MOD SSS TIER ÖZ-DENETİM (%zu vaka) ===\n", cases.size());
    SssEngine eng;
    for (const auto& c : cases) {
        SssResult r = eng.run(c.data, c.name);
        bool ok = false;
        const SssMatch* best = nullptr;
        for (const auto& m : r.matches) {
            if (c.expectCat != "*" && m.category != c.expectCat) continue;
            if (m.name.find(c.expectSub) == std::string::npos) continue;
            if (m.confidence < c.minConf) continue;
            if (!best || m.confidence > best->confidence) best = &m;
        }
        ok = best != nullptr;
        if (ok) {
            ++pass;
            printf("  [PASS] %-38s → [%s] %s (güven %d)\n", c.name.c_str(), best->category.c_str(),
                   best->name.c_str(), best->confidence);
        } else {
            ++fail;
            printf("  [FAIL] %-38s → beklenen [%s] '%s' (≥%d) — %zu tespit döndü\n",
                   c.name.c_str(), c.expectCat.c_str(), c.expectSub.c_str(), c.minConf, r.matches.size());
            for (size_t i = 0; i < r.matches.size() && i < 4; ++i)
                printf("          · [%s] %s (%d) %s\n", r.matches[i].category.c_str(),
                       r.matches[i].name.c_str(), r.matches[i].confidence,
                       r.matches[i].evidence.c_str());
        }
    }
    printf("=== SONUÇ: %d/%d PASS, %d FAIL ===\n", pass, (int)cases.size(), fail);
    return fail ? 1 : 0;
}

} // namespace sssselftest
} // namespace thanos
