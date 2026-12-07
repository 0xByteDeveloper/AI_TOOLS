// text_translate.cpp — TEXT_TRANSLATE v1.0.0 (kendi kullanımımız için C++)
//
// ÜCRETSİZ çeviri motorları tek C++ ikiliğinde (Python a/text_translate ile
// aynı motorlar + aynı CLI):
//
//   google         S   Chrome'un çeviri motoru (translate_a, client=gtx) —
//                    anahtarsız, 249 dil, dil algılama (sl=auto)
//   deepl          S   DeepL API Free (api-free.deepl.com) — anahtarla
//                    500.000 karakter/ay ücretsiz
//   mymemory       A-  MyMemory — anahtarsız, ~5.000 kelime/gün/IP
//   libretranslate B   LibreTranslate — self-host Docker SINIRSIZ (--url)
//   apertium       C   Apertium apy — anahtarsız, kural tabanlı, sınırlı çift
//   auto               zincir: google → mymemory → deepl → libretranslate → apertium
//
// Kullanım:
//   ./text_translate "Merhaba dünya" --to en
//   ./text_translate "Hello" --to tr
//   ./text_translate "Guten Tag" --from de --to es
//   ./text_translate "..." --engine mymemory
//   ./text_translate "..." --engine deepl --api-key xxx:fx
//   ./text_translate "..." --engine libretranslate --url http://127.0.0.1:5000
//   ./text_translate --detect "これはペンです"
//   ./text_translate --file makale.txt --to en --out makale_en.txt
//   ./text_translate "..." --proxy socks5h://127.0.0.1:1080
//   ./text_translate --list-engines
//   ./text_translate --list-langs apertium    # canlı kurulu çiftler
//
// Derleme (bkz. build_linux.sh): AI_TOOLS/cpp kökünden common/ başlıklarıyla.

#include "common/httpx.hpp"
#include "common/json.hpp"
#include "common/util.hpp"
#include "common/args.hpp"

#ifdef _WIN32
#include "ca_bundle.h"   // gömülü CA demeti (Windows'ta sistem yolu yok) — -Isrc
#endif

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace tt {

static const char* UA =
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
    "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36";

struct EngineError : std::runtime_error {
    explicit EngineError(const std::string& m) : std::runtime_error(m) {}
};

// ---------------------------------------------------------------- yardımcılar
static bool looksCaptcha(const std::string& body) {
    return body.find("Sorry...") != std::string::npos ||
           body.find("unusual traffic") != std::string::npos ||
           body.find("/sorry/") != std::string::npos ||
           body.find("g-recaptcha") != std::string::npos;
}

// Uzun metni cümle sınırlarından parçala (GET URL tavanı ~2000).
static std::vector<std::string> splitChunks(const std::string& text, size_t mx) {
    std::vector<std::string> parts;
    std::string cur;
    size_t sentStart = 0;
    for (size_t i = 0; i <= text.size(); ++i) {
        bool end = (i == text.size());
        char c = end ? '\0' : text[i];
        if (end || c == '.' || c == '!' || c == '?' || c == '\n') {
            std::string sent = text.substr(sentStart, i - sentStart + (end ? 0 : 1));
            sentStart = i + 1;
            // cümleyi kelime kelime akıt (uzunluk sınırına saygılı)
            size_t s = 0;
            while (s < sent.size()) {
                size_t e = sent.find(' ', s);
                if (e == std::string::npos) e = sent.size();
                if (e > s) {
                    std::string w = sent.substr(s, e - s);
                    if (cur.empty()) cur = w;
                    else if (cur.size() + 1 + w.size() <= mx) cur += " " + w;
                    else { parts.push_back(cur); cur = w; }
                }
                s = e + 1;
            }
        }
    }
    if (!cur.empty()) parts.push_back(cur);
    if (parts.empty()) parts.push_back(text.substr(0, mx));
    return parts;
}

static std::string envOr(const char* name) {
    const char* v = getenv(name);
    return (v && *v) ? std::string(v) : std::string();
}

// JSON string gövde kaçışı (" \\ \n \t \r ve <0x20)
static std::string jsonEscape(const std::string& s) {
    std::string o;
    o.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\t': o += "\\t"; break;
            case '\r': o += "\\r"; break;
            case '\b': o += "\\b"; break;
            case '\f': o += "\\f"; break;
            default:
                if (c < 0x20) {
                    char buf[8]; snprintf(buf, sizeof(buf), "\\u%04x", c);
                    o += buf;
                } else o += (char)c;
        }
    }
    return o;
}

