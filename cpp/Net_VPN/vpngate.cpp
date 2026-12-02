// vpngate.cpp — VPN Gate bedava VPN sunucu aracı (tek dosya, sıfır bağımlılık) v1.0.0
// Python vpngate.py'nin birebir C++ portu: list (filtre + json), get-config
// (base64 .ovpn üretimi), connect (openvpn teşhis + çağırma).
#include "vpn_common.hpp"
#include <iostream>

using namespace jt;
using vpn::padLeft;

static const char* PROG = "vpngate.py";
// Not: Python sürümünde de --version bayrağı yok (VERSION sabiti yalnızca docstring'de).

// Datacenter IP'ye kapalı olabilen kaynaklar (sırayla denenir)
static const char* API_CANDIDATES[] = {
    "https://www.vpngate.net/api/iphone/",
    "http://www.vpngate.net/api/iphone/",
    "http://www.vpngate.jp/api/iphone/",
};

struct Row {
    std::string HostName, IP;
    double Score = 0, Ping = 0, Speed = 0;
    std::string CountryLong, CountryShort, NumVpnSessions, Uptime, TotalUsers,
        TotalTraffic, LogType, Operator, Message, OpenVPN_ConfigData_Base64;
};

struct ToolError : std::runtime_error {
    int code;
    std::string hint;
    ToolError(int c, const std::string& m, const std::string& h = "")
        : std::runtime_error(m), code(c), hint(h) {}
};

// --------------------------------------------------------------------------- #
// API katmanı                                                                 #
// --------------------------------------------------------------------------- #
static std::string fetchCsv(const std::string& proxy, int timeoutSec) {
    std::string lastErr;
    for (auto api : API_CANDIDATES) {
        vpn::HttpRequest rq;
        rq.ua = "Mozilla/5.0 (Windows NT 10.0; Win64; x64)";
        rq.timeoutSec = timeoutSec;
        rq.proxy = proxy;
        std::string raw;
        try {
            vpn::HttpReply r = vpn::httpFetch(api, rq);
            raw = r.body;
        } catch (std::exception& e) {
            std::string msg = e.what();
            lastErr = std::string(api) + ": Exception: " + msg.substr(0, 150);
            continue;
        }
        bool startsStar = false;
        for (char c : raw) {
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v') continue;
            startsStar = (c == '*');
            break;
        }
        if (!startsStar) {
            lastErr = std::string(api) + ": HTML/engel sayfası döndü (" + std::to_string(raw.size()) + " bayt)";
            continue;
        }
        return raw;
    }
    throw ToolError(1, "VPN Gate API'ye erişilemedi: " + lastErr,
                    "Kaynak datacenter IP'lerinizi engelliyor olabilir: "
                    "--proxy http://... ile tekrar deneyin (doğrulanmış çözüm)");
}

// CSV satır ayrıştırıcı (Python csv.reader QUOTE_MINIMAL davranışı: tırnak,
// gömülü virgül, "" kaçışı)
static std::vector<std::string> csvLine(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    bool inQ = false;
    for (size_t i = 0; i < line.size(); i++) {
        char c = line[i];
        if (inQ) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; i++; }
                else inQ = false;
            } else {
                cur += c;
            }
        } else {
            if (c == '"') inQ = true;
            else if (c == ',') { out.push_back(cur); cur.clear(); }
            else cur += c;
        }
    }
    out.push_back(cur);
    return out;
}

static long long toInt(const std::string& v) {
    if (v.empty()) return 0;
    char* end = nullptr;
    long long r = strtoll(v.c_str(), &end, 10);
    return (end && *end == 0) ? r : 0;
}

