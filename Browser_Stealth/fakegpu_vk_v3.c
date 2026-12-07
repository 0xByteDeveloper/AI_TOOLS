/*
 * fakegpu_vk.c — v3 "GOD MODE" vekil Vulkan ICD
 * ================================================================
 * llvmpipe/lavapipe üstüne biner, cihaz kimliğini TÜM Vulkan
 * görünürlüğünde tutarlı bir Intel HD Graphics 400 personasına çevirir:
 * ANGLE (WebGL) + dawn (WebGPU) + readback kanalları AYNI hikâyeyi görür.
 *
 * v2 → v3 DEĞİŞİKLİKLERİ (her biri ölçülmüş gerekçeyle):
 *
 *  1. ABI DÜZELTME (KRİTİK — 2026-12-08 hex kanıtı):
 *     VkPhysicalDeviceProperties gerçekte şöyledir:
 *       apiVersion@0 driverVersion@4 vendorID@8 deviceID@12
 *       deviceType@16  deviceName@20          ← v2 ismi +16'ya yazıyordu!
 *     v2'nin yaptığı: strncpy(+16) → deviceType'ın üstüne "Inte"
 *     yazıyordu → görünen isim "l(R) HD Graphics 400" kalıyordu
 *     (loader günlüğü kanıtı) ve deviceType çöpe dönüyordu.
 *  2. VkPhysicalDeviceDriverProperties ofsetleri:
 *       driverName@16, driverInfo@272  (v2: 24/280 YANLIŞTI → yama
 *       isimden 8 bayt ileriye yazıyordu → boş string kalıyordu)
 *  3. deviceType = 1 (INTEGRATED_GPU): llvmpipe 4 (CPU) raporluyordu —
 *     "software rasterizer sınıfı" sızıntısı. HD 400 = entegre GPU.
 *  4. apiVersion = 1.3.x (llvmpipe 1.4.305 Mesa-dev sürümü sızıntıydı).
 *  5. driverVersion Intel tarzı (0x1F00935).
 *  6. vk_icdNegotiateLoaderICDInterfaceVersion: TAVAN 5 (v2'deki 3 tavanı
 *     yeni loader'da LDP_DRIVER_7 politikasıyla reddediliyordu:
 *     "supports Vulkan 1.4, but only supports loader interface version 3.
 *      Interface version 5 or newer required" — loader günlüğü kanıtı).
 *  7. Tohumlu KONUMSAL-DETERMİNİSTİK readback pertürbasyonu aynen
 *     korundu (v2 kanıtı: ham llvmpipe hash 3811818732 → 2786590720,
 *     çift okumada aynı).
 *
 * Ortam değişkenleri:
 *   FAKEVK_SEED       tohum (hex)        — pertürbasyon kimliği
 *   FAKEVK_VENDOR_ID  varsayılan 8086
 *   FAKEVK_DEVICE_ID  varsayılan 5A84 (Apollo Lake HD 400 ailesi)
 *   FAKEVK_DEVICE_NAME / FAKEVK_DRIVER_NAME / FAKEVK_DRIVER_INFO
 *   FAKEVK_LOG=1      stderr özet
 *   FAKEVK_TRACE=1    /tmp/fakevk_trace.log çağrı dökümü
 *   FAKEVK_REAL_ICD   sarmalanan ICD (varsayılan lavapipe)
 *
 * Derleme:
 *   gcc -O2 -fPIC -shared -o fakegpu_vk.so fakegpu_vk.c -ldl -lpthread
 * Kurulum: lvp_persona.py icd --swap (json → bu .so)
 */

#include <dlfcn.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------- Vulkan ABI (header'sız, KANITLANMIŞ ofsetler) --------
 * VkPhysicalDeviceProperties (x86-64):
 *   apiVersion@0 driverVersion@4 vendorID@8 deviceID@12
 *   deviceType@16 deviceName[256]@20  pipelineCacheUUID@276 …
 * (2026-12-08: ham lavapipe + SwiftShader hex dökümüyle doğrulandı —
 *  her iki ICD'de de +16'da 4 = VK_PHYSICAL_DEVICE_TYPE_CPU vardı.)
 */
