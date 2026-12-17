// ============================================================================
// THANOS_PLUS_HARDCORE_FULL_C++ — pjson.hpp
// Bağımlılıksız sıralı-JSON kütüphanesi (parse + yaz).
// Python json.dumps(ensure_ascii=False, indent=N) ve json.loads birebir
// uyumludur — C++ veri hattının (thanos_pipe) ara dosyası hardcore_extract.json
// üretiminde/tüketiminde kullanılır. Anahtar sırası korunur (Python 3.7+ dict).
// ============================================================================
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <memory>
#include <utility>

namespace pj {

class Value;
using Array  = std::vector<Value>;
// Sıralı nesne: ekleme sırası korunur, varolan anahtar güncellenince yerini korur.
using Object = std::vector<std::pair<std::string, Value>>;

enum class Type { Null, Bool, Int, Double, Str, Arr, Obj };

class Value {
public:
    Type t = Type::Null;
    bool b = false;
    long long i = 0;
    double d = 0.0;
    std::string s;
    std::shared_ptr<Array> arr;
    std::shared_ptr<Object> obj;

    Value() = default;
    static Value null() { return Value(); }
    static Value boolean(bool v) { Value x; x.t = Type::Bool; x.b = v; return x; }
    static Value integer(long long v) { Value x; x.t = Type::Int; x.i = v; return x; }
    static Value number(double v) { Value x; x.t = Type::Double; x.d = v; return x; }
    static Value str(std::string v) { Value x; x.t = Type::Str; x.s = std::move(v); return x; }
    static Value array() { Value x; x.t = Type::Arr; x.arr = std::make_shared<Array>(); return x; }
    static Value object() { Value x; x.t = Type::Obj; x.obj = std::make_shared<Object>(); return x; }

    bool isNull() const { return t == Type::Null; }
    bool isStr()  const { return t == Type::Str; }
    bool isObj()  const { return t == Type::Obj; }
    bool isArr()  const { return t == Type::Arr; }
    bool isInt()  const { return t == Type::Int; }

    // nesne erişimi (yoksa null döner)
    const Value& operator[](const std::string& key) const {
        static const Value nil;
        if (t == Type::Obj && obj) {
            for (auto& kv : *obj) if (kv.first == key) return kv.second;
        }
        return nil;
    }
    bool has(const std::string& key) const {
        if (t != Type::Obj || !obj) return false;
        for (auto& kv : *obj) if (kv.first == key) return true;
        return false;
    }
    // Python dict[k]=v semantiği: varsa yerinde güncelle, yoksa sona ekle
    void set(const std::string& key, Value v) {
        if (t != Type::Obj) { t = Type::Obj; obj = std::make_shared<Object>(); }
        for (auto& kv : *obj) if (kv.first == key) { kv.second = std::move(v); return; }
        obj->emplace_back(key, std::move(v));
    }
    void push(Value v) {
        if (t != Type::Arr) { t = Type::Arr; arr = std::make_shared<Array>(); }
        arr->push_back(std::move(v));
    }

    // metin olarak (Python str() benzeri)
    std::string asString() const {
        switch (t) {
            case Type::Str: return s;
            case Type::Int: { char b[32]; snprintf(b, sizeof b, "%lld", i); return b; }
            case Type::Bool: return b ? "True" : "False";
            default: return "";
        }
    }
    long long asInt() const {
        if (t == Type::Int) return i;
        if (t == Type::Double) return (long long)d;
        if (t == Type::Bool) return b ? 1 : 0;
        if (t == Type::Str) return strtoll(s.c_str(), nullptr, 10);
        return 0;
    }
};

// ---------------------------------------------------------------------------
// Yazıcı — Python json.dumps(v, ensure_ascii=False, indent=N) birebir.
// indent < 0  → tek satır (separators (',', ':'))
// indent >= 0 → satır-başı modu (indent=0: yalnız \n, boşluk yok)
// ---------------------------------------------------------------------------
inline void escapeTo(std::string& o, const std::string& s) {
    o += '"';
    for (unsigned char c : s) {
        switch (c) {
            case '"':  o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\b': o += "\\b";  break;
            case '\f': o += "\\f";  break;
            case '\n': o += "\\n";  break;
            case '\r': o += "\\r";  break;
            case '\t': o += "\\t";  break;
            default:
                if (c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); o += b; }
                else o += (char)c;   // ensure_ascii=False: ham UTF-8
        }
    }
    o += '"';
}