static std::vector<Row> parseRows(const std::string& raw) {
    std::vector<std::string> lines;
    for (auto& l : jt::split(raw, '\n')) {
        std::string t = l;
        while (!t.empty() && (t.back() == '\r')) t.pop_back();  // splitlines karşılığı
        if (jt::trim(t).empty()) continue;
        lines.push_back(t);
    }
    if (!lines.empty() && jt::startsWith(lines[0], "*")) lines.erase(lines.begin());
    if (!lines.empty() && jt::startsWith(lines[0], "#")) lines.erase(lines.begin());
    std::vector<Row> rows;
    for (auto& line : lines) {
        if (jt::trim(line).empty()) continue;
        std::vector<std::string> r = csvLine(line);
        if (r.size() < 15) continue;
        Row d;
        d.HostName = r[0];
        d.IP = r[1];
        try { d.Score = std::stod(r[2]); } catch (...) { continue; }
        try { d.Ping = std::stod(r[3]); } catch (...) { continue; }
        try { d.Speed = std::stod(r[4]); } catch (...) { continue; }
        d.CountryLong = r[5];
        d.CountryShort = r[6];
        d.NumVpnSessions = r[7];
        d.Uptime = r[8];
        d.TotalUsers = r[9];
        d.TotalTraffic = r[10];
        d.LogType = r[11];
        d.Operator = r[12];
        d.Message = r[13];
        d.OpenVPN_ConfigData_Base64 = r[14];
        rows.push_back(std::move(d));
    }
    return rows;
}

static double pyRound1(double v) {  // Python round(x, 1) — yarımlarda çift sayıya yuvarlar
    return std::nearbyint(v * 10.0) / 10.0;
}

// --------------------------------------------------------------------------- #
// Alt komutlar                                                                #
// --------------------------------------------------------------------------- #
struct ListArgs {
    int top = 10;
    std::string country;
    double minSpeed = 0;
    std::string proxy;
    int timeout = 30;
    bool json = false;
};

static int cmdList(const ListArgs& a) {
    std::vector<Row> rows = parseRows(fetchCsv(a.proxy, a.timeout));
    if (!a.country.empty()) {
        std::string cu = jt::toUpper(a.country);
        std::vector<Row> f;
        for (auto& r : rows)
            if (cu == jt::toUpper(r.CountryShort) || cu == jt::toUpper(r.CountryLong)) f.push_back(r);
        rows = f;
    }
    if (a.minSpeed > 0) {
        std::vector<Row> f;
        for (auto& r : rows)
            if (r.Speed / 1e6 >= a.minSpeed) f.push_back(r);
        rows = f;
    }
    std::stable_sort(rows.begin(), rows.end(),
                     [](const Row& x, const Row& y) { return x.Speed > y.Speed; });
    if ((int)rows.size() > a.top) rows.resize((size_t)a.top);
    if (rows.empty())
        throw ToolError(1, "Filtreye uyan sunucu yok", "--country/--min-speed değerlerini gevşetin");
    if (a.json) {
        auto arr = Json::mkArr();
        int i = 1;
        for (auto& r : rows) {
            auto o = Json::mkObj();
            o->set("index", (long long)i++);
            o->set("host", r.HostName);
            o->set("ip", r.IP);
            o->set("country", r.CountryLong);
            o->set("country_code", r.CountryShort);
            o->set("ping_ms", r.Ping);
            o->set("speed_mbps", pyRound1(r.Speed / 1e6));
            o->set("sessions", toInt(r.NumVpnSessions));
            o->set("openvpn_config", !r.OpenVPN_ConfigData_Base64.empty());
            arr->push(std::move(o));
        }
        std::cout << Json::dumpsPretty(*arr, 2) << "\n";
    } else {
        std::string hdr = vpn::padLeft("#", 3) + " " + vpn::padRight("ÜLKE", 14) + " "
                        + vpn::padRight("IP", 16) + " " + vpn::padLeft("PING", 6) + " "
                        + vpn::padLeft("HIZ", 10) + " " + vpn::padLeft("OTURUM", 7) + "  HOST";
        std::cout << hdr << "\n" << std::string(74, '-') << "\n";
        int i = 1;
        char buf[96];
        for (auto& r : rows) {
            snprintf(buf, sizeof buf, "%5.0fm %8.1fM", r.Ping, r.Speed / 1e6);
            std::cout << vpn::padLeft(std::to_string(i++), 3) << " "
                      << vpn::padRight(vpn::utf8Trunc(r.CountryLong, 14), 14) << " "
                      << vpn::padRight(r.IP, 16) << " " << buf << " "
                      << vpn::padLeft(r.NumVpnSessions, 7) << "  " << r.HostName << "\n";
        }
        std::cout << "\nconfig için: python3 " << PROG << " get-config --index <#> --out dosya.ovpn\n";
    }
    return 0;
}

struct GetConfigArgs {
    int index = 1;
    std::string out, country, proxy;
    int timeout = 30;
};

