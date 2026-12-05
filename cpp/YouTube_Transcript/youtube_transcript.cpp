// youtube_transcript.cpp — YouTube transkript araci (C++ portu) v1.1.0
// Python youtube_transcript.py: 4 backend (web sayfa kazima, innertube 6 istemci,
// invidious, piped) + json3/timedtext-XML/VTT cozumleme + text/srt/vtt/json cikti.
#include "common/httpx.hpp"
#include "common/util.hpp"
#include "common/args.hpp"
#include <algorithm>
#include <iostream>
#include <set>
#include <map>

using namespace jt;

static const char* VERSION = "1.1.0";
static const char* PROG = "youtube_transcript.py";
static std::string YT_BASE = "https://www.youtube.com";
static const char* DESKTOP_UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                               "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36";

struct ToolError : std::runtime_error {
    int code;
    std::string hint;
    ToolError(int c, const std::string& m, const std::string& h = "") : std::runtime_error(m), code(c), hint(h) {}
};
struct BackendFail : std::runtime_error {
    bool blocked, notFound;
    BackendFail(const std::string& m, bool b = false, bool nf = false)
        : std::runtime_error(m), blocked(b), notFound(nf) {}
};

// ---------- HTTP (Python http_fetch: proxy'li, kisa zaman asimi) ----------
// DÜZELTME (panel v1.2.3'te kaybolan): Windows'ta statik OpenSSL'li libcurl
// --without-ca-bundle --without-ca-path ile derlendiği için HİÇBİR CA kaynağı
// yoktur → her HTTPS isteği CURLE_PEER_FAILED_VERIFICATION (60) ile ölür:
// "Ağ hatası: SSL peer certificate or SSH remote key was not OK".
// Çözüm: panelin gömülü Mozilla CA demeti (embeddedCaPemHook) bu ham curl
// tutamacına da bağlanır — önce CAINFO_BLOB (curl ≥ 7.71, temp dosyası yok),
// olmazsa %TEMP%'e yazılan PEM dosyası (httpx.hpp curl kaçış yoluyla aynı).
// gömülü PEM'i süreç ömrü boyunca sabit tut (CAINFO_BLOB NOCOPY için)
#ifdef _WIN32
static const char* pem_keepAlive() {
    const char* pem = jt::embeddedCaPemHook ? jt::embeddedCaPemHook() : nullptr;
    return (pem && *pem) ? pem : "";
}
#endif
static void curlApplyEmbeddedCa(CURL* c) {
#ifdef _WIN32
    if (!jt::embeddedCaPemHook) return;
#if LIBCURL_VERSION_NUM >= 0x074700   /* 7.71.0: CURLOPT_CAINFO_BLOB */
    static struct curl_blob blob = []() -> struct curl_blob {
        struct curl_blob b = {nullptr, 0, CURL_BLOB_NOCOPY};
        b.data = (void*)pem_keepAlive();
        b.len = strlen((const char*)b.data);
        return b;
    }();
    if (blob.data && blob.len) curl_easy_setopt(c, CURLOPT_CAINFO_BLOB, &blob);
#else
    /* eski curl: PEM'i bir kez %TEMP%'e yaz, CAINFO ile göster */
    static std::string caFile = []() -> std::string {
        const char* pem = pem_keepAlive();
        if (!*pem) return "";
        char tdir[MAX_PATH];
        if (!GetTempPathA(MAX_PATH, tdir)) return "";
        std::string dir = tdir;
        if (!dir.empty() && dir.back() != '\\' && dir.back() != '/') dir += '\\';
        std::string p = dir + "ai_tools_transcript_cacert.pem";
        FILE* f = fopen(p.c_str(), "wb");
        if (!f) return "";
        fwrite(pem, 1, strlen(pem), f);
        fclose(f);
        return p;
    }();
    if (!caFile.empty()) curl_easy_setopt(c, CURLOPT_CAINFO, caFile.c_str());
#endif
#else
    (void)c;   // Linux: sistem CA yolu zaten OpenSSL varsayılanı
#endif
}

static std::pair<long, std::string> httpFetch(const std::string& url, const std::vector<std::string>& hdrPairs,
                                              const std::string& data, const std::string& proxy, long timeoutMs) {
    CURL* c = curl_easy_init();
    std::string buf;
    curlApplyEmbeddedCa(c);
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_HTTP_VERSION, (long)CURL_HTTP_VERSION_1_1);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "gzip");
    curl_easy_setopt(c, CURLOPT_USERAGENT, DESKTOP_UA);
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, timeoutMs);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT_MS, timeoutMs);
    if (!proxy.empty()) curl_easy_setopt(c, CURLOPT_PROXY, proxy.c_str());
    struct curl_slist* hdrs = nullptr;
    for (auto& h : hdrPairs) hdrs = curl_slist_append(hdrs, h.c_str());
    if (!data.empty()) {
        curl_easy_setopt(c, CURLOPT_POST, 1L);
        curl_easy_setopt(c, CURLOPT_POSTFIELDS, data.c_str());
        curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, (long)data.size());
        curl_easy_setopt(c, CURLOPT_COPYPOSTFIELDS, data.c_str());
        hdrs = curl_slist_append(hdrs, "Content-Type: application/json");
    }
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, hdrs);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
        ((std::string*)u)->append(p, s * n); return s * n; });
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &buf);
    CURLcode rc = curl_easy_perform(c);
    curl_slist_free_all(hdrs);
    long code = 0;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
    curl_easy_cleanup(c);
    if (rc != CURLE_OK) {
        if (rc == CURLE_OPERATION_TIMEDOUT) throw ToolError(5, "Zaman aşımı: " + url);
        throw ToolError(5, std::string("Ağ hatası: ") + curl_easy_strerror(rc));
    }
    return {code, std::move(buf)};
}

