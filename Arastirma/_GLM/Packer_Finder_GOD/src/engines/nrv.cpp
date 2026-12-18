// ============================================================================
// PackerFinderGOD — engines/nrv.cpp
// UCL 1.03 NRV2B / NRV2D / NRV2E açıcılarının GÜVENLİ portu.
// Kaynak: ucl-1.03/src/{n2b,n2d,n2e}_d.c + getbit.h (GPLv2+, M.F.X.J. Oberhumer)
//
// [B] DÜZELTME (denetim P0, ASAN ile doğrulanan heap-buffer-overflow):
// DEV_PLUS up_algo.cpp'de BitSrc akışların kaynak UZUNLUĞUNU bilmiyordu:
//   `bb = rd32(src + ilen); ilen += 4;`   ← OKUMADAN ÖNCE kontrol YOK;
//   `if (ilen >= srcLen)` kontrolleri ise getbit()'ten SONRA geliyordu.
// Bu portta BitSrc srcLen'i TAŞIR: her bayt/word okuması ÖNCE kendi sınırını
// kontrol eder, aşımda `err` bayrağı kilitlenir ve döngüler temiz hata döner.
// Ek olarak: mOff > olen (çıktı başına reference) ve olen+mLen > maxOut
// taşma kontrolleri kümülatif toplama yerine doğrudan karşılaştırmayla yapılır
// (32-bit toplam taşması imkânsız).
// ============================================================================
#include "engines/unpack.hpp"
#include <cstring>

