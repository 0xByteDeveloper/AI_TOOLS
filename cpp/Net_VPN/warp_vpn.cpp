// warp_vpn.cpp — Cloudflare WARP istemcisi v1.0.0
// Python warp_vpn.py'nin birebir C++ portu: anonim WARP kaydı (Android
// 1.1.1.1 API'si, X25519 OpenSSL ile), wireproxy konfig üretimi, sha256
// doğrulamalı kurulum, wireproxy alt-süreç tüneli (el sıkışma yoklaması +
// uç nokta rotasyonu), SOCKS5 çıkış-IP doğrulaması, curl alt komutu.
#include "vpn_common.hpp"
#include <sys/utsname.h>
#include <filesystem>
#include <functional>
#include <iostream>

using namespace jt;

static const char* VERSION = "1.0.0";
static std::string HERE = vpn::here();
static std::string SESSION_FILE = vpn::joinPath(HERE, "warp_session.json");
static std::string TMPDIR_S = []() { const char* t = getenv("TMPDIR"); return t ? t : "/tmp"; }();

// --- Cloudflare WARP kayıt API'si (Android uygulamasının kullandığı) ---
static const char* API_BASE = "https://api.cloudflareclient.com";
static const char* API_VER = "v0a5641";

// --- wireproxy dağıtımı ---
static const char* WIREPROXY_TAG = "v1.1.3";
static const char* WIREPROXY_REL = "https://github.com/pufferffish/wireproxy/releases/download";

// Anycast uç noktaları
static const char* ENDPOINTS[] = {
    "engage.cloudflareclient.com:2408",
    "162.159.192.1:2408",
    "engage.cloudflareclient.com:500",
    "engage.cloudflareclient.com:4500",
};

static void die(const std::string& msg, int code = 1) {
    std::cerr << "ERROR: " << msg << "\n";
    exit(code);
}
static std::string jdump(const Json& j) { return Json::dumpsPretty(j, 2); }

// ----------------------------------------------------------------------------
// X25519 (RFC 7748) — Python saf-python Montgomery merdiveninin yerine
// OpenSSL EVP_PKEY (libssl-dev). RFC 7748 bölüm 5.2 test vektörleri korunur.
// ----------------------------------------------------------------------------
static bool x25519(const unsigned char scalar[32], const unsigned char u[32],
                  unsigned char out[32], std::string& err) {
    bool ok = false;
    EVP_PKEY* sk = EVP_PKEY_new_raw_private_key(EVP_PKEY_X25519, nullptr, scalar, 32);
    EVP_PKEY* pk = EVP_PKEY_new_raw_public_key(EVP_PKEY_X25519, nullptr, u, 32);
    EVP_PKEY_CTX* ctx = nullptr;
    if (!sk || !pk) { err = "EVP_PKEY_new_raw_* basarisiz"; goto out; }
    ctx = EVP_PKEY_CTX_new(sk, nullptr);
    if (!ctx || EVP_PKEY_derive_init(ctx) <= 0 || EVP_PKEY_derive_set_peer(ctx, pk) <= 0) {
        err = "EVP_PKEY_derive hazirlanamadi";
        goto out;
    }
    {
        size_t len = 32;
        if (EVP_PKEY_derive(ctx, out, &len) <= 0 || len != 32) { err = "EVP_PKEY_derive basarisiz"; goto out; }
        ok = true;
    }
out:
    if (ctx) EVP_PKEY_CTX_free(ctx);
    if (sk) EVP_PKEY_free(sk);
    if (pk) EVP_PKEY_free(pk);
    return ok;
}

static void x25519Keypair(std::string& privB64, std::string& pubB64) {
    unsigned char priv[32], pub[32], base[32];
    memset(base, 0, 32);
    base[0] = 9;  // u = 9 üreteç noktası
    if (RAND_bytes(priv, 32) != 1) die("RAND_bytes basarisiz");
    std::string err;
    if (!x25519(priv, base, pub, err)) die("X25519 keygen basarisiz: " + err);
    privB64 = jt::b64encode(std::string((char*)priv, 32));
    pubB64 = jt::b64encode(std::string((char*)pub, 32));
}

static void x25519Selftest() {
    // RFC 7748 bölüm 5.2 test vektörleri (Python _x25519_selftest karsiligi)
    auto hex2bin = [](const std::string& hex) {
        std::string out;
        for (size_t i = 0; i + 1 < hex.size(); i += 2) {
            auto hv = [](char c) { return c <= '9' ? c - '0' : (c | 32) - 'a' + 10; };
            out += (char)((hv(hex[i]) << 4) | hv(hex[i + 1]));
        }
        return out;
    };
    struct Vec { const char* k, *u, *want; };
    Vec vecs[] = {
        { "a546e36bf0527c9d3b16154b82465edd62144c0ac1fc5a18506a2244ba449ac4",
          "e6db6867583030db3594c1a424b15f7c726624ec26b3353b10a903a6d0ab1c4c",
          "c3da55379de9c6908e94ea4df28d084f32eccf03491c71f754b4075577a28552" },
        { "4b66e9d4d1b4673c5ad22691957d6af5c11b6421e0ea01d42ca4169e7918ba0d",
          "e5210f12786811d3f4b7959d0538ae2c31dbe7106fc03c3efc4cd549c715a493",
          "95cbde9476e8907d7aade45cb4b873f88b595a68799fa152e6f8f7647aac7957" },
    };
    for (auto& v : vecs) {
        std::string kb = hex2bin(v.k), ub = hex2bin(v.u), want = hex2bin(v.want);
        unsigned char out[32];
        std::string err;
        if (!x25519((const unsigned char*)kb.data(), (const unsigned char*)ub.data(), out, err) ||
            memcmp(out, want.data(), 32) != 0)
            die("X25519 self-test FAILED (RFC 7748 vectors) — aborting");
    }
}

