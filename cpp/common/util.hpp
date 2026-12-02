// util.hpp — AI_TOOLS C++ portunun ortak yardimcilari:
//   num_from_text / views_num / length ayristirma, base64, protobuf varint
//   (arama filtre param'lari + kanal OFFSET zanaati), CSV yazimi, HTML unescape,
//   URL kod cozme/kodlama, dosya yardimcilari.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "json.hpp"

namespace jt {

// ---------- dizgi yardimcilari ----------
inline bool startsWith(const std::string& s, const std::string& p) { return s.rfind(p, 0) == 0; }
inline bool endsWith(const std::string& s, const std::string& p) {
    return s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0;
}
inline bool contains(const std::string& s, const std::string& n) { return s.find(n) != std::string::npos; }
inline std::string toLower(std::string s) {
    for (auto& c : s) if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    return s;
}
inline std::string toUpper(std::string s) {
    for (auto& c : s) if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    return s;
}
inline std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}
inline std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == sep) { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}
inline std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    if (from.empty()) return s;
    size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::string::npos) { s.replace(pos, from.size(), to); pos += to.size(); }
    return s;
}
// Python f"{x:,}" -> "1.234.567" tarzi (tr noktali) — aracin istedigi bicimde
inline std::string groupThousands(long long x, char sep = '.') {
    bool neg = x < 0;
    unsigned long long v = neg ? (unsigned long long)(-x) : (unsigned long long)x;
    std::string raw = std::to_string(v);
    std::string out;
    int cnt = 0;
    for (int i = (int)raw.size() - 1; i >= 0; i--) {
        out += raw[i];
        if (++cnt % 3 == 0 && i > 0) out += sep;
    }
    if (neg) out += '-';
    return std::string(out.rbegin(), out.rend());
}

// ---------- sayi ayristirma (yorum/arama ayni kurallarla) ----------
// Python num_from_text: "1,2 B" -> 1200000000 ; "3,4 bin" -> 3400 ; "19" -> 19
inline bool numFromText(const std::string& t, long long& out) {
    // ([\d.,]+) ve istege bagi sonek K/M/B/Mn/Bn/bin/Mn?... (NBSP toleransli)
    size_t i = 0, n = t.size();
    auto skipSpaces = [&]() {
        while (i < n) {
            if (t[i] == ' ' || t[i] == '\t') { i++; continue; }
            if (i + 1 < n && (unsigned char)t[i] == 0xC2 && (unsigned char)t[i + 1] == 0xA0) { i += 2; continue; }
            break;
        }
    };
    while (i < n && t[i] != '+' && t[i] != '-' && (t[i] < '0' || t[i] > '9')) i++;
    size_t start = i;
    while (i < n && ((t[i] >= '0' && t[i] <= '9') || t[i] == '.' || t[i] == ',')) i++;
    if (i == start) return false;
    std::string num = t.substr(start, i - start);
    std::string sufRaw;
    skipSpaces();
    while (i < n && ((t[i] >= 'A' && t[i] <= 'Z') || (t[i] >= 'a' && t[i] <= 'z') ||
                     t[i] == 'n' /*Mn/Bn ikinci harf*/)) { sufRaw += t[i]; i++; if (sufRaw.size() >= 3) break; }
    std::string suf = toLower(sufRaw);
    bool hasSuf = !suf.empty();
    // parcalara ayir
    std::vector<std::string> parts;
    std::string cur;
    for (char c : num) { if (c == '.' || c == ',') { parts.push_back(cur); cur.clear(); } else cur += c; }
    parts.push_back(cur);
    double val = 0.0;
    bool dbl = false;
    if ((suf == "k" || suf == "m" || suf == "mn" || suf == "b" || suf == "bn" || suf == "bin") &&
        parts.size() > 1 && parts.back().size() == 1) {
        std::string digs;
        for (size_t k = 0; k + 1 < parts.size(); k++) digs += parts[k];
        digs += "." + parts.back();
        val = std::stod(digs);
        dbl = true;
    } else {
        std::string digs;
        for (auto& p : parts) digs += p;
        val = digs.empty() ? 0.0 : std::stod(digs);
    }
    (void)dbl;
    if (suf == "k" || suf == "bin") val *= 1000.0;
    else if (suf == "m" || suf == "mn") val *= 1000000.0;
    else if (suf == "b" || suf == "bn") val *= 1000000000.0;
    else if (!hasSuf) {
        // sadece tamsayi hane dizisi de olabilir
    }
    out = (long long)val;
    return true;
}
inline long long numFromTextD(const std::string& t, long long def = 0) {
    long long v;
    return numFromText(t, v) ? v : def;
}

