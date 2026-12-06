// text_to_voice.cpp — TEXT_TO_VOICE v1.1.0 (kendi kullanımımız için C++)
// v1.1.0: +googlecloud (WaveNet/Chirp3, 1M karakter/ay ücretsiz kota; TR WaveNet A-E)
//         +deepgram (Aura-2, $200 ücretsiz kredi; EN)
//
// ÜCRETSİZ metin→ses motorları tek C++ ikiliğinde. YouTube panel v1.5.2'deki
// seslendirme yöntemleri (yt_tts.cpp: Edge Nöral WebSocket + Google Klasik
// TTS + gecv2 Sec-MS-GEC v2) buraya taşındı ve yeni motorlarla genişletildi:
//
//   edge        S   Microsoft Edge Nöral — anahtarsız, 315 ses/75 dil (TR: Ahmet, Emel)
//   gemini      S   Google Gemini TTS — AI Studio ücretsiz kotası (API anahtarı), 130+ dil
//   elevenlabs  S   ElevenLabs multilingual v2 — 10.000 kredi/ay ücretsiz
//   openai      S   OpenAI TTS — ÜCRETLİ (~$15/1M karakter; ücretsiz sesli sohbet API'de YOK)
//   groq        A   Groq x CanopyLabs Orpheus — ücretsiz kota (API anahtarı), EN/AR
//   ttsmp3      A   ttsmp3.com (AWS Polly; TR: Filiz) — anahtarsız, günlük kotalı
//   gtranslate  B+  Google Klasik TTS (translate_tts) — anahtarsız, 40+ dil
//   espeak      C   eSpeak-NG — yerel/çevrimdışı, her dil, robotik (espeak-ng kurulu olmalı)
//   auto            zincir: edge → gtranslate → ttsmp3 → espeak
//
// Kullanım:
//   ./text_to_voice "Merhaba dünya"                        # edge / tr-TR-AhmetNeural
//   ./text_to_voice "Hello" --voice en-US-AriaNeural
//   ./text_to_voice "Metin" --engine gtranslate --lang tr
//   ./text_to_voice "Metin" --engine ttsmp3 --voice Filiz
//   ./text_to_voice --file kitap.txt --out kitap.mp3
//   ./text_to_voice "Merhaba" --engine gemini --api-key AIza... --voice Kore
//   ./text_to_voice --list-engines
//   ./text_to_voice --list-voices edge     # 315 sesin canlı listesi
//
// Derleme (bkz. build_linux.sh): AI_TOOLS/cpp kökünden common/ başlıklarıyla.

#include "common/httpx.hpp"
#include "common/json.hpp"
#include "common/util.hpp"
#include "common/args.hpp"

#ifdef _WIN32
#include "ca_bundle.h"   // gömülü CA demeti (Windows'ta sistem yolu yok) — -Isrc
#endif

#include <openssl/rand.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#define timegm(tm) _mkgmtime(tm)
#endif

