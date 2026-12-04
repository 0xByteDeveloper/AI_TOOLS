// yt_bench.cpp — BENCHMARK İŞİ: aynı iş yükünü TÜM hız modlarında koşar,
// her modun hızını ölçer ve karşılaştırma tablosu üretir.
//
// Modlar (kullanıcının AI_TOOLS speedmod evriminden panel uyarlaması):
//   mod_1 temel      — tek zincir, gecikmesiz, Python-parite Chrome UA
//   mod_2 gecikmeli  — istekler arası 0,05 sn (YouTube yumuşatma optimumu)
//   mod_3 çoklu      — 8 paralel zincir (aramada çok pencere, yorumda top+newest)
//   mod_4 parmak izli— 8 zincir + her istekte FARKLI gerçekçi tarayıcı kimliği
//   mod_5 pace'li    — 8 zincir + istek/sn tavanı + 403 duvar uykusu
//   mod_6 VPN'li     — warp-cli otomatik BAĞLAN → IP doğrula → ölç → eski haline dön
//                      (warp-cli yoksa genel proxy'ye düşer, o da yoksa notla anılır)
//   mod_7 kombin     — parmak izi + çoklu zincir + pace (hepsi birden)
//
// Ölçüm: her mod bir JSONL satırı olarak canlı akar (panelde tablo),
// bitince panel_jobs/benchmarks/bench_<stamp>.json özeti diske yazılır.
// Duraklat/durdur işin her anında çalışır (Job kontrol noktaları).
#include "panel_core.hpp"
#include "YouTube_Video/search_common.hpp"

#include <algorithm>
#include <atomic>
#include <deque>
#include <functional>
#include <map>
#include <mutex>
#include <set>
#include <thread>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#include <cstdio>
#endif

namespace ytp {
using namespace jt;   // toLower/contains/... doğrudan kullanım

// ---------------------------------------------------------- komut çalıştır
// system() çağrısının stdout'unu yakalar (warp-cli durum tespiti için)
static std::string runCapture(const std::string& cmd) {
    std::string out;
#ifdef _WIN32
    FILE* p = _popen(cmd.c_str(), "r");
#else
    FILE* p = popen(cmd.c_str(), "r");
#endif
    if (!p) return "";
    char buf[4096];
    while (fgets(buf, sizeof buf, p)) out += buf;
#ifdef _WIN32
    _pclose(p);
#else
    pclose(p);
#endif
    return out;
}

// ---------------------------------------------------------- VPN (warp-cli)
// Cloudflare WARP istemcisi kuruluysa otomatik bağlan/kop. Kullanıcının
// "vpnli şeyleri otomatik yapsın otomatik bağlansın" talebi.
struct VpnGuard {
    bool available = false;      // warp-cli bulundu mu
    bool wasConnected = false;   // başlangıçta zaten bağlı mıydı (geri al)
    bool connectedNow = false;   // biz bağladık mı
    std::string note;

