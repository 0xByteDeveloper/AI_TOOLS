// main.cpp — YOUTUBE PANEL v1.0.1 — tek ikilik: HTTP sunucu + gömülü HTML panel.
// Çalışma modeli zai-orchestrator-v2: C++ sunucu + tarayıcıda kontrol menüsü.
// Port doluysa boş olana geçer (8765'ten yukarı).
// Doluluk iki yolla anlaşılır: (1) bağlanma sondası — porta TCP bağlantısı
// kurulabiliyorsa MUTLAKA başka bir uygulama dinliyordur; (2) Windows'ta
// SO_EXCLUSIVEADDRUSE — SO_REUSEADDR Windows'ta başka sürecin portunu
// gasp etmeye izin verdiği için dolu port yanlışlıkla "boş" görünüyordu.
#include "panel_core.hpp"
#include "assets.h"
#ifdef _WIN32
#include "ca_bundle.h"   // gomulu CA demeti (Windows'ta sistem yolu yok)
#endif

#include <atomic>
#include <algorithm>
#include <cstring>
#include <csignal>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <sys/stat.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
typedef int socklen_t;
#define CLOSE_SOCK(s) closesocket(s)
#ifndef SO_EXCLUSIVEADDRUSE
#define SO_EXCLUSIVEADDRUSE ((int)(~SO_REUSEADDR))   // MinGW eski surum guvenligi
#endif
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#define CLOSE_SOCK(s) close(s)
typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define CLOSE_SOCK(s) close(s)
#endif

using namespace ytp;

static const char* PANEL_NAME = "YouTube Panel";
static const char* PANEL_VERSION = "1.8.1";

// ------------------------------------------------------------------ socket
static bool sockSendAll(int s, const char* data, size_t len) {
    size_t off = 0;
    while (off < len) {
        long n = (long)send((SOCKET)s, data + off, (int)(len - off), 0);
        if (n <= 0) return false;
        off += (size_t)n;
    }
    return true;
}

struct HttpRequest {
    std::string method, path, query;
    std::map<std::string, std::string> headers;
    std::string body;
};

