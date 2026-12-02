// gdrive_tool.cpp — Google Drive araci (C++ portu) v1.0.0
// Python gdrive_tool.py: cookie->token mint (iframerpc), auth-test, info, list
// (-l/-r), mkdir, upload (multipart + resumable 8MB adimli), download (Google
// Docs disa aktarimi dahil), rename, move, rm, trash-list, empty-trash, mint, consent-url.
#include "common/httpx.hpp"
#include "common/util.hpp"
#include "common/args.hpp"
#include <sys/stat.h>
#include <unistd.h>
#include <cstdio>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>

using namespace jt;

static const char* VERSION = "1.0.0";
static const char* V3 = "https://www.googleapis.com/drive/v3";
static const char* V2 = "https://www.googleapis.com/drive/v2";
static const char* UPLOAD_BASE = "https://www.googleapis.com/upload/drive/v3";
static const char* IFRAMERPC = "https://accounts.google.com/o/oauth2/iframerpc";
static const char* AUTHORIZE = "https://accounts.google.com/o/oauth2/auth";
static const char* DEFAULT_CLIENT_ID = "32555940559.apps.googleusercontent.com";
static const char* DEFAULT_ORIGIN = "https://developers.google.com";
static const char* SCOPE = "https://www.googleapis.com/auth/drive";
static const char* FOLDER_MIME = "application/vnd.google-apps.folder";
static const char* UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                        "(KHTML, like Gecko) Chrome/138.0.7204.49 Safari/537.36";
static const char* CACHE_FILE = ".gdrive_token_cache.json";
static bool QUIET = false;

struct ToolError : std::runtime_error {
    int exitCode;
    explicit ToolError(const std::string& m, int c = 1) : std::runtime_error(m), exitCode(c) {}
};
struct AuthError : ToolError { explicit AuthError(const std::string& m) : ToolError(m, 2) {} };
struct NotFoundError : ToolError { explicit NotFoundError(const std::string& m) : ToolError(m, 3) {} };
static void say(const std::string& m) { if (!QUIET) std::cerr << m << "\n"; }

// ---------- HTTP (yonlendirme yok; kod + basliklar + govde) ----------
struct HttpResp { long status; std::map<std::string, std::string> headers; std::string body; };
static HttpResp http(const std::string& url, const std::vector<std::pair<std::string, std::string>>& hdrs,
                     const std::string& data, const std::string& method, long timeoutMs = 45000) {
    CURL* c = curl_easy_init();
    std::string buf;
    auto* captured = new std::map<std::string, std::string>();
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, timeoutMs);
    curl_easy_setopt(c, CURLOPT_USERAGENT, UA);
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 0L);  // Python _NoRedirect
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
        ((std::string*)u)->append(p, s * n); return s * n; });
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &buf);
    curl_easy_setopt(c, CURLOPT_HEADERFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
        std::string h(p, s * n);
        size_t colon = h.find(':');
        if (colon != std::string::npos)
            (*((std::map<std::string, std::string>*)u))[toLower(trim(h.substr(0, colon)))] = trim(h.substr(colon + 1));
        return s * n; });
    curl_easy_setopt(c, CURLOPT_HEADERDATA, captured);
    struct curl_slist* hl = nullptr;
    for (auto& [k, v] : hdrs) hl = curl_slist_append(hl, (k + ": " + v).c_str());
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, hl);
    if (!data.empty()) {
        curl_easy_setopt(c, CURLOPT_POSTFIELDS, data.c_str());
        curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, (long)data.size());
    }
    if (!method.empty() && method != "GET") curl_easy_setopt(c, CURLOPT_CUSTOMREQUEST, method.c_str());
    CURLcode rc = curl_easy_perform(c);
    long code = 0;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
    curl_slist_free_all(hl);
    curl_easy_cleanup(c);
    if (rc != CURLE_OK) throw ToolError(std::string("Ag hatasi: ") + curl_easy_strerror(rc), 6);
    HttpResp r{code, std::move(*captured), std::move(buf)};
    delete captured;
    return r;
}

// ---------- cookie yukleme ----------
static std::map<std::string, std::string> parseCookies(const std::string& raw0) {
    std::string raw = trim(raw0);
    std::map<std::string, std::string> out;
    if (raw.empty()) return out;
    if (raw[0] == '[' || raw[0] == '{') {
        try {
            auto j = Json::parse(raw);
            if (j->isArr()) {
                for (auto& cV : j->arr) {
                    const Json* c = cV.get();
                    std::string n = S(c->get("name")), v = S(c->get("value"));
                    if (!n.empty()) out[n] = v;
                }
                if (!out.empty()) return out;
            } else if (j->isObj()) {
                bool allObj = !j->obj.empty();
                for (auto& [k, v] : j->obj) if (!v->isObj()) allObj = false;
                if (allObj) {
                    for (auto& [dom, m] : j->obj)
                        for (auto& [k, v] : m->obj) out[k] = v->asStr();
                } else {
                    for (auto& [k, v] : j->obj) out[k] = v->asStr();
                }
                if (!out.empty()) return out;
            }
        } catch (...) {}
    }
    for (auto& line : split(raw, '\n')) {
        if (line.empty() || startsWith(line, "#") || startsWith(line, "//")) continue;
        auto tabs = split(line, '\t');
        if (tabs.size() >= 7) out[tabs[5]] = tabs[6];
    }
    if (out.empty() && contains(raw, "=")) {
        for (auto& part : split(raw, ';')) {
            size_t eq = part.find('=');
            if (eq != std::string::npos) {
                std::string k = trim(part.substr(0, eq));
                if (!k.empty()) out[k] = trim(part.substr(eq + 1));
            }
        }
    }
    return out;
}
static std::map<std::string, std::string> loadCookies(const std::string& path) {
    if (!path.empty()) {
        try { return parseCookies(readFile(path)); }
        catch (std::exception& e) { throw ToolError("Cookie dosyası okunamadı (" + path + "): " + e.what()); }
    }
    if (const char* env = getenv("GDRIVE_COOKIES")) {
        std::string e = trim(env);
        if (!e.empty()) {
            struct stat st;
            if (stat(e.c_str(), &st) == 0) return parseCookies(readFile(e));
            return parseCookies(e);
        }
    }
    for (auto f : {"gdrive_cookies.txt", "cookies.json"}) {
        struct stat st;
        if (stat(f, &st) == 0) return parseCookies(readFile(f));
    }
    return {};
}
static std::string cookieHeader(const std::map<std::string, std::string>& d) {
    std::string out;
    for (auto& [k, v] : d) { if (!out.empty()) out += "; "; out += k + "=" + v; }
    return out;
}

