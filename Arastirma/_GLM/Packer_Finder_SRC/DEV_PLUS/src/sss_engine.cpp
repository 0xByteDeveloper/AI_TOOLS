// ============================================================================
// THANOS_PLUS_HARDCORE_FULL_C++ v5.0 — GOD MOD SSS TIER motoru (1/4)
//   Yardımcılar + bilgi tabloları
// Tüm sabitler 62 klonlanmış depodan satır-satır çıkarıldı; her tablo
// girişi kaynak depoyla ilişkilidir. Bkz. docs/GOD_MOD_SSS_TIER.md
// ============================================================================
#include "sss_engine.hpp"
#include "up_gm_formats.hpp"
#include "parsers.hpp"

namespace thanos { namespace up { namespace gmd {
    std::vector<SssMatch> detectExtras(const BinaryInfo& bin);
}}} 
#include "sigengine.hpp"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <mutex>
#include <memory>
#include <unordered_set>
#include <string>
#ifndef _WIN32
#include <unistd.h>
#else
#include <windows.h>
#endif

// DEEP FULL-SWEEP hasat tablosu — thanos_pipe harvest-build üretir
// (70.866 deponun satır-satır süpürülmesinden çıkarılan yeni packer
//  belirteçleri; her satır ≥2 farklı depoda teyitli)
#include "../signatures/harvest_names.inc"

namespace thanos {
namespace sss {

// ---------------------------------------------------------------------------
// Bayt okuma yardımcıları
// ---------------------------------------------------------------------------
static inline uint16_t rd16(const uint8_t* p) { uint16_t v; memcpy(&v, p, 2); return v; }
static inline uint32_t rd32(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }
static inline uint64_t rd64(const uint8_t* p) { uint64_t v; memcpy(&v, p, 8); return v; }
static inline uint32_t be32(const uint8_t* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}

// "41 64 64 44 ?? 2E" biçimli onaltılı desen (?? joker) — off konumunda eşleşir mi
static bool matchPat(const uint8_t* d, size_t n, size_t off, const char* hex) {
    size_t pos = off;
    const char* s = hex;
    while (*s) {
        while (*s == ' ') ++s;
        if (!*s) break;
        if (s[0] == '?' && s[1] == '?') { ++pos; s += 2; }
        else {
            if (pos >= n) return false;
            unsigned hv;
            if (sscanf(s, "%2x", &hv) != 1) return false;
            if (d[pos] != (uint8_t)hv) return false;
            ++pos; s += 2;
        }
        if (pos > n) return false;
    }
    return true;
}

// Desen uzunluğu (bayt)
static size_t patLen(const char* hex) {
    size_t n = 0; const char* s = hex;
    while (*s) {
        while (*s == ' ') ++s;
        if (!*s) break;
        ++n; s += (s[0] == '?' && s[1] == '?') ? 2 : 2;
    }
    return n;
}

// İlk eşleşme (limit: taranacak maksimum bayt; 0 = tümü)
static int64_t findPat(const uint8_t* d, size_t n, const char* hex, size_t limit = 0) {
    size_t L = patLen(hex);
    if (!L || L > n) return -1;
    size_t lim = limit && limit < n ? limit : n;
    for (size_t i = 0; i + L <= lim; ++i)
        if (matchPat(d, n, i, hex)) return (int64_t)i;
    return -1;
}

static int64_t findAscii(const uint8_t* d, size_t n, const char* needle, size_t limit = 0) {
    size_t L = strlen(needle);
    if (!L || L > n) return -1;
    size_t lim = limit && limit < n ? limit : n;
    for (size_t i = 0; i + L <= lim; ++i)
        if (memcmp(d + i, needle, L) == 0) return (int64_t)i;
    return -1;
}

// UTF-16LE dize araması (kaynak: myAut2Exe modCamoGet / evbunpack UTF-16 taramaları)
static int64_t findUtf16(const uint8_t* d, size_t n, const char* needle, size_t limit = 0) {
    size_t L = strlen(needle);
    if (!L || L * 2 > n) return -1;
    size_t lim = limit && limit < n ? limit : n;
    for (size_t i = 0; i + L * 2 <= lim; ++i) {
        bool ok = true;
        for (size_t k = 0; k < L; ++k)
            if (d[i + 2 * k] != (uint8_t)needle[k] || d[i + 2 * k + 1] != 0) { ok = false; break; }
        if (ok) return (int64_t)i;
    }
    return -1;
}

// UTF-16LE dize araması — büyük/küçük harf duyarsız
static int64_t findUtf16Ci(const uint8_t* d, size_t n, const char* needle, size_t limit = 0) {
    auto lo = [](char c) { return (c >= 'A' && c <= 'Z') ? char(c + 32) : c; };
    size_t L = strlen(needle);
    if (!L || L * 2 > n) return -1;
    size_t lim = limit && limit < n ? limit : n;
    for (size_t i = 0; i + L * 2 <= lim; ++i) {
        bool ok = true;
        for (size_t k = 0; k < L; ++k)
            if (lo((char)d[i + 2 * k]) != lo(needle[k]) || d[i + 2 * k + 1] != 0) { ok = false; break; }
        if (ok) return (int64_t)i;
    }
    return -1;
}

// ---------------------------------------------------------------------------
// Tarama penceresi yönetimi — büyük dosyalar için baş+kuyruk+PE-bölümleri
// (Kaynak: PyPackerDetect/entropy-map tarama bütçesi yaklaşımı)
// ---------------------------------------------------------------------------
struct ScanCtx {
    const uint8_t* d = nullptr;
    size_t n = 0;
    bool full = true;              // tüm dosya taranabilir
    std::vector<std::pair<size_t, size_t>> windows;  // [başlangıç, uzunluk)

