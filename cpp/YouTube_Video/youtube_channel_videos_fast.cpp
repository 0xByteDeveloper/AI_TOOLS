// youtube_channel_videos_fast.cpp — bir kanalin TUM videolarini ceker v1.0.0 (C++ portu)
// Python youtube_channel_videos_fast.py: speedmod_8 OFFSET zanaati (browse VL playlist
// params'ine PT offset gom -> rastgele erisim) + pencere katmani (UU/UULF/UUSH/UULV)
// + sekme katmani (imlecler, Latest+Oldest cipi bulusmasi).
#include "common/httpx.hpp"
#include "common/util.hpp"
#include "common/args.hpp"
#include <atomic>
#include <iostream>
#include <mutex>
#include <set>
#include <map>
#include <algorithm>
#include <tuple>
#include <thread>
#include <unordered_map>
#include <unordered_set>

using namespace jt;

static const char* VERSION = "1.0.0";
static const char* HOST = "https://www.youtube.com";
static const char* PATH_BROWSE = "/youtubei/v1/browse?prettyPrint=false";
static const char* PATH_RESOLVE = "/youtubei/v1/navigation/resolve_url?prettyPrint=false";
static const char* PATH_SEARCH = "/youtubei/v1/search?prettyPrint=false";

// Python KeepAlive.post: govdeye otomatik context enjekte eder
static jt::JsonPtr mkBody() {
    auto body = Json::mkObj();
    auto ctx = Json::mkObj();
    auto client = Json::mkObj();
    client->set("clientName", "WEB");
    client->set("clientVersion", "2.20260708.00.00");
    client->set("hl", "en");
    client->set("gl", "US");
    ctx->set("client", std::move(client));
    body->set("context", std::move(ctx));
    return body;
}

// ---------- OFFSET zanaati (speedmod_8) ----------
static std::string offsetParams(long long offset) {
    std::string pt = "PT:" + b64encode(fVarint(1, (unsigned long long)offset));
    return b64encode(fVarint(1, 1) + fMsg(15, pt));
}

// ---------- cozumleme ----------
struct VideoRow { std::string videoId, title; long long lengthS = -1; bool hasLen = false; };