static std::string lowerStr(std::string s) {
    for (auto& c : s) if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    return s;
}
static std::string trimStr(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

static bool readHttpRequest(int s, HttpRequest& req) {
    std::string buf;
    char chunk[8192];
    size_t hdrEnd = std::string::npos;
    while (buf.size() < 1024 * 1024) {
        int r = (int)recv((SOCKET)s, chunk, sizeof chunk, 0);
        if (r <= 0) return false;
        buf.append(chunk, (size_t)r);
        hdrEnd = buf.find("\r\n\r\n");
        if (hdrEnd != std::string::npos) break;
    }
    if (hdrEnd == std::string::npos) return false;
    std::string head = buf.substr(0, hdrEnd);
    std::string rest = buf.substr(hdrEnd + 4);
    size_t nl = head.find("\r\n");
    std::string reqLine = (nl == std::string::npos) ? head : head.substr(0, nl);
    {
        size_t sp1 = reqLine.find(' ');
        size_t sp2 = (sp1 == std::string::npos) ? std::string::npos : reqLine.find(' ', sp1 + 1);
        if (sp1 == std::string::npos || sp2 == std::string::npos) return false;
        req.method = reqLine.substr(0, sp1);
        std::string target = reqLine.substr(sp1 + 1, sp2 - sp1 - 1);
        size_t q = target.find('?');
        if (q == std::string::npos) req.path = target;
        else { req.path = target.substr(0, q); req.query = target.substr(q + 1); }
    }
    size_t pos = (nl == std::string::npos) ? head.size() : nl + 2;
    while (pos < head.size()) {
        size_t e = head.find("\r\n", pos);
        if (e == std::string::npos) e = head.size();
        std::string line = head.substr(pos, e - pos);
        pos = e + 2;
        size_t colon = line.find(':');
        if (colon == std::string::npos) continue;
        req.headers[lowerStr(trimStr(line.substr(0, colon)))] = trimStr(line.substr(colon + 1));
    }
    size_t contentLen = 0;
    auto it = req.headers.find("content-length");
    if (it != req.headers.end()) contentLen = (size_t)strtoull(it->second.c_str(), nullptr, 10);
    if (contentLen > 64 * 1024 * 1024) return false;
    req.body = rest;
    while (req.body.size() < contentLen) {
        int r = (int)recv((SOCKET)s, chunk, (int)std::min(sizeof chunk, contentLen - req.body.size()), 0);
        if (r <= 0) return false;
        req.body.append(chunk, (size_t)r);
    }
    req.body.resize(contentLen);
    return true;
}

static void httpRespond(int s, int code, const char* status, const char* ctype,
                        const std::string& body, const char* disposition = nullptr) {
    std::string head = "HTTP/1.1 " + std::to_string(code) + " " + status + "\r\n";
    head += std::string("Content-Type: ") + ctype + "\r\n";
    head += "Content-Length: " + std::to_string(body.size()) + "\r\n";
    head += "Cache-Control: no-store\r\n";
    if (disposition) head += std::string("Content-Disposition: attachment; filename=\"") + disposition + "\"\r\n";
    head += "Connection: close\r\n\r\n";
    sockSendAll(s, head.data(), head.size());
    if (!body.empty()) sockSendAll(s, body.data(), body.size());
}

// v1.5.0 GODMOD: AKIŞ yanıtı — başlıklar yazılır, gövde PARÇA PARÇA akıtılır
// (video oynatıcı: canlı proxy + büyüyen önbellek dosyası). Content-Length
// bilinmiyorsa (0) gönderilmez — bağlantı kapanınca biter (geçerli HTTP/1.1).
static void httpStreamHead(int s, int code, const char* status,
                            const std::vector<std::pair<std::string, std::string>>& headers) {
    std::string head = "HTTP/1.1 " + std::to_string(code) + " " + status + "\r\n";
    for (auto& h : headers) head += h.first + ": " + h.second + "\r\n";
    head += "Cache-Control: no-store\r\n";
    head += "Connection: close\r\n\r\n";
    sockSendAll(s, head.data(), head.size());
}
// "bytes=A-B" | "bytes=A-" → (start, end) — end = -1: sona dek; yoksa (0,-1,false)
static bool parseRangeHeader(const std::string& v, long long& start, long long& end) {
    start = 0; end = -1;
    std::string t = trimStr(v);
    if (t.compare(0, 6, "bytes=", 0, 6) != 0) return false;
    std::string spec = t.substr(6);
    size_t dash = spec.find('-');
    if (dash == std::string::npos) return false;
    std::string a = trimStr(spec.substr(0, dash)), b = trimStr(spec.substr(dash + 1));
    if (a.empty()) return false;   // sonek aralığı (bytes=-N) desteklenmez
    start = atoll(a.c_str());
    end = b.empty() ? -1 : atoll(b.c_str());
    return true;
}

// ------------------------------------------------------------- query param
static std::string qParam(const std::string& query, const std::string& key, const std::string& def = "") {
    size_t pos = 0;
    while (pos < query.size()) {
        size_t amp = query.find('&', pos);
        if (amp == std::string::npos) amp = query.size();
        std::string kv = query.substr(pos, amp - pos);
        size_t eq = kv.find('=');
        if (eq != std::string::npos && kv.substr(0, eq) == key)
            return jt::urlDecode(kv.substr(eq + 1));
        pos = amp + 1;
    }
    return def;
}
static long long qParamL(const std::string& query, const std::string& key, long long def) {
    std::string v = qParam(query, key);
    return v.empty() ? def : atoll(v.c_str());
}

// ------------------------------------------------------------- job manager
struct JobManager {
    std::mutex m;
    std::map<std::string, std::shared_ptr<Job>> jobs;
    std::atomic<long> seq{0};

    std::shared_ptr<Job> get(const std::string& id) {
        std::lock_guard<std::mutex> g(m);
        auto it = jobs.find(id);
        return it == jobs.end() ? nullptr : it->second;
    }
    std::vector<std::shared_ptr<Job>> all() {
        std::lock_guard<std::mutex> g(m);
        std::vector<std::shared_ptr<Job>> out;
        for (auto& [id, j] : jobs) out.push_back(j);
        return out;
    }

    static std::string jobTitle(const std::string& type, const jt::Json* p) {
        if (type == "search") {
            std::vector<std::string> qs = PList(p, "queries");
            std::string t = qs.empty() ? "?" : qs[0];
            if (qs.size() > 1) t += " +" + std::to_string(qs.size() - 1);
            return "Arama: " + t;
        }
        if (type == "comments") {
            std::vector<std::string> vs = PList(p, "videos");
            return "Yorumlar: " + (vs.empty() ? "?" : vs[0]) +
                   (vs.size() > 1 ? " +" + std::to_string(vs.size() - 1) : "");
        }
        if (type == "channel") return "Kanal: " + PS(p, "channel", "?");
        if (type == "godmod_scan") {
            std::vector<std::string> qs = PList(p, "queries");
            return "Motor: " + (qs.empty() ? "?" : qs[0]) +
                   (qs.size() > 1 ? " +" + std::to_string(qs.size() - 1) : "");
        }
        if (type == "godmod_discover") return "Keşif: trend konuları kendisi bul";
        if (type == "tag_scan") {
            std::string md = PS(p, "mode", "topic");
            return md == "trending" ? "Etiket: CANLI trend"
                                    : "Etiket: " + PS(p, "query", "?");
        }
        if (type == "download") return "İndir: " + PS(p, "video", "?");
        if (type == "benchmark") {
            std::string wl = PS(p, "workload", "search");
            std::string w;
            if (wl == "comments") { wl = "yorumlar"; w = PS(p, "video", "?"); }
            else if (wl == "channel") { wl = "kanal"; w = PS(p, "channel", "?"); }
            else { wl = "arama"; w = PS(p, "query", "?"); }
            return "Benchmark: " + wl + " " + w;
        }
        return type;
    }

    // başlat: type, params (JSON), resumeFrom (job id ya da boş)
    jt::JsonPtr start(const std::string& type, jt::JsonPtr params, const std::string& resumeFrom) {
        auto j = std::make_shared<Job>();
        j->id = "job_" + nowStamp() + "_" + std::to_string(seq.fetch_add(1) + 1);
        j->type = type;
        j->title = jobTitle(type, params.get());
        // önce dosya yolları + akış dosyası açılır ki adoptLines zinciri
        // HEM belleğe HEM dosyaya yazabilsin (export/restart birleşik kalsın)
        j->params = params->clone();
        j->fileJsonl = jobsDir() + "/" + j->id + ".jsonl";
        j->fileSeen = jobsDir() + "/" + j->id + ".seen";
        j->fileState = jobsDir() + "/" + j->id + ".state";
        j->fileMeta = jobsDir() + "/" + j->id + ".meta.json";   // kalıcılık (v1.2.0)
        j->fh = fopen(j->fileJsonl.c_str(), "ab");   // ekleme modu
        j->t0 = jt::nowSec();
        if (!resumeFrom.empty()) {
            auto src = get(resumeFrom);
            if (!src) {
                if (j->fh) { fclose(j->fh); j->fh = nullptr; }
                auto e = jt::Json::mkObj();
                e->set("ok", false);
                e->set("error", "kaynak iş bulunamadı: " + resumeFrom);
                return e;
            }
            j->resumeFrom = resumeFrom;
            j->resumeJsonl = src->fileJsonl;
            j->resumeState = src->fileState;
            j->resumeSeen = src->fileSeen;
            j->adoptLines(src->fileJsonl);   // önceki satırlar UI'da + DOSYADA birleşik
            if (type == "download" && !src->outFile.empty())
                params->set("_resume_out_file", src->outFile);
            j->title = j->title + " (devam: " + resumeFrom.substr(0, 18) + "…)";
        }
        {
            std::lock_guard<std::mutex> g(m);
            jobs[j->id] = j;
        }
        auto jp = j;   // denetçi ve işçiler paylaşımlı sahiplik taşır
        try {
            if (type == "search") startSearchJob(jp);
            else if (type == "godmod_scan") startGodmodScanJob(jp);
            else if (type == "godmod_discover") startGodmodDiscoverJob(jp);
            else if (type == "tag_scan") startTagScanJob(jp);
            else if (type == "comments") startCommentsJob(jp);
            else if (type == "channel") startChannelJob(jp);
            else if (type == "download") startDownloadJob(jp);
            else if (type == "benchmark") startBenchmarkJob(jp);
            else {
                fclose(j->fh); j->fh = nullptr;
                {
                    std::lock_guard<std::mutex> g(m);
                    jobs.erase(j->id);
                }
                auto e = jt::Json::mkObj();
                e->set("ok", false);
                e->set("error", "bilinmeyen iş türü: " + type);
                return e;
            }
        } catch (std::exception& e) {
            {
                std::lock_guard<std::mutex> g(j->m);
                j->error = e.what();
                j->setState(JobState::Error);
            }
            auto r = jt::Json::mkObj();
            r->set("ok", false);
            r->set("error", e.what());
            return r;
        }
        // denetçi: işçileri katılar, son durumu belirler
        // v1.2.2: SON DURUM + süre + durum metni ÖNCE belirlenir, SONRA meta
        // diske yazılır (v1.2.1'de sıra tersiydi: meta "running" olarak
        // kalıcılaşıyordu → yeniden başlatmada bittiği iş "durduruldu"
        // görünüyor + süre sayaçları eski kalıyordu — kullanıcı raporu)
        std::thread([jp] {
            for (auto& t : jp->threads)
                if (t.joinable()) t.join();
            jp->stopReq = true;
            jp->pauseReq = false;
            jp->flush();
            {
                std::lock_guard<std::mutex> g(jp->m);
                if (jp->fh) { fclose(jp->fh); jp->fh = nullptr; }
            }
            jp->saveSeen();
            // --- son durumu kesinleştir (meta YAZILMADAN ÖNCE) ---
            bool hasErr;
            { std::lock_guard<std::mutex> g(jp->m); hasErr = !jp->error.empty(); }
            if (hasErr) jp->setState(JobState::Error);
            else if (jp->userStop.load()) {
                jp->setState(JobState::Stopped);
                std::lock_guard<std::mutex> g(jp->m);
                jp->statusText = "kullanıcı durdurdu — kaldığı yerden devam alınabilir";
            } else {
                jp->setState(JobState::Done);
                std::lock_guard<std::mutex> g(jp->m);
                if (jp->type == "download") {
                    // indirme işinin kendi metni zaten anlamlı ("tamamlandı: dosya") — ezme
                    if (jp->statusText.empty()) jp->statusText = "tamamlandı";
                } else {
                    jp->statusText = "tamamlandı (" + std::to_string(jp->total) + " sonuç)";
                }
                if (!jp->finalNote.empty()) jp->statusText += " — " + jp->finalNote;
            }
            // süreyi dondur (v1.2.2): bitmiş işin süresi listelerde büyümesin
            {
                std::lock_guard<std::mutex> g(jp->m);
                if (jp->t0 > 0)
                    jp->endElapsed = (jp->pauseStart > 0 ? jp->pauseStart : jt::nowSec()) - jp->t0;
            }
            jp->saveMeta();   // artık DOĞRU son durumla yazılır
            jp->log("iş bitti: " + std::string(jp->stateName()));
        }).detach();
        auto r = jt::Json::mkObj();
        r->set("ok", true);
        r->set("id", j->id);
        r->set("title", j->title);
        return r;
    }

    jt::JsonPtr control(const std::string& id, const std::string& action) {
        auto j = get(id);
        if (!j) {
            auto e = jt::Json::mkObj();
            e->set("ok", false);
            e->set("error", "iş bulunamadı");
            return e;
        }
        if (action == "pause") {
            if ((JobState)j->state.load() == JobState::Running) {
                j->pauseReq = true;
                j->pauseStart = jt::nowSec();
                j->setState(JobState::Paused);
                j->log("duraklatıldı");
            }
        } else if (action == "resume") {
            if ((JobState)j->state.load() == JobState::Paused) {
                if (j->pauseStart > 0) {
                    j->t0 += jt::nowSec() - j->pauseStart;   // duraklatma süresini sayma
                    j->pauseStart = 0;
                }
                j->pauseReq = false;
                j->setState(JobState::Running);
                j->log("devam ediliyor");
            }
        } else if (action == "stop") {
            j->pauseReq = false;
            j->stopReq = true;
            j->userStop = true;
            j->log("durduruluyor…");
        } else if (action == "delete") {
            if ((JobState)j->state.load() == JobState::Running ||
                (JobState)j->state.load() == JobState::Paused) {
                j->stopReq = true;
                j->userStop = true;
                j->pauseReq = false;
                // işçiler çıkana kadar bekle (en çok 30 sn)
                for (int i = 0; i < 300; i++) {
                    JobState st = (JobState)j->state.load();
                    if (st == JobState::Done || st == JobState::Stopped || st == JobState::Error) break;
                    jt::sleepSec(0.1);
                }
            }
            std::lock_guard<std::mutex> g(m);
            jobs.erase(id);
            j->log("silindi");
            // kalıcılık: disk dosyalarını da sil — yoksa yeniden başlatmada geri gelir
            if (!j->fileJsonl.empty()) remove(j->fileJsonl.c_str());
            if (!j->fileSeen.empty()) remove(j->fileSeen.c_str());
            if (!j->fileState.empty()) remove(j->fileState.c_str());
            if (!j->fileMeta.empty()) remove(j->fileMeta.c_str());
            std::string tmp = j->fileSeen + ".tmp";
            remove(tmp.c_str());
        } else {
            auto e = jt::Json::mkObj();
            e->set("ok", false);
            e->set("error", "bilinmeyen eylem: " + action);
            return e;
        }
        auto r = jt::Json::mkObj();
        r->set("ok", true);
        return r;
    }

    // ---------------------------------------------- kalıcılık: açılışta geri yükleme
    // panel_jobs/*.jsonl tara → her işi listeye geri yükle. Durum ve sayaçlar
    // <id>.meta.json'dan gelir; meta yoksa tür satırdan Koklanır (v1.2.0).
    // Satırlar belleğe ALINMAZ — ilk görüntülemede (lazyLoadLines) doldurulur.
    // v1.2.2: .jsonl SATIR SAYISI akışarak sayılır → "sonuç" sütunu meta
    // bayat olsa bile GERÇEKTİR (v1.2.1'de eski/bozuk metalar 0 gösteriyordu).
    static long long countFileLines(const std::string& path) {
        FILE* f = fopen(path.c_str(), "rb");
        if (!f) return 0;
        long long n = 0;
        char buf[65536];
        size_t r;
        while ((r = fread(buf, 1, sizeof buf, f)) > 0)
            for (size_t i = 0; i < r; i++) if (buf[i] == '\n') n++;
        fclose(f);
        return n;
    }
    int restoreAll() {
        auto files = listDirFiles(jobsDir(), ".jsonl");
        std::sort(files.begin(), files.end());   // kronolojik (zaman damgalı adlar)
        int n = 0;
        for (auto& f : files) {
            if (f.size() < 6 || f.compare(0, 4, "job_", 0, 4) != 0) continue;
            std::string id = f.substr(0, f.size() - 6);   // ".jsonl" düş
            if (get(id)) continue;                          // zaten canlı
            auto j = std::make_shared<Job>();
            j->id = id;
            j->restored = true;
            j->linesLoaded = false;   // satırlar İLK GÖRÜNTÜLEMEDE diskten yüklenir
            j->fileJsonl = jobsDir() + "/" + f;
            j->fileSeen = jobsDir() + "/" + id + ".seen";
            j->fileState = jobsDir() + "/" + id + ".state";
            j->fileMeta = jobsDir() + "/" + id + ".meta.json";
            j->fh = nullptr;              // yazma yok — salt okunur geçmiş
            // 1) meta yan dosyası: tür/başlık/durum/sayaçlar/parametreler
            bool haveMeta = false;
            try {
                auto meta = jt::Json::parse(jt::readFile(j->fileMeta));
                j->type = jt::S(meta->get("type"));
                j->title = jt::S(meta->get("title"), j->id);
                std::string stName = jt::S(meta->get("state"), "stopped");
                if (stName == "done") j->setState(JobState::Done);
                else if (stName == "error") j->setState(JobState::Error);
                else j->setState(JobState::Stopped);   // running/paused → kaldığı yerden devam alınabilir
                if (meta->get("params") && meta->get("params")->isObj())
                    j->params = meta->get("params")->clone();
                if (meta->get("counters") && meta->get("counters")->isObj()) {
                    const jt::Json* c = meta->get("counters");
                    j->total = c->get("total") ? c->get("total")->asInt() : 0;
                    j->toplevel = c->get("toplevel") ? c->get("toplevel")->asInt() : 0;
                    j->replies = c->get("replies") ? c->get("replies")->asInt() : 0;
                    j->maxTarget = c->get("target") ? c->get("target")->asInt() : 0;
                }
                if (meta->get("elapsed")) j->storedElapsed = meta->get("elapsed")->asDbl();
                if (meta->get("status_text")) j->statusText = meta->get("status_text")->asStr();
                if (meta->get("error")) j->error = meta->get("error")->asStr();
                // v1.2.2: indirme işinin baytları + çıktı dosyası da geri gelir
                if (j->type == "download") {
                    if (meta->get("bytes_done")) j->bytesDone = meta->get("bytes_done")->asInt();
                    if (meta->get("bytes_total")) j->bytesTotal = meta->get("bytes_total")->asInt();
                    if (meta->get("out_file")) j->outName = meta->get("out_file")->asStr();
                    if (meta->get("out_path")) j->outFile = meta->get("out_path")->asStr();
                    // eski meta'da tam yol yoksa sunum adından türet
                    if (j->outFile.empty() && !j->outName.empty() && j->outName.find('/') == std::string::npos)
                        j->outFile = jobsDir() + "/" + j->id + "_" + j->outName;
                }
                if (j->statusText.empty())
                    j->statusText = "yeniden başlatmadan geri yüklendi — kaldığı yerden devam alınabilir";
                haveMeta = !j->type.empty();
            } catch (...) {}
            // 2) meta yoksa: ilk satırdan tür kokla
            if (!haveMeta) {
                try {
                    std::string data = jt::readFile(j->fileJsonl);
                    size_t nl = data.find('\n');
                    std::string first = jt::trim(nl == std::string::npos ? data : data.substr(0, nl));
                    auto line = jt::Json::parse(first);
                    if (line->get("kind")) {
                        j->type = "search";
                        std::string q = jt::S(line->get("query"));
                        j->title = "Arama: " + (q.empty() ? "?" : q);
                        auto pr = jt::Json::mkObj();
                        if (!q.empty()) pr->set("queries", jt::Json::mkStr(q));
                        j->params = std::move(pr);
                    } else if (line->get("author_channel_id") || line->get("text")) {
                        j->type = "comments";
                        std::string v = jt::S(line->get("video"));
                        j->title = "Yorumlar: " + (v.empty() ? "?" : v);
                        auto pr = jt::Json::mkObj();
                        if (!v.empty()) pr->set("videos", jt::Json::mkStr(v));
                        j->params = std::move(pr);
                    } else if (line->get("video_id")) {
                        j->type = "channel";
                        j->title = "Kanal (geçmiş)";
                        j->params = jt::Json::mkObj();
                    } else {
                        continue;   // tanınmayan — atla
                    }
                    j->setState(JobState::Stopped);
                    j->statusText = "yeniden başlatmadan geri yüklendi (meta yok — tür koklandı)";
                } catch (...) { continue; }
            }
            if (j->type.empty()) continue;
            // v1.2.2: .jsonl satır sayısını akışarak say — "sonuç" sütunu her
            // koşulda gerçek olsun (meta bayat/eksikse bile). Satırlar yine
            // tembel yüklenir (bellek aynı); burada yalnız SAYI okunur.
            j->diskLines = countFileLines(j->fileJsonl);
            if (j->total < j->diskLines) j->total = j->diskLines;
            // duraklatılmış eski metalar: süre yoksa meta dosya boyutuyla değil 0 kalır
            {
                std::lock_guard<std::mutex> g(m);
                jobs[id] = j;
            }
            n++;
        }
        // sıra sayacı geri alınan işlerle çakışmasın
        long mx = 0;
        {
            std::lock_guard<std::mutex> g(m);
            for (auto& [id, j] : jobs) {
                size_t us = id.rfind('_');
                if (us != std::string::npos && us + 1 < id.size()) {
                    long v = atol(id.substr(us + 1).c_str());
                    if (v > mx) mx = v;
                }
            }
        }
        seq.store(mx);
        return n;
    }
};

// ----------------------------------------------------------- CSV dönüştürücü
// job satırlarından tipine göre CSV / JSON / TXT üretir
static std::string jobExport(std::shared_ptr<Job> j, const std::string& kind) {
    j->lazyLoadLines();   // geri yüklenen işlerde satırlar diskten ilk şimdi geliyor
    std::vector<jt::JsonPtr> rows;
    {
        std::lock_guard<std::mutex> g(j->m);
        for (auto& l : j->lines) {
            try { rows.push_back(jt::Json::parse(l)); } catch (...) {}
        }
    }
    if (kind == "json") {
        auto arr = jt::Json::mkArr();
        for (auto& r : rows) arr->push(r ? r->clone() : jt::Json::mkNull());
        return jt::Json::dumpsPretty(*arr, 1);
    }
    if (kind == "txt") {
        std::string out;
        if (j->type == "comments") {
            for (auto& r : rows) {
                std::string who = r->get("author") ? r->get("author")->asStrDef("?") : "?";
                std::string txt = r->get("text") ? r->get("text")->asStr() : "";
                std::string likes = r->get("likes") ? r->get("likes")->asStrDef("0") : "0";
                out += "[" + likes + "] " + who + ": " + txt + "\n";
            }
        } else if (j->type == "benchmark") {
            out += "MOD\tSANIYE\tSONUC\tHIZ(sn)\tISTEK\tORT-GECIKME\tHATA\tNOT\n";
            for (auto& r : rows) {
                out += jt::S(r->get("mode")) + " " + jt::S(r->get("name")) + "\t" +
                       jt::S(r->get("seconds")) + "\t" + jt::S(r->get("results")) + "\t" +
                       jt::S(r->get("per_sec")) + "\t" + jt::S(r->get("requests")) + "\t" +
                       jt::S(r->get("avg_latency")) + "\t" + jt::S(r->get("errors")) + "\t" +
                       jt::S(r->get("note")) + "\n";
            }
        } else {
            long i = 0;
            for (auto& r : rows) {
                i++;
                out += std::to_string(i) + ". [" + jt::S(r->get("kind")) + "/" + jt::S(r->get("video_id")) +
                       "] " + jt::S(r->get("title")) + "\n";
            }
        }
        return out;
    }
    // CSV
    std::vector<std::string> fields;
    if (j->type == "comments")
        fields = {"id", "text", "published", "author", "author_channel_id", "likes",
                  "replies", "verified", "is_creator", "video", "parent"};
    else if (j->type == "search")
        fields = {"kind", "id", "title", "author", "views", "views_n", "published",
                  "length", "length_s", "live", "query", "window", "url"};
    else if (j->type == "benchmark")
        fields = {"mode", "name", "ok", "seconds", "results", "per_sec", "requests",
                  "avg_latency", "errors", "http403", "threads", "pace", "note"};
    else   // channel
        fields = {"video_id", "title", "length", "length_s", "source"};
    std::string out;
    for (size_t i = 0; i < fields.size(); i++) { if (i) out += ','; out += fields[i]; }
    out += "\r\n";
    for (auto& r : rows) {
        for (size_t i = 0; i < fields.size(); i++) {
            if (i) out += ',';
            const jt::Json* v = r->get(fields[i]);
            std::string cell;
            if (v) {
                if (v->isStr()) cell = v->s;
                else if (v->isBool()) cell = v->b ? "1" : "";
                else if (v->isNum()) cell = std::to_string(v->asInt());
            }
            out += jt::csvField(cell);
        }
        out += "\r\n";
    }
    return out;
}

// ------------------------------------------------------------- ayarlar
struct Settings {
    std::mutex m;
    std::string proxy;
    std::string uaMode = "parity";
    std::string uaText;
    std::string lang = "tr";
    std::string gl = "TR";
    std::string aiTools;              // v1.2.2: AI_TOOLS tam yolu (mod_6 VPN) — hatırlanır
    std::string vpnProvider = "auto"; // v1.2.2: mod_6 VPN kaynağı tercihi
    // v1.8.0 🤖 AI ANALİZ (OpenAI-uyumlu uç — Z.ai GLM / OpenAI…; v1.8.1: Ollama KALDIRILDI)
    std::string aiUrl;
    std::string aiKey;
    std::string aiModel;
    std::string path() const { return jobsDir() + "/panel_settings.json"; }
    void load() {
        try {
            auto j = jt::Json::parse(jt::readFile(path()));
            std::lock_guard<std::mutex> g(m);
            proxy = jt::S(j->get("proxy"));
            uaMode = jt::S(j->get("ua_mode"), "parity");
            uaText = jt::S(j->get("ua_text"));
            lang = jt::S(j->get("lang"), "tr");
            gl = jt::S(j->get("gl"), "TR");
            aiTools = jt::S(j->get("ai_tools"));
            vpnProvider = jt::S(j->get("vpn_provider"), "auto");
            aiUrl = jt::S(j->get("ai_url"));
            aiKey = jt::S(j->get("ai_key"));
            aiModel = jt::S(j->get("ai_model"));
        } catch (...) {}
    }
    void save() {
        auto j = jt::Json::mkObj();
        std::lock_guard<std::mutex> g(m);
        j->set("proxy", proxy);
        j->set("ua_mode", uaMode);
        j->set("ua_text", uaText);
        j->set("lang", lang);
        j->set("gl", gl);
        j->set("ai_tools", aiTools);
        j->set("vpn_provider", vpnProvider);
        j->set("ai_url", aiUrl);
        j->set("ai_key", aiKey);
        j->set("ai_model", aiModel);
        jt::writeFile(path(), j->dumps());
    }
    jt::JsonPtr json() {
        std::lock_guard<std::mutex> g(m);
        auto j = jt::Json::mkObj();
        j->set("proxy", proxy);
        j->set("ua_mode", uaMode);
        j->set("ua_text", uaText);
        j->set("lang", lang);
        j->set("gl", gl);
        j->set("ai_tools", aiTools);
        j->set("vpn_provider", vpnProvider);
        // v1.8.0: anahtar ASLA tam olarak istemciye verilmez — yalnız maske
        j->set("ai_url", aiUrl);
        j->set("ai_model", aiModel);
        j->set("ai_key_masked", aiKey.empty() ? "" :
            (aiKey.size() <= 4 ? "•••" : "•••" + aiKey.substr(aiKey.size() - 4)));
        j->set("ai_key_set", !aiKey.empty());
        return j;
    }
};
static Settings g_settings;
static JobManager g_mgr;

// v1.2.2: VpnGuard bir AI_TOOLS yolu buldu → ayarlara YAZ (bir daha sorulmasın)
namespace ytp {
void saveAiToolsPath(const std::string& path) {
    if (path.empty()) return;
    {
        std::lock_guard<std::mutex> g(g_settings.m);
        if (g_settings.aiTools == path) return;
        g_settings.aiTools = path;
    }
    g_settings.save();
}
}  // namespace ytp

// iş başlatma parametrelerine genel ayarları işe (boşsa) uygula
static void applyDefaults(jt::Json* p) {
    std::string proxy, uaMode, uaText, lang, gl, aiTools, vpnProvider;
    { std::lock_guard<std::mutex> g(g_settings.m);
      proxy = g_settings.proxy; uaMode = g_settings.uaMode;
      uaText = g_settings.uaText; lang = g_settings.lang; gl = g_settings.gl;
      aiTools = g_settings.aiTools; vpnProvider = g_settings.vpnProvider; }
    if (p) {
        if (jt::S(p->get("proxy")).empty() && !proxy.empty()) p->set("proxy", proxy);
        if (jt::S(p->get("ua_mode")).empty()) p->set("ua_mode", uaMode);
        if (jt::S(p->get("ua_text")).empty() && !uaText.empty()) p->set("ua_text", uaText);
        if (jt::S(p->get("lang")).empty()) p->set("lang", lang);
        if (jt::S(p->get("gl")).empty()) p->set("gl", gl);
        // v1.2.2: benchmark VPN parametreleri — bir kez girilen yol HATIRLANIR
        if (jt::S(p->get("ai_tools")).empty() && !aiTools.empty()) p->set("ai_tools", aiTools);
        if (jt::S(p->get("vpn_provider")).empty()) p->set("vpn_provider", vpnProvider);
        // kullanıcı bu koşuda yol/proveder verdiyse ayarlara da işle
        std::string hint = jt::S(p->get("ai_tools"));
        if (!hint.empty() && hint != aiTools) {
            { std::lock_guard<std::mutex> g(g_settings.m); g_settings.aiTools = hint; }
            g_settings.save();
        }
        std::string vp = jt::S(p->get("vpn_provider"));
        if (!vp.empty() && vp != vpnProvider && vp != "auto") {
            { std::lock_guard<std::mutex> g(g_settings.m); g_settings.vpnProvider = vp; }
            g_settings.save();
        }
    }
}

// ------------------------------------------------------------- API işleme
static void apiRespond(int s, jt::JsonPtr j) {
    httpRespond(s, 200, "OK", "application/json; charset=utf-8", j->dumps());
}

static void handleApi(int s, const HttpRequest& req) {
    // ---- GET uçları ----
    if (req.path == "/api/hello") {
        auto j = jt::Json::mkObj();
        j->set("ok", true);
        j->set("name", PANEL_NAME);
        j->set("version", PANEL_VERSION);
        j->set("settings", g_settings.json());
        j->set("jobs_dir", jobsDir());
        apiRespond(s, std::move(j));
        return;
    }
    if (req.path == "/api/settings") {
        if (req.method == "POST") {
            auto p = jt::Json::parse(req.body);
            {
                std::lock_guard<std::mutex> g(g_settings.m);
                if (p->get("proxy")) g_settings.proxy = p->get("proxy")->asStr();
                if (p->get("ua_mode")) g_settings.uaMode = p->get("ua_mode")->asStr();
                if (p->get("ua_text")) g_settings.uaText = p->get("ua_text")->asStr();
                if (p->get("lang")) g_settings.lang = p->get("lang")->asStr();
                if (p->get("gl")) g_settings.gl = p->get("gl")->asStr();
                if (p->get("ai_tools")) g_settings.aiTools = p->get("ai_tools")->asStr();
                if (p->get("vpn_provider")) g_settings.vpnProvider = p->get("vpn_provider")->asStr();
                // v1.8.0 AI ANALİZ ayarları — anahtar: boş=bırak, "__clear__"=sil
                if (p->get("ai_url")) g_settings.aiUrl = p->get("ai_url")->asStr();
                if (p->get("ai_model")) g_settings.aiModel = p->get("ai_model")->asStr();
                if (p->get("ai_key")) {
                    std::string k = p->get("ai_key")->asStr();
                    if (k == "__clear__") g_settings.aiKey.clear();
                    else if (!k.empty()) g_settings.aiKey = k;
                }
            }
            // DÜZELTME (kilitlenme): save() kendi g_settings.m kilidini alır —
            // kilidi TUTARKEN çağrılırsa özyinelemeli olmayan mutex İKİZİ
            // kilitlenir; bu uç artık sonsuza dek kilit tutar ve hello dahil
            // HER istek (g_settings.m bekleyenler) asla dönmez. save() kilitten
            // SONRA, ayrı çağrılmalı.
            g_settings.save();
        }
        auto j = jt::Json::mkObj();
        j->set("ok", true);
        j->set("settings", g_settings.json());
        apiRespond(s, std::move(j));
        return;
    }
    if (req.path == "/api/job/list") {
        auto j = jt::Json::mkObj();
        j->set("ok", true);
        auto arr = jt::Json::mkArr();
        for (auto& job : g_mgr.all()) arr->push(job->metaJson());
        j->set("jobs", std::move(arr));
        apiRespond(s, std::move(j));
        return;
    }
    if (req.path == "/api/job/status") {
        std::string id = qParam(req.query, "id");
        long long since = qParamL(req.query, "since", 0);
        long long limit = std::min(5000LL, std::max(1LL, qParamL(req.query, "limit", 500)));
        auto job = g_mgr.get(id);
        if (!job) {
            auto e = jt::Json::mkObj();
            e->set("ok", false);
            e->set("error", "iş bulunamadı");
            apiRespond(s, std::move(e));
            return;
        }
        auto j = jt::Json::mkObj();
        j->set("ok", true);
        j->set("meta", job->metaJson());
        std::string lines;
        auto tail = job->linesSince((size_t)since, (size_t)limit, &lines);
        tail->set("since", since);
        j->set("tail", std::move(tail));
        j->set("lines", lines);   // ham JSONL — istemci satır satır çözümler
        {
            std::lock_guard<std::mutex> g(job->logM);
            auto lg = jt::Json::mkArr();
            for (auto& l : job->logLines) lg->push(jt::Json::mkStr(l));
            j->set("log", std::move(lg));
        }
        apiRespond(s, std::move(j));
        return;
    }
    if (req.path == "/api/job/file") {
        std::string id = qParam(req.query, "id");
        std::string kind = qParam(req.query, "kind", "jsonl");
        auto job = g_mgr.get(id);
        if (!job) {
            httpRespond(s, 404, "Not Found", "text/plain; charset=utf-8", "is bulunamadi");
            return;
        }
        std::string fname = id;
        if (kind == "jsonl") {
            std::string data;
            try { data = jt::readFile(job->fileJsonl); } catch (...) {}
            httpRespond(s, 200, "OK", "application/x-ndjson; charset=utf-8", data,
                        (fname + ".jsonl").c_str());
        } else if (kind == "state") {
            std::string data;
            try { data = jt::readFile(job->fileState); } catch (...) {}
            httpRespond(s, 200, "OK", "application/json; charset=utf-8", data,
                        (fname + ".state.json").c_str());
        } else if (kind == "csv" || kind == "json" || kind == "txt") {
            httpRespond(s, 200, "OK",
                        kind == "csv" ? "text/csv; charset=utf-8" : "text/plain; charset=utf-8",
                        jobExport(job, kind), (fname + "." + kind).c_str());
        } else if (kind == "out") {
            if (job->outFile.empty()) {
                httpRespond(s, 404, "Not Found", "text/plain; charset=utf-8", "dosya yok");
                return;
            }
            std::string data;
            try { data = jt::readFile(job->outFile); } catch (...) {}
            const char* ct = "application/octet-stream";
            if (jt::contains(job->outName, ".mp4")) ct = "video/mp4";
            else if (jt::contains(job->outName, ".webm")) ct = "video/webm";
            else if (jt::contains(job->outName, ".mkv")) ct = "video/x-matroska";
            else if (jt::contains(job->outName, ".m4a")) ct = "audio/mp4";
            else if (jt::contains(job->outName, ".mp3")) ct = "audio/mpeg";
            httpRespond(s, 200, "OK", ct, data, job->outName.c_str());
        } else {
            httpRespond(s, 400, "Bad Request", "text/plain; charset=utf-8", "bilinmeyen kind");
        }
        return;
    }

    // ---- benchmark geçmişi ----
    if (req.path == "/api/bench/list") {
        apiRespond(s, benchList());
        return;
    }

    // ====================================================================
    // v1.5.0 GODMOD — OYNATICI UÇLARI (GET; <video>/<audio> src olarak kullanır)
    // ====================================================================

    // ---- CANLI AKIŞ PROXY'Sİ: tarayıcı Range → googlevideo ≤384 KB parçalar ----
    if (req.path == "/api/video/stream") {
        std::string vid = extractVideoId(qParam(req.query, "vid"));
        std::string sid = qParam(req.query, "sid");
        if (vid.empty() || sid.empty()) {
            httpRespond(s, 400, "Bad Request", "text/plain; charset=utf-8", "vid ve sid gerek");
            return;
        }
        std::string proxy;
        { std::lock_guard<std::mutex> g(g_settings.m); proxy = g_settings.proxy; }
        long long start = 0, end = -1;
        bool hasRange = false;
        auto rh = req.headers.find("range");
        if (rh != req.headers.end()) hasRange = parseRangeHeader(rh->second, start, end);
        // mime + toplam boyut (kayıt defterinden; yoksa 1-bayt sondaj streamRange içinde)
        auto info = streamInfo(vid, sid, proxy);
        if (!(info->get("ok") && info->get("ok")->truthy())) {
            httpRespond(s, 404, "Not Found", "text/plain; charset=utf-8",
                        info->get("error") ? info->get("error")->asStr() : "biçim bulunamadı");
            return;
        }
        std::string mime = info->get("mime") ? info->get("mime")->asStr() : "video/mp4";
        long long total = info->get("total") ? info->get("total")->asInt() : 0;
        if (total > 0 && end < 0) end = total - 1;
        if (total > 0 && end >= total) end = total - 1;
        std::vector<std::pair<std::string, std::string>> hs;
        hs.push_back({"Content-Type", mime});
        hs.push_back({"Accept-Ranges", "bytes"});
        if (hasRange) {
            long long serveEnd = end >= 0 ? end : (total > 0 ? total - 1 : -1);
            if (start > 0 || serveEnd >= 0) {
                hs.push_back({"Content-Range", "bytes " + std::to_string(start) + "-" +
                               std::to_string(serveEnd) + "/" +
                               (total > 0 ? std::to_string(total) : "*")});
                if (serveEnd >= start)
                    hs.push_back({"Content-Length", std::to_string(serveEnd - start + 1)});
                httpStreamHead(s, 206, "Partial Content", hs);
            } else {
                httpStreamHead(s, 206, "Partial Content", hs);
            }
        } else {
            if (total > 0) hs.push_back({"Content-Length", std::to_string(total)});
            httpStreamHead(s, 200, "OK", hs);
        }
        long rc = streamRange(vid, sid, start, end, [s](const char* d, size_t n) {
            return sockSendAll(s, d, n);
        }, proxy);
        if (rc != 206 && rc != 200) {
            std::printf("[stream] vid=%s sid=%s start=%lld end=%lld → rc=%ld\n",
                        vid.c_str(), sid.c_str(), start, end, rc);
            std::fflush(stdout);
        }
        (void)rc;   // -3 = istemci kapandı (video elemanı durdurdu) — normal
        return;
    }

    // ---- YEREL DOSYA (gcache önbelleği ya da bitmiş indirme) + Range ----
    // Büyüyen önbellek: istenen bayt henüz inmediyse ÇALIŞAN iş bitene dek bekle
    // (izledikçe indir: oynatıcı ağdan bekliyormuş gibi durur, dosya dolunca akar)
    if (req.path == "/api/video/file") {
        std::string vid = extractVideoId(qParam(req.query, "vid"));
        std::string sid = qParam(req.query, "sid");
        // sid temizliği: dosya adına girer — yalnız alfanümerik
        {
            std::string cl;
            for (char c : sid) if (isalnum((unsigned char)c)) cl += c;
            sid = cl;
        }
        std::string jobId = qParam(req.query, "job");
        bool wantDownload = qParam(req.query, "download") == "1";
        std::string path;
        long long total = 0;
        std::shared_ptr<Job> srcJob;
        if (!jobId.empty()) {
            srcJob = g_mgr.get(jobId);
            if (!srcJob || srcJob->outFile.empty()) {
                httpRespond(s, 404, "Not Found", "text/plain; charset=utf-8", "iş/dosya bulunamadı");
                return;
            }
            path = srcJob->outFile;
            std::lock_guard<std::mutex> g(srcJob->m);
            total = srcJob->bytesTotal;
        } else if (!vid.empty() && !sid.empty()) {
            // gcache/<vid>_<sid>.<ext> dosyasını bul
            std::string prefix = vid + "_" + sid + ".";
            for (auto& f : listDirFiles(gcacheDir(), "")) {
                if (jt::startsWith(f, prefix)) { path = gcacheDir() + "/" + f; break; }
            }
            // dosya yoksa / küçükse: bu vid+sid için ÇALIŞAN önbellek işi var mı?
            auto liveJob = [&]() -> std::shared_ptr<Job> {
                for (auto& j : g_mgr.all()) {
                    if (j->type != "download" || (JobState)j->state.load() != JobState::Running) continue;
                    auto* pr = j->params.get();
                    if (!pr) continue;
                    if (extractVideoId(PS(pr, "video")) != vid) continue;
                    if (!PB(pr, "cache", false)) continue;
                    if (PS(pr, "sid") != sid) continue;
                    return j;
                }
                return nullptr;
            };
            // v1.5.2: aynı videonun BAŞKA sid'li cache işi bu sid'i yazıyor olabilir
            // (SPLIT mod: ses, video-sid'li iş tarafından iner) → 404 yerine bekle.
            // Kullanıcı hatası: "izledikçe indirde bazen ses gelmiyor" — ses isteği
            // iş daha planlanmadıysa anında 404 alıyordu ve audio elemanı ölüyordu.
            auto anyVidCacheJob = [&]() -> bool {
                for (auto& j : g_mgr.all()) {
                    if (j->type != "download" || (JobState)j->state.load() != JobState::Running) continue;
                    auto* pr = j->params.get();
                    if (!pr) continue;
                    if (extractVideoId(PS(pr, "video")) != vid) continue;
                    if (!PB(pr, "cache", false)) continue;
                    return true;
                }
                return false;
            };
            double deadline = jt::nowSec() + 240;   // en çok 4 dk bekle (indirme hızına bağlı)
            while (jt::nowSec() < deadline) {
                std::string curPath = path;
                long long sz = 0;
                if (!curPath.empty()) {
                    struct stat stv;
                    if (stat(curPath.c_str(), &stv) == 0) sz = stv.st_size;
                }
                if (sz > 65536) break;   // dosya oynatmaya yetecek kadar doldu
                auto jb = liveJob();
                if (!jb) {
                    // v1.5.2: birebir sid işi yok — SPLIT modda bu vid'in
                    // başka sid'li cache işi sesi yazıyor olabilir → 404 yerine
                    // bekle (kullanıcı: "izledikçe indirde bazen ses gelmiyor")
                    if (!anyVidCacheJob()) {   // gerçekten hiç iş yok — dosya yok
                        if (!curPath.empty()) {
                            struct stat stv;
                            if (stat(curPath.c_str(), &stv) == 0 && stv.st_size > 0) break;
                        }
                        httpRespond(s, 404, "Not Found", "text/plain; charset=utf-8",
                                    "önbellek dosyası yok — izledikçe indir modunu başlat");
                        return;
                    }
                } else {
                    // işin yazacağı dosya adıyla eşleş (split: ses önce iner)
                    {
                        std::lock_guard<std::mutex> g(jb->m);
                        if (jb->bytesTotal > 0) total = jb->bytesTotal;
                    }
                }
                jt::sleepSec(0.25);
                if (path.empty()) {
                    for (auto& f : listDirFiles(gcacheDir(), "")) {
                        if (jt::startsWith(f, prefix)) { path = gcacheDir() + "/" + f; break; }
                    }
                }
            }
            if (path.empty()) {
                httpRespond(s, 404, "Not Found", "text/plain; charset=utf-8", "önbellek dosyası bulunamadı");
                return;
            }
            auto jb = liveJob();
            if (jb) { std::lock_guard<std::mutex> g(jb->m); if (jb->bytesTotal > 0) total = jb->bytesTotal; }
        } else {
            httpRespond(s, 400, "Bad Request", "text/plain; charset=utf-8", "vid+sid ya da job gerek");
            return;
        }
        // toplam boyut: iş biliyorsa o; yoksa dosyanın kendisi (bitmiş indirme)
        struct stat stv;
        if (stat(path.c_str(), &stv) != 0) {
            httpRespond(s, 404, "Not Found", "text/plain; charset=utf-8", "dosya yok");
            return;
        }
        long long fsize = stv.st_size;
        if (total <= 0 || (!srcJob && fsize > total)) total = fsize;
        const char* mime = "video/mp4";
        if (jt::contains(path, ".webm")) mime = "video/webm";
        else if (jt::contains(path, ".mkv")) mime = "video/x-matroska";
        else if (jt::contains(path, ".m4a")) mime = "audio/mp4";
        else if (jt::contains(path, ".mp3")) mime = "audio/mpeg";
        // Range çözümle
        long long start = 0, end = -1;
        bool hasRange = false;
        auto rh = req.headers.find("range");
        if (rh != req.headers.end()) hasRange = parseRangeHeader(rh->second, start, end);
        // büyüyen dosya: start henüz yoksa iş çalışırken BEKLE (izledikçe indir)
        if (hasRange) {
            auto liveJob2 = [&]() -> std::shared_ptr<Job> {
                if (srcJob) return (JobState)srcJob->state.load() == JobState::Running ? srcJob : nullptr;
                for (auto& j : g_mgr.all()) {
                    if (j->type != "download" || (JobState)j->state.load() != JobState::Running) continue;
                    auto* pr = j->params.get();
                    if (!pr || extractVideoId(PS(pr, "video")) != vid || !PB(pr, "cache", false)) continue;
                    return j;
                }
                return nullptr;
            };
            double deadline = jt::nowSec() + 240;
            while (start >= fsize && jt::nowSec() < deadline) {
                auto jb = liveJob2();
                if (!jb) break;
                jt::sleepSec(0.25);
                if (stat(path.c_str(), &stv) == 0) fsize = stv.st_size;
                else break;
            }
        }
        long long serveEnd = hasRange ? (end < 0 ? fsize - 1 : std::min(end, fsize - 1)) : fsize - 1;
        if (serveEnd < start || start >= fsize) {
            std::string cr = "bytes */" + (total > 0 ? std::to_string(total) : std::to_string(fsize));
            httpStreamHead(s, 416, "Range Not Satisfiable", {{"Content-Range", cr}});
            return;
        }
        // dosyayı akıt
        FILE* fp = fopen(path.c_str(), "rb");
        if (!fp) { httpRespond(s, 500, "Err", "text/plain; charset=utf-8", "dosya açılamadı"); return; }
        if (start > 0) fseek(fp, (long)start, SEEK_SET);
        std::vector<std::pair<std::string, std::string>> hs;
        hs.push_back({"Content-Type", mime});
        hs.push_back({"Accept-Ranges", "bytes"});
        long long len = serveEnd - start + 1;
        if (hasRange) {
            hs.push_back({"Content-Range", "bytes " + std::to_string(start) + "-" +
                           std::to_string(serveEnd) + "/" + std::to_string(total > 0 ? total : fsize)});
            hs.push_back({"Content-Length", std::to_string(len)});
            if (wantDownload)
                hs.push_back({"Content-Disposition", "attachment; filename=\"" + vid + "_" + sid + "\""});
            httpStreamHead(s, 206, "Partial Content", hs);
        } else {
            hs.push_back({"Content-Length", std::to_string(len)});
            httpStreamHead(s, 200, "OK", hs);
        }
        {
            char buf[256 * 1024];
            long long left = len;
            while (left > 0) {
                size_t want = (size_t)std::min<long long>(sizeof buf, left);
                size_t got = fread(buf, 1, want, fp);
                if (got == 0) break;
                if (!sockSendAll(s, buf, got)) break;
                left -= (long long)got;
            }
        }
        fclose(fp);
        return;
    }

    // ---- VİDEONUN İNDİRİLMİŞ DOSYALARI (gcache + bitmiş indirmeler) ----
    if (req.path == "/api/video/files") {
        std::string vid = extractVideoId(qParam(req.query, "vid"));
        auto out = jt::Json::mkObj();
        if (vid.empty()) { out->set("ok", false); out->set("error", "vid gerek"); apiRespond(s, std::move(out)); return; }
        auto arr = jt::Json::mkArr();
        // 1) gcache dosyaları: <vid>_<sid>.<ext>  (sid: it<itag> | pq<label>)
        std::map<std::string, bool> running;
        for (auto& j : g_mgr.all()) {
            if (j->type != "download" || (JobState)j->state.load() != JobState::Running) continue;
            auto* pr = j->params.get();
            if (!pr || extractVideoId(PS(pr, "video")) != vid || !PB(pr, "cache", false)) continue;
            running[PS(pr, "sid")] = true;
        }
        for (auto& f : listDirFiles(gcacheDir(), "")) {
            if (!jt::startsWith(f, vid + "_")) continue;
            size_t dot = f.rfind('.');
            size_t usc = f.rfind('_', dot == std::string::npos ? std::string::npos : dot);
            if (dot == std::string::npos || usc == std::string::npos) continue;
            std::string sid = f.substr(usc + 1, dot - usc - 1);
            if (sid.empty()) continue;
            // sid alfanümerik olmalı (it137 | pq360p)
            bool ok = true;
            for (char c : sid) if (!isalnum((unsigned char)c)) ok = false;
            if (!ok) continue;
            struct stat stv;
            std::string p = gcacheDir() + "/" + f;
            if (stat(p.c_str(), &stv) != 0) continue;
            auto o = jt::Json::mkObj();
            o->set("name", f);
            o->set("sid", sid);
            o->set("size", (long long)stv.st_size);
            o->set("kind", "gcache");
            o->set("running", running.count(sid) > 0);
            arr->arr.push_back(std::move(o));
        }
        // 2) bitmiş indirme işleri (outFile'lı)
        for (auto& j : g_mgr.all()) {
            if (j->type != "download") continue;
            JobState st = (JobState)j->state.load();
            if (st != JobState::Done && st != JobState::Stopped) continue;
            std::string of, lbl, nm, fs;
            int fg = 0;
            { std::lock_guard<std::mutex> g(j->m); of = j->outFile; lbl = j->fmtLabel; nm = j->outName; fg = j->fmtItag; fs = j->fmtSid; }
            if (of.empty()) continue;
            auto* pr = j->params.get();
            if (!pr || extractVideoId(PS(pr, "video")) != vid) continue;
            struct stat stv;
            if (stat(of.c_str(), &stv) != 0) continue;
            auto o = jt::Json::mkObj();
            o->set("name", nm.empty() ? of : nm);
            o->set("job", j->id);
            o->set("sid", fs);
            o->set("label", lbl);
            o->set("size", (long long)stv.st_size);
            o->set("kind", "job");
            arr->arr.push_back(std::move(o));
        }
        out->set("ok", true);
        out->set("files", std::move(arr));
        apiRespond(s, std::move(out));
        return;
    }

    // ---- klip dosyası indir (ffmpeg çıktısı) ----
    if (req.path == "/api/clip/file") {
        std::string name = qParam(req.query, "name");
        if (name.find('/') != std::string::npos || name.find('\\') != std::string::npos ||
            name.find("..") != std::string::npos ||
            name.compare(0, 5, "klip_", 0, 5) != 0 ||
            name.size() < 9 || name.compare(name.size() - 4, 4, ".mp4", 0, 4) != 0) {
            httpRespond(s, 400, "Bad Request", "text/plain; charset=utf-8", "geçersiz ad");
            return;
        }
        std::string p = jobsDir() + "/clips/" + name;
        std::string data;
        try { data = jt::readFile(p); } catch (...) {}
        if (data.empty()) { httpRespond(s, 404, "Not Found", "text/plain; charset=utf-8", "klip yok"); return; }
        httpRespond(s, 200, "OK", "video/mp4", data, name.c_str());
        return;
    }
    if (req.path == "/api/bench/file") {
        std::string name = qParam(req.query, "name");
        // yol enjeksiyonuna kapalı: yalnız bench_*.json taban adı
        if (name.find('/') != std::string::npos || name.find('\\') != std::string::npos ||
            name.find("..") != std::string::npos ||
            name.compare(0, 6, "bench_", 0, 6) != 0 ||
            name.size() < 11 || name.compare(name.size() - 5, 5, ".json", 0, 5) != 0) {
            httpRespond(s, 400, "Bad Request", "text/plain; charset=utf-8", "gecersiz ad");
            return;
        }
        std::string data;
        try { data = jt::readFile(benchDir() + "/" + name); } catch (...) {}
        if (data.empty()) {
            httpRespond(s, 404, "Not Found", "text/plain; charset=utf-8", "dosya yok");
            return;
        }
        httpRespond(s, 200, "OK", "application/json; charset=utf-8", data, name.c_str());
        return;
    }

    // ---- POST uçları ----
    if (req.method != "POST") {
        httpRespond(s, 405, "Method Not Allowed", "text/plain; charset=utf-8", "POST gerek");
        return;
    }
    jt::JsonPtr p;
    try {
        p = jt::Json::parse(req.body.empty() ? "{}" : req.body);
    } catch (std::exception& e) {
        auto j = jt::Json::mkObj();
        j->set("ok", false);
        j->set("error", std::string("JSON okunamadi: ") + e.what());
        apiRespond(s, std::move(j));
        return;
    }

    if (req.path == "/api/job/start") {
        std::string type = PS(p.get(), "type");
        std::string resumeFrom = PS(p.get(), "resume_from");
        // v1.5.2 — CACHE İŞ BİRLEŞTİRME (çift yazış → bozuk dosya önlenir):
        // aynı vid+sid için ÇALIŞAN cache işi varsa YENİ iş açılmaz, aynı iş
        // döndürülür. Kullanıcı mod değiştirince (prog↔full↔kalite) panel
        // durdur+yeniden başlat yapıyordu → iki iş aynı dosyaya yazıyordu.
        if (type == "download" && PB(p.get(), "cache", false)) {
            std::string dvid = extractVideoId(PS(p.get(), "video"));
            std::string dsid = PS(p.get(), "sid");
            if (!dvid.empty() && !dsid.empty()) {
                for (auto& j : g_mgr.all()) {
                    if (j->type != "download" || (JobState)j->state.load() != JobState::Running) continue;
                    if (j->stopReq.load() || j->pauseReq.load()) continue;
                    auto* pr = j->params.get();
                    if (!pr || extractVideoId(PS(pr, "video")) != dvid) continue;
                    if (!PB(pr, "cache", false)) continue;
                    if (PS(pr, "sid") != dsid) continue;
                    j->log("panel: aynı vid+sid için yeni iş istendi — bu iş devam ediyor (çift yazış önlenir)");
                    auto o = jt::Json::mkObj();
                    o->set("ok", true);
                    o->set("id", j->id);
                    o->set("dedup", true);
                    apiRespond(s, std::move(o));
                    return;
                }
            }
        }
        applyDefaults(p.get());
        apiRespond(s, g_mgr.start(type, std::move(p), resumeFrom));
        return;
    }
    if (req.path == "/api/job/control") {
        apiRespond(s, g_mgr.control(PS(p.get(), "id"), PS(p.get(), "action")));
        return;
    }
    if (req.path == "/api/comment/replies") {
        // 💬 tıklanınca: üst yorumun _reply_token'ı ile yanıtları isteğe bağlı çek
        std::string proxy = PS(p.get(), "proxy");
        if (proxy.empty()) { std::lock_guard<std::mutex> g(g_settings.m); proxy = g_settings.proxy; }
        std::string lang = PS(p.get(), "lang");
        if (lang.empty()) { std::lock_guard<std::mutex> g(g_settings.m); lang = g_settings.lang; }
        apiRespond(s, fetchCommentReplies(PS(p.get(), "video"), PS(p.get(), "token"),
                                          PS(p.get(), "parent"), PI(p.get(), "max", 500),
                                          lang, proxy));
        return;
    }
    if (req.path == "/api/video/data") {
        std::string proxy = PS(p.get(), "proxy");
        if (proxy.empty()) { std::lock_guard<std::mutex> g(g_settings.m); proxy = g_settings.proxy; }
        apiRespond(s, videoDataFetch(PS(p.get(), "video"), proxy, PS(p.get(), "lang"), PB(p.get(), "thumb", true)));
        return;
    }
    if (req.path == "/api/video/transcript") {
        std::string proxy = PS(p.get(), "proxy");
        if (proxy.empty()) { std::lock_guard<std::mutex> g(g_settings.m); proxy = g_settings.proxy; }
        if (PB(p.get(), "list", false)) {
            apiRespond(s, transcriptList(PS(p.get(), "video"), proxy, (long)PI(p.get(), "timeout", 20)));
        } else {
            auto pr = p->clone();
            if (jt::S(pr->get("proxy")).empty() && !proxy.empty()) pr->set("proxy", proxy);
            apiRespond(s, transcriptFetch(pr.get()));
        }
        return;
    }
    if (req.path == "/api/video/likes") {
        // v1.2.2: sondaj panel içinde çalışır — proxy genel ayardan
        std::string proxy = PS(p.get(), "proxy");
        if (proxy.empty()) { std::lock_guard<std::mutex> g(g_settings.m); proxy = g_settings.proxy; }
        apiRespond(s, likesProbe(PList(p.get(), "videos"), proxy));
        return;
    }
    if (req.path == "/api/vpn/test") {
        // v1.2.2: VPN zincirini tek atımlık test et — bağlan → IP ölç → kapat
        std::string want = PS(p.get(), "provider", "auto");
        std::string hint = PS(p.get(), "ai_tools");
        if (hint.empty()) { std::lock_guard<std::mutex> g(g_settings.m); hint = g_settings.aiTools; }
        apiRespond(s, vpnTest(want, hint));
        return;
    }
    // v1.5.1 GODMOD: SUNUCU TARIŞI TTS — Edge Nöral (WS) | Google klasik
    // (tw-ob). Tarayıcı Origin engeli biter; TR ses her makinede vardır.
    if (req.path == "/api/tts") {
        std::string proxy = PS(p.get(), "proxy");
        if (proxy.empty()) { std::lock_guard<std::mutex> g(g_settings.m); proxy = g_settings.proxy; }
        std::string engine = PS(p.get(), "engine", "edge");
        std::string text = PS(p.get(), "text");
        long timeoutMs = (long)PI(p.get(), "timeout_ms", 20000);
        jt::JsonPtr r;
        if (engine == "google")
            r = googleTts(text, PS(p.get(), "lang", "tr"), proxy, timeoutMs);
        else
            r = edgeTts(text, PS(p.get(), "voice"), proxy, timeoutMs);
        // hata metnini istemciyle aynı dilde ver
        if (!(r->get("ok") && r->get("ok")->truthy())) {
            const jt::Json* e = r->get("error");
            std::printf("[tts] engine=%s → HATA: %s\n", engine.c_str(),
                        e ? e->asStr().c_str() : "?");
        } else {
            const jt::Json* b = r->get("bytes");
            std::printf("[tts] engine=%s → %lld bayt, %lld ms\n", engine.c_str(),
                        b ? b->asInt() : 0, r->get("ms") ? r->get("ms")->asInt() : 0);
        }
        std::fflush(stdout);
        apiRespond(s, std::move(r));
        return;
    }
    // v1.6.0 GODMOD ENGINE: trend/tahmin motoru uçları
    if (req.path == "/api/godmod/analyze") {
        // file = doğrudan dosya | job = iş ID'si (fileJsonl çözülür)
        std::string file = PS(p.get(), "file");
        std::string jobId = PS(p.get(), "job");
        if (file.empty() && !jobId.empty()) {
            auto j = g_mgr.get(jobId);
            if (j) { std::lock_guard<std::mutex> g(j->m); file = j->fileJsonl; }
        }
        if (file.empty()) {
            auto e = jt::Json::mkObj();
            e->set("ok", false);
            e->set("error", "file ya da job verin");
            apiRespond(s, std::move(e));
            return;
        }
        std::string path = file;
        if (path.find('/') == std::string::npos) path = jobsDir() + "/" + file;
        apiRespond(s, godmodAnalyze(path,
                     (int)std::max(1LL, std::min(30LL, PI(p.get(), "limit", 10)))));
        return;
    }
    if (req.path == "/api/godmod/velocity") {
        apiRespond(s, godmodVelocity(p.get(), jobsDir()));
        return;
    }
    if (req.path == "/api/godmod/list") {
        apiRespond(s, godmodList(jobsDir()));
        return;
    }
    // v1.6.2 KEŞİF: keşif işinin snapshot'ı → EYLEM PLANI (ısı sıralı kümeler +
    // kanıt videolar + P + yayın saatleri + son tarih)
    if (req.path == "/api/godmod/discover") {
        std::string file = PS(p.get(), "file");
        std::string jobId = PS(p.get(), "job");
        if (file.empty() && !jobId.empty()) {
            auto j = g_mgr.get(jobId);
            if (j) { std::lock_guard<std::mutex> g(j->m); file = j->fileJsonl; }
        }
        if (file.empty()) {
            auto e = jt::Json::mkObj();
            e->set("ok", false);
            e->set("error", "file ya da job verin");
            apiRespond(s, std::move(e));
            return;
        }
        std::string path = file;
        if (path.find('/') == std::string::npos) path = jobsDir() + "/" + file;
        apiRespond(s, godmodDiscover(path));
        return;
    }
    // v1.6.3: TAHMİN DEFTERİ + MOTOR SAĞLAMASI uçları
    if (req.path == "/api/godmod/selftest") {
        apiRespond(s, godmodSelftest());
        return;
    }
    if (req.path == "/api/godmod/ledger/save") {
        apiRespond(s, godmodLedgerSave(p.get(), jobsDir()));
        return;
    }
    if (req.path == "/api/godmod/ledger/list") {
        apiRespond(s, godmodLedgerList(jobsDir()));
        return;
    }
    if (req.path == "/api/godmod/ledger/del") {
        apiRespond(s, godmodLedgerDel(p.get(), jobsDir()));
        return;
    }
    if (req.path == "/api/godmod/ledger/verify") {
        std::string proxy = PS(p.get(), "proxy");
        if (proxy.empty()) { std::lock_guard<std::mutex> g(g_settings.m); proxy = g_settings.proxy; }
        apiRespond(s, godmodLedgerVerify(p.get(), jobsDir(), proxy));
        return;
    }
    // v1.8.0 🏷️ ETİKET MOTORU: tarama işinin snapshot'ı → etiket DEĞER analizi
    // (kullanım% × medyan hız × çeşitlilik — bayraklı, kanıtlı)
    if (req.path == "/api/tags/analyze") {
        std::string file = PS(p.get(), "file");
        std::string jobId = PS(p.get(), "job");
        if (file.empty() && !jobId.empty()) {
            auto j = g_mgr.get(jobId);
            if (j) { std::lock_guard<std::mutex> g(j->m); file = j->fileJsonl; }
        }
        if (file.empty()) {
            auto e = jt::Json::mkObj();
            e->set("ok", false);
            e->set("error", "file ya da job verin");
            apiRespond(s, std::move(e));
            return;
        }
        std::string path = file;
        if (path.find('/') == std::string::npos) path = jobsDir() + "/" + file;
        apiRespond(s, tagScanAnalyze(path));
        return;
    }
    // v1.8.0 🤖 AI ANALİZ: OpenAI-uyumlu uca vekillik eder (anahtar yerelde
    // kalır — tarayıcıya ASLA gönderilmez). Motor ölçer, AI yorumlar.
    if (req.path == "/api/ai/analyze") {
        std::string user = PS(p.get(), "user");
        std::string system = PS(p.get(), "system");
        if (user.empty()) {
            auto e = jt::Json::mkObj();
            e->set("ok", false);
            e->set("error", "user (soru + veri) gerekli");
            apiRespond(s, std::move(e));
            return;
        }
        std::string aiUrl, aiKey, aiModel, proxy;
        { std::lock_guard<std::mutex> g(g_settings.m);
          aiUrl = g_settings.aiUrl; aiKey = g_settings.aiKey;
          aiModel = g_settings.aiModel; proxy = g_settings.proxy; }
        auto r = ytp::aiChat(aiUrl, aiKey, aiModel, system, user, proxy);
        const jt::Json* okJ = r->get("ok");
        std::printf("[ai] model=%s → %s, %lld ms\n", aiModel.c_str(),
                    (okJ && okJ->truthy()) ? "OK" : "HATA",
                    r->get("ms") ? r->get("ms")->asInt() : 0);
        std::fflush(stdout);
        apiRespond(s, std::move(r));
        return;
    }
    // v1.5.1 GODMOD: gtx ÇEVİRİ vekili (YouTube timedtext 429'a karşı)
    if (req.path == "/api/translate") {
        std::string proxy = PS(p.get(), "proxy");
        if (proxy.empty()) { std::lock_guard<std::mutex> g(g_settings.m); proxy = g_settings.proxy; }
        apiRespond(s, translateText(PS(p.get(), "text"), PS(p.get(), "source", "auto"),
                                     PS(p.get(), "target", "tr"), proxy,
                                     (long)PI(p.get(), "timeout_ms", 15000)));
        return;
    }
    // v1.5.0 GODMOD: videonun GERÇEK biçim listesi (kalite seçici + boyutlar)
    if (req.path == "/api/video/formats") {
        if (getenv("YT_DEBUG_TRACE")) {
            std::fprintf(stderr, "[YTR] api /api/video/formats GIRIS\n");
            std::fflush(stderr);
        }
        std::string proxy = PS(p.get(), "proxy");
        if (proxy.empty()) { std::lock_guard<std::mutex> g(g_settings.m); proxy = g_settings.proxy; }
        apiRespond(s, videoFormatsList(PS(p.get(), "video"), proxy));
        return;
    }
    // v1.5.0 GODMOD: ffmpeg klip kesme (indirilmiş dosyada A→B)
    if (req.path == "/api/clip/probe") {
        apiRespond(s, clipProbe());
        return;
    }
    if (req.path == "/api/clip/export") {
        // source: "gcache:VID:ITAG" (önbellek) ya da "job:ID" (bitmiş indirme)
        std::string source = PS(p.get(), "source");
        double a = PD(p.get(), "a", 0.0), b = PD(p.get(), "b", 0.0);
        std::string key = source;
        if (jt::startsWith(source, "job:")) {
            auto jb = g_mgr.get(source.substr(4));
            if (!jb || jb->outFile.empty()) {
                auto e = jt::Json::mkObj();
                e->set("ok", false);
                e->set("error", "indirme işi/dosyası bulunamadı");
                apiRespond(s, std::move(e));
                return;
            }
            key = "file:" + jb->outFile;
        }
        apiRespond(s, clipExport(key, a, b, ""));
        return;
    }
    if (req.path == "/api/net/ipcheck") {
        std::string proxy = PS(p.get(), "proxy");
        if (proxy.empty()) { std::lock_guard<std::mutex> g(g_settings.m); proxy = g_settings.proxy; }
        apiRespond(s, ipCheck(proxy));
        return;
    }
    if (req.path == "/api/net/identity") {
        auto j = jt::Json::mkObj();
        j->set("ok", true);
        auto arr = jt::Json::mkArr();
        long count = (long)std::min(20LL, std::max(1LL, PI(p.get(), "count", 1)));
        long long seed = PI(p.get(), "seed", 0);
        for (long i = 0; i < count; i++) {
            try {
                arr->push(generateIdentityPanel(PS(p.get(), "browser"), PS(p.get(), "os"),
                                                PS(p.get(), "locale"),
                                                seed ? seed + i : 0));
            } catch (std::exception& e) {
                auto er = jt::Json::mkObj();
                er->set("error", e.what());
                arr->push(std::move(er));
            }
        }
        j->set("identities", std::move(arr));
        apiRespond(s, std::move(j));
        return;
    }
    if (req.path == "/api/net/fetch") {
        std::string proxy = PS(p.get(), "proxy");
        if (proxy.empty()) { std::lock_guard<std::mutex> g(g_settings.m); proxy = g_settings.proxy; }
        apiRespond(s, stealthFetch(PS(p.get(), "url"), proxy, PS(p.get(), "browser"),
                                   PS(p.get(), "os"), PS(p.get(), "locale"),
                                   (long)PI(p.get(), "timeout", 20)));
        return;
    }
    auto e = jt::Json::mkObj();
    e->set("ok", false);
    e->set("error", "bilinmeyen uç: " + req.path);
    apiRespond(s, std::move(e));
}

// ------------------------------------------------------------- lab sayfaları
// v1.3.0: /1/ … /10/ lab sayfaları (+ /1, /1/index.html biçimleri) + /lab hub.
// Adres çubuğundan doğrudan erişim için tasarlandı: http://127.0.0.1:PORT/3/
static const char* labAssetFor(int n) {
    switch (n) {
        case 1: return ASSET_LAB_1;
        case 2: return ASSET_LAB_2;
        case 3: return ASSET_LAB_3;
        case 4: return ASSET_LAB_4;
        case 5: return ASSET_LAB_5;
        case 6: return ASSET_LAB_6;
        case 7: return ASSET_LAB_7;
        case 8: return ASSET_LAB_8;
        case 9: return ASSET_LAB_9;
        case 10: return ASSET_LAB_10;
        default: return nullptr;
    }
}
// "/3", "/3/", "/3/index.html" → 3; uygun değil 0
static int labNumberFor(const std::string& path) {
    std::string p = path;
    if (p.size() > 1 && p.back() == '/') p.pop_back();
    if (p.size() > 11 && p.compare(p.size() - 11, 11, "/index.html") == 0)
        p = p.substr(0, p.size() - 11);
    if (p.size() < 2 || p[0] != '/') return 0;
    std::string num = p.substr(1);
    if (num.empty() || num.size() > 2) return 0;
    for (char c : num)
        if (c < '0' || c > '9') return 0;
    return atoi(num.c_str());
}

// ------------------------------------------------------------- istemci işi
static void clientThread(int s) {
    HttpRequest req;
    if (!readHttpRequest(s, req)) {
        CLOSE_SOCK(s);
        return;
    }
    if (req.path == "/" || req.path == "/index.html") {
        httpRespond(s, 200, "OK", "text/html; charset=utf-8", ASSET_INDEX_HTML);
    } else if (req.path == "/app.js") {
        httpRespond(s, 200, "OK", "application/javascript; charset=utf-8", ASSET_APP_JS);
    } else if (req.path == "/style.css") {
        httpRespond(s, 200, "OK", "text/css; charset=utf-8", ASSET_STYLE_CSS);
    } else if (req.path == "/godmod.js") {
        httpRespond(s, 200, "OK", "application/javascript; charset=utf-8", ASSET_GODMOD_JS);
    } else if (req.path == "/godmod.css") {
        httpRespond(s, 200, "OK", "text/css; charset=utf-8", ASSET_GODMOD_CSS);
    } else if (req.path == "/lab.css") {
        httpRespond(s, 200, "OK", "text/css; charset=utf-8", ASSET_LAB_CSS);
    } else if (req.path == "/lab.js") {
        httpRespond(s, 200, "OK", "application/javascript; charset=utf-8", ASSET_LAB_JS);
    } else if (req.path == "/lab" || req.path == "/lab/" || req.path == "/lab/index.html") {
        httpRespond(s, 200, "OK", "text/html; charset=utf-8", ASSET_LAB_HUB);
    } else if (req.path.rfind("/api/", 0) == 0) {
        try {
            handleApi(s, req);
        } catch (std::exception& e) {
            try {
                auto j = jt::Json::mkObj();
                j->set("ok", false);
                j->set("error", e.what());
                apiRespond(s, std::move(j));
            } catch (...) {}
        }
    } else {
        // lab sayfaları: /1 … /10 (+ kapanış / ve index.html)
        int labN = labNumberFor(req.path);
        const char* labAsset = labN ? labAssetFor(labN) : nullptr;
        if (labAsset) {
            httpRespond(s, 200, "OK", "text/html; charset=utf-8", labAsset);
        } else {
            httpRespond(s, 404, "Not Found", "text/plain; charset=utf-8", "yok");
        }
    }
    jt::sleepSec(0.05);   // gönderim tamamlansın
    CLOSE_SOCK(s);
}

// ------------------------------------------------------------------ banner
static void printBanner(int port) {
    std::printf("\n");
    std::printf("  ██████╗ ██╗   ██╗████████╗██████╗     ██████╗ ██████╗ ██████╗ ███████╗\n");
    std::printf("  ██╔══██╗╚██╗ ██╔╝╚══██╔══╝██╔══██╗    ██╔═══██╗██╔══██╗██╔══██╗██╔════╝\n");
    std::printf("  ██████╔╝ ╚████╔╝    ██║   ██████╔╝    ██║   ██║██████╔╝██║  ██║█████╗  \n");
    std::printf("  ██╔══██╗  ╚██╔╝     ██║   ██╔══██╗    ██║   ██║██╔══██╗██║  ██║██╔══╝  \n");
    std::printf("  ██║  ██║   ██║      ██║   ██║  ██║    ╚██████╔╝██████╔╝██████╔╝███████╗\n");
    std::printf("  ╚═╝  ╚═╝   ╚═╝      ╚═╝   ╚═╝  ╚═╝     ╚═════╝ ╚═════╝ ╚═════╝ ╚══════╝\n");
    std::printf("\n");
    std::printf("   YouTube Panel v%s — tek ikilik: C++ sunucu + HTML arayuz\n", PANEL_VERSION);
    std::printf("   Tarayicinda ac:  http://127.0.0.1:%d/\n", port);
    std::printf("   Ozellikler: arama (tum filtreler + manuel filtre + otomatik pencere\n");
    std::printf("     genisletme), video kunyesi (BEGENI DAHIL), transkript, yorumlar\n");
    std::printf("     (yorum kartindaki \xF0\x9F\x92\xAC'a tiklayinca yanitlar tek tikla cekilir,\n");
    std::printf("     mod/hiz/limit/duraklat/devam), kanal videolari, indirme,\n");
    std::printf("     BENCHMARK (7 hiz modu + otomatik parmak izi/VPN baglanma +\n");
    std::printf("       VPN test dugmesi + tum disklerde AI_TOOLS arama + SOCKS5 https),\n");
    std::printf("     proxy/fingerprint kombinasyonlari, otomatik kayit/yukleme\n");
    std::printf("     (isler panel kapansa da yeniden acilista geri gelir), sag-tik menusu\n");
    std::printf("   GODMOD (v1.5.0): ana panelde ⚡ sekmesi — 4 izleme modu (canli /\n");
    std::printf("     izledikce indir / tam indir / yerel dosya) + GERCEK kalite\n");
    std::printf("     degistirme (itag/boyut etiketli bicim listesi) + 0.25x-16x hiz\n");
    std::printf("     + 24x/32x/50x TURBO + cok dilli yorum analizi (8 dil + emoji)\n");
    std::printf("     + ffmpeg klip kesme + SSL duzeltmesi (gömülü CA demeti artik ham\n");
    std::printf("     libcurl katmanina da bagli) — hepsi tek ekranda\n");
    std::printf("   MOTOR (v1.6.2): ⚡ GODMOD sayfasinda 🎯 Motor sekmesi — VIDEO YUKLEMEDEN\n");
    std::printf("     DE ACILIR: boot ekranindaki '🎯 GODMOD ENGINE'i Ac' dugmesi, Alt+6 ya da\n");
    std::printf("     Ctrl+K palet. Kume x pencere tara -> Theil-Sen egri + z-skor +\n");
    std::printf("     P(top %%10) olasilik + GERCEK Δviews hiz olcumu + 6 bayrak 'ise\n");
    std::printf("     yaramaz oneri' dedektoru. Sifir AI/ML — her formul tek satirda okunur.\n");
    std::printf("   KEŞİF (v1.7.0 — KULLANICI DERSİ: \"'2026' konusu\" false positive\"):\n");
    std::printf("     🎯 Motor → '🔎 KEŞİF v2' — 5-FAKTÖRLÜ ŞEFFAF SKOR ile konu seçer:\n");
    std::printf("     skor = kanıt × momentum × özgüllük × çeşitlilik × özgünlük.\n");
    std::printf("     SAF RAKAM/YIL ('2026') asla konu değil · TEK KANAL spam reddi ·\n");
    std::printf("     2-3 kelimeli öbekler ('gta 6') · UTF-8 Türkçe tokenizer ·\n");
    std::printf("     TR/EN bölge seçimi · kartta NEDEN BU KONU kırılımı açıkça yazar.\n");
    std::printf("   MOTOR SAĞLAMASI (v1.6.3+): 🔬 dugmesi — 32 sentetik kontrol (bilinen\n");
    std::printf("     gercek zemin): β/C geri kazanımı, P(top%%10) kalibrasyonu, jackknife\n");
    std::printf("     β güven aralığı, Wilson LB, dairesel yayın saati, katlanma süresi.\n");
    std::printf("   TAHMİN DEFTERİ (v1.6.3): 📕 keşif kartını DEFTERE YAZ → her gün\n");
    std::printf("     DOĞRULA: kanıt videolar yeniden ölçülür, TUTTU/TUTMADI şeffaf\n");
    std::printf("     oranla (beklenen=10^(logC+β·logt+zσ)); konu SICAK/ILIK/SOĞUK.\n");
    std::printf("   ETİKET MOTORU (v1.8.0): 🏷️ yeni sekme — (1) CANLI: trenddeki\n");
    std::printf("     videoların etiketleri, (2) KONU: 'oyun adı' ara → en iyi N\n");
    std::printf("     videonun GERÇEK etiketleri (player keywords) → DEĞER skoru\n");
    std::printf("     = kullanım%% × log10(10+medyan hız) × çeşitlilik; YAYGIN/\n");
    std::printf("     NİŞ/ZAYIF bayrakları + kanıt videolar + 'kopyala' listesi.\n");
    std::printf("   AI ANALİZ (v1.8.1): 🤖 sekme — OPİSYONEL OpenAI-uyumlu uç\n");
    std::printf("     (Z.ai GLM / OpenAI): ALGORİTMA ölçer, AI yorumlar.\n");
    std::printf("     v1.8.1: Ollama YEREL seçeneği KALDIRILDI (kullanıcı isteği:\n");
    std::printf("     'çalıştıracak PC'm yok, AI bulutta'). Anahtar YERELDE kalır\n");
    std::printf("     (tarayıcıya asla gönderilmez); AI kapalıysa panelin tüm\n");
    std::printf("     ölçümleri aynen çalışır.\n");
    std::printf("   LAB (v1.3.0): http://127.0.0.1:%d/1/ … /10/ — senkron oynatici,\n", port);
    std::printf("     cift dil transkripti, arama+analiz, sinematik CC, canli dublaj\n");
    std::printf("     onizlemesi, AI atolyesi, yorum zekasi, video radar, klip fabrikasi,\n");
    std::printf("     komuta merkezi (+ Ctrl+K palet). Hub: /lab\n");
    std::printf("   Durdur: Ctrl+C\n\n");
    std::fflush(stdout);
}

// ------------------------------------------------------- port doluluk sondası
// 127.0.0.1:p'ye bağlanmayı dener: bağlantı kurulursa O PORTT BİRİ DİNLİYOR.
// (Kapalı portta loopback üzerinde bağlantı anında RST döner — bekleme olmaz.)
static bool portProbeBusy(int port) {
    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == INVALID_SOCKET) return true;   // durum bilinmiyor → dolu say
    sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = htons((unsigned short)port);
    bool busy = (connect(s, (sockaddr*)&a, sizeof a) == 0);
    CLOSE_SOCK(s);
    return busy;
}

