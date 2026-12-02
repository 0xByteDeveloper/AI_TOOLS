// yandex_tool.cpp — Yandex Disk CLI (C++ portu) v1.1.0
// Python yandex_tool.py: info/upload/download/list(-R)/mkdir/delete/exists/publish/
// unpublish/move/copy/rename/trash-list/trash-delete/trash-restore/empty-trash/
// save-url/auth-url/auth-code/auth-device/auth-refresh. Token keşfi + progress + retry.
#include "common/httpx.hpp"
#include "common/util.hpp"
#include "common/args.hpp"
#include <sys/stat.h>
#include <unistd.h>
#include <cstdio>
#include <deque>
#include <iomanip>
#include <cstring>
#include <iostream>
#include <map>

using namespace jt;

static const char* VERSION = "1.1.0";
static const char* API_BASE = "https://cloud-api.yandex.net/v1/disk";
static const char* OAUTH_AUTHORIZE = "https://oauth.yandex.ru/authorize";
static const char* OAUTH_TOKEN_URL = "https://oauth.yandex.ru/token";
static const char* OAUTH_DEVICE_CODE_URL = "https://oauth.yandex.ru/device/code";
static const char* DEFAULT_CLIENT_ID = "86b6fc45ef624e86a7cae043eb78aa60";
static const char* DEFAULT_CLIENT_SECRET = "fc392e0e93b74f6b99a2d1fc1301f530";
static const long DEFAULT_TIMEOUT = 30, DEFAULT_RETRIES = 3, DEFAULT_OP_TIMEOUT = 300;
static bool QUIET = false;

struct ToolError : std::runtime_error {
    int exitCode;
    explicit ToolError(const std::string& m, int c = 1) : std::runtime_error(m), exitCode(c) {}
};
struct AuthError : ToolError { explicit AuthError(const std::string& m) : ToolError(m, 2) {} };
struct NetworkError : ToolError { explicit NetworkError(const std::string& m) : ToolError(m, 6) {} };
struct ApiError : ToolError {
    long status;
    explicit ApiError(long st, const std::string& code, const std::string& msg)
        : ToolError(msg.empty() ? "HTTP " + std::to_string(st) + " " + code : msg),
          status(st) {
        exitCode = st == 401 || st == 403 ? 2 : st == 404 ? 3 : st == 409 || st == 412 ? 4 : st == 507 ? 5
               : st >= 500 ? 6 : 1;
    }
};

static void eprint(const std::string& s) { std::cerr << s << "\n"; }
static std::string humanSize(long long n, bool has = true) {
    if (!has) return "-";
    double f = (double)n;
    static const char* U[] = {"B", "KB", "MB", "GB", "TB"};
    int u = 0;
    while (std::fabs(f) >= 1024 && u < 4) { f /= 1024.0; u++; }
    char buf[40];
    if (u == 0) std::snprintf(buf, sizeof buf, "%d B", (int)f);
    else std::snprintf(buf, sizeof buf, "%.2f %s", f, U[u]);
    return buf;
}
static void outJson(const Json& j) { std::cout << Json::dumpsPretty(j, 2) << "\n"; }

// ---------- HTTP (form/JSON, Retry-After'li yeniden deneme) ----------
struct HttpResp { long status; std::string body; };
static HttpResp httpRequest(const std::string& method, const std::string& url,
                            const std::vector<std::pair<std::string, std::string>>& headers,
                            const std::string& body, long timeout, long retries) {
    CURL* c = curl_easy_init();
    std::string buf;
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_HTTP_VERSION, (long)CURL_HTTP_VERSION_1_1);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, timeout * 1000);
    curl_easy_setopt(c, CURLOPT_USERAGENT, "ai-tools-yandex/1.1.0");
    struct curl_slist* hdrs = nullptr;
    for (auto& [k, v] : headers) hdrs = curl_slist_append(hdrs, (k + ": " + v).c_str());
    if (!body.empty()) {
        curl_easy_setopt(c, CURLOPT_POSTFIELDS, body.c_str());
        curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, (long)body.size());
    }
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, hdrs);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
        ((std::string*)u)->append(p, s * n); return s * n; });
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &buf);
    CURLcode rc;
    for (long attempt = 1; ; attempt++) {
        rc = curl_easy_perform(c);
        long code = 0;
        curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
        if (rc == CURLE_OK) {
            if ((code == 429 || code == 500 || code == 502 || code == 503 || code == 504) && attempt < retries) {
                sleepSec(std::min(attempt * 2.0, 30.0));
                continue;
            }
            curl_slist_free_all(hdrs);
            curl_easy_cleanup(c);
            return {code, std::move(buf)};
        }
        if (attempt < retries) { sleepSec(attempt * 2.0); continue; }
        curl_slist_free_all(hdrs);
        curl_easy_cleanup(c);
        throw NetworkError(std::string("Network error: ") + curl_easy_strerror(rc));
    }
}

// ---------- API ----------
static jt::JsonPtr api(const std::string& method, const std::string& path,
                       const std::vector<std::pair<std::string, std::string>>& params,
                       const std::string& token, long timeout, long retries) {
    std::string url = startsWith(path, "http") ? path : std::string(API_BASE) + path;
    if (!params.empty()) {
        url += contains(url, "?") ? "&" : "?";
        bool first = true;
        for (auto& [k, v] : params) {
            if (!first) url += "&";
            first = false;
            url += k + "=" + urlEncode(v);
        }
    }
    std::vector<std::pair<std::string, std::string>> hdrs{{"Accept", "application/json"}};
    if (!token.empty()) hdrs.emplace_back("Authorization", "OAuth " + token);
    auto r = httpRequest(method, url, hdrs, "", timeout, retries);
    if (r.status >= 400) {
        std::string errCode, errMsg;
        try {
            if (!r.body.empty()) {
                auto d = Json::parse(r.body);
                errCode = S(d->get("error"));
                errMsg = S(d->get("message"));
                if (errMsg.empty()) errMsg = S(d->get("description"));
            }
        } catch (...) {}
        throw ApiError(r.status, errCode, errMsg);
    }
    if (r.body.empty()) return Json::mkObj();
    try { return Json::parse(r.body); }
    catch (...) {
        auto j = Json::mkObj();
        j->set("_raw", r.body.substr(0, 1000));
        return j;
    }
}