// ----------------------------------------------------------------------------
// WARP kayıt API'si
// ----------------------------------------------------------------------------
static std::pair<long, jt::JsonPtr> apiRequest(const std::string& method, const std::string& path,
                                               const std::string& bodyJson, const std::string& token,
                                               double timeoutSec = 25) {
    vpn::HttpRequest rq;
    rq.method = method;
    rq.ua = "1.1.1.1/6.38.9-5641 (Android 16.0.0)";
    rq.timeoutSec = timeoutSec;
    rq.headers = { "CF-Client-Version: a-6.38.9-5641", "Connection: Keep-Alive" };
    if (!bodyJson.empty()) {
        rq.hasBody = true;
        rq.body = bodyJson;
        rq.headers.push_back("Content-Type: application/json; charset=UTF-8");
    }
    if (!token.empty()) rq.headers.push_back("Authorization: Bearer " + token);
    vpn::HttpReply r;
    try {
        r = vpn::httpFetch(std::string(API_BASE) + "/" + API_VER + path, rq);
    } catch (std::exception& e) {
        throw std::runtime_error("network error calling " + path + ": " + e.what());
    }
    if (r.code >= 400)
        throw std::runtime_error("HTTP " + std::to_string(r.code) + " from " + path + ": " + r.body.substr(0, 400));
    if (jt::trim(r.body).empty()) return { r.code, Json::mkObj() };
    try {
        return { r.code, Json::parse(r.body) };
    } catch (std::exception& e) {
        throw std::runtime_error(std::string("network error calling ") + path + ": " + e.what());
    }
}

// ----------------------------------------------------------------------------
// Oturum (warp_session.json)
// ----------------------------------------------------------------------------
struct Session {
    bool loaded = false;
    std::string privateKey, publicKey, token, deviceId, license, accountType;
    std::string v4, v6, peerPubkey, endpoint, clientId, registered;
};

static bool loadSession(Session& s) {
    if (!vpn::fileExists(SESSION_FILE)) return false;
    try {
        jt::JsonPtr j = Json::parse(jt::readFile(SESSION_FILE));
        s.privateKey = S(j->get("private_key"));
        s.publicKey = S(j->get("public_key"));
        s.token = S(j->get("token"));
        s.deviceId = S(j->get("device_id"));
        s.license = S(j->get("license"));
        s.accountType = S(j->get("account_type"));
        s.v4 = S(Jp(j.get(), "interface", "v4"));
        s.v6 = S(Jp(j.get(), "interface", "v6"));
        s.peerPubkey = S(j->get("peer_pubkey"));
        s.endpoint = S(j->get("endpoint"));
        s.clientId = S(j->get("client_id"));
        s.registered = S(j->get("registered"));
        s.loaded = true;
        return true;
    } catch (...) {
        return false;
    }
}

static jt::JsonPtr saveSession(const Json& reg) {
    auto d = Json::mkObj();
    d->set("private_key", S(reg.get("private_key")));
    d->set("public_key", S(reg.get("public_key")));
    d->set("token", S(reg.get("token")));
    d->set("device_id", S(reg.get("id")));
    const Json* acc = reg.get("account");
    d->set("license", acc ? S(acc->get("license")) : "");
    d->set("account_type", acc ? S(acc->get("account_type")) : "");
    {
        const Json* addrs = Jp(&reg, "config", "interface", "addresses");
        auto iface = Json::mkObj();
        iface->set("v4", addrs ? S(addrs->get("v4")) : "");
        iface->set("v6", addrs ? S(addrs->get("v6")) : "");
        d->set("interface", std::move(iface));
    }
    {
        const Json* peer = Jp(&reg, "config", "peers");
        const Json* p0 = (peer && peer->isArr() && !peer->arr.empty()) ? peer->arr[0].get() : nullptr;
        d->set("peer_pubkey", p0 ? S(p0->get("public_key")) : "");
        std::string epHost = p0 ? S(Jp(p0, "endpoint", "host")) : "";
        d->set("endpoint", epHost.empty() ? ENDPOINTS[0] : epHost);
    }
    d->set("client_id", S(Jp(&reg, "config", "client_id")));
    d->set("registered", S(reg.get("created")));
    jt::writeFile(SESSION_FILE, jdump(*d));
    vpn::setMode(SESSION_FILE, 0600);
    return d;
}

// ----------------------------------------------------------------------------
// Alt komut: register / account / config
// ----------------------------------------------------------------------------
static std::string tosTimestamp() {  // datetime.now(timezone.utc) %Y-%m-%dT%H:%M:%S.%fZ
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    struct tm tmv;
    gmtime_r(&tv.tv_sec, &tmv);
    char buf[64];
    snprintf(buf, sizeof buf, "%04d-%02d-%02dT%02d:%02d:%02d.%06ldZ",
             tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
             tmv.tm_hour, tmv.tm_min, tmv.tm_sec, (long)tv.tv_usec);
    return buf;
}