// ------------------------------------------------------------------- main
int main(int argc, char** argv) {
    // v1.5.1 KRİTİK: Linux/macOS'ta SIGPIPE'ı yoksay — ölü sokete yazma
    // (ör. Edge TTS 403 sonrası SSL_shutdown'ın close_notify yazısı) süreci
    // ANINDA öldürüyordu; artık EPIPE hatası döner, sunucu ayakta kalır.
#ifndef _WIN32
    struct sigaction sa{};
    sa.sa_handler = SIG_IGN;
    sigaction(SIGPIPE, &sa, nullptr);
#endif
    int wantPort = 8765;
    bool forcePort = false;
#ifdef _WIN32
    bool openBrowser = true;   // Windows: çift tıkla → tarayıcı otomatik açılır
#else
    bool openBrowser = false;
#endif
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--port") && i + 1 < argc) {
            wantPort = atoi(argv[++i]);
            forcePort = true;
        } else if (!strcmp(argv[i], "--open")) {
            openBrowser = true;
        } else if (!strcmp(argv[i], "--no-open")) {
            openBrowser = false;
        } else if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) {
            std::printf("Kullanim: youtube_panel [--port N] [--open] [--no-open]\n");
            return 0;
        }
    }

#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::fprintf(stderr, "WSAStartup basarisiz\n");
        return 1;
    }
