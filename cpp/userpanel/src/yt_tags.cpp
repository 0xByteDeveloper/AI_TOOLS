// yt_tags.cpp — v1.8.0 🏷️ ETİKET MOTORU (kullanıcı isteği:
// "video arattım diyelim bi oyun ismi veya bi konu — o videoların en iyi
// 1000 veya hepsini etiketlerine bakacak, etiketlerin değerine göre
// değerli etiketleri bul, videoda kullan" + "youtubede anlık olarak
// hangi etiketler popüler").
//
// İKİ KİP:
//   · KONU    — arama sorgusu (oyun adı, konu) → sıralama/pencere uygula →
//               en iyi N video → her videonun GERÇEK etiketleri
//   · CANLI   — YouTube trend listesi (browse FEtrending, bölge=ayar) →
//               "şu an popüler videolar hangi etiketleri taşıyor"
//
// ETİKET KAYNAĞI (şeffaflık): innertube 'player' → videoDetails.keywords —
// kanalın videoya YÜKLEDİĞİ gerçek etiket listesi (tahmin/çıkarma değil).
// Etiket YOKSA video "etiketsiz" sayılır — uydurma yok.
//
// DEĞER SKORU (sıfır AI, her çarpan UI'da gösterilir):
//   kullanım%   = 100 × k / N      (N video içinde kaçında geçiyor)
//   medyan hız  = etiketli videoların MEDYAN izlenme/günü (tek viral şişirmez)
//   çeşitlilik = farklı kanal sayısı / k (tek kanal spam'i ödüllendirilmez —
//                KEŞİF v2.0 dersiyle aynı kural)
//   DEĞER      = (kullanım%/100) × log10(10 + medyan hız) × çeşitlilik
// Bayraklar: YAYGIN (kullanım ≥ %60 — standart etiket) · NİŞ (%10-60 VE
// hız ≥ genel medyan — yükselen değerli) · ZAYIF (kullanım < %5 — gürültü).
//
// DÜRÜST NOT (UI'da da yazar): etiketler keşfetmede KÜÇÜK rol oynar —
// başlık/açıklama/kapak baskın. Bu motor "neyi kullanmalıyım" sorusuna
// ÖLÇÜLMÜŞ cevap verir, büyü garantisi vermez.
#include "panel_core.hpp"
#include "youtube_godmod/engine.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace ytp {
namespace {

using namespace jt;
using gm::encodeParams;
using gm::publishedToAgeHours;

// ------------------------------------------------------------- ağ istemcisi
// (engine.hpp ItClient ile AYNI bağlam parmak izi + browse/player/continuation)
struct TagClient {
    jt::HttpClient cli;
    std::string hl = "tr", gl = "TR";
    explicit TagClient(const std::string& proxy = "", const std::string& lang = "tr")
        : cli("https://www.youtube.com", nullptr, nullptr,
              "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
              "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", 25000, proxy) {
        if (lang == "en") { hl = "en"; gl = "US"; }
    }
    JsonPtr ctx() const {
        JsonPtr c = Json::mkObj();
        JsonPtr cl = Json::mkObj();
        cl->set("clientName", "WEB");
        cl->set("clientVersion", "2.20241201.00.00");
        cl->set("hl", hl);
        cl->set("gl", gl);
        c->set("client", std::move(cl));
        return c;
    }
    JsonPtr search(const std::string& query, const std::string& params,
                   const std::string& continuation) {
        JsonPtr body = Json::mkObj();
        body->set("context", ctx());
        if (!continuation.empty()) body->set("continuation", continuation);
        else {
            body->set("query", query);
            if (!params.empty()) body->set("params", params);
        }
        return cli.post("/youtubei/v1/search?prettyPrint=false", *body);
    }
    JsonPtr browse(const std::string& browseId, const std::string& continuation) {
        JsonPtr body = Json::mkObj();
        body->set("context", ctx());
        if (!continuation.empty()) body->set("continuation", continuation);
        else body->set("browseId", browseId);
        return cli.post("/youtubei/v1/browse?prettyPrint=false", *body);
    }
    JsonPtr player(const std::string& videoId) {
        JsonPtr body = Json::mkObj();
        body->set("context", ctx());
        body->set("videoId", videoId);
        return cli.post("/youtubei/v1/player?prettyPrint=false", *body);
    }
};

// yanıt gövdesinden sıradaki continuation token'ı bul (yoksa boş)
static std::string nextContinuation(const Json* d) {
    if (!d) return "";
    std::vector<const Json*> ci;
    d->walk("continuationItemRenderer", ci);
    for (auto it = ci.rbegin(); it != ci.rend(); ++it) {
        const Json* ce = (*it)->get("continuationEndpoint");
        if (!ce) continue;
        const Json* cc = ce->get("continuationCommand");
        if (!cc) continue;
        const Json* tk = cc->get("token");
        if (tk && !tk->s.empty()) return tk->s;
    }
    return "";
}

// --------------------------------------------------------------- iş: tarama
// JSONL satırı (kind=tag_video): id, title, author, views, age_h, vpd,
// tags[] (GERÇEK keywords), src ("topic"|"trending")
struct TagVid {
    std::string id, title, author;
    long long views = 0;
    double age_h = -1;         // bilinmiyorsa -1
    std::vector<std::string> tags;
};

// player yanıtından videoDetails → etiket/izlenme/kanal (uç-agnostik:
// innertube player VE watch sayfasındaki ytInitialPlayerResponse aynı şema)
static bool kunyeFromPlayerJson(const Json* d, TagVid& tv) {
    if (!d) return false;
    const Json* vd = d->get("videoDetails");
    if (!vd) return false;
    const Json* vc = vd->get("viewCount");
    if (vc && vc->isStr() && !vc->s.empty()) {
        long long v = atoll(vc->s.c_str());
        if (v > 0) tv.views = v;
    }
    const Json* ch = vd->get("author");
    if (ch && !ch->s.empty()) tv.author = ch->s;
    const Json* ti = vd->get("title");
    if (ti && !ti->s.empty()) tv.title = ti->s;
    const Json* kw = vd->get("keywords");
    if (kw && kw->isArr()) {
        for (auto& t : kw->arr) {
            if (t && t->isStr()) {
                std::string s = jt::trim(t->s);
                if (!s.empty() && s.size() <= 100) tv.tags.push_back(s);
            }
        }
    }
    return !tv.tags.empty();
}

// YEDEK YOL: innertube player engellenirse (veri merkezi IP'lerinde
// LOGIN_REQUIRED döner) watch sayfası HTML'i çekilir; içindeki
// ytInitialPlayerResponse JSON'u ayrıştırılır (yt-dlp'nin birincil yolu —
// ev IP'lerinde güvenilir). Parantez eşleme string kaçışlarını sayar.
static bool kunyeFromWatchPage(TagClient& tc, TagVid& tv) {
    std::pair<long, std::string> resp;
    try {
        resp = tc.cli.get("https://www.youtube.com/watch?v=" + tv.id + "&hl=en");
    } catch (...) { return false; }
    if (resp.first != 200) return false;
    const std::string& html = resp.second;
    size_t p = html.find("ytInitialPlayerResponse");
    if (p == std::string::npos) return false;
    p = html.find('{', p);
    if (p == std::string::npos) return false;
    int depth = 0;
    bool inStr = false, esc = false;
    size_t i = p, end = 0;
    for (; i < html.size(); i++) {
        char c = html[i];
        if (esc) { esc = false; continue; }
        if (inStr) {
            if (c == '\\') esc = true;
            else if (c == '"') inStr = false;
            continue;
        }
        if (c == '"') inStr = true;
        else if (c == '{') depth++;
        else if (c == '}') { if (--depth == 0) { end = i; break; } }
    }
    if (!end || end <= p) return false;
    try {
        auto pr = jt::Json::parse(html.substr(p, end - p + 1));
        return kunyeFromPlayerJson(pr.get(), tv);
    } catch (...) { return false; }
}

}  // namespace

