// opera_vpn.cpp — Opera VPN (SurfEasy) ucretsiz proxy istemcisi (C++ portu) v1.0.0
// Python opera_vpn.py: register/geos/discover/check/curl/serve. Digest auth'li
// v4 API (libcurl CURLAUTH_DIGEST ile), CONNECT tuzeli + ic TLS (OpenSSL),
// yerel HTTP proxy sunucusu (serve).
#include "vpn_common.hpp"
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <map>
#include <thread>

using namespace jt;

static const char* VERSION = "1.0.0";
static const char* API_BASE = "https://api2.sec-tunnel.com/v4";
static const char* API_USER = "se0316";
static const char* API_PASS = "SILrMEPBmJuhomxWkfm3JalqHX2Eheg1YhlEZiMh8II";
static const char* CLIENT_TYPE = "se0316";
static const char* CLIENT_VERSION = "Stable 114.0.5282.21";
static const char* DEVICE_NAME = "Opera-Browser-Client";
static const char* OPERA_UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                              "(KHTML, like Gecko) Chrome/128.0.0.0 Safari/537.36 OPR/114.0.0.0";
static const char* PROXY_SUFFIX = "sec-tunnel.com";
static const int TIMEOUT = 25;
static const char* CREDS_FILE = "opera_creds.json";

struct OperaVPN {
    std::string proxy;      // bootstrap proxy
    bool insecure = false;
    jt::JsonPtr creds;
    std::string geoCc;
    std::map<std::string, Json> srvCache;

