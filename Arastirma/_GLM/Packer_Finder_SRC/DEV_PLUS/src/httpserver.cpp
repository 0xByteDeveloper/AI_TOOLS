#include "httpserver.hpp"
#include "jsonw.hpp"
#include <cstdio>
#include <cstring>
#include <thread>
#include <map>

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
    #endif
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    typedef int socklen_t;
    #define CLOSESOCK closesocket
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <netinet/tcp.h>
    #include <unistd.h>
    #include <arpa/inet.h>
    typedef int SOCKET;
    #define CLOSESOCK close
    #define INVALID_SOCKET (-1)
#endif

namespace thanos {

// gömülü web varlıkları (tools/embed_web.py üretir)
namespace webassets {
    extern const char* INDEX_HTML;   extern size_t INDEX_HTML_LEN;
    extern const char* APP_JS;       extern size_t APP_JS_LEN;
    extern const char* STYLE_CSS;    extern size_t STYLE_CSS_LEN;
    extern const char* FAVICON_SVG;  extern size_t FAVICON_SVG_LEN;
}

static bool sendAll(int fd, const char* p, size_t n) {
    while (n) {
        long k = send(fd, p, (int)n, 0);
        if (k <= 0) return false;
        p += k; n -= (size_t)k;
    }
    return true;
}

static void respond(int fd, int status, const char* ctype, const std::string& body) {
    const char* st = status == 200 ? "OK" : status == 404 ? "Not Found"
                   : status == 400 ? "Bad Request" : "Error";
    char hdr[512];
    snprintf(hdr, sizeof hdr,
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n\r\n", status, st, ctype, body.size());
    sendAll(fd, hdr, strlen(hdr));
    sendAll(fd, body.data(), body.size());
}

std::string HttpServer::route(const std::string& method, const std::string& path,
                              const std::string& body, const std::string& query, int& status) {
    status = 200;
    if (path == "/" || path == "/index.html")
        return std::string(webassets::INDEX_HTML, webassets::INDEX_HTML_LEN);
    if (path == "/app.js")
        return std::string(webassets::APP_JS, webassets::APP_JS_LEN);
    if (path == "/style.css")
        return std::string(webassets::STYLE_CSS, webassets::STYLE_CSS_LEN);
    if (path == "/favicon.svg")
        return std::string(webassets::FAVICON_SVG, webassets::FAVICON_SVG_LEN);
    if (path == "/api/health")
        return "{\"ok\":true,\"engine\":\"THANOS\"}";
    if (path == "/api/info") {
        char buf[640];
        snprintf(buf, sizeof buf,
            "{\"name\":\"THANOS_PLUS_HARDCORE\",\"full\":\"The Heuristic ANalyzer of Obfuscation Signatures\","
            "\"version\":\"5.0\",\"signatures\":%zu,\"rules\":%zu,\"crypto\":%zu,"
            "\"engines\":[\"T: Tespit İmzaları\",\"T+: Import-Hash (NFD/DosX)\",\"H: Heuristik\","
            "\"H+: DosX Derin Sezgisel\",\"A: Entropi Analizi\","
            "\"N: Nitelik/Metadata (Go/Rust)\",\"S: Sorgu Kuralları\",\"O: Ortak Akıl + Risk\"]}",
            core_->sigCount(), core_->ruleCount(), core_->cryptoCount());
        return buf;
    }
    if (path == "/api/scan" && method == "POST") {
        if (body.empty()) { status = 400; return "{\"error\":\"boş gövde — dosya baytlarını gövde olarak gönderin\"}"; }
        EntropyDetail ed;
        ScanResult r = core_->scanBuffer("upload.bin", Bytes(body.begin(), body.end()), &ed);
        return r.error.empty() ? scanResultJson(r, &ed) : (status = 400, std::string("{\"error\":") + jstr(r.error) + "}");
    }
    if (path == "/api/scan/path" && method == "POST") {
        // gövde: {"path": "..."}  (basit ayıklama)
        std::string p;
        size_t q1 = body.find("\"path\"");
        if (q1 != std::string::npos) {
            size_t c = body.find(':', q1 + 6);
            size_t s = body.find('"', c + 1);
            if (c != std::string::npos && s != std::string::npos) {
                size_t e = body.find('"', s + 1);
                if (e != std::string::npos) p = body.substr(s + 1, e - s - 1);
            }
        }
        if (p.empty()) { status = 400; return "{\"error\":\"path alanı gerekli\"}"; }
        EntropyDetail ed;
        ScanResult r = core_->scanFile(p, &ed);
        return r.error.empty() ? scanResultJson(r, &ed) : (status = 400, std::string("{\"error\":") + jstr(r.error) + "}");
    }
    status = 404;
    return "{\"error\":\"bilinmeyen yol\"}";
}

void HttpServer::handleClient(int fd) {
    char buf[64 * 1024];
    std::string req;
    // başlık + gövde oku
    size_t contentLen = 0;
    bool headerDone = false;
    while (req.size() < 128 * 1024 * 1024) {
        long k = recv(fd, buf, sizeof buf, 0);
        if (k <= 0) break;
        req.append(buf, (size_t)k);
        if (!headerDone) {
            size_t he = req.find("\r\n\r\n");
            if (he != std::string::npos) {
                headerDone = true;
                size_t cl = req.find("Content-Length:");
                if (cl == std::string::npos) cl = req.find("content-length:");
                if (cl != std::string::npos) contentLen = strtoull(req.c_str() + cl + 15, nullptr, 10);
                if (contentLen > 128ull * 1024 * 1024) break;
            }
        }
        if (headerDone && req.size() >= req.find("\r\n\r\n") + 4 + contentLen) break;
        if (headerDone && contentLen == 0) break;
    }
    if (!headerDone) { CLOSESOCK(fd); return; }
    size_t he = req.find("\r\n\r\n");
    std::string head = req.substr(0, he);
    std::string body = req.substr(std::min(req.size(), he + 4));
    // istek satırı
    std::string method, path, query;
    {
        size_t sp = head.find(' ');
        size_t sp2 = head.find(' ', sp + 1);
        if (sp != std::string::npos && sp2 != std::string::npos) {
            method = head.substr(0, sp);
            std::string target = head.substr(sp + 1, sp2 - sp - 1);
            size_t qq = target.find('?');
            if (qq != std::string::npos) { path = target.substr(0, qq); query = target.substr(qq + 1); }
            else path = target;
        }
    }
    int status = 200;
    std::string out = route(method, path, body, query, status);
    const char* ctype = path == "/app.js" ? "application/javascript; charset=utf-8"
                      : path == "/style.css" ? "text/css; charset=utf-8"
                      : path == "/favicon.svg" ? "image/svg+xml"
                      : path.rfind("/api/", 0) == 0 ? "application/json; charset=utf-8"
                      : "text/html; charset=utf-8";
    respond(fd, status, ctype, out);
    CLOSESOCK(fd);
}

int HttpServer::start(int basePort, const std::string& bindAddr) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return -1;
#endif
    int port = -1;
    for (int p = basePort; p < basePort + 50; ++p) {
        SOCKET fd = socket(AF_INET, SOCK_STREAM, 0);
        if (fd == INVALID_SOCKET) return -1;
        int one = 1;
        setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, (const char*)&one, sizeof one);
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons((u_short)p);
        addr.sin_addr.s_addr = inet_addr(bindAddr.c_str());
        if (bind(fd, (sockaddr*)&addr, sizeof addr) == 0 && listen(fd, 64) == 0) {
            listenFd_ = (int)fd;
            port = p;
            break;
        }
        CLOSESOCK(fd);
    }
    if (port < 0) return -1;
    printf("[THANOS] WebGUI: http://127.0.0.1:%d/  (port %d)\n", port, port);
    fflush(stdout);
    // kabul döngüsü (ayrı kanal — start() döner)
    std::thread([this] {
        while (true) {
            sockaddr_in cli{};
            socklen_t cl = sizeof cli;
            SOCKET c = accept(listenFd_, (sockaddr*)&cli, &cl);
            if (c == INVALID_SOCKET) break;
            int one = 1;
            setsockopt(c, IPPROTO_TCP, TCP_NODELAY, (const char*)&one, sizeof one);
            std::thread(&HttpServer::handleClient, this, (int)c).detach();
        }
    }).detach();
    return port;
}

} // namespace thanos