// ---------- token kesfi ----------
static std::string cleanToken(std::string t) {
    t = trim(t);
    if (startsWith(t, "\"") && endsWith(t, "\"")) t = t.substr(1, t.size() - 2);
    if (startsWith(t, "'") && endsWith(t, "'")) t = t.substr(1, t.size() - 2);
    std::string low = toLower(t);
    if (startsWith(low, "oauth ")) t = trim(t.substr(6));
    return t;
}
static std::string readTokenFile(const std::string& path) {
    try {
        std::string data = readFile(path);
        if (endsWith(path, ".json")) {
            auto d = Json::parse(data);
            std::string t = S(d->get("access_token"));
            if (t.empty()) t = S(d->get("token"));
            return t;
        }
        for (auto& line : split(data, '\n')) {
            std::string l = trim(line);
            if (!l.empty() && !startsWith(l, "#")) return l;
        }
    } catch (...) {}
    return "";
}
static std::pair<std::string, std::string> findToken(const std::string& explicitToken) {
    if (!explicitToken.empty()) {
        std::string t = cleanToken(explicitToken);
        if (!t.empty()) return {t, "--token"};
    }
    if (const char* env = getenv("YANDEX_DISK_TOKEN")) {
        std::string t = cleanToken(env);
        if (!t.empty()) return {t, "env YANDEX_DISK_TOKEN"};
    }
    static const char* names[] = {"yandex_token.txt", "token.txt", "yandex_auth.json"};
    for (auto n : names) {
        std::string p = "./" + std::string(n);
        if (access(p.c_str(), F_OK) == 0) {
            std::string t = cleanToken(readTokenFile(p));
            if (!t.empty()) return {t, p};
        }
        p = "/home/z/my-project/AI_TOOLS/Cloud_Yandex/" + std::string(n);
        if (access(p.c_str(), F_OK) == 0) {
            std::string t = cleanToken(readTokenFile(p));
            if (!t.empty()) return {t, p};
        }
    }
    for (auto p : {"/home/z/.yandex_disk_token",
                   "/home/z/.config/yandex-disk-tool/token.txt",
                   "/home/z/.config/yandex-disk-tool/auth.json"}) {
        if (access(p, F_OK) == 0) {
            std::string t = cleanToken(readTokenFile(p));
            if (!t.empty()) return {t, p};
        }
    }
    return {"", ""};
}
static std::string requireToken(ArgParser& ap) {
    auto [t, src] = findToken(ap.has("token") ? ap.get("token") : "");
    if (t.empty())
        throw AuthError("No Yandex OAuth token. Pass --token TOKEN, set YANDEX_DISK_TOKEN, "
                        "or put the token in yandex_token.txt (see SKILL.md / README.md).");
    return t;
}
static void clientCreds(ArgParser& ap, std::string& cid, std::string& sec) {
    cid = ap.has("client-id") ? ap.get("client-id") : "";
    if (cid.empty()) if (const char* e = getenv("YANDEX_CLIENT_ID")) cid = e;
    if (cid.empty()) cid = DEFAULT_CLIENT_ID;
    sec = ap.has("client-secret") ? ap.get("client-secret") : "";
    if (sec.empty()) if (const char* e = getenv("YANDEX_CLIENT_SECRET")) sec = e;
    if (sec.empty()) sec = DEFAULT_CLIENT_SECRET;
}

// ---------- yukleme/indirme akisi ----------
struct Progress {
    long long total, done = 0, next = 0;
    double t0 = nowSec();
    std::string label;
    Progress(long long t, std::string l) : total(t), label(std::move(l)) {}
    void update(long long n) {
        done += n;
        if (total) {
            long long step = std::max(total / 10, 1LL);
            if (done >= next || done >= total) { next = ((done / step) + 1) * step; log(); }
        } else if (done >= next) { next = done + 5 * 1024 * 1024; log(); }
    }
    void log() {
        if (QUIET) return;
        double el = std::max(nowSec() - t0, 1e-6);
        std::string speed = humanSize((long long)(done / el));
        if (total)
            std::fprintf(stderr, "  %s: %s / %s (%.0f%%, %s/s)\n", label.c_str(),
                         humanSize(done).c_str(), humanSize(total).c_str(),
                         100.0 * done / total, speed.c_str());
        else
            std::fprintf(stderr, "  %s: %s (%s/s)\n", label.c_str(), humanSize(done).c_str(), speed.c_str());
    }
};

static long long putFileStream(const std::string& href, const std::string& localPath,
                               long long size, const std::string& label, long timeout) {
    FILE* f = fopen(localPath.c_str(), "rb");
    if (!f) throw ToolError("Local file not found: " + localPath);
    Progress prog(size, label);
    CURL* c = curl_easy_init();
    std::string respBuf;
    curl_easy_setopt(c, CURLOPT_URL, href.c_str());
    curl_easy_setopt(c, CURLOPT_UPLOAD, 1L);
    curl_easy_setopt(c, CURLOPT_READFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
        auto* pr = (std::pair<FILE*, Progress*>*)u;
        size_t k = fread(p, 1, s * n, pr->first);
        if (k) pr->second->update((long long)k);
        return k; });
    std::pair<FILE*, Progress*> ctx{f, &prog};
    curl_easy_setopt(c, CURLOPT_READDATA, &ctx);
    curl_easy_setopt(c, CURLOPT_INFILESIZE_LARGE, (curl_off_t)size);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, 0L);  // akis: sure siniri yok (Python davranisi)
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
        ((std::string*)u)->append(p, s * n); return s * n; });
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &respBuf);
    CURLcode rc = curl_easy_perform(c);
    long code = 0;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
    curl_easy_cleanup(c);
    fclose(f);
    if (rc != CURLE_OK || (code != 200 && code != 201 && code != 204))
        throw ApiError(rc == CURLE_OK ? code : 0, "", "Upload failed (HTTP " + std::to_string(code) + "): "
                       + (rc == CURLE_OK ? respBuf.substr(0, 300) : std::string(curl_easy_strerror(rc))));
    return prog.done;
}

static long long getFileStream(const std::string& href, const std::string& outPath,
                               const std::string& label, long timeout, bool overwrite, long retries) {
    if (access(outPath.c_str(), F_OK) == 0 && !overwrite)
        throw ToolError("Local file already exists: " + outPath + " (use --overwrite to replace it)");
    std::string tmp = outPath + ".part";
    for (long attempt = 1; ; attempt++) {
        FILE* f = fopen(tmp.c_str(), "wb");
        if (!f) throw ToolError("cannot write " + tmp);
        Progress prog(0, label);
        CURL* c = curl_easy_init();
        curl_easy_setopt(c, CURLOPT_URL, href.c_str());
        curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(c, CURLOPT_USERAGENT, "ai-tools-yandex/1.1.0");
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
            auto* pr = (std::pair<FILE*, Progress*>*)u;
            size_t k = s * n;
            if (fwrite(p, 1, k, pr->first) == k) pr->second->update((long long)k);
            return k; });
        std::pair<FILE*, Progress*> ctx{f, &prog};
        curl_easy_setopt(c, CURLOPT_WRITEDATA, &ctx);
        // toplam boyut icin header callback
        curl_easy_setopt(c, CURLOPT_HEADERFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
            std::string h(p, s * n);
            if (startsWith(toLower(h), "content-length:")) {
                auto* pr = (std::pair<FILE*, Progress*>*)u;
                pr->second->total = atoll(trim(h.substr(15)).c_str());
            }
            return s * n; });
        curl_easy_setopt(c, CURLOPT_HEADERDATA, &ctx);
        CURLcode rc = curl_easy_perform(c);
        curl_easy_cleanup(c);
        fclose(f);
        if (rc == CURLE_OK) {
            std::rename(tmp.c_str(), outPath.c_str());
            return prog.done;
        }
        unlink(tmp.c_str());
        if (attempt < retries) {
            eprint("  transfer interrupted; retrying " + std::to_string(attempt) + "/" + std::to_string(retries - 1));
            sleepSec(attempt * 2.0);
            continue;
        }
        throw NetworkError(std::string("Download failed after ") + std::to_string(retries) + " attempts");
    }
}

