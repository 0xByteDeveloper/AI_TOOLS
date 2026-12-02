// stealth_get.cpp — bota benzemeyen HTTP istemcisi (C++ portu) v1.0.0
// Python stealth_get.py: kimlik (identity) + TLS katmani + proxy + --check oz-diagnostik.
// NOT: curl_cffi backend'i Python'a ozgu TLS taklidiydi; C++ tarafinda libcurl
// kullanilir (TLS parmak izi Chrome degil — --check'te bildirilir).
#include "identity_core.hpp"
#include "common/args.hpp"
#include <cstdio>
#include <cstdlib>
#include <iostream>

using namespace jt;

static const char* VERSION = "1.0.0";
static const char* PROG = "stealth_get.cpp";
static const char* BASIC_UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                              "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36";
static const char* CFFI_HINT =
    "curl_cffi yalnızca Python portunda var — C++ tarafında TLS imzası libcurl "
    "(GnuTLS) kalır; Chrome taklidi için curl-impersonate ikilisi önerilir";

struct ToolError : std::runtime_error {
    int code;
    std::string hint;
    ToolError(int c, const std::string& m, const std::string& h = "") : std::runtime_error(m), code(c), hint(h) {}
};

struct FetchResult { long code; std::string body; };

// libcurl tabanli fetch (Python fetch_curl/fetch_urllib birlesik karsiligi)
static FetchResult fetchLibcurl(const std::string& url, const std::vector<std::pair<std::string, std::string>>& headers,
                                const std::string& proxy, long timeoutSec, const std::string& data,
                                const std::string& method) {
    CURL* c = curl_easy_init();
    std::string buf;
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_HTTP_VERSION, (long)CURL_HTTP_VERSION_2_0);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "gzip, deflate, br, zstd");
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, timeoutSec * 1000);
    if (!proxy.empty()) curl_easy_setopt(c, CURLOPT_PROXY, proxy.c_str());
    struct curl_slist* hdrs = nullptr;
    for (auto& [k, v] : headers) hdrs = curl_slist_append(hdrs, (k + ": " + v).c_str());
    if (!data.empty()) {
        curl_easy_setopt(c, CURLOPT_POSTFIELDS, data.c_str());
        curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, (long)data.size());
    }
    if (!method.empty() && method != "GET") curl_easy_setopt(c, CURLOPT_CUSTOMREQUEST, method.c_str());
    else if (data.empty() && method.empty()) curl_easy_setopt(c, CURLOPT_HTTPGET, 1L);
    else if (method.empty() && !data.empty()) curl_easy_setopt(c, CURLOPT_CUSTOMREQUEST, "POST");
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, hdrs);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
        ((std::string*)u)->append(p, s * n); return s * n; });
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &buf);
    CURLcode rc = curl_easy_perform(c);
    curl_slist_free_all(hdrs);
    long code = 0;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
    curl_easy_cleanup(c);
    if (rc == CURLE_OPERATION_TIMEDOUT) throw ToolError(5, "zaman aşımı: " + url);
    if (rc != CURLE_OK && buf.empty())
        throw ToolError(5, std::string("ağ hatası (curl ") + std::to_string(rc) + "): " + curl_easy_strerror(rc));
    return {code, std::move(buf)};
}

static std::vector<std::pair<std::string, std::string>> navHeaders(const jt::Json* ident, const std::string& referer) {
    std::vector<std::pair<std::string, std::string>> h;
    const Json* nh = Jp(ident, "nav_headers");
    if (nh && nh->isObj())
        for (auto& kv : nh->obj) h.emplace_back(kv.first, kv.second->asStr());
    if (!referer.empty()) h.emplace_back("Referer", referer);
    return h;
}

[[maybe_unused]] static const char* CLOUD_ORG_HINTS[] = {"amazon", "microsoft", "google", "alibaba", "digitalocean", "hetzner",
                                        "ovh", "linode", "vultr", "oracle", "contabo", "choopa", "leaseweb",
                                        "m247", "g-core", "cloudflare", "scaleway", "server", "hosting",
                                        "datacamp", "colo", "tencent", "huawei", "ovh SAS"};

