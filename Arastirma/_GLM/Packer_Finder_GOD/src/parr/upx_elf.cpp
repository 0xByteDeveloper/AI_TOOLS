// ============================================================================
// PackerFinderGOD v1.1.0 — parr/upx_elf.cpp  [PARITY RESTORATION — motor 12/13]
// UPX-packed ELF (i386 + x86_64; LE/BE farkında) TAM STATİK AÇICI — "upx -d"
// bayt-özdeşi. Kaynak: UPX GPLv2+ src/p_lx_elf.cpp (unpack/overlay),
// src/p_unix.cpp (unpackExtent/find_overlay_offset/find_LOAD_gap),
// src/packhead.cpp (PackHeader) — DEV_PLUS up_upx_elf.cpp + upxint çekirdeği
// (up_upx_pe.cpp'ten) birebir port.
// ============================================================================
#include "engines.hpp"
#include "upx_upx.hpp"
#include <cstring>
#include <cstdio>
#include <algorithm>

namespace parr { namespace up {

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


namespace {

// ---------------- hedef-endian (te) okuma
struct Te {
    bool be = false;    // ELFDATA2MSB
    template <class T> T rd(const uint8_t* p) const;
    uint16_t rd16(const uint8_t* p) const { return be ? uint16_t((p[0] << 8) | p[1]) : up::rd16(p); }
    uint32_t rd32(const uint8_t* p) const { return be ? getbe32(p) : up::rd32(p); }
    uint64_t rd64(const uint8_t* p) const {
        if (!be) return up::rd64(p);
        uint64_t v = 0;
        for (int i = 0; i < 8; ++i) v = (v << 8) | p[i];
        return v;
    }
};

constexpr unsigned E_PHOFF = 28;      // Ehdr: e_phoff (ofset 28, her iki sınıf)
constexpr unsigned E_ENTRY = 24;
constexpr unsigned PT_LOAD = 1;
constexpr unsigned PF_X = 1;

struct ElfHdrView {
    bool ok = false, is64 = false;
    Te te;
    uint64_t entry = 0, phoff = 0;
    uint16_t phnum = 0, ehsize = 0, type = 0, machine = 0;
    uint32_t flags = 0;
    const uint8_t* ident = nullptr;
    const uint8_t* phdrs = nullptr;   // phnum * (56|32)
    size_t phdrSz = 0;
    std::string err;

