// yt_wrap_likes.cpp — BEĞENENLER SONDAJI (v1.2.2 — TAM YENİDEN YAZIM).
//
// v1.2.0/1.2.1'de bu dosya CLI'yi (youtube_likes_probe.cpp main) sarmalıyor ve
// sonucu stdout yönlendirmesiyle (_dup/freopen) yakalıyordu. Windows'ta bu
// kombinasyon (ham libcurl CA demetsiz + stdout fd gaspı) panenin ÇÖKMESİNE
// yol açıyordu (kullanıcı raporu: "beğenenlere basınca panel çöküyor").
// v1.2.2: sondaj PANET İÇİNDE çalışır — jt::HttpClient (künye/yorumların
// kullandığı, kullanıcının makinesinde KANITLANMIŞÇA çalışan yol), CLI yok,
// stdout yakalama yok, ArgParser yok. Aynı 5 uç yoklanır, aynı rapor üretilir.
//
// Uçlar (youtube_likes_probe.cpp ile birebir):
//   next_WEB · player_WEB · get_video_metadata · like/like (yazma) · LL playlist
// Sonuç: YouTube beğeni SAYISINI verir, beğenen KİMLİKLERİNİ hiçbir uçtan vermez.
#include "panel_core.hpp"

#include <algorithm>
#include <functional>
#include <set>

