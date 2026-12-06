// httpx.hpp — AI_TOOLS C++ HTTP çekirdeği (v2: Python-parmak-izli ham OpenSSL).
//
// GELİŞTİRME GEÇMİŞİ:
//   v1: libcurl (thread başına tek easy handle, HTTP/1.1, keep-alive).
//       SORUN: Debian/Ubuntu'da -lcurl çoğu zaman GnuTLS flavor'ına işaret eder;
//       YouTube GnuTLS TLS parmak izini aralıklı ~0,5-0,9 sn/istek CEZALANDIRIR
//       (ölçüm: TEST_RESULTS §20 — arama 250 → 52 tekil/sn'ye düşebiliyordu,
//       AYNI KOMUTLA). Yani libcurl'e kalırsak C++'ın Python'ın altına
//       düşmesi her kullanıcı makinesinde MÜMKÜN — kabul edilemez.
//   v2: ham OpenSSL çekirdeği (SslCore). Python araçları http.client +
//       ssl.create_default_context() kullanır = OpenSSL ClientHello, ALPN YOK.
//       SslCore birebir aynı parmak izini üretir: aynı OpenSSL kütüphanesi,
//       aynı varsayılan şifre listeleri, SNI, sertifika doğrulama AÇIK, ALPN
//       YOK, aynı başlık sırası (Host, Content-Type, User-Agent,
//       Accept-Encoding, Content-Length), HTTP/1.1 keep-alive.
//       → C++, Python'dan ağ katmanında AYRILAMAZ; parsing/iş parçacığı
//       avantajı kalır. Böylece C++ ≥ Python GARANTİLİ.
//       (libcurl yolu hâlâ içeride: http:// URL'ler, socks proxy'ler ve
//       AI_TOOLS_HTTP=curl kaçış kapısı için. https + http-proxy istekleri
//       SslCore'dan CONNECT tüneliyle geçer.)
//
// Python http.client paritesi (ölçüldü, TEST_RESULTS §21):
//   - istek gecikmesi istatistiği el sıkışmayı İÇERMEZ (Python t0'ı
//     _connect'ten SONRA başlatır; v1'de curl_easy_perform ilk istekte
//     TCP+TLS kurulumunu sayaç içine katıyordu → yanlışlıkla "yavaş" görünüyordu)
//   - her bağlantı kurulumu (ilkin dahil) "reconnects" sayacına girer (Python gibi)
#pragma once
#include <curl/curl.h>
#include <openssl/err.h>
#include <openssl/pem.h>
#include <openssl/ssl.h>
#include <zlib.h>

// ---- soket taşınabilirlik: Linux (POSIX) + Windows (Winsock2) ----
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#else
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "json.hpp"

