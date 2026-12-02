// get_token.cpp — Yandex Disk OAuth token alma yardimcisi (C++ portu)
// Python get_token.py: --cookies otomatik akisi (onay formu POST), --paste URL/token,
// yoksa manuel talimat. Cookie dosyasi formatlari: JSON (3 cesit) + duz "k=v; k2=v2".
#include "common/httpx.hpp"
#include "common/util.hpp"
#include "common/args.hpp"
#include <unistd.h>
#include <cstdio>
#include <iostream>
#include <map>

using namespace jt;

static const char* DEFAULT_CLIENT_ID = "86b6fc45ef624e86a7cae043eb78aa60";
static const char* UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                        "(KHTML, like Gecko) Chrome/138.0.0.0 Safari/537.36";
static const char* API = "https://cloud-api.yandex.net";

// ---------- kucuk istemci: cookie kavrayan, yonlendirmeleri takip ETMEYEN ----------
struct TinyClient {
    std::map<std::string, std::string> cookies;
    struct Resp { long status; std::vector<std::pair<std::string, std::string>> headers; std::string body; };

    Resp request(const std::string& method, const std::string& url,
                 const std::vector<std::pair<std::string, std::string>>& body,
                 const std::vector<std::pair<std::string, std::string>>& extraHeaders,
                 long timeoutSec = 30) {
        CURL* c = curl_easy_init();
        std::string buf;
        std::vector<std::pair<std::string, std::string>>* captured = new std::vector<std::pair<std::string, std::string>>();
        curl_easy_setopt(c, CURLOPT_URL, url.c_str());
        curl_easy_setopt(c, CURLOPT_HTTP_VERSION, (long)CURL_HTTP_VERSION_1_1);
        curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, timeoutSec * 1000);
        curl_easy_setopt(c, CURLOPT_USERAGENT, UA);
        curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "gzip");
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
            ((std::string*)u)->append(p, s * n); return s * n; });
        curl_easy_setopt(c, CURLOPT_WRITEDATA, &buf);
        curl_easy_setopt(c, CURLOPT_HEADERFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
            std::string h(p, s * n);
            auto* v = (std::vector<std::pair<std::string, std::string>>*)u;
            size_t colon = h.find(':');
            if (colon != std::string::npos)
                v->emplace_back(toLower(trim(h.substr(0, colon))), trim(h.substr(colon + 1)));
            return s * n; });
        curl_easy_setopt(c, CURLOPT_HEADERDATA, captured);
        struct curl_slist* hdrs = nullptr;
        hdrs = curl_slist_append(hdrs, "Accept: */*");
        if (!cookies.empty()) {
            std::string ck;
            for (auto& [k, v] : cookies) { if (!ck.empty()) ck += "; "; ck += k + "=" + v; }
            hdrs = curl_slist_append(hdrs, ("Cookie: " + ck).c_str());
        }
        for (auto& [k, v] : extraHeaders) hdrs = curl_slist_append(hdrs, (k + ": " + v).c_str());
        std::string bodyStr;
        if (!body.empty()) {
            hdrs = curl_slist_append(hdrs, "Content-Type: application/x-www-form-urlencoded");
            bool first = true;
            for (auto& [k, v] : body) {
                if (!first) bodyStr += "&";
                first = false;
                bodyStr += k + "=" + urlEncode(v);
            }
            curl_easy_setopt(c, CURLOPT_POSTFIELDS, bodyStr.c_str());
            curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, (long)bodyStr.size());
        }
        if (method == "GET") curl_easy_setopt(c, CURLOPT_HTTPGET, 1L);
        else if (method != "POST") curl_easy_setopt(c, CURLOPT_CUSTOMREQUEST, method.c_str());
        curl_easy_setopt(c, CURLOPT_HTTPHEADER, hdrs);
        CURLcode rc = curl_easy_perform(c);
        long code = 0;
        curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
        curl_slist_free_all(hdrs);
        curl_easy_cleanup(c);
        if (rc != CURLE_OK) throw std::runtime_error(std::string("ag hatasi: ") + curl_easy_strerror(rc));
        // set-cookie'leri em
        for (auto& [k, v] : *captured) {
            if (k != "set-cookie") continue;
            std::string first = v.substr(0, v.find(';'));
            size_t eq = first.find('=');
            if (eq != std::string::npos)
                cookies[trim(first.substr(0, eq))] = trim(first.substr(eq + 1));
        }
        Resp r{code, std::move(*captured), std::move(buf)};
        delete captured;
        return r;
    }
};

static std::string hdrGet(const std::vector<std::pair<std::string, std::string>>& headers, const std::string& name) {
    for (auto& [k, v] : headers) if (k == name) return v;
    return "";
}

