// yt_channel.cpp — KANAL VİDEOLARI İŞİ: youtube_channel_videos_fast.cpp panel portu.
// OFFSET zanaatı (VL playlist + PT offset), pencere katmanı (UU/UULF/UUSH/UULV),
// sekme katmanı (videos/shorts/live + Latest/Oldest çipleri), duraklat/durdur.
#include "panel_core.hpp"

#include <atomic>
#include <map>
#include <set>
#include <tuple>

namespace ytp {
namespace {

using namespace jt;

static const char* HOST = "https://www.youtube.com";
static const char* PATH_BROWSE = "/youtubei/v1/browse?prettyPrint=false";
static const char* PATH_RESOLVE = "/youtubei/v1/navigation/resolve_url?prettyPrint=false";
static const char* PATH_SEARCH = "/youtubei/v1/search?prettyPrint=false";
static const char* DEF_UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                            "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36";

static jt::JsonPtr mkBody(const std::string& hl = "en", const std::string& gl = "US") {
    auto body = Json::mkObj();
    auto ctx = Json::mkObj();
    auto client = Json::mkObj();
    client->set("clientName", "WEB");
    client->set("clientVersion", "2.20260708.00.00");
    client->set("hl", hl);
    client->set("gl", gl);
    ctx->set("client", std::move(client));
    body->set("context", std::move(ctx));
    return body;
}

static std::string offsetParams(long long offset) {
    std::string pt = "PT:" + b64encode(fVarint(1, (unsigned long long)offset));
    return b64encode(fVarint(1, 1) + fMsg(15, pt));
}

struct VideoRow { std::string videoId, title; long long lengthS = -1; bool hasLen = false; };

static bool parseLenBadge(const std::string& txt, long long& out) {
    std::vector<std::string> parts = split(txt, ':');
    if (parts.empty() || parts.size() > 3) return false;
    for (auto& p : parts) {
        if (p.empty()) return false;
        for (char c : p) if (!isdigit((unsigned char)c)) return false;
    }
    if (parts.size() == 3) { out = stoll(parts[0]) * 3600 + stoll(parts[1]) * 60 + stoll(parts[2]); return true; }
    if (parts.size() == 2) { out = stoll(parts[0]) * 60 + stoll(parts[1]); return true; }
    return false;
}

static std::vector<VideoRow> parseItems(const Json& d) {
    std::vector<VideoRow> items;
    std::vector<const Json*> nodes;
    d.walk("lockupViewModel", nodes);
    for (auto* x : nodes) {
        std::string vid = S(x->get("contentId"));
        if (vid.empty()) continue;
        std::string title = trim(S(Jp(x, "metadata", "lockupMetadataViewModel", "title", "content")));
        long long len = -1; bool hasLen = false;
        std::vector<const Json*> badges;
        x->walk("thumbnailBadgeViewModel", badges);
        for (auto* b : badges) {
            std::string t = trim(S(b->get("text")));
            bool digitStart = !t.empty() && isdigit((unsigned char)t[0]);
            size_t colon = t.find(':');
            if (digitStart && colon != std::string::npos) {
                long long v;
                if (parseLenBadge(t, v)) { len = v; hasLen = true; break; }
            }
        }
        items.push_back(VideoRow{vid, title, len, hasLen});
    }
    nodes.clear();
    d.walk("playlistVideoRenderer", nodes);
    for (auto* x : nodes) {
        std::string vid = S(x->get("videoId"));
        if (vid.empty()) continue;
        std::string title = runsText(x->get("title"));
        long long len = -1; bool hasLen = false;
        std::string st = S(Jp(x, "lengthText", "simpleText"));
        if (!st.empty()) { long long v; if (parseLenBadge(trim(st), v)) { len = v; hasLen = true; } }
        items.push_back(VideoRow{vid, title, len, hasLen});
    }
    nodes.clear();
    d.walk("shortsLockupViewModel", nodes);
    for (auto* x : nodes) {
        std::string eid = S(x->get("entityId"));
        static const std::string PFX = "shorts-shelf-item-";
        if (!startsWith(eid, PFX)) continue;
        std::string vid = eid.substr(PFX.size());
        std::string acc = S(x->get("accessibilityText"));
        std::string title = acc.substr(0, acc.find(','));
        items.push_back(VideoRow{vid, trim(title), -1, false});
    }
    nodes.clear();
    d.walk("reelItemRenderer", nodes);
    for (auto* x : nodes) {
        std::string vid = S(x->get("videoId"));
        if (!vid.empty()) items.push_back(VideoRow{vid, S(Jp(x, "headline", "simpleText")), -1, false});
    }
    return items;
}

static std::vector<std::string> contTokens(const Json& d) {
    std::vector<std::string> out;
    std::vector<const Json*> nodes;
    d.walk("continuationCommand", nodes);
    for (auto* n : nodes) {
        std::string t = S(n->get("token"));
        if (t.empty()) t = S(Jp(n, "innertubeCommand", "continuationCommand", "token"));
        if (!t.empty()) out.push_back(urlDecode(t));
    }
    return out;
}

static std::string gridContToken(const Json& d) {
    for (auto& t : contTokens(d))
        if (startsWith(t, "4qmFsgK") || startsWith(t, "4qmFsgL")) return t;
    return "";
}

static std::unordered_map<std::string, std::string> chipTokens(const Json& d) {
    std::unordered_map<std::string, std::string> out;
    std::vector<const Json*> nodes;
    d.walk("chipBarViewModel", nodes);
    for (auto* cb : nodes) {
        const Json* chips = cb->get("chips");
        if (!chips || !chips->isArr()) continue;
        for (auto& chipV : chips->arr) {
            const Json* cv = chipV->get("chipViewModel");
            if (!cv) continue;
            std::string txt = S(cv->get("text"));
            std::string tok = S(Jp(cv, "tapCommand", "innertubeCommand", "continuationCommand", "token"));
            if (!txt.empty() && !tok.empty()) out[txt] = urlDecode(tok);
        }
    }
    return out;
}

static std::pair<std::string, std::string> resolveChannel(const std::string& target, HttpClient& http) {
    std::string t = trim(target);
    if (t.empty()) return {"", ""};
    {
        size_t p = t.find("UC");
        while (p != std::string::npos) {
            if (p + 24 <= t.size()) {
                std::string cand = t.substr(p, 24);
                bool ok = true;
                for (size_t i = 2; i < cand.size(); i++) {
                    char c = cand[i];
                    if (!(isalnum((unsigned char)c) || c == '_' || c == '-')) { ok = false; break; }
                }
                if (ok) return {cand, ""};
            }
            p = t.find("UC", p + 1);
        }
    }
    if (!startsWith(t, "http") && t.find('/') == std::string::npos && !startsWith(t, "@")) t = "@" + t;
    {
        std::vector<std::string> urls;
        if (startsWith(t, "http")) urls.push_back(t);
        else urls.push_back("https://www.youtube.com/" + t);
        for (auto& url : urls) {
            try {
                auto body = mkBody();
                body->set("url", url);
                auto d = http.post(PATH_RESOLVE, *body, 2);
                std::string be = S(Jp(d.get(), "endpoint", "browseEndpoint", "browseId"));
                if (startsWith(be, "UC")) return {be, ""};
            } catch (...) {}
        }
    }
    try {
        auto body = mkBody();
        body->set("query", target);
        body->set("params", "EgIQAg==");
        auto d = http.post(PATH_SEARCH, *body, 2);
        std::vector<const Json*> nodes;
        d->walk("channelRenderer", nodes);
        for (auto* ch : nodes) {
            std::string cid = S(ch->get("channelId"));
            if (!cid.empty()) return {cid, S(Jp(ch, "title", "simpleText"))};
        }
    } catch (...) {}
    return {"", ""};
}

struct ChannelHeaderInfo {
    std::string channelId, title, subscribers, declaredVideos;
};

static ChannelHeaderInfo channelHeader(const std::string& cid, HttpClient& http) {
    ChannelHeaderInfo info;
    info.channelId = cid;
    try {
        auto body = mkBody();
        body->set("browseId", cid);
        auto d = http.post(PATH_BROWSE, *body, 2);
        {
            std::vector<const Json*> nodes;
            d->walk("videosCountText", nodes);
            for (auto* t : nodes) {
                std::string txt;
                const Json* runs = t->get("runs");
                if (runs && runs->isArr() && !runs->arr.empty()) txt = S(runs->arr[0]->get("text"));
                else if (t->isStr()) txt = t->s;
                if (!txt.empty()) { info.declaredVideos = txt; break; }
            }
        }
        {
            std::vector<const Json*> nodes;
            d->walk("pageHeaderViewModel", nodes);
            if (!nodes.empty()) {
                std::vector<const Json*> contents;
                nodes[0]->walk("content", contents);
                for (auto* c : contents) {
                    if (!c->isStr()) continue;
                    if (contains(toLower(c->s), "subscriber")) info.subscribers = c->s;
                    if (endsWith(toLower(c->s), "videos") && info.declaredVideos.empty()) info.declaredVideos = c->s;
                }
            }
        }
        {
            std::vector<const Json*> nodes;
            d->walk("channelMetadataRenderer", nodes);
            if (!nodes.empty()) info.title = S(nodes[0]->get("title"));
        }
        {
            std::vector<const Json*> nodes;
            d->walk("c4TabbedHeaderRenderer", nodes);
            if (!nodes.empty()) {
                if (info.title.empty()) info.title = S(nodes[0]->get("title"));
                if (info.subscribers.empty()) info.subscribers = S(Jp(nodes[0], "subscriberCountText", "simpleText"));
            }
        }
    } catch (...) {}
    return info;
}

static long long numFromTextB(const std::string& t) {
    size_t i = 0, n = t.size();
    while (i < n && !isdigit((unsigned char)t[i])) i++;
    size_t start = i;
    while (i < n && (isdigit((unsigned char)t[i]) || t[i] == '.' || t[i] == ',')) i++;
    if (i == start) return 0;
    std::string num = t.substr(start, i - start);
    while (i < n && (t[i] == ' ' || (unsigned char)t[i] == 0xC2)) i++;
    char suf = 0;
    if (i < n && (t[i] == 'K' || t[i] == 'M' || t[i] == 'B')) suf = t[i];
    std::string digits;
    for (char c : num) if (isdigit((unsigned char)c)) digits += c;
    if (digits.empty()) return 0;
    double v = std::stod(digits);
    if (suf == 'K') v *= 1000;
    else if (suf == 'M') v *= 1000000;
    else if (suf == 'B') v *= 1000000000;
    return (long long)v;
}

struct ChStats {
    std::mutex m;
    long errors = 0, wallHits = 0;
    std::map<std::string, long> pages;
    void page(const std::string& key) { std::lock_guard<std::mutex> g(m); pages[key]++; }
    void err() { std::lock_guard<std::mutex> g(m); errors++; }
};

struct CtxCfg {
    long long wallSleep = 60;
    std::string proxy, ua;
    double pace = 0;
};

// ---------- pencere katmanı ----------
struct PlCtx {
    std::string plid, key;
    Job* job;
    ChStats* stats;
    Pace* pace;
    CtxCfg cfg;
};

static jt::JsonPtr plPage(PlCtx& w, HttpClient& http, long long offset) {
    auto body = mkBody();
    body->set("browseId", "VL" + w.plid);
    body->set("params", offsetParams(offset));
    return http.post(PATH_BROWSE, *body, 2);
}

static std::vector<VideoRow> plPageItems(PlCtx& w, HttpClient& http, long long offset) {
    try {
        auto d = plPage(w, http, offset);
        return parseItems(*d);
    } catch (Http403&) {
        w.stats->wallHits++;
        if (w.cfg.wallSleep > 0) {
            w.job->log("[" + w.key + "] 403 duvarı — " + std::to_string(w.cfg.wallSleep) + " sn uyku");
            sleepSec((double)w.cfg.wallSleep);
            return plPageItems(w, http, offset);
        }
        throw;
    }
}

static long long probeEnd(PlCtx& w, HttpClient& http, long long lo = 0, long long hi = 30000) {
    auto items = plPageItems(w, http, lo);
    if (items.empty()) return 0;
    while (true) {
        auto stItems = plPageItems(w, http, hi);
        if (!stItems.empty()) {
            lo = hi;
            hi *= 2;
            if (hi > 2000000) return lo + 100;
        } else break;
    }
    while (hi - lo > 100) {
        long long mid = std::max(lo + 100, (lo + hi) / 2 / 100 * 100);
        if (!plPageItems(w, http, mid).empty()) lo = mid;
        else hi = mid;
    }
    return lo + 100;
}

static long long windowWalk(PlCtx& w, HttpClient& http, long long start, long long end,
                            ChStats& stats, long long maxNew) {
    long long off = start;
    long emptyStreak = 0;
    while (off < end) {
        if (w.job->checkpoint()) return off;
        std::vector<VideoRow> items;
        try {
            items = plPageItems(w, http, off);
        } catch (std::exception&) {
            stats.err();
            sleepSec(1.0);
            continue;
        }
        if (items.empty()) {
            emptyStreak++;
            if (emptyStreak == 1) {
                for (long long jump : {200LL, 500LL, 1000LL}) {
                    long long ahead = off + jump;
                    if (ahead >= end) break;
                    std::vector<VideoRow> aheadItems;
                    try { aheadItems = plPageItems(w, http, ahead); }
                    catch (std::exception&) { continue; }
                    if (!aheadItems.empty()) {
                        w.job->log("[" + w.key + "] delik [" + std::to_string(off) + ", " +
                                   std::to_string(ahead) + ") — atlandı");
                        off = ahead;
                        emptyStreak = 0;
                        break;
                    }
                }
                if (emptyStreak == 0) continue;
            }
            if (emptyStreak >= 2) break;
            off += 100;
            continue;
        }
        emptyStreak = 0;
        stats.page(w.key);
        for (auto& it : items) {
            auto row = Json::mkObj();
            row->set("video_id", it.videoId);
            row->set("title", it.title);
            if (it.hasLen) row->set("length_s", Json::mkInt(it.lengthS)); else row->set("length_s", Json::mkNull());
            if (it.hasLen) row->set("length", fmtLen(it.lengthS)); else row->set("length", Json::mkNull());
            row->set("source", w.key);
            w.job->addLine(std::move(row), it.videoId);
            w.job->flush();
        }
        off += (long long)items.size();
        if (maxNew && w.job->total >= maxNew) { w.job->stopReq = true; break; }
        {
            std::lock_guard<std::mutex> g(w.job->m);
            w.job->pages++;
        }
    }
    return off;
}

// ---------- sekme katmanı ----------
static const char* TAB_PARAMS(const std::string& tab) {
    if (tab == "videos") return "EgZ2aWRlb3PyBgQKAjoA";
    if (tab == "shorts") return "EgZzaG9ydHPyBgUKA5oBAA%3D%3D";
    return "EgdzdHJlYW1z8gYECgJ6AA%3D%3D";
}

struct TabCtx {
    std::string cid, tab, root;
    Job* job;
    ChStats* stats;
    Pace* pace;
    long long wallSleep;
    long knownStop = 4;
    long suppressPages = 0;
    std::string chipToken;
};

static jt::JsonPtr tabPost(TabCtx& t, HttpClient& http, const Json& body) {
    try {
        return http.post(PATH_BROWSE, body, 2);
    } catch (Http403&) {
        t.stats->wallHits++;
        if (t.wallSleep > 0) {
            t.job->log("[tab_" + t.tab + "] 403 duvarı — " + std::to_string(t.wallSleep) + " sn uyku");
            sleepSec((double)t.wallSleep);
            return tabPost(t, http, body);
        }
        throw;
    }
}

static long tabWalk(TabCtx& t, HttpClient& http, long long maxNew) {
    std::string key = "tab_" + t.tab + (t.root == "oldest" ? "_old" : "");
    t.job->log("[" + key + "] başlıyor");
    jt::JsonPtr d;
    {
        auto body = mkBody();
        if (t.root == "oldest" && !t.chipToken.empty()) body->set("continuation", t.chipToken);
        else { body->set("browseId", t.cid); body->set("params", urlDecode(TAB_PARAMS(t.tab))); }
        d = tabPost(t, http, *body);
    }
    auto items = parseItems(*d);
    for (auto& it : items) {
        auto row = Json::mkObj();
        row->set("video_id", it.videoId);
        row->set("title", it.title);
        if (it.hasLen) row->set("length_s", Json::mkInt(it.lengthS)); else row->set("length_s", Json::mkNull());
        if (it.hasLen) row->set("length", fmtLen(it.lengthS)); else row->set("length", Json::mkNull());
        row->set("source", key);
        t.job->addLine(std::move(row), it.videoId);
        t.job->flush();
    }
    t.stats->page(key);
    {
        std::lock_guard<std::mutex> g(t.job->m);
        t.job->pages++;
    }
    std::string tok = gridContToken(*d);
    long pages = 1;
    long knownPages = 0;
    while (!tok.empty()) {
        if (t.job->checkpoint()) return pages;
        jt::JsonPtr d2;
        try {
            auto body = mkBody();
            body->set("continuation", tok);
            d2 = tabPost(t, http, *body);
        } catch (std::exception&) {
            t.stats->err();
            sleepSec(1.0);
            continue;
        }
        items = parseItems(*d2);
        if (items.empty()) {
            sleepSec(1.0);
            try {
                auto body = mkBody();
                body->set("continuation", tok);
                d2 = tabPost(t, http, *body);
                items = parseItems(*d2);
            } catch (...) {}
            if (items.empty()) break;
        }
        long newN = 0;
        for (auto& it : items) {
            auto row = Json::mkObj();
            row->set("video_id", it.videoId);
            row->set("title", it.title);
            if (it.hasLen) row->set("length_s", Json::mkInt(it.lengthS)); else row->set("length_s", Json::mkNull());
            if (it.hasLen) row->set("length", fmtLen(it.lengthS)); else row->set("length", Json::mkNull());
            row->set("source", key);
            if (t.job->addLine(std::move(row), it.videoId)) newN++;
            t.job->flush();
        }
        t.stats->page(key);
        {
            std::lock_guard<std::mutex> g(t.job->m);
            t.job->pages++;
        }
        knownPages = newN ? 0 : knownPages + 1;
        if (t.knownStop && pages > t.suppressPages && knownPages >= t.knownStop) {
            t.job->log("[" + key + "] buluşma (" + std::to_string(pages) + " sayfa) — erken dur");
            break;
        }
        if (maxNew && t.job->total >= maxNew) { t.job->stopReq = true; break; }
        tok = gridContToken(*d2);
        pages++;
    }
    return pages;
}

}  // namespace

void startChannelJob(std::shared_ptr<Job> job) {
    Job& j = *job;
    const Json* p = j.params.get();
    std::string channelArg = PS(p, "channel");
    if (channelArg.empty()) {
        std::lock_guard<std::mutex> g(j.m);
        j.error = "kanal ver";
        j.setState(JobState::Error);
        return;
    }
    CtxCfg cfg;
    cfg.wallSleep = PI(p, "wall_sleep", 60);
    cfg.proxy = PS(p, "proxy");
    cfg.ua = resolveUa(PS(p, "ua_mode", "custom"), PS(p, "ua_text", DEF_UA), j.id + "_ua");
    cfg.pace = PD(p, "pace", 0.0);
    bool windowProbe = PB(p, "window_probe", false);
    long long threadsN = std::max(1LL, std::min(64LL, PI(p, "threads", 16)));
    long long maxN = PI(p, "max", 0);
    j.maxTarget = maxN;

    std::vector<std::string> tabs;
    if (!PB(p, "no_tabs", false) && PS(p, "tabs", "videos,shorts,live") != "none")
        for (auto& t : PList(p, "tabs")) tabs.push_back(t);
    if (tabs.empty() && PB(p, "force_tabs", false)) tabs.push_back("force");

    auto pace = std::make_shared<Pace>(cfg.pace);
    Pace* pacePtr = cfg.pace > 0 ? pace.get() : nullptr;
    auto stats = std::make_shared<ChStats>();

    j.t0 = nowSec();
    j.log("kanal çözümleniyor: " + channelArg);

    // kanal çözümleme + başlık (ayrı, kısa ömürlü istemci)
    std::string cid, titleHint, title, subs, declared;
    {
        HttpClient http0(HOST, &j.stats, pacePtr, cfg.ua, 30000, cfg.proxy);
        auto [c, th] = resolveChannel(channelArg, http0);
        cid = c;
        titleHint = th;
        if (cid.empty()) {
            std::lock_guard<std::mutex> g(j.m);
            j.error = "kanal bulunamadı: '" + channelArg + "'";
            j.setState(JobState::Error);
            return;
        }
        auto info = channelHeader(cid, http0);
        title = !info.title.empty() ? info.title : (!titleHint.empty() ? titleHint : channelArg);
        subs = info.subscribers;
        declared = info.declaredVideos;
    }
    {
        std::lock_guard<std::mutex> g(j.m);
        j.statusText = "kanal: " + title + " (" + cid + ")";
        auto meta = Json::mkObj();
        meta->set("channel_id", cid);
        meta->set("channel_title", title);
        meta->set("subscribers", subs);
        meta->set("declared_videos", declared);
        auto params2 = j.params ? j.params->clone() : Json::mkObj();
        params2->set("resolved", std::move(meta));
        j.params = std::move(params2);
    }
    j.log("kanal: " + title + " (" + cid + ") beyan: " + (declared.empty() ? "?" : declared) +
          " abone: " + (subs.empty() ? "?" : subs));
    j.flush();

    if (!j.resumeFrom.empty()) j.loadSeenFrom(j.resumeSeen);
    // pencere bitiş sayacı: 4 pencere işçisi de bitmeden sekme katmanı başlamaz
    auto winAlive = std::make_shared<std::atomic<long>>(0);

    auto runWindow = [job, cfg, pacePtr, stats, threadsN, maxN, windowProbe, winAlive](const std::string& plid, const std::string& key) {
        Job& jj = *job;
        PlCtx w{plid, key, &jj, stats.get(), pacePtr, cfg};
        HttpClient http(HOST, &jj.stats, pacePtr, cfg.ua, 30000, cfg.proxy);
        long long end = probeEnd(w, http);
        jj.log("[" + key + "] pencere sonu: " + std::to_string(end) + " öge");
        if (windowProbe) { winAlive->fetch_sub(1); return; }
        long long n = std::max(1LL, threadsN);
        long long zone = std::max(500LL, ((end + n - 1) / n + 99) / 100 * 100);
        std::vector<std::thread> ths;
        long long off = 0;
        while (off < end) {
            long long s1 = std::min(off + zone, end);
            ths.emplace_back([&, off, s1] {
                HttpClient h(HOST, &jj.stats, pacePtr, cfg.ua, 30000, cfg.proxy);
                windowWalk(w, h, off, s1, *stats, maxN);
            });
            off = s1;
        }
        for (auto& t : ths) if (t.joinable()) t.join();
        jj.saveSeen();
        winAlive->fetch_sub(1);
    };

    std::vector<std::pair<std::string, std::string>> plSpecs = {
        {"UU" + cid.substr(2), "uu"}, {"UULF" + cid.substr(2), "uulf"},
        {"UUSH" + cid.substr(2), "uush"}, {"UULV" + cid.substr(2), "uulv"},
    };

    if (windowProbe) {
        winAlive->store(1);
        j.threads.emplace_back([runWindow, plSpecs] { runWindow(plSpecs[0].first, plSpecs[0].second); });
        return;
    }
    winAlive->store((long)plSpecs.size());
    for (auto& [plid, key] : plSpecs) {
        j.threads.emplace_back([runWindow, plid, key] { runWindow(plid, key); });
    }

    // sekme katmanı — pencere işçileri bitince çalışır (aynı vektörde en sonda)
    j.threads.emplace_back([job, tabs, pacePtr, stats, cfg, cid, declared, maxN, winAlive] {
        Job& jj = *job;
        while (winAlive->load() > 0 && !jj.stopReq.load()) jt::sleepSec(0.2);
        if (jj.stopReq.load()) return;
        // buluşma: pencere beyan edilenin ~%98'ini kapsadıysa sekmeleri atla
        long long declaredN = numFromTextB(declared);
        bool skipTabs = tabs.empty() ||
            (declaredN && jj.total >= declaredN * 98 / 100 &&
             std::find(tabs.begin(), tabs.end(), "force") == tabs.end());
        if (!tabs.empty() && skipTabs) {
            jj.log("pencere beyan edilenin ~%98'ini kapsadı — sekmeler atlandı (zorla: force sekmesi)");
        } else if (!tabs.empty()) {
            std::vector<std::pair<std::string, std::string>> tabSpecs;
            for (auto& tab : tabs) {
                if (tab == "force") continue;
                tabSpecs.emplace_back(tab, "latest");
                if (tab == "videos") tabSpecs.emplace_back(tab, "oldest");
            }
            std::unordered_map<std::string, std::string> chips;
            try {
                HttpClient http0(HOST, &jj.stats, pacePtr, cfg.ua, 30000, cfg.proxy);
                auto body = mkBody();
                body->set("browseId", cid);
                body->set("params", urlDecode(TAB_PARAMS("videos")));
                auto d = http0.post(PATH_BROWSE, *body, 2);
                chips = chipTokens(*d);
            } catch (...) {}
            for (auto& [tab, root] : tabSpecs) {
                if (jj.checkpoint()) return;
                TabCtx t{cid, tab, root, &jj, stats.get(), pacePtr, cfg.wallSleep,
                         (tab != "videos" && root == "latest") ? 0 : 4,
                         root == "latest" ? 700 : 0,
                         root == "oldest" ? (chips.count("Oldest") ? chips["Oldest"] : "") : ""};
                HttpClient h(HOST, &jj.stats, pacePtr, cfg.ua, 30000, cfg.proxy);
                tabWalk(t, h, maxN);
            }
            jj.saveSeen();
        }
    });
}

// ------------------------------------------------------- benchmark: KANAL
// Aynı iş yükünü (UU pencere tekniği, cfg.threads paralel bölge) hız modlarında
// koşmak için yt_bench.cpp'den çağrılır. Satırlar Job'a yazılmaz — tekil video
// sayısı BenchRun.results'a akar (panelde canlı tablo satırı olur).
void runChannelBench(BenchRun& r, Job& jb, const std::string& channel, long long target,
                     const BenchCfg& cfg, const std::string& lang, const std::string& gl,
                     const std::string& proxy) {
    (void)lang; (void)gl;
    HttpStats st;
    // kanal çözümle (aynı kısa ömürlü istemci modeli)
    std::string cid, titleHint;
    {
        HttpClient http0(HOST, &st, nullptr, DEF_UA, 30000, proxy);
        std::tie(cid, titleHint) = resolveChannel(channel, http0);
        if (cid.empty()) {
            r.fail("kanal bulunamadı: '" + channel + "'");
            return;
        }
    }
    std::string plid = "UU" + cid.substr(2);
    ChStats chst;
    jt::Pace pace(cfg.pace);
    jt::Pace* pacePtr = cfg.pace > 0 ? &pace : nullptr;
    CtxCfg ccfg;
    ccfg.proxy = proxy;
    ccfg.ua = DEF_UA;
    ccfg.wallSleep = 20;   // 403 duvarı: uyuyup devam (mod_5 semantiği)
    PlCtx w{plid, "uu-bench", &jb, &chst, pacePtr, ccfg};

    // pencere sonunu keşfet (ikili arama — birkaç istek)
    long long end = 0;
    {
        HttpClient http(HOST, &st, pacePtr, DEF_UA, 30000, proxy);
        end = probeEnd(w, http);
    }
    if (end <= 0) {
        r.fail("UU penceresi bulunamadı (kanalda video olmayabilir)");
        return;
    }
    if (!titleHint.empty()) {
        std::lock_guard<std::mutex> g(r.noteM);
        if (r.note.empty()) r.note = titleHint + " · pencere " + std::to_string(end);
    }
    jb.log("[bench-kanal] " + (titleHint.empty() ? plid : titleHint) +
           " — pencere sonu: " + std::to_string(end) + " öge");

    // cfg.threads paralel bölge: her işçi kendi HttpClient'ıyla bir bölgeyi yürür,
    // hedef tekil videoya ulaşınca herkes durur. Delik/boş sayfalar atlanır.
    std::mutex uniqM;
    std::set<std::string> uniq;
    std::atomic<bool> targetHit{false};
    long long n = std::max(1, cfg.threads);
    long long zone = std::max(100LL, ((end + n - 1) / n + 99) / 100 * 100);
    std::atomic<long long> offNext{0};

    double t0 = jt::nowSec();
    std::vector<std::thread> ths;
    for (long long i = 0; i < n; i++) {
        ths.emplace_back([&]() {
            HttpClient h(HOST, &st, pacePtr, DEF_UA, 30000, proxy);
            while (!targetHit.load() && !jb.stopReq.load()) {
                if (jb.checkpoint()) return;
                long long off = offNext.fetch_add(zone);
                if (off >= end) return;
                long long s1 = std::min(off + zone, end);
                long long empty = 0;
                for (long long o = off; o < s1 && !targetHit.load(); ) {
                    if (jb.checkpoint()) return;
                    if (cfg.delay > 0) jt::sleepSec(cfg.delay);
                    std::vector<VideoRow> items;
                    try {
                        items = plPageItems(w, h, o);
                    } catch (jt::Http403&) {
                        r.http403.fetch_add(1);
                        if (cfg.wallSleep > 0) {
                            r.wallSleeps.fetch_add(1);
                            jt::sleepSec(cfg.wallSleep);
                            continue;
                        }
                        r.fail("403 duvarı");
                        return;
                    } catch (std::exception& e) {
                        r.errors.fetch_add(1);
                        // pencere katmanı gibi: hata → 1 sn bekle, aynı ofseti yeniden dene
                        if (r.errors.load() > 30) { r.fail(e.what()); return; }
                        jt::sleepSec(1.0);
                        continue;
                    }
                    if (items.empty()) {
                        // delik: 200/500/1000 ileri sıçrayıp bak, yoksa bölgeyi bırak
                        bool jumped = false;
                        for (long long jump : {200LL, 500LL, 1000LL}) {
                            long long ahead = o + jump;
                            if (ahead >= s1) break;
                            try {
                                auto aheadItems = plPageItems(w, h, ahead);
                                if (!aheadItems.empty()) { o = ahead; jumped = true; break; }
                            } catch (...) {}
                        }
                        if (jumped) continue;
                        if (++empty >= 2) return;
                        o += 100;
                        continue;
                    }
                    empty = 0;
                    {
                        std::lock_guard<std::mutex> g(uniqM);
                        for (auto& it : items) {
                            if (targetHit.load()) break;
                            if (it.videoId.empty() || uniq.count(it.videoId)) continue;
                            uniq.insert(it.videoId);
                            r.results.fetch_add(1);
                            if (target > 0 && (long long)uniq.size() >= target) {
                                targetHit.store(true);
                                break;
                            }
                        }
                    }
                    o += (long long)items.size();
                }
            }
        });
    }
    for (auto& t : ths) if (t.joinable()) t.join();
    r.seconds = jt::nowSec() - t0;
    r.requests = st.requests.load();
    r.avgLatency = st.latAvg();
    if (r.results.load() == 0 && r.ok.load())
        r.fail("pencereden video çıkmadı");
}

}  // namespace ytp
