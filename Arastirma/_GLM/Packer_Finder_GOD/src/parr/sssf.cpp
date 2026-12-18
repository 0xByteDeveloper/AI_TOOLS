// ============================================================================
// PackerFinderGOD v1.1.0 — parr/sssf.cpp  [PARITY RESTORATION — motor 6/13]
// SSS FORMAT/KURULUM motoru: Inno@0x30 / NSIS / InstallShield ISc() / MSI-OLE
// / WinRAR-7z SFX, PyInstaller MEI + py2exe + PyArmor + Nuitka, AutoIt A3X,
// anti-analizi yapısal işaretleri (0xDEADC0DE, ThreadHideFromDebugger),
// ZIP/APK/JAR katmanı (bağımlılıksız ZIP yürüyüşü + DEX doğrulama),
// bağımsız biçimler (PYC/ASAR/JSC/Hermes HBC/WXAPKG/Unity/RGSSAD/GDPC/RPA),
// firmware magic külliyatı (binwalk v3), Electron, Mach-O UPX,
// betik-obfuscator (de4js/synchrony/webcrack/JSFuck). 
// (DEV_PLUS sss_engine.cpp format katmanının birebir portu.)
#include "sss_core.hpp"
#include <cstdio>
#include <cstring>

namespace parr {
namespace sss {

// (DotNetSig yapısı sss.cpp'te tanımlı; JVM imzaları aynı yapıyı kullanır)
struct DotNetSig { const char* needle; const char* name; const char* cat; const char* src; int conf; bool utf16; };

struct AndroidSoRule { const char* so; const char* packer; const char* cn; int conf; const char* src; };
static const AndroidSoRule kAndroidSo[] = {
    {"libjiagu",            "360 Jiagu (Qihoo)",        "360加固",    95, "DragonJAR/Fortinet"},
    {"libsecexe",           "Bangcle",                  "梆梆加固",   95, "Fortinet AndroidPackers"},
    {"libsecmain",          "Bangcle",                  "梆梆加固",   95, "Fortinet AndroidPackers"},
    {"libRSProtect",        "Ijiami",                   "爱加密",      90, "Ijiami ekosistem literatürü"},
    {"libexecmain",         "Ijiami",                   "爱加密",      90, "Ijiami ekosistem literatürü"},
    {"libshella",           "Tencent Legu",             "腾讯乐固",   95, "romainthomas Legu analizi"},
    {"libtup",              "Tencent Legu",             "腾讯乐固",   85, "Legu/LeguRT çıktı yapısı"},
    {"libtprt",             "Tencent Legu (TP RT)",     "腾讯乐固",   85, "Legu tprt modülü"},
    {"libexec",             "Tencent Legu",             "腾讯乐固",   65, "legu yükleme zinciri"},
    {"libmix",              "Tencent Legu",             "腾讯乐固",   65, "legu karıştırıcı"},
    {"libmobisec",          "Tencent mobisec",          "腾讯(旧)",   95, "DexHunter dexname libmobisecy1.zip"},
    {"libbaiduprotect",     "Baidu Protect",            "百度加固",   95, "DragonJAR tablo"},
    {"libnesec",            "NetEase Yidun",            "网易易盾",   95, "Yidun ekosistem literatürü"},
    {"libDexHelper",        "Dingxiang",                "顶象",       95, "Dingxiang DexHelper"},
    {"libegis",             "PayEgis (Tongfudun)",      "通付盾",     80, "egis ekosistem literatürü"},
    {"libnqshield",         "NQ Mobile Shield",         "网秦",       80, "NQ Shield"},
    {"libNPHandler",        "NQ Mobile Shield",         "网秦",       80, "NQ Shield"},
    {"libfish",             "Nagain",                   "娜迦",       75, "Nagain fish serisi"},
    {"libchaosvmp",         "Nagine ChaosVM",           "娜迦VMP",    80, "ChaosVM"},
    {"libddog",             "Nagain",                   "娜迦",       75, "Nagain ddog/fdog serisi"},
    {"libfdog",             "Nagain",                   "娜迦",       75, "Nagain ddog/fdog serisi"},
    {"libtosprotection",    "Tencent TOS",              "腾讯御安全", 70, "TOS Protection"},
    {"libpreverify",        "加固兼容层 (çoklu marka)",   "",           40, "Jiagu/Bangcle ortak DLL"},
};

// ---------------------------------------------------------------------------
// PYC magic tablosu [PYC] — Kaynak: zrax/pycdc pyc_module.h:7-41 (verbatim)
//   pyc ilk 4 baytı LE uint32; düzen = <2-bayt magic> 0D 0A (+1 unicode kuralı)
// ---------------------------------------------------------------------------
struct PycMagic { uint32_t magic; const char* ver; };
static const PycMagic kPycMagics[] = {
    {0x00999902, "1.0"}, {0x00999903, "1.1/1.2"}, {0x0A0D2E89, "1.3"}, {0x0A0D1704, "1.4"},
    {0x0A0D4E99, "1.5"}, {0x0A0DC4FC, "1.6"}, {0x0A0DC687, "2.0"}, {0x0A0DEB2A, "2.1"},
    {0x0A0DED2D, "2.2"}, {0x0A0DF23B, "2.3"}, {0x0A0DF26D, "2.4"}, {0x0A0DF2B3, "2.5"},
    {0x0A0DF2D1, "2.6"}, {0x0A0DF303, "2.7"},
    {0x0A0D0C3A, "3.0"}, {0x0A0D0C4E, "3.1"}, {0x0A0D0C6C, "3.2"}, {0x0A0D0C9E, "3.3"},
    {0x0A0D0CEE, "3.4"}, {0x0A0D0D16, "3.5"}, {0x0A0D0D17, "3.5.3"}, {0x0A0D0D33, "3.6"},
    {0x0A0D0D42, "3.7"}, {0x0A0D0D55, "3.8"}, {0x0A0D0D61, "3.9"}, {0x0A0D0D6F, "3.10"},
    {0x0A0D0DA7, "3.11"}, {0x0A0D0DCB, "3.12"}, {0x0A0D0DF3, "3.13"},
};

// ---------------------------------------------------------------------------
// Hermes HBC sürüm haritası [ASR] — Kaynak: P1sec/hermes-dec
//   utils/original_hermes_bytecode_c_src/BytecodeVersion-*.h + hbc_bytecode_parser.py
// ---------------------------------------------------------------------------
struct HermesVer { uint32_t v; const char* rel; };
static const HermesVer kHermesVers[] = {
    {51, "0.0.1"}, {58, "0.0.3"}, {59, "0.1.0"}, {61, "v61"}, {62, "0.2.1"},
    {68, "v68"}, {69, "v69"}, {70, "v70"}, {72, "v72"}, {73, "v73"}, {76, "0.7.0"},
    {80, "v80"}, {81, "v81"}, {82, "v82"}, {83, "0.8.0"}, {84, "0.8.1/0.9.0/0.11.0"},
    {85, "v85"}, {86, "v86"}, {87, "v87"}, {89, "0.12.0"}, {90, "v90"}, {92, "v92"},
    {93, "v93"}, {94, "v94"}, {95, "v95"}, {96, "v96"}, {97, "v97"}, {98, "v98"}, {99, "latest"},
};

// ---------------------------------------------------------------------------
// Java CLASS major sürüm tablosu [JVM] — Kaynak: Krakatau assemble varsayılanları
//   + JVM belgesi (major = 44 + sürüm)
// ---------------------------------------------------------------------------
static int javaMajorToYear(uint16_t major) {
    if (major <= 45) return 1;  // 45 = Java 1.1
    if (major >= 66) return major - 44;   // 66 = Java 22 ...
    return major - 44;                    // 46→1.2 ... 65→21
}

// ---------------------------------------------------------------------------
// Firmware/IoT magic külliyatı [IOT] — Kaynak: ReFirmLabs/binwalk v3
//   src/magic.rs + src/signatures/*.rs (her giriş kaynak dosya: satır ile)
// ---------------------------------------------------------------------------
struct FwMagic { const char* hex; size_t at; const char* name; const char* src; bool shortOnly; };
static const FwMagic kFwMagics[] = {
    {"48 44 52 30", 0, "TRX (Broadcom firmware)", "binwalk trx.rs:10", false},
    {"27 05 19 56", 0, "U-Boot uImage", "binwalk uimage.rs:15", false},
    {"4F 4B 4C 49", 0, "U-Boot OKLI image", "binwalk uimage.rs:17", false},
    {"73 71 73 68", 0, "SquashFS (LE)", "binwalk squashfs.rs:15", false},
    {"68 73 71 73", 0, "SquashFS (BE)", "binwalk squashfs.rs:16", false},
    {"73 71 6C 7A", 0, "SquashFS (sqlz)", "binwalk squashfs.rs:17", false},
    {"71 73 68 73", 0, "SquashFS (qshs)", "binwalk squashfs.rs:18", false},
    {"74 71 73 68", 0, "SquashFS (tqsh)", "binwalk squashfs.rs:19", false},
    {"68 73 71 74", 0, "SquashFS (hsqt)", "binwalk squashfs.rs:20", false},
    {"73 68 73 71", 0, "SquashFS (shsq)", "binwalk squashfs.rs:21", false},
    {"43 6F 6D 70 72 65 73 73 65 64 20 52 4F 4D 46 53", 16, "CramFS", "binwalk cramfs.rs:12", false},
    {"19 85 E0 01", 0, "JFFS2 (BE)", "binwalk jffs2.rs:16", false},
    {"19 85 E0 02", 0, "JFFS2 (BE v2)", "binwalk jffs2.rs:17", false},
    {"19 85 20 03", 0, "JFFS2 (BE)", "binwalk jffs2.rs:18", false},
    {"85 19 01 E0", 0, "JFFS2 (LE)", "binwalk jffs2.rs:19", false},
    {"85 19 02 E0", 0, "JFFS2 (LE v2)", "binwalk jffs2.rs:20", false},
    {"85 19 03 20", 0, "JFFS2 (LE)", "binwalk jffs2.rs:21", false},
    {"1F 8B 08", 0, "gzip", "binwalk gzip.rs:11", false},
    {"04 22 4D 18", 0, "LZ4", "binwalk lz4.rs:10", false},
    {"89 4C 5A 4F 00 0D 0A 1A 0A", 0, "LZOP", "binwalk lzop.rs:12", false},
    {"FD 37 7A 58 5A 00", 0, "XZ", "binwalk xz.rs:12", false},
    {"28 B5 2F FD", 0, "Zstandard", "binwalk zstd.rs:10", false},
    {"42 5A 68 39 31 41 59 26 53 59", 0, "bzip2", "binwalk bzip2.rs:10", false},
    {"1F 9D 90", 0, "compress'd", "binwalk compressd.rs:10", true},
    {"78 9C", 0, "zlib", "binwalk zlib.rs:10", true},
    {"78 DA", 0, "zlib (best)", "binwalk zlib.rs:11", true},
    {"78 5E", 0, "zlib (low)", "binwalk zlib.rs:12", true},
    {"5E A3 A4 17", 0, "DLOB (D-Link)", "binwalk dlob.rs:9", false},
    {"17 A4 A3 5E", 0, "Seama", "binwalk seama.rs:11", false},
    {"01 00 00 00 54 50 2D 4C 49 4E 4B 20 54 65 63 68 6E 6F 6C 6F 67 69 65 73", 0, "TP-Link firmware", "binwalk tplink.rs:9", false},
    {"00 14 2F C0", 0, "TP-Link RTOS", "binwalk tplink.rs:45", true},
    {"55 2D 42 6F 6F 74 20", 0, "U-Boot string", "binwalk uboot.rs:9", false},
    {"2A 23 24 5E", 0, "Broadcom CHK", "binwalk chk.rs:9", false},
    {"43 46 45 31 43 46 45 31", 0, "CFE (Broadcom)", "binwalk cfe.rs:10", false},
    {"64 80 19 40", 0, "D-Link TLV", "binwalk dlink_tlv.rs:10", false},
    {"52 54 4B 30", 0, "Realtek", "binwalk rtk.rs:9", true},
    {"2D 2D 50 61 43 6B 49 6D 47 73 2D 2D", 0, "PackImg (OpenWrt)", "binwalk packimg.rs:9", false},
    {"5F 64 6B 62 73 5F", 0, "DKBS", "binwalk dkbs.rs:11", false},
    {"45 43 43 30 31 30 31 00", 0, "Autel firmware", "binwalk autel.rs:9", false},
    {"1E F1 EE 1B", 0, "Matter OTA", "binwalk matter_ota.rs:9", true},
    {"65 6E 63 72 70 74 65 64 5F 69 6D 67", 0, "encrpted_img", "binwalk encrpted_img.rs:10", true},
    {"44 4C 4B 36 45 38 32 30 32 30 30 31", 0, "DLKE (D-Link)", "binwalk dlke.rs:10", false},
    {"53 48 52 53", 0, "SHRS", "binwalk shrs.rs:11", false},
    {"4D 48 30 31", 0, "MH01", "binwalk mh01.rs:10", false},
    {"44 48 03 04", 0, "Dahua ZIP", "binwalk dahua_zip.rs:11", false},
    {"55 42 49 23 01", 0, "UBI image", "binwalk ubi.rs:14", false},
    {"D0 0D FE ED", 0, "Device Tree Blob", "binwalk dtb.rs:9", false},
    {"41 4E 44 52 4F 49 44 21", 0, "Android boot image", "binwalk android_bootimg.rs:11", false},
    {"3A FF 26 ED", 0, "Android sparse image", "binwalk androidsparse.rs:10", false},
    {"18 28 6F 01", 0, "ARM64 Linux boot", "binwalk linux.rs:33", false},
    {"00 00 00 00 00 00 00 00 41 52 4D 64", 0, "ARM zImage", "binwalk linux.rs:28", false},
    {"57 49 4E 44 20 76 65 72 73 69 6F 6E 20", 0, "VxWorks WIND", "binwalk vxworks.rs:12", false},
    {"EB 7E FF 00 01 00", 0, "QNX IFS", "binwalk qnx.rs:13", false},
    {"42 30 30 30 46 46 0A", 0, "Windows CE NB0", "binwalk wince.rs:10", false},
    {"55 42 49 23", 0, "UBI EC header", "binwalk ubi.rs", false},
    {"4C 55 4B 53 BA BE", 0, "LUKS", "binwalk luks.rs:9", false},
    {"5F 42 48 52 66 53 5F 4D", 0, "Btrfs", "binwalk btrfs.rs:9", false},
    {"2D 72 6F 6D 31 66 73 2D", 0, "ROMFS", "binwalk romfs.rs:10", false},
    {"4E 58 53 42", 0, "APFS", "binwalk apfs.rs:9", false},
    {"53 61 6C 74 65 64 5F 5F", 0, "OpenSSL Salted__", "binwalk openssl.rs:12", false},
    {"37 7A BC AF 27 1C", 0, "7-Zip archive", "binwalk sevenzip.rs:10", false},
    {"52 61 72 21 1A 07", 0, "RAR archive", "binwalk rar.rs:11", false},
    {"4D 53 43 46 00 00 00 00", 0, "MS Cabinet", "binwalk cab.rs:9", false},
    {"60 EA", 0, "ARJ archive", "binwalk arj.rs:6", false},
    {"30 37 30 37 30 31", 0, "cpio", "binwalk cpio.rs:10", false},
    {"1B 25 2D 31 32 33 34 35 58 40 50 4A 4C", 0, "PJL", "binwalk pjl.rs:9", false},
    // UEFI: _FVH +40 (binwalk uefi.rs:10,28)
    {"5F 46 56 48", 40, "UEFI PI Volume", "binwalk uefi.rs:10", false},
};

// ---------------------------------------------------------------------------
// UPX geçerli biçim kimlikleri [UPX] — Kaynak: upx/src/conf.h:569-630 + packer_c.cpp
//   (uygulanmayanlar dışarıda: 6,11,13,17,38,41 LE; 130 BE)
// ---------------------------------------------------------------------------
static const char* kAntiDebugPatterns[] = {
    // x64 doğrudan syscall stub: B8 <syscall#> 4C 8B D1 0F 05 C3 (XAntiDebug.cpp:486-492)
    "B8 ?? ?? 00 00 4C 8B D1 0F 05 C3",
    // x86 syscall stub: B8 <#> E8 03 00 00 00 C2 14 00 8B D4 0F 34 C3
    "B8 ?? ?? 00 00 E8 03 00 00 00 C2 14 00 8B D4 0F 34 C3",
    // CloseHandle(0xDEADC0DE) SEH numarası (XAntiDebug.cpp:692-697)
    "68 0D C0 AD DE",
};
static const uint32_t kAntiDebugConsts[] = {
    0xDEADC0DEu,        // CloseHandle geçersiz-tutamaç tuzak sabiti
    0xC0000353u,        // STATUS_PORT_NOT_SET — ProcessDebugObjectHandle beklenen sonuç
};

// ---------------------------------------------------------------------------
// Java obfuscator damga dizeleri [JVM] — sabit havuz taraması
// ---------------------------------------------------------------------------
static const DotNetSig kJavaObfSigs[] = {
    {"Allatori",       "Allatori Obfuscator",  "JVM", "Allatori damgası", 85, false},
    {"Zelix KlassMaster", "Zelix KlassMaster", "JVM", "Zelix damgası", 85, false},
    {"ProGuard",       "ProGuard",             "JVM", "ProGuard damgası", 80, false},
    {"DashO",          "DashO",                "JVM", "DashO damgası", 80, false},
};

// ---- RNC algılama (aybe/RNCUnpacker rnc.cpp — Simon Tatham 1997, MIT) ------
// CRC-16 reflected, polinom 0xA001; imzalar: "RNC\001" / "RNC\002"
struct RncDetect {
    int version = 0;
    uint32_t rawSize = 0;
    uint16_t packedCrc = 0;
    bool packedCrcValid = false;
    bool truncated = false;
    std::string detail;
};
static const uint32_t kRncSig1 = 0x524E4301u;
static const uint32_t kRncSig2 = 0x524E4302u;
static const uint16_t kRncCrcTable[256] = {
    0x0000, 0xC0C1, 0xC181, 0x0140, 0xC301, 0x03C0, 0x0280, 0xC241,
    0xC601, 0x06C0, 0x0780, 0xC741, 0x0500, 0xC5C1, 0xC481, 0x0440,
    0xCC01, 0x0CC0, 0x0D80, 0xCD41, 0x0F00, 0xCFC1, 0xCE81, 0x0E40,
    0x0A00, 0xCAC1, 0xCB81, 0x0B40, 0xC901, 0x09C0, 0x0880, 0xC841,
    0xD801, 0x18C0, 0x1980, 0xD941, 0x1B00, 0xDBC1, 0xDA81, 0x1A40,
    0x1E00, 0xDEC1, 0xDF81, 0x1F40, 0xDD01, 0x1DC0, 0x1C80, 0xDC41,
    0x1400, 0xD4C1, 0xD581, 0x1540, 0xD701, 0x17C0, 0x1680, 0xD641,
    0xD201, 0x12C0, 0x1380, 0xD341, 0x1100, 0xD1C1, 0xD081, 0x1040,
    0xF001, 0x30C0, 0x3180, 0xF141, 0x3300, 0xF3C1, 0xF281, 0x3240,
    0x3600, 0xF6C1, 0xF781, 0x3740, 0xF501, 0x35C0, 0x3480, 0xF441,
    0x3C00, 0xFCC1, 0xFD81, 0x3D40, 0xFF01, 0x3FC0, 0x3E80, 0xFE41,
    0xFA01, 0x3AC0, 0x3B80, 0xFB41, 0x3900, 0xF9C1, 0xF881, 0x3840,
    0x2800, 0xE8C1, 0xE981, 0x2940, 0xEB01, 0x2BC0, 0x2A80, 0xEA41,
    0xEE01, 0x2EC0, 0x2F80, 0xEF41, 0x2D00, 0xEDC1, 0xEC81, 0x2C40,
    0xE401, 0x24C0, 0x2580, 0xE541, 0x2700, 0xE7C1, 0xE681, 0x2640,
    0x2200, 0xE2C1, 0xE381, 0x2340, 0xE101, 0x21C0, 0x2080, 0xE041,
    0xA001, 0x60C0, 0x6180, 0xA141, 0x6300, 0xA3C1, 0xA281, 0x6240,
    0x6600, 0xA6C1, 0xA781, 0x6740, 0xA501, 0x65C0, 0x6480, 0xA441,
    0x6C00, 0xACC1, 0xAD81, 0x6D40, 0xAF01, 0x6FC0, 0x6E80, 0xAE41,
    0xAA01, 0x6AC0, 0x6B80, 0xAB41, 0x6900, 0xA9C1, 0xA881, 0x6840,
    0x7800, 0xB8C1, 0xB981, 0x7940, 0xBB01, 0x7BC0, 0x7A80, 0xBA41,
    0xBE01, 0x7EC0, 0x7F80, 0xBF41, 0x7D00, 0xBDC1, 0xBC81, 0x7C40,
    0xB401, 0x74C0, 0x7580, 0xB541, 0x7700, 0xB7C1, 0xB681, 0x7640,
    0x7200, 0xB2C1, 0xB381, 0x7341, 0xB101, 0x71C0, 0x7080, 0xB041,
    0x5000, 0x90C1, 0x9181, 0x5140, 0x9301, 0x53C0, 0x5280, 0x9241,
    0x9601, 0x56C0, 0x5780, 0x9741, 0x5500, 0x95C1, 0x9481, 0x5440,
    0x9C01, 0x5CC0, 0x5D80, 0x9D41, 0x5F00, 0x9FC1, 0x9E81, 0x5E40,
    0x5A00, 0x9AC1, 0x9B81, 0x5B40, 0x9901, 0x59C0, 0x5880, 0x9841,
    0x8801, 0x48C0, 0x4980, 0x8941, 0x4B00, 0x8BC1, 0x8A81, 0x4A40,
    0x4E00, 0x8EC0, 0x8F81, 0x4F40, 0x8D01, 0x4DC0, 0x4C80, 0x8C41,
    0x4400, 0x84C1, 0x8581, 0x4540, 0x8701, 0x47C0, 0x4680, 0x8641,
    0x8201, 0x42C0, 0x4380, 0x8341, 0x4100, 0x81C1, 0x8081, 0x4040,
};
static uint16_t rncCrc(const uint8_t* data, size_t len) {
    uint16_t val = 0;
    while (len--) {
        val = (uint16_t)(val ^ *data++);
        val = (uint16_t)((val >> 8) ^ kRncCrcTable[val & 0xFF]);
    }
    return val;
}
static uint32_t rncBlong(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}
static uint32_t rncBword(const uint8_t* p) {
    return ((uint32_t)p[0] << 8) | p[1];
}
static bool rncDetect(const uint8_t* d, size_t n, RncDetect* r) {
    if (n < 18) return false;
    uint32_t sig = rncBlong(d);
    if (sig != kRncSig1 && sig != kRncSig2) return false;
    r->version = (sig == kRncSig1) ? 1 : 2;
    r->rawSize = rncBlong(d + 4);
    uint32_t packedSize = rncBlong(d + 8);
    r->packedCrc = (uint16_t)rncBword(d + 14);
    if (r->rawSize == 0 || r->rawSize > (256u << 20)) return false;
    if (18 + packedSize > n) { r->truncated = true; }
    r->packedCrcValid = (!r->truncated) && (rncCrc(d + 18, packedSize) == r->packedCrc);
    char buf[160];
    snprintf(buf, sizeof buf, "RNC v%u - acilir %u bayt, paketli %u bayt, paketli-CRC %s",
             r->version, r->rawSize, packedSize,
             r->packedCrcValid ? "gecerli" : (r->truncated ? "kesik" : "HATALI"));
    r->detail = buf;
    return true;
}

static void scanInstallers(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    // Inno Setup: u32 @0x30 == 0x6F6E6E49 ("Inno" — offsets.cpp:62-65)
    if (cx.n >= 0x38) {
        uint32_t hdr = rd32(cx.d + 0x30);
        if (hdr == 0x6F6E6E49u) {
            uint32_t ot = rd32(cx.d + 0x34), not_ = rd32(cx.d + 0x38);
            bool ptrOk = (ot == ~not_) && ot + 12 < cx.n;
            std::string ev = "'Inno' magic @0x30";
            std::string ver = "";
            if (ptrOk) {
                // offset tablosu 12-bayt kimliği → sürüm (offsets.cpp:52-60)
                static const struct { const char* hex; const char* v; } ids[] = {
                    {"72 44 6C 50 74 53 30 32 87 65 56 78", "1.2.10+"},
                    {"72 44 6C 50 74 53 30 34 87 65 56 78", "4.0.0+"},
                    {"72 44 6C 50 74 53 30 35 87 65 56 78", "4.0.3+"},
                    {"72 44 6C 50 74 53 30 36 87 65 56 78", "4.0.10+"},
                    {"72 44 6C 50 74 53 30 37 87 65 56 78", "4.1.6+"},
                    {"72 44 6C 50 74 53 CD E6 D7 7B 0B 2A", "5.1.5+"},
                    {"6E 53 35 57 37 64 83 AA 1B 0F 6A",   "5.1.5+ (alt)"},
                };
                for (auto& id : ids)
                    if (matchPat(cx.d, cx.n, ot, id.hex)) { ver = id.v; break; }
                ev += " + offset-tablosu kimliği";
            }
            add("KUR", "Inno Setup", ver, 95, ev, "innoextract offsets.cpp:62-77", 0x30);
        }
    }
    // Inno "InUn" (uninstaller) / "InRS" (regsvr) modelleri (Struct6000.pas:404-406)
    if (cx.n >= 0x34) {
        uint32_t m = rd32(cx.d + 0x30);
        if (m == 0x6E556E49u) add("KUR", "Inno Setup Uninstaller", "", 92, "'InUn' @0x30", "innounp Struct6000.pas:405", 0x30);
        if (m == 0x53526E49u) add("KUR", "Inno Setup RegSvr", "", 92, "'InRS' @0x30", "innounp Struct6000.pas:406", 0x30);
    }
    // Inno setup-data sürüm dizesi (setup-0.bin: "Inno Setup Setup Data (x.y.z)")
    int64_t off = findAscii(cx.d, cx.n, "Inno Setup Setup Data");
    if (off >= 0) {
        std::string ver((const char*)cx.d + off + 22, 0);
        const char* p = (const char*)cx.d + off;
        const char* e = p + (cx.n - off > 64 ? 64 : cx.n - off);
        const char* op = p;
        while (op < e && *op != '(') ++op;
        if (op < e) { ++op; const char* cl = op; while (cl < e && *cl != ')') ++cl;
            if (cl > op && cl - op < 16) ver.assign(op, cl - op); }
        add("KUR", "Inno Setup (setup-data)", ver, 95, "sürüm dizesi bloğu", "innoextract version.cpp:74-189", (uint64_t)off);
    }
    // zlb\x1a sıkıştırılmış blok kimliği (innounp Compress.pas — her StructXXX.pas ZLIBID)
    off = findPat(cx.d, cx.n, "7A 6C 62 1A");
    if (off >= 0)
        add("KUR", "Inno Setup zlb bloğu", "", 78, "zlb\\x1a kimliği", "innounp Struct6000.pas:43", (uint64_t)off);
    // NSIS: siginfo[16] = EF BE AD DE "NullsoftInst" (NSIS fileform.h firstheader)
    off = findAscii(cx.d, cx.n, "NullsoftInst");
    if (off >= 0) {
        bool fullMagic = off >= 4 && rd32(cx.d + off - 4) == 0xDEADBEEFu;
        add("KUR", "Nullsoft Install System (NSIS)", "", fullMagic ? 95 : 90,
            fullMagic ? "firstheader: EF BE AD DE + 'NullsoftInst'" : "'NullsoftInst' overlay imzası",
            "NSIS fileform.h firstheader.siginfo", (uint64_t)off);
    }
    // InstallShield CAB: "ISc(" (unshield cabfile.h:5 CAB_SIGNATURE)
    off = findPat(cx.d, cx.n, "49 53 63 28");
    if (off >= 0) {
        // MSCF (MS CAB) ile karışmasın — ISc( farklı
        add("KUR", "InstallShield CAB", "", 93, "'ISc(' magic", "unshield cabfile.h:4-11", (uint64_t)off);
    }
    // MSI/OLE: D0 CF 11 E0 A1 B1 1A E1 — akış adı çözümlemesiyle (lessmsi OleStorageFile.cs:253-282)
    if (cx.n >= 0x200 && rd64(cx.d) == 0xE11AB1A1E011CFD0ull) {
        add("KUR", "MSI / OLE Compound File", "", 95, "CFB başlığı D0CF11E0",
            "lessmsi OleStorageFile.cs", 0);
        // akış adı kod çözücü: 0x3800..0x47FF → 2 karakter, 0x4800..0x483F → 1 karakter
        // _Tables (4840 3F7F 4164 422F 4836), _Columns, _StringData, _StringPool vektörleri
        static const uint16_t kTables[] = {0x4840, 0x3F7F, 0x4164, 0x422F, 0x4836};
        static const uint16_t kStringPool[] = {0x4840, 0x3F3F, 0x4577, 0x446C, 0x3B6A, 0x45E4, 0x482F, 0x478E};
        auto findSeq = [&](const uint16_t* seq, size_t len) -> int64_t {
            for (size_t i = 0; i + len * 2 + 1 < cx.n; i += 1) {
                bool ok = true;
                for (size_t k = 0; k < len; ++k) {
                    uint16_t v; memcpy(&v, cx.d + i + k * 2, 2);
                    if (v != seq[k]) { ok = false; break; }
                }
                if (ok) return (int64_t)i;
            }
            return -1;
        };
        if (findSeq(kTables, 5) >= 0)
            add("KUR", "MSI veritabanı (_Tables akışı)", "", 97, "kodlanmış '_Tables' akış adı",
                "lessmsi OleStorageTests.cs:30-40", 0);
        if (findSeq(kStringPool, 7) >= 0)
            add("KUR", "MSI veritabanı (_StringPool)", "", 97, "kodlanmış '_StringPool' akış adı",
                "lessmsi OleStorageTests.cs:30-40", 0);
    }
    // PECompact: pec1 @0x1C8 + pec2 @0x1F0 (unipacker packer_signatures.yar:60-70)
    // — sabit ofset dosya konumlarında; biçimden bağımsız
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
    // WinRAR SFX betiği (RAR SFX standart yorum başlığı)
    off = findAscii(cx.d, cx.n, ";The following comment contains SFX script commands");
    if (off < 0) off = findUtf16(cx.d, cx.n, ";The following comment contains SFX script commands");
    if (off >= 0)
        add("KUR", "WinRAR SFX", "", 92, "SFX betik yorum başlığı", "WinRAR SFX biçimi", (uint64_t)off);
    // 7-Zip SFX
    int64_t z7 = findAscii(cx.d, cx.n, "7-Zip SFX");
    if (z7 < 0) z7 = findAscii(cx.d, cx.n, "7zS.sfx");
    if (z7 < 0) z7 = findAscii(cx.d, cx.n, "7zExtractPath");
    if (z7 >= 0) {
        int64_t arc = findPat(cx.d, cx.n, "37 7A BC AF 27 1C");
        add("KUR", "7-Zip SFX", "", arc >= 0 ? 92 : 82, "SFX modülü dizisi" + std::string(arc >= 0 ? " + 7z arşivi" : ""),
            "7-Zip SFX modülleri", (uint64_t)z7);
    }
}

// ---- Python paketleyicileri [PYC] — pyinstxtractor/pycdc/pydumpck ----------
static void scanPython(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    // PyInstaller MEI cookie: dosya sonundan geriye (pyinstxtractor.py:137-171)
    static const uint8_t kMei[8] = {0x4D, 0x45, 0x49, 0x0C, 0x0B, 0x0A, 0x0B, 0x0E};
    int64_t mei = -1;
    for (size_t i = cx.n >= 8 ? cx.n - 8 : 0; ; --i) {
        if (memcmp(cx.d + i, kMei, 8) == 0) { mei = (int64_t)i; break; }
        if (i == 0) break;
    }
    if (mei >= 0) {
        // sürüm ayrımı: 2.0 cookie 24 bayt; 2.1+ 88 bayt (pylibname içinde 'python')
        bool v21 = false;
        if (mei >= 0 && (size_t)mei + 88 <= cx.n) {
            for (size_t k = 24; k < 88; ++k) {
                if (cx.d[mei + k] == 'p' || cx.d[mei + k] == 'P') {
                    if ((size_t)mei + k + 6 <= cx.n &&
                        memcmp(cx.d + mei + k, "python", 6) == 0) { v21 = true; break; }
                    if ((size_t)mei + k + 6 <= cx.n &&
                        memcmp(cx.d + mei + k, "Python", 6) == 0) { v21 = true; break; }
                }
            }
        }
        std::string ver = v21 ? "2.1+ / 3.x-6.x (88-bayt cookie)" : "2.0 (24-bayt cookie)";
        std::string ev = "MEI cookie @EOF-" + std::to_string(cx.n - mei);
        int conf = 96;
        int32_t pyver = 0;
        size_t cookieSize = v21 ? 88 : 24;
        if (mei >= 0 && (size_t)mei + cookieSize <= cx.n) {
            pyver = (int32_t)be32(cx.d + mei + 20);
            if (pyver > 0 && pyver < 14000) {
                ev += " pyver=" + std::to_string(pyver);
                conf = 98;
            }
            // TOC yürüyüşü: paket uzunluğu + toc konumu (big-endian alanlar)
            uint32_t lengthofPackage = be32(cx.d + mei + 8);
            uint32_t tocOff = be32(cx.d + mei + 12);
            uint32_t tocLen = be32(cx.d + mei + 16);
            uint64_t overlaySize = lengthofPackage + (cx.n - mei - cookieSize);
            if (overlaySize && overlaySize <= cx.n && tocOff < overlaySize && tocLen && tocLen < cx.n) {
                size_t overlayPos = cx.n - overlaySize;
                size_t tocPos = overlayPos + tocOff, tocEnd = tocPos + tocLen;
                if (tocEnd <= cx.n) {
                    size_t pos = tocPos, entries = 0, pyz = 0, srcs = 0, crypto = 0;
                    while (pos + 25 <= tocEnd && entries < 5000) {
                        int32_t entrySize = (int32_t)be32(cx.d + pos);
                        if (entrySize < 25 || pos + entrySize > tocEnd) break;
                        char type = (char)cx.d[pos + 20];
                        const char* nm = (const char*)cx.d + pos + 21;
                        size_t nmLen = (size_t)entrySize - 25;
                        if (type == 'z' || type == 'Z') ++pyz;
                        if (type == 's') ++srcs;
                        if (nmLen > 28 && memcmp(nm, "pyimod00_crypto_key", 20) == 0) ++crypto;
                        ++entries;
                        pos += entrySize;
                    }
                    if (entries) {
                        ev += " TOC=" + std::to_string(entries) + " kayıt";
                        if (pyz) ev += " (PYZ×" + std::to_string(pyz) + ")";
                        if (srcs) ev += " (EP×" + std::to_string(srcs) + ")";
                        if (crypto) {
                            ev += " [ŞİFRELİ — pyimod00_crypto_key]";
                            add("PYC", "PyInstaller (şifreli)", ver, 99, ev,
                                "pyinstxtractor.py + pydumpck tinyaes akışı", (uint64_t)mei);
                        }
                    }
                }
            }
        }
        add("PYC", "PyInstaller", ver, conf, ev, "pyinstxtractor.py:110-112 MAGIC", (uint64_t)mei);
    }
    // PYZ alt-arşivi (50 59 5A 00)
    int64_t off = findPat(cx.d, cx.n, "50 59 5A 00");
    if (off >= 0 && off < 4)
        add("PYC", "PyInstaller PYZ arşivi", "", 93, "PYZ\\0 magic @0",
            "pyinstxtractor.py:394", (uint64_t)off);
    // py2exe: PYTHONSCRIPT kaynağı (UTF-16 kaynak adı) + 0x78563412 magic
    off = findUtf16(cx.d, cx.n, "PYTHONSCRIPT");
    if (off >= 0) {
        bool magic = false;
        size_t lim = (size_t)std::min<int64_t>(4096, (int64_t)cx.n - off);
        for (size_t k = 0; k + 4 <= lim; ++k)
            if (rd32(cx.d + off + k) == 0x78563412u) { magic = true; break; }
        add("PYC", "py2exe", "", magic ? 96 : 82,
            magic ? "PYTHONSCRIPT kaynağı + 0x78563412 magic" : "PYTHONSCRIPT kaynak adı (UTF-16)",
            "python-exe-unpacker python_exe_unpack.py:250-272", (uint64_t)off);
    }
    // PyArmor
    off = findAscii(cx.d, cx.n, "__pyarmor__");
    if (off < 0) off = findUtf16(cx.d, cx.n, "__pyarmor__");
    if (off >= 0)
        add("PYC", "PyArmor", "", 92, "__pyarmor__ işaretleyicisi", "PyArmor çalışma zamanı", (uint64_t)off);
    off = findAscii(cx.d, cx.n, "pytransform");
    if (off >= 0)
        add("PYC", "PyArmor (pytransform)", "", 88, "pytransform çalışma zamanı dizisi",
            "PyArmor pytransform.dll/so", (uint64_t)off);
    // Specter (billythagoat356/Specter — Python kaynak karıştırıcı)
    // imzalar: AngeloD2022/SpecterDeobfuscator main.py STAGE A/C çözümleme dizileri
    // çift koşul: Func.define( + decode lambda (FP önlemi — ikisi de Specter çıktısında zorunlu)
    off = findAscii(cx.d, cx.n, "Func.define(");
    if (off >= 0 && findAscii(cx.d, cx.n, "lambda") >= 0)
        add("PYC", "Specter (Python obfuscator)", "", 90,
            "'Func.define(' çağrı deseni + decode lambda",
            "billythagoat356/Specter + AngeloD2022/SpecterDeobfuscator", (uint64_t)off);
    // Nuitka
    off = findAscii(cx.d, cx.n, "Nuitka");
    if (off >= 0) {
        int64_t one = findAscii(cx.d, cx.n, "onefile");
        add("PYC", "Nuitka", one >= 0 ? "onefile" : "", 80,
            "'Nuitka' dizisi" + std::string(one >= 0 ? " + onefile izi" : ""),
            "Nuitka derleyici dizileri", (uint64_t)off);
    }
    // cx_Freeze / genel python DLL importu
    for (const auto& d : bin.imports) {
        std::string l = toLower(d.name);
        if (l.find("python") == 0 && l.find(".dll") != std::string::npos) {
            add("PYC", "Python çalışma zamanı (" + d.name + ")", "", 75,
                "import: " + d.name, "python-exe-unpacker algılama zinciri", 0);
            break;
        }
    }
}

// ---- AutoIt [A3X] — myAut2Exe + Universal AutoIt Extractor ------------------
static void scanAutoit(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    // AU3Sig 16 bayt (Decompile.bas:327-363 / Au3-Extract.au3:107)
    static const uint8_t kAu3Sig[16] = {0xA3,0x48,0x4B,0xBE,0x98,0x6C,0x4A,0xA9,
                                        0x99,0x4C,0x53,0x0A,0x86,0xD6,0x48,0x7D};
    int64_t off = -1;
    for (size_t i = 0; i + 16 <= cx.n; ++i)
        if (memcmp(cx.d + i, kAu3Sig, 16) == 0) { off = (int64_t)i; break; }
    if (off >= 0) {
        // alt tür: AU3! + EA06/EA05 (Unicode/ANSI)
        std::string sub = "EA04 veya daha eski";
        int conf = 92;
        if (off + 24 <= (int64_t)cx.n) {
            if (memcmp(cx.d + off + 16, "AU3!EA06", 8) == 0) { sub = "EA06 (v3.2.6+ Unicode)"; conf = 96; }
            else if (memcmp(cx.d + off + 16, "AU3!EA05", 8) == 0) { sub = "EA05 (v3.2.x)"; conf = 96; }
        }
        add("A3X", "AutoIt (A3X)", sub, conf, "AU3Sig 16-bayt imza",
            "myAut2Exe Decompile.bas:327-363", (uint64_t)off);
    }
    // EOF-8 bayt fragmanı: "AU3!EA06" / "AU3!EA05" (Decompile.bas:331,360)
    if (cx.n >= 8) {
        const uint8_t* t = cx.d + cx.n - 8;
        if (memcmp(t, "AU3!EA06", 8) == 0 || memcmp(t, "AU3!EA05", 8) == 0)
            add("A3X", "AutoIt (EOF işaretleyicisi)", memcmp(t, "AU3!EA06", 8) == 0 ? "EA06" : "EA05",
                94, std::string("EOF-8: ") + (const char*)t, "myAut2Exe Decompile.bas:331,360", cx.n - 8);
    }
    // betik gövde işaretleyicileri (Decompile.bas:621-651)
    static const struct { const char* s; const char* n; } au3Marks[] = {
        {">>>AUTOIT SCRIPT<<<",           "AutoIt3 ana betik"},
        {">>>AUTOIT NO CMDEXECUTE<<<",    "AutoIt3 #NoAutoIt3Execute"},
        {">AUTOIT UNICODE SCRIPT<",       "AutoIt3 Unicode"},
        {">AUTOIT SCRIPT<",               "AutoIt eski betik"},
        {">AUTOHOTKEY SCRIPT<",           "AutoHotkey"},
        {">AHK WITH ICON<",               "AutoHotkey + simge"},
    };
    for (auto& mk : au3Marks) {
        int64_t o = findAscii(cx.d, cx.n, mk.s);
        if (o >= 0)
            add("A3X", mk.n, "", 93, std::string("gövde işaretleyicisi: ") + mk.s,
                "myAut2Exe Decompile.bas:621-651", (uint64_t)o);
    }
    // LZSS akış kimlikleri (Decompile.bas:1578-1626): EA04/EA05/EA06/JB01/JB00
    // (yalnız AU3Sig/EOF bulgusuyla birlikte anlamlı — tek başına düşük güven)
}

// ---- Anti-analizi yapısal taraması [VMP] — XAntiDebug ----------------------
static void scanAntiAnalysis(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    for (const char* p : kAntiDebugPatterns) {
        int64_t off = findPat(cx.d, cx.n, p);
        if (off >= 0) {
            add("VMP", "Anti-debug (doğrudan syscall stub)", "", 82,
                std::string("yapısal desen: ") + p, "XAntiDebug XAntiDebug.cpp:486-517", (uint64_t)off);
            break;
        }
    }
    int antiConsts = 0;
    for (uint32_t c : kAntiDebugConsts) {
        for (size_t i = 0; i + 4 <= cx.n && i < 4 * 1024 * 1024; ++i) {
            if (rd32(cx.d + i) == c) { ++antiConsts; break; }
        }
    }
    if (antiConsts >= 2)
        add("VMP", "Anti-debug (0xDEADC0DE + STATUS_PORT_NOT_SET)", "", 78,
            "XAntiDebug tuzak sabitleri ikisi birden", "XAntiDebug.cpp:692-697,774-812");
}


// ---- Electron / asar [ASR] — electron/asar + bytenode ----------------------
static void scanElectron(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    int64_t off = findUtf16(cx.d, cx.n, "app.asar");
    if (off < 0) off = findUtf16(cx.d, cx.n, "electron.asar");
    if (off >= 0) {
        // asar pickle başlığı doğrulama: u32(4) + u32(headerSize) + u32(payloadLen) + u32(jsonLen) + '{'
        bool pickle = false;
        for (size_t i = 0; i + 17 <= cx.n; ++i) {
            if (rd32(cx.d + i) == 4) {
                uint32_t hs = rd32(cx.d + i + 4), pl = rd32(cx.d + i + 8), jl = rd32(cx.d + i + 12);
                if (hs >= 16 && hs < cx.n && jl >= 2 && jl < hs && pl < cx.n &&
                    cx.d[i + 16] == '{') { pickle = true; break; }
            }
        }
        add("ASR", "Electron (asar paketli)", "", pickle ? 95 : 85,
            pickle ? "app.asar + pickle başlığı doğrulandı" : "app.asar/electron.asar dizisi",
            "electron/asar disk.ts:324-355", (uint64_t)off);
    }
}
struct ZipEntry { std::string name; size_t off = 0, csize = 0; uint16_t method = 0; };

static size_t walkZip(const uint8_t* d, size_t n, std::vector<ZipEntry>& out, size_t maxEntries = 4096) {
    size_t pos = 0, count = 0;
    size_t steps = 0, maxSteps = n + 16;              // sonsuz döngü emniyeti
    while (pos + 30 <= n && out.size() < maxEntries && steps++ < maxSteps) {
        if (rd32(d + pos) != 0x04034B50u) {   // PK\x03\x04
            // sonraki magic'e atla (hızlı ilerleme) — SADECE İLERİ
            const uint8_t* q = (const uint8_t*)memchr(d + pos + 1, 'P', n - pos - 1);
            if (!q) break;
            pos = (size_t)(q - d);
            continue;
        }
        uint16_t nameLen = rd16(d + pos + 26), extraLen = rd16(d + pos + 28);
        uint32_t csize = rd32(d + pos + 18);
        if (pos + 30 + nameLen > n) break;
        ZipEntry e;
        e.name.assign((const char*)d + pos + 30, nameLen);
        e.off = pos;
        e.csize = csize;
        e.method = rd16(d + pos + 8);
        out.push_back(std::move(e));
        ++count;
        // sonraki kayda geç (veri uzunluğu bilinmiyorsa isim+extra'dan ileri)
        pos += 30 + nameLen + extraLen;
        if (csize && csize < n - pos) {
            // yöntem 0 (depolama) ise veri atlanabilir; değilse magic taramasıyla ilerle
            if (e.method == 0) pos += csize;
        }
    }
    return count;
}

// DEX doğrulama — frida-dexdump tarifi (search.ts:67-95 + verify_by_maps)
static bool validateDex(const uint8_t* d, size_t n, std::string* verOut = nullptr) {
    if (n < 0x70) return false;
    if (memcmp(d, "dex\n", 4) != 0) return false;
    // sürüm: "035\0".."040\0" (dex2jar DexConstants.java:70-79)
    const char* v = (const char*)d + 4;
    if (!(v[0] >= '0' && v[0] <= '9' && v[1] >= '0' && v[1] <= '9' && v[2] >= '0' && v[2] <= '9' && v[3] == 0))
        return false;
    if (rd32(d + 0x24) != 0x70) return false;              // headerSize (verify())
    uint32_t endian = rd32(d + 0x28);
    if (endian != 0x12345678u) return false;                // endianTag
    uint32_t fileSize = rd32(d + 0x20), mapOff = rd32(d + 0x34);
    if (fileSize < 0x70 || fileSize > 0x40000000) return false;
    if (mapOff < 0x70 || mapOff >= fileSize || mapOff + 4 > n) return false;
    // map listesi: 2..50 kayıt (get_maps_end 54-65)
    uint32_t mapCnt = rd32(d + mapOff);
    if (mapCnt < 2 || mapCnt > 50) return false;
    // map_list öğesi 0x1000 — ofset alanı map_off ile eşleşmeli (verify_by_maps 8-21)
    bool mapOk = false;
    for (uint32_t k = 0; k < mapCnt && mapOff + 4 + k * 12 + 12 <= n; ++k) {
        if (rd16(d + mapOff + 4 + k * 12) == 0x1000 &&
            rd32(d + mapOff + 4 + k * 12 + 4) == mapOff) { mapOk = true; break; }
    }
    if (!mapOk) return false;
    // ids ofset doğrulaması (verify_ids_off 97-109)
    static const size_t idOffs[] = {0x3C, 0x44, 0x4C, 0x54, 0x5C};
    for (size_t o : idOffs) {
        uint32_t off = rd32(d + o);
        if (off < 0x70 || off >= fileSize) return false;
    }
    if (verOut) verOut->assign(v, 3);
    return true;
}

static void scanZipLayer(const ScanCtx& cx, Adder add) {
    std::vector<ZipEntry> entries;
    walkZip(cx.d, cx.n, entries);
    if (entries.empty()) return;

    bool hasManifest = false, hasClassesDex = false, hasArsc = false, hasAxml = false;
    bool hasJarManifest = false, hasClass = false;
    std::vector<std::string> soNames;

    for (const auto& e : entries) {
        if (e.name == "AndroidManifest.xml") hasManifest = true;
        else if (e.name == "classes.dex" || e.name.rfind("classes", 0) == 0) hasClassesDex = true;
        else if (e.name == "resources.arsc") hasArsc = true;
        else if (e.name == "META-INF/MANIFEST.MF") hasJarManifest = true;
        else if (e.name.size() > 6 && e.name.compare(e.name.size() - 6, 6, ".class") == 0) hasClass = true;
        if (e.name.size() > 4 && e.name.compare(e.name.size() - 4, 4, ".dex") == 0) hasClassesDex = true;
        // SO kitaplıkları — Android paketleyici adları
        if (e.name.rfind("lib/", 0) == 0 && e.name.size() > 6 &&
            e.name.compare(e.name.size() - 3, 3, ".so") == 0) {
            size_t slash = e.name.find_last_of('/');
            soNames.push_back(e.name.substr(slash + 1));
        }
        // Hermes bundle (RN: assets/index.android.bundle)
        if (e.name == "assets/index.android.bundle" && e.method == 0 && e.off + 30 + e.name.size() + 12 < cx.n) {
            size_t dataOff = e.off + 30 + e.name.size();
            // (depolama yöntemi: veri hemen ardından — magic doğrudan kontrol)
            if (memcmp(cx.d + dataOff, "\xC6\x1F\xBC\x03\xC1\x03\x19\x1F", 8) == 0) {
                uint32_t ver = rd32(cx.d + dataOff + 8);
                add("ASR", "React Native (Hermes bytecode)", std::to_string(ver), 95,
                    "assets/index.android.bundle HBC v" + std::to_string(ver),
                    "P1sec/hermes-dec hbc_file_parser.py:70", dataOff);
            }
        }
    }
    // AXML doğrulaması (jadx BinaryXMLParser.java:84-94 + Apktool RES_XML_TYPE)
    if (cx.n >= 8 && rd16(cx.d) == 0x0003 && rd16(cx.d + 2) == 0x0008)
        hasAxml = true;

    // --- APK tespiti + Android paketleyicileri ---
    if (hasClassesDex && (hasManifest || hasArsc || hasAxml)) {
        add("DRX", "Android APK", "", 95,
            std::to_string(entries.size()) + " ZIP kaydı; classes.dex + manifest/arsc",
            "Apktool ApkDecoder + dex2jar MultiDexFileReader");
        // DEX başlık doğrulaması (frida-dexdump tarifi)
        size_t dexOk = 0, dexTotal = 0;
        for (const auto& e : entries) {
            if (e.name.size() < 4 || e.name.compare(e.name.size() - 4, 4, ".dex") != 0) continue;
            ++dexTotal;
            size_t dataOff = e.off + 30 + e.name.size();
            std::string ver;
            if (e.method == 0 && dataOff + 0x70 <= cx.n && validateDex(cx.d + dataOff, cx.n - dataOff, &ver))
                ++dexOk;
            if (e.name == "classes.dex" && dexOk) {
                add("DRX", "DEX doğrulandı", ver, 88,
                    "headerSize=0x70 + endian + map_list + ids ofsetleri",
                    "frida-dexdump search.ts:67-109", dataOff);
            }
        }
        // Android paketleyici SO tablosu
        std::vector<std::string> seen;
        for (const auto& so : soNames) {
            for (const auto& r : kAndroidSo) {
                if (so.compare(0, strlen(r.so), r.so) == 0) {
                    std::string key = r.packer;
                    bool dup = false;
                    for (auto& s2 : seen) if (s2 == key) { dup = true; break; }
                    if (dup) break;
                    seen.push_back(key);
                    add("DRX", std::string("Android packer: ") + r.packer + (r.cn[0] ? std::string(" (") + r.cn + ")" : ""),
                        "", r.conf, std::string("lib/") + so + ".so", r.src);
                    break;
                }
            }
        }
        // dex yok ama lib var → 2. kuşak/3. kuşak paketleyici şüphesi (BlackDex sınıflandırması)
        if (!hasClassesDex && !soNames.empty() && hasManifest)
            add("DRX", "Android paketleyici (bellek-içi DEX)", "", 70,
                "APK'da classes.dex yok; yerel kitaplıklar var (2./3. kuşak kabuk)",
                "BlackDex README kuşak sınıflandırması");
    }
    // --- JAR / Java ---
    if (hasJarManifest || hasClass) {
        add("JVM", "Java arşivi (JAR)", "", 88,
            std::string(hasJarManifest ? "META-INF/MANIFEST.MF" : "class kayıtları"),
            "Krakatau file_input_util.rs:16-40");
        // Java obfuscator damgaları — manifest + sabit havuzu taraması
        for (const auto& s : kJavaObfSigs) {
            int64_t off = findAscii(cx.d, cx.n, s.needle);
            if (off >= 0) {
                add("JVM", s.name, "", s.conf, std::string("damga: ") + s.needle, s.src, (uint64_t)off);
                break;
            }
        }
    }
}

// ===========================================================================
// BAĞIMSIZ BİÇİMLER [DRX/PYC/ASR/JVM/WXA/A3X/KUR/OYN/IOT]
// ===========================================================================

static void scanStandalone(const ScanCtx& cx, const std::string& fileName, Adder add) {
    const uint8_t* d = cx.d; size_t n = cx.n;

    // ---- Virbox Protector (SenseShield) — şifreli APK/DEX kabuğu ----
    // DEEP full-sweep keşfi (v5.0): hulunba/virbox-vmp-reversing raporu —
    // Virbox korumalı paket 16-bayt SABİT başlıkla başlar (keystream tablosu
    // 0x58+0x86*i ile üretilir; dosya gövdesi XOR-şifreli ZIP).
    if (n >= 32 && memcmp(d, "\x7B\xFF\x4B\x99\x09\x85\x08\x67\xE5\x21\xF6\x73\xCE\x09\xDF\x5A", 16) == 0)
        add("DRX", "Virbox Protector (SenseShield)", "şifreli APK kabuğu", 97,
            "16-bayt sabit Virbox başlığı @+0 (7B FF 4B 99 ... CE 09 DF 5A)",
            "hulunba/virbox-vmp-reversing (DEEP full-sweep)", 0);

    // ---- DEX / ODEX / cdex ----
    if (n >= 0x70 && memcmp(d, "dex\n", 4) == 0) {
        std::string ver;
        if (validateDex(d, n, &ver))
            add("DRX", "Android DEX", ver, 97, "tam başlık doğrulaması (0x70+endian+map+ids)",
                "dex2jar DexFileReader.java:156-169 + frida-dexdump", 0);
        else
            add("DRX", "Android DEX (başlık doğrulanamadı)", "", 70, "dex\\n magic",
                "dex2jar DexFileReader.java:156", 0);
    }
    if (n >= 8 && memcmp(d, "dey\n", 4) == 0)
        add("DRX", "Android ODEX", std::string((const char*)d + 4, 3), 95, "dey\\n magic",
            "dex2jar DexFileReader.java:157 MAGIC_ODEX", 0);
    if (n >= 8 && memcmp(d, "cdex", 4) == 0)
        add("DRX", "Android Compact DEX", std::string((const char*)d + 4, 3), 93, "cdex magic",
            "BlackDex compact_dex_file.h:29-30", 0);

    // ---- Java CLASS ----
    if (n >= 10 && rd32(d) == 0xBEBAFECAu) {   // baytlar CA FE BA BE
        uint16_t major = (uint16_t)((d[6] << 8) | d[7]);   // major BE yazılır (00 34)
        // Mach-O FAT ile çakışma önlemi: major 45..70 makul aralık
        if (major >= 45 && major <= 70) {
            char ver[40];
            snprintf(ver, sizeof ver, "Java %d (major %u)", javaMajorToYear(major), major);
            add("JVM", "Java class dosyası", ver, 95,
                "CAFEBABE + major/minor", "Krakatau parse.rs:51-63", 0);
            for (const auto& s : kJavaObfSigs) {
                int64_t off = findAscii(d, n, s.needle);
                if (off >= 0) {
                    add("JVM", s.name, "", s.conf, std::string("damga: ") + s.needle, s.src, (uint64_t)off);
                    break;
                }
            }
        }
    }

    // ---- PYC (pycdc magic tablosu) ----
    if (n >= 16 && d[2] == 0x0D && d[3] == 0x0A) {
        uint32_t m = rd32(d);
        for (const auto& pm : kPycMagics) {
            if (pm.magic == m) {
                std::string ver = pm.ver;
                bool unicode = false;
                // 1.6-2.7: magic+1 unicode modu (pyc_module.cpp:32-114)
                for (const auto& pm2 : kPycMagics)
                    if (pm2.magic == m - 1 && pm2.magic >= 0x0A0DC4FC) unicode = true;
                if (unicode) ver += " (-U unicode)";
                add("PYC", "Python bytecode (.pyc)", ver, 96, "magic 0x" + [&]{
                    char b[16]; snprintf(b, sizeof b, "%08X", m); return std::string(b); }(),
                    "pycdc pyc_module.h:7-41", 0);
                break;
            }
        }
    }
    // ---- PYZ ----
    if (n >= 16 && memcmp(d, "PYZ\0", 4) == 0) {
        uint32_t pyv = rd32(d + 4);
        add("PYC", "PyInstaller PYZ arşivi", "pyv=" + std::to_string((int32_t)pyv), 94,
            "PYZ\\0 + pyc magic", "pyinstxtractor.py:394", 0);
    }

    // ---- ASAR (Electron arşivi) ----
    if (n >= 17 && rd32(d) == 4) {
        uint32_t hs = rd32(d + 4), pl = rd32(d + 8), jl = rd32(d + 12);
        if (hs >= 16 && hs < n && jl >= 2 && jl < hs && pl < n && d[16] == '{') {
            // JSON kökünü hızlıca doğrula
            bool files = findAscii(d + 16, std::min<size_t>(jl, 512), "\"files\"") >= 0;
            add("ASR", "Electron asar arşivi", "", 96,
                (files ? "pickle başlığı + \"files\" kökü" : "pickle başlığı (4+headerSize+JSON)"),
                "electron/asar disk.ts:324-355", 0);
            // asar içinde bytenode .jsc taraması (depolama — ham veri tara)
            int64_t jsc = -1;
            for (size_t i = 8 + hs; i + 4 < n; ++i) {
                if (d[i] != 0x00 && d[i + 2] == 0xDE && d[i + 3] == 0xC0) { jsc = (int64_t)i; break; }
            }
            if (jsc >= 0)
                add("ASR", "bytenode (V8 bytecode) asar içinde", "", 85,
                    "DE C0@+2 imzası asar veri bölgesinde", "bytenode cache-format.js:3-11", (uint64_t)jsc);
        }
    }
    // ---- V8 JSC (bytenode) ----
    if (n >= 24 && (d[0] != 0 || d[1] != 0) && d[2] == 0xDE && d[3] == 0xC0)
        add("ASR", "bytenode V8 bytecode (.jsc)", "", 93, "DE C0 @+2 (V8 kod-önbelleği magic)",
            "bytenode cache-format.js:3-11 MAGIC_NUMBER", 2);

    // ---- Hermes HBC ----
    if (n >= 32 && memcmp(d, "\xC6\x1F\xBC\x03\xC1\x03\x19\x1F", 8) == 0) {
        uint32_t v = rd32(d + 8);
        std::string rel = "?";
        for (const auto& h : kHermesVers)
            if (h.v == v) { rel = h.rel; break; }
        add("ASR", "Hermes JavaScript bytecode", "HBC v" + std::to_string(v) + " (" + rel + ")",
            96, "8-bayt magic + sürüm alanı@8", "P1sec/hermes-dec hbc_file_parser.py:53-70", 0);
    }

    // ---- WXAPKG (WeChat mini-program) ----
    if (n >= 0x12) {
        if (d[0] == 0xBE && d[13] == 0xED) {
            uint32_t idxLen = be32(d + 5), bodyLen = be32(d + 9), fileCnt = be32(d + 14);
            bool sane = (uint64_t)idxLen + bodyLen <= n && fileCnt > 0 && fileCnt <= 102400;
            add("WXA", "WeChat mini-program (wxapkg)", "", sane ? 96 : 80,
                sane ? ("BE/ED işaretleri + " + std::to_string(fileCnt) + " kayıt indeksi")
                     : "BE/ED işaretleri (başlık tutarsız)",
                "Ackites/KillWxapkg unpack.go:28-120 + wux1an/wxapkg core.go:167", 0);
        }
        // şifreli varyant: "V1MMWX" (KillWxapkg decrypt.go:18,43)
        if (memcmp(d, "V1MMWX", 6) == 0)
            add("WXA", "WeChat mini-program (ŞİFRELİ wxapkg)", "", 94,
                "V1MMWX magic — PBKDF2(salt='saltiest') + AES-256-CBC + XOR",
                "Ackites/KillWxapkg decrypt.go:15-73", 0);
    }

    // ---- A3X bağımsız dosya ----
    {
        static const uint8_t kAu3Sig[16] = {0xA3,0x48,0x4B,0xBE,0x98,0x6C,0x4A,0xA9,
                                            0x99,0x4C,0x53,0x0A,0x86,0xD6,0x48,0x7D};
        if (n >= 24 && memcmp(d, kAu3Sig, 16) == 0)
            add("A3X", "AutoIt A3X betiği", memcmp(d + 16, "AU3!EA06", 8) == 0 ? "EA06" :
                         (memcmp(d + 16, "AU3!EA05", 8) == 0 ? "EA05" : ""), 95,
                "AU3Sig bağımsız dosya", "myAut2Exe Au3-Extract.au3:107", 0);
    }

    // ---- RPA / RPYC (RenPy) [OYN] ----
    if (n >= 8 && memcmp(d, "RPA-3.0 ", 8) == 0)
        add("OYN", "RenPy arşivi", "RPA-3.0", 95, "RPA-3.0 başlığı", "RenPy rpa biçimi", 0);
    else if (n >= 8 && memcmp(d, "RPA-2.0 ", 8) == 0)
        add("OYN", "RenPy arşivi", "RPA-2.0", 95, "RPA-2.0 başlığı", "RenPy rpa biçimi", 0);
    if (n >= 12 && memcmp(d, "RENPY RPC2", 10) == 0)
        add("OYN", "RenPy derlenmiş betik (.rpyc)", "RPC2", 95,
            "RENPY RPC2 magic + 12-bayt slot tablosu", "unrpyc unrpyc.py:129-137", 0);

    // ---- RNC (Rob Northen Compression) [SRB/OYN] — aybe/RNCUnpacker P03 el denetimi ----
    {
        RncDetect rr;
        if (rncDetect(d, n, &rr)) {
            add("SRB", "RNC (Rob Northen Compression)",
                rr.version == 1 ? "RNC v1" : "RNC v2",
                rr.packedCrcValid ? 96 : 90,
                rr.detail, "aybe/RNCUnpacker rnc.cpp (Simon Tatham)", 0);
        }
    }

    // ---- Unity [OYN] — UtinyRipper/Il2CppDumper ----
    if (n >= 8 && (memcmp(d, "UnityFS\0", 8) == 0 || memcmp(d, "UnityRaw\0", 9) == 0 ||
                   memcmp(d, "UnityWeb\0", 9) == 0)) {
        std::string sig((const char*)d, 8);
        add("OYN", "Unity asset bundle", sig, 96, "imza: " + sig,
            "UtinyRipper BundleHeader.cs + BundleType.cs:5-7", 0);
    }
    if (n >= 16 && memcmp(d, "UnityWebData1.0", 15) == 0)
        add("OYN", "Unity WebGL verisi", "", 93, "UnityWebData1.0 imzası",
            "UtinyRipper WebHeader.cs:31", 0);
    if (n >= 8 && memcmp(d, "GDPC", 4) == 0)
        add("OYN", "Godot engine paketi (.pck)", "", 93, "GDPC magic", "Godot PCK biçimi", 0);
    if (n >= 8 && memcmp(d, "RGSSAD", 6) == 0)
        add("OYN", "RPG Maker arşivi (RGSSAD)", "", 93, "RGSSAD magic",
            "RPG Maker XP/VX/VXAce RGSSAD biçimi", 0);
    // IL2CPP global-metadata (Il2CppDumper Metadata.cs:43-59)
    if (n >= 8 && rd32(d) == 0xFAB11BAFu) {
        int32_t ver = (int32_t)rd32(d + 4);
        std::string vstr;
        if (ver >= 16 && ver <= 31) {
            // kaba sürüm haritası (Il2CppDumper destek aralığı 16-31)
            if (ver <= 19) vstr = "Unity 5.x";
            else if (ver <= 21) vstr = "Unity 2017";
            else if (ver == 22) vstr = "Unity 2018";
            else if (ver == 24) vstr = "Unity 2019 (24.1-24.4)";
            else if (ver == 27) vstr = "Unity 2020-2021";
            else if (ver >= 28) vstr = "Unity 2021+";
            add("OYN", "Unity IL2CPP metadata", "v" + std::to_string(ver) + " — " + vstr, 96,
                "sanity 0xFAB11BAF + sürüm", "Il2CppDumper Program.cs:40-48 + Metadata.cs:43-59", 0);
        } else if (ver >= 0 && ver <= 1000) {
            add("OYN", "Unity IL2CPP metadata", "v" + std::to_string(ver), 80,
                "sanity 0xFAB11BAF (destek dışı sürüm)", "Il2CppDumper Metadata.cs:61", 0);
        }
    }

    // ---- OLE/MSI bağımsız dosya ----
    if (n >= 0x200 && rd64(d) == 0xE11AB1A1E011CFD0ull)
        add("KUR", "OLE Compound File (MSI/DOC)", "", 92, "CFB başlığı",
            "lessmsi OleStorageFile.cs", 0);

    // ---- InstallShield CAB bağımsız ----
    if (n >= 20 && rd32(d) == 0x28635349u)
        add("KUR", "InstallShield CAB", "", 95, "'ISc(' magic @0",
            "unshield cabfile.h:4-11 CAB_SIGNATURE", 0);
    if (n >= 20 && memcmp(d, "MSCF", 4) == 0)
        add("KUR", "MS Cabinet", "", 90, "MSCF magic", "binwalk cab.rs:9", 0);
}

// ===========================================================================
// FIRMWARE / IoT [IOT] — binwalk v3 magic külliyatı
// ===========================================================================
static void scanFirmware(const ScanCtx& cx, Adder add) {
    // yalnız dosya-başı büyüleri (gömülü tarama entropy motorunun işi)
    for (const auto& m : kFwMagics) {
        if (m.at + patLen(m.hex) > cx.n) continue;
        if (matchPat(cx.d, cx.n, m.at, m.hex)) {
            add("IOT", m.name, "", 88, std::string("magic @0x") + (m.at ? std::to_string(m.at) : "0"),
                m.src, m.at);
        }
    }
    // LZMA 5-bayt özel imzaları (binwalk lzma.rs:13-28 — üretilmiş desenler)
    static const uint8_t lzmaProps[] = {0x5D, 0x6E, 0x6D, 0x6C};
    static const uint32_t lzmaDicts[] = {0x10000000, 0x20000000, 0x01000000, 0x02000000, 0x04000000,
                                         0x00800000, 0x00400000, 0x00200000, 0x00100000, 0x00080000,
                                         0x00020000, 0x00010000};
    if (cx.n >= 13) {
        for (uint8_t p : lzmaProps) {
            if (cx.d[0] != p) continue;
            for (uint32_t dict : lzmaDicts) {
                if (rd32(cx.d + 1) == dict) {
                    // + u64 boyut (0 veya ≤0xFFFFFFFF) + null
                    uint64_t sz = rd64(cx.d + 5);
                    if (cx.d[5 + 8] == 0 && (sz == 0xFFFFFFFFFFFFFFFFull || sz <= 0xFFFFFFFFull)) {
                        char ev[96];
                        snprintf(ev, sizeof ev, "LZMA props=%02X dict=0x%X @0", p, dict);
                        add("IOT", "LZMA sıkıştırmalı veri", "", 82, ev, "binwalk lzma.rs:13-28", 0);
                        goto lzmaDone;
                    }
                }
            }
        }
    }
    lzmaDone:;
    // MBR/FAT @0x1FE (binwalk mbr.rs / fat.rs — MAGIC_OFFSET)
    if (cx.n > 0x200 && cx.d[0x1FE] == 0x55 && cx.d[0x1FF] == 0xAA) {
        // GPT koruyucu MBR'si mi? (efigpt.rs:9 — 55 AA + "EFI PART" @0x200)
        if (cx.n > 0x20A && memcmp(cx.d + 0x200, "EFI PART", 8) == 0)
            add("IOT", "GPT disk görüntüsü", "", 92, "55AA@0x1FE + EFI PART@0x200",
                "binwalk efigpt.rs:9", 0x1FE);
        else
            add("IOT", "MBR disk görüntüsü", "", 85, "55 AA @0x1FE", "binwalk mbr.rs:9,13", 0x1FE);
    }
    // ext2/3/4 süperbloğu @0x438 (binwalk ext.rs:16-21)
    if (cx.n > 0x440 && rd16(cx.d + 0x438) == 0xEF53) {
        uint32_t rev = rd32(cx.d + 0x438 + 4);
        if (rev == 1 || rev == 2)
            add("IOT", "ext2/3/4 dosya sistemi", rev == 1 ? "ext2" : "ext3/4", 88,
                "0xEF53 @0x438 + rev", "binwalk ext.rs:16-21", 0x438);
    }
    // ISO9660 @LBA16 (binwalk iso9660.rs:9)
    if (cx.n > 0x8008 && memcmp(cx.d + 0x8000, "\x01" "CD001" "\x01" "\x00", 8) == 0)
        add("IOT", "ISO 9660 disk görüntüsü", "", 92, "\\x01CD001\\x01 @LBA16",
            "binwalk iso9660.rs:9", 0x8000);
}

// ===========================================================================
// MACH-O KATMANI [UPX/EMU]
// ===========================================================================
static void scanMachO(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    // UPX Mach-O: __upx bölümü + l_info (p_mach.cpp:1780-1899 "Pirates" taraması)
    // [DZ-MACHO] parr parseMachO bölüm adını "segment,bölüm" olarak üretir:
    // "__upx" tam eşleşmesi bu biçimde asla tutmazdı → önek karşılaştırması
    for (const auto& s : bin.sections) {
        std::string nm = toLower(s.name);
        if (nm.rfind("__upx,", 0) == 0 || nm.rfind("upx,", 0) == 0 ||
            nm == "__upx" || nm == "upx")
            add("UPX", "UPX Mach-O", "", 92, "bölüm: " + s.name,
                "upx p_mach.cpp + Mach-O __upx", 0);
    }
}

// BETİK / METİN KATMANI [JS] — de4js/synchrony/webcrack/restringer/jsfuck
// ===========================================================================
static bool mostlyText(const uint8_t* d, size_t n) {
    if (n < 16) return false;
    size_t text = 0, lim = n < 262144 ? n : 262144;   // 256KB örneklem
    for (size_t i = 0; i < lim; ++i) {
        uint8_t c = d[i];
        if ((c >= 9 && c <= 13) || (c >= 32 && c < 127)) ++text;
    }
    return text >= lim * 19 / 20;
}

static void scanTextJs(const ScanCtx& cx, Adder add) {
    if (!mostlyText(cx.d, cx.n)) return;
    const uint8_t* d = cx.d; size_t n = cx.n;
    size_t lim = n < 1048576 ? n : 1048576;          // 1MB bütçe

    // JSFuck: yalnız []()!+ karakterleri (de4js main.js:213 + jsfuck.js:180)
    {
        size_t nonJf = 0;
        for (size_t i = 0; i < lim; ++i) {
            char c = (char)d[i];
            if (c == '[' || c == ']' || c == '(' || c == ')' || c == '!' || c == '+') continue;
            if (c == ' ' || c == '\n' || c == '\r' || c == '\t') continue;
            if (++nonJf > lim / 200) break;
        }
        if (nonJf <= lim / 200)
            add("JS", "JSFuck", "", 95, "dizin neredeyse yalnız []()!+ karakterleri",
                "aemkei/jsfuck jsfuck.js:180 + de4js main.js:213");
    }
    // jjencode (de4js main.js:216)
    if (findAscii(d, n, "$={___:++$,$$$$:(![]+\"\")[$]", lim) >= 0)
        add("JS", "jjencode", "", 93, "$={___:++$ imzası", "de4js main.js:216", 0);
    // aaencode (de4js main.js:215)
    if (findAscii(d, n, "\xEF\xBD\xB4\xEF\xBE\x9E\xEF\xBD\xB0\xEF\xBE\x8F\xEF\xBD\xB6\xEF\xBD\x97", lim) >= 0 ||
        findPat(d, n, "EF BD B4 EF BE 9E") >= 0)
        add("JS", "aaencode", "", 93, "全角 kaomoji imzası", "de4js main.js:215", 0);
    // Dean Edwards Packer
    if (findAscii(d, n, "eval(function(p,a,c,k,e,", lim) >= 0)
        add("JS", "Dean Edwards Packer (p,a,c,k,e)", "", 93, "eval(function(p,a,c,k,e, imzası",
            "de4js p_a_c_k_e_r yöntemi", 0);
    // WiseLoop
    if (findAscii(d, n, "//Protected by WiseLoop", lim) >= 0 ||
        findAscii(d, n, ";eval(function(w,i,s,e)", lim) >= 0)
        add("JS", "WiseLoop PHP JavaScript Obfuscator", "", 92, "WiseLoop başlığı",
            "de4js main.js:225-226", 0);
    // numberencode: ^var _\d{4}; (de4js main.js:203)
    {
        bool numEnc = false;
        for (size_t i = 0; i + 12 < lim && i + 12 < n; ++i) {
            if (memcmp(d + i, "var _", 5) == 0 && d[i + 5] >= '0' && d[i + 5] <= '9' &&
                d[i + 6] >= '0' && d[i + 6] <= '9' && d[i + 7] >= '0' && d[i + 7] <= '9' &&
                d[i + 8] >= '0' && d[i + 8] <= '9' && d[i + 9] == ';') { numEnc = true; break; }
        }
        if (numEnc)
            add("JS", "NumberEncode (_NNNN)", "", 88, "var _NNNN; deseni", "de4js main.js:203", 0);
    }
    // obfuscator.io: _0x tanımlayıcı yoğunluğu + dize-dizisi deseni
    // (de4js obfuscatorio.js:4 + synchrony stringdecoder.ts:273-324 + webcrack string-array.ts)
    {
        size_t hexIds = 0;
        for (size_t i = 0; i + 6 < lim; ++i) {
            if (memcmp(d + i, "_0x", 3) == 0) {
                size_t k = i + 3, digits = 0;
                while (k < n && k < i + 12 && digits < 8) {
                    char c = (char)d[k];
                    if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')) { ++digits; ++k; }
                    else break;
                }
                if (digits >= 3) ++hexIds;
                i = k;
            }
        }
        if (hexIds >= 5) {
            // push/shift rotasyon IIFE deseni (synchrony shiftFinder + webcrack array-rotator)
            bool rotator = (findAscii(d, n, ".push(", lim) >= 0 || findAscii(d, n, "['push'](", lim) >= 0) &&
                           (findAscii(d, n, ".shift()", lim) >= 0 || findAscii(d, n, "['shift']()", lim) >= 0);
            // base64/RC4 kod çözücü 65-karakter dizisi (synchrony funcFinder:522-557)
            bool b64 = false;
            for (size_t i = 0; i + 67 < lim; ++i)
                if (d[i] == '\'' || d[i] == '"') {
                    size_t k = i + 1;
                    while (k < i + 67 && ((d[k] >= 'A' && d[k] <= 'Z') || (d[k] >= 'a' && d[k] <= 'z') ||
                           (d[k] >= '0' && d[k] <= '9') || d[k] == '+' || d[k] == '/')) ++k;
                    if (k - i == 66) { b64 = true; break; }
                    i = k;
                }
            std::string ev = std::to_string(hexIds) + " adet _0x tanımlayıcı";
            if (rotator) ev += " + push/shift rotasyonu";
            if (b64) ev += " + 65-karakter karakter kümesi";
            add("JS", rotator ? "obfuscator.io (string-array + rotator)" : "obfuscator.io benzeri (hex tanımlayıcılar)",
                "", rotator ? 93 : 78, ev,
                "relative/synchrony stringdecoder.ts + j4k0xb/webcrack string-array.ts");
        }
        // obfuscator.io çağrı deseni: funcName(0x..., 'key') (de4js obfuscatorio.js:4)
        if (hexIds >= 2) {
            for (size_t i = 0; i + 12 < lim; ++i) {
                if (d[i] == '(' && d[i + 1] == '-' && d[i + 2] == '0' && d[i + 3] == 'x' &&
                    d[i + 4] == '\'' && d[i + 5] == '\\') {   // (-0x'\x3...')
                    add("JS", "obfuscator.io (hex çağrı deseni)", "", 85,
                        "(-0x\\x çağrı imzası", "de4js obfuscatorio.js:4 detectPattern", i);
                    break;
                }
            }
        }
    }
    // webpack (webcrack common-matchers.ts:22-59)
    if (findAscii(d, n, "__webpack_require__", lim) >= 0)
        add("JS", "webpack bundle", "", 90, "__webpack_require__ imzası",
            "j4k0xb/webcrack common-matchers.ts:22-59", 0);
    // eval/Function paketleme (restringer replaceEvalCalls:82-93)
    if (findAscii(d, n, "eval(function(", lim) >= 0)
        add("JS", "eval paketleme", "", 80, "eval(function( deseni",
            "HumanSecurity/restringer replaceEvalCallsWithLiteralContent.js:82-93", 0);
    // hedefleyici: hata ayıklama koruması (webcrack debug-protection.ts:30-50)
    if (findAscii(d, n, "debugger", lim) >= 0 && findAscii(d, n, "setInterval", lim) >= 0)
        add("JS", "JS hata ayıklama koruması (debugger döngüsü)", "", 78,
            "debugger + setInterval birlikteliği", "webcrack debug-protection.ts:30-50", 0);
}


} // namespace sss

SssResult sssfRun(const BinaryInfo& bin) {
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
        sss::scanInstallers(cx, bin, add);
        sss::scanPython(cx, bin, add);
        sss::scanAutoit(cx, bin, add);
        sss::scanAntiAnalysis(cx, bin, add);
        sss::scanElectron(cx, bin, add);
    } else if (bin.isMachO) {
        sss::scanMachO(cx, bin, add);
    }
    sss::scanZipLayer(cx, add);
    sss::scanStandalone(cx, bin.path, add);
    sss::scanFirmware(cx, add);
    sss::scanTextJs(cx, add);
    sss::score(res, all, layers);
    return res;
}

} // namespace parr
