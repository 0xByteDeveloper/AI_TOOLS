// json.hpp — AI_TOOLS C++ portu icin hizli, sirali (insertion-order) JSON kutuphanesi.
// Python json.loads / json.dumps(ensure_ascii=False) davranisi birebir hedeflenir:
//   - Nesne anahtar sirasi korunur (Python dict insertion order)
//   - Tam sayi <int>, ondalikli <double> olarak ayristirilir
//   - Serilestirmede kontrol karakterleri \uXXXX, ", \ kacisi; UTF-8 ham kalir
// Sifir bagimlilik, tek baslik.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace jt {

class Json;
using JsonPtr = std::unique_ptr<Json>;

class Json {
public:
    enum class T { Null, Bool, Int, Dbl, Str, Arr, Obj };
    T t = T::Null;
    bool b = false;
    long long i = 0;
    double d = 0.0;
    std::string s;
    std::vector<JsonPtr> arr;
    std::vector<std::pair<std::string, JsonPtr>> obj;  // insertion-order

    Json() = default;

    // --- tip sorgulari ---
    bool isNull() const { return t == T::Null; }
    bool isBool() const { return t == T::Bool; }
    bool isInt() const { return t == T::Int; }
    bool isDbl() const { return t == T::Dbl; }
    bool isNum() const { return t == T::Int || t == T::Dbl; }
    bool isStr() const { return t == T::Str; }
    bool isArr() const { return t == T::Arr; }
    bool isObj() const { return t == T::Obj; }

    // --- erisim (Python .get(k) zincirlerinin karsiligi: nullptr guvenli) ---
    const Json* get(const std::string& key) const {
        if (t != T::Obj) return nullptr;
        for (auto& kv : obj) if (kv.first == key) return kv.second.get();
        return nullptr;
    }
    Json* get(const std::string& key) {
        if (t != T::Obj) return nullptr;
        for (auto& kv : obj) if (kv.first == key) return kv.second.get();
        return nullptr;
    }
    const Json* at(size_t idx) const {
        if (t != T::Arr || idx >= arr.size()) return nullptr;
        return arr[idx].get();
    }
    const Json* operator[](size_t idx) const { return at(idx); }
    size_t size() const {
        if (t == T::Arr) return arr.size();
        if (t == T::Obj) return obj.size();
        if (t == T::Str) return s.size();
        return 0;
    }
    bool truthy() const {  // Python bool() semantigi
        switch (t) {
            case T::Null: return false;
            case T::Bool: return b;
            case T::Int: return i != 0;
            case T::Dbl: return d != 0.0;
            case T::Str: return !s.empty();
            case T::Arr: case T::Obj: return true;
        }
        return false;
    }

    // --- deger cevirimleri (kayip toleransli) ---
    std::string asStr() const { return t == T::Str ? s : std::string(); }
    std::string asStrDef(const std::string& def) const { return t == T::Str ? s : def; }
    long long asInt() const {
        if (t == T::Int) return i;
        if (t == T::Dbl) return (long long)d;
        if (t == T::Bool) return b ? 1 : 0;
        if (t == T::Str) { try { return std::stoll(s); } catch (...) { return 0; } }
        return 0;
    }
    double asDbl() const {
        if (t == T::Dbl) return d;
        if (t == T::Int) return (double)i;
        if (t == T::Str) { try { return std::stod(s); } catch (...) { return 0.0; } }
        return 0.0;
    }
    bool asBool() const {
        if (t == T::Bool) return b;
        if (t == T::Int) return i != 0;
        return truthy();
    }

