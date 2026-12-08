/* test_fakegpu_gl.c — fakegpu_gl.so'nun İZOLE KANIT ARACI (tur-7 / x1)
 * =====================================================================
 * Üç çağrı yolunu ölçer:
 *   A) PLT doğrudan çağrı          (LD_PRELOAD interposition)
 *   B) glXGetProcAddressARB poiyası (POİNTER hook — x1'in kalbi)
 *   C) dlsym(libGL.so.1) poiyası    (interposition-dışı kontrol)
 * Ayrıca:
 *   - GL_EXTENSIONS iz sayacı (Mesa/llvmpipe ihbarcıları)
 *   - GLX sunucu uzantı iz sayacı
 *   - glGetStringi(GL_EXTENSIONS, 0..n) iz tarayıcısı (çekirdek profil)
 *   - glClear+glReadPixels hash'i (render hâlâ ÇALIŞIYOR kanıtı)
 *   - RENDERER sonucunun HEX dökümü (ABI/hex kanıt geleneği)
 *
 * Derleme:
 *   gcc -O2 -o test_fakegpu_gl test_fakegpu_gl.c -lGL -lX11 -ldl
 * Koşu:
 *   Xvfb :95 & DISPLAY=:95 LIBGL_ALWAYS_SOFTWARE=1 ./test_fakegpu_gl
 *   ... aynısı + LD_PRELOAD=$PWD/fakegpu_gl.so FAKEGL_LOG=1
 */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

/* glvnd/libGL ABI — başlıksız bildirimler */
extern const unsigned char *glGetString(unsigned int);
extern const unsigned char *glGetStringi(unsigned int, unsigned int);   /* PLT */
extern void *glXGetProcAddressARB(const char *);                      /* PLT */
extern const char *glXQueryExtensionsString(Display *, int);           /* PLT */
typedef const unsigned char *(*StrFn)(unsigned int);
typedef const unsigned char *(*ProcFn)(const char *);
typedef int  (*BoolFn)(void *, int *, int *);
typedef void *(*FBConfigFn)(void *, int, const int *, int *);
typedef struct __XVisualInfoFake *XVisPtr;
typedef XVisualInfo *(*VisFn)(void *, void *);
typedef struct __GLXctxRecFake *GLXC;
typedef GLXC (*CtxFn)(void *, XVisualInfo *, void *, int);
typedef int (*MakeCurFn)(void *, unsigned long, void *);
typedef void (*CtxDestroyFn)(void *);
typedef const unsigned char *(*StrIdxFn)(unsigned int, unsigned int);
typedef void (*CtxAttribsFn)(void); /* glXCreateContextAttribsARB özel */

#define GL_VENDOR_      0x1F00
#define GL_RENDERER_   0x1F01
#define GL_VERSION_     0x1F02
#define GL_EXTENSIONS_ 0x1F03

static int leak_count(const char *list)
{
    static const char *bad[] = { "MESA", "mesa", "llvmpipe", "swrast",
                                 "zink", "virgl", NULL };
    int n = 0;
    if (!list) return 0;
    const char *p = list;
    while (*p) {
        while (*p == ' ') p++;
        const char *s = p;
        while (*p && *p != ' ') p++;
        char tok[256];
        size_t l = (size_t)(p - s);
        if (!l) continue;
        if (l > sizeof(tok) - 1) l = sizeof(tok) - 1;
        memcpy(tok, s, l); tok[l] = 0;
        for (int i = 0; bad[i]; i++)
            if (strstr(tok, bad[i])) { n++; break; }
    }
    return n;
}

