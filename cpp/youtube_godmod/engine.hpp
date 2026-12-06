// engine.hpp — GODMOD ENGINE matematik çekirdeği (paylaşılan başlık)
//
// SIFIR AI / SIFIR ML. Saf, şeffaf istatistik:
//   · Theil-Sen medyan eğri (V(t)=C·t^β, log-uzay, dx≥0.15 filtre)
//   · MAD z-skoru + deneysel Bayes P(top %10) tablosu (Laplace + PAVA izotonik)
//   · skor = donmuş ağırlıklarla z + momentum + etkileşim + logV
//   · işe yaramaz öneri dedektörü (6 bayrak)
//   · Spearman sıra korelasyonu (bağ sıralamalı)
//   · iki-snapshot Δviews (kesin ölçüm) veri modeli
//
// KULLANANLAR:
//   · youtube_godmod.cpp  (bağımsız CLI aracı — scan/velocity/analyze/...)
//   · userpanel/src/yt_godmod.cpp (panel /api/godmod/* uçları — v1.6.0)
// İkisi de BU başlıktaki tek matematik çekirdeğini kullanır → parite garantili.
// Dürüst kural: bu dosyada hiçbir "siyah kutu" yok — her formül tek satırda okunur.

#pragma once
#include "common/httpx.hpp"
#include "common/json.hpp"
#include "common/util.hpp"

#include <fstream>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <iomanip>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using jt::Json;
using jt::JsonPtr;
using namespace jt;   // util.hpp: split/trim/numFromText/lengthS/fVarint/fMsg/b64encode...