static void cmdRegister(bool jsonOut) {
    x25519Selftest();
    std::string privB64, pubB64;
    x25519Keypair(privB64, pubB64);
    auto body = Json::mkObj();
    body->set("fcm_token", "");
    body->set("install_id", "");
    body->set("key", pubB64);
    body->set("locale", "en_US");
    body->set("model", "PC");
    body->set("tos", tosTimestamp());
    body->set("serial_number", "");
    body->set("os_version", "16.0.0");
    body->set("key_type", "curve25519");
    body->set("tunnel_type", "wireguard");
    std::cout << "Registering anonymous WARP account (Android 1.1.1.1 API)...\n";
    auto pr = apiRequest("POST", "/reg", body->dumps(), "");
    long status = pr.first;
    Json& d = *pr.second;
    auto s = d.clone();  // kayıt yanıtı
    s->set("private_key", privB64);
    s->set("public_key", pubB64);
    jt::JsonPtr sess = saveSession(*s);
    const Json* acc = d.get("account");
    std::string accountType = acc ? S(acc->get("account_type")) : "";
    std::string license = acc ? S(acc->get("license")) : "";
    std::cout << "OK (HTTP " << status << ") — account_type=" << accountType
              << ", license=" << license.substr(0, 6) << "...\n";
    std::cout << "  interface : " << S(Jp(sess.get(), "interface", "v4")) << " / "
              << S(Jp(sess.get(), "interface", "v6")) << "\n";
    std::cout << "  endpoint  : " << S(sess->get("endpoint")) << "\n";
    std::cout << "  session   : " << SESSION_FILE << " (0600)\n";
    if (jsonOut) std::cout << jdump(*sess) << "\n";
}

static void requireSession(Session& s) {
    if (!loadSession(s)) die("no session — run: warp_vpn.py register");
}

static void cmdAccount() {
    Session s;
    requireSession(s);
    auto pr = apiRequest("GET", "/reg/" + s.deviceId + "/account", "", s.token);
    Json& d = *pr.second;
    std::cout << jdump(d) << "\n";
    const Json* q = d.get("quota");
    std::string qs = q ? vpn::pyValStr(q) : "0";
    std::cout << "\naccount_type: " << vpn::jsonOrStr(&d, "account_type") << "\n";
    std::cout << "quota bytes : " << qs << "  (free WARP has no traffic cap)\n";
}

static void cmdConfig(const std::string& outArg, int port, const std::string& endpointArg) {
    Session s;
    requireSession(s);
    std::string endpoint = !endpointArg.empty() ? endpointArg : s.endpoint;
    std::string wp =
        "[Interface]\n"
        "Address = " + s.v4 + "/32, " + s.v6 + "/128\n"
        "PrivateKey = " + s.privateKey + "\n\n"
        "[Peer]\n"
        "PublicKey = " + s.peerPubkey + "\n"
        "Endpoint = " + endpoint + "\n"
        "AllowedIPs = 0.0.0.0/0, ::/0\n\n"
        "[Socks5]\nBindAddress = 127.0.0.1:" + std::to_string(port) + "\n";
    std::string wg =
        "[Interface]\n"
        "PrivateKey = " + s.privateKey + "\n"
        "Address = " + s.v4 + "/32, " + s.v6 + "/128\n\n"
        "[Peer]\n"
        "PublicKey = " + s.peerPubkey + "\n"
        "Endpoint = " + endpoint + "\n"
        "AllowedIPs = 0.0.0.0/0, ::/0\n";
    std::string wpPath = !outArg.empty() ? outArg : vpn::joinPath(HERE, "wireproxy.conf");
    jt::writeFile(wpPath, wp);
    std::string wgPath = jt::replaceAll(wpPath, "wireproxy.conf", "warp-wg-quick.conf");
    jt::writeFile(wgPath, wg);
    std::cout << "wrote " << wpPath << "  (wireproxy, SOCKS5 on 127.0.0.1:" << port << ")\n";
    std::cout << "wrote " << wgPath << "  (standard wg-quick profile — for your own machine)\n";
}

// ----------------------------------------------------------------------------
// wireproxy ikili yönetimi
// ----------------------------------------------------------------------------
static std::string findWireproxy(const std::string& explicitPath) {
    if (!explicitPath.empty() && vpn::isFile(explicitPath)) return explicitPath;
    std::vector<std::string> cand = { vpn::joinPath(HERE, "wireproxy"), vpn::which("wireproxy") };
    for (auto& c : cand)
        if (!c.empty() && vpn::isFile(c) && vpn::isExecutableFile(c)) return c;
    return "";
}

static void download(const std::string& url, const std::string& dest) {
    std::cout << "downloading " << url << "\n";
    vpn::HttpRequest rq;
    rq.ua = "Mozilla/5.0";
    rq.timeoutSec = 180;
    vpn::HttpReply r = vpn::httpFetch(url, rq);
    jt::writeFile(dest, r.body);
}

static std::string makeTempDir() {
    char tpl[256];
    snprintf(tpl, sizeof tpl, "%s/warpvpnXXXXXX", TMPDIR_S.c_str());
    char* d = mkdtemp(tpl);
    if (!d) throw std::runtime_error("geçici dizin oluşturulamadı");
    return d;
}

