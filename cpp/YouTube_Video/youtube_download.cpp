// youtube_download.cpp — YouTube video/ses indirici (C++ portu)
// Python youtube_download.py: innertube (6 istemci) -> yt-dlp (PO token sunucusu)
// -> piped kaynak zinciri; kalite secimi, ffmpeg birlestirme, mp3 donusumu.
#include "common/httpx.hpp"
#include "common/util.hpp"
#include "common/args.hpp"
#include <sys/select.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cstdlib>
#include <iostream>
#include <vector>

using namespace jt;

static const char* VERSION = "1.1.0";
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

// ---- yardimcilar ----
static std::string videoIdFromArg(const std::string& s) {
    static const char* marks[] = {"v=", "/shorts/", "youtu.be/", "/embed/", "/live/"};
    for (const char* mk : marks) {
        size_t p = s.find(mk);
        while (p != std::string::npos) {
            size_t start = p + std::strlen(mk);
            if (start + 11 <= s.size()) {
                std::string cand = s.substr(start, 11);
                bool ok = true;
                for (char ch : cand)
                    if (!(isalnum((unsigned char)ch) || ch == '_' || ch == '-')) { ok = false; break; }
                if (ok) return cand;
            }
            p = s.find(mk, p + 1);
        }
    }
    std::string t = trim(s);
    if (t.size() == 11) {
        for (char ch : t) if (!(isalnum((unsigned char)ch) || ch == '_' || ch == '-')) return "";
        return t;
    }
    return "";
}

static std::string fmtMb(long long n) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.1f MB", n / 1000000.0);
    return buf;
}

struct Fmt {
    std::string kaynak, tip, kalite, mime, url;
    int yukseklik = 0;
    long long boyut = 0;
    bool sesli = false;
};

// ---- calisan program calistirma (subprocess.run karsiligi) ----
struct RunResult { int rc = -1; std::string out, err; };
static RunResult run(const std::vector<std::string>& args, int timeoutSec = 3600, int capture = 1) {
    int outP[2], errP[2];
    if (capture) { if (pipe(outP) || pipe(errP)) return {-1, "", ""}; }
    pid_t pid = fork();
    if (pid == 0) {
        if (capture) {
            dup2(outP[1], STDOUT_FILENO);
            dup2(errP[1], STDERR_FILENO);
            close(outP[0]); close(outP[1]); close(errP[0]); close(errP[1]);
        }
        std::vector<char*> argv;
        for (auto& a : args) argv.push_back(const_cast<char*>(a.c_str()));
        argv.push_back(nullptr);
        execvp(argv[0], argv.data());
        _exit(127);
    }
    RunResult r;
    if (capture) {
        close(outP[1]); close(errP[1]);
        char buf[65536];
        fd_set fds;
        int maxFd = std::max(outP[0], errP[0]) + 1;
        bool outOpen = true, errOpen = true;
        time_t deadline = time(nullptr) + timeoutSec;
        while ((outOpen || errOpen) && time(nullptr) < deadline) {
            FD_ZERO(&fds);
            if (outOpen) FD_SET(outP[0], &fds);
            if (errOpen) FD_SET(errP[0], &fds);
            struct timeval tv{1, 0};
            int n = select(maxFd, &fds, nullptr, nullptr, &tv);
            if (n <= 0) continue;
            if (outOpen && FD_ISSET(outP[0], &fds)) {
                ssize_t k = read(outP[0], buf, sizeof buf);
                if (k <= 0) outOpen = false;
                else r.out.append(buf, k);
            }
            if (errOpen && FD_ISSET(errP[0], &fds)) {
                ssize_t k = read(errP[0], buf, sizeof buf);
                if (k <= 0) errOpen = false;
                else r.err.append(buf, k);
            }
        }
        close(outP[0]); close(errP[0]);
        if (!outOpen && !errOpen) {} else kill(pid, SIGKILL);
    }
    int st = 0;
    waitpid(pid, &st, 0);
    r.rc = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
    return r;
}

static bool which(const std::string& prog) {
    return run({"which", prog}, 10).rc == 0;
}

