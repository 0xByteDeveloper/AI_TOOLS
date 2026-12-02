// httpx.hpp — libcurl tabanli keep-alive HTTP istemcisi (AI_TOOLS C++ portu).
// Python http.client (kalici baglanti, HTTP/1.1) davranisini birebir taklit eder:
//   - thread basina TEK easy handle -> baglanti yeniden kullanilir (keep-alive)
//   - HTTP/1.1 zorlanir, gzip acilir, UA/Content-Type Python ile ayni
//   - 429 ayri (exponential backoff), diger hatalar ayri backoff
//   - Pace: kuresel istek/sn tavani (process ici mutex'li)
#pragma once
#include <curl/curl.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include "json.hpp"

namespace jt {

inline double nowSec() {
    using namespace std::chrono;
    return duration_cast<duration<double>>(steady_clock::now().time_since_epoch()).count();
}
inline void sleepSec(double s) {
    if (s <= 0) return;
    std::this_thread::sleep_for(std::chrono::duration<double>(s));
}

struct CurlInit {
    CurlInit() { curl_global_init(CURL_GLOBAL_DEFAULT); }
    ~CurlInit() { curl_global_cleanup(); }
};

// ---- HTTP hatalari (Python HttpError / _Http429 / _Http403 karsiligi) ----
struct HttpError : std::runtime_error {
    long code;
    HttpError(long c, const std::string& d = "") : std::runtime_error("HTTP " + std::to_string(c) + (d.empty() ? "" : " " + d)), code(c) {}
};
struct Http429 : std::runtime_error { Http429() : std::runtime_error("HTTP 429") {} };
struct Http403 : std::runtime_error { Http403() : std::runtime_error("HTTP 403") {} };

// ---- Istatistik (atomik sayaclar; gecikme ortalamasi mutex'li) ----
struct HttpStats {
    std::atomic<long> requests{0}, errors{0}, throttled{0}, reconnects{0}, http403{0};
    std::atomic<long> pages{0}, empty{0}, wall_sleeps{0}, windows_done{0},
                     windows_nat_end{0}, windows_403{0};
    std::mutex latM;
    double latSum = 0.0;
    long latN = 0;
    void addLatency(double dt) { std::lock_guard<std::mutex> g(latM); latSum += dt; latN++; }
    double latAvg() const { return latN ? latSum / latN : 0.0; }
};

// ---- Kuresel hiz tavani (Pace) ----
struct Pace {
    double rate;          // istek/sn; 0 = sinirsiz
    std::mutex m;
    double nextT = nowSec();
    explicit Pace(double r) : rate(r > 0 ? r : 0.0) {}
    void acquire() {
        if (rate <= 0) return;
        while (true) {
            double w;
            {
                std::lock_guard<std::mutex> g(m);
                double now = nowSec();
                if (now >= nextT) { nextT = now + 1.0 / rate; return; }
                w = nextT - now;
            }
            sleepSec(std::min(w, 0.25));
        }
    }
};

// ---- Keep-alive istemci: thread basina bir adet ----
class HttpClient {
public:
    HttpClient(const std::string& host, HttpStats* st = nullptr, Pace* pace = nullptr,
               const std::string& ua = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                                       "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36",
               long timeoutMs = 25000, const std::string& proxy = "")
        : host_(host), stats_(st), pace_(pace), ua_(ua), timeoutMs_(timeoutMs), proxy_(proxy) {
        curl_ = curl_easy_init();
        if (!curl_) throw std::runtime_error("curl_easy_init basarisiz");
    }
    ~HttpClient() { if (curl_) curl_easy_cleanup(curl_); }

    // POST (govde hazir JSON stringi). 200 != -> HttpError throw; 429 -> Http429.
    jt::JsonPtr post(const std::string& path, const std::string& body, int retries = 3) {
        std::string lastErr;
        for (int attempt = 0; attempt <= retries; attempt++) {
            if (pace_) pace_->acquire();
            try {
                return doRequest(path, body);
            } catch (Http429& e) {
                lastErr = e.what();
                if (stats_) stats_->throttled++;
                if (attempt >= retries) throw;
                sleepSec(std::min(1.5 * std::pow(2, attempt), 30.0));
            } catch (HttpError& e) {  // 403 dahil diger HTTP hatalari
                lastErr = e.what();
                if (e.code == 403) throw;   // 403: duvar — cagrigan (wall-sleep) karar verir
                if (stats_) stats_->errors++;
                if (attempt >= retries) throw;
                sleepSec(std::min(1.0 * std::pow(2, attempt), 20.0));
            } catch (std::exception& e) {
                lastErr = e.what();
                if (stats_) stats_->errors++;
                if (attempt >= retries) throw;
                sleepSec(std::min(1.0 * std::pow(2, attempt), 20.0));
            }
        }
        throw std::runtime_error(lastErr);
    }
    // kolaylik: JSON agacindan govde kurup POST
    jt::JsonPtr post(const std::string& path, const jt::Json& body, int retries = 3) {
        return post(path, body.dumps(), retries);
    }

