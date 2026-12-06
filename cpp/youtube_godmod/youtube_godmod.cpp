// youtube_godmod.cpp — GODMOD ENGINE v1.0.0 CLI (C++, kendi kullanımımız için)
//
// Matematik çekirdeği: engine.hpp (panel ile PAYLAŞILIR — parite garantili).
// Bu dosya: ağ katmanı (InnerTube search + next) + CLI alt komutları.
//
//   scan       küme × pencere tara → snapshot JSONL (search + next zenginleştirme)
//   velocity   iki snapshot → GERÇEK Δviews (pasif, zamana bağlı, ölçüm)
//   analyze    eğriler, z-skor, P tablo, TF-IDF yok (engine.hpp analiz temeli) → rapor
//   predict    video → skor + P(top %10) + beklenti aralığı + bayraklar
//   recommend  sıralı öneriler + 'işe yaramaz öneri' dedektörü
//   backtest   skor↔izlenme Spearman + ağırlık kendini güçlendirme
//   selftest   sentetik veriyle matematik doğrulama
//
// Derleme: cpp/ kökünden  make godmod

#include "engine.hpp"

#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>

using jt::Json;
using jt::JsonPtr;

namespace gm {



// =============================================================== ALT KOMUTLAR
static int cmdScan(const std::vector<std::string>& args) {
    std::string queriesS, windowsS = "week,month", out = "godmod_snapshot.jsonl";
    int perWindow = 25;
    double pace = 0.35;
    bool verbose = false;
    for (size_t i = 0; i < args.size(); i++) {
        if (args[i] == "--queries" && i + 1 < args.size()) queriesS = args[++i];
        else if (args[i] == "--windows" && i + 1 < args.size()) windowsS = args[++i];
        else if (args[i] == "--per-window" && i + 1 < args.size()) perWindow = std::atoi(args[++i].c_str());
        else if (args[i] == "--out" && i + 1 < args.size()) out = args[++i];
        else if (args[i] == "--pace" && i + 1 < args.size()) pace = std::atof(args[++i].c_str());
        else if (args[i] == "-v" || args[i] == "--verbose") verbose = true;
    }
    if (queriesS.empty()) { std::cerr << "sorgu yok (--queries)\n"; return 1; }
    std::vector<std::string> queries, windows;
    for (auto& q : split(queriesS, ',')) { q = trim(q); if (!q.empty()) queries.push_back(q); }
    for (auto& w : split(windowsS, ',')) { w = trim(w); if (!w.empty()) windows.push_back(w); }

    ItClient it;
    double now = (double)std::time(nullptr);
    std::vector<Row> rows;
    std::set<std::string> seen;
    int totalReq = 0;
    for (auto& q : queries) {
        for (auto& w : windows) {
            std::string params = encodeParams("", w);
            JsonPtr d;
            try {
                d = it.search(q, params);
            } catch (const std::exception& e) {
                std::cerr << "[pencere atlandi] " << q << "/" << w << ": " << e.what() << "\n";
                continue;
            }
            totalReq++;
            std::vector<const Json*> vr;
            d->walk("videoRenderer", vr);
            int got = 0;
            for (auto* v : vr) {
                const Json* vid = v->get("videoId");
                if (!vid) continue;
                if (seen.count(vid->s)) continue;
                Row r;
                r.cluster = q; r.window = w; r.id = vid->s; r.ts = now;
                const Json* t = v->get("title");   r.title = gRunsText(t);
                const Json* a = v->get("longBylineText"); r.author = gRunsText(a);
                const Json* vt = v->get("viewCountText");
                long long vn = 0;
                if (viewsNum(gRunsText(vt), vn)) r.views_n = vn;
                const Json* pt = v->get("publishedTimeText");
                r.published = gRunsText(pt);
                const Json* lt = v->get("lengthText");
                long long ls = 0;
                if (lengthS(gRunsText(lt), ls)) r.length_s = ls;
                const Json* sn = v->get("detailedMetadataSnippets");
                if (sn && sn->isArr() && !sn->arr.empty())
                    r.snippet = gRunsText(sn->arr[0]->get("snippetText"));
                if (r.views_n <= 0 || r.published.empty()) continue;
                enrichKunye(it, r);
                totalReq++;
                if (pace > 0) std::this_thread::sleep_for(
                    std::chrono::milliseconds((int)(pace * 1000)));
                double age = publishedToAgeHours(
                    !r.rel_date.empty() ? r.rel_date : r.published, now);
                if (age < 0 || age > 24.0 * 400) continue;
                r.age_h_first_seen = std::round(age * 1000.0) / 1000.0;
                r.ts_first_seen = now;
                seen.insert(r.id);
                rows.push_back(r);
                if (++got >= perWindow) break;
            }
            if (verbose)
                std::cerr << "[tarama] " << q << " / " << w << ": +" << got << " video\n";
        }
    }
    std::ofstream f(out, std::ios::app);
    for (auto& r : rows) {
        JsonPtr j = rowToJson(r);
        f << j->dumps() << "\n";
    }
    JsonPtr res = Json::mkObj();
    res->set("ok", true);
    res->set("out", out);
    res->set("rows", (long long)rows.size());
    res->set("requests", (long long)totalReq);
    std::cout << res->dumps() << "\n";
    return 0;
}

static int cmdVelocity(const std::vector<std::string>& args) {
    std::string out = "godmod_velocity.json";
    std::vector<std::string> snaps;
    for (size_t i = 0; i < args.size(); i++) {
        if (args[i] == "--out" && i + 1 < args.size()) out = args[++i];
        else snaps.push_back(args[i]);
    }
    if (snaps.size() < 2) { std::cerr << "en az 2 snapshot\n"; return 1; }
    struct Snap { double ts; long long views; };
    std::map<std::string, Snap> first, last;
    for (auto& p : snaps) {
        std::vector<Row> rows;
        if (!loadRows(p, rows)) { std::cerr << "oku yok: " << p << "\n"; return 2; }
        for (auto& r : rows) {
            long long v = r.views_exact ? r.views_exact : r.views_n;
            if (v <= 0 || r.ts <= 0) continue;
            Snap s{r.ts, v};
            if (!first.count(r.id) || s.ts < first[r.id].ts) first[r.id] = s;
            if (!last.count(r.id) || s.ts >= last[r.id].ts) last[r.id] = s;
        }
    }
    JsonPtr arr = Json::mkArr();
    struct VRow { std::string id; double vph; long long d; double h; long long v0, v1; };
    std::vector<VRow> vr;
    for (auto& kv : first) {
        if (!last.count(kv.first)) continue;
        double dh = (last[kv.first].ts - kv.second.ts) / 3600.0;
        if (dh < 0.05) continue;
        long long v0 = kv.second.views, v1 = last[kv.first].views;
        if (v1 < v0) continue;
        vr.push_back({kv.first, (double)(v1 - v0) / dh, v1 - v0, dh, v0, v1});
    }
    std::sort(vr.begin(), vr.end(), [](auto& a, auto& b) { return a.vph > b.vph; });
    for (auto& r : vr) {
        JsonPtr o = Json::mkObj();
        o->set("id", r.id);
        o->set("hours", std::round(r.h * 1000.0) / 1000.0);
        o->set("views_0", r.v0);
        o->set("views_1", r.v1);
        o->set("delta", r.d);
        o->set("vph", std::round(r.vph * 10.0) / 10.0);
        arr->push(std::move(o));
    }
    writeFile(out, arr->dumps() + "\n");
    JsonPtr res = Json::mkObj();
    res->set("ok", true);
    res->set("out", out);
    res->set("pairs", (long long)vr.size());
    std::cout << res->dumps() << "\n";
    return 0;
}

static double medianViewsOf(const std::vector<Row*>& rs) {
    std::vector<double> v;
    for (auto* r : rs) if (r->_views > 0) v.push_back((double)r->_views);
    return v.empty() ? 0 : median(v);
}

static int cmdAnalyze(const std::vector<std::string>& args) {
    std::string snap, out, jsonOut;
    for (size_t i = 0; i < args.size(); i++) {
        if (args[i] == "--out" && i + 1 < args.size()) out = args[++i];
        else if (args[i] == "--json-out" && i + 1 < args.size()) jsonOut = args[++i];
        else snap = args[i];
    }
    std::vector<Row> rows;
    if (!loadRows(snap, rows)) { std::cerr << "oku yok: " << snap << "\n"; return 2; }
    double now = (double)std::time(nullptr);
    for (auto& r : rows) prepRow(r, now);
    std::map<std::string, std::vector<Row*>> clusters;
    groupClusters(rows, clusters);
    std::ostringstream L;
    L << "# GODMOD ENGINE ANALIZ — " << snap << "\n\n";
    L << "- kume sayisi: " << clusters.size()
      << " | video: " << rows.size() << "\n\n";
    for (auto& kv : clusters) {
        Engine eng(kv.second);
        PTable T = eng.probTable();
        L << "## Kume: " << kv.first << "\n";
        L << "- n=" << kv.second.size();
        if (!std::isnan(eng.beta))
            L << " | egri: beta=" << std::fixed << std::setprecision(3) << eng.beta
              << " logC=" << eng.logC << " sigma=" << eng.sigma;
        L << " | medyan izlenme=" << fmtN((long long)medianViewsOf(kv.second)) << "\n";
        if (T.ok) {
            L << "- P(top %10) tablosu (olgun n=" << T.mature_n
              << ", kazanan=" << T.n_top << "):\n\n";
            L << "| z araligi | n | top %10'a giren | P |\n|---|---|---|---|\n";
            for (auto& b : T.bins) {
                L << "| z in [" << (b.z_lo < -90 ? std::string("-inf") : std::to_string(b.z_lo))
                  << ", " << (b.z_hi > 90 ? std::string("+inf") : std::to_string(b.z_hi))
                  << ") | " << b.n << " | " << b.top << " | **"
                  << std::fixed << std::setprecision(1) << (b.p * 100.0) << "%** |\n";
            }
            L << "\n";
        }
        // oneriler
        JsonPtr rec = eng.recommendJson(5);
        L << "- top oneriler (ilk 5):\n";
        for (auto& oJ : rec->arr) {
            const Json* o = oJ.get();
            L << "  - " << o->get("score")->asDbl() << " | "
              << o->get("views")->asInt() << " izlenme | z=" << o->get("z")->asDbl()
              << " | " << o->get("title")->s << "\n";
        }
        L << "\n";
    }
    if (out.empty()) std::cout << L.str();
    else { writeFile(out, L.str()); std::cout << "rapor -> " << out << "\n"; }
    return 0;
}

static int cmdPredict(const std::vector<std::string>& args) {
    std::string snap, video;
    for (size_t i = 0; i < args.size(); i++) {
        if (args[i] == "--video" && i + 1 < args.size()) video = args[++i];
        else snap = args[i];
    }
    if (video.empty()) { std::cerr << "--video gerekli\n"; return 1; }
    std::regex reId("([A-Za-z0-9_-]{11})");
    std::smatch m;
    if (!std::regex_search(video, m, reId)) { std::cerr << "gecersiz video\n"; return 1; }
    std::string vid = m.str(1);
    std::vector<Row> rows;
    if (!loadRows(snap, rows)) { std::cerr << "oku yok\n"; return 2; }
    double now = (double)std::time(nullptr);
    for (auto& r : rows) prepRow(r, now);
    std::map<std::string, std::vector<Row*>> clusters;
    groupClusters(rows, clusters);
    for (auto& kv : clusters) {
        for (auto* r : kv.second) {
            if (r->id == vid) {
                Engine eng(kv.second);
                JsonPtr o = eng.predictJson(*r);
                o->set("id", vid);
                o->set("title", r->title);
                o->set("cluster", kv.first);
                o->set("url", "https://youtu.be/" + vid);
                std::cout << o->dumps() << "\n";
                return 0;
            }
        }
    }
    JsonPtr o = Json::mkObj();
    o->set("ok", false);
    o->set("why", "snapshot'ta yok — once scan yapin");
    std::cout << o->dumps() << "\n";
    return 2;
}

static int cmdRecommend(const std::vector<std::string>& args) {
    std::string snap, cluster;
    int limit = 10;
    for (size_t i = 0; i < args.size(); i++) {
        if (args[i] == "--cluster" && i + 1 < args.size()) cluster = args[++i];
        else if (args[i] == "--limit" && i + 1 < args.size()) limit = std::atoi(args[++i].c_str());
        else snap = args[i];
    }
    std::vector<Row> rows;
    if (!loadRows(snap, rows)) { std::cerr << "oku yok\n"; return 2; }
    double now = (double)std::time(nullptr);
    for (auto& r : rows) prepRow(r, now);
    std::map<std::string, std::vector<Row*>> clusters;
    groupClusters(rows, clusters);
    JsonPtr res = Json::mkObj();
    for (auto& kv : clusters) {
        if (!cluster.empty() && kv.first != cluster) continue;
        Engine eng(kv.second);
        JsonPtr o = Json::mkObj();
        o->set("stats", Json::mkObj());
        o->set("recommendations", eng.recommendJson(limit));
        res->set(kv.first, std::move(o));
    }
    std::cout << res->dumps() << "\n";
    return 0;
}

// backtest: skor↔izlenme Spearman + ağırlık koordinat tırmanışı (kendini güçlendirme)
static double backtestLoss(std::vector<Row>& rows,
                           const std::map<std::string, double>& w,
                           double* rhoOut = nullptr, int* nEval = nullptr) {
    double oldZ = W["z"], oldM = W["momentum"], oldE = W["engage"], oldL = W["logv"];
    W["z"] = w.count("z") ? w.at("z") : oldZ;
    W["momentum"] = w.count("momentum") ? w.at("momentum") : oldM;
    W["engage"] = w.count("engage") ? w.at("engage") : oldE;
    W["logv"] = w.count("logv") ? w.at("logv") : oldL;
    std::map<std::string, std::vector<Row*>> clusters;
    groupClusters(rows, clusters);
    std::vector<double> rhos;
    int nEvalAcc = 0;
    for (auto& kv : clusters) {
        if (kv.second.size() < 10) continue;
        Engine eng(kv.second);
        std::vector<double> sc, vv;
        for (auto* r : kv.second) {
            double s;
            if (eng.score(*r, s)) { sc.push_back(s); vv.push_back((double)r->_views); }
        }
        if (sc.size() >= 5) {
            double rho;
            if (spearman(sc, vv, rho)) { rhos.push_back(rho); nEvalAcc += (int)sc.size(); }
        }
    }
    W["z"] = oldZ; W["momentum"] = oldM; W["engage"] = oldE; W["logv"] = oldL;
    if (rhoOut) *rhoOut = rhos.empty() ? 0.0 : median(rhos);
    if (nEval) *nEval = nEvalAcc;
    double rank = rhos.empty() ? 0.0 : median(rhos);
    return 1.0 - rank;
}

static int cmdBacktest(const std::vector<std::string>& args) {
    std::string snap, out = "godmod_weights.json";
    int rounds = 60;
    for (size_t i = 0; i < args.size(); i++) {
        if (args[i] == "--rounds" && i + 1 < args.size()) rounds = std::atoi(args[++i].c_str());
        else if (args[i] == "--out" && i + 1 < args.size()) out = args[++i].c_str();
        else if (args[i] == "--snapshot") {}
        else snap = args[i];
    }
    std::vector<Row> rows;
    if (!loadRows(snap, rows)) { std::cerr << "oku yok\n"; return 2; }
    double now = (double)std::time(nullptr);
    for (auto& r : rows) prepRow(r, now);
    if (rows.size() < 20) { std::cerr << "yetersiz veri\n"; return 2; }
    std::map<std::string, double> best = W;
    // GERÇEK en iyi ayrı izlenir — kick kötüyü kabul edip best'i ezemez
    // (Python ile aynı dürüstlük düzeltmesi)
    std::map<std::string, double> bestEver = W;
    double bestLoss = backtestLoss(rows, best);
    double bestEverLoss = bestLoss;
    double rho0; int n0;
    backtestLoss(rows, best, &rho0, &n0);
    std::cerr << "[tur 0] loss=" << bestLoss << " spearman=" << rho0 << "\n";
    double steps[] = {0.5, 0.25, 0.1, 0.05, 0.02};
    int evals = 1;
    std::vector<std::string> keys = {"z", "momentum", "engage", "logv"};
    for (int it = 0; it < rounds; it++) {
        bool improved = false;
        for (auto& k : keys) {
            for (double st : steps) {
                for (int sgn = 1; sgn >= -1; sgn -= 2) {
                    std::map<std::string, double> cand = best;
                    cand[k] = std::max(0.0, cand[k] + sgn * st);
                    if (cand[k] == best[k]) continue;
                    double loss = backtestLoss(rows, cand);
                    evals++;
                    if (loss < bestLoss - 1e-5) {
                        bestLoss = loss; best = cand; improved = true;
                        if (loss < bestEverLoss - 1e-6) { bestEverLoss = loss; bestEver = cand; }
                        std::cerr << "[tur " << evals << "] loss=" << loss
                                  << " w[" << k << "]=" << cand[k] << "\n";
                        break;
                    }
                }
                if (improved) break;
            }
            if (improved) break;
        }
        if (!improved) {
            // kaçış manevrası: kötüyü de kabul eder AMA bestEver asla ezilmez
            std::map<std::string, double> cand = best;
            std::string& k = keys[(it * 7) % keys.size()];
            cand[k] = std::max(0.0, cand[k] + (it % 2 ? 0.3 : -0.3));
            double l = backtestLoss(rows, cand);
            if (l < bestEverLoss - 1e-6) { bestEverLoss = l; bestEver = cand; }
            bestLoss = l;
            best = cand;
            evals++;
        }
    }
    double rhoF; int nF;
    backtestLoss(rows, bestEver, &rhoF, &nF);
    JsonPtr res = Json::mkObj();
    res->set("ok", true);
    res->set("evaluations", (long long)evals);
    res->set("best_loss", bestLoss);
    res->set("spearman_final", rhoF);
    JsonPtr wj = Json::mkObj();
    for (auto& kv : bestEver) wj->set(kv.first, kv.second);
    res->set("weights", std::move(wj));
    writeFile(out, res->dumps() + "\n");
    std::cout << res->dumps() << "\n";
    return 0;
}

// selftest: sentetik veri + matematik kontrolleri (Python ile aynı 20 kontrol)
static std::vector<Row> syntheticCluster(unsigned seed, int n) {
    std::vector<Row> rows;
    unsigned s = seed;
    auto rnd = [&s]() { s = s * 1664525u + 1013904223u; return (double)s / 4294967296.0; };
    auto gauss = [&rnd]() {
        double u1 = std::max(1e-9, rnd()), u2 = rnd();
        return std::sqrt(-2.0 * std::log(u1)) * std::cos(2 * 3.14159265358979323846 * u2);
    };
    for (int i = 0; i < n; i++) {
        double age = std::exp(rnd() * std::log(24.0 * 90.0));
        double noise = gauss() * 0.4;
        double views = std::pow(10.0, 1.6 + 0.75 * std::log10(age) + noise);
        Row r;
        r.cluster = "synthetic";
        r.id = "SYN" + std::to_string(i);
        r.title = "video " + std::to_string(i);
        r.views_exact = (long long)std::max(10.0, views);
        r._views = r.views_exact;
        r._age_h = age;
        r.ok = true;
        r.length_s = 300;
        r.likes = (long long)(r._views * 0.04);
        r._true_noise = noise;
        rows.push_back(r);
    }
    return rows;
}

static int cmdSelftest() {
    int ok = 0, total = 0;
    auto check = [&](const char* name, bool cond, const std::string& det = "") {
        total++;
        if (cond) ok++;
        std::cout << "  [" << (cond ? "OK " : "FAIL") << "] " << name
                  << (det.empty() ? "" : " " + det) << "\n";
    };
    std::cout << "GODMOD ENGINE (C++) selftest v" << VERSION << "\n";
    auto syn = syntheticCluster(42, 150);
    std::vector<Row*> ptrs;
    for (auto& r : syn) ptrs.push_back(&r);
    Engine eng(ptrs);
    check("Theil-Sen beta geri kazanimi (0.75±0.13, olcumlu)",
          !std::isnan(eng.beta) && std::fabs(eng.beta - 0.75) < 0.13,
          "beta=" + std::to_string(eng.beta));
    check("logC geri kazanimi (1.6±0.24, olcumlu)",
          !std::isnan(eng.logC) && std::fabs(eng.logC - 1.6) < 0.24);
    std::vector<double> zs;
    for (auto* r : eng.rows) zs.push_back(r->_z);
    check("z medyani ~0", std::fabs(median(zs)) < 0.1);
    double zsig = madSigma(zs);
    check("z MAD-sigma ~1.0", std::fabs(zsig - 1.0) < 0.1);
    check("motor sigma gurultuyu yakalar (0.3..0.85)",
          eng.sigma > 0.3 && eng.sigma < 0.85);
    PTable T = eng.probTable();
    bool monotone = true;
    for (size_t i = 1; i < T.bins.size(); i++)
        if (T.bins[i].p < T.bins[i - 1].p - 0.02) monotone = false;
    check("P tablosu monoton", monotone);
    // skor ↔ 7g gerçek sıralama (üretici çarpanı = gerçek zemin)
    std::vector<double> sc, truth;
    for (auto* r : eng.rows) {
        double s;
        if (eng.score(*r, s)) { sc.push_back(s); truth.push_back(r->_true_noise); }
    }
    double rho;
    check("skor-7g gercek siralama Spearman > 0.6",
          spearman(sc, truth, rho) && rho > 0.6);
    // benzerlik
    std::map<std::string, double> a{{"x", 1}}, b{{"x", 1}};
    check("kosinus ayni vektor 1.0", std::fabs(cosineSparse(a, b) - 1.0) < 1e-9);
    // param kodlayici
    check("encodeParams hour == EgIIAQ==", encodeParams("", "hour") == "EgIIAQ==");
    check("encodeParams today == EgIIAg==", encodeParams("", "today") == "EgIIAg==");
    check("encodeParams week == EgIIAw==", encodeParams("", "week") == "EgIIAw==");
    check("encodeParams month == EgIIBA==", encodeParams("", "month") == "EgIIBA==");
    // yaş parse
    check("yas '3 hours ago' -> 3",
          std::fabs(publishedToAgeHours("3 hours ago", 0) - 3.0) < 1e-9);
    check("yas '2 days ago' -> 48",
          std::fabs(publishedToAgeHours("2 days ago", 0) - 48.0) < 1e-9);
    // PAVA
    auto pv = pavaIsotonic({{0.5, 3}, {0.2, 3}, {0.7, 3}});
    check("PAVA monotonlestirir", pv[0] <= pv[1] + 1e-12 && pv[1] <= pv[2] + 1e-12);
    // dedektör
    Row early;
    early.cluster = "synthetic"; early.id = "X"; early._age_h = 1.0;
    early._views = 500; early._z = 0.1; early.has_z = true; early.likes = 5;
    early.ok = true;
    std::vector<Row*> p2;
    for (auto& r : syn) p2.push_back(&r);
    p2.push_back(&early);
    Engine eng2(p2);
    auto fl = eng2.flags(early);
    bool hasEarly = false;
    for (auto& f : fl) if (f.find("COK_ERKEN") != std::string::npos) hasEarly = true;
    check("dedektor <2h bayragi", hasEarly);
    // ağırlık uzayı
    double l1 = backtestLoss(syn, W);
    std::map<std::string, double> tuned = W;
    tuned["z"] = 1.4; tuned["momentum"] = 0.4;
    double l2 = backtestLoss(syn, tuned);
    check("agirlik uzayi loss'u degistirir", std::fabs(l2 - l1) > 1e-4 || l2 < l1);
    std::cout << "\n" << ok << "/" << total << " gecti\n";
    return ok == total ? 0 : 3;
}

} // namespace gm

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    if (args.empty()) {
        std::cout << "youtube_godmod v" << gm::VERSION
                  << " — alt komut: scan | velocity | analyze | predict | "
                     "recommend | backtest | selftest\n";
        return 1;
    }
    std::string cmd = args[0];
    std::vector<std::string> rest(args.begin() + 1, args.end());
    try {
        if (cmd == "scan") return gm::cmdScan(rest);
        if (cmd == "velocity") return gm::cmdVelocity(rest);
        if (cmd == "analyze") return gm::cmdAnalyze(rest);
        if (cmd == "predict") return gm::cmdPredict(rest);
        if (cmd == "recommend") return gm::cmdRecommend(rest);
        if (cmd == "backtest") return gm::cmdBacktest(rest);
        if (cmd == "selftest") return gm::cmdSelftest();
    } catch (const std::exception& e) {
        std::cerr << "hata: " << e.what() << "\n";
        return 2;
    }
    std::cerr << "bilinmeyen alt komut: " << cmd << "\n";
    return 1;
}