typedef void *VkInstance, *VkPhysicalDevice, *VkDevice, *VkQueue,
             *VkBuffer, *VkDeviceMemory;
typedef int32_t  VkResult;
typedef uint32_t VkStructureType, VkBufferUsageFlags, VkMemoryPropertyFlags;
typedef uint64_t VkDeviceSize;
typedef void *(*PFN_vkVoidFunction)(void);

#define VK_SUCCESS                        0
#define VK_BUFFER_USAGE_TRANSFER_DST_BIT  0x00000002u
#define VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT 0x00000002u
#define VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU 1

#define VK_ST_PHYS_DEV_PROPS_2        1000059001
#define VK_ST_PHYS_DEV_DRIVER_PROPS   1000196000
/* VkPhysicalDeviceProperties alan ofsetleri (v3 düzeltmesi) */
#define PDP_API_OFF      0
#define PDP_DRIVERVER_OFF 4
#define PDP_VENDOR_OFF   8
#define PDP_DEVICE_OFF   12
#define PDP_TYPE_OFF     16   /* deviceType — v2 burayı bilmiyordu */
#define PDP_NAME_OFF     20   /* deviceName — v2 +16 sanıyordu */

/* VkPhysicalDeviceProperties2: sType@0 pNext@8 properties@16 */
#define PD2_PROPS_OFF    16
/* VkPhysicalDeviceDriverProperties:
 * sType@0 pNext@8 driverName[256]@16 driverInfo[256]@272 (v3 düzeltmesi) */
#define DRV_NAME_OFF     16
#define DRV_INFO_OFF     272

/* VkBufferCreateInfo alan ofsetleri (x86-64) */
#define BCI_FLAGS_OFF 16
#define BCI_SIZE_OFF  24
#define BCI_USAGE_OFF 32
/* VkMemoryAllocateInfo */
#define MAI_SIZE_OFF  16
#define MAI_TYPE_OFF  24

/* ---------------- profil ---------------- */
static uint32_t P_VENDOR_ID   = 0x8086;
static uint32_t P_DEVICE_ID   = 0x5A84;   /* Apollo Lake HD Graphics 400 */
static uint32_t P_DEVICE_TYPE  = VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU;
static uint32_t P_API_VERSION = 0x00403001u;  /* 1.3.1 */
static uint32_t P_DRIVER_VERSION = 0x1F00935u;/* Intel 31.0.101.2115 tarzı */
static const char *P_DEVICE_NAME = "Intel(R) HD Graphics 400";
static const char *P_DRIVER_NAME = "Intel Corporation";
static const char *P_DRIVER_INFO = "Intel build 31.0.101.2115";
static const char *REAL_ICD_DEFAULT =
    "/home/z/.browser-stealth/zoo/vulkan/usr/lib/x86_64-linux-gnu/"
    "libvulkan_lvp.so";
static uint32_t P_SEED = 0x4C565032u;
static int P_LOG = 0;

static void *real_lib = NULL;
static PFN_vkVoidFunction (*real_gipa)(VkInstance, const char *);

/* ---------------- takip (v2'den aynen) ---------------- */
typedef struct Buf {
    VkBuffer     buf;
    VkDeviceMemory mem;
    VkDeviceSize mem_off;
    VkDeviceSize size;
    struct Buf  *next;
} Buf;
typedef struct Mem {
    VkDeviceMemory mem;
    uint8_t    *mapped;
    VkDeviceSize map_size;
    int         host_visible;
    struct Mem *next;
} Mem;

static pthread_mutex_t lk = PTHREAD_MUTEX_INITIALIZER;
static Buf *bufs = NULL;
static Mem *mems = NULL;

#define MAX_MEM_TYPES 32
static VkMemoryPropertyFlags memtype_flags[MAX_MEM_TYPES];
static int n_memtypes = 0;

