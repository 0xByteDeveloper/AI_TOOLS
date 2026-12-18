// ============================================================================
// PackerFinderGOD v1.1.1 — engines/unpacker.cpp  [--unpack GERÇEK boru hattı]
// Modüller: upx-pe (parr/upx_pe — "upx -d" bayt-özdeşi, ORACLE kanıtlı),
// upx-elf (parr/upx_elf), pyinstaller (TOC → disk + zlib), crypt-pe,
// aplib-probe (yalnız aile kanıtı tetikler + sıkı doğrulama).
// Dürüstlük sözleşmesi (v1.1.1 — denetim raporu 6.5/6.6 maddeleri):
//   * OK yalnız TÜM doğrulamalar geçerse (parse + magic + boyut kanıtı birebir)
//   * entropi düşüşü TEK BAŞINA kanıt DEĞİL → UNVERIFIED
//   * kısmi çıkarım → PARTIAL (OK sayılmaz, dürüstçe listelenir)
//   * her deneme raporlanır; ham/eksik çıktılar asla "açıldı" diye sunulmaz
//   * [v1.1.1] her işlem GİRDİ+ÇIKTI SHA-256, motor, bayt ve kanıt bilgisi taşır
// ============================================================================
#include "engines/unpacker.hpp"
#include "engines/pyinstaller.hpp"
#include "engines/nrv.hpp"
#include "core/evidence.hpp"
#include "core/util.hpp"
#include "core/jsonw.hpp"
#include "binary/format.hpp"
#include "../parr/engines.hpp"
#include "../pedetect/pe/PeFile.h"
#include "../pedetect/hash.h"
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <filesystem>
#include <set>

namespace pfg {
namespace fs = std::filesystem;

// ---------------------------------------------------------------------------
// yardımcılar
// ---------------------------------------------------------------------------
static bool readFileBytes(const std::string& path, std::vector<uint8_t>& out) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return false; }
    out.resize((size_t)n);
    size_t got = out.empty() ? 0 : fread(out.data(), 1, out.size(), f);
    fclose(f);
    return got == out.size();
}

static bool writeFileBytes(const std::string& path, const uint8_t* d, size_t n) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    size_t put = n ? fwrite(d, 1, n, f) : 0;
    fclose(f);
    return put == n;
}

static std::string baseNameOf(const std::string& path) {
    size_t p = path.find_last_of('/');
    std::string b = p == std::string::npos ? path : path.substr(p + 1);
    // uzantıyı at (foo.exe → foo); nokta-yalnız adları koru
    size_t dot = b.find_last_of('.');
    if (dot != std::string::npos && dot > 0) b = b.substr(0, dot);
    return b;
}

// PE doğrulaması: kendi sınır-önce ayrıştırıcımızla
static bool validatePe(const uint8_t* d, size_t n, std::string& proof) {
    pedetect::PeInfo pe;
    pe.buf_.assign(d, d + n);
    if (!pe.parse() || !pe.isPe) return false;
    char b[192];
    snprintf(b, sizeof b, "%s parse OK — %u bolum, EP RVA 0x%x, %zu DLL import",
             pe.isPE32Plus ? "PE32+" : "PE32", pe.numberOfSections,
             pe.entryPointRva, pe.imports.size());
    proof = b;
    return true;
}

static bool validateElf(const uint8_t* d, size_t n, const ElfInfo& input,
                        std::string& proof) {
    ElfInfo e = parseElf(d, n);
    if (!e.valid) return false;
    if (e.machine != input.machine || e.type != input.type) return false;  // kimlik kanıtı
    char b[96];
    snprintf(b, sizeof b, "ELF%d parse OK — makine 0x%x tip %d (girdiyle birebir)",
             e.is64 ? 64 : 32, e.machine, e.type);
    proof = b;
    return true;
}

// pyc sihri: [2]==0x0D && [3]==0x0D (PyInstaller 'm'/'s' girdileri)
static bool looksLikePyc(const std::vector<uint8_t>& b) {
    // Python .pyc: 4-bayt sihir = [versiyon 2 bayt][0x0D][0x0A] (importlib MAGIC_NUMBER)
    return b.size() >= 4 && b[2] == 0x0D && b[3] == 0x0A;
}