static int checkMode(const std::string& proxy, long timeout) {
    std::printf("=== BOT TESPİT ÖZ-DİYAGNOSTİĞİ ===\n\n");
    jt::JsonPtr ipInfo;
    try {
        auto r = fetchLibcurl("http://ip-api.com/json/?fields=status,query,country,city,isp,org,as,asname,mobile,proxy,hosting",
                              {{"User-Agent", BASIC_UA}}, proxy, timeout, "", "GET");
        if (r.code == 200 && !r.body.empty()) ipInfo = Json::parse(r.body);
    } catch (std::exception& e) {
        std::printf("[IP] sorgulanamadı: %s\n", e.what());
    }
    bool asnBad = false;
    if (ipInfo && S(ipInfo->get("status")) == "success") {
        std::printf("IP        : %s (%s, %s)\n", S(ipInfo->get("query")).c_str(), S(ipInfo->get("country")).c_str(), S(ipInfo->get("city")).c_str());
        std::printf("ASN       : %s — %s\n", S(ipInfo->get("as")).c_str(), S(ipInfo->get("asname")).c_str());
        std::printf("Kuruluş   : %s / %s\n", S(ipInfo->get("org")).c_str(), S(ipInfo->get("isp")).c_str());
        bool hosting = ipInfo->get("hosting") && ipInfo->get("hosting")->truthy();
        bool proxyF = ipInfo->get("proxy") && ipInfo->get("proxy")->truthy();
        bool mobile = ipInfo->get("mobile") && ipInfo->get("mobile")->truthy();
        std::printf("Datacenter mi (hosting): %s   Proxy/Tor işareti: %s   Mobil: %s\n",
                    hosting ? "EVET" : "hayır", proxyF ? "EVET" : "hayır", mobile ? "evet" : "hayır");
        asnBad = hosting || proxyF;
    }
    std::printf("\n");
    try {
        auto r = fetchLibcurl("https://tls.peet.ws/api/all", {{"User-Agent", BASIC_UA}, {"Accept", "*/*"}},
                              proxy, timeout, "", "GET");
        if (r.code == 200 && !r.body.empty()) {
            auto tls = Json::parse(r.body);
            std::printf("HTTP sürüm: %s\n", S(tls->get("http_version"), "?").c_str());
            std::printf("JA3       : %s\n", S(Jp(tls.get(), "tls", "ja3_hash"), "?").c_str());
            std::printf("JA4       : %s\n", S(Jp(tls.get(), "tls", "ja4"), "?").c_str());
        }
    } catch (std::exception& e) {
        std::printf("[TLS] sorgulanamadı: %s\n", e.what());
    }
    std::printf("\n--- DEĞERLENDİRME ---\n");
    std::printf("Aktif backend : libcurl  (TLS taklidi YOK)\n");
    std::printf("  ! %s\n", CFFI_HINT);
    if (asnBad) {
        std::printf("  ! IP'niz datacenter/proxy olarak işaretli — YouTube, Google, Cloudflare\n");
        std::printf("    gibi servisler bu IP'den gelen bot-engelini (LOGIN_REQUIRED/403)\n");
        std::printf("    TLS'ten bağımsız uygular. Çözüm: residential proxy veya Cloudflare WARP\n");
        std::printf("    (bkz. AI_TOOLS/Net_VPN) — örn: --proxy socks5://127.0.0.1:1080\n");
    } else if (ipInfo) {
        std::printf("  + IP datacenter olarak işaretli değil — iyi.\n");
    }
    std::printf("  + identity çekirdeği gömülü — tutarlı başlık setleri üretilebiliyor.\n");
    return 0;
}