    void detect() {
        std::string st = toLower(runCapture("warp-cli --accept-tos status 2>&1"));
        if (st.empty()) st = toLower(runCapture("warp-cli status 2>&1"));
        if (contains(st, "connected") || contains(st, "disconnected")) {
            available = true;
            wasConnected = contains(st, "connected") && !contains(st, "disconnected");
        } else {
            note = "warp-cli bulunamadı";
        }
    }
    bool connect() {
        if (!available) return false;
        runCapture("warp-cli --accept-tos connect 2>&1 || warp-cli connect 2>&1");
        for (int i = 0; i < 24; i++) {   // en çok ~24 sn bekle
            jt::sleepSec(1.0);
            std::string st = toLower(runCapture("warp-cli --accept-tos status 2>&1"));
            if (contains(st, "connected") && !contains(st, "disconnected")) {
                connectedNow = true;
                return true;
            }
        }
        note = "warp-cli 24 sn'de bağlanamadı";
        return false;
    }
    void restore() {
        if (!available || !connectedNow) return;
        if (!wasConnected)
            runCapture("warp-cli --accept-tos disconnect 2>&1 || warp-cli disconnect 2>&1");
        connectedNow = false;
    }
};

// ---------------------------------------------------------- mod tanımları
struct BenchCfg {
    std::string id;              // "mod_1"
    std::string name;            // "temel"
    std::string desc;            // insan açıklaması
    int threads = 1;
    double delay = 0.0;
    bool uaRotate = false;        // her istekte farklı gerçekçi kimlik UA'sı
    double pace = 0.0;            // istek/sn tavanı
    double wallSleep = 0.0;       // 403 duvar uykusu
    bool vpn = false;
};

static std::vector<BenchCfg> benchModes() {
    return {
        {"mod_1", "temel",       "tek zincir · gecikmesiz · parite UA",              1, 0.0,  false, 0,   0,  false},
        {"mod_2", "gecikmeli",   "tek zincir · 0,05 sn aralık (yumuşatma optimumu)", 1, 0.05, false, 0,   0,  false},
        {"mod_3", "çoklu",       "8 paralel zincir",                                 8, 0.0,  false, 0,   0,  false},
        {"mod_4", "parmak izli", "8 zincir · her istekte farklı tarayıcı kimliği",   8, 0.0,  true,  0,   0,  false},
        {"mod_5", "pace'li",     "8 zincir · 10 istek/sn tavanı + 403 uykusu",        8, 0.0,  false, 10,  20, false},
        {"mod_6", "VPN'li",      "warp-cli otomatik bağlan → ölç → eski hal",         8, 0.0,  false, 0,   0,  true},
        {"mod_7", "kombin",      "parmak izi + 8 zincir + 15/sn pace",               8, 0.0,  true,  15,  0,  false},
    };
}

// ---------------------------------------------------------- ölçüm sonucu
// (atomik: paralel işçiler artırır)
struct BenchRun {
    std::atomic<bool> ok{true};
    std::string note;                    // ilk hata notu (mutex'li)
    std::mutex noteM;
    double seconds = 0.0;
    std::atomic<long long> results{0};
    long long requests = 0, errors = 0, http403 = 0, wallSleeps = 0;
    double avgLatency = 0.0;
    double perSec() const { return seconds > 0.2 ? results.load() / seconds : 0.0; }
    void fail(const std::string& why) {
        ok = false;
        std::lock_guard<std::mutex> g(noteM);
        if (note.empty()) note = why;
    }
};

// ---------------------------------------------------------- iş yükü: ARAMA
// Sorguyu 8 farklı filtre penceresiyle çeker; threads>1 → pencereler
// paralel işlenir. Hedef tekil sonuç sayısına ulaşınca durur.
// (BenchRun referansla döner — atomic/mutex taşınamaz)
static void runSearchBench(BenchRun& r, Job& job, const BenchCfg& cfg,
                           const std::string& query, long long target,
                           const std::string& lang, const std::string& gl,
                           const std::string& proxy) {
    HttpStats st;
    struct Win { std::string spec, params; };
    std::vector<Win> wins;
    auto addWin = [&](const std::string& spec,
                      const std::string& sort = "", const std::string& date = "",
                      const std::string& dur = "", const std::string& type_ = "") {
        wins.push_back({spec, encodeParams(sort, date, dur, type_, {})});
    };
    addWin("temel");
    addWin("type=video", "", "", "", "video");
    addWin("type=playlist", "", "", "", "playlist");
    addWin("date=week", "", "week");
    addWin("date=month", "", "month");
    addWin("sort=date", "date");
    addWin("sort=views", "views");
    addWin("duration=long", "", "", "long");
    std::deque<Win> workq(wins.begin(), wins.end());
    std::mutex workqM, uniqM;
    std::set<std::string> uniq;           // tekil sonuç ID'leri
    std::atomic<bool> targetHit{false};
    jt::Pace pace(cfg.pace);
    jt::Pace* pacePtr = cfg.pace > 0 ? &pace : nullptr;

    auto worker = [&](int wid) {
        // parmak izli mod: işçi başına 4 gerçekçi kimlik, istek istek rotasyon
        std::vector<std::string> uas;
        if (cfg.uaRotate)
            for (int i = 0; i < 4; i++)
                uas.push_back(resolveUa("identity", "", "bm_" + std::to_string(wid) + "_" + std::to_string(i)));
        else uas.push_back(resolveUa("parity", "", "bm"));
        std::vector<std::unique_ptr<jt::HttpClient>> clis;
        for (auto& ua : uas)
            clis.push_back(std::make_unique<jt::HttpClient>(
                "https://www.youtube.com", &st, pacePtr, ua, 25000, proxy));
        size_t rot = 0;
        while (!targetHit.load() && !job.stopReq.load()) {
            if (job.checkpoint()) return;
            Win w;
            {
                std::lock_guard<std::mutex> g(workqM);
                if (workq.empty()) return;
                w = std::move(workq.front());
                workq.pop_front();
            }
            std::string continuation;
            int empty = 0, wallN = 0;
            while (!targetHit.load() && !job.stopReq.load()) {
                if (job.checkpoint()) return;
                if (cfg.delay > 0) jt::sleepSec(cfg.delay);
                jt::JsonPtr d;
                try {
                    auto body = jt::Json::mkObj();
                    auto ctx = jt::Json::mkObj();
                    auto client = jt::Json::mkObj();
                    client->set("clientName", "WEB");
                    client->set("clientVersion", "2.20260708.00.00");
                    client->set("hl", lang);
                    client->set("gl", gl);
                    ctx->set("client", std::move(client));
                    body->set("context", std::move(ctx));
                    if (continuation.empty()) {
                        body->set("query", query);
                        if (!w.params.empty()) body->set("params", w.params);
                    } else body->set("continuation", continuation);
                    d = clis[rot++ % clis.size()]->post("/youtubei/v1/search?prettyPrint=false", *body, 2);
                } catch (jt::Http403&) {
                    st.http403++;
                    if (cfg.wallSleep > 0 && wallN < 3) {
                        wallN++;
                        st.wall_sleeps++;
                        jt::sleepSec(cfg.wallSleep);
                        continue;
                    }
                    r.fail("403 duvarı");
                    return;
                } catch (std::exception& e) {
                    r.fail(e.what());
                    return;
                }
                jt::SearchCounters ctr;
                std::vector<jt::JsonPtr> items;
                std::string token;
                parseResponse(*d, ctr, items, token);
                if (items.empty()) {
                    empty++;
                    if (empty >= 2 || token.empty()) break;
                    continuation = token;
                    continue;
                }
                empty = 0;
                {
                    std::lock_guard<std::mutex> g(uniqM);
                    for (auto& it : items) {
                        const jt::Json* idJ = it->get("id");
                        std::string key = idJ ? idJ->asStr() : "";
                        if (key.empty() || uniq.count(key)) continue;
                        uniq.insert(key);
                        r.results++;
                    }
                    if (target > 0 && (long long)uniq.size() >= target) {
                        targetHit.store(true);
                        return;
                    }
                }
                if (!token.empty()) continuation = token;
                else break;
            }
        }
    };

    double t0 = jt::nowSec();
    std::vector<std::thread> ths;
    int n = std::max(1, std::min(cfg.threads, 8));
    for (int i = 0; i < n; i++) ths.emplace_back(worker, i);
    for (auto& t : ths) t.join();
    r.seconds = jt::nowSec() - t0;
    r.requests = st.requests.load();
    r.errors = st.errors.load();
    r.http403 = st.http403.load();
    r.wallSleeps = st.wall_sleeps.load();
    r.avgLatency = st.latAvg();
}

// ---------------------------------------------------------- iş yükü: YORUM
// Video yorumlarını çeker; threads>=2 → newest + top zincirleri paralel.
static void runCommentsBench(BenchRun& r, Job& job, const BenchCfg& cfg,
                              const std::string& video, long long target,
                              const std::string& lang, const std::string& proxy) {
    HttpStats st;
    static const char* HOST = "https://www.youtube.com";
    static const char* PATH_NEXT = "/youtubei/v1/next?prettyPrint=false";
    auto mkClient = [&](const std::string& ua) {
        return std::make_unique<jt::HttpClient>(HOST, &st, nullptr, ua, 25000, proxy);
    };
    auto postBody = [&](const std::string& cont, const std::string& vid) {
        auto body = jt::Json::mkObj();
        auto ctx = jt::Json::mkObj();
        auto client = jt::Json::mkObj();
        client->set("clientName", "WEB");
        client->set("clientVersion", "2.20260708.00.00");
        if (!lang.empty()) { client->set("hl", lang); client->set("gl", "US"); }
        ctx->set("client", std::move(client));
        body->set("context", std::move(ctx));
        if (!vid.empty()) body->set("videoId", vid);
        else body->set("continuation", cont);
        return body;
    };
    // yanıtta commentThreadRenderer düğümlerini say (üst yorumlar)
    // — dizi VE nesne dallarına in (yanıt kökü dizi alanlar taşıdığı için)
    std::function<void(const jt::Json*, long long&)> countThreads =
        [&](const jt::Json* o, long long& cnt) {
            if (!o) return;
            if (o->isObj()) {
                if (o->get("commentThreadRenderer")) cnt++;
                for (auto& kv : o->obj) countThreads(kv.second.get(), cnt);
            } else if (o->isArr()) {
                for (auto& v : o->arr) countThreads(v.get(), cnt);
            }
        };
    auto getSortTokens = [&](jt::HttpClient& cli) -> std::map<std::string, std::string> {
        std::map<std::string, std::string> out;
        try {
            auto d = cli.post(PATH_NEXT, *postBody("", video), 2);
            if (const jt::Json* eps = d->get("engagementPanels")) {
                for (auto& pV : eps->arr) {
                    const jt::Json* rr = pV.get()->get("engagementPanelSectionListRenderer");
                    if (!rr) continue;
                    const jt::Json* menu = jt::Jp(rr, "header", "engagementPanelTitleHeaderRenderer",
                                                 "menu", "sortFilterSubMenuRenderer", "subMenuItems");
                    if (!menu || !menu->isArr() || menu->arr.empty()) continue;
                    for (auto& itV : menu->arr) {
                        const jt::Json* it = itV.get();
                        std::string t = jt::toLower(it->get("title") ? it->get("title")->asStr() : "");
                        const jt::Json* tok = jt::Jp(it, "serviceEndpoint", "continuationCommand", "token");
                        if (!tok || !tok->isStr()) continue;
                        if ((jt::contains(t, "newest") || jt::contains(t, "yeni")) && !out.count("newest"))
                            out["newest"] = tok->s;
                        else if ((jt::contains(t, "top") || jt::contains(t, "pop") ||
                                  jt::contains(t, "iyi")) && !out.count("top"))
                            out["top"] = tok->s;
                    }
                    if (out.empty())
                        out["newest"] = jt::S(jt::Jp(menu->arr[0].get(), "serviceEndpoint",
                                                    "continuationCommand", "token"));
                }
            }
        } catch (...) {}
        return out;
    };
    jt::Pace pace(cfg.pace);
    jt::Pace* pacePtr = cfg.pace > 0 ? &pace : nullptr;

    auto worker = [&](int wid, std::string sortTok) {
        std::vector<std::string> uas;
        if (cfg.uaRotate)
            for (int i = 0; i < 4; i++)
                uas.push_back(resolveUa("identity", "", "bmc_" + std::to_string(wid) + "_" + std::to_string(i)));
        else uas.push_back(resolveUa("parity", "", "bmc"));
        std::vector<std::unique_ptr<jt::HttpClient>> clis;
        for (auto& ua : uas)
            clis.push_back(std::make_unique<jt::HttpClient>(HOST, &st, pacePtr, ua, 25000, proxy));
        size_t rot = 0;
        int empty = 0, wallN = 0;
        std::string tok = sortTok;
        while (!tok.empty() && !job.stopReq.load() && r.results.load() < target) {
            if (job.checkpoint()) return;
            if (cfg.delay > 0) jt::sleepSec(cfg.delay);
            jt::JsonPtr d;
            try {
                d = clis[rot++ % clis.size()]->post(PATH_NEXT, *postBody(tok, ""), 2);
            } catch (jt::Http403&) {
                st.http403++;
                if (cfg.wallSleep > 0 && wallN < 3) {
                    wallN++;
                    st.wall_sleeps++;
                    jt::sleepSec(cfg.wallSleep);
                    continue;
                }
                r.fail("403 duvarı");
                return;
            } catch (std::exception& e) {
                r.fail(e.what());
                return;
            }
            long long cnt = 0;
            countThreads(d.get(), cnt);
            if (cnt == 0) {
                empty++;
                if (empty >= 2) break;
                jt::sleepSec(1.0);
                continue;
            }
            empty = 0;
            r.results += cnt;
            if (target > 0 && r.results.load() >= target) return;
            std::function<void(const jt::Json*, std::string&)> findTok =
                [&](const jt::Json* o, std::string& out) {
                    if (!o || !out.empty()) return;
                    if (o->isObj()) {
                        if (const jt::Json* cir = o->get("continuationItemRenderer")) {
                            const jt::Json* t = jt::Jp(cir, "continuationEndpoint", "continuationCommand", "token");
                            if (t && t->isStr()) out = t->s;
                        }
                        for (auto& kv : o->obj) { if (!out.empty()) return; findTok(kv.second.get(), out); }
                    } else if (o->isArr()) {
                        for (auto& v : o->arr) { if (!out.empty()) return; findTok(v.get(), out); }
                    }
                };
            std::string next;
            findTok(d.get(), next);
            tok = next;
        }
    };

    auto probeCli = mkClient(resolveUa("parity", "", "bmc_probe"));
    auto sortToks = getSortTokens(*probeCli);
    double t0 = jt::nowSec();
    std::vector<std::thread> ths;
    int n = std::max(1, std::min(cfg.threads, 2));   // yorum zincirleri: newest + top
    if (n == 1 || !sortToks.count("top")) {
        if (!sortToks.empty()) ths.emplace_back(worker, 0, sortToks.begin()->second);
    } else {
        ths.emplace_back(worker, 0, sortToks["newest"]);
        ths.emplace_back(worker, 1, sortToks["top"]);
    }
    for (auto& t : ths) t.join();
    r.seconds = jt::nowSec() - t0;
    r.requests = st.requests.load();
    r.errors = st.errors.load();
    r.http403 = st.http403.load();
    r.wallSleeps = st.wall_sleeps.load();
    r.avgLatency = st.latAvg();
    if (sortToks.empty() && r.results.load() == 0)
        r.fail("yorum paneli alınamadı (video kapalı ya da yorumlar yok)");
}

// ---------------------------------------------------------- benchmark işi
void startBenchmarkJob(std::shared_ptr<Job> job) {
    Job& j = *job;
    const jt::Json* p = j.params.get();
    std::string workload = PS(p, "workload", "search");
    if (workload != "search" && workload != "comments") workload = "search";
    std::string query = PS(p, "query");
    std::string video = PS(p, "video");
    long long target = std::max(1LL, PI(p, "target", workload == "comments" ? 300 : 120));
    std::string lang = PS(p, "lang", "tr");
    std::string gl = PS(p, "gl", "TR");
    std::string proxy = PS(p, "proxy");
    std::vector<std::string> want = PList(p, "modes");   // boş = hepsi
    auto all = benchModes();
    if (want.empty())
        for (auto& m : all) want.push_back(m.id);

    if (workload == "search" && query.empty()) {
        std::lock_guard<std::mutex> g(j.m);
        j.error = "sorgu yok";
        j.setState(JobState::Error);
        return;
    }
    if (workload == "comments") {
        video = extractVideoId(video);
        if (video.empty()) {
            std::lock_guard<std::mutex> g(j.m);
            j.error = "geçerli video yok";
            j.setState(JobState::Error);
            return;
        }
    }
    j.maxTarget = 0;
    {
        std::lock_guard<std::mutex> g(j.m);
        j.statusText = "benchmark başlıyor — " + std::to_string(want.size()) + " mod";
    }
    j.log("benchmark işi başladı — iş yükü: " + workload +
          (workload == "search" ? " '" + query + "'" : " " + video) +
          ", hedef " + std::to_string(target) + ", modlar: " +
          [&]{ std::string s; for (auto& w : want) { if (!s.empty()) s += ", "; s += w; } return s; }());

    j.threads.emplace_back([job, workload, query, video, target, lang, gl, proxy, want, all]() mutable {
        Job& jb = *job;
        auto results = jt::Json::mkArr();
        int mi = 0;
        for (auto& cfg : all) {
            if (jb.stopReq.load()) break;
            bool wanted = false;
            for (auto& w : want) if (w == cfg.id) wanted = true;
            if (!wanted) continue;
            mi++;
            {
                std::lock_guard<std::mutex> g(jb.m);
                jb.statusText = "mod " + std::to_string(mi) + "/" + std::to_string(want.size()) +
                                ": " + cfg.name + " koşuluyor…";
            }
            jb.log("[" + cfg.id + " " + cfg.name + "] başlıyor — " + cfg.desc);

            VpnGuard vpn;
            std::string ipNote;
            if (cfg.vpn) {
                vpn.detect();
                if (vpn.available) {
                    auto before = ipCheck("");
                    std::string ipBefore;
                    if (before && before->get("ok") && before->get("ok")->truthy()) {
                        const jt::Json* info = before->get("info");
                        ipBefore = info ? jt::S(info->get("ip")) : "?";
                    }
                    if (vpn.wasConnected) {
                        ipNote = "VPN zaten bağlıydı (" + ipBefore + ")";
                    } else if (vpn.connect()) {
                        auto after = ipCheck("");
                        std::string ipAfter;
                        if (after && after->get("ok") && after->get("ok")->truthy()) {
                            const jt::Json* info = after->get("info");
                            ipAfter = info ? jt::S(info->get("ip")) : "?";
                        }
                        ipNote = "warp-cli bağlandı: " + ipBefore + " → " + ipAfter;
                    } else {
                        ipNote = vpn.note;
                    }
                } else if (!proxy.empty()) {
                    ipNote = "warp-cli yok → genel proxy kullanılıyor";
                } else {
                    ipNote = "warp-cli yok — VPN'siz ölçüldü (genel proxy de boş)";
                }
            }

            BenchRun run;
            try {
                if (workload == "search")
                    runSearchBench(run, jb, cfg, query, target, lang, gl, proxy);
                else
                    runCommentsBench(run, jb, cfg, video, target, lang, proxy);
            } catch (std::exception& e) {
                run.fail(e.what());
            }
            vpn.restore();

            // sonuç satırı — panelde canlı tablo olarak akar
            auto line = jt::Json::mkObj();
            line->set("kind", "bench_mode");
            line->set("mode", cfg.id);
            line->set("name", cfg.name);
            line->set("desc", cfg.desc);
            line->set("ok", run.ok.load());
            line->set("seconds", (double)((long long)(run.seconds * 100)) / 100.0);
            line->set("results", run.results.load());
            line->set("requests", run.requests);
            line->set("per_sec", (double)((long long)(run.perSec() * 10)) / 10.0);
            line->set("avg_latency", run.avgLatency > 0 ? (double)((long long)(run.avgLatency * 10000)) / 10000.0 : 0.0);
            line->set("errors", run.errors);
            line->set("http403", run.http403);
            line->set("wall_sleeps", run.wallSleeps);
            line->set("threads", (long long)cfg.threads);
            line->set("delay", cfg.delay);
            line->set("pace", cfg.pace);
            if (cfg.uaRotate) line->set("ua_rotate", true);
            if (cfg.vpn) line->set("vpn", true);
            std::string noteJoin = ipNote;
            {
                std::lock_guard<std::mutex> g(run.noteM);
                if (!run.note.empty()) noteJoin += (noteJoin.empty() ? "" : " · ") + run.note;
            }
            if (!ipNote.empty()) line->set("ip_note", ipNote);
            if (noteJoin.empty() && run.results.load() == 0) noteJoin = "sonuç alınamadı";
            if (!noteJoin.empty()) line->set("note", noteJoin);
            results->push(line->clone());
            jb.addLine(std::move(line), cfg.id);
            jb.flush();
            jb.log("[" + cfg.id + " " + cfg.name + "] bitti — " +
                   std::to_string(run.results.load()) + " sonuç / " +
                   std::to_string((long long)(run.seconds * 10) / 10) + " sn (" +
                   std::to_string((long long)(run.perSec() * 10) / 10) + "/sn)");
        }
        // özet dosyası: panel_jobs/benchmarks/bench_<stamp>.json
        try {
#ifdef _WIN32
            _mkdir(benchDir().c_str());
#else
            mkdir(benchDir().c_str(), 0755);
#endif
            std::string f = benchDir() + "/bench_" + nowStamp() + ".json";
            auto sum = jt::Json::mkObj();
            sum->set("kind", "benchmark_summary");
            sum->set("workload", workload);
            if (workload == "search") sum->set("query", query);
            else sum->set("video", video);
            sum->set("target", target);
            sum->set("date", nowStamp());
            sum->set("modes", std::move(results));
            jt::writeFile(f, jt::Json::dumpsPretty(*sum, 1));
            {
                std::lock_guard<std::mutex> g(jb.m);
                jb.finalNote = "özet kaydedildi: " + f;
                jb.statusText = "benchmark tamamlandı — özet: " + f;
            }
            jb.log("özet kaydedildi: " + f);
        } catch (std::exception& e) {
            jb.log("özet yazılamadı: " + std::string(e.what()));
        }
    });
}

// ---------------------------------------------------------- geçmiş listesi
std::string benchDir() {
    static std::string dir = jobsDir() + "/benchmarks";
    return dir;
}

jt::JsonPtr benchList() {
    auto out = jt::Json::mkObj();
    out->set("ok", true);
    auto arr = jt::Json::mkArr();
    auto files = listDirFiles(benchDir(), ".json");
    std::sort(files.begin(), files.end(), std::greater<std::string>());   // en yeni önce
    for (auto& f : files) {
        try {
            auto d = jt::Json::parse(jt::readFile(benchDir() + "/" + f));
            auto e = jt::Json::mkObj();
            e->set("file", f);
            e->set("date", jt::S(d->get("date")));
            e->set("workload", jt::S(d->get("workload")));
            e->set("query", jt::S(d->get("query")));
            e->set("video", jt::S(d->get("video")));
            e->set("target", d->get("target") ? d->get("target")->asInt() : 0);
            auto modes = jt::Json::mkArr();
            if (const jt::Json* ms = d->get("modes")) {
                for (auto& mV : ms->arr) {
                    const jt::Json* m = mV.get();
                    auto mo = jt::Json::mkObj();
                    mo->set("mode", jt::S(m->get("mode")));
                    mo->set("name", jt::S(m->get("name")));
                    mo->set("per_sec", m->get("per_sec") ? m->get("per_sec")->asDbl() : 0.0);
                    mo->set("results", m->get("results") ? m->get("results")->asInt() : 0);
                    mo->set("seconds", m->get("seconds") ? m->get("seconds")->asDbl() : 0.0);
                    modes->push(std::move(mo));
                }
            }
            e->set("modes", std::move(modes));
            arr->push(std::move(e));
        } catch (...) {}
    }
    out->set("benchmarks", std::move(arr));
    return out;
}

}  // namespace ytp