// ---- innertube biçimleri ----
static std::pair<std::vector<Fmt>, std::string> innertubeFormats(const std::string& vid,
                                                                 const std::string& proxy, bool verbose,
                                                                 std::string& visitor) {
    for (auto& cl : IT_CLIENTS) {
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
            if (verbose) std::cerr << "[innertube] " << cl.name << ": HTTP hata\n";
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
            return {std::move(fmts), ""};
        }
        if (verbose) std::cerr << "[innertube] " << cl.name << ": " << status << "\n";
        if (status == "ERROR") {
            std::string reason = S(Jp(d.get(), "playabilityStatus", "reason"));
            return {{}, reason.empty() ? "video hatası" : reason};
        }
    }
    return {{}, "LOGIN_REQUIRED"};
}

// ---- PO token sunucusu ----
static bool potAlive(const std::string& server) {
    try {
        HttpClient cli(server, nullptr, nullptr, UA, 3000);
        auto [code, body] = cli.get(server + "/ping", 3000);
        return code == 200;
    } catch (...) { return false; }
}
static std::string getPotToken(const std::string& server, const std::string& contentBinding, bool verbose) {
    try {
        HttpClient cli(server, nullptr, nullptr, UA, 180000);
        auto body = Json::mkObj();
        body->set("content_binding", contentBinding);
        auto d = cli.post("/get_pot", body->dumps(), 0);
        std::string tok = S(d->get("po_token"));
        if (!tok.empty()) {
            if (verbose) std::cerr << "[pot] token alindi (" << tok.substr(0, 16) << "...)\n";
            return tok;
        }
    } catch (...) {}
    return "";
}

// ---- indirme ----
static std::pair<bool, std::string> download(const std::string& url, const std::string& outPath,
                                             const std::string& proxy, bool verbose) {
    std::vector<std::string> args{"curl", "-s", "-L", "-C", "-", "--max-time", "3600",
                                  "--retry", "3", "--retry-delay", "2", "-o", outPath,
                                  "-w", "%{http_code} %{size_download} %{speed_download}",
                                  "-H", std::string("User-Agent: ") + UA};
    if (!proxy.empty()) { args.push_back("--proxy"); args.push_back(proxy); }
    args.push_back(url);
    auto r = run(args, 3700);
    std::string s = trim(r.out);
    std::vector<std::string> parts = split(s, ' ');
    auto partsClean = [&]() {
        std::vector<std::string> p;
        std::string cur;
        for (char c : s) { if (c == ' ') { if (!cur.empty()) { p.push_back(cur); cur.clear(); } } else cur += c; }
        if (!cur.empty()) p.push_back(cur);
        return p;
    }();
    if (partsClean.size() >= 2 && (partsClean[0] == "200" || partsClean[0] == "206" || partsClean[0] == "416" || partsClean[0] == "226"))
        return {true, partsClean[1]};
    return {false, "HTTP " + (partsClean.empty() ? std::string("?") : partsClean[0])};
}

static std::pair<bool, std::string> ffmpegMerge(const std::string& v, const std::string& a, const std::string& out) {
    if (!which("ffmpeg")) return {false, "ffmpeg yok"};
    auto r = run({"ffmpeg", "-y", "-loglevel", "error", "-i", v, "-i", a, "-c", "copy", out});
    return {r.rc == 0, r.err.substr(0, 200)};
}
static std::pair<bool, std::string> ffmpegToMp3(const std::string& src, const std::string& out) {
    if (!which("ffmpeg")) return {false, "ffmpeg yok"};
    auto r = run({"ffmpeg", "-y", "-loglevel", "error", "-i", src, "-vn", "-acodec", "libmp3lame", "-ab", "192k", out});
    return {r.rc == 0, r.err.substr(0, 200)};
}

