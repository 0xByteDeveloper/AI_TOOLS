// yt_wrap_transcript.cpp — YouTube_Transcript/youtube_transcript.cpp CLI'sini
// birebir sarmalar (main yeniden adlandırılır; sıfır mantık değişikliği).
// Çıktı dosyaları panel_jobs altına yazılır; --list --json stdout'u yakalanır.
// v1.5.1: 10 dk sonuç önbelleği (timedtext 429 oranı sınırlarını rahatlatır).
#include "panel_core.hpp"

#include <chrono>
#include <unordered_map>

#define main yt_transcript_cli_main
#include "YouTube_Transcript/youtube_transcript.cpp"
#undef main

namespace ytp {

// v1.5.1: önbellek sarmalayıcısı — iç fonksiyon aşağıda tanımlı
jt::JsonPtr transcriptFetchInner(const jt::Json* p);

static int callCli(const std::vector<std::string>& args) {
    std::vector<char*> argv;
    argv.push_back((char*)"youtube_transcript");
    for (auto& a : args) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);
    return yt_transcript_cli_main((int)(argv.size() - 1), argv.data());
}

jt::JsonPtr transcriptList(const std::string& video, const std::string& proxy, long timeoutSec) {
    std::vector<std::string> args{video, "--list", "--json", "--timeout", std::to_string(timeoutSec)};
    if (!proxy.empty()) { args.push_back("--proxy"); args.push_back(proxy); }
    std::string out = captureStdout([&] { return callCli(args); });
    // stdout: hem JSON sonucu (ok:true) hem hata JSON'u (ok:false) olabilir
    size_t brace = out.find('{');
    if (brace != std::string::npos) {
        try {
            auto j = jt::Json::parse(out.substr(brace));
            j->set("video_id", extractVideoId(video));
            return j;
        } catch (...) {}
    }
    auto j = jt::Json::mkObj();
    j->set("ok", false);
    j->set("error_message", out.empty() ? "yanıt yok" : out.substr(0, 400));
    return j;
}

jt::JsonPtr transcriptFetch(const jt::Json* p) {
    // v1.5.1: SONUÇ ÖNBELLEĞİ — YouTube timedtext 429 oranı sınırlıyor; aynı
    // vid+dil+çeviri için 10 dk boyunca tekrar istek atılmaz (hata 90 sn).
    // Saklama biçimi: serileştirilmiş JSON dizgesi (kopya derdi yok).
    static std::mutex cacheM;
    static std::unordered_map<std::string, std::pair<std::string, long long>> cache;   // (dizge, sonlanma ms)
    std::string ck = PS(p, "video") + "|" + PS(p, "lang") + "|" + PS(p, "translate") + "|" +
                     PS(p, "format") + "|" + (PB(p, "timestamps", false) ? "T" : "-") + "|" + PS(p, "backend");
    auto nowMs = [] {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    };
    {
        std::lock_guard<std::mutex> g(cacheM);
        auto it = cache.find(ck);
        if (it != cache.end() && nowMs() < it->second.second) {
            try {
                auto j = jt::Json::parse(it->second.first);
                if (j && j->get("ok") && j->get("ok")->truthy())
                    return jt::Json::parse(it->second.first);   // yalnız başarılı sonuç önbellekten döner
            } catch (...) {}
            cache.erase(it);
        }
    }
    auto out = transcriptFetchInner(p);
    if (out->get("ok") && out->get("ok")->truthy()) {
        std::lock_guard<std::mutex> g(cacheM);
        cache[ck] = { out->dumps(), nowMs() + 600000 };
    }
    return out;
}

jt::JsonPtr transcriptFetchInner(const jt::Json* p) {
    // p: {video, lang, translate, format, timestamps, backend, proxy, timeout}
    std::string video = PS(p, "video");
    std::string vid = extractVideoId(video);
    std::string outFile = jobsDir() + "/" + nowStamp() + "_tr_" + vid + ".out";
    std::vector<std::string> args{video, "--json", "--out", outFile};
    std::string lang = PS(p, "lang");
    if (!lang.empty()) { args.push_back("--lang"); args.push_back(lang); }
    std::string translate = PS(p, "translate");
    if (!translate.empty()) { args.push_back("--translate"); args.push_back(translate); }
    args.push_back("--format");
    args.push_back(PS(p, "format", "text"));
    if (PB(p, "timestamps", false)) args.push_back("--timestamps");
    args.push_back("--backend");
    args.push_back(PS(p, "backend", "auto"));
    std::string proxy = PS(p, "proxy");
    if (!proxy.empty()) { args.push_back("--proxy"); args.push_back(proxy); }
    args.push_back("--timeout");
    args.push_back(std::to_string(PI(p, "timeout", 20)));
    std::string meta = captureStdout([&] { return callCli(args); });
    auto j = jt::Json::mkObj();
    // meta JSON'u (ok, video_id, title, source, lang, event_count ya da hata)
    size_t brace = meta.find('{');
    if (brace != std::string::npos) {
        try {
            auto m = jt::Json::parse(meta.substr(brace));
            j->set("meta", std::move(m));
        } catch (...) {}
    }
    std::string content;
    try { content = jt::readFile(outFile); } catch (...) {}
    if (content.empty() && !j->get("meta")) {
        j->set("ok", false);
        j->set("error_message", "transkript alınamadı (proxy deneyin ya da backend değiştirin)");
        return j;
    }
    const Json* m = j->get("meta");
    bool ok = m && m->get("ok") && m->get("ok")->truthy();
    j->set("ok", ok);
    j->set("video_id", vid);
    j->set("content", content);
    j->set("out_file", outFile);
    if (!ok && m && m->get("error_message"))
        j->set("error_message", m->get("error_message")->asStr());
    if (!ok && m && m->get("error_hint"))
        j->set("error_hint", m->get("error_hint")->asStr());
    return j;
}

}  // namespace ytp