namespace ttv {

// ================================================================== yardımcılar

// JS tarzı zaman damgası — Edge ucu BUNU ister:
// "Sat Dec 05 2026 20:35:13 GMT+0000 (Coordinated Universal Time)"
static std::string jsTimestamp(std::time_t t) {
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
// Sec-MS-GEC v2 DRM — yt_tts.cpp'teki birebir taşıma (panel v1.5.1+).
// Microsoft 2026'da v1 düz SHA-256'yı kaldırdı (403); v2 biçimi:
//   "<CS64 16 hex BÜYÜK>-<tuzlanmış SHA-256 64 hex BÜYÜK>"
// Tuzlanmış SHA-256: standart IV yerine ilk 7 bayttan türetilmiş IV +
// değiştirilmiş tur sabitleri; CS64: SHA-256 özetinden türeyen sözde-özet.
// Kırma değil — protokol tanımı.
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
        // Python'un 8'li kayıt-döndürme bloklarının birebir açılımı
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

static std::string randHex(unsigned bytes) {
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
static std::string randBytes(unsigned bytes) {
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

// JSON dizgesi kaçışı (Python json.dumps(s, ensure_ascii=False) karşılığı)
static std::string jsonStr(const std::string& s) {
    std::string o = "\"";
    for (char ch : s) {
        unsigned char c = (unsigned char)ch;
        switch (ch) {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\b': o += "\\b"; break;
            case '\f': o += "\\f"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            case '\t': o += "\\t"; break;
            default:
                if (c < 0x20) {
                    char b[8]; std::snprintf(b, sizeof b, "\\u%04x", c);
                    o += b;
                } else o += ch;
        }
    }
    return o + "\"";
}

static std::string xmlEscape(const std::string& s) {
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

// metni en çok mx karakterlik sözcük sınırlarından parçala (utf-8 güvenli:
// kesme yalnız ASCII boşlukta yapılır)
static std::vector<std::string> splitChunks(const std::string& s, size_t mx) {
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

// cümle sınırlarından parçala (Edge uzun metin; utf-8: kesme yalnız ASCII
// nokta/ünlem/soru sonrası boşlukta — çok baytlı kodlar bölünmez)
static std::vector<std::string> splitSentences(const std::string& s, size_t mx) {
    std::vector<std::string> out;
    std::string cur;
    size_t i = 0;
    while (i < s.size()) {
        size_t start = i;
        while (i < s.size() && !(s[i] == '.' || s[i] == '!' || s[i] == '?')) i++;
        if (i < s.size()) i++;                     // noktalama dahil
        while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\r')) i++;
        std::string sent = s.substr(start, i - start);
        if (sent.empty()) continue;
        if (cur.size() + 1 + sent.size() <= mx) {
            if (!cur.empty()) cur += ' ';
            cur += sent;
        } else {
            if (!cur.empty()) out.push_back(cur);
            cur = sent;
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

// Türkçe karakter taraması (utf-8 bayt dizileri)
static bool looksTurkish(const std::string& s) {
    static const char* tr[] = {"\xC3\xA7", "\xC4\x9F", "\xC4\xB1", "\xC3\xB6", "\xC5\x9F",
                               "\xC3\xBC", "\xC4\xB0", "\xC3\x87", "\xC4\x9E", "\xC3\x96",
                               "\xC5\x9E", "\xC3\x9C", nullptr};
    for (int i = 0; tr[i]; i++) if (s.find(tr[i]) != std::string::npos) return true;
    return false;
}

// küçük base64 çözücü (gemini yanıtı için)
static bool b64decode(const std::string& in, std::string& out) {
    auto val = [](char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        return -1;
    };
    out.clear();
    out.reserve(in.size() / 4 * 3);
    int buf = 0, bits = 0;
    for (char c : in) {
        if (c == '=' || c == '\n' || c == '\r') continue;
        int v = val(c);
        if (v < 0) return false;
        buf = (buf << 6) | v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out += (char)((buf >> bits) & 255);
        }
    }
    return true;
}

// ham PCM → WAV sarma (gemini 2.5: 24 kHz mono 16-bit)
static std::string wrapWav(const std::string& pcm, int rate = 24000, int ch = 1, int bits = 16) {
    uint32_t dataLen = (uint32_t)pcm.size();
    uint32_t byteRate = (uint32_t)(rate * ch * bits / 8);
    auto u32 = [](uint32_t v) { std::string s; for (int i = 0; i < 4; i++) s += (char)((v >> (i * 8)) & 255); return s; };
    auto u16 = [](uint16_t v) { std::string s; for (int i = 0; i < 2; i++) s += (char)((v >> (i * 8)) & 255); return s; };
    std::string h = "RIFF";
    h += u32(36 + dataLen);
    h += "WAVEfmt ";
    h += u16(16) + u16(1) + u16((uint16_t)ch) + u32((uint32_t)rate) + u32(byteRate) +
         u16((uint16_t)(ch * bits / 8)) + u16((uint16_t)bits);
    h += "data";
    h += u32(dataLen);
    return h + pcm;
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
                 const std::string& cookie, long timeoutMs) {
        if (!sc_.connect(host, port, "", timeoutMs)) { err_ = "TCP/TLS bağlantısı kurulamadı"; return false; }
        std::string key = jt::b64encode(randBytes(16));   // 16 ham bayt → 24 b64 karakter (RFC 6455)
        std::string req = "GET " + pathAndQuery + " HTTP/1.1\r\n"
                "Host: " + host + "\r\n"
                "Upgrade: websocket\r\n"
                "Connection: Upgrade\r\n"
                "Sec-WebSocket-Key: " + key + "\r\n"
                "Sec-WebSocket-Version: 13\r\n"
                "User-Agent: " + ua + "\r\n"
                "Accept-Encoding: gzip, deflate, br, zstd\r\n"
                "Accept-Language: en-US,en;q=0.9\r\n"
                "Origin: " + origin + "\r\n"
                "Pragma: no-cache\r\n"
                "Cache-Control: no-cache\r\n"
                "Cookie: " + cookie + "\r\n\r\n";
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
    // reddedilen el sıkışmasının tam yanıtı (403 saat-sapması düzeltmesi için)
    const std::string& handshake() const { return handshake_; }
    bool sendText(const std::string& payload) {
        std::string frame;
        frame += (char)(0x81);                       // FIN + text
        size_t len = payload.size();
        std::string mask = randBytes(4);            // 4 HAM bayt
        if (len < 126) frame += (char)(0x80 | (unsigned char)len);
        else if (len < 65536) { frame += (char)0xFE; frame += (char)(len >> 8); frame += (char)(len & 255); }
        else { frame += (char)0xFF; for (int i = 7; i >= 0; i--) frame += (char)((len >> (i * 8)) & 255); }
        frame += mask;
        for (size_t i = 0; i < len; i++) frame += (char)(payload[i] ^ mask[i % 4]);
        return sc_.rawSendAll(frame);
    }
    WsFrameResult recvFrame(long) {   // soket seçenekleri zaten zaman aşımlı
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

// 403 saat-sapması düzeltmesi: "Date: Sat, 05 Dec 2026 20:12:44 GMT"
static std::time_t parseHttpDate(const std::string& hs) {
    size_t p = hs.find("date:");
    if (p == std::string::npos) return 0;
    std::string d = hs.substr(p + 5);
    size_t c = d.find('\n');
    if (c != std::string::npos) d = d.substr(0, c);
    std::tm tm{};
    int day = 0, year = 0, hour = 0, min = 0, sec = 0;
    char mon[8] = {0};
    if (std::sscanf(d.c_str(), " %*[^,], %d %7[a-zA-Z] %d %d:%d:%d",
                    &day, mon, &year, &hour, &min, &sec) >= 6) {
        std::string ml = mon;
        for (auto& ch : ml) ch = (char)std::tolower((unsigned char)ch);
        struct { const char* m; int n; } months[] = {
            {"jan",1},{"feb",2},{"mar",3},{"apr",4},{"may",5},{"jun",6},
            {"jul",7},{"aug",8},{"sep",9},{"oct",10},{"nov",11},{"dec",12} };
        for (auto& mo : months) if (ml == mo.m) { tm.tm_mon = mo.n - 1; break; }
        tm.tm_mday = day; tm.tm_year = year - 1900;
        tm.tm_hour = hour; tm.tm_min = min; tm.tm_sec = sec;
        return timegm(&tm);
    }
    return 0;
}

// ================================================================ EDGE NÖRAL
static const char* EDGE_TOKEN = "6A5AA1D4EAFF4E9FB37E23D68491D6F4";
static const char* EDGE_ORIGIN = "chrome-extension://jdiccldimpdaibmpdkjnbmckianbfold";
static const char* EDGE_UA =
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
    "(KHTML, like Gecko) Chrome/143.0.0.0 Safari/537.36 Edg/143.0.0.0";

static bool edgeSpeak(const std::string& text, const std::string& voice,
                      const std::string& rate, const std::string& pitch,
                      long timeoutMs, std::string& audio, std::string& err) {
    if (text.empty()) { err = "metin boş"; return false; }
    if (text.size() > 6000) {   // uzun metin: cümlelerden parçala + birleştir
        audio.clear();
        for (auto& p : splitSentences(text, 2000)) {
            std::string part;
            if (!edgeSpeak(p, voice, rate, pitch, timeoutMs, part, err)) return false;
            audio += part;
        }
        return true;
    }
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
        std::string gec = gecv2::generate(EDGE_TOKEN, unixSec);
        std::string path = std::string("/consumer/speech/synthesize/readaloud/edge/v1")
                + "?TrustedClientToken=" + EDGE_TOKEN
                + "&ConnectionId=" + randHex(16)
                + "&Sec-MS-GEC=" + gec
                + "&Sec-MS-GEC-Version=2-143.0.3650.75";
        WsClient ws;
        std::string muid = randHex(16);
        for (auto& c : muid) c = (char)std::toupper((unsigned char)c);
        if (!ws.connect("speech.platform.bing.com", 443, path, EDGE_ORIGIN, EDGE_UA,
                        "muid=" + muid + ";", timeoutMs)) {
            // 403 + Date → saat sapmasını düzelt, bir kez daha dene
            if (attempt == 0) {
                std::time_t srv = parseHttpDate(ws.handshake());
                if (srv > 0) {
                    skewSec = (double)(srv - tNow);
                    if (std::fabs(skewSec) > 1.0)
                        std::fprintf(stderr, "[edge] 403 → saat sapması %.0f sn, tekrar deneniyor\n", skewSec);
                    if (std::fabs(skewSec) > 0.5) continue;
                }
            }
            err = "Edge servisine bağlanılamadı: " + ws.err();
            return false;
        }
        std::string ts = jsTimestamp(std::time(nullptr) + (std::time_t)skewSec);
        // 1) speech.config
        if (!ws.sendText("X-Timestamp:" + ts +
                         "\r\nContent-Type:application/json; charset=utf-8\r\nPath:speech.config\r\n\r\n" +
                         "{\"context\":{\"synthesis\":{\"audio\":{\"metadataoptions\":"
                         "{\"sentenceBoundaryEnabled\":\"false\",\"wordBoundaryEnabled\":\"false\"},"
                         "\"outputFormat\":\"audio-24khz-48kbitrate-mono-mp3\"}}}}\r\n")) {
            err = "WS gönderme hatası (config)"; return false;
        }
        // 2) SSML (+ istenirse prosody hız/perde)
        std::string inner = xmlEscape(text);
        if (!rate.empty() || !pitch.empty()) {
            std::string prosody = "<prosody";
            if (!rate.empty())
                prosody += " rate=\"" + (rate[0] == '+' || rate[0] == '-' ? rate : "+" + rate) + "\"";
            if (!pitch.empty())
                prosody += " pitch=\"" + (pitch[0] == '+' || pitch[0] == '-' ? pitch : "+" + pitch) + "\"";
            prosody += ">";
            inner = prosody + inner + "</prosody>";
        }
        if (!ws.sendText("X-RequestId:" + randHex(16) +
                         "\r\nContent-Type:application/ssml+xml\r\nX-Timestamp:" + ts + "Z\r\n"
                         "Path:ssml\r\n\r\n" +
                         "<speak version='1.0' xmlns='http://www.w3.org/2001/10/synthesis' xml:lang='" +
                         lang + "'><voice name='" + voice + "'>" + inner + "</voice></speak>")) {
            err = "WS gönderme hatası (ssml)"; return false;
        }
        audio.clear();
        for (;;) {
            WsFrameResult fr = ws.recvFrame(timeoutMs);
            if (fr.opcode < 0) { err = "WS okuma hatası: " + fr.payload; return false; }
            if (fr.opcode == 8) { err = "bağlantı erken kapandı (ses üretilmedi)"; return false; }
            if (fr.opcode == 1) {
                if (fr.payload.find("Path:turn.end") != std::string::npos) break;
                continue;
            }
            if (fr.opcode == 2 && fr.payload.size() > 2) {
                unsigned hl = ((unsigned char)fr.payload[0] << 8) | (unsigned char)fr.payload[1];
                if (fr.payload.size() > hl + 2) audio += fr.payload.substr(hl + 2);
            }
        }
        if (audio.empty()) { err = "ses verisi boş döndü"; return false; }
        return true;
    }
    err = "Edge servisine bağlanılamadı (saat düzeltmesiyle de)";
    return false;
}

// Edge ses listesi (315 ses / 75 dil) — canlı HTTPS ucu
static bool edgeVoices(std::string& out, std::string& err) {
    std::string gec = gecv2::generate(EDGE_TOKEN, (double)std::time(nullptr));
    std::string path = "/consumer/speech/synthesize/readaloud/voices/list"
            "?trustedclienttoken=" + std::string(EDGE_TOKEN) +
            "&Sec-MS-GEC=" + gec + "&Sec-MS-GEC-Version=2-143.0.3650.75";
    std::string muid = randHex(16);
    for (auto& c : muid) c = (char)std::toupper((unsigned char)c);
    jt::SslCore sc;
    if (!sc.connect("speech.platform.bing.com", 443, "", 30000)) {
        err = "bağlantı kurulamadı"; return false;
    }
    std::vector<std::pair<std::string, std::string>> hs = {
        {"User-Agent", EDGE_UA},
        {"Accept-Language", "en-US,en;q=0.9"},
        {"Origin", EDGE_ORIGIN},
        {"Cookie", "muid=" + muid + ";"},
        {"Accept", "*/*"}};
    try {
        auto r = sc.request("GET", path, hs, "", "speech.platform.bing.com", true, "", 30000);
        if (r.code != 200 || r.body.empty() || r.body[0] != '[') {
            err = "HTTP " + std::to_string(r.code); return false;
        }
        out = r.body;
        return true;
    } catch (std::exception& e) { err = std::string("ağ: ") + e.what(); return false; }
}

// ============================================================ GOOGLE KLASİK TTS
// translate.google.com/translate_tts (client=tw-ob): ücretsiz, anahtar yok.
// ~190 karakter/uç sınırı → sözcük sınırlarından parçala, MP3'leri birleştir.
static bool googleSpeak(const std::string& text, const std::string& lang,
                        long timeoutMs, std::string& audio, std::string& err) {
    if (text.empty()) { err = "metin boş"; return false; }
    std::string tl = lang.empty() ? "tr" : lang;
    auto chunks = splitChunks(text, 190);
    if (chunks.empty() || chunks.size() > 40) { err = "metin çok uzun"; return false; }
    audio.clear();
    jt::SslCore sc;
    for (size_t ci = 0; ci < chunks.size(); ci++) {
        std::string url = "https://translate.google.com/translate_tts?ie=UTF-8&client=tw-ob&tl=" +
                          tl + "&q=" + jt::urlEncode(chunks[ci]) +
                          (chunks.size() > 1 ? "&total=" + std::to_string(chunks.size()) +
                           "&idx=" + std::to_string(ci) : "");
        jt::UrlParts u = jt::parseUrl(url);
        if (u.scheme != "https") { err = "URL çözümlenemedi"; return false; }
        bool got = false;
        for (int attempt = 0; attempt < 3 && !got; attempt++) {
            if (attempt || !sc.alive() || sc.host() != u.host) {
                if (!sc.connect(u.host, u.port, "", timeoutMs)) {
                    err = "translate.google.com'a bağlanılamadı"; return false;
                }
            }
            std::vector<std::pair<std::string, std::string>> hs = {
                {"User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                               "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36"},
                {"Referer", "https://translate.google.com/"},
                {"Accept", "*/*"}};
            jt::SslCore::Resp r;
            try {
                r = sc.request("GET", u.rest, hs, "", u.host, true, "", timeoutMs);
            } catch (std::exception& e) {
                sc.close();
                if (attempt < 2) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(500 * (attempt + 1)));
                    continue;
                }
                err = std::string("ağ hatası: ") + e.what(); return false;
            }
            if (r.code == 200 && r.body.size() > 64) { audio += r.body; got = true; }
            else if ((r.code == 429 || r.code >= 500) && attempt < 2) {
                std::this_thread::sleep_for(std::chrono::milliseconds(750 * (attempt + 1)));
                sc.close();
                continue;
            } else {
                err = "Google TTS HTTP " + std::to_string(r.code) +
                      " (parça " + std::to_string(ci + 1) + "/" + std::to_string(chunks.size()) + ")";
                return false;
            }
        }
        if (!got) { err = "Google TTS parça alınamadı"; return false; }
        if (chunks.size() > 1 && ci + 1 < chunks.size())
            std::this_thread::sleep_for(std::chrono::milliseconds(300));  // 429 nefesi
    }
    return true;
}

// ================================================================== TTSMP3
// ttsmp3.com iç ucu (AWS Polly/Azure sesleri; TR: Filiz) — anahtarsız kapı.
static bool ttsmp3Speak(const std::string& text, const std::string& voice,
                        long timeoutMs, std::string& audio, std::string& err) {
    if (text.empty()) { err = "metin boş"; return false; }
    if (text.size() > 3000) { err = "metin çok uzun (site günlük kotası ~3000 karakter)"; return false; }
    jt::SslCore sc;
    if (!sc.connect("ttsmp3.com", 443, "", timeoutMs)) { err = "ttsmp3.com'a bağlanılamadı"; return false; }
    std::string body = "msg=" + jt::urlEncode(text) + "&lang=" + jt::urlEncode(voice) + "&source=ttsmp3";
    std::vector<std::pair<std::string, std::string>> hs = {
        {"User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                       "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36"},
        {"Accept", "application/json, text/javascript, */*; q=0.01"},
        {"Accept-Language", "tr-TR,tr;q=0.9,en;q=0.8"},
        {"Origin", "https://ttsmp3.com"},
        {"Referer", "https://ttsmp3.com/"},
        {"X-Requested-With", "XMLHttpRequest"},
        {"Content-Type", "application/x-www-form-urlencoded"}};
    jt::SslCore::Resp r;
    try {
        r = sc.request("POST", "/makemp3_new.php", hs, body, "ttsmp3.com", true, "", timeoutMs);
    } catch (std::exception& e) { err = std::string("ağ: ") + e.what(); return false; }
    if (r.code != 200) { err = "ttsmp3 HTTP " + std::to_string(r.code); return false; }
    try {
        auto j = jt::Json::parse(r.body);
        long ecode = 0;
        const jt::Json* je = j->get("Error");
        if (je && je->isNum()) ecode = (long)je->asInt();
        const jt::Json* ju = j->get("URL");
        if (ecode != 0 || !ju || !ju->isStr() || ju->asStr().empty()) {
            err = "ttsmp3 hatası (Error=" + std::to_string(ecode) + ")";
            return false;
        }
        std::string mp3Url = ju->asStr();
        jt::UrlParts u = jt::parseUrl(mp3Url);
        jt::SslCore s2;
        if (!s2.connect(u.host, u.port, "", timeoutMs)) { err = "ttsmp3 ses URL'sine bağlanılamadı"; return false; }
        auto r2 = s2.request("GET", u.rest,
                             {{"User-Agent", "Mozilla/5.0"}, {"Referer", "https://ttsmp3.com/"}},
                             "", u.host, true, "", timeoutMs);
        if (r2.code != 200 || r2.body.size() < 200) {
            err = "ttsmp3 sesi indirilemedi (HTTP " + std::to_string(r2.code) + ")";
            return false;
        }
        audio = r2.body;
        return true;
    } catch (std::exception& e) { err = std::string("ttsmp3 JSON: ") + e.what(); return false; }
}

// ================================================================== GEMINI
// generateContent: 2.5 modelleri ham PCM (WAV sarmalanır), 3.8 modelleri tam WAV.
static const char* GEMINI_MODELS[] = {"gemini-2.5-flash-preview-tts", "gemini-2.5-pro-preview-tts",
                                      "gemini-3.8-flash-lite-tts", "gemini-3.8-flash-tts"};
static const char* GEMINI_VOICES = "Zephyr Puck Charon Kore Fenrir Leda Orus Aoede Callirrhoe "
    "Autonoe Enceladus Iapetus Umbriel Algieba Despina Erinome Algenib Rasalgethi Laomedeia "
    "Achernar Alnilam Schedar Gacrux Pulcherrima Achird Zubenelgenubi Vindemiatrix Sadachbia "
    "Sadaltager Sulafat";

static bool geminiSpeak(const std::string& text, const std::string& apiKey,
                        const std::string& voice, const std::string& modelIn,
                        const std::string& style, long timeoutMs,
                        std::string& audio, std::string& err) {
    if (text.empty()) { err = "metin boş"; return false; }
    if (apiKey.empty()) { err = "API anahtarı gerekli (--api-key, aistudio.google.com)"; return false; }
    std::vector<std::string> models;
    if (!modelIn.empty()) models.push_back(modelIn);
    else for (auto* m : GEMINI_MODELS) models.push_back(m);
    std::string lastErr = "bilinmeyen";
    for (auto& m : models) {
        jt::SslCore sc;
        if (!sc.connect("generativelanguage.googleapis.com", 443, "", timeoutMs)) {
            lastErr = "bağlantı kurulamadı"; continue;
        }
        std::string spoken = style.empty() ? text : (style + ": " + text);
        std::string body = "{\"contents\":[{\"parts\":[{\"text\":" + jsonStr(spoken) +
                "}]}],\"generationConfig\":{\"responseModalities\":[\"AUDIO\"],"
                "\"speechConfig\":{\"voiceConfig\":{\"prebuiltVoiceConfig\":{\"voiceName\":\"" +
                voice + "\"}}}}}";
        std::vector<std::pair<std::string, std::string>> hs = {
            {"Content-Type", "application/json"},
            {"x-goog-api-key", apiKey}};
        jt::SslCore::Resp r;
        try {
            r = sc.request("POST", "/v1beta/models/" + m + ":generateContent", hs, body,
                           "generativelanguage.googleapis.com", true, "", timeoutMs);
        } catch (std::exception& e) { lastErr = std::string("ağ: ") + e.what(); continue; }
        if (r.code != 200) {
            lastErr = "HTTP " + std::to_string(r.code) + " (" + m + ")";
            continue;
        }
        try {
            auto j = jt::Json::parse(r.body);
            const jt::Json* data = j->get("candidates");
            data = data ? data->get(0) : nullptr;
            data = data ? data->get("content") : nullptr;
            data = data ? data->get("parts") : nullptr;
            data = data ? data->get(0) : nullptr;
            data = data ? data->get("inlineData") : nullptr;
            data = data ? data->get("data") : nullptr;
            if (!data || !data->isStr()) { lastErr = "yanıtta ses yok (" + m + ")"; continue; }
            std::string raw;
            if (!b64decode(data->asStr(), raw) || raw.empty()) { lastErr = "base64 çözülemedi"; continue; }
            audio = (raw.size() > 4 && raw.substr(0, 4) == "RIFF") ? raw : wrapWav(raw);
            return true;
        } catch (std::exception& e) { lastErr = std::string("JSON: ") + e.what(); continue; }
    }
    err = "Gemini TTS başarısız: " + lastErr;
    return false;
}

// ==================================================================== GROQ
static bool groqSpeak(const std::string& text, const std::string& apiKey,
                      const std::string& voice, const std::string& modelIn,
                      long timeoutMs, std::string& audio, std::string& err) {
    if (apiKey.empty()) { err = "API anahtarı gerekli (--api-key, console.groq.com)"; return false; }
    std::string model = modelIn.empty() ? "canopylabs/orpheus-v1-english" : modelIn;
    jt::SslCore sc;
    if (!sc.connect("api.groq.com", 443, "", timeoutMs)) { err = "api.groq.com'a bağlanılamadı"; return false; }
    std::string body = "{\"model\":\"" + model + "\",\"input\":" + jsonStr(text) +
                       ",\"voice\":\"" + voice + "\",\"response_format\":\"wav\"}";
    std::vector<std::pair<std::string, std::string>> hs = {
        {"Authorization", "Bearer " + apiKey},
        {"Content-Type", "application/json"},
        {"Accept", "audio/wav"}};
    try {
        auto r = sc.request("POST", "/openai/v1/audio/speech", hs, body, "api.groq.com", true, "", timeoutMs);
        if (r.code != 200 || r.body.size() < 200 || r.body.substr(0, 4) != "RIFF") {
            err = "Groq TTS beklenmeyen yanıt (HTTP " + std::to_string(r.code) + ", " +
                  std::to_string(r.body.size()) + " bayt)";
            return false;
        }
        audio = r.body;
        return true;
    } catch (std::exception& e) { err = std::string("ağ: ") + e.what(); return false; }
}

// =============================================================== ELEVENLABS
struct ElevenVoice { const char* name; const char* id; };
static const ElevenVoice ELEVEN_VOICES[] = {
    {"Rachel", "21m00Tcm4TlvDq8ikWAM"}, {"Domi", "AZnzlk1XvdvUeBnXmlld"},
    {"Bella", "EXAVITQu4vr4xnSDxMaL"}, {"Antoni", "ErXwobaYiN019PkySvjV"},
    {"Elli", "MF3mGyEYCl7XYWbV9V6O"}, {"Josh", "TxGEqnHWrfWFTfGW9XjX"},
    {"Arnold", "VR6AewLTigWG4xSOukaG"}, {"Adam", "pNInz6obpgDQGcFmaJgB"},
    {"Sam", "yoZ06aMxZJJ28mfd3POQ"}, {nullptr, nullptr}};

static bool elevenSpeak(const std::string& text, const std::string& apiKey,
                        const std::string& voice, const std::string& modelIn,
                        long timeoutMs, std::string& audio, std::string& err) {
    if (apiKey.empty()) { err = "API anahtarı gerekli (--api-key, elevenlabs.io)"; return false; }
    std::string vid = voice;
    for (auto* v = ELEVEN_VOICES; v->name; v++)
        if (voice == v->name) { vid = v->id; break; }
    std::string model = modelIn.empty() ? "eleven_multilingual_v2" : modelIn;
    jt::SslCore sc;
    if (!sc.connect("api.elevenlabs.io", 443, "", timeoutMs)) { err = "api.elevenlabs.io'ya bağlanılamadı"; return false; }
    std::string body = "{\"text\":" + jsonStr(text) + ",\"model_id\":\"" + model + "\"}";
    std::vector<std::pair<std::string, std::string>> hs = {
        {"xi-api-key", apiKey},
        {"Content-Type", "application/json"},
        {"Accept", "audio/mpeg"}};
    try {
        auto r = sc.request("POST", "/v1/text-to-speech/" + vid, hs, body, "api.elevenlabs.io", true, "", timeoutMs);
        if (r.code != 200 || r.body.size() < 200) {
            err = "ElevenLabs HTTP " + std::to_string(r.code) + " (" + std::to_string(r.body.size()) + " bayt)";
            return false;
        }
        audio = r.body;
        return true;
    } catch (std::exception& e) { err = std::string("ağ: ") + e.what(); return false; }
}

// ================================================================== OPENAI
// ÜCRETLİ — "ChatGPT ücretsiz sesli sohbet" API'de YOK; bu uç ödeme ister.
static bool openaiSpeak(const std::string& text, const std::string& apiKey,
                        const std::string& voice, const std::string& modelIn,
                        long timeoutMs, std::string& audio, std::string& err) {
    if (apiKey.empty()) { err = "API anahtarı gerekli (ÜCRETLİ: platform.openai.com)"; return false; }
    std::string model = modelIn.empty() ? "gpt-4o-mini-tts" : modelIn;
    jt::SslCore sc;
    if (!sc.connect("api.openai.com", 443, "", timeoutMs)) { err = "api.openai.com'a bağlanılamadı"; return false; }
    std::string body = "{\"model\":\"" + model + "\",\"input\":" + jsonStr(text) +
                       ",\"voice\":\"" + voice + "\"}";
    std::vector<std::pair<std::string, std::string>> hs = {
        {"Authorization", "Bearer " + apiKey},
        {"Content-Type", "application/json"}};
    try {
        auto r = sc.request("POST", "/v1/audio/speech", hs, body, "api.openai.com", true, "", timeoutMs);
        if (r.code != 200 || r.body.size() < 200) {
            err = "OpenAI TTS HTTP " + std::to_string(r.code);
            return false;
        }
        audio = r.body;
        return true;
    } catch (std::exception& e) { err = std::string("ağ: ") + e.what(); return false; }
}

// ================================================================== ESPEAK
// Yerel/çevrimdışı: espeak-ng binary'si. Metni kabuk argümanı yerine
// -f dosyasından okut (tırnaklama derdi olmasın).
static bool espeakSpeak(const std::string& text, const std::string& lang,
                        int speed, int pitch, std::string& wav, std::string& err) {
    if (text.empty()) { err = "metin boş"; return false; }
    const char* tmpDir = std::getenv("TEMP");
    if (!tmpDir || !*tmpDir) tmpDir = "/tmp";
    std::string txtPath = std::string(tmpDir) + "/ttv_espeak_" + randHex(6) + ".txt";
    std::string wavPath = std::string(tmpDir) + "/ttv_espeak_" + randHex(6) + ".wav";
    { std::ofstream f(txtPath, std::ios::binary); f << text; }
    std::string cmd = "espeak-ng -v " + lang + " -s " + std::to_string(speed) +
                      " -p " + std::to_string(pitch) + " -f \"" + txtPath + "\" -w \"" + wavPath + "\"";
    int rc = std::system(cmd.c_str());
    std::remove(txtPath.c_str());
    if (rc != 0) { std::remove(wavPath.c_str()); err = "espeak-ng çalıştırılamadı (kurulu mu?)"; return false; }
    std::ifstream f(wavPath, std::ios::binary);
    std::string data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    std::remove(wavPath.c_str());
    if (data.size() < 200) { err = "espeak-ng boş üretti"; return false; }
    wav = data;
    return true;
}

// ================================================================== DEEPGRAM
// Aura-2 — $200 ücretsiz kredi (console.deepgram.com); EN sesleri, düşük gecikme.
static const char* DEEPGRAM_VOICES[] = {"aura-2-thalia-en", "aura-2-andromeda-en",
    "aura-2-asteria-en", "aura-apollo-en", "aura-arcas-en", "aura-amalthea-en", nullptr};
static bool deepgramSpeak(const std::string& text, const std::string& apiKey,
                           const std::string& voice, long timeoutMs,
                           std::string& audio, std::string& err) {
    if (apiKey.empty()) { err = "API anahtarı gerekli (--api-key, console.deepgram.com — $200 ücretsiz kredi)"; return false; }
    std::string v = voice.empty() ? "aura-2-thalia-en" : voice;
    jt::SslCore sc;
    if (!sc.connect("api.deepgram.com", 443, "", timeoutMs)) { err = "api.deepgram.com'a bağlanılamadı"; return false; }
    std::string body = "{\"text\":" + jsonStr(text.substr(0, 2000)) + "}";
    std::vector<std::pair<std::string, std::string>> hs = {
        {"Authorization", "Token " + apiKey},
        {"Content-Type", "application/json"}, {"Accept", "audio/*"}};
    try {
        auto r = sc.request("POST", "/v1/speak?model=" + v + "&encoding=mp3", hs, body,
                            "api.deepgram.com", true, "", timeoutMs);
        if (r.code != 200 || r.body.size() < 200) {
            err = "Deepgram HTTP " + std::to_string(r.code) + " (" + std::to_string(r.body.size()) + " bayt)";
            return false;
        }
        audio = r.body;
        return true;
    } catch (std::exception& e) { err = std::string("ağ: ") + e.what(); return false; }
}

// ============================================================== GOOGLECLOUD
// Google Cloud TTS — 1M karakter/ay ücretsiz kota (WaveNet); TR: tr-TR-Wavenet-A..E.
struct GcVoice { const char* name; const char* lc; const char* full; };
static const GcVoice GC_VOICES[] = {
    {"tr-wavenet-a", "tr-TR", "tr-TR-Wavenet-A"}, {"tr-wavenet-b", "tr-TR", "tr-TR-Wavenet-B"},
    {"tr-wavenet-c", "tr-TR", "tr-TR-Wavenet-C"}, {"tr-wavenet-d", "tr-TR", "tr-TR-Wavenet-D"},
    {"tr-wavenet-e", "tr-TR", "tr-TR-Wavenet-E"}, {"tr-standard", "tr-TR", "tr-TR-Standard-A"},
    {"en-neural-journey", "en-US", "en-US-Neural2-J"}, {"en-chirp3-hd", "en-US", "en-US-Chirp3-HD-Achird"},
    {nullptr, nullptr, nullptr}};
static bool googlecloudSpeak(const std::string& text, const std::string& apiKey,
                             const std::string& voice, double speed, long timeoutMs,
                             std::string& audio, std::string& err) {
    if (apiKey.empty()) { err = "API anahtarı gerekli (--api-key, console.cloud.google.com — 1M karakter/ay ücretsiz)"; return false; }
    std::string lc = "tr-TR", nm = "tr-TR-Wavenet-A";
    if (!voice.empty()) {
        nm = voice;
        for (auto* v = GC_VOICES; v->name; v++)
            if (voice == v->name) { nm = v->full; lc = v->lc; break; }
        if (nm == voice) lc = voice.size() >= 5 ? voice.substr(0, 5) : "en-US";
    }
    char sp[16]; snprintf(sp, sizeof(sp), "%.2f", speed < 0.25 ? 0.25 : (speed > 4.0 ? 4.0 : speed));
    std::string body = "{\"input\":{\"text\":" + jsonStr(text.substr(0, 4900)) +
                       "},\"voice\":{\"languageCode\":\"" + lc + "\",\"name\":\"" + nm +
                       "\"},\"audioConfig\":{\"audioEncoding\":\"MP3\",\"speakingRate\":" + sp + "}}";
    jt::SslCore sc;
    if (!sc.connect("texttospeech.googleapis.com", 443, "", timeoutMs)) { err = "texttospeech.googleapis.com'a bağlanılamadı"; return false; }
    std::vector<std::pair<std::string, std::string>> hs = {{"Content-Type", "application/json"}};
    try {
        auto r = sc.request("POST", "/v1/text:synthesize?key=" + apiKey, hs, body,
                            "texttospeech.googleapis.com", true, "", timeoutMs);
        if (r.code != 200) { err = "Google Cloud TTS HTTP " + std::to_string(r.code) + ": " + r.body.substr(0, 160); return false; }
        auto j = jt::Json::parse(r.body);
        const jt::Json* jc = j->get("audioContent");
        std::string raw;
        if (!jc || !jc->isStr() || !b64decode(jc->asStr(), raw) || raw.size() < 200) {
            err = "Google Cloud TTS boş/bozuk yanıt"; return false;
        }
        audio = raw;
        return true;
    } catch (std::exception& e) { err = std::string("ağ: ") + e.what(); return false; }
}

// ================================================================== motor kaydı
struct EngineInfo { const char* name; const char* tier; bool key; bool tr; const char* desc; };
static const EngineInfo ENGINES[] = {
    {"edge",       "S",  false, true,  "Microsoft Edge Nöral — anahtarsız, 315 ses/75 dil (TR: Ahmet, Emel)"},
    {"gemini",     "S",  true,  true,  "Google Gemini TTS — AI Studio ücretsiz kotası, 130+ dil, 30 stüdyo sesi"},
    {"elevenlabs", "S",  true,  true,  "ElevenLabs multilingual v2 — 10.000 kredi/ay ücretsiz"},
    {"openai",     "S",  true,  true,  "OpenAI TTS — ÜCRETLİ (~$15/1M karakter); ücretsiz kota yok"},
    {"googlecloud","S",  true,  true,  "Google Cloud TTS (WaveNet/Chirp3) — 1M karakter/ay ücretsiz kota; TR WaveNet A-E"},
    {"deepgram",   "A",  true,  false, "Deepgram Aura-2 — $200 ücretsiz kredi; EN sesleri, düşük gecikme"},
    {"groq",       "A",  true,  false, "Groq x CanopyLabs Orpheus — ücretsiz kota, EN/AR"},
    {"ttsmp3",     "A",  false, true,  "ttsmp3.com (AWS Polly; TR: Filiz) — anahtarsız, günlük kotalı"},
    {"gtranslate", "B+", false, true,  "Google Klasik TTS — anahtarsız, 40+ dil, robotik ton"},
    {"espeak",     "C",  false, true,  "eSpeak-NG — yerel/çevrimdışı, her dil, robotik"},
    {nullptr, nullptr, false, false, nullptr}};

static const char* AUTO_CHAIN[] = {"edge", "gtranslate", "ttsmp3", "espeak", nullptr};

static bool runEngine(const std::string& eng, const std::string& text,
                      const std::string& voiceIn, const std::string& langIn,
                      const std::string& apiKey, const std::string& model,
                      const std::string& style, const std::string& rate,
                      const std::string& pitch, double speed,
                      std::string& audio, std::string& ext, std::string& usedVoice,
                      std::string& err) {
    bool tr = langIn.empty() ? looksTurkish(text) : (langIn.rfind("tr", 0) == 0);
    if (eng == "edge") {
        std::string v = !voiceIn.empty() ? voiceIn : (tr ? "tr-TR-AhmetNeural" : "en-US-AriaNeural");
        if (edgeSpeak(text, v, rate, pitch, 60000, audio, err)) { ext = "mp3"; usedVoice = v; return true; }
        return false;
    }
    if (eng == "gtranslate") {
        std::string l = !langIn.empty() ? langIn : (tr ? "tr" : "en");
        if (googleSpeak(text, l, 30000, audio, err)) { ext = "mp3"; usedVoice = l; return true; }
        return false;
    }
    if (eng == "ttsmp3") {
        std::string v = !voiceIn.empty() ? voiceIn : (tr ? "Filiz" : "Brian");
        if (ttsmp3Speak(text, v, 30000, audio, err)) { ext = "mp3"; usedVoice = v; return true; }
        return false;
    }
    if (eng == "gemini") {
        std::string v = !voiceIn.empty() ? voiceIn : "Kore";
        if (geminiSpeak(text, apiKey, v, model, style, 120000, audio, err)) { ext = "wav"; usedVoice = v; return true; }
        return false;
    }
    if (eng == "groq") {
        std::string v = !voiceIn.empty() ? voiceIn : "troy";
        if (groqSpeak(text, apiKey, v, model, 120000, audio, err)) { ext = "wav"; usedVoice = v; return true; }
        return false;
    }
    if (eng == "elevenlabs") {
        std::string v = !voiceIn.empty() ? voiceIn : "Rachel";
        if (elevenSpeak(text, apiKey, v, model, 120000, audio, err)) { ext = "mp3"; usedVoice = v; return true; }
        return false;
    }
    if (eng == "openai") {
        std::string v = !voiceIn.empty() ? voiceIn : "alloy";
        if (openaiSpeak(text, apiKey, v, model, 120000, audio, err)) { ext = "mp3"; usedVoice = v; return true; }
        return false;
    }
    if (eng == "deepgram") {
        std::string v = !voiceIn.empty() ? voiceIn : "aura-2-thalia-en";
        if (deepgramSpeak(text, apiKey, v, 120000, audio, err)) { ext = "mp3"; usedVoice = v; return true; }
        return false;
    }
    if (eng == "googlecloud") {
        std::string v = !voiceIn.empty() ? voiceIn : (tr ? "tr-wavenet-a" : "en-neural-journey");
        if (googlecloudSpeak(text, apiKey, v, speed, 120000, audio, err)) { ext = "mp3"; usedVoice = v; return true; }
        return false;
    }
    if (eng == "espeak") {
        std::string l = !langIn.empty() ? langIn : (tr ? "tr" : "en");
        if (espeakSpeak(text, l, (int)(120 + 55 * speed), 50, audio, err)) { ext = "wav"; usedVoice = l; return true; }
        return false;
    }
    err = "bilinmeyen motor: " + eng;
    return false;
}

}  // namespace ttv

// ====================================================================== CLI
int main(int argc, char** argv) {
    using namespace ttv;
    jt::CurlInit curlInit;
#ifdef _WIN32
    jt::embeddedCaPemHook = []() -> const char* { return CA_BUNDLE_PEM; };
#endif

    jt::ArgParser ap("text_to_voice",
                     "TEXT_TO_VOICE v1.0.0 — ücretsiz TTS motorları tek araçta (TR dahil)");
    ap.addPos("text", "okunacak metin (boşsa --file / --stdin)", true);
    ap.add("--engine", "str", "auto", true, "motor: auto,edge,gemini,elevenlabs,openai,groq,ttsmp3,gtranslate,espeak");
    ap.add("--voice", "str", "", true, "ses adı (motora göre)");
    ap.add("--lang", "str", "", true, "dil kodu (gtranslate/espeak: tr, en...)");
    ap.add("--rate", "str", "", true, "Edge konuşma hızı (yüzde): +10, -15");
    ap.add("--pitch", "str", "", true, "Edge perde: +10, -20");
    ap.add("--speed", "double", "1.0", true, "hız çarpanı (espeak)");
    ap.add("--style", "str", "", true, "Gemini konuşma tarzı (cheerful, whispered...)");
    ap.add("--model", "str", "", true, "model adını elle seç (gemini/groq/elevenlabs/openai)");
    ap.add("--api-key", "str", "", true, "API anahtarı");
    ap.add("--api-key-env", "str", "", true, "anahtarı bu ortam değişkeninden oku");
    ap.add("--out", "str", "", true, "çıktı dosyası (öntanımlı: ses_<motor>.<uzantı>)");
    ap.add("--file", "str", "", true, "metni dosyadan oku");
    ap.add("--stdin", "flag", "", false, "metni stdin'den oku");
    ap.add("--json", "flag", "", false, "JSON çıktı");
    ap.add("--list-engines", "flag", "", false, "motor tablosunu göster");
    ap.add("--list-voices", "str", "", true, "motorun seslerini listele (edge: canlı)");
    ap.parse(argc, argv, "1.0.0");

    if (ap.hasFlag("list-engines")) {
        printf("%-12s %-4s %-9s %s\n", "MOTOR", "TIER", "ANAHTAR", "AÇIKLAMA");
        for (auto* e = ENGINES; e->name; e++)
            printf("%-12s %-4s %-9s %s\n", e->name, e->tier, e->key ? "gerekli" : "gerekmez", e->desc);
        printf("\nauto zinciri: edge -> gtranslate -> ttsmp3 -> espeak\n");
        return 0;
    }

    if (ap.has("list-voices")) {
        std::string eng = ap.get("list-voices");
        if (eng == "edge") {
            std::string body, err;
            if (!edgeVoices(body, err)) { fprintf(stderr, "hata: %s\n", err.c_str()); return 1; }
            auto j = jt::Json::parse(body);
            if (!j->isArr()) { fprintf(stderr, "hata: beklenmeyen yanıt\n"); return 1; }
            for (size_t i = 0; i < j->arr.size(); i++) {
                const jt::Json* v = j->arr[i].get();
                printf("%-28s %-8s %-6s %s\n",
                       v->get("ShortName")->asStrDef("").c_str(),
                       v->get("Locale")->asStrDef("").c_str(),
                       v->get("Gender")->asStrDef("").c_str(),
                       v->get("FriendlyName")->asStrDef("").c_str());
            }
            return 0;
        }
        if (eng == "gemini") { printf("%s\n", GEMINI_VOICES); return 0; }
        if (eng == "groq") { printf("troy hannah austin jess josh annamarie brian river\n"); return 0; }
        if (eng == "elevenlabs") {
            for (auto* v = ELEVEN_VOICES; v->name; v++) printf("%-12s %s\n", v->name, v->id);
            return 0;
        }
        if (eng == "openai") { printf("alloy ash ballad coral echo fable nova onyx sage shimmer verse\n"); return 0; }
        if (eng == "deepgram") { for (auto* v = DEEPGRAM_VOICES; *v; v++) printf("%s\n", *v); return 0; }
        if (eng == "googlecloud") { for (auto* v = GC_VOICES; v->name; v++) printf("%-16s %s\n", v->name, v->full); return 0; }
        printf("bu motor için sabit ses listesi yok — --voice ile dene\n");
        return 0;
    }

    // metni topla
    std::string text;
    auto pos = ap.getList("text");
    for (auto& p : pos) { if (!text.empty()) text += ' '; text += p; }
    if (ap.hasFlag("stdin")) {
        std::string line;
        while (std::getline(std::cin, line)) { text += line; text += '\n'; }
    } else if (ap.has("file")) {
        text = jt::readFile(ap.get("file"));
    } else if (text.empty()) {
        ap.error("metin verin: argüman / --file / --stdin");
    }
    while (!text.empty() && (text.back() == '\n' || text.back() == '\r' || text.back() == ' '))
        text.pop_back();
    if (text.empty()) { fprintf(stderr, "hata: metin boş\n"); return 2; }

    // API anahtarı çözümü
    std::string apiKey = ap.get("api-key");
    if (apiKey.empty() && ap.has("api-key-env")) {
        const char* env = ap.get("api-key-env").c_str();
        if (const char* v = std::getenv(env)) apiKey = v;
    }
    if (apiKey.empty()) {
        const char* envs[] = {"GEMINI_API_KEY", "GOOGLE_API_KEY", "GROQ_API_KEY",
                              "ELEVENLABS_API_KEY", "OPENAI_API_KEY", nullptr};
        for (int i = 0; envs[i]; i++) {
            const char* v = std::getenv(envs[i]);
            if (v && *v) { apiKey = v; break; }
        }
    }

    // motor zinciri (auto: edge → gtranslate → ttsmp3 → espeak)
    std::string engineArg = ap.get("engine");
    std::vector<std::string> chain;
    if (engineArg == "auto") {
        for (int i = 0; AUTO_CHAIN[i]; i++) chain.push_back(AUTO_CHAIN[i]);  // nullptr bekçi hariç
    } else chain.push_back(engineArg);

    auto t0 = std::chrono::steady_clock::now();
    std::string audio, ext, usedVoice, err;
    bool ok = false;
    std::string usedEngine;
    std::vector<std::pair<std::string, std::string>> tried;
    for (auto& eng : chain) {
        if (runEngine(eng, text, ap.get("voice"), ap.get("lang"), apiKey, ap.get("model"),
                      ap.get("style"), ap.get("rate"), ap.get("pitch"),
                      ap.getDblOr("speed", 1.0), audio, ext, usedVoice, err)) {
            ok = true;
            usedEngine = eng;
            break;
        }
        tried.push_back({eng, err});
    }
    long long ms = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(
                       std::chrono::steady_clock::now() - t0).count();

    if (!ok) {
        fprintf(stderr, "hata: %s\n", err.c_str());
        for (auto& t : tried) fprintf(stderr, "  -> %s: %s\n", t.first.c_str(), t.second.c_str());
        return 1;
    }

    std::string out = ap.get("out");
    if (out.empty()) out = "ses_" + usedEngine + "." + ext;
    { std::ofstream f(out, std::ios::binary); f << audio; }

    if (ap.hasFlag("json")) {
        printf("{\"ok\":true,\"engine\":\"%s\",\"voice\":\"%s\",\"ext\":\"%s\","
               "\"file\":\"%s\",\"bytes\":%lld,\"ms\":%lld}\n",
               usedEngine.c_str(), usedVoice.c_str(), ext.c_str(),
               out.c_str(), (long long)audio.size(), ms);
    } else {
        printf("[OK] motor=%s ses=%s dosya=%s (%lld bayt, %.1f sn)\n",
               usedEngine.c_str(), usedVoice.c_str(), out.c_str(), (long long)audio.size(),
               (double)ms / 1000.0);
        for (auto& t : tried)
            printf("  -> düşüldü: %s (%s)\n", t.first.c_str(), t.second.c_str());
    }
    return 0;
}