// ---- yt-dlp yolu ----
static std::pair<bool, std::string> ytdlpDownload(const std::string& vid, const std::string& proxy,
                                                  const std::string& quality, bool audioOnly,
                                                  const std::string& out, const std::string& potServer,
                                                  const std::string& visitor, bool verbose) {
    if (!which("yt-dlp")) return {false, "yt-dlp kurulu değil (pip install yt-dlp)"};
    bool node = which("node");
    bool pot = !potServer.empty() && potAlive(potServer);
    std::vector<std::string> args{"yt-dlp", "--no-playlist", "--newline", "--no-warnings"};
    if (!proxy.empty()) { args.push_back("--proxy"); args.push_back(proxy); }
    if (node) {
        args.push_back("--js-runtimes"); args.push_back("node");
        args.push_back("--remote-components"); args.push_back("ejs:github");
    }
    std::string token;
    std::string vis = visitor;
    if (pot && vis.empty()) {
        auto [_, err] = innertubeFormats(vid, proxy, verbose, vis);
        (void)_;
        (void)err;
    }
    if (pot && !vis.empty()) token = getPotToken(potServer, vis, verbose);
    std::string fmt;
    if (!token.empty()) {
        args.push_back("--extractor-args");
        args.push_back("youtube:player_client=android_vr;po_token=android_vr.gvs+" + token);
        if (audioOnly) fmt = "bestaudio/best";
        else if (!quality.empty() && std::all_of(quality.begin(), quality.end(), ::isdigit))
            fmt = "bestvideo[height<=" + quality + "]+bestaudio/best[height<=" + quality + "]/best";
        else fmt = "bestvideo+bestaudio/best";
    } else {
        args.push_back("--extractor-args");
        args.push_back("youtube:player_client=mweb,android_vr");
        if (audioOnly) fmt = "bestaudio/best";
        else if (!quality.empty() && std::all_of(quality.begin(), quality.end(), ::isdigit))
            fmt = "best[height<=" + quality + "]/best";
        else fmt = "best";
    }
    args.push_back("-f"); args.push_back(fmt);
    args.push_back("-o"); args.push_back(out.empty() ? vid + ".%(ext)s" : out);
    args.push_back("https://www.youtube.com/watch?v=" + vid);
    if (verbose) std::cerr << "[yt-dlp] " << args[0] << " ... ("
                           << (token.empty() ? "PO token yok" : "PO token var") << ")\n";
    auto r = run(args, 3400);
    bool hasBlocker = contains(r.err, "Sign in to confirm") || contains(r.err, "403");
    bool has100 = contains(r.out, "100%");
    if (hasBlocker && !has100) return {false, split(r.err, '\n')[0]};
    if (r.rc != 0 && !has100) {
        std::vector<std::string> lines = split(r.err, '\n');
        std::string tail = lines.size() >= 2 ? lines[lines.size() - 2] + "; " + lines[lines.size() - 1] : r.err;
        return {false, tail.substr(0, 300).empty() ? "yt-dlp başarısız" : tail.substr(0, 300)};
    }
    // hedef dosya satırı
    std::string dest;
    for (auto& line : split(r.out, '\n')) {
        if (startsWith(line, "[Merger]") || contains(line, "Destination")) dest = line;
    }
    if (has100) return {true, dest.empty() ? "indirildi" : dest};
    return {false, "dosya görünmedi"};
}

// ---- piped biçimleri ----
static std::pair<std::vector<Fmt>, std::string> pipedFormats(const std::string& vid,
                                                             const std::string& proxy, bool verbose) {
    for (auto base : PIPED_INSTANCES) {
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
            return {std::move(fmts), S(d->get("title"))};
        } catch (...) { continue; }
    }
    return {{}, ""};
}

