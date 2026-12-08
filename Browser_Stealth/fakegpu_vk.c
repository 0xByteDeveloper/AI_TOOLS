/*
 * fakegpu_vk.c — v4 "GOD MODE SHIM" (gerçek SwiftShader üstünde Intel)
 * =====================================================================
 * NEREYE KURULUR: Chrome dizinindeki libvk_swiftshader.so YERİNE
 * (gerçeği libvk_swiftshader_real.so olarak yanına kopyalanır —
 * lvp_persona.py shim --install yapar; gerçek yol dladdr ile
 * bulunur, yani shim her Chromium kurulumuna kopyalanabilir).
 *
 * NEDEN v4? (2026-12-08 tam kanıt zinciri)
 *  - Chrome'un GPU süreci yazılım modunda libvk_swiftshader.so'yu
 *    DOĞRUDAN "Vulkan kütüphanesi" gibi kullanır: vkGetInstanceProcAddr
 *    (KÜTÜPHANE arayüzü) çağırır — vk_icd* DEĞİL! v3 yalnız vk_icd*
 *    ihraç ettiği için doğrudan yol KHR_surface'sız öldü (loader
 *    günlüğü kanıtı: "Extension not supported: VK_KHR_surface").
 *  - Gerçek SwiftShader EDİK: vkGetInstanceProcAddr + vk_icd* ikisini
 *    birden ihraç eder → v4 de ikisini ihraç eder, her iki yoldan
 *    da çağrılabilir.
 *  - Chrome ayrıca loader-arayüzü örneğini (ANGLE/WebGL) vk_swiftshader_
 *    icd.json üzerinden açar → v4 orada da (ICD arayüzü) çalışır.
 *
 * NE YAPAR (Intel HD Graphics 400 personası):
 *  1. VkPhysicalDeviceProperties ABI-DOĞRU yama (v2'nin +16 hatası
 *     ölüdü): deviceType@16=1 (INTEGRATED), deviceName@20="Intel(R) HD
 *     Graphics 400", vendorID=0x8086, deviceID=0x5A84 (Apollo Lake),
 *     apiVersion=1.3.1, driverVersion=Intel.
 *  2. pNext VkPhysicalDeviceDriverProperties: driverName@16="Intel
 *     Corporation", driverInfo@272="Intel build 31.0.101.2115".
 *  3. LIMITS yaması: SwiftShader 8192 caps → HD400 personası 16384
 *     (maxImageDimension1D/2D/Cube=16384; 3D/ArrayLayers=2048 kalır).
 *     iphey'in WebGL hash'i = f(getParameter CAPS seti) (tur-5 §12)
 *     → hash artık "16384 sınıfı" bir Intel'e ait.
 *  4. Tohumlu KONUMSAL-DETERMİNİSTİK readback pertürbasyonu:
 *     vkQueueWaitIdle sonrası eşlenmiş HOST_VISIBLE TRANSFER_DST
 *     tamponlarına — captureStream/OffscreenCanvas dahil TÜM kanallar
 *     aynı tohumu görür (v2 kanıtı: hash değişimi + çift okuma aynı).
 *  5. Sonuç: ANGLE (WebGL) + dawn (WebGPU adapter.info) + readback
 *     kanalları TEK TUTARLI Intel hikâyesi → iphey gpuBench TAKEN,
 *     P regex (swiftshader|llvmpipe|lavapipe|softpipe|basic render|
 *     software) eşleşmez → butterfly'ın GPU-sınıf kanadı hedef alınır.
 *
 * Ortam değişkenleri:
 *   FAKEVK_SEED / FAKEVK_VENDOR_ID / FAKEVK_DEVICE_ID / FAKEVK_DEVICE_NAME
 *   FAKEVK_DRIVER_NAME / FAKEVK_DRIVER_INFO / FAKEVK_API_VERSION
 *   FAKEVK_DEVICE_TYPE / FAKEVK_MAXTEX
 *   FAKEVK_REAL_ICD  (varsayılan: shim'in yanındaki libvk_swiftshader_real.so)
 *   FAKEVK_LOG=1 FAKEVK_TRACE=1
 *
 * Derleme:
 *   gcc -O2 -fPIC -shared -o fakegpu_vk.so fakegpu_vk.c -ldl -lpthread
 */

