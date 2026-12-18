// ============================================================================
// PackerFinderGOD — cli/main.cpp
// Tek ikili CLI: pfgod <komut> [seçenekler]
//   scan <dosya|dizin> [--json] [--deep] [--no-tls] [--unpack]
//   db info | db validate
//   selftest [--asan]        (sentetik + bozuk girdi füzesi; kendi kendini dener)
//   version
// Çıkış kodu: 0=temiz/BULUNAMADI, 1=tespit, 2=hata, 3=kullanım hatası
// ============================================================================
#include "engines/scanner.hpp"
#include "engines/unpacker.hpp"
#include "core/verdicts.hpp"
#include "core/evidence.hpp"
#include "sig/sigengine.hpp"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <filesystem>

namespace pfg {
int selftestMain(bool verbose);   // tests/selftest.cpp
static const char* VERSION = "1.1.1";
}

static void usage() {
    fprintf(stderr,
        "pfgod — PackerFinderGOD v1.1.1 (packer/protector tespit + statik açma)\n"
        "  pfgod scan <dosya|dizin> [--json] [--deep] [--no-tls] [--unpack] [--outdir DIR] [--sigdir DIR]\n"
        "      --unpack : gerçek boru hattı — UPX-PE/UPX-ELF/PyInstaller/crypt-pe açıp\n"
        "                 <dosya>.unpacked/ altına YAZAR ve doğrular (yalnız tek dosya)\n"
        "      --outdir : çıktı dizini (varsayılan: <dosya>.unpacked)\n"
        "  pfgod db info | db validate\n"
        "  pfgod selftest [-v]\n"
        "  pfgod version\n");
}

int main(int argc, char** argv) {
    using namespace pfg;
    if (argc < 2) { usage(); return 3; }
    std::string cmd = argv[1];

    if (cmd == "version") {
        printf("PackerFinderGOD %s — birlesik motor (DEV_PLUS + MVPALGORITHM + "
               "MVP_GOD_SSS_TIER_PACKER_FINDER, denetim duzeltmeleriyle)\n"
               "  [v1.1.1] --unpack GERCEK boru hatti: UPX-PE (upx -d bayt-ozdesi, "
               "oracle 24/24) + UPX-ELF + PyInstaller + crypt-pe\n", VERSION);
        return 0;
    }
    if (cmd == "selftest") {
        bool v = false;
        for (int i = 2; i < argc; i++) if (!strcmp(argv[i], "-v") || !strcmp(argv[i], "--verbose")) v = true;
        return selftestMain(v);
    }
    if (cmd == "db") {
        if (argc < 3) { usage(); return 3; }
        std::string sub = argv[2];
        std::string dir = resolveSigDir("");
        if (sub == "info") {
            if (dir.empty()) { printf("imza dizini bulunamadi (PFGOD_SIG_DIR?)\n"); return 2; }
            printf("imza dizini: %s\n", dir.c_str());
            const char* files[] = {"peid_master_v3.sig", "die_fmt_sigs.sig",
                                  "die_ep_sigs.sig", "crypto_constants.sig"};
            for (const char* f : files) {
                sig::SigEngine e;
                int n = e.load(dir + "/" + f);
                const auto& st = e.stats();
                printf("  %-24s %-5d kayit  (EP %d, bolum %d, tam %d | elf %d, macho %d)\n",
                       f, n, st.ep, st.sec, st.full, st.elf, st.macho);
            }
            return 0;
        }
        if (sub == "validate") {
            if (dir.empty()) { printf("imza dizini bulunamadi\n"); return 2; }
            int bad = 0;
            const char* files[] = {"peid_master_v3.sig", "die_fmt_sigs.sig",
                                   "die_ep_sigs.sig", "crypto_constants.sig"};
            for (const char* f : files) {
                sig::SigEngine e;
                e.load(dir + "/" + f);
                const auto& st = e.stats();
                printf("  %-24s yuklenen %d | RED: kisa-somut %d, bozuk-token %d, "
                       "bilinmeyen-format-kapisi %d, bos %d\n",
                       f, st.loaded, st.rejectedShortConcrete, st.rejectedBadToken,
                       st.rejectedUnknownFmtGate, st.rejectedEmptyAfterTrim);
                bad += st.rejectedUnknownFmtGate;
            }
            printf("  not: bilinmeyen '; format = x' kapili kayitlar sessizce GECMEMEK "
                   "uzere reddedilir (DEV_PLUS hatasinin duzeltmesi)\n");
            return bad ? 1 : 0;
        }
        usage(); return 3;
    }
    if (cmd == "scan") {
        if (argc < 3) { usage(); return 3; }
        ScanOptions opt;
        std::string target;
        std::string outDir;                       // [v1.1.0] --unpack çıktı dizini
        for (int i = 2; i < argc; i++) {
            std::string a = argv[i];
            if (a == "--json") opt.withJson = true;
            else if (a == "--deep") opt.deep = true;
            else if (a == "--no-tls") opt.withTls = false;
            else if (a == "--unpack") opt.unpack = true;
            else if (a == "--outdir" && i + 1 < argc) outDir = argv[++i];
            else if (a == "--sigdir" && i + 1 < argc) opt.sigDir = argv[++i];
            else target = a;
        }
        if (target.empty()) { usage(); return 3; }

        namespace fs = std::filesystem;
        std::error_code ec;
        if (fs::is_directory(target, ec)) {
            if (opt.unpack) {
                // DÜRÜST SINIR: dizin taramasıyla --unpack birleşmez —
                // her dosyaya çıktı üretmek sessiz disk dolgusu olur
                fprintf(stderr, "--unpack yalnız tek dosya taramasında desteklenir; "
                        "dizin modunda dosyaları tek tek verin.\n");
                return 3;
            }
            auto rows = scanDir(target, opt);
            int detected = 0;
            printf("%-6s %-28s %-24s %s\n", "KARAR", "AILE", "BICIM", "DOSYA");
            for (const auto& rw : rows) {
                printf("%-6s %-28s %-24s %s\n", rw.verdict.c_str(),
                       rw.family.c_str(), rw.fileType.c_str(), rw.path.c_str());
                if (rw.verdict == "DETECTED" || rw.verdict == "PROBABLE") detected++;
            }
            printf("\n%d dosya, %d tespit\n", (int)rows.size(), detected);
            return detected ? 1 : 0;
        }
        DetectionReport rep = scanFile(target, opt);
        std::string unpackJson;
        if (opt.unpack) {
            // [v1.1.0] GERÇEK boru hattı: tarama kanıtlarını tetik ipucu olarak
            // geçir (aplib-probe), çıktıları diske yaz, dürüst modül raporu bas
            if (outDir.empty())
                outDir = target + ".unpacked";
            UnpackReport up = runUnpackPipeline(target, outDir, &rep);
            unpackJson = unpackReportToJson(up);
            if (opt.withJson) {
                printf("%s\n", reportToJson(rep, unpackJson).c_str());
            } else {
                printf("%s", reportToText(rep).c_str());
                printf("%s", unpackReportToText(up).c_str());
            }
        } else if (opt.withJson) {
            printf("%s\n", reportToJson(rep).c_str());
        } else {
            printf("%s", reportToText(rep).c_str());
        }
        if (rep.verdict == Verdict::ERROR || rep.verdict == Verdict::UNSUPPORTED) return 2;
        if (rep.verdict == Verdict::DETECTED || rep.verdict == Verdict::PROBABLE) return 1;
        return 0;
    }
    usage();
    return 3;
}
