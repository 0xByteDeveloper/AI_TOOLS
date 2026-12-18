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
    bool unpack = false;     // [v1.1.0] GERÇEK boru hattı (engines/unpacker.cpp):
                              // UPX-PE/UPX-ELF/PyInstaller/crypt-pe açıp diske
                              // YAZAR + doğrular; dürüst modül raporu basar.
                              // (v1.0.0'da yalnız 'neyin açılabileceği' notuydu)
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

// Rapor çıktıları. extraField: reportToJson'a gömülecek önceden-oluşturulmuş
// JSON gövdesi (v1.1.0: unpackReportToJson çıktısı; boş = alan yok).
std::string reportToText(const DetectionReport& r);
std::string reportToJson(const DetectionReport& r,
                          const std::string& extraField = "");

// imza dizinini çöz (PFGOD_SIG_DIR > exe/data > ./data)
std::string resolveSigDir(std::string hint);

} // namespace pfg
