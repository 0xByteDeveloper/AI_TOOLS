// vpn_common.hpp — Net_VPN C++ portlarinin paylasilan yardimcilari:
//   - subprocess: fork+execvp + waitpid (cikti yakalama, zaman asimi, log dosyasi)
//   - raw TCP socket (getaddrinfo + nonblocking connect + zaman asimi)
//   - OpenSSL TLS: SNI'li/SNI'siz istemci baglantisi, memory-BIO ic-tunel
//     roundtrip (Python ssl.MemoryBIO akisinin karsiligi), sertifika SAN+CN
//   - SHA1/SHA256, base64 decode, rastgele bayt/hex
//   - URL split/join, HTTP yanit ayristirma, dechunk
//   - UTF-8 karakter bazli hizalama/kirpma, Python repr yardimcilari
//   - jt::ArgParser icin alt-komut arguman ayristirma
// Python Net_VPN/*.py dosyalari tek-basina calistigi icin her arac kendi
// .cpp'sinde derlenir; bu baslik ortak kodu tekrarlamayi engeller.
#pragma once
#include "common/json.hpp"
#include "common/util.hpp"
#include "common/args.hpp"
#include "common/httpx.hpp"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/ssl.h>
#include <openssl/x509.h>
#include <openssl/x509v3.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <initializer_list>
#include <map>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace vpn {

// ------------------------------------------------------------------ dosya
inline std::string here() {  // Python: os.path.dirname(os.path.abspath(__file__))
    char buf[4096];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof buf - 1);
    if (n <= 0) return ".";
    buf[n] = 0;
    std::string p(buf);
    size_t s = p.find_last_of('/');
    return (s == std::string::npos) ? std::string(".") : p.substr(0, s == 0 ? 1 : s);
}
inline std::string joinPath(const std::string& dir, const std::string& name) {
    if (dir.empty()) return name;
    if (dir.back() == '/') return dir + name;
    return dir + "/" + name;
}
inline std::string baseName(const std::string& p) {
    size_t s = p.find_last_of('/');
    return (s == std::string::npos) ? p : p.substr(s + 1);
}
inline bool fileExists(const std::string& p) { struct stat st; return ::stat(p.c_str(), &st) == 0; }
inline bool isFile(const std::string& p) {
    struct stat st;
    return ::stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}
inline bool isExecutableFile(const std::string& p) { return isFile(p) && ::access(p.c_str(), X_OK) == 0; }
inline void setMode(const std::string& p, mode_t m) { ::chmod(p.c_str(), m); }
inline std::string which(const std::string& bin) {  // Python: shutil.which
    if (bin.find('/') != std::string::npos) return isExecutableFile(bin) ? bin : std::string();
    const char* pe = getenv("PATH");
    if (!pe) return "";
    for (auto& dir : jt::split(pe, ':')) {
        if (dir.empty()) continue;
        std::string c = joinPath(dir, bin);
        if (isExecutableFile(c)) return c;
    }
    return "";
}