// ---------- cookie dosyasi yukleme ----------
static std::pair<std::map<std::string, std::string>, std::string> loadCookies(const std::string& path) {
    std::string raw = trim(readFile(path));
    std::map<std::string, std::string> cookies;
    std::string domainHint;
    jt::JsonPtr data;
    try { if (!raw.empty() && raw[0] == '{') data = Json::parse(raw); } catch (...) {}
    if (data && data->isObj()) {
        for (auto& [key, val] : data->obj) {
            if (val->isObj()) {
                if (domainHint.empty()) domainHint = key;
                for (auto& [k2, v2] : val->obj) cookies[k2] = v2->asStr();
            } else if (val->isStr() && key.find('=') == std::string::npos &&
                       (toLower(key) == "cookie" || toLower(key) == "cookies")) {
                for (auto& pair : split(val->s, ';')) {
                    size_t eq = pair.find('=');
                    if (eq != std::string::npos)
                        cookies[trim(pair.substr(0, eq))] = trim(pair.substr(eq + 1));
                }
            } else if (val->isStr()) {
                cookies[key] = val->s;
            }
        }
    } else {
        std::string flat = replaceAll(raw, "\n", ";");
        for (auto& pair : split(flat, ';')) {
            size_t eq = pair.find('=');
            if (eq != std::string::npos)
                cookies[trim(pair.substr(0, eq))] = trim(pair.substr(eq + 1));
        }
    }
    cookies.erase("yandex_360_session_exp_cache");
    if (cookies.empty()) throw std::runtime_error("Cookie dosyasında geçerli veri yok: " + path);
    return {std::move(cookies), domainHint};
}

static std::string oauthHostFor(const std::string& domainHint, const std::string& overrideHost) {
    if (!overrideHost.empty()) return overrideHost;
    std::string d = toLower(domainHint);
    if (contains(d, "yandex.com.tr")) return "yandex.com.tr";
    if (contains(d, "yandex.ru")) return "yandex.ru";
    return "yandex.com";
}

// ---------- onay formu cozumleme (regexp'siz, kaba tarama) ----------
struct ConsentForm {
    std::string action;
    std::vector<std::pair<std::string, std::string>> fields;
    std::vector<std::string> allScopes, checked;
    bool found = false;
};

static std::string attrOf(const std::string& tag, const char* name) {
    std::string needle = std::string(name) + "=\"";
    size_t p = tag.find(needle);
    if (p == std::string::npos) return "";
    size_t st = p + needle.size();
    size_t en = tag.find('"', st);
    if (en == std::string::npos) return "";
    return htmlUnescape(tag.substr(st, en - st));
}

static ConsentForm parseConsentForm(const std::string& htmlText) {
    ConsentForm out;
    size_t fs = htmlText.find("<form class=\"AuthorizeApp-form\"");
    if (fs == std::string::npos) return out;
    size_t fe = htmlText.find("</form>", fs);
    if (fe == std::string::npos) return out;
    std::string form = htmlText.substr(fs, fe + 7 - fs);
    out.action = attrOf(form, "action");
    size_t pos = 0;
    while ((pos = form.find("<input", pos)) != std::string::npos) {
        size_t end = form.find('>', pos);
        if (end == std::string::npos) break;
        std::string tag = form.substr(pos, end - pos);
        pos = end + 1;
        std::string name = attrOf(tag, "name");
        if (name.empty()) continue;
        std::string val = attrOf(tag, "value");
        if (name == "granted_scopes") {
            out.allScopes.push_back(val);
            if (contains(tag, "checked")) out.checked.push_back(val);
        } else {
            out.fields.emplace_back(name, val);
        }
    }
    out.found = !out.action.empty();
    return out;
}

static std::string extractTokenFromResponse(TinyClient& client, long status,
                                            std::vector<std::pair<std::string, std::string>> headers,
                                            const std::string& body) {
    auto tokenFrom = [](const std::string& s) -> std::string {
        size_t p = s.find("access_token=");
        if (p != std::string::npos) {
            size_t st = p + 13;
            size_t en = st;
            while (en < s.size() && (isalnum((unsigned char)s[en]) || s[en] == '_' || s[en] == '-' || s[en] == '.')) en++;
            if (en > st) return s.substr(st, en - st);
        }
        size_t y = s.find("y0__");
        if (y != std::string::npos) {
            size_t en = y;
            while (en < s.size() && (isalnum((unsigned char)s[en]) || s[en] == '_' || s[en] == '-')) en++;
            if (en - y >= 24) return s.substr(y, en - y);
        }
        return "";
    };
    for (int i = 0; i < 8; i++) {
        std::string tok = tokenFrom(hdrGet(headers, "location"));
        if (!tok.empty()) return tok;
        if (status != 301 && status != 302 && status != 303 && status != 307 && status != 308) break;
        std::string loc = hdrGet(headers, "location");
        if (loc.empty()) break;
        auto r = client.request("GET", loc, {}, {});
        status = r.status;
        headers = r.headers;
        // body'yi de tara
        std::string tok2 = tokenFrom(r.body);
        if (!tok2.empty()) return tok2;
    }
    return tokenFrom(body);
}