static void waitOperation(const std::string& opHref, const std::string& token, long timeout = DEFAULT_OP_TIMEOUT) {
    if (opHref.empty() || opHref.find("/operations/") == std::string::npos) return;
    double start = nowSec();
    while (true) {
        auto op = api("GET", opHref, {}, token, DEFAULT_TIMEOUT, DEFAULT_RETRIES);
        std::string status = S(op->get("status"));
        if (status == "success") return;
        if (status == "failed")
            throw ToolError("Yandex operation failed: " + op->dumps().substr(0, 300));
        if (nowSec() - start > timeout)
            throw NetworkError("Timed out waiting for Yandex operation (last status: " +
                               (status.empty() ? "unknown" : status) + ")");
        sleepSec(1.0);
    }
}

static std::string normalizeRemote(std::string p) {
    std::string s = trim(p);
    if (startsWith(s, "disk:")) s = s.substr(5);
    while (!s.empty() && s[0] == '/') s = s.substr(1);
    while (s.size() > 1 && s.back() == '/') s.pop_back();
    if (s.empty()) return "/";
    return "/" + s;
}
static std::string remoteParent(const std::string& remote) {
    size_t p = remote.rfind('/');
    if (p == std::string::npos || p == 0) return "/";
    return remote.substr(0, p);
}
static std::string normalizeTrash(std::string p) {
    std::string s = trim(p);
    if (startsWith(s, "trash:")) s = s.substr(6);
    else if (startsWith(s, "disk:")) s = s.substr(5);
    while (!s.empty() && s[0] == '/') s = s.substr(1);
    while (s.size() > 1 && s.back() == '/') s.pop_back();
    if (s.empty()) return "trash:/";
    return "trash:/" + s;
}
static void ensureDir(const std::string& path, const std::string& token, long timeout, long retries) {
    std::string cur;
    for (auto& seg : split(normalizeRemote(path), '/')) {
        if (seg.empty()) continue;
        cur += "/" + seg;
        try {
            api("PUT", "/resources", {{"path", cur}}, token, timeout, retries);
        } catch (ApiError& e) { if (e.status != 409) throw; }
    }
}
static std::string resolveTrashPath(const std::string& path, const std::string& token, long timeout, long retries) {
    try {
        api("GET", "/trash/resources", {{"path", path}, {"fields", "type,name"}}, token, timeout, retries);
        return path;
    } catch (ApiError& e) { if (e.status != 404) throw; }
    std::string rest = path.substr(6);
    while (!rest.empty() && rest[0] == '/') rest = rest.substr(1);
    while (!rest.empty() && rest.back() == '/') rest.pop_back();
    std::string parent, want;
    size_t sl = rest.rfind('/');
    if (sl != std::string::npos) { parent = "trash:/" + rest.substr(0, sl); want = rest.substr(sl + 1); }
    else { parent = "trash:/"; want = rest; }
    if (want.empty()) throw ToolError("Pick a specific item; see trash-list");
    auto r = api("GET", "/trash/resources",
                 {{"path", parent}, {"limit", "1000"},
                  {"fields", "_embedded.items.name,_embedded.items.path,_embedded.items.type,_embedded.items.modified"}},
                 token, timeout, retries);
    std::vector<const Json*> cands;
    const Json* items = Jp(r.get(), "_embedded", "items");
    if (items && items->isArr()) {
        for (auto& iV : items->arr) {
            const Json* i = iV.get();
            if (S(i->get("name")) == want) cands.push_back(i);
        }
        if (cands.empty())
            for (auto& iV : items->arr) {
                const Json* i = iV.get();
                if (startsWith(S(i->get("name")), want + "_")) cands.push_back(i);
            }
    }
    if (cands.empty())
        throw ToolError("No trash item matches '" + want + "' under " + parent + " — run trash-list");
    if (cands.size() > 1)
        std::sort(cands.begin(), cands.end(), [](const Json* a, const Json* b) {
            return S(a->get("modified")) > S(b->get("modified")); });
    std::string real = S(cands[0]->get("path"));
    if (real.empty()) throw ToolError("Trash item has no path; run trash-list");
    return real;
}

// ---------- OAuth yardimcilari ----------
static std::pair<long, jt::JsonPtr> oauthPost(const std::string& url,
                                              const std::vector<std::pair<std::string, std::string>>& form, long retries = 2) {
    std::string body;
    bool first = true;
    for (auto& [k, v] : form) {
        if (!first) body += "&";
        first = false;
        body += k + "=" + urlEncode(v);
    }
    auto r = httpRequest("POST", url,
                         {{"Content-Type", "application/x-www-form-urlencoded"}, {"Accept", "application/json"}},
                         body, 30, retries);
    try { return {r.status, Json::parse(r.body)}; }
    catch (...) {
        auto j = Json::mkObj();
        j->set("error", "invalid_response");
        j->set("error_description", r.body.substr(0, 200));
        return {r.status, std::move(j)};
    }
}
static void handleOauthResult(ArgParser& ap, const Json& d, const std::string& source) {
    std::string token = S(d.get("access_token"));
    if (token.empty()) throw AuthError("OAuth response has no access_token: " + d.dumps().substr(0, 300));
    std::string refresh = S(d.get("refresh_token"));
    std::vector<std::string> saved;
    if (!ap.hasFlag("no-save")) {
        writeFile("yandex_token.txt", token + "\n");
        auto j = Json::mkObj();
        j->set("access_token", token);
        j->set("refresh_token", refresh);
        if (d.get("expires_in")) j->set("expires_in", d.get("expires_in")->clone()); else j->set("expires_in", Json::mkNull());
        j->set("token_type", S(d.get("token_type")));
        j->set("scope", S(d.get("scope")));
        j->set("obtained_via", source);
        time_t t; time(&t);
        char buf[40];
        struct tm tmv; localtime_r(&t, &tmv);
        strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tmv);
        j->set("saved_at", buf);
        writeFile("yandex_auth.json", Json::dumpsPretty(*j, 2));
        char cwd[1024];
        if (getcwd(cwd, sizeof cwd)) {
            saved.push_back(std::string(cwd) + "/yandex_token.txt");
            saved.push_back(std::string(cwd) + "/yandex_auth.json");
        }
    }
    if (ap.hasFlag("json")) {
        auto o = Json::mkObj();
        o->set("ok", true);
        o->set("access_token", token);
        o->set("refresh_token", refresh);
        if (d.get("expires_in")) o->set("expires_in", d.get("expires_in")->clone()); else o->set("expires_in", Json::mkNull());
        auto s = Json::mkArr();
        for (auto& p : saved) s->push(Json::mkStr(p));
        o->set("saved_to", std::move(s));
        outJson(*o);
    } else {
        std::cout << "Access token:  " << token << "\n";
        if (!refresh.empty()) std::cout << "Refresh token: " << refresh << "\n";
        if (d.get("expires_in") && d.get("expires_in")->isNum())
            std::cout << "Expires in:    " << d.get("expires_in")->asInt() << " s\n";
        if (!saved.empty()) {
            std::string joined;
            for (auto& p : saved) { if (!joined.empty()) joined += ", "; joined += p; }
            std::cout << "Saved to: " << joined << "\n";
        }
    }
}

