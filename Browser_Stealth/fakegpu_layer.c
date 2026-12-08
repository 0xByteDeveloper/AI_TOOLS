/*
 * fakegpu_layer.c — v3 "GOD MODE" ÖRTÜK VULKAN KATMANI
 * =====================================================================
 * NEDEN KATMAN? (2026-12-08 kanıt zinciri)
 *  - ICD vekili yolunda loader kendi trambolininde Properties2'yi v1'den
 *    taklit ediyor; pNext (driverProperties) dolmuyordu; lavapipe yalnız
 *    "…2KHR" adını biliyor; pdpa yolu loader içi by-pass'a uğruyordu.
 *  - ÖRTÜK KATMAN (implicit layer) loader'ın BİRİNCİ SINIF mekanizması:
 *    zincirdeki her işlev çağrısı KATMANDAN GEÇMEK ZORUNDA — Properties,
 *    Properties2 (KHR dahil), MemoryProperties2, vkQueueWaitIdle
 *    readback… ABI oyunu yok, loader emülasyonu yok.
 *
 * NE YAPAR (Intel HD Graphics 400 personası — TÜM Vulkan görünürlüğü):
 *  1. VkPhysicalDeviceProperties: apiVersion→1.3.1, driverVersion→Intel,
 *     vendorID→0x8086, deviceID→0x5A84, deviceType→1 (INTEGRATED —
 *     llvmpipe'ın CPU(4) sınıf sızıntısı), deviceName→"Intel(R) HD
 *     Graphics 400" (doğru ofset +20; v2'nin +16 hatası "l(R) HD
 *     Graphics 400" sızdırıyordu).
 *  2. pNext: VkPhysicalDeviceDriverProperties driverName→"Intel
 *     Corporation" (+16), driverInfo→"Intel build 31.0.101.2115" (+272).
 *  3. Tohumlu KONUMSAL-DETERMİNİSTİK readback pertürbasyonu (v2 mirası):
 *     vkQueueWaitIdle sonrası eşlenmiş HOST_VISIBLE TRANSFER_DST
 *     tamponlarına — JS'in erişemediği kanallar (captureStream,
 *     OffscreenCanvas, drawImage→2D) dahil TÜM okumalar aynı tohumu görür.
 *  4. dawn (WebGPU) adapter.info aynı kişiden beslenir → iphey gpuBench
 *     TAKEN olur; P regex (swiftshader|llvmpipe|lavapipe|softpipe|
 *     basic render|software) eşleşmez → butterfly GPU-sınıf kanadı düşer.
 *
 * ETKİNLEŞTİRME (yalnız bizim lansmanlar):
 *   FAKEGPU_LAYER=1   (enable_environment kapısı — implicit katman yalnız
 *                      bu env görünürse etkin; diğer süreçler etkilenmez)
 *   XDG_DATA_HOME=…   (implicit_layer.d keşif yolu)
 *   FAKEVK_SEED=<hex> (pertürbasyon tohumu)
 *   FAKEVK_TRACE=1    (/tmp/fakevk_trace.log)
 * Kurulum: lvp_persona.py layer --install
 */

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
#define VK_ERROR_INITIALIZATION_FAILED     -3
#define VK_BUFFER_USAGE_TRANSFER_DST_BIT    0x00000002u
#define VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT 0x00000002u
#define VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU 1

#define VK_ST_INSTANCE_CREATE_INFO     1
#define VK_ST_DEVICE_CREATE_INFO       2
#define VK_ST_LOADER_INSTANCE_CREATE_INFO 47
#define VK_ST_LOADER_DEVICE_CREATE_INFO   48
#define VK_LAYER_LINK_INFO                 0
#define VK_ST_PHYS_DEV_DRIVER_PROPS   1000196000