// [GÜVENLİK v1.1.1 — denetim raporu 6.3] TOC adları yol-geçişi korumasından geçer:
//  - '\\' → '/', mutlak yol ve ".." bileşenleri RED
//  - Windows SÜRÜCÜ öneki RED ("C:/x", "C:x" — ikinci bayt ':')
//  - UNC paylaşımı RED ("\\\\sunucu\\pay" → "//sunucu/pay" — "//" öneki)
//  - NUL baytı içeren ad RED (dizgi kısaltma saldırısı)
//  - ':' herhangi bir konumda RED (Windows'ta geçersiz, zip-slip vektörü)
static bool sanitizeEntryName(std::string name, std::string& clean) {
    if (name.find('\0') != std::string::npos) return false;      // gömülü NUL
    std::replace(name.begin(), name.end(), '\\', '/');
    if (!name.empty() && name[0] == '/') return false;          // mutlak yol
    if (name.size() >= 2 && name.rfind("//", 0) == 0) return false;  // UNC yolu
    if (name.find(':') != std::string::npos)                     // sürücü harfi + genel
        return false;
    std::vector<std::string> parts;
    size_t st = 0;
    while (st <= name.size()) {
        size_t e = name.find('/', st);
        std::string c = name.substr(st, e == std::string::npos ? std::string::npos : e - st);
        if (c == ".." || c == ".") return false;                 // geçiş/red
        if (!c.empty()) parts.push_back(c);
        if (e == std::string::npos) break;
        st = e + 1;
    }
    if (parts.empty()) return false;
    std::string acc;
    for (auto& p : parts) { if (!acc.empty()) acc += '/'; acc += p; }
    clean = acc;
    return true;
}

// [GÜVENLİK v1.1.1] kanonik yol sınırlaması: hedef, çıkarım kökünün ALTINDA
// mi? weakly_canonical varolan sembolik bağları ÇÖZER → önceden kurulmuş
// bir symlink tuzanınca dizin dışına yazım engellenir. Ayrıca mevcut hedef
// dosyanın kendisi symlink ise RED (üzerine yazma yerine dışarıda yazar).
static bool pathInsideRoot(const fs::path& root, const fs::path& dst) {
    std::error_code ec;
    fs::path cRoot = fs::weakly_canonical(root, ec);
    if (ec) return false;
    fs::path cDst = fs::weakly_canonical(dst, ec);
    if (ec) return false;
    std::string r = cRoot.string();
    if (r.size() && r.back() != '/') r += '/';
    std::string t = cDst.string();
    if (t.size() && t.back() == '/') t.pop_back();
    if (t.rfind(r, 0) != 0) return false;            // önek değil → RED
    // önek dizgi eşleşmesi yeterli değil: "root-evil" ön ekini ele
    return t.size() == r.size() - 1 || t[r.size() - 1] == '/';
}

static bool safeToWrite(const fs::path& sub, const fs::path& dst) {
    if (!pathInsideRoot(sub, dst)) return false;
    std::error_code ec;
    if (fs::exists(fs::symlink_status(dst, ec)) &&
        fs::is_symlink(fs::symlink_status(dst, ec)))
        return false;                                 // hedef bir symlink → RED
    return true;
}

// [GÜVENLİK v1.1.1] PyInstaller çıkarımı kaynak limitleri (bombalar için):
static constexpr size_t PYI_MAX_ENTRIES = 20000;        // TOC girdi üst sınırı
static constexpr size_t PYI_MAX_TOTAL   = 512u << 20;   // toplam çıkarım: 512 MB
static constexpr size_t PYI_MAX_FILE   = 256u << 20;   // tek dosya: 256 MB