namespace ytp {
namespace {

using namespace jt;

static const char* HOST = "https://www.youtube.com";
static const char* UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                        "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36";

// kimlik benzeri anahtarlar (Python sondajıyla birebir)
bool isIdentityKey(const std::string& k) {
    return k == "authorText" || k == "authorChannelId" || k == "authorEndpoint" ||
           k == "displayName" || k == "channelId" || k == "username" || k == "author";
}

// tek HttpClient üzerinden innertube POST (yanıt: {kod, json|nullptr, ham})
struct ProbeResp { long code = 0; jt::JsonPtr d; };
ProbeResp postEndpoint(jt::HttpClient& cli, const std::string& path, const jt::Json& body) {
    ProbeResp r;
    try {
        r.d = cli.post(path, body, 2);
        r.code = 200;
    } catch (jt::HttpError& e) {
        r.code = e.code;
    } catch (jt::Http403&) {
        r.code = 403;
    } catch (jt::Http429&) {
        r.code = 429;
    } catch (std::exception&) {
        r.code = 0;   // ağ hatası
    }
    return r;
}

jt::JsonPtr ctxWeb() {
    auto ctx = Json::mkObj();
    auto client = Json::mkObj();
    client->set("clientName", "WEB");
    client->set("clientVersion", "2.20260708.00.00");
    client->set("hl", "en");
    client->set("gl", "US");
    ctx->set("client", std::move(client));
    auto req = Json::mkObj();
    req->set("useSsl", true);
    ctx->set("request", std::move(req));
    return ctx;
}

// DERİNLİK SINIRLI ağaç yürüyüşü (ölçülen next derinliği ~36; tavan 64):
// sınırsız özyineleme Windows'un küçük yığınında riskti — artık güvenceli.
struct WalkStat {
    long likeNodes = 0, identityHits = 0, likeIdentity = 0;
    std::set<std::string> likeKeys;
    std::string likesCount;
    std::string titleLikes;   // v1.2.3: buttonViewModel.title ("234"/"0") — 0 beğenili
                              // videoda erişilebilirlik metni "like this video" de kalır,
                              // sayıyı yalnız title taşır
};
void visitNode(const Json* x, WalkStat& st, int depth) {
    if (!x || depth > 64) return;
    if (x->isObj()) {
        std::vector<std::string> likeHere;
        for (auto& kv : x->obj) if (contains(toLower(kv.first), "like")) likeHere.push_back(kv.first);
        if (!likeHere.empty()) {
            st.likeNodes += (long)likeHere.size();
            for (auto& k : likeHere) st.likeKeys.insert(k);
            bool hasIdKey = false;
            for (auto& kv : x->obj) if (isIdentityKey(kv.first)) hasIdKey = true;
            if (hasIdKey) st.likeIdentity++;
            for (auto& kv : x->obj) {
                if (kv.second && kv.second->isObj()) {
                    bool sub = false;
                    for (auto& kv2 : kv.second->obj) if (isIdentityKey(kv2.first)) sub = true;
                    if (sub) st.likeIdentity++;
                }
            }
        }
        for (auto& kv : x->obj) if (isIdentityKey(kv.first)) st.identityHits++;
        const Json* acc = x->get("accessibilityText");
        if (acc && acc->isStr() && contains(acc->s, "like this video")) {
            std::string t = acc->s;
            size_t p = t.find("other people");
            if (p != std::string::npos) {
                size_t end = p, start = end;
                while (start > 0 && (isdigit((unsigned char)t[start - 1]) || t[start - 1] == ',' ||
                                      t[start - 1] == '.' || t[start - 1] == ' ' ||
                                      t[start - 1] == 'K' || t[start - 1] == 'M'))
                    start--;
                std::string num = trim(t.substr(start, end - start));
                if (!num.empty()) st.likesCount = num;
            }
        }
        // v1.2.3: like düğümünün TAŞIYICI başlığı — iconName=LIKE olan ilk
        // buttonViewModel'in title'ı ("234", "0", "1.2M"); gizliyse "Like"
        const Json* icn = x->get("iconName");
        const Json* ttl = x->get("title");
        if (icn && icn->isStr() && icn->s == "LIKE" && ttl && ttl->isStr() &&
            st.titleLikes.empty()) {
            std::string t = ttl->s;
            if (!t.empty() && t != "Like" &&
                (isdigit((unsigned char)t[0]) || t == "0"))
                st.titleLikes = t;
        }
        for (auto& kv : x->obj) visitNode(kv.second.get(), st, depth + 1);
    } else if (x->isArr()) {
        for (auto& v : x->arr) visitNode(v.get(), st, depth + 1);
    }
}

struct EvResult {
    jt::JsonPtr nextWEB, playerWEB, gvm, likeWrite, llPlaylist;
    std::string likesCount;      // next'ten çıkartılan sayı
    long likeIdentity = 0;
    std::string playerStatus, playerReason;
};

EvResult probeAll(const std::string& vid, const std::string& proxy) {
    EvResult ev;
    jt::HttpClient cli(HOST, nullptr, nullptr, UA, 25000, proxy);
    auto out = Json::mkObj();

    // ---- 1) next (WEB): like düğümleri + erişilebilirlik metninden sayı ----
    {
        auto body = Json::mkObj();
        body->set("context", ctxWeb());
        body->set("videoId", vid);
        auto r = postEndpoint(cli, "/youtubei/v1/next?prettyPrint=false", *body);
        auto o = Json::mkObj();
        if (r.code != 200 || !r.d) {
            o->set("http", (long long)r.code);
            o->set("hata", "next yanit yok");
        } else {
            WalkStat st;
            visitNode(r.d.get(), st, 0);
            ev.likesCount = !st.titleLikes.empty() ? st.titleLikes : st.likesCount;
            ev.likeIdentity = st.likeIdentity;
            o->set("http", (long long)200);
            o->set("like_dugum_sayisi", (long long)st.likeNodes);
            auto ka = Json::mkArr();
            std::vector<std::string> sorted(st.likeKeys.begin(), st.likeKeys.end());
            std::sort(sorted.begin(), sorted.end());
            for (size_t i = 0; i < sorted.size() && i < 12; i++) ka->push(Json::mkStr(sorted[i]));
            o->set("like_anahtarlari", std::move(ka));
            o->set("begeni_sayisi", st.likesCount.empty() ? "(metin bulunamadi)" : st.likesCount);
            o->set("kimlik_benzeri_anahtar_sayisi", (long long)st.identityHits);
            o->set("like_dugumu_icinde_kimlik", (long long)st.likeIdentity);
            o->set("begenenler_listesi", st.likeIdentity ? "VAR (!)" : "YOK");
        }
        ev.nextWEB = std::move(o);
    }
    // ---- 2) player (WEB): oynatılabilirlik + videoDetails anahtarları ----
    {
        auto body = Json::mkObj();
        body->set("context", ctxWeb());
        body->set("videoId", vid);
        auto r = postEndpoint(cli, "/youtubei/v1/player?prettyPrint=false", *body);
        auto o = Json::mkObj();
        if (r.code != 200 || !r.d) {
            o->set("http", (long long)r.code);
            o->set("hata", "yanit yok");
        } else {
            ev.playerStatus = S(Jp(r.d.get(), "playabilityStatus", "status"), "?");
            ev.playerReason = S(Jp(r.d.get(), "playabilityStatus", "reason"));
            o->set("http", (long long)200);
            o->set("oynatilabilirlik", ev.playerStatus);
            if (!ev.playerReason.empty()) o->set("neden", ev.playerReason);
            const Json* vd = r.d->get("videoDetails");
            if (vd && vd->isObj()) {
                std::vector<std::string> keys;
                for (auto& kv : vd->obj) keys.push_back(kv.first);
                std::sort(keys.begin(), keys.end());
                auto ka = Json::mkArr();
                for (size_t i = 0; i < keys.size() && i < 18; i++) ka->push(Json::mkStr(keys[i]));
                o->set("videoDetails_anahtarlari", std::move(ka));
                bool hasLike = false;
                for (auto& k : keys) if (contains(toLower(k), "like")) hasLike = true;
                o->set("icinde_like", hasLike);
                o->set("kanal", S(vd->get("author"), "?"));
                o->set("begeni_sayisi", vd->get("likes") ? vd->get("likes")->asStr()
                        : "YOK — videoDetails'ta like alani yok");
            }
        }
        ev.playerWEB = std::move(o);
    }
    // ---- 3) get_video_metadata ----
    {
        auto body = Json::mkObj();
        body->set("context", ctxWeb());
        body->set("videoId", vid);
        auto r = postEndpoint(cli, "/youtubei/v1/get_video_metadata?prettyPrint=false", *body);
        auto o = Json::mkObj();
        o->set("http", (long long)r.code);
        if (r.code == 200 && r.d && r.d->isObj()) {
            std::vector<std::string> keys;
            for (auto& kv : r.d->obj) keys.push_back(kv.first);
            std::sort(keys.begin(), keys.end());
            auto ka = Json::mkArr();
            for (size_t i = 0; i < keys.size() && i < 12; i++) ka->push(Json::mkStr(keys[i]));
            o->set("ust_anahtarlari", std::move(ka));
            o->set("icinde_like", contains(toLower(r.d->dumps()), "like"));
        }
        ev.gvm = std::move(o);
    }
    // ---- 4) like YAZMA ucu (oturumsuz) ----
    {
        auto body = Json::mkObj();
        body->set("context", ctxWeb());
        auto target = Json::mkObj();
        target->set("videoId", vid);
        body->set("target", std::move(target));
        auto r = postEndpoint(cli, "/youtubei/v1/like/like?prettyPrint=false", *body);
        auto o = Json::mkObj();
        o->set("http", (long long)r.code);
        std::string resp = "—";
        if (r.d) {
            const Json* err = Jp(r.d.get(), "error", "message");
            if (err && err->isStr()) resp = err->s;
        }
        o->set("yanit", resp);
        o->set("not", "begeni YAZMA ucu: oturum ister, kimse LISTE vermez");
        ev.likeWrite = std::move(o);
    }
    // ---- 5) LL playlist (oturumsuz) ----
    {
        auto body = Json::mkObj();
        body->set("context", ctxWeb());
        body->set("browseId", "LL");
        auto r = postEndpoint(cli, "/youtubei/v1/browse?prettyPrint=false", *body);
        auto o = Json::mkObj();
        o->set("http", (long long)r.code);
        std::string resp = "—";
        if (r.d) {
            const Json* err = Jp(r.d.get(), "error", "message");
            if (err && err->isStr()) resp = err->s;
        }
        o->set("yanit", resp);
        o->set("not", "LL = OTURUM SAHIBININ begendikleri — videoya begenenler degil");
        ev.llPlaylist = std::move(o);
    }
    return ev;
}

// CLI'nin bastığı raporla AYNI biçimde metnik rapor (panelde aynı kutuda görünür)
std::string buildReport(const std::string& vid, const EvResult& ev) {
    std::string out;
    out += "\n===== " + vid + " =====\n";
    auto sec = [&](const char* name, const jt::JsonPtr& j) {
        std::string line = j ? j->dumps() : "{}";
        if (line.size() > 240) line = line.substr(0, 240);
        out += std::string("  [") + name + "] " + line + "\n";
    };
    sec("next_WEB", ev.nextWEB);
    sec("player_WEB", ev.playerWEB);
    sec("get_video_metadata", ev.gvm);
    sec("like_YAZMA_oturumsuz", ev.likeWrite);
    sec("LL_playlist_oturumsuz", ev.llPlaylist);
    out += "  → SONUÇ: beğenen LİSTESİ " +
           std::string(ev.likeIdentity ? "BULUNDU (!)" : "YOK — like düğümleri yalnız SAYI taşır") +
           " | beğeni SAYISI: " +
           (ev.likesCount.empty() ? std::string("(metin bulunamadı)") : ev.likesCount) + "\n";
    out += "\nSONUÇ: YouTube beğeni SAYISINI verir (künye paneli), beğenen "
           "KİMLİKLERİNİ hiçbir uçtan vermez. Kamuya açık tek kimlik izdüşümü "
           "YORUMCULARDIR (yorum çekim araçları)\n";
    return out;
}

}  // namespace

jt::JsonPtr likesProbe(const std::vector<std::string>& videosRaw, const std::string& proxy) {
    std::vector<std::string> vids;
    for (auto& v : videosRaw) {
        std::string id = extractVideoId(v);
        if (!id.empty()) vids.push_back(id);
    }
    auto j = jt::Json::mkObj();
    if (vids.empty()) {
        j->set("ok", false);
        j->set("error", "geçerli video ID yok");
        return j;
    }
    std::string report;
    auto all = jt::Json::mkObj();
    std::string lastLikes;
    long likerTotal = 0;
    for (auto& vid : vids) {
        EvResult ev = probeAll(vid, proxy);
        report += buildReport(vid, ev);
        auto evj = jt::Json::mkObj();
        evj->set("next_WEB", ev.nextWEB ? ev.nextWEB->clone() : jt::Json::mkNull());
        evj->set("player_WEB", ev.playerWEB ? ev.playerWEB->clone() : jt::Json::mkNull());
        evj->set("get_video_metadata", ev.gvm ? ev.gvm->clone() : jt::Json::mkNull());
        evj->set("like_YAZMA_oturumsuz", ev.likeWrite ? ev.likeWrite->clone() : jt::Json::mkNull());
        evj->set("LL_playlist_oturumsuz", ev.llPlaylist ? ev.llPlaylist->clone() : jt::Json::mkNull());
        all->set(vid, std::move(evj));
        lastLikes = ev.likesCount;
        likerTotal += ev.likeIdentity;
    }
    std::string proofFile = jobsDir() + "/" + nowStamp() + "_bgnn_kanit.json";
    try { jt::writeFile(proofFile, jt::Json::dumpsPretty(*all, 1)); } catch (...) {}
    j->set("ok", true);
    j->set("videos", [&] { auto a = jt::Json::mkArr(); for (auto& v : vids) a->push(jt::Json::mkStr(v)); return a; }());
    j->set("report", report);
    j->set("proof_file", proofFile);
    j->set("likes_count", lastLikes.empty() ? "" : lastLikes);   // künyeyle çapraz kontrol
    j->set("liker_identity_nodes", (long long)likerTotal);
    return j;
}

}  // namespace ytp