// ------------------------------------------------------------------ zaman
inline double nowWall() {  // Python: time.time()
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

// ------------------------------------------------------------------ rastgele
inline std::string randHex(int nBytes) {  // Python: secrets.token_hex(n)
    std::string raw((size_t)nBytes, '\0');
    if (RAND_bytes((unsigned char*)&raw[0], nBytes) != 1)
        throw std::runtime_error("RAND_bytes basarisiz");
    static const char* H = "0123456789abcdef";
    std::string out;
    out.reserve((size_t)nBytes * 2);
    for (int i = 0; i < nBytes; i++) { out += H[(unsigned char)raw[i] >> 4]; out += H[(unsigned char)raw[i] & 15]; }
    return out;
}
inline double randomUnit() {  // Python: random.random()
    static std::mt19937_64 rng((uint64_t)std::random_device{}() ^ (uint64_t)nowWall() * 1000003ull);
    std::uniform_real_distribution<double> unif(0.0, 1.0);
    return unif(rng);
}

// ------------------------------------------------------------------ ozetler
inline std::string digestHex(const char* algo, const std::string& data) {
    unsigned char md[EVP_MAX_MD_SIZE];
    unsigned int len = 0;
    const EVP_MD* mdType = EVP_get_digestbyname(algo);
    if (!mdType || !EVP_Digest(data.data(), data.size(), md, &len, mdType, nullptr))
        throw std::runtime_error(std::string("ozet hesaplanamadi: ") + algo);
    static const char* H = "0123456789abcdef";
    std::string out;
    out.reserve(len * 2);
    for (unsigned i = 0; i < len; i++) { out += H[md[i] >> 4]; out += H[md[i] & 15]; }
    return out;
}
inline std::string sha1HexUpper(const std::string& s) { return jt::toUpper(digestHex("SHA1", s)); }
inline std::string sha256Hex(const std::string& s) { return digestHex("SHA256", s); }

// ------------------------------------------------------------------ base64
inline bool b64decode(const std::string& in, std::string& out) {  // toleransli (bosluk atlar)
    auto val = [](char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        return -1;
    };
    out.clear();
    int acc = 0, bits = 0, pad = 0;
    for (char c : in) {
        if (c == '\n' || c == '\r' || c == ' ' || c == '\t') continue;
        if (c == '=') { pad++; continue; }
        if (pad) return false;
        int v = val(c);
        if (v < 0) return false;
        acc = (acc << 6) | v;
        bits += 6;
        if (bits >= 8) { bits -= 8; out += (char)((acc >> bits) & 0xFF); }
    }
    return true;
}

// ------------------------------------------------------------------ subprocess
struct ProcResult { int rc = -1; bool timedOut = false; std::string out, err; };

// Python: subprocess.run(argv, capture_output=True, timeout=timeoutSec)
inline ProcResult runCapture(const std::vector<std::string>& args, double timeoutSec = 0.0) {
    ProcResult r;
    if (args.empty()) { r.err = "bos komut"; return r; }
    int outP[2], errP[2];
    if (pipe(outP) != 0 || pipe(errP) != 0) { r.err = strerror(errno); return r; }
    fflush(nullptr);
    pid_t pid = fork();
    if (pid < 0) { r.err = strerror(errno); close(outP[0]); close(outP[1]); close(errP[0]); close(errP[1]); return r; }
    if (pid == 0) {
        dup2(outP[1], STDOUT_FILENO);
        dup2(errP[1], STDERR_FILENO);
        close(outP[0]); close(outP[1]); close(errP[0]); close(errP[1]);
        std::vector<char*> av;
        av.reserve(args.size() + 1);
        for (auto& a : args) av.push_back(const_cast<char*>(a.c_str()));
        av.push_back(nullptr);
        execvp(av[0], av.data());
        _exit(127);
    }
    close(outP[1]);
    close(errP[1]);
    fcntl(outP[0], F_SETFL, fcntl(outP[0], F_GETFL) | O_NONBLOCK);
    fcntl(errP[0], F_SETFL, fcntl(errP[0], F_GETFL) | O_NONBLOCK);
    auto t0 = std::chrono::steady_clock::now();
    bool outOpen = true, errOpen = true;
    char buf[65536];
    while (outOpen || errOpen) {
        struct pollfd pf[2];
        int n = 0, oi = -1, ei = -1;
        if (outOpen) { pf[n] = { outP[0], POLLIN, 0 }; oi = n++; }
        if (errOpen) { pf[n] = { errP[0], POLLIN, 0 }; ei = n++; }
        int ready = poll(pf, (nfds_t)n, 100);
        if (ready < 0 && errno != EINTR) break;
        if (oi >= 0 && pf[oi].revents) {
            ssize_t k = read(outP[0], buf, sizeof buf);
            if (k > 0) r.out.append(buf, (size_t)k);
            else if (k == 0 || (k < 0 && errno != EAGAIN && errno != EWOULDBLOCK)) outOpen = false;
        }
        if (ei >= 0 && pf[ei].revents) {
            ssize_t k = read(errP[0], buf, sizeof buf);
            if (k > 0) r.err.append(buf, (size_t)k);
            else if (k == 0 || (k < 0 && errno != EAGAIN && errno != EWOULDBLOCK)) errOpen = false;
        }
        if (timeoutSec > 0) {
            double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            if (el >= timeoutSec) {
                kill(pid, SIGKILL);
                int st; waitpid(pid, &st, 0);
                r.timedOut = true;
                r.rc = -9;
                close(outP[0]); close(errP[0]);
                return r;
            }
        }
    }
    close(outP[0]);
    close(errP[0]);
    int st = 0;
    waitpid(pid, &st, 0);
    if (WIFEXITED(st)) r.rc = WEXITSTATUS(st);
    else if (WIFSIGNALED(st)) r.rc = -WTERMSIG(st);
    else r.rc = -1;
    return r;
}

// Python: subprocess.Popen(argv, stdout=log, stderr=STDOUT)
inline pid_t spawnToFile(const std::vector<std::string>& args, const std::string& logPath) {
    if (args.empty()) return -1;
    fflush(nullptr);
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        int fd = open(logPath.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0) { dup2(fd, STDOUT_FILENO); dup2(fd, STDERR_FILENO); if (fd > 2) close(fd); }
        std::vector<char*> av;
        av.reserve(args.size() + 1);
        for (auto& a : args) av.push_back(const_cast<char*>(a.c_str()));
        av.push_back(nullptr);
        execvp(av[0], av.data());
        _exit(127);
    }
    return pid;
}
inline int waitNoHang(pid_t pid, int& rc) {  // 0 = hala calisiyor, 1 = cikti
    int st = 0;
    pid_t r = waitpid(pid, &st, WNOHANG);
    if (r == 0) return 0;
    if (r < 0) { rc = -1; return 1; }
    rc = WIFEXITED(st) ? WEXITSTATUS(st) : (WIFSIGNALED(st) ? -WTERMSIG(st) : -1);
    return 1;
}
inline void termProc(pid_t pid) {  // Python: terminate() + wait(5) + kill()
    if (pid <= 0) return;
    kill(pid, SIGTERM);
    for (int i = 0; i < 50; i++) {
        int rc;
        if (waitNoHang(pid, rc) == 1) return;
        usleep(100000);
    }
    kill(pid, SIGKILL);
    int st; waitpid(pid, &st, 0);
}