#define _GNU_SOURCE
#include <dlfcn.h>
#include <link.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------- Vulkan ABI (KANITLANMIŞ ofsetler) ---------------- */
typedef void *VkInstance, *VkPhysicalDevice, *VkDevice, *VkQueue,
             *VkBuffer, *VkDeviceMemory;
typedef int32_t  VkResult;
typedef uint32_t VkStructureType, VkBufferUsageFlags, VkMemoryPropertyFlags;
typedef uint64_t VkDeviceSize;
typedef void *(*PFN_vkVoidFunction)(void);

#define VK_SUCCESS                          0
#define VK_BUFFER_USAGE_TRANSFER_DST_BIT    0x00000002u
#define VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT 0x00000002u
#define VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU 1

#define VK_ST_PHYS_DEV_DRIVER_PROPS   1000196000

/* VkPhysicalDeviceProperties ofsetleri (hex kanıtlı) */
#define PDP_API_OFF       0
#define PDP_DRIVERVER_OFF 4
#define PDP_VENDOR_OFF    8
#define PDP_DEVICE_OFF    12
#define PDP_TYPE_OFF      16      /* deviceType (v2 burayı bilmiyordu!) */
#define PDP_NAME_OFF      20      /* deviceName[256] */
#define PDP_UUID_OFF      276     /* pipelineCacheUUID[16] */
#define PDP_LIMITS_OFF    292     /* VkPhysicalDeviceLimits başlangıcı */
/* limits içindeki ilgi alanları */
#define LIM_1D_OFF    (PDP_LIMITS_OFF + 0)
#define LIM_2D_OFF    (PDP_LIMITS_OFF + 4)
#define LIM_3D_OFF    (PDP_LIMITS_OFF + 8)
#define LIM_CUBE_OFF  (PDP_LIMITS_OFF + 12)
/* VkPhysicalDeviceProperties2: sType@0 pNext@8 properties@16 */
#define PD2_PROPS_OFF  16
/* VkPhysicalDeviceDriverProperties — TUR-8 DÜZELTMESİ (layer ile aynı
 * trace-kanıtlı hata): sType@0 pNext@8 driverID@16
 * driverName[256]@20 driverInfo[320]@276 (önceki 16/272 +4 kaymaktı) */
#define DRV_ID_OFF    16
#define DRV_NAME_OFF  20
#define DRV_INFO_OFF  276

/* VkBufferCreateInfo / VkMemoryAllocateInfo ofsetleri */
#define BCI_FLAGS_OFF 16
#define BCI_SIZE_OFF  24
#define BCI_USAGE_OFF 32
#define MAI_SIZE_OFF  16
#define MAI_TYPE_OFF  24

/* ---------------- profil ---------------- */
static uint32_t P_VENDOR_ID    = 0x8086;
static uint32_t P_DEVICE_ID    = 0x5A84;   /* Apollo Lake HD Graphics 400 */
static uint32_t P_DEVICE_TYPE  = VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU;
static uint32_t P_API_VERSION = 0x00403001u;  /* 1.3.1 */
static uint32_t P_DRIVER_VERSION = 0x1F00935u;
static uint32_t P_MAXTEX = 16384;
static const char *P_DEVICE_NAME = "Intel(R) HD Graphics 400";
/* VK_DRIVER_ID_INTEL_OPEN_SOURCE_MESA = 6 — önceki sürüm yazmıyordu →
 * ham 13 (MESA_LLVMPIPE) sızıyordu */
static uint32_t P_DRIVER_ID = 6;
static const char *P_DRIVER_NAME = "Intel Corporation";
static const char *P_DRIVER_INFO = "Intel build 31.0.101.2115";
static uint32_t P_SEED = 0x4C565032u;
static int P_LOG = 0;

static void log_init(void)
{
    const char *e;
    if ((e = getenv("FAKEVK_SEED")))        P_SEED = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_VENDOR_ID")))   P_VENDOR_ID = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_DEVICE_ID")))   P_DEVICE_ID = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_DEVICE_TYPE"))) P_DEVICE_TYPE = (uint32_t)strtoul(e, NULL, 0);
    if ((e = getenv("FAKEVK_API_VERSION"))) P_API_VERSION = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_DRIVER_VERSION"))) P_DRIVER_VERSION = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_DEVICE_NAME")))  P_DEVICE_NAME = e;
    if ((e = getenv("FAKEVK_DRIVER_ID")))   P_DRIVER_ID = (uint32_t)strtoul(e, NULL, 0);
    if ((e = getenv("FAKEVK_DRIVER_NAME")))  P_DRIVER_NAME = e;
    if ((e = getenv("FAKEVK_DRIVER_INFO")))  P_DRIVER_INFO = e;
    if ((e = getenv("FAKEVK_MAXTEX")))       P_MAXTEX = (uint32_t)strtoul(e, NULL, 0);
    if ((e = getenv("FAKEVK_LOG")))          P_LOG = atoi(e);
}

