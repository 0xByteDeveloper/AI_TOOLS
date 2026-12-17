// ============================================================================
// up_gm_formats.hpp — GOD MOD SSS TIER biçim motorları (796-depo denetimi)
// Her motor kaynak disiplinli: spec_A/B/C/D/E/F/G/H (scripts/gm/spec_*.md)
// ============================================================================
#pragma once
#include "up_algo.hpp"
#include "gm_crypto.hpp"
#include <string>
#include <vector>

namespace thanos { namespace up { namespace gm {

using gmc::Bytes;

// ============================================================ EVB (Enigma VB)
// mos9527/evbunpack semantiği: EVB\0 + VFS ağacı + aPLib + parçalı akış
struct EvbFile { std::string path; size_t originalSize, storedSize; size_t dataOff; };
struct EvbResult {
    bool ok = false;
    std::string error, detail;
    std::string variant;                 // "10_70" | "9_70" | "7_80"
    std::vector<EvbFile> files;
    size_t written = 0, decompressed = 0;
};
bool evb_detect(const uint8_t* d, size_t n, std::string* variantOut = nullptr);
bool evb_extract(const uint8_t* d, size_t n, const std::string& outDir, EvbResult* r = nullptr);
// aPLib (EVB/XPACK/PECompact ortak — EVBExtractor/aplib.py + vrdons Rust portu)
bool aplib_decompress(const uint8_t* src, size_t srcLen, Bytes& out, bool strictHeader = false);

// ============================================================ aPLib (AP32)
// ============================================================ AutoIt A3X
// fossabot/myAut2Exe + autoit_ripper semantiği (EA05 MT19937 / EA06 RANROT-B)
struct A3xFile { std::string path; bool isScript = false; bool compressed = false;
                 size_t uncSize = 0; Bytes data; uint32_t crc = 0; };
struct A3xResult {
    bool ok = false;
    std::string error, detail;           // detail: "EA05 v3.x" | "EA06 v3.2.6+" | ...
    std::vector<A3xFile> files;
    size_t written = 0;
};
bool a3x_detect(const uint8_t* d, size_t n);
bool a3x_extract(const uint8_t* d, size_t n, const std::string& outDir, A3xResult* r = nullptr);

// ============================================================ PyArmor v8 (1shot)
// Lil-House/Pyarmor-Static-Unpack-1shot semantiği
struct PyArmorResult {
    bool ok = false;
    std::string error, detail;
    std::string pyVer;                   // "3.8" gibi
    size_t blobs = 0, written = 0;
    Bytes aesKey;                        // rapor: runtime_aes_key
    std::vector<std::pair<std::string, Bytes>> outputs; // (isim, marshal akışı)
};
bool pyarmor_v8_detect(const uint8_t* d, size_t n);
bool pyarmor_v8_unpack(const uint8_t* d, size_t n, const Bytes& runtimeBin,
                       const std::string& outDir, PyArmorResult* r = nullptr);

// ============================================================ Steam DRM
// atom0s/Steamless semantiği: .bind + SteamXor + XTEA + AES-256-CBC
struct SteamResult {
    bool ok = false;
    std::string error, detail;           // "v3.1 x64" gibi
    uint32_t appId = 0;
    uint64_t oep = 0;
    Bytes payload;                       // çözülmüş kod bölümü (opsiyonel)
};
bool steam_detect(const uint8_t* d, size_t n);
bool steam_unpack(const uint8_t* d, size_t n, SteamResult* r = nullptr);

// ============================================================ Hermes HBC + bytenode + CRX3
struct HbcResult {
    bool ok = false;
    std::string error, detail;           // "HBC 96" gibi
    uint32_t version = 0;
    size_t functionCount = 0, stringCount = 0;
    uint64_t fileLength = 0;
    bool sha1FooterValid = false;
};
bool hbc_detect(const uint8_t* d, size_t n, HbcResult* r = nullptr);
bool bytenode_detect(const uint8_t* d, size_t n, std::string* detail = nullptr);
bool crx3_detect(const uint8_t* d, size_t n, std::string* detail = nullptr);

// ============================================================ Kurulum paketleri
// Inno (innoextract) · NSIS (nsis-rs/7z) · InstallShield CAB (unshield)
// MSI/CFB (lessmsi) · MSCF · InstallScript .inx (jte)
struct InnoResult { bool ok = false; std::string version, unicode, detail; };
bool inno_detect(const uint8_t* d, size_t n, InnoResult* r = nullptr);
struct NsisResult { bool ok = false; std::string detail; uint32_t flags = 0; size_t hdrLen = 0, dataLen = 0; };
bool nsis_detect(const uint8_t* d, size_t n, NsisResult* r = nullptr);
struct IscResult { bool ok = false; std::string detail; int major = 0; size_t fileCount = 0; };
bool isc_detect(const uint8_t* d, size_t n, IscResult* r = nullptr);
struct MsiResult { bool ok = false; std::string detail; size_t streams = 0, cabs = 0; };
bool msi_cfb_detect(const uint8_t* d, size_t n, MsiResult* r = nullptr);
bool mscf_detect(const uint8_t* d, size_t n, std::string* detail = nullptr);
bool inx_detect(const uint8_t* d, size_t n, std::string* detail = nullptr);

// ============================================================ Oyun motoru biçimleri
struct GameResult { bool ok = false; std::string family, detail; };
bool game_detect(const uint8_t* d, size_t n, GameResult* r = nullptr);
// IL2CPP metadata sürüm tablosu (djkaty UnityHeaders)
std::string il2cpp_version_to_unity(int v, const uint8_t* meta, size_t n);

// ============================================================ Firmware
struct FwResult { bool ok = false; std::string format, detail; };
bool fw_detect(const uint8_t* d, size_t n, FwResult* r = nullptr);
bool uimage_parse(const uint8_t* d, size_t n, std::string* detail = nullptr);
bool avb_detect(const uint8_t* d, size_t n, std::string* detail = nullptr);
// D-Link SHRS / encrpted_img çözücüleri (nmatt0/moria scheme.cpp anahtarları)
bool dlink_shrs_decrypt(const uint8_t* d, size_t n, Bytes& out, std::string* detail = nullptr);
bool dlink_encimg_decrypt(const uint8_t* d, size_t n, Bytes& out, std::string* detail = nullptr);

// ============================================================ Android (DEX/APK)
struct DexHit { size_t off = 0, size = 0; bool mapValid = false; std::string note; };
struct AndroidResult {
    bool ok = false;
    std::string detail;
    std::vector<DexHit> dexes;
    size_t filesWritten = 0;
};
// frida-dexdump semantiği: magic taraması + map_list doğrulama + onarım
bool dex_carve(const uint8_t* d, size_t n, std::vector<DexHit>& hits, bool deep = false);
bool dex_repair(Bytes& dex);             // SHA1+adler32 yeniden damgala (eBPFDexDumper fix_dex)
// jadx JadxZipParser semantiği: EOCD geriye tarama + CD yürüyüşü
struct ZipEntry { std::string name; uint16_t method = 0; size_t compSize = 0, uncompSize = 0, lfhOff = 0; };
bool zip_parse(const uint8_t* d, size_t n, std::vector<ZipEntry>& out, std::string* detail = nullptr);
// APK imza bloğu (v2 0x7109871a / v3 0xf05368c0)
bool apk_sigblock(const uint8_t* d, size_t n, std::string* detail = nullptr);
// Android paketleyici saplama-sınıf tespiti (dumpDex PackerInfo tablosu)
std::string android_packer_from_dex(const uint8_t* dex, size_t n);

// ============================================================ wxapkg PC şifre çözme
// KillWxapkg/BlackTrace: "V1MMWX" + PBKDF2-HMAC-SHA1(saltiest,1000,32) + AES-256-CBC + XOR kuyruk
struct WxaDecryptResult { bool ok = false; std::string error, wxid; Bytes plain; };
bool wxapkg_pc_decrypt(const uint8_t* d, size_t n, const std::string& wxid,
                       WxaDecryptResult* r = nullptr);

// ============================================================ XPACK (eschweiler statik)
struct XpackResult { bool ok = false; std::string error, detail; Bytes out; };
bool xpack_unpack(const uint8_t* d, size_t n, XpackResult* r = nullptr);

// ============================================================ repkg (Wallpaper Engine)
struct RepkgResult { bool ok = false; std::string detail; size_t entries = 0; };
bool repkg_detect(const uint8_t* d, size_t n, RepkgResult* r = nullptr);

// ============================================================ RNC (Rob Northen Compression)
// Kaynak: aybe/RNCUnpacker (rnc.cpp — Simon Tatham, MIT) — P03 el denetimi
struct RncResult {
    bool ok = false;
    int version = 0;              // 1 veya 2
    uint32_t rawSize = 0;         // BE +4
    uint32_t packedSize = 0;      // BE +8
    uint16_t rawCrc = 0;          // BE +12
    uint16_t packedCrc = 0;       // BE +14
    uint8_t leeway = 0;           // +16
    uint8_t chunks = 0;           // +17
    bool packedCrcValid = false;
    bool truncated = false;
    std::string detail;
};
bool rnc_detect(const uint8_t* d, size_t n, RncResult* r = nullptr);
// v1 tam açma (3 Huffman tablosu + LZ77 geri-kopya + çift CRC16)
bool rnc1_unpack(const uint8_t* input, size_t n, Bytes& out, std::string* err = nullptr);

// ============================================================ VMP statik (notsnakesilent/VMPStatic)
struct VmpStaticResult {
    bool ok = false;
    std::string version, detail;
    Bytes original;
    std::string error;
};
// VMP EP imza tablosu ile sürüm parmak izi (main.go:524-546)
std::string vmp_ep_version(const uint8_t* ep, size_t n);
// PACKER_INFO tablosu (2.x-3.x) — statik açma!
bool vmp_packer_info_unpack(const uint8_t* d, size_t n, VmpStaticResult* r = nullptr);
// VMP3 filigran hex-regex (DNLINYJ/DetectVMP3)
bool vmp3_watermark(const uint8_t* d, size_t n);

// ============================================================ themida/makine-ID + imza yardımcıları
std::string themida_version_ladder(const uint8_t* d, size_t n, size_t numSections,
                                   size_t importedDllCount, size_t importedFuncCount);
bool oreans_machine_id(const uint8_t* d, size_t n, std::string* out = nullptr);

}}} // namespace