static bool parseLenBadge(const std::string& txt, long long& out) {
    // ^(\d+):(\d{1,2})(?::(\d{1,2}))?$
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
    // lockupViewModel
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
            // ^\d+: baslangici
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
    // playlistVideoRenderer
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
    // shortsLockupViewModel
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
    // reelItemRenderer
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

// ---------- kanal cozumleme ----------
static std::pair<std::string, std::string> resolveChannel(const std::string& target, HttpClient& http) {
    std::string t = trim(target);
    if (t.empty()) return {"", ""};
    // (UC[\w-]{22})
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
    // Python _num_from_text paritesi: float("5.9") * 1000 = 5900.
    // (v1 hatasi: nokta SILINIYORDU -> "5.9K" 59000 cikti -> skipTabs tetiklenmedi
    //  -> gereksiz sekme katmani + cikis paritesi bozuldu)
    size_t i = 0, n = t.size();
    while (i < n && !isdigit((unsigned char)t[i])) i++;
    size_t start = i;
    while (i < n && (isdigit((unsigned char)t[i]) || t[i] == '.' || t[i] == ',')) i++;
    if (i == start) return 0;
    std::string num = t.substr(start, i - start);
    // binler ayiraci virgul atilir, ondalik nokta KALIR ("1,234"->"1234"; "5.9"->"5.9")
    std::string clean;
    for (char c : num) if (c != ',') clean += c;
    // coklu nokta guvenligi: ilkinden sonrakileri kirp
    size_t dot = clean.find('.');
    if (dot != std::string::npos) {
        size_t dot2 = clean.find('.', dot + 1);
        if (dot2 != std::string::npos) clean.erase(dot2);
    }
    while (i < n && (t[i] == ' ' || (unsigned char)t[i] == 0xC2)) i++;  // NBSP atla
    char suf = 0;
    if (i < n && (t[i] == 'K' || t[i] == 'M' || t[i] == 'B')) suf = t[i];
    if (clean.empty() || clean == ".") return 0;
    double v = atof(clean.c_str());
    if (suf == 'K') v *= 1000;
    else if (suf == 'M') v *= 1000000;
    else if (suf == 'B') v *= 1000000000;
    return (long long)v;
}

// ---------- istatistik ----------
struct Stats : jt::HttpStats {
    std::mutex m;
    long errors = 0, wallHits = 0;
    double t0 = nowSec();
    std::vector<std::tuple<std::string, long long, long long>> holes;
    std::map<std::string, long> pages;
    void page(const std::string& key) { std::lock_guard<std::mutex> g(m); pages[key]++; }
    void err() { std::lock_guard<std::mutex> g(m); errors++; }
    long reqDone() const { return (long)requests.load(); }
};

// ---------- cikti deposu ----------
struct Store {
    std::mutex m;
    std::unordered_set<std::string> seen;
    std::vector<jt::JsonPtr> rows;
    std::string outPath, fmt, channel, cid;
    FILE* fh = nullptr;
    Store(const std::string& out, const std::string& f, std::string ch, std::string c)
        : outPath(out), fmt(f), channel(std::move(ch)), cid(std::move(c)) {
        if (!out.empty() && fmt == "jsonl") fh = fopen(out.c_str(), "w");
    }
    long add(const std::vector<VideoRow>& items, const std::string& source) {
        long newN = 0;
        std::vector<std::string> lines;
        {
            std::lock_guard<std::mutex> g(m);
            for (auto& it : items) {
                if (seen.count(it.videoId)) continue;
                seen.insert(it.videoId);
                newN++;
                auto row = Json::mkObj();
                row->set("video_id", it.videoId);
                row->set("title", it.title);
                if (it.hasLen) row->set("length_s", Json::mkInt(it.lengthS)); else row->set("length_s", Json::mkNull());
                if (it.hasLen) row->set("length", fmtLen(it.lengthS)); else row->set("length", Json::mkNull());
                row->set("source", source);
                row->set("channel", channel);
                row->set("channel_id", cid);
                if (fh) lines.push_back(row->dumps());
                rows.push_back(std::move(row));
            }
        }
        if (fh) {
            for (auto& l : lines) { fwrite(l.data(), 1, l.size(), fh); fputc('\n', fh); }
            fflush(fh);
        }
        return newN;
    }
    long count() { std::lock_guard<std::mutex> g(m); return (long)seen.size(); }
    void close() { if (fh) { fclose(fh); fh = nullptr; } }
    void write() {
        if (outPath.empty() || fmt == "jsonl") return;
        std::string data;
        if (fmt == "json") {
            auto arr = Json::mkArr();
            for (auto& r : rows) arr->push(r->clone());
            data = Json::dumpsPretty(*arr, 1);
        } else if (fmt == "csv") {
            data = "video_id,title,length_s,length,source,channel,channel_id\n";
            for (auto& r : rows) {
                std::vector<std::string> cells;
                for (auto& f : std::vector<std::string>{"video_id", "title", "length_s", "length", "source", "channel", "channel_id"}) {
                    const Json* v = r->get(f);
                    cells.push_back(v ? v->asStr() : "");
                }
                for (size_t i = 0; i < cells.size(); i++) { if (i) data += ','; data += csvField(cells[i]); }
                data += '\n';
            }
        } else {
            for (auto& r : rows) {
                const Json* l = r->get("length");
                std::string ls = l && l->isStr() ? l->s : "?";
                char buf[16];
                std::snprintf(buf, sizeof buf, "%8s", ls.c_str());
                data += r->get("video_id")->asStr() + "\t" + buf + "\t" + r->get("title")->asStr() + "\n";
            }
        }
        writeFile(outPath, data);
    }
};

// ---------- pencere katmani (PlaylistWindow) ----------
struct PlaylistWindowCtx {
    std::string plid, key;
    Store* store;
    Stats* stats;
    Pace* pace;
    long long wallSleep;
};

static jt::JsonPtr plPage(PlaylistWindowCtx& w, HttpClient& http, long long offset) {
    auto body = mkBody();
    body->set("browseId", "VL" + w.plid);
    body->set("params", offsetParams(offset));
    return http.post(PATH_BROWSE, *body, 2);
}

static std::vector<VideoRow> plPageItems(PlaylistWindowCtx& w, HttpClient& http, long long offset) {
    try {
        auto d = plPage(w, http, offset);
        return parseItems(*d);
    } catch (Http403&) {
        w.stats->wallHits++;
        if (w.wallSleep > 0) {
            std::cerr << "[" << w.key << "] 403 duvari — " << w.wallSleep << " sn uyku\n";
            sleepSec((double)w.wallSleep);
            return plPageItems(w, http, offset);
        }
        throw;
    }
}

static long long probeEnd(PlaylistWindowCtx& w, HttpClient& http, long long lo = 0, long long hi = 30000) {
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

static long long windowWalk(PlaylistWindowCtx& w, HttpClient& http, long long start, long long end,
                            std::atomic<bool>& stopFlag, Stats& stats) {
    long long off = start;
    long emptyStreak = 0;
    while (off < end) {
        if (stopFlag) break;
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
                        {
                            std::lock_guard<std::mutex> g(stats.m);
                            stats.holes.emplace_back(w.key, off, ahead);
                        }
                        std::cerr << "[" << w.key << "] delik [" << off << ", " << ahead
                                  << ") — atlandi (" << aheadItems[0].videoId << "...)\n";
                        off = ahead;
                        emptyStreak = 0;
                        break;
                    }
                }
                if (emptyStreak == 0) continue;
            }
            if (emptyStreak >= 2) break;  // gercek son
            off += 100;
            continue;
        }
        emptyStreak = 0;
        stats.page(w.key);
        w.store->add(items, w.key);
        off += (long long)items.size();
    }
    return off;
}

