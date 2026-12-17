// ============================================================================
// THANOS_PLUS_HARDCORE — tools.cpp
//  --diff    : Spinel diff.zig port'u — iki dosyanın yapısal farkı
//              (histogramDistance toplam-varyasyon, differingBytes, blockReport
//               benzerlik + hash-onaylı blok yer-değiştirme tespiti, diffSections)
//  --gen-sig : packing-box/peid find_ep_only_signature (src/peid/__init__.py:10-57)
//              — N dosyanın EP baytlarından en uzun ortak imza üretimi:
//              64→16 bayt arar, uyuşmayan baytları '??' yapar, ≥%50 somut bayt şartı
// ============================================================================
#include "fusion.hpp"
#include "parsers.hpp"
#include "hardcore.hpp"
#include <cstdio>
#include <cmath>
#include <cstring>
#include <map>
#include <cstdlib>

namespace thanos {

// basit FNV-1a (blok karması — Spinel block hash benzeri)
static uint64_t fnv1a(const uint8_t* d, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) { h ^= d[i]; h *= 1099511628211ull; }
    return h;
}

// ---- AVENGERS: Spinel diff.zig TAM portu ---------------------------------
// histogramDistance (diff.zig:21-35): boş-girdi koruması + min(1.0) kelepçe
static double spinelHistogramDistance(const uint8_t* a, size_t an, const uint8_t* b, size_t bn) {
    if (an == 0 && bn == 0) return 0.0;
    if (an == 0 || bn == 0) return 1.0;
    uint64_t ca[256] = {0}, cb[256] = {0};
    for (size_t i = 0; i < an; ++i) ca[a[i]]++;
    for (size_t i = 0; i < bn; ++i) cb[b[i]]++;
    double sum = 0;
    for (int i = 0; i < 256; ++i)
        sum += std::abs((double)ca[i] / (double)an - (double)cb[i] / (double)bn);
    return std::min(1.0, sum / 2.0);
}
// differingBytes (diff.zig:39-44): uzunluk farkı da farklı bayt sayılır
static uint64_t spinelDifferingBytes(const uint8_t* a, size_t an, const uint8_t* b, size_t bn) {
    size_t n = std::min(an, bn);
    uint64_t count = 0;
    for (size_t i = 0; i < n; ++i) if (a[i] != b[i]) ++count;
    return count + (std::max(an, bn) - n);
}
static double shannonRange(const uint8_t* d, size_t n) {
    if (!n) return 0.0;
    uint64_t c[256] = {0};
    for (size_t i = 0; i < n; ++i) c[d[i]]++;
    double h = 0;
    for (int i = 0; i < 256; ++i)
        if (c[i]) { double p = (double)c[i] / n; h -= p * std::log2(p); }
    return h;
}