namespace jt {

inline double nowSec() {
    using namespace std::chrono;
    return duration_cast<duration<double>>(steady_clock::now().time_since_epoch()).count();
}
inline void sleepSec(double s) {
    if (s <= 0) return;
    std::this_thread::sleep_for(std::chrono::duration<double>(s));
}

// ---- ham soket uyarlama katmanı (SslCore sunucu tarafı değil, istemci) ----
#ifdef _WIN32
typedef SOCKET sock_t;
inline const sock_t kInvalidSock = INVALID_SOCKET;
inline bool sockWouldBlock() { return WSAGetLastError() == WSAEWOULDBLOCK; }
inline void sockClose(sock_t s) { closesocket(s); }
inline int sockSend(sock_t s, const char* buf, size_t len) { return (int)send(s, buf, (int)len, 0); }
inline int sockRecv(sock_t s, char* buf, int len) { return (int)recv(s, buf, len, 0); }
#else
typedef int sock_t;
inline const sock_t kInvalidSock = (sock_t)-1;
inline bool sockWouldBlock() { return errno == EINPROGRESS || errno == EWOULDBLOCK; }
inline void sockClose(sock_t s) { ::close(s); }
inline int sockSend(sock_t s, const char* buf, size_t len) { return (int)::send(s, buf, len, 0); }
inline int sockRecv(sock_t s, char* buf, int len) { return (int)::recv(s, buf, len, 0); }
#endif

// Windows'ta SSL_CTX_set_default_verify_paths CA bulamaz: panel, gömülü
// PEM demetini bu hook ile sağlar (bkz. userpanel ca_bundle.h).
inline const char* (*embeddedCaPemHook)() = nullptr;

struct CurlInit {
    CurlInit() {
#ifdef _WIN32
        WSADATA w;
        WSAStartup(MAKEWORD(2, 2), &w);  // sayaçlıdır; main() de çağırır
#endif
        curl_global_init(CURL_GLOBAL_DEFAULT);
    }
    ~CurlInit() { curl_global_cleanup(); }
};

// ---- HTTP hataları (Python HttpError / _Http429 / _Http403 karşılığı) ----
struct HttpError : std::runtime_error {
    long code;
    HttpError(long c, const std::string& d = "") : std::runtime_error("HTTP " + std::to_string(c) + (d.empty() ? "" : " " + d)), code(c) {}
};
struct Http429 : std::runtime_error { Http429() : std::runtime_error("HTTP 429") {} };
struct Http403 : std::runtime_error { Http403() : std::runtime_error("HTTP 403") {} };
struct NetError : std::runtime_error {  // ağ katmanı hatası (Python OSError karşılığı)
    NetError(const std::string& m) : std::runtime_error(m) {}
};

// ---- İstatistik (atomik sayaçlar; gecikme ortalaması mutex'li) ----
struct HttpStats {
    std::atomic<long> requests{0}, errors{0}, throttled{0}, reconnects{0}, http403{0};
    std::atomic<long> pages{0}, empty{0}, wall_sleeps{0}, windows_done{0},
                     windows_nat_end{0}, windows_403{0};
    std::mutex latM;
    double latSum = 0.0;
    long latN = 0;
    void addLatency(double dt) { std::lock_guard<std::mutex> g(latM); latSum += dt; latN++; }
    double latAvg() const { return latN ? latSum / latN : 0.0; }
};

// ---- Küresel hız tavanı (Pace) ----
struct Pace {
    double rate;          // istek/sn; 0 = sınırsız
    std::mutex m;
    double nextT = nowSec();
    explicit Pace(double r) : rate(r > 0 ? r : 0.0) {}
    void acquire() {
        if (rate <= 0) return;
        while (true) {
            double w;
            {
                std::lock_guard<std::mutex> g(m);
                double now = nowSec();
                if (now >= nextT) { nextT = now + 1.0 / rate; return; }
                w = nextT - now;
            }
            sleepSec(std::min(w, 0.25));
        }
    }
};

// ================= URL çözümleme =================
struct UrlParts {
    std::string scheme = "https";      // "http" | "https"
    std::string host;                  // "www.youtube.com"
    int port = 443;                    // sayısal
    std::string rest;                  // "/youtubei/v1/...?..." (başında /)
};
inline UrlParts parseUrl(const std::string& url) {
    UrlParts u;
    std::string s = url;
    size_t sp = s.find("://");
    if (sp != std::string::npos) {
        u.scheme = s.substr(0, sp);
        for (auto& c : u.scheme) c = (char)tolower((unsigned char)c);
        s = s.substr(sp + 3);
    }
    size_t slash = s.find('/');
    std::string hostport = (slash == std::string::npos) ? s : s.substr(0, slash);
    u.rest = (slash == std::string::npos) ? "/" : s.substr(slash);
    size_t colon = hostport.rfind(':');
    if (colon != std::string::npos && hostport.find(']') == std::string::npos) {
        u.host = hostport.substr(0, colon);
        u.port = atoi(hostport.substr(colon + 1).c_str());
        if (u.port <= 0) u.port = (u.scheme == "http") ? 80 : 443;
    } else {
        u.host = hostport;
        u.port = (u.scheme == "http") ? 80 : 443;
    }
    if (u.host.empty()) { u.scheme = "https"; u.host = url; u.port = 443; u.rest = "/"; }
    return u;
}

// ================= gzip çöz (Content-Encoding: gzip) =================
inline std::string gunzip(const std::string& in) {
    std::string out;
    if (in.size() < 2) throw NetError("gzip gövde çok kısa");
    z_stream zs{};
    if (inflateInit2(&zs, 15 + 16) != Z_OK) throw NetError("inflateInit2 başarısız");
    zs.next_in = (Bytef*)in.data();
    zs.avail_in = (uInt)in.size();
    char buf[65536];
    int rc = Z_OK;
    while (rc != Z_STREAM_END) {
        zs.next_out = (Bytef*)buf;
        zs.avail_out = sizeof buf;
        rc = inflate(&zs, Z_NO_FLUSH);
        if (rc != Z_OK && rc != Z_STREAM_END) { inflateEnd(&zs); throw NetError("gzip açma hatası rc=" + std::to_string(rc)); }
        out.append(buf, sizeof buf - zs.avail_out);
        if (rc != Z_STREAM_END && zs.avail_in == 0 && (sizeof buf - zs.avail_out) == 0)
            { inflateEnd(&zs); throw NetError("gzip gövde eksik"); }
    }
    inflateEnd(&zs);
    return out;
}

// ================= ham OpenSSL çekirdeği (Python ssl parmak izi) =================
// Thread başına bir örnek (HttpClient içinde). ALPN YOK — Python http.client
// de göndermez; YouTube bu ClientHello'yu "normal istemci" sınıfında tutar.
class SslCore {
public:
    SslCore() = default;
    ~SslCore() { close(); }
    SslCore(const SslCore&) = delete;
    SslCore& operator=(const SslCore&) = delete;

    bool alive() const { return ssl_ != nullptr && fd_ != kInvalidSock; }
    const std::string& host() const { return host_; }
    int port() const { return port_; }
    long served() const { return served_; }

    void close() {
        if (ssl_) { SSL_shutdown(ssl_); SSL_free(ssl_); ssl_ = nullptr; }
        if (fd_ != kInvalidSock) { sockClose(fd_); fd_ = kInvalidSock; }
        served_ = 0;
    }

