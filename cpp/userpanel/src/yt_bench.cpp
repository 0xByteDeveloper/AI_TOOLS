// yt_bench.cpp — BENCHMARK İŞİ: aynı iş yükünü TÜM hız modlarında koşar,
// her modun hızını ölçer ve karşılaştırma tablosu üretir.
//
// Modlar (kullanıcının AI_TOOLS speedmod evriminden panel uyarlaması):
//   mod_1 temel      — tek zincir, gecikmesiz, Python-parite Chrome UA
//   mod_2 gecikmeli  — istekler arası 0,05 sn (YouTube yumuşatma optimumu)
//   mod_3 çoklu      — 8 paralel zincir (aramada çok pencere, yorumda top+newest)
//   mod_4 parmak izli— 8 zincir + her istekte FARKLI gerçekçi tarayıcı kimliği
//   mod_5 pace'li    — 8 zincir + istek/sn tavanı + 403 duvar uykusu
//   mod_6 VPN'li     — AI_TOOLS VPN zinciri otomatik bağlan → ölç → kapat:
//                      (1) zaten açık yerel proxy (opera 18080 / warp 1080 / hola 18086)
//                      (2) python opera_vpn.py serve  — saf Python, Windows'ta bile
//                      (3) python warp_vpn.py serve   — wireproxy SOCKS5
//                      (4) kurulu warp-cli istemcisi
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
#include <vector>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <csignal>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>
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

// ------------------------------------------------- VPN sağlayıcı zinciri (v2)
// mod_6 artık SADECE warp-cli değil — AI_TOOLS'un ÇALIŞAN VPN'lerini dener:
//   1) yerel : hâlihazırda açık AI_TOOLS VPN proxy'si (yeniden başlatmaz)
//               warp wireproxy SOCKS5 :1080 · opera HTTP :18080 · hola HTTP :18086
//   2) opera : python AI_TOOLS/Net_VPN/opera_vpn.py serve 18080 EU (saf Python)
//   3) warp  : python AI_TOOLS/Net_VPN/warp_vpn.py serve 1080 (wireproxy SOCKS5)
//   4) warp-cli: kurulu resmî Cloudflare istemcisi (sistem geneli yönlendirir)
// İş bitince BİZİM başlattığımız süreç ağacı kapatılır; hazır olanına dokunulmaz.
struct VpnGuard {
    bool ok = false;               // VPN sağlandı mı
    bool weSpawned = false;        // biz başlattık → iş sonunda kapatırız
    std::string provider;          // "yerel-opera" | "opera" | "warp" | "warp-cli" | "yerel-warp"...
    std::string proxy;             // "http://127.0.0.1:18080" | "socks5://127.0.0.1:1080" | "" (warp-cli)
    std::string note;
#ifdef _WIN32
    unsigned long pid = 0;
#else
    pid_t pid = -1;
#endif
    std::function<void(const std::string&)> onLog;   // iş günlüğüne canlı satır
    void log(const std::string& s) { if (onLog) onLog(s); }

    // ---- küçük yardımcılar ----
    static bool fileExists(const std::string& p) {
        if (p.empty()) return false;
        FILE* f = fopen(p.c_str(), "rb");
        if (!f) return false;
        fclose(f);
        return true;
    }
    static std::string tailOfFile(const std::string& path, size_t n = 200) {
        try {
            std::string d = jt::readFile(path);
            if (d.size() > n) d = d.substr(d.size() - n);
            // yeni satırları düzleştir — tablo hücresi tek satır kalsın
            for (auto& c : d) if (c == '\n' || c == '\r') c = ' ';
            return d;
        } catch (...) { return "?"; }
    }
    // localhost TCP sondası (1 sn zaman aşımı); socksGreet=true → SOCKS5 selamı doğrula
    static bool portOpen(int port, bool socksGreet) {
        jt::sock_t fd = socket(AF_INET, SOCK_STREAM, 0);
        if (fd == jt::kInvalidSock) return false;
        struct sockaddr_in a {};
        a.sin_family = AF_INET;
        a.sin_port = htons((unsigned short)port);
        a.sin_addr.s_addr = htonl(0x7F000001);   // 127.0.0.1
        bool conn = false;
#ifdef _WIN32
        u_long nb = 1;
        ioctlsocket(fd, FIONBIO, &nb);
        conn = ::connect(fd, (struct sockaddr*)&a, sizeof a) == 0;
        if (!conn && WSAGetLastError() == WSAEWOULDBLOCK) {
            fd_set w; FD_ZERO(&w); FD_SET(fd, &w);
            struct timeval tv{1, 0};
            if (select(0, nullptr, &w, nullptr, &tv) > 0 && FD_ISSET(fd, &w)) {
                int soerr = 0; socklen_t sl = sizeof soerr;
                if (getsockopt(fd, SOL_SOCKET, SO_ERROR, (char*)&soerr, &sl) == 0 && soerr == 0)
                    conn = true;
            }
        }
        if (conn) { u_long zero = 0; ioctlsocket(fd, FIONBIO, &zero); }
#else
        int fl = fcntl(fd, F_GETFL, 0);
        fcntl(fd, F_SETFL, fl | O_NONBLOCK);
        int rc = ::connect(fd, (struct sockaddr*)&a, sizeof a);
        if (rc == 0) conn = true;
        else if (errno == EINPROGRESS) {
            struct pollfd p{fd, POLLOUT, 0};
            if (poll(&p, 1, 1000) > 0 && (p.revents & POLLOUT)) {
                int soerr = 0; socklen_t sl = sizeof soerr;
                if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &soerr, &sl) == 0 && soerr == 0)
                    conn = true;
            }
        }
        fcntl(fd, F_SETFL, fl);
