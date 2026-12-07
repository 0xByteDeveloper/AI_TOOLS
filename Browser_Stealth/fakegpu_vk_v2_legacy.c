/*
 * fakegpu_vk.c — Vulkan ICD vekili: Chrome'un render duvarının C-seviye antisi.
 *
 * DİRENEN ŞEY NEDİR? (METHODS.md tur-5 kanıt zinciri)
 *   iphey'in butterfly dedektörü WebGL'in gerçek READBACK içeriğini birden
 *   çok kanaldan okur (toDataURL, readPixels, captureStream, OffscreenCanvas,
 *   drawImage→2D …). JS katmanı bunların Hepsini kapatamaz — kanıt: v5
 *   tohumlu readback ile iphey hash'ini değiştirdi (7e27048b→e7c40846) ama
 *   butterfly devam etti → JS'nin göremediği kanal(lar) var.
 *   SwiftShader VE llvmpipe 'yazılım rasterizer' sınıfında → her ikisi de
 *   iddia edilen gerçek GPU ile çelişiyor (apostate+llvmpipe testi kanıtı).
 *
 * ANTİSİ (bu kütüphane — kullanıcının 'dll olur' istediği):
 *   Chrome'un GPU süreci ICD zincirini şöyle görür:
 *     loader → fakegpu_vk.so (bu) → libvulkan_lvp.so (gerçek lavapipe)
 *   1) vkGetPhysicalDeviceProperties(2): vendorID/deviceID/deviceName →
 *      profil GPU'su (varsayılan Intel HD ailesi) → ANGLE kimliği KAYNAKTAN
 *      Intel olur (JS override'dan bağımsız savunma hattı).
 *   2) vkQueueWaitIdle: gerçek beklemeden sonra, eşlenen HOST_VISIBLE
 *      TRANSFER_DST tamponlarına KONUMSAL-DETERMİNİSTİK tohumlu pertürbasyon
 *      → TÜM readback kanalları (JS'in erişemedikleri dahil) aynı tohumlu
 *      pikselleri görür; hash bilinen yazılım imzalarından ayrışır;
 *      ziyaretler arası tutarlıdır (tohum profil sabiti).
 *      Pertürbasyon konumsal: aynı sahne + aynı tohum → aynı bayt,
 *      her zaman (session içi çift-okuma tuzağına karşı).
 *   3) Diğer her şey lavapipe'e şeffaf iletilir.
 *
 * DERLEME
 *   gcc -shared -fPIC -O2 -o fakegpu_vk.so fakegpu_vk.c -ldl -lpthread
 *
 * ICD JSON (Chrome dizinindeki vk_swiftshader_icd.json'a):
 *   { "file_format_version": "1.0.0",
 *     "ICD": { "library_path": "/tam/yol/fakegpu_vk.so",
 *              "api_version": "1.1.3" } }
 *
 * ENV
 *   FAKEVK_REAL_ICD  gerçek lavapipe yolu
 *                    (varsayılan ~/.browser-stealth/zoo/vulkan/.../libvulkan_lvp.so)
 *   FAKEVK_SEED      pertürbasyon tohumu (hex; profil başına sabit →
 *                    iphey 'returning device' tutarlılığı)
 *   FAKEVK_VENDOR_ID (hex, varsayılan 8086 = Intel)
 *   FAKEVK_DEVICE_ID (hex, varsayılan 0155 = HD Graphics 400 ailesi)
 *   FAKEVK_DEVICE_NAME (varsayılan "Intel(R) HD Graphics 400")
 *   FAKEVK_LOG       1 = stderr bir satır özet
 *
 * SINIR (dürüst belge):
 *   - VkPhysicalDeviceDriverProperties (KHR pNext) sürücü dizgileri v1'de
 *     yeniden yazılmaz; ANGLE'ın sonda yazdığı kısa sürücü adı lavapipe
 *     kalabilir → nihai UNMASKED dizgi JS v5 override'ına emanet.
 *   - Pertürbasyon yalnız eşlenmiş TRANSFER_DST tamponlarına uygulanır;
 *     vertex/UBO yüklemeleri (farklı usage bayrakları) dokunulmaz.
 */

