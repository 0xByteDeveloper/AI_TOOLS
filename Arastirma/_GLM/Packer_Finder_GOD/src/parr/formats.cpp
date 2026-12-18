// ============================================================================
// PackerFinderGOD v1.1.0 — parr/formats.cpp  [PARITY RESTORATION — motor 13/13]
// DEV_PLUS up_formats.cpp portu: PyInstaller (pyinstxtractor semantiği, 6.x BE
// cookie dahil), asar (electron/asar disk.ts çift-pickle zinciri, LE düzeltmesi),
// wxapkg (KillWxapkg 3-hata gidermesi: 0xED@13, fileCount@14, MUTLAK ofsetler).
// ============================================================================
#include "engines.hpp"
#include "up_formats.hpp"
#include <cstring>
#include <cstdio>
#include <cctype>
#include <cstdlib>
#include <algorithm>
#include <filesystem>

namespace parr { namespace up {



// ============================================================ PyInstaller
// pyinstxtractor semantiği: yürütülebilir sonuna iliştirilmiş arşiv;
// tanımlama bilgisi (cookie): "MEI\014\013\012\013\016" + 24 bayt
//   [magic(8)][lengthofPackage(4)][toc(4)][tocLen(4)][pyvers(4)]
// TOC girdisi: [entryLen(4)][entryPos(4)][cmprsdDataSize(4)][uncmprsdDataSize(4)]
//              [cmprsFlag(1)][typeCmprsData(1)][ad...]
static const char MEI_MAGIC[9] = "MEI\x0c\x0b\x0a\x0b\x0e";

bool pyinstaller_extract(const uint8_t* d, size_t n, const std::string& outDir,
                         PyiResult* r) {
    PyiResult dummy;
    PyiResult& res = r ? *r : dummy;
    res = PyiResult{};
    if (!outDir.empty()) { std::error_code ec; std::filesystem::create_directories(outDir, ec); }
    if (n < 24) { res.error = "dosya cok kisa"; return false; }

    // tanımlama bilgisini sondan ara (paket birden çok eklenmiş olabilir — en son geçerli)
    size_t cookiePos = 0;
    {
        // PyInstaller: cookie en sonda; yine de pencere içinde tara
        size_t lo = n >= 4096 ? n - 4096 : 0;
        for (size_t p = n - 24 + 1; p-- > lo; ) {
            if (memcmp(d + p, MEI_MAGIC, 8) == 0) { cookiePos = p; break; }
        }
        // bulunamadiysa tam tarama (buyuk dosyalar)
        if (!cookiePos) {
            for (size_t p = n - 24 + 1; p-- > 0; )
                if (memcmp(d + p, MEI_MAGIC, 8) == 0) { cookiePos = p; break; }
        }
    }
    if (!cookiePos) { res.error = "MEI cookie bulunamadi (PyInstaller degil?)"; return false; }
    if (cookiePos + 24 > n) { res.error = "cookie tasma"; return false; }
    // Iki cookie duzeni: klasik LE 24 bayt (<=5.x) · 6.x BE 88 bayt (!8sIIII64s)
    uint32_t pkgLen = 0, tocPos = 0, tocLen = 0;
    size_t cookieEnd = 0;
    bool v6 = false;
    {
        // 6.x: BE alanlar + pylib_name[64]
        uint32_t p6 = getbe32(d + cookiePos + 8);
        uint32_t t6 = getbe32(d + cookiePos + 12);
        uint32_t l6 = getbe32(d + cookiePos + 16);
        if (p6 && p6 <= n && t6 + l6 <= p6 && cookiePos + 88 <= n && cookiePos + 88 >= p6) {
            pkgLen = p6; tocPos = t6; tocLen = l6;
            res.pyvers = getbe32(d + cookiePos + 20);
            cookieEnd = cookiePos + 88;
            v6 = true;
        } else {
            pkgLen = rd32(d + cookiePos + 8);
            tocPos = rd32(d + cookiePos + 12);
            tocLen = rd32(d + cookiePos + 16);
            res.pyvers = rd32(d + cookiePos + 20);
            cookieEnd = cookiePos + 24;
        }
    }
    if (pkgLen == 0 || pkgLen > n) { res.error = "lengthofPackage gecersiz"; return false; }
    if (cookieEnd < pkgLen) { res.error = "paket boyut uyusmazligi"; return false; }
    size_t archStart = cookieEnd - pkgLen;
    if (tocPos + tocLen > pkgLen) { res.error = "TOC tasma"; return false; }
    const uint8_t* toc = d + archStart + tocPos;
    const uint8_t* tocEnd = toc + tocLen;

    // TOC yürüyüşü
    const uint8_t* q = toc;
    while (q + 18 <= tocEnd) {
        uint32_t entryLen, entryPos, csize, usize;
        uint8_t cflag, etype;
        if (v6) {   // !IIIIBc — BE
            entryLen = getbe32(q);
            entryPos = getbe32(q + 4);
            csize = getbe32(q + 8);
            usize = getbe32(q + 12);
            cflag = q[16];
            etype = q[17];
        } else {
            entryLen = rd32(q);
            entryPos = rd32(q + 4);
            csize = rd32(q + 8);
            usize = rd32(q + 12);
            cflag = q[16];
            etype = q[17];
        }
        if (entryLen < 18 || q + entryLen > tocEnd) break;
        const char* name = (const char*)q + 18;
        size_t nameLen = entryLen - 18;
        if (archStart + entryPos + csize > n) break;

        // veri
        std::vector<uint8_t> data;
        if (cflag) {
            std::vector<uint8_t> out;
            const uint8_t* csrc = d + archStart + entryPos;
            // PyInstaller: zlib tam akisi (RFC1950: 2 bayt baslik + ham veri + adler32)
            bool inflated = false;
            if (csize > 6 && (csrc[0] & 0x0f) == 8 && ((csrc[0] << 8) | csrc[1]) % 31 == 0) {
                std::vector<uint8_t> raw;
                if (deflate_inflate(csrc + 2, csize - 6, raw) && raw.size() == usize) {
                    out = std::move(raw);
                    inflated = true;
                }
            }
            if (!inflated && deflate_inflate(csrc, csize, out) && out.size() == usize) inflated = true;
            if (!inflated) {
                res.entries.push_back({std::string(name, nameLen), etype, 0, nullptr, "cozulemedi"});
                q += entryLen;
                continue;
            }
            data = std::move(out);
        } else {
            data.assign(d + archStart + entryPos, d + archStart + entryPos + csize);
        }
        // ad: 's'/'m' -> .pyc eki
        std::string fname(name, nameLen);
        if (etype == 's' || etype == 'm' || etype == 'M') {
            if (fname.size() < 4 || fname.compare(fname.size() - 4, 4, ".pyc") != 0)
                fname += ".pyc";
        }
        res.entries.push_back({fname, etype, data.size(), nullptr, "ok"});
        if (!outDir.empty()) {
            std::string path = outDir + (outDir.back() == '/' ? "" : "/") + fname;
            FILE* f = fopen(path.c_str(), "wb");
            if (f) { fwrite(data.data(), 1, data.size(), f); fclose(f); res.written++; }
        }
        q += entryLen;
    }
    res.ok = !res.entries.empty();
    res.magicPos = cookiePos;
    char buf[160];
    snprintf(buf, sizeof buf, "arşiv=%u bayt @%zu, TOC=%u girdi, pyvers=%u",
             pkgLen, archStart, (unsigned)res.entries.size(), res.pyvers);
    res.detail = buf;
    return res.ok;
}

// ============================================================ asar (Electron)
// Biçim: [u32 BE: headerSize][u32 BE: jsonSize][JSON (headerSize-8, 4-bayt hizali)]
//        + dosya verileri. JSON: {"files": {ad: {"offset": "N", "size": "M"}}}
// (offset'ler veri bölgesi başına göre)
// ============================================================ asar (Electron)
// electron/asar src/disk.ts BİREBİR (v2.0'daki BE okuma hatası düzeltildi —
// gerçek biçim: çift chromium-Pickle zinciri, LITTLE-ENDIAN):
//   u32LE@0 == 4 (pickle#1 yük boyutu — sabit)
//   u32LE@4  = headerSize (pickle#2 toplam boyut = 4 + align4(4 + jsonLen))
//   u32LE@8  = payloadSize (pickle#2 yükü = align4(4 + jsonLen))
//   u32LE@12 = jsonLen
//   '{' @16; JSON jsonLen bayt + 4'e hizalama sıfırları
//   VERİ BAŞLANGICI = 8 + headerSize  (tüm ofsetler buna göre)
// girdi: {offset:"ondalık-dize", size, unpacked?, executable?, integrity?}
namespace {
// mini JSON çözümleyici (asar TOC için yeterli: obj/dizi/dize/sayı)
struct AsarJson {
    std::string src; size_t p = 0;
    void ws() { while (p < src.size() && (src[p]==' '||src[p]=='\t'||src[p]=='\r'||src[p]=='\n')) ++p; }
    bool str(std::string& out) {
        ws();
        if (p >= src.size() || src[p] != '"') return false;
        ++p; out.clear();
        while (p < src.size() && src[p] != '"') {
            if (src[p] == '\\' && p + 1 < src.size()) { ++p; out.push_back(src[p]); }
            else out.push_back(src[p]);
            ++p;
        }
        if (p < src.size()) ++p;
        return true;
    }
    bool num(double& out) {
        ws(); size_t q = p;
        if (q < src.size() && (src[q]=='-'||src[q]=='+')) ++q;
        while (q < src.size() && isdigit((unsigned char)src[q])) ++q;
        if (q == p) return false;
        out = atof(src.substr(p, q - p).c_str());
        p = q; return true;
    }
    void skipValue() {
        ws();
        if (p >= src.size()) return;
        char c = src[p];
        if (c == '"') { std::string s; str(s); }
        else if (c == '{' || c == '[') {
            char open = c, close = (c=='{' ? '}' : ']');
            int depth = 0;
            while (p < src.size()) {
                if (src[p] == '"') { std::string s; str(s); continue; }
                if (src[p] == open) ++depth;
                else if (src[p] == close) { --depth; ++p; if (!depth) return; }
                ++p;
            }
        } else while (p < src.size() && src[p]!=',' && src[p]!='}' && src[p]!=']') ++p;
    }
};
// TOC yürüyüşü: {"files":{ad:{...,"files":{...}}}}
void asarWalk(const std::string& json, size_t objStart, const std::string& dir,
              const uint8_t* data, size_t n, size_t dataStart,
              const std::string& outDir, AsarResult& res) {
    AsarJson j; j.src = json; j.p = objStart;
    j.ws();
    if (j.p >= json.size() || json[j.p] != '{') return;
    ++j.p;
    while (true) {
        j.ws();
        if (j.p >= json.size() || json[j.p] == '}') return;
        std::string key;
        if (!j.str(key)) return;
        j.ws();
        if (j.p >= json.size() || json[j.p] != ':') return;
        ++j.p;
        j.ws();
        if (key == "files" && j.p < json.size() && json[j.p] == '{') {
            // iç dosya tablosu — özyinelemeli yürüyüş
            size_t inner = j.p;
            ++inner; // '{'
            while (true) {
                // inner: ad: değer
                AsarJson k; k.src = json; k.p = inner;
                k.ws();
                if (k.p >= json.size() || json[k.p] == '}') break;
                std::string fname;
                if (!k.str(fname)) break;
                k.ws();
                if (k.p >= json.size() || json[k.p] != ':') break;
                ++k.p;
                k.ws();
                size_t valStart = k.p;
                // bu değer: dosya objesi ya da dizi — tara
                if (k.p < json.size() && json[k.p] == '{') {
                    // dosya objesi: offset/size/unpacked/files/integrity
                    AsarJson v; v.src = json; v.p = valStart + 1;
                    std::string offStr, sizeStr, note = "ok";
                    double size = 0; bool unpacked = false; bool hasFiles = false;
                    while (true) {
                        v.ws();
                        if (v.p >= json.size() || json[v.p] == '}') break;
                        std::string fk;
                        if (!v.str(fk)) break;
                        v.ws();
                        if (v.p >= json.size() || json[v.p] != ':') break;
                        ++v.p;
                        if (fk == "offset") v.str(offStr);
                        else if (fk == "size") {
                            // gerçek asar: size dize ya da sayı olabilir (disk.ts acceptBoth)
                            v.ws();
                            if (v.p < json.size() && json[v.p] == '"') v.str(sizeStr);
                            else v.num(size);
                        }
                        else if (fk == "unpacked") { double x = 0; v.num(x); unpacked = x != 0; }
                        else if (fk == "files") { hasFiles = true; v.skipValue(); }
                        else if (fk == "integrity") {
                            v.skipValue();
                            if (note == "ok") note = "bütünlük-alanı";
                        }
                        else v.skipValue();
                        v.ws();
                        if (v.p < json.size() && json[v.p] == ',') ++v.p;
                    }
                    std::string full = dir.empty() ? fname : dir + "/" + fname;
                    if (hasFiles) {
                        asarWalk(json, valStart, full, data, n, dataStart, outDir, res);
                    } else {
                        uint64_t off = 0;
                        for (char c : offStr) if (isdigit((unsigned char)c)) off = off * 10 + (c - '0');
                        if (!sizeStr.empty()) {
                            size = 0;
                            for (char c : sizeStr) if (isdigit((unsigned char)c)) size = size * 10 + (c - '0');
                        }
                        res.entries.push_back({full, uint32_t(off), uint32_t(size), note});
                        if (unpacked) {
                            res.entries.back().note = "unpacked (yan-dizin)";
                        } else if (!outDir.empty() && dataStart + off + size <= n) {
                            std::string path = outDir + (outDir.back()=='/' ? "" : "/") + full;
                            std::error_code ec;
                            std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
                            FILE* f = fopen(path.c_str(), "wb");
                            if (f) { fwrite(data + dataStart + off, 1, size, f); fclose(f); res.written++; }
                            // asarmor-bloat: ofset >= 2^40 ya da ofset+boyut > veri
                            if (off >= (1ull << 40) || size == 1073741824)
                                res.entries.back().note = "asarmor-bloat (atlandı)";
                        } else if (!unpacked && dataStart + off + size > n) {
                            res.entries.back().note = "asarmor-bloat/taşma";
                        }
                    }
                }
                // sonraki anahtar
                AsarJson nx; nx.src = json; nx.p = k.p;
                nx.skipValue();
                nx.ws();
                if (nx.p < json.size() && json[nx.p] == ',') { inner = nx.p + 1; }
                else break;
            }
        } else {
            j.skipValue();
        }
        j.ws();
        if (j.p < json.size() && json[j.p] == ',') ++j.p;
        else break;
    }
}
} // namespace

bool asar_extract(const uint8_t* d, size_t n, const std::string& outDir,
                  AsarResult* r) {
    AsarResult dummy;
    AsarResult& res = r ? *r : dummy;
    res = AsarResult{};
    if (!outDir.empty()) { std::error_code ec; std::filesystem::create_directories(outDir, ec); }
    if (n < 16) { res.error = "cok kisa"; return false; }
    // çift pickle zinciri (LE) — electron/asar disk.ts readArchiveHeaderSync
    uint32_t p1 = rd32(d);                 // == 4
    uint32_t headerSize = rd32(d + 4);
    uint32_t payloadSize = rd32(d + 8);
    uint32_t jsonLen = rd32(d + 12);
    if (p1 != 4 || headerSize < 8 || headerSize > n || jsonLen == 0 || jsonLen > payloadSize
        || payloadSize != ((jsonLen + 4 + 3) & ~3u) || 16 + jsonLen > n || d[16] != '{') {
        res.error = "asar pickle zinciri gecersiz (LE kontrolu)";
        return false;
    }
    std::string json((const char*)d + 16, jsonLen);
    size_t dataStart = 8 + headerSize;     // VERİ = 8 + headerSize (düzeltildi!)
    asarWalk(json, 0, "", d, n, dataStart, outDir, res);
    res.ok = !res.entries.empty();
    char buf[160];
    snprintf(buf, sizeof buf, "pickle zinciri LE: headerSize=%u json=%u veri@%zu, %zu dosya",
             headerSize, jsonLen, dataStart, res.entries.size());
    res.detail = buf;
    return res.ok;
}

// ============================================================ wxapkg (WeChat)
// Biçim (korpus: KillWxapkg / wxappUnpacker):
//   [0xBE][4B BE: ayirma][4B BE: indexLength][4B BE: dataLength]
//   index: [4B BE: dosya sayisi] + dosya basina:
//          [4B BE: adLen][ad][4B BE: ofset][4B BE: boyut]
//   veri: index sonrasi (0xED ile biter)
bool wxapkg_extract(const uint8_t* d, size_t n, const std::string& outDir,
                    WxaResult* r) {
    WxaResult dummy;
    WxaResult& res = r ? *r : dummy;
    // ---- GOD MOD düzeltmesi (KillWxapkg/wux1an denetimi — 3 hata giderildi):
    //   1) lastMark 0xED @13 (EOF değil!)   2) fileCount u32BE @14
    //   3) girdi ofsetleri DOSYA BAŞINDAN MUTLAK; dataStart = 14 + indexLen
    res = WxaResult{};
    if (!outDir.empty()) { std::error_code ec; std::filesystem::create_directories(outDir, ec); }
    if (n < 18) { res.error = "cok kisa"; return false; }
    if (d[0] != 0xBE) { res.error = "0xBE magic yok"; return false; }
    uint32_t indexLen = getbe32(d + 5);
    uint32_t dataLen = getbe32(d + 9);
    bool lastOk = d[13] == 0xED;                      // @13 (eski kod EOF'a bakıyordu!)
    if (!lastOk) { res.error = "0xED son-isaret @13 yok"; return false; }
    if (14 + indexLen > n) { res.error = "index tasma"; return false; }
    uint32_t fileCount = getbe32(d + 14);             // @14 (eski kod @13 okuyordu!)
    if (fileCount > 102400) { res.error = "dosya sayisi sinir disi"; return false; }
    size_t dataStart = 14 + indexLen;
    const uint8_t* q = d + 18;
    const uint8_t* idxEnd = d + 14 + indexLen;
    for (uint32_t fi = 0; fi < fileCount && q + 12 <= idxEnd; ++fi) {
        uint32_t nameLen = getbe32(q);
        q += 4;
        if (nameLen > 1024 || q + nameLen + 8 > idxEnd) break;
        std::string name((const char*)q, nameLen);
        q += nameLen;
        uint32_t off = getbe32(q);        // MUTLAK (dosya başından!)
        uint32_t sz = getbe32(q + 4);
        q += 8;
        if (off < dataStart || off + sz > n || sz > 10 * 1024 * 1024) {
            res.entries.push_back({name, off, sz, "tasma"});
            continue;
        }
        res.entries.push_back({name, off, sz, "ok"});
        if (!outDir.empty()) {
            std::string path = outDir + (outDir.back() == '/' ? "" : "/") + name;
            std::error_code ec;
            std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
            FILE* f = fopen(path.c_str(), "wb");
            if (f) { fwrite(d + off, 1, sz, f); fclose(f); res.written++; }   // MUTLAK
        }
    }
    res.ok = !res.entries.empty();
    char buf[128];
    snprintf(buf, sizeof buf, "index=%u veri=%u 0xED@13=evet, %zu dosya (mutlak ofset)",
             indexLen, dataLen, res.entries.size());
    res.detail = buf;
    return res.ok;
}


} // namespace up

// ---------------------------------------------------------------------------
// engines.hpp sözleşmesi: bellek-içi FormatExtract sarmalayıcıları
// ---------------------------------------------------------------------------
FormatExtract formatsAsarExtract(const uint8_t* d, size_t n) {
    FormatExtract fe;
    up::AsarResult r;
    if (!up::asar_extract(d, n, "", &r)) { fe.error = r.error; fe.kind = "asar"; return fe; }
    fe.ok = true; fe.kind = "asar"; fe.info = r.detail;
    for (auto& e : r.entries) {
        // bellek-içi: ofset+boyut veri bölgesine göre — dosyaya yazılmadı
        std::vector<uint8_t> empty;
        fe.files.push_back({e.name, empty});
    }
    // içerikleri doldurmak için tekrar yürüt (disk yazımı boş outDir ile atlanır)
    // → asar_extract girdileri ofset/boyut verir; ham veriyi burada kesiyoruz
    if (n >= 16) {
        uint32_t headerSize = uint32_t(d[4]) | (uint32_t(d[5])<<8) | (uint32_t(d[6])<<16) | (uint32_t(d[7])<<24);
        size_t dataStart = 8 + headerSize;
        for (size_t i = 0; i < r.entries.size(); ++i) {
            const auto& e = r.entries[i];
            if (dataStart + e.offset + e.size > n) continue;
            fe.files[i].second.assign(d + dataStart + e.offset, d + dataStart + e.offset + e.size);
        }
    }
    return fe;
}

FormatExtract formatsWxapkgExtract(const uint8_t* d, size_t n) {
    FormatExtract fe;
    up::WxaResult r;
    if (!up::wxapkg_extract(d, n, "", &r)) { fe.error = r.error; fe.kind = "wxapkg"; return fe; }
    fe.ok = true; fe.kind = "wxapkg"; fe.info = r.detail;
    for (const auto& e : r.entries) {
        std::vector<uint8_t> empty;
        if (e.offset + e.size <= n)
            empty.assign(d + e.offset, d + e.offset + e.size);
        fe.files.push_back({e.name, empty});
    }
    return fe;
}

} // namespace parr