void startTagScanJob(std::shared_ptr<Job> job) {
    Job& j = *job;
    const Json* p = j.params.get();

    std::string mode = PS(p, "mode");          // "topic" | "trending"
    if (mode != "topic" && mode != "trending") mode = "topic";
    std::string query = PS(p, "query");
    if (mode == "topic" && query.empty()) query = "minecraft";
    int target = (int)std::max(10LL, std::min(500LL, PI(p, "target", 100)));
    std::string sort = PS(p, "sort", "relevance");   // relevance|views|date
    std::string win = PS(p, "window", "");            // ""|today|week|month
    std::string lang = PS(p, "lang", "tr");
    if (lang != "tr" && lang != "en") lang = "tr";
    double paceMs = std::max(0.0, std::min(2000.0, PD(p, "pace", 300.0)));
    std::string proxy = PS(p, "proxy");        // main.cpp applyDefaults() doldurur

    j.maxTarget = target;
    j.title = mode == "trending"
        ? (std::string("Etiket: CANLI trend (") + (lang == "tr" ? "TR" : "EN") + ")")
        : ("Etiket: " + query);

    j.threads.emplace_back([jp = job, mode, query, target, sort, win, lang,
                             paceMs, proxy] {
        Job& j = *jp;
        TagClient tc(proxy, lang);
        double now = (double)std::time(nullptr);
        std::map<std::string, TagVid> vids;   // id → video (arama sırasını koru)
        // hepsi goto'dan ÖNCE tanımlanır — kapsam geçişi derleme hatası vermesin
        int done = 0, noTags = 0;
        try {
            // ---- 1) video listesi topla (sayfalama: continuation) ----
            {
                std::lock_guard<std::mutex> g(j.m);
                j.statusText = mode == "trending"
                    ? "etiket: trend listesi çekiliyor…"
                    : ("etiket: '" + query + "' araması çekiliyor…");
            }
            std::string cont;
            int pages = 0;
            while ((long long)vids.size() < target && pages < 40) {
                if (j.checkpoint()) goto done;
                JsonPtr d;
                try {
                    if (mode == "trending")
                        d = tc.browse("FEtrending", cont);
                    else
                        d = tc.search(query, encodeParams(
                                 sort == "views" ? "views" :
                                 sort == "date" ? "date" : "", win), cont);
                } catch (const std::exception& e) {
                    j.log(std::string("[etiket] sayfa atlandı: ") + e.what());
                    j.pages++;
                    break;   // ağ hatasında ELDEKİYLE devam — dürüst kısmi sonuç
                }
                j.pages++;
                pages++;
                std::vector<const Json*> vr;
                d->walk("videoRenderer", vr);
                for (auto* v : vr) {
                    if ((long long)vids.size() >= target) break;
                    const Json* vid = v->get("videoId");
                    if (!vid || vids.count(vid->s)) continue;
                    TagVid tv;
                    tv.id = vid->s;
                    tv.title = jt::runsText(v->get("title"));
                    tv.author = jt::runsText(v->get("longBylineText"));
                    long long vn = 0;
                    if (jt::viewsNum(jt::runsText(v->get("viewCountText")), vn))
                        tv.views = vn;
                    std::string pub = jt::runsText(v->get("publishedTimeText"));
                    if (!pub.empty()) {
                        double age = publishedToAgeHours(pub, now);
                        if (age >= 0) tv.age_h = std::round(age * 100.0) / 100.0;
                    }
                    if (tv.views <= 0) continue;   // izlenmesi gizli → hız ölçülemez
                    vids[tv.id] = std::move(tv);
                }
                cont = nextContinuation(d.get());
                if (cont.empty()) break;
            }
            if (vids.empty()) {
                std::lock_guard<std::mutex> g(j.m);
                j.error = mode == "trending"
                    ? "trend listesi boş döndü (bölge/bağlantı) — tekrar dene"
                    : "arama sonuç yok (sorgu/bölge) — sorguyu değiştir";
                j.setState(JobState::Error);
                return;
            }

            // ---- 2) her videonun GERÇEK etiketleri (player → keywords) ----
            for (auto& [id, tv] : vids) {
                if (j.checkpoint()) goto done;
                {
                    std::lock_guard<std::mutex> g(j.m);
                    j.statusText = "etiketler çekiliyor: " +
                        std::to_string(++done) + "/" + std::to_string(vids.size()) +
                        (mode == "topic" ? " — " + query : " — trend");
                }
                JsonPtr d;
                bool ok = false;
                try {
                    d = tc.player(id);
                    ok = kunyeFromPlayerJson(d.get(), tv);
                } catch (const std::exception& e) {
                    j.log(std::string("[etiket] player atlandı: ") + id + ": " + e.what());
                }
                // yedek yol: watch sayfasındaki ytInitialPlayerResponse
                if (!ok) {
                    try {
                        ok = kunyeFromWatchPage(tc, tv);
                        if (ok) j.pages++;   // yedek yol işe yaradı
                    } catch (...) {}
                }
                if (!ok) noTags++;   // satır YİNE DE yazılır (izlenme/yaş kalır —
                                     // etiket istatistiğine katılmaz, uydurma yok)
                // JSONL satırı: analiz ucu (/api/tags/analyze) bunu okur
                JsonPtr line = Json::mkObj();
                line->set("kind", "tag_video");
                line->set("id", tv.id);
                line->set("src", mode);
                line->set("title", tv.title);
                line->set("author", tv.author);
                line->set("views", tv.views);
                if (tv.age_h >= 0) line->set("age_h", tv.age_h);
                if (!tv.tags.empty()) {
                    JsonPtr ts = Json::mkArr();
                    for (auto& t : tv.tags) ts->push(Json::mkStr(t));
                    line->set("tags", std::move(ts));
                }
                j.addLine(std::move(line), tv.id);
                jt::sleepSec(paceMs / 1000.0);
            }
        done:
            {
                std::lock_guard<std::mutex> g(j.m);
                j.finalNote = " — " + std::to_string(vids.size()) + " video" +
                    (noTags ? " · " + std::to_string(noTags) + " etiketsiz/kapalı" : "");
                j.statusText = j.userStop.load() ? "durduruldu" : "bitti" + j.finalNote;
            }
        } catch (const std::exception& e) {
            std::lock_guard<std::mutex> g(j.m);
            j.error = e.what();
            j.setState(JobState::Error);
            return;
        }
        j.setState(JobState::Done);
    });
}