#define _GNU_SOURCE
#include <dlfcn.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------- Vulkan ABI (header'sız, kararlı) ---------------- */
typedef void *VkInstance, *VkPhysicalDevice, *VkDevice, *VkQueue,
             *VkBuffer, *VkDeviceMemory, *VkDeviceSize_p;
typedef int32_t VkResult;
typedef uint32_t VkStructureType, VkBufferUsageFlags, VkMemoryPropertyFlags;
typedef uint64_t VkDeviceSize;
typedef void *(*PFN_vkVoidFunction)(void);
typedef void (*PFN_vkVoidFunction_fn)(void);

#define VK_SUCCESS                       0
#define VK_BUFFER_USAGE_TRANSFER_DST_BIT 0x00000002u
#define VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT 0x00000002u

/* vkGetPhysicalDeviceProperties sonuç yapısı — yalnız ilgi alanları */
typedef struct {
    uint32_t apiVersion;      /* +0  */
    uint32_t driverVersion;   /* +4  */
    uint32_t vendorID;        /* +8  */
    uint32_t deviceID;        /* +12 */
    char     deviceName[256]; /* +16 */
    /* gerisi (pipelineCacheUUID, limits, sparse) ABI'de sabit; dokunulmaz */
} FakeVKPhysDevProps;

#define VK_ST_PHYS_DEV_PROPS_2      1000059001
#define VK_ST_PHYS_DEV_DRIVER_PROPS 1000196000
/* VkPhysicalDeviceDriverProperties (KHR) — ilgi: driverName@24, driverInfo@280 */
#define PDP_DRIVER_NAME_OFF 24
#define PDP_DRIVER_INFO_OFF 280

/* VkBufferCreateInfo alan ofsetleri (x86-64) */
#define BCI_FLAGS_OFF 16
#define BCI_SIZE_OFF  24
#define BCI_USAGE_OFF 32
/* VkMemoryAllocateInfo */
#define MAI_SIZE_OFF  16
#define MAI_TYPE_OFF  24

/* ---------------- profil ---------------- */
static uint32_t P_VENDOR_ID = 0x8086;
static uint32_t P_DEVICE_ID = 0x0155;
static const char *P_DEVICE_NAME = "Intel(R) HD Graphics 400";
static const char *P_DRIVER_NAME = "Intel Corporation";
static const char *P_DRIVER_INFO = "Intel build 31.0.101.2115";
static const char *REAL_ICD_DEFAULT =
    "/home/z/.browser-stealth/zoo/vulkan/usr/lib/x86_64-linux-gnu/"
    "libvulkan_lvp.so";
static uint32_t P_SEED = 0x4C565032u;
static int P_LOG = 0;

/* ---------------- gerçek ICD ---------------- */
static void *real_lib = NULL;
static PFN_vkVoidFunction (*real_gipa)(VkInstance, const char *);

/* ---------------- takip ---------------- */
typedef struct Buf {
    VkBuffer   buf;
    VkDeviceMemory mem;
    VkDeviceSize   mem_off;
    VkDeviceSize   size;
    struct Buf *next;
} Buf;
typedef struct Mem {
    VkDeviceMemory mem;
    uint8_t   *mapped;
    VkDeviceSize  map_size;
    int        host_visible;
    struct Mem *next;
} Mem;

static pthread_mutex_t lk = PTHREAD_MUTEX_INITIALIZER;
static Buf *bufs = NULL;
static Mem *mems = NULL;

/* memoryTypeIndex → propertyFlags eşlemesi (vkGetPhysicalDeviceMemoryProperties) */
#define MAX_MEM_TYPES 32
static VkMemoryPropertyFlags memtype_flags[MAX_MEM_TYPES];
static int n_memtypes = 0;