static void log_init(void)
{
    const char *e;
    if ((e = getenv("FAKEVK_SEED")))       P_SEED = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_VENDOR_ID")))  P_VENDOR_ID = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_DEVICE_ID")))  P_DEVICE_ID = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_DEVICE_TYPE"))) P_DEVICE_TYPE = (uint32_t)strtoul(e, NULL, 0);
    if ((e = getenv("FAKEVK_API_VERSION"))) P_API_VERSION = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_DRIVER_VERSION"))) P_DRIVER_VERSION = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_DEVICE_NAME"))) P_DEVICE_NAME = e;
    if ((e = getenv("FAKEVK_DRIVER_NAME"))) P_DRIVER_NAME = e;
    if ((e = getenv("FAKEVK_DRIVER_INFO"))) P_DRIVER_INFO = e;
    if ((e = getenv("FAKEVK_LOG")))         P_LOG = atoi(e);
}

/* ---------------- tohumlu KONUMSAL pertürbasyon (v2 aynen) -----------
 * gürültü = f(SEED, konum) → aynı girdi her zaman aynı çıktı;
 * seyrek (her ~64. bayt) → görsel olarak görünmez, her hash'i kırar. */
static inline uint8_t noise_at(uint64_t pos)
{
    uint64_t h = (uint64_t)P_SEED * 0x9E3779B97F4A7C15ull ^ (pos + 1);
    h ^= h >> 33; h *= 0xFF51AFD7ED558CCDull; h ^= h >> 33;
    return (uint8_t)(h & 0x03);          /* 0..3 → 1-2 bit değişim */
}

static void perturb(uint8_t *p, VkDeviceSize n)
{
    if (!p || n < 4096) return;           /* küçük tampon: readback değil */
    for (uint64_t i = 0; i < n; i += 64)
        p[i] ^= (uint8_t)(1u | noise_at(i));
}

/* ---------------- iz ---------------- */
static void w_trace(const char *fn)
{
    if (getenv("FAKEVK_TRACE")) {
        FILE *t = fopen("/tmp/fakevk_trace.log", "a");
        if (t) { fprintf(t, "CALL %s\n", fn); fclose(t); }
    }
}

typedef VkResult (*PFN_vkGetPhysDevProps)(VkPhysicalDevice, void *);
typedef VkResult (*PFN_vkGetPhysDevProps2)(VkPhysicalDevice, void *);
typedef VkResult (*PFN_vkQueueWaitIdle)(VkQueue);
typedef VkResult (*PFN_vkCreateBuffer)(VkDevice, const void *, void *, void *);
typedef VkResult (*PFN_vkAllocateMemory)(VkDevice, const void *, void *, void *);
typedef VkResult (*PFN_vkBindBufferMemory)
    (VkDevice, VkBuffer, VkDeviceMemory, VkDeviceSize);
typedef VkResult (*PFN_vkMapMemory)
    (VkDevice, VkDeviceMemory, VkDeviceSize, VkDeviceSize, uint32_t, void **);
typedef void    (*PFN_vkUnmapMemory)(VkDevice, VkDeviceMemory);
typedef void    (*PFN_vkDestroyBuffer)(VkDevice, VkBuffer, const void *);
typedef void    (*PFN_vkFreeMemory)(VkDevice, VkDeviceMemory, const void *);
typedef VkResult (*PFN_vkGetPhysDevMemProps)(VkPhysicalDevice, void *);
typedef PFN_vkVoidFunction (*PFN_vkGetInstanceProcAddr)(VkInstance, const char *);
typedef PFN_vkVoidFunction (*PFN_vkGetDeviceProcAddr)(VkDevice, const char *);

static PFN_vkGetPhysDevProps   r_GetProps;
static PFN_vkGetPhysDevProps2  r_GetProps2;
static PFN_vkQueueWaitIdle     r_QueueWaitIdle;
static PFN_vkCreateBuffer      r_CreateBuffer;
static PFN_vkAllocateMemory    r_AllocateMemory;
static PFN_vkBindBufferMemory  r_BindBufferMemory;
static PFN_vkMapMemory         r_MapMemory;
static PFN_vkUnmapMemory       r_UnmapMemory;
static PFN_vkDestroyBuffer     r_DestroyBuffer;
static PFN_vkFreeMemory        r_FreeMemory;
static PFN_vkGetPhysDevMemProps r_MemProps, r_MemProps2;
static PFN_vkGetInstanceProcAddr r_gipa_inst;
static PFN_vkGetDeviceProcAddr   r_gdpa;

