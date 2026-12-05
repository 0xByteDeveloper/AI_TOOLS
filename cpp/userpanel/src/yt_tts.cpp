// yt_tts.cpp — v1.5.1: SUNUCU TARAFI TTS + ÇEVİRİ VEKİLİ
//
// NEDEN SUNUCU TARAFI?
//   · Edge Nöral (Azure sinir sesleri) tarayıcıdan DOĞRUDAN WebSocket ile
//     çağrılamıyor: tarayıcı Origin başlığını sahtelemez, Microsoft Edge'in
//     "Yüksek Sesle Oku" ucu chrome-extension://... Origin'i ister →
//     tarayıcıda "Edge servisine bağlanılamadı (bağlantı/Origin engeli)"
//     hatası. Sunucu bunu serbestçe yazar → kalite aynen, hata biter.
//   · Google klasik TTS (translate.google.com/translate_tts, client=tw-ob):
//     her makinede Türkçe dahil 40+ dil konuşur — kullanıcı Windows'una TR
//     ses paketi kurmak zorunda kalmaz.
//   · Google gtx çeviri vekili: YouTube timedtext?tlang= 429 oranı sınırlar;
//     translate.googleapis.com gtx (anahtar YOK, ücretsiz) vekil olarak.
//
// Uçlar (main.cpp):
//   POST /api/tts       {engine:"edge"|"google", text, voice, lang, proxy}
//                        → {ok, audio(base64 mp3), bytes, ms} | {ok:false, error}
//   POST /api/translate {text, source, target, proxy}
//                        → {ok, text, via} | {ok:false, error}
#include "panel_core.hpp"

#include <openssl/rand.h>
#include <openssl/sha.h>

#include <chrono>
#include <mutex>
#include <unordered_map>

/* v1.5.1: MinGW'de timegm yok (POSIX) — Windows'un _mkgmtime'sine eşle */
#ifdef _WIN32
#define timegm(tm) _mkgmtime(tm)
#endif