    // TCP+TLS kur (proxy doluysa CONNECT tüneli). Python ssl parmak izi:
    // varsayılan şifre listeleri, SNI, doğrulama AÇIK, ALPN YOK.
    bool connect(const std::string& host, int port, const std::string& proxy, long timeoutMs) {
        close();
        host_ = host; port_ = port;
        bool viaProxy = !proxy.empty();
        std::string phost; int pport = 1080;  // curl'un varsayılan proxy portu ile aynı
        std::string proxyAuthB64;  // "user:pass" base64'i (Basic proxy yetkilendirmesi)
        bool proxyIsSocks5 = false;   // v1.5.1: socks5://[user:pass@]host:port
        if (viaProxy) {
            std::string p = proxy;
            size_t pp = p.find("://");
            if (pp != std::string::npos) {
                proxyIsSocks5 = (p.substr(0, pp) == "socks5" || p.substr(0, pp) == "socks5h");
                p = p.substr(pp + 3);
            }
            // Kimlik bilgili proxy: "http://user:pass@host:port" → SON '@' üzerinden
            // ayır (parola içinde '@' olabilir). "user:pass" birebir alınır
            // (URL-kod-çözme gereksiz — Basic şema ham bayt ister); kalan kısım
            // host:port olarak eskisi gibi çözülür.
            size_t at = p.rfind('@');
            if (at != std::string::npos) {
                std::string creds = p.substr(0, at);
                if (!creds.empty()) proxyAuthB64 = b64Encode(creds);
                p = p.substr(at + 1);
            }
            size_t c = p.rfind(':');
            if (c != std::string::npos) { phost = p.substr(0, c); pport = atoi(p.substr(c + 1).c_str()); }
            else phost = p;
            if (pport <= 0) pport = 1080;
        }
        struct addrinfo hints{}, *res = nullptr;
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
        const std::string& dialHost = viaProxy ? phost : host;
        int dialPort = viaProxy ? pport : port;
        if (getaddrinfo(dialHost.c_str(), std::to_string(dialPort).c_str(), &hints, &res) != 0 || !res) return false;
        fd_ = kInvalidSock;
        for (struct addrinfo* r = res; r; r = r->ai_next) {
            sock_t fd = socket(r->ai_family, r->ai_socktype, r->ai_protocol);
            if (fd == kInvalidSock) continue;
            // engelsiz bağlan + poll ile zaman aşımı (libcurl/Python timeout paritesi)
#ifdef _WIN32
            u_long nb = 1;
            ioctlsocket(fd, FIONBIO, &nb);
            int crc = ::connect(fd, r->ai_addr, (int)r->ai_addrlen);
            if (crc != 0 && WSAGetLastError() != WSAEWOULDBLOCK) { sockClose(fd); continue; }
            if (crc != 0) {
                fd_set wset; FD_ZERO(&wset); FD_SET(fd, &wset);
                struct timeval tv{(long)(timeoutMs / 1000), (long)((timeoutMs % 1000) * 1000)};
                if (select(0, nullptr, &wset, nullptr, &tv) <= 0 || !FD_ISSET(fd, &wset)) { sockClose(fd); continue; }
                int soerr = 0; socklen_t slen = sizeof soerr;
                if (getsockopt(fd, SOL_SOCKET, SO_ERROR, (char*)&soerr, &slen) != 0 || soerr != 0) { sockClose(fd); continue; }
            }
            u_long zero = 0;
            ioctlsocket(fd, FIONBIO, &zero);  // bloklayıcıya dön
#else
            int fl = fcntl(fd, F_GETFL, 0);
            fcntl(fd, F_SETFL, fl | O_NONBLOCK);
            int crc = ::connect(fd, r->ai_addr, r->ai_addrlen);
            if (crc != 0 && errno != EINPROGRESS) { sockClose(fd); continue; }
            if (crc != 0) {
                struct pollfd pfd{fd, POLLOUT, 0};
                if (poll(&pfd, 1, (int)timeoutMs) <= 0 || !(pfd.revents & POLLOUT)) { sockClose(fd); continue; }
                int soerr = 0; socklen_t slen = sizeof soerr;
                if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &soerr, &slen) != 0 || soerr != 0) { sockClose(fd); continue; }
            }
            fcntl(fd, F_SETFL, fl);  // bloklayıcıya dön
#endif
            fd_ = fd;
            break;
        }
        freeaddrinfo(res);
        if (fd_ == kInvalidSock) return false;
        int one = 1;
        setsockopt(fd_, IPPROTO_TCP, TCP_NODELAY, (const char*)&one, sizeof one);
#ifdef _WIN32
        DWORD toMs = (DWORD)timeoutMs;  // Windows: DWORD milisaniye
        setsockopt(fd_, SOL_SOCKET, SO_RCVTIMEO, (const char*)&toMs, sizeof toMs);
        setsockopt(fd_, SOL_SOCKET, SO_SNDTIMEO, (const char*)&toMs, sizeof toMs);
#else
        struct timeval tv{timeoutMs / 1000, (suseconds_t)((timeoutMs % 1000) * 1000)};
        setsockopt(fd_, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        setsockopt(fd_, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
#endif
        if (viaProxy && proxyIsSocks5) {
            // v1.5.1: SOCKS5 tüneli (RFC 1928) — warp_vpn'ın socks5h://127.0.0.1:1080
            // gibi VPN zincirleri artık SslCore yollarında (TTS/çeviri vekilleri) da
            // çalışır. Kimlik: "socks5://user:pass@host:port" (RFC 1929).
            std::string authUser, authPass;
            if (!proxyAuthB64.empty()) {
                std::string creds = b64Decode(proxyAuthB64);
                size_t colon = creds.find(':');
                if (colon != std::string::npos) {
                    authUser = creds.substr(0, colon);
                    authPass = creds.substr(colon + 1);
                } else authUser = creds;
            }
            auto socksRead = [&](unsigned char* buf, int n) -> bool {
                int got = 0;
                while (got < n) {
                    int k = sockRecv(fd_, (char*)buf + got, n - got);
                    if (k <= 0) return false;
                    got += k;
                }
                return true;
            };
            // 1) karşılama: yöntemler (kullanıcı/parola varsa ikisi de)
            std::string hello = authUser.empty()
                ? std::string("\x05\x01\x00", 3)
                : std::string("\x05\x02\x00\x02", 4);
            if (!sendAll(hello)) { close(); return false; }
            unsigned char sel[2] = {0, 0};
            if (!socksRead(sel, 2) || sel[0] != 0x05) { close(); return false; }
            if (sel[1] == 0x02) {
                std::string req(1, (char)0x01);
                req += (char)authUser.size(); req += authUser;
                req += (char)authPass.size(); req += authPass;
                if (!sendAll(req)) { close(); return false; }
                unsigned char vr[2] = {0, 0};
                if (!socksRead(vr, 2) || vr[1] != 0x00) { close(); return false; }
            } else if (sel[1] != 0x00) { close(); return false; }
            // 2) CONNECT: hedef alan adıyla (ATYP=0x03)
            std::string req(1, (char)0x05);
            req += (char)0x01; req += '\0'; req += (char)0x03;
            req += (char)(unsigned char)host.size(); req += host;
            req += (char)((port >> 8) & 0xFF); req += (char)(port & 0xFF);
            if (!sendAll(req)) { close(); return false; }
            unsigned char rep[4] = {0, 0, 0, 0};
            if (!socksRead(rep, 4) || rep[1] != 0x00) { close(); return false; }
            // bağlı adresi + portu tüket (ATYP'e göre)
            unsigned char skip[262];
            if (rep[3] == 0x01) { if (!socksRead(skip, 4 + 2)) { close(); return false; } }
            else if (rep[3] == 0x04) { if (!socksRead(skip, 16 + 2)) { close(); return false; } }
            else { unsigned char l[1]; if (!socksRead(l, 1)) { close(); return false; } if (!socksRead(skip, l[0] + 2)) { close(); return false; } }
        } else if (viaProxy) {
            std::string req = "CONNECT " + host + ":" + std::to_string(port) +
                              " HTTP/1.1\r\nHost: " + host + ":" + std::to_string(port) +
                              "\r\n";
            if (!proxyAuthB64.empty())  // kimlik bilgili proxy → Basic yetkilendirme
                req += "Proxy-Authorization: Basic " + proxyAuthB64 + "\r\n";
            req += "\r\n";
            if (!sendAll(req)) { close(); return false; }
            // yanıt durum satırı + başlıkları oku
            std::string line;
            bool ok = false;
            long code = 0;
            int lines = 0;
            while (readLine(line, true)) {
                if (lines == 0) { if (sscanf(line.c_str(), "HTTP/%*d.%*d %ld", &code) == 1 && code == 200) ok = true; }
                if (line.empty()) break;
                if (++lines > 100) break;
            }
            if (!ok) { close(); return false; }
        }
        ssl_ = SSL_new(sharedCtx());
        if (!ssl_) { close(); return false; }
        SSL_set_fd(ssl_, fd_);
        SSL_set_tlsext_host_name(ssl_, host.c_str());  // SNI
        SSL_set1_host(ssl_, host.c_str());             // sertifika adı doğrulama
        SSL_set_verify(ssl_, SSL_VERIFY_PEER, nullptr);
        // ALPN bilinçli olarak YOK (Python http.client gibi)
        if (SSL_connect(ssl_) != 1) {
            close();
            return false;
        }
        return true;
    }

    // v1.5.1: ham TLS erişimi — panelin WebSocket istemcisi (Edge TTS) için
    // ince genel sarmalayıcılar. sendAll/readLine/readN özel kalır; buradan
    // yalnız gönder/oku ikilisi açılır (WS protokolü üstte yürür).
    bool rawSendAll(const std::string& s) { return sendAll(s); }
    // En çok len bayt oku. Dönen: >0 okunan; 0 = bağlantı kapandı; -1 = hata
    // (zaman aşımı dahil — soket seçenekleriyle sınırlı).
    long rawRecvSome(char* buf, int len) {
        if (ssl_) {
            int n = SSL_read(ssl_, buf, len);
            return n > 0 ? n : (n == 0 ? 0 : -1);
        }
        if (fd_ != kInvalidSock) {
            int n = sockRecv(fd_, buf, len);
            return n > 0 ? n : (n == 0 ? 0 : -1);
        }
        return -1;
    }

    // HTTP/1.1 istek. reuseRetry=true ise: daha önce istek servis etmiş
    // bağlantı ilk yazma/okumada düşerse (sunucu boşta kapatmış) bir kez
    // yeniden bağlanıp istemeyi saydamca tekrar eder (libcurl davranışı).
    struct Resp {
        long code = 0;
        std::string body;                          // gzip çözülmüş
        std::vector<std::pair<std::string, std::string>> hdrs;  // küçük harf adlar
        bool connClose = false;
        std::string header(const std::string& lowerName) const {
            for (auto& h : hdrs) if (h.first == lowerName) return h.second;
            return "";
        }
    };
    Resp request(const std::string& method, const std::string& pathAndQuery,
                 const std::vector<std::pair<std::string, std::string>>& ourHeaders,
                 const std::string& body, const std::string& hostHeaderOverride,
                 bool reuseRetry, const std::string& proxy, long timeoutMs) {
        if (!alive() && !connect(host_, port_, proxy, timeoutMs))
            throw NetError("bağlantı kurulamadı: " + host_);
        long servedBefore = served_;
        try {
            Resp r = doRequest(method, pathAndQuery, ourHeaders, body, hostHeaderOverride, timeoutMs);
            return r;
        } catch (NetError&) {
            close();
            if (reuseRetry && servedBefore > 0) {  // ölü keep-alive: saydam yeniden dene
                if (!connect(host_, port_, proxy, timeoutMs)) throw;
                return doRequest(method, pathAndQuery, ourHeaders, body, hostHeaderOverride, timeoutMs);
            }
            throw;
        }
    }

private:
    // ---- mini base64 kodlayıcı (yalnız proxy Basic yetkilendirmesi için). ----
    // Sınıf içi private static: httpx.hpp tek başına derlenebilir kalır ve
    // util.hpp ile aynı TU'da bulunsa bile jt::b64encode ile çakışmaz.
    static std::string b64Encode(const std::string& in) {
        static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::string out;
        out.reserve((in.size() + 2) / 3 * 4);
        size_t i = 0;
        while (i + 2 < in.size()) {
            unsigned v = (unsigned char)in[i] << 16 | (unsigned char)in[i + 1] << 8 | (unsigned char)in[i + 2];
            out += T[(v >> 18) & 63]; out += T[(v >> 12) & 63]; out += T[(v >> 6) & 63]; out += T[v & 63];
            i += 3;
        }
        if (i + 1 == in.size()) {
            unsigned v = (unsigned char)in[i] << 16;
            out += T[(v >> 18) & 63]; out += T[(v >> 12) & 63]; out += "==";
        } else if (i + 2 == in.size()) {
            unsigned v = (unsigned char)in[i] << 16 | (unsigned char)in[i + 1] << 8;
            out += T[(v >> 18) & 63]; out += T[(v >> 12) & 63]; out += T[(v >> 6) & 63]; out += '=';
        }
        return out;
    }

    // v1.5.1: SOCKS5 kullanıcı/parola için base64 çözücü (b64Encode'un eşi)
    static std::string b64Decode(const std::string& in) {
        auto val = [](char c) -> int {
            if (c == '+') return 62;
            if (c == '/') return 63;
            if (c >= 'A' && c <= 'Z') return c - 'A';
            if (c >= 'a' && c <= 'z') return c - 'a' + 26;
            if (c >= '0' && c <= '9') return c - '0' + 52;
            return -1;
        };
        std::string out;
        out.reserve(in.size() / 4 * 3 + 3);
        int buf = 0, bits = 0;
        for (char c : in) {
            if (c == '=') break;
            int v = val(c);
            if (v < 0) continue;
            buf = (buf << 6) | v;
            bits += 6;
            if (bits >= 8) {
                bits -= 8;
                out += (char)((buf >> bits) & 0xFF);
            }
        }
        return out;
    }

    static SSL_CTX* sharedCtx() {
        static SSL_CTX* ctx = nullptr;
        static std::once_flag once;
        std::call_once(once, [] {
            // Tek işlem-geniş SSL_CTX (Python'ın modül seviyesinde tek context
            // paylaşmasıyla aynı). Varsayılan şifre listeleri = OpenSSL
            // varsayılanları = Python ssl.create_default_context() ile aynı.
            ctx = SSL_CTX_new(TLS_client_method());
            if (ctx) {
#ifdef _WIN32
                // Windows'ta sistem CA yolu yoktur → gömülü Mozilla CA demeti
                // (panel ca_bundle.h; Linux: sistem /etc/ssl/certs).
                bool loaded = false;
                if (embeddedCaPemHook) {
                    const char* pem = embeddedCaPemHook();
                    if (pem && *pem) {
                        BIO* bio = BIO_new_mem_buf(pem, (int)strlen(pem));
                        if (bio) {
                            X509_STORE* store = SSL_CTX_get_cert_store(ctx);
                            int added = 0;
                            while (X509* x = PEM_read_bio_X509(bio, nullptr, nullptr, nullptr)) {
                                if (X509_STORE_add_cert(store, x) == 1) added++;
                                X509_free(x);
                            }
                            BIO_free(bio);
                            loaded = added > 0;
                        }
                    }
                }
                if (!loaded) SSL_CTX_set_default_verify_paths(ctx);  // son çare
#else
                SSL_CTX_set_default_verify_paths(ctx);  // Python otomatik yükler
#endif
            }
        });
        return ctx;
    }

    bool sendAll(const std::string& s) {
        size_t off = 0;
        while (off < s.size()) {
            if (ssl_) {
                int n = SSL_write(ssl_, s.data() + off, (int)(s.size() - off));
                if (n <= 0) return false;
                off += (size_t)n;
            } else {
                int n = sockSend(fd_, s.data() + off, s.size() - off);
                if (n <= 0) return false;
                off += (size_t)n;
            }
        }
        return true;
    }
    // ssl_ yoksa (proxy CONNECT) veya varsa ortak satır okuma
    bool rawRead(char* c) {
        if (ssl_) {
            int n = SSL_read(ssl_, c, 1);
            if (n <= 0) return false;
            return true;
        }
        int n = sockRecv(fd_, c, 1);
        return n == 1;
    }
    bool readLine(std::string& out, bool forProxy = false) {
        out.clear();
        char ch;
        while (true) {
            if (forProxy ? (sockRecv(fd_, &ch, 1) != 1) : !rawRead(&ch)) return false;
            if (ch == '\n') break;
            if (ch != '\r') out += ch;
        }
        return true;
    }
    bool readN(size_t n, std::string& out) {
        out.resize(n);
        size_t got = 0;
        while (got < n) {
            int k = ssl_ ? SSL_read(ssl_, &out[got], (int)(n - got))
                         : sockRecv(fd_, &out[got], (int)(n - got));
            if (k <= 0) { out.clear(); return false; }
            got += (size_t)k;
        }
        return true;
    }

    Resp doRequest(const std::string& method, const std::string& pathAndQuery,
                  const std::vector<std::pair<std::string, std::string>>& ourHeaders,
                  const std::string& body, const std::string& hostHeaderOverride,
                  long timeoutMs) {
        (void)timeoutMs;  // süre sınırları sokette (SO_RCVTIMEO/SO_SNDTIMEO)
        std::string req;
        req.reserve(512 + body.size());
        req += method + " " + pathAndQuery + " HTTP/1.1\r\n";
        req += "Host: " + (hostHeaderOverride.empty() ? host_ : hostHeaderOverride) + "\r\n";
        for (auto& h : ourHeaders) req += h.first + ": " + h.second + "\r\n";
        if (!body.empty()) req += "Content-Length: " + std::to_string(body.size()) + "\r\n";
        req += "\r\n";
        if (!body.empty()) req += body;
        if (!sendAll(req)) throw NetError("gönderme hatası: " + host_);
        Resp r;
        // durum satırı (1xx atla — Expect göndermiyoruz ama savunmacı kal)
        std::string line;
        while (true) {
            if (!readLine(line)) throw NetError("yanıt okunamadı (bağlantı düştü)");
            if (line.empty()) continue;
            if (sscanf(line.c_str(), "HTTP/%*d.%*d %ld", &r.code) == 1 && r.code >= 100 && r.code < 200) continue;
            break;
        }
        bool chunked = false;
        size_t clen = 0;
        bool haveClen = false;
        while (readLine(line)) {
            if (line.empty()) break;
            size_t c = line.find(':');
            if (c == std::string::npos) continue;
            std::string name = line.substr(0, c);
            for (auto& ch : name) ch = (char)tolower((unsigned char)ch);
            std::string val = line.substr(c + 1);
            while (!val.empty() && (val.front() == ' ' || val.front() == '\t')) val.erase(0, 1);
            while (!val.empty() && (val.back() == ' ' || val.back() == '\t')) val.pop_back();
            if (name == "transfer-encoding" && val.find("chunked") != std::string::npos) chunked = true;
            if (name == "content-length") { clen = (size_t)strtoull(val.c_str(), nullptr, 10); haveClen = true; }
            if (name == "connection" && val.find("close") != std::string::npos) r.connClose = true;
            r.hdrs.push_back({name, val});
        }
        std::string raw;
        if ((r.code / 100) == 1 || method == "HEAD" || r.code == 204 || r.code == 304) {
            raw.clear();
        } else if (chunked) {
            while (true) {
                if (!readLine(line)) throw NetError("chunk başlığı okunamadı");
                size_t sz = (size_t)strtoul(line.c_str(), nullptr, 16);
                if (sz == 0) break;
                std::string piece;
                if (!readN(sz, piece)) throw NetError("chunk gövdesi okunamadı");
                raw += piece;
                readLine(line);  // parça sonu CRLF
            }
            while (readLine(line) && !line.empty()) {}  // trailer'lar + son CRLF
        } else if (haveClen) {
            if (clen > 0 && !readN(clen, raw)) throw NetError("gövde okunamadı (Content-Length)");
        } else {
            // bağlantı-kapanışına kadar oku
            char buf[16384];
            while (true) {
                int n = ssl_ ? SSL_read(ssl_, buf, (int)sizeof buf) : sockRecv(fd_, buf, (int)sizeof buf);
                if (n <= 0) break;
                raw.append(buf, (size_t)n);
            }
            r.connClose = true;
        }
        served_++;
        if (r.connClose) { if (ssl_) { SSL_shutdown(ssl_); SSL_free(ssl_); ssl_ = nullptr; } if (fd_ != kInvalidSock) { sockClose(fd_); fd_ = kInvalidSock; } served_ = 0; }
        // gzip çöz
        std::string enc = r.header("content-encoding");
        if (enc.find("gzip") != std::string::npos) raw = gunzip(raw);
        else if (enc.find("deflate") != std::string::npos || enc.find("br") != std::string::npos) {
            // istemiyoruz ama sunucu dayatırsa: ham bırak, JSON çözümleyici hata verir
        }
        r.body = std::move(raw);
        return r;
    }

    SSL* ssl_ = nullptr;
    sock_t fd_ = kInvalidSock;
    std::string host_;
    int port_ = 443;
    long served_ = 0;
};

// ---- kaçış kapısı: AI_TOOLS_HTTP=curl → eski libcurl yolu (teşhis için) ----
inline bool forceLegacyCurl() {
    static int v = -1;
    if (v < 0) { const char* e = getenv("AI_TOOLS_HTTP"); v = (e && !strcmp(e, "curl")) ? 1 : 0; }
    return v == 1;
}

// ================= HttpClient (eski API yüzeyi korunur) =================
// post(): https → SslCore (Python parmak izi); http/socks-proxy → libcurl.
class HttpClient {
public:
    HttpClient(const std::string& host, HttpStats* st = nullptr, Pace* pace = nullptr,
               const std::string& ua = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                                       "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36",
               long timeoutMs = 25000, const std::string& proxy = "")
        : stats_(st), pace_(pace), ua_(ua), timeoutMs_(timeoutMs), proxy_(proxy) {
        // host tam URL ("https://x"), "host" ya da "host:port" olabilir
        UrlParts u = parseUrl(host.find("://") != std::string::npos ? host : "https://" + host);
        base_ = u;
        curl_ = curl_easy_init();
        if (!curl_) throw std::runtime_error("curl_easy_init başarısız");
        curlDefaults();
    }
    ~HttpClient() { if (curl_) curl_easy_cleanup(curl_); }