/* VkPhysicalDeviceProperties (hex kanıtlı ofsetler) */
#define PDP_API_OFF       0
#define PDP_DRIVERVER_OFF 4
#define PDP_VENDOR_OFF    8
#define PDP_DEVICE_OFF    12
#define PDP_TYPE_OFF      16     /* deviceType */
#define PDP_NAME_OFF      20     /* deviceName[256] */
/* VkPhysicalDeviceProperties2: sType@0 pNext@8 properties@16 */
#define PD2_PROPS_OFF     16
/* VkPhysicalDeviceDriverProperties — TUR-8 DÜZELTMESİ (trace hex kanıtı):
 *   sType@0 pNext@8 driverID@16 driverName[256]@20 driverInfo[320]@276
 * Eski ofsetler (name@16 info@272) driverName'i driverID'NİN ÜSTÜNE
 * yazıyordu → okuyucu (ANGLE) @20'den "l Corporation" okuyordu ve
 * driverID=13=MESA_LLVMPIPE ham sızıyordu (drvRAW dökümü: 0d000000). */
#define DRV_ID_OFF       16     /* VkDriverId (uint32) */
#define DRV_NAME_OFF     20     /* driverName[256] */
#define DRV_INFO_OFF     276    /* driverInfo[320] */
/* VkInstanceCreateInfo/VkDeviceCreateInfo: sType@0 pNext@8
 * VkLayerInstanceCreateInfo: sType@0 pNext@8 function@16 pLayerInfo@24
 *   (VkLayerInstanceLink*: pNext@0 gipa@8 gdpa@16)
 * VkLayerDeviceCreateInfo: aynı düzen */
#define CI_PNEXT_OFF      8
#define LCI_LAYERINFO_OFF 24
#define LINK_GIPA_OFF     8
#define LINK_GDPA_OFF     16

/* VkBufferCreateInfo / VkMemoryAllocateInfo */
#define BCI_FLAGS_OFF 16
#define BCI_SIZE_OFF  24
#define BCI_USAGE_OFF 32
#define MAI_SIZE_OFF  16
#define MAI_TYPE_OFF  24

/* ---------------- profil ---------------- */
static uint32_t P_VENDOR_ID    = 0x8086;
static uint32_t P_DEVICE_ID    = 0x5A84;
static uint32_t P_DEVICE_TYPE  = VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU;
static uint32_t P_API_VERSION  = 0x00403001u;   /* 1.3.1 */
static uint32_t P_DRIVER_VERSION = 0x1F00935u;
static const char *P_DEVICE_NAME = "Intel(R) HD Graphics 400";
/* VK_DRIVER_ID_INTEL_OPEN_SOURCE_MESA = 6 (önceki: yazılmıyordu → 13
 * MESA_LLVMPIPE okunuyordu — drvRAW izi) */
static uint32_t P_DRIVER_ID = 6;
static const char *P_DRIVER_NAME = "Intel Corporation";
static const char *P_DRIVER_INFO = "Intel build 31.0.101.2115";
static uint32_t P_SEED = 0x4C565032u;
static int g_init = 0;

static void log_init(void)
{
    const char *e;
    if ((e = getenv("FAKEVK_SEED")))        P_SEED = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_VENDOR_ID")))   P_VENDOR_ID = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAVEVK_DEVICE_ID")));
    if ((e = getenv("FAKEVK_DEVICE_ID")))    P_DEVICE_ID = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_DEVICE_TYPE")))  P_DEVICE_TYPE = (uint32_t)strtoul(e, NULL, 0);
    if ((e = getenv("FAKEVK_API_VERSION")))  P_API_VERSION = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_DRIVER_VERSION"))) P_DRIVER_VERSION = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_DEVICE_NAME")))  P_DEVICE_NAME = e;
    if ((e = getenv("FAKEVK_DRIVER_ID")))   P_DRIVER_ID = (uint32_t)strtoul(e, NULL, 0);
    if ((e = getenv("FAKEVK_DRIVER_NAME")))  P_DRIVER_NAME = e;
    if ((e = getenv("FAKEVK_DRIVER_INFO")))  P_DRIVER_INFO = e;
    g_init = 1;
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

static Buf *bufs = NULL;
static Mem *mems = NULL;

#define MAX_MEM_TYPES 32
static VkMemoryPropertyFlags memtype_flags[MAX_MEM_TYPES];
static int n_memtypes = 0;

/* pthread'siz basit spin kilit — GPU sürecinde yeterli, bağımlılık yok */
static volatile int lk = 0;
static void lock_take(void) { while (__sync_lock_test_and_set(&lk, 1)) while (lk) ; }
static void lock_give(void) { __sync_lock_release(&lk); }

