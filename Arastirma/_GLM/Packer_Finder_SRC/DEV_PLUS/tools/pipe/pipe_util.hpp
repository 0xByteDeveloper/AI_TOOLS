// ============================================================================
// THANOS_PLUS_HARDCORE_FULL_C++ — pipe_util.hpp
// Veri hattı (thanos_pipe) ortak yardımcıları:
//   * dosya okuma/yazma, dizin tarama (os.walk/glob karşılığı)
//   * UTF-8 esnek çözümleme (Python errors='replace' davranışı)
//   * Python str yardımcıları (strip/split/upper/re.sub karşılığı)
//   * MT19937 — Python random.seed(42)+randrange(256) BİREBİR (test varlıkları
//     için bayt-özdeş üretim; CPython init_by_array + getrandbits)
//   * std::regex sarmalayıcıları (re.search/match/fullmatch/findall/sub)
// ============================================================================
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <string>
#include <vector>
#include <algorithm>
#include <regex>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>

namespace pu {

// ---------------------------------------------------------------------------
// Dosya / dizin
// ---------------------------------------------------------------------------
inline bool readFileBytes(const std::string& path, std::string& out) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return false; }
    out.resize((size_t)n);
    size_t rd = n ? fread(&out[0], 1, (size_t)n, f) : 0;
    fclose(f);
    return rd == (size_t)n;
}

inline bool readFileBytesRaw(const std::string& path, std::vector<uint8_t>& out) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return false; }
    out.resize((size_t)n);
    size_t rd = n ? fread(out.data(), 1, (size_t)n, f) : 0;
    fclose(f);
    return rd == (size_t)n;
}

inline bool writeFileStr(const std::string& path, const std::string& data, bool append = false) {
    FILE* f = fopen(path.c_str(), append ? "ab" : "wb");
    if (!f) return false;
    size_t wr = data.empty() ? 0 : fwrite(data.data(), 1, data.size(), f);
    fclose(f);
    return wr == data.size();
}

inline bool pathExists(const std::string& p) { struct stat st; return stat(p.c_str(), &st) == 0; }
inline bool isDir(const std::string& p) { struct stat st; return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode); }

inline std::string pathJoin(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (a.back() == '/') return a + b;
    return a + "/" + b;
}

inline std::string baseName(const std::string& p) {
    size_t s = p.find_last_of("/\\");
    return s == std::string::npos ? p : p.substr(s + 1);
}

inline std::string dirName(const std::string& p) {
    size_t s = p.find_last_of("/\\");
    return s == std::string::npos ? std::string() : p.substr(0, s);
}

inline int mkDirPortable(const char* p) {
#ifdef _WIN32
    return mkdir(p);          // MinGW: tek argüman
#else
    return mkdir(p, 0755);
#endif
}

inline void makeDirs(const std::string& path) {
    std::string cur;
    size_t i = 0;
    while (i < path.size()) {
        size_t j = path.find('/', i);
        if (j == std::string::npos) j = path.size();
        cur = path.substr(0, j);
        if (!cur.empty()) mkDirPortable(cur.c_str());
        i = j + 1;
    }
}

// Bir dizindeki girdileri listeler (os.listdir karşılığı; sıralı DEĞİL).
inline bool listDir(const std::string& dir, std::vector<std::string>& out) {
    DIR* d = opendir(dir.c_str());
    if (!d) return false;
    struct dirent* e;
    while ((e = readdir(d)) != nullptr) {
        std::string n = e->d_name;
        if (n == "." || n == "..") continue;
        out.push_back(n);
    }
    closedir(d);
    return true;
}

// os.walk karşılığı: tüm dosya yolları (relatif: root/... ), skipGit ise .git atlanır.
inline void walkFiles(const std::string& root, std::vector<std::string>& out, bool skipGit = true) {
    std::vector<std::string> entries;
    if (!listDir(root, entries)) return;
    for (auto& e : entries) {
        std::string full = pathJoin(root, e);
        if (isDir(full)) {
            if (skipGit && e == ".git") continue;
            walkFiles(full, out, skipGit);
        } else {
            out.push_back(full);
        }
    }
}