static int cmdGetConfig(const GetConfigArgs& a) {
    std::vector<Row> rows = parseRows(fetchCsv(a.proxy, a.timeout));
    if (!a.country.empty()) {
        std::string cu = jt::toUpper(a.country);
        std::vector<Row> f;
        for (auto& r : rows)
            if (cu == jt::toUpper(r.CountryShort) || cu == jt::toUpper(r.CountryLong)) f.push_back(r);
        rows = f;
    }
    std::stable_sort(rows.begin(), rows.end(),
                     [](const Row& x, const Row& y) { return x.Speed > y.Speed; });
    if (a.index < 1 || a.index > (int)rows.size())
        throw ToolError(2, "--index 1.." + std::to_string(rows.size()) + " aralığında olmalı" +
                                (a.country.empty() ? "" : " (--country " + a.country + " filtresi sonrası)"));
    const Row& r = rows[(size_t)(a.index - 1)];
    const std::string& b64 = r.OpenVPN_ConfigData_Base64;
    if (b64.empty())
        throw ToolError(3, "Bu sunucunun config verisi yok", "list'ten başka sunucu seçin");
    std::string cfg;
    if (!vpn::b64decode(b64 + std::string((4 - b64.size() % 4) % 4, '='), cfg))
        throw ToolError(3, "config base64 çözülemedi: geçersiz karakter");
    jt::writeFile(a.out, cfg);
    std::vector<std::string> meta;
    for (auto& l : jt::split(cfg, '\n')) {
        if (jt::startsWith(l, "proto ") || jt::startsWith(l, "remote ") || jt::startsWith(l, "dev ") ||
            jt::startsWith(l, "cipher ") || jt::startsWith(l, "auth ")) {
            meta.push_back(jt::trim(l));
            if (meta.size() >= 5) break;
        }
    }
    std::cout << "Yazıldı: " << a.out << " (" << cfg.size() << " bayt)\n";
    std::cout << "Sunucu : " << r.HostName << " — " << r.CountryLong << " (" << r.IP << ")\n";
    std::cout << "Config :";
    for (size_t i = 0; i < meta.size(); i++) std::cout << (i ? " | " : " ") << meta[i];
    std::cout << "\n";
    std::cout << "Bağlanmak için: python3 " << PROG << " connect " << a.out << "\n";
    return 0;
}

static int cmdConnect(const std::string& file) {
    std::vector<std::string> problems;
    if (geteuid() != 0)
        problems.push_back("root değilsiniz (openvpn TUN cihazı açmak için root ister)");
    if (!vpn::fileExists("/dev/net/tun"))
        problems.push_back("/dev/net/tun YOK — konteyner/sandbox ortamı (VPN kurulamaz)");
    std::string ov = vpn::which("openvpn");
    if (ov.empty())
        problems.push_back("openvpn BİNARISI YOK — kurun: apt/dnf install openvpn");
    if (!problems.empty()) {
        std::cout << "=== BAĞLANMA ÖNÜNDEKİ ENGELLER ===\n";
        for (auto& p : problems) std::cout << "  - " << p << "\n";
        throw ToolError(3, "Bu ortamda OpenVPN bağlantısı kurulamaz (üstteki nedenler)",
                       "Bu aracı kendi makinenizde/VM'inizde root ile çalıştırın; "
                       "sandbox'ta IP değiştirmek için proxy kullanın "
                       "(AI_TOOLS/Net_VPN/proxy_test.py)");
    }
    std::cout << "openvpn başlatılıyor (15 sn...)...\n";
    vpn::ProcResult p = vpn::runCapture({ ov, "--config", file, "--connect-timeout", "15" }, 60);
    std::string out = p.out + p.err;
    if (out.size() > 800) out = out.substr(out.size() - 800);
    std::cout << out;
    if (p.timedOut) {
        fprintf(stderr, "HATA: openvpn 60 saniyede sonlanmadı (subprocess.TimeoutExpired)\n");
        return 1;
    }
    return p.rc;
}

// --------------------------------------------------------------------------- #
// CLI                                                                         #
// --------------------------------------------------------------------------- #
static void printUsageLine() {
    printf("usage: %s [-h] {list,get-config,connect} ...\n", PROG);
}