// ---------- video ID cozumleme ----------
static std::string resolveVideoId(const std::string& arg) {
    std::string s = trim(arg);
    auto isVid11 = [](const std::string& x) {
        if (x.size() != 11) return false;
        for (char ch : x) if (!(isalnum((unsigned char)ch) || ch == '_' || ch == '-')) return false;
        return true;
    };
    if (isVid11(s)) return s;
    if (s.empty()) throw ToolError(2, "Video verilmedi");
    if (s.find("://") == std::string::npos) s = "https://" + s.substr(s.find_first_not_of('/'));
    // basit URL ayristirma
    std::string host, path, query;
    {
        std::string rest = s;
        size_t p = rest.find("://");
        if (p != std::string::npos) rest = rest.substr(p + 3);
        size_t q = rest.find('/');
        host = q == std::string::npos ? rest : rest.substr(0, q);
        rest = q == std::string::npos ? "" : rest.substr(q);
        size_t qq = rest.find('?');
        path = qq == std::string::npos ? rest : rest.substr(0, qq);
        query = qq == std::string::npos ? "" : rest.substr(qq + 1);
    }
    std::string hostLow = toLower(host);
    if (startsWith(hostLow, "www.")) hostLow = hostLow.substr(4);
    auto qGet = [&](const std::string& k) -> std::string {
        for (auto& part : split(query, '&')) {
            size_t eq = part.find('=');
            if (eq != std::string::npos && part.substr(0, eq) == k) return urlDecode(part.substr(eq + 1));
        }
        return "";
    };
    if (endsWith(hostLow, "youtube.com") || hostLow == "youtube-nocookie.com" || hostLow == "music.youtube.com") {
        if (path == "/watch") {
            std::string v = qGet("v");
            if (isVid11(v)) return v;
        }
        for (auto& pre : {"/shorts/", "/embed/", "/live/", "/v/"}) {
            if (startsWith(path, pre)) {
                std::string v = path.substr(std::strlen(pre));
                if (isVid11(v)) return v;
            }
        }
    }
    if (hostLow == "youtu.be") {
        std::string v = trim(path.substr(1));
        if (isVid11(v)) return v;
    }
    throw ToolError(2, "Video URL'si okunamadı: '" + arg + "'",
                    "Desteklenenler: watch?v=.., youtu.be/.., /shorts/.., /embed/.., /live/.. veya 11 karakterli ID");
}

// ---------- ytInitialPlayerResponse kazima ----------
static jt::JsonPtr braceJson(const std::string& text, size_t start) {
    if (start >= text.size() || text[start] != '{') return nullptr;
    int depth = 0;
    bool inStr = false, esc = false;
    for (size_t j = start; j < text.size(); j++) {
        char c = text[j];
        if (inStr) {
            if (esc) esc = false;
            else if (c == '\\') esc = true;
            else if (c == '"') inStr = false;
        } else {
            if (c == '"') inStr = true;
            else if (c == '{') depth++;
            else if (c == '}') {
                depth--;
                if (depth == 0) {
                    try { return Json::parse(text.substr(start, j - start + 1)); } catch (...) { return nullptr; }
                }
            }
        }
    }
    return nullptr;
}
static jt::JsonPtr extractPlayerResponse(const std::string& page) {
    size_t i = page.find("ytInitialPlayerResponse");
    if (i != std::string::npos) {
        auto obj = braceJson(page, page.find('{', i));
        if (obj && obj->isObj() && (obj->get("playabilityStatus") || obj->get("captions") || obj->get("videoDetails")))
            return obj;
    }
    return nullptr;
}

struct Track { std::string lang, label, kind, fetchType, url; };
struct VideoData {
    std::string source, title, author, lengthSeconds;
    std::vector<Track> tracks;
};

static std::vector<Track> ytTracks(const Json* player) {
    std::vector<Track> out;
    const Json* tr = Jp(player, "captions", "playerCaptionsTracklistRenderer");
    const Json* cts = tr ? tr->get("captionTracks") : nullptr;
    if (cts && cts->isArr()) {
        for (auto& tV : cts->arr) {
            const Json* t = tV.get();
            std::string url = S(t->get("baseUrl"));
            if (startsWith(url, "//")) url = "https:" + url;
            std::string name = S(Jp(t, "name", "simpleText"));
            if (name.empty()) name = runsText(t->get("name"));
            out.push_back(Track{S(t->get("languageCode")), name,
                               t->get("kind") && S(t->get("kind")) == "asr" ? "asr" : "manual",
                               "youtube", url});
        }
    }
    return out;
}