    // v1.8.0 (userpanel AI ANALİZ): çağrı-öncesi ek başlıklar (ör. AI uçları
    // için "Authorization: Bearer …"). SslCore ve libcurl yollarının İKİSİNE
    // de uygulanır; boşsa davranış öncekiyle birebir aynı.
    std::vector<std::pair<std::string, std::string>> extraHeaders;


    // POST (gövde hazır JSON stringi). 200 değil → HttpError throw; 429 → Http429.
    jt::JsonPtr post(const std::string& path, const std::string& body, int retries = 3) {
        std::string lastErr;
        for (int attempt = 0; attempt <= retries; attempt++) {
            if (pace_) pace_->acquire();
            try {
                return doRequestJson(path, body);
            } catch (Http429& e) {
                lastErr = e.what();
                if (stats_) stats_->throttled++;
                if (attempt >= retries) throw;
                sleepSec(std::min(1.5 * std::pow(2, attempt), 30.0));
            } catch (HttpError& e) {  // 403 dahil diğer HTTP hataları
                lastErr = e.what();
                if (e.code == 403) throw;   // 403: duvar — çağıran (wall-sleep) karar verir
                if (stats_) stats_->errors++;
                if (attempt >= retries) throw;
                sleepSec(std::min(1.0 * std::pow(2, attempt), 20.0));
            } catch (std::exception& e) {
                lastErr = e.what();
                if (stats_) stats_->errors++;
                if (attempt >= retries) throw;
                sleepSec(std::min(1.0 * std::pow(2, attempt), 20.0));
            }
        }
        throw std::runtime_error(lastErr);
    }
    jt::JsonPtr post(const std::string& path, const jt::Json& body, int retries = 3) {
        return post(path, body.dumps(), retries);
    }

