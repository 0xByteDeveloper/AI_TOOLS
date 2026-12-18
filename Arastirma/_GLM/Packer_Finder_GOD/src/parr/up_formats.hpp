// ============================================================================
// PackerFinderGOD v1.1.0 — parr/up_formats.hpp  [PARITY RESTORATION]
// DEV_PLUS up_formats.hpp portu: PyInstaller/asar/wxapkg çıkarıcı API'leri.
// Kaynaklar: extremecoders-re/pyinstxtractor, electron/asar, Ackites/KillWxapkg.
// ============================================================================
#pragma once
#include "up_algo.hpp"
#include <string>
#include <vector>

namespace parr { namespace up {

struct PyiEntry { std::string name; uint8_t type; size_t size; const void* data; std::string note; };
struct PyiResult {
    bool ok = false;
    std::string error, detail;
    uint32_t pyvers = 0;
    size_t magicPos = 0;
    size_t written = 0;
    std::vector<PyiEntry> entries;
};
bool pyinstaller_extract(const uint8_t* d, size_t n, const std::string& outDir,
                         PyiResult* r = nullptr);

struct AsarEntry { std::string name; uint32_t offset, size; std::string note; };
struct AsarResult {
    bool ok = false;
    std::string error, detail;
    size_t written = 0;
    std::vector<AsarEntry> entries;
};
bool asar_extract(const uint8_t* d, size_t n, const std::string& outDir,
                  AsarResult* r = nullptr);

struct WxaEntry { std::string name; uint32_t offset, size; std::string note; };
struct WxaResult {
    bool ok = false;
    std::string error, detail;
    size_t written = 0;
    std::vector<WxaEntry> entries;
};
bool wxapkg_extract(const uint8_t* d, size_t n, const std::string& outDir,
                    WxaResult* r = nullptr);

}} // namespace parr
