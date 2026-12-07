/*
 * webrtc_shield.c — WebRTC IP sızıntısı ÖLDÜRÜCÜ (LD_PRELOAD "dll").
 *
 * DİRENEN ŞEY
 * ------------
 * WebRTC STUN paketleri tarayıcıda proxy'yi (socks5/http) BYPASS eder ve
 * doğrudan UDP ile dışarı çıkar → gerçek kamu IP'si sızar (ölçüldü:
 * WARP açıkken 47.57.232.232 / Alibaba). Chrome 158'de
 * --force-webrtc-ip-handling-policy bayrakları da ÖLDÜ (4 kombinasyon
 * testi). JS candidate filtresi çoğu ölçüm kanalını kapatır ama
 * kanal-yoğun dedektörlere karşı ÇEKİRDEK seviyede de kapatmak gerekir.
 *
 * ANTİSİ (bu kütüphane — iki katman)
 * -----------------------------------
 * 1) UDP YANGIN DUVARI: sendto/sendmsg/sendmmsg'da SOCK_DGRAM hedefi
 *    izinli adresler (loopback + resolver) değilse paketi YUT (gönderildi
 *    gibi davran) → STUN yanıtı gelmez → srflx candidate ÜRETEMEZ.
 *    (udpguard.c'nin kanıtlanmış mantığı — QUIC/HTTP3 de düşer, site
 *    TCP/h2'ye döner: TLS katmanı h2 kanonik kalır.)
 * 2) STUN DNS KARADELİĞİ: getaddrinfo'da stun/turn sunucu adları
 *    (stun.*, turn.*, bilinen sağlayıcılar) 0.0.0.0'e çözülür → tarayıcı
 *    STUN sunucusuna hiç uzanamaz. JS filtresiyle çifte güvence.
 *
 * KULLANIM
 * --------
 *   gcc -shared -fPIC -O2 -o webrtc_shield.so webrtc_shield.c -ldl
 *   LD_PRELOAD=/yol/webrtc_shield.so google-chrome ...
 *   (Chrome --no-sandbox ister; sandbox'lı kullanım için STEALTH_WS_ALLOW=1
 *    ile yalnız DNS katmanı aktif kalır)
 *
 * ENV
 * ----
 *   WEBSHIELD_LOG=1      stderr'e bir özet satırı
 *   STEALTH_WS_ALLOW=1   UDP duvarını KAPAT (yalnız DNS karadeliği)
 *
 * NOT: udpguard.c ile AYNI UDP mantığıdır; fark = DNS karadeliği +
 * izinli-liste genişletmesi. İkisi birlikte preload edilirse UDP mantığı
 * çakışmaz (ikisi de aynı sembolleri sarar — BİRİNİ seçin).
 */

#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* ---------------- izin listesi (UDP) ---------------- */
static struct in_addr  allow4[16];
static struct in6_addr allow6[16];
static int             n4 = 0, n6 = 0;
static int             inited = 0;
static int             dns_only = 0;      /* STEALTH_WS_ALLOW=1 */
static int             plog = 0;
static unsigned long   blocked_udp = 0, blocked_dns = 0;

static void init_allowlist(void)
{
    if (inited) return;
    inited = 1;
    plog = getenv("WEBSHIELD_LOG") != NULL;
    dns_only = getenv("STEALTH_WS_ALLOW") != NULL;
    inet_pton(AF_INET, "127.0.0.1", &allow4[n4++]);
    inet_pton(AF_INET, "0.0.0.0", &allow4[n4++]);
    inet_pton(AF_INET6, "::1", &allow6[n6++]);
    FILE *f = fopen("/etc/resolv.conf", "r");
    if (f) {
        char line[256];
        while (fgets(line, sizeof line, f)) {
            char ns[64];
            if (sscanf(line, "nameserver %63s", ns) == 1) {
                if (strchr(ns, ':')) {
                    if (n6 < 16) inet_pton(AF_INET6, ns, &allow6[n6++]);
                } else {
                    if (n4 < 16) inet_pton(AF_INET, ns, &allow4[n4++]);
                }
            }
        }
        fclose(f);
    }
    if (plog)
        fprintf(stderr, "webrtc_shield: aktif (dns_only=%d)\n", dns_only);
}

/* ---------------- STUN/TURN karadeliği (DNS) ---------------- */
static const char *STUN_HOSTS[] = {
    "stun.l.google.com", "stun1.l.google.com", "stun2.l.google.com",
    "stun3.l.google.com", "stun4.l.google.com",
    "stun.cloudflare.com", "global.stun.twilio.com",
    "stun.services.mozilla.com", "stun.stunprotocol.org",
    "stun.sipgate.net", "stun.ekiga.net", "stun.ideasip.com",
    "stun.schlund.de", "stun.voip.aebc.com", "stun.voipstunt.com",
    "stun.callwithus.com", "stun.counterpath.net", "stun.internetcalls.com",
    "stun.mixvoip.com", "stun.phonepower.com", "stun.rnktel.com",
    "stun.softjoys.com", "stun.sonetel.com", "stun.twt.it",
    "stun.voxgratia.org", "stun.xten.com", "stunserver.org",
    NULL,
};

static int is_stun_host(const char *name)
{
    if (!name || !*name) return 0;
    /* hızlı yol: stun./turn. ile başlayan her host */
    size_t n = strlen(name);
    if (n >= 5) {
        if (!strncasecmp(name, "stun.", 5) || !strncasecmp(name, "turn.", 5) ||
            !strncasecmp(name, "stun-", 5) || !strncasecmp(name, "turn-", 5))
            return 1;
    }
    for (const char **h = STUN_HOSTS; *h; h++)
        if (!strcasecmp(name, *h)) return 1;
    return 0;
}