// Python _views_num (arama): TR/EN baglam farkindalikli goruntulenme ayristirma
inline bool viewsNum(const std::string& text, long long& out) {
    if (text.empty()) return false;
    size_t i = 0, n = text.size();
    while (i < n && (text[i] < '0' || text[i] > '9')) i++;
    if (i >= n) return false;
    size_t start = i;
    while (i < n && ((text[i] >= '0' && text[i] <= '9') || text[i] == '.' || text[i] == ',')) i++;
    std::string num = text.substr(start, i - start);
    std::string sufRaw;
    // bosluk ATLAMA: ASCII ' ' + UTF-8 NBSP (C2 A0) — YouTube TR metinlerinde yaygin
    auto skipSpaces = [&]() {
        while (i < n) {
            if (text[i] == ' ' || text[i] == '\t') { i++; continue; }
            if (i + 1 < n && (unsigned char)text[i] == 0xC2 && (unsigned char)text[i + 1] == 0xA0) { i += 2; continue; }
            break;
        }
    };
    skipSpaces();
    for (int k = 0; i < n && k < 5; k++) {
        char c = text[i];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) { sufRaw += (char)tolower(c); i++; }
        else break;
    }
    std::string suf = toLower(sufRaw);
    std::vector<std::string> parts;
    { std::string cur; for (char c : num) { if (c == '.' || c == ',') { parts.push_back(cur); cur.clear(); } else cur += c; } parts.push_back(cur); }
    std::string digits;
    if (!suf.empty() && parts.size() > 1) {
        size_t lastLen = parts.back().size();
        if (lastLen >= 3 && lastLen <= 6) { for (auto& p : parts) digits += p; }        // binlik ayraç
        else { for (size_t k = 0; k + 1 < parts.size(); k++) digits += parts[k]; digits += "." + parts.back(); }
    } else {
        for (auto& p : parts) digits += p;
    }
    double val;
    try { val = std::stod(digits); } catch (...) { return false; }
    static const char* TRM[] = {"görüntl", "göruntul", "abone", "izlenme", "izliyor", "izleyen", "kişi", "kisi", "video", "sonuç", "sonuc"};
    std::string low = toLower(text);
    bool trCtx = false;
    for (auto m : TRM) if (contains(low, m)) { trCtx = true; break; }
    if (suf == "k" || suf == "bin") val *= 1000;
    else if (suf == "mn" || suf == "milyon") val *= 1000000;
    else if (suf == "mr" || suf == "milyar") val *= 1000000000;
    else if (suf == "m") val *= 1000000;
    else if (suf == "b") val *= trCtx ? 1000 : 1000000000;
    out = (long long)val;
    return true;
}

// "1:23" / "1:02:03" -> saniye (hataliysa -1 = yok)
inline bool lengthS(const std::string& text, long long& out) {
    if (text.empty()) return false;
    std::vector<long long> p;
    std::string cur;
    for (char c : text) {
        if (c == ':') {
            if (cur.empty() || !std::all_of(cur.begin(), cur.end(), [](char ch){ return ch >= '0' && ch <= '9'; })) return false;
            p.push_back(std::stoll(cur)); cur.clear();
        } else cur += c;
    }
    if (cur.empty() || !std::all_of(cur.begin(), cur.end(), [](char ch){ return ch >= '0' && ch <= '9'; })) return false;
    p.push_back(std::stoll(cur));
    if (p.empty()) return false;
    long long s = 0;
    for (long long x : p) s = s * 60 + x;
    out = s;
    return true;
}
inline std::string fmtLen(long long s) {  // kanal araci: "H:MM:SS" / "M:SS"
    long long h = s / 3600, m = (s % 3600) / 60, sec = s % 60;
    char buf[32];
    if (h) std::snprintf(buf, sizeof buf, "%lld:%02lld:%02lld", h, m, sec);
    else std::snprintf(buf, sizeof buf, "%lld:%02lld", m, sec);
    return buf;
}
inline std::string fmtHms(long long sec) {  // data araci
    long long h = sec / 3600, m = (sec % 3600) / 60, s = sec % 60;
    char buf[32];
    if (h) std::snprintf(buf, sizeof buf, "%lld:%02lld:%02lld", h, m, s);
    else std::snprintf(buf, sizeof buf, "%lld:%02lld", m, s);
    return buf;
}