// ------------------------------------------------------------------ socket
inline void setSockTimeouts(int fd, double sec) {
    struct timeval tv;
    tv.tv_sec = (time_t)sec;
    tv.tv_usec = (suseconds_t)((sec - (double)tv.tv_sec) * 1e6);
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
}
inline int tcpConnect(const std::string& host, int port, double timeoutSec, std::string& err) {
    if (port <= 0 || port > 65535) { err = "gecersiz port: " + std::to_string(port); return -1; }
    char portStr[16];
    snprintf(portStr, sizeof portStr, "%d", port);
    struct addrinfo hints;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    struct addrinfo* res = nullptr;
    int rc = getaddrinfo(host.c_str(), portStr, &hints, &res);
    if (rc != 0) {
        err = std::string("adres cozulemedi: ") + gai_strerror(rc) + " (" + host + ")";
        return -1;
    }
    int fd = -1;
    std::string lastErr;
    for (struct addrinfo* ai = res; ai; ai = ai->ai_next) {
        int s = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (s < 0) { lastErr = strerror(errno); continue; }
        int fl = fcntl(s, F_GETFL, 0);
        fcntl(s, F_SETFL, fl | O_NONBLOCK);
        int c = connect(s, ai->ai_addr, ai->ai_addrlen);
        if (c != 0) {
            if (errno != EINPROGRESS) { lastErr = strerror(errno); close(s); continue; }
            struct pollfd p { s, POLLOUT, 0 };
            int pr = poll(&p, 1, (int)(timeoutSec * 1000));
            if (pr <= 0) { lastErr = "baglanti zaman asimi (" + host + ")"; close(s); continue; }
            int soerr = 0; socklen_t slen = sizeof soerr;
            getsockopt(s, SOL_SOCKET, SO_ERROR, &soerr, &slen);
            if (soerr != 0) { lastErr = strerror(soerr); close(s); continue; }
        }
        fcntl(s, F_SETFL, fl);
        fd = s;
        break;
    }
    freeaddrinfo(res);
    if (fd < 0) { err = lastErr.empty() ? std::string("baglanilamadi") : lastErr; return -1; }
    setSockTimeouts(fd, timeoutSec);
    return fd;
}
inline bool sockSendAll(int fd, const void* data, size_t len) {
    const char* p = (const char*)data;
    size_t left = len;
    while (left > 0) {
        ssize_t n = send(fd, p, left, MSG_NOSIGNAL);
        if (n > 0) { p += n; left -= (size_t)n; continue; }
        if (n < 0 && (errno == EINTR)) continue;
        return false;
    }
    return true;
}
inline int sockRecv(int fd, void* buf, size_t len) {  // >0 veri; 0 kapandi; -1 hata; -2 zaman asimi
    while (true) {
        errno = 0;
        ssize_t n = recv(fd, buf, len, 0);
        if (n >= 0) return (int)n;
        if (errno == EINTR) continue;
        if (errno == EAGAIN || errno == EWOULDBLOCK) return -2;
        return -1;
    }
}

// ------------------------------------------------------------------ OpenSSL TLS
inline void ignoreSigpipe() { signal(SIGPIPE, SIG_IGN); }

