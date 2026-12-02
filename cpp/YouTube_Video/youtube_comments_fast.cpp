// youtube_comments_fast.cpp — YouTube yorum çekici FAST v1.2.0 (C++ portu)
// Python kardasi youtube_comments_fast.py ile AYNI islev + AYNI cikti bicimi,
// GIL yok, libcURL kalici baglanti + std::thread. SPEEDMODS.md speedmod_1..5
// zincir modeli birebir: ust sayfalar dogal seri, yanit zincirleri paralel.
//
// Kullanim: ./youtube_comments_fast VIDEO... [--max N] [--threads N] [--sort newest|top|both]
//           [--author UC-id|isim] [--replies N] [--delay S] [--wall-sleep S] [--pace IST/SN]
//           [--checkpoint F] [--resume] [--out F] [--format jsonl|json|csv|txt] [--stats] [--json-meta F]
#include "common/httpx.hpp"
#include "common/util.hpp"
#include "common/args.hpp"
#include <atomic>
#include <condition_variable>
#include <csignal>
#include <deque>
#include <mutex>
#include <set>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <iostream>

using namespace jt;

static const char* VERSION = "1.2.0";
static const char* HOST = "https://www.youtube.com";
static const char* PATH_NEXT = "/youtubei/v1/next?prettyPrint=false";

struct Ctx {
    std::string clientName = "WEB";
    std::string clientVersion = "2.20260708.00.00";
    std::string hl;   // bos = yok
    std::string gl;   // bos = yok
    jt::JsonPtr toJson() const {
        auto c = Json::mkObj();
        c->set("clientName", clientName);
        c->set("clientVersion", clientVersion);
        if (!hl.empty()) c->set("hl", hl);
        if (!gl.empty()) c->set("gl", gl);
        return c;
    }
};

// ---------- sayfa cozumleme (Python entity_store/comment_from_payload/parse_page) ----------
struct ParsedPage {
    std::vector<std::pair<std::string, std::string>> items;  // (kind, key)
    std::string nextToken;                                   // bos = zincir sonu
    std::vector<std::pair<std::string, std::string>> replyJobs;  // (parent_key, token)
};

static jt::JsonPtr commentFromPayload(const Json* p, const std::string* video, const std::string* parent) {
    if (!p || !p->isObj()) return nullptr;
    const Json* props = p->get("properties");
    const Json* author = p->get("author");
    const Json* toolbar = p->get("toolbar");
    auto c = Json::mkObj();
    c->set("id", S(Jp(props ? props : (const Json*)nullptr, "commentId")));
    c->set("text", S(Jp(props, "content", "content")));
    c->set("published", S(Jp(props, "publishedTime")));
    c->set("author", S(Jp(author, "displayName")));
    c->set("author_channel_id", S(Jp(author, "channelId")));
    c->set("author_avatar", S(Jp(author, "avatarThumbnailUrl")));
    c->set("verified", Jp(author, "isVerified") ? (Jp(author, "isVerified")->truthy()) : false);
    c->set("is_creator", Jp(author, "isCreator") ? (Jp(author, "isCreator")->truthy()) : false);
    std::string likes = S(Jp(toolbar, "likeCountNotliked"));
    if (likes.empty()) likes = S(Jp(toolbar, "likeCountLiked"));
    if (likes.empty()) likes = "0";
    likes = trim(likes);
    if (likes.empty()) likes = "0";
    c->set("likes", likes);
    if (toolbar && toolbar->get("replyCount")) c->set("replies", Json::mkStr(toolbar->get("replyCount")->asStr()));
    else c->set("replies", Json::mkNull());
    if (video) c->set("video", *video);
    if (parent) c->set("parent", *parent);
    return c;
}

static void parsePage(const Json& d, ParsedPage& out) {
    const Json* eps = d.get("onResponseReceivedEndpoints");
    if (!eps || !eps->isArr()) return;
    for (auto& epV : eps->arr) {
        const Json* ep = epV.get();
        for (const char* cmdName : {"reloadContinuationItemsCommand", "appendContinuationItemsCommand", "appendContinuationItemsAction"}) {
            const Json* cmd = ep->get(cmdName);
            if (!cmd) continue;
            const Json* cis = cmd->get("continuationItems");
            if (!cis || !cis->isArr()) continue;
            for (auto& itV : cis->arr) {
                const Json* it = itV.get();
                if (const Json* tr = it->get("commentThreadRenderer")) {
                    const Json* vm = Jp(tr, "commentViewModel", "commentViewModel");
                    std::string key = S(Jp(vm, "commentKey"));
                    if (key.empty()) key = S(Jp(vm, "sharedKey"));
                    out.items.emplace_back("key", key);
                    const Json* rep = Jp(tr, "replies", "commentRepliesRenderer");
                    if (rep && rep->get("contents") && rep->get("contents")->isArr()) {
                        for (auto& citV : rep->get("contents")->arr) {
                            const Json* tok = Jp(citV.get(), "continuationItemRenderer", "continuationEndpoint", "continuationCommand", "token");
                            if (tok && tok->isStr() && !key.empty())
                                out.replyJobs.emplace_back(key, tok->s);
                        }
                    }
                } else if (const Json* vm = it->get("commentViewModel")) {
                    std::string key = S(Jp(vm, "commentKey"));
                    if (key.empty()) key = S(Jp(vm, "sharedKey"));
                    out.items.emplace_back("key", key);
                } else if (const Json* cir = it->get("continuationItemRenderer")) {
                    const Json* tok = Jp(cir, "continuationEndpoint", "continuationCommand", "token");
                    if (!tok || !tok->isStr())  // "Show more replies" dugmesi icinde tasinir
                        tok = Jp(cir, "button", "buttonRenderer", "command", "continuationCommand", "token");
                    if (tok && tok->isStr()) out.nextToken = tok->s;
                }
            }
        }
    }
}