namespace pfg { namespace up {

namespace nrv2 {

// ---- sınır-bilinçli bit akışları [B] ---------------------------------------
struct BitSrc8 {
    const uint8_t* src; size_t srcLen; size_t ilen = 0; uint32_t bb = 0; bool err = false;
    BitSrc8(const uint8_t* s, size_t n) : src(s), srcLen(n) {}
    inline int getbit() {
        if (err) return 0;
        if (bb & 0x7f) { bb *= 2; return (bb >> 8) & 1; }
        if (ilen >= srcLen) { err = true; return 0; }          // OKUMADAN ÖNCE
        bb = ((uint32_t)src[ilen++] * 2) + 1;
        return (bb >> 8) & 1;
    }
};
struct BitSrcLE16 {
    const uint8_t* src; size_t srcLen; size_t ilen = 0; uint32_t bb = 0; bool err = false;
    BitSrcLE16(const uint8_t* s, size_t n) : src(s), srcLen(n) {}
    inline int getbit() {
        if (err) return 0;
        bb *= 2;
        if (bb & 0xffff) return (bb >> 16) & 1;
        if (ilen + 2 > srcLen) { err = true; return 0; }        // OKUMADAN ÖNCE
        bb = ((uint32_t)src[ilen] + ((uint32_t)src[ilen + 1] << 8)) * 2 + 1;
        ilen += 2;
        return (bb >> 16) & 1;
    }
};
struct BitSrcLE32 {
    const uint8_t* src; size_t srcLen; size_t ilen = 0; uint32_t bb = 0; int bc = 0; bool err = false;
    BitSrcLE32(const uint8_t* s, size_t n) : src(s), srcLen(n) {}
    inline int getbit() {
        if (err) return 0;
        if (bc > 0) return (bb >> --bc) & 1;
        if (ilen + 4 > srcLen) { err = true; return 0; }        // OKUMADAN ÖNCE
        bb = (uint32_t)(src[ilen] | (src[ilen+1] << 8) | ((uint32_t)src[ilen+2] << 16) |
                        ((uint32_t)src[ilen+3] << 24));
        ilen += 4;
        bc = 31;
        return (bb >> 31) & 1;
    }
};

// ortak: literal okuma — sınır ÖNCE
template <typename BS>
static inline bool lit(BS& gb, const uint8_t* src, size_t srcLen, size_t& ilen,
                       uint8_t* dst, size_t& olen, size_t oend) {
    if (ilen >= srcLen) return false;          // [B] kontrol önce
    if (olen >= oend) return false;
    dst[olen++] = src[ilen++];
    return true;
}

} // namespace nrv2

// ============================================================ NRV2B (ucl SAFE)
template <typename BS>
static int nrv2b_core(const uint8_t* src, size_t srcLen, uint8_t* dst, size_t* dstLen) {
    BS gb(src, srcLen);
    size_t& ilen = gb.ilen;
    size_t olen = 0, lastMOff = 1;
    const size_t oend = *dstLen;
    for (;;) {
        while (gb.getbit()) {
            if (gb.err) { *dstLen = olen; return -1; }
            if (ilen >= srcLen) { *dstLen = olen; return -1; }
            if (olen >= oend) { *dstLen = olen; return -2; }
            dst[olen++] = src[ilen++];
        }
        size_t mOff = 1;
        do {
            mOff = mOff * 2 + (size_t)gb.getbit();
            if (gb.err) { *dstLen = olen; return -1; }          // [B] getbit sonrası err
            if (mOff > 0xffffffu + 3) { *dstLen = olen; return -3; }
        } while (!gb.getbit());
        if (gb.err) { *dstLen = olen; return -1; }
        size_t mLen;
        if (mOff == 2) {
            mOff = lastMOff;
        } else {
            if (ilen >= srcLen) { *dstLen = olen; return -1; }  // [B] önce kontrol
            mOff = (mOff - 3) * 256 + src[ilen++];
            if (mOff == 0xffffffffu) break;                     // EOF işareti
            lastMOff = ++mOff;
        }
        mLen = (size_t)gb.getbit();
        mLen = mLen * 2 + (size_t)gb.getbit();
        if (gb.err) { *dstLen = olen; return -1; }
        if (mLen == 0) {
            mLen++;
            do {
                mLen = mLen * 2 + (size_t)gb.getbit();
                if (gb.err) { *dstLen = olen; return -1; }
                if (mLen >= oend) { *dstLen = olen; return -2; }
            } while (!gb.getbit());
            if (gb.err) { *dstLen = olen; return -1; }
            mLen += 2;
        }
        mLen += (mOff > 0xd00) ? 1 : 0;
        // [v1.1.1/FUZZ] UCL kopyasi 1+mLen bayt yazar: olen+mLen==oend TAM 1 bayt tasirirdi
        if (mLen >= oend || olen >= oend - mLen) { *dstLen = olen; return -2; }
        if (mOff > olen) { *dstLen = olen; return -3; }         // pencere dışına başvuru
        const uint8_t* mPos = dst + olen - mOff;
        dst[olen++] = *mPos++;
        do dst[olen++] = *mPos++; while (--mLen > 0);
    }
    *dstLen = olen;
    return 0;
}

// ============================================================ NRV2D (ucl SAFE)
template <typename BS>
static int nrv2d_core(const uint8_t* src, size_t srcLen, uint8_t* dst, size_t* dstLen) {
    BS gb(src, srcLen);
    size_t& ilen = gb.ilen;
    size_t olen = 0, lastMOff = 1;
    const size_t oend = *dstLen;
    for (;;) {
        while (gb.getbit()) {
            if (gb.err) { *dstLen = olen; return -1; }
            if (ilen >= srcLen) { *dstLen = olen; return -1; }
            if (olen >= oend) { *dstLen = olen; return -2; }
            dst[olen++] = src[ilen++];
        }
        size_t mOff = 1;
        do {
            mOff = mOff * 2 + (size_t)gb.getbit();
            if (gb.err) { *dstLen = olen; return -1; }
            if (mOff > (1u << 23) + 3) { *dstLen = olen; return -3; }
        } while (!gb.getbit());
        if (gb.err) { *dstLen = olen; return -1; }
        size_t mLen;
        if (mOff == 2) {
            mOff = lastMOff;
        } else {
            if (ilen >= srcLen) { *dstLen = olen; return -1; }
            mOff = (mOff - 3) * 256 + src[ilen++];
            if (mOff == 0xffffffffu) break;
            lastMOff = ++mOff;
        }
        mLen = (size_t)gb.getbit();
        mLen = mLen * 2 + (size_t)gb.getbit();
        if (gb.err) { *dstLen = olen; return -1; }
        if (mLen == 0) {
            mLen++;
            do {
                mLen = mLen * 2 + (size_t)gb.getbit();
                if (gb.err) { *dstLen = olen; return -1; }
                if (mLen >= oend) { *dstLen = olen; return -2; }
            } while (!gb.getbit());
            if (gb.err) { *dstLen = olen; return -1; }
        }
        if (mOff > 0xd00) mLen++;
        mLen += 2;
        // [v1.1.1/FUZZ] UCL kopyasi 1+mLen bayt yazar: olen+mLen==oend TAM 1 bayt tasirirdi
        if (mLen >= oend || olen >= oend - mLen) { *dstLen = olen; return -2; }
        if (mOff > olen) { *dstLen = olen; return -3; }
        const uint8_t* mPos = dst + olen - mOff;
        dst[olen++] = *mPos++;
        do dst[olen++] = *mPos++; while (--mLen > 0);
    }
    *dstLen = olen;
    return 0;
}

// ============================================================ NRV2E (ucl SAFE)
template <typename BS>
static int nrv2e_core(const uint8_t* src, size_t srcLen, uint8_t* dst, size_t* dstLen) {
    BS gb(src, srcLen);
    size_t& ilen = gb.ilen;
    size_t olen = 0, lastMOff = 1;
    const size_t oend = *dstLen;
    for (;;) {
        while (!gb.getbit()) {
            if (gb.err) { *dstLen = olen; return -1; }
            if (ilen >= srcLen) { *dstLen = olen; return -1; }
            if (olen >= oend) { *dstLen = olen; return -2; }
            dst[olen++] = src[ilen++];
        }
        size_t mOff = 1;
        do {
            mOff = mOff * 2 + (size_t)gb.getbit();
            if (gb.err) { *dstLen = olen; return -1; }
            if (mOff > (1u << 23) + 3) { *dstLen = olen; return -3; }
        } while (!gb.getbit());
        if (gb.err) { *dstLen = olen; return -1; }
        size_t mLen;
        if (mOff == 2) {
            mOff = lastMOff;
        } else {
            if (ilen >= srcLen) { *dstLen = olen; return -1; }
            mOff = (mOff - 3) * 256 + src[ilen++];
            if (mOff == 0xffffffffu) break;
            lastMOff = ++mOff;
        }
        mLen = (size_t)gb.getbit();
        mLen = mLen * 2 + (size_t)gb.getbit();
        if (gb.err) { *dstLen = olen; return -1; }
        if (mLen == 0) {
            mLen++;
            do {
                mLen = mLen * 2 + (size_t)gb.getbit();
                if (gb.err) { *dstLen = olen; return -1; }
                if (mLen >= oend) { *dstLen = olen; return -2; }
            } while (!gb.getbit());
            if (gb.err) { *dstLen = olen; return -1; }
        }
        if (mOff > 0xd00) mLen++;
        mLen += 2;
        // [v1.1.1/FUZZ] UCL kopyasi 1+mLen bayt yazar: olen+mLen==oend TAM 1 bayt tasirirdi
        if (mLen >= oend || olen >= oend - mLen) { *dstLen = olen; return -2; }
        if (mOff > olen) { *dstLen = olen; return -3; }
        const uint8_t* mPos = dst + olen - mOff;
        dst[olen++] = *mPos++;
        do dst[olen++] = *mPos++; while (--mLen > 0);
    }
    *dstLen = olen;
    return 0;
}

// ---- kamusal arayüz --------------------------------------------------------
// method: 0=nrv2b 1=nrv2d 2=nrv2e; bitOrder: 0=8 1=LE16 2=LE32
UnpackResult nrvDecompress(int method, int bitOrder, const uint8_t* src, size_t srcLen,
                           size_t expectedOut, size_t maxOut) {
    UnpackResult r;
    if (srcLen == 0) { r.error = "bos kaynak"; return r; }
    if (maxOut == 0) maxOut = expectedOut ? expectedOut : 16 << 20;
    if (maxOut > (256u << 20)) maxOut = 256u << 20;
    if (expectedOut > maxOut) maxOut = expectedOut;
    Bytes out((size_t)maxOut);
    size_t outLen = (size_t)maxOut;
    int rc;
    switch (method * 4 + bitOrder) {
        case 0 * 4 + 0: rc = nrv2b_core<nrv2::BitSrc8>(src, srcLen, out.data(), &outLen); break;
        case 0 * 4 + 1: rc = nrv2b_core<nrv2::BitSrcLE16>(src, srcLen, out.data(), &outLen); break;
        case 0 * 4 + 2: rc = nrv2b_core<nrv2::BitSrcLE32>(src, srcLen, out.data(), &outLen); break;
        case 1 * 4 + 0: rc = nrv2d_core<nrv2::BitSrc8>(src, srcLen, out.data(), &outLen); break;
        case 1 * 4 + 1: rc = nrv2d_core<nrv2::BitSrcLE16>(src, srcLen, out.data(), &outLen); break;
        case 1 * 4 + 2: rc = nrv2d_core<nrv2::BitSrcLE32>(src, srcLen, out.data(), &outLen); break;
        case 2 * 4 + 0: rc = nrv2e_core<nrv2::BitSrc8>(src, srcLen, out.data(), &outLen); break;
        case 2 * 4 + 1: rc = nrv2e_core<nrv2::BitSrcLE16>(src, srcLen, out.data(), &outLen); break;
        default:         rc = nrv2e_core<nrv2::BitSrcLE32>(src, srcLen, out.data(), &outLen); break;
    }
    static const char* MN[] = {"NRV2B", "NRV2D", "NRV2E"};
    static const char* BO[] = {"8", "LE16", "LE32"};
    r.algo = std::string(MN[method]) + "_" + BO[bitOrder];
    if (rc != 0) {
        r.error = r.algo + " akisi bozuk/kirik (rc=" + std::to_string(rc) +
                  ", uretilen " + std::to_string(outLen) + " bayt)";
        r.out = Bytes(out.begin(), out.begin() + (long)std::min(outLen, out.size()));
        return r;
    }
    out.resize(outLen);
    r.out = std::move(out);
    r.ok = true;
    r.detail = r.algo + ": " + std::to_string(outLen) + " bayt acildi";
    return r;
}

}} // namespace pfg::up