int runDiff(const std::string& pathA, const std::string& pathB) {
    Bytes a, b;
    if (!loadFile(pathA, a)) { fprintf(stderr, "HATA: %s okunamadı\n", pathA.c_str()); return 2; }
    if (!loadFile(pathB, b)) { fprintf(stderr, "HATA: %s okunamadı\n", pathB.c_str()); return 2; }
    printf("THANOS_PLUS_HARDCORE — Spinel yapısal-diff (TAM port: diff.zig)\n");
    printf("  A: %s (%zu bayt)\n  B: %s (%zu bayt)\n\n", pathA.c_str(), a.size(), pathB.c_str(), b.size());

    // ---- 1) histogramDistance (diff.zig:21-35) ----
    printf("[histogram]\n  toplam-varyasyon uzaklığı: %.4f  (0 = aynı dağılım, 1 = tamamen farklı)\n",
           spinelHistogramDistance(a.data(), a.size(), b.data(), b.size()));

    // ---- 2) differingBytes (diff.zig:39-44) — uzunluk farkı dahil ----
    {
        uint64_t diff = spinelDifferingBytes(a.data(), a.size(), b.data(), b.size());
        printf("\n[different-bytes]\n  %llu / %zu ortak bayt different (uzunluk farkı dahil)",
               (unsigned long long)diff, std::min(a.size(), b.size()));
        if (a.size() != b.size()) printf("  (boyut farkı: %+zd)", (ssize_t)(b.size() - a.size()));
        printf("\n");
    }

    // ---- 3) blockReport (diff.zig:133-204) — konumsal + hash-onaylı taşınma ----
    {
        const size_t BS = 4096;
        size_t na = (a.size() + BS - 1) / BS, nb = (b.size() + BS - 1) / BS;
        // yalnız TAM boyutlu A bloklarını indeksle (diff.zig:141-147);
        // FNV-1a → konum; hash çarpması bayt-bayt doğrulamayla çürütülür
        std::map<uint64_t, std::vector<size_t>> index;
        size_t fullA = a.size() / BS;
        for (size_t i = 0; i < fullA; ++i)
            index[fnv1a(&a[i * BS], BS)].push_back(i);
        auto blockSlice = [](const Bytes& d, size_t block, size_t i) -> std::pair<const uint8_t*, size_t> {
            size_t start = i * block;
            if (start >= d.size()) return {nullptr, 0};
            return {d.data() + start, std::min(block, d.size() - start)};
        };
        size_t identical = 0, modified = 0, moved = 0, added = 0, removed = 0;
        struct Range { int status; uint64_t start, end; size_t blocks; double eo, en; };
        std::vector<Range> ranges;
        size_t total = std::max(na, nb);
        for (size_t i = 0; i < total; ++i) {
            auto sa = blockSlice(a, BS, i);
            auto sb = blockSlice(b, BS, i);
            int status;
            if (i >= nb) status = 2;                                   // removed
            else if (i < na && sa.second == sb.second &&
                     !memcmp(sa.first, sb.first, sa.second)) status = 0;  // identical
            else if (sb.second == BS) {
                // taşınma: B bloğunun içeriği A'nın başka bir konumunda mı? (diff.zig:201-204)
                bool relocated = false;
                auto it = index.find(fnv1a(sb.first, BS));
                if (it != index.end())
                    for (size_t at : it->second)
                        if (!memcmp(&a[at * BS], sb.first, BS)) { relocated = true; break; }
                status = relocated ? 4 : (i >= na ? 3 : 1);             // moved/added/modified
            } else status = i >= na ? 3 : 1;                            // added/modified
            switch (status) {
                case 0: ++identical; break;
                case 1: ++modified; break;
                case 2: ++removed; break;
                case 3: ++added; break;
                default: ++moved; break;
            }
            if (status == 0) continue;
            uint64_t start = (uint64_t)i * BS;
            uint64_t end = start + (status == 2 ? sa.second : sb.second);
            if (!ranges.empty() && ranges.back().status == status && ranges.back().end == start) {
                ranges.back().end = end;
                ranges.back().blocks += 1;
            } else {
                ranges.push_back({status, start, end, 1, 0, 0});
            }
        }
        for (auto& r : ranges) {
            size_t s = (size_t)r.start, e = (size_t)std::min<uint64_t>(r.end, a.size());
            r.eo = s < a.size() ? shannonRange(a.data() + s, e > s ? e - s : 0) : 0;
            size_t s2 = (size_t)r.start, e2 = (size_t)std::min<uint64_t>(r.end, b.size());
            r.en = s2 < b.size() ? shannonRange(b.data() + s2, e2 > s2 ? e2 - s2 : 0) : 0;
        }
        double similarity = nb == 0 ? (na == 0 ? 1.0 : 0.0)
                          : (double)(identical + moved) / (double)std::max(na, nb);
        static const char* ST[] = {"identical", "modified", "removed", "added", "moved"};
        printf("\n[block-report]  (blok = %zu bayt — diff.zig:133-204)\n", BS);
        printf("  A: %zu blok, B: %zu blok — özdeş=%zu taşınmış=%zu değişmiş=%zu eklenmiş=%zu çıkarılmış=%zu\n",
               na, nb, identical, moved, modified, added, removed);
        printf("  benzerlik: %.1f%%  —  %s\n", similarity * 100.0,
               similarity > 0.95 ? "aynı ikilinin kopyası/küçük yama"
               : similarity > 0.5 ? "büyük ölçüde ortak içerik — aynı paketleyici/yük"
               : similarity > 0.1 ? "kısmen ortak (gömülü nesne/kaynak paylaşımı)"
               : "farklı içerik");
        for (size_t i = 0; i < ranges.size() && i < 16; ++i) {
            const auto& r = ranges[i];
            printf("    [0x%llx..0x%llx) %s ×%zu  H(eski)=%.2f H(yeni)=%.2f\n",
                   (unsigned long long)r.start, (unsigned long long)r.end,
                   ST[r.status], r.blocks, r.eo, r.en);
        }
        if (ranges.size() > 16) printf("    ... +%zu aralık daha\n", ranges.size() - 16);
    }

    // ---- 4) diffSections (diff.zig:241-296) — (segment,ad,tekrar) eşleştirmeli ----
    {
        auto parse = [](const Bytes& d) {
            BinaryInfo bi;
            parseBinary("<diff>", d, bi);
            return bi;
        };
        BinaryInfo ba = parse(a), bb = parse(b);
        // yeni taraf için (isim → kuyruk) kur
        std::map<std::string, std::vector<size_t>> byKey;
        std::vector<bool> matched(bb.sections.size(), false);
        for (size_t i = 0; i < bb.sections.size(); ++i)
            byKey[bb.sections[i].name].push_back(i);
        std::map<std::string, size_t> head;   // kuyruk başı
        printf("\n[sections]  (diff.zig:241-296 — eşleştirme + durum + metrik)\n");
        for (const auto& so : ba.sections) {
            auto& q = byKey[so.name];
            size_t h = head[so.name];
            if (h >= q.size()) {
                printf("  %-24s REMOVED  (v=%llu r=%llu)\n", so.name.c_str(),
                       (unsigned long long)so.vsize, (unsigned long long)so.rawsize);
                continue;
            }
            size_t j = q[h];
            head[so.name] = h + 1;
            matched[j] = true;
            const auto& sn = bb.sections[j];
            size_t aLen = so.rawoff < a.size()
                ? (size_t)std::min<uint64_t>(so.rawsize, a.size() - so.rawoff) : 0;
            size_t bLen = sn.rawoff < b.size()
                ? (size_t)std::min<uint64_t>(sn.rawsize, b.size() - sn.rawoff) : 0;
            const uint8_t* ap = so.rawoff < a.size() ? a.data() + so.rawoff : a.data();
            const uint8_t* bp = sn.rawoff < b.size() ? b.data() + sn.rawoff : b.data();
            bool same = so.rawsize == sn.rawsize && so.vsize == sn.vsize &&
                        aLen == bLen && (!aLen || !memcmp(ap, bp, aLen));
            printf("  %-24s %s  (A v=%llu r=%llu → B v=%llu r=%llu  dist=%.4f  fark=%llu)\n",
                   so.name.c_str(), same ? "UNCHANGED" : "MODIFIED",
                   (unsigned long long)so.vsize, (unsigned long long)so.rawsize,
                   (unsigned long long)sn.vsize, (unsigned long long)sn.rawsize,
                   spinelHistogramDistance(ap, aLen, bp, bLen),
                   (unsigned long long)spinelDifferingBytes(ap, aLen, bp, bLen));
        }
        for (size_t j = 0; j < bb.sections.size(); ++j)
            if (!matched[j])
                printf("  %-24s ADDED    (v=%llu r=%llu)\n", bb.sections[j].name.c_str(),
                       (unsigned long long)bb.sections[j].vsize,
                       (unsigned long long)bb.sections[j].rawsize);
    }
    printf("\n");
    return 0;
}

