// ============================================================================
// THANOS_PLUS_HARDCORE — regexlite.hpp
// DosX .sg bölüm-adı sözlüğündeki JavaScript regex'lerini eşlemek için
// minimal geri-izlemeli (backtracking) regex motoru.
//
// Desteklenen sözdizimi (DosX sözlüğünde kullanılan alt küme):
//   değişmez karakterler, ., ^, $, [...] / [^...] (aralıklar + \d\w\s),
//   (...)/(?:...) grupları ve | alternasyon, * + ? {n} nicelikleri,
//   \. \\ \d \w \s \xNN kaçışları — 'i' (IGNORECASE) bayrağı.
//
// Kaynak gereksinim: DIE db/PE/__GenericHeuristicAnalysis_By_DosX.7.sg
// (227 girişlik dbCollectionOfSectionNamesDict — /.../i desenli).
// ============================================================================
#pragma once
#include <string>
#include <vector>
#include <cstring>

namespace parr {

class RegexLite {
public:
    // modeli çözümle; hatalıysa false (eşleşme asla başarısız değil, model yok)
    bool compile(const std::string& pattern, bool ignoreCase = false) {
        pat_ = pattern;
        icase_ = ignoreCase;
        pos_ = 0;
        nodes_.clear();
        try { auto alts = parseAlts(true); nodes_ = std::move(alts);
              return pos_ >= pattern.size(); }
        catch (...) { return false; }
    }

    bool match(const std::string& s) const {
        if (nodes_.empty()) return false;
        bool anchored = !nodes_[0].empty() && nodes_[0][0].kind == TOK_BOL;
        if (anchored) {
            size_t e;
            return matchAlts(nodes_, s, 0, e);
        }
        for (size_t st = 0; st <= s.size(); ++st) {
            size_t e;
            if (matchAlts(nodes_, s, st, e)) return true;
        }
        return false;
    }

private:
    enum Tok { TOK_CHAR, TOK_ANY, TOK_BOL, TOK_EOL, TOK_CLASS, TOK_GROUP, TOK_ALT };
    struct Node {
        Tok kind = TOK_CHAR;
        char ch = 0;
        bool negClass = false;
        std::vector<std::pair<uint8_t, uint8_t>> ranges;  // sınıf aralıkları
        int minRep = 1, maxRep = 1;                        // nicelik
        std::vector<std::vector<Node>> groupAlts;          // TOK_GROUP gövdesi
    };

    std::string pat_;
    bool icase_ = false;
    size_t pos_ = 0;
    std::vector<std::vector<Node>> nodes_;   // üst-düzey alternasyonlar

    // ---- çözümleme ----
    char peek() const { return pos_ < pat_.size() ? pat_[pos_] : '\0'; }
    char next() { return pos_ < pat_.size() ? pat_[pos_++] : '\0'; }

    std::vector<std::vector<Node>> parseAlts(bool topLevel) {
        std::vector<std::vector<Node>> alts;
        std::vector<Node> seq;
        while (pos_ < pat_.size()) {
            char c = peek();
            if (c == ')') { if (topLevel) { pos_++; continue; } break; }
            if (c == '|') { ++pos_; alts.push_back(std::move(seq)); seq.clear(); continue; }
            Node n = parseAtom();
            parseQuant(n);
            seq.push_back(std::move(n));
        }
        alts.push_back(std::move(seq));
        return alts;
    }

    Node parseAtom() {
        Node n;
        char c = next();
        if (c == '^') n.kind = TOK_BOL;
        else if (c == '$') n.kind = TOK_EOL;
        else if (c == '.') n.kind = TOK_ANY;
        else if (c == '[') {
            n.kind = TOK_CLASS;
            if (peek() == '^') { n.negClass = true; ++pos_; }
            bool first = true;
            while (peek() && (peek() != ']' || first)) {
                char lo = next();
                uint8_t loB = lo;
                if (lo == '\\' && peek()) {
                    char e = next();
                    applyEscape(e, n);
                    first = false;
                    continue;
                }
                if (peek() == '-' && pos_ + 1 < pat_.size() && pat_[pos_ + 1] != ']') {
                    ++pos_;
                    char hi = next();
                    if (hi == '\\' && peek()) hi = next();
                    n.ranges.emplace_back((uint8_t)lo, (uint8_t)hi);
                } else {
                    n.ranges.emplace_back(loB, loB);
                }
                first = false;
            }
            if (peek() == ']') ++pos_;
        }
        else if (c == '(') {
            n.kind = TOK_GROUP;
            if (peek() == '?') {           // (?: ... ) — yakalamasız (JS'te (?= vs. yok bu sözlükte)
                ++pos_;
                if (peek() == ':') ++pos_;
            }
            n.groupAlts = parseAlts(false);
            if (peek() == ')') ++pos_;
        }
        else if (c == '\\' && peek()) {
            char e = next();
            if (e == 'd' || e == 'w' || e == 's' || e == 'D' || e == 'W' || e == 'S') {
                n.kind = TOK_CLASS;
                applyEscape(e, n);
            } else if (e == 'x' && pos_ + 1 < pat_.size()) {   // \xNN
                char h1 = next(), h2 = next();
                auto hv = [](char h) { return h <= '9' ? h - '0' : (h | 32) - 'a' + 10; };
                n.kind = TOK_CHAR;
                n.ch = (char)((hv(h1) << 4) | hv(h2));
            } else {
                n.kind = TOK_CHAR;
                n.ch = e == 'n' ? '\n' : e == 't' ? '\t' : e == 'r' ? '\r' : e;
            }
        }
        else { n.kind = TOK_CHAR; n.ch = c; }
        return n;
    }