/* ---------------- ortak kimlik yaması ---------------- */
static void patch_props(char *props)
{
    if (!props) return;
    *(uint32_t *)(props + PDP_API_OFF)      = P_API_VERSION;
    *(uint32_t *)(props + PDP_DRIVERVER_OFF)= P_DRIVER_VERSION;
    *(uint32_t *)(props + PDP_VENDOR_OFF)   = P_VENDOR_ID;
    *(uint32_t *)(props + PDP_DEVICE_OFF)   = P_DEVICE_ID;
    *(uint32_t *)(props + PDP_TYPE_OFF)     = P_DEVICE_TYPE;   /* v3 */
    memset(props + PDP_NAME_OFF, 0, 256);                       /* v3 */
    strncpy(props + PDP_NAME_OFF, P_DEVICE_NAME, 255);          /* v3 */
}

static void patch_pnext_chain(void *p2)
{
    /* pNext zincirisindeki VkPhysicalDeviceDriverProperties'ı yamala */
    uint64_t *cur = (uint64_t *)((char *)p2 + 8);
    while (cur && *cur) {
        char *st = (char *)*cur;
        uint32_t stype = *(uint32_t *)st;
        if (stype == VK_ST_PHYS_DEV_DRIVER_PROPS) {
            memset(st + DRV_NAME_OFF, 0, 256);                  /* v3: +16 */
            strncpy(st + DRV_NAME_OFF, P_DRIVER_NAME, 255);
            memset(st + DRV_INFO_OFF, 0, 256);                  /* v3: +272 */
            strncpy(st + DRV_INFO_OFF, P_DRIVER_INFO, 255);
        }
        cur = (uint64_t *)(st + 8);
    }
}

/* ---------------- sarmalayıcılar ---------------- */
static void w_GetProps(VkPhysicalDevice pd, void *p)
{
    w_trace("w_GetProps");
    r_GetProps(pd, p);
    if (getenv("FAKEVK_TRACE")) {
        FILE *t = fopen("/tmp/fakevk_trace.log", "a");
        if (t) { char *pp = (char *)p;
            fprintf(t, "v1 pd=%p vid=0x%04x did=0x%04x type=%u name@20='%.40s'\n",
                    (void *)pd, *(unsigned *)(pp + PDP_VENDOR_OFF),
                    *(unsigned *)(pp + PDP_DEVICE_OFF),
                    *(unsigned *)(pp + PDP_TYPE_OFF),
                    pp + PDP_NAME_OFF); fclose(t); }
    }
    patch_props((char *)p);
}

static void w_GetProps2(VkPhysicalDevice pd, void *p2)
{
    w_trace("w_GetProps2");
    r_GetProps2(pd, p2);
    if (getenv("FAKEVK_TRACE")) {
        FILE *t = fopen("/tmp/fakevk_trace.log", "a");
        if (t) { char *props = (char *)p2 + PD2_PROPS_OFF;
            fprintf(t, "v2 pd=%p stype=%u vid=0x%04x type=%u name@20='%.40s'\n",
                    (void *)pd, *(unsigned *)p2,
                    *(unsigned *)(props + PDP_VENDOR_OFF),
                    *(unsigned *)(props + PDP_TYPE_OFF),
                    props + PDP_NAME_OFF); fclose(t); }
    }
    patch_props((char *)p2 + PD2_PROPS_OFF);
    patch_pnext_chain(p2);
}

static void w_MemProps(VkPhysicalDevice pd, void *props)
{
    r_MemProps(pd, props);
    if (props) {
        uint32_t cnt = *(uint32_t *)props;
        if (cnt > MAX_MEM_TYPES) cnt = MAX_MEM_TYPES;
        n_memtypes = (int)cnt;
        for (uint32_t i = 0; i < cnt; i++)
            memtype_flags[i] =
                *(VkMemoryPropertyFlags *)((char *)props + 4 + i * 8);
    }
}

