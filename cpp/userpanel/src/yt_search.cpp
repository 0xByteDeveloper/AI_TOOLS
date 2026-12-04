// yt_search.cpp — ARAMA İŞİ: youtube_search_fast.cpp çekirdeğinin panel portu.
// Pencere üretimi (auto/single/pairs/triples + taban filtre + özel), POST-FILTER,
// çok zincir, duraklat/durdur kontrolü, canlı JSONL akışı, kaldığı yerden devam.
//
// v1.1.0:
//  - TABAN FİLTRE: form comboboxları (sıralama/yükleme tarihi/tür/video süresi/
//    özellikler) artık GERÇEK native YouTube filtresine dönüşür (temel pencere).
//  - post-filtre `active` bayrağı artık TÜM filtre alanlarından set edilir
//    (önceki sürümde min/max süre ve izlenme filtreleri sessizce yok sayılıyordu).
//  - yükleme yaşı filtresi (preset + manuel gün) — "son N gün içindekiler".
//  - OTOMATİK GENİŞLETME (expand=auto): hedef dolana kadar seviye atlar
//    (temel → single → pairs → triples); kaynak tükenirse not düşer.
//    Taban filtreyle çelişen genişletme pencereleri atlanır.
#include "panel_core.hpp"
#include "YouTube_Video/search_common.hpp"

#include <cctype>
#include <deque>
#include <map>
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

// taban filtreyle ÇELİŞEN genişletme penceresi mi? (type/date/duration evreni
// değiştirir — taban "bugün" iken "date=week" penceresi boşa istek demektir)
bool conflictsWithBase(const std::string& spec, const std::map<std::string, std::string>& baseDims) {
    if (baseDims.empty() || spec.empty()) return false;
    ParsedSpec ps = parseSpec(spec);
    if (!ps.ok) return true;   // bozuk özellik → atla
    auto clash = [&](const char* dim, const std::string& val) {
        if (val.empty()) return false;
        auto it = baseDims.find(dim);
        return it != baseDims.end() && it->second != val;
    };
    return clash("type", ps.type_) || clash("date", ps.date) || clash("duration", ps.duration);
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
    double maxAgeDays = 0;             // yükleme yaşı üst sınırı (gün) — 0 = kapalı
    bool hasMaxAge = false;

    // "3 gün önce" / "2 hafta önce yayınlandı" / "streamed 5 years ago" → saat;
    // çözümlenemezse -1 (bilinmiyor)
    static long long ageHoursOf(const std::string& published) {
        if (published.empty()) return -1;
        size_t i = 0;
        while (i < published.size() && !isdigit((unsigned char)published[i])) i++;
        if (i >= published.size()) return -1;
        long long n = 0;
        while (i < published.size() && isdigit((unsigned char)published[i])) { n = n * 10 + (published[i] - '0'); i++; }
        std::string rest = toLower(published.substr(i, 24));
        if (contains(rest, "hafta") || contains(rest, "week")) return n * 168;
        if (contains(rest, "yil") || contains(rest, "year")) return n * 8760;
        if (contains(rest, "ay") || contains(rest, "month")) return n * 730;
        if (contains(rest, "gun") || contains(rest, "day")) return n * 24;
        if (contains(rest, "saat") || contains(rest, "hour")) return n;
        if (contains(rest, "dakika") || contains(rest, "minute") || contains(rest, "dk")) return n ? 1 : 0;
        if (contains(rest, "saniye") || contains(rest, "second")) return 0;
        return -1;
    }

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
        if (hasMaxAge) {
            long long h = ageHoursOf(S(it.get("published")));
            if (h >= 0 && h > (long long)(maxAgeDays * 24.0 + 0.999)) return false;
        }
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
    bool autoExpand = false;       // expand=auto: hedef dolana kadar seviye atla
    PostFilter pf;
    std::string proxy, ua;
};

// ---------- paylaşılan iş kuyruğu (otomatik genişletmeli) ----------
struct WorkQ {
    std::deque<SWindow> q;
    std::set<std::pair<std::string, std::string>> queued;   // (sorgu, özellik) zaten sıraya girdi
    std::map<std::string, std::string> baseDims;            // taban filtre boyutları
    std::vector<std::string> queries;
    bool autoMode = false;
    int nextLevel = 1;          // sıradaki genişletme seviyesi: 1=single 2=pairs 3=triples
    bool exhausted = false;     // daha fazla genişletilemez
    long long levelStartTotal = 0;   // bu seviye başlanmadan önceki toplam sonuç
    int running = 0;            // o an işlenen pencere sayısı
};