    // ---- API (digest auth) ----
    jt::JsonPtr post(const std::string& endpoint, const std::vector<std::pair<std::string, std::string>>& data) {
        CURL* c = curl_easy_init();
        std::string body, rbuf;
        bool first = true;
        for (auto& [k, v] : data) {
            if (!first) body += "&";
            first = false;
            body += k + "=" + urlEncode(v);
        }
        curl_easy_setopt(c, CURLOPT_URL, (std::string(API_BASE) + "/" + endpoint).c_str());
        curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, TIMEOUT * 1000L);
        curl_easy_setopt(c, CURLOPT_USERAGENT, OPERA_UA);
        curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "gzip");
        curl_easy_setopt(c, CURLOPT_HTTPAUTH, (long)CURLAUTH_DIGEST);
        curl_easy_setopt(c, CURLOPT_USERNAME, API_USER);
        curl_easy_setopt(c, CURLOPT_PASSWORD, API_PASS);
        curl_easy_setopt(c, CURLOPT_POSTFIELDS, body.c_str());
        struct curl_slist* h = nullptr;
        h = curl_slist_append(h, "SE-Client-Version: Stable 114.0.5282.21");
        h = curl_slist_append(h, "SE-Operating-System: Windows");
        h = curl_slist_append(h, "Accept: application/json");
        curl_easy_setopt(c, CURLOPT_HTTPHEADER, h);
        if (!proxy.empty()) curl_easy_setopt(c, CURLOPT_PROXY, proxy.c_str());
        if (insecure) curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
            ((std::string*)u)->append(p, s * n); return s * n; });
        curl_easy_setopt(c, CURLOPT_WRITEDATA, &rbuf);
        CURLcode rc = curl_easy_perform(c);
        long code = 0;
        curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
        curl_slist_free_all(h);
        curl_easy_cleanup(c);
        if (rc != CURLE_OK || code != 200)
            throw std::runtime_error(endpoint + ": HTTP " + std::to_string(code) + " — " + rbuf.substr(0, 300));
        jt::JsonPtr j;
        try { j = Json::parse(rbuf); }
        catch (...) { throw std::runtime_error(endpoint + ": non-JSON reply: " + rbuf.substr(0, 300)); }
        const Json* rcj = j->get("return_code");
        if (rcj && rcj->isObj() && !rcj->obj.empty()) {
            std::string code2 = rcj->obj[0].first;
            if (code2 != "0")
                throw std::runtime_error(endpoint + ": API error " + code2 + " = " + rcj->obj[0].second->asStr());
        }
        return j;
    }

    static std::string sha1Upper(const std::string& s) {
        unsigned char md[20];
        SHA1((const unsigned char*)s.data(), s.size(), md);
        std::string hex;
        static const char* H = "0123456789ABCDEF";
        for (auto b : md) { hex += H[b >> 4]; hex += H[b & 15]; }
        return hex;
    }
    static std::string randHex(int bytes) {
        unsigned char buf[64];
        RAND_bytes(buf, bytes);
        std::string hex;
        static const char* H = "0123456789abcdef";
        for (int i = 0; i < bytes; i++) { hex += H[buf[i] >> 4]; hex += H[buf[i] & 15]; }
        return hex;
    }

    void saveCreds() {
        writeFile(CREDS_FILE, Json::dumpsPretty(*creds, 2));
        chmod(CREDS_FILE, 0600);
    }
    Json& loadCreds() {
        if (creds) return *creds;
        struct stat st;
        if (stat(CREDS_FILE, &st) != 0) throw std::runtime_error("no credentials — run 'register' first");
        creds = Json::parse(readFile(CREDS_FILE));
        return *creds;
    }
    void registerClient(bool quiet) {
        std::string localpart = randHex(32);
        std::string email = localpart + "@" + CLIENT_TYPE + ".best.vpn";
        std::string password = sha1Upper(email);
        if (!quiet) std::cerr << "[1/3] register_subscriber (anon e-mail: " << email << ")\n";
        post("register_subscriber", {{"email", email}, {"password", password}});
        std::string deviceHash = toUpper(randHex(20));
        if (!quiet) std::cerr << "[2/3] register_device ...\n";
        auto res = post("register_device", {{"client_type", CLIENT_TYPE},
                                           {"device_hash", deviceHash},
                                           {"device_name", DEVICE_NAME}});
        std::string deviceId = S(Jp(res.get(), "data", "device_id"));
        std::string devicePassword = S(Jp(res.get(), "data", "device_password"));
        if (deviceId.empty() || devicePassword.empty())
            throw std::runtime_error("register_device: unexpected reply: " + res->dumps());
        creds = Json::mkObj();
        creds->set("email", email);
        creds->set("password", password);
        creds->set("device_id", deviceId);
        creds->set("device_password", devicePassword);
        creds->set("proxy_user", sha1Upper(deviceId));
        if (!quiet) std::cerr << "[3/3] OK — device_id=" << deviceId << "\n";
        saveCreds();
        if (!quiet) std::cerr << "saved -> " << CREDS_FILE << "\n";
    }
    void login() {
        static bool done = false;
        if (done) return;
        Json& c = loadCreds();
        post("subscriber_login", {{"login", S(c.get("email"))},
                                  {"password", S(c.get("password"))},
                                  {"client_type", CLIENT_TYPE}});
        done = true;
    }
    std::vector<std::pair<std::string, std::string>> geoList() {
        Json& c = loadCreds();
        login();
        auto res = post("geo_list", {{"device_id", S(c.get("proxy_user"))}});
        std::vector<std::pair<std::string, std::string>> out;
        const Json* geos = Jp(res.get(), "data", "geos");
        if (geos && geos->isArr())
            for (auto& gV : geos->arr)
                out.emplace_back(S(gV->get("country_code"), "?"), S(gV->get("country"), "?"));
        return out;
    }
    std::vector<Json> discover(const std::string& country) {
        Json& c = loadCreds();
        login();
        auto res = post("discover", {{"serial_no", S(c.get("proxy_user"))},
                                     {"requested_geo", "\"" + country + "\",,"}});
        std::vector<Json> ips;
        const Json* arr = Jp(res.get(), "data", "ips");
        if (arr && arr->isArr()) {
            for (auto& eV : arr->arr) {
                const Json* e = eV.get();
                auto o = Json::mkObj();
                o->set("geo", S(Jp(e, "geo", "country_code"), country));
                o->set("ip", S(e->get("ip")));
                long port = 443;
                if (const Json* ports = e->get("ports")) {
                    if (ports->isArr() && !ports->arr.empty()) port = ports->arr[0]->asInt();
                }
                o->set("port", (long long)port);
                o->set("hostname", toLower(o->get("geo")->asStr()) + "0." + PROXY_SUFFIX);
                ips.push_back(std::move(*o));
            }
        }
        if (ips.empty()) throw std::runtime_error("discover: no servers returned for '" + country + "'");
        return ips;
    }
    Json& serverFor(const std::string& geo) {
        auto it = srvCache.find(geo);
        if (it == srvCache.end()) {
            auto v = discover(geo);
            srvCache[geo] = std::move(v[0]);
            return srvCache[geo];
        }
        return it->second;
    }
    std::string proxyUrl(const std::string& ip, long port) {
        Json& c = loadCreds();
        std::string host = ip.empty() ? toLower(geoCc.empty() ? "eu" : geoCc) + "0." + PROXY_SUFFIX : ip;
        return "https://" + urlEncode(S(c.get("proxy_user"))) + ":" + urlEncode(S(c.get("device_password"))) +
               "@" + host + ":" + std::to_string(port);
    }

    // ---- CONNECT tuzeli (OpenSSL) ----
    SSL* connectTunnel(const std::string& ip, long port, const std::string& geo,
                       const std::string& tHost, long tPort, int& outFd) {
        std::string sni = toLower(geo) + "0." + PROXY_SUFFIX;
        int fd = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in sa;
        std::memset(&sa, 0, sizeof sa);
        sa.sin_family = AF_INET;
        sa.sin_port = htons((uint16_t)port);
        if (inet_pton(AF_INET, ip.c_str(), &sa.sin_addr) != 1) {
            struct hostent* he = gethostbyname(ip.c_str());
            if (!he) throw std::runtime_error("proxy host cozulemedi: " + ip);
            std::memcpy(&sa.sin_addr, he->h_addr_list[0], he->h_length);
        }
        struct timeval tv{TIMEOUT, 0};
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
        if (connect(fd, (struct sockaddr*)&sa, sizeof sa) != 0)
            throw std::runtime_error("proxy baglanamadi: " + ip);
        SSL_CTX* ctx = SSL_CTX_new(TLS_client_method());
        if (insecure) { SSL_CTX_set_verify(ctx, SSL_VERIFY_NONE, nullptr); }
        else SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, nullptr);
        SSL* tls = SSL_new(ctx);
        SSL_set_tlsext_host_name(tls, sni.c_str());
        SSL_set_fd(tls, fd);
        if (SSL_connect(tls) != 1) {
            unsigned long e = ERR_get_error();
            throw std::runtime_error("proxy TLS verify failed (" + sni + "): " +
                                     (e ? ERR_error_string(e, nullptr) : "bilinmeyen hata"));
        }
        Json& c = loadCreds();
        std::string b64 = b64encode(S(c.get("proxy_user")) + ":" + S(c.get("device_password")));
        std::string req = "CONNECT " + tHost + ":" + std::to_string(tPort) + " HTTP/1.1\r\n" +
                          "Host: " + tHost + ":" + std::to_string(tPort) + "\r\n" +
                          "Proxy-Authorization: Basic " + b64 + "\r\n\r\n";
        SSL_write(tls, req.data(), (int)req.size());
        std::string buf;
        char chunk[4096];
        while (buf.find("\r\n\r\n") == std::string::npos) {
            int k = SSL_read(tls, chunk, sizeof chunk);
            if (k <= 0) throw std::runtime_error("proxy closed connection during CONNECT");
            buf.append(chunk, k);
        }
        std::string status = buf.substr(0, buf.find("\r\n"));
        if (buf.find(" 200 ") == std::string::npos && buf.find(" 200\r") == std::string::npos)
            throw std::runtime_error("CONNECT rejected: " + status);
        outFd = fd;
        return tls;
    }

    // tuzel uzerinden URL cek (ic TLS dahil)
    std::string throughProxy(const std::string& url, const std::string& ip, long port) {
        // libcurl ile proxy URL'si uzerinden (ayni islev, daha guvenilir): yonlendirme + gzip dahil
        Json& c = loadCreds();
        std::string geo = geoCc.empty() ? "EU" : geoCc;
        Json& srv = serverFor(geo);
        std::string useIp = ip.empty() ? S(srv.get("ip")) : ip;
        long usePort = port ? port : srv.get("port")->asInt();
        std::string purl = "https://" + urlEncode(S(c.get("proxy_user"))) + ":" +
                           urlEncode(S(c.get("device_password"))) + "@" + useIp + ":" + std::to_string(usePort);
        CURL* ch = curl_easy_init();
        std::string out;
        curl_easy_setopt(ch, CURLOPT_URL, url.c_str());
        curl_easy_setopt(ch, CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(ch, CURLOPT_TIMEOUT_MS, 30000L);
        curl_easy_setopt(ch, CURLOPT_USERAGENT, OPERA_UA);
        curl_easy_setopt(ch, CURLOPT_PROXY, purl.c_str());
        curl_easy_setopt(ch, CURLOPT_PROXYTYPE, (long)CURLPROXY_HTTPS);
        curl_easy_setopt(ch, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(ch, CURLOPT_ACCEPT_ENCODING, "identity");
        if (insecure) { curl_easy_setopt(ch, CURLOPT_SSL_VERIFYPEER, 0L); curl_easy_setopt(ch, CURLOPT_PROXY_SSL_VERIFYPEER, 0L); }
        curl_easy_setopt(ch, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
            ((std::string*)u)->append(p, s * n); return s * n; });
        curl_easy_setopt(ch, CURLOPT_WRITEDATA, &out);
        CURLcode rc = curl_easy_perform(ch);
        curl_easy_cleanup(ch);
        if (rc != CURLE_OK)
            throw std::runtime_error(std::string("tunel hatasi: ") + curl_easy_strerror(rc));
        return out;
    }
};