// ---------------------------------------------------------------------------
// modüller — her biri bir UnpackItem üretir
// ---------------------------------------------------------------------------
static void moduleUpxPe(const std::string& inPath, const uint8_t* d, size_t n,
                        const std::string& outDir, UnpackItem& it) {
    it.module = "upx-pe";
    parr::UpxPeOut r = parr::upxPeUnpack(d, n);
    if (!r.ok) {
        // UPX kanıtı yoksa sessiz geçiş DEĞİL — dosyada PackHeader bulunamadıysa
        // "ATLANDI", bulunup DOĞRULANAMADIYSA "FAILED" deriz
        if (r.error == "UPX bolum yapisi yok" || r.error == "MZ degil" ||
            r.error == "PE baskanligi bozuk")
            { it.status = "ATLANDI"; it.detail = "UPX bölüm düzeni yok (" + r.error + ")"; return; }
        if (r.error == "PackHeader bulunamadi") {
            // UPX0/UPX1 var ama geçerli PackHeader yok → gerçek UPX dosyası değil
            it.status = "ATLANDI";
            it.detail = "UPX! PackHeader bulunamadı (UPX0/UPX1 bölümleri süs — tarama kanıtına bakın)";
            return;
        }
        it.status = "FAILED";
        it.detail = r.error;
        return;
    }
    it.algo = r.method;
    // DOĞRULAMA — açılan veri gerçek PE olmalı
    std::string proof;
    if (!validatePe(r.unpacked.data(), r.unpacked.size(), proof)) {
        it.status = "FAILED";
        it.detail = "decompression OK ancak MZ/PE doğrulaması GEÇMEDİ — çıktı güvenilmez: yazılmadı "
                     "(u_adler doğrulaması motorda geçmişti; bu boru hattı ek kapısı)";
        return;
    }
    // [v1.1.1 — denetim raporu 6.5] BOYUT KANITI ARTIK KAPIDIR: PackHeader
    // u_file_size ile çıktı boyutu BİREBİR uyuşmalı; aksi halde çıktı TAM
    // açılmış SAYILAMAZ → OK değil, UNVERIFIED + dürüst adla yazılır.
    const bool sizeProven = (r.unpacked.size() == r.originalSize);
    std::string suffix = sizeProven ? "_upx_acilmis.exe" : "_upx_acilmis_unverified.bin";
    fs::path out = fs::path(outDir) / (baseNameOf(inPath) + suffix);
    if (!writeFileBytes(out.string(), r.unpacked.data(), r.unpacked.size())) {
        it.status = "FAILED";
        it.detail = "çıktı yazılamadı: " + out.string();
        return;
    }
    it.outputPath = out.string();
    it.bytesWritten = r.unpacked.size();
    it.filesWritten = 1;
    it.outputSha256 = pedetect::sha256Hex(r.unpacked.data(), r.unpacked.size());
    if (sizeProven) {
        it.status = "OK";
        it.detail = "orijinal boyut kanıtı: " + std::to_string(r.originalSize) +
                    " bayt (PackHeader u_file_size) — birebir";
        it.validation = proof + " | boyut==u_file_size kanıtı birebir ✓";
    } else {
        // PE yapısı geçerli ama beklenen uzunluk DEĞİL: kısmi açılma olabilir.
        // Dürüst sonuç: UNVERIFIED — "açtı" iddiası YOK, dosya araştırmaya açık.
        it.status = "UNVERIFIED";
        char b[224];
        snprintf(b, sizeof b,
                 "boyut kanıtı BAŞARISIZ: çıktı %zu bayt, PackHeader u_file_size %u bekliyor "
                 "— tam açıldığı kanıtlanamadı, dosya 'unverified' adıyla yazıldı",
                 r.unpacked.size(), r.originalSize);
        it.detail = b;
        it.validation = proof + " | boyut!=u_file_size (fark!) — OK VERİLEMEZ";
    }
}

static void moduleUpxElf(const std::string& inPath, const uint8_t* d, size_t n,
                         const std::string& outDir, const ElfInfo& inputElf,
                         UnpackItem& it) {
    it.module = "upx-elf";
    parr::UpxElfOut r = parr::upxElfUnpack(d, n);
    if (!r.ok) {
        if (r.error == "UPX kuyruk basligi bulunamadi") {
            it.status = "ATLANDI";
            it.detail = "UPX PackHeader kuyruğu yok (UPX'li ELF değil)";
            return;
        }
        it.status = "FAILED";
        it.detail = r.error;
        return;
    }
    it.algo = r.method;
    std::string proof;
    if (!validateElf(r.unpacked.data(), r.unpacked.size(), inputElf, proof)) {
        it.status = "FAILED";
        it.detail = "açılım üretildi ancak ELF doğrulaması GEÇMEDİ (makine/tip uyuşmazlığı) — yazılmadı";
        return;
    }
    // [v1.1.1 — denetim raporu 6.9] ELF tarafında da boyut kanıtı ZORUNLU:
    // PackHeader u_file_size ile çıktı uzunluğu birebir uyuşmalı.
    const bool sizeProven = (r.unpacked.size() == r.originalSize);
    std::string suffix = sizeProven ? "_upx_acilmis.elf" : "_upx_acilmis_unverified.elf";
    fs::path out = fs::path(outDir) / (baseNameOf(inPath) + suffix);
    if (!writeFileBytes(out.string(), r.unpacked.data(), r.unpacked.size())) {
        it.status = "FAILED";
        it.detail = "çıktı yazılamadı: " + out.string();
        return;
    }
    it.outputPath = out.string();
    it.bytesWritten = r.unpacked.size();
    it.filesWritten = 1;
    it.outputSha256 = pedetect::sha256Hex(r.unpacked.data(), r.unpacked.size());
    if (sizeProven) {
        it.status = "OK";
        it.detail = r.info;
        it.validation = proof + " | boyut==u_file_size kanıtı birebir ✓";
    } else {
        it.status = "UNVERIFIED";
        char b[224];
        snprintf(b, sizeof b,
                 "boyut kanıtı BAŞARISIZ: çıktı %zu bayt, PackHeader u_file_size %u bekliyor "
                 "— tam açıldığı kanıtlanamadı, dosya 'unverified' adıyla yazıldı",
                 r.unpacked.size(), r.originalSize);
        it.detail = b;
        it.validation = proof + " | boyut!=u_file_size — OK VERİLEMEZ";
    }
}

