// ============================================================================
// THANOS+ — main.cpp — CLI girişi + rapor çıktısı + HTTP sunucu modu
//
// Kullanım:
//   thanos [seçenekler] <dosya|dizin> ...     → tarar, rapor basar
//   thanos --serve [--port 8780]              → WebGUI + REST API
//   thanos --info                             → motor/DB bilgisi
// Seçenekler:
//   --json            JSON çıktı
//   --deep            Hardcore tarama (tam-dosya imza arama — yavaş, FP riskli)
//   --mode <M>        tarama modu: normal | deep | hardcore (PackiD/neoz semantiği)
//   --sigdb <yol>     imza DB (varsayılan: signatures/peid_master.sig)
//   --rules <yol>     kural dosyası (varsayılan: signatures/thanos_rules.conf)
//   --port <N>        HTTP temel portu (doluysa otomatik artar)
// ============================================================================
#include "fusion.hpp"
#include "heuristics.hpp"
#include "analyzer.hpp"
#include "jsonw.hpp"
#include "httpserver.hpp"
#include "sss_engine.hpp"

namespace thanos { namespace sssselftest { int run(); } }

namespace thanos {
int runDiff(const std::string& a, const std::string& b);
int runGenSig(const std::vector<std::string>& paths);
// AVENGERS: binscope YARA kural sentezi (analyzer.rs:1836-1952)
int runGenYara(const std::string& path);
}
#include <cstdio>
#include <thread>
#include <chrono>
#include <cstring>
#include <sys/stat.h>

using namespace thanos;

static void printReport(const ScanResult& r) {
    printf("\n\033[1mTHANOS_PLUS_HARDCORE_FULL_C++ v5.0\033[0m — %s\n", r.fileName.c_str());
    printf("  Biçim  : %s (%s)%s%s\n", r.fmt.c_str(), r.bin.arch.c_str(),
           r.bin.isDotNet ? " [.NET]" : "", r.bin.isDLL ? " [DLL]" : "");
    printf("  Boyut  : %zu bayt   SHA256: %s\n", r.fileSize, r.sha256.c_str());
    if (!r.bin.imphash.empty()) printf("  imphash: %s\n", r.bin.imphash.c_str());
    if (!r.bin.error.empty()) printf("  Uyarı  : %s\n", r.bin.error.c_str());
    const char* vcol = r.verdict == Verdict::PACKED ? "\033[31m" : r.verdict == Verdict::SUSPICIOUS ? "\033[33m" : "\033[32m";
    printf("  KARAR  : %s%s\033[0m — %s\n", vcol, verdictStr(r.verdict), r.summary.c_str());
    if (!r.family.empty() && r.verdict != Verdict::CLEAN) {
        printf("  Aile   : %s%s\n", r.family.c_str(),
               r.familyCandidates.empty() ? "" : ("  (adaylar: " + r.familyCandidates + ")").c_str());
    }
    printf("  Risk   : %d/100 (binscope modeli)\n", r.riskScore);
    printf("  Süre   : %.1f ms\n", r.ms);

    static const char* STONEN[] = {"T — Tespit İmzaları (PEiD Master v3)", "H — Heuristik Yapı Analizi",
                                   "A — Entropi & İstatistik", "N — Nitelik & Metadata",
                                   "S — Sorgu Kuralları (ThanosRules)",
                                   "T+ — Import-Hash Kimliği (NFD/DosX)", "H+ — DosX Derin Sezgisel (DIE .sg)",
                                   "Ω — GOD MOD SSS TIER (DEEP 24 kategori)"};
    const EngineResult* engs[8] = {&r.eSig, &r.eHeur, &r.eEnt, &r.eMeta, &r.eRules,
                                   &r.eImpHash, &r.eDosX, &r.eSssView};
    for (int i = 0; i < 8; ++i) {
        const auto& e = *engs[i];
        const char* ec = e.verdict == Verdict::PACKED ? "\033[31m" : e.verdict == Verdict::SUSPICIOUS ? "\033[33m"
                        : e.verdict == Verdict::CLEAN ? "\033[32m" : "\033[90m";
        printf("  [%c] %-38s : %s%-10s\033[0m skor=%-3d %.1fms", e.stone, STONEN[i], ec, verdictStr(e.verdict), e.score, e.ms);
        if (!e.matches.empty()) printf("  (%zu eşleşme)", e.matches.size());
        if (!e.findings.empty()) printf("  (%zu bulgu)", e.findings.size());
        printf("\n");
        for (const auto& m : e.matches) {
            printf("       * %s%s%s  (%s, güven %%%d)\n",
                   "\033[36m", m.name.substr(0, 70).c_str(), "\033[0m", m.detail.c_str(), (int)m.confidence);
        }
        for (const auto& f : e.findings) {
            const char* fc = f.sev == Sev::CRITICAL || f.sev == Sev::HIGH ? "\033[31m" : f.sev == Sev::MEDIUM ? "\033[33m" : "\033[90m";
            printf("       %s•[%s]%s %s — %s\n", fc, sevStr(f.sev), "\033[0m", f.title.c_str(), f.detail.c_str());
            if (!f.source.empty()) printf("         (kaynak: %s)\n", f.source.c_str());
        }
    }
    // HARDCORE: IOC + anti-analizi işaretleyicileri
    if (!r.iocFindings.empty()) {
        printf("  IOC dizeleri (%zu):\n", r.iocFindings.size());
        for (size_t i = 0; i < r.iocFindings.size() && i < 8; ++i)
            printf("       • [%s] %s\n", r.iocFindings[i].family.c_str(), r.iocFindings[i].detail.c_str());
        if (r.iocFindings.size() > 8) printf("       … +%zu\n", r.iocFindings.size() - 8);
    }
    if (!r.antiFindings.empty()) {
        printf("  Anti-analizi işaretleyicileri (%zu, bilgi):\n", r.antiFindings.size());
        for (size_t i = 0; i < r.antiFindings.size() && i < 8; ++i)
            printf("       • %s\n", r.antiFindings[i].detail.c_str());
    }
    // bölüm tablosu
    if (!r.bin.sections.empty()) {
        printf("  Bölümler:\n");
        for (const auto& s : r.bin.sections) {
            std::string flags;
            if (s.peRead) flags += "R"; if (s.peWrite) flags += "W"; if (s.peExec) flags += "X";
            char ent[16] = "  -  ";
            if (s.entropy >= 0) snprintf(ent, sizeof ent, "%.3f", s.entropy);
            printf("       %-16s %s  %-10s vsize=%-8llu raw=%-8llu %s\n",
                   s.name.substr(0, 16).c_str(), ent, flags.c_str(),
                   (unsigned long long)s.vsize, (unsigned long long)s.rawsize,
                   s.truncated ? "(kesik)" : "");
        }
    }
    printf("\n");
}