// ---------- base64 ----------
inline std::string b64encode(const std::string& in) {
    static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve((in.size() + 2) / 3 * 4);
    size_t i = 0;
    while (i + 2 < in.size()) {
        unsigned v = (unsigned char)in[i] << 16 | (unsigned char)in[i + 1] << 8 | (unsigned char)in[i + 2];
        out += T[(v >> 18) & 63]; out += T[(v >> 12) & 63]; out += T[(v >> 6) & 63]; out += T[v & 63];
        i += 3;
    }
    if (i + 1 == in.size()) {
        unsigned v = (unsigned char)in[i] << 16;
        out += T[(v >> 18) & 63]; out += T[(v >> 12) & 63]; out += '=';
        out += '=';
    } else if (i + 2 == in.size()) {
        unsigned v = (unsigned char)in[i] << 16 | (unsigned char)in[i + 1] << 8;
        out += T[(v >> 18) & 63]; out += T[(v >> 12) & 63]; out += T[(v >> 6) & 63]; out += '=';
    }
    return out;
}

// ---------- protobuf varint (arama filtre param'lari) ----------
inline std::string varint(unsigned long long n) {
    std::string out;
    while (true) {
        unsigned char b7 = n & 0x7F;
        n >>= 7;
        out += (char)(b7 | (n ? 0x80 : 0));
        if (!n) return out;
    }
}
inline std::string fVarint(unsigned field, unsigned long long val) {
    std::string out(1, (char)((field << 3) | 0));
    return out + varint(val);
}
inline std::string fMsg(unsigned field, const std::string& payload) {
    std::string out(1, (char)((field << 3) | 2));
    return out + varint(payload.size()) + payload;
}

// ---------- URL kod cozme (kanal continuation tokenlari %3D vb.) ----------
inline std::string urlDecode(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '%' && i + 2 < s.size()) {
            auto hexv = [](char c) -> int {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                return -1;
            };
            int h = hexv(s[i + 1]), l = hexv(s[i + 2]);
            if (h >= 0 && l >= 0) { out += (char)(h * 16 + l); i += 2; continue; }
        }
        if (s[i] == '+') { out += ' '; continue; }
        out += s[i];
    }
    return out;
}
inline std::string urlEncode(const std::string& s) {  // urllib.parse.quote (guvenli=-_.~)
    static const char* H = "0123456789ABCDEF";
    std::string out;
    out.reserve(s.size() * 3);
    for (unsigned char c : s) {
        if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            c == '-' || c == '_' || c == '.' || c == '~') out += (char)c;
        else { out += '%'; out += H[c >> 4]; out += H[c & 15]; }
    }
    return out;
}

// ---------- CSV (Python csv kutuphanesi QUOTE_MINIMAL davranisi) ----------
inline std::string csvField(const std::string& s) {
    bool need = s.find(',') != std::string::npos || s.find('"') != std::string::npos ||
                s.find('\n') != std::string::npos || s.find('\r') != std::string::npos;
    if (!need) return s;
    std::string out = "\"";
    for (char c : s) { if (c == '"') out += "\"\""; else out += c; }
    out += '"';
    return out;
}

// ---------- HTML unescape (html.unescape'in yaygin kumesi) ----------
inline std::string htmlUnescape(const std::string& s) {
    if (s.find('&') == std::string::npos) return s;
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] != '&') { out += s[i]; continue; }
        size_t sc = s.find(';', i);
        if (sc == std::string::npos || sc - i > 10 || sc == i + 1) { out += '&'; continue; }
        std::string ent = s.substr(i + 1, sc - i - 1);
        unsigned cp = 0;
        if (!ent.empty() && ent[0] == '#') {
            if (ent.size() > 1 && (ent[1] == 'x' || ent[1] == 'X')) {
                cp = (unsigned)strtoul(ent.c_str() + 2, nullptr, 16);
            } else {
                cp = (unsigned)strtoul(ent.c_str() + 1, nullptr, 10);
            }
            // UTF-8'e cevir
            if (cp < 0x80) out += (char)cp;
            else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 63)); }
            else { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 63)); out += (char)(0x80 | (cp & 63)); }
            i = sc;
            continue;
        }
        std::string rep;
        if (ent == "amp") rep = "&";
        else if (ent == "lt") rep = "<";
        else if (ent == "gt") rep = ">";
        else if (ent == "quot") rep = "\"";
        else if (ent == "apos") rep = "'";
        else if (ent == "nbsp") rep = "\xC2\xA0";
        else if (ent == "#39") rep = "'";
        else { out += '&'; continue; }
        out += rep;
        i = sc;
    }
    return out;
}

// ---------- dosya ----------
inline std::string readFile(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) throw std::runtime_error("dosya acilamadi: " + path);
    std::string out;
    char buf[65536];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) out.append(buf, n);
    fclose(f);
    return out;
}
inline void writeFile(const std::string& path, const std::string& data) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) throw std::runtime_error("dosya yazilamadi: " + path);
    fwrite(data.data(), 1, data.size(), f);
    fclose(f);
}

}  // namespace jt
