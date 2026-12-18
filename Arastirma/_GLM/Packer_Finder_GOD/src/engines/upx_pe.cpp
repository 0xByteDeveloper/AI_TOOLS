// ============================================================================
// PackerFinderGOD — engines/upx_pe.cpp
// UPX-PE statik analiz + açma YARDIMI (dump-assist).
// UPX PE paket düzeni (upx src, PackPE): EP stub → call →
//   l_info { l_checksum(4) l_magic(4)="UPX!" l_lsize(4) l_version(4) l_format(4) }
//   p_info { p_progid(4) p_filesize(4) p_blocksize(4) }
//   b_info { b_n_mru(2) b_filter(2) b_filter_cto(1) _unused(1) b_method(1) b_level(1) + b_adler(4)/b_len(4) sırası sürüme göre
// Bunun ardından sıkıştırılmış bloklar.
//
// KAPSAM (dürüst): bu modul (1) UPX packheader'ı ayrıştırıp sürüm/yöntem/seviye
// KANITI üretir; (2) ilk sıkıştırılmış bloğu NRV2B/D/E (8/LE16/LE32) ile
// SINIR-GÜVENLİ açıp boyut kanıtı üretir; (3) açılan ham bloğu --unpack ile
// diske yazar. TAM PE yeniden kurma (import/TLS/resource rebuild) bilinçli
// olarak YOK — docs/ROADMAP_GOD_SSS.md'de dinamik-dump köprüsüyle planlıdır.
// [güvenlik] eski up_upx_pe.cpp'deki rebuildImports yetersiz sınır kontrolleri
// bu modüle taşınmadı; yalnız sınır-kontrollü okumalar yapılır.
// ============================================================================
#include "engines/upx_pe.hpp"
#include "engines/nrv.hpp"
#include <cstring>
#include <cstdio>

namespace pfg { namespace up {


static inline uint32_t rd32(const uint8_t* p) {
    return (uint32_t)(p[0] | (p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
}
static inline uint16_t rd16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }

// UPX method haritası (upx/src/conf.h M_*)
static const char* methodStr(uint8_t m) {
    switch (m) {
        case 2:  return "NRV2B_LE32";
        case 3:  return "NRV2D_LE32";
        case 4:  return "NRV2E_LE32";
        case 5:  return "jcalg/lzma-eski";
        case 6:  return "NRV2B_8";
        case 7:  return "NRV2D_8";
        case 8:  return "NRV2E_8";
        case 9:  return "NRV2B_LE16";
        case 10: return "NRV2D_LE16";
        case 11: return "NRV2E_LE16";
        case 14: return "LZMA";
        default: return "bilinmeyen";
    }
}

// EP'den UPX! sihrini bul (stub içindeki mov/call zincirini izlemeden güvenli
// tarama: EP bölümü başında 0x200 baytta "UPX!" ara; ardından l_info+p_info+b_info)
UpxInfo upxPeParse(const uint8_t* d, size_t n, size_t epOff, bool is64) {
    UpxInfo ui;
    if (!d || epOff == (size_t)-1 || epOff + 32 > n) return ui;
    size_t lim = std::min(n, epOff + 0x400);
    for (size_t o = epOff; o + 32 <= lim; o++) {
        if (memcmp(d + o, "UPX!", 4) != 0) continue;
        ui.found = true;
        ui.lfanewOff = (uint32_t)o;
        ui.version = rd32(d + o + 8);
        ui.format  = rd32(d + o + 12);
        ui.is32 = !is64;
        // p_info l_info'nun 20 baytı hemen ardından (bazı varyantlarda 4-8 bayt ofsetle denenir)
        for (size_t po = o + 20; po + 32 <= std::min(n, o + 0x80); po += 4) {
            uint32_t progid = rd32(d + po);
            uint32_t fsize  = rd32(d + po + 4);
            uint32_t bsize  = rd32(d + po + 8);
            (void)progid;
            if (fsize && fsize < (32u << 20) && bsize && bsize < (32u << 20) && bsize <= fsize) {
                ui.originalSize = fsize;
                ui.blocksize = bsize;
                // b_info: 8 bayt sabit başlık sonra b_method/b_level
                size_t bo = po + 12;
                if (bo + 8 <= n) {
                    uint8_t m = d[bo + 6];
                    uint8_t lv = d[bo + 7];
                    if (m >= 2 && m <= 14) { ui.method = m; ui.level = lv; }
                }
                break;
            }
        }
        ui.methodStr = methodStr(ui.method);
        char vb[32];
        snprintf(vb, sizeof vb, "UPX %u.%u.%u", (ui.version >> 16) & 0xFF,
                 (ui.version >> 8) & 0xFF, ui.version & 0xFF);
        ui.versionStr = vb;
        if (ui.version >= 45 && ui.version < 50) ui.versionStr = "UPX 4.x";
        else if (ui.version >= 50) ui.versionStr = "UPX 5.x";
        else if (ui.version >= 40) ui.versionStr = "UPX 3.9x";
        else if (ui.version >= 30) ui.versionStr = "UPX 3.x";
        return ui;
    }
    return ui;
}

// ilk bloğu açma yardımı — method haritalaması nrvDecompress'e
UnpackResult upxFirstBlock(const uint8_t* d, size_t n, const UpxInfo& ui,
                            size_t expectedOut) {
    UnpackResult r;
    r.algo = "UPX-block";
    if (!ui.found) { r.error = "UPX packheader yok"; return r; }
    size_t bStart = ui.lfanewOff + 20 + 12 + 12;   // l_info+p_info+b_info sabitleri
    if (bStart >= n) { r.error = "blok ofseti dosya disinda"; return r; }
    int method, bitOrder;
    switch (ui.method) {
        case 2:  method = 0; bitOrder = 2; break;
        case 3:  method = 1; bitOrder = 2; break;
        case 4:  method = 2; bitOrder = 2; break;
        case 6:  method = 0; bitOrder = 0; break;
        case 7:  method = 1; bitOrder = 0; break;
        case 8:  method = 2; bitOrder = 0; break;
        case 9:  method = 0; bitOrder = 1; break;
        case 10: method = 1; bitOrder = 1; break;
        case 11: method = 2; bitOrder = 1; break;
        case 14: r.error = "LZMA blogu: statik acma YOL HARITASI'nda (bu surum desteklemez)"; return r;
        default: r.error = "bilinmeyen UPX method"; return r;
    }
    UnpackResult nr = nrvDecompress(method, bitOrder, d + bStart, n - bStart,
                                    expectedOut ? expectedOut : ui.blocksize,
                                    ui.blocksize ? ui.blocksize : (8u << 20));
    if (nr.ok) {
        char b[160];
        snprintf(b, sizeof b, "UPX %s / %s: ilk blogun statik acilisi — %zu bayt "
                 "(orijinal dosya boyutu kanidi: %u)", ui.versionStr.c_str(),
                 nr.algo.c_str(), nr.out.size(), ui.originalSize);
        nr.detail = b;
        return nr;
    }
    r.error = nr.error;
    r.out = std::move(nr.out);
    return r;
}

}} // namespace pfg::up
