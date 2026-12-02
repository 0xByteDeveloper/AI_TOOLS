// hola_vpn.cpp — Hola VPN ucretsiz proxy istemcisi (C++ portu) v1.0.0
// Python hola_vpn.py: init/countries/check/curl/serve. Arka plan API'si
// (background_init + zgettunnels), zagent tuzelleri (HTTPS CONNECT proxy),
// oturum onbellegi (hola_session.json), --bootstrap auto|none|opera|http(s)://|socks5://.
// NOT: Python'daki curl_cffi TLS taklidi C++ portunda libcurl TLS'idir.
#include "vpn_common.hpp"
#include <openssl/ssl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <map>
#include <thread>

using namespace jt;

static const char* VERSION = "1.0.0";
static const char* SESSION_FILE = "hola_session.json";
static const char* CCGI_HOST = "client.hola.org";
static const char* STORE_ID = "gkojfkhlekighikafcpjkiklfbnlmeio";
static const char* DEFAULT_EXTVER = "1.263.77";
static const char* UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                        "(KHTML, like Gecko) Chrome/159.0.0.0 Safari/537.36";
static const int TIMEOUT = 25;

struct HolaError : std::runtime_error { explicit HolaError(const std::string& m) : std::runtime_error(m) {} };
struct HolaBlockedError : HolaError {
    explicit HolaBlockedError(const std::string& m) : HolaError(m) {}
};
struct Zagent407Error : HolaError {
    explicit Zagent407Error(const std::string& m) : HolaError(m) {}
};

static void log2(const std::string& m, bool quiet) { if (!quiet) std::cerr << m << "\n"; }

// ---------- transport: dogrudan ya da proxy (opera dahil) ----------
struct ApiTransport {
    std::string bootstrap;     // auto|none|opera|http://...|socks5://...
    bool quiet = false;
    std::string proxyUrl;      // kullanilan proxy URL (bos = direct)
    std::string label = "direct";

    std::string postApi(const std::string& pathQs, const std::string& body) {
        CURL* c = curl_easy_init();
        std::string out;
        std::string url = std::string("https://") + CCGI_HOST + pathQs;
        curl_easy_setopt(c, CURLOPT_URL, url.c_str());
        curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, TIMEOUT * 1000L);
        curl_easy_setopt(c, CURLOPT_USERAGENT, UA);
        curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "gzip");
        if (!body.empty()) {
            curl_easy_setopt(c, CURLOPT_POSTFIELDS, body.c_str());
            curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, (long)body.size());
        }
        if (!proxyUrl.empty()) {
            curl_easy_setopt(c, CURLOPT_PROXY, proxyUrl.c_str());
            if (startsWith(proxyUrl, "https://")) curl_easy_setopt(c, CURLOPT_PROXYTYPE, (long)CURLPROXY_HTTPS);
        }
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
            ((std::string*)u)->append(p, s * n); return s * n; });
        curl_easy_setopt(c, CURLOPT_WRITEDATA, &out);
        CURLcode rc = curl_easy_perform(c);
        curl_easy_cleanup(c);
        if (rc != CURLE_OK) throw HolaError(std::string("background API: ") + curl_easy_strerror(rc));
        return out;
    }

    void select(const std::string& cand) {
        if (cand == "none" || cand.empty()) { proxyUrl = ""; label = "direct"; return; }
        if (cand == "opera") {
            // opera_creds.json'dan HTTPS proxy URL'si kur (OperaTunnel esdegeri)
            struct stat st;
            if (stat("opera_creds.json", &st) != 0 && stat("../Net_VPN/opera_creds.json", &st) != 0)
                throw HolaError("--bootstrap opera needs opera_creds.json (run: opera_vpn register)");
            std::string data;
            try { data = readFile("opera_creds.json"); } catch (...) { data = readFile("../Net_VPN/opera_creds.json"); }
            auto creds = Json::parse(data);
            std::string user = S(creds->get("proxy_user"));
            std::string pass = S(creds->get("device_password"));
            if (user.empty() || pass.empty())
                throw HolaError("opera_creds.json eksik alan (yeniden register edin)");
            proxyUrl = "https://" + urlEncode(user) + ":" + urlEncode(pass) + "@eu0.sec-tunnel.com:443";
            label = "opera:eu0.sec-tunnel.com";
            return;
        }
        std::string p = contains(cand, "://") ? cand : "http://" + cand;
        proxyUrl = p;
        label = p;
    }

    void probe() { postApi("/client_cgi/vpn_countries.json?browser=chrome", ""); }

    explicit ApiTransport(const std::string& bs, bool q) : bootstrap(bs), quiet(q) {
        std::vector<std::string> candidates;
        if (bs == "none") candidates = {""};
        else if (bs == "opera") candidates = {"opera"};
        else if (!bs.empty() && bs != "auto") candidates = {bs, ""};
        else candidates = {"", "opera"};
        for (auto& cand : candidates) {
            try {
                select(cand);
                probe();
                return;
            } catch (HolaError& e) {
                log2("[bootstrap] " + (cand.empty() ? "direct" : cand) + " failed: " +
                     std::string(e.what()).substr(0, 140), quiet);
                proxyUrl.clear();
            }
        }
        throw HolaError(std::string("no working transport to ") + CCGI_HOST);
    }
};

