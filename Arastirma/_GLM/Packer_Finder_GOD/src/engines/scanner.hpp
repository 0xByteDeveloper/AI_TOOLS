// ============================================================================
// PackerFinderGOD — engines/scanner.hpp
// TAM TARAMA ORKESTRATÖRÜ: dosya → biçim → motorlar → kanıt raporu.
// Tek doğruluk kaynağı: pedetect::PeInfo (sınırlar-önce). Her motor KANIT
// üretir; karar yalnız fusion'da verilir.
// ============================================================================
#pragma once
#include <string>
#include <vector>
#include "../core/evidence.hpp"
#include "../core/verdicts.hpp"

namespace pfg {

struct ScanOptions {
    bool deep = false;        // bölüm taraması + tam-dosya imzaları
    bool withTls = true;      // TLS motoru (S01..E08, 42 algoritma)
    bool withJson = false;    // JSON çıktı üret
    bool unpack = false;     // statik açma yardımı (blokları diske yazma YOK,
                              // yalnız rapor: neyin açılabileceği + kanıt)
    std::string sigDir;       // data/signatures yolu (boşsa otomatik çözülür)
};

// Tek dosyayı tara. Hata durumunda verdict=ERROR döner (asla sessiz olumsuz).
DetectionReport scanFile(const std::string& path, const ScanOptions& opt);

// Diziyi (rekursif) tara; her dosya bir satır özet.
struct DirRow {
    std::string path, verdict, family, fileType;
    double confidence = 0;
};
std::vector<DirRow> scanDir(const std::string& dir, const ScanOptions& opt);

// Rapor çıktıları
std::string reportToText(const DetectionReport& r);
std::string reportToJson(const DetectionReport& r);

// imza dizinini çöz (PFGOD_SIG_DIR > exe/data > ./data)
std::string resolveSigDir(std::string hint);

} // namespace pfg