static void w_MemProps2(VkPhysicalDevice pd, void *p2)
{
    r_MemProps2(pd, p2);
    if (p2) {
        char *props = (char *)p2 + 16;   /* sType@0 pNext@8 props@16 */
        uint32_t cnt = *(uint32_t *)props;
        if (cnt > MAX_MEM_TYPES) cnt = MAX_MEM_TYPES;
        n_memtypes = (int)cnt;
        for (uint32_t i = 0; i < cnt; i++)
            memtype_flags[i] =
                *(VkMemoryPropertyFlags *)((char *)props + 4 + i * 8);
    }
}

static VkResult w_CreateBuffer(VkDevice dev, const void *ci, void *alloc,
                               void *out)
{
    VkResult r = r_CreateBuffer(dev, ci, alloc, out);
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

static VkResult w_AllocateMemory(VkDevice dev, const void *ai, void *alloc,
                                 void *out)
{
    VkResult r = r_AllocateMemory(dev, ai, alloc, out);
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

static VkResult w_BindBufferMemory(VkDevice dev, VkBuffer buf,
                                   VkDeviceMemory mem, VkDeviceSize off)
{
    VkResult r = r_BindBufferMemory(dev, buf, mem, off);
    if (r == VK_SUCCESS) {
        pthread_mutex_lock(&lk);
        for (Buf *b = bufs; b; b = b->next)
            if (b->buf == buf) { b->mem = mem; b->mem_off = off; }
        pthread_mutex_unlock(&lk);
    }
    return r;
}

static VkResult w_MapMemory(VkDevice dev, VkDeviceMemory mem,
                            VkDeviceSize off, VkDeviceSize size,
                            uint32_t flags, void **pp)
{
    VkResult r = r_MapMemory(dev, mem, off, size, flags, pp);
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

static void w_UnmapMemory(VkDevice dev, VkDeviceMemory mem)
{
    pthread_mutex_lock(&lk);
    for (Mem *m = mems; m; m = m->next)
        if (m->mem == mem) { m->mapped = NULL; m->map_size = 0; }
    pthread_mutex_unlock(&lk);
    r_UnmapMemory(dev, mem);
}

static void w_DestroyBuffer(VkDevice dev, VkBuffer buf, const void *a)
{
    pthread_mutex_lock(&lk);
    Buf **pp = &bufs;
    while (*pp) {
        if ((*pp)->buf == buf) { Buf *d = *pp; *pp = d->next; free(d); }
        else pp = &(*pp)->next;
    }
    pthread_mutex_unlock(&lk);
    r_DestroyBuffer(dev, buf, a);
}

static void w_FreeMemory(VkDevice dev, VkDeviceMemory mem, const void *a)
{
    pthread_mutex_lock(&lk);
    Mem **pp = &mems;
    while (*pp) {
        if ((*pp)->mem == mem) { Mem *d = *pp; *pp = d->next; free(d); }
        else pp = &(*pp)->next;
    }
    pthread_mutex_unlock(&lk);
    r_FreeMemory(dev, mem, a);
}

static VkResult w_QueueWaitIdle(VkQueue q)
{
    w_trace("w_QueueWaitIdle");
    VkResult r = r_QueueWaitIdle(q);
    if (r == VK_SUCCESS) {
        /* readback hazırlıkları tamam: eşlenmiş TRANSFER_DST tamponlarına
         * konumsal-tohumlu pertürbasyon uygula (JS'in erişemediği
         * captureStream/OffscreenCanvas dahil TÜM kanallar aynı tohumu görür) */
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

/* ---------------- kesme tablosu ---------------- */
static void ensure_real(void);

/* v3 KANIT (2026-12-08 loader izi): lavapipe gipa'sı
 * "vkGetPhysicalDeviceProperties2" (KHR'sız, 1.1 core adı) için NULL
 * döner, yalnız "...2KHR" bilir → loader Properties2'yi v1'den taklit
 * eder → yamalar HİÇ uygulanmıyordu. Çözüm: NULL gelirse KHR takma adını
 * dene — bizim sarmal her iki addan da aynı yamayı yapar. */
static const char *alias_of(const char *name)
{
    if (!strcmp(name, "vkGetPhysicalDeviceProperties2"))
        return "vkGetPhysicalDeviceProperties2KHR";
    if (!strcmp(name, "vkGetPhysicalDeviceMemoryProperties2"))
        return "vkGetPhysicalDeviceMemoryProperties2KHR";
    return name;
}

static PFN_vkVoidFunction intercept(const char *name, PFN_vkVoidFunction real)
{
    if (getenv("FAKEVK_TRACE")) {
        FILE *t = fopen("/tmp/fakevk_trace.log", "a");
        if (t) { fprintf(t, "%s %p\n", name, (void *)real); fclose(t); }
    }
    if (!real) return NULL;
    if (!strcmp(name, "vkGetPhysicalDeviceProperties")) {
        r_GetProps = (PFN_vkGetPhysDevProps)real;
        return (PFN_vkVoidFunction)w_GetProps;
    }
    if (!strcmp(name, "vkGetPhysicalDeviceProperties2") ||
        !strcmp(name, "vkGetPhysicalDeviceProperties2KHR")) {
        r_GetProps2 = (PFN_vkGetPhysDevProps2)real;
        return (PFN_vkVoidFunction)w_GetProps2;
    }
    if (!strcmp(name, "vkGetPhysicalDeviceMemoryProperties")) {
        r_MemProps = (PFN_vkGetPhysDevMemProps)real;
        return (PFN_vkVoidFunction)w_MemProps;
    }
    if (!strcmp(name, "vkGetPhysicalDeviceMemoryProperties2") ||
        !strcmp(name, "vkGetPhysicalDeviceMemoryProperties2KHR")) {
        r_MemProps2 = (PFN_vkGetPhysDevMemProps)real;
        return (PFN_vkVoidFunction)w_MemProps2;
    }
    if (!strcmp(name, "vkQueueWaitIdle")) {
        r_QueueWaitIdle = (PFN_vkQueueWaitIdle)real;
        return (PFN_vkVoidFunction)w_QueueWaitIdle;
    }
    if (!strcmp(name, "vkCreateBuffer")) {
        r_CreateBuffer = (PFN_vkCreateBuffer)real;
        return (PFN_vkVoidFunction)w_CreateBuffer;
    }
    if (!strcmp(name, "vkAllocateMemory")) {
        r_AllocateMemory = (PFN_vkAllocateMemory)real;
        return (PFN_vkVoidFunction)w_AllocateMemory;
    }
    if (!strcmp(name, "vkBindBufferMemory")) {
        r_BindBufferMemory = (PFN_vkBindBufferMemory)real;
        return (PFN_vkVoidFunction)w_BindBufferMemory;
    }
    if (!strcmp(name, "vkMapMemory")) {
        r_MapMemory = (PFN_vkMapMemory)real;
        return (PFN_vkVoidFunction)w_MapMemory;
    }
    if (!strcmp(name, "vkUnmapMemory")) {
        r_UnmapMemory = (PFN_vkUnmapMemory)real;
        return (PFN_vkVoidFunction)w_UnmapMemory;
    }
    if (!strcmp(name, "vkDestroyBuffer")) {
        r_DestroyBuffer = (PFN_vkDestroyBuffer)real;
        return (PFN_vkVoidFunction)w_DestroyBuffer;
    }
    if (!strcmp(name, "vkFreeMemory")) {
        r_FreeMemory = (PFN_vkFreeMemory)real;
        return (PFN_vkVoidFunction)w_FreeMemory;
    }
    return real;
}

/* loader'ın dispatch tabloları buradan dolar → SARMALARIMIZ devrede */
static PFN_vkVoidFunction w_GetInstanceProcAddr(VkInstance inst,
                                                const char *name)
{
    ensure_real();
    PFN_vkVoidFunction real = r_gipa_inst(inst, name);
    if (!real) real = r_gipa_inst(inst, alias_of(name));
    return intercept(name, real);
}

static PFN_vkVoidFunction w_GetDeviceProcAddr(VkDevice dev, const char *name)
{
    ensure_real();
    PFN_vkVoidFunction real = r_gdpa(dev, name);
    if (!real) real = r_gdpa(dev, alias_of(name));
    return intercept(name, real);
}

/* ---------------- gerçek ICD ---------------- */
static void ensure_real(void)
{
    if (real_lib) return;
    log_init();
    const char *path = getenv("FAKEVK_REAL_ICD");
    if (!path || !*path) path = REAL_ICD_DEFAULT;
    real_lib = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!real_lib) {
        fprintf(stderr, "fakegpu_vk: gerçek ICD açılamadı (%s): %s\n",
                path, dlerror());
        exit(70);
    }
    real_gipa = (PFN_vkVoidFunction (*)(VkInstance, const char *))
        dlsym(real_lib, "vk_icdGetInstanceProcAddr");
    if (!real_gipa) {
        fprintf(stderr, "fakegpu_vk: vk_icdGetInstanceProcAddr yok\n");
        exit(70);
    }
    if (P_LOG)
        fprintf(stderr, "fakegpu_vk v3: vekil aktif (seed=%08x vid=%04x "
                "did=%04x type=%u '%s')\n", P_SEED, P_VENDOR_ID, P_DEVICE_ID,
                P_DEVICE_TYPE, P_DEVICE_NAME);
}

/* ICD giriş noktası: instance-proc çözümlemesi */
PFN_vkVoidFunction fakevk_icd_gipa(VkInstance inst, const char *name)
{
    ensure_real();
    if (!strcmp(name, "vkGetInstanceProcAddr")) {
        r_gipa_inst = (PFN_vkGetInstanceProcAddr)real_gipa;
        return (PFN_vkVoidFunction)w_GetInstanceProcAddr;
    }
    if (!strcmp(name, "vkGetDeviceProcAddr")) {
        r_gdpa = (PFN_vkGetDeviceProcAddr)
            real_gipa(inst, "vkGetDeviceProcAddr");
        return (PFN_vkVoidFunction)w_GetDeviceProcAddr;
    }
    PFN_vkVoidFunction real = real_gipa(inst, name);
    if (!real) real = real_gipa(inst, alias_of(name));
    return intercept(name, real);
}

/* v3: interface TAVANI 5 (v2'deki 3 tavanı yeni loader'da
 * LDP_DRIVER_7 politikasıyla reddediliyordu: api 1.4 manifesti ≥5 ister).
 * 5'te hem vk_icdGetInstanceProcAddr hem vk_icdGetPhysicalDeviceProcAddr
 * yolları BİZİM sarmallarımızdan geçer. */
typedef VkResult (*PFN_vkNegotiateICDInterfaceVersion)(uint32_t *);
static PFN_vkNegotiateICDInterfaceVersion r_neg;

VkResult fakevk_negotiate(uint32_t *ver)
{
    ensure_real();
    r_neg = (PFN_vkNegotiateICDInterfaceVersion)
        dlsym(real_lib, "vk_icdNegotiateLoaderICDInterfaceVersion");
    VkResult r = 0;
    if (r_neg) r = r_neg(ver);
    if (r == 0 && *ver > 5) *ver = 5;
    return r;
}

__attribute__((visibility("default")))
PFN_vkVoidFunction vk_icdGetPhysicalDeviceProcAddr(VkPhysicalDevice pd,
                                                  const char *n)
{
    ensure_real();
    PFN_vkVoidFunction (*r_pdpa)(VkPhysicalDevice, const char *) =
        (PFN_vkVoidFunction (*)(VkPhysicalDevice, const char *))
        dlsym(real_lib, "vk_icdGetPhysicalDeviceProcAddr");
    if (!r_pdpa) return NULL;
    PFN_vkVoidFunction real = r_pdpa(pd, n);
    if (!real) real = r_pdpa(pd, alias_of(n));
    return intercept(n, real);
}

__attribute__((visibility("default")))
PFN_vkVoidFunction vk_icdGetInstanceProcAddr(VkInstance i, const char *n)
{ return fakevk_icd_gipa(i, n); }

__attribute__((visibility("default")))
VkResult vk_icdNegotiateLoaderICDInterfaceVersion(uint32_t *ver)
{ return fakevk_negotiate(ver); }

/* derleyici tatilemi: v2 uyumluluğu için eski sembol */
__attribute__((visibility("default")))
PFN_vkVoidFunction fakevk_icd_gipa_pub(VkInstance i, const char *n)
{ return fakevk_icd_gipa(i, n); }
