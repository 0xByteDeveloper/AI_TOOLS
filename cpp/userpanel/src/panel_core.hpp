// panel_core.hpp — YouTube Panel ortak altyapısı: iş (job) motoru, kontrol
// bayrakları (durdur/duraklat), JSONL dökümü, stdout yakalama, yardımcılar.
//
// Panel mimarisi (zai-orchestrator-v2 modeli):
//   - C++ HTTP sunucusu (ham soket) + gömülü HTML kontrol paneli
//   - uzun süren çekimler (arama/yorum/kanal/indirme) arka plan İŞLERİDİR:
//     pause / resume / stop / canlı sonuç akışı / kaldığı yerden devam
//   - tek atımlık işlemler (künye, transkript, beğenenler, IP kontrolü)
//     senkron uçlardır
#pragma once
#include "common/httpx.hpp"
#include "common/util.hpp"
#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_set>
#include <vector>

namespace ytp {

// ------------------------------------------------------------------ paths
std::string jobsDir();            // .../panel_jobs  (exe yanında; yoksa oluşturulur)
std::string exeDir();
std::string nowStamp();            // 20261203_153012
// dizindeki dosyaları adıyla listele (suffix ile biter; ör. ".json")
std::vector<std::string> listDirFiles(const std::string& dir, const std::string& suffix);

// ------------------------------------------------------------ video ID
inline std::string extractVideoId(const std::string& s) {
    static const char* marks[] = {"v=", "youtu.be/", "shorts/", "/embed/", "/live/"};
    for (const char* mk : marks) {
        size_t p = s.find(mk);
        while (p != std::string::npos) {
            size_t start = p + strlen(mk);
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
    std::string t = jt::trim(s);
    if (t.size() == 11) {
        for (char ch : t)
            if (!(isalnum((unsigned char)ch) || ch == '_' || ch == '-')) return "";
        return t;
    }
    return "";
}

// ------------------------------------------------------------ UA seçimi
// ua_mode: "parity"  → Python-parmak-izli varsayılan Chrome UA (önerilen)
//          "custom"  → kullanıcı metni
//          "identity"→ her iş parçacığı gerçekçi kimlikten UA üretir (stealth)
std::string resolveUa(const std::string& uaMode, const std::string& uaText,
                      const std::string& seedKey);
jt::JsonPtr generateIdentityPanel(const std::string& browser, const std::string& os,
                                  const std::string& locale, long long seed);

// ------------------------------------------------------------------ Job
enum class JobState { Running, Paused, Done, Stopped, Error };

struct Job {
    // kimlik
    std::string id;              // job_20261203_153012_1
    std::string type;            // search | comments | channel | download | benchmark
    std::string title;           // insan-okur etiket
    jt::JsonPtr params;          // orijinal parametreler (klonlanır)
    std::string resumeFrom;      // devam edilen kaynak iş ID'si (boş = yeni)
    double t0 = 0.0;
    double pauseStart = 0.0;     // duraklatma anı (süreyi dondurmak için)

    // ---- kalıcılık (v1.2.0): yeniden başlatmada işler geri yüklenir ----
    std::string fileMeta;        // <id>.meta.json — durum/sayaç kalıcılığı
    bool restored = false;       // açılışta diskten geri yüklenen iş mi
    double storedElapsed = 0.0;  // geri yüklenen işin kayıtlı süresi
    // v1.2.2: bittiğinde süre DONDURULUR — bitmiş işin süresi sonsuz büyümesin
    double endElapsed = 0.0;      // bitişteki kesin süre (Done/Stopped/Error)
    // v1.2.2: geri yüklenen işin disk satır sayısı (listede gerçek sonuç sayısı)
    long long diskLines = 0;     // .jsonl'den sayılan satır (lazy yüklemeye gerek kalmadan)
    // canlı işlerde satırlar zaten bellekte → lazy yükleme KAPALI;
    // yalnız restoreAll() geri yüklediği işlerde false yapar
    std::atomic<bool> linesLoaded{true};

    // kontrol (atomic — iş parçacıkları ve HTTP uçları paylaşır)
    std::atomic<int> state{(int)JobState::Running};
    std::atomic<bool> pauseReq{false};
    std::atomic<bool> stopReq{false};
    std::atomic<bool> userStop{false};   // kullanıcı mı durdurdu (yoksa doğal bitiş)

    // sonuç deposu (mutex'li)
    std::mutex m;
    std::vector<std::string> lines;              // her sonuç: bir JSON satırı
    std::unordered_set<std::string> seen;        // tekilleştirme anahtarları
    std::unordered_set<std::string> known;        // (yorumlar) yorum ID'leri
    long long emittedSeen = 0;                    // görünen dosyaya yazılan
    FILE* fh = nullptr;                           // JSONL akış dosyası
    std::string fileJsonl, fileSeen, fileState;   // kontrol noktası dosyaları
    // ilerleme
    long long maxTarget = 0;        // hedef (varsa)
    long long total = 0, toplevel = 0, replies = 0, pages = 0, emptyPages = 0;
    long long dupes = 0;
    std::vector<long long> estimates;   // arama: YouTube sayfa tahminleri
    std::string statusText;             // insan dili durum ("3. pencere işleniyor...")
    std::string error;
    std::string finalNote;            // bitişte statusText'e eklenen not (ör. "kaynak tükendi")
    // indirme işi
    long long bytesDone = 0, bytesTotal = 0;
    std::string outFile;                // indirilen dosya adı (indirme işi)
    std::string outName;                // sunum adı
    // v1.5.0 GODMOD: seçilen biçimin ETİKETİ ("360p") + itag numarası — UI
    // "istenen 240p → inen 360p" ayrımını net gösterir (kalite şaşmaz)
    std::string fmtLabel;
    int fmtItag = 0;
    std::string fmtSid;                  // v1.5.0: "it<itag>" | "pq<label>" (akış anahtarı)
    bool cacheMode = false;             // gcache: izledikçe indir modu
    // ağ istatistikleri
    jt::HttpStats stats;

    std::vector<std::thread> threads;
    // kaldığı yerden devam: kaynak işin dosyaları (okuma), kendi dosyaları yazma
    std::string resumeJsonl, resumeState, resumeSeen;
    std::mutex logM;
    std::deque<std::string> logLines;   // son ~200 olay günlüğü satırı

    ~Job() {
        if (fh) { fclose(fh); fh = nullptr; }
        for (auto& t : threads) if (t.joinable()) t.detach();
    }

    // ---- durum yardımcıları ----
    const char* stateName() const {
        switch ((JobState)state.load()) {
            case JobState::Running: return "running";
            case JobState::Paused: return "paused";
            case JobState::Done: return "done";
            case JobState::Stopped: return "stopped";
            case JobState::Error: return "error";
        }
        return "?";
    }
    bool running() const { return (JobState)state.load() == JobState::Running; }

    void setState(JobState s) { state = (int)s; }
    void log(const std::string& line) {
        std::lock_guard<std::mutex> g(logM);
        logLines.push_back(line);
        while (logLines.size() > 300) logLines.pop_front();
    }

    // iş parçacıklarının her döngüde çağırdığı kontrol noktası:
    // duraklatma isteği varsa bekler, durdurma döner true
    bool checkpoint() {
        if (stopReq.load()) return true;
        while (pauseReq.load() && !stopReq.load()) jt::sleepSec(0.15);
        return stopReq.load();
    }

    // ---- sonuç ekleme (arama/kanal satırları; jt::Json tekil anahtarla) ----
    // key: tekilleştirme anahtarı (video ID / yorum ID); boş = tekilleştirme yok
    bool addLine(jt::JsonPtr&& item, const std::string& key) {
        std::string line;
        {
            std::lock_guard<std::mutex> g(m);
            if (!key.empty()) {
                if (seen.count(key)) { dupes++; return false; }
                seen.insert(key);
            }
            item->set("_job", id);
            line = item->dumps();
            lines.push_back(line);
            total++;
            if (fh) { fwrite(line.data(), 1, line.size(), fh); fputc('\n', fh); }
        }
        return true;
    }
    void flush() {
        std::lock_guard<std::mutex> g(m);
        if (fh) fflush(fh);
    }

    // ---- kalıcılık: tekilleştirilmiş anahtar setini diske ----
    void saveSeen() {
        std::lock_guard<std::mutex> g(m);
        if (fileSeen.empty()) return;
        std::string data;
        for (auto& k : seen) { data += k; data += '\n'; }
        jt::writeFile(fileSeen + ".tmp", data);
        rename((fileSeen + ".tmp").c_str(), fileSeen.c_str());
    }
    void loadSeenFrom(const std::string& path) {
        if (path.empty()) return;
        try {
            std::string data = jt::readFile(path);
            size_t pos = 0;
            std::lock_guard<std::mutex> g(m);
            while (pos < data.size()) {
                size_t nl = data.find('\n', pos);
                if (nl == std::string::npos) nl = data.size();
                std::string k = jt::trim(data.substr(pos, nl - pos));
                if (!k.empty()) seen.insert(k);
                pos = nl + 1;
            }
        } catch (...) {}
    }
    // önceki işin dosyalarından satırları devral (UI'da görünsün)
    // — belleğe VE kendi dosyasına yazar: zincir export'ta + yeniden başlatma
    // sonrası devamda eksiksiz birleşik kalsın (v1.1.0)
    void adoptLines(const std::string& prevJsonl) {
        try {
            std::string data = jt::readFile(prevJsonl);
            size_t pos = 0;
            std::lock_guard<std::mutex> g(m);
            while (pos < data.size()) {
                size_t nl = data.find('\n', pos);
                if (nl == std::string::npos) nl = data.size();
                std::string line = jt::trim(data.substr(pos, nl - pos));
                if (!line.empty()) {
                    lines.push_back(line);
                    total++;
                    if (fh) { fwrite(line.data(), 1, line.size(), fh); fputc('\n', fh); }
                }
                pos = nl + 1;
            }
            if (fh) fflush(fh);
        } catch (...) {}
    }

    // ---- geri yüklenen işin satırları: İLK ERİŞİMDE diskten yükle (lazy) ----
    // Böylece açılış anında yüz binlerce satır belleğe alınmaz; yalnız iş
    // görüntülenince (=/api/job/status çağrılınca) yüklenir.
    void lazyLoadLines() {
        bool expect = false;
        if (!linesLoaded.compare_exchange_strong(expect, true)) return;
        try {
            std::string data = jt::readFile(fileJsonl);
            size_t pos = 0;
            std::lock_guard<std::mutex> g(m);
            while (pos < data.size()) {
                size_t nl = data.find('\n', pos);
                if (nl == std::string::npos) nl = data.size();
                std::string line = jt::trim(data.substr(pos, nl - pos));
                if (!line.empty()) lines.push_back(line);
                pos = nl + 1;
            }
            if (total == 0) total = (long long)lines.size();
        } catch (...) {}
    }

    // ---- kalıcılık: durum/küçükleri <id>.meta.json'a yaz (atomik) ----
    void saveMeta() {
        try {
            if (fileMeta.empty()) return;
            auto j = metaJson();
            jt::writeFile(fileMeta + ".tmp", j->dumps());
            rename((fileMeta + ".tmp").c_str(), fileMeta.c_str());
        } catch (...) {}
    }

    // ---- durum JSON'u ----
    jt::JsonPtr metaJson() {
        std::lock_guard<std::mutex> g(m);
        auto j = jt::Json::mkObj();
        j->set("id", id);
        j->set("type", type);
        j->set("title", title);
        j->set("state", stateName());
        j->set("params", params ? params->clone() : jt::Json::mkObj());
        if (!resumeFrom.empty()) j->set("resume_from", resumeFrom);
        if (restored) j->set("restored", true);   // yeniden başlatmadan geri yüklenen iş
        // v1.2.2: bitmiş işlerde süre DONDURULUR (büyümeye devam etmez)
        JobState stv = (JobState)state.load();
        double elapsed;
        if (stv == JobState::Done || stv == JobState::Stopped || stv == JobState::Error)
            elapsed = endElapsed > 0 ? endElapsed : (t0 > 0 ? jt::nowSec() - t0 : storedElapsed);
        else
            elapsed = t0 > 0 ? ((pauseStart > 0 ? pauseStart : jt::nowSec()) - t0) : storedElapsed;
        j->set("elapsed", (double)((long long)(elapsed * 100)) / 100.0);
        auto p = jt::Json::mkObj();
        p->set("total", total);
        p->set("toplevel", toplevel);
        p->set("replies", replies);
        p->set("pages", pages);
        p->set("dupes", dupes);
        p->set("per_sec", elapsed > 0.2 ? (double)((long long)(total / elapsed * 10)) / 10.0 : 0.0);
        if (maxTarget > 0) p->set("target", maxTarget);
        j->set("counters", std::move(p));
        auto st = jt::Json::mkObj();
        st->set("requests", (long long)stats.requests.load());
        st->set("errors", (long long)stats.errors.load());
        st->set("throttled", (long long)stats.throttled.load());
        st->set("reconnects", (long long)stats.reconnects.load());
        st->set("http403", (long long)stats.http403.load());
        st->set("wall_sleeps", (long long)stats.wall_sleeps.load());
        if (stats.latN) st->set("avg_latency", (double)((long long)(stats.latAvg() * 10000)) / 10000.0);
        else st->set("avg_latency", jt::Json::mkNull());
        j->set("net", std::move(st));
        if (!estimates.empty()) {
            long long mx = 0;
            for (auto e : estimates) mx = std::max(mx, e);
            j->set("youtube_estimate", mx);
        }
        if (type == "download") {
            j->set("bytes_done", bytesDone);
            j->set("bytes_total", bytesTotal);
            j->set("out_file", outName);
            if (!outFile.empty()) j->set("out_path", outFile);   // v1.2.2: tam yol (restore'da dosya bulunur)
            if (!fmtLabel.empty()) j->set("quality_label", fmtLabel);   // v1.5.0: GERÇEK inen kalite
            if (fmtItag > 0) j->set("itag", (long long)fmtItag);
            if (!fmtSid.empty()) j->set("sid", fmtSid);
            if (cacheMode) j->set("cache", true);
        }
        j->set("status_text", statusText);
        if (!error.empty()) j->set("error", error);
        // v1.2.2: henüz lazy yüklenmemiş geri yüklenen işte GERÇEK satır sayısı
        j->set("lines_total", lines.empty() ? diskLines : (long long)lines.size());
        j->set("file_jsonl", fileJsonl);
        return j;
    }

    // incremental tail: [since, ...) satırları (en fazla limit)
    jt::JsonPtr linesSince(size_t since, size_t limit, std::string* outLines) {
        lazyLoadLines();   // geri yüklenen işlerde diskten ilk erişimde doldur
        std::lock_guard<std::mutex> g(m);
        auto j = jt::Json::mkObj();
        j->set("total", (long long)lines.size());
        size_t n = 0;
        std::string buf;
        for (size_t i = since; i < lines.size() && n < limit; i++, n++) {
            if (outLines) { buf += lines[i]; buf += '\n'; }
        }
        if (outLines) *outLines = buf;
        j->set("returned", (long long)n);
        return j;
    }
};

// ------------------------------------------------------- stdout yakalama
// Sarmalanan CLI araçlarının stdout'unu (transkript --list, beğeni
// sondajı metni) yakalar. Panel sunucusu stdout'a hiç yazmadığından ve
// bu bölüm global mutex'le korunarak tek seferde tek çağrı olduğundan
// güvenlidir.
std::string captureStdout(const std::function<int()>& fn);

// ------------------------------------------------------- JSON argümanlar
inline const jt::Json* P(const jt::Json* j, const char* k) { return j ? j->get(std::string(k)) : nullptr; }
inline std::string PS(const jt::Json* j, const char* k, const std::string& def = "") {
    const jt::Json* v = P(j, k);
    return (v && v->isStr()) ? v->s : def;
}
inline long long PI(const jt::Json* j, const char* k, long long def = 0) {
    const jt::Json* v = P(j, k);
    return (v && v->isNum()) ? v->asInt() : def;
}
inline double PD(const jt::Json* j, const char* k, double def = 0) {
    const jt::Json* v = P(j, k);
    return (v && v->isNum()) ? v->asDbl() : def;
}
inline bool PB(const jt::Json* j, const char* k, bool def = false) {
    const jt::Json* v = P(j, k);
    return v ? v->truthy() : def;
}
inline std::vector<std::string> PList(const jt::Json* j, const char* k) {
    std::vector<std::string> out;
    const jt::Json* v = P(j, k);
    if (!v) return out;
    if (v->isArr()) {
        for (auto& x : v->arr) if (x && x->isStr() && !jt::trim(x->s).empty()) out.push_back(jt::trim(x->s));
    } else if (v->isStr()) {
        for (auto& s : jt::split(v->s, ',')) {
            std::string t = jt::trim(s);
            if (!t.empty()) out.push_back(t);
        }
    }
    return out;
}

// ------- benchmark ortakları (yt_bench.cpp + yt_channel.cpp) -------
// mod tanımı: tek zincir / çoklu / parmak izli / pace'li / VPN'li / kombin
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
// ölçüm sonucu (atomik: paralel işçiler artırır)
struct BenchRun {
    std::atomic<bool> ok{true};
    std::string note;                    // ilk hata notu (mutex'li)
    std::mutex noteM;
    double seconds = 0.0;
    std::atomic<long long> results{0};
    std::atomic<long long> requests{0}, errors{0}, http403{0}, wallSleeps{0};
    double avgLatency = 0.0;
    double perSec() const { return seconds > 0.2 ? results.load() / seconds : 0.0; }
    void fail(const std::string& why) {
        ok = false;
        std::lock_guard<std::mutex> g(noteM);
        if (note.empty()) note = why;
    }
};
void startBenchmarkJob(std::shared_ptr<Job> job);   // ⚡ tüm hız modlarında ölçüm
// kanal iş yükü (yt_channel.cpp): UU pencere tekniği · cfg.threads paralel bölge
void runChannelBench(BenchRun& r, Job& job, const std::string& channel, long long target,
                     const BenchCfg& cfg, const std::string& lang, const std::string& gl,
                     const std::string& proxy);

// ------- iş başlatıcılar (yt_*.cpp tanımlar; main.cpp çağırır) -------
void startSearchJob(std::shared_ptr<Job> job);
void startGodmodScanJob(std::shared_ptr<Job> job);   // v1.6.0: motor taraması
void startGodmodDiscoverJob(std::shared_ptr<Job> job);   // v1.6.2: KEŞİF (konu yazmadan)
void startCommentsJob(std::shared_ptr<Job> job);
void startChannelJob(std::shared_ptr<Job> job);
void startDownloadJob(std::shared_ptr<Job> job);
void startTagScanJob(std::shared_ptr<Job> job);          // v1.8.0: 🏷️ ETİKET taraması

// ------- v1.6.0 GODMOD ENGINE uçları (yt_godmod.cpp) -------
// snapshot (JSONL) → küme eğrileri + P(top %10) + öneriler + bayraklar
jt::JsonPtr godmodAnalyze(const std::string& jsonlPath, int limit);
// iki snapshot → GERÇEK Δviews (ölçüm)
jt::JsonPtr godmodVelocity(const jt::Json* p, const std::string& jobsDirPath);
// jobsDir'deki motor snapshot dosyalarını listele
jt::JsonPtr godmodList(const std::string& jobsDirPath);
jt::JsonPtr godmodDiscover(const std::string& jsonlPath);   // v1.6.2: KEŞİF eylem planı
jt::JsonPtr godmodSelftest();   // v1.6.3: motor sağlaması (sentetik, deterministik)
// v1.6.3: TAHMİN DEFTERİ — "şunu yap" önerisi ölçülebilir tahmine dönüşür;
// DOĞRULA kanıt videoları yeniden ölçer → TUTTU/TUTMADI (şeffaf oran)
jt::JsonPtr godmodLedgerSave(const jt::Json* p, const std::string& jobsDirPath);
jt::JsonPtr godmodLedgerList(const std::string& jobsDirPath);
jt::JsonPtr godmodLedgerDel(const jt::Json* p, const std::string& jobsDirPath);
jt::JsonPtr godmodLedgerVerify(const jt::Json* p, const std::string& jobsDirPath,
                               const std::string& proxy);

// ------- v1.8.0 🏷️ ETİKET MOTORU uçları (yt_tags.cpp) -------
// arama/trend → en iyi N videonun GERÇEK etiketleri (player keywords)
// + şeffaf DEĞER skoru: kullanım% × log10(10+medyan hız) × çeşitlilik
jt::JsonPtr tagScanAnalyze(const std::string& jsonlPath);

// ------- v1.8.0 🤖 AI ANALİZ (yt_ai.cpp) -------
// OpenAI-uyumlu chat/completions vekili (Z.ai GLM / OpenAI / Ollama…).
// ALGORİTMA ölçer, AI yorumlar — panel AI KAPALIYSA da tam çalışır.
jt::JsonPtr aiChat(const std::string& url, const std::string& key,
                   const std::string& model, const std::string& system,
                   const std::string& user, const std::string& proxy,
                   const std::string& questionHint = "");

// ------- v1.5.0 GODMOD oynatıcı altyapısı (yt_download.cpp) -------
// videonun GERÇEK biçim listesi: sid (it<itag> | pq<label>), kalite etiketi,
// yükseklik, sesli mi, yaklaşık boyut — kalite seçici + indirme boyutları
jt::JsonPtr videoFormatsList(const std::string& video, const std::string& proxy);
// canlı akış bilgisi (mime + toplam boyut) — /api/video/stream başlıkları için
jt::JsonPtr streamInfo(const std::string& video, const std::string& sid, const std::string& proxy);
// canlı akış: [start,end] baytlarını sink'e akıt (end<0 = sona dek);
// sink false dönerse istemci koptu demektir → durur
long streamRange(const std::string& video, const std::string& sid, long long start, long long end,
                 const std::function<bool(const char*, size_t)>& sink,
                 const std::string& proxy);
// izledikçe-indir önbellek klasörü (panel_jobs/gcache)
std::string gcacheDir();

// ------- tek atımlık işlemler (yt_wrap_*.cpp / yt_net.cpp tanımlar) -------
jt::JsonPtr videoDataFetch(const std::string& video, const std::string& proxy,
                           const std::string& lang, bool wantThumb);
// 💬 tıklanınca isteğe bağlı yanıt çekme (yt_comments.cpp)
jt::JsonPtr fetchCommentReplies(const std::string& video, const std::string& token,
                                const std::string& parent, long long max,
                                const std::string& lang, const std::string& proxy);
jt::JsonPtr transcriptList(const std::string& video, const std::string& proxy, long timeoutSec);
jt::JsonPtr transcriptFetch(const jt::Json* params);
// v1.2.2: beğenenler sondajı — PANET İÇİNDE çalışır (CLI sarmalama + stdout
// yakalama YOK: Windows'ta çökme kaynağıydı). Aynı 5 ucu yoklar.
jt::JsonPtr likesProbe(const std::vector<std::string>& videos, const std::string& proxy);
// v1.2.2: VPN zinciri tek atımlık test (yt_bench.cpp — VpnGuard up/down)
jt::JsonPtr vpnTest(const std::string& want, const std::string& aiToolsHint);
// v1.5.0: klip kesme (yt_net.cpp) — ffmpeg varsa sunucuda hızlı kes
jt::JsonPtr clipProbe();
jt::JsonPtr clipExport(const std::string& jobOrVidItag, double aSec, double bSec,
                       const std::string& hint);
// v1.5.1: sunucu tarafı TTS + çeviri (yt_tts.cpp)
// Edge Nöral: Azure sinir sesleri WS ile (Tarayıcı Origin engelini aşar)
jt::JsonPtr edgeTts(const std::string& text, const std::string& voice,
                    const std::string& proxy, long timeoutMs);
// Google klasik: translate_tts (client=tw-ob) — her makinede TR dahil
jt::JsonPtr googleTts(const std::string& text, const std::string& lang,
                      const std::string& proxy, long timeoutMs);
// gtx çeviri vekili (anahtar yok; 3 uç yedeği)
jt::JsonPtr translateText(const std::string& text, const std::string& source,
                          const std::string& target, const std::string& proxy,
                          long timeoutMs);
// v1.2.2: VpnGuard bulduğu AI_TOOLS yolunu ayarlara yazar (main.cpp tanımlar)
void saveAiToolsPath(const std::string& path);
jt::JsonPtr ipCheck(const std::string& proxy);
jt::JsonPtr stealthFetch(const std::string& url, const std::string& proxy,
                         const std::string& browser, const std::string& os,
                         const std::string& locale, long timeoutSec);

// ------- benchmark geçmişi (yt_bench.cpp) -------
jt::JsonPtr benchList();                 // panel_jobs/bench_*.json dosyalarının listesi
std::string benchDir();

}  // namespace ytp