static void log_init(void)
{
    const char *e;
    if ((e = getenv("FAKEVK_SEED")))
        P_SEED = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_VENDOR_ID")))
        P_VENDOR_ID = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_DEVICE_ID")))
        P_DEVICE_ID = (uint32_t)strtoul(e, NULL, 16);
    if ((e = getenv("FAKEVK_DEVICE_NAME")))
        P_DEVICE_NAME = e;
    if ((e = getenv("FAKEVK_DRIVER_NAME")))
        P_DRIVER_NAME = e;
    if ((e = getenv("FAKEVK_DRIVER_INFO")))
        P_DRIVER_INFO = e;
    if ((e = getenv("FAKEVK_LOG")))
        P_LOG = atoi(e);
}

/* ---------------- tohumlu KONUMSAL pertürbasyon ----------------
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

/* ---------------- sarmalayıcılar ---------------- */
static void w_trace(const char *fn) {
    if (getenv("FAKEVK_TRACE")) {
        FILE *t = fopen("/tmp/fakevk_trace.log", "a");
        if (t) { fprintf(t, "CALL %s\n", fn); fclose(t); }
    }
}
typedef VkResult (*PFN_vkGetPhysicalDeviceMemoryProperties)
    (VkPhysicalDevice, void *);
typedef PFN_vkVoidFunction (*PFN_vkGetInstanceProcAddr)(VkInstance, const char*);
typedef PFN_vkVoidFunction (*PFN_vkGetDeviceProcAddr)(VkDevice, const char*);
typedef VkResult (*PFN_vkCreateBuffer)(VkDevice, const void *, void *, void*);
typedef VkResult (*PFN_vkAllocateMemory)(VkDevice, const void *, void *, void*);
typedef VkResult (*PFN_vkBindBufferMemory)
    (VkDevice, VkBuffer, VkDeviceMemory, VkDeviceSize);
typedef VkResult (*PFN_vkMapMemory)
    (VkDevice, VkDeviceMemory, VkDeviceSize, VkDeviceSize, uint32_t, void**);
typedef void    (*PFN_vkUnmapMemory)(VkDevice, VkDeviceMemory);
typedef void    (*PFN_vkDestroyBuffer)(VkDevice, VkBuffer, const void*);
typedef void    (*PFN_vkFreeMemory)(VkDevice, VkDeviceMemory, const void*);
typedef VkResult (*PFN_vkGetPhysDevProps)(VkPhysicalDevice, FakeVKPhysDevProps*);
typedef VkResult (*PFN_vkGetPhysDevProps2)(VkPhysicalDevice, void*);
typedef VkResult (*PFN_vkQueueWaitIdle)(VkQueue);

static PFN_vkGetPhysDevProps  r_GetProps;
static PFN_vkGetPhysDevProps2 r_GetProps2;
static PFN_vkQueueWaitIdle    r_QueueWaitIdle;
static PFN_vkCreateBuffer     r_CreateBuffer;
static PFN_vkAllocateMemory   r_AllocateMemory;
static PFN_vkBindBufferMemory r_BindBufferMemory;
static PFN_vkMapMemory        r_MapMemory;
static PFN_vkUnmapMemory      r_UnmapMemory;
static PFN_vkDestroyBuffer    r_DestroyBuffer;
static PFN_vkFreeMemory       r_FreeMemory;
static PFN_vkGetPhysicalDeviceMemoryProperties r_MemProps;
static PFN_vkGetPhysicalDeviceMemoryProperties r_MemProps2;
static PFN_vkGetInstanceProcAddr r_gipa_inst;   /* gerçek vkGetInstanceProcAddr */
static PFN_vkGetDeviceProcAddr   r_gdpa;        /* gerçek vkGetDeviceProcAddr */