inline SSL_CTX* makeClientCtx() {  // Python: ssl.create_default_context()
    SSL_CTX* ctx = SSL_CTX_new(TLS_client_method());
    if (!ctx) throw std::runtime_error("SSL_CTX_new basarisiz");
    SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);
    SSL_CTX_set_default_verify_paths(ctx);
    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, nullptr);
    return ctx;
}
inline std::string sslErrString() {
    unsigned long e = ERR_peek_last_error();
    if (!e) return "TLS hatasi";
    char buf[256];
    ERR_error_string_n(e, buf, sizeof buf);
    return std::string(buf);
}
struct Tunn { SSL* ssl = nullptr; int fd = -1; };
inline void sslClose(SSL* ssl, int fd) {
    if (ssl) SSL_free(ssl);
    if (fd >= 0) close(fd);
}
// TCP fd uzerinden TLS istemcisi. sni bos -> SNI GONDERILMEZ (hola zagent);
// verifyChain=false -> sertifika dogrulamasi tamamen kapali.
inline SSL* tlsConnectFd(int fd, const std::string& sni, bool insecure, std::string& err) {
    SSL_CTX* ctx = makeClientCtx();
    if (insecure) SSL_CTX_set_verify(ctx, SSL_VERIFY_NONE, nullptr);
    SSL* ssl = SSL_new(ctx);
    SSL_CTX_free(ctx);  // SSL_new referans alir
    if (!ssl) { err = "SSL_new basarisiz"; return nullptr; }
    if (!sni.empty()) {
        SSL_set_tlsext_host_name(ssl, sni.c_str());
        if (!insecure) SSL_set1_host(ssl, sni.c_str());  // hostname dogrulama
    }
    SSL_set_fd(ssl, fd);
    if (SSL_connect(ssl) != 1) {
        long vr = SSL_get_verify_result(ssl);
        if (vr != X509_V_OK)
            err = std::string("certificate verify failed: ") + X509_verify_cert_error_string(vr);
        else
            err = sslErrString();
        SSL_free(ssl);
        return nullptr;
    }
    return ssl;
}
inline bool sslSendAll(SSL* ssl, const void* data, size_t len) {
    const char* p = (const char*)data;
    size_t left = len;
    while (left > 0) {
        int n = SSL_write(ssl, p, (int)std::min<size_t>(left, 1u << 20));
        if (n > 0) { p += n; left -= (size_t)n; continue; }
        int e = SSL_get_error(ssl, n);
        if (e == SSL_ERROR_WANT_READ || e == SSL_ERROR_WANT_WRITE) continue;
        return false;
    }
    return true;
}
inline int sslRecv(SSL* ssl, void* buf, size_t len) {  // >0 veri; 0 kapandi; -1 hata; -2 zaman asimi
    while (true) {
        errno = 0;
        int n = SSL_read(ssl, buf, (int)len);
        if (n > 0) return n;
        int e = SSL_get_error(ssl, n);
        if (e == SSL_ERROR_WANT_READ) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) return -2;
            continue;
        }
        if (e == SSL_ERROR_ZERO_RETURN) return 0;
        if (e == SSL_ERROR_SYSCALL) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) return -2;
            return 0;  // beklenmedik EOF -> kapali say (Python SSLEOFError karsiligi)
        }
        if (e == SSL_ERROR_SSL) return 0;  // UNEXPECTED_EOF vb.
        return -1;
    }
}
// Sertifika DNS adlari: SAN(DNS) + CN (Python _cert_names).
inline std::vector<std::string> peerCertDnsNames(SSL* ssl) {
    std::vector<std::string> out;
    X509* cert = SSL_get1_peer_certificate(ssl);
    if (!cert) return out;
    GENERAL_NAMES* sans = (GENERAL_NAMES*)X509_get_ext_d2i(cert, NID_subject_alt_name, nullptr, nullptr);
    if (sans) {
        for (int i = 0; i < sk_GENERAL_NAME_num(sans); i++) {
            GENERAL_NAME* gn = sk_GENERAL_NAME_value(sans, (uint32_t)i);
            if (gn && gn->type == GEN_DNS) {
                unsigned char* b = nullptr;
                int len = ASN1_STRING_to_UTF8(&b, gn->d.dNSName);
                if (len >= 0 && b) { out.emplace_back((const char*)b, (size_t)len); OPENSSL_free(b); }
            }
        }
        GENERAL_NAMES_free(sans);
    }
    char cn[256];
    if (X509_NAME_get_text_by_NID(X509_get_subject_name(cert), NID_commonName, cn, sizeof cn) > 0)
        out.push_back(cn);
    X509_free(cert);
    return out;
}