// ---------- uzanti surumu ----------
static std::string getExtver(bool quiet) {
    try {
        std::string url = std::string("https://clients2.google.com/service/update2/crx?prodversion=113.0&acceptformat=crx2,crx3&x=") +
                          urlEncode("id=" + std::string(STORE_ID) + "&uc=");
        CURL* c = curl_easy_init();
        std::string xml;
        curl_easy_setopt(c, CURLOPT_URL, url.c_str());
        curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, 15000L);
        curl_easy_setopt(c, CURLOPT_USERAGENT, UA);
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
            ((std::string*)u)->append(p, s * n); return s * n; });
        curl_easy_setopt(c, CURLOPT_WRITEDATA, &xml);
        curl_easy_perform(c);
        curl_easy_cleanup(c);
        size_t p = xml.find("status=\"ok\" version=\"");
        if (p != std::string::npos) {
            size_t st = p + 21;
            size_t en = xml.find('"', st);
            if (en > st) return xml.substr(st, en - st);
        }
    } catch (...) {}
    log2("[extver] auto-detect failed; using default", quiet);
    return DEFAULT_EXTVER;
}

static void checkBlocked(const Json& j) {
    const Json* b = j.get("blocked");
    if (b && b->truthy()) {
        std::string kind = (j.get("permanent") && j.get("permanent")->truthy()) ? "PERMANENT" : "temporary";
        throw HolaBlockedError("client.hola.org says blocked:true (" + kind +
                               " ban) — your exit IP/ASN is banned at the API level. "
                               "Use --bootstrap opera or --bootstrap http://user:pass@host:port");
    }
}

// ---------- oturum ----------
static jt::JsonPtr loadSession() {
    struct stat st;
    if (stat(SESSION_FILE, &st) == 0) {
        try { return Json::parse(readFile(SESSION_FILE)); } catch (...) { return nullptr; }
    }
    return nullptr;
}
static void saveSession(const Json& s) {
    writeFile(SESSION_FILE, Json::dumpsPretty(s, 2));
    chmod(SESSION_FILE, 0600);
}

static void bgInit(ApiTransport& tr, const std::string& extver, bool quiet,
                   std::string& uuid, std::string& key, std::string& country) {
    uuid = vpn::randHex(16);
    std::string body = "login=1&ver=" + urlEncode(extver);
    auto raw = tr.postApi("/client_cgi/background_init?uuid=" + uuid, body);
    auto j = Json::parse(raw);
    checkBlocked(*j);
    if (!j->get("key")) throw HolaError("background_init unexpected reply: " + raw.substr(0, 200));
    key = S(j->get("key"));
    country = S(j->get("country"), "?");
    log2("[bg_init] OK key=" + key + " exit-country=" + country, quiet);
}

