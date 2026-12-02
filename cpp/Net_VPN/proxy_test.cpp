// proxy_test.cpp — proxy listesi test aracı (tek dosya) v1.0.0
// Python proxy_test.py'nin birebir C++ portu: her proxy için curl alt işlemi
// (erişim + kimlik + hız), iş parçacığı havuzu, sıralı tablo, hata dağılımı,
// --list/--download bedava liste kaynakları, --json çıktısı.
#include "vpn_common.hpp"
#include <atomic>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <thread>

using namespace jt;
using vpn::padLeft;

static const char* VERSION = "1.0.0";
static const char* PROG = "proxy_test.py";
static const char* TARGET = "http://ip-api.com/json/?fields=status,query,country,city,org,hosting,proxy";

static const char* FREE_LISTS[] = {
    "https://raw.githubusercontent.com/monosans/proxy-list/main/proxies/http.txt",
    "https://raw.githubusercontent.com/monosans/proxy-list/main/proxies/socks5.txt",
    "https://raw.githubusercontent.com/TheSpeedX/PROXY-List/master/http.txt",
    "https://raw.githubusercontent.com/proxifly/free-proxy-list/main/proxies/all/data.txt",
};

static std::string normalize(const std::string& p) {
    std::string r = jt::trim(p);
    if (r.empty() || jt::startsWith(r, "#")) return "";
    if (r.find("://") == std::string::npos) r = "http://" + r;
    return r;
}

// Python d.get(k) sonucunun str/null karşılığı (tablo: str(None) → "None")
struct JsonStr { bool present = false; std::string s; };

// Tek proxy testi: (proxy, ok, detay dict'i veya hata mesajı, gecikme ms)
struct TestOutcome {
    std::string proxy;
    bool ok = false;
    // ok=true: exit_ip/country/city/org/hosting/flagged_proxy alanları
    JsonStr exitIp, country, city;         // null olabilir (python d.get(k))
    std::string org;                       // (d.get("org") or "")[:32]
    bool hosting = false, flaggedProxy = false;
    std::string errMsg;  // ok=false
    long long ms = 0;
};

static TestOutcome testOne(const std::string& proxy, double timeoutSec) {
    TestOutcome o;
    o.proxy = proxy;
    auto t0 = std::chrono::steady_clock::now();
    auto elapsedMs = [&]() {
        return (long long)(std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() * 1000);
    };
    std::vector<std::string> cmd = { "curl", "-sS", "-m", std::to_string((long long)timeoutSec),
                                    "--compressed", "-x", proxy, "-H", "User-Agent: Mozilla/5.0",
                                    "-w", "\n__C__%{http_code}", TARGET };
    vpn::ProcResult p = vpn::runCapture(cmd, timeoutSec + 8);
    if (p.timedOut) {
        o.errMsg = "zaman asimi";
        o.ms = elapsedMs();
        return o;
    }
    o.ms = elapsedMs();
    std::string body = p.out;
    if (p.rc != 0 || body.find("__C__") == std::string::npos) {
        std::vector<std::string> errLines = jt::split(jt::trim(p.err), '\n');
        // python: err[-1][:60] (boşsa curl rc)
        std::string msg = errLines.empty() ? "" : errLines.back().substr(0, 60);
        if (msg.empty()) msg = "curl rc=" + std::to_string(p.rc);
        o.errMsg = msg;
        return o;
    }
    // code = son __C__ sonrası; body = öncesi
    size_t sep = body.rfind("\n__C__");
    long code = 0;
    {
        std::string tail = body.substr(body.rfind("__C__") + 5);
        code = tail.empty() ? 0 : atoll(tail.c_str());
    }
    body = body.substr(0, sep);
    if (code != 200 || !jt::startsWith(jt::trim(body), "{")) {
        o.errMsg = "HTTP " + std::to_string(code);
        return o;
    }
    jt::JsonPtr d;
    try {
        d = Json::parse(body);
    } catch (std::exception&) {
        o.errMsg = "bozuk yanit";
        return o;
    }
    const Json* st = d->get("status");
    if (!st || !st->isStr() || st->s != "success") {
        std::string m = S(d->get("message"), "hata");
        o.errMsg = "yanit: " + m;
        return o;
    }
    o.ok = true;
    if (const Json* q = vpn::jsonTruthy(d.get(), "query")) { o.exitIp.present = true; o.exitIp.s = vpn::pyValStr(q); }
    if (const Json* c = vpn::jsonTruthy(d.get(), "country")) { o.country.present = true; o.country.s = vpn::pyValStr(c); }
    if (const Json* c = vpn::jsonTruthy(d.get(), "city")) { o.city.present = true; o.city.s = vpn::pyValStr(c); }
    o.org = vpn::jsonOrStr(d.get(), "org").substr(0, 32);
    const Json* hj = vpn::jsonTruthy(d.get(), "hosting");
    o.hosting = hj != nullptr;
    const Json* pj = vpn::jsonTruthy(d.get(), "proxy");
    o.flaggedProxy = pj != nullptr;
    return o;
}