#endif
        if (!conn) { jt::sockClose(fd); return false; }
        if (!socksGreet) { jt::sockClose(fd); return true; }
        // SOCKS5 selamı: 05 01 00 → 05 00 (gerçekten SOCKS5 sunucusu mu?)
        unsigned char greet[3] = {5, 1, 0};
        bool isSocks = false;
        if (jt::sockSend(fd, (const char*)greet, 3) == 3) {
            unsigned char gr[2] = {0, 0};
            int got = 0;
            while (got < 2) {
                int n = jt::sockRecv(fd, (char*)gr + got, 2 - got);
                if (n <= 0) break;
                got += n;
            }
            isSocks = got == 2 && gr[0] == 5 && gr[1] == 0;
        }
        jt::sockClose(fd);
        return isSocks;
    }
    bool waitPort(int port, bool socksGreet, double seconds) {
        for (double t = 0.0; t < seconds; t += 0.5) {
            if (portOpen(port, socksGreet)) return true;
            jt::sleepSec(0.5);
        }
        return false;
    }
    // AI_TOOLS kökü (v1.2.2 — çok daha geniş arama; kullanıcı raporu:
    // "AI_TOOLS klasörü bulunamadı" idi ama klasör kullanıcıda mevcuttu):
    //   0) ipucu normalleştirme — tırnak/at, Net_VPN ya da opera_vpn.py'ye
    //      işaret ediyorsa köke çık, AI_TOOLS-main gibi adları kabul et
    //   1) ortam değişkeni AI_TOOLS_DIR
    //   2) exe'nin üst klasörleri (exe AI_TOOLS içindeyse bulunur — 8 seviye)
    //   3) exe çevresi + USERPROFILE klasikleri
    //   4) Windows: TÜM diskler (C:..) sığ tarama — AI_TOOLS, Users/*, Masaüstü,
    //      İndirilenler, Belgeler (+ OneDrive) — bulununca ayara YAZILIR
    static std::string normDir(std::string p) {
        while (!p.empty() && (p.back() == '/' || p.back() == '\\')) p.pop_back();
        return p;
    }
    static std::string findAiTools(const std::string& hintIn) {
        auto dirOk = [](const std::string& d) {
            std::string p = normDir(d);
            if (p.empty()) return false;
            return fileExists(p + "/Net_VPN/opera_vpn.py") || fileExists(p + "/Net_VPN/warp_vpn.py");
        };
        auto normHint = [&](std::string h) -> std::string {
            h = jt::trim(h);
            // tırnakları at (sürükle-bırak kopyaları tırnakla gelir)
            while (!h.empty() && (h.front() == '"' || h.front() == '\'')) h.erase(h.begin());
            while (!h.empty() && (h.back() == '"' || h.back() == '\'')) h.pop_back();
            h = normDir(h);
            if (h.empty()) return "";
            // doğrudan dosya verilmişse (opera_vpn.py) → üst-üst klasör
            if (jt::contains(jt::toLower(h), "opera_vpn.py") || jt::contains(jt::toLower(h), "warp_vpn.py")) {
                for (int i = 0; i < 3; i++) {
                    size_t cut = std::max(h.rfind('/'), h.rfind('\\'));
                    if (cut == std::string::npos) break;
                    h = normDir(h.substr(0, cut));
                    if (dirOk(h)) return h;
                }
                h = normDir(hintIn);   // dosya yolu kök vermedi — akış aşağı devam
            }
            if (dirOk(h)) return h;
            // .../Net_VPN ile bitiyorsa bir üst
            std::string low = jt::toLower(h);
            if (low.size() >= 8 && low.substr(low.size() - 8) == "/net_vpn") {
                h = normDir(h.substr(0, low.size() - 8));
                if (dirOk(h)) return h;
            }
            // .../AI_TOOLS-main, /ai_tools, /AI_TOOLS(2) gibi: kendisi klasör adı olabilir
            return "";
        };
        // 0) kullanıcı ipucu (en güçlü sinyal)
        {
            std::string h = normHint(hintIn);
            if (!h.empty()) return h;
        }
        // 1) ortam değişkeni
        if (const char* env = getenv("AI_TOOLS_DIR")) {
            std::string h = normHint(env);
            if (!h.empty()) return h;
        }
        // 2) exe'nin üst klasörleri — panel AI_TOOLS içinde bir yerdeyse
        {
            std::string d = normDir(exeDir());
            for (int i = 0; i < 8 && !d.empty(); i++) {
                if (dirOk(d)) return d;
                size_t cut = std::max(d.rfind('/'), d.rfind('\\'));
                if (cut == std::string::npos) break;
                d = normDir(d.substr(0, cut));
            }
        }
        // 3) klasik yerler
        std::string e = exeDir();
        std::vector<std::string> cands = {
            e + "/AI_TOOLS", e + "/../AI_TOOLS", e + "/../../AI_TOOLS", e + "/../../../AI_TOOLS",
            e + "/../..", e + "/..",
        };
#ifdef _WIN32
        std::string prof = getenv("USERPROFILE") ? getenv("USERPROFILE") : "";
        if (!prof.empty()) {
            for (const char* sub : {"", "/Desktop", "/Downloads", "/Documents",
                                     "/OneDrive/Desktop", "/OneDrive/Documents", "/OneDrive/Masaüstü"}) {
                cands.push_back(prof + sub);                          // kendisi AI_TOOLS ise
                cands.push_back(prof + sub + "/AI_TOOLS");
                cands.push_back(prof + sub + "/AI_TOOLS-main");
                cands.push_back(prof + sub + "/ai_tools");
            }
        }
        cands.push_back("C:/AI_TOOLS");
        cands.push_back("D:/AI_TOOLS");
#else
        cands.push_back(std::string(getenv("HOME") ? getenv("HOME") : "/root") + "/AI_TOOLS");
#endif
        for (auto& c : cands) {
            std::string p = normDir(c);
            if (dirOk(p)) return p;
        }
        // 4) Windows: tüm disklerde sığ tarama (sabit + çıkarılabilir)
#ifdef _WIN32
        {
            char drives[256];
            DWORD n = GetLogicalDriveStringsA(sizeof drives, drives);
            for (DWORD i = 0; i < n && i < sizeof drives;) {
                std::string drv(drives + i);
                i += drv.size() + 1;
                UINT t = GetDriveTypeA(drv.c_str());
                if (t != DRIVE_FIXED && t != DRIVE_REMOTE && t != DRIVE_UNKNOWN) continue;
                std::string root = normDir(drv);   // "C:"
                // disk kökü + Users/* klasikleri
                std::vector<std::string> dc = {root + "/AI_TOOLS", root + "/ai_tools", root + "/AI_TOOLS-main"};
                for (auto& c : dc) if (dirOk(normDir(c))) return normDir(c);
                // Users/<herkes>/{Desktop,Downloads,Documents,OneDrive/...}/AI_TOOLS*
                std::string users = root + "/Users";
                WIN32_FIND_DATAA fd;
                HANDLE h = FindFirstFileA((users + "\\*").c_str(), &fd);
                if (h != INVALID_HANDLE_VALUE) {
                    do {
                        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                            std::string un(fd.cFileName);
                            if (un == "." || un == ".." || un.size() < 2) continue;
                            for (const char* sub : {"", "/Desktop", "/Downloads", "/Documents",
                                                     "/OneDrive/Desktop", "/OneDrive/Documents"}) {
                                std::string base = users + "/" + un + sub;
                                if (dirOk(base)) return base;
                                if (dirOk(base + "/AI_TOOLS")) return base + "/AI_TOOLS";
                                if (dirOk(base + "/AI_TOOLS-main")) return base + "/AI_TOOLS-main";
                            }
                        }
                    } while (FindNextFileA(h, &fd));
                    FindClose(h);
                }
            }
        }