// ---------- alt komutlar ----------
static int cmdInfo(ArgParser& ap) {
    std::string token = requireToken(ap);
    auto d = api("GET", "/", {}, token, ap.getInt("timeout"), ap.getInt("retries"));
    bool hasTotal = d->get("total_space") && d->get("total_space")->isNum();
    long long total = hasTotal ? d->get("total_space")->asInt() : 0;
    bool hasUsed = d->get("used_space") && d->get("used_space")->isNum();
    long long used = hasUsed ? d->get("used_space")->asInt() : 0;
    bool hasTrash = d->get("trash_size") && d->get("trash_size")->isNum();
    long long trash = hasTrash ? d->get("trash_size")->asInt() : 0;
    const Json* user = d->get("user");
    if (ap.hasFlag("json")) {
        auto o = Json::mkObj();
        o->set("ok", true);
        auto u = Json::mkObj();
        u->set("login", S(Jp(user, "login")));
        u->set("display_name", S(Jp(user, "display_name")));
        u->set("uid", S(Jp(user, "uid")));
        o->set("user", std::move(u));
        o->set("total_space", (long long)total);
        o->set("used_space", (long long)used);
        if (hasTotal && hasUsed) o->set("free_space", total - used); else o->set("free_space", Json::mkNull());
        o->set("trash_size", (long long)trash);
        outJson(*o);
    } else {
        if (user) {
            if (!S(Jp(user, "login")).empty())
                std::cout << "User:   " << (S(Jp(user, "display_name")).empty() ? "?" : S(Jp(user, "display_name")))
                          << " (" << S(Jp(user, "login")) << ")\n";
        }
        if (hasTotal) std::cout << "Total:  " << humanSize(total) << "\n";
        if (hasUsed) {
            std::string pct;
            if (hasTotal) { char b[16]; std::snprintf(b, sizeof b, "%.1f%%", 100.0 * used / total); pct = std::string(" (") + b + ")"; }
            std::cout << "Used:   " << humanSize(used) << pct << "\n";
        }
        if (hasTotal && hasUsed) {
            long long free = total - used;
            std::string note = free < (1LL << 30) ? "   [LOW]" : "";
            std::cout << "Free:   " << humanSize(free) << note << "\n";
        }
        if (hasTrash) std::cout << "Trash:  " << humanSize(trash) << "\n";
    }
    return 0;
}

static int cmdUpload(ArgParser& ap) {
    std::string local = ap.get("local");
    struct stat st;
    if (stat(local.c_str(), &st) != 0) throw ToolError("Local file not found: " + local);
    std::string remote = ap.has("remote") ? normalizeRemote(ap.get("remote"))
                                          : "/" + local.substr(local.rfind('/') + 1);
    if (remote == "/") throw ToolError("Remote path cannot be the disk root");
    std::string token = requireToken(ap);
    try {
        auto meta = api("GET", "/resources", {{"path", remote}, {"fields", "type"}},
                        token, ap.getInt("timeout"), ap.getInt("retries"));
        std::string type = S(meta->get("type"));
        if (type == "dir")
            remote = remote + (remote.back() == '/' ? "" : "/") + local.substr(local.rfind('/') + 1);
        else if (!ap.hasFlag("overwrite"))
            throw ToolError("Remote already exists: " + remote + " (use --overwrite to replace)");
    } catch (ApiError& e) { if (e.status != 404) throw; }
    ensureDir(remoteParent(remote), token, ap.getInt("timeout"), ap.getInt("retries"));
    auto link = api("GET", "/resources/upload",
                    {{"path", remote}, {"overwrite", ap.hasFlag("overwrite") ? "true" : "false"}},
                    token, ap.getInt("timeout"), ap.getInt("retries"));
    std::string href = S(link->get("href"));
    if (href.empty()) throw ToolError("No upload href returned by the API");
    long long size = st.st_size;
    long long done = putFileStream(href, local, size, "Uploading " + local + " -> " + remote, ap.getInt("timeout"));
    long long rsize = 0; bool hasR = false;
    try {
        auto meta = api("GET", "/resources", {{"path", remote}, {"fields", "size"}},
                        token, ap.getInt("timeout"), ap.getInt("retries"));
        if (meta->get("size") && meta->get("size")->isNum()) { rsize = meta->get("size")->asInt(); hasR = true; }
    } catch (...) {}
    if (ap.hasFlag("json")) {
        auto o = Json::mkObj();
        o->set("ok", true); o->set("local", local); o->set("remote", remote);
        o->set("bytes", size);
        if (hasR) o->set("remote_size", rsize); else o->set("remote_size", Json::mkNull());
        outJson(*o);
    } else {
        std::cout << "Uploaded: " << local << " -> " << remote << " (" << humanSize(size) << ")\n";
        if (hasR && rsize != size)
            eprint("WARNING: remote size differs (local " + std::to_string(size) + " / remote " + std::to_string(rsize) + ")");
    }
    (void)done;
    return 0;
}

static int cmdDownload(ArgParser& ap) {
    std::string token = requireToken(ap);
    std::string remote = normalizeRemote(ap.get("remote"));
    if (remote == "/") throw ToolError("Remote path must be a file, not the disk root");
    std::string outPath = ap.has("out") ? ap.get("out") : remote.substr(remote.rfind('/') + 1);
    auto link = api("GET", "/resources/download", {{"path", remote}},
                    token, ap.getInt("timeout"), ap.getInt("retries"));
    std::string href = S(link->get("href"));
    if (href.empty()) throw ToolError("No download href returned by the API");
    long long got = getFileStream(href, outPath, "Downloading " + remote,
                                  ap.getInt("timeout"), ap.hasFlag("overwrite"), ap.getInt("retries"));
    if (ap.hasFlag("json")) {
        auto o = Json::mkObj();
        o->set("ok", true); o->set("remote", remote); o->set("local", outPath); o->set("bytes", got);
        outJson(*o);
    } else {
        std::cout << "Downloaded: " << remote << " -> " << outPath << " (" << humanSize(got) << ")\n";
    }
    return 0;
}

static jt::JsonPtr listItem(const Json* i) {
    auto d = Json::mkObj();
    d->set("name", S(i->get("name")));
    d->set("type", S(i->get("type")));
    if (i->get("size") && i->get("size")->isNum()) d->set("size", i->get("size")->asInt());
    d->set("modified", S(i->get("modified")));
    d->set("path", S(i->get("path")));
    d->set("public_url", S(i->get("public_url")));
    return d;
}