static void modulePyinstaller(const std::string& inPath, const uint8_t* d, size_t n,
                              const std::string& outDir, UnpackItem& it) {
    it.module = "pyinstaller";
    up::PyiResult py = up::pyinstallerList(d, n);
    if (!py.tespit) {
        it.status = "ATLANDI";
        it.detail = "MEI cookie yok (" + py.error + ")";
        return;
    }
    it.algo = (py.v6 ? "PyInstaller v6 TOC (BE düzen)" : "PyInstaller klasik TOC (LE düzen)") +
              std::string("; zlib/DEFLATE");
    fs::path sub = fs::path(outDir) / "pyinstaller";
    std::error_code ec;
    fs::create_directories(sub, ec);
    if (ec) { it.status = "FAILED"; it.detail = "çıktı dizini açılamadı: " + sub.string(); return; }

    // [GÜVENLİK v1.1.1] TOC girdi sayısı üst sınırı: 20000'i aşan "TOC" bomba/
    // kurgu olabilir — her girdi diske yazma demek (Disk/DOS riski)
    if (py.entries.size() > PYI_MAX_ENTRIES) {
        it.status = "FAILED";
        it.detail = "TOC girdi sayısı sınırı aşıldı: " + std::to_string(py.entries.size()) +
                    " > " + std::to_string(PYI_MAX_ENTRIES) + " — kurgu TOC şüphesi, çıkarım yapılmadı";
        return;
    }

    size_t okCnt = 0, badCnt = 0, pycCnt = 0, pyzCnt = 0, totalOut = 0;
    std::string firstErr;
    std::string manifestFeed;   // [v1.1.1] çıktı manifest özeti için: ad+boyut+özet
    bool limitHit = false;
    for (const auto& e : py.entries) {
        std::string clean;
        if (!sanitizeEntryName(e.name, clean)) {
            ++badCnt;
            if (firstErr.empty()) firstErr = "ad reddedildi (yol geçişi/sürücü/UNC/':'): '" + e.name + "'";
            continue;
        }
        // [GÜVENLİK v1.1.1] tek-dosya boyut limiti (bildirilen usize ile, yazım öncesi)
        if (e.usize > PYI_MAX_FILE) {
            ++badCnt;
            if (firstErr.empty()) firstErr = "girdi boyut limiti aşıldı: '" + e.name + "' (" +
                                            std::to_string(e.usize) + " bayt)";
            continue;
        }
        std::vector<uint8_t> out;
        if (!up::pyinstallerExtractEntry(d, n, e, py.archStart, out)) {
            ++badCnt;
            if (firstErr.empty()) firstErr = "girdi açılamadı: '" + e.name + "'";
            continue;
        }
        if (e.usize && out.size() != e.usize) {
            ++badCnt;
            if (firstErr.empty()) firstErr = "boyut uyuşmazlığı: '" + e.name + "'";
            continue;
        }
        // [GÜVENLİK v1.1.1] toplam çıkarım limiti (açıldıktan sonra gerçek boyutla)
        if (totalOut + out.size() > PYI_MAX_TOTAL) {
            ++badCnt;
            limitHit = true;
            if (firstErr.empty()) firstErr = "toplam çıkarım limiti (" +
                                            std::to_string(PYI_MAX_TOTAL >> 20) + " MB) aşıldı";
            break;
        }
        fs::path dst = sub / clean;
        fs::create_directories(dst.parent_path(), ec);
        // [GÜVENLİK v1.1.1] kanonik sınırlama + symlink denetimi: hedef çıkarım
        // kökünün içinde olmalı ve varolan hedef symlink OLMAMALI (tuzak)
        if (!safeToWrite(sub, dst)) {
            ++badCnt;
            if (firstErr.empty()) firstErr = "hedef yol güvenli değil (kanonik/symlink): '" + clean + "'";
            continue;
        }
        if (!writeFileBytes(dst.string(), out.data(), out.size())) {
            ++badCnt;
            if (firstErr.empty()) firstErr = "dosya yazılamadı: " + dst.string();
            continue;
        }
        ++okCnt;
        totalOut += out.size();
        it.bytesWritten += out.size();
        // manifest zinciri: ad + uzunluk + içerik özeti (sırayla; tek SHA kaynağı)
        {
            uint64_t sz = out.size();
            manifestFeed.append(clean).push_back('\0');
            for (int i = 0; i < 8; i++) manifestFeed.push_back((char)(sz >> (8 * i)));
            manifestFeed.append(pedetect::sha256Hex(out.data(), out.size())).push_back('\0');
        }
        if ((e.type == 'm' || e.type == 's' || e.type == 'M') && looksLikePyc(out)) ++pycCnt;
        if (e.type == 'z' || e.type == 'Z') ++pyzCnt;
    }
    it.filesWritten = okCnt;
    if (okCnt == 0) {
        it.status = "FAILED";
        it.detail = "TOC bulundu (" + std::to_string(py.entries.size()) +
                    " girdi) ancak hiçbiri çıkarılamadı — ilk hata: " + firstErr;
        return;
    }
    it.outputPath = sub.string();
    it.outputSha256 = pedetect::sha256Hex(
        (const uint8_t*)manifestFeed.data(), manifestFeed.size());
    it.detail = std::to_string(okCnt) + "/" + std::to_string(py.entries.size()) +
                " girdi çıkarıldı" +
                (badCnt ? (" (" + std::to_string(badCnt) + " hatalı — dürüstçe listelendi)") : "");
    char v[192];
    snprintf(v, sizeof v, "%zu girdinin boyutu usize kanıtıyla birebir; %zu tanesi geçerli pyc sihri taşıyor",
             okCnt, pycCnt);
    it.validation = v;
    it.validation += "; çıktı özeti = manifest zinciri (ad+boyut+SHA256) tek SHA-256";
    if (pyzCnt)
        it.validation += "; PYZ arşivi ham verildi (içi marshal gerektirir — bu sürümde açılmaz)";
    if (limitHit)
        it.validation += "; TOPLAM LİMİT aşıldı — kalan girdiler DÜRÜSTÇE çıkarılmadı";
    // [v1.1.1 — denetim raporu 6.6] kısmi çıkarım OK DEĞİLDİR: 10 girdiden 7'si
    // çıktıysa rapor "OK" değil "PARTIAL" der; özet satırı da öyle sayar.
    it.status = badCnt ? "PARTIAL" : "OK";
    (void)inPath;
}

