// yt_net.cpp — panel yardımcı uygulama katmanı: dizin/stamp, stdout yakalama,
// UA çözümü (parite/özel/kimlik), kimlik üreteci, IP kontrolü (ip-api →
// ipwho.is düşüş yedeği), stealth GET, künye/transkript/beğeni sarmalayıcıları.
#include "panel_core.hpp"
#include "Net_Stealth/identity_core.hpp"

#include <sys/stat.h>
#include <cstdlib>
#include <ctime>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <dirent.h>
#include <unistd.h>
#endif

namespace ytp {

// ------------------------------------------------------------------ paths
std::string exeDir() {
#ifdef _WIN32
    char buf[MAX_PATH];
    DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return ".";
    std::string p(buf, n);
    size_t sl = p.rfind('\\');
    return sl == std::string::npos ? "." : p.substr(0, sl);
#else
    char buf[4096];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof buf - 1);
    if (n <= 0) return ".";
    buf[n] = 0;
    std::string p(buf);
    size_t sl = p.rfind('/');
    return sl == std::string::npos ? "." : p.substr(0, sl);
#endif
}

std::string jobsDir() {
    static std::string dir;
    if (!dir.empty()) return dir;
    dir = exeDir() + "/panel_jobs";
#ifdef _WIN32
    _mkdir(dir.c_str());
#else
    mkdir(dir.c_str(), 0755);
#endif
    return dir;
}

std::string nowStamp() {
    time_t t = time(nullptr);
    struct tm tmv;
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char buf[32];
    strftime(buf, sizeof buf, "%Y%m%d_%H%M%S", &tmv);
    return buf;
}

