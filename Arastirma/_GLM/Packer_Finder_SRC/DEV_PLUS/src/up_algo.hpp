// ============================================================================
// DEV_PLUS — up_algo.hpp
// THANOS_PLUS_HARDCORE_FULL_CPP DEV_PLUS v1.0 — "AVENGERS GOD MOD SSS TIER"
//
// UNPACK motoru algoritma çekirdeği (C++17, sıfır harici bağımlılık):
//   * adler32 (zlib-uyumlu) — UPX PackHeader sağlaması
//   * NRV2B / NRV2D / NRV2E açıcıları (8 / le16 / le32 bit-akışları)
//     — UCL 1.03 (Markus F.X.J. Oberhumer, GPLv2+) birebir portu
//       ref/ucl-1.03/src/n2b_d.c, n2d_d.c, n2e_d.c, getbit.h
//   * LZMA1 kod çözücü (aralık-kodlayıcı, sözlük=çıktı tamponu)
//     — UPX 2-bayt özellik biçimi: bayt0=(lc+lp)<<3|pb, bayt1=lp<<4|lc
//       ref/upx-HEAD/src/compress/compress_lzma.cpp:402 upx_lzma_decompress
//   * UPX filtre kaldırıcıları (unfilter): ct16/ct32/sw16/sw32/sub/cto/ctoj/ctok
//     — ref/upx-HEAD/src/filter/* birebir tablo eşlemesi (filter_impl.cpp)
//   * DEFLATE inflate — v4.0 tools/pipe/ziparc.hpp Inflator (RFC 1951)
// ============================================================================
#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>

namespace thanos { namespace up {

// ---------------------------------------------------------------- adler32
uint32_t adler32(const uint8_t* p, size_t n, uint32_t init = 1);

// ---------------------------------------------------------------- NRV2 ailesi
// Dönüş: 0 = tamam. *dstLen = üretilen bayt sayısı.
enum class BitStream : int { B8 = 0, LE16 = 1, LE32 = 2 };
int nrv2b_decompress(BitStream bs, const uint8_t* src, size_t srcLen,
                     uint8_t* dst, size_t* dstLen);
int nrv2d_decompress(BitStream bs, const uint8_t* src, size_t srcLen,
                     uint8_t* dst, size_t* dstLen);
int nrv2e_decompress(BitStream bs, const uint8_t* src, size_t srcLen,
                     uint8_t* dst, size_t* dstLen);

// ---------------------------------------------------------------- LZMA1
// UPX-özellikli ham LZMA1: bitiş işaretçisi YOK (allowEndMark=false),
// tam *dstLen üretilince durur. Sözlük: çıktı tamponunun kendisi.
// allowEndMark=true: .lzma (bilinmeyen boyut) — bitiş işaretinde durur.
struct LzmaProps { unsigned pb = 2, lp = 0, lc = 3; };
bool lzma1_decode(const uint8_t* src, size_t srcLen, uint8_t* dst, size_t* dstLen,
                  const LzmaProps& props, bool allowEndMark = false);
// UPX'in 2 baytlık özellik önünden çözümleme; false = bozuk.
bool lzma_props_from_upx2(uint8_t b0, uint8_t b1, LzmaProps* out);

// ---------------------------------------------------------------- DEFLATE
// ziparc.hpp Inflator'una sarmalayıcı (PyInstaller/asar için)
bool deflate_inflate(const uint8_t* src, size_t srcLen, std::vector<uint8_t>& out);

// ---------------------------------------------------------------- UPX filtreleri
// UPX Filter::unfilter birebir kapısı. addvalue = filtre bölgesinin
// başlangıç RVA'sı eksi bölüm tabanı (kod tabanı - rvamin).
bool upx_unfilter(uint8_t* buf, size_t len, int filterId, uint8_t cto, unsigned addvalue);

// ---------------------------------------------------------------- yardımcılar
inline uint16_t rd16(const uint8_t* p) { uint16_t v; memcpy(&v, p, 2); return v; }
inline uint32_t rd32(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }
inline uint64_t rd64(const uint8_t* p) { uint64_t v; memcpy(&v, p, 8); return v; }
inline void wr16(uint8_t* p, uint16_t v) { memcpy(p, &v, 2); }
inline void wr32(uint8_t* p, uint32_t v) { memcpy(p, &v, 4); }
inline void wr64(uint8_t* p, uint64_t v) { memcpy(p, &v, 8); }
inline uint32_t getbe32(const uint8_t* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
}
inline uint16_t getbe16(const uint8_t* p) { return uint16_t((p[0] << 8) | p[1]); }
inline void setbe32(uint8_t* p, uint32_t v) {
    p[0] = uint8_t(v >> 24); p[1] = uint8_t(v >> 16); p[2] = uint8_t(v >> 8); p[3] = uint8_t(v);
}

}} // namespace
