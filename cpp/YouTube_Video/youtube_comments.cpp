// youtube_comments.cpp — YouTube yorum cekici v2.1 klasik (C++ portu)
// Python youtube_comments.py: En Populer/Son Yorumlar, checkpoint + kesintisiz
// devam (delta resume + token sicrama), yanitlar, json/jsonl/csv/txt ciktilari.
#include "common/httpx.hpp"
#include "common/util.hpp"
#include "common/args.hpp"
#include <iostream>
#include <unordered_map>
#include <unordered_set>

using namespace jt;

static const char* VERSION = "2.1.0";
static const char* PATH_NEXT = "/youtubei/v1/next?prettyPrint=false";

struct Ctx {
    std::string hl;   // bos ise yok
    jt::JsonPtr toJson() const {
        auto c = Json::mkObj();
        c->set("clientName", "WEB");
        c->set("clientVersion", "2.20260708.00.00");
        if (!hl.empty()) { c->set("hl", hl); c->set("gl", "US"); }
        return c;
    }
};

// ---------- sayfa cozumleme ----------
struct PageItems {
    struct Item { std::string key; std::string repliesToken; };
    std::vector<Item> items;
    std::string token;
};

static void pageItems(const Json& d, PageItems& out) {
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
                    std::string repliesTok;
                    const Json* rep = Jp(tr, "replies", "commentRepliesRenderer");
                    if (rep && rep->get("contents") && rep->get("contents")->isArr()) {
                        for (auto& citV : rep->get("contents")->arr) {
                            const Json* tok = Jp(citV.get(), "continuationItemRenderer", "continuationEndpoint", "continuationCommand", "token");
                            if (tok && tok->isStr()) repliesTok = tok->s;
                        }
                    }
                    out.items.push_back({key, repliesTok});
                } else if (const Json* vm = it->get("commentViewModel")) {
                    std::string key = S(Jp(vm, "commentKey"));
                    if (key.empty()) key = S(Jp(vm, "sharedKey"));
                    out.items.push_back({key, ""});
                } else if (const Json* cir = it->get("continuationItemRenderer")) {
                    const Json* tok = Jp(cir, "continuationEndpoint", "continuationCommand", "token");
                    if (!tok || !tok->isStr())
                        tok = Jp(cir, "button", "buttonRenderer", "command", "continuationCommand", "token");
                    if (tok && tok->isStr()) out.token = tok->s;
                }
            }
        }
    }
}

static std::unordered_map<std::string, const Json*> entityStore(const Json& d) {
    std::unordered_map<std::string, const Json*> store;
    const Json* muts = Jp(&d, "frameworkUpdates", "entityBatchUpdate", "mutations");
    if (muts && muts->isArr()) {
        for (auto& mv : muts->arr) {
            const Json* p = Jp(mv.get(), "payload", "commentEntityPayload");
            const Json* k = p ? p->get("key") : nullptr;
            if (p && k && k->isStr()) store[k->s] = p;
        }
    }
    return store;
}

struct Comment {
    jt::JsonPtr data;      // ham JSON (id, text, published, ...)
    std::string repliesToken;  // _replies_token
    Comment(jt::JsonPtr d, const std::string& rt) : data(std::move(d)), repliesToken(rt) {}
};

static jt::JsonPtr commentFromPayload(const Json* p) {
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
    if (likes.empty()) likes = "0";
    likes = trim(likes);
    if (likes.empty()) likes = "0";
    c->set("likes", likes);
    if (toolbar && toolbar->get("replyCount")) c->set("replies", Json::mkStr(toolbar->get("replyCount")->asStr()));
    else c->set("replies", Json::mkNull());
    return c;
}

// ---------- HTTP (yeniden denemeli) ----------
struct ClassicStats {
    long requests = 0, errors = 0, throttled = 0, pages = 0, emptyPages = 0;
    std::vector<double> latencies;
    double started = nowSec();
    double elapsed = 0;
    long replyRequests = 0, repliesFetched = 0;
    long total = 0, resumedFrom = 0, deltaNew = 0;
    bool hasTokenJump = false;
    std::string tokenJump;
    long topWindow = 0;
};

