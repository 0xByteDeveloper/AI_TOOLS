// youtube_likes_probe.cpp — bir videoyu begenenler LISTESI erisilebilir mi? olcen sondaj v1.0.0
// Python youtube_likes_probe.py: next/player/get_video_metadata/like-yazma/LL playlist uclarini yoklar.
#include "common/httpx.hpp"
#include "common/util.hpp"
#include "common/args.hpp"
#include <algorithm>
#include <functional>
#include <iostream>
#include <set>

using namespace jt;

static const char* HOST = "https://www.youtube.com";
static const char* UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                        "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36";

static CurlInit* curlInitOnce() {
    static CurlInit ci;
    return &ci;
}

static std::pair<long, jt::JsonPtr> postEndpoint(const std::string& path, const Json& body) {
    curlInitOnce();
    CURL* c = curl_easy_init();
    std::string payload = body.dumps();
    std::string buf;
    curl_easy_setopt(c, CURLOPT_URL, (std::string(HOST) + path).c_str());
    curl_easy_setopt(c, CURLOPT_HTTP_VERSION, (long)CURL_HTTP_VERSION_1_1);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_POST, 1L);
    curl_easy_setopt(c, CURLOPT_POSTFIELDS, payload.c_str());
    curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, (long)payload.size());
    curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "gzip");
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, 25000);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) -> size_t {
        ((std::string*)u)->append(p, s * n); return s * n; });
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &buf);
    struct curl_slist* h = nullptr;
    h = curl_slist_append(h, "Content-Type: application/json");
    h = curl_slist_append(h, (std::string("User-Agent: ") + UA).c_str());
    h = curl_slist_append(h, "Origin: https://www.youtube.com");
    h = curl_slist_append(h, "Expect:");
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, h);
    CURLcode rc = curl_easy_perform(c);
    curl_slist_free_all(h);
    long code = 0;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
    curl_easy_cleanup(c);
    if (rc != CURLE_OK) return {code, nullptr};
    try {
        if (buf.empty()) return {code, nullptr};
        return {code, Json::parse(buf)};
    } catch (...) {
        auto j = Json::mkObj();
        j->set("_raw_head", buf.substr(0, 200));
        return {code, std::move(j)};
    }
}