// ---------- sekme katmani (TabWalk) ----------
struct TabWalkCtx {
    std::string cid, tab, root;   // root: latest|oldest
    Store* store;
    Stats* stats;
    Pace* pace;
    long long wallSleep;
    long knownStop = 4;
    long suppressPages = 0;
    std::string chipToken;
};

static jt::JsonPtr tabPost(const TabWalkCtx& t, HttpClient& http, const Json& body) {
    try {
        return http.post(PATH_BROWSE, body, 2);
    } catch (Http403&) {
        t.stats->wallHits++;
        if (t.wallSleep > 0) {
            std::cerr << "[tab_" << t.tab << "] 403 duvari — " << t.wallSleep << " sn uyku\n";
            sleepSec((double)t.wallSleep);
            return tabPost(t, http, body);
        }
        throw;
    }
}

static const char* TAB_PARAMS(const std::string& tab) {
    if (tab == "videos") return "EgZ2aWRlb3PyBgQKAjoA";
    if (tab == "shorts") return "EgZzaG9ydHPyBgUKA5oBAA%3D%3D";
    return "EgdzdHJlYW1z8gYECgJ6AA%3D%3D";  // live
}

static long tabWalk(const TabWalkCtx& t, HttpClient& http, std::atomic<bool>& stopFlag, long long maxNew) {
    std::string key = "tab_" + t.tab + (t.root == "oldest" ? "_old" : "");
    jt::JsonPtr d;
    {
        auto body = mkBody();
        if (t.root == "oldest" && !t.chipToken.empty()) body->set("continuation", t.chipToken);
        else { body->set("browseId", t.cid); body->set("params", urlDecode(TAB_PARAMS(t.tab))); }
        // Python paritesi: ilk istek hata verirse zincir sessizce biter (surec degil)
        try {
            d = tabPost(t, http, *body);
        } catch (std::exception& e) {
            t.stats->err();
            std::cerr << "[" << key << "] ilk istek hatasi: " << e.what() << " — zincir sonlandi\n";
            return 0;
        }
    }
    auto items = parseItems(*d);
    long newN = t.store->add(items, key);
    t.stats->page(key);
    std::string tok = gridContToken(*d);
    long knownPages = newN ? 0 : 1;
    long pages = 1;
    while (!tok.empty()) {
        if (stopFlag) break;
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
        newN = t.store->add(items, key);
        t.stats->page(key);
        knownPages = newN ? 0 : knownPages + 1;
        if (t.knownStop && pages > t.suppressPages && knownPages >= t.knownStop) {
            std::cerr << "[" << key << "] bulusma (" << pages << " sayfa) — erken dur\n";
            break;
        }
        if (maxNew && t.store->count() >= maxNew) break;
        tok = gridContToken(*d2);
        pages++;
    }
    return pages;
}