#endif
    jt::CurlInit curlInit;
#ifdef _WIN32
    jt::embeddedCaPemHook = []() -> const char* { return CA_BUNDLE_PEM; };
#endif
    jobsDir();                    // klasörü şimdi oluştur
    g_settings.load();

    // KALICILIK (v1.2.0): geçmiş işleri geri yükle — panel kapatılıp açılsa
    // bile aramalar/yorumlar/kanal çekimleri listede kalır, sonuçları ve
    // "kaldığı yerden devam" yeteneğiyle birlikte. Meta dosyası olmayan
    // eski işler ilk satırdan türleri koklanarak geri gelir.
    int restored = g_mgr.restoreAll();
    if (restored > 0) {
        std::printf("   Kalicilik: %d onceki is geri yuklendi (Isler sekmesinde).\n", restored);
        std::fflush(stdout);
    }

    // kalıcılık: canlı işlerin durumunu 3 sn'de bir diske yaz (çökmeye karşı)
    std::thread([] {
        while (true) {
            jt::sleepSec(3.0);
            for (auto& job : g_mgr.all()) {
                JobState st = (JobState)job->state.load();
                if (st == JobState::Running || st == JobState::Paused) job->saveMeta();
            }
        }
    }).detach();

    // port tara: doluysa boş olana geç (8765..8864, 100 port)
    int boundPort = -1;
    int listenSock = -1;
    for (int attempt = 0; attempt < 100; attempt++) {
        int p = forcePort ? wantPort : wantPort + attempt;
        // 1) sondasyon: bağlanılabiliyorsa biri dinliyordur
        if (portProbeBusy(p)) {
            if (forcePort) {
                std::fprintf(stderr, "UYARI: port %d mesgul gorunuyor, yine de deneniyor...\n", p);
            } else {
                std::printf("   Port %d dolu (baska bir uygulama dinliyor) → %d deneniyor...\n", p, p + 1);
                std::fflush(stdout);
                continue;
            }
        }
        // 2) bind: Windows'ta EXCLUSIVEADDRUSE (port gaspını engeller),
        //    Linux'ta REUSEADDR (yalnız TIME_WAIT kurtarması — dinleyen varsa yine başarısız)
        SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
        if (s == INVALID_SOCKET) break;
#ifdef _WIN32
        int excl = 1;
        setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char*)&excl, sizeof excl);