static std::pair<std::string, std::string> playability(const Json* player) {
    std::string status = S(Jp(player, "playabilityStatus", "status"));
    std::string reason = S(Jp(player, "playabilityStatus", "reason")) + " " +
                         S(Jp(player, "playabilityStatus", "errorScreen", "playerErrorMessageRenderer", "reason"));
    return {status, reason};
}

// ---------- backend'ler ----------
struct ItClient { const char* name, *id, *ver, *ua; };
static const ItClient IT_CLIENTS[] = {
    {"ANDROID_VR", "28", "1.65.10", "com.google.android.apps.youtube.vr.oculus/1.65.10 (Linux; U; Android 12L; eureka-user Build/SQ3A.220605.009.A1) gzip"},
    {"TVHTML5", "7", "7.20260707.07.00", "Mozilla/5.0 (ChromiumStylePlatform) Cobalt/25.lts.30.1034943-gold (unlike Gecko), Unknown_TV_Unknown_0/Unknown (Unknown, Unknown)"},
    {"ANDROID", "3", "21.26.364", "com.google.android.youtube/21.26.364 (Linux; U; Android 11) gzip"},
    {"IOS", "5", "21.26.4", "com.google.ios.youtube/21.26.4 (iPhone16,2; U; CPU iOS 18_3_2 like Mac OS X;)"},
    {"WEB", "1", "2.20260708.00.00", DESKTOP_UA},
    {"MWEB", "2", "2.20260708.05.00", "Mozilla/5.0 (iPad; CPU OS 16_7_10 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/16.6 Mobile/15E148 Safari/604.1,gzip(gfe)"},
};

static VideoData backendWeb(const std::string& vid, const std::string& proxy, long timeout) {
    auto [code, body] = httpFetch(YT_BASE + "/watch?v=" + vid + "&bpctr=9999999999&has_verified=1",
                                  {"User-Agent: " + std::string(DESKTOP_UA),
                                   "Accept: text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8",
                                   "Accept-Language: en-US,en;q=0.9",
                                   "Cookie: CONSENT=YES+cb.20210328-17-p0.en+FX+419; SOCS=CAI"},
                                  "", proxy, timeout);
    if (code == 404) throw BackendFail("watch HTTP 404", false, true);
    if (code != 200) throw BackendFail("watch sayfası HTTP " + std::to_string(code), code == 403);
    auto player = extractPlayerResponse(body);
    if (!player) throw BackendFail("watch sayfasında player verisi yok (bot sayfası döndü)", true);
    auto [status, reason] = playability(player.get());
    if (status == "LOGIN_REQUIRED") throw BackendFail("LOGIN_REQUIRED (" + trim(reason).substr(0, 60) + ")", true);
    if (status == "ERROR" && contains(toLower(reason), "unavailable")) throw BackendFail("video kullanılamaz", false, true);
    const Json* vd = player->get("videoDetails");
    VideoData out;
    out.source = "web";
    out.tracks = ytTracks(player.get());
    out.title = S(vd ? vd->get("title") : nullptr);
    out.author = S(vd ? vd->get("author") : nullptr);
    out.lengthSeconds = S(vd ? vd->get("lengthSeconds") : nullptr);
    return out;
}