// tek HTTPS GET kolaylığı (SslCore: Python parmak izli OpenSSL çekirdeği)
static bool httpsGet(const std::string& url, const std::string& proxy,
                     long timeoutMs, const std::string& referer,
                     jt::SslCore::Resp& out, std::string& err) {
    jt::UrlParts u = jt::parseUrl(url);
    jt::SslCore sc;
    if (!sc.connect(u.host, u.port, proxy, timeoutMs)) {
        err = "bağlanılamadı: " + u.host;
        return false;
    }
    try {
        std::vector<std::pair<std::string, std::string>> hs = {
            {"User-Agent", UA}, {"Accept", "*/*"},
            {"Accept-Language", "tr-TR,tr;q=0.9,en;q=0.8"},
            {"Referer", referer}};
        out = sc.request("GET", u.rest, hs, "", u.host, u.scheme == "https", proxy, timeoutMs);
        return true;
    } catch (std::exception& e) {
        err = std::string("ağ: ") + e.what();
        return false;
    }
}

static bool httpsPostJson(const std::string& url, const std::string& body,
                          const std::vector<std::pair<std::string, std::string>>& extra,
                          long timeoutMs, jt::SslCore::Resp& out, std::string& err) {
    jt::UrlParts u = jt::parseUrl(url);
    jt::SslCore sc;
    if (!sc.connect(u.host, u.port, "", timeoutMs)) {
        err = "bağlanılamadı: " + u.host;
        return false;
    }
    std::vector<std::pair<std::string, std::string>> hs = {
        {"User-Agent", UA}, {"Accept", "application/json"},
        {"Content-Type", "application/json"}};
    for (auto& h : extra) hs.push_back(h);
    try {
        out = sc.request("POST", u.rest, hs, body, u.host, u.scheme == "https", "", timeoutMs);
        return true;
    } catch (std::exception& e) {
        err = std::string("ağ: ") + e.what();
        return false;
    }
}

// ================================================================== GOOGLE
// Chrome'un çeviri motoru (client=gtx). dj=1 → temiz JSON yanıt.
struct GtResult {
    std::string text;
    std::string detected;
    std::string srcTranslit;   // kaynak metnin Latin okunuşu
    std::string translit;      // çevirinin okunuşu
    std::vector<std::string> alternates;
};

static bool googleOnce(const std::string& chunk, const std::string& src,
                       const std::string& tgt, const std::string& extraDt,
                       const std::string& proxy, long timeoutMs,
                       GtResult& out, std::string& err) {
    std::string q = jt::urlEncode(chunk);
    std::string path = "/translate_a/single?client=gtx&sl=" + src + "&tl=" + tgt +
                       "&dj=1&dt=t" + extraDt + "&q=" + q;
    jt::SslCore::Resp r;
    if (!httpsGet("https://translate.googleapis.com" + path, proxy, timeoutMs,
                  "https://translate.google.com/", r, err))
        return false;
    if (r.code != 200 || looksCaptcha(r.body)) {
        err = "google HTTP " + std::to_string(r.code) +
              " — bu IP'ye captcha basıldı (verimerkezi IP'lerde olur; ev IP'si "
              "geçer). Çözüm: --proxy socks5h://127.0.0.1:1080 (WARP: "
              "Net_VPN/warp_vpn.py serve) ya da --engine mymemory";
        return false;
    }
    try {
        auto j = jt::Json::parse(r.body);
        const jt::Json* jsent = j->get("sentences");
        if (!jsent || !jsent->isArr()) { err = "google: beklenmedik yanıt"; return false; }
        std::string text;
        for (auto& s : jsent->arr) {
            const jt::Json* t = s->get("trans");
            if (t && t->isStr()) text += t->asStr();
            const jt::Json* stl = s->get("src_translit");
            if (stl && stl->isStr())
                out.srcTranslit += (out.srcTranslit.empty() ? "" : " ") + stl->asStr();
            const jt::Json* tl = s->get("translit");
            if (tl && tl->isStr())
                out.translit += (out.translit.empty() ? "" : " ") + tl->asStr();
        }
        const jt::Json* jsrc = j->get("src");
        if (jsrc && jsrc->isStr()) out.detected = jsrc->asStr();
        const jt::Json* jalt = j->get("alternative_translations");
        if (jalt && jalt->isArr()) {
            for (auto& a : jalt->arr) {
                const jt::Json* jw = a->get("alternative");
                if (jw && jw->isArr())
                    for (auto& w : jw->arr) {
                        const jt::Json* jp = w->get("word_postproc");
                        if (jp && jp->isStr()) out.alternates.push_back(jp->asStr());
                    }
            }
        }
        out.text = text;
        return true;
    } catch (std::exception& e) {
        err = std::string("google JSON: ") + e.what();
        return false;
    }
}

