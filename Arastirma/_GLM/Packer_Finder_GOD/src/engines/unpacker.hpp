// ============================================================================
// PackerFinderGOD v1.1.0 — engines/unpacker.hpp
// GERÇEK --unpack BORU HATTI. v1.0.0'da --unpack yalnız "neyin açılabileceği
// hakkındaki rapor" idi (scanner notes); v1.1.0'da bu modül dosyaları AÇAR,
// DİSKE YAZAR ve DOĞRULAR. Dürüstlük sözleşmesi:
//   * ok==true YALNIZ doğrulama geçerse (parse/magic/boyut kanıtı)
//   * açılamayan modül FAILED + neden ile raporlanır — sessiz atlama YOK
//   * hiçbir modül tetiklenmediyse "açılan paket yok" dürüstçe bildirilir
// Çıktı düzeni: <girdi>.unpacked/ altına (CLI --outdir ile değiştirilir).
// ============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace pfg {

struct DetectionReport;   // core/evidence.hpp (ileri bildirim — tetik ipuçları)

// Modül tablosundaki olası durumlar:
//   OK       — gerçekten açıldı VE doğrulandı (çıktı yazıldı)
//   FAILED   — denendi; dürüst hata (çıktı garanti DEĞİL; .raw yazıldıysa belirtilir)
//   ATLANDI  — bu dosyaya uygulanabilir değil / tetikleyici kanıt yok
struct UnpackItem {
    std::string module;      // "upx-pe" | "upx-elf" | "pyinstaller" | "crypt-pe" | "aplib-probe"
    std::string algo;        // "NRV2D_LE32 (UPX v13)", "zlib/DEFLATE", "XOR klen=10", ...
    std::string status;      // "OK" | "FAILED" | "ATLANDI"
    std::string detail;      // insan-okur açıklama (hata NEDENİ dahil)
    std::string outputPath;  // yazılan dosya/dizin (yoksa boş)
    size_t bytesWritten = 0;  // toplam yazılan bayt
    size_t filesWritten = 0; // yazılan dosya sayısı (pyinstaller > 1 olabilir)
    std::string validation;   // doğrulama kanıtı ("PE32+ parse OK — 6 bölüm, EP 0x1234")
};

struct UnpackReport {
    bool attempted = false;  // girdi okunup boru hattı çalıştı mı
    std::string inputPath;
    std::string outDir;
    bool anyOk = false;       // en az bir modül OK
    std::vector<UnpackItem> items;
    std::string error;       // attempted==false iken neden (dosya yok, izin yok, ...)
};

// Boru hattını çalıştır. rep (opsiyonel): tarama kanıtlarından tetik ipuçları
// (ör. aPLib kullanan aile); boş verilebilir — modüller kendi tespitlerini yapar.
UnpackReport runUnpackPipeline(const std::string& inputPath, const std::string& outDir,
                               const DetectionReport* rep);

// İnsan-okur tablo
std::string unpackReportToText(const UnpackReport& r);

// JSON gövdesi (obje; reportToJson'un "unpack" alanına gömülür)
std::string unpackReportToJson(const UnpackReport& r);

} // namespace pfg
