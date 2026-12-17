// ============================================================================
// DEV_PLUS — up_upx.hpp
// UPX açıkıcı (unpacker): PE32(i386) + PE32+(amd64) + ELF32/64 — bayt-özdeş
// orijinal dosya rekonstrüksiyonu ("upx -d" eşdeğeri, C++17 sıfır bağımlılık).
//
// Biçim bilgisi: UPX (GPLv2+, github.com/upx/upx) src/pefile.cpp unpack0,
// src/p_lx_elf.cpp unpack, src/p_unix.cpp unpackExtent,
// src/packhead.cpp PackHeader — satır-satır port.
// ============================================================================
#pragma once
#include "up_algo.hpp"
#include <string>
#include <vector>

namespace thanos { namespace up {

// UPX PackHeader (32 bayt, v10+) — packhead.cpp ile birebir
struct UpxPh {
    int    version = -1, format = -1, method = -1, level = -1;
    uint32_t u_adler = 0, c_adler = 0, u_len = 0, c_len = 0, u_file_size = 0;
    int    filter = 0, filter_cto = 0, n_mru = 0;
    size_t buf_offset = 0;    // tarama penceresi içindeki konum
    bool   valid = false;
};

struct UpxResult {
    bool ok = false;
    std::string error;
    std::string detail;       // insan-okur özet (yöntem/filtre/boyutlar)
    UpxPh ph;
};

// ---- PE -------------------------------------------------------------
// Dosya UPX-packed PE mi? (canUnpack0 mantığı; ph doldurulur)
bool upx_pe_is_packed(const uint8_t* d, size_t n, UpxPh* ph = nullptr);
// Tam aç: out = orijinal dosya baytları (bayt-özdeş hedef)
bool upx_pe_unpack(const uint8_t* d, size_t n, std::vector<uint8_t>& out, UpxResult* r = nullptr);

// ---- ELF ------------------------------------------------------------
bool upx_elf_is_packed(const uint8_t* d, size_t n, UpxPh* ph = nullptr,
                       unsigned* overlayOffset = nullptr);
bool upx_elf_unpack(const uint8_t* d, size_t n, std::vector<uint8_t>& out, UpxResult* r = nullptr);

// ---- Otomatik -------------------------------------------------------
// PE/ELF ayırt eder; UPX değilse false + r->error açıklar.
bool upx_unpack_auto(const uint8_t* d, size_t n, std::vector<uint8_t>& out, UpxResult* r = nullptr);

// ---- dahili yardımcılar (up_upx_*.cpp arasında paylaşılıyor) ---------
namespace upxint {
    // PackHeader'ı pencerede ara ve doğrula (packhead.cpp decodePackHeaderFromBuf)
    bool find_pack_header(const uint8_t* win, size_t winLen, UpxPh* ph);
    // yöntem → çözücü dağıtımı (NRV2B/D/E + LZMA); boyut doğrulamalı
    bool decompress_block(int method, const uint8_t* src, size_t srcLen,
                           uint8_t* dst, size_t dstLen, std::string* err);
    // b_info (12 bayt): sz_unc, sz_cpr, b_method, b_ftid, b_cto8
    struct BInfo { uint32_t sz_unc, sz_cpr; uint8_t b_method, b_ftid, b_cto8, _; };
    inline BInfo rd_binfo(const uint8_t* p) {
        BInfo b; b.sz_unc = rd32(p); b.sz_cpr = rd32(p+4);
        b.b_method = p[8]; b.b_ftid = p[9]; b.b_cto8 = p[10]; b._ = p[11]; return b;
    }
    inline uint32_t alignUp(uint32_t v, uint32_t a) { return a ? ((v + a - 1) / a) * a : v; }
}

}} // namespace
