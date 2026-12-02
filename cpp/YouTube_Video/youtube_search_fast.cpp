// youtube_search_fast.cpp — YouTube arama cekici FAST v1.1.0 (C++ portu)
// Python youtube_search_fast.py: pencere genisletme (--expand single/pairs/triples),
// cok zincir (thread), cok surec (--procs, fork + paylasilan pace), POST-FILTER,
// --stream-out akis. Ayni cikti bicimleri.
#include "search_common.hpp"
#include "common/args.hpp"
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cstring>
#include <deque>
#include <functional>
#include <iostream>
#include <mutex>
#include <set>

using namespace jt;

static const char* VERSION = "1.1.0";
static const char* PATH_SEARCH = "/youtubei/v1/search?prettyPrint=false";

// ---------- pencere olusturma (Python parse_spec/_cross_specs/build_windows) ----------
struct Window {
    std::string query, spec, name, params;
};

struct ParsedSpec {
    std::string type_, date, duration, sort;
    std::vector<std::string> features;
    std::string name;
    bool ok = true;
    std::string err;
};

static ParsedSpec parseSpec(const std::string& spec) {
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
            if (nameJoined.size()) nameJoined += ",";
            nameJoined += joined;
            continue;
        }
        int dummy = 0; (void)dummy;
        const std::unordered_map<std::string, int>* pool = nullptr;
        if (k == "type") pool = &TYPES();
        else if (k == "date") pool = &DATES();
        else if (k == "duration") pool = &DURATIONS();
        else if (k == "sort") pool = &SORTS();
        else { out.ok = false; out.err = "bilinmeyen filtre: " + k + " (type/date/duration/sort/features)"; return out; }
        if (!pool->count(v)) { out.ok = false; out.err = "bilinmeyen deger: " + k + "=" + v; return out; }
        if (k == "type") out.type_ = v;
        else if (k == "date") out.date = v;
        else if (k == "duration") out.duration = v;
        else if (k == "sort") out.sort = v;
        if (nameJoined.size()) nameJoined += ",";
        nameJoined += k.substr(0, 2) + "=" + v;
    }
    out.name = nameJoined.empty() ? "temel" : nameJoined;
    return out;
}