static int cmdList(ArgParser& ap) {
    std::string token = requireToken(ap);
    std::string path = normalizeRemote(ap.has("path") ? ap.get("path") : "/");
    long timeout = ap.getInt("timeout"), retries = ap.getInt("retries");
    if (ap.hasFlag("recursive")) {
        std::vector<std::pair<long, const Json*>> rows;
        std::deque<std::pair<std::string, long>> queue{{path, 0}};
        long listedDirs = 0;
        while (!queue.empty() && listedDirs < 300 && rows.size() < 10000) {
            auto [cur, depth] = queue.front();
            queue.pop_front();
            listedDirs++;
            long offset = 0;
            while (true) {
                auto r = api("GET", "/resources", {{"path", cur}, {"limit", "100"}, {"offset", std::to_string(offset)}},
                             token, timeout, retries);
                if (S(r->get("type")) == "file") { if (offset == 0) rows.emplace_back(depth, r->clone().release()); break; }
                const Json* items = Jp(r.get(), "_embedded", "items");
                long n = 0;
                if (items && items->isArr()) {
                    for (auto& iV : items->arr) {
                        const Json* i = iV.get();
                        rows.emplace_back(depth + 1, i->clone().release());
                        n++;
                        if (S(i->get("type")) == "dir") queue.emplace_back(S(i->get("path")), depth + 1);
                    }
                }
                if (n < 100) break;
                offset += 100;
            }
        }
        if (ap.hasFlag("json")) {
            auto o = Json::mkObj();
            o->set("ok", true); o->set("path", path); o->set("recursive", true);
            o->set("total", (long long)rows.size());
            auto arr = Json::mkArr();
            for (auto& [d, i] : rows) { auto it = listItem(i); it->set("depth", (long long)d); arr->push(std::move(it)); }
            o->set("items", std::move(arr));
            outJson(*o);
        } else {
            std::cout << "Recursive contents of " << path << " (" << rows.size() << " items):\n";
            for (auto& [d, i] : rows) {
                std::string pad(d * 2, ' ');
                if (S(i->get("type")) == "dir")
                    std::cout << pad << "[DIR]   " << S(i->get("name")) << "/\n";
                else
                    std::cout << pad << std::left << std::setw(8) << humanSize(i->get("size") && i->get("size")->isNum() ? i->get("size")->asInt() : 0)
                              << " " << S(i->get("name")) << "\n";
            }
        }
        return 0;
    }
    auto r = api("GET", "/resources",
                 {{"path", path}, {"limit", std::to_string(ap.getInt("limit"))}, {"offset", std::to_string(ap.getInt("offset"))}},
                 token, timeout, retries);
    if (S(r->get("type")) == "file") {
        auto item = listItem(r.get());
        if (ap.hasFlag("json")) {
            auto o = Json::mkObj();
            o->set("ok", true); o->set("path", path);
            auto arr = Json::mkArr(); arr->push(std::move(item));
            o->set("items", std::move(arr));
            outJson(*o);
        } else {
            std::cout << S(item->get("name")) << "  " << humanSize(item->get("size") && item->get("size")->isNum() ? item->get("size")->asInt() : 0)
                      << "  " << S(item->get("modified")) << "\n";
        }
        return 0;
    }
    const Json* emb = Jp(r.get(), "_embedded");
    const Json* items = Jp(emb, "items");
    std::vector<const Json*> vec;
    if (items && items->isArr()) for (auto& iV : items->arr) vec.push_back(iV.get());
    long total = emb && emb->get("total") && emb->get("total")->isNum() ? (long)emb->get("total")->asInt() : (long)vec.size();
    std::sort(vec.begin(), vec.end(), [](const Json* a, const Json* b) {
        bool ad = S(a->get("type")) == "dir", bd = S(b->get("type")) == "dir";
        if (ad != bd) return ad;
        return toLower(S(a->get("name"))) < toLower(S(b->get("name")));
    });
    if (ap.hasFlag("json")) {
        auto o = Json::mkObj();
        o->set("ok", true); o->set("path", path); o->set("total", (long long)total);
        auto arr = Json::mkArr();
        for (auto i : vec) arr->push(listItem(i));
        o->set("items", std::move(arr));
        outJson(*o);
    } else {
        std::cout << "Contents of " << path << " (" << total << " items):\n";
        for (auto i : vec) {
            std::string name = S(i->get("name"));
            if (S(i->get("type")) == "dir")
                std::cout << "  [DIR]   " << std::left << std::setw(40) << (name + "/") << "\n";
            else
                std::cout << "  " << std::left << std::setw(8) << humanSize(i->get("size") && i->get("size")->isNum() ? i->get("size")->asInt() : 0)
                          << " " << std::setw(40) << name << " " << S(i->get("modified")).substr(0, 19) << "\n";
        }
    }
    return 0;
}

static int cmdSimple(const std::string& cmd, ArgParser& ap) {
    std::string token = requireToken(ap);
    long timeout = ap.getInt("timeout"), retries = ap.getInt("retries");
    std::string path = normalizeRemote(ap.get("path"));
    if (cmd == "mkdir") {
        if (path == "/") throw ToolError("Remote path cannot be the disk root");
        ensureDir(path, token, timeout, retries);
        if (ap.hasFlag("json")) { auto o = Json::mkObj(); o->set("ok", true); o->set("created", path); outJson(*o); }
        else std::cout << "Folder ready: " << path << "\n";
        return 0;
    }
    if (cmd == "delete") {
        if (path == "/") throw ToolError("Refusing to delete the disk root");
        auto r = api("DELETE", "/resources",
                     {{"path", path}, {"permanently", ap.hasFlag("permanently") ? "true" : "false"}},
                     token, timeout, retries);
        if (r->get("href")) waitOperation(S(r->get("href")), token);
        if (ap.hasFlag("json")) { auto o = Json::mkObj(); o->set("ok", true); o->set("deleted", path); o->set("permanently", ap.hasFlag("permanently")); outJson(*o); }
        else std::cout << "Deleted (" << (ap.hasFlag("permanently") ? "permanently" : "to trash") << "): " << path << "\n";
        return 0;
    }
    if (cmd == "exists") {
        try {
            auto r = api("GET", "/resources", {{"path", path}, {"fields", "type,size,modified"}}, token, timeout, retries);
            if (ap.hasFlag("json")) {
                auto o = Json::mkObj();
                o->set("ok", true); o->set("exists", true); o->set("path", path);
                o->set("type", S(r->get("type")));
                if (r->get("size") && r->get("size")->isNum()) o->set("size", r->get("size")->asInt()); else o->set("size", Json::mkNull());
                o->set("modified", S(r->get("modified")));
                outJson(*o);
            } else
                std::cout << "EXISTS: " << path << " (" << S(r->get("type")) << ", "
                          << humanSize(r->get("size") && r->get("size")->isNum() ? r->get("size")->asInt() : 0) << ")\n";
            return 0;
        } catch (ApiError& e) {
            if (e.status != 404) throw;
            if (ap.hasFlag("json")) { auto o = Json::mkObj(); o->set("ok", true); o->set("exists", false); o->set("path", path); outJson(*o); }
            else std::cout << "MISSING: " << path << "\n";
            return 3;
        }
    }
    if (cmd == "publish") {
        api("PUT", "/resources/publish", {{"path", path}}, token, timeout, retries);
        auto meta = api("GET", "/resources", {{"path", path}, {"fields", "public_url"}}, token, timeout, retries);
        std::string url = S(meta->get("public_url"));
        if (ap.hasFlag("json")) { auto o = Json::mkObj(); o->set("ok", true); o->set("path", path); o->set("public_url", url); outJson(*o); }
        else std::cout << "Public URL: " << url << "\n";
        return 0;
    }
    if (cmd == "unpublish") {
        api("PUT", "/resources/unpublish", {{"path", path}}, token, timeout, retries);
        if (ap.hasFlag("json")) { auto o = Json::mkObj(); o->set("ok", true); o->set("path", path); o->set("public_url", Json::mkNull()); outJson(*o); }
        else std::cout << "Unpublished: " << path << "\n";
        return 0;
    }
    return 1;
}