static bool googleTranslate(const std::string& text, const std::string& src,
                            const std::string& tgt, bool wantAlt, bool wantRm,
                            const std::string& proxy, long timeoutMs,
                            GtResult& out, std::string& err) {
    std::string extraDt;
    if (wantAlt) extraDt += "&dt=at";
    if (wantRm) extraDt += "&dt=rm";
    std::string acc;
    for (auto& chunk : splitChunks(text, 1400)) {
        GtResult r;
        if (!googleOnce(chunk, src, tgt, extraDt, proxy, timeoutMs, r, err))
            return false;
        if (!acc.empty()) acc += "\n";
        acc += r.text;
        if (out.detected.empty()) {
            out.detected = r.detected;
            out.srcTranslit = r.srcTranslit;
            out.translit = r.translit;
            out.alternates = r.alternates;
        }
    }
    out.text = acc;
    return true;
}

static bool googleDetect(const std::string& text, const std::string& proxy,
                         long timeoutMs, std::string& code, std::string& err) {
    GtResult r;
    if (!googleTranslate(text.substr(0, 400), "auto", "en", false, false, proxy,
                         timeoutMs, r, err))
        return false;
    code = r.detected.empty() ? "?" : r.detected;
    return true;
}

// ================================================================== MYMEMORY
static bool mymemoryTranslate(const std::string& text, std::string src,
                              const std::string& tgt, const std::string& email,
                              const std::string& proxy, long timeoutMs,
                              std::string& out, std::string& detected,
                              std::string& err) {
    if (src == "auto" || src.empty()) {
        if (!googleDetect(text, proxy, timeoutMs, src, err)) return false;
        if (src == "?" || src.empty()) {
            err = "kaynak dil algılanamadı — --from ile belirt (örn. --from tr)";
            return false;
        }
        detected = src;
    }
    for (auto& chunk : splitChunks(text, 450)) {
        std::string url =
            "https://api.mymemory.translated.net/get?q=" + jt::urlEncode(chunk) +
            "&langpair=" + jt::urlEncode(src + "|" + tgt);
        if (!email.empty()) url += "&de=" + jt::urlEncode(email);
        jt::SslCore::Resp r;
        if (!httpsGet(url, proxy, timeoutMs, "https://mymemory.translated.net/", r, err))
            return false;
        if (r.code == 429) {
            err = "MyMemory günlük kotası doldu (429; paylaşımlı IP'lerde çabuk "
                  "dolar). Yarın sıfırlanır, --email ile 50.000'e yükselir, "
                  "veya --engine google";
            return false;
        }
        if (r.code != 200) { err = "mymemory HTTP " + std::to_string(r.code); return false; }
        try {
            auto j = jt::Json::parse(r.body);
            const jt::Json* jrd = j->get("responseData");
            std::string t = (jrd && jrd->get("translatedText") &&
                            jrd->get("translatedText")->isStr())
                               ? jrd->get("translatedText")->asStr() : "";
            const jt::Json* jdet = j->get("responseDetails");
            std::string det = (jdet && jdet->isStr()) ? jdet->asStr() : "";
            if (t.find("MYMEMORY WARNING") != std::string::npos ||
                det.find("MYMEMORY WARNING") != std::string::npos) {
                err = "MyMemory günlük ücretsiz kotası bitti — yarın sıfırlanır; "
                      "--email ile 50.000 kelime/gün; veya --engine google";
                return false;
            }
            if (t.empty()) { err = "mymemory boş yanıt"; return false; }
            if (!out.empty()) out += "\n";
            out += t;
        } catch (std::exception& e) {
            err = std::string("mymemory JSON: ") + e.what();
            return false;
        }
    }
    return true;
}