// argv[0]'ın dizinine göre imza/kural yollarını çözümle (Windows çift-tıklama desteği)
static void resolveAssetPaths(std::string& sigdb, std::string& rules, const char* argv0) {
    auto tryPath = [](const std::string& p) { FILE* f = fopen(p.c_str(), "rb"); if (f) { fclose(f); return true; } return false; };
    std::string exeDir = ".";
    if (argv0) {
        std::string a = argv0;
        size_t s = a.find_last_of("/\\");
        if (s != std::string::npos) exeDir = a.substr(0, s);
    }
    if (!tryPath(sigdb)) {
        std::string alt = exeDir + "/signatures/" + (sigdb.find('/') != std::string::npos ? sigdb.substr(sigdb.find_last_of('/') + 1) : sigdb);
        if (tryPath(alt)) sigdb = alt;
        else { alt = "./signatures/" + (sigdb.find('/') != std::string::npos ? sigdb.substr(sigdb.find_last_of('/') + 1) : sigdb); if (tryPath(alt)) sigdb = alt; }
    }
    if (!tryPath(rules)) {
        std::string alt = exeDir + "/signatures/" + (rules.find('/') != std::string::npos ? rules.substr(rules.find_last_of('/') + 1) : rules);
        if (tryPath(alt)) rules = alt;
        else { alt = "./signatures/" + (rules.find('/') != std::string::npos ? rules.substr(rules.find_last_of('/') + 1) : rules); if (tryPath(alt)) rules = alt; }
    }
}

