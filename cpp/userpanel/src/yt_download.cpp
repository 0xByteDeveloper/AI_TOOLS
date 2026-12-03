// yt_download.cpp — İNDİRME İŞİ: youtube_download.cpp panel portu.
// innertube (6 istemci) -> piped kaynak zinciri; kalite seçimi; ses;
// libcurl XFERINFOFUNCTION ile canlı bayt ilerlemesi; durdurulabilir.
#include "panel_core.hpp"

#include <sys/stat.h>

namespace ytp {
namespace {

using namespace jt;

static const char* UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                        "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36";

struct InnertubeClient { const char* name; const char* ver; };
static const InnertubeClient IT_CLIENTS[] = {
    {"ANDROID_VR", "1.65.10"}, {"TVHTML5", "7.20260707.07.00"}, {"IOS", "21.26.4"},
    {"ANDROID", "21.26.364"}, {"WEB", "2.20260708.00.00"}, {"MWEB", "2.20260708.00.00"},
};
static const char* PIPED_INSTANCES[] = {
    "https://pipedapi.private.coffee", "https://api.piped.private.coffee",
    "https://pipedapi.reallyaweso.me",
};

struct Fmt {
    std::string kaynak, tip, kalite, mime, url;
    int yukseklik = 0;
    long long boyut = 0;
    bool sesli = false;
};

std::vector<Fmt> innertubeFormats(const std::string& vid, const std::string& proxy,
                                  Job& job, std::string& visitor) {
    for (auto& cl : IT_CLIENTS) {
        if (job.checkpoint()) return {};
        jt::JsonPtr d;
        try {
            HttpClient cli("https://www.youtube.com", nullptr, nullptr, UA, 30000, proxy);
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
        } catch (std::exception&) {
            job.log("[innertube] " + std::string(cl.name) + ": HTTP hatası");
            continue;
        }
        std::string status = S(Jp(d.get(), "playabilityStatus", "status"));
        const Json* sd = d->get("streamingData");
        std::vector<Fmt> fmts;
        if (sd) {
            auto addFrom = [&](const Json* arr) {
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
                    fmts.push_back(Fmt{"innertube:" + std::string(cl.name),
                                       startsWith(mime, "audio/") ? "ses" : (contains(mime, "audio") ? "video_sesli" : "video"),
                                       ql, mimeShort, url, h,
                                       f->get("contentLength") ? f->get("contentLength")->asInt() : 0,
                                       contains(mime, "audio")});
                }
            };
            addFrom(sd->get("formats"));
            addFrom(sd->get("adaptiveFormats"));
        }
        if (!fmts.empty()) {
            visitor = S(Jp(d.get(), "responseContext", "visitorData"));
            return fmts;
        }
        if (status == "ERROR") {
            std::string reason = S(Jp(d.get(), "playabilityStatus", "reason"));
            job.log("[innertube] video hatası: " + (reason.empty() ? "?" : reason));
        }
    }
    return {};
}

std::vector<Fmt> pipedFormats(const std::string& vid, const std::string& proxy, Job& job) {
    for (auto base : PIPED_INSTANCES) {
        if (job.checkpoint()) return {};
        try {
            HttpClient cli(base, nullptr, nullptr, UA, 20000, proxy);
            auto [code, raw] = cli.get(std::string(base) + "/streams/" + vid, 20000);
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
                                       q, mime.substr(0, mime.find(';')), S(s->get("url")), h, 0, !vo});
                }
            }
            if (const Json* as = d->get("audioStreams")) {
                for (auto& sV : as->arr) {
                    const Json* s = sV.get();
                    if (!s->get("url")) continue;
                    std::string mime = S(s->get("mimeType"));
                    fmts.push_back(Fmt{std::string("piped:") + (base + 8), "ses", S(s->get("quality")),
                                       mime.substr(0, mime.find(';')), S(s->get("url")), 0, 0, true});
                }
            }
            return fmts;
        } catch (...) { continue; }
    }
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

std::pair<Fmt, Fmt> pickVideo(const std::vector<Fmt>& fmts, const std::string& quality) {
    int want = quality == "best" ? 10000 : atoi(quality.c_str());
    Fmt bestC;
    bool hasC = false;
    int bestCDiff = 1 << 30;
    for (auto& f : fmts) {
        if (f.tip != "video_sesli") continue;
        int diff = std::abs(f.yukseklik - want);
        if (!hasC || diff < bestCDiff) { bestC = f; bestCDiff = diff; hasC = true; }
    }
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
    if (hasC && (want == 10000 || bestC.yukseklik >= want || !hasV)) return {bestC, Fmt{}};
    if (!hasV) return {bestC, Fmt{}};
    return {bestV, bestA};
}

