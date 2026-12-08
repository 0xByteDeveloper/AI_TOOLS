/* fakegpu_gl.c — GPU ÇEKEN POİNTER HOOK'U (TUR-7 / x1)
 * =====================================================================
 * "GPU'yu çeken pointerı hooklayıp kendi istediğini yazdırma" emri.
 *
 * LD_PRELOAD katmanı (webrtc_shield.c mimarisiyle aynı aile):
 *   1) DOĞRUDAN ÇAĞRI interposition: glGetString / glGetStringi
 *      sembolleri bu kütüphaneden çözülür (linker kuralı: preload önce).
 *   2) POİNTER ÇÖZÜMÜ hook'u: glXGetProcAddress / glXGetProcAddressARB
 *      trampolineleri — tarayıcılar (ANGLE, WebRender, eklentiler) GL
 *      fonksiyonlarını ÇÖZÜLMÜŞ POİNTER üzerinden çağırır; cevap olarak
 *      persona yazan trampoline döndürülür.
 *   3) Mesa/llvmpipe İZ SİLME: GL_EXTENSIONS + glGetStringi +
 *      glXQueryExtensionsString'deki GL_MESA_x, llvmpipe, swrast, zink,
 *      virgl ihbarcıları kazınır ("ne sızdırıyorsa parçala").
 *
 * Persona (varsayılan) — motor kişiliğiyle AYNI hikâye (sannysoft geçen
 * v5 zayıf-makine personası): GL_VENDOR="Google Inc. (Intel)",
 * GL_RENDERER="ANGLE (Intel, Intel(R) HD Graphics 400 Direct3D11 ...)".
 * Env kapıları: FAKEGL_VENDOR / FAKEGL_RENDERER / FAKEGL_VERSION /
 * FAKEGL_GLSL / FAKEGL_STRIP(0|1) / FAKEGL_DISABLE / FAKEGL_LOG.
 *
 * Derleme:  gcc -shared -fPIC -O2 -o fakegpu_gl.so fakegpu_gl.c -ldl
 * Kullanım: LD_PRELOAD=$PWD/fakegpu_gl.so <program>
 * Kanıt:    scripts/test_fakegpu_gl.c (A/B + poiyala yolu + iz sayacı)
 */
#include <dlfcn.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- GL/GLX sabitleri (başlıksız ABI değerleri) -------------------- */
#define GL_VENDOR_          0x1F00
#define GL_RENDERER_        0x1F01
#define GL_VERSION_         0x1F02
#define GL_EXTENSIONS_      0x1F03
#define GL_SHADING_LANG_V_  0x8B8C
#define GL_NUM_EXTENSIONS_  0x821D
#define GL_MAX_TEXTURE_SZ_  0x0D33

typedef const unsigned char *(*StrFn)(unsigned int);
typedef const unsigned char *(*StrIdxFn)(unsigned int, unsigned int);
typedef void (*GetIntFn)(unsigned int, int *);

static const char *P_VENDOR   = "Google Inc. (Intel)";
static const char *P_RENDERER =
    "ANGLE (Intel, Intel(R) HD Graphics 400 Direct3D11 vs_5_0 ps_5_0, D3D11)";
static const char *P_VERSION =
    "OpenGL ES 3.2.0 (ANGLE 2.717.99.0.11e5a1a51e7d)";
static const char *P_GLSL    =
    "OpenGL ES GLSL ES 3.20 (ANGLE 2.717.99.0.11e5a1a51e7d)";

static int strip_mesa = -1;

static int fakegl_enabled(void) { return getenv("FAKEGL_DISABLE") ? 0 : 1; }

static void persona_init(void)
{
    const char *e;
    if ((e = getenv("FAKEGL_VENDOR")))   P_VENDOR   = e;
    if ((e = getenv("FAKEGL_RENDERER"))) P_RENDERER = e;
    if ((e = getenv("FAKEGL_VERSION")))  P_VERSION  = e;
    if ((e = getenv("FAKEGL_GLSL")))     P_GLSL     = e;
    if (strip_mesa < 0)
        strip_mesa = (e = getenv("FAKEGL_STRIP")) ? !!atoi(e) : 1;
}

/* ---- gerçek semboller ---------------------------------------------- */
static StrFn    real_glGetString;
static StrIdxFn real_glGetStringi;
static GetIntFn real_glGetIntegerv;
static void *(*real_glx_get_proc)(const char *);
static const char *(*real_glx_query_ext)(void *, int);