// glob(dir + "/*.sg") karşılığı — SONRA SIRALI (Python sorted(glob.glob(...)))
inline std::vector<std::string> globSorted(const std::string& dir, const std::string& suffix) {
    std::vector<std::string> out, names;
    if (listDir(dir, names)) {
        for (auto& n : names) {
            if (n.size() >= suffix.size() && n.compare(n.size() - suffix.size(), suffix.size(), suffix) == 0)
                out.push_back(pathJoin(dir, n));
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

// ---------------------------------------------------------------------------
// UTF-8 esnek çözümleme — Python open(..., encoding='utf-8', errors='replace')
// CPython "maximal subpart" kuralı (birebir doğrulandı):
//   * geçersiz baş-bayt (80-BF / C0-C1 / F5-FF) → 1 FFFD, 1 bayt ilerle
//   * eksik/kuraldışı devam baytı → kabul edilen kısmi-önek için 1 FFFD;
//     reddedilen bayt yeniden baş-bayt gibi işlenir
//   * E0/ED/F0/F4 ilk devam bayt kısıtları (overlong/surrogate/>10FFFF önlemi)
//     ÖR: CD E2 B9 D2 BF → FFFD FFFD ӿ (D2 BF geçerli 2-bayt olarak kurtulur)
// ---------------------------------------------------------------------------
inline std::string utf8Replace(const std::string& in) {
    std::string out;
    out.reserve(in.size());
    size_t i = 0;
    while (i < in.size()) {
        unsigned char c = (unsigned char)in[i];
        if (c < 0x80) { out += (char)c; ++i; continue; }
        int need = 0;
        unsigned char lo = 0x80, hi = 0xBF;   // ilk devam baytı aralığı
        if (c >= 0xC2 && c <= 0xDF) { need = 1; }
        else if (c == 0xE0) { need = 2; lo = 0xA0; }
        else if (c >= 0xE1 && c <= 0xEC) { need = 2; }
        else if (c == 0xED) { need = 2; hi = 0x9F; }
        else if (c >= 0xEE && c <= 0xEF) { need = 2; }
        else if (c == 0xF0) { need = 3; lo = 0x90; }
        else if (c >= 0xF1 && c <= 0xF3) { need = 3; }
        else if (c == 0xF4) { need = 3; hi = 0x8F; }
        if (need == 0) { out += "\xEF\xBF\xBD"; ++i; continue; }
        size_t k = 0;
        while (k < (size_t)need) {
            size_t pos = i + 1 + k;
            if (pos >= in.size()) break;
            unsigned char cc = (unsigned char)in[pos];
            unsigned char clo = (k == 0) ? lo : 0x80;
            unsigned char chi = (k == 0) ? hi : 0xBF;
            if (cc < clo || cc > chi) break;
            ++k;
        }
        if (k == (size_t)need) {
            out.append(in, i, need + 1);   // geçerli dizi — aynen aktar
            i += need + 1;
        } else {
            out += "\xEF\xBF\xBD";         // kısmi önek → 1 FFFD
            i += 1 + k;                    // kabul edilen kısmi önek atlanır
        }
    }
    return out;
}

// Python io evrensel-satır-sonu çevirisi (text modu, newline=None):
// \r\n → \n, tek \r → \n
inline std::string translateNewlines(const std::string& in) {
    if (in.find('\r') == std::string::npos) return in;
    std::string out;
    out.reserve(in.size());
    for (size_t i = 0; i < in.size(); ++i) {
        char c = in[i];
        if (c == '\r') {
            if (i + 1 < in.size() && in[i + 1] == '\n') continue;   // \r\n → \n (\r atla)
            out += '\n';                                             // tek \r → \n
        } else out += c;
    }
    return out;
}

inline bool readText(const std::string& path, std::string& out) {
    if (!readFileBytes(path, out)) return false;
    out = utf8Replace(translateNewlines(out));
    return true;
}

// Python open(..., encoding='utf-8', errors='ignore') — geçersiz baytlar ATILIR
// (aynı maximal-subpart sınırları; kısmi önek tamamen düşürülür)
inline std::string utf8Ignore(const std::string& in) {
    std::string out;
    out.reserve(in.size());
    size_t i = 0;
    while (i < in.size()) {
        unsigned char c = (unsigned char)in[i];
        if (c < 0x80) { out += (char)c; ++i; continue; }
        int need = 0;
        unsigned char lo = 0x80, hi = 0xBF;
        if (c >= 0xC2 && c <= 0xDF) { need = 1; }
        else if (c == 0xE0) { need = 2; lo = 0xA0; }
        else if (c >= 0xE1 && c <= 0xEC) { need = 2; }
        else if (c == 0xED) { need = 2; hi = 0x9F; }
        else if (c >= 0xEE && c <= 0xEF) { need = 2; }
        else if (c == 0xF0) { need = 3; lo = 0x90; }
        else if (c >= 0xF1 && c <= 0xF3) { need = 3; }
        else if (c == 0xF4) { need = 3; hi = 0x8F; }
        if (need == 0) { ++i; continue; }   // geçersiz baş-bayt: atla
        size_t k = 0;
        while (k < (size_t)need) {
            size_t pos = i + 1 + k;
            if (pos >= in.size()) break;
            unsigned char cc = (unsigned char)in[pos];
            unsigned char clo = (k == 0) ? lo : 0x80;
            unsigned char chi = (k == 0) ? hi : 0xBF;
            if (cc < clo || cc > chi) break;
            ++k;
        }
        if (k == (size_t)need) { out.append(in, i, need + 1); i += need + 1; }
        else i += 1 + k;   // kısmi önek: tamamen atla (errors='ignore')
    }
    return out;
}

inline bool readTextIgnore(const std::string& path, std::string& out) {
    if (!readFileBytes(path, out)) return false;
    out = utf8Ignore(translateNewlines(out));
    return true;
}

// ---------------------------------------------------------------------------
// Python str yardımcıları
// ---------------------------------------------------------------------------
inline bool pyWs(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }

inline std::string pyStrip(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && pyWs(s[a])) ++a;
    while (b > a && pyWs(s[b - 1])) --b;
    return s.substr(a, b - a);
}

inline std::string pyStripChars(const std::string& s, const char* set) {
    size_t a = 0, b = s.size();
    auto inSet = [&](char c) { return strchr(set, c) != nullptr; };
    while (a < b && inSet(s[a])) ++a;
    while (b > a && inSet(s[b - 1])) --b;
    return s.substr(a, b - a);
}

inline std::string pyRStrip(const std::string& s, char ch) {
    size_t b = s.size();
    while (b > 0 && s[b - 1] == ch) --b;
    return s.substr(0, b);
}

inline std::vector<std::string> pySplitWs(const std::string& s) {  // re.split(r"\s+", s) — temizlenmiş
    std::vector<std::string> out;
    size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && pyWs(s[i])) ++i;
        size_t a = i;
        while (i < s.size() && !pyWs(s[i])) ++i;
        if (i > a) out.push_back(s.substr(a, i - a));
    }
    return out;
}

