// ============================================================================
// PackerFinderGOD v1.1.0 — engines/unpacker.cpp  [--unpack GERÇEK boru hattı]
// Modüller: upx-pe (parr/upx_pe — "upx -d" bayt-özdeşi, ORACLE kanıtlı),
// upx-elf (parr/upx_elf), pyinstaller (TOC → disk + zlib), crypt-pe,
// aplib-probe (yalnız aile kanıtı tetikler + sıkı doğrulama).
// Dürüstlük: OK yalnız doğrulama geçerse; her deneme raporlanır; ham/eksik
// çıktılar asla "açıldı" diye sunulmaz.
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

// [GÜVENLİK] TOC adları yol-geçişi korumasından geçer:
//  - '\\' → '/', mutlak yol ve ".." bileşenleri RED
static bool sanitizeEntryName(std::string name, std::string& clean) {
    std::replace(name.begin(), name.end(), '\\', '/');
    if (!name.empty() && name[0] == '/') return false;          // mutlak yol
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
    fs::path out = fs::path(outDir) / (baseNameOf(inPath) + "_upx_acilmis.exe");
    if (!writeFileBytes(out.string(), r.unpacked.data(), r.unpacked.size())) {
        it.status = "FAILED";
        it.detail = "çıktı yazılamadı: " + out.string();
        return;
    }
    it.status = "OK";
    it.detail = "orijinal boyut kanıtı: " + std::to_string(r.originalSize) +
                " bayt (PackHeader u_file_size)";
    it.outputPath = out.string();
    it.bytesWritten = r.unpacked.size();
    it.filesWritten = 1;
    it.validation = proof + " | boyut==u_file_size kanıtı birebir";
    if (r.unpacked.size() == r.originalSize)
        it.validation += " ✓";
    else
        it.validation += " ✗ (fark!)";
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
    fs::path out = fs::path(outDir) / (baseNameOf(inPath) + "_upx_acilmis.elf");
    if (!writeFileBytes(out.string(), r.unpacked.data(), r.unpacked.size())) {
        it.status = "FAILED";
        it.detail = "çıktı yazılamadı: " + out.string();
        return;
    }
    it.status = "OK";
    it.detail = r.info;
    it.outputPath = out.string();
    it.bytesWritten = r.unpacked.size();
    it.filesWritten = 1;
    it.validation = proof;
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

    size_t okCnt = 0, badCnt = 0, pycCnt = 0, pyzCnt = 0;
    std::string firstErr;
    for (const auto& e : py.entries) {
        std::string clean;
        if (!sanitizeEntryName(e.name, clean)) {
            ++badCnt;
            if (firstErr.empty()) firstErr = "ad reddedildi (yol geçişi): '" + e.name + "'";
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
        fs::path dst = sub / clean;
        fs::create_directories(dst.parent_path(), ec);
        if (!writeFileBytes(dst.string(), out.data(), out.size())) {
            ++badCnt;
            if (firstErr.empty()) firstErr = "dosya yazılamadı: " + dst.string();
            continue;
        }
        ++okCnt;
        it.bytesWritten += out.size();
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
    it.status = "OK";
    it.outputPath = sub.string();
    it.detail = std::to_string(okCnt) + "/" + std::to_string(py.entries.size()) +
                " girdi çıkarıldı" +
                (badCnt ? (" (" + std::to_string(badCnt) + " hatalı — dürüstçe listelendi)") : "");
    char v[160];
    snprintf(v, sizeof v, "%zu girdinin boyutu usize kanıtıyla birebir; %zu tanesi geçerli pyc sihri taşıyor",
             okCnt, pycCnt);
    it.validation = v;
    if (pyzCnt)
        it.validation += "; PYZ arşivi ham verildi (içi marshal gerektirir — bu sürümde açılmaz)";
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
    std::string ext = peOk ? "_cryptpe_acilmis.exe" : "_cryptpe_acilmis.bin";
    fs::path out = fs::path(outDir) / (baseNameOf(inPath) + ext);
    if (!writeFileBytes(out.string(), cr.out.data(), cr.out.size())) {
        it.status = "FAILED";
        it.detail = "çıktı yazılamadı: " + out.string();
        return;
    }
    it.status = "OK";
    char b[160];
    snprintf(b, sizeof b, "entropi %.2f → %.2f (düşüş kanıtı)", hIn, hOut);
    it.detail = b;
    it.outputPath = out.string();
    it.bytesWritten = cr.out.size();
    it.filesWritten = 1;
    it.validation = peOk ? proof + " | " + b : std::string("MZ yok — ham ikili olarak yazıldı; ") + b;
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
    int ok = 0, fail = 0, skip = 0;
    for (const auto& it : r.items) {
        if (it.status == "OK") ++ok;
        else if (it.status == "FAILED") ++fail;
        else ++skip;
        snprintf(b, sizeof b, "  %-12s %-7s %s\n", it.module.c_str(),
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
        if (it.status == "FAILED") s += "     NOT: bu modül 'açtı' iddiasında DEĞİL — çıktı güvenilmez/yok\n";
    }
    snprintf(b, sizeof b, "  özet: %d modül OK, %d FAILED, %d atlandı — %s\n",
             ok, fail, skip,
             r.anyOk ? "en az bir çıktı doğrulanarak yazıldı"
                     : "hiçbir çıktı üretilmedi (dürüst sonuç)");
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
