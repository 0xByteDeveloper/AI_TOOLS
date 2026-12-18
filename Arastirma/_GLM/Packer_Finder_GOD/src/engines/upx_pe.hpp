// ============================================================================
// PackerFinderGOD — engines/upx_pe.hpp
// ============================================================================
#pragma once
#include <cstdint>
#include <string>
#include "engines/unpack.hpp"

namespace pfg { namespace up {

struct UpxInfo {
    bool found = false;
    bool is32 = true;
    uint32_t lfanewOff = 0;
    uint32_t version = 0;
    uint32_t format = 0;
    uint32_t originalSize = 0;
    uint32_t blocksize = 0;
    uint8_t  method = 0;
    uint8_t  level = 0;
    std::string methodStr;
    std::string versionStr;
};

UpxInfo upxPeParse(const uint8_t* d, size_t n, size_t epOff, bool is64);
UnpackResult upxFirstBlock(const uint8_t* d, size_t n, const UpxInfo& ui, size_t expectedOut);

}} // namespace pfg::up
