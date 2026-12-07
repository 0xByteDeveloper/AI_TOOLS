/*
 * fakegpu.c — LD_PRELOAD GPU kimlik + readback imza katmanı (TUR-4)
 *
 * DİRENEN ŞEY NEDİR? (METHODS.md §4 kanıt zinciri)
 *   iphey'in whale/butterfly dedektörü Chrome motorlarını deviren TEK sinyal:
 *   WebGL'in gerçek RENDER imzası (SwiftShader/llvmpipe). JS katmanından
 *   fiziksel olarak değiştirilemez — canvas readback'i yazılım
 *   rasterizasyonunun parmak izini taşır; descriptor yaması gizleyemez.
 *
 * ANTİSİ (bu kütüphane — "dll olur" cevabı):
 *   Chrome --use-angle=gl ile SİSTEM GL'ine (Mesa/llvmpipe) zorlanır;
 *   LD_PRELOAD bu katmanı sarar ve işi ÇEKİRDEK seviyesine indirir:
 *     glGetString(GL_VENDOR/RENDERER/VERSION) → profil GPU'su
 *     glGetIntegerv(caps tablosu)             → NVIDIA masaüstü değerleri
 *     glReadPixels(...)                       → TOHUMLU deterministik
 *       pertürbasyon (varsayılan 2 bit): readback imzası bilinen
 *       yazılım-render hash'lerinden AYRIŞIR; FAKEGPU_SEED profil sabiti
 *       → ziyaretler arası TUTARLI (iphey 'inconsistent' tuzağına karşı).
 *   Sayfa JS'i hiçbir descriptor yaması GÖRMEZ — değerler GL katmanında
 *   doğar (JS tarafında maskelenme analizi imkânsızlaşır).
 *
 * KULLANIM
 *   gcc -shared -fPIC -O2 -o fakegpu.so fakegpu.c -ldl
 *   FAKEGPU_RENDERER="NVIDIA GeForce RTX 4090/PCIe/SSE2" \
 *   LD_PRELOAD=./fakegpu.so chrome --use-angle=gl ...
 *
 * ENV
 *   FAKEGPU_VENDOR     (varsayılan "NVIDIA Corporation")
 *   FAKEGPU_RENDERER   (varsayılan "NVIDIA GeForce RTX 4090/PCIe/SSE2")
 *   FAKEGPU_VERSION    (varsayılan "4.6.0 NVIDIA 566.36")
 *   FAKEGPU_SEED       (hex tohum; profil başına sabit — kalıcı profil!)
 *   FAKEGPU_NOISE_MASK (default 0x03 — görünmez ama hash kırıcı)
 *   FAKEGPU_LOG        (1 = stderr'e bir satır günlük)
 *
 * SINIR (dürüst belge):
 *   - Chrome'un DAHİLİ SwiftShader'ı statik bağlıdır, sistem kütüphanesinden
 *     geçmez → --use-angle=gl ŞARTtır (ANGLE'ın GL arka ucu sistem Mesa'ya
 *     gider: kanıt /tmp/gltest çıktısı "llvmpipe").
 *   - Uzantı listesi (glGetStringi) v1'de passthrough'dur; WebGL görünür
 *     uzantı filtresi stealth_js_v3'ün işi kalır (katmanlar tamamlayıcı).
 */

#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>

/* GL tipleri (header'sız — ABI kararlı) */
typedef unsigned int   GLenum;
typedef int            GLint;
typedef int            GLsizei;
typedef unsigned int   GLuint;
typedef unsigned char  GLubyte;
typedef unsigned char  GLboolean;

/* GL sabitleri */
#define GL_VENDOR               0x1F00
#define GL_RENDERER             0x1F01
#define GL_VERSION              0x1F02
#define GL_MAX_TEXTURE_SIZE     0x0D48
#define GL_MAX_VIEWPORT_DIMS    0x0D3A
#define GL_MAX_RENDERBUFFER_SIZE 0x84E8
#define GL_MAX_CUBE_MAP_TEX     0x851C
#define GL_MAX_COMBINED_TEX     0x8B4D
#define GL_MAX_TEX_UNITS        0x84E2
#define GL_STENCIL_BITS         0x0D57
#define GL_DEPTH_BITS           0x0D56
#define GL_MAX_VERTEX_ATTRIBS   0x8869
#define GL_RED_BITS             0x0D52
#define GL_GREEN_BITS           0x0D53
#define GL_BLUE_BITS            0x0D54
#define GL_ALPHA_BITS           0x0D55
#define GL_RGBA                0x1908
#define GL_UNSIGNED_BYTE       0x1401

/* ---- profil ----------------------------------------------------------- */
static const char *P_VENDOR, *P_RENDERER, *P_VERSION;
static uint32_t P_SEED = 0x9E3779B9u;
static uint32_t P_MASK = 0x03u;
static int P_LOG = 0;
static int P_INITED = 0;