// packing-box find_ep_only_signature (peid/__init__.py:10-57)
int runGenSig(const std::vector<std::string>& paths) {
    if (paths.size() < 2) return 1;
    printf("THANOS_PLUS_HARDCORE — packing-box EP imza üretimi\n");
    // her dosyanın EP baytlarını topla
    std::vector<std::vector<uint8_t>> eps;
    for (const auto& p : paths) {
        Bytes d;
        if (!loadFile(p, d)) { fprintf(stderr, "HATA: %s okunamadı\n", p.c_str()); return 2; }
        BinaryInfo bi;
        parseBinary(p, d, bi);
        if (bi.entryFileOff == (uint64_t)-1 || bi.entryFileOff + 64 > d.size()) {
            fprintf(stderr, "ATLANDI: %s (EP bulunamadı)\n", p.c_str());
            continue;
        }
        eps.emplace_back(d.begin() + bi.entryFileOff, d.begin() + bi.entryFileOff + 64);
    }
    if (eps.size() < 2) { fprintf(stderr, "HATA: yeterli geçerli dosya yok\n"); return 2; }
    printf("  %zu dosyanın EP baytlarından ortak imza türetiliyor…\n", eps.size());

    // 64 bayttan 16'ya in: her uzunluk için uyuşmayan baytları ?? yap, %50 somut şartı
    for (size_t len = 64; len >= 16; --len) {
        std::vector<uint8_t> sig(len, 0);
        std::vector<bool> wild(len, false);
        for (size_t i = 0; i < len; ++i) {
            uint8_t v = eps[0][i];
            bool same = true;
            for (size_t f = 1; f < eps.size(); ++f)
                if (eps[f][i] != v) { same = false; break; }
            if (same) sig[i] = v;
            else wild[i] = true;
        }
        size_t concrete = 0;
        for (size_t i = 0; i < len; ++i) if (!wild[i]) ++concrete;
        if (concrete * 2 < len) continue;             // common_bytes_threshold = 0.5
        // sağdaki ??'leri kırp (packing-box right-strip)
        size_t end = len;
        while (end > 16 && wild[end - 1]) --end;
        printf("\n  [ÖNERİLEN İMZA — %zu bayt, %%%zu somut]\n  [GenSig auto v1]\n  signature = ", end,
               (size_t)(concrete * 100 / end));
        for (size_t i = 0; i < end; ++i) {
            if (wild[i]) printf("??");
            else printf("%02X", sig[i]);
            if (i + 1 < end) printf(" ");
        }
        printf("\n  ep_only = true\n");
        return 0;
    }
    fprintf(stderr, "  Ortak imza bulunamadı (EP'ler %zu dosyada yeterince örtüşmüyor)\n", eps.size());
    return 1;
}