static Fmt pickAudio(const std::vector<Fmt>& fmts) {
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

static std::pair<Fmt, Fmt> pickVideo(const std::vector<Fmt>& fmts, const std::string& quality) {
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
    if (!hasV) {  // hepsi istenenin uzerindeyse en kucuk
        int minH = 1 << 30;
        for (auto& f : fmts) if (f.tip == "video" && f.yukseklik < minH) { bestV = f; minH = f.yukseklik; hasV = true; }
    }
    Fmt bestA = pickAudio(fmts);
    if (hasC && (want == 10000 || bestC.yukseklik >= want || !hasV)) return {bestC, Fmt{}};
    if (!hasV) return {bestC, Fmt{}};
    return {bestV, bestA};
}

static long long fileSize(const std::string& p) {
    struct stat st;
    return stat(p.c_str(), &st) == 0 ? st.st_size : 0;
}

int main(int argc, char** argv) {
    CurlInit curlInit;
    ArgParser ap("youtube_download",
                 "YouTube video/ses indirici (2026 korumaları aşılmış reçeteyle).");
    ap.addPos("video", "video URL'si veya 11 karakterli ID");
    ap.add("--list-formats", "flag", "", false, "biçimleri listele");
    ap.add("--quality", "str", "best", true, "hedef kalite: 240, 360, 720, 1080 ya da best");
    ap.add("--audio-only", "flag", "", false, "yalnızca sesi indir");
    ap.add("--mp3", "flag", "", false, "sesi MP3'e çevir (ffmpeg)");
    ap.add("--out", "str", "", false, "çıktı dosyası (varsayılan: <videoID>.<ext>)");
    ap.add("--proxy", "str", "", false, "http:// | https:// | socks5://sunucu:port");
    ap.add("--pot-server", "str", "http://127.0.0.1:4416", true, "bgutil PO token sunucusu");
    ap.add("--backend", "choice", "auto", true, "kaynak seçimi (auto = innertube -> yt-dlp -> piped)",
           {"auto", "innertube", "yt-dlp", "piped"});
    ap.add("--verbose", "flag", "", false, "denemeleri stderr'e yaz");
    ap.parse(argc, argv, VERSION);

    std::string vid = videoIdFromArg(ap.get("video"));
    if (vid.empty()) { std::cerr << "HATA: video URL'si veya 11 karakterli ID verin\n"; return 2; }
    std::string outBase = ap.has("out") ? ap.get("out") : vid;
    std::string proxy = ap.get("proxy");
    bool verbose = ap.hasFlag("verbose");
    std::string quality = ap.get("quality");
    bool audioOnly = ap.hasFlag("audio-only");
    std::string backend = ap.get("backend");
    auto stripExt = [](const std::string& s) {
        size_t p = s.rfind('.');
        size_t sl = s.rfind('/');
        if (p == std::string::npos || (sl != std::string::npos && p < sl)) return s;
        return s.substr(0, p);
    };

    if (backend == "auto" || backend == "innertube") {
        std::string visitor;
        auto [fmts, err] = innertubeFormats(vid, proxy, verbose, visitor);
        if (!fmts.empty()) {
            if (ap.hasFlag("list-formats")) {
                printf("%-12s %-10s %-16s %-9s KAYNAK\n", "TİP", "KALİTE", "MİME", "BOYUT");
                for (auto& f : fmts)
                    printf("%-12s %-10s %-16s %-9s %s\n", f.tip.c_str(), f.kalite.c_str(), f.mime.c_str(), fmtMb(f.boyut).c_str(), f.kaynak.c_str());
                return 0;
            }
            if (audioOnly) {
                Fmt a = pickAudio(fmts);
                std::string ext = contains(a.mime, "mp4") ? "m4a" : "webm";
                std::string out = stripExt(outBase) + "_ses." + ext;
                auto [ok, info] = download(a.url, out, proxy, verbose);
                if (!ok) { std::cerr << "HATA: " << info << "\n"; return 5; }
                if (ap.hasFlag("mp3")) {
                    std::string mp3 = stripExt(out) + ".mp3";
                    auto [ok2, msg] = ffmpegToMp3(out, mp3);
                    if (ok2) { unlink(out.c_str()); std::cerr << "yazıldı: " << mp3 << " (MP3)\n"; return 0; }
                }
                std::cerr << "yazıldı: " << out << "\n";
                return 0;
            }
            auto [v, a] = pickVideo(fmts, quality);
            if (v.sesli || a.url.empty()) {
                std::string ext = contains(v.mime, "/") ? v.mime.substr(v.mime.find('/') + 1) : "mp4";
                std::string out = stripExt(outBase) + "." + ext;
                auto [ok, info] = download(v.url, out, proxy, verbose);
                if (ok) { std::cerr << "yazıldı: " << out << " (" << fmtMb(fileSize(out)) << ")\n"; return 0; }
                std::cerr << "[uyarı] innertube indirme başarısız: " << info << " — yt-dlp yoluna geçiliyor\n";
            } else {
                std::string tv = ".dl_" + vid + "_v", ta = ".dl_" + vid + "_a";
                auto [ok1, i1] = download(v.url, tv, proxy, verbose);
                auto [ok2, i2] = download(a.url, ta, proxy, verbose);
                if (ok1 && ok2) {
                    std::string ext = (contains(a.mime, "webm") || contains(v.mime, "webm")) ? "mkv" : "mp4";
                    std::string out = stripExt(outBase) + "." + ext;
                    auto [okm, msg] = ffmpegMerge(tv, ta, out);
                    unlink(tv.c_str()); unlink(ta.c_str());
                    if (okm) { std::cerr << "yazıldı: " << out << " (birleştirildi)\n"; return 0; }
                    std::cerr << "[uyarı] birleştirme hatası: " << msg << " — yt-dlp yoluna geçiliyor\n";
                } else {
                    std::cerr << "[uyarı] innertube parça indirme 403 — yt-dlp yoluna geçiliyor (n-challenge/PO token gerekli)\n";
                }
            }
        } else {
            if (contains(err, "LOGIN_REQUIRED"))
                std::cerr << "[uyarı] innertube player bot engeli — yt-dlp yoluna geçiliyor\n";
            else if (!err.empty()) { std::cerr << "HATA: " << err << "\n"; return 3; }
        }
    }
    if (backend == "auto" || backend == "yt-dlp") {
        if (ap.hasFlag("list-formats")) {
            if (which("yt-dlp")) {
                std::string cmd = "yt-dlp --no-playlist -F " + (proxy.empty() ? "" : "--proxy " + proxy + " ") +
                                  "https://www.youtube.com/watch?v=" + vid;
                system(cmd.c_str());
            } else std::cerr << "yt-dlp kurulu değil\n";
            return 0;
        }
        std::string out = ap.has("out") ? ap.get("out") : (audioOnly ? vid + "_ses.%(ext)s" : vid + ".%(ext)s");
        auto [res, msg] = ytdlpDownload(vid, proxy, quality, audioOnly, out,
                                        ap.get("pot-server"), "", verbose);
        if (res) {
            std::cerr << "yt-dlp: " << msg << "\n";
            if (ap.hasFlag("mp3") && audioOnly) {
                for (auto cand : {vid + ".webm", vid + ".m4a", vid + ".opus"}) {
                    if (fileSize(cand) > 0) {
                        std::string mp3 = stripExt(cand) + ".mp3";
                        auto [ok, m2] = ffmpegToMp3(cand, mp3);
                        if (ok) { unlink(cand.c_str()); std::cerr << "yazıldı: " << mp3 << " (MP3)\n"; return 0; }
                    }
                }
            }
            return 0;
        }
        std::cerr << "[uyarı] yt-dlp yolu başarısız: " << msg << "\n";
        if (backend == "yt-dlp") return contains(msg, "Sign in") ? 6 : 5;
    }
    if (backend == "auto" || backend == "piped") {
        auto [fmts, title] = pipedFormats(vid, proxy, verbose);
        if (fmts.empty()) { std::cerr << "HATA: hiçbir kaynak biçim vermedi\n"; return 5; }
        std::cerr << "video: " << title << "\n";
        if (ap.hasFlag("list-formats")) {
            for (auto& f : fmts)
                printf("%-12s %-10s %-16s %s\n", f.tip.c_str(), f.kalite.c_str(), f.mime.c_str(), f.kaynak.c_str());
            return 0;
        }
        Fmt v, a;
        if (audioOnly) { a = pickAudio(fmts); }
        else { auto [vv, aa] = pickVideo(fmts, quality); v = vv; a = aa; }
        Fmt tgt = audioOnly ? a : v;
        if (tgt.url.empty()) { std::cerr << "HATA: uygun biçim yok\n"; return 4; }
        std::string ext = tgt.mime.substr(tgt.mime.find('/') + 1);
        std::string out = stripExt(outBase) + "." + ext;
        auto [ok, info] = download(tgt.url, out, proxy, verbose);
        if (!ok) {
            std::cerr << "HATA: piped indirme başarısız: " << info
                      << " (instance'ların çoğunda video proxy'si 403 — bkz. README)\n";
            return 5;
        }
        std::cerr << "yazıldı: " << out << " (" << fmtMb(fileSize(out)) << ")\n";
        return 0;
    }
    return 5;
}
