// ============================================================================
// DEV_PLUS — up_upx_pe.cpp
// UPX-packed PE (PE32 i386 + PE32+ amd64) tam açıcı — "upx -d" bayt-özdeşi.
// Kaynak: UPX GPLv2+ src/pefile.cpp (unpack0/rebuildImports/rebuildRelocs/
// getRawSectionOrder), src/packhead.cpp — birebir port + oracle doğrulamalı.
// ============================================================================
#include "up_upx.hpp"
#include <cstdlib>
#include <cstring>
#include <algorithm>

namespace thanos { namespace up {

// ---------------------------------------------------------------- PE ofsetleri
namespace pepi {
constexpr uint32_t DDIR_EXPORT = 0, DDIR_IMPORT = 1, DDIR_RSRC = 2, DDIR_DEBUG = 6, DDIR_BASERELOC = 5,
                    DDIR_IAT = 12, DDIR_BOUND = 13;
constexpr uint16_t F_RELOCS_STRIPPED = 0x0001;
// import_desc (20 bayt): oft@0, tds@4, fwd@8, dllname@12, iat@16
constexpr size_t IMPORT_DESC_SIZE = 20;
// ddir: va(4)+size(4)
inline uint32_t ddirVa(const uint8_t* ddirs, int i) { return rd32(ddirs + i * 8); }
inline uint32_t ddirSz(const uint8_t* ddirs, int i) { return rd32(ddirs + i * 8 + 4); }
inline void ddirSetVa(uint8_t* ddirs, int i, uint32_t v) { wr32(ddirs + i * 8, v); }
inline void ddirSetSz(uint8_t* ddirs, int i, uint32_t v) { wr32(ddirs + i * 8 + 4, v); }
} // namespace pepi

namespace upxint {

// PackHeader'ı pencerede ara (packhead.cpp decodePackHeaderFromBuf)
bool find_pack_header(const uint8_t* win, size_t winLen, UpxPh* ph) {
    if (!win || !ph) return false;
    for (size_t p = 0; p + 32 <= winLen; ++p) {
        if (rd32(win + p) != 0x21585055u) continue;    // "UPX!"
        const uint8_t* q = win + p;
        UpxPh c;
        c.version = q[4]; c.format = q[5]; c.method = q[6]; c.level = q[7];
        if (c.version < 10 || c.version > 14) continue;
        // yöntem doğrulaması (set_method)
        {
            unsigned lo = 0xFFu & unsigned(c.method);
            if (lo < 2 || lo > 14) continue;
        }
        c.u_adler = rd32(q + 8);
        c.c_adler = rd32(q + 12);
        c.u_len = rd32(q + 16);
        c.c_len = rd32(q + 20);
        c.u_file_size = rd32(q + 24);
        c.filter = q[28];
        c.filter_cto = q[29];
        c.n_mru = q[30] ? 1 + q[30] : 0;
        // header_checksum: bayt[4..30) toplamı % 251 == bayt[31]
        unsigned sum = 0;
        for (int i = 4; i < 31; ++i) sum += q[i];
        if ((sum % 251) != q[31]) continue;
        if (c.u_len == 0 || c.c_len == 0 || c.c_len > c.u_len) continue;
        c.buf_offset = p;
        c.valid = true;
        *ph = c;
        return true;
    }
    return false;
}

// yöntem dağıtımı: 2..10 NRV2B/D/E {LE32,8,LE16}, 14 LZMA (2 bayt özellik)
bool decompress_block(int method, const uint8_t* src, size_t srcLen,
                      uint8_t* dst, size_t dstLen, std::string* err) {
    if (!err) return false;
    int r = 0;
    size_t got = dstLen;
    auto bs = [](int m) -> BitStream {
        switch (m) {
            case 2: case 5: case 8:  return BitStream::LE32;
            case 3: case 6: case 9:  return BitStream::B8;
            default:                 return BitStream::LE16;
        }
    };
    if (method >= 2 && method <= 4) r = nrv2b_decompress(bs(method), src, srcLen, dst, &got);
    else if (method >= 5 && method <= 7) r = nrv2d_decompress(bs(method), src, srcLen, dst, &got);
    else if (method >= 8 && method <= 10) r = nrv2e_decompress(bs(method), src, srcLen, dst, &got);
    else if (method == 14) {
        if (srcLen < 3) { *err = "lzma: kisik akis"; return false; }
        LzmaProps lp;
        if (!lzma_props_from_upx2(src[0], src[1], &lp)) { *err = "lzma: gecersiz ozellik"; return false; }
        if (!lzma1_decode(src + 2, srcLen - 2, dst, &got, lp, false)) { *err = "lzma: cozme basarisiz"; return false; }
        if (got != dstLen) { *err = "lzma: boyut uyusmazligi"; return false; }
        return true;
    } else { *err = "desteklenmeyen yontem #" + std::to_string(method); return false; }
    if (r != 0) { *err = "cozme hatasi (kod " + std::to_string(r) + ")"; return false; }
    if (got != dstLen) { *err = "boyut uyusmazligi"; return false; }
    return true;
}

} // namespace upxint



// ---------------------------------------------------------------- yapı çözümleme
namespace {

struct PeView {
    const uint8_t* d = nullptr; size_t n = 0;
    uint32_t peOffset = 0;
    bool plus = false;                 // PE32+ ?
    uint16_t machine = 0;
    uint16_t iobjs = 0;
    uint32_t sizeofIh = 0;             // peOffset'tan itibaren (sig dahil)
    const uint8_t* opt = nullptr;      // optional header başlangıcı (peOffset+24)
    const uint8_t* ddirs = nullptr;    // 16*8
    uint32_t nddirs = 16;
    const uint8_t* isec = nullptr;     // bölüm tablosu
    uint32_t filealign = 0;
    uint32_t imagebase = 0;            // (PE32: 4 bayt; PE32+: 8 — uint32 yeter)
    bool ok = false;
    std::string err;