/* ---------------- iz ---------------- */
static void w_trace(const char *fn)
{
    if (getenv("FAKEVK_TRACE")) {
        FILE *t = fopen("/tmp/fakevk_trace.log", "a");
        if (t) { fprintf(t, "CALL %s\n", fn); fclose(t); }
    }
}

/* ---------------- tohumlu KONUMSAL pertürbasyon ---------------- */
static inline uint8_t noise_at(uint64_t pos)
{
    uint64_t h = (uint64_t)P_SEED * 0x9E3779B97F4A7C15ull ^ (pos + 1);
    h ^= h >> 33; h *= 0xFF51AFD7ED558CCDull; h ^= h >> 33;
    return (uint8_t)(h & 0x03);
}

static void perturb(uint8_t *p, VkDeviceSize n)
{
    if (!p || n < 4096) return;
    for (uint64_t i = 0; i < n; i += 64)
        p[i] ^= (uint8_t)(1u | noise_at(i));
}

/* ---------------- takip ---------------- */
typedef struct Buf {
    VkBuffer      buf;
    VkDeviceMemory mem;
    VkDeviceSize  mem_off;
    VkDeviceSize  size;
    struct Buf  *next;
} Buf;
typedef struct Mem {
    VkDeviceMemory mem;
    uint8_t     *mapped;
    VkDeviceSize map_size;
    int          host_visible;
    struct Mem  *next;
} Mem;

static pthread_mutex_t lk = PTHREAD_MUTEX_INITIALIZER;
static Buf *bufs = NULL;
static Mem *mems = NULL;

#define MAX_MEM_TYPES 32
static VkMemoryPropertyFlags memtype_flags[MAX_MEM_TYPES];
static int n_memtypes = 0;

/* ---------------- kimlik + caps yaması ---------------- */
static void patch_props(char *props)
{
    if (!props) return;
    *(uint32_t *)(props + PDP_API_OFF)       = P_API_VERSION;
    *(uint32_t *)(props + PDP_DRIVERVER_OFF) = P_DRIVER_VERSION;
    *(uint32_t *)(props + PDP_VENDOR_OFF)    = P_VENDOR_ID;
    *(uint32_t *)(props + PDP_DEVICE_OFF)    = P_DEVICE_ID;
    *(uint32_t *)(props + PDP_TYPE_OFF)      = P_DEVICE_TYPE;
    memset(props + PDP_NAME_OFF, 0, 256);
    strncpy(props + PDP_NAME_OFF, P_DEVICE_NAME, 255);
    /* HD 400 caps sınıfı: 16384 (SwiftShader doğal 8192 idi) */
    *(uint32_t *)(props + LIM_1D_OFF)   = P_MAXTEX;
    *(uint32_t *)(props + LIM_2D_OFF)   = P_MAXTEX;
    *(uint32_t *)(props + LIM_CUBE_OFF) = P_MAXTEX;
}

static void patch_pnext_chain(void *p2)
{
    uint64_t *cur = (uint64_t *)((char *)p2 + 8);
    while (cur && *cur) {
        char *st = (char *)*cur;
        uint32_t stype = *(uint32_t *)st;
        if (stype == VK_ST_PHYS_DEV_DRIVER_PROPS) {
            *(uint32_t *)(st + DRV_ID_OFF) = P_DRIVER_ID;
            memset(st + DRV_NAME_OFF, 0, 256);
            strncpy(st + DRV_NAME_OFF, P_DRIVER_NAME, 255);
            memset(st + DRV_INFO_OFF, 0, 320);
            strncpy(st + DRV_INFO_OFF, P_DRIVER_INFO, 319);
        }
        cur = (uint64_t *)(st + 8);
    }
}