static jt::JsonPtr zgettunnels(ApiTransport& tr, const std::string& uuid, const std::string& key,
                               const std::string& extver, const std::string& cc, bool quiet) {
    char pingId[32];
    std::snprintf(pingId, sizeof pingId, "0.%09d", rand() % 1000000000);
    std::string qs = "country=" + urlEncode(cc) + "&limit=3&ping_id=" + std::string(pingId) +
                     "&ext_ver=" + urlEncode(extver) + "&browser=chrome&product=cws" +
                     "&uuid=" + uuid + "&session_key=" + urlEncode(key) + "&is_premium=0";
    auto raw = tr.postApi("/client_cgi/zgettunnels?" + qs, "");
    auto t = Json::parse(raw);
    checkBlocked(*t);
    if (!Jp(t.get(), "ip_list")) throw HolaError("zgettunnels: no ip_list: " + raw.substr(0, 200));
    log2("[zgettunnels] " + cc + ": " + std::to_string(t->get("ip_list")->obj.size()) +
         " zagents, agent_key=" + S(t->get("agent_key")).substr(0, 10) + "...", quiet);
    return t;
}

static jt::JsonPtr ensureSession(ApiTransport& tr, const std::string& extver, const std::string& cc,
                                  bool quiet, bool fresh = false) {
    auto sess = fresh ? nullptr : loadSession();
    if (sess && Jp(sess.get(), "tunnels", cc.c_str())) {
        sess->set("extver", extver);
        return sess;
    }
    if (!sess) {
        std::string uuid, key, country;
        try {
            bgInit(tr, extver, quiet, uuid, key, country);
        } catch (HolaBlockedError&) {
            // dogrudan eskalasyon: opera proxy'sine gec
            tr.select("opera");
            tr.probe();
            bgInit(tr, extver, quiet, uuid, key, country);
        }
        sess = Json::mkObj();
        sess->set("uuid", uuid);
        sess->set("key", key);
        sess->set("created", (long long)time(nullptr));
        sess->set("extver", extver);
        sess->set("tunnels", Json::mkObj());
    }
    auto t = zgettunnels(tr, S(sess->get("uuid")), S(sess->get("key")), extver, cc, quiet);
    sess->get("tunnels")->set(cc, std::move(t));
    sess->set("login", "user-uuid-" + S(sess->get("uuid")) + "-is_prem-0");
    sess->set("password", S(sess->get("tunnels")->get(cc)->get("agent_key")));
    saveSession(*sess);
    return sess;
}

struct Zagent { std::string host, ip; long port = 0; };

static Zagent pickZagent(const Json& tunnels, const std::string& portField) {
    const Json* ipList = tunnels.get("ip_list");
    if (!ipList || !ipList->isObj() || ipList->obj.empty())
        throw HolaError("no zagents in tunnels");
    auto& kv = ipList->obj[0];
    Zagent z;
    z.host = kv.first;
    z.ip = S(kv.second.get());
    const Json* ports = tunnels.get("port");
    std::string pf = portField;
    if (ports && ports->isObj()) {
        const Json* p = ports->get(pf);
        if ((!p || !p->isNum()) && ports->get("trial")) { p = ports->get("trial"); pf = "trial"; }
        if ((!p || !p->isNum()) && ports->get("direct")) { p = ports->get("direct"); pf = "direct"; }
        if (p && p->isNum()) z.port = p->asInt();
    }
    if (!z.port) throw HolaError("no usable port in zgettunnels port map");
    return z;
}

// ---------- zagent uzerinden URL cek (libcurl, HTTPS CONNECT proxy) ----------
static std::pair<long, std::string> holaFetch(const std::string& url, const Zagent& z,
                                              const std::string& login, const std::string& password,
                                              bool insecure) {
    CURL* c = curl_easy_init();
    std::string out;
    std::string purl = "https://" + urlEncode(login) + ":" + urlEncode(password) + "@" + z.ip + ":" + std::to_string(z.port);
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, 30000L);
    curl_easy_setopt(c, CURLOPT_USERAGENT, UA);
    curl_easy_setopt(c, CURLOPT_PROXY, purl.c_str());
    curl_easy_setopt(c, CURLOPT_PROXYTYPE, (long)CURLPROXY_HTTPS);
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "identity");
    if (insecure) { curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 0L); curl_easy_setopt(c, CURLOPT_PROXY_SSL_VERIFYPEER, 0L); }
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
        ((std::string*)u)->append(p, s * n); return s * n; });
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &out);
    CURLcode rc = curl_easy_perform(c);
    long code = 0;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
    curl_easy_cleanup(c);
    if (rc != CURLE_OK) {
        if (rc == CURLE_PROXY) throw Zagent407Error(std::string("zagent 407/izin: ") + curl_easy_strerror(rc));
        throw HolaError(std::string("tunel hatasi: ") + curl_easy_strerror(rc));
    }
    return {code, std::move(out)};
}