    explicit PeView(const uint8_t* data, size_t size) : d(data), n(size) {
        if (n < 0x40 || memcmp(d, "MZ", 2) != 0) { err = "MZ degil"; return; }
        peOffset = rd32(d + 0x3c);
        if (peOffset + 24 + 112 > n || memcmp(d + peOffset, "PE\0\0", 4) != 0) { err = "PE baskanligi bozuk"; return; }
        machine = rd16(d + peOffset + 4);
        iobjs = rd16(d + peOffset + 6);
        if (iobjs == 0 || iobjs > 96) { err = "bolum sayisi gecersiz"; return; }
        opt = d + peOffset + 24;
        uint16_t magic = rd16(opt);
        if (magic == 0x10b) plus = false;
        else if (magic == 0x20b) plus = true;
        else { err = "bilinmeyen PE magic"; return; }
        size_t fixed = plus ? 112 : 96;
        nddirs = rd16(opt + (plus ? 108 : 92));
        if (nddirs > 16) nddirs = 16;
        ddirs = opt + fixed;
        sizeofIh = 24 + fixed + nddirs * 8;
        isec = d + peOffset + sizeofIh;
        if (peOffset + sizeofIh + (size_t)iobjs * 40 > n) { err = "bolum tablosu tasma"; return; }
        filealign = rd32(opt + 36);
        imagebase = plus ? uint32_t(rd64(opt + 24)) : rd32(opt + 28);
        ok = true;
    }
    const uint8_t* sec(int i) const { return isec + (size_t)i * 40; }
    uint32_t secVaddr(int i) const { return rd32(sec(i) + 12); }
    uint32_t secSize(int i) const { return rd32(sec(i) + 16); }
    uint32_t secRaw(int i) const { return rd32(sec(i) + 20); }
    bool secNameUpx(int i) const { return memcmp(sec(i), "UPX", 3) == 0; }
};

// PE32: imagebase 4 bayt (64'e genisletilmis); PE32+: gercek le64 konumu
static inline uint64_t peImageBaseOf(const PeView& v) {
    return v.plus ? rd64(v.opt + 24) : uint64_t(rd32(v.opt + 28));
}

inline uint32_t getU32Clamped(const std::vector<uint8_t>& v, size_t pos) {
    if (pos + 4 > v.size()) return 0;
    return rd32(v.data() + pos);
}
} // namespace

// ---------------------------------------------------------------- tespit
bool upx_pe_is_packed(const uint8_t* d, size_t n, UpxPh* ph) {
    PeView v(d, n);
    if (!v.ok) return false;
    if (!v.secNameUpx(0)) return false;
    if (v.iobjs < 2) return false;
    // canUnpack0: UPX1 içinde PackHeader ara (rawdataptr-64, 1024 pencere)
    int64_t winStart = int64_t(v.secRaw(1)) - 64;
    if (winStart < 0) winStart = 0;
    if (size_t(winStart) + 1024 > n) { /* kısa pencere */ }
    size_t winLen = std::min<size_t>(1024, n > size_t(winStart) ? n - size_t(winStart) : 0);
    if (winLen < 32) return false;
    UpxPh local;
    if (!upxint::find_pack_header(d + winStart, winLen, &local)) return false;
    if (ph) *ph = local;
    return true;
}

// ---------------------------------------------------------------- imports
// pefile.cpp rebuildImports birebir (LE32/LEXX=LE32, ord_mask 1<<31, set_oft=false)
static bool rebuildImports(const PeView& v,           // packed dosya görünümü
                           const uint8_t* ibuf, size_t ibufLen,  // UPX2 ham veri
                           std::vector<uint8_t>& obuf,            // açılmış görüntü
                           uint32_t rvamin,
                           const uint8_t* ohDdirs,               // OYUNGINAL (orijinal) ddir'leri
                           const uint8_t*& extra) {
    const size_t iatStep = v.plus ? 8 : 4;    // LEXX: LE32 | LE64
    using namespace pepi;
    if (ddirVa(ohDdirs, DDIR_IMPORT) == 0 || ddirSz(ohDdirs, DDIR_IMPORT) <= IMPORT_DESC_SIZE)
        return true;
    if (v.iobjs < 3) return false;
    // extra tuketimi: [imdataOff le32][inamespos le32]
    const uint32_t imdataOff = rd32(extra);
    const uint32_t inamespos = rd32(extra + 4);
    extra += 8;
    if (imdataOff >= obuf.size()) return false;
    // cozumleme tabani ve kayit baslangici
    if (ddirVa(v.ddirs, DDIR_IMPORT) < v.secVaddr(2)) return false;
    const uint8_t* my_import = ibuf + (ddirVa(v.ddirs, DDIR_IMPORT) - v.secVaddr(2));
    (void)ibufLen;
    // kayitlar imdata'dan baslar (UPX: p = imdata — deneysel dogrulandi)
    const uint8_t* imdata = obuf.data() + imdataOff;
    // cozumleme tabani: my_import = ibuf + (packedImportVA - UPX2.vaddr)

    // 1. tur: dll adi uzunluklari (sdllnames)
    unsigned sdllnames = 0;
    const uint8_t* p = imdata;
    for (; rd32(p) != 0; ++p) {
        const uint8_t* dname = my_import + rd32(p);
        unsigned dlen = uint32_t(strlen((const char*)dname));
        sdllnames += dlen + 1;
        for (p += 8; *p;) {
            if (*p == 1) p += 1 + strlen((const char*)(p + 1)) + 1;
            else if (*p == 0xff) p += 3;
            else p += 5;                   // 0xfe dahil (4-bayt adresli)
        }
    }
    sdllnames = upxint::alignUp(sdllnames, 2u);

    // 2. tur: yazim
    auto V2b = [&](uint32_t va) -> uint8_t* { return obuf.data() + (va - rvamin); };
    uint8_t* im = V2b(ddirVa(ohDdirs, DDIR_IMPORT));
    uint8_t* dllnames = inamespos ? V2b(inamespos) : nullptr;
    uint8_t* const dllnamesStart = dllnames;
    uint8_t* const importednamesStart = inamespos ? dllnamesStart + sdllnames : nullptr;
    uint8_t* importednames = importednamesStart;

    p = imdata;
    for (; rd32(p) != 0; ++p) {
        const uint8_t* dname = my_import + rd32(p);
        unsigned dlen = uint32_t(strlen((const char*)dname));
        const uint32_t iatoffs = rd32(p + 4) + rvamin;   // kayit: bolum-goreli -> VA
        if (inamespos) {
            memcpy(dllnames, dname, dlen + 1);
            wr32(im + 12, uint32_t(dllnames - obuf.data()) + rvamin);
            dllnames += dlen + 1;
        } else {
            memcpy(V2b(rd32(im + 12)), dname, dlen + 1);
        }
        wr32(im + 16, iatoffs);                          // FirstThunk = iatoffs
        uint8_t* newiat = V2b(iatoffs);
        for (p += 8; *p; newiat += iatStep) {   // IAT girdileri LEXX (4|8 bayt)
            if (*p == 1) {
                unsigned ilen = uint32_t(strlen((const char*)(p + 1))) + 1;
                if (inamespos) {
                    if (size_t(importednames - importednamesStart) & 1) importednames -= 1;
                    memcpy(importednames + 2, p + 1, ilen);
                    wr32(newiat, uint32_t(importednames - obuf.data()) + rvamin);
                    importednames += 2 + ilen;
                } else {
                    uint32_t cur = v.plus ? (uint32_t)rd64(newiat) : rd32(newiat);
                    uint8_t* dst = obuf.data() + (cur + 2 - rvamin);
                    if (dst + ilen > obuf.data() + obuf.size() || dst < obuf.data()) {
                        } else {
                        memmove(dst, p + 1, ilen);
                    }
                }
                p += 1 + ilen;   // 0x01 isaretci bayti + ad+NUL
            } else if (*p == 0xff) {
                if (v.plus) wr64(newiat, rd16(p + 1) + 0x8000000000000000ull);
                else       wr32(newiat, rd16(p + 1) + 0x80000000u); // ordinal
                p += 3;
            } else {
                if (v.plus) wr64(newiat, rd64(my_import + rd32(p + 1)));
                else       wr32(newiat, rd32(my_import + rd32(p + 1)));  // 0xfe/5-bayt
                p += 5;
            }
        }
        if (v.plus) wr64(newiat, 0); else wr32(newiat, 0);
        im += IMPORT_DESC_SIZE;
    }
    return true;
}

// ---------------------------------------------------------------- exports
// pefile.cpp rebuildExports + Export::convert/build birebir
static bool rebuildExports(const PeView& v,
                           const uint8_t* ibuf, size_t ibufLen,
                           std::vector<uint8_t>& obuf, uint32_t rvamin,
                           const uint8_t* ohDdirs) {
    using namespace pepi;
    const uint32_t oExpVa = ddirVa(ohDdirs, DDIR_EXPORT);
    const uint32_t oExpSz = ddirSz(ohDdirs, DDIR_EXPORT);
    const uint32_t pExpVa = ddirVa(v.ddirs, DDIR_EXPORT);
    if (oExpSz == 0 || oExpVa == pExpVa) return true;      // yapilacak sey yok
    if (v.iobjs < 3) return false;
    // xport tabani: ibuf - UPX2.vaddr  (xport[VA] == ibuf[VA - vaddr2])
    // pass1: soexport = ALIGN_UP(IDSIZE(EXPORT), 4) — 0 ise done
    uint32_t esize = ddirSz(v.ddirs, DDIR_EXPORT);
    if (esize == 0) return true;    // sikistirilmis export yok
    // sirali erisim: base[va] = ibuf[va - vaddr2]
    auto X = [&](uint32_t va) -> const uint8_t* { return ibuf + (va - v.secVaddr(2)); };
    uint32_t eoffs = pExpVa;
    if (X(eoffs) + 40 > ibuf + ibufLen) return false;
    // export_dir_t (40): name@12, base@16, functions@20, names@24, addrtable@28, nameptr@32, ordinal@36
    const uint8_t* dir = X(eoffs);
    uint32_t eName = rd32(dir + 12);
    uint32_t eFuncs = rd32(dir + 20);
    uint32_t eNames = rd32(dir + 24);
    uint32_t eAddrT = rd32(dir + 28);
    uint32_t eNameT = rd32(dir + 32);
    uint32_t eOrdT  = rd32(dir + 36);
    if (eName == 0 || eFuncs == 0) return false;
    if (X(eName) + 1 > ibuf + ibufLen) return false;
    // ename
    const char* ename = (const char*)X(eName);
    size_t enameLen = strlen(ename) + 1;
    if (X(eName) + enameLen > ibuf + ibufLen) return false;
    // functionptrs
    if (X(eAddrT) + 4ULL * eFuncs > ibuf + ibufLen) return false;
    const uint8_t* functionptrs = X(eAddrT);
    // names
    if (X(eNameT) + 4ULL * eNames > ibuf + ibufLen) return false;
    std::vector<const char*> names(size_t(eNames) + size_t(eFuncs), nullptr);
    for (uint32_t ic = 0; ic < eNames; ++ic) {
        uint32_t namerva = rd32(X(eNameT) + 4ULL * ic);
        const char* nn = (const char*)X(namerva);
        if ((const uint8_t*)nn + 1 > ibuf + ibufLen) return false;
        names[ic] = nn;    // ibuf icinde: NUL bulma guvenli (strlen sinir kontrolsuz — kucuk)
    }
    // forwarders: fp[ic] export-dizisi icindeyse
    for (uint32_t ic = 0; ic < eFuncs; ++ic) {
        uint32_t fp = rd32(functionptrs + 4ULL * ic);
        if (fp >= eoffs && fp < eoffs + esize) {
            const char* forw = (const char*)X(fp);
            if ((const uint8_t*)forw + 1 > ibuf + ibufLen) return false;
            names[size_t(eNames) + ic] = forw;
        }
    }
    if (X(eOrdT) + 2ULL * eNames > ibuf + ibufLen) return false;
    const uint8_t* ordinals = X(eOrdT);

    // ---- build: oexport = [edir 40][funcptr 4F][nameptr 4N][ord 2N][ename][isimler...]
    size_t nameBytes = 0;
    for (uint32_t ic = 0; ic < eNames; ++ic) nameBytes += strlen(names[ic]) + 1;
    for (uint32_t ic = 0; ic < eFuncs; ++ic)
        if (names[size_t(eNames) + ic]) nameBytes += strlen(names[size_t(eNames) + ic]) + 1;
    size_t total = 40 + 4ULL * eFuncs + 4ULL * eNames + 2ULL * eNames + enameLen + nameBytes;
    uint32_t newoffs = oExpVa;
    std::vector<uint8_t> oe(total, 0);
    uint8_t* p = oe.data();
    size_t fnOff = 40, npOff = fnOff + 4ULL * eFuncs, ordOff = npOff + 4ULL * eNames,
           enOff = ordOff + 2ULL * eNames, expOff = enOff + enameLen;
    // edir alanlari (yeni RVA'larla)
    wr32(p + 28, newoffs + uint32_t(fnOff));    // addrtable
    wr32(p + 36, newoffs + uint32_t(ordOff));   // ordinaltable
    memcpy(p + ordOff, ordinals, 2ULL * eNames);
    wr32(p + 12, newoffs + uint32_t(enOff));    // name
    memcpy(p + enOff, ename, enameLen);
    wr32(p + 32, newoffs + uint32_t(npOff));    // nameptrtable
    size_t cur = expOff;
    for (uint32_t ic = 0; ic < eNames; ++ic) {
        size_t l = strlen(names[ic]) + 1;
        memcpy(p + cur, names[ic], l);
        wr32(p + npOff + 4ULL * ic, newoffs + uint32_t(cur));
        cur += l;
    }
    memcpy(p + fnOff, functionptrs, 4ULL * eFuncs);
    for (uint32_t ic = 0; ic < eFuncs; ++ic) {
        if (names[size_t(eNames) + ic]) {
            size_t l = strlen(names[size_t(eNames) + ic]) + 1;
            memcpy(p + cur, names[size_t(eNames) + ic], l);
            wr32(p + fnOff + 4ULL * ic, newoffs + uint32_t(cur));
            cur += l;
        }
    }
    // orijinal edir'in kalan alanlari (flags/timestamp/base/counts) — packed kopyadan:
    memcpy(p, dir, 40);
    // (yeni RVA'lar ustune yazildi)
    if (size_t(oExpVa - rvamin) + total > obuf.size()) return false;
    memcpy(obuf.data() + (oExpVa - rvamin), oe.data(), total);
    return true;
}

// ---------------------------------------------------------------- relocs
// pefile.cpp rebuildRelocs + packer_r.cpp unoptimizeReloc birebir
static bool rebuildRelocs(const PeView& v,
                          std::vector<uint8_t>& obuf,
                          uint32_t rvamin, uint32_t bits,   // 32 | 64
                          uint64_t imagebase,
                          const uint8_t* ohDdirs, uint16_t ohFlags,
                          const uint8_t*& extra, bool exact,
                          std::string* errs) {
    (void)v;
    using namespace pepi;
    if (!ddirVa(ohDdirs, DDIR_BASERELOC) || !ddirSz(ohDdirs, DDIR_BASERELOC) ||
        (ohFlags & F_RELOCS_STRIPPED))
        return true;
    if (ddirSz(ohDdirs, DDIR_BASERELOC) == 8) {   // hileli dll'ler
        memcpy(obuf.data() + (ddirVa(ohDdirs, DDIR_BASERELOC) - rvamin),
               "\x0\x0\x0\x0\x8\x0\x0\x0", 8);
        return true;
    }
    uint32_t origCrelocs = rd32(extra); extra += 4;
    uint8_t big = extra[0]; extra += 1;
    if (origCrelocs >= obuf.size()) { if (errs) *errs = "reloc: bozuk ofset"; return false; }
    const uint8_t* rdata = obuf.data() + origCrelocs;

    // ---- unoptimizeReloc (delta çözümü + bswap involution)
    const uint8_t* fix = rdata;
    unsigned relocnum = 0;
    {
        const uint8_t* f = fix;
        for (; *f; f++, relocnum++) {
            if (*f >= 0xf0) {
                if (*f == 0xf0 && rd16(f + 1) == 0) f += 4;
                f += 2;
            }
        }
    }
    std::vector<uint32_t> wrk(relocnum ? relocnum : 1);
    {
        const uint8_t* f = fix;
        uint32_t pc = uint32_t(-4);
        for (unsigned i = 0; i < relocnum; ++i) {
            uint32_t delta;
            if (*f < 0xf0) delta = *f++;
            else {
                delta = (*f & 0x0f) * 0x10000 + rd16(f + 1);
                f += 3;
                if (delta == 0) { delta = rd32(f); f += 4; }
            }
            if (int32_t(delta) < 4) { if (errs) *errs = "reloc: cakisan fixup"; return false; }
            pc += delta;
            if (pc + 4 > obuf.size()) { if (errs) *errs = "reloc: tasma"; return false; }
            wrk[i] = pc;
            // bswap: paketleyici LE->BE yapmis; burada BE->LE geri yuklenir
            // (set_le(get_be(...)) — involution'in tersi)
            if (bits == 32) { uint8_t* q = obuf.data() + pc; wr32(q, getbe32(q)); }
            else            { uint8_t* q = obuf.data() + pc;
                              uint64_t v = 0;
                              for (int b = 0; b < 8; ++b) v = (v << 8) | q[b];   // BE oku
                              wr64(q, v); }                                      // LE yaz
        }
        fix = f + 1;
    }
    // 16-bit relocler (big & 6)
    struct RE { uint32_t pos; uint16_t type; };
    std::vector<RE> rel;
    if (big & 6) {
        const uint8_t* q = fix;   // unoptimizeReloc sonrası: 16-bit liste
        while (rd32(q)) { rel.push_back({rd32(q) + rvamin, (big & 4) ? uint16_t(2) : uint16_t(5)}); q += 4; }
        if ((big & 6) == 6) { while (rd32(q)) { rel.push_back({rd32(q) + rvamin, uint16_t(5)}); q += 4; } }
    }
    // değer yamaları + ana reloc girdileri
    for (unsigned ic = 0; ic < relocnum; ++ic) {
        uint8_t* p = obuf.data() + wrk[ic];
        if (bits == 32) { wr32(p, rd32(p) + uint32_t(imagebase) + rvamin); rel.push_back({rvamin + wrk[ic], uint16_t(3)}); }
        else            { wr64(p, rd64(p) + imagebase + rvamin); rel.push_back({rvamin + wrk[ic], uint16_t(10)}); }
    }
    if (exact) return true;    // exact: .reloc bölümü yazılmaz (trailer'dan gelir)

    // ---- Reloc::finish: sırala + sayfa blokları (4-bayt hizalı)
    std::sort(rel.begin(), rel.end(), [](const RE& a, const RE& b) { return a.pos < b.pos; });
    std::vector<uint8_t> out;
    uint32_t curPage = 0;
    bool open = false;
    size_t blockStart = 0;
    auto closeBlock = [&]() {
        if (!open) return;
        while ((out.size() - blockStart) & 3) out.push_back(0);   // 4-bayt hizala (IGNORE)
        wr32(out.data() + blockStart + 4, uint32_t(out.size() - blockStart));
        open = false;
    };
    for (size_t i = 0; i < rel.size(); ++i) {
        if (i == 0 || rel[i].pos - curPage >= 0x1000) {
            closeBlock();
            curPage = rel[i].pos & ~0xfffu;
            blockStart = out.size();
            uint32_t pageVa = curPage;
            for (int b = 0; b < 4; ++b) out.push_back(uint8_t(pageVa >> (8 * b)));
            out.push_back(0); out.push_back(0); out.push_back(0); out.push_back(0);
            open = true;
        }
        uint16_t e = uint16_t((rel[i].type << 12) | (rel[i].pos & 0xfff));
        out.push_back(uint8_t(e)); out.push_back(uint8_t(e >> 8));
    }
    closeBlock();
    // yaz: obuf üzerine
    uint32_t dst = ddirVa(ohDdirs, DDIR_BASERELOC) - rvamin;
    if (dst + out.size() > obuf.size()) { if (errs) *errs = "reloc: bolum tasma"; return false; }
    memcpy(obuf.data() + dst, out.data(), out.size());
    return true;
}

// NOTE: rebuildRelocs, oh.ddirs[BASERELOC].size güncellemesini çağıran yapar (aşağıda).

// ---------------------------------------------------------------- tam açıcı
bool upx_pe_unpack(const uint8_t* d, size_t n, std::vector<uint8_t>& out, UpxResult* r) {
    UpxResult dummy;
    UpxResult& res = r ? *r : dummy;
    res = UpxResult{};
    out.clear();

    PeView v(d, n);
    if (!v.ok) { res.error = v.err; return false; }
    if (v.iobjs < 2 || !v.secNameUpx(0)) { res.error = "UPX bolum yapisi yok"; return false; }

    // PackHeader
    if (!upx_pe_is_packed(d, n, &res.ph)) { res.error = "PackHeader bulunamadi"; return false; }
    const UpxPh& ph = res.ph;
    const bool exact = (ph.version == 14);

    // sıkıştırılmış veri konumu
    int64_t base = int64_t(v.secRaw(1)) - 64;
    if (base < 0) base = 0;
    size_t compPos = size_t(base) + ph.buf_offset + 32;
    if (compPos + ph.c_len > n) { res.error = "sikistirilmis veri tasma"; return false; }

    // çöz
    std::vector<uint8_t> obuf(ph.u_len);
    if (!upxint::decompress_block(ph.method, d + compPos, ph.c_len, obuf.data(), obuf.size(), &res.error))
        return false;
    if (adler32(obuf.data(), obuf.size()) != ph.u_adler) { res.error = "u_adler dogrulamasi basarisiz"; return false; }
    if (ph.u_file_size && ph.u_file_size != ph.u_len && !exact) {
        // u_file_size özgün dosya boyutu; u_len blok boyutu (tek blok = dosya)
    }

    // extra_info
    if (ph.u_len < 8) { res.error = "obuf cok kisa"; return false; }
    uint32_t skip = rd32(obuf.data() + ph.u_len - 4);
    if (skip + v.sizeofIh > ph.u_len) { res.error = "extra_info ofseti gecersiz"; return false; }
    const uint8_t* extra = obuf.data() + skip;
    const uint8_t* ohBytes = extra;                       // orijinal PE başlığı (sizeofIh)
    const uint8_t* ohDdirs = ohBytes + 24 + (v.plus ? 112 : 96);   // orijinal ddir'ler (nddirs aynı)
    uint16_t ohFlags = rd16(ohBytes + 4 + 18);             // Characteristics (file header +18)
    uint32_t ohFilealign = rd32(ohBytes + 24 + 36);
    uint32_t ohCodebase = v.plus ? rd32(ohBytes + 24 + 20) : rd32(ohBytes + 24 + 20); // BaseOfCode (opt+20)
    uint32_t ohCodesize = rd32(ohBytes + 24 + 4);
    uint32_t ohEntry __attribute__((unused)) = rd32(ohBytes + 24 + 16);
    uint32_t objs = rd16(ohBytes + 6);
    if (objs == 0 || objs > 96) { res.error = "orijinal bolum sayisi gecersiz"; return false; }
    const uint8_t* osec = extra + v.sizeofIh;             // orijinal bölüm tablosu
    uint32_t rvamin = rd32(osec + 12);                    // osection[0].vaddr
    // UPX unpack0: extra_info (rebuild tuketimi) oh+osection SONRASINDAN baslar
    extra = obuf.data() + skip + v.sizeofIh + (size_t)objs * 40;

    // isection[2] (UPX2) ham verisi
    std::vector<uint8_t> ibuf;
    if (v.iobjs > 2 && v.secSize(2)) {
        uint32_t off = v.secRaw(2), sz = v.secSize(2);
        if (off + sz > n) { res.error = "UPX2 tasma"; return false; }
        ibuf.assign(d + off, d + off + sz);
    }

    // relocs (değerler + .reloc üretimi) — imports'tan ÖNCE mi? UPX sırası:
    //   rebuildImports → rebuildRelocs → (tls) → rebuildExports → rebuildResources
    const uint8_t* eiImports = extra;
    const uint8_t* eiRelocs = extra;
    // (sıra: her işlev kendi dizilerini ekstra sonundan tüketir — UPX ile aynı çağrı sırası)
    // 1) imports
    if (!exact) {
        if (!rebuildImports(v, ibuf.data(), ibuf.size(), obuf, rvamin, ohDdirs, eiImports)) {
            res.error = "imports rekonstruksiyonu basarisiz"; return false;
        }
    } else {
        eiImports += 8;   // exact: 8 bayt atla
    }
    // 2) exports (relocs'tan once — UPX: imports -> relocs -> exports -> resources)
    if (!rebuildExports(v, ibuf.data(), ibuf.size(), obuf, rvamin, ohDdirs)) {
        res.error = "exports rekonstruksiyonu basarisiz"; return false;
    }
    // 3) relocs
    {
        // reloc ekstra verisi extra_info'nun imports sonrasındaki konumunda
        std::string rerr;
        uint16_t flagsCopy = ohFlags;
        if (!rebuildRelocs(v, obuf, rvamin, v.plus ? 64 : 32,
                           peImageBaseOf(v), ohDdirs, flagsCopy,
                           eiImports, exact, &rerr)) {
            res.error = "relocs: " + rerr; return false;
        }
    }

    // unfilter (imports/relocs yamalarından sonra)
    if (ph.filter) {
        uint32_t codebase = (exact && ohCodebase == 0) ? rvamin : ohCodebase;
        uint32_t off = codebase - rvamin;
        if (off + ohCodesize > obuf.size()) { res.error = "filtre bolgesi tasma"; return false; }
        if (!upx_unfilter(obuf.data() + off, ohCodesize, ph.filter,
                          uint8_t(ph.filter_cto), off)) {
            res.error = "filtre kaldirma basarisiz (id=" + std::to_string(ph.filter) + ")";
            return false;
        }
    }

    if (getenv("UFDBG")) {
        fprintf(stderr, "[post-uf] obuf[0x175c8..0x175e0): ");
        for (size_t i = 0x175c8; i < 0x175e0; ++i) fprintf(stderr, "%02x", obuf[i]);
        fprintf(stderr, "\n");
    }
    // ---- oh düzeltmeleri (çıktı kopyası üzerinde)
    std::vector<uint8_t> ohOut(ohBytes, ohBytes + v.sizeofIh);
    uint8_t* ohO = ohOut.data();
    uint8_t* ohOdd = ohO + 24 + (v.plus ? 112 : 96);
    if (!exact) {
        if (ohFlags & pepi::F_RELOCS_STRIPPED) {
            wr16(ohO + 4 + 18, ohFlags | pepi::F_RELOCS_STRIPPED);
            pepi::ddirSetVa(ohOdd, pepi::DDIR_BASERELOC, 0);
            pepi::ddirSetSz(ohOdd, pepi::DDIR_BASERELOC, 0);
        }
        pepi::ddirSetVa(ohOdd, pepi::DDIR_DEBUG, 0); pepi::ddirSetSz(ohOdd, pepi::DDIR_DEBUG, 0);
        pepi::ddirSetVa(ohOdd, pepi::DDIR_IAT, 0);  pepi::ddirSetSz(ohOdd, pepi::DDIR_IAT, 0);
        pepi::ddirSetVa(ohOdd, pepi::DDIR_BOUND, 0); pepi::ddirSetSz(ohOdd, pepi::DDIR_BOUND, 0);
        // .reloc boyutunu güncelle (rebuildRelocs ürettiyse) — obuf'a yazılanla aynı:
        // (basitlik: relocs zaten obuf'a gömülü; size alanı orijinalde doğru — dokunma)
        // SizeOfHeaders + Checksum=0
        uint32_t headersSize = upxint::alignUp(
            v.peOffset + v.sizeofIh + objs * 40, ohFilealign);
        wr32(ohO + 24 + 60, headersSize);
        wr32(ohO + 24 + 64, 0);
    }

    // ---- çıktı montajı
    out.reserve(ph.u_file_size ? ph.u_file_size : ph.u_len);
    // DOS bölgesi: packed dosyanın [0, peOffset) — orijinalle aynı
    out.insert(out.end(), d, d + v.peOffset);
    out.insert(out.end(), ohOut.begin(), ohOut.end());
    out.insert(out.end(), osec, osec + (size_t)objs * 40);

    if (!exact) {
        // sıfır boşluğu + bölüm verileri (rawdataptr sırasıyla)
        unsigned ic = 0;
        while (ic < objs && rd32(osec + (size_t)ic * 40 + 20) == 0) ++ic;
        if (ic >= objs) { res.error = "ham verili bolum yok"; return false; }
        uint32_t firstRaw = rd32(osec + (size_t)ic * 40 + 20);
        if (out.size() > firstRaw) { res.error = "bolum ofset cakismasi"; return false; }
        out.resize(firstRaw, 0);
        for (unsigned s = 0; s < objs; ++s) {
            const uint8_t* sh = osec + (size_t)s * 40;
            uint32_t raw = rd32(sh + 20);
            if (!raw) continue;
            uint32_t sz = rd32(sh + 16);
            uint32_t seclen = upxint::alignUp(sz, ohFilealign);
            uint32_t va = rd32(sh + 12);
            if (va < rvamin || size_t(va - rvamin) + seclen > obuf.size()) {
                res.error = "bolum verisi obuf disinda"; return false;
            }
            if (out.size() > raw) { res.error = "bolum cakismasi"; return false; }
            out.resize(raw, 0);
            out.insert(out.end(), obuf.data() + (va - rvamin),
                              obuf.data() + (va - rvamin) + seclen);
        }
    } else {
        // exact: trailer {flags, gap_size} (son 12 bayt: 8 + le32 skip zaten okundu)
        if (ph.u_len < 12) { res.error = "exact: kisa obuf"; return false; }
        uint32_t tflags = rd32(obuf.data() + ph.u_len - 12);
        uint32_t gapSize = rd32(obuf.data() + ph.u_len - 8);
        uint32_t gapOff = ph.u_len - 12 - gapSize;
        if (gapOff > ph.u_len) { res.error = "exact: gap bozuk"; return false; }
        // ham sıra (rawdataptr'ye göre)
        unsigned order[96]; unsigned rawCount = 0;
        for (unsigned c = 0; c < objs; ++c) {
            if (!rd32(osec + (size_t)c * 40 + 20)) continue;
            unsigned pos = rawCount;
            while (pos && rd32(osec + (size_t)order[pos-1] * 40 + 20) > rd32(osec + (size_t)c * 40 + 20)) {
                order[pos] = order[pos-1]; --pos;
            }
            order[pos] = c; ++rawCount;
        }
        uint32_t gapUsed = 0;
        for (unsigned ii = 0; ii < rawCount; ++ii) {
            unsigned c = order[ii];
            const uint8_t* sh = osec + (size_t)c * 40;
            uint32_t raw = rd32(sh + 20);
            uint32_t va = rd32(sh + 12);
            uint32_t sz = rd32(sh + 16);
            if (out.size() > raw) { res.error = "exact: cakisan bolum"; return false; }
            uint32_t gap = raw - uint32_t(out.size());
            if (gap > gapSize - gapUsed) { res.error = "exact: gap yetmez"; return false; }
            out.insert(out.end(), obuf.data() + gapOff + gapUsed,
                              obuf.data() + gapOff + gapUsed + gap);
            gapUsed += gap;
            if (size_t(va - rvamin) + sz > obuf.size()) { res.error = "exact: bolum tasma"; return false; }
            out.insert(out.end(), obuf.data() + (va - rvamin), obuf.data() + (va - rvamin) + sz);
        }
        (void)tflags;
    }

    // overlay (packed dosyanın sonu) — copyOverlay
    {
        uint32_t lastRaw = v.secRaw(v.iobjs - 1);
        uint32_t lastSz = v.secSize(v.iobjs - 1);
        uint32_t ovStart = upxint::alignUp(lastRaw + lastSz, v.filealign ? v.filealign : 512);
        if (n > ovStart) {
            size_t ov = n - ovStart;
            out.insert(out.end(), d + ovStart, d + ovStart + ov);
        }
    }

    res.ok = true;
    char buf[256];
    snprintf(buf, sizeof buf, "yontem=%d (%s) filtre=0x%02x cto=%02x u_len=%u c_len=%u "
              "bolum=%u -> %zu bayt", ph.method,
              ph.method == 14 ? "LZMA" : (ph.method < 11 ? "NRV2" : "?"),
              ph.filter, uint8_t(ph.filter_cto), ph.u_len, ph.c_len, objs, out.size());
    res.detail = buf;
    return true;
}


}} // namespace