static void cmdInstall(const std::string& toDirArg) {
    struct utsname uts;
    if (uname(&uts) != 0) die("uname başarısız");
    std::string sysname = uts.sysname, machine = uts.machine;
    std::string asset;
    if (sysname == "Linux" && machine == "x86_64") asset = "wireproxy_linux_amd64.tar.gz";
    else if (sysname == "Linux" && machine == "aarch64") asset = "wireproxy_linux_arm64.tar.gz";
    else if (sysname == "Darwin" && machine == "x86_64") asset = "wireproxy_darwin_amd64.tar.gz";
    else if (sysname == "Darwin" && machine == "arm64") asset = "wireproxy_darwin_arm64.tar.gz";
    else
        die("no prebuilt wireproxy asset for ('" + sysname + "', '" + machine +
            "') — build from source: https://github.com/pufferffish/wireproxy");
    std::string toDir = toDirArg.empty() ? HERE : toDirArg;
    std::error_code ec;
    std::filesystem::create_directories(toDir, ec);
    std::string td = makeTempDir();
    std::string dest;
    try {
        std::string tarPath = vpn::joinPath(td, asset);
        download(std::string(WIREPROXY_REL) + "/" + WIREPROXY_TAG + "/" + asset, tarPath);
        std::string csPath = vpn::joinPath(td, "checksums.txt");
        download(std::string(WIREPROXY_REL) + "/" + WIREPROXY_TAG + "/checksums.txt", csPath);
        std::string digest = vpn::sha256Hex(jt::readFile(tarPath));
        std::string expected;
        for (auto& line : jt::split(jt::readFile(csPath), '\n')) {
            if (jt::trim(line).empty()) continue;
            size_t sp = line.find_first_of(" \t");
            if (sp == std::string::npos) continue;
            std::string h = line.substr(0, sp);
            std::string n = jt::trim(line.substr(sp + 1));
            if (n == asset) expected = h;
        }
        if (!expected.empty() && digest != expected)
            die("sha256 mismatch for wireproxy asset — refusing to install");
        if (expected.empty()) die("asset not found in checksums.txt — refusing to install");
        std::cout << "sha256 OK (" << digest.substr(0, 16) << "...)\n";
        // tar üyeleri (python tarfile karsiligi: harici tar ikilisi)
        vpn::ProcResult list = vpn::runCapture({ "tar", "-tzf", tarPath });
        if (list.rc != 0) die("tarball listelenemedi (tar): " + jt::trim(list.err));
        std::string member;
        for (auto& l : jt::split(list.out, '\n')) {
            std::string t = jt::trim(l);
            if (!t.empty() && jt::endsWith(t, "wireproxy")) { member = t; break; }
        }
        if (member.empty()) die("wireproxy binary not found inside tarball");
        vpn::ProcResult ex = vpn::runCapture({ "tar", "-xzf", tarPath, "-C", td, member });
        if (ex.rc != 0) die("tarball açılamadı (tar): " + jt::trim(ex.err));
        dest = vpn::joinPath(toDir, "wireproxy");
        std::filesystem::copy_file(vpn::joinPath(td, member), dest,
                                   std::filesystem::copy_options::overwrite_existing, ec);
        if (ec) die("wireproxy kopyalanamadı: " + ec.message());
        vpn::setMode(dest, 0755);
    } catch (...) {
        std::filesystem::remove_all(td, ec);
        throw;
    }
    std::filesystem::remove_all(td, ec);
    std::cout << "installed: " << dest << "\n";
    vpn::ProcResult vr = vpn::runCapture({ dest, "--version" });
    std::string line = !jt::trim(vr.out).empty() ? jt::trim(vr.out) : jt::trim(vr.err);
    std::cout << line << "\n";
}

// ----------------------------------------------------------------------------
// Tünel yönetimi (serve / check / curl)
// ----------------------------------------------------------------------------
class Tunnel {
public:
    Session s;
    int port;
    std::string bin;
    pid_t proc = -1;
    std::string logPath, confPath, endpoint;

    Tunnel(const Session& s_, int port_, const std::string& wireproxy)
        : s(s_), port(port_), bin(wireproxy) {
        logPath = vpn::joinPath(TMPDIR_S, "warp_vpn_" + std::to_string(port) + ".log");
        confPath = vpn::joinPath(TMPDIR_S, "warp_vpn_" + std::to_string(port) + ".conf");
    }
    std::string socks() const { return "socks5h://127.0.0.1:" + std::to_string(port); }

