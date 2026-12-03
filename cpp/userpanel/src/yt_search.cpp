// yt_search.cpp — ARAMA İŞİ: youtube_search_fast.cpp çekirdeğinin panel portu.
// Pencere üretimi (single/pairs/triples + özel), POST-FILTER, çok zincir,
// duraklat/durdur kontrolü, canlı JSONL akışı, kaldığı yerden devam.
#include "panel_core.hpp"
#include "YouTube_Video/search_common.hpp"

#include <deque>
#include <set>

namespace ytp {
namespace {

using namespace jt;

// ---------- pencere oluşturma (Python parse_spec/_cross_specs) ----------

struct SWindow { std::string query, spec, name, params; };

struct ParsedSpec {
    std::string type_, date, duration, sort;
    std::vector<std::string> features;
    std::string name;
    bool ok = true;
    std::string err;
};

ParsedSpec parseSpec(const std::string& spec) {
    ParsedSpec out;
    std::string nameJoined;
    for (auto& part0 : split(spec, ',')) {
        std::string part = trim(part0);
        if (part.empty()) continue;
        size_t eq = part.find('=');
        if (eq == std::string::npos) { out.ok = false; out.err = "pencere ogesi '=' icermiyor: '" + part + "'"; return out; }
        std::string k = trim(part.substr(0, eq)), v = trim(part.substr(eq + 1));
        if (k == "features") {
            std::vector<std::string> feats;
            for (auto& f0 : split(v, '+')) {
                std::string f = trim(f0);
                if (f.empty()) continue;
                if (!FEATURES().count(f)) { out.ok = false; out.err = "bilinmeyen ozellik: " + f; return out; }
                feats.push_back(f);
            }
            out.features = feats;
            std::string joined = "f=";
            for (size_t i = 0; i < feats.size(); i++) { if (i) joined += "+"; joined += feats[i]; }
            if (!nameJoined.empty()) nameJoined += ",";
            nameJoined += joined;
            continue;
        }
        const std::unordered_map<std::string, int>* pool = nullptr;
        if (k == "type") pool = &TYPES();
        else if (k == "date") pool = &DATES();
        else if (k == "duration") pool = &DURATIONS();
        else if (k == "sort") pool = &SORTS();
        else { out.ok = false; out.err = "bilinmeyen filtre: " + k; return out; }
        if (!pool->count(v)) { out.ok = false; out.err = "bilinmeyen deger: " + k + "=" + v; return out; }
        if (k == "type") out.type_ = v;
        else if (k == "date") out.date = v;
        else if (k == "duration") out.duration = v;
        else if (k == "sort") out.sort = v;
        if (!nameJoined.empty()) nameJoined += ",";
        nameJoined += k.substr(0, 2) + "=" + v;
    }
    out.name = nameJoined.empty() ? "temel" : nameJoined;
    return out;
}

std::vector<std::string> singleSpecs() {
    std::vector<std::string> specs{""};
    auto pushDim = [&](const char* dim, const std::vector<std::string>& keys) {
        for (auto& k : keys) {
            if (std::string(dim) == "sort" && k == "relevance") continue;
            specs.push_back(std::string(dim) + "=" + k);
        }
    };
    pushDim("type", TYPE_KEYS());
    pushDim("date", DATE_KEYS());
    pushDim("duration", DURATION_KEYS());
    pushDim("sort", SORT_KEYS());
    for (auto& k : FEATURE_KEYS()) specs.push_back("features=" + k);
    return specs;
}

std::vector<std::string> crossSpecs(int k) {
    std::vector<std::string> dims{"type", "date", "duration", "sort"};
    std::vector<std::string> specs;
    std::vector<bool> sel(dims.size(), false);
    for (int i = 0; i < k; i++) sel[i] = true;
    std::reverse(sel.begin(), sel.end());
    do {
        std::vector<std::string> combo;
        for (size_t i = 0; i < dims.size(); i++) if (sel[i]) combo.push_back(dims[i]);
        std::vector<std::vector<std::string>> pools;
        for (auto& d : combo) {
            std::vector<std::string> pool;
            if (d == "type") pool = TYPE_KEYS();
            else if (d == "date") pool = DATE_KEYS();
            else if (d == "duration") pool = DURATION_KEYS();
            else if (d == "sort") { for (auto& k : SORT_KEYS()) if (k != "relevance") pool.push_back(k); }
            pools.push_back(pool);
        }
        std::vector<size_t> idx(pools.size(), 0);
        while (true) {
            std::string spec;
            for (size_t i = 0; i < pools.size(); i++) {
                if (i) spec += ",";
                spec += combo[i] + "=" + pools[i][idx[i]];
            }
            specs.push_back(spec);
            int j = (int)pools.size() - 1;
            while (j >= 0) {
                if (++idx[j] < pools[j].size()) break;
                idx[j] = 0;
                j--;
            }
            if (j < 0) break;
        }
        if (!std::next_permutation(sel.begin(), sel.end())) break;
    } while (true);
    return specs;
}

std::vector<SWindow> buildWindows(const std::vector<std::string>& queries,
                                   const std::string& expand,
                                   const std::vector<std::string>& custom) {
    std::vector<std::string> specs = custom;
    if (expand == "single") { auto s = singleSpecs(); specs.insert(specs.end(), s.begin(), s.end()); }
    else if (expand == "pairs") {
        auto s = singleSpecs();
        specs.insert(specs.end(), s.begin(), s.end());
        auto c = crossSpecs(2);
        specs.insert(specs.end(), c.begin(), c.end());
    } else if (expand == "triples") {
        auto s = singleSpecs();
        specs.insert(specs.end(), s.begin(), s.end());
        auto c2 = crossSpecs(2);
        specs.insert(specs.end(), c2.begin(), c2.end());
        auto c3 = crossSpecs(3);
        specs.insert(specs.end(), c3.begin(), c3.end());
    }
    if (specs.empty()) specs.push_back("");
    std::vector<SWindow> windows;
    std::set<std::pair<std::string, std::string>> seen;
    for (auto& q : queries) {
        for (auto& s : specs) {
            if (seen.count({q, s})) continue;
            seen.insert({q, s});
            SWindow w;
            w.query = q; w.spec = s;
            if (s.empty()) { w.name = "temel"; w.params = ""; }
            else {
                auto ps = parseSpec(s);
                if (!ps.ok) throw std::runtime_error(ps.err);
                w.name = ps.name;
                w.params = encodeParams(ps.sort, ps.date, ps.duration, ps.type_, ps.features);
            }
            windows.push_back(std::move(w));
        }
    }
    return windows;
}

// ---------- POST-FILTER (manuel filtre) ----------
struct PostFilter {
    bool active = false;
    long long minLen = 0, maxLen = 0, minViews = 0, maxViews = 0;
    bool hasMinLen = false, hasMaxLen = false, hasMinViews = false, hasMaxViews = false;
    bool shortsOnly = false, noShorts = false;
    long long shortsMax = 180;
    std::string titleHas, authorHas;   // manuel metin filtreleri (küçük harf duyarlı değil)
    std::string kindFilter;             // video/channel/playlist/short/... (boş = hepsi)
    bool keep(const Json& it) const {
        if (!active) return true;
        if (!kindFilter.empty() && S(it.get("kind")) != kindFilter) return false;
        if (!titleHas.empty() && !contains(toLower(S(it.get("title"))), toLower(titleHas))) return false;
        if (!authorHas.empty() && !contains(toLower(S(it.get("author"))), toLower(authorHas))) return false;
        const Json* ls = it.get("length_s");
        const Json* vn = it.get("views_n");
        bool hasLs = ls && ls->isNum();
        bool hasVn = vn && vn->isNum();
        if (hasLs) {
            if (shortsOnly && ls->asInt() > shortsMax) return false;
            if (noShorts && ls->asInt() <= shortsMax) return false;
        }
        if (hasLs && hasMinLen && ls->asInt() < minLen) return false;
        if (hasLs && hasMaxLen && ls->asInt() > maxLen) return false;
        if (hasVn && hasMinViews && vn->asInt() < minViews) return false;
        if (hasVn && hasMaxViews && vn->asInt() > maxViews) return false;
        return true;
    }
};

// ---------- arama yapılandırması ----------
struct RunCfg {
    std::string lang = "tr", gl = "TR";
    long long perWindow = 0, max = 1000;
    int threads = 8, retries = 3;
    double delay = 0.0, wallSleep = 0.0, pace = 0.0;
    int wallTries = 3;
    PostFilter pf;
    std::string proxy, ua;
};

// ---------- pencere işçisi ----------
void windowWorker(int wid, std::deque<SWindow>& workq, std::mutex& workqM,
                  Job& job, const RunCfg& cfg, Pace* pace) {
    HttpClient cli("https://www.youtube.com", &job.stats, pace, cfg.ua, 25000, cfg.proxy);
    while (!job.stopReq.load()) {
        if (job.checkpoint()) return;
        SWindow win;
        {
            std::lock_guard<std::mutex> g(workqM);
            if (workq.empty()) return;
            win = std::move(workq.front());
            workq.pop_front();
        }
        job.log("[" + win.name + "] " + win.query + " başlıyor");
        {
            std::lock_guard<std::mutex> g(job.m);
            job.statusText = "pencere: " + win.name + " (" + win.query + ")";
        }
        try {
            SearchCounters counters;
            std::string query = win.query, continuation;
            std::string params = win.params;
            long winUnique = 0, empty = 0, page = 0;
            while (true) {
                if (job.checkpoint()) return;
                if (cfg.delay > 0) sleepSec(cfg.delay);
                jt::JsonPtr d;
                {
                    auto body = Json::mkObj();
                    auto ctx = Json::mkObj();
                    auto client = Json::mkObj();
                    client->set("clientName", "WEB");
                    client->set("clientVersion", "2.20260708.00.00");
                    client->set("hl", cfg.lang);
                    client->set("gl", cfg.gl);
                    ctx->set("client", std::move(client));
                    auto req = Json::mkObj();
                    req->set("useSsl", true);
                    ctx->set("request", std::move(req));
                    body->set("context", std::move(ctx));
                    if (continuation.empty()) {
                        body->set("query", query);
                        if (!params.empty()) body->set("params", params);
                    } else {
                        body->set("continuation", continuation);
                    }
                    int wallTries = 0;
                    while (true) {
                        if (job.checkpoint()) return;
                        try {
                            d = cli.post("/youtubei/v1/search?prettyPrint=false", *body, cfg.retries);
                            break;
                        } catch (Http403&) {
                            job.stats.http403++;
                            if (cfg.wallSleep <= 0 || wallTries >= cfg.wallTries) throw;
                            wallTries++;
                            job.stats.wall_sleeps++;
                            job.log("[" + win.name + "] 403 duvarı — " + std::to_string((long long)cfg.wallSleep) + "sn uyku");
                            sleepSec(cfg.wallSleep);
                        }
                    }
                }
                job.stats.pages++;
                {
                    std::lock_guard<std::mutex> g(job.m);
                    job.pages++;
                }
                if (page == 0) {
                    long long est = 0;
                    if (const Json* er = d->get("estimatedResults")) est = er->asInt();
                    if (est > 0) {
                        std::lock_guard<std::mutex> g(job.m);
                        job.estimates.push_back(est);
                    }
                }
                std::vector<jt::JsonPtr> items;
                std::string token;
                parseResponse(*d, counters, items, token);
                if (items.empty()) {
                    empty++;
                    if (empty >= 2 || token.empty()) break;
                    continuation = token;
                    continue;
                }
                empty = 0;
                for (auto& it : items) {
                    if (!cfg.pf.keep(*it)) continue;
                    const Json* idJ = it->get("id");
                    std::string key = idJ ? idJ->asStr() : "";
                    if (key.empty()) { const Json* t = it->get("title"); key = t ? t->asStr() : ""; }
                    if (key.empty()) continue;
                    it->set("query", win.query);
                    it->set("window", win.name);
                    if (job.addLine(std::move(it), key)) {
                        winUnique++;
                        {
                            std::lock_guard<std::mutex> g(job.m);
                            job.emittedSeen++;
                        }
                        job.flush();
                    }
                }
                page++;
                if (cfg.perWindow && winUnique >= cfg.perWindow) break;
                if (cfg.max) {
                    std::lock_guard<std::mutex> g(job.m);
                    if ((long long)job.total >= cfg.max) { job.stopReq = true; break; }
                }
                if (!token.empty()) continuation = token;
                else break;
            }
        } catch (Http403&) {
            job.log("[" + win.name + "] 403 — pencere bırakıldı");
        } catch (std::exception& e) {
            job.log("[" + win.name + "] hata: " + e.what());
        }
        job.saveSeen();
    }
}

}  // namespace

void startSearchJob(std::shared_ptr<Job> job) {
    Job& j = *job;
    const Json* p = j.params.get();
    RunCfg cfg;
    cfg.lang = PS(p, "lang", "tr");
    cfg.gl = PS(p, "gl", "TR");
    cfg.perWindow = PI(p, "per_window", 0);
    cfg.max = PI(p, "max", 1000);
    cfg.threads = (int)std::min(64LL, std::max(1LL, PI(p, "threads", 8)));
    cfg.retries = (int)std::max(0LL, PI(p, "retries", 3));
    cfg.delay = PD(p, "delay", 0.0);
    cfg.wallSleep = PD(p, "wall_sleep", 0.0);
    cfg.pace = PD(p, "pace", 0.0);
    cfg.wallTries = (int)std::max(1LL, PI(p, "wall_tries", 3));
    cfg.proxy = PS(p, "proxy");
    cfg.ua = resolveUa(PS(p, "ua_mode", "parity"), PS(p, "ua_text"), j.id + "_ua");
    // manuel post-filtre
    {
        const Json* pf = P(p, "post_filter");
        if (pf && pf->isObj()) {
            if (PI(pf, "min_len", 0) > 0) { cfg.pf.minLen = PI(pf, "min_len"); cfg.pf.hasMinLen = true; }
            if (PI(pf, "max_len", 0) > 0) { cfg.pf.maxLen = PI(pf, "max_len"); cfg.pf.hasMaxLen = true; }
            if (PI(pf, "min_views", 0) > 0) { cfg.pf.minViews = PI(pf, "min_views"); cfg.pf.hasMinViews = true; }
            if (PI(pf, "max_views", 0) > 0) { cfg.pf.maxViews = PI(pf, "max_views"); cfg.pf.hasMaxViews = true; }
            if (PB(pf, "shorts_only")) cfg.pf.shortsOnly = true;
            if (PB(pf, "no_shorts")) cfg.pf.noShorts = true;
            if (cfg.pf.shortsOnly || cfg.pf.noShorts || cfg.pf.hasMinLen || cfg.pf.hasMaxLen ||
                cfg.pf.hasMinViews || cfg.pf.hasMaxViews)
                cfg.pf.shortsMax = PI(pf, "shorts_max", 180);
            cfg.pf.titleHas = PS(pf, "title_has");
            cfg.pf.authorHas = PS(pf, "author_has");
            cfg.pf.kindFilter = PS(pf, "kind");
            if (cfg.pf.titleHas.size() || cfg.pf.authorHas.size() || cfg.pf.kindFilter.size())
                cfg.pf.active = true;
        }
    }
    j.maxTarget = cfg.max;

    std::vector<std::string> queries = PList(p, "queries");
    if (queries.empty()) {
        std::lock_guard<std::mutex> g(j.m);
        j.error = "sorgu yok";
        j.setState(JobState::Error);
        return;
    }
    if (queries.size() > 32) queries.resize(32);
    std::vector<std::string> custom = PList(p, "windows");
    std::vector<SWindow> windows;
    try {
        windows = buildWindows(queries, PS(p, "expand", "none"), custom);
    } catch (std::exception& e) {
        std::lock_guard<std::mutex> g(j.m);
        j.error = e.what();
        j.setState(JobState::Error);
        return;
    }
    // kaldığı yerden devam: önceki işin görülen anahtarları
    if (!j.resumeFrom.empty()) j.loadSeenFrom(j.resumeSeen);

    j.t0 = nowSec();
    {
        std::unique_lock<std::mutex> g(j.m);
        j.statusText = "pencereler: " + std::to_string(windows.size()) + " | zincirler: " + std::to_string(cfg.threads);
        g.unlock();
    }
    j.log("arama işi başladı — " + std::to_string(windows.size()) + " pencere, " + std::to_string(cfg.threads) + " zincir");

    Pace pace(cfg.pace);
    Pace* pacePtr = cfg.pace > 0 ? &pace : nullptr;

    auto workq = std::make_shared<std::deque<SWindow>>(windows.begin(), windows.end());
    auto workqM = std::make_shared<std::mutex>();
    for (int i = 0; i < cfg.threads; i++) {
        j.threads.emplace_back([job, workq, workqM, cfg, pacePtr, i] {
            windowWorker(i, *workq, *workqM, *job, cfg, pacePtr);
        });
    }
}

}  // namespace ytp