    // Ham GET (transkript URL'leri, oembed, piped...) — dizi [kod, gövde]
    // Yönlendirmeleri izler (libcurl FOLLOWLOCATION davranışı).
    std::pair<long, std::string> get(const std::string& url, long timeoutMs = 25000) {
        UrlParts u = parseUrl(url);
        bool raw = (u.scheme == "https") && !forceLegacyCurl();
        if (!raw) return curlGet(url, timeoutMs);
        // SslCore ile: en fazla 10 yönlendirme (libcurl varsayılan davranışa yakın)
        std::string cur = url;
        for (int hop = 0; hop < 10; hop++) {
            UrlParts uu = parseUrl(cur);
            if (uu.scheme != "https") return curlGet(cur, timeoutMs);  // http:// hedefi → curl
            if (sslc_.host() != uu.host || sslc_.port() != uu.port || !sslc_.alive()) {
                if (stats_ && !proxy_.empty()) {}  // (istatistik bağlantıda sayılır)
                if (!sslc_.connect(uu.host, uu.port, proxy_, timeoutMs_))
                    throw std::runtime_error("bağlantı kurulamadı: " + uu.host);
                if (stats_) stats_->reconnects++;
            }
            SslCore::Resp r = sslc_.request("GET", uu.rest, {{"User-Agent", ua_},
                                                             {"Accept-Encoding", "gzip"}},
                                            "", hostWithPort(uu), true, proxy_, timeoutMs);
            if (r.code >= 300 && r.code <= 399) {
                std::string loc = r.header("location");
                if (loc.empty()) return {r.code, r.body};
                cur = resolveRedirect(cur, loc);
                continue;
            }
            return {r.code, std::move(r.body)};
        }
        throw std::runtime_error("çok fazla yönlendirme");
    }

private:
    // ---- curl kaçış yolu için varsayılanlar (Windows: gömülü CA demeti) ----
    // curl_easy_reset() tüm ayarları sıfırladığından her resetten sonra tekrar uygulanır.
#ifdef _WIN32
    static const std::string& embeddedCaFile() {
        static std::string path = []() -> std::string {
            if (!embeddedCaPemHook) return "";
            const char* pem = embeddedCaPemHook();
            if (!pem || !*pem) return "";
            char buf[MAX_PATH];
            std::string dir = GetTempPathA(MAX_PATH, buf) ? buf : ".";
            if (!dir.empty() && dir.back() != '\\' && dir.back() != '/') dir += '\\';
            std::string p = dir + "ai_tools_cacert.pem";
            FILE* f = fopen(p.c_str(), "wb");
            if (!f) return "";
            fwrite(pem, 1, strlen(pem), f);
            fclose(f);
            return p;
        }();
        return path;
    }
    void curlDefaults() {
        const std::string& p = embeddedCaFile();
        if (!p.empty()) curl_easy_setopt(curl_, CURLOPT_CAINFO, p.c_str());
    }
#else
    void curlDefaults() {}  // Linux: sistem CA yolu zaten OpenSSL'un varsayılanı
#endif