    // Ham GET (transkript URL'leri, oembed, piped...) — dizi [kod, govde] dondurur
    std::pair<long, std::string> get(const std::string& url, long timeoutMs = 25000) {
        std::string buf;
        curl_easy_reset(curl_);
        curl_easy_setopt(curl_, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl_, CURLOPT_HTTP_VERSION, (long)CURL_HTTP_VERSION_1_1);
        curl_easy_setopt(curl_, CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(curl_, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl_, CURLOPT_ACCEPT_ENCODING, "gzip");
        curl_easy_setopt(curl_, CURLOPT_USERAGENT, ua_.c_str());
        curl_easy_setopt(curl_, CURLOPT_TIMEOUT_MS, timeoutMs);
        curl_easy_setopt(curl_, CURLOPT_CONNECTTIMEOUT_MS, timeoutMs_);
        curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, &writeCb);
        curl_easy_setopt(curl_, CURLOPT_WRITEDATA, &buf);
        if (!proxy_.empty()) {
            curl_easy_setopt(curl_, CURLOPT_PROXY, proxy_.c_str());
            curl_easy_setopt(curl_, CURLOPT_PROXYTYPE, (long)CURLPROXY_HTTP);
        }
        CURLcode rc = curl_easy_perform(curl_);
        if (rc != CURLE_OK) throw std::runtime_error(std::string("curl: ") + curl_easy_strerror(rc));
        long code = 0;
        curl_easy_getinfo(curl_, CURLINFO_RESPONSE_CODE, &code);
        return {code, std::move(buf)};
    }

private:
    jt::JsonPtr doRequest(const std::string& path, const std::string& body) {
        std::string buf;
        buf.reserve(body.size() + 1024);
        curl_easy_reset(curl_);
        curl_easy_setopt(curl_, CURLOPT_URL, (host_ + path).c_str());
        curl_easy_setopt(curl_, CURLOPT_HTTP_VERSION, (long)CURL_HTTP_VERSION_1_1);  // python http.client ile ayni
        curl_easy_setopt(curl_, CURLOPT_NOSIGNAL, 1L);                              // cok thread guvenli
        curl_easy_setopt(curl_, CURLOPT_POST, 1L);
        curl_easy_setopt(curl_, CURLOPT_POSTFIELDS, body.c_str());
        curl_easy_setopt(curl_, CURLOPT_POSTFIELDSIZE, (long)body.size());
        curl_easy_setopt(curl_, CURLOPT_ACCEPT_ENCODING, "gzip");
        curl_easy_setopt(curl_, CURLOPT_TIMEOUT_MS, timeoutMs_);
        curl_easy_setopt(curl_, CURLOPT_CONNECTTIMEOUT_MS, timeoutMs_);
        curl_easy_setopt(curl_, CURLOPT_TCP_KEEPALIVE, 1L);
        curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, &writeCb);
        curl_easy_setopt(curl_, CURLOPT_WRITEDATA, &buf);
        struct curl_slist* hdrs = nullptr;
        hdrs = curl_slist_append(hdrs, "Content-Type: application/json");
        hdrs = curl_slist_append(hdrs, ("User-Agent: " + ua_).c_str());
        hdrs = curl_slist_append(hdrs, "Expect:");  // 100-continue'i engelle (python http.client gondermez)
        curl_easy_setopt(curl_, CURLOPT_HTTPHEADER, hdrs);
        if (!proxy_.empty()) {
            curl_easy_setopt(curl_, CURLOPT_PROXY, proxy_.c_str());
            curl_easy_setopt(curl_, CURLOPT_PROXYTYPE, (long)CURLPROXY_HTTP);
        }
        double t0 = nowSec();
        CURLcode rc = curl_easy_perform(curl_);
        curl_slist_free_all(hdrs);
        if (stats_) { stats_->addLatency(nowSec() - t0); stats_->requests++; }
        if (rc != CURLE_OK) throw std::runtime_error(std::string("curl: ") + curl_easy_strerror(rc));
        long code = 0;
        curl_easy_getinfo(curl_, CURLINFO_RESPONSE_CODE, &code);
        if (code == 429) throw Http429();
        if (code == 403) throw Http403();
        if (code != 200) throw HttpError(code, buf.substr(0, 200));
        if (buf.empty()) throw std::runtime_error("bos yanit govdesi");
        return jt::Json::parse(buf);
    }
    static size_t writeCb(char* ptr, size_t size, size_t nmemb, void* userdata) {
        auto* s = static_cast<std::string*>(userdata);
        s->append(ptr, size * nmemb);
        return size * nmemb;
    }

    std::string host_;
    HttpStats* stats_;
    Pace* pace_;
    std::string ua_;
    long timeoutMs_;
    std::string proxy_;
    CURL* curl_;
};

}  // namespace jt