static void printHelp() {
    printf("usage: %s [-h] [--file FILE] [--top TOP] [--timeout TIMEOUT] [--workers WORKERS]\n", PROG);
    printf("                     [--list] [--download DOWNLOAD] [--json] [--version]\n");
    printf("                     [proxies ...]\n\n");
    printf("Proxy listesi test aracı (erişim + kimlik + hız).\n\n");
    printf("positional arguments:\n");
    printf("  proxies              proxy'ler (scheme://sunucu:port)\n\n");
    printf("options:\n");
    printf("  -h, --help           show this help message and exit\n");
    printf("  --file FILE          proxy listesi dosyası (satır başına bir proxy)\n");
    printf("  --top TOP            en hızlı N taneyi göster\n");
    printf("  --timeout TIMEOUT    proxy başına saniye\n");
    printf("  --workers WORKERS    paralel test sayısı\n");
    printf("  --list               bilinen bedava liste kaynakları\n");
    printf("  --download DOWNLOAD  bedava listeleri indirip bu dosyaya yaz (test sonrası)\n");
    printf("  --json               JSON çıktısı\n");
    printf("  --version            show program's version number and exit\n\n");
    printf("Örnek: python3 %s --file proxies.txt --top 10\n", PROG);
}

int main(int argc, char** argv) {
    vpn::ignoreSigpipe();
    jt::CurlInit curlInit;
    jt::ArgParser ap(PROG, "Proxy listesi test aracı (erişim + kimlik + hız).");
    ap.addPos("proxies", "proxy'ler (scheme://sunucu:port)", true);
    ap.add("--file", "str", "", false, "proxy listesi dosyası (satır başına bir proxy)");
    ap.add("--top", "int", "20", true, "en hızlı N taneyi göster");
    ap.add("--timeout", "double", "8.0", true, "proxy başına saniye");
    ap.add("--workers", "int", "30", true, "paralel test sayısı");
    ap.add("--list", "flag", "", false, "bilinen bedava liste kaynakları");
    ap.add("--download", "str", "", false, "bedava listeleri indirip bu dosyaya yaz (test sonrası)");
    ap.add("--json", "flag", "", false, "JSON çıktısı");
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "-h" || a == "--help") { printHelp(); return 0; }
    }
    ap.parse(argc, argv, VERSION);

    if (ap.hasFlag("list")) {
        std::cout << "Bilinen güncel bedava proxy listeleri:\n";
        for (auto u : FREE_LISTS) std::cout << "  " << u << "\n";
        return 0;
    }

    std::vector<std::string> proxies;
    for (auto& p : ap.getList("proxies")) {
        std::string n = normalize(p);
        if (!n.empty()) proxies.push_back(n);
    }
    if (ap.has("file")) {
        for (auto& l : jt::split(jt::readFile(ap.get("file")), '\n')) {
            std::string n = normalize(l);
            if (!n.empty()) proxies.push_back(n);
        }
    }
    if (ap.has("download")) {
        int total = 0;
        {
            FILE* out = fopen(ap.get("download").c_str(), "wb");
            if (!out) {
                std::cerr << "HATA: dosya yazılamadı: " << ap.get("download") << "\n";
                return 1;
            }
            for (auto url : FREE_LISTS) {
                try {
                    vpn::ProcResult p = vpn::runCapture({ "curl", "-sS", "-m", "25", url }, 30);
                    if (p.timedOut)
                        throw std::runtime_error("zaman aşımı (subprocess.TimeoutExpired)");
                    std::vector<std::string> lines;
                    for (auto& l : jt::split(p.out, '\n')) {
                        std::string t = jt::trim(l);
                        if (!t.empty()) lines.push_back(t);
                    }
                    for (size_t i = 0; i < lines.size(); i++) {
                        if (i) fputc('\n', out);
                        fputs(lines[i].c_str(), out);
                    }
                    if (!lines.empty()) fputc('\n', out);
                    total += (int)lines.size();
                    std::cerr << "  " << vpn::padLeft(std::to_string(lines.size()), 5) << "  " << url << "\n";
                } catch (std::exception& e) {
                    std::cerr << "  hata  " << url << ": " << e.what() << "\n";
                }
            }
            fclose(out);
        }
        if (total > 0) {
            proxies.clear();
            for (auto& l : jt::split(jt::readFile(ap.get("download")), '\n')) {
                std::string n = normalize(l);
                if (!n.empty()) proxies.push_back(n);
            }
        }
        std::cerr << "indirildi: " << total << " proxy -> " << ap.get("download") << "\n";
    }

    if (proxies.empty()) {
        printf("usage: %s [-h] [--file FILE] [--top TOP] [--timeout TIMEOUT]\n", PROG);
        printf("                     [--workers WORKERS] [--list] [--download DOWNLOAD] [--json] [--version]\n");
        printf("                     [proxies ...]\n");
        std::cerr << "\nHATA: proxy verilmedi (argüman, --file veya --download)\n";
        return 2;
    }

    // yinelenenleri at (sıra korunur)
    {
        std::vector<std::string> uniq;
        std::map<std::string, bool> seen;
        for (auto& p : proxies)
            if (!seen.count(p)) { seen[p] = true; uniq.push_back(p); }
        proxies = uniq;
    }
    double timeoutSec = ap.getDbl("timeout");
    std::cerr << proxies.size() << " proxy test ediliyor (timeout "
              << jt::Json::fmtDbl(timeoutSec) << "s)...\n";

    // ---- iş parçacığı havuzu (Python ThreadPoolExecutor karşılığı) ----
    int workers = (int)ap.getInt("workers");
    if (workers < 1) workers = 1;
    if ((size_t)workers > proxies.size()) workers = (int)proxies.size();
    std::vector<TestOutcome> results;
    results.resize(proxies.size());
    std::atomic<size_t> next(0), done(0);
    std::mutex resM, logM;
    {
        std::vector<std::thread> pool;
        for (int w = 0; w < workers; w++) {
            pool.emplace_back([&]() {
                while (true) {
                    size_t i = next.fetch_add(1);
                    if (i >= proxies.size()) return;
                    TestOutcome o = testOne(proxies[i], timeoutSec);
                    {
                        std::lock_guard<std::mutex> g(resM);
                        results[i] = std::move(o);
                    }
                    size_t d = ++done;
                    if (d % 25 == 0 || d == proxies.size()) {
                        std::lock_guard<std::mutex> g(logM);
                        size_t okN = 0;
                        for (auto& r : results) if (r.ok) okN++;
                        std::cerr << "  ... " << d << "/" << proxies.size()
                                  << " (çalışan: " << okN << ")\n";
                    }
                }
            });
        }
        for (auto& t : pool) t.join();
    }

    std::vector<TestOutcome> okResults;
    std::vector<TestOutcome> failResults;
    for (auto& r : results) (r.ok ? okResults : failResults).push_back(r);
    std::sort(okResults.begin(), okResults.end(),
              [](const TestOutcome& a, const TestOutcome& b) { return a.ms < b.ms; });
    long long top = ap.getInt("top");

    if (ap.hasFlag("json")) {
        auto o = Json::mkObj();
        o->set("ok", true);
        o->set("tool", PROG);
        o->set("version", VERSION);
        o->set("tested", (long long)proxies.size());
        o->set("alive", (long long)okResults.size());
        auto best = Json::mkArr();
        for (size_t i = 0; i < (size_t)top && i < okResults.size(); i++) {
            auto& r = okResults[i];
            auto b = Json::mkObj();
            b->set("proxy", r.proxy);
            b->set("latency_ms", r.ms);
            b->set("exit_ip", r.exitIp.present ? Json::mkStr(r.exitIp.s) : Json::mkNull());
            b->set("country", r.country.present ? Json::mkStr(r.country.s) : Json::mkNull());
            b->set("city", r.city.present ? Json::mkStr(r.city.s) : Json::mkNull());
            b->set("org", r.org);
            b->set("hosting", r.hosting);
            b->set("flagged_proxy", r.flaggedProxy);
            best->push(std::move(b));
        }
        o->set("best", std::move(best));
        std::cout << Json::dumpsPretty(*o, 2) << "\n";
        return 0;
    }

    std::cout << "\n=== ÇALIŞANLAR: " << okResults.size() << "/" << proxies.size()
              << " (gecikmeye göre) ===\n";
    std::cout << vpn::padLeft("#", 3) << " " << vpn::padLeft("ms", 6) << "  "
              << vpn::padRight("PROXY", 44) << " " << vpn::padRight("ÇIKIŞ IP", 16) << " "
              << vpn::padRight("ÜLKE", 4) << " TİP\n";
    std::cout << std::string(90, '-') << "\n";
    for (size_t i = 0; i < (size_t)top && i < okResults.size(); i++) {
        auto& r = okResults[i];
        std::string tip = r.hosting ? "DC" : (r.flaggedProxy ? "PROXY" : "temiz");
        std::cout << vpn::padLeft(std::to_string(i + 1), 3) << " " << vpn::padLeft(std::to_string(r.ms), 6)
                  << "  " << vpn::padRight(r.proxy, 44) << " "
                  << vpn::padRight(r.exitIp.present ? r.exitIp.s : std::string("None"), 16) << " "
                  << vpn::padRight(vpn::utf8Trunc(r.country.present ? r.country.s : std::string("None"), 4), 4)
                  << " " << tip << "\n";
    }
    if ((long long)okResults.size() > top)
        std::cout << "... ve " << okResults.size() - (size_t)top << " çalışan proxy daha (--top ile artırın)\n";

    // hata dağılımı (Python Counter.most_common(5))
    {
        std::vector<std::pair<std::string, long long>> kinds;
        for (auto& r : failResults) {
            std::string k = r.errMsg.substr(0, 30);
            bool found = false;
            for (auto& kv : kinds)
                if (kv.first == k) { kv.second++; found = true; break; }
            if (!found) kinds.push_back({ k, 1 });
        }
        std::stable_sort(kinds.begin(), kinds.end(),
                         [](auto& a, auto& b) { return a.second > b.second; });
        if (!kinds.empty()) {
            std::string rep = "{";
            for (size_t i = 0; i < kinds.size() && i < 5; i++) {
                if (i) rep += ", ";
                rep += vpn::pyRepr(kinds[i].first) + ": " + std::to_string(kinds[i].second);
            }
            rep += "}";
            std::cout << "\nÖlü proxy hata dağılımı: " << rep << "\n";
        }
    }
    if (!okResults.empty()) {
        std::cout << "\nNot: 'DC' = datacenter çıkışı (bot filtreleri yine engelleyebilir);\n";
        std::cout << "'temiz' = datacenter değil. YouTube gibi sert engelli servisler için\n";
        std::cout << "bkz. VPN_GUIDE.md (WARP/wgcf veya residential proxy).\n";
    }
    return 0;
}