inline std::string fmtDouble(double v) {
    // Python repr(float) en kısa gösterim; veri hattımızda float çıktısı yok,
    // tamsayı değerler tamsayı olarak yazılır.
    if (v == (long long)v) { char b[32]; snprintf(b, sizeof b, "%lld", (long long)v); return b; }
    char b[64]; snprintf(b, sizeof b, "%.17g", v);
    return b;
}

inline void dumpTo(const Value& v, std::string& o, int indent, int depth) {
    auto nl = [&](int d) {
        if (indent >= 0) { o += '\n'; o.append((size_t)(d * indent), ' '); }
    };
    switch (v.t) {
        case Type::Null: o += "null"; break;
        case Type::Bool: o += v.b ? "true" : "false"; break;
        case Type::Int:  { char b[32]; snprintf(b, sizeof b, "%lld", v.i); o += b; } break;
        case Type::Double: o += fmtDouble(v.d); break;
        case Type::Str:  escapeTo(o, v.s); break;
        case Type::Arr: {
            if (!v.arr || v.arr->empty()) { o += "[]"; break; }
            o += '[';
            bool first = true;
            for (const auto& e : *v.arr) {
                if (!first) o += ',';
                first = false;
                nl(depth + 1);
                dumpTo(e, o, indent, depth + 1);
            }
            nl(depth);
            o += ']';
            break;
        }
        case Type::Obj: {
            if (!v.obj || v.obj->empty()) { o += "{}"; break; }
            o += '{';
            bool first = true;
            for (const auto& kv : *v.obj) {
                if (!first) o += ',';
                first = false;
                nl(depth + 1);
                escapeTo(o, kv.first);
                o += indent >= 0 ? ": " : ":";
                dumpTo(kv.second, o, indent, depth + 1);
            }
            nl(depth);
            o += '}';
            break;
        }
    }
}

inline std::string dumps(const Value& v, int indent = -1) {
    std::string o;
    dumpTo(v, o, indent, 0);
    return o;
}

// ---------------------------------------------------------------------------
// Ayrıştırıcı — genel JSON (thanos_pipe kendi çıktısını ve harici JSON okur)
// ---------------------------------------------------------------------------
struct Parser {
    const char* p = nullptr;
    const char* end = nullptr;
    bool ok = true;
    std::string err;

