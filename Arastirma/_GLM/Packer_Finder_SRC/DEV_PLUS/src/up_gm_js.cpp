// ============================================================================
// up_gm_js.cpp — GOD MOD JS deobfuscation motoru (statik, JS VM'siz)
// Kaynak disiplini: relative/synchrony (string-array + rotation + calcShift),
// ben-sb/obfuscator-io-deobfuscator (BASE64 alfabe + RC4 sarmalayıcı),
// lelinhtinh/de4js (çoklu motor tespiti), j4k0xb/webcrack (webpack),
// aemkei/jsfuck (primitifler), echo094/decode-js (sojson/jjencode)
// ============================================================================
#include "gm_crypto.hpp"
#include <cstring>
#include <cstdio>
#include <string>
#include <vector>
#include <regex>
#include <functional>

namespace thanos { namespace up { namespace gmjs {

using gmc::Bytes;

// ============================================================ yardımcılar
static std::string js_strings(const uint8_t* d, size_t n, size_t maxOut = 0x60000) {
    std::string s;
    s.reserve(std::min(n, maxOut));
    for (size_t i = 0; i < n && s.size() < maxOut; ++i) {
        if (d[i] >= 0x20 && d[i] < 127) s.push_back(char(d[i]));
        else s.push_back(' ');
    }
    return s;
}

// ============================================================ obfuscator.io
// Dizi bildirimi: var _0xabc = ["a","b",...];  veya  'a|b|c'.split('|')
struct StrArray {
    std::vector<std::string> items;
    std::string name;
    size_t pos = 0;
};
static bool find_string_array(const std::string& src, StrArray& out) {
    // ben-sb: doğrudan dizi veya split('|') varyantı
    static std::regex reDirect(R"((?:var|let|const)\s+([\$\w]+)\s*=\s*\[((?:"(?:[^"\\]|\\.)*"|'(?:[^'\\]|\\.)*')(?:\s*,\s*(?:"(?:[^"\\]|\\.)*"|'(?:[^'\\]|\\.)*'))*)\]\s*;)");
    static std::regex reSplit(R"((?:var|let|const)\s+([\$\w]+)\s*=\s*(['"])([^'"]*)\2\s*\.\s*split\s*\(\s*\2\s*\))");
    std::smatch m;
    if (std::regex_search(src, m, reDirect)) {
        out.name = m[1];
        static std::regex reItem(R"(("[^"\\]*(?:\\.[^"\\]*)*"|'[^'\\]*(?:\\.[^'\\]*)*'))");
        auto beg = std::sregex_iterator(m[2].first, m[2].second, reItem);
        for (auto it = beg; it != std::sregex_iterator(); ++it) {
            std::string v = it->str();
            if (v.size() >= 2) v = v.substr(1, v.size() - 2);
            out.items.push_back(v);
        }
        out.pos = m.position();
        return !out.items.empty();
    }
    if (std::regex_search(src, m, reSplit)) {
        out.name = m[1];
        std::string body = m[3];
        size_t p = 0;
        while (p <= body.size()) {
            size_t q = body.find('|', p);
            if (q == std::string::npos) { out.items.push_back(body.substr(p)); break; }
            out.items.push_back(body.substr(p, q - p));
            p = q + 1;
        }
        out.pos = m.position();
        return true;
    }
    return false;
}

// çözücü sarmalayıcı ofseti: NAME = NAME - 0x123; (ben-sb isBasicStringArrayWrapper)
static bool find_decoder_offset(const std::string& src, const std::string& arrName,
                                long& offset) {
    std::string esc;
    for (char c : arrName) if (c == '$') esc += "\\$";
    else esc.push_back(c);
    static std::vector<std::string> pats;
    std::regex re(R"(([\$\w]+)\s*=\s*([\$\w]+)\s*-\s*(0x[0-9a-fA-F]+|\d+)\s*;)");
    auto beg = std::sregex_iterator(src.begin(), src.end(), re);
    for (auto it = beg; it != std::sregex_iterator(); ++it) {
        std::smatch m = *it;
        if (m[2] == arrName || m[1] == arrName) {
            std::string v = m[3];
            long val = strtol(v.c_str(), nullptr, v.rfind("0x", 0) == 0 ? 16 : 10);
            offset = val;   // '-' işareti: dizin = d[0] - val? ben-sb: a = a - 0x1f4 -> offset NEGATIF
            // ben-sb: stringArray[index + offset] with offset = -N (cikarma)
            offset = -val;
            return true;
        }
    }
    return false;
}

// BASE64 özel alfabe çözücü (ben-sb stringRevealer: d=c%4?d*64+e:e; ...)
static bool custom_b64_decode(const std::string& in, const std::string& alphabet, std::string& out) {
    if (alphabet.size() != 64) return false;
    out.clear();
    uint32_t acc = 0; int bits = 0; int c = 0;
    for (char ch : in) {
        size_t e = alphabet.find(ch);
        if (e == std::string::npos) continue;
        // d = c%4 ? d*64+e : e; if (c++%4) out += 255 & (d >> ((-2*c)&6))
        uint32_t d = (c % 4) ? acc * 64 + uint32_t(e) : uint32_t(e);
        acc = d;
        if (c++ % 4) out.push_back(char(255 & (d >> ((-2 * c) & 6))));
    }
    // %XX -> UTF-8 çözümü
    std::string dec;
    for (size_t i = 0; i < out.size(); ++i) {
        if (out[i] == '%' && i + 2 < out.size()) {
            int hv = 0;
            bool ok = true;
            for (int k = 1; k <= 2; ++k) {
                char h = out[i + k]; hv <<= 4;
                if (h >= '0' && h <= '9') hv |= h - '0';
                else if (h >= 'a' && h <= 'f') hv |= h - 'a' + 10;
                else if (h >= 'A' && h <= 'F') hv |= h - 'A' + 10;
                else { ok = false; break; }
            }
            if (ok) { dec.push_back(char(hv)); i += 2; continue; }
        }
        dec.push_back(out[i]);
    }
    out = std::move(dec);
    return true;
}

// RC4 (synchrony: b64 sonrası standart RC4)
static Bytes rc4_bytes(const Bytes& key, Bytes data) {
    gmc::Rc4 r; r.init(key); r.stream(data.data(), data.size());
    return data;
}

// döndürme: arr.push(arr.shift()) + parseInt zinciri -> breakCond (ben-sb rotation)
// Zincir: -?parseInt(dec(N)) / L [+*] M  ==  stopValue
struct JsDecoder {
    StrArray arr;
    long offset = 0;
    int kind = 0;             // 0=basic 1=base64 2=rc4
    std::string alphabet;     // base64 için
    std::string rc4KeyConst;  // rc4 ikinci arg sabiti (dec(i,'key'))
    bool parse(const std::string& src) {
        if (!find_string_array(src, arr)) return false;
        if (!find_decoder_offset(src, arr.name, offset)) {
            // dizin düz erişim — ofset 0
            offset = 0;
        }
        // BASE64/RC4: 65 karakterlik alfabe sabiti (ben-sb BASE_64_WRAPPER_REGEX)
        static std::regex reAlpha(R"((['"])([A-Za-z0-9+\/=]{65})\1)");
        std::smatch ma;
        if (std::regex_search(src, ma, reAlpha)) {
            alphabet = ma[2];
            kind = 1;
            // RC4: sarmalayıcıda charCodeAt ^ ... % 256 kalıbı
            static std::regex reRc4(R"(String\.fromCharCode\([^)]*charCodeAt\([^)]*\)\s*\^)");
            if (std::regex_search(src, reRc4)) kind = 2;
        }
        return true;
    }
    bool decode(size_t index, std::string& out) const {
        long idx = long(index) + offset;
        if (idx < 0 || size_t(idx) >= arr.items.size()) return false;
        std::string v = arr.items[size_t(idx)];
        if (kind == 0) { out = v; return true; }
        // base64 özel alfabe
        std::string b;
        if (!custom_b64_decode(v, alphabet.substr(0, 64), b)) return false;
        if (kind == 1) { out = b; return true; }
        // rc4: anahtar = dec çağrısının 2. arg'ı — sarmalayıcı gövdesinden (kaba: dizi ilk girdisi)
        std::string keyStr = rc4KeyConst.empty() ? "0" : rc4KeyConst;
        Bytes key(keyStr.begin(), keyStr.end());
        Bytes data(b.begin(), b.end());
        Bytes dec = rc4_bytes(key, data);
        out.assign(dec.begin(), dec.end());
        return true;
    }
    size_t rotateTo(int stopValue, const std::vector<std::pair<int,int>>& chain) {
        // zincir: (index,literal) çiftleri; toplam == stopValue olana dek döndür
        for (size_t iter = 0; iter < arr.items.size() * 2; ++iter) {
            // zinciri değerlendir: her dec(N) çağrısını çöz, parseInt al
            double total = 0;
            bool first = true;
            for (auto& pr : chain) {
                std::string v;
                if (!decode(size_t(pr.first), v)) break;
                // parseInt: baştaki rakamlar
                long pv = strtol(v.c_str(), nullptr, 10);
                double x = double(pv) / double(pr.second);
                if (first) { total = x; first = false; } else total += x;
            }
            long tot = long(total);
            if (tot == stopValue) return iter;
            // döndür
            if (arr.items.empty()) break;
            arr.items.push_back(arr.items.front());
            arr.items.erase(arr.items.begin());
        }
        return SIZE_MAX;
    }
};