    void writeConf(const std::string& ep) {
        std::string c =
            "[Interface]\n"
            "Address = " + s.v4 + "/32, " + s.v6 + "/128\n"
            "PrivateKey = " + s.privateKey + "\n\n"
            "[Peer]\n"
            "PublicKey = " + s.peerPubkey + "\n"
            "Endpoint = " + ep + "\n"
            "AllowedIPs = 0.0.0.0/0, ::/0\n\n"
            "[Socks5]\n"
            "BindAddress = 127.0.0.1:" + std::to_string(port) + "\n";
        jt::writeFile(confPath, c);
    }
    void probe() {
        // SOCKS5 CONNECT ip-api.com:80 — wireproxy el sıkışması tembel olduğundan
        // yoklama trafiği göndermek zorundayız.
        try {
            std::string err;
            int fd = vpn::tcpConnect("127.0.0.1", port, 8, err);
            if (fd < 0) return;
            vpn::setSockTimeouts(fd, 8);
            char r2[16];
            if (!vpn::sockSendAll(fd, "\x05\x01\x00", 3)) { close(fd); return; }
            vpn::sockRecv(fd, r2, 2);
            std::string host = "ip-api.com";
            if (host.size() > 255) { close(fd); return; }
            unsigned char req[3 + 256];
            size_t n = 0;
            req[n++] = 5; req[n++] = 1; req[n++] = 0; req[n++] = 3; req[n++] = (unsigned char)host.size();
            memcpy(req + n, host.data(), host.size());
            n += host.size();
            req[n++] = 0; req[n++] = 80;
            if (!vpn::sockSendAll(fd, req, n)) { close(fd); return; }
            vpn::sockRecv(fd, r2, 10);
            close(fd);
        } catch (...) {}
    }
    std::string start(std::vector<std::string> endpoints, double waitHandshake,
                      const std::function<void(const std::string&)>& onEvent) {
        if (endpoints.empty()) {
            endpoints.push_back(!s.endpoint.empty() ? s.endpoint : ENDPOINTS[0]);
            for (auto e : ENDPOINTS) endpoints.push_back(e);
        }
        // sırayı koruyarak tekilleştir (dict.fromkeys)
        {
            std::vector<std::string> seen;
            for (auto& e : endpoints) {
                bool f = false;
                for (auto& x : seen) if (x == e) { f = true; break; }
                if (!f) seen.push_back(e);
            }
            endpoints = seen;
        }
        std::string lastErr = "no endpoint tried";
        for (auto& ep : endpoints) {
            writeConf(ep);
            proc = vpn::spawnToFile({ bin, "-c", confPath }, logPath);
            auto t0 = std::chrono::steady_clock::now();
            bool ok = false;
            int probed = 0;
            lastErr = "handshake stalled on " + ep;
            while (std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() < waitHandshake) {
                jt::sleepSec(1.0);
                int rc = 0;
                if (vpn::waitNoHang(proc, rc) == 1) {
                    lastErr = "wireproxy exited rc=" + std::to_string(rc);
                    break;
                }
                int elapsed = (int)std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                if (probed < 2 || elapsed % 5 == 0) {
                    probe();
                    probed++;
                }
                std::string logTxt;
                try { logTxt = jt::readFile(logPath); } catch (...) {}
                if (jt::contains(logTxt, "Received handshake response")) { ok = true; break; }
            }
            if (ok) {
                endpoint = ep;
                int secs = (int)std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                if (onEvent) onEvent("handshake OK via " + ep + " (" + std::to_string(secs) + "s)");
                return ep;
            }
            stop();
            lastErr = "handshake stalled on " + ep;
            if (onEvent) onEvent(lastErr + " — rotating endpoint");
        }
        throw std::runtime_error(
            "WARP handshake failed on all endpoints (" + lastErr + "). Cloudflare rate-limits "
            "handshakes per source IP after churn — wait ~5 min, avoid restarting the tunnel repeatedly.");
    }
    void stop() {
        if (proc > 0) {
            int rc;
            if (vpn::waitNoHang(proc, rc) == 0) vpn::termProc(proc);
        }
        proc = -1;
    }
};

// ----------------------------------------------------------------------------
// SOCKS5 http istemcisi (saf-python yedeğinin karşılığı)
// ----------------------------------------------------------------------------
static std::pair<std::string, std::string> httpViaSocks5(const std::string& url, int port) {
    vpn::UrlParts p;
    if (!vpn::splitUrl(url, p) || p.scheme != "http")
        throw std::runtime_error("fallback client supports http:// only");
    std::string path = p.path;
    if (!p.query.empty()) path += "?" + p.query;
    std::string err;
    int fd = vpn::tcpConnect("127.0.0.1", port, 25, err);
    if (fd < 0) throw std::runtime_error(err);
    vpn::setSockTimeouts(fd, 25);
    char r[16];
    if (!vpn::sockSendAll(fd, "\x05\x01\x00", 3)) { close(fd); throw std::runtime_error("socks5 yazma hatası"); }
    if (vpn::sockRecv(fd, r, 2) != 2 || r[0] != 5 || r[1] != 0) {
        close(fd);
        throw std::runtime_error("socks5 greeting rejected");
    }
    {
        std::string host = p.host;
        unsigned char req[3 + 256];
        size_t n = 0;
        req[n++] = 5; req[n++] = 1; req[n++] = 0; req[n++] = 3; req[n++] = (unsigned char)host.size();
        memcpy(req + n, host.data(), host.size());
        n += host.size();
        int pp = p.effectivePort();
        req[n++] = (unsigned char)(pp >> 8); req[n++] = (unsigned char)(pp & 0xFF);
        if (!vpn::sockSendAll(fd, req, n)) { close(fd); throw std::runtime_error("socks5 yazma hatası"); }
        int m = vpn::sockRecv(fd, r, 10);
        if (m < 2 || r[1] != 0) {
            char hex[8];
            snprintf(hex, sizeof hex, "%02x", (unsigned char)(m >= 2 ? r[1] : 0));
            close(fd);
            throw std::runtime_error(std::string("socks5 connect failed code=") + hex);
        }
    }
    std::string req = "GET " + path + " HTTP/1.0\r\nHost: " + p.host + "\r\n"
                      "User-Agent: warp_vpn\r\n\r\n";
    if (!vpn::sockSendAll(fd, req.data(), req.size())) { close(fd); throw std::runtime_error("socks5 yazma hatası"); }
    std::string buf;
    char tmp[65536];
    while (true) {
        int n = vpn::sockRecv(fd, tmp, sizeof tmp);
        if (n <= 0) break;
        buf.append(tmp, n);
    }
    close(fd);
    size_t he = buf.find("\r\n\r\n");
    if (he == std::string::npos) return { "", "" };
    return { buf.substr(he + 4), buf.substr(0, he) };
}