static VideoData backendInnertube(const std::string& vid, const std::string& proxy, long timeout) {
    std::vector<std::string> errors;
    bool blocked = false;
    for (auto& cli : IT_CLIENTS) {
        auto client = Json::mkObj();
        client->set("clientName", cli.name);
        client->set("clientVersion", cli.ver);
        client->set("hl", "en");
        client->set("gl", "US");
        client->set("userAgent", cli.ua);
        auto payload = Json::mkObj();
        auto ctx = Json::mkObj();
        ctx->set("client", std::move(client));
        payload->set("context", std::move(ctx));
        payload->set("videoId", vid);
        payload->set("contentCheckOk", true);
        payload->set("racyCheckOk", true);
        try {
            auto [code, body] = httpFetch(YT_BASE + "/youtubei/v1/player",
                                           {"Content-Type: application/json",
                                            "User-Agent: " + std::string(cli.ua),
                                            "X-YouTube-Client-Name: " + std::string(cli.id),
                                            "X-YouTube-Client-Version: " + std::string(cli.ver)},
                                           payload->dumps(), proxy, timeout);
            if (code != 200) { errors.push_back(std::string(cli.name) + ": HTTP " + std::to_string(code)); continue; }
            auto player = Json::parse(body);
            auto [status, reason] = playability(player.get());
            if (status == "LOGIN_REQUIRED") {
                blocked = true;
                errors.push_back(std::string(cli.name) + ": LOGIN_REQUIRED (" + trim(reason).substr(0, 50) + ")");
                continue;
            }
            if (status == "ERROR" && (contains(toLower(reason), "unavailable") || contains(toLower(reason), "not exist")))
                throw BackendFail("video kullanılamaz (" + trim(reason).substr(0, 60) + ")", false, true);
            auto tracks = ytTracks(player.get());
            if (tracks.empty()) {
                errors.push_back(std::string(cli.name) + ": altyazı yok (playability=" + (status.empty() ? "?" : status) + ")");
                continue;
            }
            const Json* vd = player->get("videoDetails");
            VideoData out;
            out.source = std::string("innertube:") + cli.name;
            out.tracks = std::move(tracks);
            out.title = S(vd ? vd->get("title") : nullptr);
            out.author = S(vd ? vd->get("author") : nullptr);
            out.lengthSeconds = S(vd ? vd->get("lengthSeconds") : nullptr);
            return out;
        } catch (ToolError& e) {
            errors.push_back(std::string(cli.name) + ": " + e.what());
        } catch (BackendFail&) { throw;
        } catch (...) { errors.push_back(std::string(cli.name) + ": bozuk JSON"); }
    }
    std::string all;
    for (auto& e : errors) { if (!all.empty()) all += "; "; all += e; }
    throw BackendFail(all.empty() ? "tüm istemciler başarısız" : all, blocked);
}

static const std::vector<std::string>& invidiousInstances() {
    static const std::vector<std::string> v{"https://inv.nadeko.net", "https://invidious.nerdvpn.de",
                                             "https://yewtu.be", "https://invidious.tiekoetter.com",
                                             "https://yt.chocolatemoo53.com"};
    return v;
}
static VideoData backendInvidious(const std::string& vid, const std::string& proxy, long timeout) {
    std::vector<std::string> errors;
    bool blocked = false;
    for (auto& base : invidiousInstances()) {
        try {
            auto [code, body] = httpFetch(base + "/api/v1/videos/" + vid + "?fields=title,author,lengthSeconds,captions",
                                          {"User-Agent: " + std::string(DESKTOP_UA)}, "", proxy, timeout);
            if (code == 404) throw BackendFail(base + ": 404", false, true);
            if (code == 401 || code == 403 || code == 429) { blocked = true; errors.push_back(base + ": HTTP " + std::to_string(code)); continue; }
            if (code != 200) { errors.push_back(base + ": HTTP " + std::to_string(code)); continue; }
            auto d = Json::parse(body);
            std::vector<Track> tracks;
            if (const Json* caps = d->get("captions")) {
                for (auto& cV : caps->arr) {
                    const Json* c = cV.get();
                    std::string url = S(c->get("url"));
                    if (url.empty()) continue;
                    std::string lang = S(c->get("languageCode"));
                    if (lang.empty()) lang = S(c->get("language_code"));
                    tracks.push_back(Track{lang, S(c->get("label")),
                                          contains(toLower(S(c->get("label"))), "(auto") ? "asr" : "manual",
                                          "invidious", base + url});
                }
            }
            if (tracks.empty()) { errors.push_back(base + ": altyazı yok"); continue; }
            VideoData out;
            out.source = "invidious";
            out.tracks = std::move(tracks);
            out.title = S(d->get("title"));
            out.author = S(d->get("author"));
            out.lengthSeconds = S(d->get("lengthSeconds"));
            return out;
        } catch (ToolError& e) { errors.push_back(base + ": " + e.what()); }
        catch (BackendFail&) { throw; }
        catch (...) { errors.push_back(base + ": bozuk JSON"); }
    }
    std::string all;
    for (auto& e : errors) { if (!all.empty()) all += "; "; all += e; }
    throw BackendFail(all.empty() ? "invidious instance yok" : all, blocked);
}

static const std::vector<std::string>& pipedInstances() {
    static const std::vector<std::string> v{"https://pipedapi.kavin.rocks", "https://pipedapi.adminforge.de",
                                             "https://api.piped.private.coffee", "https://pipedapi.leptons.xyz"};
    return v;
}
static VideoData backendPiped(const std::string& vid, const std::string& proxy, long timeout) {
    std::vector<std::string> errors;
    bool blocked = false;
    for (auto& base : pipedInstances()) {
        try {
            auto [code, body] = httpFetch(base + "/streams/" + vid,
                                          {"User-Agent: " + std::string(DESKTOP_UA)}, "", proxy, timeout);
            if (code == 404) throw BackendFail(base + ": 404", false, true);
            if (code == 401 || code == 403 || code == 429) { blocked = true; errors.push_back(base + ": HTTP " + std::to_string(code)); continue; }
            if (code != 200) { errors.push_back(base + ": HTTP " + std::to_string(code)); continue; }
            auto d = Json::parse(body);
            std::vector<Track> tracks;
            if (const Json* subs = d->get("subtitles")) {
                for (auto& sV : subs->arr) {
                    const Json* s = sV.get();
                    if (!s->get("url")) continue;
                    std::string code = S(s->get("code"));
                    std::string nm = S(s->get("name"));
                    tracks.push_back(Track{code, nm.empty() ? code : nm,
                                           s->get("autoGenerated") && s->get("autoGenerated")->truthy() ? "asr" : "manual",
                                           "piped", S(s->get("url"))});
                }
            }
            if (tracks.empty()) { errors.push_back(base + ": altyazı yok"); continue; }
            VideoData out;
            out.source = "piped";
            out.tracks = std::move(tracks);
            out.title = S(d->get("title"));
            out.author = S(d->get("uploader"));
            out.lengthSeconds = S(d->get("duration"));
            return out;
        } catch (ToolError& e) { errors.push_back(base + ": " + e.what()); }
        catch (BackendFail&) { throw; }
        catch (...) { errors.push_back(base + ": bozuk JSON"); }
    }
    std::string all;
    for (auto& e : errors) { if (!all.empty()) all += "; "; all += e; }
    throw BackendFail(all.empty() ? "piped instance yok" : all, blocked);
}