// libcurl indirme — ilerleme Job'a akar, durdurulabilir
struct DlProg { Job* job; long long lastReport = 0; };

static int dlProgressCb(void* userdata, curl_off_t dltotal, curl_off_t dlnow,
                        curl_off_t /*ultotal*/, curl_off_t /*ulnow*/) {
    auto* p = static_cast<DlProg*>(userdata);
    p->job->bytesDone = (long long)dlnow;
    if (dltotal > 0) p->job->bytesTotal = (long long)dltotal;
    if (p->job->stopReq.load()) return 1;   // durdur → CURLE_ABORTED_BY_CALLBACK
    return 0;
}

static bool downloadToFile(Job& job, const std::string& url, const std::string& outPath,
                           const std::string& proxy, long long resumeFrom) {
    FILE* f = fopen(outPath.c_str(), resumeFrom > 0 ? "ab" : "wb");
    if (!f) return false;
    CURL* c = curl_easy_init();
    if (!c) { fclose(f); return false; }
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_HTTP_VERSION, (long)CURL_HTTP_VERSION_1_1);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_USERAGENT, UA);
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, (long)3600 * 1000);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT_MS, 30000L);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* ptr, size_t size, size_t nmemb, void* ud) -> size_t {
        FILE* fp = (FILE*)ud;
        return fwrite(ptr, 1, size * nmemb, fp) == size * nmemb ? size * nmemb : 0;
    });
    curl_easy_setopt(c, CURLOPT_WRITEDATA, f);
    DlProg prog{&job};
    curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, dlProgressCb);
    curl_easy_setopt(c, CURLOPT_XFERINFODATA, &prog);
    curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
    if (resumeFrom > 0) curl_easy_setopt(c, CURLOPT_RESUME_FROM_LARGE, (curl_off_t)resumeFrom);
    if (!proxy.empty()) {
        curl_easy_setopt(c, CURLOPT_PROXY, proxy.c_str());
        curl_easy_setopt(c, CURLOPT_PROXYTYPE, (long)CURLPROXY_HTTP);
    }
    CURLcode rc = curl_easy_perform(c);
    long code = 0;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
    curl_easy_cleanup(c);
    fclose(f);
    if (rc == CURLE_ABORTED_BY_CALLBACK) { job.log("indirme durduruldu (kısmi dosya korundu)"); return false; }
    return rc == CURLE_OK && (code == 200 || code == 206 || code == 416);
}