/* ---------------- sarmallar ---------------- */
typedef void    (*PFNV_props)(VkPhysicalDevice, void *);
typedef void    (*PFNV_memprops)(VkPhysicalDevice, void *);
typedef VkResult (*PFNV_qwait)(VkQueue);
typedef VkResult (*PFNV_createbuf)(VkDevice, const void *, void *, void *);
typedef VkResult (*PFNV_allocmem)(VkDevice, const void *, void *, void *);
typedef VkResult (*PFNV_bindbuf)(VkDevice, VkBuffer, VkDeviceMemory, VkDeviceSize);
typedef VkResult (*PFNV_mapmem)(VkDevice, VkDeviceMemory, VkDeviceSize,
                                VkDeviceSize, uint32_t, void **);
typedef void    (*PFNV_unmapmem)(VkDevice, VkDeviceMemory);
typedef void    (*PFNV_destroybuf)(VkDevice, VkBuffer, const void *);
typedef void    (*PFNV_freemem)(VkDevice, VkDeviceMemory, const void *);

static PFNV_props     r_props;
static PFNV_props     r_props2_cached;
static PFNV_memprops  r_memprops, r_memprops2;
static PFNV_qwait     r_qwait;
static PFNV_createbuf r_createbuf;
static PFNV_allocmem  r_allocmem;
static PFNV_bindbuf   r_bindbuf;
static PFNV_mapmem    r_mapmem;
static PFNV_unmapmem  r_unmapmem;
static PFNV_destroybuf r_destroybuf;
static PFNV_freemem   r_freemem;

static void w_props(VkPhysicalDevice pd, void *p)
{
    w_trace("w_props");
    r_props(pd, p);
    if (getenv("FAKEVK_TRACE")) {
        FILE *t = fopen("/tmp/fakevk_trace.log", "a");
        if (t) { char *pp = (char *)p;
            fprintf(t, "v1 pd=%p vid=0x%04x type=%u name='%.40s'\n",
                    (void *)pd, *(unsigned *)(pp + PDP_VENDOR_OFF),
                    *(unsigned *)(pp + PDP_TYPE_OFF),
                    pp + PDP_NAME_OFF); fclose(t); }
    }
    patch_props((char *)p);
}

static void w_props2(VkPhysicalDevice pd, void *p2)
{
    w_trace("w_props2");
    if (!r_props2_cached) return;
    r_props2_cached(pd, p2);
    if (getenv("FAKEVK_TRACE")) {
        FILE *t = fopen("/tmp/fakevk_trace.log", "a");
        if (t) { char *props = (char *)p2 + PD2_PROPS_OFF;
            fprintf(t, "v2 pd=%p stype=%u vid=0x%04x name='%.40s'\n",
                    (void *)pd, *(unsigned *)p2,
                    *(unsigned *)(props + PDP_VENDOR_OFF),
                    props + PDP_NAME_OFF); fclose(t); }
    }
    patch_props((char *)p2 + PD2_PROPS_OFF);
    patch_pnext_chain(p2);
}

static void w_memprops(VkPhysicalDevice pd, void *props)
{
    r_memprops(pd, props);
    if (props) {
        uint32_t cnt = *(uint32_t *)props;
        if (cnt > MAX_MEM_TYPES) cnt = MAX_MEM_TYPES;
        n_memtypes = (int)cnt;
        for (uint32_t i = 0; i < cnt; i++)
            memtype_flags[i] =
                *(VkMemoryPropertyFlags *)((char *)props + 4 + i * 8);
    }
}

static void w_memprops2(VkPhysicalDevice pd, void *p2)
{
    r_memprops2(pd, p2);
    if (p2) {
        char *props = (char *)p2 + 16;
        uint32_t cnt = *(uint32_t *)props;
        if (cnt > MAX_MEM_TYPES) cnt = MAX_MEM_TYPES;
        n_memtypes = (int)cnt;
        for (uint32_t i = 0; i < cnt; i++)
            memtype_flags[i] =
                *(VkMemoryPropertyFlags *)((char *)props + 4 + i * 8);
    }
}

static VkResult w_qwait(VkQueue q)
{
    w_trace("w_qwait");
    VkResult r = r_qwait(q);
    if (r == VK_SUCCESS) {
        pthread_mutex_lock(&lk);
        for (Buf *b = bufs; b; b = b->next) {
            if (!b->mem) continue;
            for (Mem *m = mems; m; m = m->next)
                if (m->mem == b->mem && m->mapped && m->host_visible) {
                    uint8_t *p = m->mapped + b->mem_off;
                    VkDeviceSize n = b->size;
                    if (m->map_size && b->mem_off + n > m->map_size)
                        n = m->map_size > b->mem_off
                            ? m->map_size - b->mem_off : 0;
                    perturb(p, n);
                }
        }
        pthread_mutex_unlock(&lk);
    }
    return r;
}

