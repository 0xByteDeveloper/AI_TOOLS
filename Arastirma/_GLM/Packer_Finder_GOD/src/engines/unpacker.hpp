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
//   OK        — gerçekten açıldı VE doğrulandı (parse/magic/boyut kanıtı tam)
//   PARTIAL   — çıkarım KISMİ: bazı girdiler açıldı, bazıları hata verdi
//   UNVERIFIED — çıktı üretildi ama tam açıldığı KANITLANAMADI (ör. boyut
//               u_file_size ile uyuşmadı / entropi düştü ama PE parse edilmedi);
//               dosya yazılabilir — adında 'unverified' yazar. OK SAYILMAZ.
//   FAILED    — denendi; dürüst hata (çıktı garanti DEĞİL)
//   ATLANDI   — bu dosyaya uygulanabilir değil / tetikleyici kanıt yok
// [v1.1.1] OK yalnız TÜM doğrulamalar geçerse; kısmi/kanıtlanamayan sonuçlar
// artık dürüstçe PARTIAL/UNVERIFIED olarak ayrılır (denetim raporu 6.5/6.6).
struct UnpackItem {
    std::string module;      // "upx-pe" | "upx-elf" | "pyinstaller" | "crypt-pe" | "aplib-probe"
    std::string algo;        // "NRV2D_LE32 (UPX v13)", "zlib/DEFLATE", "XOR klen=10", ...
    std::string status;      // "OK" | "PARTIAL" | "UNVERIFIED" | "FAILED" | "ATLANDI"
    std::string detail;      // insan-okur açıklama (hata NEDENİ dahil)
    std::string outputPath;  // yazılan dosya/dizin (yoksa boş)
    size_t bytesWritten = 0;  // toplam yazılan bayt
    size_t filesWritten = 0; // yazılan dosya sayısı (pyinstaller > 1 olabilir)
    std::string validation;   // doğrulama kanıtı ("PE32+ parse OK — 6 bölüm, EP 0x1234")
    std::string inputSha256;  // [v1.1.1] GİRDİ dosyanın SHA-256 özeti (hex)
    std::string outputSha256; // [v1.1.1] ÇIKTInın SHA-256 özeti: tek dosya → dosya
                              //            özeti; dizin → (ad+boyut+özet) manifest zinciri
};

struct UnpackReport {
    bool attempted = false;  // girdi okunup boru hattı çalıştı mı
    std::string inputPath;
    std::string inputSha256;  // [v1.1.1] girdinin SHA-256 kanıtı
    std::string outDir;
    bool anyOk = false;       // en az bir modül OK (UNVERIFIED/PARTIAL OK SAYILMAZ)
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