static long long fileSizeOf(const std::string& p) {
    struct stat st;
    return stat(p.c_str(), &st) == 0 ? st.st_size : 0;
}

}  // namespace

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
    j.t0 = nowSec();
    j.maxTarget = 1;

    j.threads.emplace_back([job, vid, quality, audioOnly, proxy] {
        Job& jj = *job;
        std::string outBase = jobsDir() + "/" + jj.id + "_" + vid;
        // kaldığı yerden devam: kaynak işin dosyasına Range ile sürdür
        const Json* resumeOut = P(jj.params.get(), "_resume_out_file");
        if (!jj.resumeFrom.empty() && resumeOut && resumeOut->isStr() && !resumeOut->s.empty()) {
            outBase = resumeOut->s;
            size_t dot = outBase.rfind('.');
            if (dot != std::string::npos) outBase = outBase.substr(0, dot);
            jj.log("devam ediliyor: " + outBase);
        }
        std::string visitor;
        std::vector<Fmt> fmts = innertubeFormats(vid, proxy, jj, visitor);
        std::string backendUsed = "innertube";
        if (fmts.empty() && !jj.stopReq.load()) {
            jj.log("innertube biçim vermedi — piped kaynaklarına geçiliyor");
            fmts = pipedFormats(vid, proxy, jj);
            backendUsed = "piped";
        }
        if (fmts.empty()) {
            if (!jj.stopReq.load()) {
                std::lock_guard<std::mutex> g(jj.m);
                jj.error = "hiçbir kaynak biçim vermedi (bot engeli olabilir; proxy ile deneyin "
                           "veya CLI'daki yt-dlp yolunu kullanın)";
            }
            return;
        }
        // seçim
        Fmt tgt;
        bool splitMerge = false;
        Fmt vFmt, aFmt;
        if (audioOnly) {
            tgt = pickAudio(fmts);
        } else {
            auto [v, a] = pickVideo(fmts, quality);
            vFmt = v; aFmt = a;
            if (!v.sesli && !a.url.empty()) { splitMerge = true; }
            else tgt = v;
        }
        if (tgt.url.empty() && !splitMerge) {
            std::lock_guard<std::mutex> g(jj.m);
            jj.error = "uygun biçim yok";
            return;
        }
        {
            std::lock_guard<std::mutex> g(jj.m);
            if (splitMerge) jj.statusText = "kaynak: " + backendUsed + " | video+ses ayrı indirilecek";
            else jj.statusText = "kaynak: " + backendUsed + " | " + tgt.tip + " " + tgt.kalite;
            if (!splitMerge) jj.bytesTotal = tgt.boyut;
        }
        jj.log("biçim seçildi: " + (splitMerge ? (vFmt.kalite + " video + ses") : (tgt.tip + " " + tgt.kalite)) +
               " (" + backendUsed + ")");
        if (splitMerge) {
            std::string tv = outBase + "_v.part", ta = outBase + "_a.part";
            bool ok1 = downloadToFile(jj, vFmt.url, tv, proxy, 0);
            bool ok2 = !jj.stopReq.load() && downloadToFile(jj, aFmt.url, ta, proxy, 0);
            if (ok1 && ok2 && !jj.stopReq.load()) {
                // birleştirme varsa ffmpeg — yoksa iki ayrı dosya sun
                std::string outV = outBase + "." + (contains(vFmt.mime, "/") ? vFmt.mime.substr(vFmt.mime.find('/') + 1) : "mp4");
                std::string outA = outBase + "." + (contains(aFmt.mime, "/") ? aFmt.mime.substr(aFmt.mime.find('/') + 1) : "m4a");
                if (rename(tv.c_str(), outV.c_str()) == 0 && rename(ta.c_str(), outA.c_str()) == 0) {
                    std::string outNameV = vid + "_video." + (contains(vFmt.mime, "/") ? vFmt.mime.substr(vFmt.mime.find('/') + 1) : "mp4");
                    std::string outNameA = vid + "_ses." + (contains(aFmt.mime, "/") ? aFmt.mime.substr(aFmt.mime.find('/') + 1) : "m4a");
                    std::lock_guard<std::mutex> g(jj.m);
                    jj.outFile = outV;
                    jj.outName = outNameV;
                    jj.bytesTotal = jj.bytesDone = fileSizeOf(outV);
                }
            } else {
                unlink(tv.c_str());
                unlink(ta.c_str());
                if (!jj.stopReq.load()) {
                    std::lock_guard<std::mutex> g(jj.m);
                    jj.error = "indirme başarısız (parça 403 — PO token gerekli olabilir)";
                }
            }
            return;
        }
        std::string ext = tgt.mime.find('/') != std::string::npos ? tgt.mime.substr(tgt.mime.find('/') + 1) : "mp4";
        std::string outPath = outBase + "." + ext;
        // kaldığı yerden devam: kısmi dosya varsa Range ile sürdür
        long long resumeFrom = 0;
        if (!jj.resumeFrom.empty()) {
            long long sz = fileSizeOf(outPath);
            if (sz > 0) { resumeFrom = sz; jj.bytesDone = sz; jj.log("kısmi dosya bulundu (" + std::to_string(sz) + " bayt) — devam"); }
        }
        bool ok = downloadToFile(jj, tgt.url, outPath, proxy, resumeFrom);
        if (jj.stopReq.load()) return;
        if (!ok) {
            std::lock_guard<std::mutex> g(jj.m);
            jj.error = "indirme başarısız (HTTP 403 olabilir — proxy ile veya CLI yt-dlp yoluyla deneyin)";
            return;
        }
        std::string outName = vid + (audioOnly ? "_ses." : ".") + ext;
        std::lock_guard<std::mutex> g(jj.m);
        jj.outFile = outPath;
        jj.outName = outName;
        jj.bytesTotal = jj.bytesDone = fileSizeOf(outPath);
        jj.statusText = "tamamlandı: " + outName;
    });
}

}  // namespace ytp
