// ============================================================================
// PackerFinderGOD — engines/android.hpp
// ============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace pfg { namespace android {

// kAndroidSo kural tablosunun satır tipi (cpp'de tanımlı tablo)
struct AndroidSoRule {
    const char* soname;
    const char* family;
    int score;
    const char* source;      // provenance
};

struct AndroidSoFinding {
    std::string soname;      // eşleşen .so adı/pattern
    std::string family;
    double score;
    std::string source;      // provenance
};

struct DexEntryInfo {
    std::string name;        // classes.dex
    std::string version;     // "035"
    int size = 0;
    bool wasCompressed = false;   // [ZIP-DEX] method==8 iken açıldı
};

struct DexBlob {
    size_t offset = 0;
    std::vector<uint8_t> data;
    std::string version;
};

struct ApkScan {
    bool isZip = false;
    bool hasManifest = false;        // gerçek APK mı
    std::vector<std::string> entryNames;
    std::vector<AndroidSoFinding> soFindings;   // kAndroidSo eşleşmeleri
    std::vector<DexEntryInfo> dexEntries;
    std::vector<std::string> dexBroken;        // açılanamayan/geçersiz dex adları
    std::string stubPacker;                     // DEX stub sınıfından aile
    std::vector<std::string> frameworks;        // Flutter/Unity/Kotlin...
};

bool validateDex(const uint8_t* d, size_t n, std::string* verOut = nullptr);
std::string dexPackerFromStubs(const uint8_t* dex, size_t n);
std::vector<DexBlob> dexCarve(const uint8_t* d, size_t n);       // [DEX-CARVE] kırpılmış
bool dexRepair(std::vector<uint8_t>& dex);                        // SHA1+adler32+size onarımı
ApkScan scanApk(const std::vector<uint8_t>& data);

}} // namespace pfg::android