// ---------- durum dosyasi (video -> sort -> {token,count}) ----------
struct SortState { std::string token; long long count = 0; };
struct VideoState { std::unordered_map<std::string, SortState> sorts; };
struct RunState { std::unordered_map<std::string, VideoState> videos; };

static void stateToJson(const RunState& st, Json& out) {
    for (auto& [vid, vs] : st.videos) {
        auto vo = Json::mkObj();
        for (auto& [sort, ss] : vs.sorts) {
            auto so = Json::mkObj();
            so->set("token", ss.token);
            so->set("count", ss.count);
            vo->set(sort, std::move(so));
        }
        out.set(vid, std::move(vo));
    }
}
static void stateFromJson(const Json* j, RunState& st) {
    if (!j || !j->isObj()) return;
    for (auto& [vid, vo] : j->obj) {
        if (!vo->isObj()) continue;
        VideoState& vs = st.videos[vid];
        for (auto& [sort, so] : vo->obj) {
            if (!so->isObj()) continue;
            SortState ss;
            ss.token = S(so->get("token"));
            ss.count = so->get("count") ? so->get("count")->asInt() : 0;
            vs.sorts[sort] = ss;
        }
    }
}

// ---------- global istatistik ----------
struct Stats : jt::HttpStats {
    std::mutex m;
    double t0 = nowSec();
    long total = 0, toplevel = 0, replies = 0, pages = 0, emptyPages = 0;
};

// ---------- cikti deposu: kuyruk + yazici thread ----------
struct ReplyJob { std::string video, parentKey, token; jt::JsonPtr parentComment; };

struct Store {
    // bloklayan kuyruk
    std::mutex qm;
    std::condition_variable qcv;
    std::deque<jt::JsonPtr> q;
    size_t qMax = 20000;
    std::mutex knownM;
    std::unordered_set<std::string> known;
    std::string outPath, fmt, ckpt, statePath;
    RunState state;
    std::mutex stateM;
    Stats* stats;
    std::atomic<bool> stop{false};
    std::atomic<bool> chainsDone{false};
    std::atomic<bool> allStop{false};
    bool wantVideo = false;
    std::string author;   // UC-id (tam) veya isim parcasi

    FILE* fh = nullptr;
    FILE* ckptFh = nullptr;
    bool jsonOut = false;   // --format json: dizi yaz
    long nWritten = 0;

    Store(const std::string& outPath_, const std::string& fmt_, const std::string& ckpt_,
          Stats* st, bool wantVideo_, const std::string& author_)
        : outPath(outPath_), fmt(fmt_), ckpt(ckpt_), stats(st),
          wantVideo(wantVideo_), author(author_) {
        if (!ckpt.empty()) statePath = ckpt + ".state";
    }

    void emit(std::vector<jt::JsonPtr>& comments) {
        for (auto& c : comments) {
            if (!author.empty()) {
                const Json* cid = c->get("author_channel_id");
                const Json* name = c->get("author");
                if (startsWith(author, "UC")) {
                    if (!cid || cid->asStr() != author) continue;
                } else {
                    std::string nm = toLower(name ? name->asStr() : "");
                    if (nm.find(toLower(author)) == std::string::npos) continue;
                }
            }
            const Json* id = c->get("id");
            if (!id || id->asStr().empty()) continue;
            {
                std::lock_guard<std::mutex> g(knownM);
                if (known.count(id->asStr())) continue;
                known.insert(id->asStr());
            }
            bool isReply = c->get("parent") != nullptr;
            {
                std::unique_lock<std::mutex> g(qm);
                qcv.wait(g, [&] { return q.size() < qMax || stop.load(); });
                if (stop) return;
                q.push_back(std::move(c));
            }
            qcv.notify_one();
            {
                std::lock_guard<std::mutex> g(stats->m);
                stats->total++;
                if (isReply) stats->replies++;
                else stats->toplevel++;
            }
        }
    }