static VkResult w_createbuf(VkDevice dev, const void *ci, void *alloc,
                            void *out)
{
    VkResult r = r_createbuf(dev, ci, alloc, out);
    if (r == VK_SUCCESS && ci && out) {
        VkBufferUsageFlags usage =
            *(VkBufferUsageFlags *)((const char *)ci + BCI_USAGE_OFF);
        if (usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) {
            Buf *b = calloc(1, sizeof *b);
            if (b) {
                b->buf  = *(VkBuffer *)out;
                b->size = *(VkDeviceSize *)((const char *)ci + BCI_SIZE_OFF);
                pthread_mutex_lock(&lk);
                b->next = bufs; bufs = b;
                pthread_mutex_unlock(&lk);
            }
        }
    }
    return r;
}

static VkResult w_allocmem(VkDevice dev, const void *ai, void *alloc,
                           void *out)
{
    VkResult r = r_allocmem(dev, ai, alloc, out);
    if (r == VK_SUCCESS && ai && out) {
        uint32_t type = *(uint32_t *)((const char *)ai + MAI_TYPE_OFF);
        if (type < (uint32_t)n_memtypes &&
            (memtype_flags[type] & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)) {
            Mem *m = calloc(1, sizeof *m);
            if (m) {
                m->mem = *(VkDeviceMemory *)out;
                m->host_visible = 1;
                pthread_mutex_lock(&lk);
                m->next = mems; mems = m;
                pthread_mutex_unlock(&lk);
            }
        }
    }
    return r;
}

static VkResult w_bindbuf(VkDevice dev, VkBuffer buf, VkDeviceMemory mem,
                          VkDeviceSize off)
{
    VkResult r = r_bindbuf(dev, buf, mem, off);
    if (r == VK_SUCCESS) {
        pthread_mutex_lock(&lk);
        for (Buf *b = bufs; b; b = b->next)
            if (b->buf == buf) { b->mem = mem; b->mem_off = off; }
        pthread_mutex_unlock(&lk);
    }
    return r;
}

static VkResult w_mapmem(VkDevice dev, VkDeviceMemory mem, VkDeviceSize off,
                         VkDeviceSize size, uint32_t flags, void **pp)
{
    VkResult r = r_mapmem(dev, mem, off, size, flags, pp);
    if (r == VK_SUCCESS && pp && *pp) {
        pthread_mutex_lock(&lk);
        for (Mem *m = mems; m; m = m->next)
            if (m->mem == mem) {
                m->mapped = (uint8_t *)*pp;
                m->map_size = size == (~0ull) ? (1 << 26) : size;
            }
        pthread_mutex_unlock(&lk);
    }
    return r;
}

static void w_unmapmem(VkDevice dev, VkDeviceMemory mem)
{
    pthread_mutex_lock(&lk);
    for (Mem *m = mems; m; m = m->next)
        if (m->mem == mem) { m->mapped = NULL; m->map_size = 0; }
    pthread_mutex_unlock(&lk);
    r_unmapmem(dev, mem);
}

static void w_destroybuf(VkDevice dev, VkBuffer buf, const void *a)
{
    pthread_mutex_lock(&lk);
    Buf **pp = &bufs;
    while (*pp) {
        if ((*pp)->buf == buf) { Buf *d = *pp; *pp = d->next; free(d); }
        else pp = &(*pp)->next;
    }
    pthread_mutex_unlock(&lk);
    r_destroybuf(dev, buf, a);
}

static void w_freemem(VkDevice dev, VkDeviceMemory mem, const void *a)
{
    pthread_mutex_lock(&lk);
    Mem **pp = &mems;
    while (*pp) {
        if ((*pp)->mem == mem) { Mem *d = *pp; *pp = d->next; free(d); }
        else pp = &(*pp)->next;
    }
    pthread_mutex_unlock(&lk);
    r_freemem(dev, mem, a);
}

/* ---------------- gerçek kütüphane ---------------- */
static void *real_lib = NULL;
static PFN_vkVoidFunction (*real_icd_gipa)(VkInstance, const char *);
static PFN_vkVoidFunction (*real_lib_gipa)(VkInstance, const char *);