struct Ev { long long startMs = 0, durMs = 0; std::string text; };

static std::vector<Ev> parseJson3(const std::string& body) {
    std::vector<Ev> events;
    auto d = Json::parse(body);
    const Json* evs = d->get("events");
    if (!evs || !evs->isArr()) return events;
    for (auto& evV : evs->arr) {
        const Json* ev = evV.get();
        const Json* segs = ev->get("segs");
        if (!segs || !segs->isArr()) continue;
        std::string text;
        for (auto& sV : segs->arr) text += S(sV->get("utf8"));
        text = trim(htmlUnescape(text));
        if (!text.empty())
            events.push_back(Ev{ev->get("tStartMs") ? ev->get("tStartMs")->asInt() : 0,
                               ev->get("dDurationMs") ? ev->get("dDurationMs")->asInt() : 0, text});
    }
    return events;
}

static std::vector<Ev> parseTimedtextXml(const std::string& body) {
    std::vector<Ev> events;
    // <text start=".." dur="..">..</text>
    size_t pos = 0;
    auto findAttr = [&](const std::string& tag, const char* attr) -> std::string {
        size_t a = tag.find(std::string(attr) + "=\"");
        if (a == std::string::npos) return "";
        size_t st = a + std::strlen(attr) + 2;
        size_t en = tag.find('"', st);
        return tag.substr(st, en - st);
    };
    while ((pos = body.find("<text", pos)) != std::string::npos) {
        size_t end = body.find('>', pos);
        if (end == std::string::npos) break;
        std::string tag = body.substr(pos, end - pos);
        size_t close = body.find("</text>", end);
        if (close == std::string::npos) break;
        std::string inner = body.substr(end + 1, close - end - 1);
        // etiketleri so
        std::string clean;
        bool inTag = false;
        for (char ch : inner) { if (ch == '<') inTag = true; else if (ch == '>') inTag = false; else if (!inTag) clean += ch; }
        std::string text = trim(htmlUnescape(clean));
        if (!text.empty())
            events.push_back(Ev{(long long)(atof(findAttr(tag, "start").c_str()) * 1000),
                                (long long)(atof(findAttr(tag, "dur").c_str()) * 1000), text});
        pos = close + 7;
    }
    if (!events.empty()) return events;
    // <p t=".." d="..">..</p>
    pos = 0;
    while ((pos = body.find("<p", pos)) != std::string::npos) {
        size_t end = body.find('>', pos);
        if (end == std::string::npos) break;
        std::string tag = body.substr(pos, end - pos);
        size_t close = body.find("</p>", end);
        if (close == std::string::npos) break;
        std::string inner = body.substr(end + 1, close - end - 1);
        std::string clean;
        bool inTag = false;
        for (char ch : inner) { if (ch == '<') inTag = true; else if (ch == '>') inTag = false; else if (!inTag) clean += ch; }
        std::string text = trim(htmlUnescape(clean));
        if (!text.empty())
            events.push_back(Ev{atoll(findAttr(tag, "t").c_str()), atoll(findAttr(tag, "d").c_str()), text});
        pos = close + 4;
    }
    return events;
}