// Python ssl.MemoryBIO akisinin karsiligi: bir DIS TLS soketi (CONNECT tuneli)
// uzerinden IC TLS el sikismasi + tam istek/yanit turu. Dondukten sonra dis
// soketi kapatir (Python _tls_roundtrip aynen sock.close() yapar).
inline std::string tlsRoundtripBio(SSL* outer, int outerFd, const std::string& host,
                                   const std::string& req, double hsTimeout, double idle,
                                   const std::string& closedMsg, const std::string& timeoutMsg) {
    SSL_CTX* ctx = makeClientCtx();
    SSL* ssl = SSL_new(ctx);
    BIO* inb = BIO_new(BIO_s_mem());
    BIO* outb = BIO_new(BIO_s_mem());
    SSL_set_bio(ssl, inb, outb);
    SSL_set_tlsext_host_name(ssl, host.c_str());
    SSL_set1_host(ssl, host.c_str());
    SSL_set_connect_state(ssl);
    char buf[65536];
    std::string result;
    bool ok = false;
    try {
        setSockTimeouts(outerFd, hsTimeout);
        // --- el sikisma ---
        while (true) {
            int r = SSL_do_handshake(ssl);
            if (r == 1) break;
            int e = SSL_get_error(ssl, r);
            if (e == SSL_ERROR_WANT_READ || e == SSL_ERROR_WANT_WRITE) {
                int k;
                while ((k = BIO_read(outb, buf, sizeof buf)) > 0)
                    if (!sslSendAll(outer, buf, (size_t)k)) throw std::runtime_error(closedMsg);
                if (e == SSL_ERROR_WANT_WRITE) continue;
                int m = sslRecv(outer, buf, sizeof buf);
                if (m == -2) throw std::runtime_error(timeoutMsg);
                if (m <= 0) throw std::runtime_error(closedMsg);
                BIO_write(inb, buf, m);
                continue;
            }
            long vr = SSL_get_verify_result(ssl);
            throw std::runtime_error("inner TLS handshake failed (" + host + "): " +
                                     (vr != X509_V_OK ? X509_verify_cert_error_string(vr) : sslErrString()));
        }
        // --- veri ---
        setSockTimeouts(outerFd, idle);
        if (!sslSendAll(ssl, req.data(), req.size())) throw std::runtime_error(closedMsg);
        while (true) {
            errno = 0;
            int n = SSL_read(ssl, buf, sizeof buf);
            if (n > 0) {
                result.append(buf, (size_t)n);
                int k;
                while ((k = BIO_read(outb, buf, sizeof buf)) > 0)
                    if (!sslSendAll(outer, buf, (size_t)k)) break;  // hata olsa da devam
                continue;
            }
            int e = SSL_get_error(ssl, n);
            if (e == SSL_ERROR_WANT_READ) {
                int k;
                while ((k = BIO_read(outb, buf, sizeof buf)) > 0)
                    if (!sslSendAll(outer, buf, (size_t)k)) break;
                int m = sslRecv(outer, buf, sizeof buf);
                if (m <= 0) break;  // zaman asimi veya kapandi -> eldekilerle yetin
                BIO_write(inb, buf, m);
                continue;
            }
            if (e == SSL_ERROR_WANT_WRITE) {
                int k;
                while ((k = BIO_read(outb, buf, sizeof buf)) > 0)
                    if (!sslSendAll(outer, buf, (size_t)k)) break;
                continue;
            }
            break;  // temiz kapanis / EOF / hata
        }
        ok = true;
    } catch (...) {
        int k;
        while ((k = BIO_read(outb, buf, sizeof buf)) > 0) {
            if (!sslSendAll(outer, buf, (size_t)k)) break;
        }
        SSL_free(ssl);
        SSL_CTX_free(ctx);
        sslClose(outer, outerFd);
        throw;
    }
    if (ok) {
        int k;
        while ((k = BIO_read(outb, buf, sizeof buf)) > 0) {
            if (!sslSendAll(outer, buf, (size_t)k)) break;
        }
    }
    SSL_free(ssl);
    SSL_CTX_free(ctx);
    sslClose(outer, outerFd);
    return result;
}