static std::string runCookieFlow(const std::map<std::string, std::string>& cookies,
                                 const std::string& clientId, const std::string& host,
                                 bool allScopes) {
    std::string base = "https://oauth." + host;
    TinyClient client;
    client.cookies = cookies;
    auto r = client.request("GET", base + "/authorize?response_type=token&client_id=" + clientId,
                            {}, {{"Accept", "text/html"}});
    if (r.status == 301 || r.status == 302 || r.status == 303 || r.status == 307 || r.status == 308)
        throw std::runtime_error("Oturum bulunamadı: cookie'ler geçersiz veya süresi dolmuş "
                                 "(login sayfasına yönlendirildi). Tarayıcıdan cookie'leri "
                                 "güncelleyip tekrar deneyin.");
    if (r.status != 200)
        throw std::runtime_error("authorize sayfası HTTP " + std::to_string(r.status) + " döndü");
    auto form = parseConsentForm(r.body);
    if (!form.found) {
        std::string tok = extractTokenFromResponse(client, r.status, r.headers, r.body);
        if (!tok.empty()) return tok;
        writeFile("authorize_debug.html", r.body);
        throw std::runtime_error("Onay formu bulunamadı (authorize_debug.html kaydedildi). "
                                "Cookie'ler oturum açmış görünüyor mu kontrol edin.");
    }
    // disk izinleri
    std::vector<std::string> diskScopes;
    for (auto& s : form.allScopes) if (startsWith(s, "cloud_api:disk")) diskScopes.push_back(s);
    bool missingAny = false;
    for (auto& need : {"cloud_api:disk.read", "cloud_api:disk.write", "cloud_api:disk.info"}) {
        if (std::find(form.allScopes.begin(), form.allScopes.end(), need) == form.allScopes.end()) {
            std::cout << "UYARI: uygulama şu izni istemiyor: " << need << "\n";
            missingAny = true;
        }
    }
    if (missingAny) {
        std::cout << "  oauth." << host << " -> uygulamayı düzenle -> Yandex.Disk REST API "
                     "bölümünden bu izinleri işaretleyip kaydedin.\n";
    }
    std::vector<std::string> selected;
    if (allScopes) selected = form.allScopes;
    else {
        selected = form.checked;
        for (auto& s : diskScopes)
            if (std::find(selected.begin(), selected.end(), s) == selected.end()) selected.push_back(s);
    }
    if (selected.empty()) selected = form.allScopes;
    std::vector<std::pair<std::string, std::string>> data = form.fields;
    for (auto& s : selected) data.emplace_back("granted_scopes", s);
    std::string referer = base + "/authorize?response_type=token&client_id=" + clientId;
    std::string action = startsWith(form.action, "http") ? form.action : base + form.action;
    auto r2 = client.request("POST", action, data, {{"Referer", referer}, {"Origin", base}});
    std::string token = extractTokenFromResponse(client, r2.status, r2.headers, r2.body);
    if (!token.empty()) return token;
    if (!allScopes) {
        std::cout << "Disk izinleriyle onay alınamadı; tüm izinlerle tekrar deneniyor...\n";
        return runCookieFlow(client.cookies, clientId, host, true);
    }
    writeFile("allow_debug.html", r2.body);
    throw std::runtime_error("Token alınamadı (allow_debug.html kaydedildi).");
}

static std::pair<jt::JsonPtr, std::string> verifyToken(const std::string& token) {
    try {
        HttpClient cli(API, nullptr, nullptr, UA, 30000);
        auto d = cli.post("/v1/disk/", [&]{
            auto b = Json::mkObj(); return b;
        }()->dumps(), 0);
        (void)d;
    } catch (...) {}
    // TinyClient ile OAuth baslikli istek
    TinyClient c;
    try {
        auto r = c.request("GET", std::string(API) + "/v1/disk/", {}, {{"Authorization", "OAuth " + token}});
        if (r.status != 200) return {nullptr, "HTTP " + std::to_string(r.status) + ": " + r.body.substr(0, 150)};
        return {Json::parse(r.body), ""};
    } catch (std::exception& e) {
        return {nullptr, e.what()};
    }
}

