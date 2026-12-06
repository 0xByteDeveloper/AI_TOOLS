// yt_godmod.cpp — GODMOD ENGINE panel portu (userpanel v1.6.0)
//
// Ayrı CLI aracıyla (cpp/youtube_godmod) AYNI matematik çekirdeğini
// (youtube_godmod/engine.hpp) paylaşır — panelde ne varsa CLI'da da o var.
//
// Eklenen uçlar:
//   POST /api/godmod/scan     → "godmod_scan" İŞİ (canlı satır akışı: her video
//                               bir JSONL satırı; İŞLER'de kalır, dosyaya yazılır)
//   POST /api/godmod/analyze  → snapshot (iş ID'si ya da dosya) → küme başına:
//                               eğri (beta/logC/sigma), P(top %10) tablosu,
//                               öneriler + 'işe yaramaz' bayrakları
//   POST /api/godmod/velocity → İKİ snapshot → GERÇEK Δviews (ölçüm, tahmin değil)
//
// Dürüstlük kuralları (DURUST_DENETIM.md ile aynı):
//   · ölçüm (Δviews) kesindir; olasılıklar kalibre + bayraklıdır
//   · AZ_KANIT kümesinde P üretilmez — null döner, uydurulmaz

#include "panel_core.hpp"
#include "youtube_godmod/engine.hpp"

#include <filesystem>