    void saveStateToken(const std::string& video, const std::string& sortkey,
                        const std::string& token, long long count) {
        std::lock_guard<std::mutex> g(stateM);
        auto& ss = state.videos[video].sorts[sortkey];
        ss.token = token;
        ss.count = count;
        if (statePath.empty()) return;
        auto root = Json::mkObj();
        stateToJson(state, *root);
        writeFile(statePath + ".tmp", root->dumps());
        std::rename((statePath + ".tmp").c_str(), statePath.c_str());
    }

    void writer() {
        bool ckptSameOut = !ckpt.empty() && ckpt == outPath && fmt == "jsonl";
        if (!ckpt.empty() && !ckptSameOut) ckptFh = fopen(ckpt.c_str(), "a");
        bool append = fmt == "jsonl" && !ckpt.empty() && ckpt == outPath;
        if (!outPath.empty()) {
            if (fmt == "csv") {
                fh = fopen(outPath.c_str(), append ? "a" : "w");
                std::string hdr =
                    "id,text,published,author,author_channel_id,likes,replies,verified,is_creator";
                if (wantVideo) hdr += ",video";
                hdr += ",parent\r\n";
                if (!append) fwrite(hdr.data(), 1, hdr.size(), fh);
            } else if (fmt == "json") {
                fh = fopen(outPath.c_str(), "w");
                fwrite("[", 1, 1, fh);
                jsonOut = true;
            } else {
                fh = fopen(outPath.c_str(), append ? "a" : "w");
            }
        }
        long n = 0;
        while (true) {
            jt::JsonPtr c;
            {
                std::unique_lock<std::mutex> g(qm);
                qcv.wait_for(g, std::chrono::milliseconds(500), [&] { return !q.empty(); });
                if (q.empty()) { if (stop) break; continue; }
                c = std::move(q.front());
                q.pop_front();
                qcv.notify_all();
            }
            if (!c) break;
            std::string line = c->dumps();
            if (ckptFh) { fwrite(line.data(), 1, line.size(), ckptFh); fputc('\n', ckptFh); }
            if (fh && fh != ckptFh) {
                if (fmt == "csv") {
                    std::string row;
                    auto field = [&](const char* k) {
                        const Json* v = c->get(k);
                        if (v && v->isStr()) row += csvField(v->s);
                        else if (v && v->isBool()) row += v->b ? "1" : "";
                        else if (v) row += v->asStr();
                    };
                    field("id"); row += ",";
                    field("text"); row += ",";
                    field("published"); row += ",";
                    field("author"); row += ",";
                    field("author_channel_id"); row += ",";
                    // likes: bos ise "0"
                    { const Json* v = c->get("likes"); row += csvField(v ? v->asStrDef("0") : "0"); row += ","; }
                    field("replies"); row += ",";
                    { const Json* v = c->get("verified"); row += (v && v->truthy()) ? "1" : ""; row += ","; }
                    { const Json* v = c->get("is_creator"); row += (v && v->truthy()) ? "1" : ""; row += ","; }
                    if (wantVideo) { field("video"); row += ","; }
                    field("parent");
                    row += "\r\n";
                    fwrite(row.data(), 1, row.size(), fh);
                } else if (fmt == "json") {
                    std::string sep = n ? ",\n" : "\n";
                    fwrite(sep.data(), 1, sep.size(), fh);
                    fwrite(line.data(), 1, line.size(), fh);
                } else if (fmt == "jsonl") {
                    fwrite(line.data(), 1, line.size(), fh);
                    fputc('\n', fh);
                } else {  // txt
                    std::string who = c->get("author") ? c->get("author")->asStrDef("?") : "?";
                    std::string text = c->get("text") ? c->get("text")->asStr() : "";
                    std::string row = who + ": " + text + "\n";
                    fwrite(row.data(), 1, row.size(), fh);
                }
            }
            n++;
            if (n % 2000 == 0) { if (fh) fflush(fh); if (ckptFh) fflush(ckptFh); }
        }
        if (fh) {
            if (jsonOut) fwrite("\n]\n", 1, 4, fh);
            fflush(fh);
            fclose(fh);
            fh = nullptr;
        }
        if (ckptFh) { fflush(ckptFh); fclose(ckptFh); ckptFh = nullptr; }
    }
};

// ---------- siralama token'i (engagement panel) ----------
struct SortTokenResult { std::string token; long long total = -1; std::string countText; bool ok = false; };