static int cmdMoveCopy(const std::string& cmd, ArgParser& ap) {
    std::string token = requireToken(ap);
    long timeout = ap.getInt("timeout"), retries = ap.getInt("retries");
    std::string src = normalizeRemote(ap.get("src")), dst = normalizeRemote(ap.get("dst"));
    ensureDir(remoteParent(dst), token, timeout, retries);
    std::string ep = cmd == "move" ? "/resources/move" : "/resources/copy";
    auto r = api("POST", ep,
                 {{"from", src}, {"path", dst}, {"overwrite", ap.hasFlag("overwrite") ? "true" : "false"}},
                 token, timeout, retries);
    if (r->get("href")) waitOperation(S(r->get("href")), token);
    if (ap.hasFlag("json")) { auto o = Json::mkObj(); o->set("ok", true); o->set("from", src); o->set("to", dst); outJson(*o); }
    else std::cout << (cmd == "move" ? "Moved: " : "Copied: ") << src << " -> " << dst << "\n";
    return 0;
}

static int cmdRename(ArgParser& ap) {
    std::string token = requireToken(ap);
    std::string path = normalizeRemote(ap.get("path"));
    if (path == "/") throw ToolError("Cannot rename the disk root");
    std::string newName = trim(ap.get("new_name"));
    while (!newName.empty() && newName.back() == '/') newName.pop_back();
    if (newName.empty()) throw ToolError("New name must not be empty");
    if (newName.find('/') != std::string::npos || newName.find('\\') != std::string::npos)
        throw ToolError("New name must be a plain name without '/' (use move for relocation)");
    std::string parent = remoteParent(path);
    std::string dst = parent + "/" + newName;
    auto r = api("POST", "/resources/move",
                 {{"from", path}, {"path", dst}, {"overwrite", ap.hasFlag("overwrite") ? "true" : "false"}},
                 token, ap.getInt("timeout"), ap.getInt("retries"));
    if (r->get("href")) waitOperation(S(r->get("href")), token);
    if (ap.hasFlag("json")) { auto o = Json::mkObj(); o->set("ok", true); o->set("from", path); o->set("to", dst); o->set("name", newName); outJson(*o); }
    else std::cout << "Renamed: " << path << " -> " << dst << "\n";
    return 0;
}

static jt::JsonPtr trashItem(const Json* i) {
    auto d = Json::mkObj();
    d->set("name", S(i->get("name")));
    d->set("type", S(i->get("type")));
    d->set("trash_path", S(i->get("path")));
    d->set("origin_path", S(i->get("origin_path")));
    if (i->get("size") && i->get("size")->isNum()) d->set("size", i->get("size")->asInt());
    d->set("modified", S(i->get("modified")));
    return d;
}

static int cmdTrashList(ArgParser& ap) {
    std::string token = requireToken(ap);
    std::string path = normalizeTrash(ap.has("path") ? ap.get("path") : "/");
    auto r = api("GET", "/trash/resources",
                 {{"path", path}, {"limit", std::to_string(ap.getInt("limit"))}, {"offset", std::to_string(ap.getInt("offset"))}},
                 token, ap.getInt("timeout"), ap.getInt("retries"));
    if (S(r->get("type")) == "file") {
        auto item = trashItem(r.get());
        if (ap.hasFlag("json")) {
            auto o = Json::mkObj(); o->set("ok", true); o->set("path", path);
            auto arr = Json::mkArr(); arr->push(std::move(item));
            o->set("items", std::move(arr));
            outJson(*o);
        } else
            std::cout << S(item->get("name")) << "  " << humanSize(item->get("size") && item->get("size")->isNum() ? item->get("size")->asInt() : 0)
                      << "  from: " << (S(item->get("origin_path")).empty() ? "?" : S(item->get("origin_path"))) << "\n";
        return 0;
    }
    const Json* items = Jp(r.get(), "_embedded", "items");
    std::vector<const Json*> vec;
    if (items && items->isArr()) for (auto& iV : items->arr) vec.push_back(iV.get());
    const Json* emb = Jp(r.get(), "_embedded");
    long total = emb && emb->get("total") && emb->get("total")->isNum() ? (long)emb->get("total")->asInt() : (long)vec.size();
    std::sort(vec.begin(), vec.end(), [](const Json* a, const Json* b) {
        bool ad = S(a->get("type")) == "dir", bd = S(b->get("type")) == "dir";
        if (ad != bd) return ad;
        return toLower(S(a->get("name"))) < toLower(S(b->get("name")));
    });
    if (ap.hasFlag("json")) {
        auto o = Json::mkObj();
        o->set("ok", true); o->set("path", path); o->set("total", (long long)total);
        auto arr = Json::mkArr();
        for (auto i : vec) arr->push(trashItem(i));
        o->set("items", std::move(arr));
        outJson(*o);
    } else {
        std::cout << "Trash contents " << path << " (" << total << " items):\n";
        if (vec.empty()) std::cout << "  (empty)\n";
        for (auto i : vec) {
            std::string name = S(i->get("name"));
            std::string tpath = S(i->get("path"));
            if (tpath.empty()) tpath = path + (path.back() == '/' ? "" : "/") + name;
            std::string origin = S(i->get("origin_path"));
            if (origin.empty()) origin = "-";
            if (S(i->get("type")) == "dir")
                std::cout << "  [DIR]   " << std::setw(40) << std::left << (name + "/") << " at " << tpath << "  (from " << origin << ")\n";
            else
                std::cout << "  " << std::setw(8) << std::left << humanSize(i->get("size") && i->get("size")->isNum() ? i->get("size")->asInt() : 0)
                          << " " << std::setw(40) << name << " at " << tpath << "  (from " << origin << ")\n";
        }
        if (!vec.empty())
            std::cout << "(permanently delete: trash-delete <path>; restore: trash-restore <path>)\n";
    }
    return 0;
}