inline std::string toUpper(std::string s) { for (auto& c : s) if (c >= 'a' && c <= 'z') c -= 32; return s; }
inline std::string toLower(std::string s) { for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }

inline bool startsWith(const std::string& s, const std::string& p) {
    return s.size() >= p.size() && s.compare(0, p.size(), p) == 0;
}
inline bool endsWith(const std::string& s, const std::string& p) {
    return s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0;
}
inline bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }

inline std::string replaceAll(std::string s, const std::string& a, const std::string& b) {
    if (a.empty()) return s;
    size_t p = 0;
    while ((p = s.find(a, p)) != std::string::npos) { s.replace(p, a.size(), b); p += b.size(); }
    return s;
}

inline std::string fmt(const char* f, ...) {
    char buf[4096];
    va_list ap;
    va_start(ap, f);
    vsnprintf(buf, sizeof buf, f, ap);
    va_end(ap);
    return buf;
}

// ---------------------------------------------------------------------------
// MT19937 — CPython random.seed(int) + getrandbits + _randbelow birebir.
//Amaç: make_test_pes.py'nin random.seed(42); randrange(256) dizisiyle
// BAYT-ÖZDEŞ test PE'leri üretmek (GOD MOD doğrulaması).
// ---------------------------------------------------------------------------
class PyRandom {
public:
    void seed(uint64_t n) {
        // CPython: int -> 32-bit little-endian kelimeler -> init_by_array
        std::vector<uint32_t> key;
        do { key.push_back((uint32_t)(n & 0xFFFFFFFFu)); n >>= 32; } while (n);
        init_by_array(key.data(), (int)key.size());
        index_ = N;
    }
    uint32_t genrand() {
        if (index_ >= N) { twist(); }
        uint32_t y = mt_[index_++];
        y ^= (y >> 11);
        y ^= (y << 7) & 0x9D2C5680u;
        y ^= (y << 15) & 0xEFC60000u;
        y ^= (y >> 18);
        return y;
    }
    // CPython _random.Random.getrandbits(k), k <= 32
    uint32_t getrandbits(int k) {
        if (k <= 0) return 0;
        if (k > 32) k = 32;
        return genrand() >> (32 - k);
    }
    // CPython _randbelow_with_getrandbits(n): k = n.bit_length(); reddetmeli örnekleme
    uint32_t randbelow(uint32_t n) {
        if (n == 0) return 0;
        int k = 0;
        { uint32_t v = n; while (v) { ++k; v >>= 1; } }   // bit_length
        uint32_t r = getrandbits(k);
        while (r >= n) r = getrandbits(k);
        return r;
    }
    uint32_t randrange(uint32_t n) { return randbelow(n); }

private:
    static const int N = 624, M = 397;
    uint32_t mt_[N];
    int index_ = N;