static std::vector<std::string> singleSpecs() {
    // Python _single_specs birebir: temel + boyutlar EKLEME sırasında (dict sırası)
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

static std::vector<std::string> crossSpecs(int k) {
    std::vector<std::string> dims{"type", "date", "duration", "sort"};
    std::vector<std::string> specs;
    // kombinasyonlar (dims icinden k adet)
    std::vector<bool> sel(dims.size(), false);
    for (int i = 0; i < k; i++) sel[i] = true;
    std::reverse(sel.begin(), sel.end());
    // tum k-ombinasyonlari uzerinde don
    do {
        std::vector<std::string> combo;
        for (size_t i = 0; i < dims.size(); i++) if (sel[i]) combo.push_back(dims[i]);
        // havuzlari kur (sort=relevance haric) — Python dict EKLEME sırasıyla
        std::vector<std::vector<std::string>> pools;
        for (auto& d : combo) {
            std::vector<std::string> pool;
            if (d == "type") pool = TYPE_KEYS();
            else if (d == "date") pool = DATE_KEYS();
            else if (d == "duration") pool = DURATION_KEYS();
            else if (d == "sort") { for (auto& k : SORT_KEYS()) if (k != "relevance") pool.push_back(k); }
            pools.push_back(pool);
        }
        // cartes carpim (sira korunur)
        std::vector<size_t> idx(pools.size(), 0);
        while (true) {
            std::string spec;
            for (size_t i = 0; i < pools.size(); i++) {
                if (i) spec += ",";
                spec += combo[i] + "=" + pools[i][idx[i]];
            }
            specs.push_back(spec);
            // sonraki
            int j = (int)pools.size() - 1;
            while (j >= 0) {
                if (++idx[j] < pools[j].size()) break;
                idx[j] = 0;
                j--;
            }
            if (j < 0) break;
        }
        // bir sonraki k-ombinasyonu (std::prev_permutation benzeri)
        if (!std::next_permutation(sel.begin(), sel.end())) break;
    } while (true);
    return specs;
}

static std::vector<std::string> pairSpecs() {
    auto specs = singleSpecs();
    auto cross = crossSpecs(2);
    specs.insert(specs.end(), cross.begin(), cross.end());
    return specs;
}
static std::vector<std::string> tripleSpecs() {
    auto specs = pairSpecs();
    auto cross = crossSpecs(3);
    specs.insert(specs.end(), cross.begin(), cross.end());
    return specs;
}

static std::vector<Window> buildWindows(const std::vector<std::string>& queries,
                                        const std::string& expand,
                                        const std::vector<std::string>& custom) {
    std::vector<std::string> specs = custom;
    if (expand == "single") { auto s = singleSpecs(); specs.insert(specs.end(), s.begin(), s.end()); }
    else if (expand == "pairs") { auto s = pairSpecs(); specs.insert(specs.end(), s.begin(), s.end()); }
    else if (expand == "triples") { auto s = tripleSpecs(); specs.insert(specs.end(), s.begin(), s.end()); }
    if (specs.empty()) specs.push_back("");
    std::vector<Window> windows;
    std::set<std::pair<std::string, std::string>> seen;
    for (auto& q : queries) {
        for (auto& s : specs) {
            if (seen.count({q, s})) continue;
            seen.insert({q, s});
            Window w;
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

// ---------- POST-FILTER ----------
struct PostFilter {
    bool active = false;
    long long minLen = 0, maxLen = 0, minViews = 0, maxViews = 0;
    bool hasMinLen = false, hasMaxLen = false, hasMinViews = false, hasMaxViews = false;
    bool shortsOnly = false, noShorts = false;
    long long shortsMax = 180;
    bool keep(const Json& it) const {
        if (!active) return true;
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

// ---------- calisma zamani argumanlari (iscilere de gecen) ----------
struct RunCfg {
    std::string lang = "tr", gl = "TR";
    long long perWindow = 0, max = 1000;
    int threads = 8, retries = 3;
    double delay = 0.0, wallSleep = 0.0;
    int wallTries = 3;
    bool verbose = false;
    PostFilter pf;
};

struct HttpStatsPlus : jt::HttpStats {
    std::atomic<long> unique{0};
};

// ---------- sonuclar (paylasimli Store) ----------
struct Store {
    std::mutex m;
    std::unordered_set<std::string> seen;
    std::vector<jt::JsonPtr> results;
    const RunCfg* cfg;
    FILE* stream = nullptr;   // --stream-out
    HttpStatsPlus* stats;
    long dupes = 0;
    std::vector<long long> estimates;   // pencere basina YouTube "tahmini" toplam

    void add(std::vector<jt::JsonPtr>& items, const std::string& query, const std::string& window) {
        std::vector<jt::JsonPtr> fresh;
        {
            std::lock_guard<std::mutex> g(m);
            for (auto& it : items) {
                const Json* idJ = it->get("id");
                std::string key = idJ ? idJ->asStr() : "";
                if (key.empty()) { const Json* t = it->get("title"); key = t ? t->asStr() : ""; }
                if (key.empty() || seen.count(key)) continue;
                if (!cfg->pf.keep(*it)) continue;
                seen.insert(key);
                it->set("query", query);
                it->set("window", window);
                results.push_back(std::move(it));
                fresh.push_back(results.back()->clone());
            }
            if (items.size() > fresh.size()) dupes += (long)items.size() - (long)fresh.size();
        }
        stats->unique.fetch_add((long)fresh.size());
        if (stream && !fresh.empty()) {
            for (auto& it : fresh) { std::string l = it->dumps(); fwrite(l.data(), 1, l.size(), stream); fputc('\n', stream); }
            fflush(stream);
        }
    }
};

// ---------- pencere iscisi ----------
static void windowWorker(int wid, std::deque<Window>& workq, std::mutex& workqM,
                         Store& store, std::atomic<bool>& stop, const RunCfg& cfg, Pace* pace,
                         const std::function<void()>* sharedAcquire = nullptr) {
    HttpClient cli("https://www.youtube.com", store.stats, pace);
    while (!stop) {
        Window win;
        {
            std::lock_guard<std::mutex> g(workqM);
            if (workq.empty()) return;
            win = std::move(workq.front());
            workq.pop_front();
        }
        try {
            SearchCounters counters;
            std::string query = win.query, continuation;
            std::string params = win.params;
            long winUnique = 0, empty = 0, page = 0;
            while (!stop) {
                if (cfg.delay > 0) sleepSec(cfg.delay);
                // _page: 403 duvar-farkinda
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
                        try {
                            if (sharedAcquire) (*sharedAcquire)();
                            d = cli.post(PATH_SEARCH, *body, cfg.retries);
                            break;
                        } catch (Http403&) {
                            store.stats->http403++;
                            if (cfg.wallSleep <= 0 || wallTries >= cfg.wallTries) throw;
                            wallTries++;
                            store.stats->wall_sleeps++;
                            std::cerr << "[duvar] 403 — " << (long long)cfg.wallSleep
                                      << "sn uku (" << wallTries << "/" << cfg.wallTries
                                      << ") sonra AYNI istek\n";
                            sleepSec(cfg.wallSleep);
                        }
                    }
                }
                store.stats->pages++;
                if (page == 0) {
                    long long est = 0;
                    if (const Json* er = d->get("estimatedResults")) est = er->asInt();
                    if (est > 0) {
                        std::lock_guard<std::mutex> g(store.m);
                        store.estimates.push_back(est);
                    }
                }
                std::vector<jt::JsonPtr> items;
                std::string token;
                parseResponse(*d, counters, items, token);
                if (items.empty()) {
                    empty++;
                    if (empty >= 2 || token.empty()) {
                        store.stats->empty += empty;
                        store.stats->windows_nat_end++;
                        break;
                    }
                    continuation = token;
                    continue;
                }
                empty = 0;
                store.add(items, win.query, win.name);
                winUnique += (long)items.size();
                page++;
                if (cfg.verbose)
                    std::cerr << "[" << win.name << "] sayfa " << page << ": +" << items.size()
                              << " yeni (pencere " << winUnique << ")\n";
                if (cfg.perWindow && winUnique >= cfg.perWindow) break;
                if (cfg.max && store.stats->unique.load() >= cfg.max) { stop = true; break; }
                if (!token.empty()) continuation = token;
                else { store.stats->windows_nat_end++; break; }
            }
            store.stats->windows_done++;
        } catch (Http403&) {
            store.stats->windows_403++;
            store.stats->windows_done++;
        } catch (std::exception&) {
            store.stats->windows_done++;
        }
    }
}

// ---------- yardimci: cocuk sureci iscisi ----------
static void childWorkerRun(std::deque<Window>& workq, std::mutex& workqM, Store& store,
                           std::atomic<bool>& stop, const RunCfg& cfg,
                           const std::function<void()>& sharedAcquire) {
    windowWorker(0, workq, workqM, store, stop, cfg, nullptr, &sharedAcquire);
}

int main(int argc, char** argv) {
    CurlInit curlInit;
    ArgParser ap("youtube_search_fast",
                 "YouTube arama cekici FAST (keep-alive + cok zincir + pencere genisletme)");
    ap.addPos("queries", "bir ya da COK sorgu (her biri kendi zincirleriyle paralel)", true);
    ap.add("--max", "int", "1000", true, "kuresel tekil sonuc hedefi");
    ap.add("--per-window", "int", "0", true, "pencere basina en fazla tekil sonuc (0 = pencere sonu)");
    ap.add("--expand", "choice", "none", true, "filtre penceresi genisletmesi: single=27, pairs=110, triples=311 pencere/sorgu",
           {"none", "single", "pairs", "triples"});
    ap.add("--windows", "str", "", false, "elle pencere: 'type=video,date=year' (tekrarlanabilir)", {}, true, "SPEC");
    ap.add("--threads", "int", "8", true, "paralel zincir sayisi (surec basina)");
    ap.add("--procs", "int", "1", true, "paralel SUREC sayisi — cok cekirdek; toplam = procs x threads");
    ap.add("--pace", "double", "0", true, "kuresel istek/sn tavani (0 = sinirsiz)");
    ap.add("--wall-sleep", "double", "0", true, "kalici 403'te uyunacak saniye (0 = pencereyi birak)");
    ap.add("--wall-tries", "int", "3", true, "pencere basina en fazla duvar uykusu");
    ap.add("--delay", "double", "0.0", true, "istekler arasi ek bekleme (sn)");
    ap.add("--retries", "int", "3", true, "gecici hata yeniden deneme");
    ap.add("--lang", "str", "tr", true, "arayuz dili");
    ap.add("--gl", "str", "TR", true, "ulke kodu");
    ap.add("--format", "choice", "txt", true, "cikti bicimi", {"json", "jsonl", "csv", "txt"});
    ap.add("--out", "str", "", false, "dosyaya yaz (varsayilan: stdout)");
    ap.add("--stream-out", "flag", "", false, "--out'u JSONL akisina cevir: her yeni sonuc ANINDA diske");
    ap.add("--stats", "flag", "", false, "istatistikleri stderr'e yaz");
    ap.add("--verbose", "flag", "", false, "pencere/sayfa detaylari");
    ap.add("--min-len", "int", "0", false, "POST-FILTER: bundan kisa sonuclari ele (sn)", {}, false, "SANIYE");
    ap.add("--max-len", "int", "0", false, "POST-FILTER: bundan uzun sonuclari ele (sn)", {}, false, "SANIYE");
    ap.add("--min-views", "int", "0", false, "POST-FILTER: goruntulenme alt siniri");
    ap.add("--max-views", "int", "0", false, "POST-FILTER: goruntulenme ust siniri");
    ap.add("--shorts-only", "flag", "", false, "POST-FILTER: sadece shorts proxy (sure <= shorts-max)");
    ap.add("--no-shorts", "flag", "", false, "POST-FILTER: shorts proxy'yi ele (sure <= shorts-max)");
    ap.add("--shorts-max", "int", "180", true, "shorts proxy sure siniri sn (varsayilan 180)");
    ap.parse(argc, argv, VERSION);

    std::vector<std::string> queries = ap.getList("queries");
    if (ap.hasFlag("stream-out") && !ap.has("out")) {
        std::cerr << "HATA: --stream-out icin --out gerekli\n";
        return 2;
    }
    std::vector<std::string> custom = ap.getList("windows");
    std::vector<Window> windows;
    try {
        windows = buildWindows(queries, ap.get("expand"), custom);
    } catch (std::exception& e) {
        std::cerr << "HATA: " << e.what() << "\n";
        return 2;
    }

    RunCfg cfg;
    cfg.lang = ap.get("lang");
    cfg.gl = ap.get("gl");
    cfg.perWindow = ap.getInt("per-window");
    cfg.max = ap.getInt("max");
    cfg.threads = (int)ap.getInt("threads");
    cfg.retries = (int)ap.getInt("retries");
    cfg.delay = ap.getDbl("delay");
    cfg.wallSleep = ap.getDbl("wall-sleep");
    cfg.wallTries = (int)ap.getInt("wall-tries");
    cfg.verbose = ap.hasFlag("verbose");
    if (ap.has("min-len")) { cfg.pf.minLen = ap.getInt("min-len"); cfg.pf.hasMinLen = true; }
    if (ap.has("max-len")) { cfg.pf.maxLen = ap.getInt("max-len"); cfg.pf.hasMaxLen = true; }
    if (ap.has("min-views")) { cfg.pf.minViews = ap.getInt("min-views"); cfg.pf.hasMinViews = true; }
    if (ap.has("max-views")) { cfg.pf.maxViews = ap.getInt("max-views"); cfg.pf.hasMaxViews = true; }
    if (ap.hasFlag("shorts-only")) cfg.pf.shortsOnly = true;
    if (ap.hasFlag("no-shorts")) cfg.pf.noShorts = true;
    if (cfg.pf.shortsOnly || cfg.pf.noShorts || cfg.pf.hasMinLen || cfg.pf.hasMaxLen) {
        cfg.pf.shortsMax = ap.getInt("shorts-max");
        cfg.pf.active = true;
    } else if (cfg.pf.hasMinViews || cfg.pf.hasMaxViews) cfg.pf.active = true;

    double t0 = nowSec();

    // ---- cok surec yolu (--procs > 1) ----
    long nProc = ap.getInt("procs");
    if (nProc > 1 && windows.size() > 1) {
        nProc = std::max(2L, std::min(nProc, (long)windows.size()));
        // kova round-robin
        std::vector<std::deque<Window>> buckets(nProc);
        for (size_t i = 0; i < windows.size(); i++) buckets[i % nProc].push_back(std::move(windows[i]));
        // paylasilan pace (surecler arasi mutex + sonraki zaman)
        struct ShmPace {
            pthread_mutex_t mtx;
            double nextT;
            double rate;
        };
        ShmPace* sp = (ShmPace*)mmap(nullptr, sizeof(ShmPace), PROT_READ | PROT_WRITE,
                                     MAP_SHARED | MAP_ANONYMOUS, -1, 0);
        pthread_mutexattr_t attr;
        pthread_mutexattr_init(&attr);
        pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
        pthread_mutex_init(&sp->mtx, &attr);
        sp->nextT = nowSec();
        sp->rate = ap.getDbl("pace") > 0 ? ap.getDbl("pace") : 0.0;
        std::string tmpl = "/tmp/yt_sf_" + std::to_string(getpid()) + "_";
        std::vector<pid_t> pids;
        std::vector<std::string> resFiles, statFiles;
        for (long i = 0; i < nProc; i++) {
            std::string rf = tmpl + "res_" + std::to_string(i) + ".jsonl";
            std::string sf = tmpl + "stat_" + std::to_string(i) + ".json";
            resFiles.push_back(rf);
            statFiles.push_back(sf);
            pid_t pid = fork();
            if (pid == 0) {
                // ==== COCUK ====
                HttpStatsPlus st;
                Store store;
                store.cfg = &cfg;
                store.stats = &st;
                FILE* strm = nullptr;
                if (ap.hasFlag("stream-out")) strm = fopen(ap.get("out").c_str(), "a");
                store.stream = strm;
                // cocuk ici pace paylasilmis olandan turetilir
                std::deque<Window> workq = std::move(buckets[i]);
                std::mutex workqM;
                std::atomic<bool> stop(false);
                long nThr = std::max(1L, std::min((long)cfg.threads, (long)workq.size()));
                if (sp->rate > 0) {
                    // paylasilmis pace: edinmeyi mmap bloku uzerinden yap
                    auto sharedAcquire = [&]() {
                        while (true) {
                            double w;
                            pthread_mutex_lock(&sp->mtx);
                            double now = nowSec();
                            if (now >= sp->nextT) { sp->nextT = now + 1.0 / sp->rate; pthread_mutex_unlock(&sp->mtx); return; }
                            w = sp->nextT - now;
                            pthread_mutex_unlock(&sp->mtx);
                            sleepSec(std::min(w, 0.25));
                        }
                    };
                    std::vector<std::thread> ths;
                    for (int t = 0; t < nThr; t++)
                        ths.emplace_back([&] {
                            try {
                                childWorkerRun(workq, workqM, store, stop, cfg, sharedAcquire);
                            } catch (std::exception& e) {
                                std::cerr << "[child] is parcacigi sonlandi: " << e.what() << "\n";
                            }
                        });
                    for (auto& t : ths) t.join();
                } else {
                    std::vector<std::thread> ths;
                    for (int t = 0; t < nThr; t++)
                        ths.emplace_back([&] {
                            try {
                                windowWorker(0, workq, workqM, store, stop, cfg, nullptr);
                            } catch (std::exception& e) {
                                std::cerr << "[w] is parcacigi sonlandi: " << e.what() << "\n";
                            }
                        });
                    for (auto& t : ths) t.join();
                }
                if (strm) fclose(strm);
                // sonuclari yaz (akis yoksa)
                if (!ap.hasFlag("stream-out")) {
                    FILE* f = fopen(rf.c_str(), "w");
                    if (f) {
                        std::lock_guard<std::mutex> g(store.m);
                        for (auto& r : store.results) { std::string l = r->dumps(); fwrite(l.data(), 1, l.size(), f); fputc('\n', f); }
                        fclose(f);
                    }
                } else {
                    FILE* f = fopen(rf.c_str(), "w"); if (f) fclose(f);
                }
                // istatistik anlik goruntu
                auto j = Json::mkObj();
                j->set("requests", (long long)st.requests.load());
                j->set("pages", (long long)st.pages.load());
                j->set("empty", (long long)st.empty.load());
                j->set("errors", (long long)st.errors.load());
                j->set("throttled", (long long)st.throttled.load());
                j->set("http403", (long long)st.http403.load());
                j->set("wall_sleeps", (long long)st.wall_sleeps.load());
                j->set("reconnects", (long long)st.reconnects.load());
                j->set("unique", (long long)st.unique.load());
                j->set("windows_done", (long long)st.windows_done.load());
                j->set("windows_nat_end", (long long)st.windows_nat_end.load());
                j->set("windows_403", (long long)st.windows_403.load());
                {
                    std::lock_guard<std::mutex> g(store.m);
                    double estSum = 0;
                    for (auto e : store.estimates) estSum += e;
                    j->set("estimated_avg", store.estimates.empty() ? 0.0 : estSum / store.estimates.size());
                    j->set("est_n", (long long)store.estimates.size());
                }
                writeFile(sf, j->dumps());
                _exit(0);
            }
            pids.push_back(pid);
        }
        for (auto pid : pids) waitpid(pid, nullptr, 0);
        // ==== EBEVEYN: birlestir ====
        std::vector<jt::JsonPtr> results;
        std::unordered_set<std::string> seen;
        long cross = 0, dupesSum = 0;
        HttpStats mst;
        for (auto& rf : resFiles) {
            try {
                std::string data = readFile(rf);
                size_t pos = 0;
                while (pos < data.size()) {
                    size_t nl = data.find('\n', pos);
                    if (nl == std::string::npos) nl = data.size();
                    std::string line = data.substr(pos, nl - pos);
                    pos = nl + 1;
                    if (trim(line).empty()) continue;
                    try {
                        auto it = Json::parse(line);
                        const Json* idJ = it->get("id");
                        std::string key = idJ ? idJ->asStr() : "";
                        if (key.empty()) { const Json* t2 = it->get("title"); key = t2 ? t2->asStr() : ""; }
                        if (key.empty() || seen.count(key)) { cross++; continue; }
                        seen.insert(key);
                        results.push_back(std::move(it));
                    } catch (...) {}
                }
            } catch (...) {}
            unlink(rf.c_str());
        }
        // cocuk istatistiklerini birlestir
        long long sumRequests = 0, sumPages = 0, sumEmpty = 0, sumErrors = 0, sumThrottled = 0,
                  sum403 = 0, sumWall = 0, sumReconn = 0, sumWinDone = 0, sumNatEnd = 0, sumWin403 = 0;
        double estAvg = 0.0; long long estN = 0;
        for (auto& sf : statFiles) {
            try {
                auto j = Json::parse(readFile(sf));
                sumRequests += j->get("requests") ? j->get("requests")->asInt() : 0;
                sumPages += j->get("pages") ? j->get("pages")->asInt() : 0;
                sumEmpty += j->get("empty") ? j->get("empty")->asInt() : 0;
                sumErrors += j->get("errors") ? j->get("errors")->asInt() : 0;
                sumThrottled += j->get("throttled") ? j->get("throttled")->asInt() : 0;
                sum403 += j->get("http403") ? j->get("http403")->asInt() : 0;
                sumWall += j->get("wall_sleeps") ? j->get("wall_sleeps")->asInt() : 0;
                sumReconn += j->get("reconnects") ? j->get("reconnects")->asInt() : 0;
                sumWinDone += j->get("windows_done") ? j->get("windows_done")->asInt() : 0;
                sumNatEnd += j->get("windows_nat_end") ? j->get("windows_nat_end")->asInt() : 0;
                sumWin403 += j->get("windows_403") ? j->get("windows_403")->asInt() : 0;
                if (j->get("estimated_avg") && j->get("est_n")) {
                    estAvg += j->get("estimated_avg")->asDbl() * j->get("est_n")->asInt();
                    estN += j->get("est_n")->asInt();
                }
            } catch (...) {}
            unlink(sf.c_str());
        }
        double duration = nowSec() - t0;
        if (ap.hasFlag("stream-out")) {
            // akis dosyasini yeniden tekillestir (Python _rededup_stream)
            std::string path = ap.get("out");
            std::vector<jt::JsonPtr> kept;
            long removed = 0;
            try {
                std::string data = readFile(path);
                size_t pos = 0;
                std::unordered_set<std::string> rseen;
                while (pos < data.size()) {
                    size_t nl = data.find('\n', pos);
                    if (nl == std::string::npos) nl = data.size();
                    std::string line = data.substr(pos, nl - pos);
                    pos = nl + 1;
                    try {
                        auto it = Json::parse(line);
                        const Json* idJ = it->get("id");
                        std::string key = idJ ? idJ->asStr() : "";
                        if (key.empty()) { const Json* t2 = it->get("title"); key = t2 ? t2->asStr() : ""; }
                        if (key.empty() || rseen.count(key)) { removed++; continue; }
                        rseen.insert(key);
                        kept.push_back(std::move(it));
                    } catch (...) { removed++; }
                }
            } catch (...) {}
            std::string outData;
            for (auto& it : kept) { outData += it->dumps(); outData += '\n'; }
            writeFile(path, outData);
            results = std::move(kept);
        }
        if (results.empty()) {
            std::cerr << "Sonuc yok (sorgu cok dar, filtre cok kati ya da guvenli arama).\n";
            return 3;
        }
        if (!ap.hasFlag("stream-out"))
            writeOutput(results, ap.get("format"), ap.get("out"));
        if (ap.hasFlag("stats")) {
            double spd = results.size() / std::max(duration, 0.001);
            std::cerr << "[istatistik] istek=" << sumRequests << " sayfa=" << sumPages
                      << " tekil=" << results.size() << " (kopya " << cross + dupesSum
                      << ") sure=" << ((long long)(duration * 10)) / 10.0 << "sn"
                      << " hiz=" << ((long long)(spd * 10)) / 10.0 << " tekil/sn\n";
            std::cerr << "[istatistik] pencere=" << sumWinDone << "/" << windows.size()
                      << " (dogal_son=" << sumNatEnd << " 403=" << sumWin403 << ")"
                      << " 429=" << sumThrottled << " hata=" << sumErrors
                      << " baglanti_yeniden=" << sumReconn << " duvar_uykusu=" << sumWall << "\n";
            std::cerr << "[istatistik] surec=" << nProc << " x " << cfg.threads
                      << " zincir = " << nProc * cfg.threads << " toplam zincir\n";
            if (estN > 0) {
                estAvg /= estN;
                double winAvg = results.size() / std::max(1.0, (double)sumWinDone);
                std::cerr << "[istatistik] YouTube tahmini (pencere ort.): " << (long long)estAvg
                          << " — gercek pencere ortalamasi: " << (long long)winAvg
                          << " tekil (verim %" << ((long long)(100.0 * winAvg / estAvg)) / 100.0 << ")\n";
            }
        }
        return 0;
    }

    // ---- tek surec yolu ----
    HttpStatsPlus st;
    Store store;
    store.cfg = &cfg;
    store.stats = &st;
    if (ap.hasFlag("stream-out")) store.stream = fopen(ap.get("out").c_str(), "a");
    Pace pace(ap.getDbl("pace"));
    Pace* pacePtr = ap.getDbl("pace") > 0 ? &pace : nullptr;
    std::deque<Window> workq(windows.begin(), windows.end());
    std::mutex workqM;
    std::atomic<bool> stop(false);
    long nThr = std::max(1L, std::min((long)cfg.threads, (long)workq.size()));
    std::vector<std::thread> ths;
    for (int i = 0; i < nThr; i++)
        ths.emplace_back([&, i] {
            try {
                windowWorker(i, workq, workqM, store, stop, cfg, pacePtr);
            } catch (std::exception& e) {
                std::cerr << "[w" << i << "] is parcacigi sonlandi: " << e.what() << "\n";
            }
        });
    for (auto& t : ths) t.join();
    double duration = nowSec() - t0;
    if (store.stream) { fclose(store.stream); store.stream = nullptr; }
    auto& results = store.results;
    if (results.empty()) {
        std::cerr << "Sonuc yok (sorgu cok dar, filtre cok kati ya da guvenli arama).\n";
        return 3;
    }
    if (!ap.hasFlag("stream-out"))
        writeOutput(results, ap.get("format"), ap.get("out"));
    if (ap.hasFlag("stats")) {
        double spd = results.size() / std::max(duration, 0.001);
        std::cerr << "[istatistik] istek=" << st.requests << " sayfa=" << st.pages
                  << " tekil=" << st.unique << " (kopya " << store.dupes << ") sure="
                  << ((long long)(duration * 10)) / 10.0 << "sn hiz="
                  << ((long long)(spd * 10)) / 10.0 << " tekil/sn"
                  << " ort_gecikme=" << ((long long)(st.latAvg() * 1000)) / 1000.0 << "sn\n";
        std::cerr << "[istatistik] pencere=" << st.windows_done << "/" << windows.size()
                  << " (dogal_son=" << st.windows_nat_end << " 403=" << st.windows_403 << ")"
                  << " 429=" << st.throttled << " hata=" << st.errors
                  << " baglanti_yeniden=" << st.reconnects << " duvar_uykusu=" << st.wall_sleeps << "\n";
        if (!store.estimates.empty()) {
            double estAvg = 0;
            for (auto e : store.estimates) estAvg += e;
            estAvg /= store.estimates.size();
            double winAvg = results.size() / std::max(1.0, (double)st.windows_done.load());
            std::cerr << "[istatistik] YouTube tahmini (pencere ort.): " << (long long)estAvg
                      << " — gercek pencere ortalamasi: " << (long long)winAvg
                      << " tekil (verim %" << ((long long)(100.0 * winAvg / estAvg)) / 100.0 << ")\n";
        }
    }
    return 0;
}