/* ---------------- zincir (next) ---------------- */
static PFN_vkVoidFunction (*next_gipa)(VkInstance, const char *);
static PFN_vkVoidFunction (*next_gdpa)(VkDevice, const char *);

typedef void     (*PFNV_props)(VkPhysicalDevice, void *);
typedef VkResult (*PFNV_qwait)(VkQueue);
typedef VkResult (*PFNV_createbuf)(VkDevice, const void *, void *, void *);
typedef VkResult (*PFNV_allocmem)(VkDevice, const void *, void *, void *);
typedef VkResult (*PFNV_bindbuf)(VkDevice, VkBuffer, VkDeviceMemory, VkDeviceSize);
typedef VkResult (*PFNV_mapmem)(VkDevice, VkDeviceMemory, VkDeviceSize,
                                VkDeviceSize, uint32_t, void **);
typedef void     (*PFNV_unmapmem)(VkDevice, VkDeviceMemory);
typedef void     (*PFNV_destroybuf)(VkDevice, VkBuffer, const void *);
typedef void     (*PFNV_freemem)(VkDevice, VkDeviceMemory, const void *);
typedef VkResult (*PFN_createInst)(const void *, const void *, void **);
typedef VkResult (*PFN_createDev)(VkPhysicalDevice, const void *,
                                  const void *, void **);

static PFNV_props      n_props;
static PFNV_props      n_props2, n_memprops2;
static PFNV_qwait      n_qwait;
static PFN_createDev   n_createDev;
static PFNV_createbuf  n_createbuf;
static PFNV_allocmem   n_allocmem;
static PFNV_bindbuf    n_bindbuf;
static PFNV_mapmem     n_mapmem;
static PFNV_unmapmem   n_unmapmem;
static PFNV_destroybuf n_destroybuf;
static PFNV_freemem    n_freemem;