namespace gm {

static const char* VERSION = "1.0.2";
static const double HORIZON_H = 168.0;   // 7 gün (saat)
static const double TOP_FRAC = 0.10;

// Dondurulmuş ağırlıklar — 2026-12-06 backtest (535 video, 12 küme, 2441 değerlendirme,
// GERÇEK 391 çift Δviews zemini; loss 0.2158 → 0.2001; skor↔izlenme Spearman 0.779 → 0.821)
static std::map<std::string, double> W = {
    {"z", 1.54}, {"momentum", 0.50}, {"engage", 0.00}, {"logv", 1.15}, {"dur", 0.05}};


// =============================================================== MATEMATİK
static double median(std::vector<double> xs) {
    if (xs.empty()) return NAN;
    std::sort(xs.begin(), xs.end());
    size_t n = xs.size();
    return (n % 2) ? xs[n / 2] : (xs[n / 2 - 1] + xs[n / 2]) / 2.0;
}

static double quantile(std::vector<double> xs, double q) {
    if (xs.empty()) return NAN;
    std::sort(xs.begin(), xs.end());
    if (xs.size() == 1) return xs[0];
    double pos = q * (double)(xs.size() - 1);
    size_t lo = (size_t)std::floor(pos);
    size_t hi = std::min(lo + 1, xs.size() - 1);
    return xs[lo] + (xs[hi] - xs[lo]) * (pos - (double)lo);
}

static double madSigma(const std::vector<double>& xs) {
    if (xs.size() < 2) return NAN;
    double med = median(xs);
    std::vector<double> dev;
    dev.reserve(xs.size());
    for (double x : xs) dev.push_back(std::fabs(x - med));
    return 1.4826 * median(dev);
}

// Theil-Sen: log-uzayda ikili eğim medyanı — aykırı değerlere sağlam, 2 parametre
// dx >= 0.15 (log10 ≈ 1.4x yaş farkı): küçük yaş aralıklı çiftler gürültülü
// eğim üretir — filtrelenir (olgun-altyapı örneğinde beta sapması düzeldi).
static bool theilSenFit(const std::vector<std::pair<double, double>>& pts,
                        double& beta, double& logC) {
    std::vector<std::pair<double, double>> lp;   // (log10 t, log10 V)
    for (auto& p : pts)
        if (p.first >= 1 && p.second >= 1)
            lp.emplace_back(std::log10(p.first), std::log10(p.second));
    if (lp.size() < 4) return false;
    std::vector<double> slopes;
    for (size_t i = 0; i < lp.size(); i++)
        for (size_t j = i + 1; j < lp.size(); j++) {
            double dx = lp[j].first - lp[i].first;
            if (dx >= 0.15) slopes.push_back((lp[j].second - lp[i].second) / dx);
        }
    if (slopes.empty()) return false;
    beta = median(slopes);
    std::vector<double> inter;
    for (auto& p : lp) inter.push_back(p.second - beta * p.first);
    logC = median(inter);
    return true;
}

// ---- v1.0.2 ek formüller (klasik, tek satırda okunur) ----

// Wilson %95 alt sınır: p̂=k/n oranının GÜVENİLİR alt sınırı — küçük n'de
// yanıltan yüksek oranları cezalar (beğeni oranı kalitesi için kullanılır)
static double wilsonLB(long long k, long long n, double z = 1.96) {
    if (n <= 0 || k < 0) return 0.0;
    double p = (double)k / (double)n, z2 = z * z;
    double d = z2 / (double)n;
    // sqrt(p(1−p)/n + z²/(4n²)) — z²/(4n) DEĞİL (öz-testin yakaladığı hata)
    double m = p * (1.0 - p) / (double)n + z2 / (4.0 * (double)n * (double)n);
    return (p + d / 2.0 - z * std::sqrt(m < 0 ? 0 : m)) / (1.0 + d);
}

// Dairesel ortalama (yayın saati, 24h periyot): θ=2π·h/24 — 23:00 ve 01:00
// ortalaması 12:00 DEĞİL 00:00'dır (aritmetik ortalamanın klasik hatası).
// döner: {ortalama_saat 0..24, yoğunluk R 0..1} — R≈1: saatler sıkı kümeleşik
static std::pair<double, double> circularHourMean(const std::vector<double>& localHours) {
    double sx = 0, sy = 0; long long n = 0;
    for (double h : localHours) {
        double th = h * 0.26179938779914943654;   // 2π/24
        sx += std::cos(th); sy += std::sin(th);
        n++;
    }
    if (!n) return {NAN, 0.0};
    double R = std::sqrt(sx * sx + sy * sy) / (double)n;
    double m = std::atan2(sy, sx) / 0.26179938779914943654;
    if (m < 0) m += 24.0;
    return {m, R};
}

// Katlanma süresi: V(t)=C·t^β eğrisinde yaşı t olan video
// t·(2^(1/β)−1) saat sonra iki katına çıkar (β>0; değilse tanımsız)
static double doublingHours(double beta, double ageH) {
    if (!(beta > 0.05) || ageH <= 0) return NAN;
    return ageH * (std::pow(2.0, 1.0 / beta) - 1.0);
}

// Rejim sınıflandırması (β'dan, donmuş şeffaf eşikler):
//   β≥1.15 PATLAMA (üstdoğrusal) · 0.85–1.15 BÜYÜME (doğrusal)
//   0.50–0.85 YAVAŞLAMA · <0.50 DURAGAN (doyma)
static const char* regimeOf(double beta) {
    if (std::isnan(beta)) return "";
    if (beta >= 1.15) return "PATLAMA";
    if (beta >= 0.85) return "BUYUME";
    if (beta >= 0.50) return "YAVASLAMA";
    return "DURAGAN";
}

// Jackknife β standart hatası: her gözlemi tek tek bırak-yeniden fit et,
// se = √((n−1)/n · Σ(β_i−β̄)²) — klasik leave-one-out (Efron, 1979)
// maliyet sınırı: >120 nokta → 120'ye kadar düzenli alt-örnekleme
static double theilSenBetaSe(std::vector<std::pair<double, double>> pts) {
    if (pts.size() < 10) return NAN;
    if (pts.size() > 120) {
        std::vector<std::pair<double, double>> sub;
        size_t stride = (pts.size() + 119) / 120;
        for (size_t i = 0; i < pts.size(); i += stride) sub.push_back(pts[i]);
        pts = std::move(sub);
    }
    std::vector<double> betas;
    for (size_t skip = 0; skip < pts.size(); skip++) {
        std::vector<std::pair<double, double>> one;
        one.reserve(pts.size() - 1);
        for (size_t i = 0; i < pts.size(); i++)
            if (i != skip) one.push_back(pts[i]);
        double b, c;
        if (theilSenFit(one, b, c)) betas.push_back(b);
    }
    if (betas.size() < 10) return NAN;
    double mean = 0;
    for (double b : betas) mean += b;
    mean /= (double)betas.size();
    double s2 = 0;
    for (double b : betas) s2 += (b - mean) * (b - mean);
    double n = (double)betas.size();
    return std::sqrt(s2 * (n - 1.0) / n);
}

// Spearman (bağ sıralamalarıyla)
static bool spearman(const std::vector<double>& a, const std::vector<double>& b, double& rho) {
    auto ranks = [](const std::vector<double>& xs) {
        size_t n = xs.size();
        std::vector<size_t> ord(n);
        for (size_t i = 0; i < n; i++) ord[i] = i;
        std::sort(ord.begin(), ord.end(),
                  [&](size_t x, size_t y) { return xs[x] < xs[y]; });
        std::vector<double> rk(n, 0.0);
        size_t i = 0;
        while (i < n) {
            size_t j = i;
            while (j + 1 < n && xs[ord[j + 1]] == xs[ord[i]]) j++;
            double avg = ((double)i + (double)j) / 2.0 + 1.0;
            for (size_t k = i; k <= j; k++) rk[ord[k]] = avg;
            i = j + 1;
        }
        return rk;
    };
    if (a.size() != b.size() || a.size() < 3) return false;
    auto ra = ranks(a), rb = ranks(b);
    double n = (double)a.size();
    double d2 = 0;
    for (size_t i = 0; i < a.size(); i++) d2 += (ra[i] - rb[i]) * (ra[i] - rb[i]);
    rho = 1.0 - 6.0 * d2 / (n * (n * n - 1.0));
    return true;
}

// PAVA izotonik regresyon (artan) — küçük kovaların gürültüsünü birleştirir
static std::vector<double> pavaIsotonic(const std::vector<std::pair<double, double>>& pn) {
    struct Blk { double p, w; int cnt; };
    std::vector<Blk> blks;
    for (auto& x : pn) blks.push_back({x.first, x.second, 1});
    size_t i = 0;
    while (i + 1 < blks.size()) {
        if (blks[i].p <= blks[i + 1].p + 1e-12) { i++; continue; }
        double p = (blks[i].p * blks[i].w + blks[i + 1].p * blks[i + 1].w)
                 / (blks[i].w + blks[i + 1].w);
        double w = blks[i].w + blks[i + 1].w;
        int c = blks[i].cnt + blks[i + 1].cnt;
        blks[i] = {p, w, c};
        blks.erase(blks.begin() + (long)i + 1);
        if (i > 0) i--;
    }
    std::vector<double> out;
    for (auto& b : blks)
        for (int k = 0; k < b.cnt; k++) out.push_back(b.p);
    return out;
}

static double cosineSparse(const std::map<std::string, double>& a,
                           const std::map<std::string, double>& b) {
    if (a.empty() || b.empty()) return 0.0;
    double num = 0;
    auto ib = b.begin();
    for (auto& kv : a) {
        ib = b.lower_bound(kv.first);
        if (ib != b.end() && ib->first == kv.first) num += kv.second * ib->second;
    }
    double da = 0, db = 0;
    for (auto& kv : a) da += kv.second * kv.second;
    for (auto& kv : b) db += kv.second * kv.second;
    if (da <= 0 || db <= 0) return 0.0;
    return num / (std::sqrt(da) * std::sqrt(db));
}

// =============================================================== SATIR MODELİ
struct Row {
    std::string cluster, window, id, title, author;
    long long views_n = 0, views_exact = 0, likes = 0, comment_count = 0, length_s = 0;
    std::string published, rel_date, date_text, description, snippet;
    double ts = 0, ts_first_seen = 0, age_h_first_seen = 0;
    // motor alanları
    bool ok = false;
    long long _views = 0;
    double _age_h = 0, _z = 0;
    bool has_z = false;
    double _true_noise = 0;   // selftest sentetiği için
};

static std::string gRunsText(const Json* n) {
    return jt::runsText(n);
}

// '3 hours ago' / '2 gün önce' / 'Dec 6, 2026' → saat
// Taşınabilir zaman: timegm yok (MinGW) → days-from-civil (Hinnant) saf matematik
static double ymdToEpoch(int y, int m, int d) {
    y -= m <= 2;
    long era = (y >= 0 ? y : y - 399) / 400;
    long yoe = (long)y - era * 400;
    long doy = (153L * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    long days = era * 146097 + doe - 719468;
    return (double)days * 86400.0;
}

static double publishedToAgeHours(const std::string& text, double now) {
    if (text.empty()) return -1;
    std::string t = toLower(text);
    std::smatch m;
    static const std::map<std::string, double> uEN = {
        {"second", 1.0 / 3600}, {"minute", 1.0 / 60}, {"hour", 1.0},
        {"day", 24.0}, {"week", 168.0}, {"month", 730.0}, {"year", 8760.0}};
    static const std::map<std::string, double> uTR = {
        {"saniye", 1.0 / 3600}, {"dakika", 1.0 / 60}, {"saat", 1.0},
        {"gün", 24.0}, {"gun", 24.0}, {"hafta", 168.0},
        {"ay", 730.0}, {"yıl", 8760.0}, {"yil", 8760.0}};
    // önek eşleşmesi: "minutes" → "minute" (kelime sınırı YOK, bilinçli)
    std::regex reNum(R"((\d+)\s*(second|minute|hour|day|week|month|year|saniye|dakika|saat|gun|gün|hafta|ay|yil|yıl))");
    std::sregex_iterator ri(t.begin(), t.end(), reNum), rend;
    for (; ri != rend; ++ri) {
        double n = (double)std::atoll(ri->str(1).c_str());
        std::string u = ri->str(2);
        auto e = uEN.find(u);
        if (e != uEN.end()) return n * e->second;
        auto r = uTR.find(u);
        if (r != uTR.end()) return n * r->second;
    }
    // tam tarih: "Dec 6, 2026" / "6 Ara 2026" / "2026-12-06"
    static std::map<std::string, int> MON = {
        {"jan", 1}, {"feb", 2}, {"mar", 3}, {"apr", 4}, {"may", 5}, {"jun", 6},
        {"jul", 7}, {"aug", 8}, {"sep", 9}, {"oct", 10}, {"nov", 11}, {"dec", 12},
        {"oca", 1}, {"şub", 2}, {"sub", 2}, {"nis", 4}, {"haz", 6}, {"tem", 7},
        {"ağu", 8}, {"agu", 8}, {"eyl", 9}, {"eka", 10}, {"kas", 11}, {"ara", 12}};
    std::regex reMDY(R"(([a-zçğıöşü]{3})[a-zçğıöşü]*\s+(\d{1,2}),?\s+(\d{4}))");
    if (std::regex_search(t, m, reMDY) && MON.count(m.str(1).substr(0, 3))) {
        double ts_ = ymdToEpoch(std::atoi(m.str(3).c_str()),
                                MON[m.str(1).substr(0, 3)], std::atoi(m.str(2).c_str()));
        return std::max(0.0, (now - ts_) / 3600.0);
    }
    std::regex reDMY(R"((\d{1,2})\s+([a-zçğıöşü]{3})[a-zçğıöşü]*\.?,?\s+(\d{4}))");
    if (std::regex_search(t, m, reDMY) && MON.count(m.str(2).substr(0, 3))) {
        double ts_ = ymdToEpoch(std::atoi(m.str(3).c_str()),
                                MON[m.str(2).substr(0, 3)], std::atoi(m.str(1).c_str()));
        return std::max(0.0, (now - ts_) / 3600.0);
    }
    std::regex reYMD(R"((\d{4})-(\d{2})-(\d{2}))");
    if (std::regex_search(t, m, reYMD)) {
        double ts_ = ymdToEpoch(std::atoi(m.str(1).c_str()),
                                std::atoi(m.str(2).c_str()), std::atoi(m.str(3).c_str()));
        return std::max(0.0, (now - ts_) / 3600.0);
    }
    return -1;
}

static JsonPtr rowToJson(const Row& r) {
    JsonPtr j = Json::mkObj();
    j->set("cluster", r.cluster);  j->set("window", r.window);
    j->set("id", r.id);            j->set("title", r.title);
    j->set("author", r.author);
    if (r.views_n) j->set("views_n", r.views_n);
    if (r.views_exact) j->set("views_exact", r.views_exact);
    if (r.likes) j->set("likes", r.likes);
    if (r.comment_count) j->set("comment_count", r.comment_count);
    if (r.length_s) j->set("length_s", r.length_s);
    if (!r.published.empty()) j->set("published", r.published);
    if (!r.rel_date.empty()) j->set("rel_date", r.rel_date);
    if (!r.date_text.empty()) j->set("date_text", r.date_text);
    if (!r.description.empty()) j->set("description", r.description);
    if (!r.snippet.empty()) j->set("snippet", r.snippet);
    j->set("ts", r.ts);
    j->set("ts_first_seen", r.ts_first_seen);
    j->set("age_h_first_seen", r.age_h_first_seen);
    return j;
}

static Row rowFromJson(const Json* j) {
    Row r;
    auto S = [&](const char* k) { const Json* v = j->get(k); return v ? v->asStr() : ""; };
    auto I = [&](const char* k) { const Json* v = j->get(k); return v ? v->asInt() : 0LL; };
    auto D = [&](const char* k) { const Json* v = j->get(k); return v ? v->asDbl() : 0.0; };
    r.cluster = S("cluster"); r.window = S("window"); r.id = S("id");
    r.title = S("title");     r.author = S("author");
    r.views_n = I("views_n"); r.views_exact = I("views_exact");
    r.likes = I("likes");      r.comment_count = I("comment_count");
    r.length_s = I("length_s");
    r.published = S("published"); r.rel_date = S("rel_date");
    r.date_text = S("date_text"); r.description = S("description");
    r.snippet = S("snippet");
    r.ts = D("ts"); r.ts_first_seen = D("ts_first_seen");
    r.age_h_first_seen = D("age_h_first_seen");
    return r;
}

static void prepRow(Row& r, double now) {
    r.ok = false;
    long long views = r.views_exact ? r.views_exact : r.views_n;
    if (views <= 0) return;
    double age = -1;
    if (!r.rel_date.empty()) age = publishedToAgeHours(r.rel_date, now);
    if (age < 0 && !r.published.empty()) age = publishedToAgeHours(r.published, now);
    if (age < 0 && r.age_h_first_seen > 0 && r.ts > 0)
        age = r.age_h_first_seen + (r.ts - r.ts_first_seen) / 3600.0;
    if (age <= 0 || age > 24.0 * 400) return;
    r._views = views;
    r._age_h = std::max(age, 0.05);
    r.ok = true;
}

// =============================================================== MOTOR
struct PBin { double z_lo, z_hi, p_raw, p; long long n, top; };

struct PTable {
    bool ok = false;
    long long mature_n = 0, n_top = 0;
    std::vector<PBin> bins;
    double pFor(double z) const {
        for (auto& b : bins) {
            double lo = b.z_lo < -90 ? -1e9 : b.z_lo;
            double hi = b.z_hi > 90 ? 1e9 : b.z_hi;
            if (lo <= z && z < hi) return b.p;
        }
        return NAN;
    }
};

struct Engine {
    std::vector<Row*> rows;
    double beta = NAN, logC = NAN, sigma = NAN, betaSe = NAN;   // betaSe: jackknife

    explicit Engine(std::vector<Row*>& rs) : rows(rs) {
        fitCurve();
        for (auto* r : rows) {
            if (!std::isnan(beta)) {
                double pred = logC + beta * std::log10(std::max(r->_age_h, 0.1));
                r->_z = (std::log10((double)r->_views) - pred) / sigma;
                r->has_z = true;
            } else {
                r->has_z = false;
            }
        }
    }

    void fitCurve() {
        // TÜM noktalar (yaş >= 1h): olgun-altyapı uydurması varyansı yükseltir
        // (ölçüm: 82 nokta, tek örnekte beta 0.75→0.52 sapması); tüm noktalar
        // hem daha fazla veri hem tam menzil verir. Aykırı etki Theil-Sen'de düşük.
        std::vector<std::pair<double, double>> pts;
        for (auto* r : rows)
            if (r->_age_h >= 1 && r->_views > 0)
                pts.emplace_back(r->_age_h, (double)r->_views);
        if (pts.size() < 4) return;
        if (!theilSenFit(pts, beta, logC)) return;
        std::vector<double> resid;
        for (auto& p : pts)
            resid.push_back(std::log10(p.second) - (logC + beta * std::log10(p.first)));
        sigma = std::max(madSigma(resid), 0.15);
        betaSe = theilSenBetaSe(std::move(pts));   // v1.0.2: β güven aralığı
    }

    PTable probTable(double horizonH = HORIZON_H) const {
        PTable T;
        double bands[4][2] = {{horizonH, horizonH * 2}, {horizonH * 2, horizonH * 4},
                              {horizonH * 4, horizonH * 8}, {horizonH * 8, 1e18}};
        std::vector<const Row*> mature;
        for (auto* r : rows)
            if (r->has_z && r->_age_h >= horizonH && r->_views > 0) mature.push_back(r);
        if (mature.size() < 8) return T;
        std::set<const Row*> winners;
        for (auto& b : bands) {
            std::vector<const Row*> grp;
            for (auto* r : mature)
                if (r->_age_h >= b[0] && r->_age_h < b[1]) grp.push_back(r);
            if (grp.size() < 5) continue;
            std::vector<double> vv;
            for (auto* r : grp) vv.push_back((double)r->_views);
            double thr = quantile(vv, 1.0 - TOP_FRAC);
            for (auto* r : grp) if ((double)r->_views >= thr) winners.insert(r);
        }
        if (winners.empty()) {
            std::vector<double> vv;
            for (auto* r : mature) vv.push_back((double)r->_views);
            double thr = quantile(vv, 1.0 - TOP_FRAC);
            for (auto* r : mature) if ((double)r->_views >= thr) winners.insert(r);
        }
        double zedges[] = {-99, -1.5, -0.75, -0.25, 0.25, 0.75, 1.5, 2.5, 99};
        std::vector<std::pair<double, double>> pn;
        for (int i = 0; i < 8; i++) {
            PBin b{zedges[i], zedges[i + 1], 0, 0, 0, 0};
            for (auto* r : mature) {
                if (r->_z >= zedges[i] && r->_z < zedges[i + 1]) {
                    b.n++;
                    if (winners.count(r)) b.top++;
                }
            }
            b.p_raw = (double)(b.top + 1) / (double)(b.n + 2);   // Laplace
            pn.emplace_back(b.p_raw, (double)b.n + 2.0);
            T.bins.push_back(b);
        }
        auto sm = pavaIsotonic(pn);
        for (size_t i = 0; i < T.bins.size() && i < sm.size(); i++)
            T.bins[i].p = std::min(0.999, std::max(0.001, sm[i]));
        T.mature_n = (long long)mature.size();
        T.n_top = (long long)winners.size();
        T.ok = true;
        return T;
    }

    double medianVph() const {
        std::vector<double> v;
        for (auto* r : rows)
            if (r->_views > 0) v.push_back((double)r->_views / std::max(r->_age_h, 0.25));
        return v.empty() ? 1.0 : median(v);
    }

    // skor = w·z + w·momentum + w·etkileşim + w·logv (donmuş ağırlıklar, şeffaf)
    bool score(const Row& r, double& out) const {
        if (!r.has_z) return false;
        double s = W.at("z") * r._z;
        double medV = medianVph();
        double vph = (double)r._views / std::max(r._age_h, 0.25);
        if (vph > 0 && medV > 0) {
            double mom = std::log10(vph / medV);
            s += W.at("momentum") * std::max(-2.0, std::min(2.0, mom));
        }
        if (r.likes > 0 && r._views > 0) {
            std::vector<double> lrs;
            for (auto* x : rows)
                if (x->likes > 0 && x->_views > 0)
                    lrs.push_back((double)x->likes / (double)x->_views);
            double med = lrs.empty() ? 0.03 : median(lrs);
            double e = ((double)r.likes / (double)r._views) / (med > 0 ? med : 0.03);
            s += W.at("engage") * std::max(-2.0, std::min(2.0, std::log10(e + 1e-9)));
        }
        if (!std::isnan(beta)) {
            double vT = std::pow(10.0, logC + beta * std::log10(r._age_h + 24.0));
            if (vT > 0 && r._views > 0)
                s += W.at("logv") * std::max(-2.0, std::min(2.0,
                        std::log10((double)r._views / vT)));
        }
        out = s;
        return true;
    }

    std::vector<std::string> flags(const Row& r) const {
        std::vector<std::string> f;
        if (r._age_h < 2) f.push_back("COK_ERKEN<2h");
        long long nm = 0;
        double maxAge = 0;
        for (auto* x : rows) {
            if (x->has_z && x->_age_h >= HORIZON_H / 2) nm++;
            if (x->_age_h > maxAge) maxAge = x->_age_h;
        }
        if (nm < 8) f.push_back("AZ_KANIT_<8_olgun");
        if (!std::isnan(sigma) && sigma > 1.2) f.push_back("GURULTULU_KUME_sigma>1.2");
        // ekstrapolasyon korumasi: ufuk kume menzilinin 2 katini asiyorsa
        // tahmin dISA tasar — guven dUsUk demektir
        if (r._age_h + HORIZON_H > 2.0 * maxAge)
            f.push_back("UFUK_EKSTRAPOLASYONU");
        if (r.has_z) {
            if (r._z > 5) f.push_back("DAGILIM_DISI_z>5");
            if (r._z < -3) f.push_back("COK_ALTINDA_PERFORMANS");
        }
        // v1.0.2: β istatistiksel olarak sıfırdan ayırt edilemiyor → eğri güvenilmez
        if (!std::isnan(beta) && !std::isnan(betaSe) && betaSe > 1e-9
            && std::fabs(beta) / betaSe < 2.0)
            f.push_back("BETA_BELIRSIZ");
        if (r.likes > 0 && r._views > 0) {
            std::vector<double> lrs;
            for (auto* x : rows)
                if (x->likes > 0 && x->_views > 0)
                    lrs.push_back((double)x->likes / (double)x->_views);
            double med = lrs.empty() ? 0.03 : median(lrs);
            if (med > 0 && (double)r.likes / (double)r._views < 0.3 * med)
                f.push_back("ETKILESIM_TUTARSIZ(bot_suphesi)");
        }
        return f;
    }

    JsonPtr predictJson(const Row& r) const {
        JsonPtr o = Json::mkObj();
        double sc;
        if (!score(r, sc)) {
            o->set("ok", false);
            o->set("why", "egri yok (kume kucuk)");
            return o;
        }
        o->set("ok", true);
        o->set("score", std::round(sc * 1000.0) / 1000.0);
        o->set("z", std::round(r._z * 1000.0) / 1000.0);
        PTable T = probTable();
        if (T.ok) o->set("p_top10", T.pFor(r._z));
        double growth = 1.0;
        if (!std::isnan(beta)) {
            double vT = std::pow(10.0, logC + beta * std::log10(r._age_h));
            double vH = std::pow(10.0, logC + beta * std::log10(r._age_h + HORIZON_H));
            if (vT > 0 && vH > 0) {
                double pers = 0.75 + 0.25 * std::max(0.0, std::min(2.0, r._z)) / 2.0;
                growth = std::pow(vH / vT, pers);
            }
        }
        double vPred = (double)r._views * growth;
        double sig = std::isnan(sigma) ? 0.5 : sigma;
        o->set("views_at_7d", (long long)vPred);
        o->set("ci_lo", (long long)(vPred / std::pow(10.0, sig)));
        o->set("ci_hi", (long long)(vPred * std::pow(10.0, sig)));
        JsonPtr fl = Json::mkArr();
        for (auto& s : flags(r)) fl->push(Json::mkStr(s));
        o->set("flags", std::move(fl));
        return o;
    }

    JsonPtr recommendJson(int limit) const {
        std::vector<std::pair<double, const Row*>> sc;
        for (auto* r : rows) {
            double s;
            if (score(*r, s)) sc.emplace_back(s, r);
        }
        std::sort(sc.begin(), sc.end(),
                  [](auto& a, auto& b) { return a.first > b.first; });
        JsonPtr arr = Json::mkArr();
        int n = 0;
        for (auto& p : sc) {
            if (n++ >= limit) break;
            JsonPtr o = Json::mkObj();
            o->set("id", p.second->id);
            o->set("title", p.second->title);
            o->set("channel", p.second->author);
            o->set("age_h", std::round(p.second->_age_h * 10.0) / 10.0);
            o->set("views", p.second->_views);
            o->set("z", std::round(p.second->_z * 100.0) / 100.0);
            o->set("score", std::round(p.first * 1000.0) / 1000.0);
            o->set("url", "https://youtu.be/" + p.second->id);
            JsonPtr fl = Json::mkArr();
            for (auto& s : flags(*p.second)) fl->push(Json::mkStr(s));
            o->set("flags", std::move(fl));
            arr->push(std::move(o));
        }
        return arr;
    }
};

static void groupClusters(std::vector<Row>& rows,
                          std::map<std::string, std::vector<Row*>>& out) {
    for (auto& r : rows)
        if (r.ok) out[r.cluster.empty() ? "?" : r.cluster].push_back(&r);
}

// =============================================================== KEŞİF (v1.0.1)
// SIFIR KULLANICI GİRDİSİ: tarafsız tohum aramaları (harf/rakam/geometrik
// kelimeler — konu DEĞİL) bugünün yüklemelerini tarar; konular başlıklardan
// TF belge-sıklığı ile KENDİ ÇIKARILIR. YouTube 'browse/trending' ucu bu
// IP kümesinden 400 döndürdüğü için keşif 'search(sort=date, date=today)'
// üstüne kurulur — arama ucu ölçülü çalışıyor (kanıt: 535 video/12 küme).
struct DiscoveredCluster {
    std::string term;              // küme adı (1-2 gram)
    long long df = 0;              // kaç taze başlıkta geçiyor
    bool category = false;         // genel kategori kelimesi mi (music/game/...)
    std::vector<std::string> ids;  // üye video ID'leri (taze)
};

// kategori kelimeleri: gerçek bir KONU değil içerik TÜRÜ/kategorisi — küme
// çıkarılabilir ama "X hakkında video" değil "X FORMATINDA video" okunmalı
// (dürüstlük: UI'da ayrıca işaretlenir)
static bool gmCategoryWord(const std::string& t) {
    static const std::set<std::string> CAT = {
        "game", "games", "gaming", "music", "song", "songs", "room",
        "number", "numbers", "news", "movie", "film", "episode",
        "episodes", "season", "live", "match", "highlights"};
    return CAT.count(t) > 0;
}

// durak kelimeler (TR+EN) — küme adı olamayacak kadar genel olanlar
static bool gmStopword(const std::string& t) {
    static const std::set<std::string> SW = {
        // TR
        "ve","ile","için","ama","fakat","çünkü","bu","şu","o","ben","sen","biz",
        "çok","daha","en","gibi","kadar","sonra","önce","yeni","video","videosu",
        "kisa","kısa","bolum","bölüm","bolumu","bölümü","kendi","nasıl","nasil",
        "nedir","kim","ne","hangi","mu","mi","mı","da","de","ta","te","the",
        // EN
        "and","for","but","because","this","that","with","from","you","your",
        "new","video","shorts","short","official","full","part","how","what",
        "why","who","when","best","top","all","not","are","was","has","have",
        // rakam/tek harf zaten elenir (>=3 koşulu)
    };
    return SW.count(t) > 0;
}

// başlık → küçük harf token listesi (TR/EN harfleri + rakamlar; uzunluk >= 3)
static std::vector<std::string> gmTokenize(const std::string& title) {
    std::vector<std::string> out;
    std::string cur;
    auto flush = [&]() {
        if (cur.size() >= 3 && !gmStopword(cur)) out.push_back(cur);
        cur.clear();
    };
    for (char ch : title) {
        unsigned char c = (unsigned char)ch;
        if (isalnum(c)) {   // ASCII; UTF-8 çok baytlı harfler ayraca düşer — yeterli
            cur += (char)tolower(c);
        } else {
            flush();
        }
    }
    flush();
    return out;
}

// KEŞİF: taze satırlardan (window fark etmez) K küme çıkarır.
// Şeffaf formül: df(term) = terimi içeren taze başlık sayısı;
//   seçim: bigram df≥3 / unigram df≥4 ve df ≤ 0.6·N;
//   sıralama: df + 0.5·bigram (bigram daha spesifik konu — v1.6.3:
//   'room' gibi tesadüfi unigramların anlamlı bigram'a yenilmesi için);
//   örtüşme temizliği: Jaccard > 0.6 olan terimden düşük olan atılır.
static std::vector<DiscoveredCluster> discoverClusters(
        const std::vector<Row*>& fresh, int K) {
    std::vector<DiscoveredCluster> out;
    size_t N = fresh.size();
    if (N < 12) return out;   // az kanıt — küme uydurulmaz
    // 1) başlık başına token listesi
    std::map<size_t, std::vector<std::string>> toks;
    for (size_t i = 0; i < N; i++) toks[i] = gmTokenize(fresh[i]->title);
    // 2) unigram + bitişik bigram belge sıklığı
    struct TermInfo { long long df = 0; double views = 0;
                      std::set<size_t> docs; std::string bigram; };
    std::map<std::string, TermInfo> terms;
    for (auto& kv : toks) {
        auto& ts = kv.second;
        std::set<std::string> seen;
        for (size_t j = 0; j < ts.size(); j++) {
            seen.insert(ts[j]);
            if (j + 1 < ts.size()) seen.insert(ts[j] + " " + ts[j + 1]);
        }
        for (auto& t : seen) {
            TermInfo& ti = terms[t];
            ti.df++; ti.docs.insert(kv.first);
            if (t.find(' ') == std::string::npos) ti.bigram.clear();
            else ti.bigram = t;
            ti.views += (double)(fresh[kv.first]->_views ? fresh[kv.first]->_views
                                                          : fresh[kv.first]->views_n);
        }
    }
    // 3) filtre + sıralama (bigram önceliği: +0.5 puan — daha spesifik konu)
    std::vector<std::pair<std::string, TermInfo*>> cand;
    for (auto& kv : terms) {
        long long minDf = kv.first.find(' ') != std::string::npos ? 3 : 4;
        if (kv.second.df >= minDf && kv.second.df <= (long long)(0.6 * (double)N))
            cand.emplace_back(kv.first, &kv.second);
    }
    std::sort(cand.begin(), cand.end(), [](auto& a, auto& b) {
        double sa = (double)a.second->df + (a.first.find(' ') != std::string::npos ? 0.5 : 0.0);
        double sb = (double)b.second->df + (b.first.find(' ') != std::string::npos ? 0.5 : 0.0);
        if (std::fabs(sa - sb) > 1e-9) return sa > sb;
        return a.second->views > b.second->views;
    });
    // 4) örtüşme temizliği (Jaccard) + ilk K
    for (auto& c : cand) {
        if ((int)out.size() >= K) break;
        bool clash = false;
        for (auto& o : out) {
            std::set<size_t> inter;
            auto& od = terms[o.term].docs;
            std::set_intersection(c.second->docs.begin(), c.second->docs.end(),
                                  od.begin(), od.end(),
                                  std::inserter(inter, inter.begin()));
            size_t uni = c.second->docs.size() + od.size() - inter.size();
            if (uni && (double)inter.size() / (double)uni > 0.6) { clash = true; break; }
        }
        if (clash) continue;
        DiscoveredCluster dc;
        dc.term = c.first;
        dc.df = c.second->df;
        dc.category = gmCategoryWord(c.first);   // v1.6.3: kategori mi, konu mu?
        for (auto di : c.second->docs) dc.ids.push_back(fresh[di]->id);
        out.push_back(std::move(dc));
    }
    return out;
}

// =============================================================== AĞ
// (ağ katmanı — youtube_godmod.cpp içinde ItClient)// protobuf filtre parametresi (Python encode_params birebir)
static std::string encodeParams(const std::string& sort, const std::string& date) {
    static std::map<std::string, int> SORTS = {{"relevance", 0}, {"rating", 1},
                                               {"date", 2}, {"views", 3}};
    static std::map<std::string, int> DATES = {{"hour", 1}, {"today", 2},
                                               {"week", 3}, {"month", 4}, {"year", 5}};
    std::string sub;
    if (!date.empty() && DATES.count(date)) sub += fVarint(1, (unsigned)DATES[date]);
    std::string out;
    if (!sort.empty() && SORTS.count(sort) && SORTS[sort])
        out += fVarint(1, (unsigned)SORTS[sort]);
    if (!sub.empty()) out += fMsg(2, sub);
    return out.empty() ? "" : b64encode(out);
}

// =============================================================== AĞ (İç müşteri)
struct ItClient {
    jt::HttpClient cli;
    explicit ItClient(const std::string& proxy = "")
        : cli("https://www.youtube.com", nullptr, nullptr,
              "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
              "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", 25000, proxy) {}

    static JsonPtr ctx() {
        JsonPtr c = Json::mkObj();
        JsonPtr cl = Json::mkObj();
        cl->set("clientName", "WEB");
        cl->set("clientVersion", "2.20241201.00.00");
        cl->set("hl", "en");
        cl->set("gl", "US");
        c->set("client", std::move(cl));
        return c;
    }

    JsonPtr search(const std::string& query, const std::string& params) {
        JsonPtr body = Json::mkObj();
        body->set("context", ctx());
        body->set("query", query);
        if (!params.empty()) body->set("params", params);
        return cli.post("/youtubei/v1/search?prettyPrint=false", *body);
    }

    JsonPtr next(const std::string& videoId) {
        JsonPtr body = Json::mkObj();
        body->set("context", ctx());
        body->set("videoId", videoId);
        return cli.post("/youtubei/v1/next?prettyPrint=false", *body);
    }
};

static void enrichKunye(ItClient& it, Row& r) {
    JsonPtr d;
    try {
        d = it.next(r.id);
    } catch (const std::exception&) { return; }
    if (!d) return;
    const Json* contents = d->get("contents");
    if (!contents) return;
    // videoPrimaryInfoRenderer / videoSecondaryInfoRenderer'ı bul
    const Json *pri = nullptr, *sec = nullptr;
    std::vector<const Json*> c1;
    contents->walk("videoPrimaryInfoRenderer", c1);
    if (!c1.empty()) pri = c1[0];
    contents->walk("videoSecondaryInfoRenderer", c1);
    if (!c1.empty()) sec = c1[0];
    if (!pri) return;
    const Json* vc = pri->get("viewCount");
    if (vc) {
        const Json* vcr = vc->get("videoViewCountRenderer");
        if (vcr) {
            const Json* vcc = vcr->get("viewCount");
            if (vcc) {
                std::string vt = gRunsText(vcc);
                std::string digits;
                for (char ch : vt)
                    if (isdigit((unsigned char)ch)) digits += ch;
                if (!digits.empty()) r.views_exact = std::atoll(digits.c_str());
            }
        }
    }
    const Json* dt = pri->get("dateText");
    if (dt) r.date_text = gRunsText(dt);
    const Json* rd = pri->get("relativeDateText");
    if (rd) r.rel_date = gRunsText(rd);
    // beğeni (segmentedLikeDislikeButtonViewModel — iki seviye + fallback)
    const Json* va = pri->get("videoActions");
    if (va) {
        const Json* mr = va->get("menuRenderer");
        if (mr) {
            const Json* tl = mr->get("topLevelButtons");
            if (tl && tl->isArr()) {
                for (auto& bV : tl->arr) {
                    const Json* b = bV ? bV.get() : nullptr;
                    if (!b) continue;
                    const Json* seg = b->get("segmentedLikeDislikeButtonViewModel");
                    if (!seg) continue;
                    const Json* like = seg->get("likeButtonViewModel");
                    if (!like) continue;
                    const Json* like2 = like->get("likeButtonViewModel");
                    if (!like2) continue;
                    const Json* tog = like2->get("toggleButtonViewModel");
                    if (!tog) continue;
                    // yeni şema: toggleButtonViewModel.toggleButtonViewModel.defaultButtonViewModel.buttonViewModel
                    const Json* tog2 = tog->get("toggleButtonViewModel");
                    const Json* def = tog2 ? tog2->get("defaultButtonViewModel")
                                           : tog->get("defaultButtonViewModel");
                    if (!def) continue;
                    const Json* bm = def->get("buttonViewModel");
                    if (!bm) continue;
                    std::string lt = bm->get("title") ? bm->get("title")->s : "";
                    if (lt == "Beğen" || lt == "Like" || lt.empty()) {
                        std::string acc = bm->get("accessibilityText")
                                       ? bm->get("accessibilityText")->s : "";
                        std::smatch m;
                        if (std::regex_search(acc, m, std::regex(R"(\d[\d.,]*)")))
                            lt = m.str(0);
                    }
                    long long likes = 0;
                    if (numFromText(lt, likes)) r.likes = likes;
                    break;
                }
            }
        }
    }
    if (sec) {
        const Json* own = sec->get("owner");
        if (own) {
            const Json* vo = own->get("videoOwnerRenderer");
            if (vo) {
                const Json* ttl = vo->get("title");
                std::string chName = gRunsText(ttl);
                if (!chName.empty()) r.author = chName;
            }
        }
        const Json* ad = sec->get("attributedDescription");
        if (ad && ad->get("content")) {
            std::string dsc = ad->get("content")->s;
            if (dsc.size() > 2000) dsc.resize(2000);
            r.description = dsc;
        }
    }
    // toplam yorum sayısı
    std::vector<const Json*> panels;
    d->walk("engagementPanelSectionListRenderer", panels);
    for (auto* p : panels) {
        const Json* hdr = p->get("header");
        if (!hdr) continue;
        const Json* eph = hdr->get("engagementPanelTitleHeaderRenderer");
        if (!eph) continue;
        const Json* t = eph->get("title");
        std::string title = toLower(t ? gRunsText(t) : "");
        if (title.find("comment") == std::string::npos &&
            title.find("yorum") == std::string::npos) continue;
        const Json* ci = eph->get("contextualInfo");
        if (ci) {
            std::string txt = gRunsText(ci);
            long long cc = 0;
            if (numFromText(txt, cc)) r.comment_count = cc;
        }
        break;
    }
}


// =============================================================== JSONL I/O
static bool loadRows(const std::string& path, std::vector<Row>& rows) {
    std::ifstream f(path);
    if (!f) return false;
    std::string line;
    while (std::getline(f, line)) {
        line = trim(line);
        if (line.empty()) continue;
        JsonPtr j = Json::parse(line);
        if (j && j->isObj()) rows.push_back(rowFromJson(j.get()));
    }
    return true;
}

static std::string fmtN(long long x) {   // 1.234.567
    return groupThousands(x);
}


} // namespace gm