static void moduleCryptPe(const std::string& inPath, const uint8_t* d, size_t n,
                          const std::string& outDir, UnpackItem& it) {
    it.module = "crypt-pe";
    up::UnpackResult cr = up::cryptpeDecrypt(d, n);
    if (!cr.ok) {
        it.status = "ATLANDI";
        it.detail = "XOR/ADD/SUB şifreli-PE deseni bulunamadı (klen 5/10/20 taraması negatif)";
        return;
    }
    it.algo = cr.algo;
    // DOĞRULAMA 1: entropi düşüşü (şifre çözme işe yaramış olmalı)
    double hIn = shannon(d, n);
    double hOut = shannon(cr.out.data(), cr.out.size());
    std::string proof;
    bool peOk = validatePe(cr.out.data(), cr.out.size(), proof);
    if (!peOk && hOut >= hIn - 0.2) {
        it.status = "FAILED";
        char b[160];
        snprintf(b, sizeof b, "desifre edildi ancak doğrulama ZAYIF (entropi %.2f→%.2f, MZ yok) — yazılmadı",
                 hIn, hOut);
        it.detail = b;
        return;
    }
    // [v1.1.1 — denetim raporu 6.5] ENTROPİ DÜŞÜŞÜ TEK BAŞINA KANIT DEĞİLDİR:
    // PE parse GEÇMEDİ ama entropi düştüyse çıktı araştırma değerlidir — ancak
    // "açıldı VE doğrulandı" DEĞİL → UNVERIFIED olarak, dürüst adla yazılır.
    if (!peOk) {
        fs::path out = fs::path(outDir) / (baseNameOf(inPath) + "_cryptpe_unverified.bin");
        if (!writeFileBytes(out.string(), cr.out.data(), cr.out.size())) {
            it.status = "FAILED";
            it.detail = "çıktı yazılamadı: " + out.string();
            return;
        }
        it.status = "UNVERIFIED";
        char b[192];
        snprintf(b, sizeof b,
                 "entropi %.2f → %.2f (düşüş var) ANCAK PE parse GEÇMEDİ — çözümün doğru "
                 "olduğu KANITLANAMADI; ham ikili 'unverified' adıyla yazıldı", hIn, hOut);
        it.detail = b;
        it.outputPath = out.string();
        it.bytesWritten = cr.out.size();
        it.filesWritten = 1;
        it.outputSha256 = pedetect::sha256Hex(cr.out.data(), cr.out.size());
        it.validation = std::string("MZ yok — OK VERİLEMEZ; entropi düşüşü tek başına kanıt değil");
        return;
    }
    fs::path out = fs::path(outDir) / (baseNameOf(inPath) + "_cryptpe_acilmis.exe");
    if (!writeFileBytes(out.string(), cr.out.data(), cr.out.size())) {
        it.status = "FAILED";
        it.detail = "çıktı yazılamadı: " + out.string();
        return;
    }
    it.status = "OK";
    char b[160];
    snprintf(b, sizeof b, "entropi %.2f → %.2f (düşüş kanıtı) + PE parse OK", hIn, hOut);
    it.detail = b;
    it.outputPath = out.string();
    it.bytesWritten = cr.out.size();
    it.filesWritten = 1;
    it.outputSha256 = pedetect::sha256Hex(cr.out.data(), cr.out.size());
    it.validation = proof + " | " + b;
}

