// ============================================================================
// PackerFinderGOD v1.1.0 — parr/upx_pe.cpp  [PARITY RESTORATION — motor 14/14]
// UPX-packed PE (PE32 i386 + PE32+ amd64) TAM STATİK AÇICI — "upx -d"
// bayt-özdeşi hedefi. Kaynak: DEV_PLUS up_upx_pe.cpp (birebir port), türetme
// UPX GPLv2+ src/pefile.cpp (unpack0/rebuildImports/rebuildRelocs/
// rebuildExports), src/packhead.cpp.
//
// [S-GUARD] DEV_PLUS portunda ASAN altında sınır aşımı üretebilen ham
// yürüyüşler (strlen/rd32/rd16 döngüleri, obuf yazımları) bu portta
// uç-nokta denetimli versiyonlarla değiştirildi; ALGORİTMA değişmedi.
// Test gerçeği: oracle — gerçek upx 4.2.4 ile paketlenmiş örnekler +
// upx -d çıktısıyla bayt karşılaştırması (scripts/pf_upx_oracle.py).
// ============================================================================
#include "engines.hpp"
#include "upx_upx.hpp"
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <algorithm>

namespace parr { namespace up {

// ---------------------------------------------------------------- PE ofsetleri
namespace pepi {
constexpr uint32_t DDIR_EXPORT = 0, DDIR_IMPORT = 1, DDIR_RSRC = 2, DDIR_DEBUG = 6,
                    DDIR_BASERELOC = 5, DDIR_IAT = 12, DDIR_BOUND = 13;
constexpr uint16_t F_RELOCS_STRIPPED = 0x0001;
// import_desc (20 bayt): oft@0, tds@4, fwd@8, dllname@12, iat@16
constexpr size_t IMPORT_DESC_SIZE = 20;
// ddir: va(4)+size(4)
inline uint32_t ddirVa(const uint8_t* ddirs, int i) { return rd32(ddirs + i * 8); }
inline uint32_t ddirSz(const uint8_t* ddirs, int i) { return rd32(ddirs + i * 8 + 4); }
inline void ddirSetVa(uint8_t* ddirs, int i, uint32_t v) { wr32(ddirs + i * 8, v); }
inline void ddirSetSz(uint8_t* ddirs, int i, uint32_t v) { wr32(ddirs + i * 8 + 4, v); }
} // namespace pepi

// [DBG] PFGOD_UPX_DBG ortam degiskeni -> rebuild hata noktalarini stderr'e yazar
static bool upxDbgFail(const char* fn, int line) {
    if (::getenv("PFGOD_UPX_DBG"))
        fprintf(stderr, "[upx_pe] %s basarisiz @ satir %d\n", fn, line);
    return false;
}


namespace {

// [S-GUARD] uç-nokta denetimli bayt-sayma (NUL bulamazsa kalan uzunluk)
inline size_t bstrlen(const uint8_t* p, const uint8_t* end) {
    size_t n = 0;
    while (p + n < end && p[n]) ++n;
    return n;   // NUL dahil DEĞİL
}
// [S-GUARD] uç-nokta denetimli okumalar (taşmada 0)
inline uint32_t rdB32(const uint8_t* p, const uint8_t* end) {
    return (p + 4 <= end) ? rd32(p) : 0;
}
inline uint16_t rdB16(const uint8_t* p, const uint8_t* end) {
    return (p + 2 <= end) ? rd16(p) : 0;
}
inline uint8_t rdB8(const uint8_t* p, const uint8_t* end) {
    return (p < end) ? *p : 0;
}

// ---------------------------------------------------------------- yapı çözümleme
struct PeView {
    const uint8_t* d = nullptr; size_t n = 0;
    size_t   peOffset = 0;
    bool plus = false;                 // PE32+ ?
    uint16_t machine = 0;
    uint16_t iobjs = 0;
    uint32_t sizeofIh = 0;             // peOffset'tan itibaren (sig dahil)
    const uint8_t* opt = nullptr;      // optional header başlangıcı (peOffset+24)
    const uint8_t* ddirs = nullptr;    // 16*8
    uint32_t nddirs = 16;
    const uint8_t* isec = nullptr;     // bölüm tablosu
    uint32_t filealign = 0;
    bool ok = false;
    std::string err;