static jt::JsonPtr nextApi(HttpClient& cli, const Json& body, ClassicStats& stats, int retries) {
    double delay = 1.5;
    for (int attempt = 0; attempt <= retries; attempt++) {
        double t0 = nowSec();
        try {
            auto d = cli.post(PATH_NEXT, body, 1);
            stats.requests++;
            stats.latencies.push_back(nowSec() - t0);
            return d;
        } catch (std::exception&) {
            stats.errors++;
            if (attempt >= retries) throw;
            sleepSec(delay);
            delay = std::min(delay * 2, 30.0);
        }
    }
    throw std::runtime_error("next API basarisiz");
}

// ---------- panel bulma + siralama token ----------
struct Meta {
    std::string videoId, url, title, sort, channel;
    std::string commentCountText;
    long long commentCount = 0;
    bool hasCommentCount = false;
    std::vector<std::string> sortAvailable;
    long max = 0;
    long fetched = 0;
};

static std::string getSortToken(HttpClient& cli, const std::string& videoId, const std::string& sort,
                                const Ctx& ctx, Meta& meta, ClassicStats& stats, int retries) {
    auto body = Json::mkObj();
    auto c = Json::mkObj();
    c->set("client", ctx.toJson());
    body->set("context", std::move(c));
    body->set("videoId", videoId);
    auto d = nextApi(cli, *body, stats, retries);
    const Json* pri = nullptr, *sec = nullptr, *panel = nullptr;
    if (const Json* contents = Jp(d.get(), "contents", "twoColumnWatchNextResults", "results", "results", "contents")) {
        for (auto& cV : contents->arr) {
            const Json* cv = cV.get();
            if (cv->get("videoPrimaryInfoRenderer")) pri = cv->get("videoPrimaryInfoRenderer");
            else if (cv->get("videoSecondaryInfoRenderer")) sec = cv->get("videoSecondaryInfoRenderer");
        }
    }
    {
        const Json* eps = d->get("engagementPanels");
        if (eps && eps->isArr()) {
            for (auto& pV : eps->arr) {
                const Json* r = pV->get("engagementPanelSectionListRenderer");
                if (!r) continue;
                std::string title = runsText(Jp(r, "header", "engagementPanelTitleHeaderRenderer", "title"));
                std::string low = toLower(title);
                if (contains(low, "comment") || contains(low, "yorum")) { panel = r; break; }
            }
        }
    }
    if (!pri && !panel) throw std::runtime_error("EXIT3");
    meta.videoId = videoId;
    meta.url = "https://www.youtube.com/watch?v=" + videoId;
    meta.title = runsText(pri ? pri->get("title") : nullptr);
    meta.sort = sort;
    meta.channel = runsText(Jp(sec, "owner", "videoOwnerRenderer", "title"));
    if (panel) {
        const Json* runs = Jp(panel, "header", "engagementPanelTitleHeaderRenderer", "contextualInfo", "runs");
        if (runs && runs->isArr() && !runs->arr.empty()) {
            meta.commentCountText = S(runs->arr[0]->get("text"));
            long long v;
            if (numFromText(meta.commentCountText, v)) { meta.commentCount = v; meta.hasCommentCount = true; }
        }
    }
    if (!panel) throw std::runtime_error("EXIT4");
    const Json* menu = Jp(panel, "header", "engagementPanelTitleHeaderRenderer", "menu", "sortFilterSubMenuRenderer", "subMenuItems");
    if (!menu || !menu->isArr() || menu->arr.empty()) throw std::runtime_error("EXIT4");
    bool wantNewest = (sort != "top");
    const Json* chosen = nullptr;
    for (size_t i = 0; i < menu->arr.size(); i++) {
        const Json* it = menu->arr[i].get();
        std::string t = toLower(it->get("title") ? it->get("title")->asStr() : "");
        bool match = wantNewest
            ? (contains(t, "newest") || contains(t, "son") || contains(t, "yeni") || contains(t, "en yeni"))
            : (contains(t, "top") || contains(t, "en popüler") || contains(t, "en populer") || contains(t, "popüler") ||
               contains(t, "populer") || contains(t, "best") || contains(t, "en iyi"));
        if (match || (!wantNewest && i == 0) || (wantNewest && i == 1)) { chosen = it; break; }
    }
    if (!chosen) chosen = menu->arr[0].get();
    for (auto& itV : menu->arr) meta.sortAvailable.push_back(itV->get("title") ? itV->get("title")->asStr() : "");
    const Json* tok = Jp(chosen, "serviceEndpoint", "continuationCommand", "token");
    if (!tok || !tok->isStr()) throw std::runtime_error("EXIT4");
    return tok->s;
}

