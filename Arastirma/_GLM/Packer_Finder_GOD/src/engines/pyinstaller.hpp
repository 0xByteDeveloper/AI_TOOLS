// ============================================================================
// PackerFinderGOD — engines/pyinstaller.hpp
// ============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "engines/unpack.hpp"

namespace pfg { namespace up {

struct PyiEntry {
    std::string name;
    uint8_t  type = 0;
    uint32_t pos = 0, csize = 0, usize = 0;
    bool compressed = false;
};

struct PyiResult {
    bool ok = false;
    uint32_t pyvers = 0;
    bool v6 = false;
    std::vector<PyiEntry> entries;
    std::string error;
    bool isPyc = false;
    bool tespit = false;
    size_t archStart = 0;   // [v1.1.0] girdi konumlarının tabanı (extract için)
};

PyiResult pyinstallerList(const uint8_t* d, size_t n);
bool pyinstallerExtractEntry(const uint8_t* d, size_t n, const PyiEntry& e,
                             size_t archStart, std::vector<uint8_t>& out);

}} // namespace pfg::up