static jt::JsonPtr fetchJsonThrough(int port, const std::string& urlHttps, const std::string& urlHttp) {
    if (!vpn::which("curl").empty()) {
        vpn::ProcResult r = vpn::runCapture(
            { "curl", "-s", "--max-time", "20", "-x", "socks5h://127.0.0.1:" + std::to_string(port), urlHttps });
        std::string so = jt::trim(r.out);
        if (jt::startsWith(so, "{")) {
            try { return Json::parse(so); } catch (...) {}
        }
    }
    if (!urlHttp.empty()) {
        auto pr = httpViaSocks5(urlHttp, port);
        return Json::parse(pr.first);
    }
    throw std::runtime_error("could not verify exit IP (no curl, no fallback URL)");
}

// ----------------------------------------------------------------------------
// IP alanları
// ----------------------------------------------------------------------------
struct IpFields {
    std::string ip, org, asn, city, country;
    bool hasHosting = false;
    bool hosting = false;
};

static IpFields ipFields(const Json& j) {
    IpFields f;
    const Json* conn = j.get("connection");
    if (const Json* v = vpn::jsonTruthy(&j, "ip")) f.ip = vpn::pyValStr(v);
    if (conn) {
        if (const Json* v = vpn::jsonTruthy(conn, "org")) f.org = vpn::pyValStr(v);
    }
    if (f.org.empty()) {
        if (const Json* v = vpn::jsonTruthy(&j, "org")) f.org = vpn::pyValStr(v);
    }
    if (f.org.empty()) {
        if (const Json* v = vpn::jsonTruthy(&j, "isp")) f.org = vpn::pyValStr(v);
    }
    if (f.org.empty()) f.org = "?";
    {
        std::string asn;
        if (conn) {
            if (const Json* v = vpn::jsonTruthy(conn, "asn")) asn = vpn::pyValStr(v);
        }
        if (asn.empty()) {
            if (const Json* v = vpn::jsonTruthy(&j, "as")) asn = vpn::pyValStr(v);
        }
        f.asn = asn;
    }
    f.city = vpn::jsonOrStr(&j, "city", "regionName");
    if (f.city.empty()) f.city = "?";
    f.country = vpn::jsonOrStr(&j, "country", "country_code");
    if (f.country.empty()) f.country = "?";
    if (const Json* v = vpn::jsonTruthy(&j, "hosting")) { f.hasHosting = true; f.hosting = v->truthy(); }
    return f;
}

static bool isWarp(const IpFields& f) {
    return jt::contains(f.asn, "13335") || jt::contains(f.org, "Cloudflare") ||
           jt::contains(f.org, "WARP");
}

static jt::JsonPtr directIp() {
    try {
        vpn::HttpRequest rq;
        rq.ua = "Mozilla/5.0";
        rq.timeoutSec = 15;
        vpn::HttpReply r = vpn::httpFetch("https://ipwho.is/", rq);
        if (r.code == 200 && jt::startsWith(jt::trim(r.body), "{")) return Json::parse(r.body);
        throw std::runtime_error("HTTP " + std::to_string(r.code));
    } catch (...) {}
    try {
        vpn::HttpRequest rq;
        rq.ua = "Mozilla/5.0";
        rq.timeoutSec = 15;
        vpn::HttpReply r = vpn::httpFetch(
            "http://ip-api.com/json/?fields=status,country,city,isp,org,as", rq);
        if (r.code == 200) return Json::parse(r.body);
        throw std::runtime_error("HTTP " + std::to_string(r.code));
    } catch (std::exception& e) {
        throw std::runtime_error("cannot determine baseline IP: " + std::string(e.what()));
    }
}

// ----------------------------------------------------------------------------
// check / serve / curl
// ----------------------------------------------------------------------------
struct CommonArgs {
    int port = 1080;
    std::string wireproxy, endpoint;
    double wait = 25.0;
    bool noInstall = false;
    int timeout = 40;
};

static void printBaseline(const IpFields& bf) {
    std::cout << "=== BASELINE (no VPN) ===\n";
    std::cout << "IP        : " << (bf.ip.empty() ? "None" : bf.ip) << "\n";
    std::cout << "Org/ASN   : " << bf.org << " (" << bf.asn << ")\n";
    std::cout << "Location  : " << bf.city << " (" << bf.country << ")\n";
}

static std::string findOrInstallWireproxy(const CommonArgs& a) {
    std::string wireproxy = findWireproxy(a.wireproxy);
    if (wireproxy.empty() && !a.noInstall) {
        std::cout << "\nwireproxy binary not found — installing (official release):\n";
        cmdInstall(HERE);
        wireproxy = findWireproxy("");
    }
    if (wireproxy.empty()) die("wireproxy binary missing — run: warp_vpn.py install");
    return wireproxy;
}

static void cmdCheck(const CommonArgs& a) {
    Session s;
    bool haveSession = loadSession(s);
    jt::JsonPtr base = directIp();
    printBaseline(ipFields(*base));
    std::string wireproxy = findOrInstallWireproxy(a);
    if (!haveSession) {
        std::cout << "no session — registering first...\n";
        cmdRegister(false);
        loadSession(s);
    }
    Tunnel t(s, a.port, wireproxy);
    std::cout << "\nstarting WARP tunnel (SOCKS5 on 127.0.0.1:" << a.port << ")...\n";
    {
        std::vector<std::string> eps;
        for (auto e : ENDPOINTS) eps.push_back(e);
        t.start(eps, a.wait, [](const std::string& m) { std::cout << "  " << m << "\n"; });
    }
    jt::sleepSec(1);
    IpFields ex = ipFields(*fetchJsonThrough(
        a.port, "https://ipwho.is/",
        "http://ip-api.com/json/?fields=status,country,city,isp,org,as,proxy,hosting"));
    std::cout << "=== WARP EXIT ===\n";
    std::cout << "IP        : " << (ex.ip.empty() ? "None" : ex.ip) << "\n";
    std::cout << "Org/ASN   : " << ex.org << " (" << ex.asn << ")\n";
    std::cout << "Location  : " << ex.city << " (" << ex.country << ")  hosting flag: "
              << (ex.hasHosting && ex.hosting ? "True" : "False") << "\n";
    if (isWarp(ex))
        std::cout << "RESULT: exit is on Cloudflare WARP (AS13335) — hosting flag "
                     "NOT set, most sites treat it as a consumer network\n";
    else
        std::cout << "RESULT: exit does not look like WARP — see logs\n";
    t.stop();
}

