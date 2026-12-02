// identity_core.hpp — tutarli, gercekci tarayici kimligi ureteci (C++ portu)
// Python identity.py: agirlikli rastgele tarayici/isletim sistemi secimi,
// gercekci UA + sec-ch-ua + sec-fetch baslik setleri, ekran/cekirdek/bellek,
// yerel ayar/saat dilimi, canli surum sorgulamasi (Chrome/Firefox).
#pragma once
#include "common/httpx.hpp"
#include "common/util.hpp"
#include <map>
#include <random>
#include <string>
#include <vector>

namespace jt {

struct Screen { int w, h; };

struct PlatformDef {
    const char* uaPlatform;      // nullptr = model bazli uretilir
    const char* chPlatform;
    std::vector<Screen> screens;
    std::vector<double> dpr;
    std::vector<int> cores;
    std::vector<int> memory;
    bool mobile;
    std::vector<const char*> tz;
    std::vector<const char*> androidVersions;
    std::vector<const char*> models;
    std::vector<const char*> iosVersions;
};

inline const std::map<std::string, PlatformDef>& platforms() {
    static const std::map<std::string, PlatformDef> m{
        {"windows", {"Windows NT 10.0; Win64; x64", "\"Windows\"",
                     {{1920,1080},{1366,768},{1536,864},{2560,1440},{1440,900}},
                     {1.0,1.25,1.5}, {4,6,8,12,16}, {4,8,8,16}, false,
                     {"Europe/Istanbul","Europe/Berlin","America/New_York","America/Chicago"}, {}, {}, {}}},
        {"macos", {"Macintosh; Intel Mac OS X 10_15_7", "\"macOS\"",
                    {{1512,982},{1728,1117},{1920,1080},{2560,1600}},
                    {2.0,2.0,1.0}, {8,10,12,16}, {8,16,16,32}, false,
                    {"Europe/Istanbul","Europe/London","America/New_York","Europe/Berlin"}, {}, {}, {}}},
        {"linux", {"X11; Linux x86_64", "\"Linux\"",
                    {{1920,1080},{2560,1440},{1366,768},{3840,2160}},
                    {1.0,1.0,2.0}, {4,8,12,16}, {8,16,32}, false,
                    {"Europe/Istanbul","Europe/Berlin","America/New_York","UTC"}, {}, {}, {}}},
        {"android", {nullptr, "\"Android\"",
                     {{1080,2400},{1080,2340},{1440,3120},{1080,2220},{1170,2532}},
                     {2.625,2.75,3.375,2.0,3.0}, {8}, {6,8,12}, true,
                     {"Europe/Istanbul","Europe/Berlin","America/New_York"},
                     {"14","14","13","12","11"},
                     {"SM-S928B","SM-S918B","SM-A546B","SM-A146B","Pixel 8","Pixel 8 Pro","Pixel 7",
                      "CPH2451","M2101K6G","SM-F731B","SM-A155F","2201123G","CPH2513","SM-X200"}, {}}},
        {"ios", {nullptr, "\"iOS\"",
                  {{1170,2532},{1179,2556},{844,390},{1284,2778}},
                  {3.0,3.0,2.0}, {6}, {6,8}, true,
                  {"Europe/Istanbul","Europe/London","America/New_York"}, {}, {},
                  {"18_1","18_0","17_6_1","17_5"}}},
    };
    return m;
}

struct BrowserDef { std::vector<std::string> oses; double weight; };
inline const std::map<std::string, BrowserDef>& browsers() {
    static const std::map<std::string, BrowserDef> m{
        {"chrome", {{"windows", "macos", "linux", "android"}, 0.60}},
        {"edge", {{"windows", "macos"}, 0.13}},
        {"safari", {{"macos", "ios"}, 0.16}},
        {"firefox", {{"windows", "macos", "linux", "android"}, 0.05}},
    };
    return m;
}

inline const std::map<std::string, std::string>& localeTz() {
    static const std::map<std::string, std::string> m{
        {"tr-TR", "Europe/Istanbul"}, {"de-DE", "Europe/Berlin"}, {"de-AT", "Europe/Vienna"},
        {"de-CH", "Europe/Zurich"}, {"en-US", "America/New_York"}, {"en-GB", "Europe/London"},
        {"fr-FR", "Europe/Paris"}, {"es-ES", "Europe/Madrid"}, {"it-IT", "Europe/Rome"},
        {"nl-NL", "Europe/Amsterdam"}, {"pl-PL", "Europe/Warsaw"}, {"ru-RU", "Europe/Moscow"},
        {"pt-BR", "America/Sao_Paulo"}, {"ja-JP", "Asia/Tokyo"}, {"ko-KR", "Asia/Seoul"},
        {"ar-SA", "Asia/Riyadh"}};
    return m;
}

// canli surum sorgulama (Python fetch_latest_versions)
inline std::map<std::string, std::string> fetchLatestVersions(long timeoutMs = 4000) {
    std::map<std::string, std::string> out;
    auto getJson = [&](const std::string& url) -> jt::JsonPtr {
        try {
            HttpClient cli(url.substr(0, url.find('/', 8)), nullptr, nullptr,
                           "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", timeoutMs);
            auto [code, body] = cli.get(url, timeoutMs);
            if (code == 200 && !body.empty()) return Json::parse(body);
        } catch (...) {}
        return nullptr;
    };
    if (auto d = getJson("https://versionhistory.googleapis.com/v1/chrome/platforms/win/channels/stable/versions?pageSize=1")) {
        std::string v = S(Jp(d.get(), "versions", "0", "version"));
        std::string major;
        for (char c : v) if (isdigit((unsigned char)c)) major += c; else break;
        if (!major.empty()) { out["chrome"] = major; out["edge"] = major; }
    }
    if (auto d = getJson("https://product-details.mozilla.org/1.0/firefox_versions.json")) {
        std::string v = S(d->get("LATEST_FIREFOX_VERSION"));
        std::string major;
        for (char c : v) if (isdigit((unsigned char)c)) major += c; else break;
        if (!major.empty()) out["firefox"] = major;
    }
    return out;
}

inline std::string buildAcceptLanguage(const std::string& locale) {
    std::string primary = locale.substr(0, locale.find('-'));
    if (locale == "en-US") return "en-US,en;q=0.9";
    return locale + "," + primary + ";q=0.9,en-US;q=0.8,en;q=0.7";
}

// tam kimlik: sirali JSON agaci (Python dict sirasi korunur)
inline jt::JsonPtr generateIdentity(const std::string* browserArg, const std::string* osArg,
                                    const std::string* localeArg, long long seed,
                                    bool hasSeed, const std::map<std::string, std::string>& vers) {
    std::mt19937_64 rng(hasSeed ? (uint64_t)seed : (uint64_t)std::random_device{}());
    auto choice = [](auto& vec, auto& r) { return vec[r() % vec.size()]; };
    auto choiceS = [&](const std::vector<std::string>& v) { return v[rng() % v.size()]; };
    std::string osName = osArg ? *osArg : "";
    if (!osName.empty() && !platforms().count(osName))
        throw std::runtime_error("HATA: bilinmeyen --os '" + osName + "'");
    std::string browser = browserArg ? *browserArg : "";
    if (browser.empty()) {
        double total = 0;
        for (auto& [b, m] : browsers())
            if (osName.empty() || std::find(m.oses.begin(), m.oses.end(), osName) != m.oses.end())
                total += m.weight;
        double pick = (rng() % 100000) / 100000.0 * total, acc = 0;
        for (auto& [b, m] : browsers()) {
            if (!osName.empty() && std::find(m.oses.begin(), m.oses.end(), osName) == m.oses.end()) continue;
            acc += m.weight;
            if (pick <= acc) { browser = b; break; }
        }
        if (browser.empty()) browser = "chrome";
    }
    if (!browsers().count(browser))
        throw std::runtime_error("HATA: bilinmeyen --browser '" + browser + "'");
    if (osName.empty()) osName = choiceS(browsers().at(browser).oses);
    if (std::find(browsers().at(browser).oses.begin(), browsers().at(browser).oses.end(), osName)
        == browsers().at(browser).oses.end())
        throw std::runtime_error("HATA: " + browser + " tarayicisi " + osName + " uzerinde calismaz");
    std::string locale = localeArg && !localeArg->empty() ? *localeArg : choiceS([&]{
        std::vector<std::string> v;
        for (auto& [k, t] : localeTz()) v.push_back(k);
        return v;
    }());
    const PlatformDef& p = platforms().at(osName);
    std::string chromeMajor = vers.count("chrome") ? vers.at("chrome") : "159";
    std::string firefoxMajor = vers.count("firefox") ? vers.at("firefox") : "161";
    std::string safariV = "17.6", iosV = "18.1";
    std::string acceptLanguage = buildAcceptLanguage(locale);
    std::string ua, chUa;
    bool chromium = (browser == "chrome" || browser == "edge");
    if (chromium) {
        std::string basePlat = p.uaPlatform ? p.uaPlatform :
            "Linux; Android " + std::string(choice(p.androidVersions, rng)) + "; " + std::string(choice(p.models, rng));
        ua = "Mozilla/5.0 (" + basePlat + ") AppleWebKit/537.36 (KHTML, like Gecko) Chrome/" +
             chromeMajor + ".0.0.0 Safari/537.36";
        if (browser == "edge") ua += " Edg/" + chromeMajor + ".0.0.0";
        if (browser == "edge") {
            chUa = "\"Microsoft Edge\";v=\"" + chromeMajor + "\", \"Chromium\";v=\"" + chromeMajor + "\", \"Not_A Brand\";v=\"24\"";
        } else {
            static const std::vector<std::string> variants = {
                "\"GCB\";v=\"%m\", \"Chromium\";v=\"%m\", \"Not_A Brand\";v=\"24\"",
                "\"Chromium\";v=\"%m\", \"GCB\";v=\"%m\", \"Not_A Brand\";v=\"24\"",
                "\"GCB\";v=\"%m\", \"Not_A Brand\";v=\"24\", \"Chromium\";v=\"%m\""};
            std::string tmpl = replaceAll(choiceS(variants), "%m", chromeMajor);
            tmpl = replaceAll(tmpl, "GCB", "Google Chrome");
            chUa = replaceAll(replaceAll(tmpl, "%v", "\"Google Chrome\";v=\"" + chromeMajor + "\""),
                              "%v", "\"Google Chrome\";v=\"" + chromeMajor + "\"");
        }
    } else if (browser == "firefox") {
        if (osName == "android")
            ua = "Mozilla/5.0 (Android " + std::string(choice(p.androidVersions, rng)) + "; Mobile; rv:" +
                 firefoxMajor + ".0) Gecko/" + firefoxMajor + ".0 Firefox/" + firefoxMajor + ".0";
        else
            ua = "Mozilla/5.0 (" + std::string(p.uaPlatform) + "; rv:" + firefoxMajor +
                 ".0) Gecko/20100101 Firefox/" + firefoxMajor + ".0";
    } else {  // safari
        if (osName == "ios") {
            std::string iv = choice(p.iosVersions, rng);
            std::string major = iv.substr(0, iv.find('_'));
            std::string minor = iv.find('_') != std::string::npos ? iv.substr(iv.find('_') + 1) : "0";
            minor = minor.substr(0, minor.find('_'));
            ua = "Mozilla/5.0 (iPhone; CPU iPhone OS " + iv + " like Mac OS X) AppleWebKit/605.1.15 "
                 "(KHTML, like Gecko) Version/" + major + "." + minor + " Mobile/15E148 Safari/604.1";
        } else {
            ua = "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 "
                 "(KHTML, like Gecko) Version/" + safariV + " Safari/605.1.15";
        }
    }
    Screen screen = choice(p.screens, rng);
    auto ident = Json::mkObj();
    ident->set("tool", "identity.cpp");
    ident->set("version", "1.0.0");
    ident->set("browser", browser);
    std::string browserVersion = chromium ? chromeMajor : (browser == "firefox" ? firefoxMajor :
                              (osName == "ios" ? iosV : safariV));
    ident->set("browser_version", browserVersion);
    ident->set("os", osName);
    ident->set("platform", std::string(p.chPlatform + 1, std::strlen(p.chPlatform) - 2));
    ident->set("locale", locale);
    ident->set("timezone", localeTz().count(locale) ? localeTz().at(locale) : choice(p.tz, rng));
    ident->set("mobile", p.mobile);
    {
        auto sc = Json::mkObj();
        sc->set("width", (long long)screen.w);
        sc->set("height", (long long)screen.h);
        sc->set("dpr", choice(p.dpr, rng));
        ident->set("screen", std::move(sc));
    }
    ident->set("hardware_concurrency", (long long)choice(p.cores, rng));
    ident->set("device_memory_gb", (long long)choice(p.memory, rng));
    ident->set("accept_language", acceptLanguage);
    ident->set("user_agent", ua);
    auto headers = Json::mkObj();
    headers->set("User-Agent", ua);
    if (chromium) {
        headers->set("sec-ch-ua", chUa);
        headers->set("sec-ch-ua-mobile", p.mobile ? "?1" : "?0");
        headers->set("sec-ch-ua-platform", p.chPlatform);
    }
    headers->set("Accept", browser != "firefox"
        ? "text/html,application/xhtml+xml,application/xml;q=0.9,image/avif,image/webp,image/apng,*/*;q=0.8,application/signed-exchange;v=b3;q=0.7"
        : "text/html,application/xhtml+xml,application/xml;q=0.9,image/avif,image/webp,*/*;q=0.8");
    headers->set("Accept-Language", acceptLanguage);
    headers->set("sec-fetch-dest", "document");
    headers->set("sec-fetch-mode", "navigate");
    headers->set("sec-fetch-site", "none");
    headers->set("sec-fetch-user", "?1");
    headers->set("Upgrade-Insecure-Requests", "1");
    ident->set("nav_headers", std::move(headers));
    auto apiH = Json::mkObj();
    apiH->set("User-Agent", ua);
    apiH->set("Accept", "application/json, text/plain, */*");
    apiH->set("Accept-Language", acceptLanguage);
    if (chromium) {
        apiH->set("sec-ch-ua", chUa);
        apiH->set("sec-ch-ua-mobile", p.mobile ? "?1" : "?0");
        apiH->set("sec-ch-ua-platform", p.chPlatform);
    }
    apiH->set("sec-fetch-dest", "empty");
    apiH->set("sec-fetch-mode", "cors");
    apiH->set("sec-fetch-site", "same-origin");
    ident->set("api_headers", std::move(apiH));
    return ident;
}

}  // namespace jt
