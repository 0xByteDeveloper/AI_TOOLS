// youtube_search.cpp — YouTube arama sonuclari cekici (innertube, anahtarsiz) v1.0.0
// Python youtube_search.py ile ayni islev: --type/--date/--duration/--sort/--features
// filtreleri, sayfalama, json/jsonl/csv/txt ciktilari. HTTP: libcurl keep-alive.
#include "search_common.hpp"
#include "common/args.hpp"
#include <iostream>

using namespace jt;

static const char* VERSION = "1.0.0";

int main(int argc, char** argv) {
    CurlInit curlInit;
    ArgParser ap("youtube_search",
                 "YouTube arama sonuclari cekici (innertube, anahtarsiz)");
    ap.addPos("query", "arama sorgusu (tirnak icinde)");
    ap.add("--max", "int", "30", true, "hedef sonuc sayisi");
    ap.add("--pages", "int", "0", true, "en fazla sayfa sayisi (0 = sinirsiz)");
    ap.add("--type", "choice", "all", true, "sonuc turu filtresi", {"all", "video", "channel", "playlist", "movie"});
    ap.add("--date", "choice", "", false, "yukleme tarihi filtresi", {"hour", "today", "week", "month", "year"});
    ap.add("--duration", "choice", "", false, "sure filtresi", {"short", "medium", "long", "under3", "3to20"});
    ap.add("--sort", "choice", "relevance", true, "siralama", {"relevance", "rating", "date", "views", "popularity"});
    ap.add("--features", "str", "", false, "virgulle ozellikler: hd,subtitles,live,4k,3d,cc,360,location,hdr,vr180,purchased");
    ap.add("--lang", "str", "tr", true, "arayuz dili");
    ap.add("--gl", "str", "TR", true, "ulke kodu");
    ap.add("--format", "choice", "txt", true, "cikti bicimi", {"json", "jsonl", "csv", "txt"});
    ap.add("--out", "str", "", false, "dosyaya yaz (varsayilan: stdout)");
    ap.add("--delay", "double", "0.0", true, "istekler arasi bekleme saniyesi");
    ap.add("--retries", "int", "3", true, "429/hata yeniden deneme");
    ap.add("--proxy", "str", "", false, "http:// | https:// | socks5://kullanici:sifre@sunucu:port");
    ap.add("--stats", "flag", "", false, "istek/sayfa/hiz istatistiklerini stderr'e yaz");
    ap.add("--verbose", "flag", "", false, "istek detaylari");
    ap.parse(argc, argv, VERSION);

    std::vector<std::string> feats;
    for (auto& f : split(ap.get("features"), ',')) {
        std::string t = trim(f);
        if (t.empty()) continue;
        if (!FEATURES().count(t)) {
            std::cerr << "HATA: bilinmeyen ozellik: " << t << "\n";
            return 2;
        }
        feats.push_back(t);
    }

    // baglam
    auto ctx = Json::mkObj();
    auto client = Json::mkObj();
    client->set("clientName", "WEB");
    client->set("clientVersion", "2.20260708.00.00");
    client->set("hl", ap.get("lang"));
    client->set("gl", ap.get("gl"));
    ctx->set("client", std::move(client));
    auto req = Json::mkObj();
    req->set("useSsl", true);
    ctx->set("request", std::move(req));

    std::string typeArg = ap.get("type");
    std::string params = encodeParams(ap.get("sort"), ap.get("date"), ap.get("duration"),
                                      typeArg == "all" ? "" : typeArg, feats);

    HttpStats st;
    HttpClient cli("https://www.youtube.com", &st, nullptr, "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36", 25000, ap.get("proxy"));

    SearchCounters counters;
    std::unordered_set<std::string> seen;
    std::vector<jt::JsonPtr> results;
    std::string query = ap.get("query");
    std::string continuation;
    long long estimated = -1;
    double tStart = nowSec();
    long pages = 0, empty = 0;
    int retries = (int)ap.getInt("retries");
    double delay = ap.getDbl("delay");

    auto searchApi = [&](const std::string* q, const std::string* p, const std::string* cont) -> jt::JsonPtr {
        auto body = Json::mkObj();
        body->set("context", ctx->clone());
        if (q) body->set("query", *q);
        if (p) body->set("params", *p);
        if (cont) body->set("continuation", *cont);
        double backoff = 1.5;
        for (int attempt = 0; attempt <= retries; attempt++) {
            try {
                return cli.post("/youtubei/v1/search?prettyPrint=false", *body, 1);
            } catch (std::exception& e) {
                st.errors++;
                if (attempt >= retries) throw;
                if (ap.hasFlag("verbose"))
                    std::cerr << "[retry] " << e.what() << ", " << backoff << "s bekleniyor (deneme "
                              << attempt + 1 << "/" << retries << ")\n";
                sleepSec(backoff);
                backoff = std::min(backoff * 2, 30.0);
            }
        }
        throw std::runtime_error("arama istegi basarisiz");
    };

    try {
        while (true) {
            jt::JsonPtr d;
            {
                std::string q = query, p = params;
                d = searchApi(continuation.empty() ? &q : nullptr,
                              continuation.empty() ? &p : nullptr,
                              continuation.empty() ? nullptr : &continuation);
            }
            pages++;
            if (estimated < 0) {
                const Json* er = d->get("estimatedResults");
                estimated = er ? er->asInt() : 0;
            }
            std::vector<jt::JsonPtr> items;
            std::string token;
            parseResponse(*d, counters, items, token);
            if (items.empty()) {
                empty++;
                if (empty >= 2) break;
                sleepSec(delay > 0 ? delay : 3.0);
                if (continuation.empty()) break;
                continue;
            }
            long newN = 0;
            for (auto& it : items) {
                const Json* idJ = it->get("id");
                std::string key = idJ ? idJ->asStr() : "";
                if (key.empty()) { const Json* t2 = it->get("title"); key = t2 ? t2->asStr() : ""; }
                if (key.empty() || seen.count(key)) continue;
                seen.insert(key);
                results.push_back(std::move(it));
                newN++;
            }
            if (ap.hasFlag("verbose"))
                std::cerr << "[sayfa " << pages << "] " << newN << " yeni (toplam " << results.size() << ")\n";
            if (ap.getInt("max") && (long long)results.size() >= ap.getInt("max")) {
                if (results.size() > (size_t)ap.getInt("max")) results.resize((size_t)ap.getInt("max"));
                break;
            }
            if (ap.getInt("pages") && pages >= ap.getInt("pages")) break;
            if (!token.empty()) { continuation = token; }
            else break;  // token yok: dogal son
            if (delay > 0) sleepSec(delay);
        }
    } catch (std::exception& e) {
        std::cerr << "AG HATASI: " << e.what() << "\n";
        return 5;
    }
    double duration = nowSec() - tStart;
    if (results.empty()) {
        std::cerr << "Sonuc yok (sorgu cok dar, filtre cok kati ya da guvenli arama).\n";
        return 3;
    }
    writeOutput(results, ap.get("format"), ap.get("out"));
    if (ap.hasFlag("stats")) {
        std::cerr << "[istatistik] istek=" << st.requests << " sayfa=" << pages
                  << " tekil=" << results.size() << " sure=" << ((long long)(duration * 10)) / 10.0 << "sn "
                  << "hiz=" << ((long long)(results.size() / std::max(duration, 0.001) * 10)) / 10.0 << " sonuc/sn "
                  << "ort_gecikme=" << (st.latN ? ((long long)(st.latAvg() * 100)) / 100.0 : 0.0) << "sn "
                  << "429=" << st.throttled << " hata=" << st.errors
                  << " reklam=" << counters.ads << " raf=" << counters.shelves << "\n";
        if (estimated > 0)
            std::cerr << "[istatistik] YouTube tahmini toplam sonuc: " << groupThousands(estimated) << "\n";
    }
    return 0;
}