static void pushWindows(WorkQ& wq, const std::vector<std::string>& specs) {
    for (auto& q : wq.queries) {
        for (auto& s : specs) {
            if (wq.queued.count({q, s})) continue;
            if (conflictsWithBase(s, wq.baseDims)) continue;
            SWindow w;
            w.query = q;
            w.spec = s;
            if (s.empty()) { w.name = "temel"; w.params = ""; }
            else {
                ParsedSpec ps = parseSpec(s);
                if (!ps.ok) continue;
                w.name = ps.name;
                w.params = encodeParams(ps.sort, ps.date, ps.duration, ps.type_, ps.features);
            }
            wq.queued.insert({q, s});
            wq.q.push_back(std::move(w));
        }
    }
}

// ---------- pencere işçisi ----------
void windowWorker(int wid, WorkQ& workq, std::mutex& workqM,
                  Job& job, const RunCfg& cfg, Pace* pace) {
    HttpClient cli("https://www.youtube.com", &job.stats, pace, cfg.ua, 25000, cfg.proxy);
    while (true) {
        if (job.checkpoint()) return;
        // ---- pencere al (boşsa: bekle / seviye genişlet / çık) ----
        SWindow win;
        bool have = false, exitNow = false;
        while (!have && !exitNow) {
            if (job.stopReq.load() || job.checkpoint()) return;
            {
                std::lock_guard<std::mutex> g(workqM);
                if (!workq.q.empty()) {
                    win = std::move(workq.q.front());
                    workq.q.pop_front();
                    workq.running++;
                    have = true;
                    break;
                }
                if (!cfg.autoExpand || workq.exhausted) { exitNow = true; break; }
                if (workq.running > 0) {
                    // diğer işçiler hâlâ pencere işliyor — boşta dönme, bekle
                } else {
                    // tüm işçiler boşta: bu seviye bitti → genişlet ya da tüken
                    long long totalNow;
                    { std::lock_guard<std::mutex> gj(job.m); totalNow = job.total; }
                    if (cfg.max && totalNow >= cfg.max) { exitNow = true; break; }
                    bool sterile = (workq.nextLevel > 1) && (totalNow == workq.levelStartTotal);
                    std::vector<std::string> specs;
                    if (workq.nextLevel == 1) specs = singleSpecs();
                    else if (workq.nextLevel == 2) specs = crossSpecs(2);
                    else if (workq.nextLevel == 3) specs = crossSpecs(3);
                    if (sterile || specs.empty()) {
                        workq.exhausted = true;
                        job.log("otomatik genisletme: kaynak tukendi (" + std::to_string(totalNow) +
                                " sonuc / hedef " + std::to_string(cfg.max) + ")");
                        {
                            std::lock_guard<std::mutex> gj(job.m);
                            if (cfg.max)
                                job.finalNote = "kaynak tukendi — butun pencereler tarandi (" +
                                                std::to_string(totalNow) + "/" + std::to_string(cfg.max) + ")";
                        }
                        exitNow = true;
                        break;
                    }
                    size_t before = workq.q.size();
                    pushWindows(workq, specs);
                    workq.levelStartTotal = totalNow;
                    int level = workq.nextLevel;
                    workq.nextLevel++;
                    size_t added = workq.q.size() - before;
                    if (added == 0) {
                        workq.exhausted = true;
                        job.log("otomatik genisletme: genisletilecek pencere kalmadi (" +
                                std::to_string(totalNow) + " sonuc)");
                        {
                            std::lock_guard<std::mutex> gj(job.m);
                            if (cfg.max)
                                job.finalNote = "kaynak tukendi (" + std::to_string(totalNow) +
                                                "/" + std::to_string(cfg.max) + ")";
                        }
                        exitNow = true;
                        break;
                    }
                    {
                        std::lock_guard<std::mutex> gj(job.m);
                        job.statusText = "otomatik genisletme: seviye " + std::to_string(level) + " (" +
                                        (level == 1 ? "single" : level == 2 ? "pairs" : "triples") +
                                        ") — " + std::to_string(totalNow) + "/" +
                                        std::to_string(cfg.max) + " sonuc";
                    }
                    job.log("otomatik genisletme: seviye " + std::to_string(level) + " → " +
                            std::to_string(added) + " pencere (" + std::to_string(totalNow) + "/" +
                            std::to_string(cfg.max) + ")");
                    continue;   // kuyruktan hemen al
                }
            }
            jt::sleepSec(0.15);   // işçileri bekle
        }
        if (exitNow) return;

        // ---- pencereyi işle ----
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
                if (job.checkpoint()) break;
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
                        if (job.checkpoint()) break;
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
                    if (!d) break;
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
        {
            std::lock_guard<std::mutex> g(workqM);
            workq.running--;
        }
        if (job.stopReq.load()) return;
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

    // ---------- TABAN FİLTRE (form comboboxları → gerçek native filtre) ----------
    std::string baseSpec;
    std::map<std::string, std::string> baseDims;
    auto addDim = [&](const char* dim, const std::string& val) {
        if (val.empty() || val == "manual") return;
        if (!baseSpec.empty()) baseSpec += ",";
        baseSpec += std::string(dim) + "=" + val;
        baseDims[dim] = val;
    };
    std::string fSort = PS(p, "sort");
    std::string fDate = PS(p, "date");                    // hour/today/week/month/year/manual
    std::string fType = PS(p, "video_type");              // video/shorts/channel/playlist/movie
    // NOT: "type" alanı İŞ TÜRÜDÜR (search/comments/...) — asla filtre olarak okunmaz;
    // bilinmeyen tür değerleri de yok sayılır (ör. yanlışlıkla "search" gelmesi)
    {
        static const std::set<std::string> kValidTypes{"video", "shorts", "channel", "playlist", "movie"};
        if (!kValidTypes.count(fType)) fType = "";
    }
    std::string fDur = PS(p, "duration");                 // under3/m3to20/over20/manual ya da short/medium/long
    // video süresi kullanıcı etiketi → native + BİREBİR post-filtre sınırları
    std::string durNative;
    long long durMinS = 0, durMaxS = 0;
    if (fDur == "under3") { durNative = "short"; durMaxS = 180; }
    else if (fDur == "m3to20") { durNative = "medium"; durMinS = 180; durMaxS = 1200; }
    else if (fDur == "over20") { durNative = "long"; durMinS = 1200; }
    else if (fDur == "short" || fDur == "medium" || fDur == "long") durNative = fDur;
    addDim("sort", fSort);
    addDim("date", fDate);
    addDim("type", fType);
    addDim("duration", durNative);
    auto feats = PList(p, "features");
    if (!feats.empty()) {
        std::string f = "features=";
        for (size_t i = 0; i < feats.size(); i++) { if (i) f += "+"; f += feats[i]; }
        if (!baseSpec.empty()) baseSpec += ",";
        baseSpec += f;
    }

    // ---------- manuel post-filtre + taban türetmeleri ----------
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
        }
        // taban süre etiketi → birebir sınırlar (açıkça girilen manuel değer kazanır)
        if (durMinS > 0 && !cfg.pf.hasMinLen) { cfg.pf.minLen = durMinS; cfg.pf.hasMinLen = true; }
        if (durMaxS > 0 && !cfg.pf.hasMaxLen) { cfg.pf.maxLen = durMaxS; cfg.pf.hasMaxLen = true; }
        // taban tür → kind post-filtresi (filmler native'de kalır)
        if ((fType == "video" || fType == "shorts" || fType == "channel" || fType == "playlist") &&
            cfg.pf.kindFilter.empty())
            cfg.pf.kindFilter = (fType == "shorts") ? "short" : fType;
        // yükleme yaşı: preset → gün; manuel → date_days ya da max_age_days
        double ageDays = PD(p, "max_age_days", 0.0);
        if (fDate == "manual") {
            long long dd = PI(p, "date_days", 0);
            if (dd > 0) ageDays = (double)dd;
        } else if (fDate == "hour") ageDays = 1.0 / 24.0;
        else if (fDate == "today") ageDays = 1.0;
        else if (fDate == "week") ageDays = 7.0;
        else if (fDate == "month") ageDays = 30.0;
        else if (fDate == "year") ageDays = 365.0;
        if (ageDays > 0) { cfg.pf.maxAgeDays = ageDays; cfg.pf.hasMaxAge = true; }
        // active bayrağı: HERHANGİ bir filtre alanı doluysa (v1.0.0'da yalnızca
        // metin filtreleri açıyordu — min/max süre/izlenme sessizce yok sayılıyordu)
        if (cfg.pf.hasMinLen || cfg.pf.hasMaxLen || cfg.pf.hasMinViews || cfg.pf.hasMaxViews ||
            cfg.pf.shortsOnly || cfg.pf.noShorts || cfg.pf.hasMaxAge ||
            !cfg.pf.kindFilter.empty() || !cfg.pf.titleHas.empty() || !cfg.pf.authorHas.empty())
            cfg.pf.active = true;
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

    // ---------- pencereler + otomatik genişletme kipi ----------
    std::string expand = PS(p, "expand", "none");
    cfg.autoExpand = (expand == "auto");
    std::vector<std::string> initSpecs;
    if (!baseSpec.empty()) initSpecs.push_back(baseSpec);   // taban pencere ilk sırada
    if (expand == "single" || expand == "pairs" || expand == "triples") {
        auto s = singleSpecs();
        initSpecs.insert(initSpecs.end(), s.begin(), s.end());
        if (expand == "pairs" || expand == "triples") {
            auto c2 = crossSpecs(2);
            initSpecs.insert(initSpecs.end(), c2.begin(), c2.end());
        }
        if (expand == "triples") {
            auto c3 = crossSpecs(3);
            initSpecs.insert(initSpecs.end(), c3.begin(), c3.end());
        }
    } else if (baseSpec.empty()) {
        initSpecs.push_back("");   // taban filtre yok → sade temel pencere
    }
    // özel pencereler her zaman eklenir (güç kullanıcıları)
    for (auto& c : custom) {
        ParsedSpec ps = parseSpec(c);
        if (!ps.ok) {
            std::lock_guard<std::mutex> g(j.m);
            j.error = ps.err;
            j.setState(JobState::Error);
            return;
        }
        initSpecs.push_back(c);
    }

    auto workq = std::make_shared<WorkQ>();
    auto workqM = std::make_shared<std::mutex>();
    workq->queries = queries;
    workq->baseDims = baseDims;
    workq->autoMode = cfg.autoExpand;
    {
        std::lock_guard<std::mutex> g(j.m);
        workq->levelStartTotal = j.total;   // devam işinde devralınan satırlar dahil
    }
    pushWindows(*workq, initSpecs);
    if (getenv("YTP_DEBUG")) {
        std::fprintf(stderr, "[DBG] initSpecs=%zu q=%zu baseSpec='%s' auto=%d\n",
                     initSpecs.size(), workq->q.size(), baseSpec.c_str(), (int)cfg.autoExpand);
    }
    if (workq->q.empty()) {
        std::lock_guard<std::mutex> g(j.m);
        j.error = "hicbir pencere uretilemedi (taban filtre cakismasi mi?)";
        j.setState(JobState::Error);
        return;
    }

    // kaldığı yerden devam: önceki işin görülen anahtarları
    if (!j.resumeFrom.empty()) j.loadSeenFrom(j.resumeSeen);

    j.t0 = nowSec();
    {
        std::unique_lock<std::mutex> g(j.m);
        j.statusText = "pencereler: " + std::to_string(workq->q.size()) +
                       (cfg.autoExpand ? " (otomatik genişletme açık)" : "") +
                       " | zincirler: " + std::to_string(cfg.threads);
        g.unlock();
    }
    j.log("arama işi başladı — " + std::to_string(workq->q.size()) + " pencere, " +
          std::to_string(cfg.threads) + " zincir" +
          (cfg.autoExpand ? ", otomatik genişletme AÇIK (hedef " + std::to_string(cfg.max) + ")" : ""));

    Pace pace(cfg.pace);
    Pace* pacePtr = cfg.pace > 0 ? &pace : nullptr;

    for (int i = 0; i < cfg.threads; i++) {
        j.threads.emplace_back([job, workq, workqM, cfg, pacePtr, i] {
            windowWorker(i, *workq, *workqM, *job, cfg, pacePtr);
        });
    }
}

}  // namespace ytp