// ---------- IP bilgisi ----------
struct IpInfo { std::string ip, cc, country, city, org; bool ok = false; };

static IpInfo fetchIp(const std::string& url, const Zagent* z, const std::string* login,
                      const std::string* password, bool insecure) {
    IpInfo out;
    try {
        std::string body;
        if (z) {
            body = holaFetch(url, *z, *login, *password, insecure).second;
        } else {
            CURL* c = curl_easy_init();
            curl_easy_setopt(c, CURLOPT_URL, url.c_str());
            curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
            curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, 12000L);
            curl_easy_setopt(c, CURLOPT_USERAGENT, UA);
            curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "gzip");
            curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
                ((std::string*)u)->append(p, s * n); return s * n; });
            curl_easy_setopt(c, CURLOPT_WRITEDATA, &body);
            curl_easy_perform(c);
            curl_easy_cleanup(c);
        }
        auto j = Json::parse(body);
        out.ip = S(j->get("ip"));
        if (out.ip.empty()) out.ip = S(j->get("query"));
        out.country = S(j->get("country"));
        if (out.country.empty()) out.country = S(j->get("country_name"));
        out.cc = S(j->get("countryCode"));
        if (out.cc.empty()) out.cc = S(j->get("country_code"));
        if (out.cc.empty() && !out.country.empty()) out.cc = toUpper(out.country.substr(0, 2));
        out.city = S(j->get("city"));
        out.org = S(j->get("org"));
        if (out.org.empty()) out.org = S(j->get("isp"));
        out.ok = !out.ip.empty();
    } catch (...) {}
    return out;
}

// ---------- yerel serve: CONNECT tuzelini OpenSSL ile ----------
static SSL* zagentTlsConnect(const Zagent& z, bool insecure) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in sa;
    std::memset(&sa, 0, sizeof sa);
    sa.sin_family = AF_INET;
    sa.sin_port = htons((uint16_t)z.port);
    if (inet_pton(AF_INET, z.ip.c_str(), &sa.sin_addr) != 1)
        throw HolaError("zagent IP gecersiz: " + z.ip);
    struct timeval tv{TIMEOUT, 0};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
    if (connect(fd, (struct sockaddr*)&sa, sizeof sa) != 0)
        throw HolaError("zagent baglanamadi: " + z.ip);
    SSL_CTX* ctx = SSL_CTX_new(TLS_client_method());
    if (insecure) SSL_CTX_set_verify(ctx, SSL_VERIFY_NONE, nullptr);
    SSL* tls = SSL_new(ctx);
    SSL_set_fd(tls, fd);
    if (SSL_connect(tls) != 1) throw HolaError("zagent TLS el sikismasi basarisiz");
    return tls;
}

