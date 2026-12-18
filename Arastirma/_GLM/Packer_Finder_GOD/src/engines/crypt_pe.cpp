// ============================================================================
// PackerFinderGOD — engines/crypt_pe.cpp
// DIE/DosX şifreli-PE kriptoanalizi (XOR-XNOR / ADD-SUB / SUB-REV, klen 1..20)
// KPA: DOS-stub'un 40..40+klen bölgesi düz metin sıfır → şifreli = anahtar.
//
// [DÜZELTME] DEV_PLUS up_crypt.cpp kriptik hata maskesinde 1-bit kayma vardı:
//   ESKİ: if (c3 == d[off+43]) ... cand |= (1u<<3)|(1u<<4)|(1u<<9)|(1u<<19);
//   d[43] konumu yalnız klen ∈ {4,5,10,20} için faz(3)≡faz(43) üretir
//   ((3-40) mod klen == (43-40) mod klen ⟺ klen | 40 ⟺ klen∈{4,5,10,20}).
//   Eski maske {3,4,9,19} üretiyordu → klen 5/10/20'lük şifreli PE'ler
//   HİÇBİR ZAMAN bulunamıyordu (rapor: "klen 5,10,20 kırık").
//   YENİ: cand |= (1u<<4)|(1u<<5)|(1u<<10)|(1u<<20).
// Doğrulama math: -37 mod klen = 43-40 = 3 → klen ∈ {4,5,10,20} (1..20 aralığında).
// ============================================================================
#include "engines/unpack.hpp"
#include <cstdio>
#include <cstring>

