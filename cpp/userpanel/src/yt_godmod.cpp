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
