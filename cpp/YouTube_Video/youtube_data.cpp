// youtube_data.cpp — YouTube video kunyesi (C++ portu)
// Python youtube_data.py: baslik, aciklama, kanal, tarih, begeni, goruntulenme,
// TOPLAM YORUM SAYISI, kapak. Kaynak zinciri: innertube:next -> piped -> oembed.
#include "common/httpx.hpp"
#include "common/util.hpp"
#include "common/args.hpp"
#include <iostream>

using namespace jt;

static const char* VERSION = "1.0.0";
static const char* UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                        "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36";

static const std::vector<std::string>& pipedInstances() {
    static const std::vector<std::string> v{
        "https://pipedapi.private.coffee", "https://pipedapi.reallyaweso.me",
        "https://pipedapi.kavin.rocks", "https://api.piped.private.coffee",
        "https://pipedapi.ducks.party", "https://pipedapi.adminforge.de"};
    return v;
}

static std::string parseVideoId(const std::string& s) {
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

// innertube:next kaynagi
static bool fetchNext(const std::string& vid, const std::string& proxy, const std::string& lang,
                      bool verbose, Json& meta) {
    HttpClient cli("https://www.youtube.com", nullptr, nullptr, UA, 25000, proxy);
    auto body = Json::mkObj();
    auto ctx = Json::mkObj();
    auto client = Json::mkObj();
    client->set("clientName", "WEB");
    client->set("clientVersion", "2.20260708.00.00");
    if (!lang.empty()) { client->set("hl", lang); client->set("gl", "US"); }
    ctx->set("client", std::move(client));
    body->set("context", std::move(ctx));
    body->set("videoId", vid);
    try {
        auto d = cli.post("/youtubei/v1/next?prettyPrint=false", *body, 2);
        if (!d->get("contents")) return false;
        const Json* contents = Jp(d.get(), "contents", "twoColumnWatchNextResults", "results", "results", "contents");
        if (!contents || !contents->isArr()) return false;
        const Json* pri = nullptr, *sec = nullptr;
        for (auto& cV : contents->arr) {
            if (cV->get("videoPrimaryInfoRenderer")) pri = cV->get("videoPrimaryInfoRenderer");
            else if (cV->get("videoSecondaryInfoRenderer")) sec = cV->get("videoSecondaryInfoRenderer");
        }
        if (pri) {
            meta.set("title", runsText(pri->get("title")));
            std::string viewsTxt = S(Jp(pri, "viewCount", "videoViewCountRenderer", "viewCount", "simpleText"));
            meta.set("views_text", viewsTxt);
            std::string digits;
            for (char c : viewsTxt) if (isdigit((unsigned char)c)) digits += c;
            if (!digits.empty()) meta.set("views", std::stoll(digits)); else meta.set("views", Json::mkNull());
            meta.set("date", S(Jp(pri, "dateText", "simpleText")));
            meta.set("relative_date", S(Jp(pri, "relativeDateText", "simpleText")));
            // begeni: segmentedLikeDislikeButtonViewModel dugumunden
            // (2026-12 schema: toggleButtonViewModel artik IKI seviye ic ice:
            //  toggleButtonViewModel.toggleButtonViewModel.defaultButtonViewModel —
            //  tek seviye eski yolu da yedek olarak korunur)
            std::string likesRaw;
            if (const Json* btns = Jp(pri, "videoActions", "menuRenderer", "topLevelButtons")) {
                for (auto& bV : btns->arr) {
                    // 2026-12 schema: toggleButtonViewModel İKİ seviye iç içe
                    const Json* vm = Jp(Jp(bV.get(), "segmentedLikeDislikeButtonViewModel", "likeButtonViewModel",
                                           "likeButtonViewModel", "toggleButtonViewModel"),
                                        "toggleButtonViewModel", "defaultButtonViewModel", "buttonViewModel");
                    if (!vm)   // eski schema yedeği (tek seviye)
                        vm = Jp(Jp(bV.get(), "segmentedLikeDislikeButtonViewModel", "likeButtonViewModel",
                                   "likeButtonViewModel"), "toggleButtonViewModel",
                                "defaultButtonViewModel", "buttonViewModel");
                    if (vm) {
                        likesRaw = S(vm->get("title"));
                        // "Beğen" (oturumsuz sayı yok) ise erişilebilirlik metninden dene:
                        // "Diğer 156 kişiyle birlikte bu videoyu beğen"
                        if (likesRaw.empty() || likesRaw == "Beğen" || likesRaw == "Like") {
                            std::string acc = S(vm->get("accessibilityText"));
                            size_t b = acc.empty() ? std::string::npos : acc.find_first_of("0123456789");
                            if (b != std::string::npos) {
                                size_t e = b;
                                while (e < acc.size() && isdigit((unsigned char)acc[e])) e++;
                                std::string digits = acc.substr(b, e - b);
                                if (!digits.empty()) likesRaw = digits;
                            }
                        }
                        break;
                    }
                }
            }
            if (likesRaw.empty()) { meta.set("likes_text", Json::mkNull()); meta.set("likes", Json::mkNull()); }
            else {
                meta.set("likes_text", likesRaw);
                long long v;
                if (numFromText(likesRaw, v)) meta.set("likes", v); else meta.set("likes", Json::mkNull());
            }
        }
        if (sec) {
            const Json* own = Jp(sec, "owner", "videoOwnerRenderer");
            std::string cid = S(Jp(own, "navigationEndpoint", "browseEndpoint", "browseId"));
            auto ch = Json::mkObj();
            ch->set("name", runsText(own->get("title")));
            ch->set("id", cid.empty() ? Json::mkNull() : Json::mkStr(cid));
            ch->set("url", cid.empty() ? Json::mkNull() : Json::mkStr("https://www.youtube.com/channel/" + cid));
            ch->set("subscribers_text", S(Jp(own, "subscriberCountText", "simpleText")));
            meta.set("channel", std::move(ch));
            meta.set("description", S(sec->get("attributedDescription") ? Jp(sec, "attributedDescription", "content") : nullptr));
        }
        // yorum sayisi: engagementPanels
        if (const Json* eps = d->get("engagementPanels")) {
            for (auto& pV : eps->arr) {
                const Json* r = pV->get("engagementPanelSectionListRenderer");
                if (!r) continue;
                std::string title = runsText(Jp(r, "header", "engagementPanelTitleHeaderRenderer", "title"));
                std::string low = toLower(title);
                if (!contains(low, "comment") && !contains(low, "yorum")) continue;
                const Json* runs = Jp(r, "header", "engagementPanelTitleHeaderRenderer", "contextualInfo", "runs");
                std::string txt = (runs && runs->isArr() && !runs->arr.empty()) ? S(runs->arr[0]->get("text")) : "";
                if (txt.empty()) { meta.set("comment_count_text", Json::mkNull()); meta.set("comment_count", Json::mkNull()); }
                else {
                    meta.set("comment_count_text", txt);
                    long long v;
                    if (numFromText(txt, v)) meta.set("comment_count", v); else meta.set("comment_count", Json::mkNull());
                }
                break;
            }
        }
        meta.set("_source", "innertube:next");
        return true;
    } catch (std::exception& e) {
        if (verbose) std::cerr << "[next] basarisiz: " << e.what() << "\n";
        return false;
    }
}

// piped kaynagi
static bool fetchPiped(const std::string& vid, const std::string& proxy, bool verbose, Json& meta) {
    for (auto& base : pipedInstances()) {
        try {
            HttpClient cli(base, nullptr, nullptr, UA, 15000, proxy);
            auto [code, raw] = cli.get(base + "/streams/" + vid, 15000);
            if (code != 200 || raw.empty()) {
                if (verbose) std::cerr << "[piped] " << base << " -> HTTP " << code << "\n";
                continue;
            }
            jt::JsonPtr d;
            try { d = Json::parse(raw); } catch (...) { continue; }
            if (!d->get("title")) continue;
            if (verbose) std::cerr << "[piped] kaynak: " << base << "\n";
            std::string desc = S(d->get("description"));
            desc = replaceAll(desc, "<br>", "\n");
            desc = replaceAll(desc, "<br/>", "\n");
            desc = replaceAll(desc, "<br />", "\n");
            std::string clean;
            bool inTag = false;
            for (char c : desc) {
                if (c == '<') inTag = true;
                else if (c == '>') inTag = false;
                else if (!inTag) clean += c;
            }
            meta.set("description", clean);
            std::string uu = base.substr(8);
            meta.set("_source", "piped:" + uu);
            for (const char* k : {"views", "likes", "dislikes", "duration"}) {
                if (d->get(k) && d->get(k)->isNum()) meta.set(k, d->get(k)->asInt());
            }
            if (d->get("uploadDate")) meta.set("upload_date", d->get("uploadDate")->asStr());
            if (d->get("duration")) meta.set("duration_seconds", d->get("duration")->asInt());
            if (d->get("uploader")) meta.set("uploader", d->get("uploader")->asStr());
            if (d->get("uploaderUrl")) meta.set("uploader_url", "https://www.youtube.com" + d->get("uploaderUrl")->asStr());
            return true;
        } catch (...) { continue; }
    }
    return false;
}

static bool fetchOembed(const std::string& vid, const std::string& proxy, Json& meta) {
    HttpClient cli("https://www.youtube.com", nullptr, nullptr, UA, 25000, proxy);
    std::string url = "https://www.youtube.com/oembed?url=https://www.youtube.com/watch?v=" + vid + "&format=json";
    auto [code, raw] = cli.get(url);
    if (code != 200) return false;
    try {
        auto d = Json::parse(raw);
        meta.set("title", d->get("title") ? d->get("title")->asStr() : "");
        auto ch = Json::mkObj();
        ch->set("name", S(d->get("author_name")));
        ch->set("url", S(d->get("author_url")));
        meta.set("channel", std::move(ch));
        meta.set("_source", "oembed");
        return true;
    } catch (...) { return false; }
}

static std::pair<std::string, long> saveThumbnail(const std::string& vid, const std::string& path,
                                                  const std::string& proxy) {
    static const char* QS[] = {"maxresdefault", "sddefault", "hqdefault", "mqdefault", "default"};
    for (auto q : QS) {
        std::string url = "https://i.ytimg.com/vi/" + vid + "/" + q + ".jpg";
        try {
            HttpClient cli("https://i.ytimg.com", nullptr, nullptr, UA, 25000, proxy);
            auto [code, raw] = cli.get(url);
            if (code == 200 && raw.size() > 2500) {
                writeFile(path, raw);
                return {url, (long)raw.size()};
            }
        } catch (...) {}
    }
    return {"", 0};
}

static std::string hms(long long sec) {
    long long h = sec / 3600, m = (sec % 3600) / 60, s = sec % 60;
    char buf[32];
    if (h) std::snprintf(buf, sizeof buf, "%lld:%02lld:%02lld", h, m, s);
    else std::snprintf(buf, sizeof buf, "%lld:%02lld", m, s);
    return buf;
}

int main(int argc, char** argv) {
    CurlInit curlInit;
    ArgParser ap("youtube_data",
                 "YouTube video kunyesi: baslik, aciklama, kanal, tarih, begeni, goruntulenme, TOPLAM YORUM SAYISI, kapak.");
    ap.addPos("video", "video URL'si veya 11 karakterli ID");
    ap.add("--json", "flag", "", false, "yapilandirilmis JSON ciktisi");
    ap.add("--save-thumb", "str", "", false, "kapak fotografini indir (orn. kapak.jpg)", {}, false, "DOSYA");
    ap.add("--lang", "str", "", false, "arayuz dili (orn. tr, en)");
    ap.add("--proxy", "str", "", false, "http:// | https:// | socks5://kullanici:sifre@sunucu:port");
    ap.add("--timeout", "int", "25", true, "saniye");
    ap.add("--out", "str", "", false, "dosyaya yaz (varsayilan: stdout)");
    ap.add("--verbose", "flag", "", false, "kaynak denemelerini stderr'e yaz");
    ap.parse(argc, argv, VERSION);

    std::string vid = parseVideoId(ap.get("video"));
    if (vid.empty()) {
        std::cerr << "HATA: video URL'si veya 11 karakterli ID verin (orn. https://youtu.be/jNQXAC9IVRw)\n";
        return 2;
    }
    auto meta = Json::mkObj();
    meta->set("video_id", vid);
    meta->set("url", "https://www.youtube.com/watch?v=" + vid);
    auto sources = Json::mkArr();
    std::string proxy = ap.get("proxy");
    bool verbose = ap.hasFlag("verbose");
    Json& m = *meta;
    bool okNext = fetchNext(vid, proxy, ap.get("lang"), verbose, m);
    if (okNext) sources->push(Json::mkStr(m.get("_source")->asStr()));
    bool okPiped = fetchPiped(vid, proxy, verbose, m);
    if (okPiped) sources->push(Json::mkStr(m.get("_source")->asStr()));
    if (!m.get("title") || m.get("title")->asStr().empty()) {
        auto oe = Json::mkObj();
        if (fetchOembed(vid, proxy, *oe)) {
            sources->push(Json::mkStr(oe->get("_source")->asStr()));
            if (!m.get("title") || m.get("title")->asStr().empty()) m.set("title", oe->get("title")->asStr());
            if (!m.get("channel")) m.set("channel", oe->get("channel")->clone());
        }
    }
    m.set("sources", std::move(sources));
    if (!m.get("title") || m.get("title")->asStr().empty()) {
        std::cerr << "HATA: hicbir kaynak veri vermedi (video ozel/silinmis ya da ag hatasi)\n";
        return 5;
    }
    std::string thumbUrl; long thumbSize = 0;
    if (ap.has("save-thumb")) {
        auto [u, sz] = saveThumbnail(vid, ap.get("save-thumb"), proxy);
        if (!u.empty()) {
            thumbUrl = u; thumbSize = sz;
            m.set("thumbnail_file", ap.get("save-thumb"));
            m.set("thumbnail_quality", "maxresdefault");
        } else std::cerr << "UYARI: kapak indirilemedi\n";
    }
    std::string text;
    if (ap.hasFlag("json")) {
        text = Json::dumpsPretty(m, 2);
    } else {
        std::vector<std::string> lines;
        lines.push_back("Video künyesi — " + vid + "  (" + [&]{
            std::string s;
            const Json* src = m.get("sources");
            if (src && src->isArr()) for (auto& x : src->arr) { if (!s.empty()) s += ", "; s += x->asStr(); }
            return s;
        }() + ")");
        lines.push_back(std::string(62, '='));
        lines.push_back("Başlık       : " + m.get("title")->asStrDef("?"));
        const Json* ch = m.get("channel");
        std::string chName = ch ? ch->get("name")->asStrDef("?") : "?";
        std::string chSub = (ch && ch->get("subscribers_text") && !ch->get("subscribers_text")->isNull())
            ? "  (" + ch->get("subscribers_text")->asStr() + ")" : "";
        lines.push_back("Kanal        : " + chName + chSub);
        if (ch && ch->get("id") && !ch->get("id")->isNull())
            lines.push_back("Kanal ID     : " + ch->get("id")->asStr());
        if (m.get("date") && !m.get("date")->isNull()) {
            std::string d = m.get("date")->asStr();
            if (m.get("relative_date") && !m.get("relative_date")->isNull()) d += "  (" + m.get("relative_date")->asStr() + ")";
            lines.push_back("Tarih        : " + d);
        } else if (m.get("upload_date") && !m.get("upload_date")->isNull()) {
            lines.push_back("Tarih        : " + m.get("upload_date")->asStr());
        }
        const Json* v = m.get("views");
        if (v && v->isNum()) lines.push_back("Görüntülenme : " + groupThousands(v->asInt()));
        else lines.push_back("Görüntülenme : " + (m.get("views_text") && !m.get("views_text")->isNull() ? m.get("views_text")->asStr() : "?"));
        const Json* likes = m.get("likes");
        if (likes && likes->isNum()) lines.push_back("Beğeni       : " + groupThousands(likes->asInt()) + " (yaklaşık)");
        else if (m.get("likes_text") && !m.get("likes_text")->isNull()) lines.push_back("Beğeni       : " + m.get("likes_text")->asStr());
        else lines.push_back("Beğeni       : ?");
        if (m.get("dislikes") && m.get("dislikes")->isNum())
            lines.push_back("Dislike      : " + groupThousands(m.get("dislikes")->asInt()) + "  (piped tahmini)");
        if (m.get("comment_count_text") && !m.get("comment_count_text")->isNull()) {
            const Json* cc = m.get("comment_count");
            std::string s = (cc && cc->isNum()) ? "~" + groupThousands(cc->asInt()) + "  (" + m.get("comment_count_text")->asStr() + ")"
                                                : m.get("comment_count_text")->asStr();
            lines.push_back("TOPLAM YORUM : " + s);
        }
        if (m.get("duration_seconds") && m.get("duration_seconds")->isNum())
            lines.push_back("Süre         : " + hms(m.get("duration_seconds")->asInt()));
        std::string desc = m.get("description") ? trim(m.get("description")->asStr()) : "";
        if (!desc.empty()) {
            std::string one = replaceAll(desc, "\n", " ⏎ ");
            std::string cut = one.substr(0, 100);
            lines.push_back("Açıklama     : " + cut + (one.size() > 100 ? "…" : ""));
            lines.push_back("               (tamamı --json çıktısında; " + std::to_string(desc.size()) + " karakter)");
        }
        lines.push_back("Kapak        : https://i.ytimg.com/vi/" + vid + "/maxresdefault.jpg  (yedekler: sd/hq/mq)");
        if (!thumbUrl.empty())
            lines.push_back("Kapak dosyası: " + thumbUrl + "  (maxresdefault, " + groupThousands(thumbSize) + " bayt)");
        for (auto& l : lines) { text += l; text += '\n'; }
        if (!text.empty()) text.pop_back();
    }
    if (ap.has("out")) {
        writeFile(ap.get("out"), text + "\n");
        std::cerr << "yazildi: " << ap.get("out") << "\n";
    } else {
        fwrite(text.data(), 1, text.size(), stdout);
        fputc('\n', stdout);
    }
    return 0;
}