namespace ytp {

namespace {

// ---------------------------------------------------------------- yardımcılar
std::string nowIsoZ() {
    char buf[40];
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    std::strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%S", &tm);
    return std::string(buf) + ".000000Z";
}

// JS tarzı zaman damgası — Edge ucu BUNU ister:
// "Sat Dec 05 2026 20:35:13 GMT+0000 (Coordinated Universal Time)"
std::string jsTimestamp(std::time_t t) {
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[80];
    std::strftime(buf, sizeof buf, "%a %b %d %Y %H:%M:%S GMT+0000 (Coordinated Universal Time)", &tm);
    return buf;
}

// ==================================================================
// Sec-MS-GEC v2 DRM — edge-tts 7.x "drm.py" birebir C++ portu.
// Microsoft 2026'da v1 düz SHA-256'yı kaldırdı (403); v2 biçimi:
//   "<CS64 16 hex>-<tuzlanmış SHA-256 64 hex>"
// Tuzlanmış SHA-256: standart IV yerine ilk 7 bayttan türetilmiş IV +
// değiştirilmiş tur sabitleri; CS64: SHA-256 özetinden türeyen özel sözde-
// özet. Kırma değil — protokol tanımı.
// ==================================================================
namespace gecv2 {

constexpr uint32_t U32 = 0xFFFFFFFFu;

constexpr uint32_t INIT[8] = {
    0x6A09E667u, 0xBB67AE85u, 0x3C6EF372u, 0xA54FF53Au,
    0x510E527Fu, 0x9B05688Cu, 0x1F83D9ABu, 0x5BE0CD19u };
constexpr uint32_t STATE[8] = {
    0xFD9FBEA2u, 0x91243CE7u, 0xBE499094u, 0xCD2E1E0Au,
    0x6C006F49u, 0x04BD35ABu, 0xFEB0A7E4u, 0x03EFFBD2u };
constexpr uint32_t SCHED[14] = {
    0xEB24BF9Eu, 0x1558691Fu, 0xA0C09EE2u, 0x0CFA32BAu, 0xA622EE8Cu, 0xD1DD9491u,
    0xC0DD25A0u, 0xF9E70AB6u, 0xF0C31573u, 0x7058CE4Eu, 0x7188E606u, 0x00E5AB33u,
    0xD258B060u, 0x72766564u };
constexpr uint32_t ROUND[64] = {
    0x428A2F98u, 0x71374491u, 0xB5C0FBCFu, 0xE9B5DBA5u, 0x3956C25Bu, 0x59F111F1u,
    0x923F82A4u, 0xAB1C5ED5u, 0xD807AA98u, 0x12835B01u, 0x243185BEu, 0x550C7DC3u,
    0x72BE5D74u, 0x80DEB1FEu, 0x9BDC06A7u, 0xC19BF174u, 0xE49B69C1u, 0xEFBE4786u,
    0x0FC19DC6u, 0x240CA1CCu, 0x2DE92C6Fu, 0x4A7484AAu, 0x5CB0A9DCu, 0x76F988DAu,
    0x983E5152u, 0xA831C66Du, 0xB00327C8u, 0xBF597FC7u, 0xC6E00BF3u, 0xD5A79147u,
    0x06CA6351u, 0x14292967u, 0x27B70A85u, 0x2E1B2138u, 0x4D2C6DFCu, 0x53380D13u,
    0x650A7354u, 0x766A0ABBu, 0x81C2C92Eu, 0x92722C85u, 0xA2BFE8A1u, 0xA81A664Bu,
    0xC24B8B70u, 0xC76C51A3u, 0xD192E819u, 0xD6990624u, 0xF40E3585u, 0x106AA070u,
    0x19A4C116u, 0x1E376C08u, 0x2748774Cu, 0x34B0BCB5u, 0x391C0CB3u, 0x4ED8AA4Au,
    0x5B9CCA4Fu, 0x682E6FF3u, 0x748F82EEu, 0x78A5636Fu, 0x84C87814u, 0x8CC70208u,
    0x90BEFFFAu, 0xA4506CEBu, 0xBEF9A3F7u, 0xC67178F2u };
constexpr uint32_t ADJUST = 0xC9DC06A7u;
constexpr uint32_t SIG0_ADJ = 0x059C0B80u;
constexpr uint32_t SIG1_ADJ = 0x000B92C0u;

struct Coef { uint32_t c, o; };
constexpr Coef CS64_COEFF[14] = {
    {0xE82E91B1u, 0xB32700D0u}, {0x44DE24C6u, 0x88DFF51Du}, {0x3BEB65BCu, 0x29514038u},
    {0xC89C5933u, 0xB328CBDFu}, {0x8D1EC211u, 0xD405B4D5u}, {0x314EF5D5u, 0x26E55F3Cu},
    {0xE92491B1u, 0x607801C6u}, {0xF0A5B9D5u, 0x82B2C1FBu}, {0x06064CF3u, 0xFA51A3DAu},
    {0xDA79FA60u, 0x207CC464u}, {0xBED20560u, 0x3C3C74F3u}, {0x89F9C9F8u, 0xD2D14B61u},
    {0x35FA38C6u, 0xBB04A2C1u}, {0xCB49E3C6u, 0xC5626167u} };
constexpr uint32_t CS64_FACTOR = 0x82893933u;
constexpr uint32_t CS64_ADJ0 = 0xF2F90B1Au;
constexpr uint32_t CS64_ADJ1 = 0x0B1A0000u;

inline uint32_t rol16(uint32_t v) { return (v << 16) | (v >> 16); }
inline uint64_t s0_64(uint32_t v) {   // (v>>7)^(v<<25)^(v>>18)^(v<<14)^(v>>3) tam genişlik
    return (uint64_t)(v >> 7) ^ ((uint64_t)v << 25) ^ (uint64_t)(v >> 18) ^
           ((uint64_t)v << 14) ^ (uint64_t)(v >> 3);
}
inline uint32_t sigma0(uint32_t v) { return (uint32_t)(s0_64(v) & U32); }
inline uint64_t s1_64(uint32_t v) {
    return ((uint64_t)v >> 17) ^ ((uint64_t)v << 15) ^ (uint64_t)(v >> 19) ^
           ((uint64_t)v << 13) ^ (uint64_t)(v >> 10);
}
inline uint32_t sigma1(uint32_t v) { return (uint32_t)(s1_64(v) & U32); }

// 64 turluk (ya da first_round'dan itibaren) sıkıştırma işlevi —
// Python'daki 64-bit genişlikteki XOR hilesiyle birebir aynı değerleri üretir.
// useBlock: yalnız _sha256_init çağrısında (firstRound=14) tur 14'te ADJUST
// sabiti kullanılır; tam özette standart ROUND[14] geçerli.
void rounds(const uint32_t st[8], const std::vector<uint32_t>& words,
            int firstRound, bool useBlock, uint32_t out[8]) {
    auto K = [&](int i) { return (useBlock && i == 14) ? ADJUST : ROUND[i]; };
    uint32_t a = st[0], b = st[1], c = st[2], d = st[3];
    uint32_t e = st[4], f = st[5], g = st[6], h = st[7];
    int aligned = std::min(64, ((firstRound + 7) / 8) * 8);
    for (int i = firstRound; i < aligned; i++) {
        uint64_t rotE = (uint64_t)e * 0x100000001ull;
        uint64_t rotA = (uint64_t)a * 0x100000001ull;
        uint64_t t1 = (uint64_t)h + ((rotE >> 6) ^ (rotE >> 11) ^ (rotE >> 25)) +
                      (g ^ (e & (f ^ g))) + K(i) + words[i];
        uint64_t t2 = ((rotA >> 2) ^ (rotA >> 13) ^ (rotA >> 22)) +
                      ((uint64_t)(a & b) | (c & (a | b)));
        uint32_t nt1 = (uint32_t)(t1 & U32);
        uint32_t nt2 = (uint32_t)(t2 & U32);
        uint32_t nd = d + nt1;
        uint32_t na = nt1 + nt2;
        h = g; g = f; f = e; e = nd; d = c; c = b; b = a; a = na;
    }
    for (int i = aligned; i < 64; i += 8) {
        // Python'un 8'li kayıt-döndürme bloklarının birebir açılımı:
        // (d,h), (c,g), (b,f), (a,e), (h,d), (g,c), (f,b), (e,a) çiftleri
        uint32_t r[8] = {a, b, c, d, e, f, g, h};
        auto step = [&](int idx, int E, int A, int D, int H,
                        int F, int G, int B, int C) {
            uint64_t rotE = (uint64_t)r[E] * 0x100000001ull;
            uint64_t rotA = (uint64_t)r[A] * 0x100000001ull;
            uint64_t t1 = (uint64_t)r[H] + ((rotE >> 6) ^ (rotE >> 11) ^ (rotE >> 25)) +
                          (r[G] ^ (r[E] & (r[F] ^ r[G]))) + K(idx) + words[idx];
            uint64_t t2 = ((rotA >> 2) ^ (rotA >> 13) ^ (rotA >> 22)) +
                          ((uint64_t)(r[A] & r[B]) | (r[C] & (r[A] | r[B])));
            r[D] += (uint32_t)(t1 & U32);
            r[H] = (uint32_t)((t1 + t2) & U32);
        };
        // Blok 1: d += t1; h = t1+t2  (e,a,h,g,f,e,d,h)
        step(i,     4, 0, 3, 7, 5, 6, 1, 2);
        step(i + 1, 3, 7, 2, 6, 4, 5, 0, 1);
        step(i + 2, 2, 6, 1, 5, 3, 4, 7, 0);
        step(i + 3, 1, 5, 0, 4, 2, 3, 6, 7);
        step(i + 4, 0, 4, 7, 3, 1, 2, 5, 6);
        step(i + 5, 7, 3, 6, 2, 0, 1, 4, 5);
        step(i + 6, 6, 2, 5, 1, 7, 0, 3, 4);
        step(i + 7, 5, 1, 4, 0, 6, 7, 2, 3);
        a = r[0]; b = r[1]; c = r[2]; d = r[3]; e = r[4]; f = r[5]; g = r[6]; h = r[7];
    }
    out[0] = a; out[1] = b; out[2] = c; out[3] = d;
    out[4] = e; out[5] = f; out[6] = g; out[7] = h;
}

void expandSchedule(std::vector<uint32_t>& words, size_t firstWord) {
    for (size_t i = firstWord; i < 64; i++) {
        uint32_t x = words[i - 2], y = words[i - 15];
        uint32_t s1 = (uint32_t)(s1_64(x) & U32);
        uint32_t s0 = (uint32_t)(s0_64(y) & U32);
        words.push_back((uint32_t)(((uint64_t)s1 + words[i - 7] + s0 + words[i - 16]) & U32));
    }
}

// ilk 7 bayt (tuz) ile başlangıç durumu
void sha256Init7(const unsigned char* salt, uint32_t out[8]) {
    std::vector<uint32_t> words;
    words.reserve(64);
    for (int i = 0; i < 14; i++) words.push_back(0);
    words.push_back(((uint32_t)salt[0] << 16) | ((uint32_t)salt[1] << 8) | salt[2]);
    words.push_back(((uint32_t)salt[3] << 24) | ((uint32_t)salt[4] << 16) |
                    ((uint32_t)salt[5] << 8) | salt[6]);
    for (int i = 16; i < 30; i++) {
        uint64_t value = SCHED[i - 16];
        if (i - 2 >= 14) {
            uint32_t s1 = sigma1(words[i - 2]);
            if (i == 16) s1 ^= SIG1_ADJ;
            value += s1;
        }
        if (i - 7 >= 14) value += words[i - 7];
        if (i - 15 >= 14) {
            uint32_t s0 = sigma0(words[i - 15]);
            if (i == 29) s0 ^= SIG0_ADJ;
            value += s0;
        }
        words.push_back((uint32_t)(value & U32));
    }
    {
        uint64_t v = (uint64_t)sigma1(words[28]) + words[23] + sigma0(words[15]) +
                     words[14] + ADJUST + (uint64_t)U32 + 1 - ROUND[14];
        words.push_back((uint32_t)(v & U32));
    }
    expandSchedule(words, 31);
    uint32_t work[8];
    rounds(STATE, words, 14, true, work);
    for (int i = 0; i < 8; i++) out[i] = (INIT[i] + work[i]) & U32;
}

// tuzlanmış SHA-256 (tek/çok blok)
void sha256DigestSalted(const std::string& data, unsigned char out[32]) {
    uint32_t state[8];
    sha256Init7((const unsigned char*)data.data(), state);
    size_t length = 57 + data.size();
    std::string padded = data.substr(7);
    padded += (char)0x80;
    size_t zeros = ((55 - (long long)length) % 64 + 64) % 64;
    padded.append(zeros, '\0');
    uint64_t bits = (uint64_t)length * 8;
    for (int i = 7; i >= 0; i--) padded += (char)((bits >> (i * 8)) & 255);
    for (size_t off = 0; off < padded.size(); off += 64) {
        std::vector<uint32_t> words;
        words.reserve(64);
        for (int i = 0; i < 16; i++) {
            uint32_t w = 0;
            for (int b = 0; b < 4; b++) w = (w << 8) | (unsigned char)padded[off + i * 4 + b];
            words.push_back(w);
        }
        expandSchedule(words, 16);
        uint32_t work[8];
        rounds(state, words, 0, false, work);
        for (int i = 0; i < 8; i++) state[i] = (state[i] + work[i]) & U32;
    }
    for (int i = 0; i < 8; i++) {
        out[i * 4] = (unsigned char)(state[i] >> 24);
        out[i * 4 + 1] = (unsigned char)(state[i] >> 16);
        out[i * 4 + 2] = (unsigned char)(state[i] >> 8);
        out[i * 4 + 3] = (unsigned char)state[i];
    }
}

std::vector<uint32_t> wordsLe4Even(const std::string& data) {
    std::string padded = data;
    size_t need = (4 - (data.size() % 4)) % 4;
    padded.append(need, '\0');
    if (padded.empty()) return {};
    std::vector<uint32_t> words;
    for (size_t i = 0; i + 4 <= padded.size(); i += 4)
        words.push_back((unsigned char)padded[i] | ((unsigned char)padded[i + 1] << 8) |
                        ((unsigned char)padded[i + 2] << 16) | ((unsigned char)padded[i + 3] << 24));
    if (words.size() % 2) words.push_back(0);
    return words;
}

void cs64Digest(const std::string& data, const unsigned char digest[32], uint32_t out[2]) {
    uint32_t keyA = digest[0] | (digest[1] << 8) | (digest[2] << 16) | ((uint32_t)digest[3] << 24);
    uint32_t keyB = digest[4] | (digest[5] << 8) | (digest[6] << 16) | ((uint32_t)digest[7] << 24);
    keyA |= 1; keyB |= 1;
    uint32_t factors[2] = { (uint32_t)((uint64_t)keyA * CS64_FACTOR & U32),
                            (uint32_t)((uint64_t)keyB * CS64_FACTOR & U32) };
    std::vector<uint32_t> terms, offsets;
    for (int i = 0; i < 14; i++) {
        terms.push_back((uint32_t)((uint64_t)CS64_COEFF[i].c * factors[i % 2] & U32));
        offsets.push_back(CS64_COEFF[i].o);
    }
    std::vector<uint32_t> wd = wordsLe4Even(std::string("\0", 1) + data);
    for (size_t i = 0; i < wd.size(); i++) {
        uint64_t term = (uint64_t)wd[i] * (i % 2 == 0 ? keyA : keyB);
        uint64_t offset = (uint64_t)rol16(wd[i]) * (i % 2 == 0 ? 0xEF0569FBu : 0xC31713DBu);
        if (i == 0) {
            term += (uint64_t)CS64_ADJ0 * factors[0];
            offset += CS64_ADJ1;
        }
        terms.push_back((uint32_t)(term & U32));
        offsets.push_back((uint32_t)(offset & U32));
    }
    uint64_t swapAcc = 0, swapLast = 0, state = 0, acc = 0;
    for (size_t i = 0; i + 1 < terms.size(); i += 2) {
        uint32_t x = terms[i], y = terms[i + 1];
        uint32_t t = rol16((uint32_t)(((uint64_t)offsets[i] + x) & U32));
        uint32_t q = (uint32_t)((uint64_t)t * 0x76F50F34u & U32);
        swapAcc += (uint64_t)(((uint64_t)rol16(q) * 0xC3EFEA97u + q) & U32);
        t = rol16((uint32_t)(((uint64_t)offsets[i + 1] + y) & U32));
        q = (uint32_t)((uint64_t)t * 0x1881CE3Cu & U32);
        swapLast = (uint64_t)(((uint64_t)rol16(q) * 0x35BD1EC9u + q) & U32);
        swapAcc = (swapAcc + swapLast) & U32;

        state = (state * keyA + x) & U32;
        state = ((uint64_t)rol16((uint32_t)state) * 0xCF98B111u) & U32;
        state = ((uint64_t)rol16((uint32_t)state) * 0x87085B9Fu) & U32;
        state = ((uint64_t)rol16((uint32_t)state) * 0x12CEB96Du) & U32;
        state = ((uint64_t)rol16((uint32_t)state) * 0x257E1D83u) & U32;
        acc += state;
        uint64_t t2 = (state * keyB + y) & U32;
        t2 = ((uint64_t)rol16((uint32_t)t2) * 0xA27416F5u) & U32;
        t2 = ((uint64_t)rol16((uint32_t)t2) * 0xD38396FFu) & U32;
        // Python: _rol16((_rol16(t) * 0x7C932B89) & mask) * 0xBFA49F69 →
        // önce rol16, sonra çarpım; tekrar rol16, tekrar çarpım
        uint32_t r1 = (uint32_t)(((uint64_t)rol16((uint32_t)t2) * 0x7C932B89u) & U32);
        state = ((uint64_t)rol16(r1) * 0xBFA49F69u) & U32;
        acc = (acc + state) & U32;
    }
    out[0] = (uint32_t)(swapLast ^ state);
    out[1] = (uint32_t)(swapAcc ^ acc);
}

// v2 GEC üret. skewSec: sistem saati sapması (403 Date düzeltmesinden)
std::string generate(const std::string& token, double unixSec) {
    double ticks = unixSec + 11644473600.0;
    ticks -= std::fmod(ticks, 300.0);
    ticks *= 1e7;
    char ts[64];
    std::snprintf(ts, sizeof ts, "%.0f", ticks);
    std::string toHash = std::string(ts) + token;
    unsigned char dg[32];
    sha256DigestSalted(toHash, dg);
    uint32_t cs[2];
    cs64Digest(toHash, dg, cs);
    static const char* H = "0123456789ABCDEF";
    auto hex = [](const unsigned char* p, size_t n) {
        std::string s;
        for (size_t i = 0; i < n; i++) { s += H[p[i] >> 4]; s += H[p[i] & 15]; }
        return s;
    };
    unsigned char c8[8] = { (unsigned char)(cs[0] & 255), (unsigned char)((cs[0] >> 8) & 255),
                            (unsigned char)((cs[0] >> 16) & 255), (unsigned char)((cs[0] >> 24) & 255),
                            (unsigned char)(cs[1] & 255), (unsigned char)((cs[1] >> 8) & 255),
                            (unsigned char)((cs[1] >> 16) & 255), (unsigned char)((cs[1] >> 24) & 255) };
    return hex(c8, 8) + "-" + hex(dg, 32);
}

}  // namespace gecv2

std::string sha256HexUpper(const std::string& in) {
    unsigned char md[SHA256_DIGEST_LENGTH];
    SHA256((const unsigned char*)in.data(), in.size(), md);
    static const char* H = "0123456789ABCDEF";
    std::string out;
    out.reserve(SHA256_DIGEST_LENGTH * 2);
    for (unsigned char b : md) { out += H[b >> 4]; out += H[b & 15]; }
    return out;
}

std::string randHex(unsigned bytes) {
    std::vector<unsigned char> b(bytes);
    if (RAND_bytes(b.data(), (int)bytes) != 1) {
        unsigned seed = (unsigned)std::chrono::steady_clock::now().time_since_epoch().count();
        for (auto& x : b) { seed = seed * 1103515245u + 12345u; x = (unsigned char)(seed >> 16); }
    }
    static const char* H = "0123456789abcdef";
    std::string out;
    out.reserve(bytes * 2);
    for (unsigned char x : b) { out += H[x >> 4]; out += H[x & 15]; }
    return out;
}

// rastgele HAM baytlar (WS maskesi/anahtarı — hex dizgesi DEĞİL)
std::string randBytes(unsigned bytes) {
    std::string out(bytes, '\0');
    if (RAND_bytes((unsigned char*)&out[0], (int)bytes) != 1) {
        unsigned seed = (unsigned)std::chrono::steady_clock::now().time_since_epoch().count();
        for (unsigned i = 0; i < bytes; i++) {
            seed = seed * 1103515245u + 12345u;
            out[i] = (char)((seed >> 16) & 0xFF);
        }
    }
    return out;
}

std::string xmlEscape(const std::string& s) {
    std::string o;
    o.reserve(s.size());
    for (char c : s) {
        switch (c) {
            case '&': o += "&amp;"; break;
            case '<': o += "&lt;"; break;
            case '>': o += "&gt;"; break;
            case '\"': o += "&quot;"; break;
            case '\'': o += "&apos;"; break;
            default: o += c;
        }
    }
    return o;
}

// metni en çok mx karakterlik sözcük sınırlarından parçala
// (utf-8 güvenli: kesme yalnız ASCII boşlukta yapılır)
std::vector<std::string> splitChunks(const std::string& s, size_t mx) {
    std::vector<std::string> out;
    std::string cur, word;
    auto push = [&] {
        if (word.empty()) return;
        if (!cur.empty() && cur.size() + 1 + word.size() > mx) { out.push_back(cur); cur = word; }
        else { if (!cur.empty()) cur += ' '; cur += word; }
        word.clear();
    };
    for (char c : s) { if (c == ' ') push(); else word += c; }
    push();
    if (!cur.empty()) out.push_back(cur);
    return out;
}

// ------------------------------------------------------------- WS istemcisi
struct WsFrameResult {
    int opcode = -1;        // 1=metin, 2=ikili, 8=kapanış, -1=hata
    std::string payload;
};

class WsClient {
public:
    bool connect(const std::string& host, int port, const std::string& pathAndQuery,
                 const std::string& origin, const std::string& ua,
                 const std::string& proxy, long timeoutMs) {
        if (!sc_.connect(host, port, proxy, timeoutMs)) { err_ = "TCP/TLS bağlantısı kurulamadı"; return false; }
        std::string key = jt::b64encode(randBytes(16));   // 16 ham bayt → 24 b64 karakter (RFC 6455)
        std::string req = "GET " + pathAndQuery + " HTTP/1.1\r\n"
            "Host: " + host + "\r\n"
            "Upgrade: websocket\r\n"
            "Connection: Upgrade\r\n"
            "Sec-WebSocket-Key: " + key + "\r\n"
            "Sec-WebSocket-Version: 13\r\n"
            "User-Agent: " + ua + "\r\n"
            "Origin: " + origin + "\r\n"
            "Pragma: no-cache\r\n"
            "Cache-Control: no-cache\r\n\r\n";
        if (!sc_.rawSendAll(req)) { err_ = "WS el sıkışması gönderilemedi"; return false; }
        // durum satırı + başlıklar
        std::string line, all;
        long deadline = 0;
        for (int i = 0; i < 60; i++) {
            line.clear();
            for (;;) {
                char c;
                long n = sc_.rawRecvSome(&c, 1);
                if (n <= 0) { err_ = "WS el sıkışması yanıt okunamadı"; return false; }
                if (c == '\n') break;
                if (c != '\r') line += c;
                (void)deadline;
            }
            if (line.empty()) break;
            all += line + "\n";
            if (all.size() > 8192) break;
        }
        if (all.find(" 101") == std::string::npos) {
            handshake_ = all;
            err_ = "WS el sıkışması reddedildi (HTTP " +
                   (all.size() > 9 ? all.substr(9, 3) : std::string("?")) + ")";
            return false;
        }
        return true;
    }
    // reddedilen el sıkışmasının tam yanıtı (403 saat-sapması düzeltmesi için)
    const std::string& handshake() const { return handshake_; }
    // Edge TTS v2 bağlantısı — resmi istemci başlık takımı (UA Edg/143 + muid
    // Cookie + Accept-Language). compress yok → sunucu çerçeveleri sıkıştırmaz.
    bool connectSpeech(const std::string& pathAndQuery, const std::string& muid,
                        const std::string& proxy, long timeoutMs) {
        if (!sc_.connect("speech.platform.bing.com", 443, proxy, timeoutMs)) {
            err_ = "TCP/TLS bağlantısı kurulamadı";
            return false;
        }
        std::string key = jt::b64encode(randBytes(16));   // 16 ham bayt → 24 b64 karakter (RFC 6455)
        std::string req = "GET " + pathAndQuery + " HTTP/1.1\r\n"
            "Host: speech.platform.bing.com\r\n"
            "Upgrade: websocket\r\n"
            "Connection: Upgrade\r\n"
            "Sec-WebSocket-Key: " + key + "\r\n"
            "Sec-WebSocket-Version: 13\r\n"
            "User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
            "(KHTML, like Gecko) Chrome/143.0.0.0 Safari/537.36 Edg/143.0.0.0\r\n"
            "Accept-Language: en-US,en;q=0.9\r\n"
            "Origin: chrome-extension://jdiccldimpdaibmpdkjnbmckianbfold\r\n"
            "Pragma: no-cache\r\n"
            "Cache-Control: no-cache\r\n"
            "Cookie: muid=" + muid + ";\r\n\r\n";
        if (!sc_.rawSendAll(req)) { err_ = "WS el sıkışması gönderilemedi"; return false; }
        std::string line, all;
        for (int i = 0; i < 60; i++) {
            line.clear();
            for (;;) {
                char c;
                long n = sc_.rawRecvSome(&c, 1);
                if (n <= 0) { err_ = "WS el sıkışması yanıt okunamadı"; return false; }
                if (c == '\n') break;
                if (c != '\r') line += c;
            }
            if (line.empty()) break;
            all += line + "\n";
            if (all.size() > 8192) break;
        }
        if (all.find(" 101") == std::string::npos) {
            handshake_ = all;
            err_ = "WS el sıkışması reddedildi (HTTP " +
                   (all.size() > 9 ? all.substr(9, 3) : std::string("?")) + ")";
            return false;
        }
        return true;
    }
    bool sendText(const std::string& payload) {
        std::string frame;
        frame += (char)(0x81);                       // FIN + text
        size_t len = payload.size();
        std::string mask = randBytes(4);            // 4 HAM bayt (hex dizgesi DEĞİL)
        if (len < 126) frame += (char)(0x80 | (unsigned char)len);
        else if (len < 65536) { frame += (char)0xFE; frame += (char)(len >> 8); frame += (char)(len & 255); }
        else { frame += (char)0xFF; for (int i = 7; i >= 0; i--) frame += (char)((len >> (i * 8)) & 255); }
        frame += mask;
        for (size_t i = 0; i < len; i++) frame += (char)(payload[i] ^ mask[i % 4]);
        return sc_.rawSendAll(frame);
    }
    WsFrameResult recvFrame(long timeoutMs) {
        (void)timeoutMs;   // soket seçenekleri zaten zaman aşımlı
        WsFrameResult r;
        auto need = [&](std::string& into, size_t n) -> bool {
            into.reserve(n);
            while (into.size() < n) {
                char buf[8192];
                long take = (long)std::min<size_t>(sizeof buf, n - into.size());
                long got = sc_.rawRecvSome(buf, (int)take);
                if (got <= 0) return false;
                into.append(buf, (size_t)got);
            }
            return true;
        };
        std::string hdr;
        if (!need(hdr, 2)) { r.opcode = -1; r.payload = "çerçeve başlığı okunamadı"; return r; }
        unsigned char b0 = (unsigned char)hdr[0], b1 = (unsigned char)hdr[1];
        r.opcode = b0 & 0x0F;
        bool masked = (b1 & 0x80) != 0;
        unsigned long long len = b1 & 0x7F;
        if (len == 126) {
            std::string ex; if (!need(ex, 2)) { r.opcode = -1; r.payload = "uzunluk okunamadı"; return r; }
            len = ((unsigned char)ex[0] << 8) | (unsigned char)ex[1];
        } else if (len == 127) {
            std::string ex; if (!need(ex, 8)) { r.opcode = -1; r.payload = "uzunluk okunamadı"; return r; }
            len = 0;
            for (int i = 0; i < 8; i++) len = (len << 8) | (unsigned char)ex[i];
        }
        if (len > (64u << 20)) { r.opcode = -1; r.payload = "çok büyük çerçeve"; return r; }
        if (masked) {
            std::string mk; if (!need(mk, 4)) { r.opcode = -1; r.payload = "maske okunamadı"; return r; }
        }
        if (!need(r.payload, (size_t)len)) { r.opcode = -1; r.payload = "çerçeve gövdesi okunamadı"; return r; }
        return r;
    }
    const std::string& err() const { return err_; }

private:
    jt::SslCore sc_;
    std::string err_;
    std::string handshake_;
};

}  // namespace

// ============================================================ Edge Nöral TTS
// Protokol v2 (2026): Sec-MS-GEC v2 (gecv2) + ConnectionId + muid Cookie +
// Edg/143 UA. 403 gelirse yanıtın Date başlığından saat sapması hesaplanır
// ve TEK yeniden deneme yapılır (yanlış sistem saatinde bile çalışır).
static std::time_t parseHttpDate(const std::string& hs) {
    // "Date: Sat, 05 Dec 2026 20:12:44 GMT"
    size_t p = hs.find("date:");
    if (p == std::string::npos) return 0;
    std::string d = hs.substr(p + 5);
    size_t c = d.find('\n');
    if (c != std::string::npos) d = d.substr(0, c);
    std::tm tm{};
    const char* fmts[] = { "%a, %d %b %Y %H:%M:%S", "%A, %d-%b-%y %H:%M:%S" };
    for (auto* f : fmts) {
        std::string s = d;
        for (auto& ch : s) ch = (char)std::tolower((unsigned char)ch);
        // strftime %b yerel ay kısaltmaları ister — ayları elle eşle
        struct { const char* m; int n; } months[] = {
            {"jan",1},{"feb",2},{"mar",3},{"apr",4},{"may",5},{"jun",6},
            {"jul",7},{"aug",8},{"sep",9},{"oct",10},{"nov",11},{"dec",12} };
        int day = 0, year = 0, hour = 0, min = 0, sec = 0;
        char mon[8] = {0};
        if (std::sscanf(d.c_str(), " %*[^,], %d %7[a-zA-Z] %d %d:%d:%d",
                        &day, mon, &year, &hour, &min, &sec) >= 6) {
            std::string ml = mon;
            for (auto& ch : ml) ch = (char)std::tolower((unsigned char)ch);
            for (auto& mo : months) if (ml == mo.m) { tm.tm_mon = mo.n - 1; break; }
            tm.tm_mday = day; tm.tm_year = year - 1900;
            tm.tm_hour = hour; tm.tm_min = min; tm.tm_sec = sec;
            return timegm(&tm);
        }
        (void)f; (void)s;
    }
    return 0;
}

jt::JsonPtr edgeTts(const std::string& text, const std::string& voiceIn,
                    const std::string& proxy, long timeoutMs) {
    auto out = jt::Json::mkObj();
    auto t0 = std::chrono::steady_clock::now();
    std::string voice = voiceIn.empty() ? "tr-TR-AhmetNeural" : voiceIn;
    if (text.empty()) { out->set("ok", false); out->set("error", "metin boş"); return out; }
    if (text.size() > 6000) { out->set("ok", false); out->set("error", "metin çok uzun (max ~6000 karakter)"); return out; }

    static const char* TOKEN = "6A5AA1D4EAFF4E9FB37E23D68491D6F4";
    std::string lang = "tr-TR";
    {
        auto dash = voice.find('-');
        if (dash != std::string::npos) {
            auto dash2 = voice.find('-', dash + 1);
            lang = dash2 != std::string::npos ? voice.substr(0, dash2) : voice;
        }
    }
    std::time_t tNow = std::time(nullptr);
    double skewSec = 0.0;

    for (int attempt = 0; attempt < 2; attempt++) {
        double unixSec = (double)tNow + skewSec;
        std::string gec = gecv2::generate(TOKEN, unixSec);
        std::string path = std::string("/consumer/speech/synthesize/readaloud/edge/v1")
            + "?TrustedClientToken=" + TOKEN
            + "&ConnectionId=" + randHex(16)
            + "&Sec-MS-GEC=" + gec
            + "&Sec-MS-GEC-Version=2-143.0.3650.75";
        WsClient ws;
        std::string muid = randHex(16);
        for (auto& c : muid) c = (char)std::toupper((unsigned char)c);
        if (!ws.connectSpeech(path, muid, proxy, timeoutMs)) {
            // 403 + Date → saat sapmasını düzelt, bir kez daha dene
            if (attempt == 0) {
                std::time_t srv = parseHttpDate(ws.handshake());
                if (srv > 0) {
                    skewSec = (double)(srv - tNow);
                    if (std::fabs(skewSec) > 1.0)
                        std::printf("[tts] Edge 403 → saat sapması %.0f sn, tekrar denenecek\n", skewSec);
                    if (std::fabs(skewSec) > 0.5) continue;
                }
            }
            out->set("ok", false);
            out->set("error", "Edge servisine bağlanılamadı: " + ws.err());
            return out;
        }
        auto send = [&](const std::string& payload) -> bool {
            if (!ws.sendText(payload)) { out->set("ok", false); out->set("error", "WS gönderme hatası"); return false; }
            return true;
        };
        std::string ts = jsTimestamp(std::time(nullptr) + (std::time_t)skewSec);
        // 1) speech.config
        if (!send("X-Timestamp:" + ts +
                  "\r\nContent-Type:application/json; charset=utf-8\r\nPath:speech.config\r\n\r\n" +
                  "{\"context\":{\"synthesis\":{\"audio\":{\"metadataoptions\":"
                  "{\"sentenceBoundaryEnabled\":\"false\",\"wordBoundaryEnabled\":\"false\"},"
                  "\"outputFormat\":\"audio-24khz-48kbitrate-mono-mp3\"}}}}\r\n"))
            return out;
        // 2) SSML
        if (!send("X-RequestId:" + randHex(16) +
                  "\r\nContent-Type:application/ssml+xml\r\nX-Timestamp:" + ts + "Z\r\n" +
                  "Path:ssml\r\n\r\n" +
                  "<speak version='1.0' xmlns='http://www.w3.org/2001/10/synthesis' xml:lang='" +
                  lang + "'><voice name='" + voice + "'>" + xmlEscape(text) + "</voice></speak>"))
            return out;

        std::string audio;
        for (;;) {
            WsFrameResult fr = ws.recvFrame(timeoutMs);
            if (getenv("YT_TTS_TRACE"))
                std::fprintf(stderr, "[tts-ws] opcode=%d len=%zu ilk16=[%.16s] err=%s\n",
                             fr.opcode, fr.payload.size(), fr.payload.c_str(), fr.payload.c_str());
            if (fr.opcode < 0) { out->set("ok", false); out->set("error", "WS okuma hatası: " + fr.payload); return out; }
            if (fr.opcode == 8) { out->set("ok", false); out->set("error", "bağlantı erken kapandı (ses üretilmedi)"); return out; }
            if (fr.opcode == 1) {
                if (fr.payload.find("Path:turn.end") != std::string::npos) break;
                continue;
            }
            if (fr.opcode == 2 && fr.payload.size() > 2) {
                unsigned hl = ((unsigned char)fr.payload[0] << 8) | (unsigned char)fr.payload[1];
                if (fr.payload.size() > hl + 2) audio += fr.payload.substr(hl + 2);
            }
        }
        if (audio.empty()) { out->set("ok", false); out->set("error", "ses verisi boş döndü"); return out; }
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - t0).count();
        out->set("ok", true);
        out->set("audio", jt::b64encode(audio));
        out->set("bytes", (long long)audio.size());
        out->set("ms", (long long)ms);
        out->set("engine", "edge");
        out->set("voice", voice);
        return out;
    }
    out->set("ok", false);
    out->set("error", "Edge servisine bağlanılamadı (saat düzeltmesiyle de)");
    return out;
}