static void ensure_real(void)
{
    if (real_lib) return;
    log_init();
    /* varsayılan gerçek: shim'in KENDİ dizinindeki libvk_swiftshader_real.so
     * (dladdr ile bulunur — shim her Chromium kurulumuna kopyalanabilir) */
    const char *path = getenv("FAKEVK_REAL_ICD");
    char buf[4096];
    if (!path || !*path) {
        Dl_info info;
        if (dladdr((void *)&ensure_real, &info) && info.dli_fname) {
            const char *slash = strrchr(info.dli_fname, '/');
            if (slash) {
                snprintf(buf, sizeof buf, "%.*s/libvk_swiftshader_real.so",
                         (int)(slash - info.dli_fname), info.dli_fname);
                path = buf;
            }
        }
    }
    if (!path || !*path)
        path = "/home/z/.browser-stealth/chrome-opt/opt/google/chrome/"
               "libvk_swiftshader_real.so";
    real_lib = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!real_lib) {
        fprintf(stderr, "fakegpu_vk v4: gerçek kütüphane açılamadı (%s): %s\n",
                path, dlerror());
        exit(70);
    }
    real_icd_gipa = (PFN_vkVoidFunction (*)(VkInstance, const char *))
        dlsym(real_lib, "vk_icdGetInstanceProcAddr");
    real_lib_gipa = (PFN_vkVoidFunction (*)(VkInstance, const char *))
        dlsym(real_lib, "vkGetInstanceProcAddr");
    if (!real_icd_gipa && !real_lib_gipa) {
        fprintf(stderr, "fakegpu_vk v4: gerçek kütüphanede gipa yok\n");
        exit(70);
    }
    if (P_LOG)
        fprintf(stderr, "fakegpu_vk v4: shim aktif (seed=%08x vid=%04x "
                "did=%04x '%s' maxTex=%u)\n", P_SEED, P_VENDOR_ID,
                P_DEVICE_ID, P_DEVICE_NAME, P_MAXTEX);
    {   /* yüklenme kanıtı — stderr yutulsa bile dosyada kalır */
        FILE *t = fopen("/tmp/fakevk_load.log", "a");
        if (t) { fprintf(t, "v4 shim loaded: real=%s\n", path); fclose(t); }
    }
}

/* v3 KANIT: lavapipe yalnız "…2KHR" bilir; genel kural olarak NULL'da
 * KHR takma adını dene — aynı kod gerçek SwiftShader'a da zarar vermez */
static const char *alias_of(const char *name)
{
    if (!strcmp(name, "vkGetPhysicalDeviceProperties2"))
        return "vkGetPhysicalDeviceProperties2KHR";
    if (!strcmp(name, "vkGetPhysicalDeviceMemoryProperties2"))
        return "vkGetPhysicalDeviceMemoryProperties2KHR";
    return name;
}

/* ---------------- kesme tablosu ---------------- */
static PFN_vkVoidFunction intercept(const char *name, PFN_vkVoidFunction real)
{
    if (getenv("FAKEVK_TRACE")) {
        FILE *t = fopen("/tmp/fakevk_trace.log", "a");
        if (t) { fprintf(t, "%s %p\n", name, (void *)real); fclose(t); }
    }
    if (!real) return NULL;
    if (!strcmp(name, "vkGetPhysicalDeviceProperties")) {
        r_props = (PFNV_props)real;
        return (PFN_vkVoidFunction)w_props;
    }
    if (!strcmp(name, "vkGetPhysicalDeviceProperties2") ||
        !strcmp(name, "vkGetPhysicalDeviceProperties2KHR")) {
        r_props2_cached = (PFNV_props)real;
        return (PFN_vkVoidFunction)w_props2;
    }
    if (!strcmp(name, "vkGetPhysicalDeviceMemoryProperties")) {
        r_memprops = (PFNV_memprops)real;
        return (PFN_vkVoidFunction)w_memprops;
    }
    if (!strcmp(name, "vkGetPhysicalDeviceMemoryProperties2") ||
        !strcmp(name, "vkGetPhysicalDeviceMemoryProperties2KHR")) {
        r_memprops2 = (PFNV_memprops)real;
        return (PFN_vkVoidFunction)w_memprops2;
    }
    if (!strcmp(name, "vkQueueWaitIdle")) {
        r_qwait = (PFNV_qwait)real;
        return (PFN_vkVoidFunction)w_qwait;
    }
    if (!strcmp(name, "vkCreateBuffer")) {
        r_createbuf = (PFNV_createbuf)real;
        return (PFN_vkVoidFunction)w_createbuf;
    }
    if (!strcmp(name, "vkAllocateMemory")) {
        r_allocmem = (PFNV_allocmem)real;
        return (PFN_vkVoidFunction)w_allocmem;
    }
    if (!strcmp(name, "vkBindBufferMemory")) {
        r_bindbuf = (PFNV_bindbuf)real;
        return (PFN_vkVoidFunction)w_bindbuf;
    }
    if (!strcmp(name, "vkMapMemory")) {
        r_mapmem = (PFNV_mapmem)real;
        return (PFN_vkVoidFunction)w_mapmem;
    }
    if (!strcmp(name, "vkUnmapMemory")) {
        r_unmapmem = (PFNV_unmapmem)real;
        return (PFN_vkVoidFunction)w_unmapmem;
    }
    if (!strcmp(name, "vkDestroyBuffer")) {
        r_destroybuf = (PFNV_destroybuf)real;
        return (PFN_vkVoidFunction)w_destroybuf;
    }
    if (!strcmp(name, "vkFreeMemory")) {
        r_freemem = (PFNV_freemem)real;
        return (PFN_vkVoidFunction)w_freemem;
    }
    return real;
}