int main(int argc, char** argv) {
    Thanos::Config cfg;
    bool json = false, serve = false, info = false;
    bool diffMode = false, genSig = false, genYara = false;
    std::string diffOther;
    int basePort = 8780;
    std::vector<std::string> targets;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--json") json = true;
        else if (a == "--deep") cfg.deepScan = true;               // geri uyumlu: Hardcore
        else if (a == "--hardcore") cfg.mode = ScanMode::HARDCORE;
        else if (a == "--mode" && i + 1 < argc) {
            std::string m = argv[++i];
            if (m == "deep") cfg.mode = ScanMode::DEEP;
            else if (m == "hardcore") cfg.mode = ScanMode::HARDCORE;
            else if (m == "normal") cfg.mode = ScanMode::NORMAL;
            else { fprintf(stderr, "--mode: normal|deep|hardcore\n"); return 1; }
        }
        else if (a == "--serve") serve = true;
        else if (a == "--info") info = true;
        else if (a == "--sigdb" && i + 1 < argc) cfg.sigdb = argv[++i];
        else if (a == "--rules" && i + 1 < argc) cfg.rules = argv[++i];
        else if (a == "--port" && i + 1 < argc) basePort = atoi(argv[++i]);
        else if (a == "--diff" && i + 1 < argc) { diffMode = true; diffOther = argv[++i]; }
        else if (a == "--gen-sig") genSig = true;
        else if (a == "--gen-yara") genYara = true;
        else if (a == "-h" || a == "--help") {
            printf("THANOS_PLUS_HARDCORE_FULL_C++ (AVENGERS_PLUS_HARDCORE) — Kullanım:\n");
            printf("  thanos [seçenekler] <dosya|dizin>...           tarama\n");
            printf("  thanos --diff <A> <B>                           Spinel yapısal-diff (histogram/blok/bölüm)\n");
            printf("  thanos --gen-sig <dosya1> <dosya2> [...]        packing-box imza üretimi (EP LCP)\n");
            printf("  thanos --gen-yara <dosya>                       binscope YARA kural sentezi (IOC skorlu)\n");
            printf("  thanos sss <dosya>...                           GOD MOD SSS TIER raporu (DEEP 24 kategori)\n");
            printf("Seçenekler:\n");
            printf("  --json | --deep | --mode normal|deep|hardcore | --sigdb YOL | --rules YOL\n");
            printf("  --port N | --serve | --info\n");
            return 0;
        }
        else targets.push_back(a);
    }

    Thanos core;
    resolveAssetPaths(cfg.sigdb, cfg.rules, argc ? argv[0] : nullptr);
    resolveAssetPaths(cfg.fmtSigdb, cfg.rules, argc ? argv[0] : nullptr);
    resolveAssetPaths(cfg.cryptoSigdb, cfg.rules, argc ? argv[0] : nullptr);
    resolveAssetPaths(cfg.harvestSigdb, cfg.rules, argc ? argv[0] : nullptr);
    std::string err;
    if (!core.init(cfg, &err)) {
        // imza DB yanında aranabilir: exe'nin kendi dizini
        fprintf(stderr, "HATA: %s\n", err.c_str());
        return 2;
    }
    if (info) {
        printf("THANOS_PLUS_HARDCORE_FULL_C++ — AVENGERS_PLUS_HARDCORE (v5.0 bulucu + DEV_PLUS v2.0)\n");
        printf("  İmza DB   : %s (%zu imza; ELF %zu, Mach-O %zu)\n", cfg.sigdb.c_str(),
               core.sigCount(), core.sigElfCount(), core.sigMachCount());
        printf("  Kripto DB : %s (%zu kripto sabit)\n", cfg.cryptoSigdb.c_str(), core.cryptoCount());
        printf("  Kurallar  : %s (%zu kural)\n", cfg.rules.c_str(), core.ruleCount());
        printf("  Motorlar  : T(İmza) T+(ImportHash) H(Heuristik) H+(DosX) A(Entropi)\n"
               "              N(Metadata+Go/Rust) S(Kurallar) + O(Füzyon+Risk)\n");
        printf("  Modlar    : normal (EP) | deep (EP+bölüm) | hardcore (EP+bölüm+tüm dosya)\n");
        printf("  GOD MOD SSS TIER v5.0: %zu bilgi noktası (DEEP 24 kategori / 70.866 depo TAM SÜPÜRME)\n",
               SssEngine::knowledgePointCount());
        printf("    └ hasat katmanı: %zu imza + %zu belirteç (her satır ≥2 depo teyitli)\n",
               SssEngine::harvestSigCount(), SssEngine::harvestNameCount());
        printf("  Ek araçlar: --diff (Spinel TAM port), --gen-sig (packing-box EP LCP), --gen-yara (binscope sentez), sss (GOD MOD)\n");
        return 0;
    }
    if (serve) {
        HttpServer srv(&core);
        int p = srv.start(basePort);
        if (p < 0) { fprintf(stderr, "HATA: %d-%d portları bağlanamadı\n", basePort, basePort + 49); return 3; }
        printf("[THANOS] Çıkmak için Ctrl+C\n");
        fflush(stdout);
        while (true) { std::this_thread::sleep_for(std::chrono::seconds(3600)); }
    }
    // ---- THANOS_PLUS_HARDCORE: Spinel yapısal-diff modu (diff.zig) ----
    if (diffMode) {
        if (targets.empty()) { fprintf(stderr, "--diff <A> <B> gerekir\n"); return 1; }
        return runDiff(targets[0], diffOther);
    }
    // ---- THANOS_PLUS_HARDCORE: packing-box imza üretimi (find_ep_only_signature) ----
    if (genSig) {
        if (targets.size() < 2) { fprintf(stderr, "--gen-sig <dosya1> <dosya2> [...] — en az 2 dosya\n"); return 1; }
        return runGenSig(targets);
    }
    // ---- AVENGERS: binscope YARA sentez modu ----
    if (genYara) {
        if (targets.empty()) { fprintf(stderr, "--gen-yara <dosya>\n"); return 1; }
        return runGenYara(targets[0]);
    }
    // ---- THANOS v5.0 GOD MOD SSS TIER: bağımsız sss raporu ----
    if (!targets.empty() && targets[0] == "sss") {
        if (targets.size() >= 2 && targets[1] == "--selftest") return sssselftest::run();
        if (targets.size() < 2) { fprintf(stderr, "Kullanım: thanos sss <dosya>... | thanos sss --selftest\n"); return 1; }
        for (size_t i = 1; i < targets.size(); ++i) {
            Bytes data;
            if (!loadFile(targets[i], data)) { fprintf(stderr, "HATA: okunamadı: %s\n", targets[i].c_str()); return 2; }
            SssEngine eng;
            SssResult r = eng.run(data, targets[i]);
            printf("%s", sssReportText(r, targets[i]).c_str());
            fflush(stdout);
        }
        return 0;
    }
    if (targets.empty()) {
        fprintf(stderr, "Kullanım: thanos [--json] [--deep] [--serve] <dosya|dizin>... | thanos sss <dosya>\n");
        return 1;
    }
    int exitCode = 0;
    for (const auto& t : targets) {
        struct stat st{};
        if (stat(t.c_str(), &st) == 0 && (st.st_mode & S_IFDIR)) {
            // dizin tara
            std::string cmd = "ls -1 " + t;
            FILE* pipe = popen(cmd.c_str(), "r");   // basit dizin listeleme (POSIX)
            if (!pipe) { fprintf(stderr, "dizin okunamadı: %s\n", t.c_str()); continue; }
            char line[1024];
            while (fgets(line, sizeof line, pipe)) {
                std::string fn(line); while (!fn.empty() && (fn.back()=='\n'||fn.back()=='\r')) fn.pop_back();
                std::string full = t + (t.back()=='/' ? "" : "/") + fn;
                struct stat st2{};
                if (stat(full.c_str(), &st2) == 0 && (st2.st_mode & S_IFREG)) {
                    ScanResult r = core.scanFile(full);
                    if (json) { printf("%s\n", scanResultJson(r).c_str()); continue; }
                    if (!r.error.empty()) { fprintf(stderr, "HATA: %s\n", r.error.c_str()); continue; }
                    printf("%-9s %-28s %s\n", verdictStr(r.verdict),
                           (r.family.empty() ? "-" : r.family).c_str(), fn.c_str());
                    exitCode = r.verdict == Verdict::PACKED ? 1 : exitCode;
                }
            }
            pclose(pipe);
        } else {
            EntropyDetail ed;
            ScanResult r = core.scanFile(t, &ed);
            if (json) { printf("%s\n", scanResultJson(r, &ed).c_str()); return r.error.empty() ? 0 : 2; }
            if (!r.error.empty()) { fprintf(stderr, "HATA: %s\n", r.error.c_str()); return 2; }
            printReport(r);
            exitCode = r.verdict == Verdict::PACKED ? 1 : exitCode;
        }
    }
    return exitCode;
}