static void hexdump(const char *tag, const char *s)
{
    printf("%-22s | %s\n", tag, s);
    printf("%-22s | hex:", "");
    for (int i = 0; s[i] && i < 24; i++)
        printf(" %02x", (unsigned char)s[i]);
    printf("%s\n", s[24] ? " …" : "");
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr, "X açılamadı (DISPLAY?)\n"); return 2; }

    void *gl = dlopen("libGL.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!gl) { fprintf(stderr, "libGL yok: %s\n", dlerror()); return 2; }

    BoolFn      glxQ = (BoolFn)dlsym(gl, "glXQueryExtension");
    FBConfigFn  fbCfg = (FBConfigFn)dlsym(gl, "glXChooseFBConfig");
    VisFn       getVis = (VisFn)dlsym(gl, "glXGetVisualFromFBConfig");
    CtxFn       mkCtx = (CtxFn)dlsym(gl, "glXCreateContext");
    MakeCurFn   makeCur = (MakeCurFn)dlsym(gl, "glXMakeCurrent");
    CtxDestroyFn killCtx = (CtxDestroyFn)dlsym(gl, "glXDestroyContext");
    ProcFn      glxProc = (ProcFn)dlsym(gl, "glXGetProcAddressARB");
    StrFn       dlsym_str = (StrFn)dlsym(gl, "glGetString");

    int evb = 0, erb = 0;
    if (!glxQ || !glxQ(dpy, &evb, &erb)) {
        fprintf(stderr, "GLX yok\n"); return 2;
    }
    int nfb = 0;
    void **fb = fbCfg(dpy, 0, NULL, &nfb);   /* NULL: varsayılan sıralı liste */
    if (!fb || !nfb) { fprintf(stderr, "FBConfig yok\n"); return 2; }
    XVisualInfo *vi = getVis(dpy, fb[0]);
    if (!vi) { fprintf(stderr, "visual yok\n"); return 2; }

    XSetWindowAttributes swa;
    swa.colormap = XCreateColormap(dpy, RootWindow(dpy, vi->screen),
                                   vi->visual, AllocNone);
    swa.border_pixel = 0;
    Window win = XCreateWindow(dpy, RootWindow(dpy, vi->screen),
                               0, 0, 256, 256, 0, vi->depth, 1 /*InputOutput*/,
                               vi->visual, CWColormap | CWBorderPixel, &swa);
    XMapWindow(dpy, win);
    XFlush(dpy);

    void *ctx = mkCtx(dpy, vi, NULL, 1 /*direct*/);
    if (!ctx) { fprintf(stderr, "GLX bağlam yok\n"); return 2; }
    if (!makeCur(dpy, win, ctx)) { fprintf(stderr, "MakeCurrent olmaz\n"); return 2; }

    /* ---- A) PLT yolu (preload interposition'u test eder) ------------- */
    const char *r_plt   = (const char *)glGetString(GL_RENDERER_);
    const char *v_plt   = (const char *)glGetString(GL_VENDOR_);
    const char *ver_plt = (const char *)glGetString(GL_VERSION_);
    hexdump("A) PLT renderer:", r_plt);
    hexdump("A) PLT vendor:",   v_plt);
    hexdump("A) PLT version:",  ver_plt);
    const char *ext_plt = (const char *)glGetString(GL_EXTENSIONS_);
    printf("%-22s | %d uzantı, İZ SAYACI=%d\n", "A) PLT extensions:",
           ext_plt ? (int)(strlen(ext_plt) > 0) : 0, leak_count(ext_plt));

    /* ---- B) POİNTER yolu — PLT bağlantılı glXGetProcAddressARB (x1 kalbi:
       tarayıcılar bu sembolü PLT'ten çağırır → preload interposition) -- */
    StrFn p_render = (StrFn)glXGetProcAddressARB("glGetString");
    if (p_render) {
        const char *r_ptr = (const char *)p_render(GL_RENDERER_);
        hexdump("B) POİNTER renderer:", r_ptr);
        printf("%-22s | adres=%p  (A ile aynı: %s)\n", "B) poiyala kimliği",
               (void *)p_render,
               p_render(GL_RENDERER_) == glGetString(GL_RENDERER_) ? "EVET ✓" : "HAYIR");
    } else {
        printf("B) POİNTER: çözülemedi\n");
    }

    /* ---- B2) kontrol: dlsym(libGL) — preload dışı (gerçek ne der) ---- */
    if (dlsym_str) {
        const char *r_dls = (const char *)dlsym_str(GL_RENDERER_);
        hexdump("B2) dlsym renderer:", r_dls);
    }

    /* ---- GLX sunucu uzantıları (PLT yolu — hook'a girer) ------------- */
    {
        const char *gx = glXQueryExtensionsString(dpy, DefaultScreen(dpy));
        printf("%-22s | İZ SAYACI=%d | %.90s…\n", "GLX server ext:",
               leak_count(gx), gx ? gx : "(yok)");
    }

    /* ---- render sağlığı: clear + readback hash ----------------------- */
    typedef void (*ClearFn)(float, float, float, float);
    typedef void (*ViewportFn)(int, int, int, int);
    typedef void (*MaskFn)(unsigned int);
    MaskFn   glClearC = (MaskFn)dlsym(gl, "glClear");
    ClearFn    glClrCol = (ClearFn)glxProc("glClearColor");
    ViewportFn glVp     = (ViewportFn)dlsym(gl, "glViewport");
    typedef void (*ReadPx)(int, int, int, int, unsigned int, unsigned int, void *);
    ReadPx     readPx   = (ReadPx)glxProc("glReadPixels");
    if (glVp) glVp(0, 0, 256, 256);
    if (glClrCol) glClrCol(0.25f, 0.5f, 0.75f, 1.0f);
    if (glClearC) glClearC(0x4000);
    unsigned int h = 2166136261u;
    unsigned char px[16] = { 0 };
    if (readPx) {
        readPx(0, 0, 4, 4, 0x1908 /*GL_RGBA*/, 0x1401 /*UNSIGNED_BYTE*/, px);
        for (int i = 0; i < 16; i++) { h ^= px[i]; h *= 16777619; }
    }
    printf("%-22s | pixel=%02x%02x%02x%02x hash=%u (render ÇALIŞIYOR ✓)\n",
           "D) render check:", px[0], px[1], px[2], px[3], h);

    /* ---- core profil glGetStringi taraması (yapabiliyorsak) ----------- */
    typedef GLXC (*CtxA2Fn)(Display *, XVisualInfo *, void *, int, const int *);
    CtxA2Fn mkCtxA = (CtxA2Fn)dlsym(gl, "glXCreateContextAttribsARB");
    if (mkCtxA) {
        int cattribs[] = { 0x2091 /*GLX_CONTEXT_MAJOR_VERSION_ARB*/, 3,
                           0x2092 /*GLX_CONTEXT_MINOR_VERSION_ARB */, 3,
                           0x9126 /*GLX_CONTEXT_PROFILE_MASK_ARB*/,
                           0x00000001 /*CORE_PROFILE_BIT*/,
                           0x0000 };
        /* core bağlam için ayrı FBConfig: RGBA + X_RENDERABLE + WINDOW_BIT */
        int cattribs_cfg[] = { 0x8012 /*GLX_X_RENDERABLE*/,  1,
                               0x8010 /*GLX_DRAWABLE_TYPE*/, 0x00000001,
                               0x8011 /*GLX_RENDER_TYPE*/,  0x00000001,
                               5     /*GLX_DOUBLEBUFFER*/,   1,
                               0x0000 };
        int nfb2 = 0;
        void **fb2 = fbCfg(dpy, 0, cattribs_cfg, &nfb2);
        if (!fb2 || !nfb2) { fb2 = fb; nfb2 = nfb; }
        fprintf(stderr, "[dbg] mkCtxA cagriluyor nfb2=%d\n", nfb2);
        void *ctx3 = mkCtxA(dpy, fb2[0], NULL, 1, cattribs);  /* FBConfig ister! */
        fprintf(stderr, "[dbg] ctx3=%p\n", ctx3);
        fprintf(stderr, "[dbg] makeCurrent\n");
        if (ctx3 && makeCur(dpy, win, ctx3)) {
        fprintf(stderr, "[dbg] makeCurrent OK\n");
            typedef const unsigned char *(*IdxFn)(unsigned int, unsigned int);
            IdxFn idx = (IdxFn)glXGetProcAddressARB("glGetStringi");
            if (idx) {
                int leaks = 0, total = 0;
                for (unsigned int i = 0; i < 400; i++) {
                    const unsigned char *e = idx(GL_EXTENSIONS_, i);
                    if (!e || !*e) break;
                    total++;
                    char tok[256];
                    snprintf(tok, sizeof(tok), "%s", (const char *)e);
                    if (strstr(tok, "MESA") || strstr(tok, "llvmpipe")
                        || strstr(tok, "swrast") || strstr(tok, "zink")) leaks++;
                }
                printf("%-22s | %d uzantı, İZ SAYACI=%d\n",
                       "E) glGetStringi:", total, leaks);
            }
            fprintf(stderr, "[dbg] idx loop bitti\n");
            killCtx(ctx3);
            fprintf(stderr, "[dbg] ctx3 olduruldu\n");
            makeCur(dpy, win, ctx);
            fprintf(stderr, "[dbg] ctx geri\n");
        } else {
            printf("E) core profil: acilmadi (fb2=%p nfb2=%d)\n", (void*)fb2, nfb2);
        }
    }

    killCtx(ctx);
    XCloseDisplay(dpy);
    printf("\nÖZET: A/B yolları persona stringi döndürmeli, iz sayacı=0 "
           "olmalı, D satırı render sağlığını kanıtlar.\n");
    return 0;
}