// ============================================================ Google TTS
// translate.google.com/translate_tts (client=tw-ob): ücretsiz, anahtar yok.
// ~200 karakter/uç sınırı → sözcük sınırlarından parçala, MP3'leri birleştir.
jt::JsonPtr googleTts(const std::string& text, const std::string& lang,
                      const std::string& proxy, long timeoutMs) {
    auto out = jt::Json::mkObj();
    auto t0 = std::chrono::steady_clock::now();
    if (text.empty()) { out->set("ok", false); out->set("error", "metin boş"); return out; }
    std::string tl = lang.empty() ? "tr" : lang;
    auto chunks = splitChunks(text, 190);
    if (chunks.empty() || chunks.size() > 40) { out->set("ok", false); out->set("error", "metin çok uzun"); return out; }
    std::string audio;
    jt::SslCore sc;
    for (size_t ci = 0; ci < chunks.size(); ci++) {
        std::string url = "https://translate.google.com/translate_tts?ie=UTF-8&client=tw-ob&tl=" +
                          tl + "&q=" + jt::urlEncode(chunks[ci]) +
                          (chunks.size() > 1 ? "&total=" + std::to_string(chunks.size()) +
                           "&idx=" + std::to_string(ci) : "");
        jt::UrlParts u = jt::parseUrl(url);
        if (u.scheme != "https") { out->set("ok", false); out->set("error", "URL çözümlenemedi"); return out; }
        bool got = false;
        for (int attempt = 0; attempt < 2 && !got; attempt++) {
            if (attempt || !sc.alive() || sc.host() != u.host) {
                if (!sc.connect(u.host, u.port, proxy, timeoutMs)) {
                    out->set("ok", false); out->set("error", "translate.google.com'a bağlanılamadı"); return out;
                }
            }
            std::vector<std::pair<std::string, std::string>> hs = {
                {"User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                               "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36"},
                {"Referer", "https://translate.google.com/"},
                {"Accept", "*/*"}};
            jt::SslCore::Resp r;
            try {
                r = sc.request("GET", u.rest, hs, "", u.host, true, proxy, timeoutMs);
            } catch (std::exception& e) {
                sc.close();
                if (attempt == 0) continue;
                out->set("ok", false); out->set("error", std::string("ağ hatası: ") + e.what()); return out;
            }
            if (r.code == 200 && r.body.size() > 64) { audio += r.body; got = true; }
            else if ((r.code == 429 || r.code >= 500) && attempt == 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(350));
                sc.close();
                continue;
            } else {
                out->set("ok", false);
                out->set("error", "Google TTS HTTP " + std::to_string(r.code) +
                                   " (parça " + std::to_string(ci + 1) + "/" + std::to_string(chunks.size()) + ")");
                return out;
            }
        }
        if (!got) { out->set("ok", false); out->set("error", "Google TTS parça alınamadı"); return out; }
    }
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    out->set("ok", true);
    out->set("audio", jt::b64encode(audio));
    out->set("bytes", (long long)audio.size());
    out->set("ms", (long long)ms);
    out->set("engine", "google");
    out->set("chunks", (long long)chunks.size());
    return out;
}

