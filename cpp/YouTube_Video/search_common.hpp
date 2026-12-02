// search_common.hpp — youtube_search.cpp + youtube_search_fast.cpp ortak cekirdegi.
// Python youtube_search.py icinden: SORTS/DATES/TYPES/DURATIONS/FEATURES,
// encode_params (protobuf varint), parse_response (tum renderer turleri),
// write_output (json/jsonl/csv/txt) birebir portlanir.
#pragma once
#include "common/httpx.hpp"
#include "common/util.hpp"
#include <unordered_map>
#include <unordered_set>
#include <functional>

namespace jt {

// ---- filtre sabitleri (youtube.com filtre panelinden cozulmus degerler) ----
inline const std::unordered_map<std::string, int>& SORTS() {
    static const std::unordered_map<std::string, int> m{{"relevance", 0}, {"rating", 1}, {"date", 2}, {"views", 3}, {"popularity", 3}};
    return m;
}
inline const std::unordered_map<std::string, int>& DATES() {
    static const std::unordered_map<std::string, int> m{{"hour", 1}, {"today", 2}, {"week", 3}, {"month", 4}, {"year", 5}};
    return m;
}
inline const std::unordered_map<std::string, int>& TYPES() {
    static const std::unordered_map<std::string, int> m{{"video", 1}, {"channel", 2}, {"playlist", 3}, {"movie", 4}, {"shorts", 5}};
    return m;
}
inline const std::unordered_map<std::string, int>& DURATIONS() {
    static const std::unordered_map<std::string, int> m{{"short", 1}, {"medium", 3}, {"long", 2}, {"under3", 4}, {"3to20", 5}};
    return m;
}
inline const std::unordered_map<std::string, int>& FEATURES() {
    static const std::unordered_map<std::string, int> m{{"hd", 1}, {"subtitles", 2}, {"cc", 3}, {"3d", 4}, {"live", 5}, {"purchased", 6},
                                                        {"4k", 7}, {"360", 8}, {"location", 9}, {"hdr", 10}, {"vr180", 11}};
    return m;
}
inline const std::vector<std::string>& FIELDS() {
    static const std::vector<std::string> v{"kind", "id", "title", "author", "channel_id", "views", "views_n",
                                            "published", "length", "length_s", "live", "badges", "snippet", "url",
                                            "subscribers", "subscribers_n", "handle", "video_count"};
    return v;
}
// SIRALI anahtar listeleri — Python dict EKLEME sırasının birebir karşılığı.
// Pencere üretimi (singleSpecs/crossSpecs) bunlarla dönmeli: unordered_map
// sırası belirsiz olduğu için C++ başka pencereler işleyip farklı kopya
// desenleri üretiyordu (Python ↔ C++ parite bozuluyordu).
inline const std::vector<std::string>& SORT_KEYS() {
    static const std::vector<std::string> v{"relevance", "rating", "date", "views", "popularity"};
    return v;
}
inline const std::vector<std::string>& DATE_KEYS() {
    static const std::vector<std::string> v{"hour", "today", "week", "month", "year"};
    return v;
}
inline const std::vector<std::string>& TYPE_KEYS() {
    static const std::vector<std::string> v{"video", "channel", "playlist", "movie", "shorts"};
    return v;
}
inline const std::vector<std::string>& DURATION_KEYS() {
    static const std::vector<std::string> v{"short", "medium", "long", "under3", "3to20"};
    return v;
}
inline const std::vector<std::string>& FEATURE_KEYS() {
    static const std::vector<std::string> v{"hd", "subtitles", "cc", "3d", "live", "purchased", "4k", "360", "location", "hdr", "vr180"};
    return v;
}

// ---- protobuf filtre parametresi (Python encode_params) ----
inline std::string encodeParams(const std::string& sort, const std::string& date,
                                const std::string& duration, const std::string& type_,
                                const std::vector<std::string>& features) {
    std::string sub;
    auto getv = [](const std::unordered_map<std::string, int>& m, const std::string& k) -> int {
        auto it = m.find(k);
        return it != m.end() ? it->second : 0;
    };
    if (!date.empty()) sub += fVarint(1, (unsigned)getv(DATES(), date));
    if (!type_.empty()) sub += fVarint(2, (unsigned)getv(TYPES(), type_));
    if (!duration.empty()) sub += fVarint(3, (unsigned)getv(DURATIONS(), duration));
    for (auto& f : features) {
        auto it = FEATURES().find(f);
        if (it != FEATURES().end()) sub += fVarint(5, (unsigned)it->second);
    }
    std::string out;
    if (!sort.empty()) {
        int sv = getv(SORTS(), sort);
        if (sv != 0) out += fVarint(1, (unsigned)sv);
    }
    if (!sub.empty()) out += fMsg(2, sub);
    if (out.empty()) return "";
    return b64encode(out);
}

// ---- tek tek sonuc kuruculari ----
inline jt::JsonPtr videoItem(const Json& v) {
    std::vector<std::string> badges;
    if (const Json* bs = v.get("badges")) {
        if (bs->isArr()) {
            for (auto& bV : bs->arr) {
                const Json* b = bV.get();
                const Json* mb = b->get("metadataBadgeRenderer");
                if (mb) { std::string l = S(mb->get("label")); if (!l.empty()) badges.push_back(l); }
            }
        }
    }
    std::string author;
    const Json* ot = v.get("ownerText");
    if (ot && ot->get("runs") && ot->get("runs")->isArr() && !ot->get("runs")->arr.empty())
        author = S(ot->get("runs")->arr[0]->get("text"));
    if (author.empty()) author = runsText(v.get("longBylineText"));
    if (author.empty()) author = runsText(v.get("shortBylineText"));
    std::string chId;
    {
        const Json* epNode = nullptr;
        if (ot && ot->get("runs") && ot->get("runs")->isArr() && !ot->get("runs")->arr.empty())
            epNode = JpAt(ot->get("runs"), 0) ? JpAt(ot->get("runs"), 0)->get("navigationEndpoint") : nullptr;
        if (!epNode) {
            const Json* lb = v.get("longBylineText");
            if (lb && lb->get("runs") && lb->get("runs")->isArr() && !lb->get("runs")->arr.empty())
                epNode = JpAt(lb->get("runs"), 0)->get("navigationEndpoint");
        }
        if (epNode) {
            const Json* be = epNode->get("browseEndpoint");
            if (be) chId = S(be->get("browseId"));
        }
    }
    std::string snip;
    if (const Json* dms = v.get("detailedMetadataSnippets")) {
        if (dms->isArr() && !dms->arr.empty()) snip = runsText(dms->arr[0]->get("snippetText"));
    }
    std::string vid = S(v.get("videoId"));
    std::string viewsTxt = runsText(v.get("viewCountText"));
    long long vn = -1; bool hasVn = viewsNum(viewsTxt, vn);
    std::string lenTxt = runsText(v.get("lengthText"));
    long long ls = -1; bool hasLs = lengthS(lenTxt, ls);
    bool live = false;
    for (auto& b : badges) {
        std::string u = toUpper(b);
        if (u == "CANLI" || u == "LIVE" || u == "EN VIVO" || u == "EN DIRECTO") live = true;
    }
    if (!live) {
        if (const Json* tos = v.get("thumbnailOverlays")) {
            for (auto& oV : tos->arr) {
                const Json* st = Jp(oV.get(), "thumbnailOverlayTimeStatusRenderer", "style");
                if (st && toUpper(st->asStr()) == "LIVE") { live = true; break; }
            }
        }
    }
    auto r = Json::mkObj();
    r->set("kind", "video");
    r->set("id", vid);
    r->set("title", runsText(v.get("title")));
    r->set("author", author);
    r->set("channel_id", chId.empty() ? Json::mkNull() : Json::mkStr(chId));
    r->set("views", viewsTxt.empty() ? Json::mkNull() : Json::mkStr(viewsTxt));
    r->set("views_n", hasVn ? Json::mkInt(vn) : Json::mkNull());
    r->set("published", Json::mkStr(runsText(v.get("publishedTimeText"))));
    r->set("length", lenTxt.empty() ? Json::mkNull() : Json::mkStr(lenTxt));
    r->set("length_s", hasLs ? Json::mkInt(ls) : Json::mkNull());
    r->set("live", live);
    auto ba = Json::mkArr();
    for (auto& b : badges) ba->push(Json::mkStr(b));
    r->set("badges", std::move(ba));
    r->set("snippet", snip.empty() ? Json::mkNull() : Json::mkStr(snip));
    r->set("url", vid.empty() ? Json::mkNull() : Json::mkStr("https://youtu.be/" + vid));
    return r;
}

inline jt::JsonPtr shortItem(const Json& s) {
    std::string title = S(Jp(&s, "overlayMetadata", "primaryText", "content"));
    std::string views = S(Jp(&s, "overlayMetadata", "secondaryText", "content"));
    std::string sid = S(s.get("entityId"));
    size_t dash = sid.rfind('-');
    if (dash != std::string::npos) sid = sid.substr(dash + 1);
    if (sid.size() != 11) {
        sid = S(Jp(&s, "onTap", "innertubeCommand", "reelWatchEndpoint", "videoId"));
    }
    long long vn = -1; bool hasVn = viewsNum(views, vn);
    auto r = Json::mkObj();
    r->set("kind", "short");
    r->set("id", sid.empty() ? Json::mkNull() : Json::mkStr(sid));
    r->set("title", title.empty() ? Json::mkNull() : Json::mkStr(title));
    r->set("author", Json::mkNull());
    r->set("channel_id", Json::mkNull());
    r->set("views", views.empty() ? Json::mkNull() : Json::mkStr(views));
    r->set("views_n", hasVn ? Json::mkInt(vn) : Json::mkNull());
    r->set("published", Json::mkNull());
    r->set("length", Json::mkNull());
    r->set("length_s", Json::mkNull());
    r->set("live", false);
    r->set("badges", Json::mkArr());
    r->set("snippet", Json::mkNull());
    r->set("url", sid.empty() ? Json::mkNull() : Json::mkStr("https://www.youtube.com/shorts/" + sid));
    return r;
}

inline jt::JsonPtr channelItem(const Json& c) {
    std::string cid = S(c.get("channelId"));
    std::string subs = S(Jp(&c, "videoCountText", "simpleText"));
    std::string handle = S(Jp(&c, "subscriberCountText", "simpleText"));
    long long sn = -1; bool hasSn = viewsNum(subs, sn);
    std::string title = runsText(c.get("title"));
    auto r = Json::mkObj();
    r->set("kind", "channel");
    r->set("id", cid.empty() ? Json::mkNull() : Json::mkStr(cid));
    r->set("title", title.empty() ? Json::mkNull() : Json::mkStr(title));
    r->set("author", title.empty() ? Json::mkNull() : Json::mkStr(title));
    r->set("channel_id", cid.empty() ? Json::mkNull() : Json::mkStr(cid));
    r->set("views", Json::mkNull());
    r->set("views_n", Json::mkNull());
    r->set("published", Json::mkNull());
    r->set("length", Json::mkNull());
    r->set("length_s", Json::mkNull());
    r->set("live", false);
    r->set("badges", Json::mkArr());
    r->set("snippet", Json::mkStr(runsText(c.get("descriptionSnippet"))));
    r->set("url", cid.empty() ? Json::mkNull() : Json::mkStr("https://www.youtube.com/channel/" + cid));
    r->set("subscribers", subs.empty() ? Json::mkNull() : Json::mkStr(subs));
    r->set("subscribers_n", hasSn ? Json::mkInt(sn) : Json::mkNull());
    r->set("handle", handle.empty() ? Json::mkNull() : Json::mkStr(handle));
    return r;
}

inline jt::JsonPtr playlistItem(const Json& p, const char* kind = "playlist") {
    std::string pid = S(p.get("playlistId"));
    std::string author = runsText(p.get("longBylineText"));
    if (author.empty()) author = runsText(p.get("shortBylineText"));
    std::string chId;
    {
        const Json* runs = nullptr;
        if (p.get("longBylineText") && p.get("longBylineText")->get("runs")) runs = p.get("longBylineText")->get("runs");
        if ((!runs || !runs->isArr()) && p.get("shortBylineText") && p.get("shortBylineText")->get("runs")) runs = p.get("shortBylineText")->get("runs");
        if (runs && runs->isArr() && !runs->arr.empty())
            chId = S(Jp(runs->arr[0].get(), "navigationEndpoint", "browseEndpoint", "browseId"));
    }
    std::string vcount = S(Jp(&p, "videoCountText", "simpleText"));
    std::string vnum;
    for (char ch : vcount) if (isdigit((unsigned char)ch)) vnum += ch; else if (!vnum.empty()) break;
    auto r = Json::mkObj();
    r->set("kind", kind);
    r->set("id", pid.empty() ? Json::mkNull() : Json::mkStr(pid));
    r->set("title", Json::mkStr(runsText(p.get("title"))));
    r->set("author", author.empty() ? Json::mkNull() : Json::mkStr(author));
    r->set("channel_id", chId.empty() ? Json::mkNull() : Json::mkStr(chId));
    r->set("views", Json::mkNull());
    r->set("views_n", Json::mkNull());
    r->set("published", Json::mkStr(runsText(p.get("publishedTimeText"))));
    r->set("length", Json::mkNull());
    r->set("length_s", Json::mkNull());
    r->set("live", false);
    r->set("badges", Json::mkArr());
    r->set("snippet", Json::mkStr(runsText(p.get("descriptionSnippet"))));
    r->set("video_count", vnum.empty() ? Json::mkNull() : Json::mkInt(std::stoll(vnum)));
    r->set("video_count_text", vcount.empty() ? Json::mkNull() : Json::mkStr(vcount));
    r->set("url", pid.empty() ? Json::mkNull() : Json::mkStr("https://www.youtube.com/playlist?list=" + pid));
    return r;
}

inline jt::JsonPtr lockupItem(const Json& l) {
    std::string ct = S(l.get("contentType"));
    std::string kind = contains(ct, "COURSE") ? "course" : contains(ct, "PLAYLIST") ? "playlist"
                       : contains(ct, "SHORT") ? "short" : "video";
    const Json* md = Jp(&l, "metadata", "lockupMetadataViewModel");
    std::string title = S(Jp(md, "title", "content"));
    std::vector<std::string> meta;
    if (const Json* rows = Jp(md, "metadata", "contentMetadataViewModel", "metadataRows")) {
        for (auto& rV : rows->arr) {
            const Json* parts = rV->get("metadataParts");
            if (parts && parts->isArr()) {
                for (auto& pV : parts->arr) {
                    std::string t = S(Jp(pV.get(), "text", "content"));
                    if (!t.empty()) meta.push_back(t);
                }
            }
        }
    }
    std::string author = meta.empty() ? "" : meta[0];
    std::string views;
    for (auto& m : meta) { long long x; if (viewsNum(m, x)) { views = m; break; } }
    std::string pub;
    for (auto& m : meta) { long long x; if (!viewsNum(m, x) && m != author) { pub = m; break; } }
    std::string lid = S(l.get("contentId"));
    // playlist/course: icindeki "N video" metninden sayi
    long long vcount = -1; bool hasVc = false;
    if (kind == "playlist" || kind == "course") {
        if (const Json* ci = l.get("contentImage")) {
            std::string raw = ci->dumps();
            // Python regex: "text":\s*"(\d+) video"
            size_t tpos = 0;
            while ((tpos = raw.find("\"text\"", tpos)) != std::string::npos) {
                size_t colon = raw.find(':', tpos);
                size_t q1 = raw.find('"', colon);
                size_t q2 = raw.find('"', q1 + 1);
                if (q1 == std::string::npos || q2 == std::string::npos) break;
                std::string val = raw.substr(q1 + 1, q2 - q1 - 1);
                if (endsWith(val, " video") || endsWith(val, " videos")) {
                    std::string num;
                    for (char ch : val) if (isdigit((unsigned char)ch)) num += ch;
                    if (!num.empty()) { vcount = std::stoll(num); hasVc = true; }
                    break;
                }
                tpos = q2;
            }
        }
    }
    std::string url;
    if (kind == "video") url = "https://youtu.be/" + lid;
    else if (kind == "playlist" || kind == "course") url = "https://www.youtube.com/playlist?list=" + lid;
    long long vn = -1; bool hasVn = viewsNum(views, vn);
    auto r = Json::mkObj();
    r->set("kind", kind);
    r->set("id", lid.empty() ? Json::mkNull() : Json::mkStr(lid));
    r->set("title", title.empty() ? Json::mkNull() : Json::mkStr(title));
    r->set("author", author.empty() ? Json::mkNull() : Json::mkStr(author));
    r->set("channel_id", Json::mkNull());
    r->set("views", views.empty() ? Json::mkNull() : Json::mkStr(views));
    r->set("views_n", hasVn ? Json::mkInt(vn) : Json::mkNull());
    r->set("published", pub.empty() ? Json::mkNull() : Json::mkStr(pub));
    r->set("length", Json::mkNull());
    r->set("length_s", Json::mkNull());
    r->set("live", false);
    r->set("badges", Json::mkArr());
    r->set("snippet", Json::mkNull());
    auto ma = Json::mkArr();
    for (auto& m : meta) ma->push(Json::mkStr(m));
    r->set("meta", std::move(ma));
    r->set("url", url.empty() ? Json::mkNull() : Json::mkStr(url));
    r->set("video_count", hasVc ? Json::mkInt(vcount) : Json::mkNull());
    return r;
}

// ---- yanit cozumleyici (tum bolumler) ----
struct SearchCounters { long ads = 0, shelves = 0, other = 0; };

inline void parseResponse(const Json& d, SearchCounters& counters,
                          std::vector<jt::JsonPtr>& items, std::string& token) {
    std::function<void(const Json*)> feedItem;
    feedItem = [&](const Json* it) {
        if (!it || !it->isObj()) return;
            if (const Json* vr = it->get("videoRenderer")) items.push_back(videoItem(*vr));
            else if (const Json* cr = it->get("channelRenderer")) items.push_back(channelItem(*cr));
            else if (const Json* pr = it->get("playlistRenderer")) items.push_back(playlistItem(*pr));
            else if (const Json* rr = it->get("radioRenderer")) items.push_back(playlistItem(*rr, "mix"));
            else if (const Json* lv = it->get("lockupViewModel")) items.push_back(lockupItem(*lv));
            else if (const Json* sv = it->get("shortsLockupViewModel")) items.push_back(shortItem(*sv));
            else if (const Json* gs = it->get("gridShelfViewModel")) {
                if (const Json* contents = gs->get("contents")) {
                    for (auto& subV : contents->arr) {
                        const Json* sv2 = subV->get("shortsLockupViewModel");
                        if (sv2) items.push_back(shortItem(*sv2));
                    }
                }
            } else if (const Json* cir = it->get("continuationItemRenderer")) {
                const Json* tok = Jp(cir, "continuationEndpoint", "continuationCommand", "token");
                if (!tok || !tok->isStr())
                    tok = Jp(cir, "button", "buttonRenderer", "command", "continuationCommand", "token");
                if (tok && tok->isStr()) token = tok->s;
            } else {
                static const char* adKeys[] = {"promotedVideoRenderer", "adSlotRenderer", "promotedSparklesWebRenderer"};
                static const char* shelfKeys[] = {"horizontalCardListRenderer", "shelfRenderer", "secondarySearchContainerRenderer", "chipCloudRenderer", "peopleAlsoWatched"};
                bool matched = false;
                for (auto* k : adKeys) if (it->get(k)) { counters.ads++; matched = true; break; }
                if (!matched) for (auto* k : shelfKeys) if (it->get(k)) { counters.shelves++; matched = true; break; }
                if (!matched) counters.other++;
            }
    };
    auto feed = [&](const Json* secItems) {
        if (!secItems || !secItems->isArr()) return;
        for (auto& itV : secItems->arr) feedItem(itV.get());
    };
    if (const Json* secs = Jp(&d, "contents", "twoColumnSearchResultsRenderer", "primaryContents", "sectionListRenderer", "contents")) {
        if (secs->isArr()) {
            for (auto& sV : secs->arr) {
                const Json* s = sV.get();
                if (const Json* isr = s->get("itemSectionRenderer")) feed(isr->get("contents"));
                else if (s->get("continuationItemRenderer")) feedItem(s);
            }
        }
    }
    for (const char* key : {"onResponseReceivedCommands", "onResponseReceivedEndpoints"}) {
        if (const Json* eps = d.get(key)) {
            if (!eps->isArr()) continue;
            for (auto& epV : eps->arr) {
                const Json* ep = epV.get();
                if (!ep->isObj()) continue;
                for (const char* cn : {"appendContinuationItemsAction", "appendContinuationItemsCommand", "reloadContinuationItemsCommand"}) {
                    const Json* cmd = ep->get(cn);
                    if (cmd && cmd->isObj() && cmd->get("continuationItems")) {
                        for (auto& itV : cmd->get("continuationItems")->arr) {
                            const Json* it = itV.get();
                            if (const Json* isr = it->get("itemSectionRenderer")) feed(isr->get("contents"));
                            else feedItem(it);
                        }
                    }
                }
            }
        }
    }
}

// ---- cikti bicimleri (Python write_output) ----
inline void writeOutput(const std::vector<jt::JsonPtr>& results, const std::string& fmt,
                        const std::string& out, FILE* stdoutF = stdout) {
    std::string data;
    if (fmt == "json") {
        auto arr = Json::mkArr();
        for (auto& r : results) arr->push(r ? r->clone() : Json::mkNull());
        data = Json::dumpsPretty(*arr, 1);
    } else if (fmt == "jsonl") {
        for (auto& r : results) { data += r->dumps(); data += '\n'; }
    } else if (fmt == "csv") {
        data.clear();
        std::string hdr;
        for (size_t i = 0; i < FIELDS().size(); i++) {
            if (i) hdr += ',';
            hdr += FIELDS()[i];
        }
        data = hdr + "\n";
        for (auto& r : results) {
            std::vector<std::string> cells;
            for (auto& f : FIELDS()) {
                std::string cell;
                const Json* v = r->get(f);
                if (f == "snippet") {
                    const Json* meta = r->get("meta");
                    if (meta && meta->isArr()) {
                        std::string joined;
                        for (auto& mV : meta->arr) { if (!joined.empty()) joined += " | "; joined += S(mV.get()); }
                        cell = joined;
                    } else if (v) cell = v->asStr();
                } else if (f == "badges") {
                    if (v && v->isArr()) {
                        std::string joined;
                        for (auto& bV : v->arr) { std::string b = S(bV.get()); if (!b.empty()) { if (!joined.empty()) joined += ","; joined += b; } }
                        cell = joined;
                    }
                } else {
                    if (v) {
                        if (v->isStr()) cell = v->s;
                        else if (v->isBool()) cell = v->b ? "1" : "";
                        else if (v->isNum()) cell = std::to_string(v->asInt());
                    }
                }
                cells.push_back(cell);
            }
            for (size_t i = 0; i < cells.size(); i++) {
                if (i) data += ',';
                data += csvField(cells[i]);
            }
            data += '\n';
        }
    } else {  // txt
        std::vector<std::string> lines;
        char num[32];
        for (size_t i = 0; i < results.size(); i++) {
            const Json& r = *results[i];
            std::snprintf(num, sizeof num, "%5zu", i + 1);
            std::string line = std::string(num) + ". [" + S(r.get("kind")) + "] " + S(r.get("title"));
            std::vector<std::string> extra;
            auto pushS = [&](const char* k) {
                const Json* v = r.get(k);
                if (v && v->isStr() && !v->s.empty()) extra.push_back(v->s);
            };
            pushS("author"); pushS("subscribers"); pushS("handle"); pushS("views"); pushS("published");
            if (const Json* vc = r.get("video_count")) if (vc->isNum()) extra.push_back(std::to_string(vc->asInt()) + " video");
            pushS("length");
            if (!extra.empty()) {
                std::string joined;
                for (size_t j = 0; j < extra.size(); j++) { if (j) joined += " | "; joined += extra[j]; }
                line += "\n        " + joined;
            }
            const Json* url = r.get("url");
            if (url && url->isStr()) line += "\n        " + url->s;
            lines.push_back(line);
        }
        for (size_t i = 0; i < lines.size(); i++) { data += lines[i]; data += '\n'; }
    }
    if (!out.empty()) {
        writeFile(out, data);
    } else {
        fwrite(data.data(), 1, data.size(), stdoutF);
    }
}

}  // namespace jt