static void printHelp() {
    printUsageLine();
    printf("\nVPN Gate bedava VPN sunucu aracı (sıfır bağımlılık).\n\n");
    printf("positional arguments:\n");
    printf("  {list,get-config,connect}\n");
    printf("    list             sunucuları listele\n");
    printf("    get-config       .ovpn config dosyası üret\n");
    printf("    connect          openvpn ile bağlanmayı dene + teşhis\n\n");
    printf("options:\n");
    printf("  -h, --help         show this help message and exit\n\n");
    printf("Örnek: python3 %s list --top 10\n", PROG);
}

int main(int argc, char** argv) {
    vpn::ignoreSigpipe();
    jt::CurlInit curlInit;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "-h" || a == "--help") { printHelp(); return 0; }
    }
    if (argc < 2) {
        printUsageLine();
        fprintf(stderr, "%s: error: the following arguments are required: cmd\n", PROG);
        return 2;
    }
    std::string cmd = argv[1];
    int rest = 2;
    try {
        if (cmd == "list") {
            jt::ArgParser ap("vpngate.py list", "sunucuları listele");
            ap.add("--top", "int", "10", true, "en hızlı N sunucu (varsayılan 10)");
            ap.add("--country", "str", "", false, "ülke filtresi (kod veya ad: TR, DE, Japan)");
            ap.add("--min-speed", "double", "0", true, "min hız Mbps");
            ap.add("--proxy", "str", "", false, "http://... — API engelliyse çözüm (doğrulandı)");
            ap.add("--timeout", "int", "30", true, "");
            ap.add("--json", "flag", "", false, "");
            auto sa = vpn::splitSubArgs(argc, argv, rest, ap);
            if (!sa.pos.empty()) ap.error("fazla arguman: " + sa.pos[0]);
            vpn::parseOpts(ap, "vpngate.py list", sa.opts);
            ListArgs a;
            a.top = (int)ap.getInt("top");
            a.country = ap.get("country");
            a.minSpeed = ap.getDbl("min-speed");
            a.proxy = ap.get("proxy");
            a.timeout = (int)ap.getInt("timeout");
            a.json = ap.hasFlag("json");
            return cmdList(a);
        }
        if (cmd == "get-config") {
            jt::ArgParser ap("vpngate.py get-config", ".ovpn config dosyası üret");
            ap.add("--index", "int", "", false, "list'teki sıra numarası");
            ap.add("--out", "str", "", false, "çıktı .ovpn yolu");
            ap.add("--country", "str", "", false, "ülke filtresi (index bu filtre sonrası sayılır)");
            ap.add("--proxy", "str", "", false, "http://... ile indir");
            ap.add("--timeout", "int", "30", true, "");
            auto sa = vpn::splitSubArgs(argc, argv, rest, ap);
            if (!sa.pos.empty()) ap.error("fazla arguman: " + sa.pos[0]);
            vpn::parseOpts(ap, "vpngate.py get-config", sa.opts);
            if (!ap.has("index")) {
                printUsageLine();
                fprintf(stderr, "vpngate.py: error: the following arguments are required: --index\n");
                return 2;
            }
            if (!ap.has("out")) {
                printUsageLine();
                fprintf(stderr, "vpngate.py: error: the following arguments are required: --out\n");
                return 2;
            }
            GetConfigArgs a;
            a.index = (int)ap.getInt("index");
            a.out = ap.get("out");
            a.country = ap.get("country");
            a.proxy = ap.get("proxy");
            a.timeout = (int)ap.getInt("timeout");
            return cmdGetConfig(a);
        }
        if (cmd == "connect") {
            jt::ArgParser ap("vpngate.py connect", "openvpn ile bağlanmayı dene + teşhis");
            ap.addPos("file", ".ovpn dosyası");
            auto sa = vpn::splitSubArgs(argc, argv, rest, ap);
            if (sa.pos.size() != 1)
                ap.error(sa.pos.empty() ? "eksik arguman(lar)" : "fazla arguman: " + sa.pos[1]);
            if (!sa.opts.empty()) ap.error("bilinmeyen secenek: " + sa.opts[0]);
            return cmdConnect(sa.pos[0]);
        }
        printUsageLine();
        fprintf(stderr, "%s: error: argument cmd: invalid choice: '%s' "
                        "(choose from 'list', 'get-config', 'connect')\n", PROG, cmd.c_str());
        return 2;
    } catch (ToolError& e) {
        std::cerr << "HATA (exit " << e.code << "): " << e.what() << "\n";
        if (!e.hint.empty()) std::cerr << "Çözüm: " << e.hint << "\n";
        return e.code;
    }
    return 0;
}