int main(int argc, char** argv) {
    CurlInit curlInit;
    ArgParser ap(PROG, "Bota benzemeyen HTTP istemcisi (kimlik + proxy).");
    ap.addPos("url", "istek atılacak URL", false);
    ap.add("--method", "str", "", false, "HTTP metodu (varsayılan GET; --data varsa POST)");
    ap.add("--data", "str", "", false, "POST gövdesi (metin)");
    ap.add("--content-type", "str", "application/json", true, "--data içerik türü");
    ap.add("--referer", "str", "", false, "Referer başlığı (site içi gezinme taklidi)");
    ap.add("--browser", "choice", "auto", true, "tarayıcı", {"auto", "chrome", "edge", "firefox", "safari"});
    ap.add("--os", "choice", "auto", true, "işletim sistemi", {"auto", "windows", "macos", "linux", "android", "ios"});
    ap.add("--locale", "str", "", false, "örn. tr-TR (varsayılan: rastgele)");
    ap.add("--seed", "int", "0", false, "belirlenimci kimlik");
    ap.add("--identity", "str", "", false, "hazır kimlik JSON'u (identity çıktısı)");
    ap.add("--dump-identity", "str", "", false, "kullanılan kimliği dosyaya yaz");
    ap.add("--backend", "choice", "auto", true, "backend (C++ portunda libcurl tek yol; curl_cffi yok)",
           {"auto", "curl", "urllib"});
    ap.add("--proxy", "str", "", false, "http:// | socks5://kullanici:sifre@sunucu:port");
    ap.add("--timeout", "int", "25", true, "saniye");
    ap.add("--out", "str", "", false, "gövdeyi dosyaya yaz");
    ap.add("--headers", "str", "", false, "ek başlıklar JSON olarak: '{\"X\":\"y\"}'");
    ap.add("--json", "flag", "", false, "özet JSON çıktısı");
    ap.add("--check", "flag", "", false, "bot tespit öz-diyagnostiği");
    ap.add("--no-live", "flag", "", false, "sürüm sorgulamasını atla");
    ap.parse(argc, argv, VERSION);

    if (ap.hasFlag("check")) return checkMode(ap.get("proxy"), (long)ap.getInt("timeout"));
    if (!ap.has("url")) {
        std::cerr << "HATA: URL gerekli (veya --check kullanın)\n";
        return 2;
    }
    std::string url = ap.get("url");
    try {
        jt::JsonPtr ident;
        if (ap.has("identity")) {
            ident = Json::parse(readFile(ap.get("identity")));
        } else {
            std::map<std::string, std::string> versions;
            if (!ap.hasFlag("no-live")) versions = fetchLatestVersions();
            std::string b = ap.get("browser"), o = ap.get("os"), l = ap.get("locale");
            std::string* bp = b != "auto" ? &b : nullptr;
            std::string* op = o != "auto" ? &o : nullptr;
            std::string* lp = !l.empty() ? &l : nullptr;
            ident = generateIdentity(bp, op, lp, ap.getInt("seed"), ap.has("seed"), versions);
        }
        auto headers = navHeaders(ident.get(), ap.get("referer"));
        if (ap.has("headers")) {
            auto extra = Json::parse(ap.get("headers"));
            for (auto& kv : extra->obj) headers.emplace_back(kv.first, kv.second->asStr());
        }
        std::string data = ap.get("data");
        if (!data.empty()) headers.emplace_back("Content-Type", ap.get("content-type"));
        if (ap.has("dump-identity")) writeFile(ap.get("dump-identity"), Json::dumpsPretty(*ident, 2));
        if (ap.get("backend") == "curl_cffi") {
            std::cerr << "[uyarı] curl_cffi C++ portunda yok — libcurl kullanılıyor\n";
        }
        auto r = fetchLibcurl(url, headers, ap.get("proxy"), (long)ap.getInt("timeout"), data, ap.get("method"));
        bool ok = r.code >= 200 && r.code < 300;
        if (ap.has("out")) {
            writeFile(ap.get("out"), r.body);
            std::cerr << "yazıldı: " << ap.get("out") << " (" << r.body.size() << " bayt, HTTP " << r.code << ")\n";
        } else if (!ap.hasFlag("json")) {
            fwrite(r.body.data(), 1, r.body.size(), stdout);
            fputc('\n', stdout);
        }
        if (ap.hasFlag("json")) {
            auto j = Json::mkObj();
            j->set("ok", ok);
            j->set("tool", PROG);
            j->set("version", VERSION);
            j->set("url", url);
            j->set("status", (long long)r.code);
            j->set("backend", "libcurl");
            auto idj = Json::mkObj();
            idj->set("browser", S(ident->get("browser")));
            idj->set("os", S(ident->get("os")));
            idj->set("locale", S(ident->get("locale")));
            j->set("identity", std::move(idj));
            j->set("proxy", !ap.get("proxy").empty());
            j->set("length", (long long)r.body.size());
            std::printf("%s\n", Json::dumpsPretty(*j, 2).c_str());
        } else {
            std::cerr << "\n[HTTP " << r.code << " | backend=libcurl | " << r.body.size() << " bayt]\n";
        }
        if (r.code == 401 || r.code == 403 || r.code == 429) {
            std::cerr << "[!] Bot engeli olabilir: --proxy deneyin (Net_VPN), tarayıcı kullanan\n";
            std::cerr << "    arkadaşlar için kimliği yeniden üretin (--seed).\n";
        }
        return ok ? 0 : 1;
    } catch (ToolError& e) {
        std::cerr << "HATA (exit " << e.code << "): " << e.what() << "\n";
        if (!e.hint.empty()) std::cerr << "Çözüm: " << e.hint << "\n";
        return e.code;
    } catch (std::exception& e) {
        std::cerr << "HATA (exit 5): " << e.what() << "\n";
        return 5;
    }
}