// ana çözümleyici: kaynakta dec(0x123) çağrılarını çöz
struct JsDeobfResult {
    bool ok = false;
    std::string engine, detail;
    size_t decodedCalls = 0;
    std::string output;
};
JsDeobfResult js_deobfuscate(const uint8_t* d, size_t n) {
    JsDeobfResult res;
    std::string src = js_strings(d, n);
    // 1) p.a.c.k.e.r (Dean Edwards): eval(function(p,a,c,k,e,...))
    static std::regex rePacker(R"(eval\(function\(p,a,c,k,e,[\s\S]{0,80}?\}\()");
    if (std::regex_search(src, rePacker)) {
        res.ok = true; res.engine = "p.a.c.k.e.r (Dean Edwards)";
        // statik çözüm: p=p.replace(new RegExp('\b'+e(c)+'\b','g'),k[c]) semantiği
        // radix-a kodlu dizinler + k[] tablosu — kablolı çözüm:
        static std::regex reArgs(R"(\}\(['"]([^'"]*)['"],\s*(\d+)\s*,\s*(\d+)\s*,\s*['"]([^'"]*)['"]\.split\(['"]\|['"]\))");
        std::smatch m;
        if (std::regex_search(src, m, reArgs)) {
            std::string payload = m[1];
            int radix = atoi(std::string(m[2]).c_str());
            std::string kstr = m[4];
            std::vector<std::string> k;
            size_t p = 0;
            while (p <= kstr.size()) {
                size_t q = kstr.find('|', p);
                if (q == std::string::npos) { k.push_back(kstr.substr(p)); break; }
                k.push_back(kstr.substr(p, q - p)); p = q + 1;
            }
            // radix-a sayı token'larını k[c] ile değiştir
            std::string out; out.reserve(payload.size() * 2);
            for (size_t i = 0; i < payload.size(); ++i) {
                // token yakala: [0-9a-zA-Z] dizisi
                if (isalnum((unsigned char)payload[i])) {
                    size_t j = i;
                    uint64_t val = 0; int len = 0;
                    while (j < payload.size() && isalnum((unsigned char)payload[j])) {
                        int digit;
                        char c = payload[j];
                        if (c >= '0' && c <= '9') digit = c - '0';
                        else if (c >= 'a' && c <= 'z') digit = c - 'a' + 10;
                        else digit = c - 'A' + 36;
                        if (digit >= radix) break;
                        val = val * uint64_t(radix) + uint64_t(digit);
                        ++j; ++len;
                    }
                    if (len && val < k.size() && !k[size_t(val)].empty()) {
                        out += k[size_t(val)];
                        i = j - 1;
                        ++res.decodedCalls;
                    } else out.push_back(payload[i]);
                } else out.push_back(payload[i]);
            }
            res.output = std::move(out);
            res.detail = "payload çözüldü (radix=" + std::to_string(radix) + ", " + std::to_string(k.size()) + " kelime)";
        } else res.detail = "tespit edildi (argümanlar ayrıştırılamadı)";
        return res;
    }
    // 2) obfuscator.io
    JsDecoder dec;
    if (dec.parse(src)) {
        res.ok = true;
        res.engine = "obfuscator.io";
        const char* kinds[] = {"basit dizi", "base64 (özel alfabe)", "base64+RC4"};
        res.detail = std::string(kinds[dec.kind]) + ", dizi=" + dec.arr.name +
                     ", ofset=" + std::to_string(dec.offset);
        // çağrıları çöz: dec(0x123) / dec(0x123,'key')
        std::string esc;
        for (char c : dec.arr.name) if (c == '$') esc += "\\$"; else esc.push_back(c);
        // çözücü adı: dizi adı ≠ çağrı adı olabilir — genel: \w+\(0x...\)
        static std::regex reCall(R"(([\$\w]+)\(\s*(0x[0-9a-fA-F]+|\d+)\s*(?:,\s*(['"]([^'"]*)['"]))?\s*\))");
        // yalnız çağrı adı çözücüyse (diziyi referans alan işlev) — kabaca: hepsi
        std::string out = src;
        size_t calls = 0;
        std::smatch m;
        std::string rebuilt;
        auto beg = std::sregex_iterator(src.begin(), src.end(), reCall);
        std::vector<std::pair<size_t, size_t>> spans;
        std::vector<std::string> vals;
        for (auto it = beg; it != std::sregex_iterator(); ++it) {
            std::smatch mm = *it;
            std::string idxStr = mm[2];
            long idx = strtol(idxStr.c_str(), nullptr, idxStr.rfind("0x", 0) == 0 ? 16 : 10);
            std::string v;
            // rc4 anahtarı: 3. arg
            if (mm[4].matched && !mm[4].str().empty())
                const_cast<JsDecoder&>(dec).rc4KeyConst = mm[4].str();
            if (dec.decode(size_t(idx), v)) {
                spans.push_back({mm.position(), mm.position() + mm.length()});
                vals.push_back(v);
                ++calls;
            }
        }
        // yerine koy (sondan başa)
        for (size_t i = spans.size(); i-- > 0; ) {
            std::string q = "\"";
            std::string v = vals[i];
            for (auto& c : v) if (c == '"' || c == '\\') { v.insert(v.find(c), "\\"); }
            out.replace(spans[i].first, spans[i].second - spans[i].first, q + v + q);
        }
        res.decodedCalls = calls;
        res.output = std::move(out);
        if (calls) res.detail += "; " + std::to_string(calls) + " çağrı çözüldü";
        return res;
    }
    // 3) jsfuck
    {
        std::string stripped;
        for (char c : src) if (strchr("[]()!+", c)) stripped.push_back(c);
        if (stripped.size() > src.size() / 2 && src.size() > 64) {
            res.ok = true; res.engine = "JSFuck";
            res.detail = "alfabet []()!+ yoğunluğu " + std::to_string(stripped.size() * 100 / src.size()) + "%";
            return res;
        }
    }
    return res;
}

// ============================================================ tespit tablosu
struct JsDetect { const char* engine; const char* detail; int conf; };
std::vector<JsDetect> js_detect(const uint8_t* d, size_t n) {
    std::vector<JsDetect> out;
    std::string src = js_strings(d, n);
    auto add = [&](const char* e, const char* det, int c) { out.push_back({e, det, c}); };
    // de4js main.js:203-244 tespit kümesi
    if (src.find("｀ｍ´）ﾉ ~┻━┻") != std::string::npos) add("aaencode", "kaomoji önyüzü", 95);
    if (src.find("$={___:++$,$$$$:(![]+\"\")[$]") != std::string::npos) add("jjencode", "$gv grameri", 95);
    {
        std::string stripped;
        for (char c : src) if (!strchr("[]()!+ \t\r\n", c)) stripped.push_back(c);
        if (src.size() > 128 && stripped.empty()) add("JSFuck", "yalnız []()!+", 99);
    }
    if (src.find("//Protected by WiseLoop") != std::string::npos || src.find(";eval(function(w,i,s,e)") != std::string::npos)
        add("WiseLoop", "PHP JS Obfuscator", 90);
    if (src.find("__webpack_require__") != std::string::npos) add("webpack", "bundle", 90);
    if (src.find("webpackChunk") != std::string::npos || src.find("webpackJsonp") != std::string::npos)
        add("webpack", "chunk/JSONP", 90);
    // obfuscator.io: _0x yoğunluğu + push/shift döndürme
    {
        size_t hex = 0;
        static std::regex re0x(R"(_0x[0-9a-f]{3,6})");
        hex = std::distance(std::sregex_iterator(src.begin(), src.end(), re0x), std::sregex_iterator());
        if (hex >= 5) {
            int conf = std::min(95, 55 + int(hex));
            if (src.find(".push(") != std::string::npos && src.find(".shift()") != std::string::npos)
                conf = 96;
            add("obfuscator.io", ("_0x tanımlayıcı x" + std::to_string(hex)).c_str(), conf);
        }
        static std::regex reObfCall(R"(\w+\(\s*-?\s*0x[0-9a-f]{2,6}\s*(,\s*['"][^'"]{0,64}['"])?\s*\))");
        size_t calls = std::distance(std::sregex_iterator(src.begin(), src.end(), reObfCall), std::sregex_iterator());
        if (calls >= 5 && hex < 5) add("obfuscator.io (hex çağrı)", ("dec(0x..) x" + std::to_string(calls)).c_str(), 85);
    }
    // js-confuser (MichaelXF): dispatcher function f(a,b,c=a,d=b) + magic 1346325351
    if (src.find("1346325351") != std::string::npos) add("JSConfuser", "spread-rest bayrağı", 85);
    if (src.find("jsjiami.com.v") != std::string::npos) add("sojson/jsjiami", "sürüm damgası", 97);
    if (src.find("删除版本号") != std::string::npos) add("sojson", "sürüm silme uyarısı (Çince)", 95);
    // Akamai BMP (bpre 1.7 sabitleri)
    if (src.find("_abck") != std::string::npos && src.find("bmak") != std::string::npos)
        add("Akamai BMP", "bmak + _abck çerezi", 95);
    else if (src.find("afSbep8yjnZUjq3aL010jO15Sawj2VZfdYK8uY90uxq") != std::string::npos)
        add("Akamai BMP", "api_public_key sabiti", 99);
    // TikTok WebMssdk
    if (src.find("X-Gnarly") != std::string::npos || src.find("_mssdk") != std::string::npos)
        add("TikTok WebMssdk", "X-Gnarly/_mssdk", 90);
    // sojson v5/v6: debugger koruması kalıbı
    if (src.find("debugger") != std::string::npos && src.find("setInterval") != std::string::npos &&
        src.find("constructor") != std::string::npos)
        add("obfuscator.io/debugger", "debugger+döngü koruması", 70);
    // eval zinciri
    if (src.find("eval(function(") != std::string::npos) add("eval-sarmalayıcı", "eval(function(", 80);
    // javascriptobfuscator.com
    static std::regex reJSObf(R"(^var _0x[0-9a-f]+\s*=\s*\[)");
    if (std::regex_search(src, reJSObf)) add("javascriptobfuscator.com", "var _0x..=[...]", 80);
    // myobfuscate
    static std::regex reMy(R"(^(?:var|function) _?[0O1lI]{3})");
    if (std::regex_search(src, reMy)) add("myobfuscate", "0O1lI isimleri", 80);
    // Shape Security (8 param 7 stmt VM)
    if (src.find("vmContext") != std::string::npos && src.find("programCounter") != std::string::npos)
        add("Shape Security", "vmContext VM", 75);
    return out;
}

}}} // namespace thanos::up::gmjs