int getaddrinfo(const char *node, const char *service,
                const struct addrinfo *hints, struct addrinfo **res)
{
    static int (*real)(const char *, const char *,
                       const struct addrinfo *, struct addrinfo **);
    if (!real) real = dlsym(RTLD_NEXT, "getaddrinfo");
    /* STUN/TURN host'una denk gelirse: gerçek getaddrinfo'yu SAHTE
       0.0.0.0 sonucuyla değiştir (hata döndürme — tarayıcı yeniden
       denemesin, 'çözüldü ama ulaşılamaz' desin) */
    if (is_stun_host(node)) {
        struct addrinfo *fake = calloc(1, sizeof *fake);
        struct sockaddr_in *sa = calloc(1, sizeof *sa);
        if (!fake || !sa) { free(fake); free(sa); return real(node, service, hints, res); }
        sa->sin_family = AF_INET;
        sa->sin_addr.s_addr = htonl(0);          /* 0.0.0.0 */
        fake->ai_family = AF_INET;
        fake->ai_socktype = hints && hints->ai_socktype ? hints->ai_socktype : SOCK_DGRAM;
        fake->ai_protocol = hints && hints->ai_protocol ? hints->ai_protocol : IPPROTO_UDP;
        fake->ai_addrlen = sizeof *sa;
        fake->ai_addr = (struct sockaddr *)sa;
        fake->ai_canonname = NULL;
        fake->ai_next = NULL;
        *res = fake;
        blocked_dns++;
        if (plog && (blocked_dns < 5))
            fprintf(stderr, "webrtc_shield: DNS karadeliği: %s\n", node);
        return 0;
    }
    return real(node, service, hints, res);
}

/* ---------------- UDP yangın duvarı ---------------- */
static int sock_is_udp(int fd)
{
    int type = 0;
    socklen_t len = sizeof type;
    if (getsockopt(fd, SOL_SOCKET, SO_TYPE, &type, &len) != 0)
        return 0;
    return type == SOCK_DGRAM;
}

static int dest_allowed(const struct sockaddr *sa)
{
    if (!sa) return 1;
    if (sa->sa_family == AF_INET) {
        const struct sockaddr_in *a = (const struct sockaddr_in *)sa;
        for (int i = 0; i < n4; i++)
            if (a->sin_addr.s_addr == allow4[i].s_addr) return 1;
        if ((ntohl(a->sin_addr.s_addr) >> 24) == 127) return 1;
        return 0;
    }
    if (sa->sa_family == AF_INET6) {
        const struct sockaddr_in6 *a = (const struct sockaddr_in6 *)sa;
        for (int i = 0; i < n6; i++)
            if (memcmp(&a->sin6_addr, &allow6[i], 16) == 0) return 1;
        return 0;
    }
    return 1;
}

static const struct sockaddr *dest_of(const struct msghdr *msg)
{
    if (!msg || !msg->msg_name || msg->msg_namelen == 0) return NULL;
    return (const struct sockaddr *)msg->msg_name;
}

static ssize_t fake_success(const void *buf, size_t len,
                            const struct msghdr *msg)
{
    if (msg) {
        ssize_t total = 0;
        for (size_t i = 0; i < msg->msg_iovlen; i++)
            total += (ssize_t)msg->msg_iov[i].iov_len;
        return total;
    }
    return (ssize_t)len;
}

ssize_t sendto(int fd, const void *buf, size_t len, int flags,
               const struct sockaddr *dest, socklen_t addrlen)
{
    static ssize_t (*real)(int, const void *, size_t, int,
                            const struct sockaddr *, socklen_t);
    if (!real) real = dlsym(RTLD_NEXT, "sendto");
    init_allowlist();
    if (!dns_only && sock_is_udp(fd) && !dest_allowed(dest)) {
        blocked_udp++;
        if (plog && blocked_udp < 5)
            fprintf(stderr, "webrtc_shield: UDP paketi yutuldu #%lu\n",
                    blocked_udp);
        return fake_success(buf, len, NULL);
    }
    return real(fd, buf, len, flags, dest, addrlen);
}

ssize_t sendmsg(int fd, const struct msghdr *msg, int flags)
{
    static ssize_t (*real)(int, const struct msghdr *, int);
    if (!real) real = dlsym(RTLD_NEXT, "sendmsg");
    init_allowlist();
    if (!dns_only && sock_is_udp(fd) && !dest_allowed(dest_of(msg)))
        return fake_success(NULL, 0, msg);
    return real(fd, msg, flags);
}

int sendmmsg(int fd, struct mmsghdr *vm, unsigned int n, int flags)
{
    static int (*real)(int, struct mmsghdr *, unsigned int, int);
    if (!real) real = dlsym(RTLD_NEXT, "sendmmsg");
    init_allowlist();
    if (!dns_only) {
        for (unsigned int i = 0; i < n; i++) {
            if (sock_is_udp(fd) && !dest_allowed(dest_of(&vm[i].msg_hdr)))
                return (int)fake_success(NULL, 0, &vm[i].msg_hdr);
        }
    }
    return real(fd, vm, n, flags);
}

__attribute__((destructor)) static void webshield_dtor(void)
{
    if (plog && (blocked_udp || blocked_dns))
        fprintf(stderr, "webrtc_shield: özet — %lu UDP paketi yutuldu, "
                "%lu STUN DNS'i karadeliğe alındı\n",
                blocked_udp, blocked_dns);
}