    void applyEscape(char e, Node& n) {
        auto addRange = [&](char a, char b) { n.ranges.emplace_back((uint8_t)a, (uint8_t)b); };
        switch (e) {
            case 'd': case 'D': addRange('0', '9'); n.negClass = (e == 'D'); break;
            case 'w': case 'W':
                addRange('a', 'z'); addRange('A', 'Z'); addRange('0', '9'); addRange('_', '_');
                n.negClass = (e == 'W'); break;
            case 's': case 'S':
                addRange(' ', ' '); addRange('\t', '\t'); addRange('\n', '\n'); addRange('\r', '\r');
                n.negClass = (e == 'S'); break;
        }
    }

    void parseQuant(Node& n) {
        char c = peek();
        if (c == '*') { ++pos_; n.minRep = 0; n.maxRep = -1; }
        else if (c == '+') { ++pos_; n.minRep = 1; n.maxRep = -1; }
        else if (c == '?') { ++pos_; n.minRep = 0; n.maxRep = 1; }
        else if (c == '{') {
            size_t save = pos_;
            ++pos_;
            int mn = 0, mx = 0; bool haveComma = false, ok = true;
            while (peek() >= '0' && peek() <= '9') { mn = mn * 10 + (next() - '0'); }
            if (peek() == ',') { haveComma = true; ++pos_;
                while (peek() >= '0' && peek() <= '9') { mx = mx * 10 + (next() - '0'); } }
            if (peek() == '}' && ok) { ++pos_;
                n.minRep = mn;
                n.maxRep = haveComma ? (mx ? mx : -1) : mn;
            } else { pos_ = save; }   // {literal} — nicelik değil
        }
    }

    // ---- eşleştirme (geri-izlemeli) ----
    static bool eqc(char a, char b, bool ic) {
        if (a == b) return true;
        if (ic) return (a | 32) == (b | 32) && ((a | 32) >= 'a' && (a | 32) <= 'z');
        return false;
    }

    bool classMatch(const Node& n, char c) const {
        bool in = false;
        for (auto& [a, b] : n.ranges) {
            if ((uint8_t)c >= a && (uint8_t)c <= b) { in = true; break; }
            // i-bayrağı: harf aralıkları için büyük/küçük deneyim
            if (icase_ && ((a >= 'a' && b <= 'z') || (a >= 'A' && b <= 'Z'))) {
                char cl = (char)(c | 32), cu = (char)(c & ~32);
                if (((uint8_t)cl >= a && (uint8_t)cl <= b) || ((uint8_t)cu >= a && (uint8_t)cu <= b)) { in = true; break; }
            }
        }
        return n.negClass ? !in : in;
    }

    // seq: alternasyon listesindeki hangi dizi (alt), s[st..) üzerinde
    bool matchSeq(const std::vector<Node>& seq, size_t ni, const std::string& s, size_t st, size_t& end) const {
        if (ni >= seq.size()) { end = st; return true; }
        const Node& n = seq[ni];
        // nicelik denemeleri: açgözlü (JS gibi) — önce en çok
        int maxTry = n.maxRep < 0 ? (int)(s.size() - st + 1) : n.maxRep;
        // TOK_BOL/EOL nicelik almaz
        if (n.kind == TOK_BOL) {
            if (st != 0) return false;
            size_t e; return matchSeq(seq, ni + 1, s, st, e) && (end = e, true);
        }
        if (n.kind == TOK_EOL) {
            if (st != s.size()) return false;
            size_t e; return matchSeq(seq, ni + 1, s, st, e) && (end = e, true);
        }
        for (int cnt = maxTry; cnt >= n.minRep; --cnt) {
            size_t p = st; bool ok = true;
            for (int k = 0; k < cnt && ok; ++k) {
                if (p >= s.size()) { ok = false; break; }
                char c = s[p];
                switch (n.kind) {
                    case TOK_CHAR:  ok = eqc(c, n.ch, icase_); break;
                    case TOK_ANY:   ok = true; break;
                    case TOK_CLASS: ok = classMatch(n, c); break;
                    case TOK_GROUP: {
                        size_t e2;
                        ok = matchAlts(n.groupAlts, s, p, e2);
                        // [DZ-RLX1] grup ÇOK karakter tüketebilir: e2'ye atla,
                        // aşağıdaki ++p net e2'yi versin (e2-1). Eski kod p=e2
                        // yazıp ++p ile 1 KARAKTER FAZLA ilerliyordu →
                        // "(?:stub|arch)$" gibi desenler hiç eşleşmiyordu.
                        // e2==p (boş eşleşme) durumunda işaretsiz sarma güvenli:
                        // (size_t)(-1)+1 == 0.
                        if (ok) p = e2 - 1;
                        break;
                    }
                    default: break;
                }
                if (ok) ++p;
            }
            if (!ok) continue;
            size_t e;
            if (matchSeq(seq, ni + 1, s, p, e)) { end = e; return true; }
            if (p > st + (size_t)cnt) break;
        }
        return false;
    }

    bool matchAlts(const std::vector<std::vector<Node>>& alts, const std::string& s, size_t st, size_t& end) const {
        for (auto& alt : alts)
            if (matchSeq(alt, 0, s, st, end)) return true;
        return false;
    }
};

} // namespace parr