// ---------- login hint ----------
static std::string findLoginHint(const std::map<std::string, std::string>& cookies) {
    if (const char* env = getenv("GDRIVE_GAIA")) { std::string t = trim(env); if (!t.empty()) return t; }
    struct stat st;
    if (stat("gdrive_gaia.txt", &st) == 0) {
        for (auto& line : split(readFile("gdrive_gaia.txt"), '\n')) {
            std::string l = trim(line);
            if (!l.empty() && !startsWith(l, "#")) return l;
        }
    }
    if (!cookies.empty()) {
        try {
            auto r = http("https://myaccount.google.com/",
                          {{"User-Agent", UA}, {"Cookie", cookieHeader(cookies)}}, "", "GET", 20000);
            if (r.status == 200) {
                // 1 ile baslayan 21 haneli sayi
                size_t p = 0;
                while ((p = r.body.find('1', p)) != std::string::npos) {
                    if (p + 21 <= r.body.size()) {
                        bool ok = true;
                        for (size_t i = p + 1; i < p + 21; i++) if (!isdigit((unsigned char)r.body[i])) { ok = false; break; }
                        bool boundary = p == 0 || !isdigit((unsigned char)r.body[p - 1]);
                        if (ok && boundary) return r.body.substr(p, 21);
                    }
                    p++;
                }
            }
        } catch (...) {}
    }
    return "";
}

// ---------- token mint ----------
static void saveCache(const std::string& token, long long expiresIn) {
    auto j = Json::mkObj();
    j->set("token", token);
    j->set("expires_at", (long long)time(nullptr) + (expiresIn ? expiresIn : 3599) - 120);
    writeFile(CACHE_FILE, j->dumps());
}
static std::string loadCache() {
    try {
        auto d = Json::parse(readFile(CACHE_FILE));
        std::string t = S(d->get("token"));
        long long exp = d->get("expires_at") ? d->get("expires_at")->asInt() : 0;
        if (!t.empty() && exp > (long long)time(nullptr) + 60) return t;
    } catch (...) {}
    return "";
}
static std::string mintAccessToken(const std::map<std::string, std::string>* cookiesArg = nullptr,
                                   const std::string* loginHintArg = nullptr, bool interactive = true) {
    std::map<std::string, std::string> cookies = cookiesArg ? *cookiesArg : loadCookies("");
    if (cookies.empty())
        throw AuthError("Cookie yok. gdrive_cookies.txt oluşturun (EditThisCookie JSON'u ya da\n"
                        "k=v; k=v metni; SID, HSID, SSID, SAPISID, __Secure-1PSID... dahil)\n"
                        "veya hazır token'ı gdrive_token.txt'e yazın.");
    std::string clientId = DEFAULT_CLIENT_ID;
    if (const char* e = getenv("GDRIVE_CLIENT_ID")) clientId = e;
    std::string origin = DEFAULT_ORIGIN;
    if (const char* e = getenv("GDRIVE_ORIGIN")) origin = e;
    std::string loginHint = loginHintArg ? *loginHintArg : findLoginHint(cookies);
    if (loginHint.empty())
        throw AuthError("login_hint (GAIA) bulunamadı. GDRIVE_GAIA ortam değişkenine hesap\n"
                        "numaranızı (21 haneli, 1 ile başlayan sayı) ya da e-postanızı yazın.\n"
                        "En kolayı: gpack_console.js çıktısındaki gaia değerini kullanın.");
    std::string qs = "action=issueToken&response_type=token%20id_token&client_id=" + urlEncode(clientId) +
                     "&scope=" + urlEncode(SCOPE) + "&ss_domain=" + urlEncode(origin) +
                     "&origin=" + urlEncode(origin) + "&login_hint=" + urlEncode(loginHint);
    auto r = http(std::string(IFRAMERPC) + "?" + qs,
                  {{"User-Agent", UA}, {"Cookie", cookieHeader(cookies)},
                   {"Referer", "https://accounts.google.com/o/oauth2/iframe"},
                   {"X-Requested-With", "XmlHttpRequest"}, {"Sec-Fetch-Mode", "cors"}, {"Accept", "*/*"}},
                  "", "GET");
    std::string text = r.body;
    jt::JsonPtr j;
    try { j = Json::parse(text); } catch (...) { j = Json::mkObj(); }
    std::string tok = S(j->get("access_token"));
    if (tok.empty()) tok = S(j->get("accessToken"));
    if (tok.empty()) tok = S(j->get("token"));
    if (r.status == 200 && !tok.empty()) {
        saveCache(tok, j->get("expires_in") ? j->get("expires_in")->asInt() : 3599);
        return tok;
    }
    std::string err = S(j->get("error"), "HTTP " + std::to_string(r.status)) + ": " +
                      (S(j->get("error_description")).empty() ? S(j->get("detail")).empty()
                       ? text.substr(0, 160) : S(j->get("detail")) : S(j->get("error_description")));
    std::string low = toLower(text);
    std::string msg;
    if (contains(low, "login_hint"))
        msg = "Mint başarısız — oturum cookie'si ölmüş ya da login_hint yanlış.\n  Hata: " + err +
              "\n  → Güncel cookie export'u alın (tarayıcıdan ÇIKIŞ YAPMAYIN).";
    else if (contains(low, "consent") || contains(low, "authorized") || contains(low, "grant") || contains(low, "access_denied"))
        msg = "Mint başarısız — bu hesap için tek seferlik izin gerekiyor.\n  Hata: " + err +
              "\n  → gdrive_tool consent-url adresini tarayıcıda açıp\n     İzin ver'e bir kez basın, sonra tekrar deneyin.";
    else if (contains(low, "restricted_client"))
        msg = "Mint başarısız — client/scope kayıtlı değil (GDRIVE_CLIENT_ID değişmiş olabilir).\n  Hata: " + err;
    else
        msg = "Mint başarısız: " + err;
    if (interactive) say(msg);
    throw AuthError(msg);
}
static std::string getAccessToken(const std::string& tokenArg) {
    if (!tokenArg.empty()) return tokenArg;
    if (const char* env = getenv("GDRIVE_TOKEN")) { std::string t = trim(env); if (!t.empty()) return t; }
    for (auto f : {"gdrive_token.txt", "token.txt"}) {
        struct stat st;
        if (stat(f, &st) == 0)
            for (auto& line : split(readFile(f), '\n')) {
                std::string l = trim(line);
                if (!l.empty() && !startsWith(l, "#")) return l;
            }
    }
    std::string cached = loadCache();
    if (!cached.empty()) return cached;
    return mintAccessToken();
}