static void moduleAplibProbe(const std::string& inPath, const uint8_t* d, size_t n,
                             const std::string& outDir, const DetectionReport* rep,
                             UnpackItem& it) {
    it.module = "aplib-probe";
    // Tetik: tarama kanıtı aPLib kullanan bir aile bildirmiş olmalı
    bool trigger = false;
    std::string fam;
    if (rep) {
        for (const auto& e : rep->evidence) {
            std::string hay = e.family + " " + e.description;
            std::transform(hay.begin(), hay.end(), hay.begin(), ::tolower);
            if (hay.find("aplib") != std::string::npos) { trigger = true; fam = e.family; break; }
        }
    }
    if (!trigger) {
        it.status = "ATLANDI";
        it.detail = "aPLib kullanan aile kanıtı yok (RLPack vb.) — spekülatif sondaj dürüstlük gereği yapılmaz";
        return;
    }
    it.algo = "aPLib (Ibsen) bölüm sondajı";
    // PE bölümlerinin ham veri başlarında aPLib akışı ara — SIKI doğrulama:
    // yalnız çıktı MZ ile başlıyorsa kabul edilir
    pedetect::PeInfo pe;
    pe.buf_.assign(d, d + n);
    if (!pe.parse() || !pe.isPe) {
        it.status = "ATLANDI";
        it.detail = "girdi PE değil — sondaj uygulanamaz";
        return;
    }
    for (const auto& s : pe.sections) {
        if (s.rawSize < 64 || s.rawOffset + s.rawSize > n) continue;
        up::UnpackResult ar = up::aplibDecompress(d + s.rawOffset, (size_t)s.rawSize, 32u << 20);
        if (!ar.ok || ar.out.size() < 64) continue;
        if (!(ar.out.size() >= 2 && ar.out[0] == 'M' && ar.out[1] == 'Z')) continue;
        std::string proof;
        if (!validatePe(ar.out.data(), ar.out.size(), proof)) continue;
        fs::path out = fs::path(outDir) / (baseNameOf(inPath) + "_aplib_acilmis.exe");
        if (!writeFileBytes(out.string(), ar.out.data(), ar.out.size())) {
            it.status = "FAILED";
            it.detail = "çıktı yazılamadı: " + out.string();
            return;
        }
        it.status = "OK";
        it.detail = "bölüm '" + s.name + "' içinde aPLib akışı (" + fam + " kanıt tetiklemesiyle)";
        it.outputPath = out.string();
        it.bytesWritten = ar.out.size();
        it.filesWritten = 1;
        it.outputSha256 = pedetect::sha256Hex(ar.out.data(), ar.out.size());
        it.validation = proof;
        return;
    }
    it.status = "FAILED";
    it.detail = fam + " kanıtı tetikledi ancak hiçbir bölüm başında doğrulanabilir aPLib→PE akışı bulunamadı "
                 "(RLPack düzeni bu sürümde eşlenmemiş — spekülatif açma reddedildi)";
}