    void init(const uint8_t* data, size_t size, const BinaryInfo* bin) {
        d = data; n = size;
        if (size <= 32 * 1024 * 1024) { windows.push_back({0, size}); return; }
        full = false;
        windows.push_back({0, 8 * 1024 * 1024});
        if (size > 8 * 1024 * 1024) windows.push_back({size - 8 * 1024 * 1024, 8 * 1024 * 1024});
        if (bin) {
            for (const auto& s : bin->sections) {
                if (s.rawoff < size && s.rawsize) {
                    size_t off = (size_t)s.rawoff, len = (size_t)std::min<uint64_t>(s.rawsize, size - s.rawoff);
                    if (len > 4 * 1024 * 1024) len = 4 * 1024 * 1024;   // bölüm başına 4MB bütçe
                    if (len) windows.push_back({off, len});
                }
            }
        }
    }
    // Pencere sınırlı arama: herhangi bir pencerede bulunca döner
    int64_t findAscii(const uint8_t* dd, size_t nn, const char* needle) const {
        if (full) return sss::findAscii(dd, nn, needle);
        for (auto& w : windows) {
            int64_t r = sss::findAscii(dd + w.first, w.second, needle);
            if (r >= 0) return r + (int64_t)w.first;
        }
        return -1;
    }
};

// ---------------------------------------------------------------------------
// ANDROID PAKETLEYİCİ SO-ad tablosu [DRX]
//   Kaynaklar: Fortinet "Android Packers" (libsecexe/libsecmain → Bangcle),
//   DragonJAR packing-unpacking.md (360 libjiagu, Baidu libbaiduprotect),
//   DexHunter dexname (libmobisecy1.zip → Tencent mobisec),
//   romainthomas.fr Legu analizi (libshella), BlackDex README (kuşak sınıfı)
// ---------------------------------------------------------------------------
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

} // namespace sss
} // namespace thanos

namespace thanos {
namespace sss {

// ===========================================================================
// PE KATMANI [D4/CFX/EAZ/NTR/SMA/UPX/VMP/THM/ENG/KPE/PYC/A3X/KUR/ASR/EMU]
// ===========================================================================

struct Adder {
    std::vector<SssMatch>* out;
    void operator()(const std::string& cat, const std::string& name, const std::string& ver, int conf,
                    const std::string& ev, const std::string& src, uint64_t off = 0) {
        SssMatch m;
        m.category = cat; m.name = name; m.version = ver; m.confidence = conf;
        m.evidence = ev; m.source = src; m.offset = off;
        out->push_back(std::move(m));
    }
};

// ---- .NET koruyucu parmak izi taraması -------------------------------------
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

// ---- Kurulum paketleri [KUR] — innoextract/innounp/unshield/lessmsi/NSIS ----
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

// ---- Klasik PE packer'ları [KPE] — unipacker YARA + sabit-ofset imzalar ----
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

// ---- PE katman topları ------------------------------------------------------
static void scanPe(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    scanDotNet(cx, bin, add);
    scanUpx(cx, bin, add);
    scanVmprotect(cx, bin, add);
    scanThemida(cx, bin, add);
    scanEnigma(cx, bin, add);
    scanMolebox(cx, bin, add);
    scanDrm(cx, bin, add);
    scanInstallers(cx, bin, add);
    scanPython(cx, bin, add);
    scanAutoit(cx, bin, add);
    scanAntiAnalysis(cx, bin, add);
    scanClassicPackers(cx, bin, add);
    scanElectron(cx, bin, add);
}

} // namespace sss
} // namespace thanos

