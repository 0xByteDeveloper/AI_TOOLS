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

    // tarafsız tohumlar — konu seçmez, platformun bugün yükseltiği her şeyi örnekler
    static const std::vector<std::string> SEEDS = {
        "a", "e", "i", "o", "1", "2", "3", "5", "10",
        "video", "new", "shorts", "2026"};
    j.maxTarget = (long long)SEEDS.size() * freshPer + (long long)K * 2 * weekPer;
    j.title = "Keşif: konu yazmadan trend bulma";

    j.threads.emplace_back([jp = job, K, freshPer, weekPer, enrich, paceMs, proxy] {
        Job& j = *jp;
        ItClient it(proxy);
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
            // ---- 3) her keşfedilen konu için hafta + ay araması ----
            // (hafta = şu an yükselen; ay = olgun videolar → P tablosu kurulabilir)
            for (auto& dc : disc) {
                if (j.checkpoint()) goto done;
                for (auto& wPair : std::vector<std::pair<std::string, std::string>>{
                         {"kesif_hafta", "week"}, {"kesif_ay", "month"}}) {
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
                Row r = rowFromJson(jx.get());
                if (r.id.empty()) continue;   // meta satırları analiz dışı
                rows.push_back(std::move(r));
            }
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
        long long nFresh = 0, nWeek = 0, nMonth = 0;
        for (auto* r : kv.second) {
            if (r->window == "kesif_taze") nFresh++;
            else if (r->window == "kesif_ay") nMonth++;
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
        c->set("n", (long long)kv.second.size());
        c->set("n_fresh", nFresh);
        c->set("n_week", nWeek);
        c->set("n_month", nMonth);
        c->set("heat", std::round(heat * 1000.0) / 1000.0);
        c->set("heat_mean_z", std::round(meanZ * 100.0) / 100.0);
        c->set("heat_vph", std::round(vph * 10.0) / 10.0);
        JsonPtr st = Json::mkObj();
        if (!std::isnan(eng.beta)) {
            st->set("beta", eng.beta);
            st->set("logC", eng.logC);
            st->set("sigma", eng.sigma);
        } else st->set("beta", Json::mkNull());
        c->set("curve", std::move(st));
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

} // namespace ytp