// ============================================================================
// AVENGERS: binscope YARA kural sentezi (analyzer.rs:1836-1952)
//   select_yara_candidates (kategori puanları url100/registry85/fs75/winapi70/
//   crypto60/ipv4-55 + uzunluk bonusu, gürültü filtresi, ilk-8) +
//   generate_yara_rule ("2 of ($s*)", math.entropy koşulu)
// ============================================================================
int runGenYara(const std::string& path) {
    Bytes d;
    if (!loadFile(path, d)) { fprintf(stderr, "HATA: %s okunamadı\n", path.c_str()); return 2; }
    BinaryInfo bi;
    parseBinary(path, d, bi);
    // 1) IOC kazı (binscope kategorileri) — computeRisk ile aynı kategorileme
    struct Cand { std::string val; int score; };
    std::vector<Cand> cands;
    std::vector<Finding> iocs;   // yerel kazıma
    {
        std::string cur;
        auto isIPv4 = [](const std::string& s) {
            int dots = 0; size_t i = 0;
            while (i < s.size()) {
                if (!isdigit((unsigned char)s[i])) return false;
                int len = 0, val = 0;
                while (i < s.size() && isdigit((unsigned char)s[i])) { val = val * 10 + (s[i] - '0'); ++i; ++len; if (len > 3) return false; }
                if (val > 255 || len == 0) return false;
                if (i < s.size()) { if (s[i] != '.') return false; ++dots; ++i; }
            }
            return dots == 3;
        };
        auto catScore = [&](const std::string& s) -> int {
            std::string l = toLower(s);
            for (size_t i = 0; i + 4 < s.size(); ++i) {
                if ((s.compare(i, 8, "https://") == 0 || s.compare(i, 7, "http://") == 0) &&
                    (i == 0 || !isalnum((unsigned char)s[i-1]))) return 100;
            }
            if (isIPv4(s)) return 55;
            if (l.rfind("hkey_", 0) == 0 || l.rfind("hklm\\", 0) == 0 || l.rfind("hkcu\\", 0) == 0 ||
                l.rfind("hkcr\\", 0) == 0 || l.rfind("hku\\", 0) == 0) return 85;
            if (s.size() >= 3 && s[1] == ':' && s[2] == '\\') return 75;
            if (s.size() >= 5 && s[0] == '/') return 75;
            static const char* WA[] = {"virtualalloc","virtualprotect","writeprocessmemory","createremotethread",
                "ntunmapviewofsection","setthreadcontext","resumethread","winexec","shellexecute","loadlibrary","getprocaddress"};
            for (const char* n : WA) if (l.find(n) != std::string::npos) return 70;
            static const char* CR[] = {"aes","rc4","rsa","chacha","xor","salsa20","curve25519"};
            for (const char* n : CR) if (l.find(n) != std::string::npos) return 60;
            return 0;
        };
        auto flush = [&]() {
            if (cur.size() < 6) { cur.clear(); return; }   // trimmed.len() < 6
            static const char* NOISY[] = {"this program cannot be run in dos mode", "microsoft",
                "copyright", "kernel32.dll", "msvcrt", "libsystem", ".text", ".data", ".rdata"};
            std::string l = toLower(cur);
            for (const char* n : NOISY) if (l.find(n) != std::string::npos) { cur.clear(); return; }
            int sc = catScore(cur);
            if (sc > 0) cands.push_back({cur, sc + (int)std::min<size_t>(cur.size(), 40)});
            cur.clear();
        };
        for (uint8_t b : d) {
            if (b >= 32 && b < 127) cur += (char)b;
            else flush();
        }
        flush();
    }
    // dedup + sırala + ilk-8 (select_yara_candidates)
    std::sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) {
        return a.score > b.score || (a.score == b.score && a.val < b.val); });
    std::vector<Cand> top;
    for (const auto& c : cands) {
        bool dup = false;
        for (const auto& t : top) if (toLower(t.val) == toLower(c.val)) { dup = true; break; }
        if (!dup) top.push_back(c);
        if (top.size() >= 8) break;
    }
    // 2) generate_yara_rule
    std::string base = bi.isPE ? "uint16(0) == 0x5A4D" : bi.isELF ? "uint32(0) == 0x464C457F"
        : bi.isMachO ? "(uint32(0) == 0xfeedface or uint32(0) == 0xcefaedfe or uint32(0) == 0xfeedfacf or uint32(0) == 0xcffaedfe)"
        : "filesize < 0";
    std::string esc;
    for (char c : path) esc += (c == '"' || c == '\\') ? std::string("\\") + c : std::string(1, c);
    printf("import \"math\"\n\n");
    std::string ruleName = "aph_";
    for (char c : (bi.path.empty() ? path : bi.path))
        ruleName += isalnum((unsigned char)c) ? c : '_';
    printf("rule %s {\n    meta:\n        author = \"AVENGERS_PLUS_HARDCORE (binscope sentez)\"\n"
           "        generated = \"true\"\n        file_name = \"%s\"\n    strings:\n",
           ruleName.c_str(), esc.c_str());
    if (top.empty()) printf("        // ortam-özel dizeleri buraya ekleyin\n");
    for (size_t i = 0; i < top.size() && i < 6; ++i) {
        std::string vs;
        for (char c : top[i].val) vs += (c == '"' || c == '\\') ? std::string("\\") + c : std::string(1, c);
        printf("        $s%zu = \"%s\" ascii wide\n", i, vs.c_str());
    }
    printf("    condition:\n        %s and\n        %s and\n"
           "        for any i in (0..(filesize / 256)) : (math.entropy(i * 256, 256) > 7.2)\n}\n",
           base.c_str(), top.empty() ? "true" : (top.size() == 1 ? "$s0" : "2 of ($s*)"));
    return 0;
}
} // namespace thanos