static void serveForever(ApiTransport& tr, const std::string& extver, const std::string& cc,
                         const std::string& bind, const std::string& portField, bool insecure, bool quiet) {
    auto sess = ensureSession(tr, extver, cc, quiet);
    Zagent z = pickZagent(*sess->get("tunnels")->get(cc), portField);
    std::string host = "127.0.0.1";
    std::string port = "18086";
    {
        size_t p = bind.rfind(':');
        if (p != std::string::npos) { host = bind.substr(0, p); port = bind.substr(p + 1); }
    }
    signal(SIGPIPE, SIG_IGN);
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    int one = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in sa;
    std::memset(&sa, 0, sizeof sa);
    sa.sin_family = AF_INET;
    sa.sin_port = htons((uint16_t)atoi(port.c_str()));
    sa.sin_addr.s_addr = inet_addr(host.c_str());
    if (::bind(srv, (struct sockaddr*)&sa, sizeof sa) != 0 || listen(srv, 64) != 0)
        throw HolaError("yerel port acilamadi: " + bind);
    std::cerr << "[serve] listening on http://" << host << ":" << port
              << " (Hola exit: " << z.host << " " << z.ip << ":" << z.port << ", cc=" << cc << ")\n";
    std::cerr << "[serve] use: curl -x http://" << host << ":" << port << " https://ipinfo.io/json\n";
    while (true) {
        int client = accept(srv, nullptr, nullptr);
        if (client < 0) continue;
        auto sessCopy = sess->clone();
        std::thread([client, z, sess = std::move(sessCopy), insecure]() {
            std::string data;
            char buf[65536];
            struct timeval tv{60, 0};
            setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
            while (data.find("\r\n") == std::string::npos) {
                int k = recv(client, buf, sizeof buf, 0);
                if (k <= 0) { close(client); return; }
                data.append(buf, k);
            }
            std::string line = data.substr(0, data.find("\r\n"));
            size_t sp1 = line.find(' ');
            size_t sp2 = line.find(' ', sp1 + 1);
            if (sp1 == std::string::npos || sp2 == std::string::npos) {
                send(client, "HTTP/1.1 400 Bad Request\r\n\r\n", 28, 0);
                close(client);
                return;
            }
            std::string method = toUpper(line.substr(0, sp1));
            std::string target = line.substr(sp1 + 1, sp2 - sp1 - 1);
            std::string login = S(sess->get("login"));
            std::string password = S(sess->get("password"));
            try {
                SSL* tls = zagentTlsConnect(z, insecure);
                std::string auth = "basic " + b64encode(login + ":" + password);
                if (method == "CONNECT") {
                    std::string host2 = target.substr(0, target.rfind(':'));
                    std::string req = "CONNECT " + target + " HTTP/1.1\r\nHost: " + host2 +
                                      "\r\nProxy-Authorization: " + auth + "\r\n\r\n";
                    SSL_write(tls, req.data(), (int)req.size());
                    std::string rbuf;
                    char b2[4096];
                    while (rbuf.find("\r\n\r\n") == std::string::npos) {
                        int k = SSL_read(tls, b2, sizeof b2);
                        if (k <= 0) throw HolaError("zagent closed during CONNECT");
                        rbuf.append(b2, k);
                    }
                    if (rbuf.find(" 200 ") == std::string::npos)
                        throw HolaError("zagent CONNECT rejected: " + rbuf.substr(0, rbuf.find("\r\n")));
                    send(client, "HTTP/1.1 200 Connection established\r\n\r\n", 36, 0);
                    // ikili tasima
                    while (true) {
                        fd_set rf;
                        FD_ZERO(&rf);
                        FD_SET(client, &rf);
                        struct timeval tv2{90, 0};
                        if (select(client + 1, &rf, nullptr, nullptr, &tv2) <= 0) break;
                        int k = recv(client, b2, sizeof b2, 0);
                        if (k <= 0) break;
                        if (SSL_write(tls, b2, k) <= 0) break;
                        int m = SSL_read(tls, b2, sizeof b2);
                        if (m > 0 && send(client, b2, m, 0) <= 0) break;
                    }
                    close(client);
                    return;
                }
                // duz HTTP istegi tuzelden gecir
                std::string host2 = target.substr(0, target.find('/'));
                std::string req = method + " " + target + " HTTP/1.1\r\nHost: " + host2 +
                                  "\r\nProxy-Authorization: " + auth +
                                  "\r\nUser-Agent: " + UA + "\r\nAccept: */*\r\n"
                                  "Accept-Encoding: identity\r\nConnection: close\r\n\r\n";
                SSL_write(tls, req.data(), (int)req.size());
                std::string resp;
                char b3[65536];
                int k;
                while ((k = SSL_read(tls, b3, sizeof b3)) > 0) resp.append(b3, k);
                if (!resp.empty()) send(client, resp.data(), (int)resp.size(), 0);
                close(client);
            } catch (std::exception& e) {
                std::string msg = "HTTP/1.1 502 Bad Gateway (hola: " + std::string(e.what()) + ")\r\n\r\n";
                if (msg.size() > 300) msg = msg.substr(0, 300);
                send(client, msg.data(), (int)msg.size(), 0);
                close(client);
            }
        }).detach();
    }
}