static std::vector<Comment> fetchPage(HttpClient& cli, const std::string& token, const Ctx& ctx,
                                      std::string& token2, ClassicStats& stats, int retries) {
    for (int attempt = 0; attempt < 2; attempt++) {
        auto body = Json::mkObj();
        auto c = Json::mkObj();
        c->set("client", ctx.toJson());
        body->set("context", std::move(c));
        body->set("continuation", token);
        auto d = nextApi(cli, *body, stats, retries);
        PageItems pi;
        pageItems(*d, pi);
        auto estore = entityStore(*d);
        std::vector<Comment> comments;
        for (auto& it : pi.items) {
            auto eIt = estore.find(it.key);
            if (eIt != estore.end()) {
                auto c2 = commentFromPayload(eIt->second);
                if (c2) comments.emplace_back(std::move(c2), it.repliesToken);
            }
        }
        if (!comments.empty() || attempt || pi.token.empty()) { token2 = pi.token; return comments; }
        stats.emptyPages++;
        std::cerr << "[uyari] bos sayfa (yumusak kisit suphesi) — 10 sn bekleyip ayni token tekrar deneniyor\n";
        sleepSec(10.0);
    }
    return {};
}

static std::string videoIdFromArg(const std::string& s) {
    static const char* marks[] = {"v=", "/shorts/", "youtu.be/", "/embed/", "/live/"};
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
        for (char ch : t) if (!(isalnum((unsigned char)ch) || ch == '_' || ch == '-')) return "";
        return t;
    }
    return "";
}

static std::string toTxt(const Meta& meta, const std::vector<Comment>& comments) {
    std::string b;
    std::string total = meta.commentCountText.empty() ? "?" : meta.commentCountText;
    b += "# " + (meta.title.empty() ? meta.videoId : meta.title) + " — yorumlar (sıralama: " + meta.sort +
         ", toplam ≈ " + total + ", çekilen: " + std::to_string(comments.size()) + ")\n\n";
    for (size_t i = 0; i < comments.size(); i++) {
        const Comment& c = comments[i];
        const Json& j = *c.data;
        std::vector<std::string> flags;
        if (j.get("verified") && j.get("verified")->truthy()) flags.push_back("✓doğrulanmış");
        if (j.get("is_creator") && j.get("is_creator")->truthy()) flags.push_back("KANAL SAHİBİ");
        if (j.get("_new") && j.get("_new")->truthy()) flags.push_back("YENİ");
        std::string fl = flags.empty() ? "" : "  [" + [&]{ std::string o; for (size_t k = 0; k < flags.size(); k++) { if (k) o += ", "; o += flags[k]; } return o; }() + "]";
        std::string repliesTxt = (j.get("replies") && !j.get("replies")->isNull()) ? j.get("replies")->asStr() : "";
        if (repliesTxt.empty()) repliesTxt = "0";
        std::string likesTxt = j.get("likes") ? j.get("likes")->asStr() : "0";
        if (likesTxt.empty()) likesTxt = "0";
        b += "[" + std::to_string(i + 1) + "] " + (j.get("author") ? j.get("author")->asStrDef("?") : "?") + fl +
             "  |  " + S(j.get("published")) + "  |  ❤ " + likesTxt +
             " beğeni  |  " + repliesTxt + " yanıt\n";
        b += trim(S(j.get("text"))) + "\n";
        if (const Json* rd = j.get("replies_data")) {
            if (rd->isArr()) {
                for (auto& rV : rd->arr) {
                    const Json& r = *rV;
                    b += "     └─ " + S(r.get("author")) + "  |  " + S(r.get("published")) +
                         "  |  ❤ " + (r.get("likes") ? r.get("likes")->asStr() : "0") +
                         "\n        " + trim(S(r.get("text"))) + "\n";
                }
            }
        }
        b += "\n";
    }
    return b;
}

