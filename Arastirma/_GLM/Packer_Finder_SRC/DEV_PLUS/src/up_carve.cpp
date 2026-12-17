// ============================================================================
// AVENGERS_PLUS_HARDCORE — up_carve.cpp
// entropy-map carve.py birebir çekirdek (boyut çözücüler dahil) +
// neoz genişletilmiş magic kümesi + metin sınıflama. Taşınabilir (MinGW dahil).
// ============================================================================
#include "up_carve.hpp"
#include <cstdio>
#include <cstring>
#include <algorithm>

namespace thanos { namespace up {

static const size_t MAX_SCAN = 64u << 20;   // entropy-map MAX_SCAN (carve.py:8)

struct Magic { const char* magic; size_t len; const char* kind; const char* ext; };
static const Magic MAGICS[] = {
    // ---- entropy-map 18 (carve.py:23-42) ----
    {"\x89PNG\r\n\x1a\n", 8, "PNG image", "png"},
    {"\xff\xd8\xff", 3, "JPEG image", "jpg"},
    {"GIF87a", 6, "GIF image", "gif"}, {"GIF89a", 6, "GIF image", "gif"},
    {"PK\x03\x04", 4, "ZIP archive", "zip"},
    {"7z\xbc\xaf\x27\x1c", 6, "7-Zip archive", "7z"},
    {"Rar!\x1a\x07\x00", 7, "RAR archive (v4)", "rar"},
    {"Rar!\x1a\x07\x01\x00", 8, "RAR5 archive", "rar"},
    {"\x1f\x8b\x08", 3, "gzip stream", "gz"},
    {"BZh9", 4, "bzip2 stream", "bz2"},
    {"\xfd" "7zXZ\x00", 6, "xz stream", "xz"},
    {"%PDF-", 5, "PDF document", "pdf"},
    {"\xd0\xcf\x11\xe0\xa1\xb1\x1a\xe1", 8, "OLE compound file", "ole"},
    {"SQLite format 3\x00", 16, "SQLite database", "sqlite"},
    {"MZ", 2, "PE executable", "exe"},
    {"\x7f" "ELF", 4, "ELF binary", "elf"},
    {"dex\n", 4, "Dalvik executable", "dex"},
    {"ustar", 5, "tar header", "tar"},
    // ---- neoz/peid-rs fileinfo.rs:139-224 (AVENGERS_PLUS_HARDCORE eklentisi) ----
    {"BM", 2, "BMP image", "bmp"},
    {"RIFF", 4, "RIFF container", ""},
    {"\x00\x01\x00\x00", 4, "TrueType font", "ttf"},
    {"OTTO", 4, "OpenType font", "otf"},
    {"wOFF", 4, "WOFF font", "woff"},
    {"wOF2", 4, "WOFF2 font", "woff2"},
    {"\x00asm", 4, "WebAssembly module", "wasm"},
    {"OggS", 4, "Ogg container", "ogg"},
    {"fLaC", 4, "FLAC audio", "flac"},
    {"ID3", 3, "MP3 audio", "mp3"},
    {"ftyp", 4, "MP4 container", "mp4"},
};
static const size_t kNM = sizeof(MAGICS) / sizeof(MAGICS[0]);

// taşınabilir bayt-arama (memmem yok — MinGW uyumu)
static const uint8_t* findBytes(const uint8_t* hay, size_t hayLen,
                                const uint8_t* needle, size_t needleLen) {
    if (!needleLen || needleLen > hayLen) return nullptr;
    for (size_t i = 0; i + needleLen <= hayLen; ++i)
        if (hay[i] == needle[0] && memcmp(hay + i, needle, needleLen) == 0)
            return hay + i;
    return nullptr;
}
static inline uint32_t rdBE32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

// ---- boyut çözücüler (carve.py:45-75) ----
static long pngSize(const uint8_t* d, size_t n, size_t off) {
    size_t pos = off + 8;
    while (pos + 8 <= n) {
        uint32_t len = rdBE32(d + pos);
        if (memcmp(d + pos + 4, "IEND", 4) == 0) return (long)(pos + 12 - off);
        if (len > n) return -1;
        pos += 12 + len;
    }
    return -1;
}
static long zipSize(const uint8_t* d, size_t n, size_t off) {
    // İLK EOCD (PK\x05\x06) — carve.py blob.find ileri-yönlü ilk vuruşu alır
    for (size_t e = off; e + 4 <= n; ++e) {
        if (memcmp(d + e, "PK\x05\x06", 4) == 0) {
            if (e + 22 > n) return -1;
            uint16_t comment; memcpy(&comment, d + e + 20, 2);
            return (long)(e + 22 + comment - off);
        }
    }
    return -1;
}
static long jpegSize(const uint8_t* d, size_t n, size_t off) {
    for (size_t i = off + 2; i + 1 < n; ++i)
        if (d[i] == 0xFF && d[i + 1] == 0xD9) return (long)(i + 2 - off);
    return -1;
}

// ---- doğrulayıcılar (carve.py:78-121 + neoz) ----
static bool validate(const uint8_t* d, size_t n, size_t off, const char* ext) {
    if (!strcmp(ext, "exe")) {
        if (off + 0x40 > n) return false;
        uint32_t lfanew; memcpy(&lfanew, d + off + 0x3C, 4);
        return lfanew + 4 <= n - off && memcmp(d + off + lfanew, "PE\0\0", 4) == 0;
    }
    if (!strcmp(ext, "elf")) {
        if (off + 6 > n) return false;
        uint8_t cls = d[off + 4], dat = d[off + 5];
        return (cls == 1 || cls == 2) && (dat == 1 || dat == 2);
    }
    if (!strcmp(ext, "gz"))   return off + 4 <= n && (d[off + 3] & 0xE0) == 0;
    if (!strcmp(ext, "tar"))  return off + 262 <= n && memcmp(d + off + 257, "ustar", 5) == 0;
    if (!strcmp(ext, "7z"))   return off + 32 <= n;
    if (!strcmp(ext, "dex")) {
        return off + 8 <= n && d[off+4] >= '0' && d[off+4] <= '9' &&
               d[off+5] >= '0' && d[off+5] <= '9' && d[off+6] >= '0' && d[off+6] <= '9';
    }
    if (!strcmp(ext, "sqlite")) return off + 18 <= n && d[off + 16] == 1 && d[off + 17] == 0;
    if (!strcmp(ext, "bmp")) {          // neoz: bfSize (LE @+2) >= 26 ve sınır içinde
        if (off + 6 > n) return false;
        uint32_t fsz; memcpy(&fsz, d + off + 2, 4);
        return fsz >= 26 && fsz <= n - off;
    }
    if (!strcmp(ext, "mp3")) return off + 5 <= n && d[off + 3] >= '0' && d[off + 3] <= '5';
    return true;
}

static const char* riffSub(const uint8_t* d, size_t n, size_t off) {
    if (off + 12 > n) return nullptr;
    if (memcmp(d + off + 8, "WEBP", 4) == 0) return "WebP image|webp";
    if (memcmp(d + off + 8, "WAVE", 4) == 0) return "WAV audio|wav";
    if (memcmp(d + off + 8, "AVI ", 4) == 0) return "AVI video|avi";
    return nullptr;
}

CarveReport carve_objects(const uint8_t* d, size_t n) {
    CarveReport rep;
    if (!d || n < 8) return rep;
    size_t lim = n < MAX_SCAN ? n : MAX_SCAN;
    std::vector<CarvedObject> found;
    for (size_t mi = 0; mi < kNM; ++mi) {
        const Magic& m = MAGICS[mi];
        size_t start = 0;
        while (found.size() < 512) {
            if (start + m.len > lim) break;
            const uint8_t* hit = findBytes(d + start, lim - start,
                                           (const uint8_t*)m.magic, m.len);
            if (!hit) break;
            size_t off = (size_t)(hit - d);
            start = off + 1;
            if (off == 0) continue;                     // kapsayıcının kendisi değil (carve.py:163)
            CarvedObject o;
            o.ext = m.ext; o.offset = off; o.kind = m.kind;
            // RIFF alt-tür (neoz)
            if (!strcmp(m.kind, "RIFF container")) {
                const char* sub = riffSub(d, n, off);
                if (!sub) continue;
                char kind[32]; snprintf(kind, sizeof kind, "%s", sub);
                char* bar = strchr(kind, '|');
                if (bar) { *bar = 0; o.ext = bar + 1; o.kind = kind; }
            }
            // MP4: "ftyp" listede magic — gerçek kutu başlangıcı off-4
            if (!strcmp(m.kind, "MP4 container")) {
                if (off < 4) continue;
                o.offset = off - 4;
                if (o.offset == 0) continue;
            }
            if (!validate(d, n, o.offset, o.ext.c_str())) continue;
            // boyut çözücü
            long sz = -1;
            if (o.ext == "png") sz = pngSize(d, n, o.offset);
            else if (o.ext == "zip") sz = zipSize(d, n, o.offset);
            else if (o.ext == "jpg") sz = jpegSize(d, n, o.offset);
            else if (!strcmp(m.kind, "RIFF container") && o.offset + 8 <= n)
                sz = (long)(rdBE32(d + o.offset + 4) + 8);
            else if (o.ext == "mp4" && o.offset + 4 <= n) {
                uint32_t bs; memcpy(&bs, d + o.offset, 4);
                if (bs > 0 && bs <= n - o.offset) sz = (long)bs;
            }
            if (sz >= 0) { o.size = (size_t)sz; o.sizeResolved = true; }
            else if (sz < 0 && (o.ext == "png" || o.ext == "zip" || o.ext == "jpg"))
                continue;    // _acceptable: çözülemeyen reddet (carve.py:124-134)
            bool dup = false;
            for (const auto& f : found)
                if (f.offset == o.offset && f.ext == o.ext) { dup = true; break; }
            if (!dup) found.push_back(std::move(o));
        }
    }
    std::sort(found.begin(), found.end(),
              [](const CarvedObject& a, const CarvedObject& b) { return a.offset < b.offset; });
    // bilinmeyen boyutlar: sonraki vuruşa kadar miras (carve.py:171-175)
    for (size_t i = 0; i < found.size(); ++i) {
        if (found[i].sizeResolved) continue;
        size_t end = (i + 1 < found.size()) ? found[i + 1].offset : n;
        found[i].size = end > found[i].offset ? end - found[i].offset : 0;
    }
    rep.objects = std::move(found);
    return rep;
}

size_t carve_extract(const CarveReport& rep, const uint8_t* d, size_t n,
                     const std::string& outDir) {
    if (rep.objects.empty() || outDir.empty() || !d) return 0;
    size_t written = 0;
    for (size_t i = 0; i < rep.objects.size(); ++i) {
        const CarvedObject& o = rep.objects[i];
        size_t sz = o.size ? o.size : (n - o.offset);
        if (o.offset + sz > n) sz = n - o.offset;
        if (!sz) continue;
        char name[512];
        snprintf(name, sizeof name, "%s/%03zu_%08zx.%s",
                 outDir.c_str(), i, o.offset, o.ext.c_str());
        FILE* f = fopen(name, "wb");
        if (!f) continue;
        fwrite(d + o.offset, 1, sz, f);
        fclose(f);
        ++written;
    }
    return written;
}

// ---------------------------------------------------------------- metin sınıflama
TextClass classify_text(const uint8_t* d, size_t n) {
    TextClass t;
    if (!d || !n) return t;
    if (n >= 3 && d[0] == 0xEF && d[1] == 0xBB && d[2] == 0xBF) t.encoding = "utf8-bom";
    else if (n >= 2 && d[0] == 0xFF && d[1] == 0xFE) t.encoding = "utf16le";
    else if (n >= 2 && d[0] == 0xFE && d[1] == 0xFF) t.encoding = "utf16be";
    size_t lim = n < 65536 ? n : 65536;
    size_t printable = 0;
    for (size_t i = 0; i < lim; ++i) {
        uint8_t c = d[i];
        if ((c >= 0x20 && c <= 0x7E) || c == '\n' || c == '\r' || c == '\t') ++printable;
    }
    t.printableRatio = (double)printable / lim;
    bool utf16 = t.encoding == "utf16le" || t.encoding == "utf16be";
    t.isText = utf16 || t.printableRatio >= 0.90;
    if (t.encoding.empty()) t.encoding = "ascii";
    if (!t.isText) return t;
    size_t lf = 0, cr = 0, crlf = 0;
    for (size_t i = 0; i < lim; ++i) {
        if (d[i] == '\n') ++lf;
        if (d[i] == '\r') { ++cr; if (i + 1 < lim && d[i + 1] == '\n') ++crlf; }
    }
    if (cr == crlf && cr > 0) t.lineEndings = "crlf";
    else if (cr > 0 && crlf == 0) t.lineEndings = "cr";
    else if (cr > crlf) t.lineEndings = "mixed";
    else t.lineEndings = "lf";
    if (n >= 2 && d[0] == '#' && d[1] == '!') {
        size_t e = 2;
        while (e < n && d[e] != '\n' && e - 2 < 120) ++e;
        t.shebang.assign((const char*)d + 2, e - 2);
        if (t.shebang.find("python") != std::string::npos) t.sourceLang = "python";
        else if (t.shebang.find("node") != std::string::npos) t.sourceLang = "javascript";
        else if (t.shebang.find("sh") != std::string::npos) t.sourceLang = "shell";
        else if (t.shebang.find("perl") != std::string::npos) t.sourceLang = "perl";
        else if (t.shebang.find("ruby") != std::string::npos) t.sourceLang = "ruby";
    }
    if (t.sourceLang.empty()) {
        size_t cl = n < 4096 ? n : 4096;
        std::string head((const char*)d, cl);
        auto has = [&](const char* k) { return head.find(k) != std::string::npos; };
        if (has("<?xml") || (has("<") && has("</"))) t.sourceLang = "xml";
        else if (has("<!DOCTYPE") || has("<html")) t.sourceLang = "html";
        else if ((has("{") && has("\"") && (has(":") || has(","))) && !has("<")) t.sourceLang = "json";
        else if (has("---") && has(":")) t.sourceLang = "yaml";
        else if (has("def ") || (has("import ") && (has("class ") || has("self")))) t.sourceLang = "python";
        else if (has("function") || has("=>") || has("var ")) t.sourceLang = "javascript";
    }
    return t;
}

}} // namespace
