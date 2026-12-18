// ============================================================================
// PackerFinderGOD v1.1.0 — parr/up_algo.cpp  [PARITY RESTORATION]
// DEV_PLUS up_algo.cpp portu: NRV2B/D/E (UCL 1.03, GPLv2+, Oberhumer) +
// LZMA1 (pylzma 0.6.1 LzmaDec.c) + UPX filtre kaldırıcıları (upx/upx src/filter)
// + adler32 — satır-satır port, orijinal kod gövdesi birebir korunur.
// DEFLATE sarmalayıcı v1.0.0 ziparc::Inflator'a bağlanır (ara katman adaptasyonu).
// ============================================================================
#include "up_algo.hpp"
#include "../core/ziparc.hpp"

namespace parr { namespace up {

// ============================================================ adler32
uint32_t adler32(const uint8_t* p, size_t n, uint32_t init) {
    uint32_t a = init & 0xffff, b = (init >> 16) & 0xffff;
    for (size_t i = 0; i < n; ++i) {
        a = (a + p[i]) % 65521;
        b = (b + a) % 65521;
    }
    return (b << 16) | a;
}

// ============================================================ NRV2 — bit akışları
namespace nrv2detail {

struct BitSrc8 {
    uint32_t bb = 0;
    const uint8_t* src; size_t ilen;
    BitSrc8(const uint8_t* s) : src(s), ilen(0) {}
    inline int getbit() {
        bb = bb & 0x7f ? bb * 2 : ((unsigned)src[ilen++] * 2 + 1);
        return (bb >> 8) & 1;
    }
};
struct BitSrcLE16 {
    uint32_t bb = 0;
    const uint8_t* src; size_t ilen;
    BitSrcLE16(const uint8_t* s) : src(s), ilen(0) {}
    inline int getbit() {
        bb *= 2;
        if (bb & 0xffff) return (bb >> 16) & 1;
        ilen += 2;
        bb = (src[ilen - 2] + src[ilen - 1] * 256u) * 2 + 1;
        return (bb >> 16) & 1;
    }
};
struct BitSrcLE32 {
    uint32_t bb = 0; int bc = 0;
    const uint8_t* src; size_t ilen;
    BitSrcLE32(const uint8_t* s) : src(s), ilen(0) {}
    inline int getbit() {
        if (bc > 0) return (bb >> --bc) & 1;
        bc = 31;
        bb = rd32(src + ilen); ilen += 4;
        return (bb >> 31) & 1;
    }
};

} // namespace nrv2detail

// ---- NRV2B (ucl-1.03/src/n2b_d.c, SAFE gövde) -----------------------------
template <typename BitSrc>
static int nrv2b_impl(const uint8_t* src, size_t srcLen, uint8_t* dst, size_t* dstLen) {
    BitSrc gb(src);
    size_t& ilen = gb.ilen;   // UCL: bit-akisi ve literal konumu AYNI degisken
    size_t olen = 0, lastMOff = 1;
    const size_t oend = *dstLen;
    for (;;) {
        while (gb.getbit()) {
            if (ilen >= srcLen) { *dstLen = olen; return -1; }
            if (olen >= oend) { *dstLen = olen; return -2; }
            dst[olen++] = src[ilen++];
        }
        size_t mOff = 1;
        do {
            mOff = mOff * 2 + gb.getbit();
            if (ilen >= srcLen) { *dstLen = olen; return -1; }
            if (mOff > 0xffffffu + 3) { *dstLen = olen; return -3; }
        } while (!gb.getbit());
        size_t mLen;
        if (mOff == 2) {
            mOff = lastMOff;
        } else {
            if (ilen >= srcLen) { *dstLen = olen; return -1; }
            mOff = (mOff - 3) * 256 + src[ilen++];
            if (mOff == 0xffffffffu) break;
            lastMOff = ++mOff;
        }
        mLen = gb.getbit();
        mLen = mLen * 2 + gb.getbit();
        if (mLen == 0) {
            mLen++;
            do {
                mLen = mLen * 2 + gb.getbit();
                if (ilen >= srcLen) { *dstLen = olen; return -1; }
                if (mLen >= oend) { *dstLen = olen; return -2; }
            } while (!gb.getbit());
            mLen += 2;
        }
        mLen += (mOff > 0xd00) ? 1 : 0;
        // [v1.1.1/FUZZ] UCL tarzı kopya 1+mLen bayt yazar (ilk bayt + do-while):
        // sınır durumu olen+mLen == oend TAM 1 BAYT TAŞIRIRDI (ASAN füzesi tur 218
        // bulgusu). Red koşulu bu yüzden '>=' — geçerli akışlar olen+mLen ≤ oend-1 üretir.
        if (olen + mLen >= oend) { *dstLen = olen; return -2; }
        if (mOff > olen) { *dstLen = olen; return -3; }
        const uint8_t* mPos = dst + olen - mOff;
        dst[olen++] = *mPos++;
        do dst[olen++] = *mPos++; while (--mLen > 0);
    }
    *dstLen = olen;
    return 0;
}

// ---- NRV2D (ucl-1.03/src/n2d_d.c) ----------------------------------------
template <typename BitSrc>
static int nrv2d_impl(const uint8_t* src, size_t srcLen, uint8_t* dst, size_t* dstLen) {
    BitSrc gb(src);
    size_t& ilen = gb.ilen;
    size_t olen = 0, lastMOff = 1;
    const size_t oend = *dstLen;
    for (;;) {
        while (gb.getbit()) {
            if (ilen >= srcLen) { *dstLen = olen; return -1; }
            if (olen >= oend) { *dstLen = olen; return -2; }
            dst[olen++] = src[ilen++];
        }
        size_t mOff = 1;
        for (;;) {
            mOff = mOff * 2 + gb.getbit();
            if (ilen >= srcLen) { *dstLen = olen; return -1; }
            if (mOff > 0xffffffu + 3) { *dstLen = olen; return -3; }
            if (gb.getbit()) break;
            mOff = (mOff - 1) * 2 + gb.getbit();
        }
        size_t mLen;
        if (mOff == 2) {
            mOff = lastMOff;
            mLen = gb.getbit();
        } else {
            if (ilen >= srcLen) { *dstLen = olen; return -1; }
            mOff = (mOff - 3) * 256 + src[ilen++];
            if (mOff == 0xffffffffu) break;
            mLen = (mOff ^ 0xffffffffu) & 1;
            mOff >>= 1;
            lastMOff = ++mOff;
        }
        mLen = mLen * 2 + gb.getbit();
        if (mLen == 0) {
            mLen++;
            do {
                mLen = mLen * 2 + gb.getbit();
                if (ilen >= srcLen) { *dstLen = olen; return -1; }
                if (mLen >= oend) { *dstLen = olen; return -2; }
            } while (!gb.getbit());
            mLen += 2;
        }
        mLen += (mOff > 0x500) ? 1 : 0;
        // [v1.1.1/FUZZ] 1+mLen baytlık kopya sınır düzeltmesi (yukarıya bak)
        if (olen + mLen >= oend) { *dstLen = olen; return -2; }
        if (mOff > olen) { *dstLen = olen; return -3; }
        const uint8_t* mPos = dst + olen - mOff;
        dst[olen++] = *mPos++;
        do dst[olen++] = *mPos++; while (--mLen > 0);
    }
    *dstLen = olen;
    return 0;
}

// ---- NRV2E (ucl-1.03/src/n2e_d.c) ----------------------------------------
template <typename BitSrc>
static int nrv2e_impl(const uint8_t* src, size_t srcLen, uint8_t* dst, size_t* dstLen) {
    BitSrc gb(src);
    size_t& ilen = gb.ilen;
    size_t olen = 0, lastMOff = 1;
    const size_t oend = *dstLen;
    for (;;) {
        while (gb.getbit()) {
            if (ilen >= srcLen) { *dstLen = olen; return -1; }
            if (olen >= oend) { *dstLen = olen; return -2; }
            dst[olen++] = src[ilen++];
        }
        size_t mOff = 1;
        for (;;) {
            mOff = mOff * 2 + gb.getbit();
            if (ilen >= srcLen) { *dstLen = olen; return -1; }
            if (mOff > 0xffffffu + 3) { *dstLen = olen; return -3; }
            if (gb.getbit()) break;
            mOff = (mOff - 1) * 2 + gb.getbit();
        }
        size_t mLen;
        if (mOff == 2) {
            mOff = lastMOff;
            mLen = gb.getbit();
        } else {
            if (ilen >= srcLen) { *dstLen = olen; return -1; }
            mOff = (mOff - 3) * 256 + src[ilen++];
            if (mOff == 0xffffffffu) break;
            mLen = (mOff ^ 0xffffffffu) & 1;
            mOff >>= 1;
            lastMOff = ++mOff;
        }
        if (mLen)
            mLen = 1 + gb.getbit();
        else if (gb.getbit())
            mLen = 3 + gb.getbit();
        else {
            mLen++;
            do {
                mLen = mLen * 2 + gb.getbit();
                if (ilen >= srcLen) { *dstLen = olen; return -1; }
                if (mLen >= oend) { *dstLen = olen; return -2; }
            } while (!gb.getbit());
            mLen += 3;
        }
        mLen += (mOff > 0x500) ? 1 : 0;
        // [v1.1.1/FUZZ] 1+mLen baytlık kopya sınır düzeltmesi (yukarıya bak)
        if (olen + mLen >= oend) { *dstLen = olen; return -2; }
        if (mOff > olen) { *dstLen = olen; return -3; }
        const uint8_t* mPos = dst + olen - mOff;
        dst[olen++] = *mPos++;
        do dst[olen++] = *mPos++; while (--mLen > 0);
    }
    *dstLen = olen;
    return 0;
}

int nrv2b_decompress(BitStream bs, const uint8_t* src, size_t srcLen,
                     uint8_t* dst, size_t* dstLen) {
    using namespace nrv2detail;
    switch (bs) {
        case BitStream::B8:   return nrv2b_impl<BitSrc8>(src, srcLen, dst, dstLen);
        case BitStream::LE16: return nrv2b_impl<BitSrcLE16>(src, srcLen, dst, dstLen);
        default:              return nrv2b_impl<BitSrcLE32>(src, srcLen, dst, dstLen);
    }
}
int nrv2d_decompress(BitStream bs, const uint8_t* src, size_t srcLen,
                     uint8_t* dst, size_t* dstLen) {
    using namespace nrv2detail;
    switch (bs) {
        case BitStream::B8:   return nrv2d_impl<BitSrc8>(src, srcLen, dst, dstLen);
        case BitStream::LE16: return nrv2d_impl<BitSrcLE16>(src, srcLen, dst, dstLen);
        default:              return nrv2d_impl<BitSrcLE32>(src, srcLen, dst, dstLen);
    }
}
int nrv2e_decompress(BitStream bs, const uint8_t* src, size_t srcLen,
                     uint8_t* dst, size_t* dstLen) {
    using namespace nrv2detail;
    switch (bs) {
        case BitStream::B8:   return nrv2e_impl<BitSrc8>(src, srcLen, dst, dstLen);
        case BitStream::LE16: return nrv2e_impl<BitSrcLE16>(src, srcLen, dst, dstLen);
        default:              return nrv2e_impl<BitSrcLE32>(src, srcLen, dst, dstLen);
    }
}

// ============================================================ LZMA1
// LZMA SDK LzmaDec.c (LzmaDec_DecodeReal_3) birebir portu — sözlük = dst.
namespace lzma1detail {

constexpr unsigned kNumBitModelTotalBits = 11;
constexpr unsigned kNumMoveBits = 5;           // 2048/32
constexpr uint32_t kTopValue = 1u << 24;
constexpr unsigned kNumPosBitsMax = 4;         // 16 konum durumu (<<4)
constexpr unsigned kLenNumLowBits = 3;
constexpr unsigned kLenNumHighBits = 8;
constexpr unsigned kNumStates = 12;
constexpr unsigned kNumLitStates = 7;
constexpr unsigned kStartPosModelIndex = 4;
constexpr unsigned kEndPosModelIndex = 14;
constexpr unsigned kNumFullDistances = 128;    // 1 << (14>>1)
constexpr unsigned kNumPosSlotBits = 6;
constexpr unsigned kNumLenToPosStates = 4;
constexpr unsigned kNumAlignBits = 4;
constexpr unsigned kMatchMinLen = 2;
constexpr unsigned kMatchSpecLenStart = kMatchMinLen + 16 + 256; // 274

// Mutlak olasılık düzeni (LzmaDec.c adlandırması ile aynı):
constexpr size_t OFF_SpecPos   = 0;
constexpr size_t OFF_IsRep0Long = OFF_SpecPos + kNumFullDistances;              // 128
constexpr size_t OFF_RepLen    = OFF_IsRep0Long + (16u << kNumPosBitsMax);      // +192
constexpr size_t OFF_Len       = OFF_RepLen + 512;                              // +512
constexpr size_t OFF_IsMatch   = OFF_Len + 512;                                 // +512
constexpr size_t OFF_Align     = OFF_IsMatch + (16u << kNumPosBitsMax);         // +192
constexpr size_t OFF_IsRep     = OFF_Align + 16;
constexpr size_t OFF_IsRepG0   = OFF_IsRep + kNumStates;
constexpr size_t OFF_IsRepG1   = OFF_IsRepG0 + kNumStates;
constexpr size_t OFF_IsRepG2   = OFF_IsRepG1 + kNumStates;
constexpr size_t OFF_PosSlot   = OFF_IsRepG2 + kNumStates;                      // +256 tablo
constexpr size_t OFF_Literal   = OFF_PosSlot + (kNumLenToPosStates << kNumPosSlotBits);

struct RC {
    const uint8_t* buf; size_t bufLen; size_t pos = 0;
    uint32_t range = 0xFFFFFFFFu, code = 0;
    void init(const uint8_t* s, size_t n) {
        buf = s; bufLen = n; pos = 1;   // ilk bayt her zaman 0 — atla
        range = 0xFFFFFFFFu; code = 0;
        for (int i = 0; i < 4; ++i) code = (code << 8) | (pos < bufLen ? buf[pos++] : 0);
    }
    inline void normalize() {
        if (range < kTopValue) {
            range <<= 8;
            code = (code << 8) | (pos < bufLen ? buf[pos++] : 0);
        }
    }
    // bit: 0/1 — UPDATE_0/1 dahil
    inline unsigned bit(uint16_t* p) {
        normalize();
        uint32_t bound = (range >> kNumBitModelTotalBits) * (*p);
        unsigned b;
        if (code < bound) {
            range = bound;
            *p += (2048 - *p) >> kNumMoveBits;
            b = 0;
        } else {
            range -= bound;
            code -= bound;
            *p -= *p >> kNumMoveBits;
            b = 1;
        }
        return b;
    }
    // direkt bitler (aralık kodlayıcı ham bit) — klasik form:
    //   bit = (code >= range); bit ise code -= range
    inline unsigned direct(unsigned n) {
        uint32_t result = 0;
        for (unsigned i = n; i != 0; --i) {
            normalize();
            range >>= 1;
            unsigned b;
            if (code >= range) { code -= range; b = 1; } else { b = 0; }
            result = (result << 1) | b;
        }
        return result;
    }
};

inline void tree6(RC& rc, uint16_t* probs, unsigned* out) {
    unsigned i = 1;
    for (int k = 0; k < 6; ++k) i = (i << 1) + rc.bit(probs + i);
    *out = i - 64;
}
// ağaç (ileri) — limit 8 veya 256
inline unsigned treeF(RC& rc, uint16_t* probs, unsigned limit) {
    unsigned i = 1;
    do { i = (i << 1) + rc.bit(probs + i); } while (i < limit);
    return i - limit;
}
// ters ağaç (SpecPos/Align): m = bit ağırlığı
inline void revBitVar(RC& rc, uint16_t* probs, uint32_t* i, uint32_t* m) {
    if (rc.bit(probs + *i) == 0) { *i += *m; *m += *m; }
    else { *m += *m; *i += *m; }
}

} // namespace lzma1detail

bool lzma1_decode(const uint8_t* src, size_t srcLen, uint8_t* dst, size_t* dstLen,
                  const LzmaProps& props, bool allowEndMark) {
    using namespace lzma1detail;
    if (!src || !dst || !dstLen || (*dstLen == 0 && !allowEndMark)) return false;
    const unsigned pb = props.pb, lc = props.lc;
    if (pb >= 5 || props.lp >= 5 || lc >= 9) return false;
    const unsigned lp = props.lp;
    const unsigned pbMask = (1u << pb) - 1;
    // lpMask: (0x100<<lp) - (0x100>>lc) — LzmaDec.c ile aynı
    const unsigned lpMask = (0x100u << lp) - (0x100u >> lc);

    const size_t outSize = *dstLen;
    const size_t litSize = 0x300u << (lc + lp);
    std::vector<uint16_t> probs(OFF_Literal + litSize, 1024);
    uint16_t* P = probs.data();

    RC rc;
    rc.init(src, srcLen);

    size_t outPos = 0;
    unsigned state = 0;
    // LZMA convention: baslangic rep'leri {1,1,1,1} (LzmaDec.c DecodeToDic)
    uint32_t rep0 = 1, rep1 = 1, rep2 = 1, rep3 = 1;
    bool sawEndMark = false;

    while (outPos < outSize || (allowEndMark && !sawEndMark)) {
        if (outPos >= outSize && allowEndMark) {
            // son sembolü çöz — yalnız bitiş işaretini yakalamak için
            // (limit dolunca LzmaDec gibi davran: burada tek tur)
        }
        unsigned posState = (unsigned)((outPos & pbMask) << 4);
        if (rc.bit(&P[OFF_IsMatch + posState + state]) == 0) {
            // ---------------- literal
            size_t litBase = OFF_Literal;
            if (outPos != 0) {
                unsigned prevByte = dst[outPos - 1];
                unsigned combined = (unsigned(outPos & 0xFFFFFFFF) << 8) + prevByte;
                // dikkat: processedPos = outPos (bayt sayacı)
                litBase += 3 * ((combined & lpMask) << lc);
            }
            unsigned symbol;
            if (state < kNumLitStates) {
                state -= (state < 4) ? state : 3;
                symbol = 1;
                do { symbol = (symbol << 1) + rc.bit(P + litBase + symbol); } while (symbol < 0x100);
            } else {
                if (rep0 > outPos) return false;
                unsigned matchByte = dst[outPos - rep0];
                unsigned offs = 0x100;
                state -= (state < 10) ? 3 : 6;
                symbol = 1;
                for (int k = 0; k < 8; ++k) {
                    matchByte += matchByte;             // <<
                    unsigned bitv = offs;
                    offs &= matchByte;
                    uint16_t* probLit = P + litBase + (offs + bitv + symbol);
                    unsigned b = rc.bit(probLit);
                    symbol = (symbol << 1) + b;
                    if (b == 0) offs ^= bitv;
                }
            }
            dst[outPos++] = uint8_t(symbol - 0x100);
            continue;
        }
        // ---------------- match
        size_t lenDecBase;
        if (rc.bit(&P[OFF_IsRep + state]) == 0) {
            // yeni eşleşme
            state += kNumStates;
            lenDecBase = OFF_Len;
        } else {
            if (rc.bit(&P[OFF_IsRepG0 + state]) == 0) {
                if (rc.bit(&P[OFF_IsRep0Long + posState + state]) == 0) {
                    // kısa rep: 1 bayt
                    if (outPos == 0 || rep0 > outPos) return false;
                    dst[outPos] = dst[outPos - rep0];
                    outPos++;
                    state = state < kNumLitStates ? 9 : 11;
                    continue;
                }
            } else {
                uint32_t distance;
                if (rc.bit(&P[OFF_IsRepG1 + state]) == 0) {
                    distance = rep1;
                } else {
                    if (rc.bit(&P[OFF_IsRepG2 + state]) == 0) {
                        distance = rep2;
                    } else {
                        distance = rep3;
                        rep3 = rep2;
                    }
                    rep2 = rep1;
                }
                rep1 = rep0;
                rep0 = distance;
            }
            state = state < kNumLitStates ? 8 : 11;
            lenDecBase = OFF_RepLen;
        }
        // ---- uzunluk (LenDecoder; posState tablo seçimi <<4 stridi ile)
        unsigned len;
        {
            uint16_t* probLen = P + lenDecBase;      // LenChoice @ 0
            if (rc.bit(probLen) == 0) {
                uint16_t* low = P + lenDecBase + (posState);            // LenLow + GET_LEN_STATE
                len = treeF(rc, low, 8);
            } else {
                probLen = P + lenDecBase + 8;        // LenChoice2 @ 8
                if (rc.bit(probLen) == 0) {
                    uint16_t* mid = P + lenDecBase + (posState) + 8;    // + (1<<3)
                    len = treeF(rc, mid, 8) + 8;
                } else {
                    uint16_t* high = P + lenDecBase + 256;              // LenHigh @ 2*(16<<3)
                    len = treeF(rc, high, 256) + 16;
                }
            }
        }
        if (state >= kNumStates) {
            uint32_t distance;
            uint16_t* slot = P + OFF_PosSlot +
                ((len < kNumLenToPosStates ? len : kNumLenToPosStates - 1) << kNumPosSlotBits);
            tree6(rc, slot, &distance);
            if (distance >= kStartPosModelIndex) {
                unsigned posSlot = distance;
                unsigned numDirectBits = (distance >> 1) - 1;
                distance = 2 | (distance & 1);
                if (posSlot < kEndPosModelIndex) {
                    distance <<= numDirectBits;
                    uint16_t* prob = P + OFF_SpecPos;
                    uint32_t m = 1;
                    distance++;
                    do { revBitVar(rc, prob, &distance, &m); } while (--numDirectBits);
                    distance -= m;
                } else {
                    numDirectBits -= kNumAlignBits;
                    distance <<= numDirectBits;
                    distance += rc.direct(numDirectBits);
                    uint16_t* prob = P + OFF_Align;
                    distance <<= kNumAlignBits;
                    // Align: REV_BIT_CONST(1,2,4) + REV_BIT_LAST(8) — SDK ile birebir
                    //   bit=0 -> i += c | bit=1 -> i += 2c ; son adim: bit=0 -> i -= 8, bit=1 -> islemsiz
                    uint32_t i = 1;
                    for (uint32_t c = 1; c <= 4; c *= 2) {
                        if (rc.bit(prob + i) == 0) i += c;
                        else i += c * 2;
                    }
                    if (rc.bit(prob + i) == 0) i -= 8;   // REV_BIT_LAST
                    distance |= i;
                    if (distance == 0xFFFFFFFFu) {
                        // bitiş işareti
                        sawEndMark = true;
                        state -= kNumStates;
                        *dstLen = outPos;
                        return allowEndMark ? true : false;
                    }
                }
            }
            rep3 = rep2; rep2 = rep1; rep1 = rep0;
            rep0 = distance + 1;
            state = (state < kNumStates + kNumLitStates) ? kNumLitStates : kNumLitStates + 3;
            if (distance >= outPos) return false;   // sözlük dışı
        }
        len += kMatchMinLen;
        if (rep0 > outPos) return false;
        if (outPos + len > outSize && !allowEndMark) { *dstLen = outPos; return false; }
        if (outPos + len > outSize) len = unsigned(outSize - outPos); // (end-mark modunda kırp)
        const uint8_t* mPos = dst + outPos - rep0;
        for (unsigned k = 0; k < len; ++k) dst[outPos + k] = mPos[k];
        outPos += len;
    }
    *dstLen = outPos;
    return true;
}

bool lzma_props_from_upx2(uint8_t b0, uint8_t b1, LzmaProps* out) {
    if (!out) return false;
    out->pb = b0 & 7;
    out->lp = (b1 >> 4);
    out->lc = b1 & 15;
    if (out->pb >= 5 || out->lp >= 5 || out->lc >= 9) return false;
    if ((b0 >> 3) != unsigned(out->lc + out->lp)) return false;
    return true;
}

// ============================================================ DEFLATE
bool deflate_inflate(const uint8_t* src, size_t srcLen, std::vector<uint8_t>& out) {
    return ziparc::Inflator::inflateRaw(src, srcLen, out);
}

// ============================================================ UPX filtreleri
namespace flt {

static void u_ct16(uint8_t* buf, size_t len, bool e8, bool e9, bool bswap,
                   unsigned addvalue) {
    if (len < 5) return;
    uint8_t* b = buf;
    uint8_t* bEnd = buf + len - 3;
    do {
        if ((e8 && *b == 0xe8) || (e9 && *b == 0xe9)) {
            ++b;
            unsigned a = unsigned(b - buf);
            if (bswap) { uint16_t v = getbe16(b); wr16(b, uint16_t(v - a - addvalue)); }
            else       { uint16_t v = rd16(b);  wr16(b, uint16_t(v - a - addvalue)); }
            b += 1;
        }
    } while (++b < bEnd);
}
static void u_ct32(uint8_t* buf, size_t len, bool e8, bool e9, bool bswap,
                   unsigned addvalue) {
    if (len < 6) return;
    uint8_t* b = buf;
    uint8_t* bEnd = buf + len - 5;
    do {
        if ((e8 && *b == 0xe8) || (e9 && *b == 0xe9)) {
            ++b;
            unsigned a = unsigned(b - buf);
            if (bswap) { uint32_t v = getbe32(b); wr32(b, v - a - addvalue); }
            else       { uint32_t v = rd32(b);  wr32(b, v - a - addvalue); }
            b += 3;
        }
    } while (++b < bEnd);
}
static void u_sw16(uint8_t* buf, size_t len, bool e8, bool e9) {
    if (len < 5) return;
    uint8_t* b = buf;
    uint8_t* bEnd = buf + len - 3;
    do {
        if ((e8 && *b == 0xe8) || (e9 && *b == 0xe9)) {
            ++b;
            wr16(b, getbe16(b));   // unfilter: get_be -> set_le
            b += 1;
        }
    } while (++b < bEnd);
}
static void u_sw32(uint8_t* buf, size_t len, bool e8, bool e9) {
    if (len < 6) return;
    uint8_t* b = buf;
    uint8_t* bEnd = buf + len - 5;
    do {
        if ((e8 && *b == 0xe8) || (e9 && *b == 0xe9)) {
            ++b;
            wr32(b, getbe32(b));
            b += 3;
        }
    } while (++b < bEnd);
}
// delta: unfilter = ADD; eleman başına N geridekiyle topla
static void u_sub8(uint8_t* buf, size_t len, int N) {
    for (size_t i = N; i < len; ++i) buf[i] = uint8_t(buf[i] + buf[i - N]);
}
static void u_sub16(uint8_t* buf, size_t len, int N) {
    for (size_t i = N * 2; i + 1 < len; i += 2) {
        uint16_t cur = rd16(buf + i), p = rd16(buf + i - N * 2);
        wr16(buf + i, uint16_t(cur + p));
    }
}
static void u_sub32(uint8_t* buf, size_t len, int N) {
    for (size_t i = N * 4; i + 3 < len; i += 4) {
        uint32_t cur = rd32(buf + i), p = rd32(buf + i - N * 4);
        wr32(buf + i, cur + p);
    }
}
// cto ailesi: işaretli (b[pos+1]==cto) konumlarda
//   set_le32(get_be32(...) - pos - 1 - addvalue - (cto<<24))
// jcc açıkken 0f 8x konumları da (disp = 0x8x baytından sonra) taranır.
static void u_cto(uint8_t* buf, size_t len, uint8_t cto, unsigned addvalue,
                  bool e8, bool e9, bool jcc) {
    if (len < 6) return;
    const size_t size5 = len - 5;
    const unsigned cto24 = unsigned(cto) << 24;
    for (size_t ic = 0; ic < size5; ++ic) {
        const bool isCall = (e8 && buf[ic] == 0xe8) || (e9 && buf[ic] == 0xe9);
        const bool isJcc = jcc && ic >= 1 && 0x0f == buf[ic - 1] &&
                           0x80 <= buf[ic] && buf[ic] <= 0x8f;
        if (!isCall && !isJcc) continue;
        if (isJcc && !isCall) {
            // disp, 0x8x bayt KONUMUNDAN sonra başlar (ic = 0x8x konumu)
            if (buf[ic + 1] == cto) {
                uint32_t jc = getbe32(buf + ic + 1);
                wr32(buf + ic + 1, jc - unsigned(ic) - 1 - addvalue - cto24);
                ic += 4;
            }
        } else {
            uint32_t jc = getbe32(buf + ic + 1);
            if (buf[ic + 1] == cto) {
                wr32(buf + ic + 1, jc - unsigned(ic) - 1 - addvalue - cto24);
                ic += 4;
            }
        }
    }
}

} // namespace flt

bool upx_unfilter(uint8_t* buf, size_t len, int filterId, uint8_t cto, unsigned addvalue) {
    using namespace flt;
    switch (filterId) {
        // 16-bit calltrick
        case 0x01: u_ct16(buf, len, true,  false, false, addvalue); return true;
        case 0x02: u_ct16(buf, len, false, true,  false, addvalue); return true;
        case 0x03: u_ct16(buf, len, true,  true,  false, addvalue); return true;
        case 0x04: u_ct16(buf, len, true,  false, true,  addvalue); return true;
        case 0x05: u_ct16(buf, len, false, true,  true,  addvalue); return true;
        case 0x06: u_ct16(buf, len, true,  true,  true,  addvalue); return true;
        // 16-bit swaptrick
        case 0x0a: u_sw16(buf, len, true,  false); return true;
        case 0x0b: u_sw16(buf, len, false, true);  return true;
        case 0x0c: u_sw16(buf, len, true,  true);  return true;
        // 32-bit calltrick
        case 0x11: u_ct32(buf, len, true,  false, false, addvalue); return true;
        case 0x12: u_ct32(buf, len, false, true,  false, addvalue); return true;
        case 0x13: u_ct32(buf, len, true,  true,  false, addvalue); return true;
        case 0x14: u_ct32(buf, len, true,  false, true,  addvalue); return true;
        case 0x15: u_ct32(buf, len, false, true,  true,  addvalue); return true;
        case 0x16: u_ct32(buf, len, true,  true,  true,  addvalue); return true;
        // 32-bit swaptrick
        case 0x1a: u_sw32(buf, len, true,  false); return true;
        case 0x1b: u_sw32(buf, len, false, true);  return true;
        case 0x1c: u_sw32(buf, len, true,  true);  return true;
        // cto ailesi (0x26/0x36/0x46: e8|e9; 0x49: ctok = jcc dahil)
        case 0x24: u_cto(buf, len, cto, addvalue, true,  false, false); return true;
        case 0x25: u_cto(buf, len, cto, addvalue, false, true,  false); return true;
        case 0x26:
        case 0x36:
        case 0x46: u_cto(buf, len, cto, addvalue, true,  true,  false); return true;
        case 0x49: u_cto(buf, len, cto, addvalue, true,  true,  true);  return true;
        // 0x80-0x87 ctojr — cto dönüşümü; jcc id nibble'ına göre (0x89+)
        case 0x80: case 0x81: case 0x82: case 0x83:
        case 0x84: case 0x85: case 0x86: case 0x87:
            u_cto(buf, len, cto, addvalue, true, true, (filterId & 0xf) >= 9);
            return true;
        // delta
        case 0x90: u_sub8(buf, len, 1);  return true;
        case 0x91: u_sub8(buf, len, 2);  return true;
        case 0x92: u_sub8(buf, len, 3);  return true;
        case 0x93: u_sub8(buf, len, 4);  return true;
        case 0xa0: u_sub16(buf, len, 1); return true;
        case 0xa1: u_sub16(buf, len, 2); return true;
        case 0xa2: u_sub16(buf, len, 3); return true;
        case 0xa3: u_sub16(buf, len, 4); return true;
        case 0xb0: u_sub32(buf, len, 1); return true;
        case 0xb1: u_sub32(buf, len, 2); return true;
        case 0xb2: u_sub32(buf, len, 3); return true;
        case 0xb3: u_sub32(buf, len, 4); return true;
        case 0x00: return true;   // filtre yok
        default:   return false;
    }
}

}} // namespace parr