namespace thanos {
namespace sss {

// ===========================================================================
// ZIP / APK / JAR KATMANI [DRX/JVM/KUR] — bağımlılıksız ZIP yürüyüşü
//   (dex2jar MultiDexFileReader + Apktool desenleri; local-header yürüyüşü)
// ===========================================================================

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
        thanos::up::gm::RncResult rr;
        if (thanos::up::gm::rnc_detect(d, n, &rr)) {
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

static void scanMachO(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    // UPX Mach-O: __upx bölümü + l_info (p_mach.cpp:1780-1899 "Pirates" taraması)
    for (const auto& s : bin.sections)
        if (s.name == "__upx" || s.name == "upx")
            add("UPX", "UPX Mach-O", "", 92, "bölüm: " + s.name,
                "upx p_mach.cpp + Mach-O __upx", 0);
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
} // namespace thanos

namespace thanos {
namespace sss {

// ===========================================================================
// DEEP FULL-SWEEP HARVEST katmanı [HRV] — v5.0
//   70.866 deponun tamamının satır-satır süpürülmesinden hasat edilen:
//     1. harvest_master.sig — yeni imzalar (YARA + userdb kökenli, dedup'lu)
//     2. kHarvestNames     — yeni packer belirteçleri (≥2 depo teyitli)
//   Her eşleşme kaynak depoyu ve teyit sayısını kanıt olarak taşır.
// ===========================================================================

// harvest_master.sig yol çözümleme (exe-dizini + cwd — main.cpp mantığı)
static std::string harvestDbCandidates() {
    std::vector<std::string> dirs;
    {
        char buf[1024] = {0};
#ifdef _WIN32
        DWORD n = GetModuleFileNameA(nullptr, buf, sizeof buf - 1);
        (void)n;
#else
        ssize_t n = readlink("/proc/self/exe", buf, sizeof buf - 1);
        if (n > 0) buf[n] = 0; else buf[0] = 0;
#endif
        std::string a = buf;
        size_t s = a.find_last_of("/\\");
        if (s != std::string::npos) dirs.push_back(a.substr(0, s) + "/signatures");
    }
    dirs.push_back("./signatures");
    dirs.push_back("../signatures");
    for (auto& d : dirs) {
        std::string p = d + "/harvest_master.sig";
        FILE* f = fopen(p.c_str(), "rb");
        if (f) { fclose(f); return p; }
    }
    return std::string();
}

// Tembel yüklenen harvest imza motoru (thread-safe, bir kez)
static SigEngine* harvestEngine(size_t* sigCount = nullptr) {
    static SigEngine* eng = nullptr;
    static size_t count = 0;
    static std::once_flag once;
    std::call_once(once, [] {
        std::string p = harvestDbCandidates();
        if (p.empty()) return;
        eng = new SigEngine();
        int n = eng->load(p);
        if (n < 0) { delete eng; eng = nullptr; }
        else count = (size_t)n;
    });
    if (sigCount) *sigCount = count;
    return eng;
}

// aile adı → DEEP kategori kodu (harvest imza adı öneklerinden)
static const char* harvestCat(const std::string& fam) {
    static const struct { const char* fam; const char* cat; } M[] = {
        {"VMProtect", "VMP"}, {"Themida", "THM"}, {"WinLicense", "THM"},
        {"Enigma", "ENG"}, {"ConfuserEx", "CFX"}, {"Eazfuscator", "EAZ"},
        {".NET Reactor", "NTR"}, {"SmartAssembly", "SMA"}, {"de4dot", "D4"}, {"dnSpy", "D4"},
        {"UPX", "UPX"}, {"ASPack", "KPE"}, {"ASProtect", "KPE"}, {"Armadillo", "KPE"},
        {"EXECryptor", "KPE"}, {"PECompact", "KPE"}, {"Petite", "KPE"}, {"tElock", "KPE"},
        {"MPRESS", "KPE"}, {"NSPack", "KPE"}, {"Upack", "KPE"}, {"FSG", "KPE"}, {"MEW", "KPE"},
        {"MoleBox", "KPE"}, {"NeoLite", "KPE"}, {"PELock", "KPE"}, {"SVKP", "KPE"},
        {"PESpin", "KPE"}, {"StarForce", "KPE"}, {"SafeDisc", "KPE"}, {"SecuROM", "KPE"},
        {"HackShield", "KPE"}, {"Obsidium", "KPE"}, {"ZProtect", "KPE"}, {"ACProtect", "KPE"},
        {"WWPack", "KPE"}, {"PEBundle", "KPE"}, {"PEPack", "KPE"}, {"RLPack", "KPE"},
        {"EPack", "KPE"}, {"XPack", "KPE"}, {"VPacker", "KPE"}, {"Yoda", "KPE"},
        {"JDPack", "KPE"}, {"LZMA", "KPE"}, {"LZMAT", "KPE"}, {"Agile.NET", "D4"},
        {"Babel", "D4"}, {"Goliath", "D4"}, {"Dotfuscator", "D4"}, {"Crypto Obfuscator", "D4"},
        {"Spices", "D4"}, {"Xenocode", "D4"}, {"CodeVeil", "D4"}, {"DNGuard", "D4"},
        {"ILProtector", "D4"}, {"MaxtoCode", "D4"}, {"Yano", "D4"}, {"Obfuscar", "D4"},
        {"PyInstaller", "PYC"}, {"PyArmor", "PYC"}, {"py2exe", "PYC"}, {"Nuitka", "PYC"},
        {"Electron", "ASR"}, {"ASAR", "ASR"}, {"bytenode", "ASR"}, {"Hermes", "ASR"},
        {"V8 JSC", "ASR"}, {"JSFuck", "JS"}, {"obfuscator.io", "JS"}, {"jjencode", "JS"},
        {"aaencode", "JS"}, {"Dean Edwards", "JS"}, {"webpack", "JS"},
        {"Java Class", "JVM"}, {"Allatori", "JVM"}, {"Zelix", "JVM"}, {"ProGuard", "JVM"},
        {"DashO", "JVM"}, {"Stringer", "JVM"},
        {"DEX", "DRX"}, {"ODEX", "DRX"}, {"APK", "DRX"}, {"dex2jar", "DRX"}, {"DexHunter", "DRX"},
        {"360 Jiagu", "DRX"}, {"Bangcle", "DRX"}, {"Ijiami", "DRX"}, {"Tencent Legu", "DRX"},
        {"Baidu", "DRX"}, {"Yidun", "DRX"}, {"Dingxiang", "DRX"}, {"Nagain", "DRX"},
        {"Mobisec", "DRX"}, {"PayEgis", "DRX"}, {"Alibaba", "DRX"}, {"Android Jiagu", "DRX"},
        {"AutoIt", "A3X"}, {"AutoHotKey", "A3X"},
        {"NSIS", "KUR"}, {"Inno Setup", "KUR"}, {"InstallShield", "KUR"}, {"MSI", "KUR"},
        {"SFX", "KUR"}, {"Wise", "KUR"}, {"7-Zip SFX", "KUR"}, {"WinRAR SFX", "KUR"},
        {"wxapkg", "WXA"}, {"WeChat", "WXA"},
        {"TRX", "IOT"}, {"U-Boot", "IOT"}, {"SquashFS", "IOT"}, {"CramFS", "IOT"},
        {"JFFS2", "IOT"}, {"YAFFS", "IOT"}, {"Binwalk", "IOT"},
        {"Unity", "OYN"}, {"RenPy", "OYN"}, {"RPG Maker", "OYN"}, {"Godot", "OYN"}, {"Unreal", "OYN"},
        {"Unknown Crypter", "KPE"}, {"Unknown Packer", "KPE"}, {"Unknown Protector", "KPE"},
        {"Unknown Obfuscator", "JS"}, {"SFX Archive", "KUR"},
    };
    for (auto& m : M)
        if (fam.compare(0, strlen(m.fam), m.fam) == 0) return m.cat;
    return "SRB";
}

// ---------------------------------------------------------------------------
// Hasat belirteç FP dura-listesi (harvest_build.cpp TOKEN_STOP ile aynı)
// ---------------------------------------------------------------------------
static std::unordered_set<std::string>& sssTokenStop() {
    static std::unordered_set<std::string> s;
    return s;
}

static void scanHarvest(const ScanCtx& cx, const BinaryInfo& bin, Adder add) {
    // ---- 1) imza katmanı: harvest_master.sig ------------------------------
    size_t hsCount = 0;
    SigEngine* eng = harvestEngine(&hsCount);
    if (eng && hsCount) {
        std::vector<Match> ms;
        if (bin.entryFileOff != (uint64_t)-1)
            ms = eng->matchEP(bin);
        if (ms.size() < 24) {
            auto full = eng->matchFullFile(bin, 32 * 1024 * 1024);
            for (auto& m : full) {
                bool dup = false;
                for (auto& e : ms) if (e.name == m.name) { dup = true; break; }
                if (!dup) ms.push_back(m);
                if (ms.size() >= 24) break;
            }
        }
        if (ms.size() > 24) ms.resize(24);
        for (auto& m : ms) {
            // aile: imza adının öneki ("ConfuserEx [Rule]" → "ConfuserEx")
            std::string fam = m.name;
            size_t sp = fam.find_first_of(" [(");
            if (sp != std::string::npos && sp >= 3) fam = fam.substr(0, sp);
            while (!fam.empty() && fam.back() == ' ') fam.pop_back();
            char ev[160];
            snprintf(ev, sizeof ev, "harvest imzası @+0x%llX (%zu bayt)",
                     (unsigned long long)m.offset, m.length ? m.length : 0);
            add(harvestCat(fam), fam, "", (int)std::min(96.0, 72.0 + m.confidence / 4.0),
                ev, "DEEP-sweep/" + m.detail.substr(0, 60), m.offset);
        }
    }
    // ---- 2) belirteç katmanı: kHarvestNames (≥2 depo teyitli) -------------
    // FP kalkanı (üretim tarafıyla aynı liste — eski .inc'ler için güvence):
    // sözlük kelimeleri ("packed" → "unpacked" içinde eşleşir!) ve genel
    // uzantılar (".apk", "asar") tespit kanıtı DEĞİLDİR.
    static const bool _stopInit = []() {
        for (const char* w : {
            "packed","packer","packers","packing","pack","packs","protector",
            "protection","protect","protected","crypter","crypt","crypted",
            "encrypted","encryption","obfuscator","obfuscated","obfuscate",
            "obfuscation","installer","installation","install","installed",
            "compression","compressed","compress","archive","archiver",
            "entropy","detection","detector","detect","signature","signatures",
            "unpack","unpacker","unpacking","unpacked","wrapper","runtime",
            "loader","downloader","injector","binder","patch","patcher",
            "sfx","msi","zip","rar","tar","gz","bz2","xz","7z","apk","jar",
            "dex","asar","aab","exe","dll","class","war","ear","deb","rpm",
            "bin","txt","log","dat","py","js","ts","json","xml","html","css",
            "png","jpg","pdf","doc","java","python","javascript","node",
            "nodejs","die","file","files","data","test","demo","sample",
            "example","version","string","strings","name","names","vm",
            "virtualized","virtualization",
        }) sssTokenStop().insert(w);
        return true;
    }();
    (void)_stopInit;
    for (const auto& h : kHarvestNames) {
        // küçük-harf dura-liste denetimi (+ ".apk" biçimi)
        std::string lowTk = h.token;
        for (auto& ch : lowTk) ch = char(tolower((unsigned char)ch));
        bool bad = sssTokenStop().count(lowTk) > 0;
        if (!bad && lowTk.size() > 1 && lowTk[0] == '.' && lowTk.size() <= 6)
            bad = sssTokenStop().count(lowTk.substr(1)) > 0;
        if (bad) continue;
        // saf [A-Za-z0-9] belirteçler yalnız kelime-başında eşleşir
        // ("packed" → "unpacked" yanlış vuruşunu keser)
        bool pureAlnum = true;
        for (const char* p = h.token; *p; ++p)
            if (!isalnum((unsigned char)*p)) { pureAlnum = false; break; }
        int64_t off = -1;
        if (pureAlnum) {
            size_t tl = strlen(h.token);
            for (size_t pos = 0; pos + tl <= cx.n; ++pos) {
                if (memcmp(cx.d + pos, h.token, tl) != 0) continue;
                if (pos > 0 && isalnum((unsigned char)cx.d[pos - 1])) continue;   // kelime içi
                if (pos + tl < cx.n && isalnum((unsigned char)cx.d[pos + tl])) continue;
                off = (int64_t)pos; break;
            }
        } else {
            off = cx.findAscii(cx.d, cx.n, h.token);
        }
        if (off < 0) continue;
        // .NET bölüm adları / dizeler tabanlı belirteçler 4+ karakter
        int conf = std::min(92, 52 + h.repos * 4);
        char ev[192];
        snprintf(ev, sizeof ev, "belirteç '%s' @+0x%llX", h.token, (unsigned long long)off);
        add(h.cat, h.family, "", conf, ev,
            std::string("DEEP-sweep (") + std::to_string(h.repos) + " depo teyitli)",
            (uint64_t)off);
    }
}

} // namespace sss

SssResult SssEngine::run(const BinaryInfo& bin) {
    SssResult res;
    res.ran = true;
    const Bytes& data = bin.data;
    if (data.empty()) return res;

    sss::ScanCtx cx;
    cx.init(data.data(), data.size(), &bin);
    std::vector<SssMatch> all;
    sss::Adder add{&all};

    // ---- katman zinciri ----
    std::vector<std::string> layers;
    layers.push_back(bin.isPE ? (bin.is64 ? "PE64" : "PE32") :
                    bin.isELF ? (bin.is64 ? "ELF64" : "ELF32") :
                    bin.isMachO ? "Mach-O" : "dosya");

    // ---- yönlendirme ----
    if (bin.isPE) {
        layers.push_back(bin.isDotNet ? ".NET" : "native");
        sss::scanPe(cx, bin, add);
    } else if (bin.isELF) {
        sss::scanElf(cx, bin, add);
        sss::scanUpx(cx, bin, add);
        sss::scanVmprotect(cx, bin, add);
    } else if (bin.isMachO) {
        sss::scanMachO(cx, bin, add);
    }
    // ---- biçimden bağımsız EOF-anchored / tarama-tabanlı katmanlar (her dosyada) ----
    sss::scanInstallers(cx, bin, add);     // Inno@0x30 / NSIS / ISc( / MSI / SFX / PECompact
    sss::scanPython(cx, bin, add);         // MEI cookie (EOF) / py2exe / PyArmor / Nuitka
    sss::scanAutoit(cx, bin, add);         // AU3Sig / EOF-8 / gövde işaretleri
    sss::scanZipLayer(cx, add);
    sss::scanStandalone(cx, bin.path, add);
    sss::scanFirmware(cx, add);
    sss::scanTextJs(cx, add);
    if (!bin.isPE && !bin.isELF && !bin.isMachO)
        sss::scanUpx(cx, bin, add);
    // ---- DEEP FULL-SWEEP hasat katmanı (v5.0): 70.866 depo süpürmesi ----
    sss::scanHarvest(cx, bin, add);
    // ---- GOD MOD SSS TIER (796-depo denetimi): de4dot/ConfuserEx/VMP-EP/Themida/
    //      JVM/Android/Electron/Kurulum/Oyun/Firmware/PyArmor/EVB/Steam katmanı ----
    for (auto& m : up::gmd::detectExtras(bin))
        all.push_back(std::move(m));

    // ---- puanlama ----
    // kategori grupları: packer-anlamı olanlar skoru yukarı çeker
    auto isPackerCat = [](const std::string& c) {
        return c == "VMP" || c == "THM" || c == "ENG" || c == "CFX" || c == "EAZ" ||
               c == "NTR" || c == "SMA" || c == "D4" || c == "UPX" || c == "KPE" ||
               c == "EMU" || c == "PYC" || c == "ASR" || c == "JS" || c == "A3X" || c == "DEV";
    };
    int best = 0; std::string primary;
    std::vector<std::string> cats;
    for (const auto& m : all) {
        if (m.confidence > best) { best = m.confidence; primary = m.name; }
        bool seen = false;
        for (auto& c : cats) if (c == m.category) { seen = true; break; }
        if (!seen) cats.push_back(m.category);
    }
    // packedScore: packer-kategorili en yüksek güven + ek bulgu bonusu
    int packerBest = 0;
    size_t packerHits = 0;
    for (const auto& m : all) {
        if (!isPackerCat(m.category)) continue;
        if (m.confidence > packerBest) packerBest = m.confidence;
        if (m.confidence >= 70) ++packerHits;
    }
    res.packedScore = packerBest;
    if (packerHits >= 2 && res.packedScore < 98) res.packedScore = std::min(100, res.packedScore + 4);
    if (packerHits >= 4 && res.packedScore < 100) res.packedScore = std::min(100, res.packedScore + 3);

    res.matches = std::move(all);
    res.primary = primary;
    res.categories = cats.size();
    // zincir: PE > .NET > ConfuserEx
    for (const auto& m : res.matches) {
        if (isPackerCat(m.category) && m.confidence >= 85) {
            layers.push_back(m.name);
            break;
        }
    }
    std::string chain;
    for (size_t i = 0; i < layers.size(); ++i) chain += (i ? " > " : "") + layers[i];
    res.chain = chain;
    return res;
}

SssResult SssEngine::run(const Bytes& data, const std::string& fileName) {
    BinaryInfo bin;
    bin.path = fileName;
    bin.data = data;
    bin.fmt = detectFormat(data);
    bin.isPE = bin.fmt == FileFormat::PE32 || bin.fmt == FileFormat::PE32_PLUS;
    bin.isELF = bin.fmt == FileFormat::ELF32 || bin.fmt == FileFormat::ELF64;
    bin.isMachO = bin.fmt == FileFormat::MACHO32 || bin.fmt == FileFormat::MACHO64 ||
                  bin.fmt == FileFormat::MACHO_FAT;
    bin.is64 = bin.fmt == FileFormat::PE32_PLUS || bin.fmt == FileFormat::ELF64 ||
               bin.fmt == FileFormat::MACHO64;
    // GOD MOD: PE için TAM ayrıştırma (bölümler + EP dosya-ofseti + importlar —
    // detectExtras'in VMP-EP/PACKER_INFO/Themida merdiveni buna dayanır)
    if (bin.isPE) {
        BinaryInfo full;
        parseBinary(fileName, data, full);
        // yalnız zenginleştirme: kalan alanlar aynı kalsın
        bin.sections = std::move(full.sections);
        bin.imports = std::move(full.imports);
        bin.totalImports = full.totalImports;
        bin.entryRva = full.entryRva;
        bin.entryFileOff = full.entryFileOff;
        bin.entrySection = full.entrySection;
        bin.isDotNet = full.isDotNet;
        bin.machine = full.machine;
        bin.isDLL = full.isDLL;
    }
    // ELF ayrıştırma (bölüm adları + bölüm tablosu varlığı — hafif yürüyüş)
    if (bin.isELF && data.size() >= 64) {
        uint8_t cls = data[4];
        uint16_t e_shnum = 0; uint64_t e_shoff = 0;
        if (cls == 2) {  // ELF64
            memcpy(&e_shoff, data.data() + 0x28, 8);
            memcpy(&e_shnum, data.data() + 0x3C, 2);
        } else {         // ELF32
            memcpy(&e_shoff, data.data() + 0x20, 4);
            memcpy(&e_shnum, data.data() + 0x30, 2);
        }
        bin.entryInSectionTable = (e_shnum != 0 && e_shoff != 0);
        bin.elfSectionInfoValid = true;
        if (bin.entryInSectionTable) {
            uint16_t e_shentsize = 0, shstrIdx = 0;
            if (cls == 2) { memcpy(&e_shentsize, data.data() + 0x3A, 2); memcpy(&shstrIdx, data.data() + 0x3E, 2); }
            else { memcpy(&e_shentsize, data.data() + 0x2E, 2); memcpy(&shstrIdx, data.data() + 0x32, 2); }
            size_t shent = (cls == 2) ? 64 : 40;
            if (e_shentsize >= shent && e_shoff + (uint64_t)e_shnum * e_shentsize <= data.size()) {
                // shstrtab: isim tablosu
                const uint8_t* shstr = nullptr; size_t shstrSize = 0;
                if (shstrIdx < e_shnum) {
                    const uint8_t* sh = data.data() + e_shoff + (size_t)shstrIdx * e_shentsize;
                    uint64_t off = 0, sz = 0;
                    if (cls == 2) { memcpy(&off, sh + 24, 8); memcpy(&sz, sh + 32, 8); }
                    else { uint32_t o2, s2; memcpy(&o2, sh + 16, 4); memcpy(&s2, sh + 20, 4); off = o2; sz = s2; }
                    if (off + sz <= data.size()) { shstr = data.data() + off; shstrSize = (size_t)sz; }
                }
                for (uint16_t i = 0; i < e_shnum && i < 96; ++i) {
                    const uint8_t* sh = data.data() + e_shoff + (size_t)i * e_shentsize;
                    SectionInfo si;
                    uint32_t nameOff = 0; memcpy(&nameOff, sh, 4);
                    if (shstr && nameOff < shstrSize)
                        si.name.assign((const char*)shstr + nameOff,
                                       strnlen((const char*)shstr + nameOff, shstrSize - nameOff));
                    if (cls == 2) {
                        uint64_t flags; memcpy(&flags, sh + 8, 8);
                        memcpy(&si.vaddr, sh + 16, 8); memcpy(&si.rawoff, sh + 24, 8);
                        memcpy(&si.vsize, sh + 32, 8); memcpy(&si.rawsize, sh + 40, 8);
                        si.flags = (uint32_t)flags;
                    } else {
                        uint32_t fl, ad, of, sz2;
                        memcpy(&fl, sh + 4, 4); memcpy(&ad, sh + 12, 4);
                        memcpy(&of, sh + 16, 4); memcpy(&sz2, sh + 20, 4);
                        si.flags = fl; si.vaddr = ad; si.rawoff = of; si.vsize = sz2; si.rawsize = sz2;
                    }
                    bin.sections.push_back(si);
                }
            }
        }
    }
    // PE ayrıştırma (bölüm/import/isDotNet için) — parsers.cpp'nin hafif öykünücü adımı
    // yerine kendi hızlı PE yürüyüşümüz:
    if (bin.isPE && data.size() >= 0x40) {
        uint32_t lfanew; memcpy(&lfanew, data.data() + 0x3C, 4);
        if (lfanew + 24 + 224 <= data.size()) {
            uint16_t nsec; memcpy(&nsec, data.data() + lfanew + 6, 2);
            uint16_t optSize; memcpy(&optSize, data.data() + lfanew + 20, 2);
            const uint8_t* opt = data.data() + lfanew + 24;
            uint16_t magic; memcpy(&magic, opt, 2);
            bool plus = (magic == 0x20B);
            size_t ddBase = plus ? 112 : 96;
            // ComDescriptor (dd[14]) → .NET
            if (lfanew + 24 + ddBase + 14 * 8 + 8 <= data.size()) {
                uint32_t clrRva, clrSize;
                memcpy(&clrRva, opt + ddBase + 14 * 8, 4);
                memcpy(&clrSize, opt + ddBase + 14 * 8 + 4, 4);
                bin.isDotNet = clrRva != 0 && clrSize != 0;
            }
            // bölümler
            size_t secOff = lfanew + 24 + optSize;
            if (nsec && nsec < 96 && secOff + (size_t)nsec * 40 <= data.size()) {
                for (uint16_t i = 0; i < nsec; ++i) {
                    const uint8_t* sh = data.data() + secOff + (size_t)i * 40;
                    SectionInfo s;
                    char nm[9]; memcpy(nm, sh, 8); nm[8] = 0;
                    s.name = nm;
                    uint32_t chars; memcpy(&chars, sh + 36, 4);
                    s.peExec = (chars & 0x20000000) != 0;
                    s.peWrite = (chars & 0x80000000) != 0;
                    s.peRead = (chars & 0x40000000) != 0;
                    memcpy(&s.vsize, sh + 8, 4); memcpy(&s.vaddr, sh + 12, 4);
                    memcpy(&s.rawsize, sh + 16, 4); memcpy(&s.rawoff, sh + 20, 4);
                    bin.sections.push_back(s);
                }
            }
            uint32_t fileAlign = 0x200;
            if (lfanew + 24 + 36 <= data.size()) memcpy(&fileAlign, opt + 36, 4);
            bin.fileAlignment = fileAlign;
        }
    }
    return run(bin);
}

size_t SssEngine::knowledgePointCount() {
    size_t n = 0;
    n += sizeof(sss::kAndroidSo) / sizeof(sss::kAndroidSo[0]);
    n += sizeof(sss::kPycMagics) / sizeof(sss::kPycMagics[0]);
    n += sizeof(sss::kHermesVers) / sizeof(sss::kHermesVers[0]);
    n += sizeof(sss::kFwMagics) / sizeof(sss::kFwMagics[0]);
    n += sizeof(sss::kDotNetSigs) / sizeof(sss::kDotNetSigs[0]);
    n += sizeof(sss::kDotNetConsts) / sizeof(sss::kDotNetConsts[0]);
    n += sizeof(sss::kConfuserQwords) / sizeof(sss::kConfuserQwords[0]);
    n += sizeof(sss::kAntiDebugPatterns) / sizeof(sss::kAntiDebugPatterns[0]);
    n += sizeof(sss::kJavaObfSigs) / sizeof(sss::kJavaObfSigs[0]);
    // v5.0: DEEP FULL-SWEEP hasat bilgi noktaları
    n += sizeof(kHarvestNames) / sizeof(kHarvestNames[0]);
    size_t hsCount = 0;
    sss::harvestEngine(&hsCount);
    n += hsCount;
    return n;
}

// v5.0: hasat katmanı istatistikleri (--info ve WebGUI için)
size_t SssEngine::harvestSigCount() {
    size_t c = 0;
    sss::harvestEngine(&c);
    return c;
}
size_t SssEngine::harvestNameCount() {
    return sizeof(kHarvestNames) / sizeof(kHarvestNames[0]);
}

std::string SssEngine::harvestTopToken(std::string* fam, std::string* cat) {
    const decltype(kHarvestNames)* tbl = &kHarvestNames;
    size_t n = sizeof(kHarvestNames) / sizeof(kHarvestNames[0]);
    if (!n) return std::string();
    const auto* best = &(*tbl)[0];
    for (size_t i = 1; i < n; ++i)
        if ((*tbl)[i].repos > best->repos) best = &(*tbl)[i];
    if (fam) *fam = best->family;
    if (cat) *cat = best->cat;
    return best->token;
}

bool SssEngine::harvestFirstSig(std::string* fam, std::vector<uint8_t>* pattern) {
    size_t n = 0;
    SigEngine* eng = sss::harvestEngine(&n);
    if (!eng || !n || eng->records().empty()) return false;
    const SigRecord& rec = eng->records()[0];
    if (fam) {
        std::string f = rec.name;
        size_t sp = f.find_first_of(" [(");
        if (sp != std::string::npos && sp >= 3) f = f.substr(0, sp);
        while (!f.empty() && f.back() == ' ') f.pop_back();
        *fam = f;
    }
    if (pattern) {
        pattern->clear();
        for (uint16_t t : rec.tokens) pattern->push_back((uint8_t)(t & 0xFF));
    }
    return pattern == nullptr || pattern->size() >= 8;
}

// ---------------------------------------------------------------------------
// Raporlama
// ---------------------------------------------------------------------------
std::string sssReportText(const SssResult& s, const std::string& fileName) {
    std::string out;
    char buf[256];
    snprintf(buf, sizeof buf, "\n\033[1mTHANOS v5.0 — GOD MOD SSS TIER\033[0m — %s\n", fileName.c_str());
    out += buf;
    snprintf(buf, sizeof buf, "  Katman zinciri : %s\n", s.chain.c_str());
    out += buf;
    snprintf(buf, sizeof buf, "  DEEP kapsam    : %zu kategori / %zu tespit\n", s.categories, s.matches.size());
    out += buf;
    snprintf(buf, sizeof buf, "  Packed skoru   : %d/100\n", s.packedScore);
    out += buf;
    if (s.matches.empty()) {
        out += "  (SSS katmanı tespit üretmedi — temiz/desteklenmeyen biçim)\n";
    }
    for (const auto& m : s.matches) {
        const char* cc = m.confidence >= 90 ? "\033[31m" : m.confidence >= 75 ? "\033[33m" : "\033[90m";
        snprintf(buf, sizeof buf, "  [%s] %s%-44s\033[0m %s\n", m.category.c_str(), cc,
                 (m.name + (m.version.empty() ? "" : " (" + m.version + ")")).substr(0, 70).c_str(),
                 m.evidence.c_str());
        out += buf;
    }
    return out;
}

std::string sssReportJson(const SssResult& s) {
    std::string out = "{\"ran\":";
    out += s.ran ? "true" : "false";
    out += ",\"chain\":\"" + s.chain + "\"";
    out += ",\"primary\":\"" + s.primary + "\"";
    {
        char b[32]; snprintf(b, sizeof b, "%d", s.packedScore); out += ",\"packed_score\":" + std::string(b);
        snprintf(b, sizeof b, "%zu", s.categories); out += ",\"categories\":" + std::string(b);
    }
    out += ",\"matches\":[";
    for (size_t i = 0; i < s.matches.size(); ++i) {
        const auto& m = s.matches[i];
        // JSON kaçış — basit ama yeterli (kanıt dizeleri denetimli üretilir)
        auto esc = [](const std::string& x) {
            std::string r;
            for (char c : x) {
                if (c == '"' || c == '\\') r += '\\';
                if ((unsigned char)c >= 32) r += c;
            }
            return r;
        };
        char off[32]; snprintf(off, sizeof off, "%llu", (unsigned long long)m.offset);
        out += (i ? "," : "");
        out += "{\"cat\":\"" + esc(m.category) + "\",\"name\":\"" + esc(m.name) +
               "\",\"ver\":\"" + esc(m.version) + "\",\"conf\":" + std::to_string(m.confidence) +
               ",\"ev\":\"" + esc(m.evidence) + "\",\"src\":\"" + esc(m.source) +
               "\",\"off\":" + off + "}";
    }
    out += "]}";
    return out;
}

} // namespace thanos