#endif
        return "";
    }
    // python yorumlayıcısı: python → py -3 → python3 (çıktısında "python" geçen ilk)
    static std::string pythonCmd() {
        static std::string cached;   // "-" = bulunamadı işareti
        if (!cached.empty()) return cached == "-" ? "" : cached;
        struct { const char* cmd; const char* test; } cands[] = {
            {"python", "python --version"}, {"py -3", "py -3 --version"},
            {"python3", "python3 --version"},
        };
        for (auto& c : cands) {
            std::string out = toLower(runCapture(std::string(c.test) + " 2>&1"));
            if (contains(out, "python")) { cached = c.cmd; return cached; }
        }
        cached = "-";
        return "";
    }
    // arka plan süreci (ayrık + günlük dosyasına yönlendirilmiş); pid saklanır
    bool spawnBg(const std::string& fullCmd, const std::string& logPath) {
#ifdef _WIN32
        SECURITY_ATTRIBUTES sa{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};   // tanıtıcı kalıtımı
        HANDLE hLog = CreateFileA(logPath.c_str(), GENERIC_WRITE,
                                  FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                                  CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hLog == INVALID_HANDLE_VALUE) return false;
        STARTUPINFOA si{};
        si.cb = sizeof si;
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdOutput = hLog;
        si.hStdError = hLog;
        PROCESS_INFORMATION pi{};
        std::string cl = "cmd.exe /c " + fullCmd;   // PATH'ten python; /T ağaç kapatma için
        std::vector<char> buf(cl.begin(), cl.end());
        buf.push_back('\0');
        BOOL w = CreateProcessA(nullptr, buf.data(), nullptr, nullptr, TRUE,
                                 DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP,
                                 nullptr, nullptr, &si, &pi);
        CloseHandle(hLog);          // çocuk kalıtsal kopyayı tutar
        if (!w) return false;
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        pid = pi.dwProcessId;
        return true;
#else
        pid_t p = fork();
        if (p < 0) return false;
        if (p == 0) {
            setsid();   // oturum lideri → kill(-pid) tüm ağacı (python+wireproxy) kapatır
            std::string sh = fullCmd + " >>'" + logPath + "' 2>&1";
            execl("/bin/sh", "sh", "-c", sh.c_str(), (char*)nullptr);
            _exit(127);
        }
        pid = p;
        return true;
#endif
    }
    // bizim başlattığımız süreci ağacıyla kapat
    void down() {
        if (!weSpawned || !pidValid()) { weSpawned = false; return; }
        log("[" + provider + "] VPN süreci kapatılıyor…");
#ifdef _WIN32
        system(("taskkill /PID " + std::to_string(pid) + " /T /F >nul 2>&1").c_str());
        pid = 0;
#else
        kill(-pid, SIGTERM);
        for (int i = 0; i < 10; i++) {
            jt::sleepSec(0.1);
            if (kill(-pid, 0) != 0) { pid = -1; weSpawned = false; return; }
        }
        kill(-pid, SIGKILL);
        pid = -1;
#endif
        weSpawned = false;
    }
    bool pidValid() const {
#ifdef _WIN32
        return pid != 0;
#else
        return pid > 0;
#endif
    }

    // ---- çıkış IP'si proxy üzerinden (yoksa doğrudan) ----
    static std::string exitIp(const std::string& viaProxy) {
        auto ic = ipCheck(viaProxy);
        if (ic && ic->get("ok") && ic->get("ok")->truthy()) {
            const jt::Json* info = ic->get("info");
            std::string ip = info ? jt::S(info->get("ip")) : "";
            if (!ip.empty()) return ip;
        }
        return "?";
    }

    // ---- ANA ZİNCİR: sağlayıcı sırayla denenir, ilk çalışan kazanır ----
    // want: auto | opera | warp | warp-cli | off
    bool up(const std::string& want, const std::string& aiToolsHint) {
        if (want == "off") {
            note = "VPN kapalı seçildi — VPN'siz ölçüldü";
            return false;
        }
        std::vector<std::string> why;   // neden başarısız — nota birleşik girer
        auto pushWhy = [&](const std::string& s) { why.push_back(s); log("VPN: " + s); };

        // 1) hâlihazırda açık yerel AI_TOOLS VPN proxy'si → yeniden başlatma!
        struct LocalP { const char* proxy; const char* name; int port; bool socks; };
        std::vector<LocalP> locals;
        if (want == "auto" || want == "opera")
            locals.push_back({"http://127.0.0.1:18080", "opera", 18080, false});
        if (want == "auto" || want == "warp")
            locals.push_back({"socks5://127.0.0.1:1080", "warp", 1080, true});
        if (want == "auto")
            locals.push_back({"http://127.0.0.1:18086", "hola", 18086, false});
        for (auto& lp : locals) {
            if (!portOpen(lp.port, lp.socks)) continue;
            log("[" + std::string(lp.name) + "] yerel proxy :" + std::to_string(lp.port) +
                " açık — çıkış doğrulanıyor…");
            std::string ip = exitIp(lp.proxy);
            if (ip != "?") {
                ok = true;
                provider = std::string("yerel-") + lp.name;
                proxy = lp.proxy;
                note = std::string("zaten açık ") + lp.name + " VPN proxy'si kullanıldı (çıkış " +
                        ip + ", " + lp.proxy + ") — kapatılmadı";
                log("[" + provider + "] " + note);
                return true;
            }
            pushWhy(std::string(lp.name) + " port açık ama proxy yanıt vermiyor");
        }

        // 2) kurulu resmî warp-cli istemcisi
        if (want == "auto" || want == "warp-cli") {
            std::string st = toLower(runCapture("warp-cli --accept-tos status 2>&1"));
            if (st.empty()) st = toLower(runCapture("warp-cli status 2>&1"));
            if (contains(st, "connected") || contains(st, "disconnected")) {
                bool wasConn = contains(st, "connected") && !contains(st, "disconnected");
                if (wasConn) {
                    ok = true;
                    provider = "warp-cli";
                    proxy = "";   // sistem geneli yönlendirir — istekler doğrudan gider
                    note = "warp-cli zaten bağlıydı — sistem VPN'i üzerinden ölçüldü";
                    log("[warp-cli] zaten bağlı");
                    return true;
                }
                runCapture("warp-cli --accept-tos connect 2>&1 || warp-cli connect 2>&1");
                for (int i = 0; i < 24; i++) {
                    jt::sleepSec(1.0);
                    std::string s2 = toLower(runCapture("warp-cli --accept-tos status 2>&1"));
                    if (contains(s2, "connected") && !contains(s2, "disconnected")) {
                        ok = true;
                        provider = "warp-cli";
                        weSpawned = true;   // biz bağladık → iş sonunda disconnect
                        proxy = "";
                        note = "warp-cli bağlandı — iş sonunda eski haline döndürülecek";
                        log("[warp-cli] bağlandı");
                        return true;
                    }
                }
                pushWhy("warp-cli: 24 sn'de bağlanamadı");
            } else {
                pushWhy("warp-cli kurulu değil");
            }
        }

        // 3) AI_TOOLS Python VPN'leri: opera (her yerde) → warp (wireproxy)
        std::string aiTools = findAiTools(aiToolsHint);
        // v1.2.2: arama bulduysa yolu HATIRLA — kullanıcı bir daha girmesin
        if (!aiTools.empty()) {
            saveAiToolsPath(aiTools);
            log("[vpn] AI_TOOLS bulundu: " + aiTools + " — ayarlara kaydedildi");
        }
        std::string py = pythonCmd();
        auto spawnServe = [&](const char* pname, const std::string& script,
                              const std::string& scriptArgs, const char* proxyStr, int port,
                              bool socks, double waitSec, const char* credFile,
                              const char* credHint) -> bool {
            if (aiTools.empty()) {
                pushWhy(std::string(pname) +
                        ": AI_TOOLS klasörü bulunamadı — tam yolu Benchmark sekmesindeki "
                        "'AI_TOOLS klasörü' alanına yaz (ör. C:\\Users\\senn\\Downloads\\AI_TOOLS); "
                        "bir kez girilince hatırlanır");
                return false;
            }
            if (py.empty()) {
                pushWhy(std::string(pname) + ": python bulunamadı (python / py -3 / python3)");
                return false;
            }
            if (!fileExists(aiTools + "/Net_VPN/" + credFile)) {
                pushWhy(std::string(pname) + ": Net_VPN/" + credFile + " yok — önce bir kez: " +
                        std::string(credHint));
                return false;
            }
            std::string lg = jobsDir() + "/vpn_" + pname + ".log";
            log("[" + std::string(pname) + "] python " + script + " " + scriptArgs +
                " başlatılıyor…");
            // betik YOLU tırnak içinde, ARGÜMANLAR dışında (boşluklu yollar için)
            std::string cmd = py + " \"" + aiTools + "/Net_VPN/" + script + "\" " + scriptArgs;
            if (!spawnBg(cmd, lg)) {
                pushWhy(std::string(pname) + ": süreç başlatılamadı");
                return false;
            }
            weSpawned = true;   // süreç bizim — artık her başarısızlıkta down() kapatır
            provider = pname;
            if (!waitPort(port, socks, waitSec)) {
                pushWhy(std::string(pname) + ": port :" + std::to_string(port) + " " +
                        std::to_string((long long)waitSec) + " sn'de açılmadı — log: " +
                        tailOfFile(lg));
                down();
                return false;
            }
            // wireproxy el sıkışması TEMBEL (veri akınca başlar) → birkaç deneme
            std::string ip = "?";
            for (int i = 0; i < 8 && ip == "?"; i++) {
                ip = exitIp(proxyStr);
                if (ip == "?") jt::sleepSec(2.0);
            }
            if (ip == "?") {
                pushWhy(std::string(pname) + ": proxy açıldı ama çıkış IP doğrulanamadı — log: " +
                        tailOfFile(lg));
                down();
                return false;
            }
            ok = true;
            proxy = proxyStr;
            note = std::string(pname) + " VPN bağlandı (çıkış " + ip +
                   ") — iş sonunda otomatik kapatılacak";
            log("[" + std::string(pname) + "] hazır — çıkış IP " + ip);
            return true;
        };
        if ((want == "auto" || want == "opera") &&
            spawnServe("opera", "opera_vpn.py", "serve 18080 EU", "http://127.0.0.1:18080",
                       18080, false, 60.0, "opera_creds.json",
                       "python opera_vpn.py register"))
            return true;
        // ilk çalıştırmada wireproxy'yi KENDISI indirir (Windows dahil) — cömert bekle
        if ((want == "auto" || want == "warp") &&
            spawnServe("warp", "warp_vpn.py", "serve 1080", "socks5://127.0.0.1:1080",
                       1080, true, 150.0, "warp_session.json",
                       "python warp_vpn.py register"))
            return true;

        note = "VPN sağlanamadı: " + [&] {
            std::string s;
            for (auto& w : why) { if (!s.empty()) s += " · "; s += w; }
            return s;
        }();
        return false;
    }
};

