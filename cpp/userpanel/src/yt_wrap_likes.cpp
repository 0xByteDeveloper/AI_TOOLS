// yt_wrap_likes.cpp — YouTube_Video/youtube_likes_probe.cpp (beğenenler
// sondajı) CLI'sını birebir sarmalar: aynı TU'da ayrı static alanı.
#include "panel_core.hpp"

#define main yt_likes_cli_main
#include "YouTube_Video/youtube_likes_probe.cpp"
#undef main

namespace ytp {

static int callLikesCli(const std::vector<std::string>& args) {
    std::vector<char*> argv;
    argv.push_back((char*)"youtube_likes_probe");
    for (auto& a : args) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);
    return yt_likes_cli_main((int)(argv.size() - 1), argv.data());
}

jt::JsonPtr likesProbe(const std::vector<std::string>& videosRaw) {
    std::vector<std::string> vids;
    for (auto& v : videosRaw) {
        std::string id = extractVideoId(v);
        if (!id.empty()) vids.push_back(id);
    }
    if (vids.empty()) {
        auto j = jt::Json::mkObj();
        j->set("ok", false);
        j->set("error", "geçerli video ID yok");
        return j;
    }
    std::string proofFile = jobsDir() + "/" + nowStamp() + "_bgnn_kanit.json";
    std::vector<std::string> args{vids.begin(), vids.end()};
    args.push_back("--json");
    args.push_back(proofFile);
    std::string text = captureStdout([&] { return callLikesCli(args); });
    auto j = jt::Json::mkObj();
    j->set("ok", true);
    j->set("videos", [&] { auto a = jt::Json::mkArr(); for (auto& v : vids) a->push(jt::Json::mkStr(v)); return a; }());
    j->set("report", text);
    j->set("proof_file", proofFile);
    return j;
}

}  // namespace ytp