static const char* IP_SITES[][3] = {
    {"ipinfo.io", "https://ipinfo.io/json", "json"},
    {"ip-api.com", "http://ip-api.com/json/?fields=query,country,countryCode,city,isp,org,as,asname,proxy,hosting,mobile", "json"},
    {"ipwho.is", "https://ipwho.is/", "json"},
};

static std::string plainGet(const std::string& url) {
    CURL* c = curl_easy_init();
    std::string out;
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, TIMEOUT * 1000L);
    curl_easy_setopt(c, CURLOPT_USERAGENT, OPERA_UA);
    curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "gzip");
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
        ((std::string*)u)->append(p, s * n); return s * n; });
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &out);
    curl_easy_perform(c);
    curl_easy_cleanup(c);
    return out;
}

static void pipeSock(int a, int b) {
    char buf[65536];
    while (true) {
        fd_set rf;
        FD_ZERO(&rf);
        FD_SET(a, &rf);
        FD_SET(b, &rf);
        struct timeval tv{90, 0};
        int n = select(std::max(a, b) + 1, &rf, nullptr, nullptr, &tv);
        if (n <= 0) break;
        int from = FD_ISSET(a, &rf) ? a : b;
        int to = from == a ? b : a;
        int k = recv(from, buf, sizeof buf, 0);
        if (k <= 0) break;
        if (send(to, buf, k, 0) <= 0) break;
    }
    close(a);
    close(b);
}