static SortTokenResult getSortToken(HttpClient& cli, const std::string& videoId,
                                    const std::string& sort, const Ctx& ctx) {
    SortTokenResult res;
    auto body = Json::mkObj();
    auto c = Json::mkObj();
    c->set("client", ctx.toJson());
    body->set("context", std::move(c));
    body->set("videoId", videoId);
    auto d = cli.post(PATH_NEXT, *body);
    const Json* panel = nullptr;
    const Json* eps = d->get("engagementPanels");
    if (eps && eps->isArr()) {
        for (auto& pV : eps->arr) {
            const Json* p = pV.get();
            const Json* r = p->get("engagementPanelSectionListRenderer");
            if (!r) continue;
            if (Jp(r, "header", "engagementPanelTitleHeaderRenderer", "menu", "sortFilterSubMenuRenderer", "subMenuItems")) {
                panel = r;
                break;
            }
        }
    }
    if (!panel) return res;
    const Json* runs = Jp(panel, "header", "engagementPanelTitleHeaderRenderer", "contextualInfo", "runs");
    std::string countText = runs && runs->isArr() && runs->arr.size() ? runs->arr[0]->get("text")->asStr() : "";
    long long total = -1;
    if (!countText.empty()) { long long v; if (numFromText(countText, v)) total = v; }
    bool wantNewest = (sort != "top");
    const Json* menu = Jp(panel, "header", "engagementPanelTitleHeaderRenderer", "menu", "sortFilterSubMenuRenderer", "subMenuItems");
    const Json* chosen = nullptr;
    if (menu && menu->isArr()) {
        for (size_t i = 0; i < menu->arr.size(); i++) {
            const Json* it = menu->arr[i].get();
            std::string t = toLower(it->get("title") ? it->get("title")->asStr() : "");
            bool match;
            if (wantNewest) match = contains(t, "newest") || contains(t, "son") || contains(t, "yeni") ||
                                       contains(t, "son yorumlar") || contains(t, "en yeni");
            else match = contains(t, "top") || contains(t, "en popüler") || contains(t, "en populer") ||
                             contains(t, "popüler") || contains(t, "populer") || contains(t, "best") || contains(t, "en iyi");
            if (match || (!wantNewest && i == 0) || (wantNewest && i == 1)) { chosen = it; break; }
        }
        if (!chosen) chosen = menu->arr[0].get();
    }
    if (!chosen) return res;
    const Json* tok = Jp(chosen, "serviceEndpoint", "continuationCommand", "token");
    if (!tok || !tok->isStr()) return res;
    res.token = tok->s;
    res.total = total;
    res.countText = countText;
    res.ok = true;
    return res;
}

// ---------- ust yorum zincir iscisi ----------
struct ChainWorkerCfg {
    long long max = 100000;
    long long replies = 0;
    double delay = 0.0;
    int retries = 3;
    double wallSleep = 0.0;
    int wallTries = 3;
};

