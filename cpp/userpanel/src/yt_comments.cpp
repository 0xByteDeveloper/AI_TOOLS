// yt_comments.cpp — YORUM İŞİ: youtube_comments_fast.cpp çekirdeğinin panel portu.
// newest/top/both zincirleri, yanıt işçileri, --author filtresi, hız tavanı,
// duraklat/durdur, canlı akış, .state kontrol noktasından devam.
#include "panel_core.hpp"

#include <deque>
#include <set>

namespace ytp {
namespace {

using namespace jt;

static const char* HOST = "https://www.youtube.com";
static const char* PATH_NEXT = "/youtubei/v1/next?prettyPrint=false";

struct Ctx {
    std::string hl, gl;
    jt::JsonPtr toJson() const {
        auto c = Json::mkObj();
        c->set("clientName", "WEB");
        c->set("clientVersion", "2.20260708.00.00");
        if (!hl.empty()) c->set("hl", hl);
        if (!gl.empty()) c->set("gl", gl);
        return c;
    }
};

struct ParsedPage {
    std::vector<std::pair<std::string, std::string>> items;
    std::string nextToken;
    // (üst yorum anahtarı, yanıt continuation token'ı) — yanıtları
    // hem toplu çekmek hem İSTEĞE BAĞLI (💬 tıklanınca) çekmek için saklanır
    std::vector<std::pair<std::string, std::string>> replyJobs;
};

// sayfanın yanıt token'larını anahtar → token eşlemine dök
std::unordered_map<std::string, std::string> replyTokenMap(const ParsedPage& page) {
    std::unordered_map<std::string, std::string> out;
    for (auto& [k, t] : page.replyJobs)
        if (!k.empty() && !t.empty() && !out.count(k)) out[k] = t;
    return out;
}

jt::JsonPtr commentFromPayload(const Json* p, const std::string* video, const std::string* parent) {
    if (!p || !p->isObj()) return nullptr;
    const Json* props = p->get("properties");
    const Json* author = p->get("author");
    const Json* toolbar = p->get("toolbar");
    auto c = Json::mkObj();
    c->set("id", S(Jp(props, "commentId")));
    c->set("text", S(Jp(props, "content", "content")));
    c->set("published", S(Jp(props, "publishedTime")));
    c->set("author", S(Jp(author, "displayName")));
    c->set("author_channel_id", S(Jp(author, "channelId")));
    c->set("author_avatar", S(Jp(author, "avatarThumbnailUrl")));
    c->set("verified", Jp(author, "isVerified") ? Jp(author, "isVerified")->truthy() : false);
    c->set("is_creator", Jp(author, "isCreator") ? Jp(author, "isCreator")->truthy() : false);
    std::string likes = S(Jp(toolbar, "likeCountNotliked"));
    if (likes.empty()) likes = S(Jp(toolbar, "likeCountLiked"));
    likes = trim(likes);
    if (likes.empty()) likes = "0";
    c->set("likes", likes);
    if (toolbar && toolbar->get("replyCount")) c->set("replies", Json::mkStr(toolbar->get("replyCount")->asStr()));
    else c->set("replies", Json::mkNull());
    if (video) c->set("video", *video);
    if (parent) c->set("parent", *parent);
    return c;
}

void parsePage(const Json& d, ParsedPage& out) {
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
                    if (!tok || !tok->isStr())
                        tok = Jp(cir, "button", "buttonRenderer", "command", "continuationCommand", "token");
                    if (tok && tok->isStr()) out.nextToken = tok->s;
                }
            }
        }
    }
}

// ---------- durum (video -> sort -> token) ----------
struct SortState { std::string token; long long count = 0; };
struct VideoState { std::unordered_map<std::string, SortState> sorts; };
struct RunState { std::unordered_map<std::string, VideoState> videos; };