static void serveLoop(OperaVPN& ovpn, int port, const std::string& geo, const std::string& bindAddr) {
    Json& srv = ovpn.serverFor(geo);
    std::cerr << "[*] Opera VPN (" << geo << ") upstream: " << S(srv.get("ip")) << ":" << srv.get("port")->asInt() << "\n";
    signal(SIGPIPE, SIG_IGN);
    int server = socket(AF_INET, SOCK_STREAM, 0);
    int one = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in sa;
    std::memset(&sa, 0, sizeof sa);
    sa.sin_family = AF_INET;
    sa.sin_port = htons((uint16_t)port);
    sa.sin_addr.s_addr = inet_addr(bindAddr.c_str());
    if (bind(server, (struct sockaddr*)&sa, sizeof sa) != 0 || listen(server, 16) != 0)
        throw std::runtime_error("yerel port acilamadi: " + bindAddr + ":" + std::to_string(port));
    std::cerr << "[*] Local proxy ready: http://" << bindAddr << ":" << port << "  (CTRL+C to stop)\n";
    while (true) {
        int client = accept(server, nullptr, nullptr);
        if (client < 0) continue;
        std::thread([&, client] {
            std::string req;
            char buf[65536];
            while (req.find("\r\n\r\n") == std::string::npos) {
                int k = recv(client, buf, sizeof buf, 0);
                if (k <= 0) { close(client); return; }
                req.append(buf, k);
            }
            std::string head = req.substr(0, req.find("\r\n\r\n"));
            std::string rest = req.substr(head.size() + 4);
            std::string first = head.substr(0, head.find("\r\n"));
            size_t sp1 = first.find(' ');
            size_t sp2 = first.find(' ', sp1 + 1);
            if (sp1 == std::string::npos || sp2 == std::string::npos) { close(client); return; }
            std::string method = first.substr(0, sp1);
            std::string target = first.substr(sp1 + 1, sp2 - sp1 - 1);
            if (method == "CONNECT") {
                std::string host = target.substr(0, target.rfind(':'));
                long tPort = target.find(':') != std::string::npos ? atol(target.substr(target.rfind(':') + 1).c_str()) : 443;
                int fd = -1;
                SSL* up;
                try { up = ovpn.connectTunnel(S(srv.get("ip")), srv.get("port")->asInt(), geo, host, tPort, fd); }
                catch (std::exception& e) { std::cerr << "[!] " << e.what() << "\n"; close(client); return; }
                send(client, "HTTP/1.1 200 Connection established\r\n\r\n", 36, 0);
                // SSL soketini ham pipe'a cevir: SSL katmani uzerinden tasi (ikili tuzel)
                std::thread([client, up]() {
                    char b2[65536];
                    while (true) {
                        fd_set rf;
                        FD_ZERO(&rf);
                        FD_SET(client, &rf);
                        struct timeval tv{90, 0};
                        if (select(client + 1, &rf, nullptr, nullptr, &tv) <= 0) break;
                        int k = recv(client, b2, sizeof b2, 0);
                        if (k <= 0) break;
                        if (SSL_write(up, b2, k) <= 0) break;
                        int m = SSL_read(up, b2, sizeof b2);
                        if (m > 0) { if (send(client, b2, m, 0) <= 0) break; }
                    }
                    close(client);
                }).detach();
                return;
            }
            close(client);
        }).detach();
    }
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: opera_vpn [--proxy P] [--insecure] {register|geos|discover C|check [C]|curl URL [C]|serve [PORT] [C]}\n";
        return 1;
    }
    std::vector<std::string> rest;
    std::string proxy;
    bool insecure = false;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--proxy" && i + 1 < argc) proxy = argv[++i];
        else if (a == "--insecure") insecure = true;
        else rest.push_back(a);
    }
    if (rest.empty()) { std::cerr << "HATA: komut ver\n"; return 1; }
    std::string cmd = rest[0];
    OperaVPN ovpn;
    ovpn.proxy = proxy;
    ovpn.insecure = insecure;
    try {
        if (cmd == "register") {
            ovpn.registerClient(false);
            Json& c = *ovpn.creds;
            auto o = Json::mkObj();
            o->set("ok", true);
            o->set("proxy_user", S(c.get("proxy_user")));
            o->set("device_password", S(c.get("device_password")));
            o->set("saved", CREDS_FILE);
            std::cout << Json::dumpsPretty(*o, 2) << "\n";
            return 0;
        }
        if (cmd == "geos") {
            for (auto& [cc, name] : ovpn.geoList())
                std::cout << std::left << std::setw(6) << cc << " " << name << "\n";
            return 0;
        }
        if (cmd == "discover" && rest.size() >= 2) {
            ovpn.geoCc = rest[1];
            for (auto& s : ovpn.discover(rest[1]))
                std::cout << S(s.get("ip")) << ":" << s.get("port")->asInt()
                          << "  (" << S(s.get("hostname")) << ", geo=" << S(s.get("geo")) << ")\n";
            return 0;
        }
        if (cmd == "curl" && rest.size() >= 2) {
            auto geos = ovpn.geoList();
            std::string country = rest.size() >= 3 ? rest[2] : (geos.empty() ? "US" : geos[0].first);
            ovpn.geoCc = country;
            Json& srv = ovpn.serverFor(country);
            std::cerr << "[*] Opera VPN proxy: " << S(srv.get("ip")) << ":" << srv.get("port")->asInt()
                      << " (" << country << ")\n";
            std::cout << ovpn.throughProxy(rest[1], "", 0) << "\n";
            return 0;
        }
        if (cmd == "check") {
            std::string country = rest.size() >= 2 ? rest[1] : "";
            auto geos = ovpn.geoList();
            std::vector<std::string> regions;
            if (!country.empty()) regions = {country};
            else if (!geos.empty()) regions = {geos[0].first};
            else regions = {"EU"};
            std::cout << "\n=============== WHAT IS MY IP — KARŞILAŞTIRMA ===============\n";
            std::string base = plainGet("https://ipinfo.io/json");
            std::string baseIp = "?", baseCc = "?", baseOrg = "?";
            try { auto b = Json::parse(base); baseIp = S(b->get("ip")); baseCc = S(b->get("country")); baseOrg = S(b->get("org")); } catch (...) {}
            std::cout << "VPNsiz        : " << baseIp << " (" << baseCc << ", " << baseOrg << ")\n";
            bool okAll = true;
            for (auto& geo : regions) {
                ovpn.geoCc = geo;
                Json& srv = ovpn.serverFor(geo);
                std::string j;
                try { j = ovpn.throughProxy("https://ipinfo.io/json", "", 0); }
                catch (std::exception& e) { std::cout << "Opera " << std::left << std::setw(4) << geo << "      : HATA (" << e.what() << ")\n"; okAll = false; continue; }
                std::string ip = "?", cc = "?", org = "?";
                try { auto d = Json::parse(j); ip = S(d->get("ip")); cc = S(d->get("country")); org = S(d->get("org")); } catch (...) {}
                std::cout << "Opera " << std::left << std::setw(4) << geo << "      : " << ip << " (" << cc << ", " << org << ")"
                          << "  [sunucu " << S(srv.get("ip")) << ":" << srv.get("port")->asInt() << "]\n";
                if (ip == "?" || ip == baseIp) okAll = false;
            }
            std::cout << "SONUÇ         : " << (okAll ? "TÜM BÖLGELERDE IP DEĞİŞTİ ✔" : "BAZI BÖLGELER DEĞİŞMEDİ ✗") << "\n";
            return okAll ? 0 : 1;
        }
        if (cmd == "serve") {
            int port = rest.size() >= 2 ? atoi(rest[1].c_str()) : 18080;
            std::string geo = rest.size() >= 3 ? rest[2] : "EU";
            serveLoop(ovpn, port, geo, "127.0.0.1");
            return 0;
        }
        std::cerr << "HATA: bilinmeyen komut: " << cmd << "\n";
        return 1;
    } catch (std::exception& e) {
        std::cerr << "ERROR: " << e.what() << "\n";
        return 1;
    }
}
