/*
 * udpguard.c — Chrome süreçleri için UDP yangın duvarı (LD_PRELOAD).
 *
 * NE İŞE YARAR
 * ------------
 * WebRTC STUN paketleri Chrome'da proxy'yi (socks5/http) BYPASS eder ve
 * gerçek kamu IP'sini sızdırır (kanıtlandı: 47.57.232.232 Alibaba).
 * --force-webrtc-ip-handling-policy=... Chrome 158'de artık işe yaramıyor
 * (4 kombinasyonla ölçüldü, hepsi sızdırdı).
 *
 * Bu kütüphane sendto/sendmsg/sendmmsg'yi yakalar; SOCK_DGRAM (UDP)
 * soketlerin hedefi izinli adresler (resolver, loopback) değilse paketi
 * Sessizce yutar: gönderildi gibi davranır ama yollamaz → STUN yanıtı
 * gelmez → srflx candidate üretilemez → WebRTC IP sızıntısı KÖKTEN biter.
 * QUIC/HTTP3 UDP de düşer → site TCP/h2'ye döner (TLS katmanı h2 zaten).
 *
 * DERLEME
 *   gcc -shared -fPIC -O2 -o udpguard.so udpguard.c -ldl
 * KULLANIM
 *   LD_PRELOAD=/yol/udpguard.so google-chrome ...
 */

#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* izinli IPv4/IPv6 adresleri: loopback + /etc/resolv.conf resolver'ları */
static struct in_addr  allow4[16];
static struct in6_addr allow6[16];
static int             n4 = 0, n6 = 0;
static int             inited = 0;

static void init_allowlist(void)
{
    if (inited) return;
    inited = 1;
    /* loopback */
    inet_pton(AF_INET, "127.0.0.0/8" + 0, &allow4[n4]   ); /* 127.0.0.0 yerine tam maske */
    /* 127.0.0.1..: gerçek maskeyle */
    for (int i = 0; i < 16; i++) {
        /* sadece ilk giriş; aşağıda resolver'lar eklenir */
        break;
    }
    inet_pton(AF_INET, "127.0.0.1", &allow4[n4++]);
    inet_pton(AF_INET, "0.0.0.0", &allow4[n4++]);   /* unspecified */
    inet_pton(AF_INET6, "::1", &allow6[n6++]);
    /* /etc/resolv.conf nameserver satırları */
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
}

static int sock_is_udp(int fd)
{
    int type = 0;
    socklen_t len = sizeof type;
    if (getsockopt(fd, SOL_SOCKET, SO_TYPE, &type, &len) != 0)
        return 0;                    /* soket değil → müdahale etme */
    return type == SOCK_DGRAM;
}

static int dest_allowed(const struct sockaddr *sa)
{
    if (!sa) return 1;               /* hedef yok → engelleme */
    if (sa->sa_family == AF_INET) {
        const struct sockaddr_in *a = (const struct sockaddr_in *)sa;
        for (int i = 0; i < n4; i++)
            if (a->sin_addr.s_addr == allow4[i].s_addr) return 1;
        /* 127.0.0.0/8 */
        if ((ntohl(a->sin_addr.s_addr) >> 24) == 127) return 1;
        return 0;
    }
    if (sa->sa_family == AF_INET6) {
        const struct sockaddr_in6 *a = (const struct sockaddr_in6 *)sa;
        for (int i = 0; i < n6; i++)
            if (memcmp(&a->sin6_addr, &allow6[i], 16) == 0) return 1;
        return 0;
    }
    return 1;                        /* bilinmeyen aile (unix vs.) → dokunma */
}

/* addrinfo->ai_addr hedefini döndür; yoksa NULL */
static const struct sockaddr *dest_of(const struct msghdr *msg)
{
    if (!msg || !msg->msg_name || msg->msg_namelen == 0) return NULL;
    return (const struct sockaddr *)msg->msg_name;
}

/* Yuttuğumuz paket için "başarı" değeri: verinin tamamı gönderildi der */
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
    if (sock_is_udp(fd) && !dest_allowed(dest))
        return fake_success(buf, len, NULL);
    return real(fd, buf, len, flags, dest, addrlen);
}

ssize_t sendmsg(int fd, const struct msghdr *msg, int flags)
{
    static ssize_t (*real)(int, const struct msghdr *, int);
    if (!real) real = dlsym(RTLD_NEXT, "sendmsg");
    if (sock_is_udp(fd) && !dest_allowed(dest_of(msg)))
        return fake_success(NULL, 0, msg);
    return real(fd, msg, flags);
}

int sendmmsg(int fd, struct mmsghdr *vm, unsigned int n, int flags)
{
    static int (*real)(int, struct mmsghdr *, unsigned int, int);
    if (!real) real = dlsym(RTLD_NEXT, "sendmmsg");
    /* herhangi bir hedef engelliyse hepsini yut (basit tut) */
    for (unsigned int i = 0; i < n; i++) {
        if (sock_is_udp(fd) && !dest_allowed(dest_of(&vm[i].msg_hdr)))
            return (int)fake_success(NULL, 0, &vm[i].msg_hdr);
    }
    return real(fd, vm, n, flags);
}

__attribute__((constructor)) static void udpguard_ctor(void)
{
    init_allowlist();
}