    // --- kurucu yardimcilari (agac insasi) ---
    void set(const std::string& key, JsonPtr v) {
        if (t == T::Null) t = T::Obj;
        for (auto& kv : obj) if (kv.first == key) { kv.second = std::move(v); return; }
        obj.emplace_back(key, std::move(v));
    }
    void set(const std::string& key, const std::string& v) { set(key, mkStr(v)); }
    void set(const std::string& key, const char* v) { set(key, mkStr(v ? v : "")); }
    void set(const std::string& key, long long v) { set(key, mkInt(v)); }
    void set(const std::string& key, double v) { set(key, mkDbl(v)); }
    void set(const std::string& key, bool v) { set(key, mkBool(v)); }
    void push(JsonPtr v) {
        if (t == T::Null) t = T::Arr;
        arr.push_back(std::move(v));
    }

    static JsonPtr mkNull() { return std::make_unique<Json>(); }
    static JsonPtr mkBool(bool v) { auto j = std::make_unique<Json>(); j->t = T::Bool; j->b = v; return j; }
    static JsonPtr mkInt(long long v) { auto j = std::make_unique<Json>(); j->t = T::Int; j->i = v; return j; }
    static JsonPtr mkDbl(double v) { auto j = std::make_unique<Json>(); j->t = T::Dbl; j->d = v; return j; }
    static JsonPtr mkStr(const std::string& v) { auto j = std::make_unique<Json>(); j->t = T::Str; j->s = v; return j; }
    static JsonPtr mkObj() { auto j = std::make_unique<Json>(); j->t = T::Obj; return j; }
    static JsonPtr mkArr() { auto j = std::make_unique<Json>(); j->t = T::Arr; return j; }

    // === PARSE ===
    static JsonPtr parse(const std::string& text) {
        size_t pos = 0;
        JsonPtr out = parseValue(text, pos);
        skipWs(text, pos);
        if (pos != text.size()) throw std::runtime_error("JSON: fazladan veri (poz " + std::to_string(pos) + ")");
        return out;
    }

    // === DUMP ===
    static void dump(const Json& j, std::string& out) { dumpVal(j, out); }
    std::string dumps() const { std::string out; dumpVal(*this, out); return out; }
    // Python json.dumps(indent=N) esdegeri: seviye basina N bosluk, ",\n" ayirici
    static std::string dumpsPretty(const Json& j, int indent) {
        std::string out;
        dumpPrettyVal(j, indent, 0, out);
        return out;
    }