static void chainRun(const std::string& video, const std::string& sort, Store& store,
                     Stats& stats, const ChainWorkerCfg& cfg, const Ctx& ctx,
                     std::mutex& replyQM, std::deque<ReplyJob>& replyQ, Pace* pace,
                     std::atomic<bool>& running) {
    // running bayragi olusturulurken TRUE yapilir; burada sadece sona erdilir
    std::string name = "chain:" + video.substr(0, 6) + ":" + sort;
    std::string deadErr;
    HttpClient cli(HOST, &stats, pace);
    try {
        std::string token;
        long long pulled = 0;
        {
            std::lock_guard<std::mutex> g(store.stateM);
            auto it = store.state.videos.find(video);
            if (it != store.state.videos.end()) {
                auto sit = it->second.sorts.find(sort);
                if (sit != it->second.sorts.end()) { token = sit->second.token; pulled = sit->second.count; }
            }
        }
        if (token.empty()) {
            auto st = getSortToken(cli, video, sort, ctx);
            if (!st.ok) {
                std::cerr << "[" << name << "] yorum paneli yok (kapal?)\n";
                return;
            }
            token = st.token;
        }
        long long empty = 0;
        int wallN = 0;
        while (!token.empty() && !store.stop) {
            {
                std::lock_guard<std::mutex> g(stats.m);
                if (stats.total >= cfg.max) break;
            }
            jt::JsonPtr d;
            try {
                auto body = Json::mkObj();
                auto c = Json::mkObj();
                c->set("client", ctx.toJson());
                body->set("context", std::move(c));
                body->set("continuation", token);
                d = cli.post(PATH_NEXT, *body, cfg.retries);
            } catch (std::exception& e) {
                if (pulled == 0) {
                    auto st2 = getSortToken(cli, video, sort, ctx);
                    if (!st2.ok) return;
                    token = st2.token;
                    continue;
                }
                if (cfg.wallSleep > 0 && wallN < cfg.wallTries) {
                    wallN++;
                    { std::lock_guard<std::mutex> g(stats.m); stats.wall_sleeps++; }
                    std::cerr << "[" << name << "] 403 duvar (" << e.what() << ") — "
                              << (long long)cfg.wallSleep << " sn uyu (" << wallN << "/" << cfg.wallTries
                              << "), ayni token'la devam\n";
                    sleepSec(cfg.wallSleep);
                    continue;
                }
                throw;
            }
            ParsedPage page;
            parsePage(*d, page);
            if (page.items.empty() && page.nextToken.empty()) {
                empty++;
                if (empty >= 8) {
                    std::cerr << "[" << name << "] " << empty << " bos sayfa — birakiliyor\n";
                    break;
                }
                sleepSec(std::min(2.0 * empty, 10.0));
                continue;
            }
            empty = 0;
            // entity store + yorum kurma
            std::unordered_map<std::string, const Json*> estore;
            if (const Json* muts = Jp(d.get(), "frameworkUpdates", "entityBatchUpdate", "mutations")) {
                for (auto& mv : muts->arr) {
                    const Json* p = Jp(mv.get(), "payload", "commentEntityPayload");
                    const Json* k = p ? p->get("key") : nullptr;
                    if (p && k && k->isStr()) estore[k->s] = p;
                }
            }
            std::vector<jt::JsonPtr> comments;
            for (auto& [kind, key] : page.items) {
                auto it = estore.find(key);
                if (it != estore.end()) {
                    auto c = commentFromPayload(it->second, &video, nullptr);
                    if (c) comments.push_back(std::move(c));
                }
            }
            store.emit(comments);
            if (cfg.replies > 0 && !page.replyJobs.empty()) {
                for (auto& [parentKey, tok] : page.replyJobs) {
                    if (store.stop) break;
                    auto it = estore.find(parentKey);
                    jt::JsonPtr parentC = it != estore.end()
                        ? commentFromPayload(it->second, &video, nullptr) : nullptr;
                    {
                        std::lock_guard<std::mutex> g(replyQM);
                        replyQ.push_back(ReplyJob{video, parentKey, tok, std::move(parentC)});
                    }
                }
            }
            pulled += (long long)page.items.size();
            {
                std::lock_guard<std::mutex> g(stats.m);
                stats.pages++;
                if (page.items.empty() && !page.nextToken.empty()) stats.emptyPages++;
            }
            token = page.nextToken;
            {
                std::lock_guard<std::mutex> g(stats.m);
                if (stats.pages % 4 == 0) store.saveStateToken(video, sort, token, pulled);
            }
            if (cfg.delay > 0) sleepSec(cfg.delay);
        }
        store.saveStateToken(video, sort, token, pulled);
    } catch (std::exception& e) {
        deadErr = e.what();
        std::cerr << "[" << name << "] zincir durdu: " << e.what() << "\n";
    }
    running = false;
}

// ---------- yanit iscisi ----------
static void replyRun(Store& store, Stats& stats, const ChainWorkerCfg& cfg, const Ctx& ctx,
                     std::mutex& replyQM, std::deque<ReplyJob>& replyQ, Pace* pace,
                     std::atomic<bool>& chainsDone, const std::string& name,
                     std::atomic<bool>& running) {
    // running bayragi olusturulurken TRUE yapilir; burada sadece sona erdilir
    HttpClient cli(HOST, &stats, pace);
    while (!store.stop && !store.allStop) {
        ReplyJob job;
        {
            std::unique_lock<std::mutex> g(replyQM);
            if (replyQ.empty()) {
                if (chainsDone) break;
                g.unlock();
                sleepSec(0.05);
                continue;
            }
            job = std::move(replyQ.front());
            replyQ.pop_front();
        }
        std::string tok = std::move(job.token);
        long long got = 0, empty = 0;
        while (!tok.empty() && got < cfg.replies && !store.stop) {
            {
                std::lock_guard<std::mutex> g(stats.m);
                if (stats.total >= cfg.max) { store.stop = true; break; }
            }
            jt::JsonPtr d;
            try {
                auto body = Json::mkObj();
                auto c = Json::mkObj();
                c->set("client", ctx.toJson());
                body->set("context", std::move(c));
                body->set("continuation", tok);
                d = cli.post(PATH_NEXT, *body, cfg.retries);
            } catch (std::exception&) { break; }
            ParsedPage page;
            parsePage(*d, page);
            if (page.items.empty()) {
                empty++;
                if (empty >= 2) break;
                sleepSec(1.0);
                continue;
            }
            empty = 0;
            std::unordered_map<std::string, const Json*> estore;
            if (const Json* muts = Jp(d.get(), "frameworkUpdates", "entityBatchUpdate", "mutations")) {
                for (auto& mv : muts->arr) {
                    const Json* p = Jp(mv.get(), "payload", "commentEntityPayload");
                    const Json* k = p ? p->get("key") : nullptr;
                    if (p && k && k->isStr()) estore[k->s] = p;
                }
            }
            std::vector<jt::JsonPtr> comments;
            std::string parent;
            if (job.parentComment && job.parentComment->get("id")) parent = job.parentComment->get("id")->asStr();
            if (parent.empty()) parent = job.parentKey;
            for (auto& [kind, key] : page.items) {
                auto it = estore.find(key);
                if (it != estore.end()) {
                    auto c = commentFromPayload(it->second, &job.video, &parent);
                    if (c) comments.push_back(std::move(c));
                }
            }
            store.emit(comments);
            got += (long long)comments.size();
            tok = page.nextToken;
        }
    }
    running = false;
}