static VkResult w_GetProps(VkPhysicalDevice pd, FakeVKPhysDevProps *p)
{
    w_trace("w_GetProps");
    VkResult r = r_GetProps(pd, p);
    if (getenv("FAKEVK_TRACE")) {
        FILE *t = fopen("/tmp/fakevk_trace.log", "a");
        if (t) { fprintf(t, "v1 pd=%p r=%d before: vid=0x%08x did=0x%08x name='%.40s'\n",
                         (void*)pd, r, p?p->vendorID:-1, p?p->deviceID:-1, p?p->deviceName:"?"); fclose(t); }
    }
    if (r == VK_SUCCESS && p) {
        p->vendorID = P_VENDOR_ID;
        p->deviceID = P_DEVICE_ID;
        memset(p->deviceName, 0, sizeof p->deviceName);
        strncpy(p->deviceName, P_DEVICE_NAME, 255);
    }
    return r;
}

static VkResult w_GetProps2(VkPhysicalDevice pd, void *p2)
{
    w_trace("w_GetProps2");
    VkResult r = r_GetProps2(pd, p2);
    if (getenv("FAKEVK_TRACE")) {
        FILE *t = fopen("/tmp/fakevk_trace.log", "a");
        char *pr = (char *)p2 + 16;
        if (t && p2) { fprintf(t, "v2 pd=%p r=%d before: vid=0x%08x did=0x%08x name='%.40s' stype=%u\n",
                         (void*)pd, r, *(unsigned*)(pr+8), *(unsigned*)(pr+12), (char*)(pr+16), *(unsigned*)p2); fclose(t); }
    }
    if (r == VK_SUCCESS && p2) {
        /* VkPhysicalDeviceProperties2: sType@0, pNext@8, properties@16
         * → properties.vendorID = p2+16+8 vb. (v1 ofsetleri KULLANMA!) */
        char *props = (char *)p2 + 16;
        *(uint32_t *)(props + 8)  = P_VENDOR_ID;   /* vendorID  */
        *(uint32_t *)(props + 12) = P_DEVICE_ID;  /* deviceID  */
        memset(props + 16, 0, 256);                /* deviceName */
        strncpy(props + 16, P_DEVICE_NAME, 255);
        /* pNext zincirinde sürücü dizgileri varsa onları da yaz */
        uint64_t *cur = (uint64_t *)((char *)p2 + 8);       /* pNext */
        while (cur && *cur) {
            char *st = (char *)*cur;
            uint32_t stype = *(uint32_t *)st;
            if (stype == VK_ST_PHYS_DEV_DRIVER_PROPS) {
                memset(st + PDP_DRIVER_NAME_OFF, 0, 256);
                strncpy(st + PDP_DRIVER_NAME_OFF, P_DRIVER_NAME, 255);
                memset(st + PDP_DRIVER_INFO_OFF, 0, 256);
                strncpy(st + PDP_DRIVER_INFO_OFF, P_DRIVER_INFO, 255);
            }
            cur = (uint64_t *)(st + 8);
        }
    }
    return r;
}

static VkResult w_MemProps(VkPhysicalDevice pd, void *props)
{
    VkResult r = r_MemProps(pd, props);
    if (r == VK_SUCCESS && props) {
        /* v1: memoryTypeCount@0. (Properties2 varyantı buraya düşmez —
         * intercept yalnız v1 adını bu sarmala bağlar; 2 varyantı v2 sarmal) */
        uint32_t cnt = *(uint32_t *)props;
        if (cnt > MAX_MEM_TYPES) cnt = MAX_MEM_TYPES;
        n_memtypes = (int)cnt;
        for (uint32_t i = 0; i < cnt; i++)
            memtype_flags[i] =
                *(VkMemoryPropertyFlags *)((char *)props + 4 + i * 8);
    }
    return r;
}