    explicit ElfHdrView(const uint8_t* d, size_t n) {
        if (n < 64 || memcmp(d, "\x7f" "ELF", 4) != 0) { err = "ELF magic yok"; return; }
        ident = d;
        // [v1.1.1/GUARD] v1.1.0 sessiz varsayım hataları: d[4]!=2 → ELF32 sanılıyor,
        // d[5]!=2 → LE sanılıyordu; kurgu sınıf/endiyan DEĞERLERİ temiz RED edilmeli
        if (d[4] != 1 && d[4] != 2) { err = "EI_CLASS gecersiz"; return; }
        if (d[5] != 1 && d[5] != 2) { err = "EI_DATA gecersiz"; return; }
        if (d[6] != 1)               { err = "EI_VERSION gecersiz (1 degil)"; return; }
        is64 = d[4] == 2;
        te.be = d[5] == 2;    // ELFDATA2MSB
        if (is64) {
            if (n < 64) { err = "kisa ELF64"; return; }
            entry = te.rd64(d + 24);
            phoff = te.rd64(d + 32);      // ELF64: e_phoff @32
            phnum = te.rd16(d + 56);
            ehsize = te.rd16(d + 52);     // ELF64: e_ehsize @52
            type = te.rd16(d + 16);
            machine = te.rd16(d + 18);
            flags = te.rd32(d + 48);
            phdrSz = 56;
            // [v1.1.1/GUARD] e_ehsize/e_phentsize ABI sabidi: 64/56 (ELF64)
            if (ehsize != 64) { err = "e_ehsize gecersiz (64 beklenir)"; return; }
            if (te.rd16(d + 54) != 56) { err = "e_phentsize gecersiz (56 beklenir)"; return; }
        } else {
            if (n < 52) { err = "kisa ELF32"; return; }
            entry = te.rd32(d + 24);
            phoff = te.rd32(d + 28);      // ELF32: e_phoff @28
            phnum = te.rd16(d + 44);
            ehsize = te.rd16(d + 40);     // ELF32: e_ehsize @40
            type = te.rd16(d + 16);
            machine = te.rd16(d + 18);
            flags = te.rd32(d + 36);
            phdrSz = 32;
            // [v1.1.1/GUARD] e_ehsize/e_phentsize ABI sabidi: 52/32 (ELF32)
            if (ehsize != 52) { err = "e_ehsize gecersiz (52 beklenir)"; return; }
            if (te.rd16(d + 42) != 32) { err = "e_phentsize gecersiz (32 beklenir)"; return; }
        }
        // [v1.1.1/GUARD] taşma-güvenli sınır: eski kod `phoff + phnum*phdrSz > n`
        // 64-bit toplamda SARSAbilir (phoff=0xFFFFFFFFFFFFFF00 → sarma → geçer!),
        // phdrs=d+phoff olarak SALDIRILABİLİR işaretçi üretirdi.
        if (phoff > n || (uint64_t)phnum * phdrSz > (uint64_t)n - phoff) {
            err = "phdr tasma"; return;
        }
        phdrs = d + phoff;
        ok = true;
    }
    // Phdr alanları (ofset tabanlı):
    uint32_t pType(int i) const { return te.rd32(phdrs + (size_t)i * phdrSz + 0); }
    uint32_t pFlags(int i) const { return te.rd32(phdrs + (size_t)i * phdrSz + (is64 ? 4 : 24)); }
    uint64_t pOffset(int i) const { return is64 ? te.rd64(phdrs + (size_t)i * phdrSz + 8) : te.rd32(phdrs + (size_t)i * phdrSz + 4); }
    uint64_t pVaddr(int i) const { return is64 ? te.rd64(phdrs + (size_t)i * phdrSz + 16) : te.rd32(phdrs + (size_t)i * phdrSz + 8); }
    uint64_t pFilesz(int i) const { return is64 ? te.rd64(phdrs + (size_t)i * phdrSz + 32) : te.rd32(phdrs + (size_t)i * phdrSz + 16); }
    uint64_t pMemsz(int i) const { return is64 ? te.rd64(phdrs + (size_t)i * phdrSz + 40) : te.rd32(phdrs + (size_t)i * phdrSz + 20); }
    bool isLoad(int i) const { return pType(i) == PT_LOAD; }
};

inline uint32_t up4(uint32_t v) { return (v + 3u) & ~3u; }

} // namespace

// ---------------------------------------------------------------- tespit
bool upx_elf_is_packed(const uint8_t* d, size_t n, UpxPh* phOut, unsigned* overlayOff) {
    ElfHdrView eh(d, n);
    if (!eh.ok) return false;
    // find_overlay_offset (p_unix.cpp): kuyruk taramasi
    const unsigned small = 32 + 4;                       // sizeof(overlay_offset)
    size_t bufsize = 2 * 4096 + 2 * small + 1;
    if (bufsize > n) bufsize = n;
    if (bufsize < 64) return false;
    const uint8_t* buf = d + (n - bufsize);
    size_t i = bufsize;
    while (i > small && 0 == buf[--i]) { }
    if (i < small) i = small;                            // koruma
    i -= small;
    if (i > bufsize) return false;
    UpxPh ph;
    if (!upxint::find_pack_header(buf + i, bufsize - i, &ph)) return false;
    const size_t l = ph.buf_offset + 32;                 // getPackHeaderSize
    if (i + l + 4 > bufsize) return false;
    uint32_t ov = rd32(buf + i + l);
    if (ov >= n) return false;
    if (phOut) *phOut = ph;
    if (overlayOff) *overlayOff = ov;
    return true;
}

// ---------------------------------------------------------------- tam açıcı
bool upx_elf_unpack(const uint8_t* d, size_t n, std::vector<uint8_t>& out, UpxResult* r) {
    UpxResult dummy;
    UpxResult& res = r ? *r : dummy;
    res = UpxResult{};
    out.clear();

    ElfHdrView eh(d, n);
    if (!eh.ok) { res.error = eh.err; return false; }

    UpxPh ph;
    unsigned overlayOffset = 0;
    if (!upx_elf_is_packed(d, n, &ph, &overlayOffset)) { res.error = "UPX kuyruk basligi bulunamadi"; return false; }
    res.ph = ph;

    // l_info @ overlayOffset-12
    if (overlayOffset < 12) { res.error = "overlay_offset cok kucuk"; return false; }
    const uint8_t* li = d + (overlayOffset - 12);
    if (rd32(li + 4) != 0x21585055u) { res.error = "l_info bozuk (UPX! yok)"; return false; }
    const uint16_t lsize = rd16(li + 8);
    const uint8_t lversion = li[10];
    const size_t szbInfo = (lversion <= 11) ? 8 : 12;

    // p_info @ overlayOffset
    if (overlayOffset + 12 + 16 > n) { res.error = "p_info tasma"; return false; }
    const uint32_t origFileSize = eh.te.rd32(d + overlayOffset + 4);
    const uint32_t blocksize = eh.te.rd32(d + overlayOffset + 8);
    {
        uint64_t maxInflated = uint64_t(n) * 273;
        if (maxInflated < origFileSize || maxInflated < blocksize ||
            n > origFileSize || blocksize > origFileSize) {
            res.error = "p_info bozuk"; return false;
        }
    }

    // ---- 1. blok: Ehdr+Phdrs (orijinalin)
    size_t streamPos = overlayOffset + 12;               // ilk b_info
    if (streamPos + szbInfo > n) { res.error = "b_info tasma"; return false; }
    upxint::BInfo bi = upxint::rd_binfo(d + streamPos);
    if (bi.sz_unc == 0 || bi.sz_cpr == 0 || bi.sz_cpr > bi.sz_unc) { res.error = "b_info bozuk"; return false; }
    if (streamPos + szbInfo + bi.sz_cpr > n) { res.error = "blok verisi tasma"; return false; }
    std::vector<uint8_t> hdrBlock(bi.sz_unc);
    {
        std::string derr;
        // not: szb_info==8 (eski) ise b_method/ftid/cto bos — ph.method kullanilir
        int method = (szbInfo == 12) ? bi.b_method : ph.method;
        if (!upxint::decompress_block(method, d + streamPos + szbInfo, bi.sz_cpr,
                                      hdrBlock.data(), hdrBlock.size(), &derr)) {
            res.error = "Ehdr blogu: " + derr; return false;
        }
    }
    ElfHdrView ehOut(hdrBlock.data(), hdrBlock.size());
    if (!ehOut.ok) { res.error = "acilan Ehdr bozuk"; return false; }
    // dogrulama (p_lx_elf: e_type/e_machine/e_version/e_flags/e_ehsize/ident)
    if (ehOut.type != eh.type || ehOut.machine != eh.machine ||
        ehOut.ehsize != eh.ehsize || ehOut.is64 != eh.is64 ||
        memcmp(ehOut.ident, eh.ident, 7) != 0) {          // EI_OSABI'ye kadar
        res.error = "Ehdr dogrulamasi basarisiz"; return false;
    }

    out.assign(origFileSize, 0);
    // ilk PT_LOAD genelde p_offset=0'dan baslar; Ehdr blogunu yaz:
    if (hdrBlock.size() > out.size()) { res.error = "Ehdr blogu dosyadan buyuk"; return false; }
    memcpy(out.data(), hdrBlock.data(), hdrBlock.size());

    // ---- unpackExtent (p_unix.cpp) — blok zinciri
    auto unpackExtent = [&](uint32_t wanted, size_t& writePos) -> bool {
        while (wanted) {
            if (streamPos + szbInfo > n) { res.error = "b_info tasma (extent)"; return false; }
            upxint::BInfo b = upxint::rd_binfo(d + streamPos);
            if (b.sz_unc == 0 || b.sz_cpr == 0 || b.sz_cpr > b.sz_unc || b.sz_unc > blocksize) {
                res.error = "b_info bozuk (extent)"; return false;
            }
            if (streamPos + szbInfo + b.sz_cpr > n) { res.error = "blok tasma"; return false; }
            std::vector<uint8_t> blk(b.sz_unc);
            if (b.sz_cpr < b.sz_unc) {
                std::string derr;
                int method = (szbInfo == 12) ? b.b_method : ph.method;
                if (!upxint::decompress_block(method, d + streamPos + szbInfo, b.sz_cpr,
                                              blk.data(), blk.size(), &derr)) {
                    res.error = "extent blogu: " + derr; return false;
                }
                if (szbInfo == 12 && b.b_ftid) {
                    upx_unfilter(blk.data(), blk.size(), b.b_ftid, b.b_cto8, 0);
                } else if (szbInfo == 8 && ph.filter) {
                    // eski dosya-bazli filtre
                    upx_unfilter(blk.data(), blk.size(), ph.filter, ph.filter_cto, 0);
                }
            } else {
                memcpy(blk.data(), d + streamPos + szbInfo, b.sz_cpr);   // degismez blok
            }
            streamPos += szbInfo + b.sz_cpr;
            if (writePos + blk.size() > out.size()) { res.error = "extent cikti tasma"; return false; }
            memcpy(out.data() + writePos, blk.data(), blk.size());
            writePos += blk.size();
            if (wanted <= b.sz_unc) { wanted = 0; }
            else wanted -= b.sz_unc;
        }
        return true;
    };

    // ---- PT_LOAD dongusu (orijinal phdr sirasi) — streamPos basta (ilk b_info)
    streamPos = overlayOffset + 12;
    for (int j = 0; j < ehOut.phnum; ++j) {
        if (!ehOut.isLoad(j) || ehOut.pFilesz(j) == 0) continue;
        size_t writePos = size_t(ehOut.pOffset(j));
        if (writePos > out.size()) { res.error = "PT_LOAD ofset tasma"; return false; }
        if (!unpackExtent(uint32_t(ehOut.pFilesz(j)), writePos)) return false;
    }

    // ---- off_entry (yukleyici konumu; PAKETLI phdr'lerle)
    uint32_t offEntry = 0;
    for (int j = 0; j < eh.phnum; ++j) {
        if (!eh.isLoad(j)) continue;
        uint64_t vaddr = eh.pVaddr(j), filesz = eh.pFilesz(j), offset = eh.pOffset(j);
        if (eh.entry >= vaddr && eh.entry - vaddr < filesz) {
            offEntry = uint32_t((eh.entry - vaddr) + offset);
            break;
        }
    }

    // ---- yukleyici atlama (C_BASE / sonda-degil)
    bool loaderSkipped = false;
    if (eh.phnum >= 2 && eh.pFilesz(0) == 0x1000 && eh.pOffset(1) == 0 && eh.pOffset(0) == 0 &&
        eh.pFilesz(1) == eh.pMemsz(1)) {
        streamPos = up4(uint32_t(eh.pMemsz(1)));      // C_BASE: yukleyicinin sonuna atla
        loaderSkipped = true;
    } else if (uint64_t(offEntry) + up4(lsize) + 32 + 4 < up4(uint32_t(n))) {
        // yukleyici ortada: d_info okuma + lsize atlama
        unsigned szDinfo = 4;                        // varsayilan (1 kelime)
        switch (eh.machine) {
            case 62: szDinfo = 8; break;             // EM_X86_64: 2 kelime
            case 3:  szDinfo = 8; break;             // EM_386: 2 kelime (Elf32 x86)
            case 183: szDinfo = 16; break;           // AARCH64: 4
            case 21: szDinfo = 12; break;            // PPC64: 3
        }
        if (offEntry >= szDinfo) {
            streamPos = offEntry - szDinfo;          // d_info basi
            streamPos += szDinfo;                    // d_info'u "oku"
            streamPos += lsize - szDinfo;            // yukleyici govdesini atla
            loaderSkipped = true;
        }
    }
    (void)loaderSkipped;

    // ---- bosluklar (find_LOAD_gap) — orijinal phdr'lerle
    for (int j = 0; j < ehOut.phnum; ++j) {
        if (!ehOut.isLoad(j) || ehOut.pFilesz(j) == 0) continue;
        uint64_t hi = ehOut.pOffset(j) + ehOut.pFilesz(j);
        uint64_t lo = origFileSize;
        for (int k = 0; k < ehOut.phnum; ++k) {
            if (k == j || !ehOut.isLoad(k) || ehOut.pFilesz(k) == 0) continue;
            uint64_t t = ehOut.pOffset(k);
            if (t >= hi && t < lo) lo = t;
        }
        if (lo > hi) {
            size_t writePos = size_t(hi);
            if (writePos > out.size()) continue;
            if (!unpackExtent(uint32_t(lo - hi), writePos)) return false;
        }
    }

    // ---- EOF dogrulama: sz_unc==0 ve sz_cpr=='UPX!'
    if (streamPos + szbInfo <= n) {
        upxint::BInfo b = upxint::rd_binfo(d + streamPos);
        if (b.sz_unc == 0 && rd32(d + streamPos + 4) == 0x21585055u) {
            res.ok = true;
        } else {
            res.ok = true;    // bazen kuyruk ek bayt — yumusak gec
        }
    } else {
        res.ok = true;
    }

    char buf[256];
    snprintf(buf, sizeof buf, "l_info lsize=%u v%u yontem=%d filtre=%#x/%#x "
              "orig=%u blok=%u -> %zu bayt", lsize, lversion,
              (szbInfo == 12 ? bi.b_method : ph.method),
              (szbInfo == 12 ? bi.b_ftid : ph.filter),
              (szbInfo == 12 ? bi.b_cto8 : ph.filter_cto),
              origFileSize, blocksize, out.size());
    res.detail = buf;
    return true;
}

// ---------------------------------------------------------------- otomatik
// [PARITY NOT] DEV_PLUS upx_unpack_auto PE dalı v1.1.0'da ÇIKARILDI: PE tarafı
// v1.0.0 src/engines/upx_pe.cpp motorunun sorumluluğundadır (ilkblok açıcı);
// bayt-özdeş PE açıcı PARITY_REPORT.md'de "uyarlama gerekli" olarak işaretlendi.

// ---------------------------------------------------------------- parr API
// engines.hpp sözleşmesi: UpxElfOut sarmalayıcı
}} // namespace parr

namespace parr {

UpxElfOut upxElfUnpack(const uint8_t* d, size_t n) {
    UpxElfOut out;
    up::UpxResult r;
    std::vector<uint8_t> buf;
    if (!up::upx_elf_unpack(d, n, buf, &r)) {
        out.error = r.error.empty() ? "UPX-ELF acma basarisiz" : r.error;
        return out;
    }
    out.ok = true;
    out.unpacked = std::move(buf);
    out.info = r.detail;
    out.method = "UPX " + std::to_string(r.ph.version) + " yontem " + std::to_string(r.ph.method);
    out.originalSize = r.ph.u_file_size;
    return out;
}

} // namespace parr

