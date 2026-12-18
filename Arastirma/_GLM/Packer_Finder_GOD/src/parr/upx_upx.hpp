// ============================================================================
// PackerFinderGOD v1.1.0 — parr/upx_upx.hpp  [PARITY RESTORATION]
// DEV_PLUS up_upx.hpp portu: UPX PackHeader + açıcı API tanımları.
// v1.1.0 kapsamı: TAM statik açıcılar — ELF (upx_elf.cpp) + PE (upx_pe.cpp);
// v1.0.0 src/engines/upx_pe.cpp yalnız kanıt/parse yardımı olarak kalır.
// Kaynak: UPX (GPLv2+, github.com/upx/upx) — packhead.cpp/p_lx_elf.cpp/p_unix.cpp
// ve pefile.cpp (rebuildImports/Relocs/Exports — DEV_PLUS portu).
// ============================================================================
#pragma once
#include "up_algo.hpp"
#include <string>
#include <vector>

namespace parr { namespace up {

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
    std::string detail;
    UpxPh ph;
};

// ---- ELF ------------------------------------------------------------
bool upx_elf_is_packed(const uint8_t* d, size_t n, UpxPh* ph = nullptr,
                       unsigned* overlayOffset = nullptr);
bool upx_elf_unpack(const uint8_t* d, size_t n, std::vector<uint8_t>& out, UpxResult* r = nullptr);

// ---- PE ------------------------------------------------------------
// [14/14 PARITY] DEV_PLUS up_upx_pe.cpp portu ("upx -d" bayt-özdeşi hedefi):
// PackHeader UPX1 penceresinde (rawptr-64, 1024B) aranır; tek sıkıştırılmış
// akış (c_len→u_len) u_adler ile doğrulanır; extra_info'dan imports/
// relocs/exports yeniden kurulur; overlay taşınır.
bool upx_pe_is_packed(const uint8_t* d, size_t n, UpxPh* ph = nullptr);
bool upx_pe_unpack(const uint8_t* d, size_t n, std::vector<uint8_t>& out, UpxResult* r = nullptr);

// ---- dahili yardımcılar (upx_elf.cpp içinde; upx_pe.cpp de kullanır) ---
namespace upxint {
    bool find_pack_header(const uint8_t* win, size_t winLen, UpxPh* ph);
    bool decompress_block(int method, const uint8_t* src, size_t srcLen,
                           uint8_t* dst, size_t dstLen, std::string* err);
    struct BInfo { uint32_t sz_unc, sz_cpr; uint8_t b_method, b_ftid, b_cto8, _; };
    inline BInfo rd_binfo(const uint8_t* p) {
        BInfo b; b.sz_unc = rd32(p); b.sz_cpr = rd32(p+4);
        b.b_method = p[8]; b.b_ftid = p[9]; b.b_cto8 = p[10]; b._ = p[11]; return b;
    }
    inline uint32_t alignUp(uint32_t v, uint32_t a) { return a ? ((v + a - 1) / a) * a : v; }
}

}} // namespace parr
