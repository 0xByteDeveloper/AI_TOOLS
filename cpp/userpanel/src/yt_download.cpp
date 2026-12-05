// yt_download.cpp — İNDİRME İŞİ (v1.2.2 — 403 DÜZELTMESİYLE BAŞTAN YAZILDI).
//
// v1.2.1'deki hata: biçimler yalnız İLK istemciden alınıyor (ANDROID_VR) ve
// medya GET'i tek biçimle, Chrome UA + Range başlıksız deneniyordu → YouTube
// googlevideo URL'lerini 403'ledi (kullanıcı raporu: "indirme başarısız").
// v1.2.2 ölçülen gerçekler (2026-12):
//   · ANDROID_VR PROGRESSIVE (formats[]) URL'leri → 403 (ölü)
//   · ANDROID_VR ADAPTIVE URL'leri → 206 ÇALIŞIYOR (4K'a kadar tam merdiven)
//   · ANDROID istemcisinin 360p progressive URL'si → 200/206 ÇALIŞIYOR
//   · IOS artık URL vermiyor (poToken), WEB/MWEB/TVHTML5 UNPLAYABLE (bu IP'de)
// Yeni yapı:
//   1) TÜM istemcilerden biçim topla (her biçim İSTEMCİ UAsıyla etiketli)
//   2) aday zinciri: istenen kaliteye en yakın progressive → adaptive
//      video+ses ayrık → en küçük progressive; her aday kendi İSTEMCİ UA'sı +
//      "Range: bytes=N-" ile denenir; 403 veren atlanır, sıradaki denenir
//   3) innertube tükendiğinde piped kaynak zinciri (canlı örnekler)
//   4) LOGIN_REQUIRED gibi gerçek oynatma nedeni hataya YAZILIR
#include "panel_core.hpp"

#include <sys/stat.h>
#include <cstdlib>
#include <chrono>
#include <map>
#include <unordered_map>

#ifdef _WIN32
#include <direct.h>   // _mkdir (MinGW: sys/stat.h bildirmez)
#endif