#else
        int one = 1;
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&one, sizeof one);
#endif
        sockaddr_in addr;
        memset(&addr, 0, sizeof addr);
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = htons((unsigned short)p);
        if (bind(s, (sockaddr*)&addr, sizeof addr) == 0 && listen(s, 64) == 0) {
            listenSock = (int)s;
            boundPort = p;
            break;
        }
        CLOSE_SOCK(s);
        if (forcePort) break;
    }
    if (listenSock < 0) {
        std::fprintf(stderr, "Port baglanamadi (%d-%d dolu mu?). --port N ile baska port dene.\n",
                     wantPort, wantPort + 99);
        return 1;
    }
    if (boundPort != wantPort) {
        std::printf("   Not: %d dolu oldugu icin %d secildi.\n", wantPort, boundPort);
        std::fflush(stdout);
    }
    printBanner(boundPort);

    if (openBrowser) {
#ifdef _WIN32
        std::string cmd = "start http://127.0.0.1:" + std::to_string(boundPort) + "/";
        system(cmd.c_str());
#else
        std::string cmd = "xdg-open http://127.0.0.1:" + std::to_string(boundPort) +
                          " >/dev/null 2>&1 &";
        system(cmd.c_str());
#endif
    }

    while (true) {
        sockaddr_in cli;
        socklen_t cliLen = sizeof cli;
        SOCKET cs = accept((SOCKET)listenSock, (sockaddr*)&cli, &cliLen);
        if (cs == INVALID_SOCKET) continue;
        int ci = (int)cs;
        std::thread(clientThread, ci).detach();
    }
    return 0;
}
