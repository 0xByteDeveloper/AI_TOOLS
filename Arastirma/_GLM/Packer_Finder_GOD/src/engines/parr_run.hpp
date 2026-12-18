// ============================================================================
// PackerFinderGOD v1.1.0 — engines/parr_run.hpp
// PARITY RESTORATION köprüsü: 13 geri-kazandırılmış parr motorunu pfg kanıt
// modeline (DetectionReport + fusion) bağlar.
// ============================================================================
#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace pfg {
struct DetectionReport;
struct ScanOptions;

// 13 parr motorunu çalıştır ve kanıtları rep'e ekle (her biçim için).
// deep=true → malfam tam-dosya taraması da açılır (bütçeli).
void runParrEngines(DetectionReport& rep, const uint8_t* d, size_t n,
                    const ScanOptions& opt);

// tespit edilen aileler için unpack plan grafi (insan-okur metin satırları)
std::vector<std::string> parrPlanLines(const std::vector<std::string>& families);
}