// ------------------------------------------------------------------ URL
struct UrlParts {
    std::string scheme, host, path, query;
    int port = 0;  // 0 = URL'de acik port yok
    bool hasPort() const { return port != 0; }
    int effectivePort() const { return port ? port : (scheme == "https" ? 443 : 80); }
};
// Python: urllib.parse.urlsplit (scheme/host kucuk harf; "//" yoksa https:// eklenmez —
// cagiranlar "://" kontrolunu kendisi yapar; burada urlsplit(url if "//" in url else "https://" + url) karsiligi).
inline bool splitUrl(const std::string& urlIn, UrlParts& up) {
    std::string url = urlIn;
    if (url.find("//") == std::string::npos) url = "https://" + url;
    size_t p = url.find("://");
    if (p == std::string::npos || p == 0) return false;
    up.scheme = jt::toLower(url.substr(0, p));
    if (up.scheme != "http" && up.scheme != "https") return false;
    std::string rest = url.substr(p + 3);
    size_t slash = rest.find('/');
    std::string authority = (slash == std::string::npos) ? rest : rest.substr(0, slash);
    std::string pathq = (slash == std::string::npos) ? std::string() : rest.substr(slash);
    size_t at = authority.rfind('@');
    if (at != std::string::npos) authority = authority.substr(at + 1);
    up.port = 0;
    if (!authority.empty() && authority[0] == '[') {
        size_t cb = authority.find(']');
        if (cb == std::string::npos) return false;
        up.host = jt::toLower(authority.substr(1, cb - 1));
        if (cb + 1 < authority.size() && authority[cb + 1] == ':')
            up.port = atoi(authority.c_str() + cb + 2);
    } else {
        size_t c = authority.rfind(':');
        if (c != std::string::npos && authority.find(':') == c) {
            up.host = jt::toLower(authority.substr(0, c));
            up.port = atoi(authority.c_str() + c + 1);
        } else {
            up.host = jt::toLower(authority);
        }
    }
    if (up.host.empty()) return false;
    size_t q = pathq.find('?');
    if (q == std::string::npos) { up.path = pathq; up.query.clear(); }
    else { up.path = pathq.substr(0, q); up.query = pathq.substr(q + 1); }
    if (up.path.empty()) up.path = "/";
    return true;
}
inline std::string urlJoin(const std::string& base, const std::string& loc) {  // urllib.parse.urljoin (yaygin durumlar)
    if (jt::startsWith(loc, "http://") || jt::startsWith(loc, "https://")) return loc;
    UrlParts up;
    if (!splitUrl(base, up)) return loc;
    if (jt::startsWith(loc, "//")) return up.scheme + ":" + loc;
    std::string portPart = up.hasPort() ? ":" + std::to_string(up.port) : "";
    if (jt::startsWith(loc, "/")) return up.scheme + "://" + up.host + portPart + loc;
    std::string dir = up.path;
    size_t s = dir.rfind('/');
    if (s == std::string::npos) dir = "/";
    else dir = dir.substr(0, s + 1);
    return up.scheme + "://" + up.host + portPart + dir + loc;
}

// ------------------------------------------------------------------ HTTP yanit
struct HttpHead {
    int code = 0;
    std::string statusLine;
    std::map<std::string, std::string> headers;  // kucuk harf anahtar
    std::string body;
};
inline HttpHead parseHttpHead(const std::string& data) {
    HttpHead h;
    size_t he = data.find("\r\n\r\n");
    std::string head = (he == std::string::npos) ? data : data.substr(0, he);
    h.body = (he == std::string::npos) ? std::string() : data.substr(he + 4);
    size_t le = head.find("\r\n");
    h.statusLine = (le == std::string::npos) ? head : head.substr(0, le);
    std::vector<std::string> toks;
    {
        std::string cur;
        for (char ch : h.statusLine) {
            if (ch == ' ') { toks.push_back(cur); cur.clear(); } else cur += ch;
        }
        toks.push_back(cur);
    }
    if (toks.size() > 1 && !toks[1].empty() && toks[1].find_first_not_of("0123456789") == std::string::npos)
        h.code = atoi(toks[1].c_str());
    size_t pos = (le == std::string::npos) ? head.size() : le + 2;
    while (pos < head.size()) {
        size_t e = head.find("\r\n", pos);
        if (e == std::string::npos) e = head.size();
        std::string ln = head.substr(pos, e - pos);
        pos = e + 2;
        size_t c = ln.find(':');
        if (c == std::string::npos) continue;
        h.headers[jt::toLower(jt::trim(ln.substr(0, c)))] = jt::trim(ln.substr(c + 1));
    }
    return h;
}
inline std::string dechunk(const std::string& body) {  // Python _dechunk
    std::string out, rest = body;
    while (true) {
        size_t e = rest.find("\r\n");
        if (e == std::string::npos) break;
        std::string sz = rest.substr(0, e);
        size_t sc = sz.find(';');
        if (sc != std::string::npos) sz = sz.substr(0, sc);
        sz = jt::trim(sz);
        unsigned long size = 0;
        bool okNum = !sz.empty() && sz.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos;
        if (!okNum) break;
        size = strtoul(sz.c_str(), nullptr, 16);
        if (size == 0) break;
        if (e + 2 + size > rest.size()) { out += rest.substr(e + 2); break; }
        out += rest.substr(e + 2, size);
        if (e + 2 + size + 2 > rest.size()) break;
        rest = rest.substr(e + 2 + size + 2);
    }
    return out;
}

// ------------------------------------------------------------------ UTF-8 hizalama
inline size_t utf8Len(const std::string& s) {
    size_t n = 0;
    for (unsigned char c : s) if ((c & 0xC0) != 0x80) n++;
    return n;
}
inline std::string utf8Trunc(const std::string& s, size_t maxCp) {  // Python s[:n]
    size_t n = 0, i = 0;
    while (i < s.size()) {
        if (n == maxCp) return s.substr(0, i);
        unsigned char c = (unsigned char)s[i];
        size_t len = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
        n++;
        i += len;
    }
    return s;
}
inline std::string padRight(const std::string& s, size_t width) {
    size_t n = utf8Len(s);
    return n >= width ? s : s + std::string(width - n, ' ');
}
inline std::string padLeft(const std::string& s, size_t width) {
    size_t n = utf8Len(s);
    return n >= width ? s : std::string(width - n, ' ') + s;
}