static void *get_real(const char *name)
{
    void *h = dlsym(RTLD_NEXT, name);
    if (!h && getenv("FAKEGL_LOG"))
        fprintf(stderr, "[fakegpu_gl] RTLD_NEXT boş: %s\n", name);
    return h;
}

/* ---- iz ayıklayıcı: Mesa/llvmpipe ihbarcıları ----------------------- */
static int is_leak_token(const char *tok)
{
    static const char *bad[] = { "MESA", "mesa", "llvmpipe", "swrast",
                                 "zink", "virgl", "softpipe", "SOFTPIPE",
                                 "SOFT", NULL };
    for (int i = 0; bad[i]; i++)
        if (strstr(tok, bad[i])) return 1;
    return 0;
}

static int count_leaks(const char *list)
{
    int n = 0;
    if (!list) return 0;
    const char *p = list;
    while (*p) {
        while (*p == ' ') p++;
        const char *s = p;
        while (*p && *p != ' ') p++;
        if (p > s) {
            char tok[256];
            size_t l = (size_t)(p - s);
            if (l > sizeof(tok) - 1) l = sizeof(tok) - 1;
            memcpy(tok, s, l); tok[l] = 0;
            if (is_leak_token(tok)) n++;
        }
    }
    return n;
}

/* boşlukla ayrılmış listeyi kazınmış olarak döndür (statik tampon) */
static const char *strip_ext_list(const char *in)
{
    static char buf[32768];
    size_t o = 0;
    if (!in) return in;
    const char *p = in;
    while (*p) {
        while (*p == ' ') p++;
        const char *s = p;
        while (*p && *p != ' ') p++;
        size_t len = (size_t)(p - s);
        if (!len) continue;
        char tok[256];
        if (len > sizeof(tok) - 1) len = sizeof(tok) - 1;
        memcpy(tok, s, len); tok[len] = 0;
        if (strip_mesa && is_leak_token(tok)) {
            if (getenv("FAKEGL_LOG"))
                fprintf(stderr, "[fakegpu_gl] iz kazındı: %s\n", tok);
            continue;
        }
        if (o && o < sizeof(buf) - 2) buf[o++] = ' ';
        if (o + len < sizeof(buf) - 1) { memcpy(buf + o, tok, len); o += len; }
        else break;
    }
    buf[o] = 0;
    return buf;
}

/* ---- 1) DOĞRUDAN interposition -------------------------------------- */
const unsigned char *glGetString(unsigned int name)
{
    if (!real_glGetString) real_glGetString = (StrFn)get_real("glGetString");
    if (!real_glGetString) return (const unsigned char *)"";
    if (!fakegl_enabled()) return real_glGetString(name);

    switch (name) {
    case GL_VENDOR_:       persona_init();
        if (getenv("FAKEGL_LOG")) fprintf(stderr, "[fakegpu_gl] VENDOR\n");
        return (const unsigned char *)P_VENDOR;
    case GL_RENDERER_:     persona_init();
        if (getenv("FAKEGL_LOG")) fprintf(stderr, "[fakegpu_gl] RENDERER\n");
        return (const unsigned char *)P_RENDERER;
    case GL_VERSION_:      persona_init();
        return (const unsigned char *)P_VERSION;
    case GL_SHADING_LANG_V_: persona_init();
        return (const unsigned char *)P_GLSL;
    case GL_EXTENSIONS_: {
        const unsigned char *r = real_glGetString(name);
        persona_init();
        return (const unsigned char *)strip_ext_list((const char *)r);
    }
    default:
        return real_glGetString(name);
    }
}