// ---------------------------------------------------------- mod tanımları
// (BenchCfg/BenchRun panel_core.hpp'te — yt_channel.cpp kanal iş yükü de kullanır)
static std::vector<BenchCfg> benchModes() {
    return {
        {"mod_1", "temel",       "tek zincir · gecikmesiz · parite UA",              1, 0.0,  false, 0,   0,  false},
        {"mod_2", "gecikmeli",   "tek zincir · 0,05 sn aralık (yumuşatma optimumu)", 1, 0.05, false, 0,   0,  false},
        {"mod_3", "çoklu",       "8 paralel zincir",                                 8, 0.0,  false, 0,   0,  false},
        {"mod_4", "parmak izli", "8 zincir · her istekte farklı tarayıcı kimliği",   8, 0.0,  true,  0,   0,  false},
        {"mod_5", "pace'li",     "8 zincir · 10 istek/sn tavanı + 403 uykusu",        8, 0.0,  false, 10,  20, false},
        {"mod_6", "VPN'li",      "AI_TOOLS VPN otomatik (opera/warp/warp-cli) → ölç → kapat", 8, 0.0, false, 0, 0, true},
        {"mod_7", "kombin",      "parmak izi + 8 zincir + 15/sn pace",               8, 0.0,  true,  15,  0,  false},
    };
}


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
    // sayfa yürüyücüsü — yt_comments.cpp parsePage ile birebir: YALNIZ yorum
    // bölümünün continuationItems öğeleri (derin arama YOK — derin arama
    // öneri/watch-next bölümünün anahtarını çalıp zinciri saptırıyordu)
    auto walkCommentItems = [&](const jt::Json* d, const std::function<void(const jt::Json*)>& fn) {
        const jt::Json* eps = d->get("onResponseReceivedEndpoints");
        if (!eps || !eps->isArr()) return;
        for (auto& epV : eps->arr) {
            const jt::Json* ep = epV.get();
            for (const char* cmdName : {"reloadContinuationItemsCommand", "appendContinuationItemsCommand", "appendContinuationItemsAction"}) {
                const jt::Json* cmd = ep->get(cmdName);
                if (!cmd) continue;
                const jt::Json* cis = cmd->get("continuationItems");
                if (!cis || !cis->isArr()) continue;
                for (auto& itV : cis->arr) fn(itV.get());
            }
        }
    };
    // yanıttaki ÜST yorumları say — ESKİ (commentThreadRenderer) ve YENİ
    // (commentViewModel) format birlikte; anahtar (commentKey/sharedKey) ile
    // TEKİLLEŞTİRİLİR — gerçek işin total'iyle birebir karşılaştırılabilir
    std::function<void(const jt::Json*, std::set<std::string>&)> countThreads =
        [&](const jt::Json* d, std::set<std::string>& keys) {
            walkCommentItems(d, [&](const jt::Json* it) {
                const jt::Json* tr = it->get("commentThreadRenderer");
                const jt::Json* vm = tr ? tr->get("commentViewModel") : it->get("commentViewModel");
                if (!vm || !vm->isObj()) return;
                std::string key = jt::S(jt::Jp(vm, "commentKey"));
                if (key.empty()) key = jt::S(jt::Jp(vm, "sharedKey"));
                if (key.empty()) key = "_anon_" + std::to_string((size_t)vm);
                keys.insert(key);
            });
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

    // zincirler arası TEKİL yorum anahtarları (newest+top örtüşebilir) —
    // gerçek işin total'iyle birebir sayım bu sayede
    std::mutex uniqM;
    std::set<std::string> uniqKeys;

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
            long long before = 0;
            {
                std::lock_guard<std::mutex> g(uniqM);
                before = (long long)uniqKeys.size();
            }
            countThreads(d.get(), uniqKeys);
            long long added = 0;
            {
                std::lock_guard<std::mutex> g(uniqM);
                added = (long long)uniqKeys.size() - before;
            }
            if (added == 0) {
                empty++;
                if (empty >= 2) break;
                jt::sleepSec(1.0);
                continue;
            }
            empty = 0;
            r.results += added;
            if (target > 0 && r.results.load() >= target) return;
            // sonraki sayfa anahtarı — YALNIZ yorum bölümünün öğelerinden
            // (parsePage ile birebir): continuationEndpoint · yeni format "Daha fazla" düğmesi
            std::string next;
            walkCommentItems(d.get(), [&](const jt::Json* it) {
                if (!next.empty()) return;
                const jt::Json* cir = it->get("continuationItemRenderer");
                if (!cir) return;
                const jt::Json* t = jt::Jp(cir, "continuationEndpoint", "continuationCommand", "token");
                if (!t || !t->isStr())
                    t = jt::Jp(cir, "button", "buttonRenderer", "command", "continuationCommand", "token");
                if (t && t->isStr()) next = t->s;
            });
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
    if (workload != "search" && workload != "comments" && workload != "channel")
        workload = "search";
    std::string query = PS(p, "query");
    std::string video = PS(p, "video");
    std::string channel = PS(p, "channel");
    long long target = std::max(1LL, PI(p, "target", workload == "comments" ? 300 : 120));
    std::string lang = PS(p, "lang", "tr");
    std::string gl = PS(p, "gl", "TR");
    std::string proxy = PS(p, "proxy");
    std::string vpnProvider = PS(p, "vpn_provider", "auto");   // auto|opera|warp|warp-cli|off
    std::string aiTools = PS(p, "ai_tools");                   // boş = otomatik bul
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
    if (workload == "channel" && channel.empty()) {
        std::lock_guard<std::mutex> g(j.m);
        j.error = "kanal yok (URL / @kullanıcı / kanal ID)";
        j.setState(JobState::Error);
        return;
    }
    j.maxTarget = 0;
    {
        std::lock_guard<std::mutex> g(j.m);
        j.statusText = "benchmark başlıyor — " + std::to_string(want.size()) + " mod";
    }
    j.log("benchmark işi başladı — iş yükü: " + workload +
          (workload == "search" ? " '" + query + "'" :
           workload == "comments" ? " " + video : " kanal " + channel) +
          ", hedef " + std::to_string(target) + ", modlar: " +
          [&]{ std::string s; for (auto& w : want) { if (!s.empty()) s += ", "; s += w; } return s; }());

    j.threads.emplace_back([job, workload, query, video, channel, target, lang, gl, proxy,
                            vpnProvider, aiTools, want, all]() mutable {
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

            // ---- mod_6: AI_TOOLS VPN zinciri (opera/warp/warp-cli) otomatik ----
            VpnGuard vpn;
            vpn.onLog = [&jb](const std::string& s) { jb.log(s); };
            std::string runProxy = proxy;   // iş seviyesi genel proxy (mod_6'da VPN proxy'si yerini alır)
            std::string ipNote;
            if (cfg.vpn) {
                std::string ipBefore = VpnGuard::exitIp("");
                if (vpn.up(vpnProvider, aiTools)) {
                    if (!vpn.proxy.empty()) runProxy = vpn.proxy;
                    std::string ipAfter = VpnGuard::exitIp(vpn.proxy);
                    ipNote = vpn.provider + ": " + ipBefore + " → " + ipAfter +
                             " (" + vpn.note + ")";
                } else {
                    ipNote = vpn.note;
                    if (!runProxy.empty()) ipNote += " — genel proxy ile ölçülüyor";
                }
            }

            BenchRun run;
            try {
                if (workload == "search")
                    runSearchBench(run, jb, cfg, query, target, lang, gl, runProxy);
                else if (workload == "comments")
                    runCommentsBench(run, jb, cfg, video, target, lang, runProxy);
                else
                    runChannelBench(run, jb, channel, target, cfg, lang, gl, runProxy);
            } catch (std::exception& e) {
                run.fail(e.what());
            }
            vpn.down();

            // sonuç satırı — panelde canlı tablo olarak akar
            auto line = jt::Json::mkObj();
            line->set("kind", "bench_mode");
            line->set("mode", cfg.id);
            line->set("name", cfg.name);
            line->set("desc", cfg.desc);
            line->set("ok", run.ok.load());
            line->set("seconds", (double)((long long)(run.seconds * 100)) / 100.0);
            line->set("results", run.results.load());
            line->set("requests", run.requests.load());
            line->set("per_sec", (double)((long long)(run.perSec() * 10)) / 10.0);
            line->set("avg_latency", run.avgLatency > 0 ? (double)((long long)(run.avgLatency * 10000)) / 10000.0 : 0.0);
            line->set("errors", run.errors.load());
            line->set("http403", run.http403.load());
            line->set("wall_sleeps", run.wallSleeps.load());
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
            // v1.2.2: her mod bitince meta diske — panel çakılırsa bile biten
            // modlar İşler listesinde gerçek sayıyla geri gelir
            {
                std::lock_guard<std::mutex> g(jb.m);
                jb.statusText = "mod " + std::to_string(mi) + "/" + std::to_string(want.size()) +
                                " bitti: " + cfg.name;
            }
            jb.saveMeta();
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
            else if (workload == "comments") sum->set("video", video);
            else sum->set("channel", channel);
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

// v1.2.2: VPN zincirini tek atımlık test — Benchmark sekmesindeki düğme:
// bağlan → IP önce/sonra → kapat. Benchmark koşmadan VPN'i doğrulamaya yarar.
jt::JsonPtr vpnTest(const std::string& want, const std::string& aiToolsHint) {
    auto j = jt::Json::mkObj();
    j->set("ok", true);
    std::string ipBefore = VpnGuard::exitIp("");
    VpnGuard vpn;
    std::vector<std::string> logLines;
    vpn.onLog = [&](const std::string& s) { logLines.push_back(s); };
    bool up = vpn.up(want.empty() ? "auto" : want, aiToolsHint);
    std::string ipAfter = up ? VpnGuard::exitIp(vpn.proxy) : ipBefore;
    j->set("up", up);
    j->set("provider", up ? vpn.provider : "");
    j->set("proxy", up ? vpn.proxy : "");
    j->set("ip_before", ipBefore);
    j->set("ip_after", ipAfter);
    j->set("note", vpn.note);
    auto lg = jt::Json::mkArr();
    for (auto& l : logLines) lg->push(jt::Json::mkStr(l));
    j->set("log", std::move(lg));
    if (up) vpn.down();   // bizim başlattığımızsa kapat; hazır olanına dokunmaz
    return j;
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
            e->set("channel", jt::S(d->get("channel")));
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
