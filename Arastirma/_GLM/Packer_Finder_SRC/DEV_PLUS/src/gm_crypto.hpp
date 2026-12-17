// ============================================================================
// gm_crypto.hpp — GOD MOD SSS TIER kripto çekirdeği (sıfır bağımlılık)
// Kaynak disiplini: 796-depo denetimi (A-H kümeleri) — her sabit repo kanıtlı:
//   AES/CTR-init2+MD5 anahtar  : Lil-House/Pyarmor-Static-Unpack-1shot
//   AES-256-CBC+XTEA           : atom0s/Steamless
//   PBKDF2-HMAC-SHA1 "saltiest": KillWxapkg/BlackTrace/pc_wxapkg_decrypt
//   RC4                        : JS obfuscator.io (synchrony/ben-sb) + crack_dexhelper
//   MT19937/RANROT-B           : fossabot/myAut2Exe (autoit_ripper)
//   adler32/SHA1               : hluwa/frida-dexdump + eBPFDexDumper fix_dex.go
// ============================================================================
#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

namespace thanos { namespace gmc {

using Bytes = std::vector<uint8_t>;

// ---- özetler ----
uint32_t crc32(const uint8_t* d, size_t n, uint32_t seed = 0);
uint32_t adler32(const uint8_t* d, size_t n, uint32_t seed = 1);
Bytes md5(const Bytes& in);
Bytes sha1(const Bytes& in);
Bytes sha256(const Bytes& in);
std::string hex(const Bytes& b);

// ---- HMAC / PBKDF2 ----
Bytes hmac_sha1(const Bytes& key, const Bytes& msg);
Bytes hmac_sha256(const Bytes& key, const Bytes& msg);
// PBKDF2-HMAC-SHA1 (wxapkg: iter=1000, dkLen=32)
Bytes pbkdf2_sha1(const Bytes& pwd, const Bytes& salt, uint32_t iters, size_t dkLen);

// ---- AES (128/256; ECB/CBC/CTR çözme + ECB şifreleme) ----
struct Aes {
    uint32_t rk[64]; int nr = 0; // key schedule (decrypt keys)
    uint32_t ek[64];             // encrypt keys
    bool init(const Bytes& key);               // 16/24/32 bayt
    void decrypt_ecb(const uint8_t in[16], uint8_t out[16]) const;
    void encrypt_ecb(const uint8_t in[16], uint8_t out[16]) const;
    Bytes decrypt_cbc(const Bytes& ct, const uint8_t iv[16]) const;   // tam bloklar
    Bytes decrypt_ctr(const Bytes& ct, const uint8_t nonce[16]) const;// sayaç=nonce||be64; başlangıç değeri çağırıcı ayarlar
    // CTR, ilk sayaç değeri başlatılabilir (PyArmor: nonce(12B)||be32(2))
    Bytes decrypt_ctr_from(const Bytes& ct, const uint8_t counter0[16]) const;
};

// ---- RC4 ----
struct Rc4 { uint8_t S[256]; int i = 0, j = 0;
    void init(const Bytes& key);
    void stream(uint8_t* d, size_t n);          // XOR keystream (in-place)
    Bytes crypt(const Bytes& in); };

// ---- XTEA (Steamless: 32 tur, delta 0x9E3779B9, CBC zincirli) ----
void xtea_decrypt_pair(uint32_t& v0, uint32_t& v1, const uint32_t k[4]);
// Steam DRM SteamDRMP.dll şifre çözücü: pass1 tohum 0x55555555, CBC-zincirli
Bytes steam_xtea_cbc(const Bytes& ct, const uint32_t k[4]);

// ---- SteamXor (Steamless: key=ilk u32; plain=c^key; key=c — zincirli) ----
Bytes steam_xor(const Bytes& ct, uint32_t key0);

// ---- MT19937 (AutoIt EA05 — son >>1 temper, bayt = rnd&0xFF) ----
struct MtAutoIt {
    uint32_t mt[624]; int idx = 0; uint8_t last = 0;
    void srand(uint32_t s);
    void temper_next();          // autoit_ripper mt.py birebir (özel temper, >>1)
    uint32_t next32();
    uint8_t next_byte();
    uint32_t next_autoit();
};

// ---- RANROT-B (AutoIt EA06 — 17 kelime tampon, rotl9+rotl13) ----
struct RanrotB {
    uint32_t X[17]; int j = 0, k = 10; double frac = 0; // c0=0, c1=10 (lame.py)
    void srand(uint32_t seed);
    uint32_t next();             // fpusht: rolled değeri
    uint8_t next_byte();         // lame.py get_n_next: bayt başına 2 fpusht
};

// ---- yardımcılar ----
inline uint32_t rotl32(uint32_t v, int s) { return (v << s) | (v >> (32 - s)); }
inline uint32_t rotr32(uint32_t v, int s) { return (v >> s) | (v << (32 - s)); }
inline uint8_t  rotl8(uint8_t v, int s)  { return (uint8_t)((v << s) | (v >> (8 - s))); }
inline uint8_t  rotr8(uint8_t v, int s)  { return (uint8_t)((v >> s) | (v << (8 - s))); }
inline uint64_t le64(const uint8_t* p) { uint64_t v=0; for(int i=7;i>=0;--i) v=(v<<8)|p[i]; return v; }
inline uint32_t be32(const uint8_t* p) { return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3]; }
inline uint32_t le32(const uint8_t* p) { return p[0]|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24); }
inline uint16_t le16(const uint8_t* p) { return uint16_t(p[0]|(p[1]<<8)); }
inline uint16_t be16(const uint8_t* p) { return uint16_t((p[0]<<8)|p[1]); }

}} // namespace