// ------------------------------------------------------------------ Python repr
inline std::string pyRepr(const std::string& s) {  // Python repr(str)
    std::string q = "'";
    if (s.find('\'') != std::string::npos && s.find('"') == std::string::npos) q = "\"";
    std::string out = q;
    for (unsigned char c : s) {
        if (c == '\n') { out += "\\n"; continue; }
        if (c == '\r') { out += "\\r"; continue; }
        if (c == '\t') { out += "\\t"; continue; }
        if (c == '\\') { out += "\\\\"; continue; }
        if ((char)c == q[0]) { out += '\\'; out += (char)c; continue; }
        if (c < 0x20 || c == 0x7F) { char b[8]; snprintf(b, sizeof b, "\\x%02x", c); out += b; continue; }
        out += (char)c;
    }
    return out + q;
}
inline std::string pyBytesRepr(const std::string& s) {  // Python repr(bytes)
    std::string out = "b'";
    for (unsigned char c : s) {
        if (c == '\n') { out += "\\n"; continue; }
        if (c == '\r') { out += "\\r"; continue; }
        if (c == '\t') { out += "\\t"; continue; }
        if (c == '\\') { out += "\\\\"; continue; }
        if (c == '\'') { out += "\\'"; continue; }
        if (c < 0x20 || c >= 0x7F) { char b[8]; snprintf(b, sizeof b, "\\x%02x", c); out += b; continue; }
        out += (char)c;
    }
    return out + "'";
}
inline std::string pyListRepr(const std::vector<std::string>& v, size_t maxItems = (size_t)-1) {
    std::string out = "[";
    size_t n = std::min(v.size(), maxItems);
    for (size_t i = 0; i < n; i++) { if (i) out += ", "; out += pyRepr(v[i]); }
    return out + "]";
}

// ------------------------------------------------------------------ JSON yardimcilari
// Python f"{value}" / str(value) davranisi (None/True/False dahil).
inline std::string pyValStr(const jt::Json* j) {
    if (!j || j->isNull()) return "None";
    if (j->isStr()) return j->s;
    if (j->isBool()) return j->b ? "True" : "False";
    if (j->isInt()) return std::to_string(j->i);
    if (j->isDbl()) return jt::Json::fmtDbl(j->d);
    return j->dumps();
}
// Python j.get(k) zincirinde "or" semantigi: None/bos-string/0 yanlis sayilir.
inline const jt::Json* jsonTruthy(const jt::Json* j, const char* k) {
    const jt::Json* v = j ? j->get(std::string(k)) : nullptr;
    if (!v || v->isNull()) return nullptr;
    if (v->isStr() && v->s.empty()) return nullptr;
    if (v->isInt() && v->i == 0) return nullptr;
    if (v->isDbl() && v->d == 0.0) return nullptr;
    if (v->isBool() && !v->b) return nullptr;
    return v;
}
inline std::string jsonOrStr(const jt::Json* j, const char* k1, const char* k2 = nullptr,
                             const char* k3 = nullptr, const char* k4 = nullptr,
                             const char* k5 = nullptr) {
    for (const char* ks : { k1, k2, k3, k4, k5 }) {
        if (!ks) continue;
        const jt::Json* v = jsonTruthy(j, ks);
        if (v) return pyValStr(v);
    }
    return "";
}
inline jt::JsonPtr cloneFirstTruthy(const jt::Json* j, std::initializer_list<const char*> keys) {
    for (auto k : keys) {
        const jt::Json* v = jsonTruthy(j, k);
        if (v) return v->clone();
    }
    return jt::Json::mkNull();
}

// ------------------------------------------------------------------ boslukla ayir
inline std::vector<std::string> splitWs(const std::string& s) {  // Python str.split()
    std::vector<std::string> out;
    std::string cur;
    bool in = false;
    for (char c : s) {
        if (c == ' ' || c == '\t') {
            if (in) { out.push_back(cur); cur.clear(); in = false; }
        } else { cur += c; in = true; }
    }
    if (in) out.push_back(cur);
    return out;
}

// ------------------------------------------------------------------ libcurl http
struct HttpRequest {
    std::string method = "GET";
    std::string body;
    bool hasBody = false;
    std::vector<std::string> headers;  // "Ad: Deger" (sira korunur)
    std::string ua = "Mozilla/5.0";
    double timeoutSec = 25.0;
    std::string proxy;  // http:// | https:// | socks5:// | socks5h://...
    bool insecure = false;
    bool followRedirects = true;
    bool digestAuth = false;
    std::string userpwd;  // "user:pass" (digestAuth ile birlikte)
};
struct HttpReply { long code = 0; std::string body; };

