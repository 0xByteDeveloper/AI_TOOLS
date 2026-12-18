// ============================================================================
// PackerFinderGOD — engines/aplib.cpp
// aPLib açıcı — KANONİK referans (Jørgen Ibsen, aPLib depack.c, 1998-2014,
// http://www.ibsensoftware.com/) temelinde GÜVENLİ port.
//
// DEV_PLUS up_gm_formats.cpp::aplib_decompress'te tespit edilen 4 hata
// (denetim raporu bölüm 2.B.1), kanonik semantiğe göre DÜZELTİLDİ:
//   1) "111" dalı (4-bit uzaklık): src[ip++] OKUMAZ — kanonik davranış
//      *(dst-offs) geri-referans kopyasıdır (offs==0 → NUL yazar).
//   2) "110" dalı: bit akışından 7 bit + 1 bayt okuyan yanlıı kod yerine
//      kanonik: TEK akış baytı: len = 2 + (offs&1), offs >>= 1; offs==0 → EOS.
//   3) getgamma(): kanonik result=1 başlangıcı + doğru (değer,devam) bit sırası.
//   4) uzun eşleşme len düzeltmeleri: >=32000 / >=1280 / <128 için ÜÇ AYRI if
//      (else-if zinciri DEĞİL — kümülatif artar).
// Güvenlik eki: kaynak/çıktı sınırı her okuma/yazmada ÖNCE kontrol edilir;
// geri-referans offs==0 veya offs>olen reddedilir; çıktı tavan maxOut.
// ============================================================================
#include "engines/unpack.hpp"
#include <cstring>

namespace pfg { namespace up {

namespace aplibimpl {

struct APDSTATE {
    const uint8_t* src; size_t srcLen; size_t ilen;
    uint8_t* dst;    size_t dstCap;  size_t olen;
    unsigned tag; int bitcount;
    bool srcErr, dstErr, badRef;

    unsigned getbit() {                       // sınır: OKUMADAN ÖNCE
        if (!bitcount--) {
            if (ilen >= srcLen) { srcErr = true; return 0; }
            tag = src[ilen++];
            bitcount = 7;
        }
        unsigned bit = (tag >> 7) & 1;
        tag <<= 1;
        return bit;
    }
    unsigned getgamma() {                     // [3] kanonik gamma2
        unsigned result = 1;
        do {
            result = (result << 1) + getbit();
            if (result > (1u << 24)) { badRef = true; return 0; }
        } while (getbit());
        return result;
    }
    bool putByte(uint8_t b) {
        if (olen >= dstCap) { dstErr = true; return false; }
        dst[olen++] = b;
        return true;
    }
    bool copyFrom(size_t offs) {              // 1 bayt geri-referans
        if (offs == 0 || offs > olen) { badRef = true; return false; }
        return putByte(dst[olen - offs]);
    }
    bool copyRun(size_t offs, unsigned len) { // çok baytlı geri-referans
        if (offs == 0 || offs > olen) { badRef = true; return false; }
        for (; len; len--)
            if (!putByte(dst[olen - offs])) return false;
        return true;
    }
};

} // namespace aplibimpl

UnpackResult aplibDecompress(const uint8_t* src, size_t srcLen, size_t maxOut) {
    using aplibimpl::APDSTATE;
    UnpackResult r;
    r.algo = "aPLib";
    if (srcLen < 1) { r.error = "bos kaynak"; return r; }
    if (maxOut == 0) maxOut = 64u << 20;
    if (maxOut > (256u << 20)) maxOut = 256u << 20;
    Bytes out((size_t)maxOut);

    APDSTATE ud{src, srcLen, 0, out.data(), maxOut, 0, 0, false, false, false, false};
    // ilk bayt düz değer (kanonik: first byte verbatim)
    out[0] = src[0];
    ud.olen = 1;
    ud.ilen = 1;

    unsigned R0 = (unsigned)-1;
    int LWM = 0;
    bool done = false;

    while (!done && !ud.srcErr && !ud.dstErr && !ud.badRef) {
        if (ud.getbit()) {
            if (ud.getbit()) {
                if (ud.getbit()) {
                    // [1] "111" — 4-bit uzaklık, 1 bayt geri-referans (NUL yazımı dahil)
                    unsigned offs = 0;
                    for (int i = 0; i < 4; i++) offs = (offs << 1) + ud.getbit();
                    if (offs) { if (!ud.copyFrom(offs)) break; }
                    else      { if (!ud.putByte(0x00)) break; }
                    LWM = 0;
                } else {
                    // [2] "110" — akış baytı: len = 2+(offs&1), offs>>=1; 0 = EOS
                    if (ud.ilen >= ud.srcLen) { ud.srcErr = true; break; }
                    unsigned offs = ud.src[ud.ilen++];
                    unsigned len = 2 + (offs & 1);
                    offs >>= 1;
                    if (offs == 0) { done = true; break; }   // EOS
                    if (!ud.copyRun(offs, len)) break;
                    R0 = offs;
                    LWM = 1;
                }
            } else {
                // "10" — uzun eşleşme (gamma)
                unsigned offs = ud.getgamma();
                if (ud.srcErr || ud.badRef) break;
                unsigned len;
                if (LWM == 0 && offs == 2) {
                    offs = R0;
                    len = ud.getgamma();
                    if (!ud.copyRun(offs, len)) break;
                } else {
                    if (LWM == 0) offs -= 3;
                    else          offs -= 2;
                    offs <<= 8;
                    if (ud.ilen >= ud.srcLen) { ud.srcErr = true; break; }
                    offs += ud.src[ud.ilen++];
                    len = ud.getgamma();
                    if (ud.srcErr || ud.badRef) break;
                    // [4] üç AYRI if — kümülatif (DEV_PLUS else-if hatasının düzeltilişi)
                    if (offs >= 32000) len++;
                    if (offs >= 1280)  len++;
                    if (offs < 128)    len += 2;
                    if (!ud.copyRun(offs, len)) break;
                    R0 = offs;
                }
                LWM = 1;
            }
        } else {
            // "0" — düz değer
            if (ud.ilen >= ud.srcLen) { ud.srcErr = true; break; }
            uint8_t b = ud.src[ud.ilen++];
            if (!ud.putByte(b)) break;
            LWM = 0;
        }
    }

    if (done && !ud.badRef) {
        out.resize(ud.olen);
        r.ok = true;
        r.out = std::move(out);
        r.detail = "aPLib: " + std::to_string(ud.olen) + " bayt acildi (EOS ile bitti)";
        return r;
    }
    // kanonik EOS görülmeden bitti → bozuk akış; kısmi çıktı kanıt olarak döner
    r.out.assign(out.begin(), out.begin() + (long)std::min(ud.olen, out.size()));
    r.error = ud.badRef ? "aPLib: pencere disi geri-referans (offs>olen)"
              : ud.dstErr ? "aPLib: cikti siniri asildi"
              : "aPLib: kaynak tukendi/EOS yok (bozuk akis) — kismi: " +
                std::to_string(ud.olen) + " bayt";
    return r;
}

}} // namespace pfg::up
