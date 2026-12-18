// ============================================================================
// PackerFinderGOD — engines/unpack.hpp
// Statik unpack/decompress API. TÜM açıcılar buradaki ortak sözleşmeye uyar:
//   * SINIR KONTROLÜ OKUMADAN ÖNCE (BitSrc dahil)
//   * hata dönüş değeriyle bildirilir (exit/crash YOK)
//   * çıktı üst sınırı (maxOut) zorunlu
//   * kaynak veri ÇALIŞTIRILMAZ (sandbox-yaklaşım; analiz amaçlı statik açma)
// ============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace pfg { namespace up {

using Bytes = std::vector<uint8_t>;

struct UnpackResult {
    bool ok = false;
    std::string algo;       // "NRV2B_LE32", "aPLib", "UPX-PE", "crypt-pe XOR", ...
    std::string detail;     // insan-okur kanıt
    std::string error;      // başarısızlık nedeni (ok==false)
    Bytes out;              // açılan veri (ok==true)
};

}} // namespace pfg::up