// ============================================================ gtx çeviri vekili
// Uç sırası: translate.googleapis.com → translate.google.com → clients5.
// Hepsi anahtar YOK. Dönen: {ok, text, via} | {ok:false, error}
jt::JsonPtr translateText(const std::string& text, const std::string& sl,
                          const std::string& tl, const std::string& proxy, long timeoutMs) {
    auto out = jt::Json::mkObj();
    if (text.empty()) { out->set("ok", false); out->set("error", "metin boş"); return out; }
    if (text.size() > 4500) { out->set("ok", false); out->set("error", "metin çok uzun (4500 karaktere kadar)"); return out; }

    struct Host { const char* host; const char* path; const char* via; };
    static const Host hosts[] = {
        {"translate.googleapis.com", "/translate_a/single?client=gtx&dt=t", "gtx.googleapis"},
        {"translate.google.com", "/translate_a/single?client=gtx&dt=t", "gtx.google"},
        {"clients5.google.com", "/translate_a/t?client=dict-chrome-ex", "dict-chrome-ex"},
    };
    std::string lastErr = "bilinmeyen";
    for (auto& h : hosts) {
        jt::SslCore sc;
        if (!sc.connect(h.host, 443, proxy, timeoutMs)) { lastErr = std::string("bağlantı: ") + h.host; continue; }
        std::string url = std::string(h.path) + "&sl=" + (sl.empty() ? "auto" : sl) +
                          "&tl=" + tl + "&q=" + jt::urlEncode(text);
        std::vector<std::pair<std::string, std::string>> hs = {
            {"User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                           "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36"},
            {"Accept", "*/*"}};
        jt::SslCore::Resp r;
        try {
            r = sc.request("GET", url, hs, "", h.host, true, proxy, timeoutMs);
        } catch (std::exception& e) { lastErr = std::string("ağ: ") + e.what(); continue; }
        if (r.code != 200 || r.body.empty() || r.body[0] != '[') {
            lastErr = std::string("HTTP ") + std::to_string(r.code) + " (" + h.via + ")";
            continue;
        }
        // [[[çeviri, orijinal, ...], ...], ...null] — [0] dizisinin [j][0]'ları birleşir
        // (dict-chrome-ex farklı biçim: ["çeviri"] — at(0) Str ise doğrudan al)
        try {
            auto j = jt::Json::parse(r.body);
            const jt::Json* first = j->at(0);
            if (!first) { lastErr = "boş yanıt (" + std::string(h.via) + ")"; continue; }
            std::string joined;
            if (first->isStr()) joined = first->asStr();
            else for (size_t si = 0; si < first->arr.size(); si++) {
                const jt::Json* seg = first->arr[si].get();
                const jt::Json* s0 = seg ? seg->at(0) : nullptr;
                if (s0 && s0->isStr()) joined += s0->asStr();
            }
            if (joined.empty()) { lastErr = "çeviri boş (" + std::string(h.via) + ")"; continue; }
            out->set("ok", true);
            out->set("text", joined);
            out->set("via", h.via);
            return out;
        } catch (...) { lastErr = "JSON çözümlenemedi (" + std::string(h.via) + ")"; continue; }
    }
    // v1.5.1: MyMemory yedeği — Google kümesinin TAMAMI 429'a düştüyse (IP
    // bazlı küresel sınırlama) farklı sağlayıcı devreye girer. "auto" kaynak
    // desteklenmediğinden yalnız açık kaynak diliyle denenir; MyMemory'nin
    // uyarı metni ("MYMEMORY WARNING…") yanıt sayılır ve reddedilir.
    if (!sl.empty() && sl != "auto" && tl.size() >= 2 && sl != tl) {
        jt::SslCore sc;
        if (sc.connect("api.mymemory.translated.net", 443, proxy, timeoutMs)) {
            std::string url = "/get?q=" + jt::urlEncode(text) + "&langpair=" +
                              jt::urlEncode(sl + "|" + tl);
            std::vector<std::pair<std::string, std::string>> hs = {
                {"User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                               "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36"},
                {"Accept", "application/json"}};
            try {
                auto r = sc.request("GET", url, hs, "", "api.mymemory.translated.net", true, proxy, timeoutMs);
                if (r.code == 200 && !r.body.empty() && r.body[0] == '{') {
                    auto j = jt::Json::parse(r.body);
                    const jt::Json* rd = j->get("responseData");
                    const jt::Json* tt = rd ? rd->get("translatedText") : nullptr;
                    const jt::Json* st = j->get("responseStatus");
                    long code = st ? (long)st->asInt() : 0;
                    if (tt && tt->isStr() && code == 200) {
                        std::string s = tt->asStr();
                        if (s.rfind("MYMEMORY WARNING", 0) != 0 && !s.empty()) {
                            out->set("ok", true);
                            out->set("text", s);
                            out->set("via", "mymemory");
                            return out;
                        }
                        if (s.rfind("MYMEMORY WARNING", 0) == 0)
                            lastErr = "MyMemory günlük kotası dolu";
                    }
                } else lastErr = std::string("MyMemory HTTP ") + std::to_string(r.code);
            } catch (std::exception& e) { lastErr = std::string("MyMemory ağ: ") + e.what(); }
        } else lastErr = "bağlantı: api.mymemory.translated.net";
    }
    // istemci tarafına güvenli tek-parça taktiği yoksa: onarım ipucu ver
    out->set("ok", false);
    out->set("error", "çeviri hizmetine erişilemedi — " + lastErr +
                       " (proxy ayarlayıp Bağlantı sekmesinden yeniden deneyin)");
    return out;
}

}  // namespace ytp