// ------------------------------------------------------------- iş: analiz
// snapshot (JSONL) → etiket başına: kullanım%, medyan hız, çeşitlilik,
// DEĞER skoru, bayrak, kanıt (en iyi 2 video) + genel istatistik.
jt::JsonPtr tagScanAnalyze(const std::string& jsonlPath) {
    auto out = Json::mkObj();
    std::string data;
    try {
        data = jt::readFile(jsonlPath);
    } catch (...) {
        out->set("ok", false);
        out->set("error", "snapshot okunamadı: " + jsonlPath);
        return out;
    }

    // ---- satırları oku ----
    struct V { std::string id, title, author; long long views; double vpd; };
    std::vector<V> vids;
    std::map<std::string, std::vector<size_t>> byTag;   // etiket → video indeksleri
    size_t pos = 0, tagged = 0, withVpd = 0;
    std::vector<double> allVpd;
    while (pos < data.size()) {
        size_t nl = data.find('\n', pos);
        if (nl == std::string::npos) nl = data.size();
        std::string line = jt::trim(data.substr(pos, nl - pos));
        pos = nl + 1;
        if (line.empty()) continue;
        JsonPtr j;
        try { j = Json::parse(line); } catch (...) { continue; }
        const Json* k = j->get("kind");
        if (!k || k->s != "tag_video") continue;
        V v;
        v.id = S(j->get("id"));
        v.title = S(j->get("title"));
        v.author = S(j->get("author"));
        v.views = j->get("views") ? j->get("views")->asInt() : 0;
        const Json* age = j->get("age_h");
        double ageh = age ? age->asDbl() : -1;
        v.vpd = (ageh > 0 && v.views > 0) ? v.views / (ageh / 24.0) : 0.0;
        size_t idx = vids.size();
        vids.push_back(std::move(v));
        if (vids[idx].vpd > 0) { withVpd++; allVpd.push_back(vids[idx].vpd); }
        const Json* ts = j->get("tags");
        if (ts && ts->isArr() && !ts->arr.empty()) {
            tagged++;
            std::set<std::string> uniq;
            for (auto& t : ts->arr) {
                if (!t || !t->isStr()) continue;
                std::string tag = jt::trim(t->s);
                if (tag.empty() || !uniq.insert(tag).second) continue;
                byTag[tag].push_back(idx);
            }
        }
    }
    size_t n = vids.size();
    if (n == 0 || tagged == 0) {
        out->set("ok", false);
        out->set("error", n == 0
            ? "snapshot boş — önce ETİKET taraması çalıştır"
            : "hiçbir videoda etiket bulunamadı (özel/kapalı videolar ya da player engeli)");
        return out;
    }

    // genel medyan hız (NİŞ bayrağının ölçüsü)
    auto median = [](std::vector<double> xs) {
        if (xs.empty()) return 0.0;
        std::sort(xs.begin(), xs.end());
        size_t m = xs.size() / 2;
        return xs.size() % 2 ? xs[m] : (xs[m - 1] + xs[m]) / 2.0;
    };
    double genMedian = median(allVpd);

    // ---- etiket başına skor ----
    struct TagRow {
        std::string tag; double deger = 0, kullan = 0, medHiz = 0, ces = 0;
        long long k = 0, kanal = 0, flag = 0;   // flag: 0=nötr 1=yaygın 2=niş 3=zayıf
        std::vector<size_t> idx;
    };
    std::vector<TagRow> rows;
    rows.reserve(byTag.size());
    for (auto& [tag, idxs] : byTag) {
        TagRow r;
        r.tag = tag;
        r.k = (long long)idxs.size();
        r.kullan = 100.0 * (double)r.k / (double)tagged;
        std::set<std::string> kanal;
        std::vector<double> hiz;
        for (size_t i : idxs) {
            if (!vids[i].author.empty()) kanal.insert(vids[i].author);
            if (vids[i].vpd > 0) hiz.push_back(vids[i].vpd);
        }
        r.kanal = (long long)kanal.size();
        r.ces = r.k > 0 ? std::min(1.0, (double)r.kanal / (double)r.k) : 0.0;
        r.medHiz = median(hiz);
        r.deger = (r.kullan / 100.0) * std::log10(10.0 + r.medHiz) * r.ces;
        if (r.kullan >= 60.0) r.flag = 1;                      // YAYGIN
        else if (r.kullan >= 10.0 && r.medHiz >= genMedian && genMedian > 0) r.flag = 2;  // NİŞ
        else if (r.kullan < 5.0) r.flag = 3;                   // ZAYIF
        r.idx = idxs;
        rows.push_back(std::move(r));
    }
    std::sort(rows.begin(), rows.end(),
              [](const TagRow& a, const TagRow& b) { return a.deger > b.deger; });

    // kanıt: etiketin en hızlı 2 videosu
    auto bestTwo = [&](const TagRow& r) {
        JsonPtr arr = Json::mkArr();
        std::vector<size_t> idx = r.idx;
        std::sort(idx.begin(), idx.end(), [&](size_t a, size_t b) {
            return vids[a].vpd > vids[b].vpd;
        });
        int m = 0;
        for (size_t i : idx) {
            if (m >= 2) break;
            JsonPtr o = Json::mkObj();
            o->set("id", vids[i].id);
            o->set("title", vids[i].title);
            o->set("author", vids[i].author);
            o->set("views", vids[i].views);
            o->set("vpd", std::round(vids[i].vpd * 10.0) / 10.0);
            arr->push(std::move(o));
            m++;
        }
        return arr;
    };

    double maxDeger = rows.empty() ? 1.0 : std::max(rows[0].deger, 1e-9);
    JsonPtr arr = Json::mkArr();
    int shown = 0;
    for (auto& r : rows) {
        if (shown >= 40) break;
        JsonPtr o = Json::mkObj();
        o->set("tag", r.tag);
        o->set("k", r.k);
        o->set("kullan", std::round(r.kullan * 10.0) / 10.0);
        o->set("med_hiz", std::round(r.medHiz * 10.0) / 10.0);
        o->set("kanal", r.kanal);
        o->set("cesitlilik", std::round(r.ces * 100.0) / 100.0);
        o->set("deger", std::round(r.deger * 1000.0) / 1000.0);
        o->set("deger_pct", std::round(100.0 * r.deger / maxDeger));
        o->set("flag", r.flag);
        o->set("kanit", bestTwo(r));
        arr->push(std::move(o));
        shown++;
    }

    // "videoda kullan" kopya listesi: ilk 20 (DEĞER sıralı)
    JsonPtr copy = Json::mkArr();
    for (size_t i = 0; i < rows.size() && i < 20; i++) copy->push(Json::mkStr(rows[i].tag));

    // kanal dağılımı (çeşitlilik resmi)
    std::map<std::string, long long> chCount;
    for (auto& v : vids) if (!v.author.empty()) chCount[v.author]++;
    JsonPtr chans = Json::mkArr();
    {
        std::vector<std::pair<long long, std::string>> cs;
        for (auto& [c, n2] : chCount) cs.push_back({n2, c});
        std::sort(cs.rbegin(), cs.rend());
        for (size_t i = 0; i < cs.size() && i < 8; i++) {
            JsonPtr o = Json::mkObj();
            o->set("author", cs[i].second);
            o->set("n", cs[i].first);
            chans->push(std::move(o));
        }
    }

    out->set("ok", true);
    out->set("n_videos", (long long)n);
    out->set("n_tagged", (long long)tagged);
    out->set("n_no_tags", (long long)(n - tagged));
    out->set("n_with_vpd", (long long)withVpd);
    out->set("n_tags", (long long)byTag.size());
    out->set("gen_median_vpd", std::round(genMedian * 10.0) / 10.0);
    out->set("tags", std::move(arr));
    out->set("copy_list", std::move(copy));
    out->set("channels", std::move(chans));
    return out;
}

}  // namespace ytp