int main(int argc, char** argv) {
    CurlInit curlInit;
    ArgParser ap("youtube_comments",
                 "YouTube yorum cekici v2: 'En Populer'/'Son Yorumlar', checkpoint + kesintisiz devam (incremental resume).");
    ap.addPos("video", "video URL'si veya 11 karakterli ID");
    ap.add("--sort", "str", "top", true, "top = En Populer (varsayilan), newest = Son Yorumlar");
    ap.add("--max", "int", "100", true, "hedef toplam yorum sayisi");
    ap.add("--delay", "double", "0.0", true, "istekler arasi bekleme saniyesi");
    ap.add("--replies", "int", "0", true, "her ust yorumun en fazla N yanitini da cek");
    ap.add("--replies-sweep", "flag", "", false, "--replies ile resume'da yanitsiz kalmis ust yorumlari onar");
    ap.add("--format", "choice", "txt", true, "cikti bicimi", {"json", "jsonl", "csv", "txt"});
    ap.add("--stats", "flag", "", false, "istek istatistiklerini yazdir");
    ap.add("--json-meta", "str", "", false, "meta + istatistikleri bu JSON dosyasina yaz");
    ap.add("--lang", "str", "", false, "arayuz dili (orn. tr)");
    ap.add("--proxy", "str", "", false, "http:// | https:// | socks5://kullanici:sifre@sunucu:port");
    ap.add("--retries", "int", "3", true, "429/hata yeniden deneme");
    ap.add("--checkpoint", "str", "", false, "yorumlari bu JSONL dosyasina akit + durum kaydet");
    ap.add("--resume", "flag", "", false, "--checkpoint dosyasindaki cekime devam et (delta + sicrama)");
    ap.add("--out", "str", "", false, "dosyaya yaz (varsayilan: stdout)");
    ap.add("--verbose", "flag", "", false, "istek detaylarini stderr'e yaz");
    ap.parse(argc, argv, VERSION);

    std::string vid = videoIdFromArg(ap.get("video"));
    if (vid.empty()) { std::cerr << "HATA: video URL'si veya 11 karakterli ID verin\n"; return 2; }
    std::string sort = toLower(ap.get("sort"));
    if (sort != "top" && sort != "newest") { std::cerr << "HATA: --sort " << ap.get("sort") << " bilinmiyor (top | newest)\n"; return 2; }
    if (ap.hasFlag("resume") && !ap.has("checkpoint")) { std::cerr << "HATA: --resume icin --checkpoint dosyasi gerekir\n"; return 2; }

    Ctx ctx;
    if (ap.has("lang")) ctx.hl = ap.get("lang");
    HttpClient cli("https://www.youtube.com", nullptr, nullptr,
                   "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36",
                   30000, ap.get("proxy"));
    ClassicStats stats;
    Meta meta;
    std::string sortToken;
    try {
        sortToken = getSortToken(cli, vid, sort, ctx, meta, stats, (int)ap.getInt("retries"));
    } catch (std::runtime_error& e) {
        std::string m = e.what();
        if (m == "EXIT3") { std::cerr << "HATA: video bulunamadi / ozel\n"; return 3; }
        std::cerr << "HATA: yorumlar kapali (siralama menusu yok)\n"; return 4;
    } catch (std::exception& e) {
        std::cerr << "HATA: ag / API erisilemedi: " << e.what() << "\n"; return 5;
    }
    meta.max = (long)ap.getInt("max");

    std::string ckpt = ap.get("checkpoint");
    std::vector<Comment> allComments;
    std::unordered_set<std::string> known;
    // state: boundary_id, last_token
    std::string boundaryId, deepToken;
    auto loadCheckpoint = [&]() {
        try {
            std::string data = readFile(ckpt);
            size_t pos = 0;
            std::unordered_map<std::string, std::vector<jt::JsonPtr>> byParent;
            std::vector<jt::JsonPtr> tops;
            while (pos < data.size()) {
                size_t nl = data.find('\n', pos);
                if (nl == std::string::npos) nl = data.size();
                std::string line = trim(data.substr(pos, nl - pos));
                pos = nl + 1;
                if (line.empty()) continue;
                try {
                    auto c = Json::parse(line);
                    const Json* id = c->get("id");
                    if (!id || id->asStr().empty() || known.count(id->asStr())) continue;
                    known.insert(id->asStr());
                    if (c->get("parent")) byParent[c->get("parent")->asStr()].push_back(c->clone());
                    else tops.push_back(c->clone());
                } catch (...) {}
            }
            // yanitlari ustlerine bagla
            for (auto& t : tops) {
                const Json* idJ = t->get("id");
                auto it = byParent.find(idJ ? idJ->asStr() : "");
                if (it != byParent.end()) {
                    auto arr = Json::mkArr();
                    for (auto& r : it->second) arr->push(r->clone());
                    t->set("replies_data", std::move(arr));
                }
                allComments.emplace_back(t->clone(), "");
            }
        } catch (...) {}
        try {
            auto st = Json::parse(readFile(ckpt + ".state"));
            boundaryId = S(st->get("boundary_id"));
            deepToken = S(st->get("last_token"));
        } catch (...) {}
    };
    if (!ckpt.empty() && ap.hasFlag("resume")) {
        loadCheckpoint();
        stats.resumedFrom = (long)allComments.size();
        if (ap.hasFlag("verbose"))
            std::cerr << "[resume] " << allComments.size() << " eski yorum (derin token: "
                      << (!deepToken.empty() ? "VAR" : "YOK") << ")\n";
    } else if (!ckpt.empty()) {
        // varsa uyar (icinde kac yorum var diye okumadan)
    }

    std::string startToken = sortToken;
    // delta fazi (newest + resume + boundary)
    if (!known.empty() && ap.hasFlag("resume") && sort == "newest" && !boundaryId.empty()) {
        std::string walkedToken;
        std::vector<jt::JsonPtr> delta;
        std::unordered_set<std::string> deltaKnown;
        while (!startToken.empty() && (long)delta.size() < meta.max) {
            std::string tok2;
            auto cs = fetchPage(cli, startToken, ctx, tok2, stats, (int)ap.getInt("retries"));
            stats.pages++;
            for (auto& c : cs) {
                const Json* id = c.data->get("id");
                if (id && !known.count(id->asStr()) && !deltaKnown.count(id->asStr())) {
                    deltaKnown.insert(id->asStr());
                    delta.push_back(c.data->clone());
                }
            }
            bool hitBoundary = false;
            for (auto& c : cs) {
                const Json* id = c.data->get("id");
                if (id && id->asStr() == boundaryId) { hitBoundary = true; break; }
            }
            walkedToken = tok2;
            if (hitBoundary || (!cs.empty() && delta.empty())) break;
            if (tok2.empty()) break;
            startToken = tok2;
            if (ap.getDbl("delay") > 0) sleepSec(ap.getDbl("delay"));
        }
        // delta yorumlari one ekle (newest-first)
        for (auto& d : delta) {
            d->set("_new", true);
            known.insert(d->get("id")->asStr());
            allComments.emplace_back(d->clone(), "");
        }
        stats.deltaNew = (long)delta.size();
        // checkpoint'e ekle
        if (!ckpt.empty() && !delta.empty()) {
            FILE* f = fopen(ckpt.c_str(), "a");
            if (f) {
                for (auto& d : delta) { std::string l = d->dumps(); fwrite(l.data(), 1, l.size(), f); fputc('\n', f); }
                fclose(f);
            }
        }
        // sicrama: derin token gecerli mi?
        if (!deepToken.empty()) {
            std::string tok2;
            try {
                auto cs = fetchPage(cli, deepToken, ctx, tok2, stats, (int)ap.getInt("retries"));
                stats.pages++;
                if (!cs.empty()) {
                    stats.tokenJump = "OK";
                    stats.hasTokenJump = true;
                    startToken = !tok2.empty() ? tok2 : walkedToken;
                    for (auto& c : cs) {
                        const Json* id = c.data->get("id");
                        if (id && !known.count(id->asStr())) {
                            known.insert(id->asStr());
                            allComments.emplace_back(c.data->clone(), "");
                        }
                    }
                } else {
                    stats.tokenJump = "ESKIMIS (fallback: delta imleciyle devam)";
                    stats.hasTokenJump = true;
                    startToken = walkedToken;
                }
            } catch (...) {
                stats.tokenJump = "ESKIMIS (fallback: delta imleciyle devam)";
                stats.hasTokenJump = true;
                startToken = walkedToken;
            }
        } else {
            startToken = walkedToken;
        }
    }
    // derin cekim
    long target = meta.max;
    if (ap.hasFlag("resume")) target = (long)allComments.size() + std::max(meta.max - (long)allComments.size(), 0L);
    while (!startToken.empty() && (long)allComments.size() < target) {
        std::string tok2;
        auto cs = fetchPage(cli, startToken, ctx, tok2, stats, (int)ap.getInt("retries"));
        stats.pages++;
        for (auto& c : cs) {
            const Json* id = c.data->get("id");
            if (id && !known.count(id->asStr())) known.insert(id->asStr());
        }
        for (auto& c : cs) allComments.push_back(std::move(c));
        if (!ckpt.empty()) {
            FILE* f = fopen(ckpt.c_str(), "a");
            if (f) {
                for (auto& c : cs) { std::string l = c.data->dumps(); fwrite(l.data(), 1, l.size(), f); fputc('\n', f); }
                fclose(f);
            }
        }
        if (tok2.empty()) {
            if (sort == "top" && (long)allComments.size() < 1500) stats.topWindow = (long)allComments.size();
            break;
        }
        startToken = tok2;
        if (!ckpt.empty()) {
            auto st = Json::mkObj();
            st->set("video_id", vid);
            st->set("sort", sort);
            st->set("boundary_id", boundaryId);
            st->set("last_token", tok2);
            st->set("known_count", (long long)known.size());
            st->set("pages", (long long)stats.pages);
            time_t t; time(&t);
            char buf[32];
            struct tm tmv;
            localtime_r(&t, &tmv);
            strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tmv);
            st->set("updated_at", buf);
            auto m = Json::mkObj();
            m->set("title", meta.title);
            m->set("channel", meta.channel);
            m->set("comment_count_text", meta.commentCountText);
            if (meta.hasCommentCount) m->set("comment_count", meta.commentCount); else m->set("comment_count", Json::mkNull());
            st->set("meta", std::move(m));
            writeFile(ckpt + ".state.tmp", st->dumps());
            std::rename((ckpt + ".state.tmp").c_str(), (ckpt + ".state").c_str());
        }
        if (ap.getDbl("delay") > 0) sleepSec(ap.getDbl("delay"));
    }
    // yanitlar
    if (ap.getInt("replies") > 0) {
        for (auto& c : allComments) {
            if (c.repliesToken.empty() || (c.data->get("replies_data") != nullptr)) continue;
            // yanit cek
            std::string tok = c.repliesToken;
            c.repliesToken.clear();
            std::vector<jt::JsonPtr> rd;
            while (!tok.empty() && (long)rd.size() < ap.getInt("replies")) {
                std::string tok2;
                auto cs = fetchPage(cli, tok, ctx, tok2, stats, (int)ap.getInt("retries"));
                stats.replyRequests++;
                for (auto& r : cs) {
                    const Json* id = r.data->get("id");
                    if (!id || id->asStr().empty() || known.count(id->asStr())) continue;
                    known.insert(id->asStr());
                    r.data->set("parent", c.data->get("id")->asStr());
                    rd.push_back(r.data->clone());
                    stats.repliesFetched++;
                    if ((long)rd.size() >= ap.getInt("replies")) break;
                }
                if (tok2.empty()) break;
                tok = tok2;
            }
            if (!rd.empty()) {
                auto arr = Json::mkArr();
                for (auto& r : rd) arr->push(r->clone());
                c.data->set("replies_data", std::move(arr));
                if (!ckpt.empty()) {
                    FILE* f = fopen(ckpt.c_str(), "a");
                    if (f) {
                        for (auto& r : rd) { std::string l = r->dumps(); fwrite(l.data(), 1, l.size(), f); fputc('\n', f); }
                        fclose(f);
                    }
                }
            }
        }
    }
    stats.elapsed = nowSec() - stats.started;
    stats.total = (long)allComments.size();
    meta.fetched = stats.total;

    // cikti
    std::string out;
    if (ap.get("format") == "json") {
        auto root = Json::mkObj();
        auto m = Json::mkObj();
        m->set("video_id", meta.videoId); m->set("url", meta.url); m->set("title", meta.title);
        m->set("channel", meta.channel); m->set("sort", meta.sort);
        if (meta.hasCommentCount) { m->set("comment_count_text", meta.commentCountText); m->set("comment_count", meta.commentCount); }
        else { m->set("comment_count_text", Json::mkNull()); m->set("comment_count", Json::mkNull()); }
        m->set("sort_available", [&]{ auto a = Json::mkArr(); for (auto& s : meta.sortAvailable) a->push(Json::mkStr(s)); return a; }());
        m->set("max", (long long)meta.max); m->set("fetched", (long long)meta.fetched);
        root->set("meta", std::move(m));
        auto s = Json::mkObj();
        s->set("requests", (long long)stats.requests);
        s->set("pages", (long long)stats.pages);
        s->set("errors", (long long)stats.errors);
        s->set("throttled", (long long)stats.throttled);
        s->set("empty_pages", (long long)stats.emptyPages);
        s->set("elapsed", (double)((long long)(stats.elapsed * 100)) / 100.0);
        s->set("total", (long long)stats.total);
        s->set("avg_latency", stats.latencies.empty() ? Json::mkNull() : Json::mkDbl([&]{ double s2 = 0; for (auto x : stats.latencies) s2 += x; return s2 / stats.latencies.size(); }()));
        s->set("comments_per_sec", (double)((long long)(stats.total / std::max(stats.elapsed, 0.001) * 100)) / 100.0);
        s->set("resumed_from", (long long)stats.resumedFrom);
        s->set("delta_new", (long long)stats.deltaNew);
        s->set("reply_requests", (long long)stats.replyRequests);
        s->set("replies_fetched", (long long)stats.repliesFetched);
        if (stats.hasTokenJump) s->set("token_jump", stats.tokenJump);
        if (stats.topWindow) s->set("top_window", (long long)stats.topWindow);
        root->set("stats", std::move(s));
        auto arr = Json::mkArr();
        for (auto& c : allComments) arr->push(c.data->clone());
        root->set("comments", std::move(arr));
        out = Json::dumpsPretty(*root, 2);
    } else if (ap.get("format") == "jsonl") {
        bool first = true;
        for (auto& c : allComments) { if (!first) out += '\n'; out += c.data->dumps(); first = false; }
    } else if (ap.get("format") == "csv") {
        out = "i,id,author,author_channel_id,published,likes,replies,verified,is_creator,is_new,text\r\n";
        for (size_t i = 0; i < allComments.size(); i++) {
            const Json& j = *allComments[i].data;
            std::vector<std::string> cells = {
                std::to_string(i + 1),
                S(j.get("id")), S(j.get("author")), S(j.get("author_channel_id")),
                S(j.get("published")),
                j.get("likes") ? j.get("likes")->asStr() : "0",
                (j.get("replies") && !j.get("replies")->isNull()) ? j.get("replies")->asStr() : "0",
                (j.get("verified") && j.get("verified")->truthy()) ? "1" : "",
                (j.get("is_creator") && j.get("is_creator")->truthy()) ? "1" : "",
                (j.get("_new") && j.get("_new")->truthy()) ? "1" : "",
                replaceAll(replaceAll(S(j.get("text")), "\r", " "), "\n", " ")};
            for (size_t k = 0; k < cells.size(); k++) { if (k) out += ','; out += csvField(cells[k]); }
            out += "\r\n";
        }
    } else {
        out = toTxt(meta, allComments);
    }
    if (!ap.get("out").empty()) {
        writeFile(ap.get("out"), out + "\n");
        std::cerr << "yazildi: " << ap.get("out") << "\n";
    } else {
        fwrite(out.data(), 1, out.size(), stdout);
        fputc('\n', stdout);
    }
    if (ap.has("json-meta")) {
        // meta + stats ayni bicimde
        auto root = Json::mkObj();
        auto m = Json::mkObj();
        m->set("video_id", meta.videoId); m->set("url", meta.url); m->set("title", meta.title);
        m->set("channel", meta.channel); m->set("sort", meta.sort);
        if (meta.hasCommentCount) { m->set("comment_count_text", meta.commentCountText); m->set("comment_count", meta.commentCount); }
        else { m->set("comment_count_text", Json::mkNull()); m->set("comment_count", Json::mkNull()); }
        m->set("max", (long long)meta.max); m->set("fetched", (long long)meta.fetched);
        root->set("meta", std::move(m));
        auto s = Json::mkObj();
        s->set("requests", (long long)stats.requests);
        s->set("pages", (long long)stats.pages);
        s->set("errors", (long long)stats.errors);
        s->set("elapsed", (double)((long long)(stats.elapsed * 100)) / 100.0);
        s->set("total", (long long)stats.total);
        s->set("resumed_from", (long long)stats.resumedFrom);
        s->set("delta_new", (long long)stats.deltaNew);
        root->set("stats", std::move(s));
        writeFile(ap.get("json-meta"), Json::dumpsPretty(*root, 2));
        std::cerr << "meta: " << ap.get("json-meta") << "\n";
    }
    if (ap.hasFlag("stats")) {
        std::cerr << "\n== ISTATISTIK ==\n";
        std::cerr << "yorum        : " << stats.total << "  (toplam ≈ "
                  << (meta.commentCountText.empty() ? "?" : meta.commentCountText) << ")\n";
        std::cerr << "istek        : " << stats.requests << "  (" << stats.pages << " sayfa)\n";
        if (stats.hasTokenJump) std::cerr << "sicrama      : " << stats.tokenJump << "\n";
        if (stats.topWindow) std::cerr << "pencere      : 'En Populer' sinirina ulasildi (~" << stats.topWindow << " yorum)\n";
        if (!stats.latencies.empty()) {
            double avg = 0; for (auto x : stats.latencies) avg += x;
            avg /= stats.latencies.size();
            std::cerr << "gecikme      : ort. " << ((long long)(avg * 100)) / 100.0 << " sn/istek\n";
        }
        std::cerr << "sure         : " << ((long long)(stats.elapsed * 10)) / 10.0 << " sn  ("
                  << ((long long)(stats.total / std::max(stats.elapsed, 0.001) * 10)) / 10.0 << " yorum/sn)\n";
        std::cerr << "hata/429     : " << stats.errors << " hata, " << stats.throttled
                  << " throttle, " << stats.emptyPages << " bos sayfa\n";
        if (stats.replyRequests)
            std::cerr << "yanitlar      : " << stats.repliesFetched << " yanit / " << stats.replyRequests
                      << " ayri yanit istegi\n";
    }
    return 0;
}
