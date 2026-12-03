// yt_wrap_data.cpp — YouTube_Video/youtube_data.cpp (künye) CLI'sını birebir
// sarmalar. CLI dosyası GLOBAL kapsamda include edilir (namespace içinde std
// başlıkları bozulur); main makrosuyla yeniden adlandırılır.
#include "panel_core.hpp"

#define main yt_data_cli_main
#include "YouTube_Video/youtube_data.cpp"
#undef main

namespace ytp {

static int callDataCli(const std::vector<std::string>& args) {
    std::vector<char*> argv;
    argv.push_back((char*)"youtube_data");
    for (auto& a : args) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);
    return yt_data_cli_main((int)(argv.size() - 1), argv.data());
}

jt::JsonPtr videoDataFetch(const std::string& video, const std::string& proxy,
                           const std::string& lang, bool wantThumb) {
    std::string vid = extractVideoId(video);
    auto out = jt::Json::mkObj();
    if (vid.empty()) {
        out->set("ok", false);
        out->set("error", "geçerli video ID yok");
        return out;
    }
    std::string outFile = jobsDir() + "/" + nowStamp() + "_kynye_" + vid + ".json";
    std::string thumbFile = wantThumb ? (jobsDir() + "/" + vid + "_kapak.jpg") : "";
    std::vector<std::string> args{video, "--json", "--out", outFile};
    if (!lang.empty()) { args.push_back("--lang"); args.push_back(lang); }
    if (!proxy.empty()) { args.push_back("--proxy"); args.push_back(proxy); }
    if (wantThumb) { args.push_back("--save-thumb"); args.push_back(thumbFile); }
    captureStdout([&] { return callDataCli(args); });
    out->set("video_id", vid);
    out->set("thumbnail_url", "https://i.ytimg.com/vi/" + vid + "/maxresdefault.jpg");
    try {
        auto meta = jt::Json::parse(jt::readFile(outFile));
        out->set("ok", true);
        out->set("meta", std::move(meta));
    } catch (...) {
        out->set("ok", false);
        out->set("error", "künye alınamadı (video özel/silinmiş ya da ağ hatası)");
    }
    if (wantThumb && !thumbFile.empty()) {
        FILE* f = fopen(thumbFile.c_str(), "rb");
        if (f) { long sz = 0; fseek(f, 0, SEEK_END); sz = ftell(f); fclose(f);
                 out->set("thumb_saved", sz > 2500); out->set("thumb_file", thumbFile); }
        else out->set("thumb_saved", false);
    }
    return out;
}

}  // namespace ytp