int main(int argc, char** argv) {
    CurlInit curlInit;
    ArgParser ap("get_token", "Yandex Disk OAuth token alma yardımcısı");
    ap.add("--cookies", "str", "", false, "tarayıcı cookie dosyası (otomatik akış)");
    ap.add("--client-id", "str", DEFAULT_CLIENT_ID, true, "OAuth client id");
    ap.add("--all-scopes", "flag", "", false, "yalnız disk izinleri yerine tüm izinleri onayla");
    ap.add("--host", "str", "", false, "oauth sunucusu (ör. yandex.com.tr)");
    ap.add("--out", "str", "yandex_token.txt", true, "token dosyası");
    ap.add("--no-save", "flag", "", false, "dosyaya yazma");
    ap.add("--paste", "flag", "", false, "tarayıcıdan kopyalanan URL/token'ı oku");
    ap.parse(argc, argv, "1.0.0");

    std::string token;
    try {
        if (ap.hasFlag("paste")) {
            std::cout << "Tarayıcıdan gelen URL'yi veya token'ı yapıştırın:\n";
            std::string line;
            std::getline(std::cin, line);
            auto tokFn = [](const std::string& s) -> std::string {
                size_t p = s.find("access_token=");
                if (p != std::string::npos) {
                    size_t st = p + 13, en = st;
                    while (en < s.size() && (isalnum((unsigned char)s[en]) || s[en] == '_' || s[en] == '-' || s[en] == '.')) en++;
                    if (en > st) return s.substr(st, en - st);
                }
                size_t y = s.find("y0__");
                if (y != std::string::npos) {
                    size_t en = y;
                    while (en < s.size() && (isalnum((unsigned char)s[en]) || s[en] == '_' || s[en] == '-')) en++;
                    if (en - y >= 24) return s.substr(y, en - y);
                }
                return "";
            };
            token = tokFn(trim(line));
            if (token.empty()) throw std::runtime_error("İçinde access_token / y0__... bulunamadı.");
        } else if (ap.has("cookies")) {
            auto [cookies, domainHint] = loadCookies(ap.get("cookies"));
            std::string host = oauthHostFor(domainHint, ap.get("host"));
            std::cout << "Cookie'lerle otomatik akış başlıyor (oauth." << host << ")...\n";
            token = runCookieFlow(cookies, ap.get("client-id"), host, ap.hasFlag("all-scopes"));
        } else {
            std::string host = !ap.get("host").empty() ? ap.get("host") : "yandex.com.tr";
            std::cout << "Tarayıcıyla token almak için:\n"
                         "1. Şu adresi açın (gerekirse Yandex hesabınıza giriş yapın):\n"
                         "   https://oauth." << host << "/authorize?response_type=token&client_id="
                      << ap.get("client-id") << "\n"
                         "2. İzin ekranında onay verin.\n"
                         "3. Tarayıcının adres çubuğundaki SON adresi kopyalayın; şuna benzer:\n"
                         "   https://oauth.yandex.com/verification_code#access_token=y0__...\n"
                         "4. Şu komutu çalıştırıp URL'yi (veya yalnızca token'ı) yapıştırın:\n"
                         "   get_token --paste\n";
            return 0;
        }
    } catch (std::exception& e) {
        std::cerr << "HATA: " << e.what() << "\n";
        return 1;
    }
    std::cout << "Token alındı: " << token.substr(0, 10) << "..." << token.substr(token.size() - 6) << "\n";
    auto [info, err] = verifyToken(token);
    if (!err.empty()) {
        std::cout << "DOĞRULAMA BAŞARISIZ: " << err << "\n";
        return 2;
    }
    if (info) {
        double used = (info->get("used_space") ? info->get("used_space")->asDbl() : 0) / (1024.0 * 1024 * 1024);
        double total = (info->get("total_space") ? info->get("total_space")->asDbl() : 0) / (1024.0 * 1024 * 1024);
        char buf[64], buf2[32];
        std::snprintf(buf, sizeof buf, "%.2f GB", used);
        std::snprintf(buf2, sizeof buf2, "%.2f GB", total);
        std::cout << "Doğrulandı: " << buf << " kullanılmış / " << buf2 << " toplam alan\n";
    }
    if (ap.hasFlag("no-save")) {
        std::cout << "Token (kaydedilmedi): " << token << "\n";
        return 0;
    }
    writeFile(ap.get("out"), token + "\n");
    std::cout << "Token kaydedildi: " << ap.get("out") << "  ("
              << token.substr(0, 10) << "..." << token.substr(token.size() - 6) << ")\n";
    std::cout << "yandex_tool bu dosyayı otomatik bulur; hemen kullanabilirsiniz:\n"
                 "  yandex_tool info\n";
    return 0;
}