/* ---------------- ARAYÜZ 1: KÜTÜPHANE (Chrome doğrudan yol) -----------
 * Chrome GPU süreci libvk_swiftshader.so'yu Vulkan kütüphanesi gibi
 * kullanır: vkGetInstanceProcAddr çağırır. Gerçek kütüphanenin
 * vkGetInstanceProcAddr'ını sarmalıyoruz. */
__attribute__((visibility("default")))
PFN_vkVoidFunction vkGetInstanceProcAddr(VkInstance inst, const char *name)
{
    ensure_real();
    if (!real_lib_gipa) return NULL;
    if (!strcmp(name, "vkGetInstanceProcAddr"))
        return (PFN_vkVoidFunction)vkGetInstanceProcAddr;
    PFN_vkVoidFunction real = real_lib_gipa(inst, name);
    if (!real) real = real_lib_gipa(inst, alias_of(name));
    return intercept(name, real);
}

/* ---------------- ARAYÜZ 2: ICD (loader / vk_swiftshader_icd.json) --- */
__attribute__((visibility("default")))
PFN_vkVoidFunction vk_icdGetInstanceProcAddr(VkInstance inst, const char *name)
{
    ensure_real();
    if (!real_icd_gipa) {
        /* gerçek kütüphanede icd arayüzü yoksa kütüphane arayüzüyle */
        return vkGetInstanceProcAddr(inst, name);
    }
    PFN_vkVoidFunction real = real_icd_gipa(inst, name);
    if (!real) real = real_icd_gipa(inst, alias_of(name));
    return intercept(name, real);
}

typedef VkResult (*PFN_vkNegotiateICDInterfaceVersion)(uint32_t *);
__attribute__((visibility("default")))
VkResult vk_icdNegotiateLoaderICDInterfaceVersion(uint32_t *ver)
{
    ensure_real();
    PFN_vkNegotiateICDInterfaceVersion r_neg =
        (PFN_vkNegotiateICDInterfaceVersion)dlsym(
            real_lib, "vk_icdNegotiateLoaderICDInterfaceVersion");
    VkResult r = 0;
    if (r_neg) r = r_neg(ver);
    if (r == 0 && *ver > 5) *ver = 5;   /* v3 kanıtı: tavan 5 (LDP_DRIVER_7) */
    return r;
}

__attribute__((visibility("default")))
PFN_vkVoidFunction vk_icdGetPhysicalDeviceProcAddr(VkPhysicalDevice pd,
                                                  const char *n)
{
    ensure_real();
    PFN_vkVoidFunction (*r_pdpa)(VkPhysicalDevice, const char *) =
        (PFN_vkVoidFunction (*)(VkPhysicalDevice, const char *))dlsym(
            real_lib, "vk_icdGetPhysicalDeviceProcAddr");
    if (!r_pdpa) return NULL;
    PFN_vkVoidFunction real = r_pdpa(pd, n);
    if (!real) real = r_pdpa(pd, alias_of(n));
    return intercept(n, real);
}