// ---------- video ID ayristirma ----------
static std::string extractVideoId(const std::string& s) {
    // (?:v=|youtu\.be/|shorts/)([A-Za-z0-9_-]{11})
    static const char* marks[] = {"v=", "youtu.be/", "shorts/"};
    for (const char* mk : marks) {
        size_t p = s.find(mk);
        while (p != std::string::npos) {
            size_t start = p + std::strlen(mk);
            if (start + 11 <= s.size()) {
                std::string cand = s.substr(start, 11);
                bool ok = true;
                for (char ch : cand)
                    if (!(isalnum((unsigned char)ch) || ch == '_' || ch == '-')) { ok = false; break; }
                if (ok) return cand;
            }
            p = s.find(mk, p + 1);
        }
    }
    std::string t = trim(s);
    if (t.size() == 11) {
        bool ok = true;
        for (char ch : t)
            if (!(isalnum((unsigned char)ch) || ch == '_' || ch == '-')) { ok = false; break; }
        if (ok) return t;
    }
    return "";
}

int main(int argc, char** argv) {
    CurlInit curlInit;
    ArgParser ap("youtube_comments_fast",
                 "YouTube yorum cekici FAST (keep-alive + cok thread): ayni cikti, 5-20 kat hiz.");
    ap.addPos("videos", "video URL'leri veya 11 karakterli ID'ler (birden cok = paralel zincirler)", true);
    ap.add("--max", "int", "100000", true, "toplam hedef yorum sayisi");
    ap.add("--threads", "int", "8", true, "toplam is parcacigi sayisi");
    ap.add("--sort", "str", "newest", true, "newest (varsayilan) | top | both");
    ap.add("--author", "str", "", false, "yaliz bu yazarin yorumlari: UC... kanal id veya isim parcasi");
    ap.add("--replies", "int", "0", true, "her ust yorumun en fazla N yanitini da cek");
    ap.add("--delay", "double", "0.0", true, "istekler arasi bekleme saniyesi");
    ap.add("--retries", "int", "3", true, "429/hata yeniden deneme");
    ap.add("--wall-sleep", "double", "0.0", true, "kalici 403 durumunda SN sn uyu ve ayni token'la devam", {}, false, "SANIYE");
    ap.add("--wall-tries", "int", "3", true, "zincir basina en fazla duvar uyku sayisi");
    ap.add("--pace", "double", "0.0", true, "kuresel istek/sn tavani (0 = sinirsiz)", {}, false, "IST/SN");
    ap.add("--lang", "str", "", false, "arayuz dili (orn. tr)");
    ap.add("--checkpoint", "str", "", false, "yorumlari bu JSONL dosyasina akti + durum kaydet");
    ap.add("--resume", "flag", "", false, "--checkpoint'teki cekime devam et (token'dan surer)");
    ap.add("--out", "str", "", false, "cikis dosyasi (yoksa yalniz --checkpoint'a yazilir)");
    ap.add("--format", "choice", "jsonl", true, "cikis bicimi", {"jsonl", "json", "csv", "txt"});
    ap.add("--stats", "flag", "", false, "istatistikleri yazdir");
    ap.add("--json-meta", "str", "", false, "meta + istatistikleri bu JSON dosyasina yaz");
    ap.parse(argc, argv, VERSION);

    std::vector<std::string> videos;
    for (auto& v : ap.getList("videos")) {
        std::string id = extractVideoId(v);
        if (id.empty()) ap.error("video okunamadi: " + v);
        videos.push_back(id);
    }
    // tekillestir + en fazla 32
    {
        std::vector<std::string> uniq;
        std::set<std::string> seen;
        for (auto& v : videos) if (seen.insert(v).second) uniq.push_back(v);
        videos = uniq;
        if (videos.size() > 32) videos.resize(32);
    }
    Ctx ctx;
    if (ap.has("lang")) { ctx.hl = ap.get("lang"); ctx.gl = "US"; }

    std::string ckpt = ap.get("checkpoint");
    if (ckpt.empty() && ap.has("out") && ap.get("format") == "jsonl") ckpt = ap.get("out");
    if (ckpt.empty() && !ap.has("out"))
        std::cerr << "UYARI: --checkpoint veya --out verilmedi; veri hicbir yere yazilmayacak (yalnizca hiz testi).\n";

    Stats stats;
    Store store(ap.get("out"), ap.get("format"), ckpt, &stats, videos.size() > 1, ap.get("author"));
    // resume: bilinen ID'ler + durum
    if (ap.hasFlag("resume") && !ckpt.empty()) {
        try {
            std::string data = readFile(ckpt);
            size_t pos = 0;
            while (pos < data.size()) {
                size_t nl = data.find('\n', pos);
                if (nl == std::string::npos) nl = data.size();
                std::string line = trim(data.substr(pos, nl - pos));
                pos = nl + 1;
                if (line.empty()) continue;
                try {
                    auto c = Json::parse(line);
                    const Json* id = c->get("id");
                    if (id && !id->asStr().empty()) store.known.insert(id->asStr());
                } catch (...) {}
            }
        } catch (...) {}
        try {
            auto st = Json::parse(readFile(ckpt + ".state"));
            stateFromJson(st.get(), store.state);
        } catch (...) { store.state = RunState{}; }
    } else {
        store.state = RunState{};
    }

    std::string sortArg = ap.get("sort");
    if (sortArg != "newest" && sortArg != "top" && sortArg != "both")
        ap.error("--sort: newest | top | both");
    std::vector<std::string> sorts = (sortArg == "both") ? std::vector<std::string>{"newest", "top"}
                                                         : std::vector<std::string>{sortArg};
    Pace pace(ap.getDbl("pace"));
    Pace* pacePtr = ap.getDbl("pace") > 0 ? &pace : nullptr;

    std::mutex replyQM;
    std::deque<ReplyJob> replyQ;
    ChainWorkerCfg cfg;
    cfg.max = ap.getInt("max");
    cfg.replies = ap.getInt("replies");
    cfg.delay = ap.getDbl("delay");
    cfg.retries = (int)ap.getInt("retries");
    cfg.wallSleep = ap.getDbl("wall-sleep");
    cfg.wallTries = (int)ap.getInt("wall-tries");

    size_t nchains = videos.size() * sorts.size();
    size_t nreply = 0;
    if (cfg.replies > 0) {
        long long n = (long long)ap.getInt("threads") - (long long)nchains;
        nreply = n > 0 ? (size_t)n : 1;
        if (nreply > 32) nreply = 32;
    }

    double t0 = nowSec();
    std::thread wt([&] {
        try {
            store.writer();
        } catch (std::exception& e) {
            std::cerr << "[writer] is parcacigi sonlandi: " << e.what() << "\n";
        }
    });
    std::vector<std::thread> chainThreads;
    std::vector<std::atomic<bool>*> chainAlive;
    std::vector<std::unique_ptr<std::atomic<bool>>> aliveFlags;
    for (auto& v : videos)
        for (auto& s : sorts) {
            aliveFlags.push_back(std::make_unique<std::atomic<bool>>(true));
            std::atomic<bool>* flag = aliveFlags.back().get();
            chainAlive.push_back(flag);
            chainThreads.emplace_back([&, v, s, flag] {
                // v/s döngü kopyaları DEĞERLE bağlanır (Python: varsayılan argüman deseni)
                try {
                    chainRun(v, s, store, stats, cfg, ctx, replyQM, replyQ, pacePtr, *flag);
                } catch (std::exception& e) {
                    std::cerr << "[zincir] is parcacigi sonlandi: " << e.what() << "\n";
                }
            });
        }
    std::vector<std::thread> replyThreads;
    std::vector<std::unique_ptr<std::atomic<bool>>> replyAlive;
    for (size_t i = 0; i < nreply; i++) {
        replyAlive.push_back(std::make_unique<std::atomic<bool>>(true));
        std::atomic<bool>* flag = replyAlive.back().get();
        replyThreads.emplace_back([&, flag, name = std::string("reply"), i] {
            try {
                replyRun(store, stats, cfg, ctx, replyQM, replyQ, pacePtr, store.chainsDone, name, *flag);
            } catch (std::exception& e) {
                std::cerr << "[yanit] is parcacigi sonlandi: " << e.what() << "\n";
            }
        });
    }

    while (true) {
        {
            std::lock_guard<std::mutex> g(stats.m);
            if (stats.total >= cfg.max) { store.stop = true; break; }
        }
        bool chainsRunning = false;
        for (auto* f : chainAlive) if (f->load()) { chainsRunning = true; break; }
        if (!chainsRunning) {
            store.chainsDone = true;
            if (cfg.replies == 0) break;
            bool qEmpty;
            { std::lock_guard<std::mutex> g(replyQM); qEmpty = replyQ.empty(); }
            bool repliesRunning = false;
            for (auto& f : replyAlive) if (f->load()) { repliesRunning = true; break; }
            if (qEmpty && !repliesRunning) break;
        }
        sleepSec(0.25);
    }
    // Python join(timeout=2) esdegeri: stop sonrasi en fazla 2 sn bekle, sonra katilsam
    // guvenle join et (zincirler store.stop'u gorup cikar)
    double joinDeadline = nowSec() + 2.0;
    auto allFlagsDown = [&] {
        for (auto* f : chainAlive) if (f->load()) return false;
        return true;
    };
    while (!allFlagsDown() && nowSec() < joinDeadline) sleepSec(0.05);
    store.stop = true;
    for (auto& t : chainThreads) if (t.joinable()) t.join();
    if (cfg.replies > 0) {
        store.chainsDone = true;
        double deadline = nowSec() + 30.0;
        while (nowSec() < deadline) {
            std::lock_guard<std::mutex> g(replyQM);
            if (replyQ.empty()) break;
        }
        store.allStop = true;
        double rd = nowSec() + 2.0;
        bool replyFlagsDown = false;
        while (nowSec() < rd) {
            replyFlagsDown = true;
            for (auto& f : replyAlive) if (f->load()) { replyFlagsDown = false; break; }
            if (replyFlagsDown) break;
            sleepSec(0.05);
        }
        for (auto& t : replyThreads) if (t.joinable()) t.join();
    }
    store.stop = true;
    // yaziciyi durdur: kalan ogelei de yazsin diye None nobetcisi (Python store.q.put(None))
    {
        std::lock_guard<std::mutex> g(store.qm);
        store.q.push_back(nullptr);
    }
    store.qcv.notify_all();
    if (wt.joinable()) wt.join();

    double elapsed = nowSec() - t0;
    {
        std::lock_guard<std::mutex> g(stats.m);
        long long uniqIds = (long long)store.known.size();
        auto meta = Json::mkObj();
        meta->set("tool", "youtube_comments_fast.py");
        meta->set("version", VERSION);
        auto vids = Json::mkArr();
        for (auto& v : videos) vids->push(Json::mkStr(v));
        meta->set("videos", std::move(vids));
        meta->set("threads", (long long)(nchains + nreply));
        meta->set("chains", (long long)nchains);
        meta->set("reply_workers", (long long)nreply);
        meta->set("max", cfg.max);
        meta->set("sort", sortArg);
        meta->set("replies", cfg.replies);
        auto st = Json::mkObj();
        st->set("total", (long long)stats.total);
        st->set("toplevel", (long long)stats.toplevel);
        st->set("replies_fetched", (long long)stats.replies);
        st->set("pages", (long long)stats.pages);
        st->set("empty_pages", (long long)stats.emptyPages);
        if (stats.latN) st->set("avg_latency", (double)((long long)(stats.latAvg() * 10000)) / 10000.0);
        else st->set("avg_latency", Json::mkNull());
        st->set("requests", (long long)stats.latN);
        st->set("errors", (long long)stats.errors);
        st->set("throttled", (long long)stats.throttled);
        st->set("reconnects", (long long)stats.reconnects);
        st->set("wall_sleeps", (long long)stats.wall_sleeps);
        st->set("pace", ap.getDbl("pace"));
        st->set("wall_sleep", ap.getDbl("wall-sleep"));
        st->set("elapsed", (double)((long long)(elapsed * 100)) / 100.0);
        st->set("comments_per_sec", (double)((long long)(stats.total / std::max(elapsed, 0.001) * 10)) / 10.0);
        st->set("unique_ids", uniqIds);
        st->set("dead_chains", Json::mkArr());
        meta->set("stats", std::move(st));
        if (ap.has("json-meta")) writeFile(ap.get("json-meta"), Json::dumpsPretty(*meta, 1));
        if (ap.hasFlag("stats")) {
            std::cerr << "\n== FAST ISTATISTIK ==\n";
            std::cerr << "yorum        : " << groupThousands(stats.total) << " (ust " << groupThousands(stats.toplevel)
                      << " + yanit " << groupThousands(stats.replies) << ")  hedef " << groupThousands(cfg.max) << "\n";
            std::cerr << "istek        : " << groupThousands(stats.latN) << " sayfa | ort. gecikme "
                      << (stats.latN ? std::to_string(stats.latAvg()).substr(0, 6) : "None") << " sn/istek\n";
            std::cerr << "sure         : " << ((long long)(elapsed * 100)) / 100.0 << " sn  ("
                      << (long long)(stats.total / std::max(elapsed, 0.001)) << " yorum/sn)\n";
            std::cerr << "hata/429     : " << stats.errors << " hata, " << stats.throttled
                      << " throttle, " << stats.reconnects << " yeniden baglanti, " << stats.emptyPages << " bos sayfa\n";
            if (stats.wall_sleeps)
                std::cerr << "duvar uykusu : " << stats.wall_sleeps << " (403 soguma atlatildi)\n";
            std::cerr << "benzersiz ID : " << groupThousands(uniqIds) << " | olu zincir: yok\n";
        }
        if (stats.total == 0) return 3;
    }
    return 0;
}
