// ip_check.cpp — "Nerden görünüyorum?" aracı (tek dosya) v1.0.0
// Python ip_check.py'nin birebir C++ portu: IP/ASN/datacenter tespiti
// (bot filtrelerinin gözünden). ip-api.com → ipwho.is düşüş yedeği,
// bulut/mobil/proxy anahtar kelime sınıflandırması, --json çıktısı.
#include "vpn_common.hpp"
#include <iostream>

using namespace jt;
using vpn::padLeft;

static const char* VERSION = "1.0.0";
static const char* PROG = "ip_check.py";

// ip-api.com alan adı bazlı tespit (boş bırakılırsa API'nin kendi hosting
// bayrağına güvenilir); JSON bayrak + bu liste birlikte değerlendirilir.
static const char* CLOUD_KEYWORDS[] = {
    "amazon", "aws", "microsoft", "azure", "google", "alibaba", "tencent",
    "digitalocean", "hetzner", "ovh", "linode", "akamai", "vultr", "oracle",
    "contabo", "choopa", "leaseweb", "m247", "g-core", "cloudflare",
    "scaleway", "hostinger", "godaddy", "namecheap", "datacamp", "colo",
    "server", "hosting", "santrex", "gigenet", "quadranet", "psychz",
    "packethub", "ipxo", "fra1", "datacamp", "cogent",
};
static const char* MOBILE_KEYWORDS[] = {
    "turkcell", "vodafone", "avea", "türk telekom", "turk telekom",
    "t-mobile", "verizon", "at&t", "orange", "deutsche telekom",
    "telefonica", "cellular", "mobile",
};

// ASCII olmayan Türkçe harfleri de küçülten toLower (Python str.lower() yaklaşımı)
static std::string lowerTr(std::string s) {
    // iki baytlık UTF-8 harfleri küçült: ÇĞİÖŞÜ -> çğiöşü
    static const char* UP[] = { "\xC3\x87", "\xC4\x9E", "\xC4\xB0", "\xC3\x96", "\xC5\x9E", "\xC3\x9C" };
    static const char* LO[] = { "\xC3\xA7", "\xC4\x9F", "i",       "\xC3\xB6", "\xC5\x9F", "\xC3\xBC" };
    for (int k = 0; k < 6; k++) {
        size_t pos = 0;
        while ((pos = s.find(UP[k], pos)) != std::string::npos) {
            s.replace(pos, 2, LO[k]);
            pos += strlen(LO[k]);
        }
    }
    return jt::toLower(s);
}

// urllib; socks proxy dahil libcurl ile (Python socks yolunda curl'a düşer).
// (status, body) döner; ağ hatasında RuntimeError.
static std::pair<long, std::string> fetch(const std::string& url, const std::string& proxy,
                                          double timeoutSec) {
    vpn::HttpRequest rq;
    rq.ua = "Mozilla/5.0";
    rq.timeoutSec = timeoutSec;
    rq.proxy = proxy;
    try {
        vpn::HttpReply r = vpn::httpFetch(url, rq);
        return { r.code, r.body };
    } catch (std::exception& e) {
        std::string msg = e.what();
        throw std::runtime_error("ağ hatası: " + msg);
    }
}

struct IpInfo {
    jt::JsonPtr d;  // tamamı (ip-api veya ipwho normalize edilmiş) — anahtarlar sabit
};