// dizindeki dosyaları adıyla listele (suffix ile biter) — taşınabilir
std::vector<std::string> listDirFiles(const std::string& dir, const std::string& suffix) {
    std::vector<std::string> out;
#ifdef _WIN32
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA((dir + "\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return out;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        std::string name = fd.cFileName;
        if (name.size() >= suffix.size() &&
            (suffix.empty() || name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0))
            out.push_back(name);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
#else
    DIR* d = opendir(dir.c_str());
    if (!d) return out;
    struct dirent* e;
    while ((e = readdir(d))) {
        std::string name = e->d_name;
        if (name == "." || name == "..") continue;
        std::string full = dir + "/" + name;
        struct stat stv;
        if (stat(full.c_str(), &stv) != 0 || !S_ISREG(stv.st_mode)) continue;
        if (name.size() >= suffix.size() &&
            (suffix.empty() || name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0))
            out.push_back(name);
    }
    closedir(d);
#endif
    return out;
}

// -------------------------------------------------------- stdout yakalama
std::string captureStdout(const std::function<int()>& fn) {
    static std::mutex mx;
    std::lock_guard<std::mutex> g(mx);
    std::string tmp = jobsDir() + "/_stdout_cap.txt";
    fflush(stdout);
#ifdef _WIN32
    int saved = _dup(1);
    FILE* nf = freopen(tmp.c_str(), "wb", stdout);
    (void)nf;
    int rc = fn();
    fflush(stdout);
    _dup2(saved, 1);
    _close(saved);
#else
    int saved = dup(1);
    FILE* nf = freopen(tmp.c_str(), "wb", stdout);
    (void)nf;
    int rc = fn();
    fflush(stdout);
    dup2(saved, 1);
    close(saved);
#endif
    (void)rc;
    std::string data;
    try { data = jt::readFile(tmp); } catch (...) {}
    remove(tmp.c_str());
    return data;
}

// ------------------------------------------------------------------ UA
std::string resolveUa(const std::string& uaMode, const std::string& uaText,
                      const std::string& seedKey) {
    static const char* PARITY_UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                                   "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36";
    if (uaMode == "custom" && !jt::trim(uaText).empty()) return jt::trim(uaText);
    if (uaMode == "identity") {
        try {
            auto id = jt::generateIdentity(nullptr, nullptr, nullptr, 0, false, {});
            const jt::Json* h = id ? id->get("nav_headers") : nullptr;
            if (h) {
                const jt::Json* ua = h->get("User-Agent");
                if (ua && !ua->asStr().empty()) return ua->asStr();
            }
        } catch (...) {}
    }
    (void)seedKey;
    return PARITY_UA;
}

jt::JsonPtr generateIdentityPanel(const std::string& browser, const std::string& os,
                                  const std::string& locale, long long seed) {
    std::map<std::string, std::string> versions;
    if (browser.empty() || browser == "auto") {
        try { versions = jt::fetchLatestVersions(4000); } catch (...) {}
    }
    const std::string* bp = !browser.empty() && browser != "auto" ? &browser : nullptr;
    const std::string* op = !os.empty() && os != "auto" ? &os : nullptr;
    const std::string* lp = !locale.empty() ? &locale : nullptr;
    bool hasSeed = seed != 0;
    auto ident = jt::generateIdentity(bp, op, lp, seed, hasSeed, versions);
    return ident;
}

// --------------------------------------------------------------- IP kontrol
jt::JsonPtr ipCheck(const std::string& proxy) {
    auto out = jt::Json::mkObj();
    auto norm = [&](jt::JsonPtr d, const std::string& src) -> jt::JsonPtr {
        auto r = jt::Json::mkObj();
        r->set("source", src);
        std::string ip = jt::S(d->get("query"));
        if (ip.empty()) ip = jt::S(d->get("ip"));
        r->set("ip", ip);
        r->set("country", jt::S(d->get("country")));
        r->set("country_code", jt::S(d->get("countryCode")));
        r->set("city", jt::S(d->get("city")));
        r->set("isp", jt::S(d->get("isp")));
        r->set("org", jt::S(d->get("org")));
        std::string as = jt::S(d->get("as"));
        if (as.empty()) as = jt::S(d->get("connection")) != "" ? "" : "";
        if (as.empty()) {
            const jt::Json* conn = d->get("connection");
            if (conn && conn->isObj() && conn->get("asn")) as = jt::S(conn->get("asn")) + " " + jt::S(conn->get("org"));
        }
        r->set("as", as);
        bool hosting = false, proxyFlag = false, mobile = false;
        const jt::Json* h = d->get("hosting");
        const jt::Json* pf = d->get("proxy");
        const jt::Json* mf = d->get("mobile");
        if (h && h->isBool()) hosting = h->b;
        if (pf && pf->isBool()) proxyFlag = pf->b;
        if (mf && mf->isBool()) mobile = mf->b;
        // ipwho.is: type alanı
        std::string type = jt::S(d->get("type"));
        if (type == "datacenter" || type == "hosting") hosting = true;
        r->set("hosting", hosting);
        r->set("proxy", proxyFlag);
        r->set("mobile", mobile);
        r->set("flag", (hosting || proxyFlag) ? "riskli" : "temiz");
        return r;
    };
    try {
        jt::HttpClient cli("http://ip-api.com", nullptr, nullptr,
                           "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                           "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", 12000, proxy);
        auto [code, raw] = cli.get("http://ip-api.com/json/?fields=status,query,country,"
                                   "countryCode,city,isp,org,as,mobile,proxy,hosting", 12000);
        if (code == 200 && !raw.empty()) {
            auto d = jt::Json::parse(raw);
            out->set("ok", true);
            out->set("info", norm(std::move(d), "ip-api.com"));
            out->set("proxy_used", !proxy.empty());
            return out;
        }
    } catch (...) {}
    try {
        jt::HttpClient cli("https://ipwho.is", nullptr, nullptr,
                           "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                           "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", 12000, proxy);
        auto [code, raw] = cli.get("https://ipwho.is/", 12000);
        if (code == 200 && !raw.empty()) {
            auto d = jt::Json::parse(raw);
            out->set("ok", true);
            out->set("info", norm(std::move(d), "ipwho.is"));
            out->set("proxy_used", !proxy.empty());
            return out;
        }
    } catch (...) {}
    out->set("ok", false);
    out->set("error", "IP sorgusu başarısız (proxy yanıt vermiyor olabilir)");
    out->set("proxy_used", !proxy.empty());
    return out;
}

// ------------------------------------------------------------- stealth GET
jt::JsonPtr stealthFetch(const std::string& url, const std::string& proxy,
                         const std::string& browser, const std::string& os,
                         const std::string& locale, long timeoutSec) {
    auto out = jt::Json::mkObj();
    try {
        auto ident = generateIdentityPanel(browser, os, locale, 0);
        auto headers = jt::Json::mkObj();
        const jt::Json* nh = ident ? ident->get("nav_headers") : nullptr;
        std::string ua;
        if (nh && nh->isObj()) {
            for (auto& kv : nh->obj) {
                std::string v = kv.second ? kv.second->asStr() : "";
                if (!v.empty()) headers->set(kv.first, v);
            }
            const jt::Json* u = nh->get("User-Agent");
            if (u) ua = u->asStr();
        }
        // GET — HttpClient ham get (SslCore/curl + proxy)
        jt::HttpClient cli(url, nullptr, nullptr, ua.empty() ? std::string(
                               "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                               "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36") : ua,
                           (long)(timeoutSec * 1000), proxy);
        auto [code, body] = cli.get(url, (long)(timeoutSec * 1000));
        out->set("ok", code == 200);
        out->set("http", (long long)code);
        out->set("identity", ident ? ident->clone() : jt::Json::mkNull());
        out->set("headers_sent", std::move(headers));
        out->set("bytes", (long long)body.size());
        out->set("body_preview", body.substr(0, 4000));
        return out;
    } catch (std::exception& e) {
        out->set("ok", false);
        out->set("error", e.what());
        return out;
    }
}

// ------------------------------------------------------------- klip kesme
// v1.5.0 GODMOD: indirilmiş/önbellek video dosyasını ffmpeg ile A→B arası
// keser (yeniden kodlama YOK — -c copy: saniyeler sürer). ffmpeg yoksa UI
// tarayıcı kaydına (MediaRecorder) düşer. popen her iki platformda çalışır.
#ifdef _WIN32
#define POPEN  _popen
#define PCLOSE _pclose
#else
#define POPEN  popen
#define PCLOSE pclose
#endif

static std::string runCapture(const std::string& cmd, int* exitCode) {
    FILE* p = POPEN(cmd.c_str(), "r");
    if (!p) { if (exitCode) *exitCode = -1; return ""; }
    std::string out;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, p)) > 0) out.append(buf, n);
    int rc = PCLOSE(p);
    if (exitCode) *exitCode = rc;
    return out;
}

static bool ffmpegAvailable() {
    int rc = -1;
    std::string out = runCapture("ffmpeg -version 2>&1", &rc);
    return rc == 0 && jt::contains(out, "ffmpeg");
}

jt::JsonPtr clipProbe() {
    auto j = jt::Json::mkObj();
    bool has = ffmpegAvailable();
    j->set("ok", true);
    j->set("has_ffmpeg", has);
    if (has) {
        int rc = -1;
        std::string v = runCapture("ffmpeg -version 2>&1", &rc);
        size_t nl = v.find('\n');
        j->set("version", jt::trim(nl == std::string::npos ? v : v.substr(0, nl)));
    }
    return j;
}

// jobOrVidItag: "job:<id>" (bitmiş indirme) ya da "gcache:<vid>:<itag>" (önbellek)
jt::JsonPtr clipExport(const std::string& jobOrVidItag, double aSec, double bSec,
                       const std::string& hint) {
    auto j = jt::Json::mkObj();
    (void)hint;
    if (!ffmpegAvailable()) {
        j->set("ok", false);
        j->set("error", "ffmpeg kurulu değil — tarayıcı kaydı (webm) kullan");
        return j;
    }
    if (aSec < 0) aSec = 0;
    if (bSec <= aSec) {
        j->set("ok", false);
        j->set("error", "geçersiz aralık: B, A'dan büyük olmalı");
        return j;
    }
    // kaynak dosyayı bul: file:<panel_jobs altında tam yol> | gcache:<vid>:<itag>
    std::string src;
    if (jt::startsWith(jobOrVidItag, "file:")) {
        std::string fp = jobOrVidItag.substr(5);
        // GÜVENLİK: yalnız panel_jobs klasörü altındaki dosyalar kesilebilir
        if (!jt::startsWith(fp, jobsDir() + "/") && fp != jobsDir()) {
            j->set("ok", false);
            j->set("error", "izin verilmeyen dosya yolu");
            return j;
        }
        struct stat stv;
        if (stat(fp.c_str(), &stv) != 0 || stv.st_size < 1024) {
            j->set("ok", false);
            j->set("error", "dosya bulunamadı (ya da çok küçük)");
            return j;
        }
        src = fp;
    } else if (jt::startsWith(jobOrVidItag, "gcache:")) {
        std::string rest = jobOrVidItag.substr(7);
        size_t c1 = rest.find(':');
        if (c1 == std::string::npos) { j->set("ok", false); j->set("error", "gcache anahtarı bozuk"); return j; }
        std::string vid = rest.substr(0, c1);
        std::string sid = rest.substr(c1 + 1);
        for (auto& f : listDirFiles(gcacheDir(), "")) {
            // <vid>_<sid>.<ext>
            if (jt::startsWith(f, vid + "_" + sid + ".")) { src = gcacheDir() + "/" + f; break; }
        }
        if (src.empty()) { j->set("ok", false); j->set("error", "önbellek dosyası bulunamadı: " + vid + " biçim " + sid); return j; }
    } else {
        j->set("ok", false);
        j->set("error", "bilinmeyen kaynak (job: ya da gcache:)");
        return j;
    }
    // çıkış klasörü
    std::string clipsDir = jobsDir() + "/clips";
#ifdef _WIN32
    _mkdir(clipsDir.c_str());
#else
    mkdir(clipsDir.c_str(), 0755);
#endif
    std::string stamp = nowStamp();
    std::string out = clipsDir + "/klip_" + stamp + ".mp4";
    char aBuf[32], bBuf[32];
    snprintf(aBuf, sizeof aBuf, "%.3f", aSec);
    snprintf(bBuf, sizeof bBuf, "%.3f", bSec);
    // -c copy: yeniden kodlama yok (keyframe hizalı, saniyeler sürer);
    // tırnak kaçışı: dosya adları panel_jobs içinde (boşluksuz) ama yine de güvenli
    std::string cmd = "ffmpeg -y -nostdin -loglevel error -ss " + std::string(aBuf) +
                      " -to " + std::string(bBuf) + " -i \"" + src + "\" -c copy \"" + out + "\" 2>&1";
    int rc = -1;
    std::string cap = runCapture(cmd, &rc);
    long long sz = 0;
    struct stat stv;
    if (stat(out.c_str(), &stv) == 0) sz = stv.st_size;
    if (rc != 0 || sz < 1024) {
        // copy modu keyframe'lere takıldıysa yeniden kodlamayla dene (-q hızlı)
        std::string cmd2 = "ffmpeg -y -nostdin -loglevel error -ss " + std::string(aBuf) +
                           " -i \"" + src + "\" -t " + std::string(bBuf) +
                           " -c:v libx264 -preset veryfast -crf 20 -c:a aac \"" + out + "\" 2>&1";
        rc = -1;
        cap = runCapture(cmd2, &rc);
        sz = 0;
        if (stat(out.c_str(), &stv) == 0) sz = stv.st_size;
        if (rc != 0 || sz < 1024) {
            j->set("ok", false);
            j->set("error", "ffmpeg kesemedi: " + jt::trim(cap.substr(0, 300)));
            return j;
        }
    }
    j->set("ok", true);
    j->set("file", "klip_" + stamp + ".mp4");
    j->set("size", sz);
    return j;
}

}  // namespace ytp