    void init_genrand(uint32_t s) {
        mt_[0] = s;
        for (int i = 1; i < N; ++i)
            mt_[i] = (1812433253u * (mt_[i - 1] ^ (mt_[i - 1] >> 30)) + (uint32_t)i);
        index_ = N;
    }
    void init_by_array(const uint32_t* key, int keylen) {
        init_genrand(19650218u);
        int i = 1, j = 0;
        int k = N > keylen ? N : keylen;
        for (; k; --k) {
            mt_[i] = (mt_[i] ^ ((mt_[i - 1] ^ (mt_[i - 1] >> 30)) * 1664525u)) + key[j] + (uint32_t)j;
            ++i; ++j;
            if (i >= N) { mt_[0] = mt_[N - 1]; i = 1; }
            if (j >= keylen) j = 0;
        }
        for (k = N - 1; k; --k) {
            mt_[i] = (mt_[i] ^ ((mt_[i - 1] ^ (mt_[i - 1] >> 30)) * 1566083941u)) - (uint32_t)i;
            ++i;
            if (i >= N) { mt_[0] = mt_[N - 1]; i = 1; }
        }
        mt_[0] = 0x80000000u;
    }
    void twist() {
        static const uint32_t MATRIX_A = 0x9908B0DFu, UPPER = 0x80000000u, LOWER = 0x7FFFFFFFu;
        for (int i = 0; i < N; ++i) {
            uint32_t y = (mt_[i] & UPPER) | (mt_[(i + 1) % N] & LOWER);
            uint32_t nxt = mt_[(i + M) % N] ^ (y >> 1);
            if (y & 1) nxt ^= MATRIX_A;
            mt_[i] = nxt;
        }
        index_ = 0;
    }
};

// ---------------------------------------------------------------------------
// std::regex sarmalayıcıları — Python re modülü semantiği
//   re.S (dotall) gerekli desenler: '.' yerine [\s\S] KULLANIN (çağıran taraf)
// ---------------------------------------------------------------------------
using Re = std::regex;

inline Re reCompile(const std::string& pat, bool icase = false) {
    auto f = std::regex::ECMAScript;
    if (icase) f |= std::regex::icase;
    return Re(pat, f);
}

struct ReMatch {
    bool ok = false;
    std::vector<std::string> g;   // g[0] tüm eşleşme, g[1..] gruplar
    size_t pos = 0, end = 0;
    explicit operator bool() const { return ok; }
};

inline ReMatch reSearch(const Re& re, const std::string& s) {
    ReMatch m;
    std::smatch sm;
    if (!std::regex_search(s, sm, re)) return m;
    m.ok = true;
    for (size_t i = 0; i < sm.size(); ++i)
        m.g.push_back(sm[i].matched ? sm[i].str() : std::string());
    m.pos = (size_t)sm.position(0);
    m.end = (size_t)sm.position(0) + (size_t)sm.length(0);
    return m;
}

// Python re.match: yalnız konum 0'da eşleşir
inline ReMatch reMatch(const Re& re, const std::string& s) {
    ReMatch m;
    std::smatch sm;
    if (!std::regex_search(s, sm, re, std::regex_constants::match_default)) return m;
    if ((size_t)sm.position(0) != 0) return m;
    m.ok = true;
    for (size_t i = 0; i < sm.size(); ++i)
        m.g.push_back(sm[i].matched ? sm[i].str() : std::string());
    m.pos = 0;
    m.end = (size_t)sm.length(0);
    return m;
}

// Python re.fullmatch
inline ReMatch reFullMatch(const Re& re, const std::string& s) {
    ReMatch m;
    std::smatch sm;
    if (!std::regex_match(s, sm, re)) return m;
    m.ok = true;
    for (size_t i = 0; i < sm.size(); ++i)
        m.g.push_back(sm[i].matched ? sm[i].str() : std::string());
    m.pos = 0;
    m.end = s.size();
    return m;
}

// Python re.finditer — tüm eşleşmeler (gruplarıyla)
inline std::vector<ReMatch> reFindAll(const Re& re, const std::string& s) {
    std::vector<ReMatch> out;
    auto begin = std::sregex_iterator(s.begin(), s.end(), re);
    auto endIt = std::sregex_iterator();
    for (auto it = begin; it != endIt; ++it) {
        const std::smatch& sm = *it;
        ReMatch m;
        m.ok = true;
        for (size_t i = 0; i < sm.size(); ++i)
            m.g.push_back(sm[i].matched ? sm[i].str() : std::string());
        m.pos = (size_t)sm.position(0);
        m.end = (size_t)sm.position(0) + (size_t)sm.length(0);
        out.push_back(std::move(m));
    }
    return out;
}

inline std::string reSub(const Re& re, const std::string& repl, const std::string& s) {
    return std::regex_replace(s, re, repl);
}

// re.escape karşılığı (ECMAScript güvenli)
inline std::string reEscape(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (isalnum((unsigned char)c)) o += c;
        else { o += '\\'; o += c; }
    }
    return o;
}

} // namespace pu