// ================================================================== DEEPL
static bool deeplTranslate(const std::string& text, const std::string& tgt,
                           const std::string& src, const std::string& apiKey,
                           long timeoutMs, std::string& out, std::string& err) {
    std::string key = apiKey.empty() ? envOr("DEEPL_API_KEY") : apiKey;
    if (key.empty()) key = envOr("DEEPL_AUTH_KEY");
    if (key.empty()) {
        err = "DeepL anahtarı yok. Ücretsiz: deepl.com/pro#api → 'DeepL API Free' "
              "(500.000 karakter/ay) → --api-key veya DEEPL_API_KEY";
        return false;
    }
    std::string host = (key.size() > 3 && key.substr(key.size() - 3) == ":fx")
                           ? "api-free.deepl.com" : "api.deepl.com";
    std::string body = "{\"text\":[";
    auto chunks = splitChunks(text, 2000);
    for (size_t i = 0; i < chunks.size(); ++i) {
        if (i) body += ",";
        body += "\"" + tt::jsonEscape(chunks[i]) + "\"";
    }
    body += "],\"target_lang\":\"" + tgt + "\"";
    if (src != "auto" && !src.empty()) {
        std::string up;
        for (char c : src) {
            if (c == '-') continue;
            up += (char)toupper((unsigned char)c);
        }
        body += ",\"source_lang\":\"" + up + "\"";
    }
    body += "}";
    jt::SslCore::Resp r;
    if (!httpsPostJson("https://" + host + "/v2/translate", body,
                      {{"Authorization", "DeepL-Auth-Key " + key}}, timeoutMs, r, err))
        return false;
    if (r.code == 403) { err = "DeepL anahtar geçersiz"; return false; }
    if (r.code == 456) { err = "DeepL karakter kotası bitti"; return false; }
    if (r.code != 200) {
        err = "DeepL HTTP " + std::to_string(r.code) + ": " + r.body.substr(0, 160);
        return false;
    }
    try {
        auto j = jt::Json::parse(r.body);
        const jt::Json* jts = j->get("translations");
        if (!jts || !jts->isArr()) { err = "DeepL boş yanıt"; return false; }
        for (auto& t : jts->arr) {
            const jt::Json* tx = t->get("text");
            if (tx && tx->isStr()) {
                if (!out.empty()) out += "\n";
                out += tx->asStr();
            }
        }
        return true;
    } catch (std::exception& e) {
        err = std::string("DeepL JSON: ") + e.what();
        return false;
    }
}

// ================================================================== LIBRETRANSLATE
static bool libreTranslate(const std::string& text, const std::string& tgt,
                            const std::string& src, const std::string& urlIn,
                            const std::string& apiKeyIn, long timeoutMs,
                            std::string& out, std::string& err) {
    std::string u = urlIn.empty() ? envOr("LIBRETRANSLATE_URL") : urlIn;
    std::string key = apiKeyIn.empty() ? envOr("LIBRETRANSLATE_KEY") : apiKeyIn;
    if (u.empty()) {
        err = "LibreTranslate adresi yok. Kendi örneğini başlat (ücretsiz): "
              "docker run -ti --rm -p 5000:5000 libretranslate/libretranslate "
              "→ --url http://127.0.0.1:5000 (genel örnekler 2026'da çoğunlukla kapalı)";
        return false;
    }
    std::string base = (u.rfind("http", 0) == 0) ? u : "http://" + u;
    if (!base.empty() && base.back() == '/') base.pop_back();
    for (auto& chunk : splitChunks(text, 1800)) {
        std::string body = "{\"q\":\"" + tt::jsonEscape(chunk) + "\",\"source\":\"" +
                           (src.empty() ? "auto" : src) + "\",\"target\":\"" + tgt +
                           "\",\"format\":\"text\"";
        if (!key.empty()) body += ",\"api_key\":\"" + key + "\"";
        body += "}";
        jt::SslCore::Resp r;
        if (!httpsPostJson(base + "/translate", body, {}, timeoutMs, r, err))
            return false;
        if (r.code != 200) {
            err = "LibreTranslate HTTP " + std::to_string(r.code) + ": " +
                  r.body.substr(0, 160);
            return false;
        }
        try {
            auto j = jt::Json::parse(r.body);
            const jt::Json* tx = j->get("translatedText");
            if (!tx || !tx->isStr()) { err = "LibreTranslate boş çeviri"; return false; }
            if (!out.empty()) out += "\n";
            out += tx->asStr();
        } catch (std::exception& e) {
            err = std::string("LibreTranslate JSON: ") + e.what();
            return false;
        }
    }
    return true;
}

