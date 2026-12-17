// gm_crypto.cpp — GOD MOD kripto çekirdeği (uygulama). Bkz. gm_crypto.hpp kaynak disiplini.
#include "gm_crypto.hpp"
#include <cstring>
#include <cstdio>

namespace thanos { namespace gmc {

// ---------------------------------------------------------------- CRC32/ADLER
uint32_t crc32(const uint8_t* d, size_t n, uint32_t seed) {
    static uint32_t T[256]; static bool init = false;
    if (!init) { for (uint32_t i = 0; i < 256; ++i) { uint32_t c = i;
        for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1; T[i] = c; } init = true; }
    uint32_t c = seed ? seed : 0xFFFFFFFFu;
    for (size_t i = 0; i < n; ++i) c = T[(c ^ d[i]) & 0xFF] ^ (c >> 8);
    return ~c;
}
uint32_t adler32(const uint8_t* d, size_t n, uint32_t seed) {
    uint32_t a = seed & 0xFFFF, b = (seed >> 16) & 0xFFFF;
    for (size_t i = 0; i < n; ++i) { a = (a + d[i]) % 65521; b = (b + a) % 65521; }
    return (b << 16) | a;
}
std::string hex(const Bytes& b) {
    static const char* H = "0123456789abcdef";
    std::string s; s.reserve(b.size() * 2);
    for (uint8_t x : b) { s.push_back(H[x >> 4]); s.push_back(H[x & 15]); }
    return s;
}

// ---------------------------------------------------------------- MD5
struct Md5C { uint32_t h[4]; uint64_t len; uint8_t buf[64]; size_t bl; };
static const uint32_t Kmd5[64] = {
0xd76aa478,0xe8c7b756,0x242070db,0xc1bdceee,0xf57c0faf,0x4787c62a,0xa8304613,0xfd469501,
0x698098d8,0x8b44f7af,0xffff5bb1,0x895cd7be,0x6b901122,0xfd987193,0xa679438e,0x49b40821,
0xf61e2562,0xc040b340,0x265e5a51,0xe9b6c7aa,0xd62f105d,0x02441453,0xd8a1e681,0xe7d3fbc8,
0x21e1cde6,0xc33707d6,0xf4d50d87,0x455a14ed,0xa9e3e905,0xfcefa3f8,0x676f02d9,0x8d2a4c8a,
0xfffa3942,0x8771f681,0x6d9d6122,0xfde5380c,0xa4beea44,0x4bdecfa9,0xf6bb4b60,0xbebfbc70,
0x289b7ec6,0xeaa127fa,0xd4ef3085,0x04881d05,0xd9d4d039,0xe6db99e5,0x1fa27cf8,0xc4ac5665,
0xf4292244,0x432aff97,0xab9423a7,0xfc93a039,0x655b59c3,0x8f0ccc92,0xffeff47d,0x85845dd1,
0x6fa87e4f,0xfe2ce6e0,0xa3014314,0x4e0811a1,0xf7537e82,0xbd3af235,0x2ad7d2bb,0xeb86d391};
static const int Rmd5[64] = {7,12,17,22,7,12,17,22,7,12,17,22,7,12,17,22,
5,9,14,20,5,9,14,20,5,9,14,20,5,9,14,20,4,11,16,23,4,11,16,23,4,11,16,23,4,11,16,23,
6,10,15,21,6,10,15,21,6,10,15,21,6,10,15,21};
static void md5_block(Md5C& c, const uint8_t* p) {
    uint32_t M[16]; for (int i = 0; i < 16; ++i) M[i] = le32(p + i * 4);
    uint32_t a = c.h[0], b = c.h[1], cc = c.h[2], d = c.h[3];
    for (int i = 0; i < 64; ++i) {
        uint32_t f; int g;
        if (i < 16) { f = (b & cc) | (~b & d); g = i; }
        else if (i < 32) { f = (d & b) | (~d & cc); g = (5 * i + 1) & 15; }
        else if (i < 48) { f = b ^ cc ^ d; g = (3 * i + 5) & 15; }
        else { f = cc ^ (b | ~d); g = (7 * i) & 15; }
        uint32_t tmp = d; d = cc; cc = b;
        b = b + rotl32(a + f + Kmd5[i] + M[g], Rmd5[i]);
        a = tmp;
    }
    c.h[0] += a; c.h[1] += b; c.h[2] += cc; c.h[3] += d;
}
Bytes md5(const Bytes& in) {
    Md5C c; c.h[0] = 0x67452301; c.h[1] = 0xefcdab89; c.h[2] = 0x98badcfe; c.h[3] = 0x10325476;
    c.len = in.size(); c.bl = 0;
    size_t off = 0;
    while (off + 64 <= in.size()) { md5_block(c, in.data() + off); off += 64; }
    uint8_t tail[128]; size_t tl = in.size() - off;
    memcpy(tail, in.data() + off, tl);
    tail[tl++] = 0x80;
    size_t pad = (tl <= 56) ? (56 - tl) : (120 - tl);
    memset(tail + tl, 0, pad); tl += pad;
    uint64_t bits = c.len * 8;
    for (int i = 0; i < 8; ++i) tail[tl + i] = uint8_t(bits >> (8 * i));
    md5_block(c, tail); if (tl == 128) md5_block(c, tail + 64);
    Bytes out(16);
    for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) out[i * 4 + j] = uint8_t(c.h[i] >> (8 * j));
    return out;
}

// ---------------------------------------------------------------- SHA-1
struct Sha1C { uint32_t h[5]; uint64_t len; uint8_t buf[64]; size_t bl; };
static void sha1_block(Sha1C& c, const uint8_t* p) {
    uint32_t W[80];
    for (int i = 0; i < 16; ++i) W[i] = be32(p + i * 4);
    for (int i = 16; i < 80; ++i) W[i] = rotl32(W[i-3] ^ W[i-8] ^ W[i-14] ^ W[i-16], 1);
    uint32_t a=c.h[0],b=c.h[1],cc=c.h[2],d=c.h[3],e=c.h[4];
    for (int i = 0; i < 80; ++i) {
        uint32_t f, k;
        if (i < 20) { f = (b & cc) | (~b & d); k = 0x5A827999; }
        else if (i < 40) { f = b ^ cc ^ d; k = 0x6ED9EBA1; }
        else if (i < 60) { f = (b & cc) | (b & d) | (cc & d); k = 0x8F1BBCDC; }
        else { f = b ^ cc ^ d; k = 0xCA62C1D6; }
        uint32_t t = rotl32(a, 5) + f + e + k + W[i];
        e = d; d = cc; cc = rotl32(b, 30); b = a; a = t;
    }
    c.h[0]+=a; c.h[1]+=b; c.h[2]+=cc; c.h[3]+=d; c.h[4]+=e;
}
static Bytes sha_finish(void* ctx, bool sha256mode, const Bytes& in, size_t hwords) {
    // ortak doldurma; sha1: be64 uzunluk, sha256: be64
    uint8_t tail[128]; size_t tl = in.size() % 64;
    memcpy(tail, in.data() + (in.size() - tl), tl);
    tail[tl++] = 0x80;
    size_t pad = (tl <= 56) ? (56 - tl) : (120 - tl);
    memset(tail + tl, 0, pad); tl += pad;
    uint64_t bits = in.size() * 8;
    for (int i = 0; i < 8; ++i) tail[tl + 7 - i] = uint8_t(bits >> (8 * i));
    tl += 8;
    if (sha256mode) {
        Sha1C* c = (Sha1C*)ctx;
        for (size_t o = 0; o < tl; o += 64) sha1_block(*c, tail + o);
        Bytes out(hwords * 4);
        for (size_t i = 0; i < hwords; ++i) for (int j = 0; j < 4; ++j) out[i*4+j] = uint8_t(c->h[i] >> (24 - 8*j));
        return out;
    }
    return Bytes();
}
Bytes sha1(const Bytes& in) {
    Sha1C c; c.h[0]=0x67452301; c.h[1]=0xEFCDAB89; c.h[2]=0x98BADCFE; c.h[3]=0x10325476; c.h[4]=0xC3D2E1F0;
    size_t full = in.size() / 64;
    for (size_t i = 0; i < full; ++i) sha1_block(c, in.data() + i * 64);
    Bytes rest(in.end() - (in.size() - full * 64), in.end());
    // rest = kalan baytlar
    return sha_finish(&c, true, in, 5);
}

// ---------------------------------------------------------------- SHA-256
struct Sha256C { uint32_t h[8]; };
static const uint32_t K256[64] = {
0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
static void sha256_block(Sha256C& c, const uint8_t* p) {
    uint32_t W[64];
    for (int i = 0; i < 16; ++i) W[i] = be32(p + i * 4);
    for (int i = 16; i < 64; ++i) {
        uint32_t s0 = rotr32(W[i-15],7) ^ rotr32(W[i-15],18) ^ (W[i-15] >> 3);
        uint32_t s1 = rotr32(W[i-2],17) ^ rotr32(W[i-2],19) ^ (W[i-2] >> 10);
        W[i] = W[i-16] + s0 + W[i-7] + s1;
    }
    uint32_t a=c.h[0],b=c.h[1],cc=c.h[2],d=c.h[3],e=c.h[4],f=c.h[5],g=c.h[6],h=c.h[7];
    for (int i = 0; i < 64; ++i) {
        uint32_t S1 = rotr32(e,6) ^ rotr32(e,11) ^ rotr32(e,25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t t1 = h + S1 + ch + K256[i] + W[i];
        uint32_t S0 = rotr32(a,2) ^ rotr32(a,13) ^ rotr32(a,22);
        uint32_t mj = (a & b) ^ (a & cc) ^ (b & cc);
        uint32_t t2 = S0 + mj;
        h=g; g=f; f=e; e=d+t1; d=cc; cc=b; b=a; a=t1+t2;
    }
    c.h[0]+=a;c.h[1]+=b;c.h[2]+=cc;c.h[3]+=d;c.h[4]+=e;c.h[5]+=f;c.h[6]+=g;c.h[7]+=h;
}
Bytes sha256(const Bytes& in) {
    Sha256C c; c.h[0]=0x6a09e667;c.h[1]=0xbb67ae85;c.h[2]=0x3c6ef372;c.h[3]=0xa54ff53a;
    c.h[4]=0x510e527f;c.h[5]=0x9b05688c;c.h[6]=0x1f83d9ab;c.h[7]=0x5be0cd19;
    size_t full = in.size() / 64;
    for (size_t i = 0; i < full; ++i) sha256_block(c, in.data() + i * 64);
    uint8_t tail[128]; size_t tl = in.size() - full * 64;
    memcpy(tail, in.data() + full * 64, tl);
    tail[tl++] = 0x80;
    size_t pad = (tl <= 56) ? (56 - tl) : (120 - tl);
    memset(tail + tl, 0, pad); tl += pad;
    uint64_t bits = in.size() * 8;
    for (int i = 0; i < 8; ++i) tail[tl + 7 - i] = uint8_t(bits >> (8 * i));
    tl += 8;
    for (size_t o = 0; o < tl; o += 64) sha256_block(c, tail + o);
    Bytes out(32);
    for (int i = 0; i < 8; ++i) for (int j = 0; j < 4; ++j) out[i*4+j] = uint8_t(c.h[i] >> (24 - 8*j));
    return out;
}

// ---------------------------------------------------------------- HMAC / PBKDF2
static Bytes hmac_generic(bool sha1mode, const Bytes& key, const Bytes& msg, size_t blocksize, size_t outlen,
                          void (*init)(void*), void (*block)(void*, const uint8_t*), void (*finalout)(void*, const Bytes&, Bytes&)) {
    uint8_t k0[144]; memset(k0, 0, sizeof k0);
    if (key.size() <= blocksize) memcpy(k0, key.data(), key.size());
    else { void* c = malloc(200); init(c); Bytes h;
        // hash(key)
        Bytes kk = sha1mode ? sha1(key) : sha256(key);
        memcpy(k0, kk.data(), kk.size()); free(c); (void)block; (void)finalout; }
    uint8_t ipad[144], opad[144];
    for (size_t i = 0; i < blocksize; ++i) { ipad[i] = k0[i] ^ 0x36; opad[i] = k0[i] ^ 0x5c; }
    Bytes inner(ipad, ipad + blocksize); inner.insert(inner.end(), msg.begin(), msg.end());
    Bytes ih = sha1mode ? sha1(inner) : sha256(inner);
    Bytes outer(opad, opad + blocksize); outer.insert(outer.end(), ih.begin(), ih.end());
    Bytes oh = sha1mode ? sha1(outer) : sha256(outer);
    oh.resize(outlen);
    return oh;
}
Bytes hmac_sha1(const Bytes& key, const Bytes& msg) {
    return hmac_generic(true, key, msg, 64, 20, nullptr, nullptr, nullptr);
}
Bytes hmac_sha256(const Bytes& key, const Bytes& msg) {
    return hmac_generic(false, key, msg, 64, 32, nullptr, nullptr, nullptr);
}
Bytes pbkdf2_sha1(const Bytes& pwd, const Bytes& salt, uint32_t iters, size_t dkLen) {
    Bytes out; uint32_t block = 1;
    while (out.size() < dkLen) {
        Bytes s = salt; uint8_t b4[4] = { uint8_t(block>>24), uint8_t(block>>16), uint8_t(block>>8), uint8_t(block) };
        s.insert(s.end(), b4, b4 + 4);
        Bytes u = hmac_sha1(pwd, s); Bytes t = u;
        for (uint32_t i = 1; i < iters; ++i) {
            u = hmac_sha1(pwd, u);
            for (size_t j = 0; j < t.size(); ++j) t[j] ^= u[j];
        }
        out.insert(out.end(), t.begin(), t.end()); ++block;
    }
    out.resize(dkLen);
    return out;
}

// ---------------------------------------------------------------- AES
static const uint8_t SBOX[256] = {
0x63,0x7c,0x77,0x7b,0xf2,0x6b,0x6f,0xc5,0x30,0x01,0x67,0x2b,0xfe,0xd7,0xab,0x76,
0xca,0x82,0xc9,0x7d,0xfa,0x59,0x47,0xf0,0xad,0xd4,0xa2,0xaf,0x9c,0xa4,0x72,0xc0,
0xb7,0xfd,0x93,0x26,0x36,0x3f,0xf7,0xcc,0x34,0xa5,0xe5,0xf1,0x71,0xd8,0x31,0x15,
0x04,0xc7,0x23,0xc3,0x18,0x96,0x05,0x9a,0x07,0x12,0x80,0xe2,0xeb,0x27,0xb2,0x75,
0x09,0x83,0x2c,0x1a,0x1b,0x6e,0x5a,0xa0,0x52,0x3b,0xd6,0xb3,0x29,0xe3,0x2f,0x84,
0x53,0xd1,0x00,0xed,0x20,0xfc,0xb1,0x5b,0x6a,0xcb,0xbe,0x39,0x4a,0x4c,0x58,0xcf,
0xd0,0xef,0xaa,0xfb,0x43,0x4d,0x33,0x85,0x45,0xf9,0x02,0x7f,0x50,0x3c,0x9f,0xa8,
0x51,0xa3,0x40,0x8f,0x92,0x9d,0x38,0xf5,0xbc,0xb6,0xda,0x21,0x10,0xff,0xf3,0xd2,
0xcd,0x0c,0x13,0xec,0x5f,0x97,0x44,0x17,0xc4,0xa7,0x7e,0x3d,0x64,0x5d,0x19,0x73,
0x60,0x81,0x4f,0xdc,0x22,0x2a,0x90,0x88,0x46,0xee,0xb8,0x14,0xde,0x5e,0x0b,0xdb,
0xe0,0x32,0x3a,0x0a,0x49,0x06,0x24,0x5c,0xc2,0xd3,0xac,0x62,0x91,0x95,0xe4,0x79,
0xe7,0xc8,0x37,0x6d,0x8d,0xd5,0x4e,0xa9,0x6c,0x56,0xf4,0xea,0x65,0x7a,0xae,0x08,
0xba,0x78,0x25,0x2e,0x1c,0xa6,0xb4,0xc6,0xe8,0xdd,0x74,0x1f,0x4b,0xbd,0x8b,0x8a,
0x70,0x3e,0xb5,0x66,0x48,0x03,0xf6,0x0e,0x61,0x35,0x57,0xb9,0x86,0xc1,0x1d,0x9e,
0xe1,0xf8,0x98,0x11,0x69,0xd9,0x8e,0x94,0x9b,0x1e,0x87,0xe9,0xce,0x55,0x28,0xdf,
0x8c,0xa1,0x89,0x0d,0xbf,0xe6,0x42,0x68,0x41,0x99,0x2d,0x0f,0xb0,0x54,0xbb,0x16};
static uint8_t INV_SBOX[256]; static bool sbox_init = false;
static void init_inv_sbox() {
    if (sbox_init) return;
    for (int i = 0; i < 256; ++i) INV_SBOX[SBOX[i]] = uint8_t(i);
    sbox_init = true;
}
static uint8_t xt(uint8_t x) { uint16_t r = uint16_t(x << 1); return uint8_t((r & 0x100) ? (r ^ 0x11b) : r); }
static uint8_t gmul(uint8_t a, uint8_t b) {
    uint8_t p = 0;
    for (int i = 0; i < 8; ++i) { if (b & 1) p ^= a; b >>= 1; uint8_t hi = a & 0x80; a <<= 1; if (hi) a ^= 0x1b; }
    return p;
}
bool Aes::init(const Bytes& key) {
    init_inv_sbox();
    int Nk = int(key.size()) / 4; if (Nk != 4 && Nk != 6 && Nk != 8) return false;
    nr = Nk + 6;
    uint32_t* w = ek; // şifreleme anahtar zamanlaması (kelimeler BIG-endian: FIPS-197)
    for (int i = 0; i < Nk; ++i) w[i] = be32(key.data() + i * 4);
    uint32_t rcon = 1;
    for (int i = Nk; i < 4 * (nr + 1); ++i) {
        uint32_t t = w[i-1];
        if (i % Nk == 0) {
            t = (t << 8) | (t >> 24); // RotWord
            t = (uint32_t(SBOX[(t>>24)&0xFF])<<24)|(uint32_t(SBOX[(t>>16)&0xFF])<<16)|(uint32_t(SBOX[(t>>8)&0xFF])<<8)|SBOX[t&0xFF];
            t ^= uint32_t(rcon) << 24; rcon = xt(rcon);
        } else if (Nk > 6 && i % Nk == 4) {
            t = (uint32_t(SBOX[(t>>24)&0xFF])<<24)|(uint32_t(SBOX[(t>>16)&0xFF])<<16)|(uint32_t(SBOX[(t>>8)&0xFF])<<8)|SBOX[t&0xFF];
        }
        w[i] = w[i-Nk] ^ t;
    }
    // çözme anahtar zamanlaması: son tur anahtarları + InvMixColumns
    for (int i = 0; i <= nr; ++i)
        for (int j = 0; j < 4; ++j) rk[i*4+j] = ek[(nr-i)*4+j];
    for (int r = 1; r < nr; ++r)
        for (int j = 0; j < 4; ++j) {
            uint32_t wv = rk[r*4+j];
            uint8_t b[4] = { uint8_t(wv>>24), uint8_t(wv>>16), uint8_t(wv>>8), uint8_t(wv) };
            uint8_t o[4];
            o[0] = gmul(b[0],14) ^ gmul(b[1],11) ^ gmul(b[2],13) ^ gmul(b[3],9);
            o[1] = gmul(b[0],9)  ^ gmul(b[1],14) ^ gmul(b[2],11) ^ gmul(b[3],13);
            o[2] = gmul(b[0],13) ^ gmul(b[1],9)  ^ gmul(b[2],14) ^ gmul(b[3],11);
            o[3] = gmul(b[0],11) ^ gmul(b[1],13) ^ gmul(b[2],9)  ^ gmul(b[3],14);
            rk[r*4+j] = (uint32_t(o[0])<<24)|(uint32_t(o[1])<<16)|(uint32_t(o[2])<<8)|o[3];
        }
    return true;
}
static void aes_addrk(const uint32_t* w, uint8_t s[16]) {
    for (int j = 0; j < 4; ++j) {
        uint32_t t = w[j];
        s[4*j+0] ^= uint8_t(t>>24); s[4*j+1] ^= uint8_t(t>>16);
        s[4*j+2] ^= uint8_t(t>>8);  s[4*j+3] ^= uint8_t(t);
    }
}
// (AES durum düzeni: s[r + 4c], s[i] = in[i])
static void aes_subshift_rows(uint8_t s[16], bool inv) {
    uint8_t t[16]; memcpy(t, s, 16);
    for (int r = 0; r < 4; ++r) {
        int shift = inv ? (4 - r) % 4 : r % 4;   // şifreleme: satır r SOLA r; çözme: SAĞA r
        for (int c = 0; c < 4; ++c)
            s[r + 4 * c] = t[r + 4 * ((c + shift) % 4)];
    }
    for (int i = 0; i < 16; ++i) s[i] = inv ? INV_SBOX[s[i]] : SBOX[s[i]];
}
static void aes_mixcol(uint8_t s[16], bool inv) {
    for (int c = 0; c < 4; ++c) {
        uint8_t* p = s + 4 * c;
        uint8_t a0=p[0],a1=p[1],a2=p[2],a3=p[3];
        if (!inv) {
            p[0] = xt(a0) ^ a3 ^ a2 ^ xt(a1) ^ a1;
            p[1] = xt(a1) ^ a0 ^ a3 ^ xt(a2) ^ a2;
            p[2] = xt(a2) ^ a1 ^ a0 ^ xt(a3) ^ a3;
            p[3] = xt(a3) ^ a2 ^ a1 ^ xt(a0) ^ a0;
        } else {
            p[0] = gmul(a0,14)^gmul(a1,11)^gmul(a2,13)^gmul(a3,9);
            p[1] = gmul(a0,9) ^gmul(a1,14)^gmul(a2,11)^gmul(a3,13);
            p[2] = gmul(a0,13)^gmul(a1,9) ^gmul(a2,14)^gmul(a3,11);
            p[3] = gmul(a0,11)^gmul(a1,13)^gmul(a2,9) ^gmul(a3,14);
        }
    }
}
void Aes::encrypt_ecb(const uint8_t in[16], uint8_t out[16]) const {
    uint8_t s[16]; memcpy(s, in, 16);
    aes_addrk(ek, s);
    for (int r = 1; r < nr; ++r) { aes_subshift_rows(s, false); aes_mixcol(s, false); aes_addrk(ek + 4*r, s); }
    aes_subshift_rows(s, false);
    aes_addrk(ek + 4*nr, s);
    memcpy(out, s, 16);
}
void Aes::decrypt_ecb(const uint8_t in[16], uint8_t out[16]) const {
    uint8_t s[16]; memcpy(s, in, 16);
    aes_addrk(rk, s);
    for (int r = 1; r < nr; ++r) { aes_subshift_rows(s, true); aes_mixcol(s, true); aes_addrk(rk + 4*r, s); }
    aes_subshift_rows(s, true);
    aes_addrk(rk + 4*nr, s);
    memcpy(out, s, 16);
}
Bytes Aes::decrypt_cbc(const Bytes& ct, const uint8_t iv[16]) const {
    Bytes out; out.reserve(ct.size());
    uint8_t prev[16]; memcpy(prev, iv, 16);
    for (size_t o = 0; o + 16 <= ct.size(); o += 16) {
        uint8_t dec[16]; decrypt_ecb(ct.data() + o, dec);
        for (int i = 0; i < 16; ++i) dec[i] ^= prev[i];
        out.insert(out.end(), dec, dec + 16);
        memcpy(prev, ct.data() + o, 16);
    }
    return out;
}
static void ctr_inc(uint8_t c[16]) {
    for (int i = 15; i >= 0; --i) { if (++c[i]) break; }
}
Bytes Aes::decrypt_ctr_from(const Bytes& ct, const uint8_t counter0[16]) const {
    Bytes out; out.reserve(ct.size());
    uint8_t ctr[16]; memcpy(ctr, counter0, 16);
    uint8_t ks[16];
    for (size_t o = 0; o < ct.size(); o += 16) {
        encrypt_ecb(ctr, ks);
        size_t n = std::min(size_t(16), ct.size() - o);
        for (size_t i = 0; i < n; ++i) out.push_back(ct[o+i] ^ ks[i]);
        ctr_inc(ctr);
    }
    return out;
}
Bytes Aes::decrypt_ctr(const Bytes& ct, const uint8_t nonce[16]) const {
    return decrypt_ctr_from(ct, nonce);
}

// ---------------------------------------------------------------- RC4
void Rc4::init(const Bytes& key) {
    for (int i = 0; i < 256; ++i) S[i] = uint8_t(i);
    int j = 0;
    for (int i = 0; i < 256; ++i) {
        j = (j + S[i] + key[i % key.size()]) & 0xFF;
        uint8_t t = S[i]; S[i] = S[j]; S[j] = t;
    }
    i = j = 0;
}
void Rc4::stream(uint8_t* d, size_t n) {
    for (size_t k = 0; k < n; ++k) {
        i = (i + 1) & 0xFF; j = (j + S[i]) & 0xFF;
        uint8_t t = S[i]; S[i] = S[j]; S[j] = t;
        d[k] ^= S[(S[i] + S[j]) & 0xFF];
    }
}
Bytes Rc4::crypt(const Bytes& in) { Bytes out = in; stream(out.data(), out.size()); return out; }

// ---------------------------------------------------------------- XTEA (Steamless)
void xtea_decrypt_pair(uint32_t& v0, uint32_t& v1, const uint32_t k[4]) {
    uint32_t delta = 0x9E3779B9;
    uint32_t sum = delta * 32;
    for (int i = 0; i < 32; ++i) {
        v1 -= ((v0 << 4 ^ v0 >> 5) + v0) ^ (sum + k[(sum >> 11) & 3]);
        sum -= delta;
        v0 -= ((v1 << 4 ^ v1 >> 5) + v1) ^ (sum + k[sum & 3]);
    }
}
Bytes steam_xtea_cbc(const Bytes& ct, const uint32_t k[4]) {
    // pass1: v1=v2=0x5555.. tohum; sonra zincirli (kaynak: atom0s/Steamless DRMPDecrypt)
    Bytes out; out.reserve(ct.size());
    uint32_t pv1 = 0x55555555, pv2 = 0x55555555;
    for (size_t o = 0; o + 8 <= ct.size(); o += 8) {
        uint32_t d1 = le32(ct.data() + o), d2 = le32(ct.data() + o + 4);
        uint32_t v0 = d1, v1 = d2;
        xtea_decrypt_pair(v0, v1, k);
        uint32_t p1 = v0 ^ pv1, p2 = v1 ^ pv2;
        pv1 = d1; pv2 = d2;
        uint8_t b[8];
        b[0]=p1&0xFF;b[1]=(p1>>8)&0xFF;b[2]=(p1>>16)&0xFF;b[3]=(p1>>24)&0xFF;
        b[4]=p2&0xFF;b[5]=(p2>>8)&0xFF;b[6]=(p2>>16)&0xFF;b[7]=(p2>>24)&0xFF;
        out.insert(out.end(), b, b + 8);
    }
    return out;
}

// ---------------------------------------------------------------- SteamXor
Bytes steam_xor(const Bytes& ct, uint32_t key0) {
    Bytes out = ct;
    uint32_t key = key0;
    for (size_t o = 0; o + 4 <= out.size(); o += 4) {
        uint32_t c = le32(out.data() + o);
        uint32_t p = c ^ key;
        key = c;
        out[o]=p&0xFF; out[o+1]=(p>>8)&0xFF; out[o+2]=(p>>16)&0xFF; out[o+3]=(p>>24)&0xFF;
    }
    return out;
}

// ---------------------------------------------------------------- MT19937 (AutoIt EA05) — nazywam/AutoIt-Ripper mt.py birebir (özel temper >>1)
void MtAutoIt::srand(uint32_t s) {
    mt[0] = s;
    for (int i = 1; i < 624; ++i) mt[i] = (uint32_t(i) + 0x6C078965u * (mt[i-1] ^ (mt[i-1] >> 30)));
    idx = 0;
}
void MtAutoIt::temper_next() {
    if (idx % 624 == 0) {
        for (int k = 0; k < 227; ++k) {
            uint32_t nv = mt[k + 397];
            nv ^= (mt[k] ^ ((mt[k+1] ^ mt[k]) & 0x7FFFFFFEu)) >> 1;
            if (mt[k+1] & 1) nv ^= 0x9908B0DFu;
            mt[k] = nv;
        }
        for (int k = 0; k < 396; ++k) {
            uint32_t nv = mt[k];
            nv ^= (mt[k+227] ^ ((mt[k+228] ^ mt[k+227]) & 0x7FFFFFFEu)) >> 1;
            if (mt[k+228] & 1) nv ^= 0x9908B0DFu;
            mt[227 + k] = nv;
        }
        uint32_t nv = mt[396];
        nv ^= (mt[623] ^ ((mt[0] ^ mt[623]) & 0x7FFFFFFEu)) >> 1;
        if (mt[0] & 1) nv ^= 0x9908B0DFu;
        mt[623] = nv;
    }
    uint32_t r = mt[idx % 624];
    r = ((((r >> 11) ^ r) & 0xFF3A58ADu) << 7) ^ (r >> 11) ^ r;
    r = (((r & 0xFFFFDF8Cu) << 15) ^ r ^ ((((r & 0xFFFFDF8Cu) << 15) ^ r) >> 18)) >> 1;
    ++idx;
    last = r & 0xFF;
}
uint8_t MtAutoIt::next_byte() { temper_next(); return last; }
uint32_t MtAutoIt::next32() { temper_next(); return last; }
uint32_t MtAutoIt::next_autoit() { return next32(); }

// ---------------------------------------------------------------- RANROT-B / LAME (AutoIt EA06) — lame.py birebir
void RanrotB::srand(uint32_t seed) {
    for (int k = 0; k < 17; ++k) {
        seed = uint32_t(1u - seed * 0x53A9B4FBu);
        X[k] = seed;
    }
    j = 0; k = 10;              // c0=0, c1=10
    for (int w = 0; w < 9; ++w) next();
}
uint32_t RanrotB::next() {
    uint32_t rolled = rotl32(X[j], 9) + rotl32(X[k], 13);
    X[j] = rolled;
    j = (j == 0) ? 16 : j - 1;
    k = (k == 0) ? 16 : k - 1;
    // çift dönüşümü: low=(rolled<<20), high=(rolled>>12)|0x3FF00000; d-1.0
    uint64_t low  = (uint64_t(rolled) << 20) & 0xFFFFFFFFull;
    uint64_t high = ((rolled >> 12) | 0x3FF00000u) & 0xFFFFFFFFull;
    uint64_t bits = low | (high << 32);
    double d; memcpy(&d, &bits, 8);
    frac = d - 1.0;
    return rolled;
}
uint8_t RanrotB::next_byte() {
    next();                                 // 1. fpusht atılır
    double f = frac; next();                // get_n_next: 2. fpusht kullanılır
    return uint8_t(int(frac * 256.0));
}

}} // namespace
