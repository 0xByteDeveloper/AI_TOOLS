// ============================================================================
// PackerFinderGOD — engines/pyinstaller.cpp
// PyInstaller paket listesi (TOC) — DEV_PLUS up_formats.cpp'deki DOĞRU 18-bayt
// girdi düzeninin portu (sss_engine.cpp'deki 25-baytlı yanlış düzen DEĞİL).
//
// [DÜZELTME] sss_engine.cpp:498-509 TOC başlığını 25 bayt sanıyordu
// (type @+20, name @+21) → adın 2./3. harfi tip sanılıyordu; PYZ/EP sayımı ve
// pyimod00_crypto_key tespiti bozuluyordu. Kanonik düzen (PyInstaller
// PyInstaller/loader/pyimod01_archive.py CArchiveReader):
//   [entryLen(4)][entryPos(4)][cmprsdDataSize(4)][uncmprsdDataSize(4)]
//   [cflag(1)][typecode(1)][name...]     → 18 bayt sabit başlık, ad @+18
// ============================================================================
#include "engines/pyinstaller.hpp"
#include "core/ziparc.hpp"
#include <cstring>

namespace pfg { namespace up {


static const char MEI_MAGIC[9] = "MEI\014\013\012\013\016";

static inline uint32_t rd32(const uint8_t* p) {
    return (uint32_t)(p[0] | (p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
}
static inline uint32_t getbe32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

PyiResult pyinstallerList(const uint8_t* d, size_t n) {
    PyiResult res;
    if (n < 24) { res.error = "dosya cok kisa"; return res; }

    // MEI cookie: önce son 4 KB, yoksa tam tarama
    size_t cookiePos = 0;
    {
        size_t lo = n >= 4096 ? n - 4096 : 0;
        for (size_t p = n - 24 + 1; p-- > lo; )
            if (memcmp(d + p, MEI_MAGIC, 8) == 0) { cookiePos = p; break; }
        if (!cookiePos) {
            for (size_t p = n - 24 + 1; p-- > 0; )
                if (memcmp(d + p, MEI_MAGIC, 8) == 0) { cookiePos = p; break; }
        }
    }
    if (!cookiePos) { res.error = "MEI cookie yok (PyInstaller degil?)"; return res; }
    if (cookiePos + 24 > n) { res.error = "cookie tasma"; return res; }
    res.tespit = true;

    // klasik LE 24 bayt (<=5.x) · 6.x BE 88 bayt (!8sIIII64s)
    uint32_t pkgLen = 0, tocPos = 0, tocLen = 0;
    size_t cookieEnd = 0;
    bool v6 = false;
    uint32_t p6 = getbe32(d + cookiePos + 8);
    uint32_t t6 = getbe32(d + cookiePos + 12);
    uint32_t l6 = getbe32(d + cookiePos + 16);
    if (p6 && p6 <= n && (uint64_t)t6 + l6 <= p6 && cookiePos + 88 <= n && cookiePos + 88 >= p6) {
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
    res.v6 = v6;
    if (pkgLen == 0 || pkgLen > n) { res.error = "lengthofPackage gecersiz"; return res; }
    if (cookieEnd < (size_t)pkgLen) { res.error = "paket boyut uyusmazligi"; return res; }
    size_t archStart = cookieEnd - (size_t)pkgLen;
    res.archStart = archStart;   // [v1.1.0] boru hattı extract için
    if ((uint64_t)tocPos + tocLen > pkgLen) { res.error = "TOC tasma"; return res; }
    const uint8_t* toc = d + archStart + tocPos;
    const uint8_t* tocEnd = toc + tocLen;

    // TOC yürüyüşü — [DÜZELTME] 18 bayt sabit başlık (25 DEĞİL)
    const uint8_t* q = toc;
    while (q + 18 <= tocEnd) {
        uint32_t entryLen, entryPos, csize, usize;
        uint8_t cflag, etype;
        if (v6) {   // !IIIIBc — BE
            entryLen = getbe32(q);
            entryPos = getbe32(q + 4);
            csize    = getbe32(q + 8);
            usize    = getbe32(q + 12);
            cflag    = q[16];
            etype    = q[17];
        } else {
            entryLen = rd32(q);
            entryPos = rd32(q + 4);
            csize    = rd32(q + 8);
            usize    = rd32(q + 12);
            cflag    = q[16];
            etype    = q[17];
        }
        if (entryLen < 18 || (size_t)(q - toc) + entryLen > tocLen) break;
        PyiEntry e;
        e.name.assign((const char*)q + 18, entryLen - 18);   // ad @+18 (DOĞRU)
        e.type = etype; e.pos = entryPos; e.csize = csize; e.usize = usize;
        e.compressed = (cflag != 0);
        if (e.type == 'z' || e.type == 'Z') res.isPyc = true;
        res.entries.push_back(std::move(e));
        q += entryLen;
    }
    res.ok = !res.entries.empty();
    if (!res.ok) res.error = "TOC bos/ayristirilamadi";
    return res;
}

// girdiyi çöz (zlib RFC1950 / ham deflate) — limit: usize kontrolü
bool pyinstallerExtractEntry(const uint8_t* d, size_t n, const PyiEntry& e,
                             size_t archStart, std::vector<uint8_t>& out) {
    if (archStart + e.pos + e.csize > n) return false;
    const uint8_t* csrc = d + archStart + e.pos;
    if (!e.compressed) {
        out.assign(csrc, csrc + e.csize);
        return out.size() == e.usize || e.usize == 0;
    }
    std::vector<uint8_t> raw;
    // RFC1950: 2 bayt başlık + ham veri + adler32(4)
    if (e.csize > 6 && (csrc[0] & 0x0f) == 8 && ((((int)csrc[0] << 8) | csrc[1]) % 31) == 0) {
        if (ziparc::Inflator::inflateRaw(csrc + 2, e.csize - 6, raw) && raw.size() == e.usize) {
            out = std::move(raw);
            return true;
        }
    }
    raw.clear();
    if (ziparc::Inflator::inflateRaw(csrc, e.csize, raw) && raw.size() == e.usize) {
        out = std::move(raw);
        return true;
    }
    return false;
}

}} // namespace pfg::up