static jt::JsonPtr queryIpinfo(const std::string& proxy) {
    auto r = fetch("http://ip-api.com/json/?fields=status,message,query,country,"
                   "countryCode,city,isp,org,as,asname,reverse,mobile,proxy,hosting",
                   proxy, 12);
    if (r.first == 200 && jt::startsWith(jt::trim(r.second), "{")) {
        try {
            jt::JsonPtr d = Json::parse(r.second);
            const Json* st = d->get("status");
            if (st && st->isStr() && st->s == "success") {
                d->set("_provider", "ip-api.com");
                return d;
            }
        } catch (std::exception&) {}
    }
    r = fetch("https://ipwho.is/", proxy, 12);
    if (r.first == 200 && jt::startsWith(jt::trim(r.second), "{")) {
        try {
            jt::JsonPtr d = Json::parse(r.second);
            const Json* ok = d->get("success");
            if (!ok || !(ok->isBool() && !ok->b)) {  // success is not False
                const Json* conn = d->get("connection");
                auto out = Json::mkObj();
                out->set("status", "success");
                out->set("query", vpn::cloneFirstTruthy(d.get(), { "ip" }));
                out->set("country", vpn::cloneFirstTruthy(d.get(), { "country" }));
                out->set("countryCode", vpn::cloneFirstTruthy(d.get(), { "country_code" }));
                out->set("city", vpn::cloneFirstTruthy(d.get(), { "city" }));
                out->set("isp", conn ? vpn::cloneFirstTruthy(conn, { "isp" }) : Json::mkNull());
                out->set("org", conn ? vpn::cloneFirstTruthy(conn, { "org" }) : Json::mkNull());
                std::string asnOrg = conn ? vpn::jsonOrStr(conn, "org") : "";
                std::string asnNum = conn ? vpn::jsonOrStr(conn, "asn") : "";
                // python: f"AS{conn.get('asn','?')} {conn.get('org','')}".strip()
                std::string a = jt::trim("AS" + (asnNum.empty() ? std::string("?") : asnNum) + " " + asnOrg);
                out->set("as", a);
                out->set("asname", conn ? vpn::cloneFirstTruthy(conn, { "domain" }) : Json::mkNull());
                out->set("reverse", conn ? vpn::cloneFirstTruthy(conn, { "domain" }) : Json::mkNull());
                out->set("mobile", false);
                out->set("proxy", false);
                std::string orgLow = lowerTr(asnOrg);
                bool hosting = false;
                for (auto k : CLOUD_KEYWORDS) if (jt::contains(orgLow, k)) { hosting = true; break; }
                out->set("hosting", hosting);
                out->set("_provider", "ipwho.is");
                return out;
            }
        } catch (std::exception&) {}
    }
    throw std::runtime_error("IP bilgisi alınamadı (ip-api.com ve ipwho.is ikisi de yanıt vermedi)");
}

// Rapor için karar üretir: (tip, risk, notlar)
static void classify(const Json* info, std::string& kind, std::string& risk,
                     std::vector<std::string>& notes) {
    std::string orgtext;
    for (const char* k : { "org", "isp", "as", "asname" }) {
        const Json* v = vpn::jsonTruthy(info, k);
        if (v) orgtext += (orgtext.empty() ? "" : " ") + vpn::pyValStr(v);
    }
    orgtext = lowerTr(orgtext);
    const Json* hosting = vpn::jsonTruthy(info, "hosting");
    const Json* mobile = vpn::jsonTruthy(info, "mobile");
    const Json* proxyFlag = vpn::jsonTruthy(info, "proxy");
    if (hosting && hosting->truthy()) {
        kind = "datacenter"; risk = "yüksek";
        notes.push_back("ip-api bu IP'yi 'hosting' olarak işaretledi");
        return;
    }
    bool cloudLike = false;
    for (auto k : CLOUD_KEYWORDS) if (jt::contains(orgtext, k)) { cloudLike = true; break; }
    if (cloudLike) {
        kind = "datacenter"; risk = "yüksek";
        notes.push_back("kuruluş adı bulut/barındırma sağlayıcısına benziyor");
        return;
    }
    bool mobileLike = (mobile && mobile->truthy());
    if (!mobileLike)
        for (auto k : MOBILE_KEYWORDS) if (jt::contains(orgtext, k)) { mobileLike = true; break; }
    if (mobileLike) {
        kind = "mobil"; risk = "düşük-orta";
        return;
    }
    if (proxyFlag && proxyFlag->truthy()) {
        kind = "proxy"; risk = "yüksek";
        notes.push_back("herkese açık proxy olarak işaretlenmiş");
        return;
    }
    kind = "residential"; risk = "düşük";
}

static void printHelp() {
    printf("usage: %s [-h] [--proxy PROXY] [--json] [--version]\n\n", PROG);
    printf("IP/ASN/datacenter tespiti (bot filtrelerinin gözünden).\n\n");
    printf("options:\n");
    printf("  -h, --help     show this help message and exit\n");
    printf("  --proxy PROXY  http:// veya socks5:// — bu proxy arkasından görünüm\n");
    printf("  --json         yapılandırılmış JSON çıktısı\n");
    printf("  --version      show program's version number and exit\n");
}