    explicit PeView(const uint8_t* data, size_t size) : d(data), n(size) {
        if (n < 0x40 || memcmp(d, "MZ", 2) != 0) { err = "MZ degil"; return; }
        // [S-GUARD] size_t aritmetiği: uint32 peOffset taşması imkânsız
        size_t pe = rd32(d + 0x3c);
        if (pe + 24 + 112 > n || memcmp(d + pe, "PE\0\0", 4) != 0) { err = "PE baskanligi bozuk"; return; }
        peOffset = pe;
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
        sizeofIh = uint32_t(24 + fixed + (size_t)nddirs * 8);
        isec = d + peOffset + sizeofIh;
        if (peOffset + sizeofIh + (size_t)iobjs * 40 > n) { err = "bolum tablosu tasma"; return; }
        filealign = rd32(opt + 36);
        ok = true;
    }
    const uint8_t* sec(int i) const { return isec + (size_t)i * 40; }
    uint32_t secVaddr(int i) const { return rd32(sec(i) + 12); }
    uint32_t secSize(int i) const { return rd32(sec(i) + 16); }
    uint32_t secRaw(int i) const { return rd32(sec(i) + 20); }
    bool secNameUpx(int i) const { return memcmp(sec(i), "UPX", 3) == 0; }
};

// imagebase: PE32 4 bayt (64'e genişletilmiş); PE32+ gerçek le64 konumu
static inline uint64_t peImageBaseOf(const PeView& v) {
    return v.plus ? rd64(v.opt + 24) : uint64_t(rd32(v.opt + 28));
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
    size_t winLen = std::min<size_t>(1024, n > size_t(winStart) ? n - size_t(winStart) : 0);
    if (winLen < 32) return false;
    UpxPh local;
    if (!upxint::find_pack_header(d + winStart, winLen, &local)) return false;
    if (ph) *ph = local;
    return true;
}

namespace {

// ---------------------------------------------------------------- imports
// pefile.cpp rebuildImports birebir (LE32/LEXX=LE32, ord_mask 1<<31, set_oft=false)
static bool rebuildImports(const PeView& v,           // packed dosya görünümü
                           const uint8_t* ibuf, size_t ibufLen,  // UPX2 ham veri
                           std::vector<uint8_t>& obuf,            // açılmış görüntü
                           uint32_t rvamin,
                           const uint8_t* ohDdirs,               // ORİJİNAL ddir'leri
                           const uint8_t*& extra) {
    const size_t iatStep = v.plus ? 8 : 4;    // LEXX: LE32 | LE64
    using namespace pepi;
    if (ddirVa(ohDdirs, DDIR_IMPORT) == 0 || ddirSz(ohDdirs, DDIR_IMPORT) <= IMPORT_DESC_SIZE)
        return true;
    if (v.iobjs < 3) return upxDbgFail("rebuild", __LINE__);
    uint8_t* OB = obuf.data();
    const uint8_t* OB_END = OB + obuf.size();
    if (extra + 8 > OB_END) return upxDbgFail("rebuild", __LINE__);             // [S-GUARD]
    const uint32_t imdataOff = rd32(extra);
    const uint32_t inamespos = rd32(extra + 4);
    extra += 8;
    if (imdataOff >= obuf.size()) return upxDbgFail("rebuild", __LINE__);
    if (ddirVa(v.ddirs, DDIR_IMPORT) < v.secVaddr(2)) return upxDbgFail("rebuild", __LINE__);
    if (ddirVa(v.ddirs, DDIR_IMPORT) - v.secVaddr(2) >= ibufLen) return upxDbgFail("rebuild", __LINE__);  // [S-GUARD]
    const uint8_t* my_import = ibuf + (ddirVa(v.ddirs, DDIR_IMPORT) - v.secVaddr(2));
    const uint8_t* IM_END = ibuf + ibufLen;
    // kayıtlar imdata'dan başlar (UPX: p = imdata — deneysel doğrulandı)
    const uint8_t* imdata = OB + imdataOff;

    // 1. tur: dll adı uzunlukları (sdllnames)
    unsigned sdllnames = 0;
    const uint8_t* p = imdata;
    while (p + 4 <= OB_END && rd32(p) != 0) {          // [S-GUARD] uç denetimli
        uint32_t dnOff = rd32(p);
        if (dnOff >= ibufLen) return upxDbgFail("rebuild", __LINE__);            // [S-GUARD]
        const uint8_t* dname = my_import + dnOff;
        unsigned dlen = unsigned(bstrlen(dname, IM_END));   // [S-GUARD]
        if (dname + dlen >= IM_END && dname != IM_END) return upxDbgFail("rebuild", __LINE__);  // [S-GUARD]
        sdllnames += dlen + 1;
        bool bad = false;
        for (p += 8; p < OB_END && *p;) {              // [S-GUARD] uç denetimli
            if (*p == 1) { size_t l = bstrlen(p + 1, OB_END); if (p + 1 + l >= OB_END) { bad = true; break; } p += 1 + l + 1; }
            else if (*p == 0xff) { if (p + 3 > OB_END) { bad = true; break; } p += 3; }
            else { if (p + 5 > OB_END) { bad = true; break; } p += 5; }  // 0xfe dahil
        }
        if (bad || p >= OB_END) return upxDbgFail("rebuild", __LINE__);          // [S-GUARD]
        ++p;                                           // 0 sonlandırıcıyı atla
    }
    sdllnames = upxint::alignUp(sdllnames, 2u);

    // 2. tur: yazım
    auto V2b = [&](uint32_t va) -> uint8_t* {          // [S-GUARD] VA→obuf, taşmada nullptr
        if (va < rvamin || va - rvamin >= obuf.size()) return nullptr;
        return OB + (va - rvamin);
    };
    uint32_t impVa = ddirVa(ohDdirs, DDIR_IMPORT);
    uint8_t* im = V2b(impVa);
    if (!im || im + IMPORT_DESC_SIZE > OB_END) return upxDbgFail("rebuild", __LINE__);   // [S-GUARD]
    uint8_t* dllnames = inamespos ? V2b(inamespos) : nullptr;
    if (inamespos && !dllnames) return upxDbgFail("rebuild", __LINE__);          // [S-GUARD]
    uint8_t* const dllnamesStart = dllnames;
    uint8_t* const importednamesStart = inamespos ? dllnamesStart + sdllnames : nullptr;
    if (importednamesStart && importednamesStart >= OB_END) return upxDbgFail("rebuild", __LINE__);  // [S-GUARD]
    uint8_t* importednames = importednamesStart;

    p = imdata;
    while (p + 4 <= OB_END && rd32(p) != 0) {          // [S-GUARD] uç denetimli
        uint32_t dnOff = rd32(p);
        if (dnOff >= ibufLen) return upxDbgFail("rebuild", __LINE__);            // [S-GUARD]
        const uint8_t* dname = my_import + dnOff;
        unsigned dlen = unsigned(bstrlen(dname, IM_END));   // [S-GUARD]
        if (dname + dlen + 1 > IM_END) return upxDbgFail("rebuild", __LINE__);    // [S-GUARD] (NUL dahil)
        if (p + 8 > OB_END) return upxDbgFail("rebuild", __LINE__);              // [S-GUARD]
        const uint32_t iatoffs = rd32(p + 4) + rvamin;  // kayıt: bölüm-göreli → VA
        if (inamespos) {
            if (dllnames + dlen + 1 > OB_END) return upxDbgFail("rebuild", __LINE__);   // [S-GUARD]
            memcpy(dllnames, dname, dlen + 1);
            if (im + 16 > OB_END) return upxDbgFail("rebuild", __LINE__);        // [S-GUARD]
            wr32(im + 12, uint32_t(dllnames - OB) + rvamin);
            dllnames += dlen + 1;
        } else {
            if (im + 16 > OB_END) return upxDbgFail("rebuild", __LINE__);        // [S-GUARD]
            uint8_t* dn = V2b(rd32(im + 12));
            if (!dn || dn + dlen + 1 > OB_END) return upxDbgFail("rebuild", __LINE__);  // [S-GUARD]
            memcpy(dn, dname, dlen + 1);
        }
        if (im + 20 > OB_END) return upxDbgFail("rebuild", __LINE__);            // [S-GUARD]
        wr32(im + 16, iatoffs);                          // FirstThunk = iatoffs
        uint8_t* newiat = V2b(iatoffs);
        if (!newiat) return upxDbgFail("rebuild", __LINE__);                     // [S-GUARD]
        bool bad = false;
        for (p += 8; p < OB_END && *p; newiat += iatStep) {   // [S-GUARD] uç denetimli
            if (newiat + iatStep > OB_END) { bad = true; break; }  // [S-GUARD]
            if (*p == 1) {
                unsigned ilen = unsigned(bstrlen(p + 1, OB_END)) + 1;   // [S-GUARD]
                if (p + 1 + ilen > OB_END) { bad = true; break; }      // [S-GUARD]
                if (inamespos) {
                    if (importednames + 2 + ilen > OB_END) { bad = true; break; }  // [S-GUARD]
                    if (size_t(importednames - importednamesStart) & 1) importednames -= 1;
                    memcpy(importednames + 2, p + 1, ilen);
                    wr32(newiat, uint32_t(importednames - OB) + rvamin);
                    importednames += 2 + ilen;
                } else {
                    uint32_t cur = v.plus ? (uint32_t)rd64(newiat) : rd32(newiat);
                    if (cur + 2 < rvamin || size_t(cur + 2 - rvamin) + ilen > obuf.size()) { bad = true; break; }  // [S-GUARD]
                    uint8_t* dst = OB + (cur + 2 - rvamin);
                    memmove(dst, p + 1, ilen);
                }
                p += 1 + ilen;   // 0x01 işaretçi baytı + ad+NUL
            } else if (*p == 0xff) {
                if (p + 3 > OB_END) { bad = true; break; }       // [S-GUARD]
                if (v.plus) wr64(newiat, rd16(p + 1) + 0x8000000000000000ull);
                else       wr32(newiat, rd16(p + 1) + 0x80000000u); // ordinal
                p += 3;
            } else {
                if (p + 5 > OB_END) { bad = true; break; }       // [S-GUARD]
                uint32_t srcOff = rd32(p + 1);
                if (srcOff >= ibufLen) { bad = true; break; }    // [S-GUARD]
                if (v.plus) { if (srcOff + 8 > ibufLen) { bad = true; break; }   // [S-GUARD]
                              wr64(newiat, rd64(my_import + srcOff)); }
                else       wr32(newiat, rd32(my_import + srcOff));  // 0xfe/5-bayt
                p += 5;
            }
        }
        if (bad) return upxDbgFail("rebuild", __LINE__);
        if (newiat + iatStep > OB_END) return upxDbgFail("rebuild", __LINE__);   // [S-GUARD] son NULL
        if (v.plus) wr64(newiat, 0); else wr32(newiat, 0);
        im += IMPORT_DESC_SIZE;
        if (im + IMPORT_DESC_SIZE > OB_END) return upxDbgFail("rebuild", __LINE__);   // [S-GUARD] sonrayı k_lmaz
        ++p;   // [DZ-UPE1] girdi listesi 0x00 sonlandırıcısını atla (DEV_PLUS for(++p) kaybı)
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
    if (oExpSz == 0 || oExpVa == pExpVa) return true;      // yapılacak şey yok
    if (v.iobjs < 3) return upxDbgFail("rebuild", __LINE__);
    uint32_t esize = ddirSz(v.ddirs, DDIR_EXPORT);
    if (esize == 0) return true;    // sıkıştırılmış export yok
    const uint8_t* IB_END = ibuf + ibufLen;
    // sirali erisim: base[va] = ibuf[va - vaddr2]
    auto X = [&](uint32_t va) -> const uint8_t* {          // [S-GUARD]
        if (va < v.secVaddr(2) || va - v.secVaddr(2) >= ibufLen) return nullptr;
        return ibuf + (va - v.secVaddr(2));
    };
    uint32_t eoffs = pExpVa;
    const uint8_t* dir = X(eoffs);
    if (!dir || dir + 40 > IB_END) return upxDbgFail("rebuild", __LINE__);
    // export_dir_t (40): name@12, base@16, functions@20, names@24, addrtable@28, nameptr@32, ordinal@36
    uint32_t eName = rd32(dir + 12);
    uint32_t eFuncs = rd32(dir + 20);
    uint32_t eNames = rd32(dir + 24);
    uint32_t eAddrT = rd32(dir + 28);
    uint32_t eNameT = rd32(dir + 32);
    uint32_t eOrdT  = rd32(dir + 36);
    if (eName == 0 || eFuncs == 0) return upxDbgFail("rebuild", __LINE__);
    const uint8_t* namep = X(eName);
    if (!namep || namep + 1 > IB_END) return upxDbgFail("rebuild", __LINE__);
    size_t enameLen = bstrlen(namep, IB_END) + 1;          // [S-GUARD]
    if (namep + enameLen > IB_END) return upxDbgFail("rebuild", __LINE__);
    const char* ename = (const char*)namep;
    // functionptrs
    if (eFuncs > 4 * 1024 * 1024) return upxDbgFail("rebuild", __LINE__);           // [S-GUARD] sayı sınırı
    const uint8_t* addrT = X(eAddrT);
    if (!addrT || addrT + 4ULL * eFuncs > IB_END) return upxDbgFail("rebuild", __LINE__);
    const uint8_t* functionptrs = addrT;
    // names
    if (eNames > 4 * 1024 * 1024) return upxDbgFail("rebuild", __LINE__);           // [S-GUARD] sayı sınırı
    const uint8_t* nameTT = X(eNameT);
    if (!nameTT || nameTT + 4ULL * eNames > IB_END) return upxDbgFail("rebuild", __LINE__);
    std::vector<const char*> names(size_t(eNames) + size_t(eFuncs), nullptr);
    for (uint32_t ic = 0; ic < eNames; ++ic) {
        uint32_t namerva = rd32(nameTT + 4ULL * ic);
        const uint8_t* nn = X(namerva);
        if (!nn || nn + 1 > IB_END) return upxDbgFail("rebuild", __LINE__);          // [S-GUARD]
        names[ic] = (const char*)nn;
    }
    // forwarders: fp[ic] export-dizisi içindeyse
    for (uint32_t ic = 0; ic < eFuncs; ++ic) {
        uint32_t fp = rd32(functionptrs + 4ULL * ic);
        if (fp >= eoffs && fp < eoffs + esize) {
            const uint8_t* forw = X(fp);
            if (!forw || forw + 1 > IB_END) return upxDbgFail("rebuild", __LINE__); // [S-GUARD]
            names[size_t(eNames) + ic] = (const char*)forw;
        }
    }
    const uint8_t* ordBase = X(eOrdT);
    if (!ordBase || ordBase + 2ULL * eNames > IB_END) return upxDbgFail("rebuild", __LINE__);   // [S-GUARD]
    const uint8_t* ordinals = ordBase;

    // ---- build: oexport = [edir 40][funcptr 4F][nameptr 4N][ord 2N][ename][isimler...]
    size_t nameBytes = 0;
    for (uint32_t ic = 0; ic < eNames; ++ic) {            // [S-GUARD] uçlu strlen
        const uint8_t* np = (const uint8_t*)names[ic];
        if (np + bstrlen(np, IB_END) >= IB_END) return upxDbgFail("rebuild", __LINE__);
        nameBytes += bstrlen(np, IB_END) + 1;
    }
    for (uint32_t ic = 0; ic < eFuncs; ++ic)
        if (names[size_t(eNames) + ic]) {
            const uint8_t* np = (const uint8_t*)names[size_t(eNames) + ic];
            if (np + bstrlen(np, IB_END) >= IB_END) return upxDbgFail("rebuild", __LINE__);   // [S-GUARD]
            nameBytes += bstrlen(np, IB_END) + 1;
        }
    size_t total = 40 + 4ULL * eFuncs + 4ULL * eNames + 2ULL * eNames + enameLen + nameBytes;
    if (total > (16u << 20)) return upxDbgFail("rebuild", __LINE__);                // [S-GUARD] akıl sınırı
    size_t totalAligned = (total + 3u) & ~size_t(3u);   // UPX: soexport = ALIGN_UP(size,4)
    uint32_t newoffs = oExpVa;
    std::vector<uint8_t> oe(totalAligned, 0);
    uint8_t* p = oe.data();
    size_t fnOff = 40, npOff = fnOff + 4ULL * eFuncs, ordOff = npOff + 4ULL * eNames,
           enOff = ordOff + 2ULL * eNames, expOff = enOff + enameLen;
    // [DZ-UPE7] edir temeli ÖNCE kopyalanır (flags/timestamp/version/counts,
    // packed kopyadan — UPX Export::edir aynı alanları taşır); ardından YENİ
    // RVA alanları yazılır. DEV_PLUS bunu ters sıradada yapıyordu → son memcpy
    // yeni RVA'ları packed değerlerle EZİYORDU.
    memcpy(p, dir, 40);
    // edir alanları (yeni RVA'larla) — UPX Export::build sırası
    wr32(p + 28, newoffs + uint32_t(fnOff));    // addrtable
    wr32(p + 36, newoffs + uint32_t(ordOff));   // ordinaltable
    memcpy(p + ordOff, ordinals, 2ULL * eNames);
    wr32(p + 12, newoffs + uint32_t(enOff));    // name
    memcpy(p + enOff, ename, enameLen);
    wr32(p + 32, newoffs + uint32_t(npOff));    // nameptrtable
    size_t cur = expOff;
    for (uint32_t ic = 0; ic < eNames; ++ic) {
        size_t l = bstrlen((const uint8_t*)names[ic], IB_END) + 1;   // [S-GUARD]
        if (cur + l > oe.size()) return upxDbgFail("rebuild", __LINE__);            // [S-GUARD]
        memcpy(p + cur, names[ic], l);
        wr32(p + npOff + 4ULL * ic, newoffs + uint32_t(cur));
        cur += l;
    }
    memcpy(p + fnOff, functionptrs, 4ULL * eFuncs);
    for (uint32_t ic = 0; ic < eFuncs; ++ic) {
        if (names[size_t(eNames) + ic]) {
            size_t l = bstrlen((const uint8_t*)names[size_t(eNames) + ic], IB_END) + 1;  // [S-GUARD]
            if (cur + l > oe.size()) return upxDbgFail("rebuild", __LINE__);        // [S-GUARD]
            memcpy(p + cur, names[size_t(eNames) + ic], l);
            wr32(p + fnOff + 4ULL * ic, newoffs + uint32_t(cur));
            cur += l;
        }
    }
    // orijinal edir'in kalan alanları (flags/timestamp/base/counts) — packed kopyadan:
    // (memcpy(p, dir, 40) başta yapıldı; yeni RVA'lar üstüne yazıldı)
    if (size_t(oExpVa - rvamin) >= obuf.size() || size_t(oExpVa - rvamin) + totalAligned > obuf.size())
        return upxDbgFail("rebuild", __LINE__);                                     // [S-GUARD]
    memcpy(obuf.data() + (oExpVa - rvamin), oe.data(), totalAligned);
    return true;
}

// ---------------------------------------------------------------- resources
// pefile.cpp PeFile::Resource + rebuildResources portu (UPX GPLv2+; devel
// dalı src/pefile.cpp). [DZ-UPE9] DEV_PLUS'ta hiç yoktu → kaynaklı DLL/EXE
// açımlarında .rsrc sıfır kalıyordu. Exception temelli UPX kodu yerine durum
// bayraklı; her ibuf erişimi [IB_START, IB_END) aralığına sıkıştırılmış.
namespace resimp {

struct RNode {            // upx_rnode
    uint32_t id = 0;
    uint8_t* name = nullptr;   // unicode ad kopyası (yığında değil; new[])
    RNode* parent = nullptr;
    virtual ~RNode() {}
};
struct RBranch final : RNode {   // upx_rbranch
    unsigned nc = 0;
    RNode** children = nullptr;
    uint8_t data[16] = {0};       // res_dir: flags(12) + namedentr(2) + identr(2)
};
struct RLeaf final : RNode {     // upx_rleaf
    RLeaf* next = nullptr;
    uint32_t newoffset = 0;
    uint8_t data[16] = {0};       // res_data: offset(4) size(4) codepage(4) res(4)
};

class ResTree {
public:
    bool ok = false;
    std::string err;
    ResTree(const uint8_t* ibuf, size_t ibufLen) : IB(ibuf), IB_E(ibuf + ibufLen) {}
    ~ResTree() { if (root) destroy(root, 0); }

    // UPX Resource::init: check + convert
    bool init(const uint8_t* start) {
        start_ = start;
        if (!checkDir(start_, 0)) return false;
        root = convert(start_, nullptr, 0);
        if (!root) { err = "kaynak agaci bos"; return false; }
        ok = true;
        return true;
    }
    // UPX Resource::next — otomatik geri sarmalı yaprak listesi
    bool next() { cur = cur ? cur->next : head; return cur != nullptr; }
    uint32_t itype() const { return cur->parent->parent->id; }
    uint32_t offs() const { return rd32(cur->data); }
    uint32_t size() const { return upxint::alignUp(rd32(cur->data + 4), 4u); }
    uint32_t& newoffs() { return cur->newoffset; }
    // UPX Resource::build — dirsize() ile 4-hizalı ağaç yeniden üretimi
    uint32_t dirsize() const { return upxint::alignUp(dsize + ssize, 4u); }
    bool build(std::vector<uint8_t>& out) {
        uint32_t ds = dirsize();
        if (!ds) return true;
        out.assign(ds, 0);
        uint8_t* ns = out.data();
        unsigned bpos = 0, spos = dsize;
        if (!buildRec(root, ns, ds, bpos, spos, 0)) return false;
        while (spos < ds) ns[spos++] = 0;
        return true;
    }
private:
    const uint8_t* IB = nullptr;    // ibuf başı
    const uint8_t* IB_E = nullptr;   // ibuf sonu
    const uint8_t* start_ = nullptr; // ağaç kökü
    RNode* root = nullptr;
    RLeaf* head = nullptr;
    RLeaf* cur = nullptr;
    uint32_t dsize = 0, ssize = 0;
    unsigned nodes = 0;             // [S-GUARD] düğüm sayısı sınırı

    bool inIb(const void* m, size_t sz) const {
        const uint8_t* p = (const uint8_t*)m;
        return p >= IB && p <= IB_E - sz && IB_E >= IB;
    }
    // res_dir: _(12) namedentr(LE16) identr(LE16) + entries[8]
    static uint16_t dirNamed(const uint8_t* p) { return rd16(p + 12); }
    static uint16_t dirIdent(const uint8_t* p) { return rd16(p + 14); }
    static uint32_t dirSizeof(const uint8_t* p) {
        return 16u + 8u * (unsigned)(dirNamed(p) + dirIdent(p));
    }

    bool checkDir(const uint8_t* node, unsigned level) {
        if (!inIb(node, 16)) { err = "res_dir ibuf disinda"; return false; }
        int ic = dirNamed(node) + dirIdent(node);
        if (nodes++ > 1000000u) { err = "kaynak dugum asimi"; return false; }  // [S-GUARD]
        if (ic == 0) return true;
        const uint8_t* rde = node + 16;
        for (; ic-- > 0; rde += 8) {
            if (!inIb(rde, 8)) { err = "res_dir_entry ibuf disinda"; return false; }
            uint32_t child = rd32(rde + 4);
            if (((child & 0x80000000u) == 0) ^ (level == 2)) { err = "desteklenmeyen kaynak yapisidir"; return false; }
            else if (level != 2) {
                if (!checkDir(start_ + (child & 0x7fffffffu), level + 1)) return false;
            }
        }
        return true;
    }

    RNode* convert(const void* rnode, RNode* parent, unsigned level) {
        if (level == 3) {
            const uint8_t* node = (const uint8_t*)rnode;
            if (!inIb(node, 16)) { err = "res_data ibuf disinda"; return nullptr; }
            RLeaf* leaf = new RLeaf();
            memcpy(leaf->data, node, 16);
            leaf->parent = parent;
            leaf->next = head;
            head = leaf;
            dsize += 16;
            return leaf;
        }
        const uint8_t* node = (const uint8_t*)rnode;
        if (!inIb(node, 16)) { err = "res_dir ibuf disinda"; return nullptr; }
        int ic = dirNamed(node) + dirIdent(node);
        if (ic == 0) return nullptr;
        RBranch* branch = new RBranch();
        memcpy(branch->data, node, 16);
        branch->parent = parent;
        branch->children = new RNode*[ic]();     // sıfırlı
        branch->nc = (unsigned)ic;
        if (!root) root = branch;
        // UPX: girdileri TERS sırada doldurur (children[ic] düşen ic ile)
        const uint8_t* rde = node + 16 + 8 * ((unsigned)ic - 1);
        for (int k = (int)ic - 1; k >= 0; --k, rde -= 8) {
            RNode* child = convert(start_ + (rd32(rde + 4) & 0x7fffffffu), branch, level + 1);
            if (!child) return nullptr;
            branch->children[k] = child;
            child->id = rd32(rde);
            if (child->id & 0x80000000u) {
                const uint8_t* p = start_ + (child->id & 0x7fffffffu);
                if (!inIb(p, 2)) { err = "unicode ad ibuf disinda"; return nullptr; }
                unsigned len = 2u + 2u * rd16(p);
                if (!inIb(p, len)) { err = "unicode ad tasma"; return nullptr; }
                child->name = new uint8_t[len];
                memcpy(child->name, p, len);
                ssize += len;
            }
        }
        dsize += dirSizeof(node);
        return branch;
    }

    bool buildRec(const RNode* node, uint8_t* ns, uint32_t ds, unsigned& bpos, unsigned& spos, unsigned level) {
        if (level == 3) {
            if (bpos + 16 > ds) { err = "build: res_data tasma"; return false; }
            const RLeaf* leaf = (const RLeaf*)node;
            memcpy(ns + bpos, leaf->data, 16);
            if (leaf->newoffset) wr32(ns + bpos, leaf->newoffset);
            bpos += 16;
            return true;
        }
        if (bpos + 16 > ds) { err = "build: res_dir tasma"; return false; }
        const RBranch* branch = (const RBranch*)node;
        memcpy(ns + bpos, branch->data, 16);
        bpos += dirSizeof(branch->data);
        uint8_t* be = ns + bpos - 8 * branch->nc;    // entries[0]
        for (unsigned ic = 0; ic < branch->nc; ++ic, be += 8) {
            const RNode* ch = branch->children[ic];
            if (!ch) { err = "build: eksik cocuk"; return false; }
            wr32(be, ch->id);
            wr32(be + 4, bpos + ((level < 2) ? 0x80000000u : 0u));
            if (ch->name) {
                uint16_t ulen = rd16(ch->name);
                wr32(be, spos + 0x80000000u);
                if ((size_t)spos + (size_t)ulen * 2 + 2 > ds) { err = "build: unicode tasma"; return false; }
                memcpy(ns + spos, ch->name, (size_t)ulen * 2 + 2);
                spos += ulen * 2 + 2;
            }
            if (!buildRec(ch, ns, ds, bpos, spos, level + 1)) return false;
        }
        return true;
    }

    void destroy(RNode* node, unsigned level) noexcept {
        if (!node) return;
        delete[] node->name;
        if (level == 3) {
            delete node;
        } else {
            RBranch* b = (RBranch*)node;
            for (unsigned ic = 0; ic < b->nc; ++ic)
                if (b->children[ic]) destroy(b->children[ic], level + 1);
            delete[] b->children;
            delete node;
        }
    }
};

constexpr uint32_t RT_GROUP_ICON = 14;   // win32 kaynak türü

} // namespace resimp

// pefile.cpp PeFile::rebuildResources portu. extra_info: [icondir_count LE16]
static bool rebuildResources(const PeView& v,
                             const uint8_t* ibuf, size_t ibufLen,
                             std::vector<uint8_t>& obuf, uint32_t rvamin,
                             const uint8_t* ohDdirs,
                             const uint8_t*& extra, uint32_t lastvaddr, bool exact,
                             std::string* errs) {
    (void)v; (void)exact;
    using namespace pepi;
    if (!ddirSz(ohDdirs, DDIR_RSRC) || !ddirSz(v.ddirs, DDIR_RSRC))
        return true;                                   // kaynak yok
    uint8_t* OB = obuf.data();
    const uint8_t* OB_END = OB + obuf.size();
    if (extra + 2 > OB_END) { if (errs) *errs = "kisik ekstra (icondir)"; return false; }  // [S-GUARD]
    unsigned icondirCount = rd16(extra);
    extra += 2;
    const uint32_t vaddr = ddirVa(v.ddirs, DDIR_RSRC); // PACKED kaynak VA
    if (vaddr < lastvaddr || vaddr - lastvaddr > ibufLen) {
        if (errs) { *errs = "bozuk kaynak basligi (vaddr)"; }
        return false;
    }
    // UPX VPtr: r{ibuf, lastvaddr} → r + X = ibuf + (X - lastvaddr)
    resimp::ResTree res(ibuf, ibufLen);
    if (!res.init(ibuf + (vaddr - lastvaddr))) {
        if (errs) { *errs = res.err; }
        return false;
    }
    while (res.next()) {
        uint32_t offs = res.offs();
        if (offs > vaddr) {
            // origoff: yaprak verisinin 4 bayt ÖNDESİ (UPX saklama düzeni)
            uint64_t pre = (uint64_t)offs - 4 - lastvaddr;
            if (pre + 4 > ibufLen) { if (errs) *errs = "origoff ibuf disinda"; return false; }  // [S-GUARD]
            uint32_t origoff = rd32(ibuf + pre);
            res.newoffs() = origoff;
            uint64_t src = (uint64_t)offs - lastvaddr;
            uint32_t sz = res.size();
            if (src + sz > ibufLen) {
                if (errs) { *errs = "yaprak verisi ibuf disinda"; }
                return false;  // [S-GUARD]
            }
            if (origoff < rvamin || (size_t)(origoff - rvamin) + sz > obuf.size()) {
                if (errs) { *errs = "yaprak hedefi obuf disinda"; }
                return false;  // [S-GUARD]
            }
            memcpy(OB + (origoff - rvamin), ibuf + src, sz);
            if (icondirCount && res.itype() == resimp::RT_GROUP_ICON) {
                if ((size_t)(origoff - rvamin) + 6 <= obuf.size())               // [S-GUARD]
                    wr16(OB + (origoff - rvamin) + 4, (uint16_t)icondirCount);
                icondirCount = 0;
            }
        }
    }
    std::vector<uint8_t> newdir;
    if (!res.build(newdir)) {
        if (errs) { *errs = res.err; }
        return false;
    }
    if (!newdir.empty()) {
        uint32_t oRsrcVa = ddirVa(ohDdirs, DDIR_RSRC);   // ORİJİNAL kaynak VA
        if (oRsrcVa < rvamin || (size_t)(oRsrcVa - rvamin) + 16 > obuf.size()) {
            if (errs) { *errs = "orijinal kaynak dizini obuf disinda"; }
            return false;  // [S-GUARD]
        }
        // yalnız orijinal dizin SIFIRSA geri yaz (UPX koşulu)
        if (rd32(OB + (oRsrcVa - rvamin) + 12) == 0)
            memcpy(OB + (oRsrcVa - rvamin), newdir.data(), newdir.size());
    }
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
    uint8_t* OB = obuf.data();
    const uint8_t* OB_END = OB + obuf.size();
    if (ddirVa(ohDdirs, DDIR_BASERELOC) - rvamin >= obuf.size() ||
        ddirVa(ohDdirs, DDIR_BASERELOC) - rvamin + 8 > obuf.size()) return upxDbgFail("rebuild", __LINE__);  // [S-GUARD]
    if (ddirSz(ohDdirs, DDIR_BASERELOC) == 8) {   // hileli dll'ler
        memcpy(OB + (ddirVa(ohDdirs, DDIR_BASERELOC) - rvamin),
               "\x0\x0\x0\x0\x8\x0\x0\x0", 8);
        return true;
    }
    if (extra + 5 > OB_END) { if (errs) *errs = "reloc: kisik ekstra"; return upxDbgFail("rebuild", __LINE__); }  // [S-GUARD]
    uint32_t origCrelocs = rd32(extra); extra += 4;
    uint8_t big = *extra; extra += 1;
    if (origCrelocs >= obuf.size()) { if (errs) *errs = "reloc: bozuk ofset"; return upxDbgFail("rebuild", __LINE__); }
    const uint8_t* rdata = OB + origCrelocs;

    // ---- unoptimizeReloc (delta çözümü + bswap involution)
    const uint8_t* fix = rdata;
    unsigned relocnum = 0;
    {
        const uint8_t* f = fix;
        while (f < OB_END && *f) {                        // [S-GUARD] uç denetimli
            ++relocnum;
            if (*f >= 0xf0) {
                if (*f == 0xf0 && f + 4 <= OB_END && rd16(f + 1) == 0) f += 4;
                f += 2;
            }
            ++f;   // [DZ-UPE2] DEV_PLUS for(;; f++) artışı — kaçırılan ++ (sayı şişmesi)
        }
        if (f >= OB_END) { if (errs) *errs = "reloc: fixup tasmasi"; return upxDbgFail("rebuild", __LINE__); }  // [S-GUARD]
        if (relocnum > 4 * 1024 * 1024) { if (errs) *errs = "reloc: sayi asimi"; return upxDbgFail("rebuild", __LINE__); }  // [S-GUARD]
    }
    std::vector<uint32_t> wrk(relocnum ? relocnum : 1);
    {
        const uint8_t* f = fix;
        uint32_t pc = uint32_t(-4);
        for (unsigned i = 0; i < relocnum; ++i) {
            if (f >= OB_END) { if (errs) *errs = "reloc: tasma"; return upxDbgFail("rebuild", __LINE__); }   // [S-GUARD]
            uint32_t delta;
            if (*f < 0xf0) { if (f + 1 > OB_END) { if (errs) *errs = "reloc: tasma"; return upxDbgFail("rebuild", __LINE__); } delta = *f++; }  // [S-GUARD]
            else {
                if (f + 3 > OB_END) { if (errs) *errs = "reloc: tasma"; return upxDbgFail("rebuild", __LINE__); }   // [S-GUARD]
                delta = (*f & 0x0f) * 0x10000 + rd16(f + 1);
                f += 3;
                if (delta == 0) {
                    if (f + 4 > OB_END) { if (errs) *errs = "reloc: tasma"; return upxDbgFail("rebuild", __LINE__); }  // [S-GUARD]
                    delta = rd32(f); f += 4;
                }
            }
            if (int32_t(delta) < 4) { if (errs) *errs = "reloc: cakisan fixup"; return upxDbgFail("rebuild", __LINE__); }
            pc += delta;
            if (size_t(pc) + 4 > obuf.size()) { if (errs) *errs = "reloc: tasma"; return upxDbgFail("rebuild", __LINE__); }
            wrk[i] = pc;
            // bswap: paketleyici LE->BE yapmış; burada BE->LE geri yüklenir
            // (set_le(get_be(...)) — involution'in tersi)
            if (bits == 32) { uint8_t* q = OB + pc; wr32(q, getbe32(q)); }
            else            { uint8_t* q = OB + pc;      // [S-GUARD] +8 kontrolü
                              if (size_t(pc) + 8 > obuf.size()) { if (errs) *errs = "reloc: tasma64"; return upxDbgFail("rebuild", __LINE__); }
                              uint64_t vv = 0;
                              for (int b = 0; b < 8; ++b) vv = (vv << 8) | q[b];   // BE oku
                              wr64(q, vv); }                                       // LE yaz
        }
        fix = f + 1;
    }
    // 16-bit relocler (big & 6)
    struct RE { uint32_t pos; uint16_t type; };
    std::vector<RE> rel;
    if (big & 6) {
        const uint8_t* q = fix;   // unoptimizeReloc sonrası: 16-bit liste
        while (q + 4 <= OB_END && rd32(q)) {               // [S-GUARD] uç denetimli
            rel.push_back({rd32(q) + rvamin, (big & 4) ? uint16_t(2) : uint16_t(5)});
            q += 4;
            if (rel.size() > 4 * 1024 * 1024) { if (errs) *errs = "reloc: liste asimi"; return upxDbgFail("rebuild", __LINE__); }  // [S-GUARD]
        }
        if ((big & 6) == 6) {
            while (q + 4 <= OB_END && rd32(q)) {           // [S-GUARD] uç denetimli
                rel.push_back({rd32(q) + rvamin, uint16_t(5)}); q += 4;
                if (rel.size() > 4 * 1024 * 1024) { if (errs) *errs = "reloc: liste asimi"; return upxDbgFail("rebuild", __LINE__); }  // [S-GUARD]
            }
        }
    }
    // değer yamaları + ana reloc girdileri
    for (unsigned ic = 0; ic < relocnum; ++ic) {
        uint8_t* p = OB + wrk[ic];
        if (bits == 32) { if (size_t(wrk[ic]) + 4 > obuf.size()) { if (errs) *errs = "reloc: yama tasma"; return upxDbgFail("rebuild", __LINE__); }  // [S-GUARD]
                          wr32(p, rd32(p) + uint32_t(imagebase) + rvamin); rel.push_back({rvamin + wrk[ic], uint16_t(3)}); }
        else            { if (size_t(wrk[ic]) + 8 > obuf.size()) { if (errs) *errs = "reloc: yama tasma"; return upxDbgFail("rebuild", __LINE__); }  // [S-GUARD]
                          wr64(p, rd64(p) + imagebase + rvamin); rel.push_back({rvamin + wrk[ic], uint16_t(10)}); }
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
        while ((out.size() - blockStart) & 3) out.push_back(0);   // 4-bayt hizala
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
    if (ddirVa(ohDdirs, DDIR_BASERELOC) < rvamin) { if (errs) *errs = "reloc: dst<rvamin"; return upxDbgFail("rebuild", __LINE__); }  // [S-GUARD]
    uint32_t dst = ddirVa(ohDdirs, DDIR_BASERELOC) - rvamin;
    if (size_t(dst) + out.size() > obuf.size()) { if (errs) *errs = "reloc: bolum tasma"; return upxDbgFail("rebuild", __LINE__); }
    memcpy(OB + dst, out.data(), out.size());
    return true;
}

} // namespace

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

    // [S-GUARD] kaynak akıl: NRV enflasyonu ~273x; kurgu başlığına güvenme
    if (ph.u_len == 0 || ph.u_len > (512u << 20) ||
        (uint64_t)ph.u_len > (uint64_t)n * 273 + 4096) {
        res.error = "u_len akil disi (kurgu PackHeader?)"; return false;
    }
    // [v1.1.1/GUARD] u_file_size GÜVENİLMEZ dosyadan gelir (uint32 → 4 GB'a kadar).
    // Eski kod buna koşulsuz reserve() ediyordu → kurgu başlık = anında OOM/bad_alloc.
    // Gerçek PE görüntüleri için 512 MB üst sınır + 273x oran denetimi.
    constexpr uint32_t MAX_UNPACKED_PE_FILE = 512u << 20;
    if (ph.u_file_size > MAX_UNPACKED_PE_FILE ||
        ((uint64_t)ph.u_file_size > (uint64_t)n * 273 + 4096 && ph.u_file_size != 0)) {
        res.error = "u_file_size akil disi (kurgu PackHeader?)"; return false;
    }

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
    // (u_file_size: özgün dosya boyutu; u_len açılan bölüm boyutu — birebir kanıt adler'dedir)

    // extra_info
    if (ph.u_len < 8) { res.error = "obuf cok kisa"; return false; }
    uint32_t skip = rd32(obuf.data() + ph.u_len - 4);
    if ((size_t)skip + v.sizeofIh > ph.u_len) { res.error = "extra_info ofseti gecersiz"; return false; }
    const uint8_t* extra = obuf.data() + skip;
    const uint8_t* OB_END = obuf.data() + obuf.size();
    const uint8_t* ohBytes = extra;                       // orijinal PE başlığı (sizeofIh)
    const uint8_t* ohDdirs = ohBytes + 24 + (v.plus ? 112 : 96);   // orijinal ddir'ler
    uint16_t ohFlags = rd16(ohBytes + 4 + 18);            // Characteristics (file header +18)
    uint32_t ohFilealign = rd32(ohBytes + 24 + 36);
    uint32_t ohCodebase = rd32(ohBytes + 24 + 20);        // BaseOfCode (opt+20)
    uint32_t ohCodesize = rd32(ohBytes + 24 + 4);
    uint32_t objs = rd16(ohBytes + 6);
    if (objs == 0 || objs > 96) { res.error = "orijinal bolum sayisi gecersiz"; return false; }
    const uint8_t* osec = extra + v.sizeofIh;            // orijinal bölüm tablosu
    // [S-GUARD] bölüm tablosu + ddir okuma bölgesi obuf içinde olmalı
    if ((size_t)skip + v.sizeofIh + (size_t)objs * 40 > ph.u_len) {
        res.error = "orijinal bolum tablosu obuf disinda"; return false;
    }
    uint32_t rvamin = rd32(osec + 12);                    // osection[0].vaddr
    if (::getenv("PFGOD_UPX_DBG"))
        fprintf(stderr, "[upx_pe] ph{v=%u m=%d u_len=%u c_len=%u file=%u filt=%d} "
                "skip=%u sizeofIh=%u objs=%u rvamin=0x%x impVa=0x%x impSz=0x%x obuf=%zu\n",
                ph.version, ph.method, ph.u_len, ph.c_len, ph.u_file_size,
                ph.filter, skip, v.sizeofIh, objs, rvamin,
                pepi::ddirVa(ohDdirs, pepi::DDIR_IMPORT), pepi::ddirSz(ohDdirs, pepi::DDIR_IMPORT),
                obuf.size());
    // [S-GUARD] ohDdirs 16 ddir okur — bölge obuf içinde olmalı
    if (ohDdirs + 16 * 8 > OB_END) { res.error = "orijinal ddirler obuf disinda"; return false; }
    if (::getenv("PFGOD_UPX_DBG"))
        fprintf(stderr, "[upx_pe] ohDDIR: exp=0x%x/0x%x imp=0x%x rsrc=0x%x reloc=0x%x debug=0x%x/0x%x iat=0x%x\n",
                pepi::ddirVa(ohDdirs, 0), pepi::ddirSz(ohDdirs, 0),
                pepi::ddirVa(ohDdirs, 1), pepi::ddirVa(ohDdirs, 2),
                pepi::ddirVa(ohDdirs, 5),
                pepi::ddirVa(ohDdirs, 6), pepi::ddirSz(ohDdirs, 6),
                pepi::ddirVa(ohDdirs, 12));
    // UPX unpack0: extra_info (rebuild tüketimi) oh+osection SONRASINDAN başlar
    extra = obuf.data() + skip + v.sizeofIh + (size_t)objs * 40;

    // isection[2] (UPX2) ham verisi
    std::vector<uint8_t> ibuf;
    if (v.iobjs > 2 && v.secSize(2)) {
        uint32_t off = v.secRaw(2), sz = v.secSize(2);
        if ((size_t)off + sz > n) { res.error = "UPX2 tasma"; return false; }   // [S-GUARD]
        ibuf.assign(d + off, d + off + sz);
    }
    if (::getenv("PFGOD_UPX_DBG"))
        fprintf(stderr, "[upx_pe] skipPE=%c%c%c%c eiIm=%08x/%08x eiEnd=%zu ibuf=%zu(sec2=%u@%u)\n",
                obuf[skip], obuf[skip+1], obuf[skip+2], obuf[skip+3],
                rd32(extra), rd32(extra + 4), (size_t)(extra - obuf.data()),
                ibuf.size(), v.secSize(2), v.secRaw(2));

    // unfilter — UPX unpack0 sırası: unfilter, rebuild'lerden ÖNCE gelir
    // [DZ-UPE3] DEV_PLUS sırası (sonda) değiştirildi: UPX pefile.cpp unpack0()
    // önce unfilter yapar; relocs/imports yamaları filtrelenmiş görüntü üstüne yazılır.
    if (ph.filter) {
        uint32_t codebase = (exact && ohCodebase == 0) ? rvamin : ohCodebase;
        uint32_t off = codebase - rvamin;
        if (codebase < rvamin || (size_t)off + ohCodesize > obuf.size()) { res.error = "filtre bolgesi tasma"; return false; }
        if (!upx_unfilter(obuf.data() + off, ohCodesize, ph.filter,
                          uint8_t(ph.filter_cto), off)) {
            res.error = "filtre kaldirma basarisiz (id=" + std::to_string(ph.filter) + ")";
            return false;
        }
    }

    // [DZ-UPE4] RELOCS_STRIPPED packed dosyanın bayrağından gelir (UPX ih.flags;
    // 0.92 hatası için orijinal kopyaya geri yazılır) — DEV_PLUS orijinal
    // oh bayrağını okuyordu; DLL'lerde bu bit yalnız packed'ta bulunur.
    const uint16_t ihFlags = rd16(v.d + v.peOffset + 4 + 18);
    if (ihFlags & pepi::F_RELOCS_STRIPPED)          // v4.2.4: !exact koşulu YOK
        ohFlags |= pepi::F_RELOCS_STRIPPED;

    // rebuild sırası — UPX unpack0 birebir: imports → relocs → (tls: no-op)
    // → exports → (iobjs>3: ibuf=isection[3]) → resources
    // [DZ-UPE5] DEV_PLUS sırası (imports→exports→relocs) düzeltildi: exports
    // tabloları reloc yamalarından SONRA kurulmalı; aksi halde reloc yamaları
    // yeni kurulmuş export bloğunun üstüne yazar.
    const uint8_t* eiImports = extra;
    // 1) imports
    if (!exact) {
        if (!rebuildImports(v, ibuf.data(), ibuf.size(), obuf, rvamin, ohDdirs, eiImports)) {
            res.error = "imports rekonstruksiyonu basarisiz"; return false;
        }
    } else {
        eiImports += 8;   // exact: 8 bayt atla
    }
    // 2) relocs — [DZ-UPE6] imagebase ORİJİNAL başlıktan (ohBytes); DEV_PLUS
    // packed dosyanın imagebase'ini geçiriyordu — UPX rebased DLL'lerde yanlış.
    {
        std::string rerr;
        uint64_t origImagebase = v.plus ? rd64(ohBytes + 24 + 24) : rd32(ohBytes + 24 + 28);
        if (!rebuildRelocs(v, obuf, rvamin, v.plus ? 64 : 32,
                           origImagebase, ohDdirs, ohFlags,
                           eiImports, exact, &rerr)) {
            res.error = "relocs: " + rerr; return false;
        }
    }
    // 3) exports
    if (!rebuildExports(v, ibuf.data(), ibuf.size(), obuf, rvamin, ohDdirs)) {
        res.error = "exports rekonstruksiyonu basarisiz"; return false;
    }
    // 4) resources — UPX: iobjs > 3 ise ibuf = isection[3] (kaynak bölümü)
    if (v.iobjs > 3 && v.secSize(3)) {
        uint32_t off = v.secRaw(3), sz = v.secSize(3);
        if ((size_t)off + sz > n) { res.error = "rsrc bolumu tasma"; return false; }   // [S-GUARD]
        ibuf.assign(d + off, d + off + sz);
    }
    {
        std::string rerr;
        uint32_t lastvaddr = v.secVaddr(v.iobjs - 1);
        if (!rebuildResources(v, ibuf.data(), ibuf.size(), obuf, rvamin, ohDdirs,
                              eiImports, lastvaddr, exact, &rerr)) {
            res.error = "resources: " + rerr; return false;
        }
    }

    // ---- oh düzeltmeleri (çıktı kopyası üzerinde)
    std::vector<uint8_t> ohOut(ohBytes, ohBytes + v.sizeofIh);
    uint8_t* ohO = ohOut.data();
    uint8_t* ohOdd = ohO + 24 + (v.plus ? 112 : 96);
    // v4.2.4 unpack0 "fill the data directory" birebir — !exact koşulu YOK:
    // DEBUG + IAT + BOUND_IMPORT sıfırlanır (4.2.4, satır 3003-3010; devel
    // dalı DEBUG sıfırlamayı kaldırdı — ORACLE 4.2.4'e göre DEV_PLUS doğrudur)
    if (ohFlags & pepi::F_RELOCS_STRIPPED) {
        wr16(ohO + 4 + 18, ohFlags | pepi::F_RELOCS_STRIPPED);
        pepi::ddirSetVa(ohOdd, pepi::DDIR_BASERELOC, 0);
        pepi::ddirSetSz(ohOdd, pepi::DDIR_BASERELOC, 0);
    }
    pepi::ddirSetVa(ohOdd, pepi::DDIR_DEBUG, 0); pepi::ddirSetSz(ohOdd, pepi::DDIR_DEBUG, 0);
    pepi::ddirSetVa(ohOdd, pepi::DDIR_IAT, 0);   pepi::ddirSetSz(ohOdd, pepi::DDIR_IAT, 0);
    pepi::ddirSetVa(ohOdd, pepi::DDIR_BOUND, 0); pepi::ddirSetSz(ohOdd, pepi::DDIR_BOUND, 0);
    // SizeOfHeaders + Checksum=0 (v4.2.4 setOhHeaderSize: ALIGN_UP(pe+oh+osec))
    uint32_t headersSize = upxint::alignUp(
        uint32_t(v.peOffset) + v.sizeofIh + objs * 40, ohFilealign);
    wr32(ohO + 24 + 60, headersSize);
    wr32(ohO + 24 + 64, 0);
    (void)exact;

    // ---- çıktı montajı
    // [v1.1.1/GUARD] reserve yalnız İPUCUDUR: 64 MB ile sınırlı (vector gerektiği
    // gibi büyür); u_file_size zaten yukarıda 512 MB + oran denetiminden geçti.
    {
        size_t resHint = ph.u_file_size ? (size_t)ph.u_file_size : (size_t)ph.u_len;
        if (resHint > (64u << 20)) resHint = 64u << 20;
        out.reserve(resHint);
    }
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
        if (gapSize > ph.u_len) { res.error = "exact: gap bozuk"; return false; }   // [S-GUARD]
        uint32_t gapOff = ph.u_len - 12 - gapSize;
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
            if (va < rvamin || size_t(va - rvamin) + sz > obuf.size()) { res.error = "exact: bolum tasma"; return false; }
            out.insert(out.end(), obuf.data() + (va - rvamin), obuf.data() + (va - rvamin) + sz);
        }
        (void)tflags;
    }

    // overlay (packed dosyanın sonu) — copyOverlay
    {
        uint32_t lastRaw = v.secRaw(v.iobjs - 1);
        uint32_t lastSz = v.secSize(v.iobjs - 1);
        size_t ovStart = upxint::alignUp(lastRaw + lastSz, v.filealign ? v.filealign : 512);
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

}} // namespace parr::up

// ---------------------------------------------------------------- parr API
// engines.hpp sözleşmesi: UpxPeOut sarmalayıcı
namespace parr {

UpxPeOut upxPeUnpack(const uint8_t* d, size_t n) {
    UpxPeOut out;
    up::UpxResult r;
    std::vector<uint8_t> buf;
    if (!up::upx_pe_unpack(d, n, buf, &r)) {
        out.error = r.error.empty() ? "UPX-PE acma basarisiz" : r.error;
        return out;
    }
    out.ok = true;
    out.unpacked = std::move(buf);
    out.info = r.detail;
    out.method = "UPX v" + std::to_string(r.ph.version) + " yontem " + std::to_string(r.ph.method);
    out.originalSize = r.ph.u_file_size;
    return out;
}

} // namespace parr