// ---------------------------------------------------------------------------
// ana orkestratör
// ---------------------------------------------------------------------------
UnpackReport runUnpackPipeline(const std::string& inputPath, const std::string& outDir,
                               const DetectionReport* rep) {
    UnpackReport R;
    R.inputPath = inputPath;
    R.outDir = outDir;
    std::vector<uint8_t> d;
    if (!readFileBytes(inputPath, d)) {
        R.error = "girdi okunamadı: " + inputPath;
        return R;    // attempted=false
    }
    R.attempted = true;
    // [v1.1.1] her unpack işleminin kanıt zinciri GİRDİ özetiyle başlar
    R.inputSha256 = pedetect::sha256Hex(d.data(), d.size());

    FormatInfo fi = detectFormat(d.data(), d.size());

    // çıktı dizini
    std::error_code ec;
    fs::create_directories(outDir, ec);
    if (!fs::is_directory(outDir)) {
        R.error = "çıktı dizini oluşturulamadı: " + outDir;
        return R;   // attempted=true ama hiçbir şey yazılamadı (dürüst hata)
    }

    if (fi.isELF) {
        ElfInfo inputElf = parseElf(d.data(), d.size());
        moduleUpxElf(inputPath, d.data(), d.size(), outDir, inputElf, R.items.emplace_back());
        UnpackItem& it = R.items.emplace_back();
        it.module = "(diğer)";
        it.status = "ATLANDI";
        it.detail = "ELF girdi — upx-pe/pyinstaller/crypt-pe/aplib modülleri PE'ye özgüdür";
    } else if (fi.isPE) {
        moduleUpxPe(inputPath, d.data(), d.size(), outDir, R.items.emplace_back());
        modulePyinstaller(inputPath, d.data(), d.size(), outDir, R.items.emplace_back());
        moduleCryptPe(inputPath, d.data(), d.size(), outDir, R.items.emplace_back());
        moduleAplibProbe(inputPath, d.data(), d.size(), outDir, rep, R.items.emplace_back());
    } else {
        // [v1.1.0 DÜRÜST GENİŞLETME] PE/ELF görünmeyen girdide bile İÇERİK
        // sondajları çalışır: (a) crypt-pe'in VAROLUŞ AMACI görünmez-PE'leri
        // kurtarmaktır (XOR'lu dosyada MZ elbette görünmez!); (b) PyInstaller
        // CArchive'i PE sonuna eklenir ama bağımsız arşivler de gerçek vardır.
        // Yapısal modüller (upx-*/aplib) dürüstçe atlanır.
        modulePyinstaller(inputPath, d.data(), d.size(), outDir, R.items.emplace_back());
        moduleCryptPe(inputPath, d.data(), d.size(), outDir, R.items.emplace_back());
        UnpackItem& it = R.items.emplace_back();
        it.module = "(diğer)";
        it.status = "ATLANDI";
        it.detail = "girdi PE/ELF görünmüyor (" + fi.desc + ") — upx/aplib modülleri yapısal kanıt gerektirir";
    }

    for (auto& it : R.items) it.inputSha256 = R.inputSha256;   // kanıt zinciri: her öğede
    for (const auto& it : R.items)
        if (it.status == "OK") { R.anyOk = true; break; }
    return R;
}