namespace pfg { namespace up {

namespace cryptimpl {

// DosX 15634 — anahtar konum tabloları (plaintext-sıfır konumları; klen 1..20)
static const int kEncKey0[] = {0,40,40,42,40,40,42,42,40,45,40,44,48,52,42,45,48,51,54,57,40};
static const int kEncKey1[] = {0,40,41,40,41,41,43,43,41,46,41,45,49,40,43,46,49,52,55,58,41};
static const int kEncLfa0[] = {0,40,40,42,40,40,42,46,44,42,40,49,48,47,46,45,44,43,42,41,40};
static const int kEncLfa1[] = {0,40,41,40,41,41,43,40,45,43,41,50,49,48,47,46,45,44,43,42,41};
static const int kEncLfa2[] = {0,40,40,41,42,42,44,41,46,44,42,40,50,49,48,47,46,45,44,43,42};

static inline int decOp(uint8_t c, uint8_t k, int mode) {
    if (mode == 0) return c ^ k;
    if (mode == 1) return (int)((c - k) & 0xFF);
    return (int)((k - c) & 0xFF);
}

// KPA doğrulaması: deşifre edilen başlıkta gerçek PE kanıtı
static bool verifySig(const uint8_t* buf, size_t bufLen, size_t mzOff,
                      uint64_t maxLfa, int keyLen, int mode) {
    if (mzOff + 0x40 >= bufLen || mzOff + 40 + (size_t)keyLen >= bufLen) return false;
    auto decAt = [&](size_t p) -> int {
        uint8_t c = buf[mzOff + p];
        uint8_t k = buf[mzOff + 40 + (size_t)((p + (size_t)keyLen * 8 - 40) % (size_t)keyLen)];
        return decOp(c, k, mode);
    };
    auto zdec = [&](size_t cipherAt, size_t keySrcAt) -> int {
        uint8_t c = buf[mzOff + cipherAt], z = buf[mzOff + keySrcAt];
        return decOp(c, z, mode);
    };
    int lfa2 = zdec(0x3E, (size_t)kEncLfa2[keyLen]);
    if (((uint32_t)lfa2 << 16) >= maxLfa) return false;
    int lfa1 = zdec(0x3D, (size_t)kEncLfa1[keyLen]);
    int lfa0 = zdec(0x3C, (size_t)kEncLfa0[keyLen]);
    uint32_t lfanew = (uint32_t)(lfa0 | (lfa1 << 8) | (lfa2 << 16));
    if (lfanew <= 0x40 || lfanew >= maxLfa) return false;
    size_t peOff = mzOff + lfanew;
    if (peOff + 0x19 >= bufLen) return false;
    if (decAt(lfanew + 0) != 0x50) return false;
    if (decAt(lfanew + 1) != 0x45) return false;
    if (decAt(lfanew + 2) != 0x00) return false;
    if (decAt(lfanew + 3) != 0x00) return false;
    int magic = decAt(lfanew + 0x18) | (decAt(lfanew + 0x19) << 8);
    if (magic != 0x010B && magic != 0x020B) return false;
    int nsec = decAt(lfanew + 0x06) | (decAt(lfanew + 0x07) << 8);
    if (nsec == 0 || nsec > 48) return false;
    int chars = decAt(lfanew + 0x16) | (decAt(lfanew + 0x17) << 8);
    return (chars & 0x0002) != 0;
}

static bool decryptAt(const uint8_t* d, size_t n, size_t mzOff,
                      int klen, int mode, UnpackResult& r) {
    if (!d || mzOff + 40 + (size_t)klen >= n) return false;
    std::vector<uint8_t> key((size_t)klen);
    memcpy(key.data(), d + mzOff + 40, (size_t)klen);
    uint64_t maxLfa = (uint64_t)(n - mzOff) - 0x20;
    if (!verifySig(d, n, mzOff, maxLfa, klen, mode)) return false;
    size_t len = n - mzOff;
    std::vector<uint8_t> out(len);
    for (size_t p = 0; p < len; ++p) {
        size_t phase = (size_t)(((int64_t)p - 40 + (int64_t)klen * 64) % klen);
        out[p] = (uint8_t)decOp(d[mzOff + p], key[phase], mode);
    }
    if (out.size() < 0x40 || out[0] != 'M' || out[1] != 'Z') return false;
    uint32_t lfanew;
    memcpy(&lfanew, out.data() + 0x3C, 4);
    if ((uint64_t)lfanew + 4 > out.size() ||
        memcmp(out.data() + lfanew, "PE\0\0", 4) != 0) return false;
    r.ok = true;
    r.algo = mode == 0 ? "crypt-pe XOR-XNOR" : mode == 1 ? "crypt-pe ADD-SUB" : "crypt-pe SUB-REV";
    char b[192];
    snprintf(b, sizeof b, "%s: anahtar kurtarildi (klen=%d) — %zu bayt desifre, "
             "PE\\0\\0 @0x%X kanitli (KPA: DOS-stub 40..40+k duz-metin sifir)",
             r.algo.c_str(), klen, n - mzOff, lfanew);
    r.detail = b;
    r.out = std::move(out);
    return true;
}

} // namespace cryptimpl

UnpackResult cryptpeDecrypt(const uint8_t* d, size_t n) {
    using cryptimpl::kEncKey0;
    using cryptimpl::kEncKey1;
    UnpackResult r;
    r.algo = "crypt-pe";
    if (!d || n < 0x100) { r.error = "dosya cok kisa"; return r; }
    size_t maxSearch = n - 0x100;
    for (size_t off = 0; off < maxSearch; ++off) {
        uint8_t c3 = d[off + 3], cLfaMsb = d[off + 0x3F];
        uint32_t cand = 0;
        auto tryKey = [&](int klen, size_t z3, size_t zL) {
            if (c3 == d[off + z3] && cLfaMsb == d[off + zL]) cand |= (1u << klen);
        };
        tryKey(1, 40, 40);
        if (c3 == d[off + 41]) { if (cLfaMsb == d[off + 41]) cand |= 1u << 2;
                                 if (cLfaMsb == d[off + 44]) cand |= 1u << 19; }
        if (c3 == d[off + 42]) { if (cLfaMsb == d[off + 42]) cand |= 1u << 3;
                                 if (cLfaMsb == d[off + 50]) cand |= 1u << 13; }
        // [DÜZELTME] d[43] konumu klen {4,5,10,20} ailesine aittir (eski maske
        // 1-bit kaymıştı: {3,4,9,19} üretiyordu → klen 5/10/20 hiç denenmiyordu)
        if (c3 == d[off + 43]) {
            if (cLfaMsb == d[off + 43]) cand |= (1u << 4) | (1u << 5) | (1u << 10) | (1u << 20);
        }
        if (c3 == d[off + 45]) { if (cLfaMsb == d[off + 45]) cand |= 1u << 6;
                                 if (cLfaMsb == d[off + 42]) cand |= 1u << 7;
                                 if (cLfaMsb == d[off + 49]) cand |= 1u << 14; }
        if (c3 == d[off + 47] && cLfaMsb == d[off + 41]) cand |= 1u << 11;
        if (c3 == d[off + 48]) { if (cLfaMsb == d[off + 45]) cand |= 1u << 9;
                                 if (cLfaMsb == d[off + 48]) cand |= 1u << 15; }
        if (c3 == d[off + 51]) { if (cLfaMsb == d[off + 51]) cand |= 1u << 12;
                                 if (cLfaMsb == d[off + 47]) cand |= 1u << 16; }
        if (c3 == d[off + 54] && cLfaMsb == d[off + 46]) cand |= 1u << 17;
        if (c3 == d[off + 57] && cLfaMsb == d[off + 45]) cand |= 1u << 18;
        if (!cand) continue;

        uint8_t cM = d[off], cZ = d[off + 1];
        if (cM == 0x4D && cZ == 0x5A) continue;   // zaten açık MZ
        uint8_t kXorM = (uint8_t)(cM ^ 0x4D), kXorZ = (uint8_t)(cZ ^ 0x5A);
        uint8_t kAddM = (uint8_t)(cM - 0x4D), kAddZ = (uint8_t)(cZ - 0x5A);
        uint8_t kRevM = (uint8_t)(cM + 0x4D), kRevZ = (uint8_t)(cZ + 0x5A);
        for (int klen = 1; klen <= 20; ++klen) {
            if (!(cand & (1u << klen))) continue;
            if (off + (size_t)kEncKey0[klen] >= n || off + (size_t)kEncKey1[klen] >= n) continue;
            uint8_t k0 = d[off + kEncKey0[klen]], k1 = d[off + kEncKey1[klen]];
            if (k0 == kXorM && k1 == kXorZ) {
                if (cryptimpl::decryptAt(d, n, off, klen, 0, r)) return r;
            }
            if (k0 == kAddM && k1 == kAddZ) {
                if (cryptimpl::decryptAt(d, n, off, klen, 1, r)) return r;
            }
            if (k0 == kRevM && k1 == kRevZ) {
                if (cryptimpl::decryptAt(d, n, off, klen, 2, r)) return r;
            }
        }
    }
    r.error = "sifreli-PE imzasi bulunamadi (XOR/ADD/SUB, klen 1-20)";
    return r;
}

}} // namespace pfg::up