inline size_t httpFetchWriteCb(char* ptr, size_t size, size_t nmemb, void* ud) {
    ((std::string*)ud)->append(ptr, size * nmemb);
    return size * nmemb;
}
inline HttpReply httpFetch(const std::string& url, const HttpRequest& rq) {
    HttpReply rep;
    CURL* c = curl_easy_init();
    if (!c) throw std::runtime_error("curl_easy_init basarisiz");
    struct curl_slist* hdrs = nullptr;
    for (auto& h : rq.headers) hdrs = curl_slist_append(hdrs, h.c_str());
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_HTTP_VERSION, (long)CURL_HTTP_VERSION_1_1);
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, rq.followRedirects ? 1L : 0L);
    curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "");
    curl_easy_setopt(c, CURLOPT_USERAGENT, rq.ua.c_str());
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, (long)(rq.timeoutSec * 1000));
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT_MS, (long)(rq.timeoutSec * 1000));
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, &httpFetchWriteCb);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &rep.body);
    if (!rq.proxy.empty()) curl_easy_setopt(c, CURLOPT_PROXY, rq.proxy.c_str());
    if (rq.insecure) {
        curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 0L);
    }
    if (rq.digestAuth && !rq.userpwd.empty()) {
        curl_easy_setopt(c, CURLOPT_HTTPAUTH, (long)CURLAUTH_DIGEST);
        curl_easy_setopt(c, CURLOPT_USERPWD, rq.userpwd.c_str());
    }
    if (rq.method == "POST") {
        curl_easy_setopt(c, CURLOPT_POST, 1L);
        curl_easy_setopt(c, CURLOPT_COPYPOSTFIELDS, rq.body.c_str());
        curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, (long)rq.body.size());
    } else if (rq.method != "GET") {
        curl_easy_setopt(c, CURLOPT_CUSTOMREQUEST, rq.method.c_str());
        if (rq.hasBody) curl_easy_setopt(c, CURLOPT_POSTFIELDS, rq.body.c_str());
    }
    if (hdrs) curl_easy_setopt(c, CURLOPT_HTTPHEADER, hdrs);
    CURLcode rc = curl_easy_perform(c);
    if (hdrs) curl_slist_free_all(hdrs);
    if (rc != CURLE_OK) {
        std::string es = curl_easy_strerror(rc);
        curl_easy_cleanup(c);
        throw std::runtime_error("curl: " + es + " (" + url + ")");
    }
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &rep.code);
    curl_easy_cleanup(c);
    return rep;
}

// ------------------------------------------------------------------ ArgParser alt-komut
// Alt komutArgumanlarini konumsal/opsiyon olarak ayir; opsiyon degerleri
// (örn. "--top 10") parser'a biraktigimiz icin birlikte korunur.
struct SubArgs {
    std::vector<std::string> pos;
    std::vector<std::string> opts;
};
inline SubArgs splitSubArgs(int argc, char** argv, int start, const jt::ArgParser& ap) {
    SubArgs out;
    for (int i = start; i < argc; i++) {
        std::string a = argv[i];
        if (a == "-h" || a == "--help") { ap.printHelp(); exit(0); }
        if (a.size() > 2 && a[0] == '-' && a[1] == '-') {
            out.opts.push_back(a);
            std::string name = a.substr(0, a.find('='));
            const jt::ArgParser::Opt* o = nullptr;
            for (auto& x : ap.opts) if (x.name == name) o = &x;
            bool needsValue = o && o->type != "flag" && a.find('=') == std::string::npos;
            if (needsValue) {
                if (i + 1 >= argc) continue;  // eksik degeri parser raporlar
                out.opts.push_back(argv[++i]);
            }
        } else {
            out.pos.push_back(a);
        }
    }
    return out;
}
// Ayristirilmis opsiyonlari jt::ArgParser'a ver (argv[0] = prog).
inline void parseOpts(jt::ArgParser& ap, const std::string& prog, const std::vector<std::string>& opts) {
    std::vector<char*> av;
    av.reserve(opts.size() + 2);
    av.push_back(const_cast<char*>(prog.c_str()));
    for (auto& o : opts) av.push_back(const_cast<char*>(o.c_str()));
    av.push_back(nullptr);
    ap.parse((int)av.size() - 1, av.data());
}
inline long long parseIntArg(const std::string& v, const std::string& name) {
    if (v.empty() || v.find_first_not_of("0123456789-+") != std::string::npos) {
        fprintf(stderr, "HATA: %s tamsayi bekliyordu: '%s'\n", name.c_str(), v.c_str());
        exit(2);
    }
    return strtoll(v.c_str(), nullptr, 10);
}

}  // namespace vpn