static int cmdTrashDelete(ArgParser& ap) {
    std::string token = requireToken(ap);
    std::string path = normalizeTrash(ap.get("path"));
    if (path == "trash:/") throw ToolError("Refusing to delete the whole trash; use empty-trash");
    std::string real = resolveTrashPath(path, token, ap.getInt("timeout"), ap.getInt("retries"));
    auto r = api("DELETE", "/trash/resources", {{"path", real}}, token, ap.getInt("timeout"), ap.getInt("retries"));
    if (r->get("href")) waitOperation(S(r->get("href")), token);
    if (ap.hasFlag("json")) { auto o = Json::mkObj(); o->set("ok", true); o->set("requested", path); o->set("deleted_permanently", real); outJson(*o); }
    else {
        std::string note = real == path ? "" : "  (resolved from " + path + ")";
        std::cout << "Deleted permanently from trash: " << real << note << "\n";
    }
    return 0;
}

static int cmdTrashRestore(ArgParser& ap) {
    std::string token = requireToken(ap);
    std::string path = normalizeTrash(ap.get("path"));
    if (path == "trash:/") throw ToolError("Pick a specific item; see trash-list");
    std::string real = resolveTrashPath(path, token, ap.getInt("timeout"), ap.getInt("retries"));
    std::vector<std::pair<std::string, std::string>> params{{"path", real}, {"overwrite", ap.hasFlag("overwrite") ? "true" : "false"}};
    if (ap.has("name")) params.emplace_back("name", ap.get("name"));
    auto r = api("PUT", "/trash/resources/restore", params, token, ap.getInt("timeout"), ap.getInt("retries"));
    if (r->get("href")) waitOperation(S(r->get("href")), token);
    if (ap.hasFlag("json")) {
        auto o = Json::mkObj();
        o->set("ok", true); o->set("restored_from", real); o->set("requested", path);
        o->set("new_name", ap.get("name")); o->set("overwritten", ap.hasFlag("overwrite"));
        outJson(*o);
    } else {
        std::string extra = ap.has("name") ? " as '" + ap.get("name") + "'" : "";
        std::string note = ap.hasFlag("overwrite") ? " (overwrote existing)" : "";
        std::cout << "Restored from trash" << extra << ": " << real << note << "\n";
    }
    return 0;
}

static int cmdEmptyTrash(ArgParser& ap) {
    std::string token = requireToken(ap);
    auto r = api("DELETE", "/trash/resources", {}, token, ap.getInt("timeout"), ap.getInt("retries"));
    if (r->get("href")) waitOperation(S(r->get("href")), token);
    if (ap.hasFlag("json")) { auto o = Json::mkObj(); o->set("ok", true); o->set("emptied", true); outJson(*o); }
    else std::cout << "Trash emptied.\n";
    return 0;
}

static int cmdSaveUrl(ArgParser& ap) {
    std::string token = requireToken(ap);
    std::string remote = normalizeRemote(ap.get("remote"));
    if (remote == "/") throw ToolError("Remote path cannot be the disk root");
    ensureDir(remoteParent(remote), token, ap.getInt("timeout"), ap.getInt("retries"));
    auto r = api("POST", "/resources/upload",
                 {{"url", ap.get("url")}, {"path", remote}, {"overwrite", ap.hasFlag("overwrite") ? "true" : "false"}},
                 token, ap.getInt("timeout"), ap.getInt("retries"));
    if (r->get("href")) {
        eprint("Waiting for Yandex to fetch the URL ...");
        waitOperation(S(r->get("href")), token, ap.getInt("wait"));
    }
    if (ap.hasFlag("json")) { auto o = Json::mkObj(); o->set("ok", true); o->set("url", ap.get("url")); o->set("remote", remote); outJson(*o); }
    else std::cout << "Saved from URL: " << ap.get("url") << " -> " << remote << "\n";
    return 0;
}

static int cmdAuthUrl(ArgParser& ap) {
    std::string cid, sec;
    clientCreds(ap, cid, sec);
    std::string url = std::string(OAUTH_AUTHORIZE) + "?response_type=code&client_id=" + cid;
    if (ap.has("scope")) url += "&scope=" + urlEncode(ap.get("scope"));
    if (ap.hasFlag("json")) { auto o = Json::mkObj(); o->set("ok", true); o->set("authorization_url", url); outJson(*o); return 0; }
    std::cout << "1) Open this URL and log in with the Yandex account that owns the Disk:\n";
    std::cout << "   " << url << "\n";
    std::cout << "2) Allow access, copy the one-time code from the redirect URL (?code=...) and run:\n";
    std::cout << "   yandex_tool auth-code <CODE>\n";
    std::cout << "Note: the app must have a Redirect URI configured. Otherwise use: auth-device\n";
    return 0;
}

static int cmdAuthCode(ArgParser& ap) {
    std::string cid, sec;
    clientCreds(ap, cid, sec);
    auto [status, d] = oauthPost(OAUTH_TOKEN_URL, {
        {"grant_type", "authorization_code"}, {"code", ap.get("code")},
        {"client_id", cid}, {"client_secret", sec}});
    if (status >= 400 || d->get("error"))
        throw AuthError("Code exchange failed: HTTP " + std::to_string(status) + " " + S(d->get("error")) + " " + S(d->get("error_description")));
    handleOauthResult(ap, *d, "authorization_code");
    return 0;
}

static int cmdAuthDevice(ArgParser& ap) {
    std::string cid, sec;
    clientCreds(ap, cid, sec);
    auto [status, d] = oauthPost(OAUTH_DEVICE_CODE_URL, {{"client_id", cid}});
    if (status >= 400 || d->get("error"))
        throw AuthError("Device flow could not start: HTTP " + std::to_string(status) + " " + S(d->get("error")) + " " + S(d->get("error_description")));
    std::string deviceCode = S(d->get("device_code"));
    std::string userCode = S(d->get("user_code"));
    std::string vurl = S(d->get("verification_url"));
    if (vurl.empty()) vurl = "https://ya.ru/device";
    int interval = (int)(d->get("interval") ? d->get("interval")->asInt() : 5);
    int expires = (int)(d->get("expires_in") ? d->get("expires_in")->asInt() : 300);
    if (userCode.empty()) throw ToolError("Unexpected device-code response: " + d->dumps().substr(0, 200));
    eprint("1) Open: " + vurl);
    eprint("2) Enter code: " + userCode);
    eprint("3) Log in with the Yandex account that owns the Disk and allow access.");
    eprint("Waiting for approval (code valid for " + std::to_string(expires) + " s) ...");
    double deadline = nowSec() + expires;
    int polls = 0;
    while (nowSec() < deadline) {
        sleepSec(interval);
        auto [st, td] = oauthPost(OAUTH_TOKEN_URL, {
            {"grant_type", "device_code"}, {"code", deviceCode},
            {"client_id", cid}, {"client_secret", sec}}, 1);
        if (st == 200 && td->get("access_token")) {
            handleOauthResult(ap, *td, "device_code");
            return 0;
        }
        std::string err = S(td->get("error"));
        if (err == "authorization_pending") {
            if (++polls % 6 == 0) eprint("  ... still waiting for approval");
            continue;
        }
        if (err == "slow_down") { interval += 5; continue; }
        if (err == "expired_token" || err == "invalid_grant") throw AuthError("Device code expired; run auth-device again.");
        throw AuthError("Device flow failed: HTTP " + std::to_string(st) + " " + err + " " + S(td->get("error_description")));
    }
    throw NetworkError("Timed out waiting for user approval (device code expired).");
}