static std::vector<Ev> parseVtt(const std::string& body) {
    std::vector<Ev> events;
    std::string b = replaceAll(body, "\r\n", "\n");
    std::vector<std::string> blocks;
    { std::string cur; for (char c : b) { if (c == '\n' ) { blocks.push_back(cur); cur.clear(); } else cur += c; } blocks.push_back(cur); }
    // bos satirla ayrilmis bloklar (iki \n)
    std::vector<std::string> real;
    for (auto& bl : blocks) {
        if (trim(bl).empty()) { real.push_back("\x01SEP"); continue; }
        if (!real.empty() && real.back() != "\x01SEP") real.back() += "\n" + bl;
        else real.push_back(bl);
    }
    for (auto& block : real) {
        if (block == "\x01SEP") continue;
        // zaman damgasi ara: HH:MM:SS.mmm --> HH:MM:SS.mmm
        size_t arrow = block.find("-->");
        if (arrow == std::string::npos) continue;
        auto parseTs = [&](const std::string& ts) -> long long {
            std::vector<std::string> parts = split(ts, ':');
            if (parts.size() != 3) return -1;
            std::string sec = parts[2];
            long long ms = 0;
            size_t dot = sec.find('.');
            if (dot != std::string::npos) { ms = atoll(sec.substr(dot + 1).c_str()); sec = sec.substr(0, dot); }
            return atoll(parts[0].c_str()) * 3600000 + atoll(parts[1].c_str()) * 60000 + atoll(sec.c_str()) * 1000 + ms;
        };
        size_t sStart = block.rfind('\n', arrow);
        sStart = sStart == std::string::npos ? 0 : sStart + 1;
        std::string tsPart = block.substr(sStart, block.find('\n', arrow) - sStart);
        std::vector<std::string> two;
        { std::string cur; for (char c : tsPart) { if (c == ' ') { if (!cur.empty()) { two.push_back(cur); cur.clear(); } } else cur += c; } if (!cur.empty()) two.push_back(cur); }
        if (two.size() < 2) continue;
        long long start = parseTs(two[0]), end = parseTs(two.size() >= 3 ? two[2] : two[1]);
        if (start < 0 || end < 0) continue;
        std::string rest = block.substr(block.find('\n', arrow) + 1);
        std::string clean;
        bool inTag = false;
        for (char ch : rest) { if (ch == '<') inTag = true; else if (ch == '>') inTag = false; else if (!inTag) clean += ch; }
        std::string text = trim(htmlUnescape(replaceAll(clean, "\n", " ")));
        if (!text.empty() && text != "WEBVTT")
            events.push_back(Ev{start, std::max(0LL, end - start), text});
    }
    return events;
}

static std::vector<Ev> fetchEvents(const Track& track, const std::string& proxy, long timeout,
                                   const std::string& translate) {
    auto get = [&](const std::string& url) -> std::pair<long, std::string> {
        return httpFetch(url, {"User-Agent: " + std::string(DESKTOP_UA)}, "", proxy, timeout);
    };
    if (track.fetchType == "youtube") {
        std::string url = track.url + "&fmt=json3";
        if (!translate.empty()) url += "&tlang=" + urlEncode(translate);
        auto [code, body] = get(url);
        if (code == 200 && !trim(body).empty()) {
            try { auto evs = parseJson3(body); if (!evs.empty()) return evs; } catch (...) {}
        }
        std::string url2 = track.url + (!translate.empty() ? "&tlang=" + urlEncode(translate) : "");
        auto [code2, body2] = get(url2);
        if (code2 == 200 && !trim(body2).empty()) {
            auto evs = parseTimedtextXml(body2);
            if (!evs.empty()) return evs;
        }
        throw ToolError(5, "Altyazı içeriği alınamadı (HTTP " + std::to_string(code2) + ", " + std::to_string(body2.size()) + " bayt)",
                        "İmza süresi dolmuş olabilir; video ID'sini tekrar deneyin");
    }
    auto [code, body] = get(track.url);
    if (code != 200 || trim(body).empty())
        throw ToolError(5, "Altyazı içeriği alınamadı (HTTP " + std::to_string(code) + ")");
    std::string b = body;
    size_t ns = b.find_first_not_of(" \t\r\n");
    if (ns != std::string::npos && b[ns] == '{') {
        try { return parseJson3(b); } catch (...) {}
    }
    return parseVtt(b);
}

static std::string tsFmt(long long ms, char sep) {
    if (ms < 0) ms = 0;
    long long h = ms / 3600000, m = (ms % 3600000) / 60000, s = (ms % 60000) / 1000, mi = ms % 1000;
    char buf[40];
    std::snprintf(buf, sizeof buf, "%02lld:%02lld:%02lld%c%03lld", h, m, s, sep, mi);
    return buf;
}

static Track pickTrack(const std::vector<Track>& tracks, const std::string& lang) {
    if (tracks.empty()) throw ToolError(4, "Bu videoda altyazı yok.");
    if (lang.empty()) {
        for (auto& t : tracks) if (t.kind == "manual") return t;
        return tracks[0];
    }
    std::string norm = replaceAll(toLower(lang), "_", "-");
    std::vector<const Track*> same;
    for (auto& t : tracks) if (startsWith(replaceAll(toLower(t.lang), "_", "-"), norm)) same.push_back(&t);
    if (same.empty()) {
        std::set<std::string> avail;
        for (auto& t : tracks) avail.insert(t.lang);
        std::string list;
        for (auto& a : avail) { if (!list.empty()) list += ", "; list += a; }
        throw ToolError(4, "'" + lang + "' dili yok. Mevcut diller: " + (list.empty() ? "yok" : list),
                        "--list ile tüm parçaları görebilirsiniz");
    }
    for (auto* t : same) if (t->kind == "manual") return *t;
    return *same[0];
}

