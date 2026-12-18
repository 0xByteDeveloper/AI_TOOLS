// ============================================================================
// PackerFinderGOD — engines/nrv.hpp
// NRV/aPLib/crypt-pe açıcılarının kamusal bildirimleri (gövde: nrv.cpp,
// aplib.cpp, crypt_pe.cpp).
// ============================================================================
#pragma once
#include "engines/unpack.hpp"

namespace pfg { namespace up {

// method: 0=NRV2B 1=NRV2D 2=NRV2E; bitOrder: 0=8-bit 1=LE16 2=LE32
UnpackResult nrvDecompress(int method, int bitOrder, const uint8_t* src, size_t srcLen,
                           size_t expectedOut, size_t maxOut);
UnpackResult aplibDecompress(const uint8_t* src, size_t srcLen, size_t maxOut);
UnpackResult cryptpeDecrypt(const uint8_t* d, size_t n);

}} // namespace pfg::up