int main(int argc, char** argv) {
    CurlInit curlInit;
    ArgParser ap("youtube_channel_videos_fast",
                 "Bir YouTube kanalinin TUM videolarini ceker (pencere ~20K hizli katman + sinirsiz sekme yuruyusu).");
    ap.addPos("channel", "kanal: @handle, URL, UC-id veya duz ad");
    ap.add("--threads", "int", "16", true, "playlist pencere zincir sayisi");
    ap.add("--tabs", "str", "videos,shorts,live", true, "yurunecek sekmeler ('none' = kapali; 'force,...' = zorla)");
    ap.add("--no-tabs", "flag", "", false, "sekme yuruyusunu kapat (sadece hizli pencere)");
    ap.add("--max", "int", "0", true, "toplam hedef video sayisi (0 = sinirsiz)");
    ap.add("--out", "str", "", false, "cikti dosyasi");
    ap.add("--format", "choice", "jsonl", true, "cikti bicimi", {"jsonl", "json", "csv", "txt"});
    ap.add("--pace", "double", "0", true, "kuresel istek/sn tavani (0 = sinirsiz)");
    ap.add("--wall-sleep", "int", "60", true, "403 duvarinda uyku sn (0 = uyuma)");
    ap.add("--window-probe", "flag", "", false, "sadece pencere sonunu olc (cekmeden)");
    ap.add("--stats", "flag", "", false, "istatistik raporu yazdir");
    ap.parse(argc, argv, VERSION);

    std::string channelArg = ap.get("channel");
    if (channelArg.empty()) ap.error("kanal ver");
    std::vector<std::string> tabs;
    if (!ap.hasFlag("no-tabs") && ap.get("tabs") != "none")
        for (auto& t : split(ap.get("tabs"), ',')) { std::string s = trim(t); if (!s.empty()) tabs.push_back(s); }
    for (auto& t : tabs)
        if (t != "videos" && t != "shorts" && t != "live" && t != "force")
            ap.error("bilinmeyen sekme: '" + t + "' (videos|shorts|live)");

    Stats stats;
    Pace pace(ap.getDbl("pace"));
    Pace* pacePtr = ap.getDbl("pace") > 0 ? &pace : nullptr;
    HttpClient http0(HOST, &stats, pacePtr, "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", 30000);
    auto [cid, titleHint] = resolveChannel(channelArg, http0);
    if (cid.empty()) {
        std::cerr << "kanal bulunamadi: '" << channelArg << "'\n";
        return 3;
    }
    auto info = channelHeader(cid, http0);
    std::string title = !info.title.empty() ? info.title : (!titleHint.empty() ? titleHint : channelArg);
    std::cerr << "kanal: " << title << "  (" << cid << ")\n";
    std::cerr << "beyan edilen: " << (!info.declaredVideos.empty() ? info.declaredVideos : std::string("?"))
              << " video, abone: " << (!info.subscribers.empty() ? info.subscribers : std::string("?")) << "\n";
    Store store(ap.get("out"), ap.get("format"), title, cid);
    std::atomic<bool> stopFlag(false);
    double totalT0 = nowSec();

    auto runWindow = [&](const std::string& plid, const std::string& key) {
        PlaylistWindowCtx w{plid, key, &store, &stats, pacePtr, ap.getInt("wall-sleep")};
        HttpClient http(HOST, &stats, pacePtr, "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", 30000);
        long long end = probeEnd(w, http);
        std::cerr << "[" << key << "] pencere sonu: " << end << " item\n";
        if (ap.hasFlag("window-probe")) return;
        long long n = std::max(1LL, ap.getInt("threads"));
        long long zone = std::max(500LL, ((end + n - 1) / n + 99) / 100 * 100);
        std::vector<std::thread> ths;
        long long off = 0;
        while (off < end) {
            long long s1 = std::min(off + zone, end);
            ths.emplace_back([&, off, s1] {
                HttpClient h(HOST, &stats, pacePtr, "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", 30000);
                try {
                    windowWalk(w, h, off, s1, stopFlag, stats);
                } catch (std::exception& e) {
                    stats.err();
                    std::cerr << "[" << w.key << "] is parcacigi sonlandi: " << e.what() << "\n";
                }
            });
            off = s1;
        }
        for (auto& t : ths) t.join();
    };

    std::vector<std::pair<std::string, std::string>> plSpecs = {
        {"UU" + cid.substr(2), "uu"}, {"UULF" + cid.substr(2), "uulf"},
        {"UUSH" + cid.substr(2), "uush"}, {"UULV" + cid.substr(2), "uulv"},
    };
    if (ap.hasFlag("window-probe")) {
        runWindow(plSpecs[0].first, plSpecs[0].second);
        auto j = Json::mkObj();
        j->set("req_done", (long long)stats.reqDone());
        j->set("errors", (long long)stats.errors);
        j->set("wall_hits", (long long)stats.wallHits);
        auto pg = Json::mkObj();
        for (auto& [k, v] : stats.pages) pg->set(k, (long long)v);
        j->set("pages", std::move(pg));
        auto hl = Json::mkArr();
        for (auto& [k, a, b] : stats.holes) { auto t = Json::mkArr(); t->push(Json::mkStr(k)); t->push(Json::mkInt(a)); t->push(Json::mkInt(b)); hl->push(std::move(t)); }
        j->set("holes", std::move(hl));
        j->set("wall", (double)((long long)((nowSec() - stats.t0) * 10)) / 10.0);
        std::cerr << j->dumps() << "\n";
        return 0;
    }
    {
        std::vector<std::thread> plThreads;
        for (auto& [plid, key] : plSpecs)
            plThreads.emplace_back([&] {
                try {
                    runWindow(plid, key);
                } catch (std::exception& e) {
                    stats.err();
                    std::cerr << "[" << key << "] pencere is parcacigi sonlandi: " << e.what() << "\n";
                }
            });
        for (auto& t : plThreads) t.join();
    }
    std::cerr << "pencere katmani bitti: " << store.count() << " tekil video, "
              << ((long long)((nowSec() - totalT0) * 10)) / 10.0 << " sn\n";

    long long declaredN = numFromTextB(info.declaredVideos);
    bool skipTabs = tabs.empty() ||
        (declaredN && store.count() >= declaredN * 98 / 100 &&
         std::find(tabs.begin(), tabs.end(), "force") == tabs.end() &&
         ap.get("tabs") == "videos,shorts,live");
    if (!tabs.empty() && skipTabs) {
        if (!tabs.empty())
            std::cerr << "pencere beyan edilenin ~%98'ini kapsadi — sekmeler atlandi (zorla: --tabs force,videos,shorts,live)\n";
    } else if (!tabs.empty() && (!ap.getInt("max") || store.count() < ap.getInt("max"))) {
        std::vector<std::pair<std::string, std::string>> tabSpecs;
        for (auto& tab : tabs) {
            if (tab == "force") continue;
            tabSpecs.emplace_back(tab, "latest");
            if (tab == "videos") tabSpecs.emplace_back(tab, "oldest");
        }
        std::unordered_map<std::string, std::string> chips;
        try {
            auto body = mkBody();
            body->set("browseId", cid);
            body->set("params", urlDecode(TAB_PARAMS("videos")));
            auto d = http0.post(PATH_BROWSE, *body, 2);
            chips = chipTokens(*d);
        } catch (...) {}
        std::vector<std::thread> tabThs;
        for (auto& [tab, root] : tabSpecs) {
            TabWalkCtx t{cid, tab, root, &store, &stats, pacePtr, ap.getInt("wall-sleep"),
                         (tab != "videos" && root == "latest") ? 0 : 4,
                         root == "latest" ? 700 : 0,
                         root == "oldest" ? chips.count("Oldest") ? chips["Oldest"] : "" : ""};
            // t DONGU YERELI: referansla yakalarsak sonraki tur uzerine yazar (dangling).
            // Python karsiligi: def run_tab(tw=tw) -> DEGERLE bagla
            tabThs.emplace_back([&, t] {
                HttpClient h(HOST, &stats, pacePtr, "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", 30000);
                // Python semantigi: zincir hatasi YALNIZ zinciri oldurur, sureci degil
                try {
                    tabWalk(t, h, stopFlag, ap.getInt("max") ? ap.getInt("max") : 0);
                } catch (std::exception& e) {
                    stats.err();
                    std::cerr << "[tab_" << t.tab << (t.root == "oldest" ? "_old" : "")
                              << "] is parcacigi sonlandi: " << e.what() << "\n";
                }
            });
        }
        for (auto& t : tabThs) t.join();
    }
    double dt = nowSec() - totalT0;
    store.write();
    store.close();
    if (ap.hasFlag("stats")) {
        std::cerr << "\n===== ISTATISTIK =====\n";
        std::cerr << "tekil video     : " << groupThousands(store.count()) << "\n";
        std::cerr << "kanal           : " << title << " (" << cid << ")\n";
        std::cerr << "beyan edilen    : " << (!info.declaredVideos.empty() ? info.declaredVideos : std::string("?")) << "\n";
        std::cerr << "sure            : " << ((long long)(dt * 10)) / 10.0 << " sn  ("
                  << (long long)(store.count() / std::max(dt, 0.001)) << " video/sn)\n";
        std::cerr << "istek           : " << groupThousands(stats.reqDone()) << "\n";
        {
            auto pg = Json::mkObj();
            for (auto& [k, v] : stats.pages) pg->set(k, (long long)v);
            std::cerr << "sayfalar        : " << pg->dumps() << "\n";
        }
        if (!stats.holes.empty()) {
            std::string hs;
            for (auto& [k, a, b] : stats.holes) { if (!hs.empty()) hs += "; "; hs += k + "[" + std::to_string(a) + "," + std::to_string(b) + ")"; }
            std::cerr << "delikler        : " << hs << "\n";
        }
        std::cerr << "hata            : " << stats.errors << "  403: " << stats.wallHits << "\n";
        if (!ap.get("out").empty())
            std::cerr << "cikti           : " << ap.get("out") << " (" << ap.get("format") << ")\n";
    }
    if (store.count() == 0) {
        std::cerr << "hic video cekilemedi\n";
        return 3;
    }
    return 0;
}