/* glGetStringi(GL_EXTENSIONS, i): temizlenmiş görünür n. token */
const unsigned char *glGetStringi(unsigned int name, unsigned int index)
{
    if (!real_glGetStringi) real_glGetStringi = (StrIdxFn)get_real("glGetStringi");
    if (!real_glGetStringi) return (const unsigned char *)"";
    if (!fakegl_enabled() || name != GL_EXTENSIONS_)
        return real_glGetStringi(name, index);
    persona_init();

    int nreal = 0;
    if (!real_glGetIntegerv)
        real_glGetIntegerv = (GetIntFn)get_real("glGetIntegerv");
    if (real_glGetIntegerv) real_glGetIntegerv(GL_NUM_EXTENSIONS_, &nreal);
    if (nreal <= 0) return (const unsigned char *)"";

    /* temiz token listesi önbelleği (uzantı seti süreç ömründe sabittir) */
    static char cache[32768];
    static int  cache_n = -1;
    if (cache_n != nreal) {
        int out = 0;
        for (int i = 0; i < nreal; i++) {
            const unsigned char *e = real_glGetStringi(GL_EXTENSIONS_, i);
            if (!e) continue;
            if (strip_mesa && is_leak_token((const char *)e)) continue;
            int l = (int)strlen((const char *)e);
            if (out + l + 1 < (int)sizeof(cache)) {
                if (out) cache[out++] = ' ';
                memcpy(cache + out, e, l); out += l;
            }
        }
        cache[out] = 0;
        cache_n = nreal;
    }
    static char tok[256];
    int seen = 0;
    const char *p = cache;
    while (*p) {
        const char *s = p;
        while (*p && *p != ' ') p++;
        if (seen == (int)index) {
            size_t l = (size_t)(p - s);
            if (l > sizeof(tok) - 1) l = sizeof(tok) - 1;
            memcpy(tok, s, l); tok[l] = 0;
            return (const unsigned char *)tok;
        }
        seen++;
        if (*p) p++;
    }
    return (const unsigned char *)"";
}

/* GL_MAX_TEXTURE_SIZE üst kırpma (persona caps 16384 = HD 400 sınıfı) */
void glGetIntegerv(unsigned int name, int *out)
{
    if (!real_glGetIntegerv) real_glGetIntegerv = (GetIntFn)get_real("glGetIntegerv");
    if (!real_glGetIntegerv || !out) return;
    real_glGetIntegerv(name, out);
    if (fakegl_enabled() && name == GL_MAX_TEXTURE_SZ_
        && getenv("FAKEGL_CLAMP_MAXTEX") && *out > 16384)
        *out = 16384;
}

/* ---- 2) POİNTER ÇÖZÜMÜ hook'u (x1'in kalbi) ------------------------ */
void *glXGetProcAddress(const char *name)
{
    if (!real_glx_get_proc)
        real_glx_get_proc = dlsym(RTLD_NEXT, "glXGetProcAddress");
    if (name && fakegl_enabled()
        && (!strcmp(name, "glGetString") || !strcmp(name, "glGetStringi"))) {
        if (getenv("FAKEGL_LOG"))
            fprintf(stderr, "[fakegpu_gl] POİNTER hook: %s → trampoline\n",
                    name);
        return !strcmp(name, "glGetString") ? (void *)glGetString
                                            : (void *)glGetStringi;
    }
    if (real_glx_get_proc) return real_glx_get_proc(name);
    return NULL;
}

void *glXGetProcAddressARB(const char *name)
{
    /* aynı davranış (ARB varyantı) */
    return glXGetProcAddress(name);
}

/* ---- 3) GLX sunucu string'i: GLX_MESA_* kazınır -------------------- */
const char *glXQueryExtensionsString(void *dpy, int screen)
{
    if (!real_glx_query_ext)
        real_glx_query_ext = (const char *(*)(void *, int))
            get_real("glXQueryExtensionsString");
    if (!real_glx_query_ext) return "";
    const char *r = real_glx_query_ext(dpy, screen);
    if (!r || !fakegl_enabled()) return r;
    persona_init();
    return strip_ext_list(r);
}

/* ---- ctor ------------------------------------------------------------ */
__attribute__((constructor))
static void fakegl_ctor(void)
{
    real_glGetString    = (StrFn)get_real("glGetString");
    real_glGetStringi   = (StrIdxFn)get_real("glGetStringi");
    real_glGetIntegerv  = (GetIntFn)get_real("glGetIntegerv");
    real_glx_get_proc   = dlsym(RTLD_NEXT, "glXGetProcAddress");
    real_glx_query_ext  = (const char *(*)(void *, int))
        get_real("glXQueryExtensionsString");
    persona_init();
    if (getenv("FAKEGL_LOG"))
        fprintf(stderr, "[fakegpu_gl] ctor OK (strip=%d renderer='%s')\n",
                strip_mesa, P_RENDERER);
}