static VkResult w_MemProps2(VkPhysicalDevice pd, void *p2)
{
    VkResult r = r_MemProps2(pd, p2);
    if (r == VK_SUCCESS && p2) {
        /* VkPhysicalDeviceMemoryProperties2: sType@0, pNext@8, props@16 */
        char *props = (char *)p2 + 16;
        uint32_t cnt = *(uint32_t *)props;
        if (cnt > MAX_MEM_TYPES) cnt = MAX_MEM_TYPES;
        n_memtypes = (int)cnt;
        for (uint32_t i = 0; i < cnt; i++)
            memtype_flags[i] =
                *(VkMemoryPropertyFlags *)((char *)props + 4 + i * 8);
    }
    return r;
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
         * konumsal-tohumlu pertürbasyon uygula */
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

static void ensure_real(void);

/* ortak kesme tablosu: hem ICD girişinden hem GetInstance/DeviceProcAddr'dan */
static PFN_vkVoidFunction intercept(const char *name, PFN_vkVoidFunction real)
{
    if (getenv("FAKEVK_TRACE")) {
        FILE *t = fopen("/tmp/fakevk_trace.log", "a");
        if (t) { fprintf(t, "%s %p\n", name, (void*)real); fclose(t); }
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
        r_MemProps = (PFN_vkGetPhysicalDeviceMemoryProperties)real;
        return (PFN_vkVoidFunction)w_MemProps;
    }
    if (!strcmp(name, "vkGetPhysicalDeviceMemoryProperties2") ||
        !strcmp(name, "vkGetPhysicalDeviceMemoryProperties2KHR")) {
        r_MemProps2 = (PFN_vkGetPhysicalDeviceMemoryProperties)real;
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
    return intercept(name, r_gipa_inst(inst, name));
}

static PFN_vkVoidFunction w_GetDeviceProcAddr(VkDevice dev, const char *name)
{
    ensure_real();
    return intercept(name, r_gdpa(dev, name));
}

/* ICD giriş noktaları */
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
        fprintf(stderr, "fakegpu_vk: vekil aktif (seed=%08x vendor=%04x "
                "device=%04x '%s')\n", P_SEED, P_VENDOR_ID, P_DEVICE_ID,
                P_DEVICE_NAME);
}

/* loader buradan başlar: instance-proc çözümlemesi */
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
    return intercept(name, real);
}

/* loader arayüz sürümü müzakeresi */
typedef VkResult (*PFN_vkNegotiateICDInterfaceVersion)(uint32_t *);
static PFN_vkNegotiateICDInterfaceVersion r_neg;

#define VKAPI_ATTR
VkResult fakevk_negotiate(uint32_t *ver)
{
    ensure_real();
    r_neg = (PFN_vkNegotiateICDInterfaceVersion)
        dlsym(real_lib, "vk_icdNegotiateLoaderICDInterfaceVersion");
    VkResult r = 0;
    if (r_neg) r = r_neg(ver);
    /* SÜRÜM TAVANI (3): v4+ 'vk_icdGetPhysicalDeviceProcAddr' hızlı yolunu
     * açar → loader fiziksel-cihaz işlevlerini bizim gipa'mız DIŞINDAN
     * çözer → sarmalarımız by-pass edilir (kanıt: Chrome'da deviceName
     * llvmpipe kaldı). 3'te loader her şeyi vk_icdGetInstanceProcAddr'dan
     * ister → KESME TAM. */
    if (r == 0 && *ver > 3) *ver = 3;
    return r;
}

/* v3'te opsiyonel ama export edelim: loader isterse fiziksel-cihaz
 * işlevlerini de vekil üzerinden çözer */
__attribute__((visibility("default")))
PFN_vkVoidFunction vk_icdGetPhysicalDeviceProcAddr(VkPhysicalDevice pd,
                                                   const char *n)
{
    ensure_real();
    PFN_vkVoidFunction (*r_pdpa)(VkPhysicalDevice, const char *) =
        (PFN_vkVoidFunction (*)(VkPhysicalDevice, const char *))
        dlsym(real_lib, "vk_icdGetPhysicalDeviceProcAddr");
    if (!r_pdpa) return NULL;
    return intercept(n, r_pdpa(pd, n));
}

/* standart sembol adları */
__attribute__((visibility("default")))
PFN_vkVoidFunction vk_icdGetInstanceProcAddr(VkInstance i, const char *n)
{ return fakevk_icd_gipa(i, n); }

__attribute__((visibility("default")))
VkResult vk_icdNegotiateLoaderICDInterfaceVersion(uint32_t *v)
{ return fakevk_negotiate(v); }