int main(int argc, char** argv) {
    vpn::ignoreSigpipe();
    jt::CurlInit curlInit;
    jt::ArgParser ap(PROG, "IP/ASN/datacenter tespiti (bot filtrelerinin gözünden).");
    ap.add("--proxy", "str", "", false, "http:// veya socks5:// — bu proxy arkasından görünüm");
    ap.add("--json", "flag", "", false, "yapılandırılmış JSON çıktısı");
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "-h" || a == "--help") { printHelp(); return 0; }
    }
    ap.parse(argc, argv, VERSION);
    bool jsonOut = ap.hasFlag("json");
    std::string proxy = ap.get("proxy");

    jt::JsonPtr info;
    try {
        info = queryIpinfo(proxy);
    } catch (std::exception& e) {
        if (jsonOut) {
            auto o = Json::mkObj();
            o->set("ok", false);
            o->set("tool", PROG);
            o->set("error", e.what());
            std::cout << o->dumps() << "\n";
        } else {
            std::cerr << "HATA: " << e.what() << "\n";
        }
        return 1;
    }

    std::string kind, risk;
    std::vector<std::string> notes;
    classify(info.get(), kind, risk, notes);

    if (jsonOut) {
        auto o = Json::mkObj();
        o->set("ok", true);
        o->set("tool", PROG);
        o->set("version", VERSION);
        o->set("proxy", proxy);
        o->set("provider", vpn::jsonOrStr(info.get(), "_provider"));
        o->set("ip", vpn::cloneFirstTruthy(info.get(), { "query" }));
        o->set("country", vpn::cloneFirstTruthy(info.get(), { "country" }));
        o->set("city", vpn::cloneFirstTruthy(info.get(), { "city" }));
        o->set("isp", vpn::cloneFirstTruthy(info.get(), { "isp" }));
        o->set("org", vpn::cloneFirstTruthy(info.get(), { "org" }));
        o->set("asn", vpn::cloneFirstTruthy(info.get(), { "as" }));
        o->set("reverse", vpn::cloneFirstTruthy(info.get(), { "reverse" }));
        const Json* m = vpn::jsonTruthy(info.get(), "mobile");
        o->set("mobile", m != nullptr);  // python bool(info.get("mobile"))
        const Json* pf = vpn::jsonTruthy(info.get(), "proxy");
        o->set("flagged_proxy", pf != nullptr);
        const Json* hf = vpn::jsonTruthy(info.get(), "hosting");
        o->set("hosting", hf != nullptr);
        o->set("classification", kind);
        o->set("risk", risk);
        auto arr = Json::mkArr();
        for (auto& n : notes) arr->push(Json::mkStr(n));
        o->set("notes", std::move(arr));
        std::cout << Json::dumpsPretty(*o, 2) << "\n";
        return 0;
    }

    auto val = [&](const char* k) -> std::string {
        return vpn::jsonOrStr(info.get(), k);
    };
    std::cout << "=== IP / ÇIKIŞ GÖRÜNÜMÜ ===\n";
    std::cout << "IP        : " << val("query") << "\n";
    std::cout << "Konum     : " << val("country") << " / " << val("city")
              << "  (" << val("countryCode") << ")\n";
    std::cout << "ASN       : " << val("as") << "\n";
    std::cout << "Kuruluş   : " << val("org") << "\n";
    std::cout << "ISP       : " << val("isp") << "\n";
    if (!val("reverse").empty()) std::cout << "Ters DNS  : " << val("reverse") << "\n";
    const Json* mj = vpn::jsonTruthy(info.get(), "mobile");
    std::cout << "Mobil ağ  : " << (mj ? "evet" : "hayır") << "\n";
    const Json* pj = vpn::jsonTruthy(info.get(), "proxy");
    std::cout << "Proxy iş.: " << (pj ? "EVET" : "hayır") << "\n";
    const Json* hj = vpn::jsonTruthy(info.get(), "hosting");
    std::cout << "Datacenter: " << (hj ? "EVET" : "hayır") << "\n";
    std::cout << "\n";
    const char* verdict;
    if (kind == "datacenter")
        verdict = "DATA CENTER IP — bot filtreleri bu IP'den gelen otomatik istekleri "
                  "yoğun engeller (YouTube 'Login to confirm', Cloudflare 403). "
                  "Çözüm: VPN_GUIDE.md → Cloudflare WARP (wgcf) veya residential proxy.";
    else if (kind == "proxy")
        verdict = "HERKESE AÇIK PROXY — riskli kategori; birçok site doğrudan reddeder. "
                  "Özel/residential proxy tercih edin.";
    else if (kind == "mobil")
        verdict = "MOBİL AĞ — genelde datacenter'dan daha temiz görünür; yine de hız sınırlıdır.";
    else
        verdict = "RESIDENTIAL — temiz profil; bot filtreleri genelde sorun çıkarmaz.";
    std::cout << "SONUÇ: " << jt::toUpper(kind) << " (risk: " << risk << ")\n";
    for (auto& n : notes) std::cout << "  - " << n << "\n";
    std::cout << "  " << verdict << "\n";
    std::cout << "\n(kaynak: " << vpn::jsonOrStr(info.get(), "_provider") << ")\n";
    return 0;
}