namespace ytp {
namespace {

// ---- geçici teşhis izleri (yalnız YT_DEBUG_TRACE=1 iken stderr'e) ----
static void ytrace(const std::string& m) {
    static const bool on = getenv("YT_DEBUG_TRACE") != nullptr;
    if (!on) return;
    static const double t0 = jt::nowSec();
    std::fprintf(stderr, "[YTR +%7.2fs] %s\n", jt::nowSec() - t0, m.c_str());
    std::fflush(stderr);
}

using namespace jt;

static const char* CHROME_UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                              "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36";

struct InnertubeClient { const char* name; const char* ver; const char* ua; };
// sıra = öncelik: ANDROID (progressive canlı) → ANDROID_VR (adaptive canlı) → diğerleri
static const InnertubeClient IT_CLIENTS[] = {
    {"ANDROID", "21.26.364",
     "com.google.android.youtube/21.26.364 (Linux; U; Android 14) gzip"},
    {"ANDROID_VR", "1.65.10",
     "com.google.android.apps.youtube.vr.oculus/1.65.10 (Linux; U; Android 12; "
     "eureka-user Build/SQ3A.220705.004.A1) gzip"},
    {"IOS", "21.26.4",
     "com.google.ios.youtube/21.26.4 (iPhone17,2; U; CPU iOS 18_5_22 like Mac OS X;)"},
    {"TVHTML5", "7.20260707.07.00",
     "Mozilla/5.0 (SMART-TV; LINUX; Tizen 4.0) AppleWebKit/537.36 (KHTML, like Gecko) "
     "Version/4.0 Chrome/75.0.3770.213 TV Safari/537.36"},
    {"WEB", "2.20260708.00.00", CHROME_UA},
    {"MWEB", "2.20260708.00.00",
     "Mozilla/5.0 (Linux; Android 14; Pixel 8) AppleWebKit/537.36 (KHTML, like Gecko) "
     "Chrome/131.0.0.0 Mobile Safari/537.36"},
};
// 2026-12 canlı taraması: eski liste ölüydü (pipedapi.private.coffee 000,
// reallyaweso 502) — çalışanlar öne alındı.
static const char* PIPED_INSTANCES[] = {
    "https://api.piped.private.coffee", "https://pipedapi.ducks.party",
    "https://pipedapi.reallyaweso.me",
};

struct Fmt {
    std::string kaynak, tip, kalite, mime, url, ua;
    int yukseklik = 0;
    long long boyut = 0;
    bool sesli = false;
    bool browserIstemci = false;   // WEB/MWEB/TVHTML5 → Origin/Referer gönder
    int itag = 0;                  // v1.2.2: aynı biçimin TAZE URL'sini yeniden basmak için
    std::string clName, clVer;     // biçimi üreten innertube istemcisi
};

// TÜM istemcilerden biçim topla — her biçim kendi istemcisinin UA'sını taşır.
// Boş dönme nedeni (LOGIN_REQUIRED vs.) playReason'a yazılır.
std::vector<Fmt> innertubeFormats(const std::string& vid, const std::string& proxy,
                                  Job& job, std::string& playReason, bool earlyStop = false,
                                  long timeoutMs = 30000) {
    std::vector<Fmt> all;
    bool hasProg = false, hasAdaptiveV = false;
    ytrace("innertubeFormats giris vid=" + vid + " proxy=" + (proxy.empty() ? "YOK" : "VAR") +
           " earlyStop=" + (earlyStop ? "1" : "0") + " timeoutMs=" + std::to_string(timeoutMs));
    for (auto& cl : IT_CLIENTS) {
        if (job.checkpoint()) return all;
        jt::JsonPtr d;
        ytrace("innertube " + std::string(cl.name) + ": POST basliyor");
        try {
            HttpClient cli("https://www.youtube.com", nullptr, nullptr, cl.ua, timeoutMs, proxy);
            auto body = Json::mkObj();
            auto ctx = Json::mkObj();
            auto client = Json::mkObj();
            client->set("clientName", cl.name);
            client->set("clientVersion", cl.ver);
            ctx->set("client", std::move(client));
            body->set("context", std::move(ctx));
            body->set("videoId", vid);
            body->set("contentCheckOk", true);
            body->set("racyCheckOk", true);
            d = cli.post("/youtubei/v1/player?prettyPrint=false", *body, 2);
        } catch (std::exception& e) {
            ytrace(std::string("innertube ") + cl.name + ": HTTP HATASI: " + e.what());
            job.log("[innertube] " + std::string(cl.name) + ": HTTP hatası");
            continue;
        }
        std::string status = S(Jp(d.get(), "playabilityStatus", "status"));
        ytrace("innertube " + std::string(cl.name) + ": POST tamam, status=" +
               (status.empty() ? "?" : status));
        if (playReason.empty() && !status.empty() && status != "OK")
            playReason = status + " (" + S(Jp(d.get(), "playabilityStatus", "reason")) + ")";
        const Json* sd = d->get("streamingData");
        int before = (int)all.size();
        if (sd) {
            // progressive (formats[]) = video+ses gömülü TEK dosya; adaptive =
            // yalnız video ya da yalnız ses (v1.2.1'de ikisi karışıyordu →
            // progressive tek dosya asla tercih edilmiyordu)
            auto addFrom = [&](const Json* arr, bool progressive) {
                if (!arr || !arr->isArr()) return;
                for (auto& fV : arr->arr) {
                    const Json* f = fV.get();
                    std::string url = S(f->get("url"));
                    if (url.empty() || f->get("signatureCipher")) continue;
                    std::string mime = S(f->get("mimeType"));
                    std::string ql = S(f->get("qualityLabel"));
                    if (ql.empty()) ql = S(f->get("quality"));
                    int h = 0;
                    if (ql.size() >= 2 && isdigit((unsigned char)ql[0])) h = atoi(ql.c_str());
                    std::string mimeShort = mime.substr(0, mime.find(';'));
                    bool isAudio = startsWith(mime, "audio/");
                    bool browserIc = std::string(cl.name) == "WEB" || std::string(cl.name) == "MWEB" ||
                                     std::string(cl.name) == "TVHTML5";
                    all.push_back(Fmt{"innertube:" + std::string(cl.name),
                                      isAudio ? "ses" : (progressive ? "video_sesli" : "video"),
                                      ql, mimeShort, url, cl.ua, h,
                                      f->get("contentLength") ? f->get("contentLength")->asInt() : 0,
                                      isAudio || progressive, browserIc,
                                      f->get("itag") ? (int)f->get("itag")->asInt() : 0,
                                      cl.name, cl.ver});
                }
            };
            addFrom(sd->get("formats"), true);
            addFrom(sd->get("adaptiveFormats"), false);
        }
        job.log("[innertube] " + std::string(cl.name) + ": " + std::to_string((int)all.size() - before) +
                " biçim (durum: " + (status.empty() ? "?" : status) + ")");
        // v1.5.0 OYNATICI erken çıkışı: ANDROID (progressive+ses) ve ANDROID_VR
        // (adaptive merdiven) her şeyi verir — kalan 4 istemci oynatıcı için
        // gereksiz gecikme (yavaş proxy'de dakikalar!). İndirme işleri tam listeyi ister.
        if (earlyStop) {
            for (auto& f : all) {
                if (f.tip == "video_sesli") hasProg = true;
                if (f.tip == "video") hasAdaptiveV = true;
            }
            if (hasProg && hasAdaptiveV) {
                ytrace("innertube erken cikis: progressive + adaptive hazir (" +
                       std::to_string(all.size()) + " bicim)");
                job.log("[innertube] erken çıkış: progressive + adaptive hazır (" +
                        std::to_string(all.size()) + " biçim)");
                return all;
            }
        }
        if (status == "ERROR") {
            std::string reason = S(Jp(d.get(), "playabilityStatus", "reason"));
            job.log("[innertube] video hatası: " + (reason.empty() ? "?" : reason));
        }
    }
    ytrace("innertubeFormats bitti: " + std::to_string(all.size()) + " bicim" +
           (playReason.empty() ? "" : " (playReason=" + playReason + ")"));
    return all;
}

std::vector<Fmt> pipedFormats(const std::string& vid, const std::string& proxy, Job& job) {
    ytrace("pipedFormats giris");
    for (auto base : PIPED_INSTANCES) {
        if (job.checkpoint()) return {};
        try {
            ytrace("piped " + std::string(base + 8) + ": GET basliyor");
            HttpClient cli(base, nullptr, nullptr, CHROME_UA, 20000, proxy);
            auto [code, raw] = cli.get(std::string(base) + "/streams/" + vid, 20000);
            ytrace("piped " + std::string(base + 8) + ": GET tamam code=" + std::to_string(code));
            if (code != 200 || raw.empty()) continue;
            auto d = Json::parse(raw);
            if (!d->get("title")) continue;
            std::vector<Fmt> fmts;
            if (const Json* vs = d->get("videoStreams")) {
                for (auto& sV : vs->arr) {
                    const Json* s = sV.get();
                    if (!s->get("url")) continue;
                    std::string q = S(s->get("quality"));
                    int h = !q.empty() && isdigit((unsigned char)q[0]) ? atoi(q.c_str()) : 0;
                    bool vo = s->get("videoOnly") && s->get("videoOnly")->truthy();
                    std::string mime = S(s->get("mimeType"));
                    fmts.push_back(Fmt{std::string("piped:") + (base + 8), vo ? "video" : "video_sesli",
                                       q, mime.substr(0, mime.find(';')), S(s->get("url")), CHROME_UA,
                                       h, 0, !vo, false});
                }
            }
            if (const Json* as = d->get("audioStreams")) {
                for (auto& sV : as->arr) {
                    const Json* s = sV.get();
                    if (!s->get("url")) continue;
                    std::string mime = S(s->get("mimeType"));
                    fmts.push_back(Fmt{std::string("piped:") + (base + 8), "ses", S(s->get("quality")),
                                       mime.substr(0, mime.find(';')), S(s->get("url")), CHROME_UA,
                                       0, 0, true, false});
                }
            }
            if (!fmts.empty()) {
                ytrace("pipedFormats bitti: " + std::to_string(fmts.size()) + " bicim");
                job.log("[piped] " + std::string(base + 8) + ": " + std::to_string(fmts.size()) + " biçim");
                return fmts;
            }
        } catch (...) { ytrace("piped " + std::string(base + 8) + ": istisna"); continue; }
    }
    ytrace("pipedFormats bitti: 0 bicim");
    return {};
}

Fmt pickAudio(const std::vector<Fmt>& fmts) {
    Fmt best;
    bool has = false;
    int bestAbr = -1;
    for (auto& f : fmts) {
        if (f.tip != "ses") continue;
        int abr = !f.kalite.empty() && isdigit((unsigned char)f.kalite[0]) ? atoi(f.kalite.c_str()) : 0;
        bool isM4a = contains(f.mime, "mp4");
        if (!has) { best = f; bestAbr = abr; has = true; }
        else {
            if (isM4a && !contains(best.mime, "mp4")) { best = f; bestAbr = abr; }
            else if ((isM4a == contains(best.mime, "mp4")) && abr > bestAbr) { best = f; bestAbr = abr; }
        }
    }
    return best;
}

// v1.2.2: ADAY ZİNCİRİ — istenen kalite için sırayla denenecek planlar.
// Plan: tek progressive dosya YA DA adaptive video + ses ayrık.
struct DlPlan {
    bool split = false;
    Fmt single, video, audio;
    std::string label() const {
        if (split) return "video " + video.kalite + " + ses (ayrı dosyalar)";
        return single.tip + " " + single.kalite;
    }
};
static std::vector<DlPlan> buildPlans(const std::vector<Fmt>& fmts, const std::string& quality,
                                       bool audioOnly) {
    std::vector<DlPlan> plans;
    if (audioOnly) {
        // tüm ses adayları: önce en iyi m4a, sonra diğerleri (403 görürse sıradaki)
        std::vector<const Fmt*> auds;
        for (auto& f : fmts) if (f.tip == "ses") auds.push_back(&f);
        std::sort(auds.begin(), auds.end(), [](const Fmt* a, const Fmt* b) {
            int aa = !a->kalite.empty() && isdigit((unsigned char)a->kalite[0]) ? atoi(a->kalite.c_str()) : 0;
            int bb = !b->kalite.empty() && isdigit((unsigned char)b->kalite[0]) ? atoi(b->kalite.c_str()) : 0;
            bool am = contains(a->mime, "mp4"), bm = contains(b->mime, "mp4");
            if (am != bm) return am;            // m4a önce
            return aa > bb;                      // yüksek abr önce
        });
        for (auto* a : auds) plans.push_back(DlPlan{false, *a, Fmt{}, Fmt{}});
        return plans;
    }
    int want = quality == "best" ? 10000 : atoi(quality.c_str());
    if (want <= 0) want = 10000;
    // 1) istenen kaliteye en yakın PROGRESSIVE (video+ses gömülü) biçimler
    std::vector<const Fmt*> prog;
    for (auto& f : fmts) if (f.tip == "video_sesli") prog.push_back(&f);
    std::sort(prog.begin(), prog.end(), [want](const Fmt* a, const Fmt* b) {
        return std::abs(a->yukseklik - want) < std::abs(b->yukseklik - want);
    });
    // v1.2.2: en iyi kalite adayı (adaptive split) önceliği — progressive
    // tavanın üstü istenirse SPLIT önce denenir (yüksek kalite), progressive
    // yedek olur; altı istenirse progressive önce (tek dosya, kesin çalışır)
    int maxProgH = 0;
    for (auto* f : prog) maxProgH = std::max(maxProgH, f->yukseklik);
    bool splitFirst = want > maxProgH && want > 360;
    for (auto* f : prog) plans.push_back(DlPlan{false, *f, Fmt{}, Fmt{}});
    // 2) adaptive: want'ı aşmayan en iyi video + en iyi ses (ayrı indir, iki dosya)
    Fmt bestV;
    bool hasV = false;
    int candBest = -1;
    for (auto& f : fmts) {
        if (f.tip != "video") continue;
        if (f.yukseklik <= want) { if (!hasV || f.yukseklik > candBest) { bestV = f; candBest = f.yukseklik; hasV = true; } }
    }
    if (!hasV) {
        int minH = 1 << 30;
        for (auto& f : fmts) if (f.tip == "video" && f.yukseklik < minH) { bestV = f; minH = f.yukseklik; hasV = true; }
    }
    Fmt bestA = pickAudio(fmts);
    DlPlan splitPlan{true, Fmt{}, bestV, bestA};
    bool hasSplit = hasV && !bestA.url.empty();
    if (splitFirst && hasSplit) plans.insert(plans.begin(), splitPlan);
    else if (hasSplit) plans.push_back(splitPlan);
    return plans;
}

// v1.2.2: googlevideo URL'leri TEK KULLANIMLIK olabiliyor (ölçüldü: ilk
// sınırlı aralık 206, aynı URL'ye ikinci istek 403). Bir parça 403 verince
// AYNI itag için player'dan TAZE URL basılır ve parça yeniden denenir.
// URL çok-kullanımlıysa (bazı IP'lerde) yeniden basma hiç gerekmez —
// panel bunu OTOMATİK öğrenir (ilk 403'te "tek kullanımlık" kipine geçer).
static std::string remintUrl(Job& job, const std::string& vid, const Fmt& f, const std::string& proxy) {
    if (f.clName.empty() || vid.empty()) return "";
    try {
        jt::HttpClient cli("https://www.youtube.com", nullptr, nullptr, f.ua, 30000, proxy);
        auto body = Json::mkObj();
        auto ctx = Json::mkObj();
        auto client = Json::mkObj();
        client->set("clientName", f.clName);
        client->set("clientVersion", f.clVer);
        ctx->set("client", std::move(client));
        body->set("context", std::move(ctx));
        body->set("videoId", vid);
        body->set("contentCheckOk", true);
        body->set("racyCheckOk", true);
        auto d = cli.post("/youtubei/v1/player?prettyPrint=false", *body, 2);
        const Json* sd = d->get("streamingData");
        if (!sd) return "";
        std::string best;
        for (const char* key : {"formats", "adaptiveFormats"}) {
            const Json* arr = sd->get(key);
            if (!arr || !arr->isArr()) continue;
            for (auto& fV : arr->arr) {
                const Json* x = fV.get();
                if (x->get("signatureCipher") || S(x->get("url")).empty()) continue;
                int it = x->get("itag") ? (int)x->get("itag")->asInt() : 0;
                if (f.itag > 0 && it == f.itag) return S(x->get("url"));
                if (f.itag <= 0 && S(x->get("qualityLabel")) == f.kalite &&
                    S(x->get("mimeType")).substr(0, S(x->get("mimeType")).find(';')) == f.mime && best.empty())
                    best = S(x->get("url"));
            }
        }
        return best;
    } catch (std::exception& e) {
        job.log("URL yeniden basılamadı: " + std::string(e.what()));
        return "";
    }
}

// İNDİRME ÇEKİRDEĞİ (v1.2.2) — SslCore (ham OpenSSL, Python ssl parmak izi)
// üzerinden. NEDEN libcurl DEĞİL: Linux dağıtımlarının libcurl.so'su çoğu
// zaman GnuTLS'tir ve googlevideo GnuTLS ClientHello'yu DETERMİNİSTİK
// 403\'ler (bu projede bilinen "GnuTLS cezası"; canlı doğrulandı: aynı URL
// OpenSSL istemciden 206, GnuTLS libcurl\'dan 403). SslCore panelin
// arama/yorum/künye çekirdeğiyle AYNI TLS katmanı → Google\'un sevdiği
// parmak izi + SOCKS5/HTTP-proxy desteği + başına özel başlıklar.
//
// Ölçülen gerçekler (2026-12, canlı; her biri deterministik doğrulandı):
//   · Range\'siz ve AÇIK UÇLU ("bytes=0-") istek → 403
//   · SINIRLI aralık ilk istekte → 206 ... ama yalnız ~400-500 KB\'a kadar
//   · googlevideo URL\'leri TEK KULLANIMLIK: aynı URL\'ye ikinci istek 403
//     (bazı IP\'lerde gevşek — panel bunu OTOMATİK öğrenir)
// Strateji: 384 KB\'lık sınırlı parçalar; her parça öncesi URL\'nin
// tazeliği: tek-kullanımlık kipindesek player\'dan aynı itag\'in TAZE
// URL\'si basılır (remintUrl); parça 403 verirse önce remint, olmazsa
// parçayı küçült. Toplam boyut contentLength\'den; yoksa 1-bayt sondajdan
// (Content-Range) öğrenilir.
struct DlProg { Job* job; long long offset = 0; };

static long long parseTotalFromRange(const std::string& cr) {
    // "Content-Range: bytes 0-0/11829048" → 11829048
    size_t slash = cr.rfind('/');
    if (slash == std::string::npos) return 0;
    return atoll(cr.c_str() + slash + 1);
}

static long downloadToFile(Job& job, const std::string& vid, const std::string& urlIn,
                           const std::string& outPath, const std::string& proxy,
                           long long resumeFrom, const Fmt& f) {
    jt::SslCore sc;
    std::string cur = urlIn;
    std::string ua = f.ua.empty() ? std::string(CHROME_UA) : f.ua;
    long long start = resumeFrom > 0 ? resumeFrom : 0;
    long long total = f.boyut;   // contentLength (0 = sondajla öğrenilir)
    bool oneShot = false;        // URL tek-kullanımlık mı (ilk 403\'te öğrenilir)

    // ---- 302 zincirini çöz (İYİMSER FİNAL) ----
    // googlevideo: orijinal URL → 302 → RR konağı. 302 Location'ı İSTEMEDEN
    // "final" varsayıyoruz (URL tek-kullanımlık: final URL\'nin ilk kullanımı
    // İLK PARÇA olsun — sondaj onu yakmasın). Location başka yöne daha
    // işaret ediyorsa parça GET\'i 3xx görür ve takip eder.
    // Range başlığı HER istekte var (Range\'siz istek bu URL sınıfında 403).
    // Dönen: 0 = tamam; -1 = ağ hatası; HTTP kodu = kalıcı hata.
    auto resolve = [&](std::string& hostOut, int& portOut, std::string& pathOut) -> long {
        for (int hop = 0; hop < 5; hop++) {
            jt::UrlParts u = jt::parseUrl(cur);
            if (u.scheme != "https") return 901;   // http hedef — bu aday SslCore ile alınamaz
            std::vector<std::pair<std::string, std::string>> hs = {
                {"User-Agent", ua}, {"Accept", "*/*"}, {"Range", "bytes=0-0"}};
            if (f.browserIstemci) {
                hs.push_back({"Origin", "https://www.youtube.com"});
                hs.push_back({"Referer", "https://www.youtube.com/"});
            }
            if (!sc.alive() || sc.host() != u.host) {
                if (!sc.connect(u.host, u.port, proxy, 30000)) return -1;
            }
            jt::SslCore::Resp r;
            try {
                r = sc.request("GET", u.rest, hs, "", u.host, true, proxy, 60000);
            } catch (std::exception&) {
                sc.close();
                return -1;
            }
            if (r.code >= 300 && r.code <= 399) {
                std::string l = r.header("location");
                if (l.empty()) return r.code;
                cur = l;
                sc.close();
                // İYİMSER FİNAL: Location\'ı istemeden kaydet
                jt::UrlParts lu = jt::parseUrl(cur);
                if (lu.scheme == "https" && !lu.host.empty()) {
                    hostOut = lu.host; portOut = lu.port; pathOut = lu.rest;
                    return 0;
                }
                continue;
            }
            if (r.code != 200 && r.code != 206 && r.code != 416) return r.code;
            if (total <= 0) {
                std::string cr = r.header("content-range");
                if (!cr.empty()) total = parseTotalFromRange(cr);
            }
            hostOut = u.host; portOut = u.port; pathOut = u.rest;
            return 0;
        }
        return -1;
    };

    std::string fHost, fPath;
    int fPort = 443;
    long rc0 = resolve(fHost, fPort, fPath);
    if (rc0 != 0) return rc0 > 0 ? rc0 : -1;
    if (total <= 0) {
        // sunucu aralıkları hiç yok sayıyor (Content-Range yok) → tek açık uçlu
        std::string body, loc;
        std::vector<std::pair<std::string, std::string>> hs = {{"User-Agent", ua}, {"Accept", "*/*"}};
        if (!sc.alive()) { if (!sc.connect(fHost, fPort, proxy, 30000)) return -1; }
        jt::SslCore::Resp r;
        try {
            r = sc.request("GET", fPath, hs, "", fHost, true, proxy, 120000);
        } catch (std::exception&) { return -1; }
        if (r.code != 200 && r.code != 206) return r.code;
        FILE* fp = fopen(outPath.c_str(), start > 0 ? "ab" : "wb");
        if (!fp) return -1;
        if (start > 0 && r.code == 200) { fclose(fp); fp = fopen(outPath.c_str(), "wb"); start = 0; if (!fp) return -1; }
        if (!r.body.empty() && fwrite(r.body.data(), 1, r.body.size(), fp) != r.body.size()) { fclose(fp); return -1; }
        fclose(fp);
        { std::lock_guard<std::mutex> g(job.m);
          job.bytesDone = start + (long long)r.body.size();
          if (job.bytesTotal < job.bytesDone) job.bytesTotal = job.bytesDone; }
        return 200;
    }
    if (start >= total) return 200;   // dosya zaten tamam

    // ---- PARÇALI İNDİRME ----
    FILE* fp = fopen(outPath.c_str(), start > 0 ? "ab" : "wb");
    if (!fp) return -1;
    std::vector<long long> chunkSizes = {384LL * 1024, 192LL * 1024, 96LL * 1024,
                                         48LL * 1024, 24LL * 1024, 12LL * 1024, 4LL * 1024};
    size_t ci = 0;
    long long pos = start;
    bool restarted = false;
    int remints = 0;   // v1.2.2: URL yeniden basma tavanı — 3; sonrası aday değişir
    while (pos < total && !job.stopReq.load()) {
        if (job.checkpoint()) { fclose(fp); return -2; }
        long long end = std::min(pos + chunkSizes[ci], total) - 1;
        // GET sınırlı aralık
        std::string body;
        long rc = -1;
        for (int attempt = 0; attempt < 3 && rc == -1; attempt++) {
            if (!sc.alive() || sc.host() != fHost) {
                if (!sc.connect(fHost, fPort, proxy, 30000)) { rc = -1; continue; }
            }
            std::vector<std::pair<std::string, std::string>> hs = {
                {"User-Agent", ua}, {"Accept", "*/*"},
                {"Range", "bytes=" + std::to_string(pos) + "-" + std::to_string(end)}};
            if (f.browserIstemci) {
                hs.push_back({"Origin", "https://www.youtube.com"});
                hs.push_back({"Referer", "https://www.youtube.com/"});
            }
            try {
                jt::SslCore::Resp r = sc.request("GET", fPath, hs, "", fHost, true, proxy, 120000);
                rc = r.code;
                if (rc >= 300 && rc <= 399) {
                    // iyimser final yanlıştı — Location\'ı izle, AYNI parçayı dene
                    std::string l = r.header("location");
                    if (!l.empty()) {
                        cur = l;
                        sc.close();
                        jt::UrlParts lu = jt::parseUrl(cur);
                        if (lu.scheme == "https") { fHost = lu.host; fPort = lu.port; fPath = lu.rest; }
                        rc = -1;   // yeniden döngüye gir
                        continue;
                    }
                }
                if (rc == 206 || rc == 200) body = std::move(r.body);
                if (total <= 0) {
                    std::string cr = r.header("content-range");
                    if (!cr.empty()) total = parseTotalFromRange(cr);
                }
            } catch (std::exception&) {
                sc.close();
                rc = -1;   // ağ hatası — bir kez daha dener
            }
        }
        if (rc == -1) { fclose(fp); return -1; }
        if (rc == 403) {
            // 1) URL tek-kullanımlık → aynı itag\'in TAZE URL\'si
            std::string fresh = remints < 3 ? remintUrl(job, vid, f, proxy) : "";
            if (!fresh.empty() && fresh != cur) {
                remints++;
                job.log("parça 403 → taze URL basıldı (tek-kullanımlık URL kipi, " +
                        std::to_string(remints) + "/3)");
                cur = fresh;
                oneShot = true;
                sc.close();
                long r2 = resolve(fHost, fPort, fPath);
                if (r2 != 0) { fclose(fp); return r2 > 0 ? r2 : -1; }
                continue;
            }
            // 2) parça tavanı aşıldı → küçült (URL yeniden kullanılabilirse işler)
            if (ci + 1 >= (long)chunkSizes.size()) {
                fclose(fp);
                job.log("parça indirme 403: en küçük parça bile reddedildi");
                return rc;
            }
            ci++;
            job.log("parça 403 → parça boyutu " + std::to_string(chunkSizes[ci] / 1024) + " KB\'a düşürüldü");
            continue;
        }
        if (rc == 429) { jt::sleepSec(2.0); continue; }
        if (rc == 416 && pos >= total) break;
        if (rc != 206 && rc != 200 && rc != 416) { fclose(fp); return rc; }
        // sunucu Range\'i yok sayıp 200 (baştan) döndürdüyse dosya bozulur → baştan
        if (rc == 200 && pos > 0 && !restarted) {
            restarted = true;
            fclose(fp);
            fp = fopen(outPath.c_str(), "wb");
            if (!fp) return -1;
            pos = 0; start = 0;
            continue;
        }
        if (!body.empty() && fwrite(body.data(), 1, body.size(), fp) != body.size()) { fclose(fp); return -1; }
        long long got = (long long)body.size();
        if (got == 0) {
            if (ci + 1 < (long)chunkSizes.size()) { ci++; continue; }
            fclose(fp);
            return -1;
        }
        pos += got;
        {
            std::lock_guard<std::mutex> g(job.m);
            job.bytesDone = pos;
            job.bytesTotal = total;
        }
        // tek-kullanımlık kiptesek sonraki parça için ÖNCEDEN taze URL bas
        if (oneShot && pos < total && !job.stopReq.load()) {
            std::string fresh = remintUrl(job, vid, f, proxy);
            if (!fresh.empty() && fresh != cur) {
                cur = fresh;
                sc.close();
                long r3 = resolve(fHost, fPort, fPath);
                if (r3 != 0) { fclose(fp); return r3 > 0 ? r3 : -1; }
            }
        }
    }
    fclose(fp);
    if (job.stopReq.load()) return -2;
    return 200;
}

static long long fileSizeOf(const std::string& p) {
    struct stat st;
    return stat(p.c_str(), &st) == 0 ? st.st_size : 0;
}

// ================================================================
// v1.5.0 — GODMOD OYNATICI ALTYAPISI
//   · videoFormatsList: videonun GERÇEK biçim listesi (itag + boyut + sesli mi)
//   · akış kayıt defteri + streamRange: CANLI akış proxy'si (tarayıcı Range
//     isteğini googlevideo'ya ≤384 KB'lık sınırlı parçalarla taşır, 403'te
//     aynı itag'in TAZE URL'sini basar — downloadToFile ile aynı kurallar)
//   · itag zorlama + gcache: İZLEDİKÇE İNDİR modu (büyüyen dosyayı oynat)
// ================================================================
// videonun biçim listesi (UI: kalite seçici + indirme boyutları)
// SID (stream id): innertube → "it<itag>"; piped (itag yok) → "pq<label>".
// SID'ler dosya adlarına da yazılır (gcache/<vid>_<sid>.<ext>) — güvenli
// karakterler dışı temizlenir.
static std::string sidForFmt(const Fmt& f) {
    std::string lbl = f.kalite.empty() ? f.mime : f.kalite;
    std::string clean;
    for (char c : lbl)
        if (isalnum((unsigned char)c)) clean += c;
    if (f.itag > 0) return "it" + std::to_string(f.itag);
    return "pq" + (clean.empty() ? "x" : clean);
}
static std::string sidClean(const std::string& sid) {
    std::string out;
    for (char c : sid)
        if (isalnum((unsigned char)c)) out += c;
    return out.empty() ? "x" : out;
}
static Fmt findFmtBySid(const std::vector<Fmt>& fmts, const std::string& sid) {
    if (sid.empty()) return Fmt{};
    // "it<itag>" (innertube) | "pq<label>" (piped)
    if (sid.compare(0, 2, "it", 0, 2) == 0) {
        int itag = atoi(sid.c_str() + 2);
        for (auto& f : fmts) if (f.itag == itag && itag > 0) return f;
        return Fmt{};
    }
    for (auto& f : fmts)
        if (f.itag <= 0 && sidForFmt(f) == sid) return f;
    return Fmt{};
}

// ---- akış kayıt defteri: (vid, itag) → taze URL + boyut (TTL 20 dk) ----
struct StreamEntry {
    Fmt fmt;
    long long total = 0;        // contentLength (biliniyorsa)
    double mintedAt = 0.0;
};
static std::mutex g_streamMx;
static std::map<std::string, StreamEntry> g_streams;
static std::string streamKey(const std::string& vid, const std::string& sid) { return vid + "_" + sid; }

static StreamEntry streamResolve(const std::string& vid, const std::string& sid,
                                 const std::string& proxy, std::string& err) {
    std::string key = streamKey(vid, sid);
    {
        std::lock_guard<std::mutex> g(g_streamMx);
        auto it = g_streams.find(key);
        if (it != g_streams.end() && jt::nowSec() - it->second.mintedAt < 1200) return it->second;
    }
    Job logJob;
    logJob.id = "stream";
    std::string playReason;
    std::vector<Fmt> fmts = innertubeFormats(vid, proxy, logJob, playReason, true);
    if (fmts.empty()) fmts = pipedFormats(vid, proxy, logJob);
    Fmt f = findFmtBySid(fmts, sid);
    if (f.url.empty()) {
        err = "biçim bulunamadı (" + sid + ") — kalite listesini yenile";
        return StreamEntry{};
    }
    StreamEntry e;
    e.fmt = f;
    e.total = f.boyut;
    e.mintedAt = jt::nowSec();
    {
        std::lock_guard<std::mutex> g(g_streamMx);
        g_streams[key] = e;
    }
    return e;
}

// taze URL bas (403 tek-kullanımlık kipi) — remintUrl ile aynı, kayıt defterine yazar
static std::string streamRemint(const std::string& vid, const Fmt& f, const std::string& proxy) {
    Job logJob;
    logJob.id = "stream";
    std::string fresh = remintUrl(logJob, vid, f, proxy);
    if (!fresh.empty()) {
        std::lock_guard<std::mutex> g(g_streamMx);
        auto it = g_streams.find(streamKey(vid, sidForFmt(f)));
        if (it != g_streams.end()) {
            it->second.fmt.url = fresh;
            it->second.mintedAt = jt::nowSec();
        }
    }
    return fresh;
}

}  // namespace

// izledikçe-indir önbellek klasörü (panel_jobs/gcache) — panel_core.hpp bildirimi
std::string gcacheDir() {
    static std::string dir = jobsDir() + "/gcache";
#ifdef _WIN32
    _mkdir(dir.c_str());
#else
    mkdir(dir.c_str(), 0755);
#endif
    return dir;
}

// v1.5.1: biçim listesi önbellek sarmalayıcısı — iç fonksiyon aşağıda
jt::JsonPtr videoFormatsListInner(const std::string& vid, const std::string& proxy);

jt::JsonPtr videoFormatsList(const std::string& vid, const std::string& proxy) {
    ytrace("videoFormatsList GIRIS vid=" + vid + " proxy=" + (proxy.empty() ? "YOK" : "VAR"));
    // v1.5.1: 8 dk önbellek (başarılı) — oynatıcı her yeniden kurulduğunda
    // innertube'ü tekrar tekrar döverek 429'lara davetiye çıkarmıyordu.
    static std::mutex cacheM;
    static std::unordered_map<std::string, std::pair<std::string, long long>> cache;
    {
        std::lock_guard<std::mutex> g(cacheM);
        auto it = cache.find(vid + "|" + proxy);
        if (it != cache.end()) {
            long long nowMs = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count();
            if (nowMs < it->second.second) {
                try { return jt::Json::parse(it->second.first); } catch (...) { cache.erase(it); }
            } else cache.erase(it);
        }
    }
    auto out = videoFormatsListInner(vid, proxy);
    if (out->get("ok") && out->get("ok")->truthy()) {
        std::lock_guard<std::mutex> g(cacheM);
        long long nowMs = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        cache[vid + "|" + proxy] = { out->dumps(), nowMs + 480000 };
    }
    return out;
}

jt::JsonPtr videoFormatsListInner(const std::string& vid, const std::string& proxy) {
    ytrace("videoFormatsList GIRIS vid=" + vid + " proxy=" + (proxy.empty() ? "YOK" : "VAR"));
    auto out = jt::Json::mkObj();
    if (extractVideoId(vid).empty()) { out->set("ok", false); out->set("error", "geçerli video ID yok"); return out; }
    Job logJob;   // yalnız log/ölçüm için (stopReq asla kurulmaz)
    logJob.id = "formats";
    std::string playReason;
    ytrace("videoFormatsList: innertubeFormats cagriliyor");
    // 12 sn/istemci: formats ucu UI bekleme noktasıdır — ölü/yavaş proxy'de
    // 6 istemci × (30 sn × 3 deneme + geri çekilme) dakikalar sürerdi.
    // Oynatıcı/indirme yolları (streamResolve, downloadToFile) 30 sn'de kalır.
    std::vector<Fmt> fmts = innertubeFormats(vid, proxy, logJob, playReason, true, 12000);
    ytrace("videoFormatsList: innertubeFormats dondu, " + std::to_string(fmts.size()) + " bicim");
    std::string backend = "innertube";
    if (fmts.empty()) {
        ytrace("videoFormatsList: pipedFormats cagriliyor");
        fmts = pipedFormats(vid, proxy, logJob); if (!fmts.empty()) backend = "piped";
        ytrace("videoFormatsList: pipedFormats dondu, " + std::to_string(fmts.size()) + " bicim");
    }
    if (fmts.empty()) {
        out->set("ok", false);
        out->set("error", !playReason.empty() ? ("video oynatılamıyor: " + playReason)
                                               : "hiçbir kaynak biçim vermedi (bot engeli; proxy deneyin)");
        ytrace("videoFormatsList CIKIS: hata — " + S(out->get("error")));
        return out;
    }
    // SID'e göre tekilleştir (birden çok istemci aynı itag'i verebilir;
    // ilkini tut — istemci önceliği IT_CLIENTS sırası: en çalışan önde)
    std::map<std::string, const Fmt*> bySid;
    for (auto& f : fmts) {
        std::string sid = sidForFmt(f);
        if (!bySid.count(sid)) bySid[sid] = &f;
    }
    Fmt bestAudio = pickAudio(fmts);
    std::string bestAudioSid = bestAudio.url.empty() ? "" : sidForFmt(bestAudio);
    auto arr = jt::Json::mkArr();
    auto push = [&](const Fmt* f) {
        auto o = jt::Json::mkObj();
        o->set("sid", sidForFmt(*f));
        o->set("itag", (long long)f->itag);
        o->set("label", f->kalite.empty() ? f->mime : f->kalite);
        o->set("height", (long long)f->yukseklik);
        o->set("mime", f->mime);
        o->set("has_audio", f->tip == "ses" || f->tip == "video_sesli");
        o->set("audio_only", f->tip == "ses");
        o->set("size", f->boyut);
        o->set("source", f->kaynak);
        if (bestAudioSid == sidForFmt(*f)) o->set("best_audio", true);
        arr->arr.push_back(std::move(o));
    };
    for (auto& [sid, f] : bySid) push(f);
    out->set("ok", true);
    out->set("backend", backend);
    out->set("video_id", extractVideoId(vid));
    out->set("best_audio_sid", bestAudioSid);
    out->set("formats", std::move(arr));
    ytrace("videoFormatsList CIKIS: ok, backend=" + backend + ", " +
           std::to_string(bySid.size()) + " tekil bicim");
    return out;
}

// canlı akış bilgisi (başlıkları yazmadan önce: mime + toplam boyut)
jt::JsonPtr streamInfo(const std::string& vid, const std::string& sid, const std::string& proxy) {
    auto out = jt::Json::mkObj();
    std::string err;
    StreamEntry e = streamResolve(vid, sid, proxy, err);
    if (e.fmt.url.empty()) { out->set("ok", false); out->set("error", err); return out; }
    out->set("ok", true);
    out->set("mime", e.fmt.mime.empty() ? "video/mp4" : e.fmt.mime);
    out->set("total", e.total);
    return out;
}

// CANLI AKIŞ: [start, end] baytlarını (end<0 = sona dek) sink'e akıt.
// Kurallar downloadToFile ile aynı: Range HER istekte (sınırlı ≤384 KB parça),
// 403 → taze URL (≤3), 429 → 2 sn uyu, 3xx → izle. sink false dönerse
// (istemci koptu) durur. Dönen: 200/206 tamam; 4xx/5xx hata; -1 ağ; -3 istemci kapandı.
long streamRange(const std::string& vid, const std::string& sid, long long start, long long endWanted,
                 const std::function<bool(const char*, size_t)>& sink,
                 const std::string& proxy) {
    std::string err;
    StreamEntry e = streamResolve(vid, sid, proxy, err);
    if (e.fmt.url.empty()) return 404;
    std::string ua = e.fmt.ua.empty() ? std::string(CHROME_UA) : e.fmt.ua;
    jt::SslCore sc;
    long long total = e.total;
    // toplam boyut bilinmiyorsa 1-bayt sondaj (Content-Range) ile öğren
    if (e.total <= 0) {
        jt::UrlParts u = jt::parseUrl(e.fmt.url);
        if (u.scheme != "https") return 901;
        std::vector<std::pair<std::string, std::string>> hs = {
            {"User-Agent", ua}, {"Accept", "*/*"}, {"Range", "bytes=0-0"}};
        if (e.fmt.browserIstemci) {
            hs.push_back({"Origin", "https://www.youtube.com"});
            hs.push_back({"Referer", "https://www.youtube.com/"});
        }
        if (!sc.connect(u.host, u.port, proxy, 30000)) return -1;
        try {
            auto r = sc.request("GET", u.rest, hs, "", u.host, true, proxy, 60000);
            if (r.code >= 300 && r.code <= 399) {
                std::string loc = r.header("location");
                if (loc.empty()) return r.code;
                jt::UrlParts lu = jt::parseUrl(loc);
                if (lu.scheme != "https") return 901;
                if (!sc.connect(lu.host, lu.port, proxy, 30000)) return -1;
                auto r2 = sc.request("GET", lu.rest, hs, "", lu.host, true, proxy, 60000);
                std::string cr = r2.header("content-range");
                if (!cr.empty()) {
                    size_t sl = cr.rfind('/');
                    if (sl != std::string::npos) e.total = atoll(cr.c_str() + sl + 1);
                }
            } else {
                std::string cr = r.header("content-range");
                if (!cr.empty()) {
                    size_t sl = cr.rfind('/');
                    if (sl != std::string::npos) e.total = atoll(cr.c_str() + sl + 1);
                }
            }
        } catch (std::exception&) { return -1; }
        {
            std::lock_guard<std::mutex> g(g_streamMx);
            auto it = g_streams.find(streamKey(vid, sid));
            if (it != g_streams.end()) it->second.total = e.total;
        }
    }
    long long end = endWanted < 0 ? (total > 0 ? total - 1 : (1LL << 62)) : endWanted;
    if (start > end) return 416;
    if (total > 0 && end >= total) end = total - 1;

    long long pos = start;
    int remints = 0;
    std::string cur = e.fmt.url;
    while (pos <= end) {
        long long chunkEnd = std::min(pos + 384LL * 1024 - 1, end);
        jt::UrlParts u = jt::parseUrl(cur);
        if (u.scheme != "https") return 901;
        if (!sc.alive() || sc.host() != u.host || sc.port() != u.port) {
            if (!sc.connect(u.host, u.port, proxy, 30000)) return -1;
        }
        std::vector<std::pair<std::string, std::string>> hs = {
            {"User-Agent", ua}, {"Accept", "*/*"},
            {"Range", "bytes=" + std::to_string(pos) + "-" + std::to_string(chunkEnd)}};
        if (e.fmt.browserIstemci) {
            hs.push_back({"Origin", "https://www.youtube.com"});
            hs.push_back({"Referer", "https://www.youtube.com/"});
        }
        jt::SslCore::Resp r;
        bool ok = false;
        try {
            r = sc.request("GET", u.rest, hs, "", u.host, true, proxy, 120000);
            ok = true;
        } catch (std::exception&) { sc.close(); }
        if (!ok) { remints++; if (remints > 3) return -1; continue; }
        if (r.code == 403 || r.code == 401) {
            remints++;
            if (remints > 3) return r.code;
            std::string fresh = streamRemint(vid, e.fmt, proxy);
            if (fresh.empty() || fresh == cur) return r.code;
            cur = fresh;
            sc.close();
            continue;
        }
        if (r.code == 429) { jt::sleepSec(2.0); continue; }
        if (r.code >= 300 && r.code <= 399) {
            std::string loc = r.header("location");
            if (loc.empty()) return r.code;
            cur = loc;
            sc.close();
            continue;
        }
        if (r.code != 206 && r.code != 200 && r.code != 416) return r.code;
        const std::string& body = r.body;
        if (body.empty()) { remints++; if (remints > 3) return -1; continue; }
        if (!sink(body.data(), body.size())) return -3;   // istemci kapandı
        pos += (long long)body.size();
        remints = 0;
    }
    return 206;
}

void startDownloadJob(std::shared_ptr<Job> job) {
    Job& j = *job;
    const Json* p = j.params.get();
    std::string vid = extractVideoId(PS(p, "video"));
    if (vid.empty()) {
        std::lock_guard<std::mutex> g(j.m);
        j.error = "geçerli video ID yok";
        j.setState(JobState::Error);
        return;
    }
    std::string quality = PS(p, "quality", "best");
    bool audioOnly = PB(p, "audio_only", false);
    std::string proxy = PS(p, "proxy");
    // v1.5.0 GODMOD: sid ZORLAMA (kesin kalite: "it<itag>" | "pq<label>")
    // + gcache (izledikçe indir)
    std::string sidParam = PS(p, "sid");
    bool cacheMode = PB(p, "cache", false);
    j.cacheMode = cacheMode;   // meta JSON'da görünsün (UI: önbellek işi ayırt edilir)
    j.t0 = nowSec();
    j.maxTarget = 1;

    j.threads.emplace_back([job, vid, quality, audioOnly, proxy, sidParam, cacheMode] {
        Job& jj = *job;
        std::string outBase = jobsDir() + "/" + jj.id + "_" + vid;
        // v1.5.0 GODMOD cache modu: dosya ADI ÖNGÖRÜLEBİLİR (gcache/vid_sid)
        // — büyüyen dosyayı /api/video/file oynatır (izledikçe indir)
        if (cacheMode && !sidParam.empty()) outBase = gcacheDir() + "/" + vid + "_" + sidClean(sidParam);
        // kaldığı yerden devam: kaynak işin dosyasına Range ile sürdür
        const Json* resumeOut = P(jj.params.get(), "_resume_out_file");
        if (!jj.resumeFrom.empty() && resumeOut && resumeOut->isStr() && !resumeOut->s.empty()) {
            outBase = resumeOut->s;
            size_t dot = outBase.rfind('.');
            if (dot != std::string::npos) outBase = outBase.substr(0, dot);
            jj.log("devam ediliyor: " + outBase);
        }
        // ---- 1) biçimleri topla: innertube (tüm istemciler) → piped ----
        std::string playReason;
        std::vector<Fmt> fmts = innertubeFormats(vid, proxy, jj, playReason);
        std::string backendUsed = "innertube";
        if (fmts.empty() && !jj.stopReq.load()) {
            fmts = pipedFormats(vid, proxy, jj);
            if (!fmts.empty()) backendUsed = "piped";
        }
        if (fmts.empty()) {
            if (!jj.stopReq.load()) {
                std::string msg = "hiçbir kaynak biçim vermedi";
                if (contains(playReason, "LOGIN_REQUIRED"))
                    msg = "video oturum (login) istiyor — YouTube bu videoyu oturumsuz oynatmıyor"
                          " (LOGIN_REQUIRED). Proxy ile başka IP'den denenebilir.";
                else if (!playReason.empty()) msg = "video oynatılamıyor: " + playReason;
                else msg += " (bot engeli olabilir; proxy ile deneyin)";
                std::lock_guard<std::mutex> g(jj.m);
                jj.error = msg;
                jj.log("biçim yok — " + msg);
            }
            return;
        }
        // ---- 2) aday zincirini kur ve sırayla dene (403 → sıradaki aday) ----
        // v1.5.0: itag ZORLU — seçilen itag kesin indirilir (kalite şaşmaz):
        //   sesli biçim → tek dosya; yalnız-video → + en iyi ses (ayrı dosya)
        std::vector<DlPlan> plans;
        if (!sidParam.empty()) {
            Fmt exact = findFmtBySid(fmts, sidParam);
            if (exact.url.empty()) {
                std::lock_guard<std::mutex> g(jj.m);
                jj.error = "seçilen biçim (" + sidParam +
                           ") bu video için yok — kalite listesini yenile";
                return;
            }
            {
                std::lock_guard<std::mutex> g(jj.m);
                jj.fmtLabel = exact.kalite.empty() ? exact.mime : exact.kalite;
                jj.fmtItag = exact.itag;
                jj.fmtSid = sidForFmt(exact);
                jj.bytesTotal = exact.boyut;   // UI anında tam boyut gösterir
            }
            if (exact.tip == "video") {
                Fmt aud = pickAudio(fmts);
                DlPlan sp{true, Fmt{}, exact, aud};
                plans.push_back(sp);
            } else {
                plans.push_back(DlPlan{false, exact, Fmt{}, Fmt{}});
            }
            jj.log("biçim zorlandı: " + sidParam +
                   " (" + (exact.kalite.empty() ? exact.mime : exact.kalite) + ")");
        } else {
            plans = buildPlans(fmts, quality, audioOnly);
        }
        // istenen kaliteye GERÇEK inen kaliteyi bildir (240p iste → 360p inerse görünür)
        if (sidParam.empty() && !plans.empty()) {
            std::string lbl = plans[0].split ? ("video " + plans[0].video.kalite + " + ses")
                                             : plans[0].single.kalite;
            std::string wantQ = quality == "best" ? "en iyi" : quality + "p";
            if (!lbl.empty() && wantQ != "en iyi" && lbl.find(wantQ) == std::string::npos)
                jj.log("istenen " + wantQ + " yok → en yakın " + lbl + " inecek");
            {
                std::lock_guard<std::mutex> g(jj.m);
                jj.fmtLabel = lbl;
                jj.fmtItag = plans[0].split ? plans[0].video.itag : plans[0].single.itag;
                jj.fmtSid = sidForFmt(plans[0].split ? plans[0].video : plans[0].single);
            }
        }
        if (plans.empty()) {
            std::lock_guard<std::mutex> g(jj.m);
            jj.error = "uygun biçim yok";
            return;
        }
        // cache modu: aynı biçimin önceki ÖNBELLEĞİ varsa ÜSTÜNE DEVAM et (Range)
        if (cacheMode && !sidParam.empty() && jj.resumeFrom.empty()) {
            std::string ext = contains(plans[0].single.mime, "/") && !plans[0].split ?
                plans[0].single.mime.substr(plans[0].single.mime.find('/') + 1) : "mp4";
            long long sz = fileSizeOf(outBase + "." + ext);
            if (sz > 0) {
                jj.bytesDone = sz;
                jj.log("önbellek bulundu (" + std::to_string(sz) + " bayt) — kaldığı yerden devam");
            }
        }
        // kaldığı yerden devam: kısmi dosya varsa Range ile sürdür
        long long resumeFrom = 0;
        if (!jj.resumeFrom.empty()) {
            std::string probePath = outBase + "." +
                (plans[0].split ? (contains(plans[0].video.mime, "/") ?
                    plans[0].video.mime.substr(plans[0].video.mime.find('/') + 1) : "mp4") :
                (contains(plans[0].single.mime, "/") ?
                    plans[0].single.mime.substr(plans[0].single.mime.find('/') + 1) : "mp4"));
            long long sz = fileSizeOf(probePath);
            if (sz > 0) { resumeFrom = sz; jj.bytesDone = sz;
                          jj.log("kısmi dosya bulundu (" + std::to_string(sz) + " bayt) — devam"); }
        }
        if (cacheMode) {
            std::lock_guard<std::mutex> g(jj.m);
            jj.statusText = "izledikçe indir: " + (jj.fmtLabel.empty() ? "?" : jj.fmtLabel) +
                            " (itag " + std::to_string(jj.fmtItag) + ")";
        }
        for (size_t pi = 0; pi < plans.size() && !jj.stopReq.load(); pi++) {
            auto& pl = plans[pi];
            {
                std::lock_guard<std::mutex> g(jj.m);
                jj.statusText = cacheMode ? ("izledikçe indir: " + (jj.fmtLabel.empty() ? "?" : jj.fmtLabel) +
                                             " — " + std::to_string(pi + 1) + ". aday")
                                          : ("kaynak: " + backendUsed + " | aday " +
                                             std::to_string(pi + 1) + "/" + std::to_string(plans.size()) +
                                             ": " + pl.label());
            }
            jj.log("biçim seçildi: " + pl.label() + " (" + pl.single.kaynak + ")");
            if (pl.split) {
                std::string extV = contains(pl.video.mime, "/") ?
                    pl.video.mime.substr(pl.video.mime.find('/') + 1) : "mp4";
                std::string extA = contains(pl.audio.mime, "/") ?
                    pl.audio.mime.substr(pl.audio.mime.find('/') + 1) : "m4a";
                if (cacheMode) {
                    // ÖNBELLEK + AYRIK: ses KÜÇÜK → önce onu bitir; video BÜYÜYEN
                    // önbellek dosyasına doğrudan iner (izledikçe oynatılırabilir)
                    std::string cacheA = gcacheDir() + "/" + vid + "_" + sidClean(sidForFmt(pl.audio)) + "." + extA;
                    std::string ta = cacheA + ".part";
                    long rA = downloadToFile(jj, vid, pl.audio.url, ta, proxy, 0, pl.audio);
                    if (jj.stopReq.load()) return;
                    if (rA != 200) {
                        unlink(ta.c_str());
                        jj.log("ses önbelleği başarısız (HTTP " + std::to_string(rA) + ") — aday değişiyor");
                        continue;
                    }
                    rename(ta.c_str(), cacheA.c_str());
                    std::string cacheV = outBase + "." + extV;   // gcache/vid_<videoItag>.mp4
                    long long szV = fileSizeOf(cacheV);
                    long rV = downloadToFile(jj, vid, pl.video.url, cacheV, proxy, szV, pl.video);
                    if (jj.stopReq.load()) return;
                    if (rV == 200) {
                        std::lock_guard<std::mutex> g(jj.m);
                        jj.outFile = cacheV;
                        jj.outName = vid + "_" + sidClean(sidForFmt(pl.video)) + "." + extV;
                        jj.bytesTotal = jj.bytesDone = fileSizeOf(cacheV);
                        jj.statusText = "önbellek tamam: " + jj.fmtLabel + " + ses (" +
                                        std::to_string(fileSizeOf(cacheV) / 1048576) + " MB video)";
                    }
                    return;
                }
                std::string tv = outBase + "_v.part", ta = outBase + "_a.part";
                long r1 = downloadToFile(jj, vid, pl.video.url, tv, proxy, 0, pl.video);
                if (jj.stopReq.load()) return;
                long r2 = r1 == 200 ? downloadToFile(jj, vid, pl.audio.url, ta, proxy, 0, pl.audio) : -1;
                if (jj.stopReq.load()) return;
                if (r1 == 200 && r2 == 200) {
                    std::string outV = outBase + "." + extV;
                    std::string outA = outBase + "." + extA;
                    if (rename(tv.c_str(), outV.c_str()) == 0 && rename(ta.c_str(), outA.c_str()) == 0) {
                        std::lock_guard<std::mutex> g(jj.m);
                        jj.outFile = outV;
                        jj.outName = vid + "_video." + extV;
                        jj.bytesTotal = jj.bytesDone = fileSizeOf(outV);
                        jj.statusText = "tamamlandı: " + jj.outName + " + " + vid + "_ses." + extA +
                                       " (ayrı dosyalar — birleştirme için ffmpeg)";
                    }
                    return;   // başarılı — zincir bitti
                }
                unlink(tv.c_str());
                unlink(ta.c_str());
                jj.log("aday başarısız (" + pl.label() + ", HTTP " + std::to_string(r1) + "/" +
                       std::to_string(r2) + ") — sıradaki aday deneniyor");
                continue;
            }
            std::string ext = contains(pl.single.mime, "/") ?
                pl.single.mime.substr(pl.single.mime.find('/') + 1) : "mp4";
            std::string outPath = outBase + "." + ext;
            // cache modu: önbellek dosyası ÜSTÜNE devam (tek dosya, büyüyen)
            long long rf = cacheMode && pi == 0 ? fileSizeOf(outPath)
                          : ((!jj.resumeFrom.empty() && pi == 0) ? resumeFrom : 0);
            if (cacheMode && rf > 0) jj.bytesDone = rf;
            long r = downloadToFile(jj, vid, pl.single.url, outPath, proxy, rf, pl.single);
            if (jj.stopReq.load()) return;
            if (r == 200) {
                std::string outName = cacheMode
                    ? (vid + "_" + sidClean(sidForFmt(pl.single)) + "." + ext)
                    : (vid + (audioOnly ? "_ses." : ".") + ext);
                std::lock_guard<std::mutex> g(jj.m);
                jj.outFile = outPath;
                jj.outName = outName;
                jj.bytesTotal = jj.bytesDone = fileSizeOf(outPath);
                jj.statusText = (cacheMode ? "önbellek tamam: " : "tamamlandı: ") + outName +
                                (cacheMode ? " (" + jj.fmtLabel + ")" : (" (" + pl.single.kaynak + ")"));
                return;   // başarılı
            }
            if (!cacheMode) unlink(outPath.c_str());
            jj.log("aday başarısız (" + pl.label() + ", HTTP " + std::to_string(r) +
                   ") — sıradaki aday deneniyor");
        }
        // tüm innertube adayları tükendi → piped de dene
        if (!jj.stopReq.load() && backendUsed == "innertube") {
            jj.log("innertube adaylarının hepsi başarısız — piped kaynaklarına geçiliyor");
            std::vector<Fmt> pfmts = pipedFormats(vid, proxy, jj);
            if (!pfmts.empty()) {
                auto pplans = buildPlans(pfmts, quality, audioOnly);
                for (auto& pl : pplans) {
                    if (jj.stopReq.load()) return;
                    if (pl.split) continue;   // piped'da da ayrık olabilir — tek aday dene
                    std::string ext = contains(pl.single.mime, "/") ?
                        pl.single.mime.substr(pl.single.mime.find('/') + 1) : "mp4";
                    std::string outPath = outBase + "." + ext;
                    if (downloadToFile(jj, vid, pl.single.url, outPath, proxy, 0, pl.single) == 200 &&
                        !jj.stopReq.load()) {
                        std::lock_guard<std::mutex> g(jj.m);
                        jj.outFile = outPath;
                        jj.outName = vid + (audioOnly ? "_ses." : ".") + ext;
                        jj.bytesTotal = jj.bytesDone = fileSizeOf(outPath);
                        jj.statusText = "tamamlandı: " + jj.outName + " (piped)";
                        return;
                    }
                    unlink(outPath.c_str());
                }
            }
        }
        if (!jj.stopReq.load()) {
            std::lock_guard<std::mutex> g(jj.m);
            jj.error = "indirme başarısız — TÜM aday biçimler denendi (googlevideo 403). "
                       "Proxy ile (Bağlantı sekmesi) ya da yt-dlp ile deneyin.";
        }
    });
}

}  // namespace ytp