static void outJson(bool ok, const std::vector<std::pair<std::string, std::string>>& kv) {
    auto j = Json::mkObj();
    j->set("ok", ok);
    j->set("tool", PROG);
    j->set("version", VERSION);
    for (auto& [k, v] : kv) j->set(k, Json::mkStr(v));
    std::cout << Json::dumpsPretty(*j, 2) << "\n";
}

int main(int argc, char** argv) {
    CurlInit curlInit;
    ArgParser ap(PROG, "YouTube transkript aracı (sıfır bağımlılık).");
    ap.addPos("video", "video URL'si veya 11 karakterli ID");
    ap.add("--list", "flag", "", false, "mevcut altyazıları listele");
    ap.add("--lang", "str", "", false, "altyazı dili (örn. tr, en-US); varsayılan: ilk manuel parça");
    ap.add("--translate", "str", "", false, "YouTube otomatik çevirisiyle tercüme et (örn. en, tr)");
    ap.add("--format", "choice", "text", true, "çıktı biçimi", {"text", "srt", "vtt", "json"});
    ap.add("--timestamps", "flag", "", false, "metin biçiminde [SS:DD.SSS] zaman damgası ekle");
    ap.add("--backend", "choice", "auto", true, "backend seçimi", {"auto", "web", "innertube", "invidious", "piped"});
    ap.add("--proxy", "str", "", false, "proxy: http:// | https:// | socks5://kullanıcı:şifre@sunucu:port");
    ap.add("--timeout", "int", "20", true, "saniye");
    ap.add("--json", "flag", "", false, "yapılandırılmış JSON çıktısı");
    ap.add("--out", "str", "", false, "dosyaya yaz (varsayılan: stdout)");
    ap.add("--verbose", "flag", "", false, "backend denemelerini stderr'e yaz");
    ap.parse(argc, argv, VERSION);

    std::string proxy = ap.get("proxy");
    if (proxy.empty()) { const char* env = getenv("YT_PROXY"); if (env) proxy = env; }
    long timeout = (long)(ap.getInt("timeout") * 1000);
    std::string result;
    try {
        std::string vid = resolveVideoId(ap.get("video"));
        typedef VideoData (*Bk)(const std::string&, const std::string&, long);
        std::vector<std::pair<std::string, Bk>> backends{
            {"web", backendWeb}, {"innertube", backendInnertube},
            {"invidious", backendInvidious}, {"piped", backendPiped}};
        std::vector<std::string> order;
        if (ap.get("backend") == "auto") for (auto& [n, f] : backends) order.push_back(n);
        else order.push_back(ap.get("backend"));
        std::vector<VideoData> candidates;
        std::vector<std::string> diag;
        bool blockedSeen = false, notFoundSeen = false, noTracksSeen = false;
        for (auto& name : order) {
            Bk fn = nullptr;
            for (auto& [n, f] : backends) if (n == name) fn = f;
            if (ap.hasFlag("verbose")) std::cerr << "[backend] " << name << " deneniyor...\n";
            try {
                auto vd = fn(vid, proxy, timeout);
                if (vd.tracks.empty()) {
                    noTracksSeen = true;
                    diag.push_back("[" + name + "] 0 altyazı parçası");
                    continue;
                }
                candidates.push_back(std::move(vd));
            } catch (BackendFail& e) {
                blockedSeen = blockedSeen || e.blocked;
                notFoundSeen = notFoundSeen || e.notFound;
                diag.push_back("[" + name + "] " + e.what());
                if (ap.hasFlag("verbose")) std::cerr << "[backend] " << name << " başarısız: " << e.what() << "\n";
                continue;
            }
        }
        if (candidates.empty()) {
            if (notFoundSeen) throw ToolError(3, "Video bulunamadı veya özel (private).", "ID'yi kontrol edin");
            if (noTracksSeen && !blockedSeen) throw ToolError(4, "Bu videoda (denenen backend'lerde) altyazı bulunamadı.",
                                                             "--list ile kontrol edin; otomatik altyazısı olmayan videolar var");
            if (blockedSeen) {
                std::string d;
                for (auto& x : diag) { if (!d.empty()) d += " | "; d += x; }
                throw ToolError(6, "YouTube bu IP'yi bot olarak değerlendiriyor (LOGIN_REQUIRED / 403).",
                                "Çözümler: 1) --proxy http://kullanıcı:şifre@sunucu:port verin (residential/WARP en iyi) "
                                "2) AI_TOOLS/Net_VPN kılavuzuna bakın (Cloudflare WARP + wgcf) 3) kendi makinenizden çalıştırın. Denenenler: " + d);
            }
            std::string d;
            for (auto& x : diag) { if (!d.empty()) d += "; "; d += x; }
            throw ToolError(5, "Video bilgisi alınamadı.", d);
        }
        if (ap.hasFlag("list")) {
            VideoData& vd = candidates[0];
            if (ap.hasFlag("json")) {
                outJson(true, {{"video_id", vid}, {"title", vd.title}, {"source", vd.source},
                               {"tracks", [&]{ std::string s;
                                   for (auto& t : vd.tracks) { if (!s.empty()) s += ","; s += t.lang + "|" + t.kind; }
                                   return s; }()}});
            } else {
                std::cout << "Video: " << (vd.title.empty() ? "?" : vd.title) << "  —  " << vd.tracks.size()
                          << " altyazı parçası (kaynak: " << vd.source << ")\n\n";
                std::cout << "DİL      TÜR     AD\n";
                std::cout << std::string(50, '-') << "\n";
                for (auto& t : vd.tracks)
                    std::cout << (t.lang.empty() ? "?" : t.lang) << std::string(8 - std::min((size_t)8, t.lang.size()), ' ')
                              << (t.kind == "asr" ? "otomatik" : "manuel") << "  " << (t.label.empty() ? t.lang : t.label) << "\n";
            }
            return 0;
        }
        std::vector<Ev> events;
        Track track;
        VideoData* used = nullptr;
        ToolError lastErr(0, "");
        for (auto& cand : candidates) {
            Track t;
            try { t = pickTrack(cand.tracks, ap.get("lang")); }
            catch (ToolError& e) { lastErr = e; continue; }
            if (ap.has("translate") && t.fetchType != "youtube") {
                lastErr = ToolError(2, "--translate yalnızca youtube backend'lerinde çalışır",
                                    "--backend web veya innertube ile deneyin");
                continue;
            }
            try {
                auto evs = fetchEvents(t, proxy, timeout, ap.get("translate"));
                if (!evs.empty()) { events = std::move(evs); track = t; used = &cand; break; }
            } catch (ToolError& e) {
                lastErr = e;
                if (ap.hasFlag("verbose"))
                    std::cerr << "[içerik] " << cand.source << " başarısız: " << e.what() << " — sonraki aday deneniyor\n";
                continue;
            }
        }
        if (events.empty() && !lastErr.what()[0]) throw ToolError(4, "Altyazı içeriği boş geldi.");
        if (events.empty()) throw lastErr;
        std::string fmt = ap.get("format");
        if (fmt == "text") {
            if (ap.hasFlag("timestamps")) {
                for (auto& e : events) { result += "[" + tsFmt(e.startMs, '.') + " " + e.text + "\n"; }
            } else {
                bool first = true;
                for (auto& e : events) { if (!first) result += ' '; result += e.text; first = false; }
            }
        } else if (fmt == "srt") {
            for (size_t i = 0; i < events.size(); i++) {
                result += std::to_string(i + 1) + "\n" + tsFmt(events[i].startMs, ',') + " --> " +
                          tsFmt(events[i].startMs + events[i].durMs, ',') + "\n" + events[i].text + "\n\n";
            }
        } else if (fmt == "vtt") {
            result = "WEBVTT\n\n";
            for (size_t i = 0; i < events.size(); i++) {
                result += std::to_string(i + 1) + "\n" + tsFmt(events[i].startMs, '.') + " --> " +
                          tsFmt(events[i].startMs + events[i].durMs, '.') + "\n" + events[i].text + "\n\n";
            }
        } else {  // json
            auto root = Json::mkObj();
            root->set("video_id", vid);
            root->set("title", used->title);
            root->set("author", used->author);
            root->set("length_seconds", used->lengthSeconds);
            root->set("source", used->source);
            root->set("lang", track.lang);
            root->set("kind", track.kind);
            root->set("translated_to", ap.has("translate") ? ap.get("translate") : "");
            root->set("event_count", (long long)events.size());
            auto evArr = Json::mkArr();
            std::string joined;
            for (auto& e : events) {
                auto o = Json::mkObj();
                o->set("start_ms", e.startMs);
                o->set("dur_ms", e.durMs);
                o->set("text", e.text);
                evArr->push(std::move(o));
                if (!joined.empty()) joined += ' ';
                joined += e.text;
            }
            root->set("events", std::move(evArr));
            root->set("text", joined);
            result = Json::dumpsPretty(*root, 2);
        }
        if (!result.empty() && result.back() != '\n') result += '\n';
        if (ap.has("out")) {
            writeFile(ap.get("out"), result);
        } else {
            fwrite(result.data(), 1, result.size(), stdout);
        }
        if (ap.hasFlag("json"))
            outJson(true, {{"video_id", vid}, {"title", used->title}, {"source", used->source},
                           {"lang", track.lang}, {"event_count", std::to_string(events.size())}});
        return 0;
    } catch (ToolError& e) {
        if (ap.hasFlag("json")) {
            outJson(false, {{"error_code", std::to_string(e.code)}, {"error_message", e.what()}, {"error_hint", e.hint}});
        } else {
            std::cerr << "HATA (exit " << e.code << "): " << e.what() << "\n";
            if (!e.hint.empty()) std::cerr << "Çözüm: " << e.hint << "\n";
        }
        return e.code;
    }
}