namespace ytp {

using gm::Row;
using gm::Engine;
using gm::PTable;
using gm::ItClient;
using gm::enrichKunye;
using gm::encodeParams;
using gm::publishedToAgeHours;
using gm::rowFromJson;
using gm::median;
using gm::quantile;
using gm::madSigma;
using gm::spearman;
using gm::pavaIsotonic;
using gm::wilsonLB;
using gm::circularHourMean;
using gm::doublingHours;
using gm::regimeOf;

// ---------------------------------------------------------------- tarama işi
void startGodmodScanJob(std::shared_ptr<Job> job) {
    Job& j = *job;
    const Json* p = j.params.get();

    std::vector<std::string> queries = PList(p, "queries");
    std::vector<std::string> windows = PList(p, "windows");
    if (windows.empty()) windows = {"today", "week", "month"};
    int perWindow = (int)std::max(3LL, std::min(40LL, PI(p, "per_window", 15)));
    bool enrich = PB(p, "enrich", true);
    double paceMs = std::max(0.0, std::min(2000.0, PD(p, "pace", 250.0)));
    std::string proxy = PS(p, "proxy");   // main.cpp applyDefaults() doldurur

    j.maxTarget = (long long)queries.size() * windows.size() * perWindow;
    j.title = "Motor: " + (queries.empty() ? "?" : queries[0]) +
              (queries.size() > 1 ? " +" + std::to_string(queries.size() - 1) : "");

    j.threads.emplace_back([jp = job, queries, windows, perWindow, enrich, paceMs, proxy] {
        Job& j = *jp;
        ItClient it(proxy);
        double now = (double)std::time(nullptr);
        std::set<std::string> seen;
        std::string curQ, curW;
        try {
            for (auto& q : queries) {
                for (auto& w : windows) {
                    if (j.checkpoint()) goto done;
                    curQ = q; curW = w;
                    {
                        std::lock_guard<std::mutex> g(j.m);
                        j.statusText = "küme: " + q + " · pencere: " + w;
                    }
                    JsonPtr d;
                    try {
                        d = it.search(q, encodeParams("", w));
                    } catch (const std::exception& e) {
                        j.log(std::string("[motor] pencere atlandı: ") + q + "/" + w +
                              ": " + e.what());
                        j.pages++;
                        continue;
                    }
                    j.pages++;
                    std::vector<const Json*> vr;
                    d->walk("videoRenderer", vr);
                    int got = 0;
                    for (auto* v : vr) {
                        if (j.checkpoint()) goto done;
                        const Json* vid = v->get("videoId");
                        if (!vid) continue;
                        if (seen.count(vid->s)) continue;
                        Row r;
                        r.cluster = q; r.window = w; r.id = vid->s; r.ts = now;
                        r.title = jt::runsText(v->get("title"));
                        r.author = jt::runsText(v->get("longBylineText"));
                        long long vn = 0;
                        if (jt::viewsNum(jt::runsText(v->get("viewCountText")), vn))
                            r.views_n = vn;
                        r.published = jt::runsText(v->get("publishedTimeText"));
                        long long ls = 0;
                        if (jt::lengthS(jt::runsText(v->get("lengthText")), ls))
                            r.length_s = ls;
                        const Json* sn = v->get("detailedMetadataSnippets");
                        if (sn && sn->isArr() && !sn->arr.empty())
                            r.snippet = jt::runsText(sn->arr[0]->get("snippetText"));
                        if (r.views_n <= 0 || r.published.empty()) continue;
                        if (enrich) {
                            try {
                                enrichKunye(it, r);
                            } catch (const std::exception&) {}
                            jt::sleepSec(paceMs / 1000.0);
                        }
                        double age = publishedToAgeHours(
                            !r.rel_date.empty() ? r.rel_date : r.published, now);
                        if (age < 0 || age > 24.0 * 400) continue;
                        r.age_h_first_seen = std::round(age * 1000.0) / 1000.0;
                        r.ts_first_seen = now;
                        seen.insert(r.id);
                        // satır: CLI ile AYNI biçim (cluster/window/id/title/...)
                        JsonPtr line = Json::mkObj();
                        line->set("kind", "video");
                        line->set("cluster", q);
                        line->set("window", w);
                        line->set("id", r.id);
                        line->set("title", r.title);
                        line->set("author", r.author);
                        if (r.views_n) line->set("views_n", r.views_n);
                        if (r.views_exact) line->set("views_exact", r.views_exact);
                        if (r.likes) line->set("likes", r.likes);
                        if (r.comment_count) line->set("comment_count", r.comment_count);
                        if (r.length_s) line->set("length_s", r.length_s);
                        if (!r.published.empty()) line->set("published", r.published);
                        if (!r.rel_date.empty()) line->set("rel_date", r.rel_date);
                        if (!r.date_text.empty()) line->set("date_text", r.date_text);
                        if (!r.snippet.empty()) line->set("snippet", r.snippet);
                        if (!r.description.empty()) line->set("description", r.description);
                        line->set("ts", r.ts);
                        line->set("ts_first_seen", r.ts_first_seen);
                        line->set("age_h_first_seen", r.age_h_first_seen);
                        j.addLine(std::move(line), r.id);
                        if (++got >= perWindow) break;
                    }
                    j.flush();
                }
            }
        done:
            {
                std::lock_guard<std::mutex> g(j.m);
                j.finalNote = seen.empty() ? "" :
                    " — " + std::to_string(seen.size()) + " tekil video";
                j.statusText = j.finalNote.empty()
                    ? (j.userStop.load() ? "durduruldu" : "bitti")
                    : "bitti" + j.finalNote;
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

// ---------------------------------------------------------------- keşif işi
// v1.6.2 KEŞİF: KONU YAZMADAN trend konuları bulma.
// Tarafsız tohumlar (harf/rakam/geometrik kelime — KONU DEĞİL) ile
// search(sort=date, date=today) → bugünün taze yüklemeleri → başlıklardan
// df tabanlı otomatik kümeleme (engine.hpp discoverClusters) → her keşfedilen
// konu için hafta araması (YouTube'un o konuda yükselttiği videolar) →
// mevcut motor matematiği (eğri/z/P) aynen uygulanır.
void startGodmodDiscoverJob(std::shared_ptr<Job> job) {
    Job& j = *job;
    const Json* p = j.params.get();
    int K = (int)std::max(3LL, std::min(10LL, PI(p, "max_clusters", 6)));
    int freshPer = (int)std::max(6LL, std::min(30LL, PI(p, "fresh_per_seed", 16)));
    int weekPer = (int)std::max(4LL, std::min(20LL, PI(p, "week_per", 10)));
    bool enrich = PB(p, "enrich", true);
    double paceMs = std::max(0.0, std::min(2000.0, PD(p, "pace", 250.0)));
    std::string proxy = PS(p, "proxy");
    // v1.7.0: DİL/BÖLGE — varsayılan TR (Türk kullanıcı Türk trendlerini görsün;
    // YouTube 'saat önce' gibi TR tarih metinleri döner, motor zaten çözer)
    std::string lang = PS(p, "lang");
    if (lang != "tr" && lang != "en") lang = "tr";

    // tarafsız tohumlar — konu seçmez, platformun bugün yükseltiği her şeyi örnekler
    // v1.7.0 KRİTİK DERS: v1.6.3'te '2026' tohumdu → o tohumdan dönen HER başlıkta
    // '2026' geçiyordu → df('2026') şişiyor → "'2026' konusunda video yap" gibi
    // ANLAMSIZ false-positive kartı (kullanıcı raporu). KURAL: tohum asla konu
    // olabilen bir kelime olmamalı — yalnız harf/rakam/geometrik boilerplate.
    // v2.1 DİL DERSİ: tek harf tohumlar YouTube'un bugünkü GLOBAL yüklemesini
    // getiriyordu (Hintçe dizi/klip kayası) — hl=tr bile bunu değiştirmiyor.
    // ÇÖZÜM: DİL AYIRCI tohumlar — dilin İŞLEV kelimeleri ('ve','bir','ile' TR'de
    // neredeyse yalnız Türkçe başlıklarda geçer) → o dilin gerçek yüklemeleri.
    static const std::vector<std::string> SEEDS_TR = {
        "ve", "bir", "ile", "için", "gibi", "sonra", "çok", "zaman",
        "1", "2", "3", "5", "10", "video", "yeni", "kısa"};
    static const std::vector<std::string> SEEDS_EN = {
        "a", "e", "i", "o", "the", "1", "2", "3", "5", "10",
        "video", "new", "shorts"};
    const std::vector<std::string>& SEEDS = (lang == "tr") ? SEEDS_TR : SEEDS_EN;
    j.maxTarget = (long long)SEEDS.size() * freshPer + (long long)K * 2 * weekPer;
    j.title = "Keşif: konu yazmadan trend bulma";

    j.threads.emplace_back([jp = job, K, freshPer, weekPer, enrich, paceMs, proxy, lang, SEEDS] {
        Job& j = *jp;
        ItClient it(proxy, lang);
        double now = (double)std::time(nullptr);
        std::set<std::string> seen;
        // hepsi goto'dan ÖNCE tanımlanır — kapsam geçişi derleme hatası vermesin
        std::vector<Row> fresh;
        std::vector<gm::DiscoveredCluster> disc;
        std::map<std::string, std::string> idTerm;
        std::vector<Row*> freshPtrs;
        try {
            // ---- 1) bugünün taze yüklemeleri (tohum aramaları) ----
            {
                std::lock_guard<std::mutex> g(j.m);
                j.statusText = "keşif: bugünün yüklemeleri taranıyor (" +
                    std::to_string(SEEDS.size()) + " tarafsız tohum)…";
            }
            for (auto& seed : SEEDS) {
                if (j.checkpoint()) goto done;
                JsonPtr d;
                try {
                    d = it.search(seed, encodeParams("date", "today"));
                } catch (const std::exception& e) {
                    j.log(std::string("[keşif] tohum atlandı: ") + seed + ": " + e.what());
                    j.pages++; continue;
                }
                j.pages++;
                std::vector<const Json*> vr;
                d->walk("videoRenderer", vr);
                int got = 0;
                for (auto* v : vr) {
                    if (j.checkpoint()) goto done;
                    const Json* vid = v->get("videoId");
                    if (!vid || seen.count(vid->s)) continue;
                    Row r;
                    r.cluster = "@kesif"; r.window = "kesif_taze";
                    r.id = vid->s; r.ts = now;
                    r.title = jt::runsText(v->get("title"));
                    r.author = jt::runsText(v->get("longBylineText"));
                    long long vn = 0;
                    if (jt::viewsNum(jt::runsText(v->get("viewCountText")), vn))
                        r.views_n = vn;
                    r.published = jt::runsText(v->get("publishedTimeText"));
                    long long ls = 0;
                    if (jt::lengthS(jt::runsText(v->get("lengthText")), ls))
                        r.length_s = ls;
                    if (r.views_n <= 0 || r.published.empty()) continue;
                    double age = publishedToAgeHours(r.published, now);
                    if (age < 0 || age > 48.0) continue;   // yalnız bugün/dün
                    r.age_h_first_seen = std::round(age * 1000.0) / 1000.0;
                    r.ts_first_seen = now;
                    seen.insert(r.id);
                    fresh.push_back(std::move(r));
                    if (++got >= freshPer) break;
                }
            }
            // ---- 2) otomatik kümeleme (başlıklardan) ----
            {
                std::lock_guard<std::mutex> g(j.m);
                j.statusText = "keşif: " + std::to_string(fresh.size()) +
                    " taze video → konular çıkarılıyor…";
            }
            for (auto& r : fresh) { gm::prepRow(r, now); freshPtrs.push_back(&r); }
            disc = gm::discoverClusters(freshPtrs, K);
            if (disc.empty()) {
                j.log("[keşif] yeterli ortak konum çıkarılamadı (taze N=" +
                    std::to_string(fresh.size()) + ") — az kanıt, uydurma yok");
            }
            // v1.7.0: KEŞİF v2.0 — 5-faktörlü şeffaf skor bileşenleri meta satırı
            // olarak snapshot'a YAZILIR (kart "NEDEN BU KONU" satırı buradan okur)
            if (!disc.empty()) {
                JsonPtr meta = Json::mkObj();
                meta->set("kind", "disc_meta");
                meta->set("engine", gm::VERSION);
                meta->set("lang", lang);
                meta->set("fresh_n", (long long)fresh.size());
                JsonPtr ts = Json::mkArr();
                for (auto& dc : disc) {
                    JsonPtr t = Json::mkObj();
                    t->set("term", dc.term);
                    t->set("df", dc.df);
                    t->set("channels", dc.channels);
                    t->set("med_vph", std::round(dc.med_vph * 10.0) / 10.0);
                    t->set("score", std::round(dc.score * 1000.0) / 1000.0);
                    t->set("f_evidence", std::round(dc.f_evidence * 1000.0) / 1000.0);
                    t->set("f_momentum", std::round(dc.f_momentum * 1000.0) / 1000.0);
                    t->set("f_specificity", std::round(dc.f_specificity * 1000.0) / 1000.0);
                    t->set("f_diversity", std::round(dc.f_diversity * 1000.0) / 1000.0);
                    t->set("ngram", dc.ngram);
                    ts->push(std::move(t));
                }
                meta->set("terms", std::move(ts));
                j.addLine(std::move(meta), "");
                j.log("[keşif v2] " + std::to_string(disc.size()) +
                    " küme · skor = kanıt × momentum × özgüllük × çeşitlilik × özgünlük");
            }
            // id → keşfedilen küme haritası
            for (auto& dc : disc)
                for (auto& id : dc.ids) idTerm[id] = dc.term;
            // taze satırları yaz (yalnız bir kümeye atanmış olanlar)
            for (auto& r : fresh) {
                auto e = idTerm.find(r.id);
                if (e == idTerm.end()) continue;   // kuyruk — analiz gürültüsü olmasın
                r.cluster = e->second;
                JsonPtr line = Json::mkObj();
                line->set("kind", "video");
                line->set("discovered", true);
                line->set("cluster", r.cluster);
                line->set("window", r.window);
                line->set("id", r.id);
                line->set("title", r.title);
                line->set("author", r.author);
                if (r.views_n) line->set("views_n", r.views_n);
                if (r.length_s) line->set("length_s", r.length_s);
                if (!r.published.empty()) line->set("published", r.published);
                line->set("ts", r.ts);
                line->set("ts_first_seen", r.ts_first_seen);
                line->set("age_h_first_seen", r.age_h_first_seen);
                j.addLine(std::move(line), r.id);
            }
            j.flush();
            // ---- 3) her keşfedilen konu için hafta + ay + yıl araması ----
            // (hafta = şu an yükselen; ay = olgun; yıl = DERİN olgun →
            //  v1.6.3: P(top%10) tablosunun kurulabilmesi için olgun bant doldurulur —
            //  dünkü taramada 6 kümenin 5'i AZ_KANIT'ta kalıyordu, bu pencere onu çözer)
            for (auto& dc : disc) {
                if (j.checkpoint()) goto done;
                for (auto& wPair : std::vector<std::pair<std::string, std::string>>{
                         {"kesif_hafta", "week"}, {"kesif_ay", "month"},
                         {"kesif_yil", "year"}}) {
                    if (j.checkpoint()) goto done;
                    const std::string& win = wPair.first;
                    {
                        std::lock_guard<std::mutex> g(j.m);
                        j.statusText = "keşif: konu derinleştiriliyor — \u201C" +
                            dc.term + "\u201D (" + win + ")";
                    }
                    JsonPtr d;
                    try {
                        d = it.search(dc.term, encodeParams("", wPair.second));
                    } catch (const std::exception& e) {
                        j.log(std::string("[keşif] arama atlandı: ") + dc.term +
                              "/" + win + ": " + e.what());
                        j.pages++; continue;
                    }
                    j.pages++;
                    std::vector<const Json*> vr;
                    d->walk("videoRenderer", vr);
                    int got = 0;
                    for (auto* v : vr) {
                        if (j.checkpoint()) goto done;
                        const Json* vid = v->get("videoId");
                        if (!vid || seen.count(vid->s)) continue;
                        Row r;
                        r.cluster = dc.term; r.window = win;
                        r.id = vid->s; r.ts = now;
                        r.title = jt::runsText(v->get("title"));
                        r.author = jt::runsText(v->get("longBylineText"));
                        long long vn = 0;
                        if (jt::viewsNum(jt::runsText(v->get("viewCountText")), vn))
                            r.views_n = vn;
                        r.published = jt::runsText(v->get("publishedTimeText"));
                        long long ls = 0;
                        if (jt::lengthS(jt::runsText(v->get("lengthText")), ls))
                            r.length_s = ls;
                        if (r.views_n <= 0 || r.published.empty()) continue;
                        if (enrich) {
                            try { enrichKunye(it, r); } catch (const std::exception&) {}
                            jt::sleepSec(paceMs / 1000.0);
                        }
                        double age = publishedToAgeHours(
                            !r.rel_date.empty() ? r.rel_date : r.published, now);
                        if (age < 0 || age > 24.0 * 400) continue;
                        r.age_h_first_seen = std::round(age * 1000.0) / 1000.0;
                        r.ts_first_seen = now;
                        seen.insert(r.id);
                        JsonPtr line = Json::mkObj();
                        line->set("kind", "video");
                        line->set("discovered", true);
                        line->set("cluster", dc.term);
                        line->set("window", r.window);
                        line->set("id", r.id);
                        line->set("title", r.title);
                        line->set("author", r.author);
                        if (r.views_n) line->set("views_n", r.views_n);
                        if (r.views_exact) line->set("views_exact", r.views_exact);
                        if (r.likes) line->set("likes", r.likes);
                        if (r.length_s) line->set("length_s", r.length_s);
                        if (!r.published.empty()) line->set("published", r.published);
                        if (!r.rel_date.empty()) line->set("rel_date", r.rel_date);
                        if (!r.date_text.empty()) line->set("date_text", r.date_text);
                        line->set("ts", r.ts);
                        line->set("ts_first_seen", r.ts_first_seen);
                        line->set("age_h_first_seen", r.age_h_first_seen);
                        j.addLine(std::move(line), r.id);
                        if (++got >= weekPer) break;
                    }
                    j.flush();
                }
            }
        done:
            {
                std::lock_guard<std::mutex> g(j.m);
                j.finalNote = disc.empty() ? ""
                    : " — " + std::to_string(disc.size()) + " konu keşfedildi";
                j.statusText = j.finalNote.empty()
                    ? (j.userStop.load() ? "durduruldu" : "bitti")
                    : "bitti" + j.finalNote;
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

// ------------------------------------------------------------ analiz çekirdeği
static JsonPtr godmodAnalyzeFile(const std::string& jsonlPath, int limit) {
    std::vector<Row> rows;
    {
        std::ifstream f(jsonlPath);
        if (!f) {
            JsonPtr e = Json::mkObj();
            e->set("ok", false);
            e->set("error", "dosya okunamadı: " + jsonlPath);
            return e;
        }
        std::string line;
        while (std::getline(f, line)) {
            line = jt::trim(line);
            if (line.empty()) continue;
            JsonPtr jx = Json::parse(line);
            if (jx && jx->isObj()) rows.push_back(rowFromJson(jx.get()));
        }
    }
    double now = (double)std::time(nullptr);
    for (auto& r : rows) gm::prepRow(r, now);
    std::map<std::string, std::vector<Row*>> clusters;
    {
        std::map<std::string, std::vector<Row*>> cl;
        gm::groupClusters(rows, cl);
        clusters = std::move(cl);
    }
    if (clusters.empty()) {
        JsonPtr e = Json::mkObj();
        e->set("ok", false);
        e->set("error", "kullanılabilir satır yok (yaş/izlenme eksik?)");
        return e;
    }
    JsonPtr out = Json::mkObj();
    out->set("ok", true);
    out->set("rows", (long long)rows.size());
    out->set("clusters_n", (long long)clusters.size());
    JsonPtr clArr = Json::mkArr();
    for (auto& kv : clusters) {
        Engine eng(kv.second);
        PTable T = eng.probTable();
        JsonPtr c = Json::mkObj();
        c->set("cluster", kv.first);
        c->set("n", (long long)kv.second.size());
        // eğri parametreleri
        JsonPtr st = Json::mkObj();
        if (!std::isnan(eng.beta)) {
            st->set("beta", eng.beta);
            st->set("logC", eng.logC);
            st->set("sigma", eng.sigma);
        } else {
            st->set("beta", Json::mkNull());
        }
        c->set("curve", std::move(st));
        // P tablosu
        if (T.ok) {
            JsonPtr tb = Json::mkObj();
            tb->set("mature_n", T.mature_n);
            tb->set("n_top", T.n_top);
            JsonPtr bins = Json::mkArr();
            for (auto& b : T.bins) {
                JsonPtr bb = Json::mkObj();
                bb->set("z_lo", b.z_lo);
                bb->set("z_hi", b.z_hi);
                bb->set("n", b.n);
                bb->set("top", b.top);
                bb->set("p", b.p);
                bins->push(std::move(bb));
            }
            tb->set("bins", std::move(bins));
            c->set("ptable", std::move(tb));
        } else {
            c->set("ptable", Json::mkNull());   // AZ_KANIT — uydurma yok
        }
        // öneriler (bayraklılar dahil, UI ayırır)
        JsonPtr recs = eng.recommendJson(limit);
        c->set("recommend", std::move(recs));
        clArr->push(std::move(c));
    }
    out->set("clusters", std::move(clArr));
    return out;
}

// ------------------------------------------------------------ API uçları
// (iş→dosya çözümlemesi main.cpp'te yapılır — JobManager oradadır)

jt::JsonPtr godmodAnalyze(const std::string& jsonlPath, int limit) {
    return godmodAnalyzeFile(jsonlPath, limit);
}

// ------------------------------------------------------------ KEŞİF EYLEM PLANI
// v1.6.2: keşif işinin ürettiği snapshot'ı okur → küme başına ISI + ÖNERİ +
// KANIT + yayın saatleri + SON TARİH döner. "ŞUNU YAP" çıktısının tamamı
// ölçülebilir veriden türer — uydurma yok: P tablosu yoksa P yazılmaz.
jt::JsonPtr godmodDiscover(const std::string& jsonlPath) {
    std::vector<Row> rows;
    // v1.7.0: keşif meta satırları (kind=disc_meta) — 5-faktörlü skor
    // bileşenlerini kartta "NEDEN BU KONU" olarak göstermek için okunur
    JsonPtr discMeta;
    {
        std::ifstream f(jsonlPath);
        if (!f) {
            JsonPtr e = Json::mkObj();
            e->set("ok", false);
            e->set("error", "dosya okunamadı: " + jsonlPath);
            return e;
        }
        std::string line;
        while (std::getline(f, line)) {
            line = jt::trim(line);
            if (line.empty()) continue;
            JsonPtr jx = Json::parse(line);
            if (jx && jx->isObj()) {
                const Json* kd = jx->get("kind");
                if (kd && kd->s == "disc_meta") {
                    discMeta = std::move(jx);
                    continue;
                }
                Row r = rowFromJson(jx.get());
                if (r.id.empty()) continue;   // diğer meta satırları analiz dışı
                rows.push_back(std::move(r));
            }
        }
    }
    // terim → skor bileşenleri haritası
    std::map<std::string, const Json*> discByTerm;
    if (discMeta) {
        const Json* ts = discMeta->get("terms");
        if (ts && ts->isArr())
            for (auto& tV : ts->arr) {
                const Json* t = tV ? tV.get() : nullptr;
                if (!t || !t->get("term")) continue;
                discByTerm[t->get("term")->s] = t;
            }
    }
    double now = (double)std::time(nullptr);
    for (auto& r : rows) gm::prepRow(r, now);
    std::map<std::string, std::vector<Row*>> clusters;
    gm::groupClusters(rows, clusters);
    JsonPtr out = Json::mkObj();
    out->set("ok", true);
    out->set("rows", (long long)rows.size());
    out->set("generated", now);
    out->set("deadline_epoch", now + gm::HORIZON_H * 3600.0);   // öneri ufku: 7 gün (saat→sn)
    if (discMeta) out->set("disc_meta", discMeta->clone());   // v1.7.0: keşif v2.0 kanıtı
    if (clusters.empty()) {
        out->set("clusters_n", 0LL);
        out->set("clusters", Json::mkArr());
        return out;
    }
    struct Cls { double heat; JsonPtr o; };
    std::vector<Cls> ranked;
    for (auto& kv : clusters) {
        Engine eng(kv.second);
        PTable T = eng.probTable();
        long long nFresh = 0, nWeek = 0, nMonth = 0, nYear = 0;
        for (auto* r : kv.second) {
            if (r->window == "kesif_taze") nFresh++;
            else if (r->window == "kesif_ay") nMonth++;
            else if (r->window == "kesif_yil") nYear++;
            else nWeek++;
        }
        // ISI (şeffaf iki bileşen + birleşik): kümenin kendi eğrisinin üstünde
        // ne kadar ortalamada olduğu (mean z) + mutlak hızı (log10 vph/sa)
        double meanZ = 0; int nz = 0;
        for (auto* r : kv.second)
            if (r->has_z) { meanZ += r->_z; nz++; }
        meanZ = nz ? meanZ / nz : 0.0;
        double vph = eng.medianVph();
        double heat = meanZ + (vph > 0 ? std::log10(vph) : 0.0);
        JsonPtr c = Json::mkObj();
        c->set("term", kv.first);
        // v1.7.0: 5-faktörlü keşif skoru kartta şeffaf gösterilir
        auto dm = discByTerm.find(kv.first);
        if (dm != discByTerm.end()) c->set("disc", dm->second->clone());
        c->set("n", (long long)kv.second.size());
        c->set("n_fresh", nFresh);
        c->set("n_week", nWeek);
        c->set("n_month", nMonth);
        c->set("n_year", nYear);   // v1.6.3: derin olgun pencere (P tablosu için)
        c->set("category", gm::gmCategoryWord(kv.first));   // kategori kelimesi mi
        c->set("heat", std::round(heat * 1000.0) / 1000.0);
        c->set("heat_mean_z", std::round(meanZ * 100.0) / 100.0);
        c->set("heat_vph", std::round(vph * 10.0) / 10.0);
        JsonPtr st = Json::mkObj();
        if (!std::isnan(eng.beta)) {
            st->set("beta", eng.beta);
            st->set("logC", eng.logC);
            st->set("sigma", eng.sigma);
            if (!std::isnan(eng.betaSe)) {          // v1.0.2: jackknife β güven aralığı
                st->set("beta_se", eng.betaSe);
                st->set("beta_ci_lo", eng.beta - 1.96 * eng.betaSe);
                st->set("beta_ci_hi", eng.beta + 1.96 * eng.betaSe);
            }
        } else st->set("beta", Json::mkNull());
        c->set("curve", std::move(st));
        c->set("regime", gm::regimeOf(eng.beta));       // v1.0.2: PATLAMA/BUYUME/...
        double medAge = 0;                                // medyan yaş (katlanma için)
        {
            std::vector<double> ages;
            for (auto* r : kv.second) ages.push_back(r->_age_h);
            medAge = ages.empty() ? 0 : gm::median(ages);
        }
        double dblH = gm::doublingHours(eng.beta, medAge);
        if (!std::isnan(dblH))
            c->set("doubling_hours", std::round(dblH * 10.0) / 10.0);   // v1.0.2
        if (T.ok) {
            JsonPtr tb = Json::mkObj();
            tb->set("mature_n", T.mature_n);
            tb->set("n_top", T.n_top);
            c->set("ptable", std::move(tb));
        } else c->set("ptable", Json::mkNull());
        // KANIT: en yüksek skorlu 3 video + her birinin P(top%10) + bayraklar
        JsonPtr ev = eng.recommendJson(3);
        for (auto& eV : ev->arr) {
            Json* o = eV.get();
            const std::string id = o->get("id") ? o->get("id")->asStr() : "";
            for (auto* r : kv.second)
                if (r->id == id && r->has_z) {
                    if (T.ok) o->set("p_top10", T.pFor(r->_z));
                    o->set("publish_epoch",
                           std::round(now - r->_age_h * 3600.0));   // UI yerel saate çevirir
                    // v1.0.2: beğeni kalitesi — Wilson %95 alt sınır
                    if (r->likes > 0 && r->_views > 0) {
                        double wl = gm::wilsonLB(r->likes, r->_views);
                        o->set("wilson_lb", std::round(wl * 10000.0) / 10000.0);
                        o->set("likes", r->likes);
                    }
                    break;
                }
        }
        c->set("evidence", std::move(ev));
        // yayın saatleri (yerel saat UI'da hesaplanır — sunucu saat dilimi bilmez)
        JsonPtr hrs = Json::mkArr();
        int hn = 0;
        for (auto* r : kv.second) {
            if (hn++ >= 40) break;
            hrs->push(Json::mkDbl(now - r->_age_h * 3600.0));
        }
        c->set("publish_epochs", std::move(hrs));
        // küme bayrağı: az kanıt → P yazılmaz, uyarı verilir
        JsonPtr fl = Json::mkArr();
        if (!T.ok) fl->push(Json::mkStr("AZ_KANIT_P_yazilmadi"));
        if (!std::isnan(eng.sigma) && eng.sigma > 1.2)
            fl->push(Json::mkStr("GURULTULU_KUME"));
        c->set("flags", std::move(fl));
        ranked.push_back({heat, std::move(c)});
    }
    std::sort(ranked.begin(), ranked.end(),
              [](auto& a, auto& b) { return a.heat > b.heat; });
    JsonPtr clArr = Json::mkArr();
    for (auto& c : ranked) clArr->push(std::move(c.o));
    out->set("clusters_n", (long long)ranked.size());
    out->set("clusters", std::move(clArr));
    return out;
}

jt::JsonPtr godmodVelocity(const Json* p, const std::string& jobsDirPath) {
    std::string a = PS(p, "a"), b = PS(p, "b");
    auto resolve = [&](std::string f, std::string& out) -> bool {
        if (f.empty()) return false;
        if (f.find('/') == std::string::npos) { out = jobsDirPath + "/" + f; return true; }
        out = f; return true;
    };
    std::string pa, pb;
    if (!resolve(a, pa) || !resolve(b, pb)) {
        JsonPtr e = Json::mkObj();
        e->set("ok", false);
        e->set("error", "a ve b (iki snapshot dosyası) verin");
        return e;
    }
    struct Snap { double ts; long long views; };
    std::map<std::string, Snap> first, last;
    for (auto& path : {pa, pb}) {
        std::ifstream f(path);
        if (!f) {
            JsonPtr e = Json::mkObj();
            e->set("ok", false);
            e->set("error", "oku yok: " + path);
            return e;
        }
        std::string line;
        while (std::getline(f, line)) {
            line = jt::trim(line);
            if (line.empty()) continue;
            JsonPtr jx = Json::parse(line);
            if (!jx || !jx->isObj()) continue;
            Row r = rowFromJson(jx.get());
            long long v = r.views_exact ? r.views_exact : r.views_n;
            if (v <= 0 || r.ts <= 0) continue;
            Snap s{r.ts, v};
            if (!first.count(r.id) || s.ts < first[r.id].ts) first[r.id] = s;
            if (!last.count(r.id) || s.ts >= last[r.id].ts) last[r.id] = s;
        }
    }
    JsonPtr arr = Json::mkArr();
    struct VRow { std::string id, title; double vph, h; long long d, v0, v1; };
    std::vector<VRow> vr;
    std::map<std::string, std::string> titles;
    {
        std::ifstream f(pa);
        std::string line;
        while (std::getline(f, line)) {
            JsonPtr jx = Json::parse(line);
            if (jx && jx->get("id") && jx->get("title"))
                titles[jx->get("id")->asStr()] = jx->get("title")->asStr();
        }
    }
    for (auto& kv : first) {
        if (!last.count(kv.first)) continue;
        double dh = (last[kv.first].ts - kv.second.ts) / 3600.0;
        if (dh < 0.05) continue;
        long long v0 = kv.second.views, v1 = last[kv.first].views;
        if (v1 < v0) continue;
        vr.push_back({kv.first, titles.count(kv.first) ? titles[kv.first] : "",
                      (double)(v1 - v0) / dh, dh, v1 - v0, v0, v1});
    }
    std::sort(vr.begin(), vr.end(), [](auto& x, auto& y) { return x.vph > y.vph; });
    for (auto& r : vr) {
        JsonPtr o = Json::mkObj();
        o->set("id", r.id);
        o->set("title", r.title);
        o->set("hours", std::round(r.h * 100.0) / 100.0);
        o->set("views_0", r.v0);
        o->set("views_1", r.v1);
        o->set("delta", r.d);
        o->set("vph", std::round(r.vph * 10.0) / 10.0);
        o->set("url", "https://youtu.be/" + r.id);
        arr->push(std::move(o));
    }
    JsonPtr out = Json::mkObj();
    out->set("ok", true);
    out->set("pairs", (long long)vr.size());
    out->set("rows", std::move(arr));
    return out;
}

// snapshot dosyalarını listele (iş dizinindeki *_motor / godmod işleri)
jt::JsonPtr godmodList(const std::string& jobsDirPath) {
    JsonPtr out = Json::mkObj();
    out->set("ok", true);
    JsonPtr arr = Json::mkArr();
    try {
        for (auto& e : std::filesystem::directory_iterator(jobsDirPath)) {
            std::string fn = e.path().filename().string();
            if (fn.size() < 6 || fn.substr(fn.size() - 6) != ".jsonl") continue;
            // motor işi mi? satırlarında "cluster" alanı var — ilk satıra bak
            std::ifstream f(e.path());
            std::string line;
            if (!std::getline(f, line)) continue;
            if (line.find("\"cluster\"") == std::string::npos) continue;
            JsonPtr jx = Json::parse(line);
            if (!jx) continue;
            JsonPtr o = Json::mkObj();
            o->set("file", e.path().filename().string());
            o->set("ts", jx->get("ts") ? jx->get("ts")->asDbl() : 0.0);
            arr->push(std::move(o));
        }
    } catch (...) {}
    out->set("files", std::move(arr));
    return out;
}

// ------------------------------------------------------------ MOTOR SAĞLAMASI
// v1.6.3: /api/godmod/selftest — panel İÇİNDE çalışır, ağ YOK, deterministik
// (sabit tohum). Kullanıcı "sağlamasını yap" dediğinde butona basar: motorun
// matematiği SENTETİK ZEMİN (bilinen gerçek) ile denetlenir. CLI (youtube_godmod
// selftest) ile AYNI çekirdeği (engine.hpp) sınar.
static double sfxRnd(unsigned& s) {
    s = s * 1664525u + 1013904223u;
    return (double)s / 4294967296.0;
}
static double sfxGauss(unsigned& s) {
    double u1 = std::max(1e-9, sfxRnd(s)), u2 = sfxRnd(s);
    return std::sqrt(-2.0 * std::log(u1)) * std::cos(6.28318530717958647692 * u2);
}
// bilinen eğri + gizli kalite z_i (sabit) + log-normal gürültü → satır üret
static std::vector<gm::Row> synRows(unsigned seed, int n, double beta, double logC,
                                    double sigma, double ageLo, double ageHi) {
    std::vector<gm::Row> rs;
    unsigned s = seed;
    for (int i = 0; i < n; i++) {
        double age = std::exp(sfxRnd(s) * std::log(ageHi / ageLo)) * ageLo;
        double z = sfxGauss(s);                     // gizli kalite (sabit)
        double views = std::pow(10.0, logC + beta * std::log10(age) + z * sigma);
        gm::Row r;
        r.cluster = "syn"; r.id = "SY" + std::to_string(seed) + "_" + std::to_string(i);
        r.title = "sentetik " + std::to_string(i);
        r.views_exact = (long long)std::max(10.0, views);
        r._views = r.views_exact; r._age_h = age; r.ok = true;
        r._true_noise = z * sigma;
        rs.push_back(std::move(r));
    }
    return rs;
}

jt::JsonPtr godmodSelftest() {
    JsonPtr out = jt::Json::mkObj();
    JsonPtr checks = jt::Json::mkArr();
    int passN = 0, total = 0;
    auto add = [&](const char* name, bool ok, const std::string& det = "") {
        total++;
        if (ok) passN++;
        JsonPtr c = jt::Json::mkObj();
        c->set("name", name);
        c->set("ok", ok);
        if (!det.empty()) c->set("detail", det);
        checks->push(std::move(c));
    };
    auto f2 = [](double x) {
        std::ostringstream o; o << std::fixed << std::setprecision(3) << x; return o.str();
    };

    // ---- A) eğri geri kazanımı (bilinen gerçek: β=0.75, logC=1.6, σ=0.4) ----
    auto syn = synRows(42, 150, 0.75, 1.6, 0.40, 1.0, 24.0 * 90.0);
    std::vector<gm::Row*> ptrs;
    for (auto& r : syn) ptrs.push_back(&r);
    Engine eng(ptrs);
    add("Theil-Sen β geri kazanımı (0.75 ± 0.13)",
        !std::isnan(eng.beta) && std::fabs(eng.beta - 0.75) < 0.13,
        "β̂=" + f2(eng.beta));
    add("logC geri kazanımı (1.6 ± 0.24)",
        !std::isnan(eng.logC) && std::fabs(eng.logC - 1.6) < 0.24,
        "logĈ=" + f2(eng.logC));
    std::vector<double> zs;
    for (auto* r : eng.rows) zs.push_back(r->_z);
    add("z medyanı ≈ 0", std::fabs(median(zs)) < 0.1, f2(median(zs)));
    double zsig = madSigma(zs);
    add("z MAD-σ ≈ 1.0", std::fabs(zsig - 1.0) < 0.1, f2(zsig));
    add("motor σ gürültüyü yakalar (0.30..0.85)",
        eng.sigma > 0.30 && eng.sigma < 0.85, "σ̂=" + f2(eng.sigma));
    // çok tohum: 12 tohum × 4 β → |sapma| istatistiği
    {
        double sumAbs = 0, maxAbs = 0; int n = 0;
        const double BETAS[4] = {0.45, 0.75, 1.05, 1.40};
        for (int b = 0; b < 4; b++)
            for (int sd = 1; sd <= 3; sd++) {
                auto rs = synRows(100 + sd * 7 + b, 60, BETAS[b], 2.0, 0.40, 1.0, 2160.0);
                std::vector<gm::Row*> pp;
                for (auto& r : rs) pp.push_back(&r);
                Engine e2(pp);
                if (std::isnan(e2.beta)) continue;
                double d = std::fabs(e2.beta - BETAS[b]);
                sumAbs += d; maxAbs = std::max(maxAbs, d); n++;
            }
        add("ÇOK TOHUM β sapması: ort < 0.10, maks < 0.25 (12 küme)",
            n >= 10 && sumAbs / n < 0.10 && maxAbs < 0.25,
            "n=" + std::to_string(n) + " ort=" + f2(sumAbs / n) + " maks=" + f2(maxAbs));
    }

    // ---- B) P(top%10) kalibrasyonu — sentetik zeminde gerçek oran ----
    // genç video (1..167h) olgunlaşınca (age+168) kendi bandında top%10'a
    // giriyor mu → bin başına GERÇEK oran vs motor P'si
    {
        const double BETA = 0.75, LOGC = 1.6, SIG = 0.40;
        const double OBS = 0.20;   // gözlem gürültüsü
        unsigned s = 777;
        std::vector<gm::Row> all;
        std::vector<double> youngIdx;          // genç satırların konumu
        for (int i = 0; i < 1500; i++) {       // genç
            double age = 1.0 + sfxRnd(s) * 166.0;
            double z = sfxGauss(s) + OBS * sfxGauss(s) / SIG;
            double views = std::pow(10.0, LOGC + BETA * std::log10(age) + z * SIG);
            gm::Row r;
            r.cluster = "cal"; r.id = "YG" + std::to_string(i);
            r.title = "g"; r.views_exact = (long long)std::max(10.0, views);
            r._views = r.views_exact; r._age_h = age; r.ok = true;
            all.push_back(std::move(r));
            youngIdx.push_back((double)(all.size() - 1));
        }
        for (int i = 0; i < 1200; i++) {       // olgun (motor P tablosu bunlardan)
            double age = std::exp(sfxRnd(s) * std::log(2000.0 / 168.0)) * 168.0;
            double z = sfxGauss(s) + OBS * sfxGauss(s) / SIG;
            double views = std::pow(10.0, LOGC + BETA * std::log10(age) + z * SIG);
            gm::Row r;
            r.cluster = "cal"; r.id = "OG" + std::to_string(i);
            r.title = "o"; r.views_exact = (long long)std::max(10.0, views);
            r._views = r.views_exact; r._age_h = age; r.ok = true;
            all.push_back(std::move(r));
        }
        std::vector<gm::Row*> ap;
        for (auto& r : all) ap.push_back(&r);
        Engine ce(ap);
        PTable T = ce.probTable();
        add("P tablosu kurulabildi (mature≥8)", T.ok,
            "mature=" + std::to_string(T.mature_n));
        if (T.ok) {
            bool monotone = true;
            for (size_t i = 1; i < T.bins.size(); i++)
                if (T.bins[i].p < T.bins[i - 1].p - 0.02) monotone = false;
            add("P tablosu monoton (izotonik)", monotone);
            // band-1 (168..336h) eşiği: motorun olgun bandındaki top%10
            std::vector<double> band1;
            for (auto* r : ce.rows)
                if (r->_age_h >= 168 && r->_age_h < 336) band1.push_back((double)r->_views);
            double thr = quantile(band1, 0.90);
            // ZEMİN süreci — motorun KALICILIK varsayımı stres altında:
            // bugünkü z, 7 gün sonra hafif kayar (0.95) + bağımsız sürüklenme
            // (0.30·σ). Sıfır sürüklenme motorun tasarım varsayımıdır; burada
            // bilinçli olarak gürültü eklenir — Laplace/PAVA/binleme hattının
            // kalibre kalıp kalmadığı ölçülür. GERÇEK YouTube kalıcılığı bu
            // zeminin altındaysa P iyimser kalabilir — bunu ölçmenin yolu
            // TAHMİN DEFTERİ'dir (gerçek dünya TUTTU/TUTMADI takibi).
            const double SIG_TOT = std::sqrt(SIG * SIG + OBS * OBS);
            std::map<int, std::pair<int, int>> binHt;   // bin → {hit, n}
            for (double di : youngIdx) {
                gm::Row* r = ap[(size_t)di];
                if (!r->has_z) continue;
                double zFinal = 0.95 * r->_z + 0.30 * sfxGauss(s);
                double finAge = r->_age_h + 168.0;
                double finViews = std::pow(10.0, LOGC + BETA * std::log10(finAge)
                                              + zFinal * SIG_TOT);
                int b = -1;
                for (int i = 0; i < (int)T.bins.size(); i++)
                    if (r->_z >= T.bins[i].z_lo && r->_z < T.bins[i].z_hi) b = i;
                if (b < 0) continue;
                binHt[b].second++;
                if (finViews >= thr) binHt[b].first++;
            }
            double maxAbs = 0; int nGood = 0;
            std::string perBin;
            for (auto& kv : binHt) {
                if (kv.second.second < 60) continue;   // seyrek bin değerlendirmeye girmez
                double pReal = (double)kv.second.first / (double)kv.second.second;
                double zMid = (T.bins[kv.first].z_lo + T.bins[kv.first].z_hi) / 2.0;
                double pEngine = T.pFor(zMid);
                if (std::isnan(pEngine)) continue;
                maxAbs = std::max(maxAbs, std::fabs(pReal - pEngine));
                nGood++;
                char bz[32];
                std::snprintf(bz, sizeof bz, "%.2f", T.bins[kv.first].z_lo);
                perBin += std::string("z") + bz + ": motor %" +
                          std::to_string((int)std::round(pEngine * 100)) + " vs gerçek %" +
                          std::to_string((int)std::round(pReal * 100)) + "  ";
            }
            add("P(top%10) KALİBRASYON — zemin: motorun kalıcılık varsayımı (z·0.95 + 0.3σ sürüklenme): |motor−gerçek| < 0.15",
                nGood >= 4 && maxAbs < 0.15,
                "en büyük sapma=" + f2(maxAbs) + " · " + perBin);
        }
    }

    // ---- C) sıralama: skor ↔ gizli gerçek ----
    {
        std::vector<double> sc, truth;
        for (auto* r : eng.rows) {
            double s2;
            if (eng.score(*r, s2)) { sc.push_back(s2); truth.push_back(r->_true_noise); }
        }
        double rho = 0;
        bool spOk = spearman(sc, truth, rho);
        add("skor ↔ gerçek kalite Spearman > 0.6",
            spOk && rho > 0.6, "ρ=" + f2(rho));
    }

    // ---- D) v1.0.2 formülleri ----
    add("Wilson LB sırası: (0,10)<(1,10)<(10,10)",
        wilsonLB(0, 10) < wilsonLB(1, 10) && wilsonLB(1, 10) < wilsonLB(10, 10),
        f2(wilsonLB(1, 10)));
    add("Wilson LB %50 oranda küçük n'yi cezalar: (2,4)<(50,100)",
        wilsonLB(2, 4) < wilsonLB(50, 100),
        f2(wilsonLB(2, 4)) + " < " + f2(wilsonLB(50, 100)));
    {
        auto m1 = circularHourMean({23, 1});
        add("Dairesel ortalama: 23:00+01:00 → gece yarısı (aritmetik ≠ 12:00)",
            !std::isnan(m1.first) && std::fabs(m1.first) < 0.6 && m1.second > 0.85,
            "m=" + f2(m1.first) + " R=" + f2(m1.second));
        auto m2 = circularHourMean({6, 7, 8});
        add("Dairesel ortalama: {6,7,8} → ≈7", std::fabs(m2.first - 7.0) < 0.6,
            "m=" + f2(m2.first) + " R=" + f2(m2.second));
        auto m3 = circularHourMean({0, 6, 12, 18});
        add("Dairesel yoğunluk R: dağınık saatler → R<0.15", m3.second < 0.15,
            "R=" + f2(m3.second));
    }
    add("Katlanma: β=1 → yaşı birebir ikiye katlar (t=100 → 100s)",
        std::fabs(doublingHours(1.0, 100.0) - 100.0) < 0.01,
        f2(doublingHours(1.0, 100.0)) + "s");
    add("Katlanma: β=0.75, t=100 → 151.98s (kapalı formül)",
        std::fabs(doublingHours(0.75, 100.0) - 151.98) < 0.01,
        f2(doublingHours(0.75, 100.0)));
    add("Rejim: β eşikleri 1.15/0.85/0.50",
        !strcmp(regimeOf(1.30), "PATLAMA") && !strcmp(regimeOf(0.90), "BUYUME")
            && !strcmp(regimeOf(0.60), "YAVASLAMA") && !strcmp(regimeOf(0.30), "DURAGAN"),
        std::string(regimeOf(1.30)) + "/" + regimeOf(0.90) + "/"
            + regimeOf(0.60) + "/" + regimeOf(0.30));
    {
        // jackknife kapsama: 40 küme, gerçek β CI içinde mi (%80+)
        int cover = 0, n = 0;
        for (int t = 0; t < 40; t++) {
            auto rs = synRows(500 + t * 13, 60, 0.85, 1.8, 0.45, 1.0, 2160.0);
            std::vector<gm::Row*> pp;
            for (auto& r : rs) pp.push_back(&r);
            Engine e3(pp);
            if (std::isnan(e3.beta) || std::isnan(e3.betaSe) || e3.betaSe <= 0) continue;
            n++;
            if (0.85 >= e3.beta - 1.96 * e3.betaSe && 0.85 <= e3.beta + 1.96 * e3.betaSe)
                cover++;
        }
        add("Jackknife β güven aralığı kapsaması ≥ %75 (nominal %95, medyan-fit)",
            n >= 30 && (double)cover / (double)n >= 0.75,
            "kapsama %" + std::to_string((int)std::round(100.0 * cover / std::max(1, n)))
                + " (" + std::to_string(cover) + "/" + std::to_string(n) + ")");
    }
    // β BELİRSİZ bayrağı: gürültülü küçük küme
    {
        auto rs = synRows(313, 16, 0.10, 1.5, 2.20, 1.0, 240.0);   // düz + çok gürültülü
        std::vector<gm::Row*> pp;
        for (auto& r : rs) pp.push_back(&r);
        Engine e4(pp);
        bool hasFlag = false;
        for (auto* r : e4.rows) {
            if (std::isnan(e4.beta) || std::isnan(e4.betaSe)) break;
            for (auto& f : e4.flags(*r))
                if (f.find("BETA_BELIRSIZ") != std::string::npos) hasFlag = true;
            break;   // küme bayrağı yeter
        }
        add("BETA_BELIRSIZ bayrağı (β anlamsızsa uyarı)", hasFlag,
            "β=" + (std::isnan(e4.beta) ? "NaN" : f2(e4.beta))
                + " se=" + (std::isnan(e4.betaSe) ? "NaN" : f2(e4.betaSe)));
    }

    // ---- E) KEŞİF v2.0 kümeleme + param/yas/pava/dedektör ----
    {
        std::vector<gm::Row> fresh;
        unsigned s = 999;
        for (int i = 0; i < 6; i++) {
            gm::Row r; r.cluster = "@k"; r.window = "kesif_taze";
            r.id = "D" + std::to_string(i); r.title = "Abu Dhabi Grand Prix Race Highlights 2026";
            r.author = "kanal" + std::to_string(i % 3);   // v2.0: ≥2 kanal şartı
            r.views_exact = 10000 + i; r._views = r.views_exact; r._age_h = 5 + i;
            r.ok = true; fresh.push_back(r);
        }
        for (int i = 0; i < 5; i++) {
            gm::Row r; r.cluster = "@k"; r.window = "kesif_taze";
            r.id = "E" + std::to_string(i); r.title = "Abu Dhabi GP race reaction f1";
            r.author = "kanal" + std::to_string(i % 3);
            r.views_exact = 20000 + i; r._views = r.views_exact; r._age_h = 7 + i;
            r.ok = true; fresh.push_back(r);
        }
        for (int i = 0; i < 25; i++) {
            gm::Row r; r.cluster = "@k"; r.window = "kesif_taze";
            r.id = "X" + std::to_string(i);
            r.title = "random vlog day " + std::to_string((int)(sfxRnd(s) * 1000));
            r.author = "kanal" + std::to_string(i % 7);
            r.views_exact = 100 + i; r._views = r.views_exact;
            r._age_h = 1 + sfxRnd(s) * 40; r.ok = true; fresh.push_back(r);
        }
        std::vector<gm::Row*> fp;
        for (auto& r : fresh) fp.push_back(&r);
        auto disc = gm::discoverClusters(fp, 3);
        bool foundAbu = false;
        for (auto& d : disc)
            if (d.term.find("abu") != std::string::npos) foundAbu = true;
        add("KEŞİF v2: sentetik başlıklardan 'abu dhabi' öbeği çıkar (3-gram + kırpma)",
            foundAbu, disc.empty() ? "küme yok" : "ilk küme: \"" + disc[0].term +
                "\" (df=" + std::to_string(disc[0].df) +
                ", kanal=" + std::to_string(disc[0].channels) + ")");
        bool catOk = false;
        {
            // 'music' kümesi: öbekler seyrek kalsın (df<3) → unigram 'music'
            // kazansın → KATEGORİ bayrağı görünür olsun
            const char* MT[6] = {"music video", "music mix", "music playlist",
                                 "music 2026 hits", "music chill", "music party"};
            std::vector<gm::Row> mf;
            for (int i = 0; i < 6; i++) {
                gm::Row r; r.cluster = "@k"; r.window = "kesif_taze";
                r.id = "M" + std::to_string(i); r.title = MT[i];
                r.author = "kanal" + std::to_string(i % 3);   // v2.0: ≥2 kanal şartı
                r.views_exact = 5000 + i; r._views = r.views_exact; r._age_h = 3 + i; r.ok = true;
                mf.push_back(r);
            }
            for (int i = 0; i < 20; i++) {
                gm::Row r; r.cluster = "@k"; r.window = "kesif_taze";
                r.id = "Y" + std::to_string(i);
                r.title = "vlog " + std::to_string(i) + " day trip";
                r.author = "kanal" + std::to_string(i % 5);
                r.views_exact = 100 + i; r._views = r.views_exact; r._age_h = 2 + i; r.ok = true;
                mf.push_back(r);
            }
            std::vector<gm::Row*> mp;
            for (auto& r : mf) mp.push_back(&r);
            auto d2 = gm::discoverClusters(mp, 3);
            for (auto& d : d2) {
                if (d.term == "music") catOk = d.category;
                if (gm::gmCategoryWord(d.term) != d.category) catOk = false;
            }
        }
        add("KEŞİF v2: kategori kelimesi işaretlenir (music → KATEGORİ)", catOk);
        // ---- v2.0: kullanıcı raporu — "'2026' konusunda video yap" -----
        // 8 başlığın TAMAMINDA '2026' geçiyor; v1.6.3'te bu başlı başına bir
        // küme oluyordu (ANLAMSIZ false positive). v2.0: saf rakam/yıl asla
        // küme adı olamaz; öbek içi de '2026 ekonomi' df=1 < 3 → küme ÇIKMAZ.
        {
            std::vector<gm::Row> yf;
            const char* YT[8] = {"ekonomi tahminleri", "seçim anketi", "borsa analizi",
                                 "altın fiyatı", "dolar kuru", "yaz modası",
                                 "kış trendleri", "dünya kupası"};
            for (int i = 0; i < 8; i++) {
                gm::Row r; r.cluster = "@k"; r.window = "kesif_taze";
                r.id = "Y2a" + std::to_string(i);
                r.title = std::string("2026 ") + YT[i];
                r.author = "kanal" + std::to_string(i % 3);
                r.views_exact = 9000 + i; r._views = r.views_exact; r._age_h = 4 + i;
                r.ok = true; yf.push_back(r);
            }
            for (int i = 0; i < 20; i++) {
                gm::Row r; r.cluster = "@k"; r.window = "kesif_taze";
                r.id = "Y2b" + std::to_string(i);
                r.title = "gunluk vlog " + std::to_string(i) + " park";
                r.author = "kanal" + std::to_string(i % 6);
                r.views_exact = 200 + i; r._views = r.views_exact; r._age_h = 3 + i;
                r.ok = true; yf.push_back(r);
            }
            std::vector<gm::Row*> yp;
            for (auto& r : yf) yp.push_back(&r);
            auto dy = gm::discoverClusters(yp, 3);
            bool bad = false;
            std::string first = dy.empty() ? "(hiç)" : dy[0].term;
            for (auto& d : dy) {
                if (d.term == "2026" || d.term.find("2026") != std::string::npos)
                    bad = true;
                if (d.term.find_first_not_of("0123456789 ") == std::string::npos)
                    bad = true;   // saf rakam küme adı
            }
            add("KEŞİF v2: '2026' ASLA konu çıkmaz — SAF RAKAM false positive ÖLDÜ (kullanıcı raporu)",
                !bad, "küme sayısı=" + std::to_string(dy.size()) + " · ilk: \"" + first + "\"");
        }
        // ---- v2.0: tek kanalın seri basması trend DEĞİL ----
        {
            std::vector<gm::Row> sf;
            for (int i = 0; i < 6; i++) {
                gm::Row r; r.cluster = "@k"; r.window = "kesif_taze";
                r.id = "S1" + std::to_string(i);
                r.title = "kripto para analizi " + std::to_string(i);
                r.author = "TekKanal";   // 6 video, 1 kanal → spam
                r.views_exact = 50000 + i; r._views = r.views_exact; r._age_h = 4 + i;
                r.ok = true; sf.push_back(r);
            }
            for (int i = 0; i < 20; i++) {
                gm::Row r; r.cluster = "@k"; r.window = "kesif_taze";
                r.id = "S2" + std::to_string(i);
                r.title = "yemek tarifinde " + std::string("malzeme ") + std::to_string(i);
                r.author = "kanal" + std::to_string(i % 6);
                r.views_exact = 300 + i; r._views = r.views_exact; r._age_h = 5 + i;
                r.ok = true; sf.push_back(r);
            }
            std::vector<gm::Row*> sp2;
            for (auto& r : sf) sp2.push_back(&r);
            auto ds = gm::discoverClusters(sp2, 3);
            bool kripto = false;
            for (auto& d : ds)
                if (d.term.find("kripto") != std::string::npos) kripto = true;
            add("KEŞİF v2: TEK KANAL seri basması trend sayılmaz (kripto ×6, 1 kanal → RED)",
                !kripto, ds.empty() ? "(hiç küme)" : "ilk: \"" + ds[0].term + "\"");
        }
        // ---- v2.0: momentum — df eşitse İZLENEN konu kazanır ----
        {
            std::vector<gm::Row> mf2;
            for (int i = 0; i < 5; i++) {   // SICAK: 60K izlenme / ~6sa
                gm::Row r; r.cluster = "@k"; r.window = "kesif_taze";
                r.id = "H" + std::to_string(i);
                r.title = "yapay zeka devrimi " + std::to_string(i);
                r.author = "kanal" + std::to_string(i % 3);
                r.views_exact = 60000 + i; r._views = r.views_exact; r._age_h = 6;
                r.ok = true; mf2.push_back(r);
            }
            for (int i = 0; i < 5; i++) {   // ÖLÜ: 200 izlenme / ~40sa
                gm::Row r; r.cluster = "@k"; r.window = "kesif_taze";
                r.id = "L" + std::to_string(i);
                r.title = "eski konu düzeni " + std::to_string(i);
                r.author = "kanal" + std::to_string(i % 3);
                r.views_exact = 200 + i; r._views = r.views_exact; r._age_h = 40;
                r.ok = true; mf2.push_back(r);
            }
            for (int i = 0; i < 15; i++) {
                gm::Row r; r.cluster = "@k"; r.window = "kesif_taze";
                r.id = "F" + std::to_string(i);
                r.title = "sehir turu " + std::to_string(i);
                r.author = "kanal" + std::to_string(i % 5);
                r.views_exact = 150 + i; r._views = r.views_exact; r._age_h = 4 + i;
                r.ok = true; mf2.push_back(r);
            }
            std::vector<gm::Row*> mf2p;
            for (auto& r : mf2) mf2p.push_back(&r);
            auto dm2 = gm::discoverClusters(mf2p, 3);
            bool hotFirst = !dm2.empty() &&
                dm2[0].term.find("yapay zeka") != std::string::npos &&
                dm2[0].f_momentum > dm2[dm2.size() - 1].f_momentum;
            add("KEŞİF v2: momentum — df eşitse İZLENEN konu kazanır (yapay zeka > eski konu)",
                hotFirst, dm2.empty() ? "(hiç küme)" : "ilk: \"" + dm2[0].term +
                    "\" skor=" + f2(dm2[0].score));
        }
        // ---- v2.1: kategori kelimesi spesifik konuyu YUTAMAZ ----
        // 5 video: hepsi 'iron man' + 'official trailer' içeriyor →
        // docs('iron man') ⊆ docs('trailer'). v2.0'da kapsama kuralı 'iron
        // man'ı 'trailer'a yutturuyordu (canlı keşifte 'gukesh sindarov'
        // 'game'e yutuldu — gerçek konu kayboluyordu). v2.1: farklı tür →
        // yutamaz: KONU + FORMAT ipucu bir arada yaşar.
        {
            std::vector<gm::Row> tf;
            for (int i = 0; i < 5; i++) {
                gm::Row r; r.cluster = "@k"; r.window = "kesif_taze";
                r.id = "T" + std::to_string(i);
                r.title = "iron man " + std::to_string(i) + " official trailer";
                r.author = "kanal" + std::to_string(i % 3);
                r.views_exact = 30000 + i; r._views = r.views_exact; r._age_h = 6;
                r.ok = true; tf.push_back(r);
            }
            for (int i = 0; i < 15; i++) {
                gm::Row r; r.cluster = "@k"; r.window = "kesif_taze";
                r.id = "U" + std::to_string(i);
                r.title = "gezinti gunu " + std::to_string(i) + " kafe";
                r.author = "kanal" + std::to_string(i % 5);
                r.views_exact = 400 + i; r._views = r.views_exact; r._age_h = 5 + i;
                r.ok = true; tf.push_back(r);
            }
            std::vector<gm::Row*> tp2;
            for (auto& r : tf) tp2.push_back(&r);
            auto dt = gm::discoverClusters(tp2, 3);
            bool hasIron = false;
            for (auto& d : dt)
                if (d.term == "iron man") hasIron = true;
            add("KEŞİF v2.1: kategori ('trailer') spesifik konuyu ('iron man') YUTAMAZ — konu önce",
                hasIron, dt.empty() ? "(hiç küme)" : "ilk: \"" + dt[0].term + "\"");
        }
        // ---- v2.0: Türkçe tokenizer — UTF-8 harfler KOPMAZ ----
        {
            auto tt = gm::gmTokenize("Seçim 2026 Türkiye Şampiyonu");
            bool hasSecim = false, hasTurkiye = false, hasSampiyon = false;
            for (auto& t : tt) {
                if (t == "seçim") hasSecim = true;
                if (t == "türkiye") hasTurkiye = true;
                if (t == "şampiyonu") hasSampiyon = true;
            }
            add("KEŞİF v2: Türkçe tokenizer — 'seçim/türkiye/şampiyonu' KOPMAZ (UTF-8)",
                hasSecim && hasTurkiye && hasSampiyon);
        }
    }
    add("encodeParams hour/today/week/month birebir",
        encodeParams("", "hour") == "EgIIAQ==" && encodeParams("", "today") == "EgIIAg=="
            && encodeParams("", "week") == "EgIIAw==" && encodeParams("", "month") == "EgIIBA==");
    add("yaş parse: '3 hours ago'→3s",
        std::fabs(publishedToAgeHours("3 hours ago", 0) - 3.0) < 1e-9);
    {
        auto pv = pavaIsotonic({{0.5, 3}, {0.2, 3}, {0.7, 3}});
        add("PAVA monotonlaştırır",
            pv[0] <= pv[1] + 1e-12 && pv[1] <= pv[2] + 1e-12);
    }
    {
        gm::Row early;
        early.cluster = "syn"; early.id = "ER"; early._age_h = 1.0;
        early._views = 500; early._z = 0.1; early.has_z = true; early.likes = 5;
        early.ok = true;
        std::vector<gm::Row*> p2;
        for (auto& r : syn) p2.push_back(&r);
        p2.push_back(&early);
        Engine eng2(p2);
        bool hasEarly = false;
        for (auto& f : eng2.flags(early))
            if (f.find("COK_ERKEN") != std::string::npos) hasEarly = true;
        add("dedektör: <2h → COK_ERKEN bayrağı", hasEarly);
        // AZ_KANIT: az olgun KÜÇÜK küme (6 satır, 4 olgun < 8) → P da üretilmez
        std::vector<gm::Row> small;
        for (int i = 0; i < 6; i++) {
            double ages[6] = {200, 300, 400, 500, 10, 20};
            double views = std::pow(10.0, 1.6 + 0.75 * std::log10(ages[i]));
            gm::Row r;
            r.cluster = "small"; r.id = "S" + std::to_string(i);
            r.title = "s"; r.views_exact = (long long)views;
            r._views = r.views_exact; r._age_h = ages[i]; r.ok = true;
            small.push_back(std::move(r));
        }
        std::vector<gm::Row*> sp;
        for (auto& r : small) sp.push_back(&r);
        Engine eng3(sp);
        bool hasAz = false;
        for (auto& f : eng3.flags(small[0]))
            if (f.find("AZ_KANIT") != std::string::npos) hasAz = true;
        PTable T3 = eng3.probTable();
        add("dedektör: az olgun küçük küme → AZ_KANIT bayrağı + P YAZILMAZ",
            hasAz && !T3.ok,
            "mature=4 < 8 · ptable ok=" + std::string(T3.ok ? "true" : "false"));
    }

    out->set("engine_version", gm::VERSION);
    out->set("passed", (long long)passN);
    out->set("total", (long long)total);
    out->set("checks", std::move(checks));
    out->set("ok", passN == total);
    return out;
}

// ------------------------------------------------------------ TAHMİN DEFTERİ
// v1.6.3: "ŞUNU YAP" önerisini ÖLÇÜLEBİLİR tahmine çevirir: kayıt anındaki
// kanıt videolar + motor eğrisi (β/logC/σ/z) saklanır; DOĞRULA ile kanıt
// videoların BUGÜNKÜ izlenmeleri yeniden ölçülür → beklenen/gerçekleşen oranı
// → TUTTU/TUTMADI. Şeffaf kural: video kendi eğri-tayfında kalıyor mu?
//   oran ≥ 1.0        → TUTTU_UST (beklenenin üstünde)
//   oran ≥ 10^(−σ)    → TUTTU (−1σ bandı içinde)
//   oran ≥ 10^(−2σ)   → KISMEN (−2σ bandı)
//   altı              → TUTMADI
// Konu denetimi: aynı konu yeniden taranır, YENİ videoların eski eğriye göre
// ort. z'si → SICAK/ILIK/SOĞUK. Uydurma yok: ölçüm yoksa kayıt yok.

static std::string defterPath(const std::string& jobsDirPath) {
    return jobsDirPath + "/godmod_defter.json";
}
static jt::JsonPtr defterLoad(const std::string& jobsDirPath) {
    std::ifstream f(defterPath(jobsDirPath));
    if (!f) return jt::Json::mkArr();
    std::string all((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    auto j = jt::Json::parse(all);
    if (j && j->isArr()) return j;
    return jt::Json::mkArr();
}
static bool defterSave(const std::string& jobsDirPath, const jt::Json& arr) {
    std::ofstream f(defterPath(jobsDirPath), std::ios::trunc);
    if (!f) return false;
    f << arr.dumps();
    return true;
}

jt::JsonPtr godmodLedgerSave(const jt::Json* p, const std::string& jobsDirPath) {
    const jt::Json* rec = p ? p->get("record") : nullptr;
    auto err = [](const std::string& m) {
        jt::JsonPtr e = jt::Json::mkObj();
        e->set("ok", false);
        e->set("error", m);
        return e;
    };
    if (!rec || !rec->isObj()) return err("record gerekli");
    std::string term = rec->get("term") ? rec->get("term")->asStr() : "";
    if (term.empty()) return err("term gerekli");
    const jt::Json* cu = rec->get("curve");
    if (!cu || !cu->get("beta") || !cu->get("logC") || !cu->get("sigma")
        || std::isnan(cu->get("beta")->asDbl()))
        return err("curve (beta/logC/sigma) gerekli — AZ_KANIT kümesi deftere yazılamaz");
    const jt::Json* ev = rec->get("evidence");
    if (!ev || !ev->isArr() || ev->arr.empty()) return err("evidence gerekli");

    double now = (double)std::time(nullptr);
    jt::JsonPtr r = jt::Json::mkObj();
    r->set("id", "defter_" + std::to_string((long long)now));
    r->set("created", (long long)now);
    long long dl = p->get("deadline_epoch") && p->get("deadline_epoch")->isNum()
        ? (long long)p->get("deadline_epoch")->asDbl()
        : (long long)(now + gm::HORIZON_H * 3600.0);
    r->set("deadline", dl);
    r->set("term", term);
    r->set("category", rec->get("category") && rec->get("category")->asBool());
    auto cp = [&](const char* k) {
        const jt::Json* v = rec->get(k);
        if (v && v->isNum()) r->set(k, v->asDbl());
        else if (v && v->isStr()) r->set(k, v->asStr());
    };
    cp("heat"); cp("heat_mean_z"); cp("heat_vph"); cp("regime");
    jt::JsonPtr curve = jt::Json::mkObj();
    curve->set("beta", cu->get("beta")->asDbl());
    curve->set("logC", cu->get("logC")->asDbl());
    curve->set("sigma", cu->get("sigma")->asDbl());
    const jt::Json* bse = cu->get("beta_se");
    if (bse && bse->isNum()) curve->set("beta_se", bse->asDbl());
    r->set("curve", std::move(curve));
    double beta = cu->get("beta")->asDbl(), logC = cu->get("logC")->asDbl(),
           sigma = cu->get("sigma")->asDbl();
    jt::JsonPtr evArr = jt::Json::mkArr();
    int n = 0;
    for (auto& eV : ev->arr) {
        if (!eV || !eV->isObj()) continue;
        const jt::Json* v = eV.get();
        if (!v->get("id") || v->get("id")->asStr().empty()) continue;
        if (++n > 5) break;   // doğrulama maliyeti sınırlı
        jt::JsonPtr o = jt::Json::mkObj();
        o->set("id", v->get("id")->asStr());
        if (v->get("title")) o->set("title", v->get("title")->asStr());
        o->set("views0", (long long)(v->get("views") ? v->get("views")->asInt() : 0));
        o->set("age_h0", v->get("age_h") ? v->get("age_h")->asDbl() : 0.0);
        if (v->get("z") && v->get("z")->isNum()) o->set("z", v->get("z")->asDbl());
        if (v->get("p_top10") && v->get("p_top10")->isNum())
            o->set("p_top10", v->get("p_top10")->asDbl());
        if (v->get("score") && v->get("score")->isNum())
            o->set("score", v->get("score")->asDbl());
        if (v->get("likes")) o->set("likes", v->get("likes")->asInt());
        if (v->get("wilson_lb") && v->get("wilson_lb")->isNum())
            o->set("wilson_lb", v->get("wilson_lb")->asDbl());
        if (v->get("flags") && v->get("flags")->isArr()) o->set("flags", v->get("flags"));
        // 7 günlük beklenti: videonun KENDİ tayfı (eğri + z·σ) — null model
        double age0 = o->get("age_h0")->asDbl();
        const jt::Json* zj = o->get("z");
        double zOff = (zj && zj->isNum()) ? zj->asDbl() * sigma : 0.0;
        double exp7 = std::pow(10.0, logC + beta * std::log10(std::max(age0 + 168.0, 1.0))
                                   + zOff);
        o->set("expected_7d", (long long)exp7);
        o->set("ci_lo", (long long)(exp7 / std::pow(10.0, sigma)));
        o->set("ci_hi", (long long)(exp7 * std::pow(10.0, sigma)));
        evArr->push(std::move(o));
    }
    if (!evArr->arr.size()) return err("geçerli evidence satırı yok");
    r->set("evidence", std::move(evArr));
    r->set("topic_checks", jt::Json::mkArr());
    r->set("last_check", 0LL);
    auto arr = defterLoad(jobsDirPath);
    std::string newId = r->get("id")->asStr();
    arr->push(std::move(r));
    if (!defterSave(jobsDirPath, *arr))
        return err("defter dosyası yazılamadı");
    jt::JsonPtr out = jt::Json::mkObj();
    out->set("ok", true);
    out->set("id", newId);
    out->set("records_n", (long long)arr->arr.size());
    return out;
}

jt::JsonPtr godmodLedgerList(const std::string& jobsDirPath) {
    jt::JsonPtr out = jt::Json::mkObj();
    out->set("ok", true);
    out->set("records", defterLoad(jobsDirPath));
    return out;
}

jt::JsonPtr godmodLedgerDel(const jt::Json* p, const std::string& jobsDirPath) {
    std::string id = PS(p, "id");
    auto arr = defterLoad(jobsDirPath);
    jt::JsonPtr na = jt::Json::mkArr();
    bool found = false;
    for (auto& e : arr->arr) {
        const jt::Json* eId = e ? e->get("id") : nullptr;
        if (eId && eId->asStr() == id) { found = true; continue; }
        na->push(std::move(e));
    }
    jt::JsonPtr out = jt::Json::mkObj();
    out->set("ok", found);
    if (found && !defterSave(jobsDirPath, *na))
        out->set("error", "yazılamadı");
    else if (found)
        out->set("records_n", (long long)na->arr.size());
    else
        out->set("error", "kayıt bulunamadı");
    return out;
}

// DOĞRULA — kanıt videoları yeniden ölç + konuyu yeniden tara (ağ)
jt::JsonPtr godmodLedgerVerify(const jt::Json* p, const std::string& jobsDirPath,
                               const std::string& proxy) {
    std::string id = PS(p, "id");
    auto err = [](const std::string& m) {
        jt::JsonPtr e = jt::Json::mkObj();
        e->set("ok", false);
        e->set("error", m);
        return e;
    };
    auto arr = defterLoad(jobsDirPath);
    jt::Json* rec = nullptr;
    for (auto& e : arr->arr)
        if (e && e->get("id") && e->get("id")->asStr() == id) { rec = e.get(); break; }
    if (!rec) return err("kayıt bulunamadı: " + id);
    const jt::Json* cu = rec->get("curve");
    if (!cu || !cu->get("beta")) return err("kayıtta eğri yok");
    double beta = cu->get("beta")->asDbl(), logC = cu->get("logC")->asDbl(),
           sigma = cu->get("sigma")->asDbl();
    double created = rec->get("created") ? rec->get("created")->asDbl() : 0.0;
    double now = (double)std::time(nullptr);
    ItClient it(proxy);
    jt::Json* ev = rec->get("evidence");
    int hitN = 0, partialN = 0, missN = 0, totalN = 0, noData = 0, earlyN = 0;
    if (ev && ev->isArr()) {
        for (auto& eV : ev->arr) {
            jt::Json* o = eV.get();
            if (!o || !o->get("id")) continue;
            totalN++;
            gm::Row r;
            r.id = o->get("id")->asStr();
            try { enrichKunye(it, r); } catch (const std::exception&) {}
            long long viewsNow = r.views_exact ? r.views_exact : r.views_n;
            double ageNow = (o->get("age_h0") ? o->get("age_h0")->asDbl() : 0.0)
                          + (now - created) / 3600.0;
            const jt::Json* zj = o->get("z");
            double zOff = (zj && zj->isNum()) ? zj->asDbl() * sigma : 0.0;
            double expected = std::pow(10.0, logC + beta * std::log10(std::max(ageNow, 1.0))
                                          + zOff);
            jt::JsonPtr last = jt::Json::mkObj();
            last->set("t", (long long)now);
            last->set("age_h", std::round(ageNow * 10.0) / 10.0);
            if (viewsNow > 0) {
                double ratio = (double)viewsNow / expected;
                last->set("views", viewsNow);
                last->set("expected", (long long)expected);
                last->set("ratio", std::round(ratio * 1000.0) / 1000.0);
                std::string verdict;
                if (ageNow < 24.0) verdict = "ERKEN";
                else if (ratio >= 1.0) verdict = "TUTTU_UST";
                else if (ratio >= std::pow(10.0, -sigma)) { verdict = "TUTTU"; }
                else if (ratio >= std::pow(10.0, -2.0 * sigma)) verdict = "KISMEN";
                else verdict = "TUTMADI";
                last->set("verdict", verdict);
                if (verdict == "TUTTU" || verdict == "TUTTU_UST") hitN++;
                else if (verdict == "KISMEN") partialN++;
                else if (verdict == "TUTMADI") missN++;
                else earlyN++;   // ERKEN henüz yargılanamaz — sayılmaz
            } else {
                last->set("verdict", "OLCUM_YOK");
                noData++;
            }
            o->set("last", std::move(last));
        }
    }
    // konu denetimi: aynı konu yeniden taranır; YENİ videoların eski eğriye z'si
    std::string term = rec->get("term") ? rec->get("term")->asStr() : "";
    jt::JsonPtr tc = jt::Json::mkObj();
    tc->set("t", (long long)now);
    double meanZnew = 0; int nNew = 0;
    if (!term.empty()) {
        try {
            JsonPtr d = it.search(term, encodeParams("", "week"));
            std::vector<const Json*> vr;
            d->walk("videoRenderer", vr);
            std::set<std::string> evIds;
            if (ev && ev->isArr())
                for (auto& eV : ev->arr)
                    if (eV && eV->get("id")) evIds.insert(eV->get("id")->asStr());
            for (auto* v : vr) {
                const Json* vid = v->get("videoId");
                if (!vid || evIds.count(vid->s)) continue;
                gm::Row rr;
                rr.id = vid->s;
                rr.title = jt::runsText(v->get("title"));
                rr.published = jt::runsText(v->get("publishedTimeText"));
                long long vn = 0;
                if (jt::viewsNum(jt::runsText(v->get("viewCountText")), vn))
                    rr.views_n = vn;
                if (rr.views_n <= 0 || rr.published.empty()) continue;
                double age = publishedToAgeHours(rr.published, now);
                if (age <= 0 || age > 24.0 * 400) continue;
                double zN = (std::log10((double)rr.views_n)
                             - (logC + beta * std::log10(std::max(age, 1.0)))) / sigma;
                meanZnew += zN;
                nNew++;
                if (nNew >= 15) break;
            }
        } catch (const std::exception&) {}
    }
    tc->set("n_new", (long long)nNew);
    tc->set("mean_z_new", std::round((nNew ? meanZnew / nNew : 0.0) * 1000.0) / 1000.0);
    std::string topicVerdict = nNew < 4 ? "AZ_VERI"
        : ((meanZnew / nNew) >= 0.2 ? "SICAK"
           : (meanZnew / nNew) >= -0.2 ? "ILIK" : "SOGUK");
    tc->set("verdict", topicVerdict);
    jt::JsonPtr tcArr = jt::Json::mkArr();
    tcArr->push(std::move(tc));
    if (rec->get("topic_checks") && rec->get("topic_checks")->isArr()) {
        jt::Json* tcs = const_cast<jt::Json*>(rec->get("topic_checks"));
        for (auto& t : tcArr->arr) tcs->push(std::move(t));
        while (tcs->arr.size() > 30) tcs->arr.erase(tcs->arr.begin());
    } else rec->set("topic_checks", std::move(tcArr));
    rec->set("last_check", (long long)now);
    rec->set("hit_n", (long long)hitN);
    rec->set("partial_n", (long long)partialN);
    rec->set("miss_n", (long long)missN);
    rec->set("early_n", (long long)earlyN);   // henüz yargılanamayan kanıtlar
    // küme durumu (şeffaf): kanıtların çoğunluğu kendi tayfasında mı?
    int judged = hitN + partialN + missN;   // ERKEN/OLCUM_YOK sayılmaz
    std::string status = "BEKLEME";
    if (!judged) status = earlyN ? "ERKEN" : "BEKLEME";
    else if (hitN == judged) status = "TUTTU";
    else if (hitN * 2 >= judged) status = "COGUNLUK_TUTTU";
    else if (hitN + partialN >= 1) status = "KISMEN";
    else status = "TUTMADI";
    rec->set("status", status);
    if (!defterSave(jobsDirPath, *arr)) return err("defter yazılamadı");
    jt::JsonPtr out = jt::Json::mkObj();
    out->set("ok", true);
    out->set("record", rec->clone());
    return out;
}

} // namespace ytp