static Tunnel* gTunnel = nullptr;
static void onBye(int) {
    const char msg[] = "\nstopping tunnel...\n";
    write(STDOUT_FILENO, msg, sizeof msg - 1);
    if (gTunnel) gTunnel->stop();
    _exit(0);
}

static void cmdServe(const CommonArgs& a) {
    Session s;
    requireSession(s);
    std::string wireproxy = findOrInstallWireproxy(a);
    Tunnel t(s, a.port, wireproxy);
    gTunnel = &t;
    std::cout << "starting WARP tunnel -> SOCKS5 127.0.0.1:" << a.port << "\n";
    std::vector<std::string> eps;
    if (a.endpoint.empty()) { for (auto e : ENDPOINTS) eps.push_back(e); }
    else eps.push_back(a.endpoint);
    std::string ep = t.start(eps, a.wait, [](const std::string& m) { std::cout << "  " << m << "\n"; });
    IpFields ex = ipFields(*fetchJsonThrough(
        a.port, "https://ipwho.is/",
        "http://ip-api.com/json/?fields=status,country,city,org,as,proxy,hosting"));
    std::cout << "exit IP: " << (ex.ip.empty() ? "None" : ex.ip) << " (" << ex.org << ", "
              << ex.country << ") via " << ep << "\n";
    std::cout << "SOCKS5 proxy ready: " << t.socks() << "\n";
    std::cout << "use:  curl -x socks5h://127.0.0.1:" << a.port
              << " https://youtube.com  (ctrl-c to stop)\n";
    signal(SIGINT, onBye);
    signal(SIGTERM, onBye);
    while (true) {
        int rc;
        if (t.proc > 0 && vpn::waitNoHang(t.proc, rc) == 1) die("wireproxy process exited unexpectedly");
        jt::sleepSec(2);
    }
}

static void cmdCurl(const CommonArgs& a, const std::string& url) {
    Session s;
    requireSession(s);
    std::string wireproxy = findWireproxy(a.wireproxy);
    if (wireproxy.empty()) die("wireproxy binary missing — run: warp_vpn.py install");
    Tunnel t(s, a.port, wireproxy);
    std::vector<std::string> eps;
    if (a.endpoint.empty()) { for (auto e : ENDPOINTS) eps.push_back(e); }
    else eps.push_back(a.endpoint);
    t.start(eps, a.wait, [](const std::string& m) { std::cout << "  " << m << "\n"; });
    try {
        vpn::ProcResult r = vpn::runCapture(
            { "curl", "-sS", "--max-time", std::to_string(a.timeout), "-x", t.socks(), url });
        if (!r.out.empty()) fwrite(r.out.data(), 1, r.out.size(), stdout);
        if (r.rc != 0) std::cerr << "\n[curl rc=" << r.rc << "] " << jt::trim(r.err) << "\n";
    } catch (...) {
        t.stop();
        throw;
    }
    t.stop();
}

// ----------------------------------------------------------------------------
// CLI
// ----------------------------------------------------------------------------
static void printHelp() {
    printf("usage: warp_vpn.py [-h] [--version]\n");
    printf("                   {register,account,config,install,serve,check,curl} ...\n\n");
    printf("Cloudflare WARP client — free unlimited tunnel, no root, no account; local\n");
    printf("SOCKS5 for every other tool\n\n");
    printf("positional arguments:\n");
    printf("  {register,account,config,install,serve,check,curl}\n");
    printf("    register           anonymous WARP signup -> warp_session.json\n");
    printf("    account            account type/quota/usage (live API)\n");
    printf("    config             write wireproxy.conf + wg-quick profile\n");
    printf("    install            download sha256-verified wireproxy\n");
    printf("    serve              run LOCAL SOCKS5 proxy through WARP\n");
    printf("    check              baseline IP vs WARP exit IP report\n");
    printf("    curl               fetch a URL through the WARP tunnel\n\n");
    printf("options:\n");
    printf("  -h, --help           show this help message and exit\n");
    printf("  --version            show program's version number and exit\n");
}