static int cmdAuthRefresh(ArgParser& ap) {
    std::string cid, sec;
    clientCreds(ap, cid, sec);
    std::string rt = ap.has("refresh-token") ? ap.get("refresh-token") : "";
    if (rt.empty()) if (const char* e = getenv("YANDEX_REFRESH_TOKEN")) rt = e;
    if (rt.empty()) {
        for (auto p : {"./yandex_auth.json", "/home/z/.config/yandex-disk-tool/auth.json"}) {
            if (access(p, F_OK) == 0) {
                try {
                    auto d = Json::parse(readFile(p));
                    std::string t = S(d->get("refresh_token"));
                    if (!t.empty()) { rt = t; break; }
                } catch (...) {}
            }
        }
    }
    if (rt.empty())
        throw AuthError("No refresh token found. Pass --refresh-token TOKEN or store yandex_auth.json first (auth-code / auth-device).");
    auto [status, d] = oauthPost(OAUTH_TOKEN_URL, {
        {"grant_type", "refresh_token"}, {"refresh_token", rt},
        {"client_id", cid}, {"client_secret", sec}});
    if (status >= 400 || d->get("error"))
        throw AuthError("Refresh failed: HTTP " + std::to_string(status) + " " + S(d->get("error")) + " " + S(d->get("error_description")));
    if (!d->get("refresh_token")) d->set("refresh_token", rt);
    handleOauthResult(ap, *d, "refresh_token");
    return 0;
}

// ---------- ana giris: alt komut dagiticisi ----------
int main(int argc, char** argv) {
    CurlInit curlInit;
    if (argc < 2) {
        std::cout << "usage: yandex_tool COMMAND [args] (-h for help)\n"
                     "commands: info upload download list mkdir delete exists publish unpublish\n"
                     "          move copy rename trash-list trash-delete trash-restore empty-trash\n"
                     "          save-url auth-url auth-code auth-device auth-refresh\n";
        return 1;
    }
    std::string cmd = argv[1];
    std::vector<std::string> rest;
    for (int i = 2; i < argc; i++) rest.push_back(argv[i]);

    ArgParser ap("yandex_tool", "Yandex Disk CLI (C++ portu)");
    ap.add("--token", "str", "", false, "Yandex OAuth token");
    ap.add("--json", "flag", "", false, "print machine-readable JSON");
    ap.add("--timeout", "int", "30", true, "per-call timeout (sn)");
    ap.add("--retries", "int", "3", true, "API call attempts");
    ap.add("--client-id", "str", "", false, "OAuth client id");
    ap.add("--client-secret", "str", "", false, "OAuth client secret");
    ap.add("--quiet", "flag", "", false, "suppress progress output");
    ap.add("--overwrite", "flag", "", false, "overwrite existing");
    ap.add("--permanently", "flag", "", false, "skip the trash");
    // alt komut ozel
    if (cmd == "upload") ap.addPos("local", "local file");
    ap.add("--remote", "str", "", false, "remote path");
    if (cmd == "download") ap.addPos("remote", "remote path");
    ap.add("--out", "str", "", false, "local output path");
    if (cmd == "list" || cmd == "trash-list") ap.addPos("path", "remote path", false);
    ap.add("--recursive", "flag", "", false, "also list subfolders");
    ap.add("--limit", "int", "100", true, "page size");
    ap.add("--offset", "int", "0", true, "page offset");
    if (cmd == "move" || cmd == "copy") { ap.addPos("src", "source"); ap.addPos("dst", "destination"); }
    if (cmd == "rename") { ap.addPos("path", "path"); ap.addPos("new_name", "new name"); }
    if (cmd == "delete" || cmd == "exists" || cmd == "publish" || cmd == "unpublish" ||
        cmd == "mkdir" || cmd == "trash-delete" || cmd == "trash-restore")
        ap.addPos("path", "path");
    if (cmd == "save-url") { ap.addPos("url", "URL"); ap.addPos("remote", "remote path"); }
    ap.add("--wait", "int", "300", true, "seconds to wait for server-side fetch");
    if (cmd == "auth-url") ap.add("--scope", "str", "", false, "extra OAuth scopes");
    if (cmd == "auth-code") ap.addPos("code", "one-time code");
    ap.add("--no-save", "flag", "", false, "do not write token files");
    if (cmd == "auth-refresh") ap.add("--refresh-token", "str", "", false, "refresh token");
    ap.add("--name", "str", "", false, "restore under a different name");

    std::vector<char*> av;
    av.push_back((char*)"yandex_tool");
    for (auto& s : rest) av.push_back((char*)s.c_str());
    ap.parse((int)av.size(), av.data(), VERSION);
    QUIET = ap.hasFlag("quiet");

    try {
        if (cmd == "info") return cmdInfo(ap);
        if (cmd == "upload") return cmdUpload(ap);
        if (cmd == "download") return cmdDownload(ap);
        if (cmd == "list") return cmdList(ap);
        if (cmd == "mkdir" || cmd == "delete" || cmd == "exists" || cmd == "publish" || cmd == "unpublish")
            return cmdSimple(cmd, ap);
        if (cmd == "move" || cmd == "copy") return cmdMoveCopy(cmd, ap);
        if (cmd == "rename") return cmdRename(ap);
        if (cmd == "trash-list") return cmdTrashList(ap);
        if (cmd == "trash-delete") return cmdTrashDelete(ap);
        if (cmd == "trash-restore") return cmdTrashRestore(ap);
        if (cmd == "empty-trash") return cmdEmptyTrash(ap);
        if (cmd == "save-url") return cmdSaveUrl(ap);
        if (cmd == "auth-url") return cmdAuthUrl(ap);
        if (cmd == "auth-code") return cmdAuthCode(ap);
        if (cmd == "auth-device") return cmdAuthDevice(ap);
        if (cmd == "auth-refresh") return cmdAuthRefresh(ap);
        std::cerr << "HATA: bilinmeyen komut: " << cmd << "\n";
        return 1;
    } catch (ToolError& e) {
        if (ap.hasFlag("json")) {
            auto o = Json::mkObj();
            o->set("ok", false);
            auto er = Json::mkObj();
            er->set("message", e.what());
            er->set("exit_code", (long long)e.exitCode);
            o->set("error", std::move(er));
            outJson(*o);
        } else {
            eprint("ERROR: " + std::string(e.what()));
        }
        return e.exitCode;
    } catch (std::exception& e) {
        eprint(std::string("ERROR: ") + e.what());
        return 6;
    }
}