// ================================================================== APERTIUM
static bool apertiumTranslate(const std::string& text, const std::string& src,
                               const std::string& tgt, long timeoutMs,
                               std::string& out, std::string& err) {
    if (src == "auto" || src.empty()) {
        err = "Apertium 'auto' kaynak desteklemez — --from ile belirt "
              "(sınırlı dil çiftleri)";
        return false;
    }
    for (auto& chunk : splitChunks(text, 1800)) {
        std::string url = "https://www.apertium.org/apy/translate?langpair=" +
                          jt::urlEncode(src + "|" + tgt) +
                          "&q=" + jt::urlEncode(chunk);
        jt::SslCore::Resp r;
        if (!httpsGet(url, "", timeoutMs, "https://www.apertium.org/", r, err))
            return false;
        if (r.code != 200) {
            err = "Apertium HTTP " + std::to_string(r.code) +
                  " (çift kurulu olmayabilir — --list-langs apertium ile canlı listeye bak)";
            return false;
        }
        try {
            auto j = jt::Json::parse(r.body);
            const jt::Json* jrd = j->get("responseData");
            const jt::Json* tx = jrd ? jrd->get("translatedText") : nullptr;
            if (!tx || !tx->isStr()) { err = "Apertium boş yanıt"; return false; }
            if (!out.empty()) out += "\n";
            out += tx->asStr();
        } catch (std::exception& e) {
            err = std::string("Apertium JSON: ") + e.what();
            return false;
        }
    }
    return true;
}

} // namespace tt