// ---------------------------------------------------------------------------
// raporlar
// ---------------------------------------------------------------------------
std::string unpackReportToText(const UnpackReport& r) {
    std::string s;
    char b[512];
    snprintf(b, sizeof b, "--unpack boru hattı %s\n",
             r.attempted ? "(gerçek çıktı üretimi)" : "(ÇALIŞMADI)");
    s += b;
    if (!r.attempted) {
        snprintf(b, sizeof b, "  HATA: %s\n", r.error.c_str());
        s += b;
        return s;
    }
    snprintf(b, sizeof b, "  çıktı dizini: %s\n", r.outDir.c_str());
    s += b;
    snprintf(b, sizeof b, "  girdi SHA-256: %s\n", r.inputSha256.c_str());
    s += b;
    int ok = 0, fail = 0, skip = 0, partial = 0, unverified = 0;
    for (const auto& it : r.items) {
        if (it.status == "OK") ++ok;
        else if (it.status == "PARTIAL") ++partial;
        else if (it.status == "UNVERIFIED") ++unverified;
        else if (it.status == "FAILED") ++fail;
        else ++skip;
        snprintf(b, sizeof b, "  %-12s %-11s %s\n", it.module.c_str(),
                 it.status == "ATLANDI" ? "ATLANDI" : it.status.c_str(),
                 it.algo.empty() ? "" : it.algo.c_str());
        s += b;
        if (!it.detail.empty()) { s += "     "; s += it.detail; s += "\n"; }
        if (!it.validation.empty()) { s += "     doğrulama: "; s += it.validation; s += "\n"; }
        if (!it.outputPath.empty()) {
            snprintf(b, sizeof b, "     çıktı: %s (%zu bayt, %zu dosya)\n",
                     it.outputPath.c_str(), it.bytesWritten, it.filesWritten);
            s += b;
        }
        if (!it.outputSha256.empty()) {
            snprintf(b, sizeof b, "     çıktı SHA-256: %s\n", it.outputSha256.c_str());
            s += b;
        }
        if (it.status == "FAILED")
            s += "     NOT: bu modül 'açtı' iddiasında DEĞİL — çıktı güvenilmez/yok\n";
        else if (it.status == "UNVERIFIED")
            s += "     NOT: çıktı üretildi ama tam açıldığı KANITLANAMADI (OK sayılmaz)\n";
        else if (it.status == "PARTIAL")
            s += "     NOT: çıkarım KISMİ — hatalı girdiler dürüstçe rapor edildi (OK sayılmaz)\n";
    }
    snprintf(b, sizeof b, "  özet: %d modül OK, %d PARTIAL, %d UNVERIFIED, %d FAILED, %d atlandı — %s\n",
             ok, partial, unverified, fail, skip,
             r.anyOk ? "en az bir çıktı TÜM doğrulamalardan geçti"
                     : "hiçbir modül tam-doğrulanmış çıktı üretmedi (dürüst sonuç)");
    s += b;
    return s;
}

static std::string jstr(const std::string& in) {
    std::string out;
    out.reserve(in.size() + 8);
    for (char c : in) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if ((unsigned char)c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); out += b; }
                else out += c;
        }
    }
    return out;
}

std::string unpackReportToJson(const UnpackReport& r) {
    std::string s = "{";
    s += "\"attempted\":" + std::string(r.attempted ? "true" : "false");
    s += ",\"anyOk\":" + std::string(r.anyOk ? "true" : "false");
    s += ",\"outDir\":\"" + jstr(r.outDir) + "\"";
    s += ",\"inputSha256\":\"" + jstr(r.inputSha256) + "\"";
    if (!r.error.empty()) s += ",\"error\":\"" + jstr(r.error) + "\"";
    s += ",\"items\":[";
    bool first = true;
    for (const auto& it : r.items) {
        if (!first) s += ",";
        first = false;
        s += "{\"module\":\"" + jstr(it.module) + "\"";
        s += ",\"algo\":\"" + jstr(it.algo) + "\"";
        s += ",\"status\":\"" + jstr(it.status) + "\"";
        s += ",\"detail\":\"" + jstr(it.detail) + "\"";
        if (!it.inputSha256.empty())  s += ",\"inputSha256\":\"" + jstr(it.inputSha256) + "\"";
        if (!it.outputSha256.empty()) s += ",\"outputSha256\":\"" + jstr(it.outputSha256) + "\"";
        if (!it.outputPath.empty()) {
            s += ",\"outputPath\":\"" + jstr(it.outputPath) + "\"";
            s += ",\"bytesWritten\":" + std::to_string(it.bytesWritten);
            s += ",\"filesWritten\":" + std::to_string(it.filesWritten);
        }
        if (!it.validation.empty()) s += ",\"validation\":\"" + jstr(it.validation) + "\"";
        s += "}";
    }
    s += "]}";
    return s;
}

} // namespace pfg