// ---------- v3 API ----------
static std::string apiErrorText(long status, const std::string& body) {
    try {
        auto d = Json::parse(body);
        const Json* e = d->get("error");
        std::string msg = e ? S(e->get("message")) : "";
        if (msg.empty()) msg = body.substr(0, 200);
        std::string reason;
        const Json* errs = e ? e->get("errors") : nullptr;
        if (errs && errs->isArr() && !errs->arr.empty()) reason = S(errs->arr[0]->get("reason"));
        return "HTTP " + std::to_string(status) + " " + reason + " " + msg;
    } catch (...) {
        return "HTTP " + std::to_string(status) + " " + body.substr(0, 150);
    }
}
static jt::JsonPtr v3(const std::string& method, const std::string& path, const std::string& token,
                      const std::vector<std::pair<std::string, std::string>>& params,
                      const jt::Json* body = nullptr, bool retried = false) {
    std::string url = std::string(V3) + path;
    if (!params.empty()) {
        url += "?";
        bool first = true;
        for (auto& [k, v] : params) { if (!first) url += "&"; first = false; url += k + "=" + urlEncode(v); }
    }
    std::vector<std::pair<std::string, std::string>> hdrs{{"Authorization", "Bearer " + token}, {"User-Agent", UA}};
    std::string data;
    if (body) {
        data = body->dumps();
        hdrs.emplace_back("Content-Type", "application/json; charset=UTF-8");
    }
    auto r = http(url, hdrs, data, method);
    if (r.status == 200 || r.status == 201 || r.status == 204) {
        if (r.body.empty()) return Json::mkObj();
        try { return Json::parse(r.body); }
        catch (...) { auto j = Json::mkObj(); j->set("_raw", r.body); return j; }
    }
    if (r.status == 401 && !retried) {
        if (!loadCookies("").empty()) {
            say("token süresi dolmuş, cookie ile yenileniyor...");
            std::string fresh = mintAccessToken(nullptr, nullptr, false);
            return v3(method, path, fresh, params, body, true);
        }
        throw AuthError("401 — token geçersiz/süresi dolmuş. Yeni token gerekli "
                        "(gdrive_token.txt ya da güncel cookie).");
    }
    if (r.status == 404) throw NotFoundError(apiErrorText(r.status, r.body));
    throw ToolError(apiErrorText(r.status, r.body));
}
static bool isDriveId(const std::string& s) {
    if (s.size() < 25) return false;
    for (char c : s) if (!(isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.')) return false;
    return contains(s, "-");
}
static std::string resolvePath(const std::string& token, const std::string& pathArg) {
    std::string path = trim(pathArg);
    if (path.empty() || path == "/") return "root";
    std::vector<std::string> parts;
    for (auto& p : split(path, '/')) if (!p.empty()) parts.push_back(p);
    std::string cur = "root";
    for (size_t i = 0; i < parts.size(); i++) {
        if (i == parts.size() - 1 && isDriveId(parts[i])) return parts[i];
        std::string qEsc = replaceAll(replaceAll(parts[i], "\\", "\\\\"), "'", "\\'");
        std::string q = "name = '" + qEsc + "' and '" + cur + "' in parents and trashed = false";
        auto d = v3("GET", "/files", token,
                    {{"q", q}, {"fields", "files(id,name,mimeType)"}, {"pageSize", "5"},
                     {"supportsAllDrives", "true"}, {"includeItemsFromAllDrives", "true"}});
        const Json* files = d->get("files");
        if (!files || !files->isArr() || files->arr.empty())
            throw NotFoundError("Bulunamadı: '" + parts[i] + "' (yol: " + path + ")");
        if (files->arr.size() > 1)
            say("Uyarı: '" + parts[i] + "' adında " + std::to_string(files->arr.size()) + " öğe var, ilki kullanılıyor.");
        cur = S(files->arr[0]->get("id"));
    }
    return cur;
}
static std::string ensureFolder(const std::string& token, const std::string& pathArg, bool create) {
    std::string path = trim(pathArg);
    if (path.empty() || path == "/") return "root";
    std::vector<std::string> parts;
    for (auto& p : split(path, '/')) if (!p.empty()) parts.push_back(p);
    std::string cur = "root";
    for (size_t i = 0; i < parts.size(); i++) {
        std::string qEsc = replaceAll(replaceAll(parts[i], "\\", "\\\\"), "'", "\\'");
        std::string q = "name = '" + qEsc + "' and mimeType = '" + FOLDER_MIME + "' and '" + cur + "' in parents and trashed = false";
        auto d = v3("GET", "/files", token,
                    {{"q", q}, {"fields", "files(id,name)"}, {"pageSize", "2"},
                     {"supportsAllDrives", "true"}, {"includeItemsFromAllDrives", "true"}});
        const Json* files = d->get("files");
        if (files && files->isArr() && !files->arr.empty()) {
            cur = S(files->arr[0]->get("id"));
        } else if (create) {
            auto meta = Json::mkObj();
            meta->set("name", parts[i]);
            meta->set("mimeType", FOLDER_MIME);
            auto parents = Json::mkArr();
            parents->push(Json::mkStr(cur));
            meta->set("parents", std::move(parents));
            auto d2 = v3("POST", "/files", token, {{"supportsAllDrives", "true"}}, meta.get());
            say("klasör oluşturuldu: " + parts[i]);
            cur = S(d2->get("id"));
        } else {
            throw NotFoundError("Klasör bulunamadı: '" + parts[i] + "' (" + path + ")");
        }
    }
    return cur;
}
static std::string humanSize(long long n) {
    if (n < 0) return "-";
    double v = (double)n;
    static const char* U[] = {"B", "KB", "MB", "GB", "TB"};
    int u = 0;
    while (v >= 1024 && u < 4) { v /= 1024.0; u++; }
    char buf[40];
    if (u == 0) std::snprintf(buf, sizeof buf, "%d B", (int)v);
    else std::snprintf(buf, sizeof buf, "%.1f %s", v, U[u]);
    return buf;
}
static std::vector<jt::JsonPtr> listChildren(const std::string& token, const std::string& folderId) {
    std::vector<jt::JsonPtr> out;
    std::string page;
    while (true) {
        std::vector<std::pair<std::string, std::string>> params{
            {"q", "'" + folderId + "' in parents and trashed = false"},
            {"fields", "files(id,name,mimeType,size,modifiedTime),nextPageToken"},
            {"pageSize", "200"}, {"orderBy", "folder,name"},
            {"supportsAllDrives", "true"}, {"includeItemsFromAllDrives", "true"}};
        if (!page.empty()) params.emplace_back("pageToken", page);
        auto d = v3("GET", "/files", token, params);
        if (const Json* files = d->get("files"))
            if (files->isArr())
                for (auto& fV : files->arr) out.push_back(fV->clone());
        page = S(d->get("nextPageToken"));
        if (page.empty()) return out;
    }
}

int main(int argc, char** argv) {
    CurlInit curlInit;
    std::vector<std::string> args;
    std::string tokenArg, cookiesFile;
    bool longMode = false, recursive = false, mkdirs = false, hard = false;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        auto next = [&]() -> std::string { return (i + 1 < argc) ? argv[++i] : ""; };
        if (a == "-t" || a == "--token") tokenArg = next();
        else if (a == "--cookies-file") cookiesFile = next();
        else if (a == "-q" || a == "--quiet") QUIET = true;
        else if (a == "-l" || a == "--long") longMode = true;
        else if (a == "-r" || a == "--recursive") recursive = true;
        else if (a == "--mkdirs") mkdirs = true;
        else if (a == "--hard") hard = true;
        else args.push_back(a);
    }
    if (args.empty()) {
        std::cout << "usage: gdrive_tool [-t TOKEN] [--cookies-file F] [-q] COMMAND [args]\n"
                     "commands: auth-test consent-url mint info [path] list [path] [-l|-r] mkdir path\n"
                     "          upload local [remote] [--mkdirs] download remote [local] rename path name\n"
                     "          move path dest rm path [--hard] trash-list empty-trash\n";
        return 1;
    }
    std::string cmd = args[0];
    try {
        if (cmd == "consent-url") {
            std::string hint;
            if (const char* e = getenv("GDRIVE_GAIA")) hint = trim(e);
            if (hint.empty()) hint = findLoginHint(loadCookies(cookiesFile));
            std::string clientId = DEFAULT_CLIENT_ID;
            if (const char* e = getenv("GDRIVE_CLIENT_ID")) clientId = e;
            std::string url = std::string(AUTHORIZE) + "?client_id=" + urlEncode(clientId) +
                              "&response_type=code&scope=" + urlEncode(SCOPE) +
                              "&access_type=offline&prompt=consent&redirect_uri=" + urlEncode("http://localhost:8080/");
            if (!hint.empty()) url += "&login_hint=" + urlEncode(hint);
            std::cout << "AŞAĞIDAKİ ADRESİ TARAYICINIZDA AÇIN (giriş yapılı hesap ile):\n\n" << url << "\n\n"
                         "1) 'Google Cloud SDK' izin ekranı gelecek (Drive erişimi ister).\n"
                         "2) İZİN VER'e bir kez basın. Bu işlem TEK SEFERLİK ve kalıcıdır.\n"
                         "3) Tarayıcı localhost:8080'e yönlenip HATA VEREBİLİR — ÖNEMSİZ; izin\n"
                         "   o anda kaydedilmiş olur. Sonra bu aracı tekrar çalıştırın:\n"
                         "   gdrive_tool auth-test\n";
            return 0;
        }
        if (cmd == "mint") {
            std::string tok = mintAccessToken();
            std::cout << "TOKEN: " << tok << "\n";
            say("(önbelleğe yazıldı: " + std::string(CACHE_FILE) + " — yaklaşık 1 saat geçerli)");
            return 0;
        }
        if (cmd == "auth-test") {
            std::cout << "=== GDRIVE auth-test ===\n";
            std::string tok;
            std::cout << "[1] Hazır token   : ";
            const char* env = getenv("GDRIVE_TOKEN");
            struct stat st;
            bool hasFile = stat("gdrive_token.txt", &st) == 0 || stat("token.txt", &st) == 0;
            if (!tokenArg.empty() || (env && *env) || hasFile) {
                try { tok = getAccessToken(tokenArg); std::cout << "VAR (" << tok.substr(0, 14) << "...)\n"; }
                catch (ToolError& e) { std::cout << "ALINAMADI: " << std::string(e.what()).substr(0, 120) << "\n"; }
            } else std::cout << "yok\n";
            std::cout << "[2] Önbellek      : ";
            std::string c = loadCache();
            std::cout << (c.empty() ? "yok" : "VAR (" + c.substr(0, 14) + "...)") << "\n";
            if (tok.empty()) tok = c;
            std::cout << "[3] Cookie kaynağı: ";
            auto ck = loadCookies(cookiesFile);
            if (!ck.empty()) {
                std::string keys;
                for (auto k : {"SID", "HSID", "SSID", "SAPISID", "__Secure-1PSID"})
                    if (ck.count(k)) { if (!keys.empty()) keys += ", "; keys += k; }
                std::cout << "VAR — " << ck.size() << " çerez (oturum anahtarları: " << (keys.empty() ? "EKSİK!" : keys) << ")\n";
            } else std::cout << "yok\n";
            std::cout << "[4] login_hint    : " << (findLoginHint(ck).empty() ? "bulunamadı" : findLoginHint(ck)) << "\n";
            if (tok.empty() && !ck.empty()) {
                std::cout << "[5] Cookie→token mint deneniyor...\n";
                try { tok = mintAccessToken(&ck); std::cout << "    BAŞARILI — token: " << tok.substr(0, 20) << "...\n"; }
                catch (ToolError& e) { std::cout << "     " << std::string(e.what()).substr(0, 700) << "\n"; }
            }
            if (!tok.empty()) {
                std::cout << "[6] Drive v3 doğrulama:\n";
                try {
                    auto d = v3("GET", "/about", tok, {{"fields", "user,storageQuota"}});
                    const Json* u = d->get("user");
                    const Json* sq = d->get("storageQuota");
                    std::cout << "    Kullanıcı : " << S(Jp(u, "emailAddress"), "?") << " (" << S(Jp(u, "displayName"), "?") << ")\n";
                    long long limit = sq && sq->get("limit") && sq->get("limit")->isNum() ? sq->get("limit")->asInt() : 0;
                    std::cout << "    Depolama  : " << humanSize(sq && sq->get("usage") ? sq->get("usage")->asInt() : 0)
                              << " / " << (limit ? humanSize(limit) : "sınırsız") << "\n";
                    std::cout << "\n>>> KİLİT AÇIK: tüm yetenekler kullanılabilir. <<<\n";
                    return 0;
                } catch (ToolError& e) { std::cout << "     " << std::string(e.what()).substr(0, 300) << "\n"; }
            }
            std::cout << "\nSonuç: çalışan kimlik yok.\n"
                         "Yapılacaklar: 1) gpack_console.js'i accounts.google.com ve drive.google.com'da\n"
                         "çalıştırıp GPACK çıktısını verin; 2) ya da cookie export'unuzu\n"
                         "gdrive_cookies.txt'e kaydedin; 3) ya da token'ı gdrive_token.txt'e yazın.\n";
            return 2;
        }
        std::string tok = getAccessToken(tokenArg);
        if (cmd == "info") {
            auto d = v3("GET", "/about", tok, {{"fields", "user,storageQuota"}});
            const Json* u = d->get("user");
            const Json* sq = d->get("storageQuota");
            std::cout << "Hesap    : " << S(Jp(u, "emailAddress"), "?") << " (" << S(Jp(u, "displayName"), "?") << ")\n";
            long long limit = sq && sq->get("limit") && sq->get("limit")->isNum() ? sq->get("limit")->asInt() : 0;
            std::cout << "Depolama : " << humanSize(sq && sq->get("usage") ? sq->get("usage")->asInt() : 0)
                      << " kullanılıyor / " << (limit ? humanSize(limit) : "sınırsız") << "\n";
            std::string path = args.size() > 1 ? args[1] : "/";
            if (trim(path) != "/" && !trim(path).empty()) {
                std::string fid = resolvePath(tok, path);
                auto f = v3("GET", "/files/" + fid, tok,
                            {{"fields", "id,name,mimeType,size,modifiedTime,createdTime,parents,trashed"},
                             {"supportsAllDrives", "true"}});
                std::cout << "\nDosya     : " << path << "\n  ID      : " << S(f->get("id"))
                          << "\n  Tür     : " << (S(f->get("mimeType")) == FOLDER_MIME ? "klasör" : S(f->get("mimeType")))
                          << "\n  Boyut   : " << humanSize(f->get("size") && f->get("size")->isNum() ? f->get("size")->asInt() : -1)
                          << "\n  Değişim : " << S(f->get("modifiedTime"))
                          << "\n  Çöpte   : " << (f->get("trashed") && f->get("trashed")->truthy() ? "EVET" : "hayır") << "\n";
            }
            return 0;
        }
        if (cmd == "list") {
            std::string path = args.size() > 1 ? args[1] : "/";
            std::string fid = resolvePath(tok, path);
            auto meta = v3("GET", "/files/" + fid, tok, {{"fields", "mimeType,name"}, {"supportsAllDrives", "true"}});
            if (S(meta->get("mimeType")) != FOLDER_MIME) {
                std::cout << "(dosya) " << S(meta->get("name")) << "\n";
                return 0;
            }
            if (recursive) {
                std::function<void(const std::string&, const std::string&, int)> walk =
                    [&](const std::string& folderId, const std::string& prefix, int depth) {
                    if (depth > 12) { say("(derinlik sınırı)"); return; }
                    for (auto& it : listChildren(tok, folderId)) {
                        bool isDir = S(it->get("mimeType")) == FOLDER_MIME;
                        std::cout << prefix << S(it->get("name")) << (isDir ? "/" : "") << "\n";
                        if (isDir) walk(S(it->get("id")), prefix + "  ", depth + 1);
                    }
                };
                std::string p = trim(path);
                while (!p.empty() && p.back() == '/') p.pop_back();
                std::cout << (p.empty() ? "/" : p) << "/\n";
                walk(fid, "  ", 0);
            } else {
                auto files = listChildren(tok, fid);
                if (files.empty()) { std::cout << "(boş)\n"; return 0; }
                size_t w = 0;
                for (auto& f : files) w = std::max(w, S(f->get("name")).size());
                for (auto& f : files) {
                    bool isDir = S(f->get("mimeType")) == FOLDER_MIME;
                    std::string mark = isDir ? "DIR  " : "     ";
                    if (longMode) {
                        std::cout << mark << std::left << std::setw((int)w) << S(f->get("name"))
                                  << "  " << std::right << std::setw(10) << humanSize(f->get("size") && f->get("size")->isNum() ? f->get("size")->asInt() : -1)
                                  << "  " << S(f->get("modifiedTime")).substr(0, 19).replace(10, 1, " ")
                                  << "  " << S(f->get("id")) << "\n";
                    } else {
                        std::cout << mark << S(f->get("name")) << (isDir ? "/" : "") << "\n";
                    }
                }
            }
            return 0;
        }
        if (cmd == "mkdir") {
            if (args.size() < 2) { std::cerr << "HATA: path ver\n"; return 1; }
            ensureFolder(tok, args[1], true);
            std::cout << "HAZIR: " << args[1] << "\n";
            return 0;
        }
        if (cmd == "upload") {
            if (args.size() < 2) { std::cerr << "HATA: local dosya ver\n"; return 1; }
            std::string local = args[1];
            std::string remote = args.size() > 2 ? args[2] : "/";
            struct stat st;
            if (stat(local.c_str(), &st) != 0) throw NotFoundError("Yerel dosya yok: " + local);
            std::string name = local.substr(local.rfind('/') + 1);
            std::string parentPath, fname;
            if (!remote.empty() && remote.back() == '/') { parentPath = remote; fname = name; }
            else if (contains(remote, "/")) {
                size_t p = remote.rfind('/');
                parentPath = remote.substr(0, p);
                fname = remote.substr(p + 1);
            } else { parentPath = ""; fname = remote; }
            if (fname.empty()) fname = name;
            std::string parentId = ensureFolder(tok, parentPath, mkdirs);
            long long size = st.st_size;
            // mime tahmini (yaygin tur)
            std::string ext = fname.substr(fname.rfind('.') + 1);
            std::string mime = "application/octet-stream";
            static const std::map<std::string, std::string> M = {
                {"txt", "text/plain"}, {"json", "application/json"}, {"csv", "text/csv"},
                {"pdf", "application/pdf"}, {"png", "image/png"}, {"jpg", "image/jpeg"}, {"jpeg", "image/jpeg"},
                {"gif", "image/gif"}, {"zip", "application/zip"}, {"gz", "application/gzip"},
                {"mp4", "video/mp4"}, {"mp3", "audio/mpeg"}, {"webm", "video/webm"}, {"mkv", "video/x-matroska"},
                {"html", "text/html"}, {"xml", "application/xml"}, {"srt", "application/x-subrip"}};
            if (M.count(toLower(ext))) mime = M.at(toLower(ext));
            auto meta = Json::mkObj();
            meta->set("name", fname);
            auto parents = Json::mkArr();
            parents->push(Json::mkStr(parentId));
            meta->set("parents", std::move(parents));
            std::string dest = "/" + fname;
            {
                std::string pp = trim(parentPath);
                while (!pp.empty() && pp.back() == '/') pp.pop_back();
                while (!pp.empty() && pp.front() == '/') pp = pp.substr(1);
                if (!pp.empty()) dest = "/" + pp + "/" + fname;
            }
            double t0 = nowSec();
            std::string jid = "?";
            if (size <= 5 * 1024 * 1024) {
                std::string data = readFile(local);
                std::string boundary = "gdriveToolBoundary" + std::to_string(time(nullptr));
                std::string body = "--" + boundary + "\r\nContent-Type: application/json; charset=UTF-8\r\n\r\n" +
                                   meta->dumps() + "\r\n--" + boundary + "\r\nContent-Type: " + mime +
                                   "\r\n\r\n" + data + "\r\n--" + boundary + "--\r\n";
                auto r = http(std::string(UPLOAD_BASE) + "/files?uploadType=multipart&supportsAllDrives=true",
                              {{"Authorization", "Bearer " + tok}, {"User-Agent", UA},
                               {"Content-Type", "multipart/related; boundary=" + boundary}},
                              body, "POST");
                if (r.status != 200 && r.status != 201)
                    throw ToolError("Yükleme başarısız: " + apiErrorText(r.status, r.body));
                try { jid = S(Json::parse(r.body)->get("id"), "?"); } catch (...) {}
            } else {
                auto r = http(std::string(UPLOAD_BASE) + "/files?uploadType=resumable&supportsAllDrives=true",
                              {{"Authorization", "Bearer " + tok}, {"User-Agent", UA},
                               {"Content-Type", "application/json; charset=UTF-8"},
                               {"X-Upload-Content-Type", mime},
                               {"X-Upload-Content-Length", std::to_string(size)}},
                              meta->dumps(), "POST");
                if (r.status != 200 && r.status != 201)
                    throw ToolError("Yükleme oturumu açılamadı: " + apiErrorText(r.status, r.body));
                std::string sessionUrl = r.headers.count("location") ? r.headers["location"] : "";
                if (sessionUrl.empty()) throw ToolError("Yükleme oturum URL'si alınamadı.");
                FILE* f = fopen(local.c_str(), "rb");
                if (!f) throw NotFoundError("Yerel dosya yok: " + local);
                long long sent = 0;
                size_t step = 8 * 1024 * 1024;
                char* chunk = (char*)malloc(step);
                while (true) {
                    size_t k = fread(chunk, 1, step, f);
                    if (k == 0) break;
                    bool last = sent + (long long)k == size;
                    char cr[128];
                    std::snprintf(cr, sizeof cr, "bytes %lld-%lld/%lld", sent, sent + (long long)k - 1, size);
                    auto rr = http(sessionUrl,
                                   {{"Authorization", "Bearer " + tok}, {"User-Agent", UA},
                                    {"Content-Type", mime}, {"Content-Range", cr}},
                                   std::string(chunk, k), "PUT");
                    if (!((last && (rr.status == 200 || rr.status == 201)) ||
                          (!last && (rr.status == 200 || rr.status == 201 || rr.status == 308))))
                        throw ToolError("Yükleme kesildi: " + apiErrorText(rr.status, rr.body));
                    if (rr.status == 200 || rr.status == 201)
                        try { jid = S(Json::parse(rr.body)->get("id"), "?"); } catch (...) {}
                    sent += (long long)k;
                    if (!QUIET)
                        std::fprintf(stderr, "\r  %.1f%% (%s / %s)", 100.0 * sent / size,
                                      humanSize(sent).c_str(), humanSize(size).c_str());
                }
                free(chunk);
                fclose(f);
                if (!QUIET) std::fprintf(stderr, "\n");
            }
            double dt = std::max(nowSec() - t0, 0.001);
            std::cout << "YÜKLENDİ: " << dest << "  (" << humanSize(size) << ", "
                      << ((long long)(dt * 10)) / 10.0 << " sn, ~" << humanSize((long long)(size / dt))
                      << "/sn)  id=" << jid << "\n";
            return 0;
        }
        if (cmd == "download") {
            if (args.size() < 2) { std::cerr << "HATA: remote yol ver\n"; return 1; }
            std::string fid = resolvePath(tok, args[1]);
            auto meta = v3("GET", "/files/" + fid, tok,
                          {{"fields", "id,name,mimeType,size"}, {"supportsAllDrives", "true"}});
            std::string name = S(meta->get("name"), "dosya");
            std::string dest = args.size() > 2 ? args[2] : ".";
            struct stat st;
            if (stat(dest.c_str(), &st) == 0 && S_ISDIR(st.st_mode))
                dest += "/" + name;
            std::string mime = S(meta->get("mimeType"));
            std::string url;
            static const std::map<std::string, std::pair<std::string, std::string>> EXPORTS = {
                {"application/vnd.google-apps.document", {"application/vnd.openxmlformats-officedocument.wordprocessingml.document", ".docx"}},
                {"application/vnd.google-apps.spreadsheet", {"application/vnd.openxmlformats-officedocument.spreadsheetml.sheet", ".xlsx"}},
                {"application/vnd.google-apps.presentation", {"application/vnd.openxmlformats-officedocument.presentationml.presentation", ".pptx"}},
                {"application/vnd.google-apps.drawing", {"image/png", ".png"}}};
            if (EXPORTS.count(mime)) {
                auto [expMime, ext] = EXPORTS.at(mime);
                if (dest.rfind('.') == std::string::npos || dest.rfind('.') < dest.rfind('/')) dest += ext;
                url = std::string(V3) + "/files/" + fid + "/export?mimeType=" + urlEncode(expMime);
            } else {
                url = std::string(V3) + "/files/" + fid + "?alt=media&supportsAllDrives=true";
            }
            // indir
            CURL* c = curl_easy_init();
            FILE* f = fopen(dest.c_str(), "wb");
            double t0 = nowSec();
            long long total = 0;
            long long sizeHint = meta->get("size") && meta->get("size")->isNum() ? meta->get("size")->asInt() : 0;
            curl_easy_setopt(c, CURLOPT_URL, url.c_str());
            curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
            curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, 0L);
            curl_easy_setopt(c, CURLOPT_USERAGENT, UA);
            curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
            struct curl_slist* hl = nullptr;
            hl = curl_slist_append(hl, ("Authorization: Bearer " + tok).c_str());
            curl_easy_setopt(c, CURLOPT_HTTPHEADER, hl);
            curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
                return fwrite(p, 1, s * n, (FILE*)u); });
            curl_easy_setopt(c, CURLOPT_WRITEDATA, f);
            CURLcode rc = curl_easy_perform(c);
            curl_slist_free_all(hl);
            curl_easy_cleanup(c);
            fclose(f);
            if (rc != CURLE_OK) throw ToolError(std::string("İndirme başarısız: ") + curl_easy_strerror(rc));
            struct stat st2;
            stat(dest.c_str(), &st2);
            total = st2.st_size;
            double dt = std::max(nowSec() - t0, 0.001);
            std::cout << "İNDİRİLDİ: " << dest << "  (" << humanSize(total) << ", "
                      << ((long long)(dt * 10)) / 10.0 << " sn)\n";
            return 0;
        }
        if (cmd == "rename") {
            if (args.size() < 3) { std::cerr << "HATA: path new_name ver\n"; return 1; }
            std::string fid = resolvePath(tok, args[1]);
            auto body = Json::mkObj();
            body->set("name", args[2]);
            v3("PATCH", "/files/" + fid, tok, {{"supportsAllDrives", "true"}}, body.get());
            std::cout << "AD DEĞİŞTİ: " << args[1] << " -> " << args[2] << "\n";
            return 0;
        }
        if (cmd == "move") {
            if (args.size() < 3) { std::cerr << "HATA: path dest ver\n"; return 1; }
            std::string fid = resolvePath(tok, args[1]);
            auto meta = v3("GET", "/files/" + fid, tok, {{"fields", "parents,name"}, {"supportsAllDrives", "true"}});
            std::string destId = ensureFolder(tok, args[2], false);
            std::string oldParents;
            const Json* ps = meta->get("parents");
            if (ps && ps->isArr()) {
                for (auto& pV : ps->arr) { if (!oldParents.empty()) oldParents += ","; oldParents += pV->asStr(); }
            }
            v3("PATCH", "/files/" + fid, tok,
               {{"addParents", destId}, {"removeParents", oldParents}, {"supportsAllDrives", "true"}},
               Json::mkObj().get());
            std::cout << "TAŞINDI: " << args[1] << " -> " << args[2] << "/\n";
            return 0;
        }
        if (cmd == "rm") {
            if (args.size() < 2) { std::cerr << "HATA: path ver\n"; return 1; }
            std::string fid = resolvePath(tok, args[1]);
            if (hard) {
                v3("DELETE", "/files/" + fid, tok, {{"supportsAllDrives", "true"}});
                std::cout << "KALICI SİLİNDİ: " << args[1] << "\n";
            } else {
                auto body = Json::mkObj();
                body->set("trashed", true);
                v3("PATCH", "/files/" + fid, tok, {{"supportsAllDrives", "true"}}, body.get());
                std::cout << "ÇÖPE ATILDI: " << args[1] << "\n";
            }
            return 0;
        }
        if (cmd == "trash-list") {
            auto d = v3("GET", "/files", tok,
                        {{"q", "trashed = true"}, {"fields", "files(id,name,mimeType,size,trashedTime)"},
                         {"pageSize", "200"}, {"supportsAllDrives", "true"}, {"includeItemsFromAllDrives", "true"}});
            const Json* files = d->get("files");
            if (!files || !files->isArr() || files->arr.empty()) {
                std::cout << "Çöp kutusu boş.\n";
                return 0;
            }
            for (auto& fV : files->arr) {
                const Json* f = fV.get();
                std::cout << S(f->get("trashedTime")).substr(0, 19) << "  " << std::right << std::setw(10)
                          << humanSize(f->get("size") && f->get("size")->isNum() ? f->get("size")->asInt() : -1)
                          << "  " << S(f->get("name")) << "\n";
            }
            std::cout << "Toplam: " << files->arr.size() << " öğe\n";
            return 0;
        }
        if (cmd == "empty-trash") {
            auto r = http(std::string(V2) + "/files/trash",
                          {{"Authorization", "Bearer " + tok}, {"User-Agent", UA}}, "", "DELETE");
            if (r.status == 200 || r.status == 204) {
                std::cout << "ÇÖP KUTUSU BOŞALTILDI.\n";
                return 0;
            }
            say("v2 toplu boşaltma olmadı (HTTP " + std::to_string(r.status) + "), tek tek siliniyor...");
            long n = 0;
            while (true) {
                auto d = v3("GET", "/files", tok,
                            {{"q", "trashed = true"}, {"fields", "files(id,name)"}, {"pageSize", "100"},
                             {"supportsAllDrives", "true"}, {"includeItemsFromAllDrives", "true"}});
                const Json* files = d->get("files");
                if (!files || !files->isArr() || files->arr.empty()) break;
                for (auto& fV : files->arr) {
                    v3("DELETE", "/files/" + fV->get("id")->asStr(), tok, {{"supportsAllDrives", "true"}});
                    n++;
                    say("  silindi: " + S(fV->get("name")));
                }
            }
            std::cout << "ÇÖP KUTUSU BOŞALTILDI (" << n << " öğe).\n";
            return 0;
        }
        std::cerr << "HATA: bilinmeyen komut: " << cmd << "\n";
        return 1;
    } catch (ToolError& e) {
        say("HATA: " + std::string(e.what()));
        return e.exitCode;
    } catch (std::exception& e) {
        say(std::string("HATA: ") + e.what());
        return 1;
    }
}