/* ---------------- kimlik yaması ---------------- */
static void patch_props(char *props)
{
    if (!props) return;
    *(uint32_t *)(props + PDP_API_OFF)       = P_API_VERSION;
    *(uint32_t *)(props + PDP_DRIVERVER_OFF) = P_DRIVER_VERSION;
    *(uint32_t *)(props + PDP_VENDOR_OFF)    = P_VENDOR_ID;
    *(uint32_t *)(props + PDP_DEVICE_OFF)    = P_DEVICE_ID;
    *(uint32_t *)(props + PDP_TYPE_OFF)       = P_DEVICE_TYPE;
    memset(props + PDP_NAME_OFF, 0, 256);
    strncpy(props + PDP_NAME_OFF, P_DEVICE_NAME, 255);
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
static void w_props(VkPhysicalDevice pd, void *p)
{
    w_trace("w_props");
    n_props(pd, p);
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
    /* n_props2 gipa çözümlemesinde (geçerli instance ile) yakalandı */
    if (!n_props2) return;
    n_props2(pd, p2);
    if (getenv("FAKEVK_TRACE")) {
        FILE *t = fopen("/tmp/fakevk_trace.log", "a");
        if (t) { char *props = (char *)p2 + PD2_PROPS_OFF;
            fprintf(t, "v2 pd=%p stype=%u vid=0x%04x name='%.40s'\n",
                    (void *)pd, *(unsigned *)p2,
                    *(unsigned *)(props + PDP_VENDOR_OFF),
                    props + PDP_NAME_OFF);
            /* HAM driverProps dökümü (yamadan ÖNCE) — ABI kanıtı */
            uint64_t *cur = (uint64_t *)((char *)p2 + 8);
            while (cur && *cur) {
                char *st = (char *)*cur;
                if (*(uint32_t *)st == VK_ST_PHYS_DEV_DRIVER_PROPS) {
                    fprintf(t, "drvRAW:");
                    for (int i = 0; i < 64; i++)
                        fprintf(t, "%02x", (unsigned char)st[i]);
                    fprintf(t, "\n");
                }
                cur = (uint64_t *)(st + 8);
            }
            fclose(t); }
    }
    patch_props((char *)p2 + PD2_PROPS_OFF);
    patch_pnext_chain(p2);
}

static PFNV_props n_memprops_cache;

static void w_memprops(VkPhysicalDevice pd, void *props)
{
    if (!n_memprops_cache) return;
    n_memprops_cache(pd, props);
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
    if (!n_memprops2) return;
    n_memprops2(pd, p2);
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
    VkResult r = n_qwait(q);
    if (r == VK_SUCCESS) {
        lock_take();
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
        lock_give();
    }
    return r;
}

static VkResult w_createbuf(VkDevice dev, const void *ci, void *alloc,
                            void *out)
{
    VkResult r = n_createbuf(dev, ci, alloc, out);
    if (r == VK_SUCCESS && ci && out) {
        VkBufferUsageFlags usage =
            *(VkBufferUsageFlags *)((const char *)ci + BCI_USAGE_OFF);
        if (usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) {
            Buf *b = (Buf *)calloc(1, sizeof *b);
            if (b) {
                b->buf  = *(VkBuffer *)out;
                b->size = *(VkDeviceSize *)((const char *)ci + BCI_SIZE_OFF);
                lock_take();
                b->next = bufs; bufs = b;
                lock_give();
            }
        }
    }
    return r;
}

static VkResult w_allocmem(VkDevice dev, const void *ai, void *alloc,
                           void *out)
{
    VkResult r = n_allocmem(dev, ai, alloc, out);
    if (r == VK_SUCCESS && ai && out) {
        uint32_t type = *(uint32_t *)((const char *)ai + MAI_TYPE_OFF);
        if (type < (uint32_t)n_memtypes &&
            (memtype_flags[type] & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)) {
            Mem *m = (Mem *)calloc(1, sizeof *m);
            if (m) {
                m->mem = *(VkDeviceMemory *)out;
                m->host_visible = 1;
                lock_take();
                m->next = mems; mems = m;
                lock_give();
            }
        }
    }
    return r;
}

static VkResult w_bindbuf(VkDevice dev, VkBuffer buf, VkDeviceMemory mem,
                          VkDeviceSize off)
{
    VkResult r = n_bindbuf(dev, buf, mem, off);
    if (r == VK_SUCCESS) {
        lock_take();
        for (Buf *b = bufs; b; b = b->next)
            if (b->buf == buf) { b->mem = mem; b->mem_off = off; }
        lock_give();
    }
    return r;
}

static VkResult w_mapmem(VkDevice dev, VkDeviceMemory mem, VkDeviceSize off,
                         VkDeviceSize size, uint32_t flags, void **pp)
{
    VkResult r = n_mapmem(dev, mem, off, size, flags, pp);
    if (r == VK_SUCCESS && pp && *pp) {
        lock_take();
        for (Mem *m = mems; m; m = m->next)
            if (m->mem == mem) {
                m->mapped = (uint8_t *)*pp;
                m->map_size = size == (~0ull) ? (1 << 26) : size;
            }
        lock_give();
    }
    return r;
}

static void w_unmapmem(VkDevice dev, VkDeviceMemory mem)
{
    lock_take();
    for (Mem *m = mems; m; m = m->next)
        if (m->mem == mem) { m->mapped = NULL; m->map_size = 0; }
    lock_give();
    n_unmapmem(dev, mem);
}

static void w_destroybuf(VkDevice dev, VkBuffer buf, const void *a)
{
    lock_take();
    Buf **pp = &bufs;
    while (*pp) {
        if ((*pp)->buf == buf) { Buf *d = *pp; *pp = d->next; free(d); }
        else pp = &(*pp)->next;
    }
    lock_give();
    n_destroybuf(dev, buf, a);
}

static void w_freemem(VkDevice dev, VkDeviceMemory mem, const void *a)
{
    lock_take();
    Mem **pp = &mems;
    while (*pp) {
        if ((*pp)->mem == mem) { Mem *d = *pp; *pp = d->next; free(d); }
        else pp = &(*pp)->next;
    }
    lock_give();
    n_freemem(dev, mem, a);
}

/* ---------------- instance yaratma: zincir kurulumu ---------------- */
static VkResult w_createInstance(const void *ci, const void *alloc,
                                 void **inst_out)
{
    if (getenv("FAKEVK_TRACE")) {
        FILE *t = fopen("/tmp/fakevk_trace.log", "a");
        if (t) { fprintf(t, "w_createInstance: ci=%p pNext=%p\n", ci,
                         ci ? *(const void *const *)((const char *)ci + 8) : 0); fclose(t); }
    }
    const char *pn = *(const char *const *)((const char *)ci + CI_PNEXT_OFF);
    while (pn) {
        uint32_t st = *(const uint32_t *)pn;
        if (getenv("FAKEVK_TRACE")) {
            FILE *t = fopen("/tmp/fakevk_trace.log", "a");
            if (t) { fprintf(t, "  chain st=%u fn=%u\n", st,
                             *(const uint32_t *)(pn + 16)); fclose(t); }
        }
        if (st == VK_ST_LOADER_INSTANCE_CREATE_INFO) {
            /* function@16 == VK_LAYER_LINK_INFO(0) kontrolü */
            uint32_t fn = *(const uint32_t *)(pn + 16);
            if (fn == VK_LAYER_LINK_INFO) {
                void **link = *(void ***)(pn + LCI_LAYERINFO_OFF);
                next_gipa = (PFN_vkVoidFunction (*)(VkInstance, const char *))
                    *(void **)((char *)link + LINK_GIPA_OFF);
                next_gdpa = (PFN_vkVoidFunction (*)(VkDevice, const char *))
                    *(void **)((char *)link + LINK_GDPA_OFF);
                /* zinciri bir halka ilerlet (loader bunu bekler) */
                *(void ***)(pn + LCI_LAYERINFO_OFF) = (void **)*link;
                break;
            }
        }
        pn = *(const char *const *)(pn + 8);
    }
    if (!next_gipa) return VK_ERROR_INITIALIZATION_FAILED;
    PFN_createInst real = (PFN_createInst)next_gipa(NULL, "vkCreateInstance");
    return real(ci, alloc, inst_out);
}

static VkResult w_createDevice(VkPhysicalDevice pd, const void *ci,
                               const void *alloc, void **dev_out)
{
    const char *pn = *(const char *const *)((const char *)ci + CI_PNEXT_OFF);
    while (pn) {
        uint32_t st = *(const uint32_t *)pn;
        if (st == VK_ST_LOADER_DEVICE_CREATE_INFO &&
            *(const uint32_t *)(pn + 16) == VK_LAYER_LINK_INFO) {
            void **link = *(void ***)(pn + LCI_LAYERINFO_OFF);
            next_gdpa = (PFN_vkVoidFunction (*)(VkDevice, const char *))
                *(void **)((char *)link + LINK_GDPA_OFF);
            *(void ***)(pn + LCI_LAYERINFO_OFF) = (void **)*link;
            break;
        }
        pn = *(const char *const *)(pn + 8);
    }
    if (!n_createDev) return VK_ERROR_INITIALIZATION_FAILED;
    return n_createDev(pd, ci, alloc, dev_out);
}

/* ---------------- gipa / gdpa ---------------- */
static PFN_vkVoidFunction layer_gipa(VkInstance inst, const char *name)
{
    PFN_vkVoidFunction real;
    if (!strcmp(name, "vkCreateInstance"))
        return (PFN_vkVoidFunction)w_createInstance;
    real = next_gipa(inst, name);
    /* v3 KANIT: lavapipe yalnız "…2KHR" bilir → NULL'da takma adı dene */
    if (!real && !strcmp(name, "vkGetPhysicalDeviceProperties2"))
        real = next_gipa(inst, "vkGetPhysicalDeviceProperties2KHR");
    if (!real && !strcmp(name, "vkGetPhysicalDeviceMemoryProperties2"))
        real = next_gipa(inst, "vkGetPhysicalDeviceMemoryProperties2KHR");
    if (!real) return NULL;
    if (!strcmp(name, "vkGetPhysicalDeviceProperties")) {
        n_props = (PFNV_props)real;
        return (PFN_vkVoidFunction)w_props;
    }
    if (!strcmp(name, "vkGetPhysicalDeviceProperties2") ||
        !strcmp(name, "vkGetPhysicalDeviceProperties2KHR")) {
        n_props2 = (PFNV_props)real;
        return (PFN_vkVoidFunction)w_props2;
    }
    if (!strcmp(name, "vkGetPhysicalDeviceMemoryProperties")) {
        n_memprops_cache = (PFNV_props)real;
        return (PFN_vkVoidFunction)w_memprops;
    }
    if (!strcmp(name, "vkGetPhysicalDeviceMemoryProperties2") ||
        !strcmp(name, "vkGetPhysicalDeviceMemoryProperties2KHR")) {
        n_memprops2 = (PFNV_props)real;
        return (PFN_vkVoidFunction)w_memprops2;
    }
    if (!strcmp(name, "vkCreateDevice")) {
        n_createDev = (PFN_createDev)real;
        return (PFN_vkVoidFunction)w_createDevice;
    }
    return real;
}

static PFN_vkVoidFunction layer_gdpa(VkDevice dev, const char *name)
{
    PFN_vkVoidFunction real;
    if (!strcmp(name, "vkCreateDevice"))
        return (PFN_vkVoidFunction)w_createDevice;
    real = next_gdpa(dev, name);
    if (!real) return NULL;
    if (!strcmp(name, "vkQueueWaitIdle")) {
        n_qwait = (PFNV_qwait)real;
        return (PFN_vkVoidFunction)w_qwait;
    }
    if (!strcmp(name, "vkCreateBuffer")) {
        n_createbuf = (PFNV_createbuf)real;
        return (PFN_vkVoidFunction)w_createbuf;
    }
    if (!strcmp(name, "vkAllocateMemory")) {
        n_allocmem = (PFNV_allocmem)real;
        return (PFN_vkVoidFunction)w_allocmem;
    }
    if (!strcmp(name, "vkBindBufferMemory")) {
        n_bindbuf = (PFNV_bindbuf)real;
        return (PFN_vkVoidFunction)w_bindbuf;
    }
    if (!strcmp(name, "vkMapMemory")) {
        n_mapmem = (PFNV_mapmem)real;
        return (PFN_vkVoidFunction)w_mapmem;
    }
    if (!strcmp(name, "vkUnmapMemory")) {
        n_unmapmem = (PFNV_unmapmem)real;
        return (PFN_vkVoidFunction)w_unmapmem;
    }
    if (!strcmp(name, "vkDestroyBuffer")) {
        n_destroybuf = (PFNV_destroybuf)real;
        return (PFN_vkVoidFunction)w_destroybuf;
    }
    if (!strcmp(name, "vkFreeMemory")) {
        n_freemem = (PFNV_freemem)real;
        return (PFN_vkVoidFunction)w_freemem;
    }
    return real;
}

/* ---------------- dışa açılan semboller ---------------- */
__attribute__((visibility("default")))
PFN_vkVoidFunction vkGetInstanceProcAddr(VkInstance inst, const char *name)
{
    if (!g_init) log_init();
    /* BOOTSTRAP KRİTİĞİ: loader instance zinciri kurarken katmanın
     * vkCreateInstance'ını ister — next_gipa henüz YOK; burada yanıtlamak
     * ZORUNDAYIZ yoksa zincir kurulmaz (-3). */
    if (!strcmp(name, "vkCreateInstance"))
        return (PFN_vkVoidFunction)w_createInstance;
    if (next_gipa) return layer_gipa(inst, name);
    return NULL;
}

__attribute__((visibility("default")))
PFN_vkVoidFunction vkGetDeviceProcAddr(VkDevice dev, const char *name)
{
    if (next_gdpa) return layer_gdpa(dev, name);
    return NULL;
}

/* loader keşif istekleri: passthrough yerine boş dürüst yanıtlar */
__attribute__((visibility("default")))
VkResult vkEnumerateInstanceExtensionProperties(const char *layer,
                                                uint32_t *count, void *props)
{
    (void)layer; (void)props;
    if (count) *count = 0;
    return VK_SUCCESS;
}

__attribute__((visibility("default")))
VkResult vkEnumerateDeviceExtensionProperties(VkPhysicalDevice pd,
                                              const char *layer,
                                              uint32_t *count, void *props)
{
    (void)pd; (void)layer; (void)props;
    if (count) *count = 0;
    return VK_SUCCESS;
}