int main(int argc, char** argv) {
    jt::Json::parse("{}");  // curl_global_init vpn_common uzerinden yapilir
    if (argc < 2) {
        std::cerr << "usage: hola_vpn [-b BOOTSTRAP] [--ext-ver V] [--port-field trial] [--insecure] [--quiet] "
                     "{init|countries|check|curl URL|serve}\n";
        return 1;
    }
    std::string bootstrap = "auto", extVer, portField = "trial", bind = "127.0.0.1:18086", cc = "us";
    bool insecure = false, quiet = false, jsonOut = false;
    double pace = 8.0;
    std::string cmd, url;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        auto next = [&](const char* name) -> std::string {
            if (i + 1 >= argc) { std::cerr << "HATA: " << name << " deger istiyor\n"; exit(1); }
            return argv[++i];
        };
        if (a == "-b" || a == "--bootstrap") bootstrap = next("--bootstrap");
        else if (a == "--ext-ver") extVer = next("--ext-ver");
        else if (a == "--port-field") portField = next("--port-field");
        else if (a == "--insecure") insecure = true;
        else if (a == "--quiet") quiet = true;
        else if (a == "--json") jsonOut = true;
        else if (a == "--cc") cc = next("--cc");
        else if (a == "--pace") pace = atof(next("--pace").c_str());
        else if (a == "--bind") bind = next("--bind");
        else if (a == "init" || a == "countries" || a == "check" || a == "curl" || a == "serve") cmd = a;
        else if (cmd == "curl" && url.empty()) url = a;
    }
    if (cmd.empty()) { std::cerr << "HATA: komut ver\n"; return 1; }
    try {
        if (extVer.empty()) extVer = getExtver(quiet);
        ApiTransport tr(bootstrap, quiet);
        log2("[transport] " + tr.label, quiet);
        if (cmd == "countries") {
            auto raw = tr.postApi("/client_cgi/vpn_countries.json?browser=chrome", "");
            auto countries = Json::parse(raw);
            std::string joined;
            if (countries->isArr())
                for (auto& cV : countries->arr) { if (!joined.empty()) joined += ", "; joined += cV->asStr(); }
            std::cout << countries->size() << " countries: " << joined << "\n";
            return 0;
        }
        if (cmd == "init") {
            auto sess = ensureSession(tr, extVer, cc, quiet, true);
            auto t = sess->get("tunnels")->get(cc);
            Zagent z = pickZagent(*t, portField);
            std::cout << "uuid        : " << S(sess->get("uuid")) << "\n";
            std::cout << "login       : " << S(sess->get("login")) << "\n";
            std::cout << "password    : " << S(sess->get("password")) << "\n";
            std::cout << "zagents     :\n";
            if (t->get("ip_list") && t->get("ip_list")->isObj())
                for (auto& [h, ip] : t->get("ip_list")->obj)
                    std::cout << "  " << std::left << std::setw(28) << h << " " << std::setw(16) << ip->asStr()
                              << " vendor=" << S(Jp(t, "vendor", h.c_str()), "?") << "\n";
            std::cout << "ports       : " << (t->get("port") ? t->get("port")->dumps() : "{}") << "\n";
            std::cout << "chosen      : " << z.host << " " << z.ip << ":" << z.port
                      << " (field=" << portField << ")\n";
            std::cout << "session file: " << SESSION_FILE << "\n";
            if (jsonOut) std::cout << Json::dumpsPretty(*sess, 2) << "\n";
            return 0;
        }
        if (cmd == "curl") {
            if (url.empty()) { std::cerr << "HATA: URL ver\n"; return 1; }
            auto sess = ensureSession(tr, extVer, cc, quiet);
            Zagent z = pickZagent(*sess->get("tunnels")->get(cc), portField);
            try {
                auto [code, body] = holaFetch(url, z, S(sess->get("login")), S(sess->get("password")), insecure);
                fwrite(body.data(), 1, body.size(), stdout);
                fputc('\n', stdout);
                log2("\n[curl] HTTP " + std::to_string(code) + " via " + z.host + " (cc=" + cc + ")", quiet);
                return code == 200 ? 0 : 1;
            } catch (Zagent407Error&) {
                log2("[407] refreshing session (uuid reputation/rotation) ...", quiet);
                sess = ensureSession(tr, extVer, cc, quiet, true);
                z = pickZagent(*sess->get("tunnels")->get(cc), portField);
                auto [code, body] = holaFetch(url, z, S(sess->get("login")), S(sess->get("password")), insecure);
                fwrite(body.data(), 1, body.size(), stdout);
                fputc('\n', stdout);
                log2("\n[curl] HTTP " + std::to_string(code) + " via " + z.host + " (cc=" + cc + ")", quiet);
                return code == 200 ? 0 : 1;
            }
        }
        if (cmd == "check") {
            std::vector<std::string> ccs;
            for (auto& c : split(cc, ',')) { std::string t = trim(toLower(c)); if (!t.empty()) ccs.push_back(t); }
            if (ccs.empty()) { std::cerr << "ERROR: --cc needs at least one country code\n"; return 1; }
            IpInfo base = fetchIp("https://ipinfo.io/json", nullptr, nullptr, nullptr, false);
            std::cout << "\nBASELINE (no VPN, direct): ip=" << base.ip << " country=" << base.cc
                      << " city=" << base.city << " org=" << base.org << "\n\n";
            std::cout << std::left << std::setw(4) << "cc" << " " << std::setw(22) << "zagent"
                      << " " << std::setw(16) << "exit IP" << " " << std::setw(22) << "country"
                      << " " << std::setw(14) << "city" << " expected  verdict\n";
            std::cout << std::string(100, '-') << "\n";
            int matched = 0;
            for (size_t i = 0; i < ccs.size(); i++) {
                if (i) sleepSec(pace);
                try {
                    auto sess = ensureSession(tr, extVer, ccs[i], quiet);
                    Zagent z = pickZagent(*sess->get("tunnels")->get(ccs[i]), portField);
                    std::string lg = S(sess->get("login")), pw = S(sess->get("password"));
                    IpInfo e = fetchIp("https://ipinfo.io/json", &z, &lg, &pw, insecure);
                    std::string got = e.cc.empty() ? "??" : toUpper(e.cc);
                    std::string expected = toUpper(ccs[i]);
                    bool ok = got == expected || (expected == "GB" && (got == "UK" || got == "GB"));
                    if (ok) matched++;
                    std::cout << std::left << std::setw(4) << ccs[i] << " " << std::setw(22) << z.host
                              << " " << std::setw(16) << e.ip << " " << std::setw(22) << e.country.substr(0, 22)
                              << " " << std::setw(14) << e.city.substr(0, 14) << " " << std::setw(8) << expected
                              << "  " << (ok ? "MATCH" : "MISMATCH") << "\n";
                } catch (std::exception& e) {
                    std::cout << std::left << std::setw(4) << ccs[i] << " " << std::setw(22) << "ERROR"
                              << " " << std::string(e.what()).substr(0, 70) << "\n";
                }
            }
            std::cout << std::string(100, '-') << "\n";
            std::cout << "RESULT: " << matched << "/" << ccs.size() << " countries verified "
                         "(exit IP country == requested country)\n";
            return matched == (int)ccs.size() ? 0 : (matched ? 0 : 1);
        }
        if (cmd == "serve") {
            serveForever(tr, extVer, cc, bind, portField, insecure, quiet);
            return 0;
        }
        std::cerr << "HATA: bilinmeyen komut\n";
        return 1;
    } catch (HolaError& e) {
        std::cerr << "ERROR: " << e.what() << "\n";
        return 1;
    } catch (std::exception& e) {
        std::cerr << "ERROR: " << e.what() << "\n";
        return 1;
    }
}