static void fakegpu_init(void) {
    if (P_INITED) return;
    P_INITED = 1;
    P_VENDOR   = getenv("FAKEGPU_VENDOR");
    if (!P_VENDOR)   P_VENDOR   = "NVIDIA Corporation";
    P_RENDERER = getenv("FAKEGPU_RENDERER");
    if (!P_RENDERER) P_RENDERER = "NVIDIA GeForce RTX 4090/PCIe/SSE2";
    P_VERSION  = getenv("FAKEGPU_VERSION");
    if (!P_VERSION)  P_VERSION  = "4.6.0 NVIDIA 566.36";
    const char *s = getenv("FAKEGPU_SEED");
    if (s) P_SEED = (uint32_t)strtoul(s, NULL, 16);
    const char *m = getenv("FAKEGPU_NOISE_MASK");
    if (m) P_MASK = (uint32_t)strtoul(m, NULL, 0);
    const char *l = getenv("FAKEGPU_LOG");
    if (l && l[0] == '1') P_LOG = 1;
    if (P_LOG)
        fprintf(stderr, "[fakegpu] aktif: %s | %s | seed=%08x mask=%02x\n",
                P_VENDOR, P_RENDERER, P_SEED, P_MASK);
}

/* ---- xorshift32: (tohum, konum) → deterministik bayt ------------------ */
static uint32_t xs32(uint32_t x) {
    x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x;
}
static uint8_t noise_byte(uint32_t seed, int x, int y, int c) {
    uint32_t h = xs32(seed ^ (uint32_t)x * 7u ^
                      ((uint32_t)y << 7) ^ ((uint32_t)c * 13u));
    return (uint8_t)(h & 0xFF);
}

/* ---- orijinal çözümleme (dlsym zinciri) ------------------------------- */
static void *(*real_dlsym)(void *, const char *);

static void *resolve(const char *sym) {
    if (!real_dlsym) {
        real_dlsym = (void *(*)(void *, const char *))dlsym(RTLD_NEXT, "dlsym");
        if (!real_dlsym) _exit(127);
    }
    return real_dlsym(RTLD_NEXT, sym);
}

typedef const GLubyte *(*glGetString_t)(GLenum);
typedef void (*glGetIntegerv_t)(GLenum, GLint *);
typedef void (*glReadPixels_t)(GLint, GLint, GLsizei, GLsizei, GLenum,
                               GLenum, void *);

#define RGL(name) ((name ## _t)resolve(#name))

/* ---- glGetString ------------------------------------------------------ */
const GLubyte *glGetString(GLenum name) {
    fakegpu_init();
    if (name == GL_VENDOR)   return (const GLubyte *)P_VENDOR;
    if (name == GL_RENDERER) return (const GLubyte *)P_RENDERER;
    if (name == GL_VERSION)  return (const GLubyte *)P_VERSION;
    return RGL(glGetString)(name);
}

/* ---- glGetIntegerv: NVIDIA masaüstü caps tablosu ----------------------
 * (METHODS.md §4'te ölçülen llvmpipe↔NVIDIA sapmaları birebir kapatılır) */
void glGetIntegerv(GLenum pname, GLint *params) {
    fakegpu_init();
    if (!params) { RGL(glGetIntegerv)(pname, params); return; }
    switch (pname) {
    case GL_MAX_TEXTURE_SIZE:       params[0] = 32768; return;
    case GL_MAX_VIEWPORT_DIMS:       params[0] = 32768; params[1] = 32768; return;
    case GL_MAX_RENDERBUFFER_SIZE:   params[0] = 32768; return;
    case GL_MAX_CUBE_MAP_TEX:        params[0] = 32768; return;
    case GL_MAX_COMBINED_TEX:        params[0] = 32;    return;
    case GL_MAX_TEX_UNITS:           params[0] = 32;    return;
    case GL_STENCIL_BITS:            params[0] = 8;     return;
    case GL_DEPTH_BITS:              params[0] = 24;    return;
    case GL_RED_BITS: case GL_GREEN_BITS: case GL_BLUE_BITS:
                                     params[0] = 8;     return;
    case GL_ALPHA_BITS:              params[0] = 8;     return;
    case GL_MAX_VERTEX_ATTRIBS:      params[0] = 16;    return;
    default:
        RGL(glGetIntegerv)(pname, params);
        return;
    }
}

/* ---- glReadPixels: tohumlu deterministik pertürbasyon ----------------- */
void glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt,
                  GLenum type, void *data) {
    fakegpu_init();
    RGL(glReadPixels)(x, y, w, h, fmt, type, data);
    if (!data || w <= 0 || h <= 0) return;
    if (fmt == GL_RGBA && type == GL_UNSIGNED_BYTE) {
        uint8_t *p = (uint8_t *)data;
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++)
                for (int c = 0; c < 4; c++) {
                    size_t idx = ((size_t)(j * w + i)) * 4 + (size_t)c;
                    p[idx] ^= noise_byte(P_SEED, x + i, y + j, c) & P_MASK;
                }
    }
    /* diğer formatlar: passthrough (ANGLE readback yolu RGBA/UBYTE'dir) */
}