// ====================================================================== CLI
int main(int argc, char** argv) {
    jt::ArgParser ap("text_translate",
                     "TEXT_TRANSLATE v1.0.0 — ücretsiz çeviri motorları tek araçta "
                     "(auto: google → mymemory → deepl → libretranslate → apertium)");
    ap.addPos("text", "çevrilecek metin (veya --file)", true);
    ap.add("--from", "str", "auto", true, "kaynak dil (örn. tr; öntanımlı auto = algıla)");
    ap.add("--to", "str", "en", true, "hedef dil (öntanımlı en)");
    ap.add("--engine", "str", "auto", true,
           "motor: google|deepl|mymemory|libretranslate|apertium|auto");
    ap.add("--api-key", "str", "", false, "DeepL anahtarı (veya DEEPL_API_KEY ortam değişkeni)");
    ap.add("--email", "str", "", false, "MyMemory kota e-postası (50.000 kelime/gün)");
    ap.add("--url", "str", "", false, "LibreTranslate adresi (örn. http://127.0.0.1:5000)");
    ap.add("--proxy", "str", "", false,
           "proxy (ör. socks5h://127.0.0.1:1080 — google captcha çözümü: WARP)");
    ap.add("--no-fallback", "flag", "", false, "auto zincirinde diğer motora düşme");
    ap.add("--alternates", "flag", "", false, "alternatif çevirileri göster (google)");
    ap.add("--translit", "flag", "", false, "okunuş (transliterasyon) göster (google)");
    ap.add("--detect", "str", "", false, "yalnızca dili tespit et");
    ap.add("--file", "str", "", false, "uzun metin dosyası → parça parça çevir");
    ap.add("--out", "str", "", false, "çeviriyi dosyaya yaz");
    ap.add("--json", "flag", "", false, "makine çıktısı (JSON)");
    ap.add("--timeout", "double", "60", true, "istek zaman aşımı (sn)");
    ap.add("--list-engines", "flag", "", false, "motor tablosu");
    ap.add("--list-langs", "str", "", false, "motorun dilleri (google|deepl|apertium)");
    ap.parse(argc, argv, "1.0.0");
    auto has = [&](const std::string& n) { return ap.has(n); };
    auto getFlag = [&](const std::string& n) { return ap.hasFlag(n); };
    auto getStr = [&](const std::string& n) { return ap.get(n); };
    auto getDbl = [&](const std::string& n) { return ap.getDblOr(n, 0.0); };

    long timeoutMs = (long)(getDbl("timeout") * 1000.0);

    if (getFlag("list-engines")) {
        printf("%-15s %-4s %-9s %s\n", "MOTOR", "TIER", "ANAHTAR", "AÇIKLAMA");
        printf("%-15s %-4s %-9s %s\n", "google", "S", "hayır",
               "Chrome'un çeviri motoru (gtx) — anahtarsız, 249 dil, dil algılama");
        printf("%-15s %-4s %-9s %s\n", "deepl", "S", "gerekli",
               "DeepL API Free — 500.000 karakter/ay ücretsiz anahtar");
        printf("%-15s %-4s %-9s %s\n", "mymemory", "A-", "hayır",
               "MyMemory — anahtarsız, ~5.000 kelime/gün/IP (--email ile 50k)");
        printf("%-15s %-4s %-9s %s\n", "libretranslate", "B", "hayır",
               "LibreTranslate — self-host Docker SINIRSIZ (--url)");
        printf("%-15s %-4s %-9s %s\n", "apertium", "C", "hayır",
               "Apertium APy — anahtarsız, kural tabanlı, sınırlı dil çifti");
        return 0;
    }
    if (has("list-langs")) {
        std::string eng = getStr("list-langs");
        if (eng == "google") {
            printf("google (Chrome motoru) — 249 dil. Sık kullanılanlar "
                   "(tam tablo: a/text_translate/text_translate.py --list-langs google):\n");
            printf("  tr en de fr es it pt ru ar fa zh-CN zh-TW ja ko hi ur id ms th vi\n"
                   "  nl pl uk el he hu cs sk ro bg sr hr sl sq mk bs az kk uz ky tg tk\n"
                   "  mn hy ka am sw zu af sv no da fi is et lv lt be ca gl eu cy ga mt\n"
                   "  lb la eo bn ta te ml kn mr gu pa si ne my km lo tl ceb jv su ha\n"
                   "  yo ig so ps ku sd ug yue\n");
        } else if (eng == "deepl") {
            printf("deepl: tr en de fr es it pt nl pl ru uk bg el hu cs sk da sv fi\n"
                   "       et lv lt sl ro id ja ko zh ar he nb\n");
        } else if (eng == "apertium") {
            jt::SslCore::Resp r;
            std::string ferr;
            if (tt::httpsGet("https://www.apertium.org/apy/listPairs", "", timeoutMs,
                             "https://www.apertium.org/", r, ferr) && r.code == 200) {
                try {
                    auto j = jt::Json::parse(r.body);
                    const jt::Json* arr = j->get("responseData");
                    if (!arr) arr = j.get();
                    if (arr && arr->isArr())
                        for (auto& p : arr->arr) {
                            const jt::Json* s = p->get("sourceLanguage");
                            const jt::Json* t = p->get("targetLanguage");
                            if (s && t && s->isStr() && t->isStr())
                                printf("  %s → %s\n", s->asStr().c_str(), t->asStr().c_str());
                        }
                } catch (std::exception& e) {
                    fprintf(stderr, "[!] apertium listesi: %s\n", e.what());
                }
            } else {
                fprintf(stderr, "[!] apertium listesi alınamadı: %s\n", ferr.c_str());
            }
        } else {
            fprintf(stderr,
                    "[!] --list-langs şunlardan biri olsun: google deepl apertium\n");
            return 1;
        }
        return 0;
    }
    if (has("detect")) {
        std::string code, err;
        if (!tt::googleDetect(getStr("detect"), "", timeoutMs, code, err)) {
            fprintf(stderr, "[!] %s\n", err.c_str());
            return 2;
        }
        printf("%s\n", code.c_str());
        return 0;
    }

    std::string text;
    auto posArgs = ap.getList("text");
    for (auto& p : posArgs) { if (!text.empty()) text += ' '; text += p; }
    if (has("file")) {
        std::string p = getStr("file");
        std::string data = jt::readFile(p);
        if (data.empty()) {
            fprintf(stderr, "hata: dosya okunamadı/boş: %s\n", p.c_str());
            return 1;
        }
        text = data;
    }
    if (text.empty()) {
        fprintf(stderr,
                "Örnekler:\n"
                "  ./text_translate \"Merhaba dünya\" --to en\n"
                "  ./text_translate --file makale.txt --to de --out makale_de.txt\n"
                "  ./text_translate \"star\" --to tr --alternates\n"
                "  ./text_translate --detect \"これはペンです\"\n");
        return 1;
    }

    std::string engine = getStr("engine");
    std::string src = getStr("from");
    std::string tgt = getStr("to");
    std::string proxy = has("proxy") ? getStr("proxy") : "";
    bool wantAlt = getFlag("alternates");
    bool wantRm = getFlag("translit");
    bool fallback = !getFlag("no-fallback");

    std::vector<std::string> chain =
        (engine == "auto")
            ? std::vector<std::string>{"google", "mymemory", "deepl",
                                       "libretranslate", "apertium"}
            : std::vector<std::string>{engine};

    std::string finalText, usedEngine, detected, translit, altLine;
    std::vector<std::string> tried;
    bool ok = false;
    std::string lastErr;

    for (auto& eng : chain) {
        std::string err;
        if (eng == "google") {
            tt::GtResult r;
            if (tt::googleTranslate(text, src, tgt, wantAlt, wantRm, proxy,
                                    timeoutMs, r, err)) {
                finalText = r.text;
                usedEngine = "google";
                detected = r.detected;
                translit = r.srcTranslit.empty() ? r.translit : r.srcTranslit;
                for (size_t i = 0; i < r.alternates.size() && i < 8; ++i)
                    altLine += (i ? ", " : "") + r.alternates[i];
                ok = true;
            } else lastErr = err;
        } else if (eng == "mymemory") {
            std::string out, det;
            if (tt::mymemoryTranslate(text, src, tgt,
                                      has("email") ? getStr("email") : "",
                                      proxy, timeoutMs, out, det, err)) {
                finalText = out;
                usedEngine = "mymemory";
                detected = det;
                ok = true;
            } else lastErr = err;
        } else if (eng == "deepl") {
            std::string out;
            if (tt::deeplTranslate(text, tgt, src,
                                   has("api-key") ? getStr("api-key") : "",
                                   timeoutMs, out, err)) {
                finalText = out;
                usedEngine = "deepl";
                ok = true;
            } else lastErr = err;
        } else if (eng == "libretranslate") {
            std::string out;
            if (tt::libreTranslate(text, tgt, src,
                                    has("url") ? getStr("url") : "", "",
                                    timeoutMs, out, err)) {
                finalText = out;
                usedEngine = "libretranslate";
                ok = true;
            } else lastErr = err;
        } else if (eng == "apertium") {
            std::string out;
            if (tt::apertiumTranslate(text, src, tgt, timeoutMs, out, err)) {
                finalText = out;
                usedEngine = "apertium";
                ok = true;
            } else lastErr = err;
        } else {
            lastErr = "bilinmeyen motor: " + eng;
            break;
        }
        if (ok) break;
        tried.push_back(eng + ": " + lastErr);
        if (!fallback) break;
    }

    if (!ok) {
        for (auto& t : tried) fprintf(stderr, "  -> %s\n", t.c_str());
        fprintf(stderr, "[TÜM MOTORLAR BAŞARISIZ] en son hata yukarıda\n");
        return 2;
    }

    if (has("out")) {
        std::string p = getStr("out");
        std::ofstream f(p, std::ios::binary);
        f << finalText;
        fprintf(stderr, "[→] %s (%zu karakter)\n", p.c_str(), finalText.size());
    }
    if (getFlag("json")) {
        printf("{\n  \"ok\": true,\n  \"engine\": \"%s\",\n  \"text\": \"%s\",\n"
               "  \"detected\": \"%s\",\n  \"target\": \"%s\"\n}\n",
               usedEngine.c_str(), tt::jsonEscape(finalText).c_str(),
               detected.c_str(), tgt.c_str());
        return 0;
    }
    printf("%s\n", finalText.c_str());
    if (!detected.empty() && src == "auto")
        fprintf(stderr, "\n[algılanan dil: %s — motor: %s]\n",
                detected.c_str(), usedEngine.c_str());
    if (!translit.empty() && wantRm)
        fprintf(stderr, "[okunuş] %s\n", translit.c_str());
    if (!altLine.empty() && wantAlt)
        fprintf(stderr, "[alternatifler] %s\n", altLine.c_str());
    return 0;
}