    // ---- post() gövdesi: ham OpenSSL (Python parmak izi) ya da libcurl ----
    jt::JsonPtr doRequestJson(const std::string& path, const std::string& body) {
        std::string respBody;
        long code = 0;
        if (base_.scheme == "https" && !forceLegacyCurl()) {
            if (!sslc_.alive()) {
                if (!sslc_.connect(base_.host, base_.port, proxy_, timeoutMs_))
                    throw NetError("bağlantı kurulamadı: " + base_.host);
                if (stats_) stats_->reconnects++;
            }
            // Python http.client başlık sırası: Content-Type, User-Agent, Accept-Encoding
            // (v1.8.0: extraHeaders en SON eklenir — Authorization gibi uç-özel başlıklar)
            std::vector<std::pair<std::string, std::string>> hdrs =
                {{"Content-Type", "application/json"},
                 {"User-Agent", ua_},
                 {"Accept-Encoding", "gzip"}};
            for (auto& h : extraHeaders) hdrs.push_back(h);
            double t0 = nowSec();  // bağlantı KURULDUKTAN sonra (Python t0'ı gibi)
            SslCore::Resp r = sslc_.request("POST", path, hdrs,
                                           body, "", true, proxy_, timeoutMs_);
            code = r.code;
            respBody = std::move(r.body);
            if (stats_) { stats_->addLatency(nowSec() - t0); stats_->requests++; }
        } else {
            respBody = curlPost(path, body, &code);
        }
        if (code == 429) throw Http429();
        if (code == 403) throw Http403();
        if (code != 200) throw HttpError(code, respBody.substr(0, 200));
        if (respBody.empty()) throw std::runtime_error("boş yanıt gövdesi");
        return jt::Json::parse(respBody);
    }