    // Derin tarama: verilen anahtara sahip TUM degerleri toplar (Python _walk).
    jt::JsonPtr clone() const {
        auto j = std::make_unique<Json>();
        j->t = t; j->b = b; j->i = i; j->d = d; j->s = s;
        for (auto& v : arr) j->arr.push_back(v ? v->clone() : nullptr);
        for (auto& kv : obj) j->obj.emplace_back(kv.first, kv.second ? kv.second->clone() : nullptr);
        return j;
    }
    void walk(const std::string& key, std::vector<const Json*>& out) const {
        if (t == T::Obj) {
            for (auto& kv : obj) {
                if (kv.first == key) out.push_back(kv.second.get());
                kv.second->walk(key, out);
            }
        } else if (t == T::Arr) {
            for (auto& v : arr) v->walk(key, out);
        }
    }
    void walkMutable(const std::string& key, std::vector<Json*>& out) {
        if (t == T::Obj) {
            for (auto& kv : obj) {
                if (kv.first == key) out.push_back(kv.second.get());
                kv.second->walkMutable(key, out);
            }
        } else if (t == T::Arr) {
            for (auto& v : arr) v->walkMutable(key, out);
        }
    }

private:
    static void dumpVal(const Json& j, std::string& out) {
        switch (j.t) {
            case T::Null: out += "null"; break;
            case T::Bool: out += j.b ? "true" : "false"; break;
            case T::Int: out += std::to_string(j.i); break;
            case T::Dbl: out += fmtDbl(j.d); break;
            case T::Str: dumpStr(j.s, out); break;
            case T::Arr: {
                out += '[';
                bool first = true;
                for (auto& v : j.arr) { if (!first) out += ", "; first = false; dumpVal(*v, out); }
                out += ']';
                break;
            }
            case T::Obj: {
                out += '{';
                bool first = true;
                for (auto& kv : j.obj) {
                    if (!first) out += ", ";
                    first = false;
                    dumpStr(kv.first, out);
                    out += ": ";   // Python json.dumps varsayilan ayiricisi
                    dumpVal(*kv.second, out);
                }
                out += '}';
                break;
            }
        }
    }
    static void dumpPrettyVal(const Json& j, int indent, int level, std::string& out) {
        std::string pad, padIn;
        for (int k = 0; k < level * indent; k++) pad += ' ';
        for (int k = 0; k < (level + 1) * indent; k++) padIn += ' ';
        switch (j.t) {
            case T::Arr: {
                if (j.arr.empty()) { out += "[]"; return; }
                out += "[\n";
                bool first = true;
                for (auto& v : j.arr) {
                    if (!first) out += ",\n";
                    first = false;
                    out += padIn;
                    dumpPrettyVal(*v, indent, level + 1, out);
                }
                out += '\n' + pad + ']';
                return;
            }
            case T::Obj: {
                if (j.obj.empty()) { out += "{}"; return; }
                out += "{\n";
                bool first = true;
                for (auto& kv : j.obj) {
                    if (!first) out += ",\n";
                    first = false;
                    out += padIn;
                    dumpStr(kv.first, out);
                    out += ": ";
                    dumpPrettyVal(*kv.second, indent, level + 1, out);
                }
                out += '\n' + pad + '}';
                return;
            }
            default: dumpVal(j, out);
        }
    }

public:
    static void skipWs(const std::string& s, size_t& pos) {
        while (pos < s.size()) {
            char c = s[pos];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') pos++;
            else break;
        }
    }
    static JsonPtr parseValue(const std::string& s, size_t& pos) {
        skipWs(s, pos);
        if (pos >= s.size()) throw std::runtime_error("JSON: beklenmedik son");
        char c = s[pos];
        if (c == '{') return parseObj(s, pos);
        if (c == '[') return parseArr(s, pos);
        if (c == '"') { auto j = std::make_unique<Json>(); j->t = T::Str; j->s = parseStr(s, pos); return j; }
        if (c == 't') { expect(s, pos, "true");  return mkBool(true); }
        if (c == 'f') { expect(s, pos, "false"); return mkBool(false); }
        if (c == 'n') { expect(s, pos, "null");  return mkNull(); }
        return parseNum(s, pos);
    }
    static void expect(const std::string& s, size_t& pos, const char* lit) {
        size_t n = std::strlen(lit);
        if (s.compare(pos, n, lit) != 0) throw std::runtime_error(std::string("JSON: beklenmeyen token (poz ") + std::to_string(pos) + ")");
        pos += n;
    }
    static JsonPtr parseObj(const std::string& s, size_t& pos) {
        auto j = mkObj();
        pos++;  // '{'
        skipWs(s, pos);
        if (pos < s.size() && s[pos] == '}') { pos++; return j; }
        while (true) {
            skipWs(s, pos);
            if (pos >= s.size() || s[pos] != '"') throw std::runtime_error("JSON: nesne anahtari bekleniyordu");
            std::string key = parseStr(s, pos);
            skipWs(s, pos);
            if (pos >= s.size() || s[pos] != ':') throw std::runtime_error("JSON: ':' bekleniyordu");
            pos++;
            j->obj.emplace_back(std::move(key), parseValue(s, pos));
            skipWs(s, pos);
            if (pos >= s.size()) throw std::runtime_error("JSON: '}' bekleniyordu");
            if (s[pos] == ',') { pos++; continue; }
            if (s[pos] == '}') { pos++; return j; }
            throw std::runtime_error("JSON: ',' veya '}' bekleniyordu");
        }
    }
    static JsonPtr parseArr(const std::string& s, size_t& pos) {
        auto j = mkArr();
        pos++;  // '['
        skipWs(s, pos);
        if (pos < s.size() && s[pos] == ']') { pos++; return j; }
        while (true) {
            j->push(parseValue(s, pos));
            skipWs(s, pos);
            if (pos >= s.size()) throw std::runtime_error("JSON: ']' bekleniyordu");
            if (s[pos] == ',') { pos++; continue; }
            if (s[pos] == ']') { pos++; return j; }
            throw std::runtime_error("JSON: ',' veya ']' bekleniyordu");
        }
    }
    static std::string parseStr(const std::string& s, size_t& pos) {
        pos++;  // '"'
        std::string out;
        out.reserve(16);
        while (true) {
            if (pos >= s.size()) throw std::runtime_error("JSON: sonlanmamis string");
            unsigned char c = (unsigned char)s[pos];
            if (c == '"') { pos++; return out; }
            if (c == '\\') {
                pos++;
                if (pos >= s.size()) throw std::runtime_error("JSON: sonlanmamis kacis");
                char e = s[pos++];
                switch (e) {
                    case '"':  out += '"';  break;
                    case '\\': out += '\\'; break;
                    case '/':  out += '/';  break;
                    case 'b':  out += '\b'; break;
                    case 'f':  out += '\f'; break;
                    case 'n':  out += '\n'; break;
                    case 'r':  out += '\r'; break;
                    case 't':  out += '\t'; break;
                    case 'u': {
                        unsigned cp = parseHex4(s, pos);
                        if (cp >= 0xD800 && cp <= 0xDBFF && pos + 1 < s.size()
                            && s[pos] == '\\' && s[pos + 1] == 'u') {
                            size_t save = pos;
                            pos += 2;
                            unsigned lo = parseHex4(s, pos);
                            if (lo >= 0xDC00 && lo <= 0xDFFF) {
                                cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                            } else { pos = save; }
                        }
                        appendUtf8(out, cp);
                        break;
                    }
                    default: throw std::runtime_error("JSON: gecersiz kacis");
                }
            } else {
                out += (char)c;
                pos++;
            }
        }
    }
    static unsigned parseHex4(const std::string& s, size_t& pos) {
        unsigned v = 0;
        for (int k = 0; k < 4; k++) {
            if (pos >= s.size()) throw std::runtime_error("JSON: kisa \\u kacisi");
            char c = s[pos++];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= (unsigned)(c - '0');
            else if (c >= 'a' && c <= 'f') v |= (unsigned)(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') v |= (unsigned)(c - 'A' + 10);
            else throw std::runtime_error("JSON: gecersiz hex");
        }
        return v;
    }
    static void appendUtf8(std::string& out, unsigned cp) {
        if (cp < 0x80) out += (char)cp;
        else if (cp < 0x800) {
            out += (char)(0xC0 | (cp >> 6));
            out += (char)(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            out += (char)(0xE0 | (cp >> 12));
            out += (char)(0x80 | ((cp >> 6) & 0x3F));
            out += (char)(0x80 | (cp & 0x3F));
        } else {
            out += (char)(0xF0 | (cp >> 18));
            out += (char)(0x80 | ((cp >> 12) & 0x3F));
            out += (char)(0x80 | ((cp >> 6) & 0x3F));
            out += (char)(0x80 | (cp & 0x3F));
        }
    }
    static JsonPtr parseNum(const std::string& s, size_t& pos) {
        size_t start = pos;
        if (pos < s.size() && (s[pos] == '-' || s[pos] == '+')) pos++;
        bool isDbl = false;
        while (pos < s.size()) {
            char c = s[pos];
            if (c >= '0' && c <= '9') pos++;
            else if (c == '.' || c == 'e' || c == 'E' || c == '+' || c == '-') { isDbl = isDbl || c == '.' || c == 'e' || c == 'E'; pos++; }
            else break;
        }
        if (pos == start) throw std::runtime_error("JSON: sayi bekleniyordu");
        std::string tok = s.substr(start, pos - start);
        if (!isDbl) {
            try { return mkInt(std::stoll(tok)); } catch (...) {}
        }
        try { return mkDbl(std::stod(tok)); } catch (...) {}
        throw std::runtime_error("JSON: sayi cozulemedi: " + tok);
    }
    static void dumpStr(const std::string& s, std::string& out) {
        out += '"';
        for (unsigned char c : s) {
            switch (c) {
                case '"':  out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n";  break;
                case '\r': out += "\\r";  break;
                case '\t': out += "\\t";  break;
                case '\b': out += "\\b";  break;
                case '\f': out += "\\f";  break;
                default:
                    if (c < 0x20) {
                        char buf[8];
                        std::snprintf(buf, sizeof buf, "\\u%04x", c);
                        out += buf;
                    } else {
                        out += (char)c;  // UTF-8 ham (ensure_ascii=False)
                    }
            }
        }
        out += '"';
    }
    // Python repr benzeri en kisa gidis-donus ondalik yazimi
    static std::string fmtDbl(double v) {
        if (std::isnan(v) || std::isinf(v)) return "null";
        if (v == (double)(long long)v && std::fabs(v) < 1e15) {
            // Python 2.0 -> "2.0" yazdigindan tamsayi degerli dbl'lerde .0 ekle
            return std::to_string((long long)v) + ".0";
        }
        char buf[64];
        for (int prec = 1; prec <= 17; prec++) {
            std::snprintf(buf, sizeof buf, "%.*g", prec, v);
            if (std::strtod(buf, nullptr) == v) return buf;
        }
        std::snprintf(buf, sizeof buf, "%.17g", v);
        return buf;
    }
};

// Zincirli guvenli erisim (Python d.get("a",{}).get("b") karsiligi).
// Jp(j, "a", "b", "c") — eksik yolda nullptr doner, asla patlamaz.
inline const Json* Jp(const Json* j, const char* k1) { return j ? j->get(std::string(k1)) : nullptr; }
inline const Json* Jp(const Json* j, const char* k1, const char* k2) { return Jp(Jp(j, k1), k2); }
inline const Json* Jp(const Json* j, const char* k1, const char* k2, const char* k3) { return Jp(Jp(j, k1, k2), k3); }
inline const Json* Jp(const Json* j, const char* k1, const char* k2, const char* k3, const char* k4) { return Jp(Jp(j, k1, k2, k3), k4); }
inline const Json* Jp(const Json* j, const char* k1, const char* k2, const char* k3, const char* k4, const char* k5) { return Jp(Jp(j, k1, k2, k3, k4), k5); }
inline const Json* Jp(const Json* j, const char* k1, const char* k2, const char* k3, const char* k4, const char* k5, const char* k6) { return Jp(Jp(j, k1, k2, k3, k4, k5), k6); }
inline const Json* JpAt(const Json* j, size_t idx) { return j ? j->at(idx) : nullptr; }

// Kolay metin okuma: str ise kendisi, degilse "" (Python str() katilimi gerekmedikce)
inline std::string S(const Json* j, const std::string& def = "") {
    return j && j->isStr() ? j->s : def;
}
// "runs" birlestirici: {"runs":[{"text":"a"},...]} -> "ab"
inline std::string runsText(const Json* node) {
    if (!node) return "";
    if (const Json* runs = node->get("runs")) {
        if (runs->isArr()) {
            std::string out;
            for (auto& r : runs->arr) if (r) out += r->isStr() ? r->s : (r->get("text") ? r->get("text")->asStr() : "");
            return out;
        }
    }
    for (const char* k : {"simpleText", "content", "text"}) {
        if (const Json* v = node->get(k)) if (v->isStr()) return v->s;
    }
    return "";
}

}  // namespace jt
