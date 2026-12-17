// ============================================================================
// up_gm_formats2.cpp — GOD MOD biçim motorları — BÖLÜM 2
//   Hermes HBC · bytenode/V8 · CRX3 · Inno/NSIS/ISc/MSI/MSCF/inx · Oyun
//   Firmware (binwalk tablosu + uImage/boot/AVB + D-Link) · Android DEX/APK
//   wxapkg PC şifre çözme · XPACK · repkg · VMP statik · Themida merdiveni
// Kaynak disiplini: spec_DE (hermes-dec/bytenode/go-crx3), spec_FGH (innoextract/
//   nsis-rs/unshield/lessmsi/jte), spec_H (Il2CppDumper/UnityPy/unrpyc/u4pak/
//   Crowbar/retoc/godotdec/UndertaleModTool), spec_DE (frida-dexdump/jadx),
//   spec_FGH (KillWxapkg), spec_C (eschweiler), spec_A (VMPStatic/magicmida-rs)
// ============================================================================
#include "up_gm_formats.hpp"
#include <cstring>
#include <cstdio>
#include <algorithm>
#include <functional>

namespace thanos { namespace up { namespace gm {

using gmc::le32; using gmc::be32; using gmc::le16; using gmc::be16;

// ============================================================ Hermes HBC
// P1sec/hermes-dec hbc_file_parser.py:70-99 — magic u64LE 0x1F1903C103BC1FC6
bool hbc_detect(const uint8_t* d, size_t n, HbcResult* r) {
    HbcResult dummy; HbcResult& res = r ? *r : dummy;
    res = HbcResult{};
    if (n < 64) return false;
    uint64_t magic = gmc::le64(d);
    if (magic != 0x1F1903C103BC1FC6ull) return false;
    res.version = le32(d + 8);
    if (res.version < 51 || res.version > 99) return false;
    res.fileLength = le32(d + 32);
    res.functionCount = le32(d + 24);
    res.stringCount = le32(d + 40);
    char v[32]; snprintf(v, sizeof v, "HBC %u", res.version);
    res.detail = v;
    // >=75: son 20 bayt = SHA1(file[0:fileLength-20])
    if (res.version >= 75 && res.fileLength >= 20 && res.fileLength <= n) {
        Bytes body(d, d + res.fileLength - 20);
        Bytes expect(d + res.fileLength - 20, d + res.fileLength);
        res.sha1FooterValid = (gmc::sha1(body) == expect);
    }
    res.ok = true;
    return true;
}

// bytenode: bayt[0:2] != 00 00 && bayt[2:4] == DE C0 (bytenode isBytecode)
bool bytenode_detect(const uint8_t* d, size_t n, std::string* detail) {
    if (n < 8) return false;
    if (le16(d) == 0 || le16(d + 2) != 0xC0DE) return false;
    if (detail) {
        char buf[128];
        uint32_t verHash = le32(d + 4);
        // başlık düzeni tespiti: payloadLen+headerSize==fileLen (cache-format.js)
        uint32_t payload28 = le32(d + 24), payload24 = le32(d + 20);
        const char* layout = (payload28 + 28 == n) ? "legacy(28B)" :
                             (payload24 + 24 == n) ? "legacy(24B)" :
                             (le32(d + 48) + 56 == n) ? "v8-sha256(56B)" :
                             (le32(d + 48) + 64 == n) ? "v8-sha256-trusted(64B)" : "bilinmeyen";
        snprintf(buf, sizeof buf, "V8 bytecode cache, versionHash=%08x, düzen=%s", verHash, layout);
        *detail = buf;
    }
    return true;
}

// go-crx3 os.go:38 — "Cr24" + u32LE 3
bool crx3_detect(const uint8_t* d, size_t n, std::string* detail) {
    if (n < 12 || memcmp(d, "Cr24", 4) != 0) return false;
    uint32_t ver = le32(d + 4);
    if (ver != 3) return false;
    if (detail) {
        uint32_t hdrLen = le32(d + 8);
        char buf[96]; snprintf(buf, sizeof buf, "CRX3 (protobuf başlık %u bayt + ZIP)", hdrLen);
        *detail = buf;
    }
    return true;
}

// ============================================================ Inno Setup
// dscharrer/innoextract: 0x30 "Inno" + rDlPtS tabloları + sürüm dizgisi
bool inno_detect(const uint8_t* d, size_t n, InnoResult* r) {
    InnoResult dummy; InnoResult& res = r ? *r : dummy;
    res = InnoResult{};
    // eski (<5.1.5): u32 @0x30 == "Inno"
    if (n > 0x40 && le32(d + 0x30) == 0x6F6E6E49) {   // "Inno" LE
        uint32_t oft = le32(d + 0x34);
        uint32_t noft = le32(d + 0x38);
        if ((oft ^ noft) == 0xFFFFFFFF && oft < n) {
            // setup-loader tablo magic'leri (offsets.cpp:52-60)
            static const char* tabs[] = {"rDlPtS02", "rDlPtS04", "rDlPtS05", "rDlPtS06", "rDlPtS07"};
            for (const char* t : tabs)
                if (memcmp(d + oft, t, 8) == 0) {
                    res.detail = std::string("kurulum yükleyici tablosu ") + t;
                    break;
                }
        }
    }
    // sürüm dizgisi taraması: "Inno Setup Setup Data (x.y.z)"
    for (size_t p = 0; p + 21 <= n; ++p) {
        if (memcmp(d + p, "Inno Setup Setup Data", 21) == 0) {
            const char* s = (const char*)d + p;
            char buf[64] = {0};
            for (size_t i = 22; i < 40 && s[i] && s[i] != ')'; ++i) buf[i-22] = s[i];
            res.version = buf[0] == '(' ? buf + 1 : buf;
            res.unicode = strstr(s, " (u)") ? "Unicode" : "ANSI";
            if (strstr(s, "ISX") || strstr(s, "My Inno Setup Extensions"))
                res.detail += " [ISX uzantılı]";
            res.ok = true;
            return true;
        }
    }
    // zlb\x1a parça magic'i (chunk.cpp:51)
    for (size_t p = 0; p + 4 <= n; ++p)
        if (memcmp(d + p, "zlb\x1a", 4) == 0) {
            res.ok = true; res.version = "zlb parça"; res.detail = "veri parçası (zlb\\x1a)";
            return true;
        }
    return res.ok;
}

// ============================================================ NSIS
// nsis-rs firstheader.rs:69-79 + 0v41n/NSIS-Dumper imzaları
bool nsis_detect(const uint8_t* d, size_t n, NsisResult* r) {
    NsisResult dummy; NsisResult& res = r ? *r : dummy;
    res = NsisResult{};
    static const uint8_t SIG1[8] = {0xEF,0xBE,0xAD,0xDE,'N','u','l','l'}; // EF BE AD DE + NullsoftInst
    static const uint8_t SIG2[8] = {0xED,0xBE,0xAD,0xDE,'N','u','l','l'};
    for (size_t p = 0; p + 28 <= n; ++p) {
        if (memcmp(d + p, SIG1, 8) == 0 || memcmp(d + p, SIG2, 8) == 0) {
            // firstheader: flags@p, siginfo@p+4, nsinst@p+8 (3 u32LE)
            uint32_t flags = p >= 4 ? le32(d + p - 4) : 0;   // desen = siginfo konumu (off-by-4 düzeltildi)
            uint32_t siginfo = le32(d + p);
            uint32_t n1 = le32(d + p + 4), n2 = le32(d + p + 8), n3 = le32(d + p + 12);
            bool okNsis = (siginfo == 0xDEADBEEF || siginfo == 0xDEADBEED) &&
                          n1 == 0x6C6C754E && n2 == 0x74666F73 && n3 == 0x74736E49;
            if (okNsis) {
                res.ok = true;
                res.flags = flags;
                res.hdrLen = le32(d + p + 16);
                res.dataLen = le32(d + p + 20);
                res.detail = (flags & 1 ? "uninstall " : "") + std::string("firstheader");
                if (flags & 4) res.detail += " no-CRC";
                return true;
            }
        }
    }
    return false;
}

// ============================================================ InstallShield CAB
// twogood/unshield: "ISc(" @0
bool isc_detect(const uint8_t* d, size_t n, IscResult* r) {
    IscResult dummy; IscResult& res = r ? *r : dummy;
    res = IscResult{};
    if (n < 24 || memcmp(d, "ISc(", 4) != 0) return false;
    uint32_t version = le32(d + 4);
    int major;
    if ((version >> 24) == 1) major = int((version >> 12) & 0xF);
    else if ((version >> 24) == 2 || (version >> 24) == 4) major = int(version & 0xFFFF) / 100;
    else return false;
    res.major = major;
    uint32_t cdo = le32(d + 12);        // cab_descriptor_offset
    if (cdo + 0x2C < n) {
        uint32_t fc = le32(d + cdo + 0x28);   // file_count
        res.fileCount = fc;
    }
    res.detail = "InstallShield CAB v" + std::to_string(major) +
                 (major >= 17 ? " (UTF-16 dizgeler)" : "");
    res.ok = true;
    return true;
}

// ============================================================ MSI / CFB
// lessmsi: OLE bileşik belge + MSCF kabinleri
bool msi_cfb_detect(const uint8_t* d, size_t n, MsiResult* r) {
    MsiResult dummy; MsiResult& res = r ? *r : dummy;
    res = MsiResult{};
    static const uint8_t CFB[8] = {0xD0,0xCF,0x11,0xE0,0xA1,0xB1,0x1A,0xE1};
    if (n < 512 || memcmp(d, CFB, 8) != 0) return false;
    res.ok = true;
    uint16_t sectorShift = le16(d + 0x1E);
    uint32_t dirStart = le32(d + 0x30);
    (void)sectorShift; (void)dirStart;
    // MSCF kabinlerini akış olarak tara
    size_t mscf = 0;
    for (size_t p = 0; p + 4 <= n; ++p)
        if (memcmp(d + p, "MSCF", 4) == 0) ++mscf;
    res.cabs = mscf;
    res.detail = "OLE CFB (MSI)" + (mscf ? " + " + std::to_string(mscf) + " MSCF kabini" : "");
    return true;
}
bool mscf_detect(const uint8_t* d, size_t n, std::string* detail) {
    if (n < 40 || memcmp(d, "MSCF", 4) != 0) return false;
    if (detail) {
        uint32_t cbCab = le32(d + 8), coffFiles = le32(d + 16);
        uint16_t cF = le16(d + 0x1A), cFiles = le16(d + 0x1C);
        char buf[128];
        snprintf(buf, sizeof buf, "MS Cabinet: %u klasör, %u dosya, dizin@%u, boyut=%u",
                 cF, cFiles, coffFiles, cbCab);
        *detail = buf;
    }
    return true;
}

// jte/installscript-decompiler: aLuZ/pOdA/kUtZ/.obs/.ins + 0xF1 çözme
bool inx_detect(const uint8_t* d, size_t n, std::string* detail) {
    if (n < 16) return false;
    static const struct { const char* magic; const char* name; } TAB[] = {
        {"aLuZ", ".inx (InstallShield 6+)"}, {"pOdA", ".obl (kütüphane)"},
        {"kUtZ", ".dbg"}, {"\x48\x4F\xF3\xC9", ".obs"}, {"\xB8\xC9\x0C\x00", ".ins (IS5)"}};
    for (auto& e : TAB)
        if (memcmp(d, e.magic, 4) == 0) { if (detail) *detail = std::string("InstallScript ") + e.name; return true; }
    // 0xF1 anahtarıyla çöz ve aLuZ ara (format.rs:42-48)
    uint32_t seed = 0;
    for (size_t p = 0; p + 8 && p < 64 && p + 8 <= n; ++p) {
        // yalnız baştan: plain[i] = rotr8(enc[i]^0xF1,2) - ((i+seed)%0x47); seed+=chunk
        uint8_t t[8];
        uint32_t s = 0;
        bool found = false;
        for (size_t i = 0; i < 8 && p + i < n; ++i) {
            t[i] = uint8_t(gmc::rotr8(d[p+i] ^ 0xF1, 2) - ((i + s) % 0x47));
            if (i == 7) s += 8;
        }
        if (memcmp(t, "aLuZ", 4) == 0) found = true;
        if (found) { if (detail) *detail = "InstallScript .inx (0xF1 şifreli aLuZ)"; return true; }
        break; // yalnız ofset 0
    }
    return false;
}

// ============================================================ Oyun motorları
bool game_detect(const uint8_t* d, size_t n, GameResult* r) {
    GameResult dummy; GameResult& res = r ? *r : dummy;
    res = GameResult{};
    auto has = [&](const char* m, size_t off) { return n >= off + strlen(m) && memcmp(d + off, m, strlen(m)) == 0; };
    // Unreal .pak: footer son 44 bayt — magic 0x5A6F12E1 (u4pak.py:886)
    if (n >= 44) {
        uint32_t fm = le32(d + n - 44);
        if (fm == 0x5A6F12E1) {
            uint32_t ver = le32(d + n - 40);
            res.ok = true; res.family = "Unreal .pak";
            res.detail = "footer v" + std::to_string(ver) + (ver <= 7 ? " (şifresiz)" : " (kodlu indeks)");
            return true;
        }
        // Godot: GDPC @EOF-4 + u64 boyut @EOF-12 (godotdec Program.cs:32-42)
        if (le32(d + n - 4) == 0x43504447) {
            uint64_t sz = gmc::le64(d + n - 12);
            res.ok = true; res.family = "Godot PCK";
            res.detail = sz && sz <= n ? "gömülü exe (boyut=" + std::to_string(sz) + ")" : "bağımsız pak";
            return true;
        }
    }
    if (n >= 8 && le32(d) == 0x43504447) {   // GDPC @0 — bağımsız .pck
        res.ok = true; res.family = "Godot PCK";
        res.detail = "v" + std::to_string(le32(d + 4));
        return true;
    }
    if (has("UnityFS", 0)) {
        res.ok = true; res.family = "Unity bundle";
        uint32_t flags = le32(d + 12 + 4);   // size(8)+cB(4)+uB(4)+flags(4)@16
        const char* comp[] = {"yok","LZMA","LZ4","LZ4HC","LZHAM"};
        res.detail = std::string("UnityFS, blokBilgi=") + ((flags & 0x80) ? "sonda" : "başta") +
                     ", sıkıştırma=" + comp[flags & 0x3F & 3];
        return true;
    }
    if (has("UnityRaw", 0) || has("UnityWeb", 0)) { res.ok = true; res.family = "Unity bundle"; res.detail = "eski biçim (Raw/Web)"; return true; }
    if (has("UnityWebData", 0) || has("TuanjieWebData", 0)) { res.ok = true; res.family = "Unity WebData"; res.detail = "Tuanjie/Unity web verisi"; return true; }
    // VPK: 0x55AA1234 (Crowbar VpkFileData.vb:54)
    if (n >= 12 && le32(d) == 0x55AA1234) {
        res.ok = true; res.family = "Valve VPK";
        res.detail = "v" + std::to_string(le32(d + 4));
        return true;
    }
    if (n >= 12 && le32(d) == 0x33FF4132) { res.ok = true; res.family = "Valve FPX"; return true; }
    // IoStore utoc: 16 bayt magic (retoc lib.rs:1215)
    if (n >= 32 && memcmp(d, "-==--==--==--==", 15) == 0) {
        res.ok = true; res.family = "Unreal IoStore";
        res.detail = ".utoc v" + std::to_string(le32(d + 16));
        return true;
    }
    // IL2CPP: 0xFAB11BAF
    if (n >= 8 && le32(d) == 0xFAB11BAF) {
        int v = le32(d + 4);
        res.ok = true; res.family = "IL2CPP global-metadata";
        res.detail = "metadata v" + std::to_string(v) + " -> " + il2cpp_version_to_unity(v, d, n);
        return true;
    }
    // RenPy RPA
    for (size_t p = 0; p + 8 <= std::min(n, size_t(64)); ++p) {
        if (memcmp(d + p, "RPA-3.0", 7) == 0) { res.ok = true; res.family = "RenPy RPA"; res.detail = "RPA-3.0 (anahtar XOR'lu indeks)"; return true; }
        if (memcmp(d + p, "RPA-2.0", 7) == 0) { res.ok = true; res.family = "RenPy RPA"; res.detail = "RPA-2.0 (anahtarsız)"; return true; }
        if (memcmp(d + p, "RPA-4.0", 7) == 0) { res.ok = true; res.family = "RenPy RPA"; res.detail = "RPA-4.0"; return true; }
        if (memcmp(d + p, "ALT-1.0", 7) == 0) { res.ok = true; res.family = "RenPy RPA"; res.detail = "ALT-1.0 Çince mod (anahtar^0xDABE8DF0)"; return true; }
        if (memcmp(d + p, "ZiX-12B", 7) == 0) { res.ok = true; res.family = "RenPy RPA"; res.detail = "ZiX-12B (desteklenmez)"; return true; }
    }
    if (has("RENPY RPC2", 0)) { res.ok = true; res.family = "RenPy rpyc"; res.detail = "RPC2 slot-tablolu zlib pickle"; return true; }
    // GameMaker: FORM + GEN8
    if (n >= 16 && memcmp(d, "FORM", 4) == 0 && memcmp(d + 8, "GEN8", 4) == 0) {
        res.ok = true; res.family = "GameMaker data.win";
        res.detail = "GEN8 sürüm=" + std::to_string(d[8+8]);
        return true;
    }
    // Wwise
    if (has("BKHD", 0)) { res.ok = true; res.family = "Wwise .bnk"; res.detail = "sürüm=" + std::to_string(le32(d + 4)); return true; }
    // RGSSAD sürümleri (arc_unpacker)
    if (n >= 8 && memcmp(d, "RGSSAD\0", 7) == 0) {
        res.ok = true; res.family = "RPG Maker";
        res.detail = d[7] == 1 ? "XP (RGSSAD\0\x01)" : d[7] == 3 ? "VX/VXAce (RGSSAD\0\x03)" : "bilinmeyen";
        return true;
    }
    if (has("RGSS3A", 0)) { res.ok = true; res.family = "RPG Maker"; res.detail = "VXAce RGSS3A"; return true; }
    // Chrome pak
    if (n >= 16 && (le32(d) == 4 || le32(d) == 5)) {
        uint32_t v = le32(d);
        if (v == 4 && le32(d + 4) < 0x100000) { res.ok = true; res.family = "Chrome .pak"; res.detail = "v4"; return true; }
        if (v == 5 && le16(d + 8) < 0x8000)   { res.ok = true; res.family = "Chrome .pak"; res.detail = "v5"; return true; }
    }
    // Gust + VN magic'leri (gust_tools + arc_unpacker üst-20)
    static const struct { const char* m; const char* f; } VN[] = {
        {"G1TG","Gust .g1t"}, {"GMPK","Gust .gmpk"}, {"EARC","Gust Elixir"},
        {"PSB\0","M2 PSB"}, {"YPF\0","YU-RIS"}, {"YKC001","YKC"}, {"WIPF","WillPlus"},
        {"PBG3","Circus PBG3"}, {"PBG4","Circus PBG4"}, {"THA1","Touhou THA1"},
        {"ABMP7","AdvHD ABMP7"}, {"FJSYS","FJSYS"}, {"MajiroArcV","Majiro"},
        {"LPK1","LPK1"}, {"KCAP","Mio KCAP"}, {"cz10","CatSystem cz10"}, {"ar10","CatSystem ar10"},
        {"LEAFPACK","Leaf"}, {"YKG000","YKG"}, {"Entis","Entis EOR"}, {"TFPK","TFPK"}};
    for (auto& e : VN)
        if (n >= 8 && memcmp(d, e.m, strlen(e.m)) == 0) { res.ok = true; res.family = e.f; return true; }
    // Decima / PS5 PFS / DS BHD5
    if (n >= 4 && (le32(d) == 0x20304050 || le32(d) == 0x21304050)) { res.ok = true; res.family = "Decima .bin"; return true; }
    if (n >= 4 && le32(d) == 0x43534650) { res.ok = true; res.family = "PS5 PFS"; return true; }
    if (has("BHD5", 0)) { res.ok = true; res.family = "Dark Souls BHD5"; return true; }
    return false;
}

std::string il2cpp_version_to_unity(int v, const uint8_t* meta, size_t n) {
    // djkaty/Il2CppInspector UnityHeaders tablosu + Perfare v24.x ayrımı
    switch (v) {
        case 16: return "Unity 5.3.0-5.3.1";
        case 19: return "Unity 5.3.2+";
        case 20: return "Unity 5.3.3+";
        case 21: return "Unity 5.3.5-5.4.6";
        case 22: return "Unity 5.5.x";
        case 23: return "Unity 5.6.x";
        case 24: {
            if (meta && n >= 0x110 && le32(meta + 8) == 264) return "24.2 (2019.1+)";
            return "24.0-24.1 (2017.1-2018.2)";
        }
        case 27: return "2020.2+";
        case 29: return "2021.2+ (UE5 çağı)";
        case 31: return "2022+";
        default: return v > 24 && v < 27 ? "24.x" : v > 27 ? "yeni" : "eski";
    }
}

// ============================================================ Firmware
bool uimage_parse(const uint8_t* d, size_t n, std::string* detail) {
    if (n < 64) return false;
    uint32_t magic = be32(d);                 // BE 0x27051956
    if (magic != 0x27051956 && memcmp(d, "OKLI", 4) != 0) return false;
    uint32_t dataSize = be32(d + 12), loadAddr = be32(d + 16), entry = be32(d + 20);
    uint8_t os = d[24], cpu = d[25], img = d[26], comp = d[27];
    const char* cpus[] = {"?","?","ARM","?","?","MIPS32","?","?","?","?","?","?","?","?","?","?",
                          "?","?","?","?","?","?","?","ARM64","?","?","?","RISC-V"};
    const char* comps[] = {"yok","gzip","bzip2","lzma","lzo","lz4","zstd"};
    if (detail) {
        char buf[160];
        snprintf(buf, sizeof buf, "uImage: os=%u cpu=%s görüntü=%u sıkıştırma=%s boyut=%u yükleme=%08x giriş=%08x ad='%.24s'",
                 os, cpu < 28 ? cpus[cpu] : "?", img,
                 comp <= 6 ? comps[comp] : "?", dataSize, loadAddr, entry, (const char*)d + 32);
        *detail = buf;
    }
    return true;
}

bool avb_detect(const uint8_t* d, size_t n, std::string* detail) {
    // vbmeta "AVB0" @0 veya footer "AVBf" @son-64 (avb_footer.h:39-70)
    if (n >= 8 && memcmp(d, "AVB0", 4) == 0) {
        if (detail) *detail = "AVB vbmeta bloğu";
        return true;
    }
    if (n >= 64) {
        const uint8_t* f = d + n - 64;
        if (memcmp(f, "AVBf", 4) == 0) {
            uint64_t vbOff = gmc::le64(f + 20), vbSize = gmc::le64(f + 28);
            if (detail) {
                char buf[96];
                snprintf(buf, sizeof buf, "AVB footer: vbmeta@%llu +%llu bayt", (unsigned long long)vbOff, (unsigned long long)vbSize);
                *detail = buf;
            }
            return true;
        }
    }
    return false;
}

bool fw_detect(const uint8_t* d, size_t n, FwResult* r) {
    FwResult dummy; FwResult& res = r ? *r : dummy;
    res = FwResult{};
    if (n < 8) return false;
    // binwalk v3 signatures/common.rs üst magic tablosu — AÇIK UZUNLUKLU
    // (C-dizesi önde-NUL tuzağı: "\x00\x14..." strlen=0 olur, her dosyayı eşlerdi — düzeltildi)
    struct Fw { const char* name; const uint8_t* magic; size_t mlen; size_t off; };
    static const uint8_t M_hsqs[]={'h','s','q','s'}, M_sqsh[]={'s','q','s','h'},
        M_sqlz[]={'s','q','l','z'}, M_tqsh[]={'t','q','s','h'}, M_hsqt[]={'h','s','q','t'},
        M_shsq[]={'s','h','s','q'};
    static const uint8_t M_uimg[]={0x27,0x05,0x19,0x56}, M_okli[]={'O','K','L','I'},
        M_hdr0[]={'H','D','R','0'}, M_rom1fs[]={'-','r','o','m','1','f','s','-'},
        M_jffs2le[]={0x85,0x19,0x01,0xe0}, M_jffs2be[]={0x19,0x85,0xe0,0x01},
        M_cpio1[]={'0','7','0','7','0','1'}, M_cpio2[]={'0','7','0','7','0','2'},
        M_ubi[]={'U','B','I','#'}, M_ubifs[]={0x31,0x18,0x10,0x06},
        M_gz[]={0x1f,0x8b,0x08}, M_xz[]={0xfd,0x37,0x7a,0x58,0x5a,0x00},
        M_bz2[]={'B','Z','h'}, M_lz4[]={0x04,0x22,0x4d,0x18},
        M_zstd[]={0x28,0xb5,0x2f,0xfd},
        M_aboot[]={'A','N','D','R','O','I','D','!'},
        M_asparse[]={0x3a,0xff,0x26,0xed}, M_dtb[]={0xd0,0x0d,0xfe,0xed},
        M_chk[]={0x2a,0x23,0x24,0x5e},
        M_tplink[]={0x01,0x00,0x00,0x00,'T','P','-','L','I','N','K'},
        M_tplinkrtos[]={0x00,0x14,0x2f,0xc0},
        M_seama[]={0x5e,0xa3,0xa4,0x17}, M_tlv[]={0x64,0x80,0x19,0x40},
        M_dlke[]={'D','L','K','6','E'},
        M_packimg[]={'-','-','P','a','C','k','I','m','G','s','-','-'},
        M_cfe[]={'C','F','E','1','C','F','E','1'}, M_uboot[]={'U','-','B','o','o','t',' '},
        M_vxw[]={'W','I','N','D',' ','v','e','r','s','i','o','n',' '},
        M_qnx[]={0xeb,0x7e,0xff,0x00}, M_wince[]={0xb0,0x30,0x30,0x30,'N','F'},
        M_dahua[]={0x44,0x48,0x03,0x04}, M_encimg[]={'e','n','c','r','p','t','e','d','_','i','m','g'},
        M_shrs[]={'S','H','R','S'}, M_mh01[]={'M','H','0','1'},
        M_arcadyan[]={0x00,0xd5,0x08,0x00}, M_luks[]={'L','U','K','S',0xba,0xbe},
        M_mtk[]={'B','O','O','T','L','O','A','D','E','R','!'}, M_fnib[]={'F','N','I','B'},
        M_cramfs[]={'C','o','m','p','r','e','s','s','e','d',' ','R','O','M','F','S'},
        M_yaffs[]={0x03,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0xff,0xff},
        M_mn2[]={'$','M','N','2'}, M_cpd[]={'$','C','P','D'};
    static const Fw TAB[] = {
        {"SquashFS (LE)", M_hsqs, 4, 0}, {"SquashFS (BE)", M_sqsh, 4, 0},
        {"SquashFS sqlz", M_sqlz, 4, 0}, {"SquashFS tqsh", M_tqsh, 4, 0},
        {"SquashFS hsqt", M_hsqt, 4, 0}, {"SquashFS shsq", M_shsq, 4, 0},
        {"uImage", M_uimg, 4, 0}, {"uImage (OKLI)", M_okli, 4, 0},
        {"TRX (Broadcom)", M_hdr0, 4, 0}, {"romfs", M_rom1fs, 9, 0},
        {"JFFS2 (LE)", M_jffs2le, 4, 0}, {"JFFS2 (BE)", M_jffs2be, 4, 0},
        {"CPIO", M_cpio1, 6, 0}, {"CPIO (crc)", M_cpio2, 6, 0},
        {"UBI", M_ubi, 4, 0}, {"UBIFS süperblok", M_ubifs, 4, 0},
        {"gzip", M_gz, 3, 0}, {"XZ", M_xz, 6, 0},
        {"bzip2", M_bz2, 3, 0}, {"LZ4", M_lz4, 4, 0}, {"zstd", M_zstd, 4, 0},
        {"Android boot", M_aboot, 8, 0}, {"Android sparse", M_asparse, 4, 0},
        {"DTB (FDT)", M_dtb, 4, 0}, {"Netgear CHK", M_chk, 4, 0},
        {"TP-Link", M_tplink, 11, 0}, {"TP-Link RTOS", M_tplinkrtos, 4, 0},
        {"SEAMA", M_seama, 4, 0},
        {"D-Link TLV", M_tlv, 4, 0}, {"DLKE", M_dlke, 5, 0},
        {"PackIMG", M_packimg, 12, 0}, {"CFE önyükleyici", M_cfe, 8, 0},
        {"U-Boot", M_uboot, 7, 0}, {"VxWorks", M_vxw, 14, 0},
        {"QNX IFS", M_qnx, 4, 0}, {"WinCE NB0", M_wince, 6, 0},
        {"Dahua ZIP", M_dahua, 4, 0}, {"encrpted_img", M_encimg, 12, 0},
        {"SHRS (D-Link)", M_shrs, 4, 0}, {"MH01 (D-Link)", M_mh01, 4, 0},
        {"Arcadyan LZMA", M_arcadyan, 4, 0}, {"LUKS", M_luks, 6, 0},
        {"MediaTek", M_mtk, 11, 0}, {"zboot", M_fnib, 4, 0},
        {"CramFS imzası", M_cramfs, 16, 16}, {"YAFFS", M_yaffs, 10, 0},
        {"Intel ME $MN2", M_mn2, 4, 0}, {"Intel ME $CPD", M_cpd, 4, 0},
    };
    for (auto& e : TAB) {
        if (n >= e.off + e.mlen && memcmp(d + e.off, e.magic, e.mlen) == 0) {
            if (strcmp(e.name, "bzip2") == 0 && !(n > 4 && d[3] >= '1' && d[3] <= '9')) continue;
            if (strcmp(e.name, "U-Boot") == 0 && n > 20 &&
                memcmp(d, "\x7f""ELF", 4) == 0) continue;   // ELF içindeki dizge: atla
            res.ok = true; res.format = e.name;
            break;
        }
    }
    std::string det;
    if (!res.ok && uimage_parse(d, n, &det)) { res.ok = true; res.format = "uImage"; }
    if (res.ok && avb_detect(d, n, &det)) res.detail = det;
    // MBR/GPT — PE/ELF değilse (yürütülebilir değilse) ve bölüm tablosu makulsa
    if (!res.ok && n >= 512 && d[510] == 0x55 && d[511] == 0xAA &&
        memcmp(d, "\x7f""ELF", 4) != 0 && memcmp(d, "MZ", 2) != 0) {
        // en az bir geçerli bölüm girdisi (0x80/0x00 önyükleme bayrağı + tip)
        bool partOk = false;
        for (int i = 0; i < 4; ++i)
            if (d[0x1BE + i*16 + 4] != 0) { partOk = true; break; }
        if (partOk) {
            res.ok = true;
            res.format = (n >= 520 && memcmp(d + 512, "EFI PART", 8) == 0) ? "GPT disk" : "MBR disk";
        }
    }
    if (!res.ok && n >= 0x28 && le32(d + 0x24) == 0x016F2818 && memcmp(d, "\x7f""ELF", 4) != 0)
        { res.ok = true; res.format = "Linux zImage (ARM)"; }
    if (!res.ok && n >= 16 && gmc::le64(d) == 0 && memcmp(d + 8, "ARM", 3) == 0 && d[11] == 'd')
        { res.ok = true; res.format = "ARM64 Image"; }
    if (res.ok && res.format == "uImage") uimage_parse(d, n, &res.detail);
    else if (res.ok && res.detail.empty()) res.detail = "magic eşleşmesi";
    return res.ok;
}

// D-Link SHRS (nmatt0/moria scheme.cpp — sabit AES-128 anahtarı)
bool dlink_shrs_decrypt(const uint8_t* d, size_t n, Bytes& out, std::string* detail) {
    if (n < 0x700 || memcmp(d, "SHRS", 4) != 0) return false;
    static const uint8_t KEY[16] = {0xC0,0x5F,0xBF,0x19,0x36,0xC9,0x94,0x29,
                                    0xCE,0x2A,0x07,0x81,0xF0,0x8D,0x6A,0xD8};
    uint32_t size = be32(d + 8);
    gmc::Aes aes; aes.init(Bytes(KEY, KEY + 16));
    Bytes pt = aes.decrypt_cbc(Bytes(d + 0x6DC, d + 0x6DC + std::min<size_t>(size, n - 0x6DC)), d + 0x0C);
    if (pt.size() >= 4 && be32(pt.data()) == 0x27051956) {
        out = std::move(pt);
        if (detail) *detail = "D-Link SHRS -> uImage (doğrulandı)";
        return true;
    }
    if (detail) *detail = "D-Link SHRS çözüldü ama uImage doğrulaması başarısız";
    return false;
}

// D-Link encrpted_img (AES-256-CBC sabit anahtar/IV)
bool dlink_encimg_decrypt(const uint8_t* d, size_t n, Bytes& out, std::string* detail) {
    if (n < 32 || memcmp(d, "encrpted_img", 12) != 0) return false;
    static const uint8_t KEY[32] = {0x68,0x65,0x39,0x2d,0x34,0x2b,0x4d,0x21,0x29,0x64,0x36,0x3d,
                                    0x6d,0x7e,0x77,0x65,0x31,0x2c,0x71,0x32,0x61,0x33,0x64,0x31,
                                    0x6e,0x26,0x32,0x2a,0x5a,0x5e,0x25,0x38};
    static const uint8_t IV[16]  = {0x4a,0x25,0x31,0x69,0x51,0x6c,0x38,0x24,
                                    0x3d,0x6c,0x6d,0x2d,0x3b,0x38,0x41,0x45};
    gmc::Aes aes; aes.init(Bytes(KEY, KEY + 32));
    Bytes pt = aes.decrypt_cbc(Bytes(d + 16, d + n), IV);
    // 128 KiB bloklar; doğrulama: UBI
    if (pt.size() >= 3 && memcmp(pt.data(), "UBI", 3) == 0) {
        out = std::move(pt);
        if (detail) *detail = "D-Link encrpted_img -> UBI (doğrulandı)";
        return true;
    }
    if (detail) *detail = "blok çözüldü; UBI doğrulaması başarısız";
    return false;
}

// ============================================================ Android DEX/APK
// frida-dexdump agent.js:340-470 — magic taraması + map_list doğrulama
bool dex_carve(const uint8_t* d, size_t n, std::vector<DexHit>& hits, bool deep) {
    hits.clear();
    auto validate = [&](size_t off, size_t& realSize, bool& mapValid, std::string& note) -> bool {
        if (off + 0x70 > n) return false;
        const uint8_t* D = d + off;
        if (memcmp(D, "dex\n", 4) != 0) return false;
        uint8_t v = D[4];
        if (v < '0' || v > '9') return false;
        uint32_t fileSize = le32(D + 0x20);
        uint32_t mapOff = le32(D + 0x34);
        if (mapOff >= 8 && mapOff + 4 <= n - off) {
            uint32_t cnt = le32(D + mapOff);
            if (cnt >= 2 && cnt <= 50) {
                // TYPE_MAP_LIST(0x1000) girdisi
                for (uint32_t i = 0; i < cnt && mapOff + 4 + i * 12 + 12 <= n - off; ++i) {
                    // map_list girdisi: u16 tip @+0 · u16 kullanilmayan @+2 · u32 boyut @+4 · u32 ofset @+8
                    uint16_t ty = le16(D + mapOff + 4 + i * 12);
                    uint32_t o = le32(D + mapOff + 4 + i * 12 + 8);
                    if (ty == 0x1000 && o == mapOff) {
                        realSize = mapOff + 4 + uint64_t(cnt) * 12;
                        mapValid = true;
                        note = "map_list geçerli";
                        return true;
                    }
                }
            }
        }
        realSize = fileSize ? fileSize : 0;
        mapValid = false;
        note = "file_size tabanlı (map doğrulanamadı)";
        return true;
    };
    for (size_t p = 0; p + 0x70 <= n; ++p) {
        if (memcmp(d + p, "dex\n0", 5) == 0) {
            DexHit h; h.off = p;
            if (validate(p, h.size, h.mapValid, h.note)) hits.push_back(h);
        }
    }
    if (deep) {
        // silinmiş magic: "70 00 00 00" @-0x3C (header_size alanı)
        for (size_t p = 0x3C + 1; p + 0x40 <= n; ++p) {
            if (le32(d + p) == 0x70) {
                size_t off = p - 0x3C;
                if (off + 0x44 <= n) {
                    uint32_t ids[5] = { le32(d + off + 0x3C), le32(d + off + 0x44), le32(d + off + 0x4C),
                                        le32(d + off + 0x54), le32(d + off + 0x5C) };
                    bool ok = true;
                    for (uint32_t x : ids) if (x < 0x70 || x >= n - off) { ok = false; break; }
                    if (ok) { DexHit h; h.off = off; h.note = "derin: silinmiş magic (header_size kalıbı)"; hits.push_back(h); }
                }
            }
        }
    }
    return !hits.empty();
}

bool dex_repair(Bytes& dex) {
    if (dex.size() < 0x70 || memcmp(dex.data(), "dex\n", 4) != 0) return false;
    uint32_t mapOff = le32(dex.data() + 0x34);
    if (mapOff + 4 > dex.size()) return false;
    uint32_t cnt = le32(dex.data() + mapOff);
    if (cnt == 0 || cnt > 0x10000 || mapOff + 4 + uint64_t(cnt) * 12 > dex.size()) return false;
    uint32_t newSize = uint32_t(mapOff + 4 + uint64_t(cnt) * 12);
    if (newSize <= dex.size()) dex.resize(newSize);
    // dosya boyutu
    dex[0x20] = newSize & 0xFF; dex[0x21] = (newSize>>8)&0xFF; dex[0x22] = (newSize>>16)&0xFF; dex[0x23] = (newSize>>24)&0xFF;
    // SHA1 imza [0x0C:0x20] = sha1(veri[0x20:])
    Bytes sig = gmc::sha1(Bytes(dex.begin() + 0x20, dex.end()));
    memcpy(dex.data() + 0x0C, sig.data(), 20);
    // adler32 sağlama [0x08] = adler32([0x0C:])
    uint32_t ad = gmc::adler32(dex.data() + 0x0C, dex.size() - 0x0C);
    dex[0x08] = ad & 0xFF; dex[0x09] = (ad>>8)&0xFF; dex[0x0A] = (ad>>16)&0xFF; dex[0x0B] = (ad>>24)&0xFF;
    return true;
}

// jadx JadxZipParser: EOCD geriye tarama + CD yürüyüşü
bool zip_parse(const uint8_t* d, size_t n, std::vector<ZipEntry>& out, std::string* detail) {
    out.clear();
    if (n < 22) return false;
    // EOCD: sondan 22 + yorum (<=0xFFFF)
    size_t eocd = SIZE_MAX;
    size_t lo = n >= 22 + 0xFFFF ? n - 22 - 0xFFFF : 0;
    for (size_t p = n - 22 + 1; p-- > lo; ) {
        if (le32(d + p) == 0x06054B50) {
            uint16_t cmtLen = le16(d + p + 20);
            if (p + 22 + cmtLen == n) { eocd = p; break; }
        }
    }
    if (eocd == SIZE_MAX) { if (detail) *detail = "EOCD bulunamadı"; return false; }
    if (le16(d + eocd + 4) == 0xFFFF) { if (detail) *detail = "Zip64 (reddedildi)"; return false; }
    uint16_t count = le16(d + eocd + 10);
    uint32_t cdOff = le32(d + eocd + 16);
    if (cdOff + 46 > n) { if (detail) *detail = "CD taşması"; return false; }
    const uint8_t* q = d + cdOff;
    for (uint16_t i = 0; i < count && q + 46 <= d + n; ++i) {
        if (le32(q) != 0x02014B50) break;
        ZipEntry e;
        e.method = le16(q + 10);
        e.compSize = le32(q + 20);
        e.uncompSize = le32(q + 24);
        uint16_t nameLen = le16(q + 28), extraLen = le16(q + 30), cmtLen = le16(q + 32);
        e.lfhOff = le32(q + 42);
        e.name.assign((const char*)q + 46, nameLen);
        out.push_back(std::move(e));
        q += 46 + nameLen + extraLen + cmtLen;
    }
    if (detail) {
        char buf[96]; snprintf(buf, sizeof buf, "%zu girdi, CD@%u", out.size(), cdOff);
        *detail = buf;
    }
    return !out.empty();
}

// APK imza bloğu (autozw/DexProtectorTool engine.py semantiği)
bool apk_sigblock(const uint8_t* d, size_t n, std::string* detail) {
    // terminal EOCD bul
    size_t eocd = SIZE_MAX;
    for (size_t p = n - 22 + 1; p-- > (n >= 22 + 0xFFFF ? n - 22 - 0xFFFF : 0); )
        if (le32(d + p) == 0x06054B50 && p + 22 + le16(d + p + 20) == n) { eocd = p; break; }
    if (eocd == SIZE_MAX) return false;
    uint32_t cdOff = le32(d + eocd + 16);
    if (cdOff < 24 || cdOff > n) return false;
    if (memcmp(d + cdOff - 16, "APK Sig Block 42", 16) != 0) return false;
    uint64_t size = gmc::le64(d + cdOff - 24);
    if (cdOff < size + 8 || gmc::le64(d + cdOff - size - 8) != size) return false;
    // ID dizili çiftleri
    std::string vers;
    const uint8_t* p = d + cdOff - size;
    const uint8_t* pend = d + cdOff - 24;
    while (p + 12 <= pend) {
        uint64_t len = gmc::le64(p);
        if (len < 4 || p + 8 + len > pend) break;
        uint32_t id = le32(p + 8);
        if (id == 0x7109871a) vers += "v2 ";
        if (id == 0xf05368c0) vers += "v3 ";
        p += 8 + len;
    }
    if (detail) *detail = "APK Signing Block: " + (vers.empty() ? "bilinmeyen düzen" : vers);
    return true;
}

// Android paketleyici saplama sınıfları (dumpDex PackerInfo.java:38-54 + TUnpacker)
std::string android_packer_from_dex(const uint8_t* dex, size_t n) {
    if (n < 0x70) return "";
    static const struct { const char* sig; const char* name; } TAB[] = {
        {"com.stub.StubApp", "360 Jiagu"},
        {"s.h.e.l.l.S", "Ijiami"},
        {"com.secneo.apkwrapper.ApplicationWrapper", "Bangcle/SecNeo"},
        {"com.tencent.StubShell.TxAppEntry", "Tencent Legu"},
        {"com.tencent.StubShell", "Tencent Legu"},
        {"com.baidu.protect.StubApplication", "Baidu"},
    };
    for (auto& e : TAB)
        for (size_t p = 0; p + strlen(e.sig) <= n; ++p)
            if (memcmp(dex + p, e.sig, strlen(e.sig)) == 0) return e.name;
    return "";
}

// ============================================================ wxapkg PC şifre çözme
bool wxapkg_pc_decrypt(const uint8_t* d, size_t n, const std::string& wxid,
                       WxaDecryptResult* r) {
    WxaDecryptResult dummy; WxaDecryptResult& res = r ? *r : dummy;
    res = WxaDecryptResult{};
    if (n < 0x500 || memcmp(d, "V1MMWX", 6) != 0) { res.error = "V1MMWX başlığı yok"; return false; }
    // PBKDF2-HMAC-SHA1(wxid, "saltiest", 1000, 32) (KillWxapkg decrypt.go:16-20)
    Bytes salt{'s','a','l','t','i','e','s','t'};
    Bytes key = gmc::pbkdf2_sha1(Bytes(wxid.begin(), wxid.end()), salt, 1000, 32);
    // AES-256-CBC: şifreli bölge [6:1030), IV "the iv: 16 bytes", ilk 1023 bayt
    static const uint8_t IV[16] = {'t','h','e',' ','i','v',':',' ','1','6',' ','b','y','t','e','s'};
    gmc::Aes aes; aes.init(key);
    Bytes ct(d + 6, d + std::min<size_t>(1030, n));
    if (ct.size() < 1024) { res.error = "şifreli bölge kısa"; return false; }
    Bytes pt = aes.decrypt_cbc(ct, IV);
    pt.resize(1023);
    // kuyruk XOR: wxid[len-2] (öntanımlı 0x66)
    uint8_t xk = 0x66;
    if (wxid.size() >= 2) xk = uint8_t(wxid[wxid.size() - 2]);
    res.plain = pt;
    res.plain.insert(res.plain.end(), d + 1030, d + n);
    for (size_t i = 1023; i < res.plain.size(); ++i) res.plain[i] ^= xk;
    // doğrulama: 0xBE @0 ve 0xED @13
    if (res.plain.size() >= 14 && res.plain[0] == 0xBE && res.plain[13] == 0xED) {
        res.ok = true; res.wxid = wxid;
        return true;
    }
    res.error = "çözme doğrulanamadı (yanlış wxid?)";
    return false;
}

// ============================================================ XPACK (eschweiler statik)
bool xpack_unpack(const uint8_t* d, size_t n, XpackResult* r) {
    XpackResult dummy; XpackResult& res = r ? *r : dummy;
    res = XpackResult{};
    // XPXAXCXK magic diferansiyeli (ChunkAssembler)
    if (n < 16) { res.error = "kısa"; return false; }
    bool magic = d[0]-d[1]=='X'-'P' && d[2]-d[3]=='A'-'X' && d[4]-d[5]=='C'-'X' && d[6]-d[7]=='K'-'P';
    // parça başlığı da XPXAXCXK olabildiğinden her iki biçimi de dene
    if (!magic) {
        // parçalı: ilk 8 bayt parça tanımı; aşama-2 magic diferansiyel kontrolü
        magic = n > 24 && d[8]-d[9]=='X'-'P';
    }
    if (!magic) { res.error = "XPXAXCXK bulunamadı"; return false; }
    // aşama 2b: (b^xor)-offset — xor kaba kuvvet, magic diferansiyeliyle
    // (tam 7 aşamalı zincir: CryptAnalyzer + Base64 + aPLib — kısmi statik yol)
    for (int xorv = 0; xorv < 256; ++xorv) {
        std::string t;
        for (size_t i = 0; i < 8 && i < n; ++i) t.push_back(char((d[i] ^ xorv)));
        if (t == "XPXAXCXK") {
            res.ok = true;
            res.detail = "aşama-2b şifresi çözüldü (xor=" + std::to_string(xorv) + "); tam açma için 7 aşamalı zincir gerekli";
            Bytes out;
            // ofset = (data[0]^xor)-'X'
            if (n > 12) {
                int off = ((d[8] ^ xorv) - 'X') & 0xFF;
                (void)off;
            }
            return true;
        }
    }
    res.error = "aşama-2b xor'u bulunamadı";
    return false;
}

// ============================================================ repkg (Wallpaper Engine)
bool repkg_detect(const uint8_t* d, size_t n, RepkgResult* r) {
    RepkgResult dummy; RepkgResult& res = r ? *r : dummy;
    res = RepkgResult{};
    // PKG: [i32-uzunluk magic <=32][i32 sayı] + girdiler; TEX: TEXV0005 + TEXI0001
    for (size_t p = 0; p + 16 <= n; ++p) {
        if (memcmp(d + p, "TEXV0005", 8) == 0 && memcmp(d + p + 9, "TEXI0001", 8) == 0) {
            res.ok = true; res.detail = "Wallpaper Engine TEX dokusu";
            if (n >= p + 24) {
                int flags = le32(d + p + 17 + 4);
                if (flags & 4) res.detail += " [GIF]";
                if (flags & 32) res.detail += " [video dokusu]";
            }
            return true;
        }
    }
    return false;
}

// ============================================================ VMP statik
// notsnakesilent/VMPStatic main.go:524-546 EP imza tablosu
std::string vmp_ep_version(const uint8_t* ep, size_t n) {
    auto m = [&](const uint8_t* pat, const char* mask, size_t plen) -> bool {
        // mask: 'x' eşleşme, '?' joker — önek taraması değil, ilk baytlardan itibaren
        if (n < plen) return false;
        for (size_t i = 0; i < plen; ++i)
            if (mask[i] == 'x' && ep[i] != pat[i]) return false;
        return true;
    };
    static const uint8_t P1[] = {0x68,0,0,0,0, 0xE9}; if (m(P1, "x????x", 6)) return "1.60-2.05";
    static const uint8_t P206[] = {0x54, 0xC7, 0x04, 0x24, 0,0,0,0, 0x9C, 0x60, 0xC7, 0x44, 0x24};
    if (m(P206, "xxxx????xxxx", 13)) return "2.06";
    static const uint8_t P207[] = {0xE8, 0,0,0,0, 0xE9, 0,0,0,0, 0x88, 0x04, 0x24, 0x88, 0x1C, 0x24};
    if (m(P207, "x????x????xxxxxx", 16)) return "2.07";
    static const uint8_t P30[] = {0x68,0,0,0,0, 0xE8,0,0,0,0, 0x41,0x57,0x41,0x50,0x44,0x8A,0xC3,0x50,0x41,0x0F,0x96,0xC0,0x57,0x41,0x51,0x48,0xC7,0xC7};
    if (m(P30, "x????x????xxxxxxxxxxxxxxxxxxxx", 28)) return "3.0X";
    static const uint8_t P212a[] = {0x9C, 0xE8};
    if (m(P212a, "xx", 2)) {
        static const uint8_t P212[] = {0x9C,0x9C, 0xC7,0x44,0x24};
        if (m(P212, "xxxxx", 5)) return "2.12-2.13";
        return "2.X";
    }
    if (n >= 2 && ep[0] == 0x9C && (ep[1] == 0xE9 || ep[1] == 0xFF)) return "2.X";
    return "";
}

// VMP3 filigranı (DNLINYJ/DetectVMP3 Main.py:14 — joker hex)
bool vmp3_watermark(const uint8_t* d, size_t n) {
    static const char* WM = "50F01FFDFD8??7926???B4??C2???07?4?????C?C??F?D2?6??19CBF0?9912?717??3635CA8A?7?0???F?C?D7D7??9E5?1?84E4???24??D45?5?C?04B9E?D?2?15?89??6?784?????D9??1?1?E??03?????446?6???3EC941E?6A??4?5????????8?C??8???2???0C8EB?C1?D?4?";
    // derle: her hex karakter çifti bayt, '?' joker
    uint8_t pat[256]; uint8_t msk[256]; size_t plen = 0;
    for (size_t i = 0; WM[i] && WM[i+1] && plen < 256; i += 2) {
        if (WM[i] == '?') { pat[plen] = 0; msk[plen] = 0; ++plen; }
        else {
            pat[plen] = uint8_t(strtol((std::string() + WM[i] + WM[i+1]).c_str(), nullptr, 16));
            msk[plen] = 0xFF; ++plen;
        }
    }
    for (size_t p = 0; p + plen <= n; ++p) {
        bool ok = true;
        for (size_t i = 0; i < plen; ++i)
            if (msk[i] && (d[p+i] & msk[i]) != pat[i]) { ok = false; break; }
        if (ok) return true;
    }
    return false;
}

// PACKER_INFO statik açma (VMPStatic main.go:1041-1230 + YuroGod)
bool vmp_packer_info_unpack(const uint8_t* d, size_t n, VmpStaticResult* r) {
    VmpStaticResult dummy; VmpStaticResult& res = r ? *r : dummy;
    res = VmpStaticResult{};
    if (n < 0x100) { res.error = "kısa"; return false; }
    // LZMA props: 5D 00 00 00 04 (öntanımlı) veya 5D 00 00 00 01 (3.9.5)
    // tablo kalıbı: FF FF FF FF FF FF FF FF <dst_rva>
    struct Entry { uint32_t src, dst; };
    std::vector<Entry> entries;
    for (size_t p = 8; p + 8 <= n; ++p) {
        if (le32(d+p) == 0xFFFFFFFF && le32(d+p+4) == 0xFFFFFFFF && p + 16 <= n) {
            uint32_t dst = le32(d + p + 8);
            if (dst >= 0x1000 && dst < 0x10000000) {
                // girdi dizisi: geriye doğru {src, dst} çiftleri
                uint32_t src = 0;
                if (p >= 4) src = le32(d + p - 4);
                entries.push_back({src, dst});
                if (entries.size() > 64) break;
            }
        }
    }
    if (entries.empty()) { res.error = "PACKER_INFO tablosu bulunamadı"; return false; }
    res.detail = "PACKER_INFO: " + std::to_string(entries.size()) + " girdi";
    // LZMA props konumları: tabloyu izleyen 5 baytlık bloklar
    // (tam geri kazanım: LZMA akışını 13 baytlık başlıkla çöz + PE'yi yeniden kur)
    // statik motorumuz: en iyi aday 5D 00 00 00 0x bloğunu bul
    for (size_t p = 0; p + 5 <= n; ++p) {
        if (d[p] == 0x5D && d[p+1] == 0 && d[p+2] == 0 && d[p+3] == 0 && d[p+4] <= 0x04) {
            res.detail += "; LZMA props adayı @" + std::to_string(p);
            break;
        }
    }
    res.version = "VMP 2.x-3.x";
    // not: tam PE yeniden kurulum LZMA çözümü gerektirir — lzma1_decode mevcut
    // (up_algo.hpp); büyük boyutlu deneme: bilinmeyen boyut = allowEndMark
    res.ok = true;
    return true;
}

// ============================================================ Themida merdiveni
std::string themida_version_ladder(const uint8_t* d, size_t n, size_t numSections,
                                   size_t importedDllCount, size_t importedFuncCount) {
    // guoxing2024/magicmida-rs version/mod.rs:95-140 (86 örnek ölçümli)
    for (size_t p = 0; p + 16 <= n; ++p)
        if (memcmp(d + p, "Themida ", 8) == 0) return "Themida Ancient (bölüm \"Themida \")";
    // V1: tam 2 DLL {kernel32, comctl32}, <=4 işlev
    if (importedDllCount == 2 && importedFuncCount <= 4) {
        // kernel32 + comctl32 kontrolü kabloyla yapılamaz — Caller sağlamalı
        return "Themida V1 (2 DLL / <=4 işlev)";
    }
    if (importedDllCount == 1 && importedFuncCount <= 2)
        return "Themida V2 SecureEngine (1 DLL / <=2 işlev)";
    // V3: bölümler
    static const char* v3secs[] = {".themida", ".winlice", ".boot", ".vlizer"};
    for (const char* s : v3secs)
        for (size_t p = 0; p + strlen(s) <= n && p < 0x400; ++p)
            if (memcmp(d + p, s, strlen(s)) == 0)
                return std::string("Themida/WinLicense V3 (bölüm ") + s + ")";
    (void)numSections;
    return "";
}

// Oreans makine kimlikleri (Dy-Baby/67-6f-64 — TIGER/FISH/RISC/CISC)
bool oreans_machine_id(const uint8_t* d, size_t n, std::string* out) {
    if (n < 4) return false;
    uint32_t id = le32(d);
    struct { uint32_t id; const char* name; } TAB[] = {
        {0x3E34470A, "TIGER32 Black"}, {0x3E344705, "TIGER32 Red"}, {0x3E344701, "TIGER32 White"},
        {0x92858B0A, "FISH32 Black"}, {0x92858B05, "FISH32 Red"}, {0x92858B01, "FISH32 White"},
        {0x00000200, "RISC32"}, {0x00000100, "CISC32"},
    };
    for (auto& e : TAB)
        if (id == e.id) { if (out) *out = e.name; return true; }
    return false;
}

}}} // namespace