int main(int argc, char** argv) {
    vpn::ignoreSigpipe();
    jt::CurlInit curlInit;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "-h" || a == "--help") { printHelp(); return 0; }
        if (a == "--version") { std::cout << VERSION << "\n"; return 0; }
    }
    if (argc < 2) {
        printHelp();
        fprintf(stderr, "warp_vpn.py: error: the following arguments are required: cmd\n");
        return 2;
    }
    std::string cmd = argv[1];
    int rest = 2;
    try {
        if (cmd == "register") {
            jt::ArgParser ap("warp_vpn.py register", "anonymous WARP signup -> warp_session.json");
            ap.add("--json", "flag", "", false, "print session JSON");
            auto sa = vpn::splitSubArgs(argc, argv, rest, ap);
            if (!sa.pos.empty()) ap.error("fazla arguman: " + sa.pos[0]);
            vpn::parseOpts(ap, "warp_vpn.py register", sa.opts);
            cmdRegister(ap.hasFlag("json"));
            return 0;
        }
        if (cmd == "account") {
            jt::ArgParser ap("warp_vpn.py account", "account type/quota/usage (live API)");
            auto sa = vpn::splitSubArgs(argc, argv, rest, ap);
            if (!sa.pos.empty()) ap.error("fazla arguman: " + sa.pos[0]);
            if (!sa.opts.empty()) ap.error("bilinmeyen secenek: " + sa.opts[0]);
            cmdAccount();
            return 0;
        }
        if (cmd == "config") {
            jt::ArgParser ap("warp_vpn.py config", "write wireproxy.conf + wg-quick profile");
            ap.add("--out", "str", "", false, "wireproxy conf output path");
            ap.add("--port", "int", "1080", true, "local SOCKS5 port");
            ap.add("--endpoint", "str", "", false, "WireGuard endpoint host:port");
            auto sa = vpn::splitSubArgs(argc, argv, rest, ap);
            if (!sa.pos.empty()) ap.error("fazla arguman: " + sa.pos[0]);
            vpn::parseOpts(ap, "warp_vpn.py config", sa.opts);
            CommonArgs a;
            cmdConfig(ap.get("out"), (int)ap.getInt("port"), ap.get("endpoint"));
            return 0;
        }
        if (cmd == "install") {
            jt::ArgParser ap("warp_vpn.py install", "download sha256-verified wireproxy");
            ap.add("--to", "str", "", false, "install directory (default: script dir)");
            auto sa = vpn::splitSubArgs(argc, argv, rest, ap);
            if (!sa.pos.empty()) ap.error("fazla arguman: " + sa.pos[0]);
            vpn::parseOpts(ap, "warp_vpn.py install", sa.opts);
            cmdInstall(ap.get("to"));
            return 0;
        }
        CommonArgs a;
        if (cmd == "serve") {
            jt::ArgParser ap("warp_vpn.py serve", "run LOCAL SOCKS5 proxy through WARP");
            ap.add("--wireproxy", "str", "", false, "path to wireproxy binary");
            ap.add("--endpoint", "str", "", false, "force a single endpoint host:port");
            ap.add("--wait", "double", "25.0", true, "handshake timeout per endpoint (s)");
            ap.add("--no-install", "flag", "", false, "never auto-download wireproxy");
            auto sa = vpn::splitSubArgs(argc, argv, rest, ap);
            if (sa.pos.size() > 1) ap.error("fazla arguman: " + sa.pos[1]);
            vpn::parseOpts(ap, "warp_vpn.py serve", sa.opts);
            a.port = sa.pos.empty() ? 1080 : (int)vpn::parseIntArg(sa.pos[0], "port");
            a.wireproxy = ap.get("wireproxy");
            a.endpoint = ap.get("endpoint");
            a.wait = ap.getDbl("wait");
            a.noInstall = ap.hasFlag("no-install");
            cmdServe(a);
            return 0;
        }
        if (cmd == "check") {
            jt::ArgParser ap("warp_vpn.py check", "baseline IP vs WARP exit IP report");
            ap.add("--port", "int", "1080", true, "");
            ap.add("--wireproxy", "str", "", false, "path to wireproxy binary");
            ap.add("--endpoint", "str", "", false, "force a single endpoint host:port");
            ap.add("--wait", "double", "25.0", true, "");
            ap.add("--no-install", "flag", "", false, "");
            auto sa = vpn::splitSubArgs(argc, argv, rest, ap);
            if (!sa.pos.empty()) ap.error("fazla arguman: " + sa.pos[0]);
            vpn::parseOpts(ap, "warp_vpn.py check", sa.opts);
            a.port = (int)ap.getInt("port");
            a.wireproxy = ap.get("wireproxy");
            a.endpoint = ap.get("endpoint");
            a.wait = ap.getDbl("wait");
            a.noInstall = ap.hasFlag("no-install");
            cmdCheck(a);
            return 0;
        }
        if (cmd == "curl") {
            jt::ArgParser ap("warp_vpn.py curl", "fetch a URL through the WARP tunnel");
            ap.add("--port", "int", "1080", true, "");
            ap.add("--wireproxy", "str", "", false, "path to wireproxy binary");
            ap.add("--endpoint", "str", "", false, "force a single endpoint host:port");
            ap.add("--wait", "double", "25.0", true, "");
            ap.add("--timeout", "int", "40", true, "curl timeout (s)");
            auto sa = vpn::splitSubArgs(argc, argv, rest, ap);
            if (sa.pos.empty()) ap.error("eksik arguman(lar)");
            if (sa.pos.size() > 1) ap.error("fazla arguman: " + sa.pos[1]);
            vpn::parseOpts(ap, "warp_vpn.py curl", sa.opts);
            a.port = (int)ap.getInt("port");
            a.wireproxy = ap.get("wireproxy");
            a.endpoint = ap.get("endpoint");
            a.wait = ap.getDbl("wait");
            a.timeout = (int)ap.getInt("timeout");
            cmdCurl(a, sa.pos[0]);
            return 0;
        }
        printHelp();
        fprintf(stderr, "warp_vpn.py: error: argument cmd: invalid choice: '%s' "
                        "(choose from 'register', 'account', 'config', 'install', "
                        "'serve', 'check', 'curl')\n", cmd.c_str());
        return 2;
    } catch (std::exception& e) {
        die(e.what());
    }
    return 0;
}