    static std::string hostWithPort(const UrlParts& u) {
        bool defPort = (u.scheme == "https" && u.port == 443) || (u.scheme == "http" && u.port == 80);
        return defPort ? u.host : u.host + ":" + std::to_string(u.port);
    }
    static std::string resolveRedirect(const std::string& base, const std::string& loc) {
        if (loc.find("://") != std::string::npos) return loc;
        UrlParts b = parseUrl(base);
        if (!loc.empty() && loc[0] == '/') return (b.scheme == "http" ? "http://" : "https://") + hostWithPort(b) + loc;
        // göreli yol: son /'ya kadar kes
        size_t sp = b.rest.rfind('/');
        std::string dir = (sp == std::string::npos || sp == 0) ? "/" : b.rest.substr(0, sp + 1);
        return (b.scheme == "http" ? "http://" : "https://") + hostWithPort(b) + dir + loc;
    }

    // ---- libcurl geri dönüş yolları (http://, AI_TOOLS_HTTP=curl) ----
    std::string curlPost(const std::string& path, const std::string& body, long* codeOut) {
        std::string buf;
        buf.reserve(body.size() + 1024);
        curl_easy_reset(curl_);
        curlDefaults();
        curl_easy_setopt(curl_, CURLOPT_URL, (baseUrl() + path).c_str());
        curl_easy_setopt(curl_, CURLOPT_HTTP_VERSION, (long)CURL_HTTP_VERSION_1_1);
        curl_easy_setopt(curl_, CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(curl_, CURLOPT_POST, 1L);
        curl_easy_setopt(curl_, CURLOPT_POSTFIELDS, body.c_str());
        curl_easy_setopt(curl_, CURLOPT_POSTFIELDSIZE, (long)body.size());
        curl_easy_setopt(curl_, CURLOPT_ACCEPT_ENCODING, "gzip");
        curl_easy_setopt(curl_, CURLOPT_TIMEOUT_MS, timeoutMs_);
        curl_easy_setopt(curl_, CURLOPT_CONNECTTIMEOUT_MS, timeoutMs_);
        curl_easy_setopt(curl_, CURLOPT_TCP_KEEPALIVE, 1L);
        curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, &writeCb);
        curl_easy_setopt(curl_, CURLOPT_WRITEDATA, &buf);
        struct curl_slist* hdrs = nullptr;
        hdrs = curl_slist_append(hdrs, "Content-Type: application/json");
        hdrs = curl_slist_append(hdrs, ("User-Agent: " + ua_).c_str());
        hdrs = curl_slist_append(hdrs, "Expect:");
        // v1.8.0: uç-özel ek başlıklar (Authorization vb.)
        for (auto& h : extraHeaders)
            hdrs = curl_slist_append(hdrs, (h.first + ": " + h.second).c_str());
        curl_easy_setopt(curl_, CURLOPT_HTTPHEADER, hdrs);
        if (!proxy_.empty()) {
            curl_easy_setopt(curl_, CURLOPT_PROXY, proxy_.c_str());
            curl_easy_setopt(curl_, CURLOPT_PROXYTYPE, (long)CURLPROXY_HTTP);
        }
        double t0 = nowSec();
        CURLcode rc = curl_easy_perform(curl_);
        curl_slist_free_all(hdrs);
        if (stats_) { stats_->addLatency(nowSec() - t0); stats_->requests++; }
        if (rc != CURLE_OK) throw std::runtime_error(std::string("curl: ") + curl_easy_strerror(rc));
        long code = 0;
        curl_easy_getinfo(curl_, CURLINFO_RESPONSE_CODE, &code);
        if (codeOut) *codeOut = code;
        return buf;
    }
    std::pair<long, std::string> curlGet(const std::string& url, long timeoutMs) {
        std::string buf;
        curl_easy_reset(curl_);
        curlDefaults();
        curl_easy_setopt(curl_, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl_, CURLOPT_HTTP_VERSION, (long)CURL_HTTP_VERSION_1_1);
        curl_easy_setopt(curl_, CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(curl_, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl_, CURLOPT_ACCEPT_ENCODING, "gzip");
        curl_easy_setopt(curl_, CURLOPT_USERAGENT, ua_.c_str());
        curl_easy_setopt(curl_, CURLOPT_TIMEOUT_MS, timeoutMs);
        curl_easy_setopt(curl_, CURLOPT_CONNECTTIMEOUT_MS, timeoutMs_);
        curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, &writeCb);
        curl_easy_setopt(curl_, CURLOPT_WRITEDATA, &buf);
        if (!proxy_.empty()) {
            curl_easy_setopt(curl_, CURLOPT_PROXY, proxy_.c_str());
            curl_easy_setopt(curl_, CURLOPT_PROXYTYPE, (long)CURLPROXY_HTTP);
        }
        CURLcode rc = curl_easy_perform(curl_);
        if (rc != CURLE_OK) throw std::runtime_error(std::string("curl: ") + curl_easy_strerror(rc));
        long code = 0;
        curl_easy_getinfo(curl_, CURLINFO_RESPONSE_CODE, &code);
        return {code, std::move(buf)};
    }
    std::string baseUrl() const {
        return base_.scheme + "://" + hostWithPort(base_);
    }
    static size_t writeCb(char* ptr, size_t size, size_t nmemb, void* userdata) {
        auto* s = static_cast<std::string*>(userdata);
        s->append(ptr, size * nmemb);
        return size * nmemb;
    }

    UrlParts base_;
    HttpStats* stats_;
    Pace* pace_;
    std::string ua_;
    long timeoutMs_;
    std::string proxy_;
    CURL* curl_;
    SslCore sslc_;  // thread başına tek (HttpClient zaten thread başına)
};

}  // namespace jt