void stateToJson(const RunState& st, Json& out) {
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
void stateFromJson(const Json* j, RunState& st) {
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

struct CommentsRuntime {
    Job* job;
    std::string author;    // UC-id veya isim parçası
    std::mutex stateM;
    RunState state;
    std::string statePath;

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
        rename((statePath + ".tmp").c_str(), statePath.c_str());
    }
    std::pair<std::string, long long> loadToken(const std::string& video, const std::string& sort) {
        std::lock_guard<std::mutex> g(stateM);
        auto it = state.videos.find(video);
        if (it == state.videos.end()) return {"", 0};
        auto sit = it->second.sorts.find(sort);
        if (sit == it->second.sorts.end()) return {"", 0};
        return {sit->second.token, sit->second.count};
    }
};

struct SortTokenResult { std::string token; long long total = -1; std::string countText; bool ok = false; };

SortTokenResult getSortToken(HttpClient& cli, const std::string& videoId,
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
            const Json* r = pV.get()->get("engagementPanelSectionListRenderer");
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
            if (wantNewest) match = contains(t, "newest") || contains(t, "son") || contains(t, "yeni") || contains(t, "en yeni");
            else match = contains(t, "top") || contains(t, "popüler") || contains(t, "populer") || contains(t, "best") || contains(t, "en iyi");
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

struct ChainWorkerCfg {
    long long max = 100000;
    long long replies = 0;
    double delay = 0.0;
    int retries = 3;
    double wallSleep = 0.0;
    int wallTries = 3;
};

struct ReplyJob { std::string video, parentKey, token; jt::JsonPtr parentComment; };

// yorumu işe ekle (author filtresi + tekilleştirme + canlı akış)
bool emitComment(Job& job, const std::string& author, jt::JsonPtr c) {
    if (!author.empty()) {
        const Json* cid = c->get("author_channel_id");
        const Json* name = c->get("author");
        if (startsWith(author, "UC")) {
            if (!cid || cid->asStr() != author) return false;
        } else {
            std::string nm = toLower(name ? name->asStr() : "");
            if (nm.find(toLower(author)) == std::string::npos) return false;
        }
    }
    const Json* id = c->get("id");
    if (!id || id->asStr().empty()) return false;
    {
        std::lock_guard<std::mutex> g(job.m);
        if (job.known.count(id->asStr())) return false;
        job.known.insert(id->asStr());
    }
    bool isReply = c->get("parent") != nullptr;
    {
        std::lock_guard<std::mutex> g(job.m);
        if (isReply) job.replies++;
        else job.toplevel++;
    }
    job.addLine(std::move(c), "");
    job.flush();
    return true;
}

bool totalReached(Job& job, long long max) {
    std::lock_guard<std::mutex> g(job.m);
    return max > 0 && job.total >= max;
}

void chainRun(const std::string& video, const std::string& sort, Job& job,
              CommentsRuntime& rt, const ChainWorkerCfg& cfg, const Ctx& ctx,
              std::mutex& replyQM, std::deque<ReplyJob>& replyQ, Pace* pace) {
    std::string name = "chain:" + video.substr(0, 6) + ":" + sort;
    HttpClient cli(HOST, &job.stats, pace);
    try {
        auto [token0, pulled0] = rt.loadToken(video, sort);
        std::string token = token0;
        long long pulled = pulled0;
        if (token.empty()) {
            auto st = getSortToken(cli, video, sort, ctx);
            if (!st.ok) {
                job.log("[" + name + "] yorum paneli yok (kapalı?)");
                return;
            }
            token = st.token;
            {
                std::lock_guard<std::mutex> g(job.m);
                if (st.total > 0) job.estimates.push_back(st.total);
            }
        }
        long long empty = 0;
        int wallN = 0;
        while (!token.empty()) {
            if (job.checkpoint()) return;
            if (totalReached(job, cfg.max)) { job.stopReq = true; return; }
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
                    job.stats.wall_sleeps++;
                    job.log("[" + name + "] 403 duvarı — " + std::to_string((long long)cfg.wallSleep) + "sn uyku");
                    sleepSec(cfg.wallSleep);
                    continue;
                }
                throw;
            }
            ParsedPage page;
            parsePage(*d, page);
            {
                std::lock_guard<std::mutex> g(job.m);
                job.pages++;
            }
            if (page.items.empty() && page.nextToken.empty()) {
                empty++;
                if (empty >= 8) { job.log("[" + name + "] 8 boş sayfa — bırakılıyor"); break; }
                sleepSec(std::min(2.0 * empty, 10.0));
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
            // üst yorumun yanıt token'ı YORUMA GÖMÜLÜR: bittiği anda bile
            // panelde 💬 tıklanınca yanıtlar isteğe bağlı çekilebilir
            auto replyTokens = replyTokenMap(page);
            for (auto& [kind, key] : page.items) {
                auto it = estore.find(key);
                if (it != estore.end()) {
                    auto c = commentFromPayload(it->second, &video, nullptr);
                    if (c) {
                        auto rtit = replyTokens.find(key);
                        if (rtit != replyTokens.end())
                            c->set("_reply_token", rtit->second);
                        emitComment(job, rt.author, std::move(c));
                    }
                }
            }
            if (cfg.replies > 0 && !page.replyJobs.empty()) {
                for (auto& [parentKey, tok] : page.replyJobs) {
                    if (job.stopReq.load()) break;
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
            rt.saveStateToken(video, sort, page.nextToken, pulled);
            token = page.nextToken;
            if (cfg.delay > 0) sleepSec(cfg.delay);
        }
    } catch (std::exception& e) {
        job.log("[" + name + "] zincir durdu: " + e.what());
    }
}

void replyRun(Job& job, CommentsRuntime& rt, const ChainWorkerCfg& cfg, const Ctx& ctx,
              std::mutex& replyQM, std::deque<ReplyJob>& replyQ, Pace* pace,
              std::atomic<bool>& chainsDone) {
    HttpClient cli(HOST, &job.stats, pace);
    while (!job.stopReq.load()) {
        if (job.checkpoint()) return;
        ReplyJob rj;
        {
            std::unique_lock<std::mutex> g(replyQM);
            if (replyQ.empty()) {
                if (chainsDone.load()) return;
                g.unlock();
                sleepSec(0.05);
                continue;
            }
            rj = std::move(replyQ.front());
            replyQ.pop_front();
        }
        std::string tok = std::move(rj.token);
        long long got = 0, empty = 0;
        while (!tok.empty() && got < cfg.replies) {
            if (job.checkpoint()) return;
            if (totalReached(job, cfg.max)) { job.stopReq = true; return; }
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
            std::string parent;
            if (rj.parentComment && rj.parentComment->get("id")) parent = rj.parentComment->get("id")->asStr();
            if (parent.empty()) parent = rj.parentKey;
            for (auto& [kind, key] : page.items) {
                auto it = estore.find(key);
                if (it != estore.end()) {
                    auto c = commentFromPayload(it->second, &rj.video, &parent);
                    if (c) emitComment(job, rt.author, std::move(c));
                }
            }
            got += (long long)page.items.size();
            tok = page.nextToken;
        }
    }
}

}  // namespace

// ------------------------------------------------- isteğe bağlı yanıt çekme
// Panelde 💬 sayısına tıklanınca çağrılır: üst yorumun yanıt token'ıyla
// yanıtları çeker (bitmiş işlerde bile — token JSONL satırına gömülüdür).
// replyRun'ın iç döngüsüyle aynı mantık, bağımsız HttpClient ile.
jt::JsonPtr fetchCommentReplies(const std::string& video, const std::string& token,
                                const std::string& parent, long long max,
                                const std::string& lang, const std::string& proxy) {
    auto out = Json::mkObj();
    if (token.empty()) {
        out->set("ok", false);
        out->set("error", "yanıt token'ı yok (bu yorumun yanıtı yok ya da token kaybolmuş)");
        return out;
    }
    if (max <= 0) max = 500;
    Ctx ctx;
    ctx.hl = lang;
    if (!ctx.hl.empty()) ctx.gl = "US";
    HttpStats st;
    HttpClient cli(HOST, &st, nullptr, resolveUa("parity", "", "replies"), 25000, proxy);
    auto arr = Json::mkArr();
    std::unordered_set<std::string> seen;
    std::string tok = token;
    long long empty = 0;
    try {
        while (!tok.empty() && (long long)arr->arr.size() < max) {
            auto body = Json::mkObj();
            auto c = Json::mkObj();
            c->set("client", ctx.toJson());
            body->set("context", std::move(c));
            body->set("continuation", tok);
            jt::JsonPtr d;
            try {
                d = cli.post(PATH_NEXT, *body, 2);
            } catch (std::exception& e) {
                empty++;
                if (empty >= 2) {
                    out->set("ok", true);
                    out->set("comments", std::move(arr));
                    out->set("note", std::string("kısaltıldı: ") + e.what());
                    return out;
                }
                sleepSec(1.0);
                continue;
            }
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
            // sayfanın kendi yanıt token'ları: sonraki sayfa varsa onlara da geç
            auto more = replyTokenMap(page);
            for (auto& [kind, key] : page.items) {
                auto it = estore.find(key);
                if (it == estore.end()) continue;
                auto c = commentFromPayload(it->second, &video, &parent);
                const Json* id = c ? c->get("id") : nullptr;
                if (!id || id->asStr().empty() || seen.count(id->asStr())) continue;
                seen.insert(id->asStr());
                auto mit = more.find(key);
                if (mit != more.end()) c->set("_reply_token", mit->second);
                arr->push(std::move(c));
            }
            // iç içe yanıtların (yanıta yanıt) devamı: aynı anahtarın yeni token'ı
            tok = page.nextToken;
        }
    } catch (std::exception& e) {
        out->set("ok", false);
        out->set("error", e.what());
        out->set("comments", std::move(arr));
        return out;
    }
    out->set("ok", true);
    out->set("video", video);
    out->set("parent", parent);
    out->set("count", (long long)arr->arr.size());
    out->set("requests", (long long)st.requests.load());
    out->set("comments", std::move(arr));
    return out;
}

void startCommentsJob(std::shared_ptr<Job> job) {
    Job& j = *job;
    const Json* p = j.params.get();
    std::vector<std::string> videos;
    for (auto& v : PList(p, "videos")) {
        std::string id = extractVideoId(v);
        if (!id.empty()) videos.push_back(id);
    }
    {
        std::set<std::string> seen;
        std::vector<std::string> uniq;
        for (auto& v : videos) if (seen.insert(v).second) uniq.push_back(v);
        videos = uniq;
        if (videos.size() > 32) videos.resize(32);
    }
    if (videos.empty()) {
        std::lock_guard<std::mutex> g(j.m);
        j.error = "geçerli video ID yok";
        j.setState(JobState::Error);
        return;
    }

    ChainWorkerCfg cfg;
    cfg.max = std::max(1LL, PI(p, "max", 100000));
    cfg.replies = std::max(0LL, PI(p, "replies", 0));
    cfg.delay = PD(p, "delay", 0.0);
    cfg.retries = (int)std::max(0LL, PI(p, "retries", 3));
    cfg.wallSleep = PD(p, "wall_sleep", 0.0);
    cfg.wallTries = (int)std::max(1LL, PI(p, "wall_tries", 3));
    j.maxTarget = cfg.max;

    Ctx ctx;
    ctx.hl = PS(p, "lang");
    if (!ctx.hl.empty()) ctx.gl = "US";

    auto rt = std::make_shared<CommentsRuntime>();
    rt->job = &j;
    rt->author = PS(p, "author");
    rt->statePath = j.fileState;
    auto chainsAlive = std::make_shared<std::atomic<long>>(0);
    auto chainsDone = std::make_shared<std::atomic<bool>>(false);

    // kaldığı yerden devam: bilinen yorum ID'leri + durum token'ları
    if (!j.resumeFrom.empty()) {
        try {
            std::string data = readFile(j.resumeJsonl);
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
                    if (id && !id->asStr().empty()) j.known.insert(id->asStr());
                } catch (...) {}
            }
        } catch (...) {}
        try {
            auto st = Json::parse(readFile(j.resumeState));
            stateFromJson(st.get(), rt->state);
        } catch (...) {}
    }

    std::string sortArg = PS(p, "sort", "newest");
    if (sortArg != "newest" && sortArg != "top" && sortArg != "both") sortArg = "newest";
    std::vector<std::string> sorts = (sortArg == "both")
        ? std::vector<std::string>{"newest", "top"} : std::vector<std::string>{sortArg};

    double paceR = PD(p, "pace", 0.0);
    long long threadsN = std::max(1LL, PI(p, "threads", 8));
    size_t nchains = videos.size() * sorts.size();
    size_t nreply = 0;
    if (cfg.replies > 0) {
        long long n = threadsN - (long long)nchains;
        nreply = n > 0 ? (size_t)n : 1;
        if (nreply > 32) nreply = 32;
    }

    j.t0 = nowSec();
    j.log("yorum işi başladı — " + std::to_string(nchains) + " zincir, " +
          std::to_string(nreply) + " yanıt işçisi, hedef " + std::to_string(cfg.max));
    {
        std::lock_guard<std::mutex> g(j.m);
        j.statusText = "zincirler: " + std::to_string(nchains) + " | yanıt işçileri: " + std::to_string(nreply);
    }

    auto pace = std::make_shared<Pace>(paceR);
    Pace* pacePtr = paceR > 0 ? pace.get() : nullptr;
    auto replyQM = std::make_shared<std::mutex>();
    auto replyQ = std::make_shared<std::deque<ReplyJob>>();

    chainsAlive->store((long)(videos.size() * sorts.size()));
    for (auto& v : videos)
        for (auto& s : sorts)
            j.threads.emplace_back([job, rt, cfg, ctx, replyQM, replyQ, pacePtr, v, s, chainsAlive, chainsDone] {
                chainRun(v, s, *job, *rt, cfg, ctx, *replyQM, *replyQ, pacePtr);
                if (--(*chainsAlive) == 0) chainsDone->store(true);
            });
    for (size_t i = 0; i < nreply; i++)
        j.threads.emplace_back([job, rt, cfg, ctx, replyQM, replyQ, pacePtr, chainsDone] {
            replyRun(*job, *rt, cfg, ctx, *replyQM, *replyQ, pacePtr, *chainsDone);
        });
}

}  // namespace ytp