    bool fail(const char* why) { ok = false; err = why; return false; }
    void ws() { while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) ++p; }
    bool lit(const char* s) {
        size_t n = strlen(s);
        if ((size_t)(end - p) < n || memcmp(p, s, n) != 0) return false;
        p += n; return true;
    }

    void appendUtf8(std::string& o, unsigned cp) {
        if (cp < 0x80) o += (char)cp;
        else if (cp < 0x800) { o += (char)(0xC0 | (cp >> 6)); o += (char)(0x80 | (cp & 0x3F)); }
        else if (cp < 0x10000) { o += (char)(0xE0 | (cp >> 12)); o += (char)(0x80 | ((cp >> 6) & 0x3F)); o += (char)(0x80 | (cp & 0x3F)); }
        else { o += (char)(0xF0 | (cp >> 18)); o += (char)(0x80 | ((cp >> 12) & 0x3F)); o += (char)(0x80 | ((cp >> 6) & 0x3F)); o += (char)(0x80 | (cp & 0x3F)); }
    }

    bool parseString(std::string& out) {
        if (p >= end || *p != '"') return fail("string beklenidi");
        ++p;
        out.clear();
        while (p < end) {
            unsigned char c = (unsigned char)*p;
            if (c == '"') { ++p; return true; }
            if (c == '\\') {
                ++p;
                if (p >= end) return fail("kacis yarim");
                char e = *p++;
                switch (e) {
                    case '"': out += '"'; break;
                    case '\\': out += '\\'; break;
                    case '/': out += '/'; break;
                    case 'b': out += '\b'; break;
                    case 'f': out += '\f'; break;
                    case 'n': out += '\n'; break;
                    case 'r': out += '\r'; break;
                    case 't': out += '\t'; break;
                    case 'u': {
                        if (end - p < 4) return fail("\\uXXXX yarim");
                        unsigned cp = 0;
                        for (int k = 0; k < 4; ++k) {
                            char h = *p++; cp <<= 4;
                            if (h >= '0' && h <= '9') cp |= (unsigned)(h - '0');
                            else if (h >= 'a' && h <= 'f') cp |= (unsigned)(h - 'a' + 10);
                            else if (h >= 'A' && h <= 'F') cp |= (unsigned)(h - 'A' + 10);
                            else return fail("hex beklenidi");
                        }
                        appendUtf8(out, cp);   // vekil ciftler veri hattinda yok
                        break;
                    }
                    default: return fail("bilinmeyen kacis");
                }
            } else {
                out += (char)c; ++p;
            }
        }
        return fail("kapanis \" yok");
    }

    Value parseValue() {
        ws();
        if (p >= end) { fail("bos"); return Value(); }
        if (*p == '{') {
            ++p;
            Value o = Value::object();
            ws();
            if (p < end && *p == '}') { ++p; return o; }
            while (true) {
                ws();
                std::string key;
                if (!parseString(key)) return Value();
                ws();
                if (p >= end || *p != ':') { fail(": yok"); return Value(); }
                ++p;
                Value v = parseValue();
                if (!ok) return Value();
                o.obj->emplace_back(std::move(key), std::move(v));
                ws();
                if (p < end && *p == ',') { ++p; continue; }
                if (p < end && *p == '}') { ++p; return o; }
                fail(", ya da } yok"); return Value();
            }
        }
        if (*p == '[') {
            ++p;
            Value a = Value::array();
            ws();
            if (p < end && *p == ']') { ++p; return a; }
            while (true) {
                Value v = parseValue();
                if (!ok) return Value();
                a.arr->push_back(std::move(v));
                ws();
                if (p < end && *p == ',') { ++p; continue; }
                if (p < end && *p == ']') { ++p; return a; }
                fail(", ya da ] yok"); return Value();
            }
        }
        if (*p == '"') { std::string s; if (!parseString(s)) return Value(); return Value::str(std::move(s)); }
        if (lit("true"))  return Value::boolean(true);
        if (lit("false")) return Value::boolean(false);
        if (lit("null"))  return Value();
        // sayi
        const char* st = p;
        if (p < end && (*p == '-' || *p == '+')) ++p;
        bool isFloat = false;
        while (p < end && ((*p >= '0' && *p <= '9') || *p == '.' || *p == 'e' || *p == 'E' || *p == '+' || *p == '-')) {
            if (*p == '.' || *p == 'e' || *p == 'E') isFloat = true;
            ++p;
        }
        if (p == st) { fail("deger beklenidi"); return Value(); }
        std::string num(st, p);
        if (isFloat) return Value::number(strtod(num.c_str(), nullptr));
        return Value::integer(strtoll(num.c_str(), nullptr, 10));
    }
};

inline bool loads(const std::string& text, Value& out, std::string* errOut = nullptr) {
    Parser ps;
    ps.p = text.c_str();
    ps.end = text.c_str() + text.size();
    out = ps.parseValue();
    if (!ps.ok && errOut) *errOut = ps.err;
    return ps.ok;
}

} // namespace pj