static jt::JsonPtr ctxWeb() {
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

// kimlik benzeri anahtarlar
static bool isIdentityKey(const std::string& k) {
    return k == "authorText" || k == "authorChannelId" || k == "authorEndpoint" ||
           k == "displayName" || k == "channelId" || k == "username" || k == "author";
}

static jt::JsonPtr probeNext(const std::string& vid) {
    auto body = Json::mkObj();
    body->set("context", ctxWeb());
    body->set("videoId", vid);
    auto [code, d] = postEndpoint("/youtubei/v1/next?prettyPrint=false", *body);
    auto out = Json::mkObj();
    if (code != 200 || !d) {
        out->set("http", (long long)code);
        out->set("hata", "next yanit yok");
        return out;
    }
    long likeNodes = 0, identityHits = 0, likeIdentity = 0;
    std::set<std::string> likeKeys;
    std::string likesCount;
    std::function<void(const Json*)> visit = [&](const Json* x) {
        if (!x) return;
        if (x->isObj()) {
            std::vector<std::string> likeHere;
            for (auto& kv : x->obj) if (contains(toLower(kv.first), "like")) likeHere.push_back(kv.first);
            if (!likeHere.empty()) {
                likeNodes += (long)likeHere.size();
                for (auto& k : likeHere) likeKeys.insert(k);
                bool hasIdKey = false;
                for (auto& kv : x->obj) if (isIdentityKey(kv.first)) hasIdKey = true;
                if (hasIdKey) likeIdentity++;
                for (auto& kv : x->obj) {
                    if (kv.second && kv.second->isObj()) {
                        bool sub = false;
                        for (auto& kv2 : kv.second->obj) if (isIdentityKey(kv2.first)) sub = true;
                        if (sub) likeIdentity++;
                    }
                }
            }
            for (auto& kv : x->obj) if (isIdentityKey(kv.first)) identityHits++;
            const Json* acc = x->get("accessibilityText");
            if (acc && acc->isStr() && contains(acc->s, "like this video")) {
                // ([\d,.\sKM]+) other people
                std::string t = acc->s;
                size_t p = t.find("other people");
                if (p != std::string::npos) {
                    size_t end = p;
                    size_t start = end;
                    while (start > 0 && (isdigit((unsigned char)t[start - 1]) || t[start - 1] == ',' ||
                                          t[start - 1] == '.' || t[start - 1] == ' ' ||
                                          t[start - 1] == 'K' || t[start - 1] == 'M'))
                        start--;
                    std::string num = trim(t.substr(start, end - start));
                    if (!num.empty()) likesCount = num;
                }
            }
            for (auto& kv : x->obj) visit(kv.second.get());
        } else if (x->isArr()) {
            for (auto& v : x->arr) visit(v.get());
        }
    };
    visit(d.get());
    out->set("http", (long long)200);
    out->set("like_dugum_sayisi", (long long)likeNodes);
    auto ka = Json::mkArr();
    { std::vector<std::string> sorted(likeKeys.begin(), likeKeys.end()); std::sort(sorted.begin(), sorted.end());
      for (size_t i = 0; i < sorted.size() && i < 12; i++) ka->push(Json::mkStr(sorted[i])); }
    out->set("like_anahtarlari", std::move(ka));
    out->set("beğeni_sayısı", likesCount.empty() ? "(metin bulunamadı)" : likesCount);
    out->set("kimlik_benzeri_anahtar_sayısı", (long long)identityHits);
    out->set("like_dugumu_icinde_kimlik", (long long)likeIdentity);
    out->set("beğenenler_lístesi", likeIdentity ? "VAR (!)" : "YOK");
    return out;
}

static jt::JsonPtr probePlayer(const std::string& vid) {
    auto body = Json::mkObj();
    body->set("context", ctxWeb());
    body->set("videoId", vid);
    auto [code, d] = postEndpoint("/youtubei/v1/player?prettyPrint=false", *body);
    auto out = Json::mkObj();
    if (code != 200 || !d) {
        out->set("http", (long long)code);
        out->set("hata", "yanit yok");
        return out;
    }
    const Json* vd = d->get("videoDetails");
    std::string playability = S(Jp(d.get(), "playabilityStatus", "status"), "?");
    out->set("http", (long long)200);
    out->set("oynatılabilirlik", playability);
    if (vd && vd->isObj()) {
        std::vector<std::string> keys;
        for (auto& kv : vd->obj) keys.push_back(kv.first);
        std::sort(keys.begin(), keys.end());
        auto ka = Json::mkArr();
        for (size_t i = 0; i < keys.size() && i < 18; i++) ka->push(Json::mkStr(keys[i]));
        out->set("videoDetails_anahtarları", std::move(ka));
        bool hasLike = false;
        for (auto& k : keys) if (contains(toLower(k), "like")) hasLike = true;
        out->set("içinde_like", hasLike);
        out->set("kanal", S(vd->get("author"), "?"));
        out->set("beğeni_sayısı", vd->get("likes") ? vd->get("likes")->asStr() : "YOK — videoDetails'ta like alanı yok");
    }
    return out;
}

static jt::JsonPtr probeGvm(const std::string& vid) {
    auto body = Json::mkObj();
    body->set("context", ctxWeb());
    body->set("videoId", vid);
    auto [code, d] = postEndpoint("/youtubei/v1/get_video_metadata?prettyPrint=false", *body);
    auto out = Json::mkObj();
    out->set("http", (long long)code);
    if (code == 200 && d && d->isObj()) {
        std::vector<std::string> keys;
        for (auto& kv : d->obj) keys.push_back(kv.first);
        std::sort(keys.begin(), keys.end());
        auto ka = Json::mkArr();
        for (size_t i = 0; i < keys.size() && i < 12; i++) ka->push(Json::mkStr(keys[i]));
        out->set("üst_anahtarlar", std::move(ka));
        out->set("içinde_like", contains(toLower(d->dumps()), "like"));
    }
    return out;
}

static jt::JsonPtr probeLikeWrite(const std::string& vid) {
    auto body = Json::mkObj();
    body->set("context", ctxWeb());
    auto target = Json::mkObj();
    target->set("videoId", vid);
    body->set("target", std::move(target));
    auto [code, d] = postEndpoint("/youtubei/v1/like/like?prettyPrint=false", *body);
    auto out = Json::mkObj();
    out->set("http", (long long)code);
    std::string resp = "—";
    if (d) {
        const Json* err = Jp(d.get(), "error", "message");
        if (err && err->isStr()) resp = err->s;
    }
    out->set("yanıt", resp);
    out->set("not", "beğeni YAZMA ucu: oturum ister, kimse LİSTE vermez");
    return out;
}

static jt::JsonPtr probeLlPlaylist() {
    auto body = Json::mkObj();
    body->set("context", ctxWeb());
    body->set("browseId", "LL");
    auto [code, d] = postEndpoint("/youtubei/v1/browse?prettyPrint=false", *body);
    auto out = Json::mkObj();
    out->set("http", (long long)code);
    std::string resp = "—";
    if (d) {
        const Json* err = Jp(d.get(), "error", "message");
        if (err && err->isStr()) resp = err->s;
    }
    out->set("yanıt", resp);
    out->set("not", "LL = OTURUM SAHİBİNİN beğendikleri — videoya beğenenler değil");
    return out;
}

int main(int argc, char** argv) {
    ArgParser ap("youtube_likes_probe",
                 "Bir videoyu beğenenler LİSTESİ erişilebilir mi? ölçen sondaj v1.0.0");
    ap.addPos("videos", "video ID'leri (jNQXAC9IVRw ...)", true);
    ap.add("--json", "str", "", false, "kanıtı JSON olarak kaydet", {}, false, "DOSYA");
    ap.parse(argc, argv, "1.0.0");
    curlInitOnce();
    auto all = Json::mkObj();
    for (auto& vid : ap.getList("videos")) {
        std::cout << "\n===== " << vid << " =====\n";
        auto ev = Json::mkObj();
        ev->set("next_WEB", probeNext(vid));
        ev->set("player_WEB", probePlayer(vid));
        ev->set("get_video_metadata", probeGvm(vid));
        ev->set("like_YAZMA_oturumsuz", probeLikeWrite(vid));
        ev->set("LL_playlist_oturumsuz", probeLlPlaylist());
        all->set(vid, ev->clone());
        for (auto& kv : ev->obj) {
            std::string line = kv.second->dumps();
            if (line.size() > 240) line = line.substr(0, 240);
            std::cout << "  [" << kv.first << "] " << line << "\n";
        }
        long liker = Jp(ev.get(), "next_WEB", "like_dugumu_icinde_kimlik") ? ev->get("next_WEB")->get("like_dugumu_icinde_kimlik")->asInt() : 0;
        std::cout << "  → SONUÇ: beğenen LİSTESİ " << (liker ? "BULUNDU (!)" : "YOK — like düğümleri yalnız SAYI taşır")
                  << " | beğeni SAYISI: " << ev->get("next_WEB")->get("beğeni_sayısı")->asStr() << "\n";
    }
    if (ap.has("json")) {
        writeFile(ap.get("json"), Json::dumpsPretty(*all, 1));
        std::cout << "\nkanıt: " << ap.get("json") << "\n";
    }
    std::cout << "\nSONUÇ: YouTube beğeni SAYISINI verir (youtube_data.cpp), beğenen "
                 "KİMLİKLERİNİ hiçbir uçtan vermez. Kamuya açık tek kimlik izdüşümü "
                 "YORUMCULARDIR (youtube_comments*)\n";
    return 0;
}
