// ============================================================================
// pipe_main.cpp — "thanos_pipe" — THANOS_PLUS_HARDCORE_FULL_C++ veri hattı
//
// Tek C++ ikilisi, 8 alt komut — Python'sız tam üretim hattı:
//   thanos_pipe die-ep        DIE .sg compareEP çıkarımı        (extract_die_ep.py portu)
//   thanos_pipe merge-userdb  22 kaynak master DB birleştirme    (merge_userdb.py portu)
//   thanos_pipe extract       95-depo varlık çıkarma             (hardcore_extract.py portu)
//   thanos_pipe gen-inc       .inc tablo üretimi                 (hardcore_gen_inc.py portu)
//   thanos_pipe embed-web     WebGUI gömme                       (embed_web.py portu)
//   thanos_pipe make-tests    test varlıkları (v2 + HARDCORE)    (make_test_pes.py + make_hardcore_tests.py portu)
//   thanos_pipe all           sırayla hepsi (die-ep → merge → extract → gen-inc → embed-web)
//   thanos_pipe jsoncheck     JSON doğrulama (test paketi için; python3 -c json.load karşılığı)
//
// Varsayılanlar ortam değişkenleriyle veya bayraklarla ezilebilir:
//   THANOS_DEV=<95 depo kökü>  THANOS_DIE=<taze DIE klonu>  THANOS_SPEC=<SpecAbstract>
// ============================================================================
#include "pipe_util.hpp"
#include "pjson.hpp"
#include <cstring>

using namespace pu;

int dieEpMain(int argc, char** argv);
int malwareYaraMain(int argc, char** argv);   // AVENGERS: malware_analisys.yar → .inc
// ^ die_ep.cpp içinde 'namespace die_ep { int run(...) }' — buraya sarmalayıcı

namespace die_ep       { int run(const std::string& dev, const std::string& master, const std::string& out); }
namespace merge_userdb { int run(const std::string& dev, const std::string& thanos, const std::string& yaraZip); }
namespace extract      { int run(const std::string& dev, const std::string& freshDie, const std::string& spec, const std::string& out, const std::string& nfdFile); }
namespace gen_inc      { int run(const std::string& sigDir); }
namespace embed_web    { int run(const std::string& root); }
namespace make_tests   { int run(const std::string& outDir, bool v2, bool hardcore); }
namespace harvest_build{ int run(const std::string& kb, const std::string& outDir, const std::string& engineSrc); }

// jsoncheck — python3 -c "import json; d=json.load(open(f)); assert ..." karşılığı
//   thanos_pipe jsoncheck F.json [--has K] [--ge K N] [--in-array ARR KEY VAL] [--len K N]
static int jsonCheck(int argc, char** argv) {
    std::string file;
    std::vector<std::pair<std::string, std::string>> has, ge, inArr, len;
    for (int i = 0; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--has" && i + 1 < argc) has.push_back({argv[++i], ""});
        else if (a == "--ge" && i + 2 < argc) { std::string k = argv[++i]; ge.push_back({k, argv[++i]}); }
        else if (a == "--in-array" && i + 3 < argc) { std::string arr = argv[++i], key = argv[++i]; inArr.push_back({arr + "\x1F" + key, argv[++i]}); }
        else if (a == "--len" && i + 2 < argc) { std::string k = argv[++i]; len.push_back({k, argv[++i]}); }
        else if (!a.empty() && a[0] != '-') file = a;
    }
    if (file.empty()) { fprintf(stderr, "jsoncheck <dosya> [--has K] [--ge K N] [--in-array DIZI ANAHTAR DEGER] [--len K N]\n"); return 2; }
    std::string txt;
    if (!readText(file, txt)) { fprintf(stderr, "okunamadi: %s\n", file.c_str()); return 2; }
    pj::Value d;
    std::string err;
    if (!pj::loads(txt, d, &err)) { fprintf(stderr, "GECERSIZ JSON: %s\n", err.c_str()); return 1; }
    for (auto& kv : has) {
        if (!d.has(kv.first)) { fprintf(stderr, "anahtar yok: %s\n", kv.first.c_str()); return 1; }
    }
    for (auto& kv : ge) {
        if (!d.has(kv.first)) { fprintf(stderr, "anahtar yok: %s\n", kv.first.c_str()); return 1; }
        if (d[kv.first].asInt() < strtoll(kv.second.c_str(), nullptr, 10)) {
            fprintf(stderr, "%s = %lld < %s\n", kv.first.c_str(), d[kv.first].asInt(), kv.second.c_str());
            return 1;
        }
    }
    for (auto& kv : len) {
        if (!d.has(kv.first) || !d[kv.first].isArr()) { fprintf(stderr, "dizi yok: %s\n", kv.first.c_str()); return 1; }
        long long want = strtoll(kv.second.c_str(), nullptr, 10);
        if ((long long)d[kv.first].arr->size() != want) {
            fprintf(stderr, "%s uzunluk %zu != %lld\n", kv.first.c_str(), d[kv.first].arr->size(), want);
            return 1;
        }
    }
    for (auto& kv : inArr) {
        size_t sep = kv.first.find('\x1F');
        std::string arr = kv.first.substr(0, sep), key = kv.first.substr(sep + 1);
        const pj::Value& container = d[arr];
        if (!d.has(arr) || (!container.isArr() && !container.isObj())) { fprintf(stderr, "dizi yok: %s\n", arr.c_str()); return 1; }
        bool found = false;
        auto testElem = [&](const pj::Value& e) {
            if (e.isObj() && e.has(key) && e[key].isStr() && e[key].asString() == kv.second) found = true;
        };
        if (container.isArr()) { for (const auto& e : *container.arr) testElem(e); }
        else { for (const auto& kv2 : *container.obj) testElem(kv2.second); }
        // nesne anahtarı olarak da arama ('T+' in d['engines'] Python semantiği)
        if (!found && container.isObj() && container.has(kv.second)) found = true;
        if (!found) { fprintf(stderr, "%s icinde %s=%s yok\n", arr.c_str(), key.c_str(), kv.second.c_str()); return 1; }
    }
    return 0;
}

static void usage() {
    printf(
    "THANOS_PIPE — THANOS_PLUS_HARDCORE_FULL_C++ veri hatti (sifir Python)\n"
    "Kullanim:\n"
    "  thanos_pipe die-ep [--dev D] [--master F] [--out F]\n"
    "  thanos_pipe merge-userdb [--dev D] [--thanos D] [--yara-zip F]\n"
    "  thanos_pipe extract [--dev D] [--die D] [--spec D] [--out D] [--nfd F]\n"
    "  thanos_pipe gen-inc [--sig D]\n"
    "  thanos_pipe harvest-build [--kb D] [--out D] [--engine-src F]\n"
    "  thanos_pipe embed-web [--root D]\n"
    "  thanos_pipe make-tests [--out D] [--v2] [--hardcore]\n"
    "  thanos_pipe all [--dev D] [--die D] [--spec D] [--root D]\n"
    "  thanos_pipe jsoncheck <f.json> [--has K] [--ge K N] [--in-array A K V] [--len K N]\n"
    "Ortam: THANOS_DEV, THANOS_DIE, THANOS_SPEC, THANOS_ROOT (kok dizin)\n");
}

int main(int argc, char** argv) {
    if (argc < 2) { usage(); return 1; }
    std::string cmd = argv[1];

    // jsoncheck kendi bayraklarını ayrıştırır — genel döngüden ÖNCE ele al
    if (cmd == "jsoncheck") return jsonCheck(argc - 2, argv + 2);
    // AVENGERS: kötücül-aile tablosu üretimi (malware_analisys.yar → .inc)
    if (cmd == "malware-yara") return malwareYaraMain(argc - 1, argv + 1);

    // ortam / bayrak çözümleme
    auto env = [](const char* k, const std::string& def) {
        const char* v = getenv(k);
        return v ? std::string(v) : def;
    };
    std::string root = env("THANOS_ROOT", ".");
    std::string devDefault = env("THANOS_DEV", pathJoin(root, "devrepos"));
    std::string dieDefault = env("THANOS_DIE", pathJoin(root, "die_src"));
    std::string specDefault = env("THANOS_SPEC", pathJoin(root, "specabstract"));

    std::string dev = devDefault, die = dieDefault, spec = specDefault;
    std::string master, out, sig, thanosDir, yaraZip, nfdFile, testsOut = "/tmp/thanos_plus_tests";
    std::string kb, engineSrc;
    bool v2 = false, hardcore = false;

    for (int i = 2; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&](const char* what) -> std::string {
            if (i + 1 >= argc) { fprintf(stderr, "%s degeri eksik\n", what); exit(2); }
            return argv[++i];
        };
        if (a == "--dev") dev = next("--dev");
        else if (a == "--die") die = next("--die");
        else if (a == "--spec") spec = next("--spec");
        else if (a == "--root") root = next("--root");
        else if (a == "--kb") kb = next("--kb");
        else if (a == "--engine-src") engineSrc = next("--engine-src");
        else if (a == "--master") master = next("--master");
        else if (a == "--out") out = next("--out");
        else if (a == "--sig") sig = next("--sig");
        else if (a == "--thanos") thanosDir = next("--thanos");
        else if (a == "--yara-zip") yaraZip = next("--yara-zip");
        else if (a == "--nfd") nfdFile = next("--nfd");
        else if (a == "--tests-out") testsOut = next("--tests-out");
        else if (a == "--v2") v2 = true;
        else if (a == "--hardcore") hardcore = true;
        else { fprintf(stderr, "bilinmeyen bayrak: %s\n", a.c_str()); usage(); return 2; }
    }

    if (cmd == "die-ep") {
        if (master.empty()) master = pathJoin(root, "signatures/peid_master.sig");
        if (out.empty()) out = pathJoin(root, "signatures/die_ep_sigs.txt");
        return die_ep::run(dev, master, out);
    }
    if (cmd == "merge-userdb") {
        if (thanosDir.empty()) thanosDir = root;
        if (yaraZip.empty()) yaraZip = pathJoin(dev, "K-atc__PEiD/data/rules.zip");
        return merge_userdb::run(dev, thanosDir, yaraZip);
    }
    if (cmd == "extract") {
        if (out.empty()) out = pathJoin(root, "signatures");
        return extract::run(dev, die, spec, out, nfdFile);
    }
    if (cmd == "gen-inc") {
        if (sig.empty()) sig = pathJoin(root, "signatures");
        return gen_inc::run(sig);
    }
    if (cmd == "harvest-build") {
        if (kb.empty()) kb = env("THANOS_HARVEST", pathJoin(root, "../harvest"));
        if (engineSrc.empty()) engineSrc = pathJoin(root, "src/sss_engine.cpp");
        std::string outDir = out.empty() ? pathJoin(root, "signatures") : out;
        return harvest_build::run(kb, outDir, engineSrc);
    }
    if (cmd == "embed-web") return embed_web::run(root);
    if (cmd == "make-tests") {
        if (!v2 && !hardcore) { v2 = hardcore = true; }   // varsayılan: ikisi de
        if (!out.empty()) testsOut = out;                  // --out da kabul edilir
        return make_tests::run(testsOut, v2, hardcore);
    }
    if (cmd == "all") {
        // Tam sıra: die-ep → merge-userdb → extract → gen-inc → harvest-build → embed-web
        printf("=== [1/6] DIE .sg compareEP cikarimi ===\n");
        int r = die_ep::run(dev, pathJoin(root, "signatures/peid_master.sig"),
                            pathJoin(root, "signatures/die_ep_sigs.txt"));
        if (r) return r;
        printf("\n=== [2/6] master DB birlestirme ===\n");
        r = merge_userdb::run(dev, root, pathJoin(dev, "K-atc__PEiD/data/rules.zip"));
        if (r) return r;
        printf("\n=== [3/6] 95-depo varlik cikarma ===\n");
        r = extract::run(dev, die, spec, pathJoin(root, "signatures"), nfdFile);
        if (r) return r;
        printf("\n=== [4/6] .inc tablo uretimi ===\n");
        r = gen_inc::run(pathJoin(root, "signatures"));
        if (r) return r;
        printf("\n=== [5/6] DEEP full-sweep hasat konsolidasyonu ===\n");
        r = harvest_build::run(kb.empty() ? env("THANOS_HARVEST", pathJoin(root, "../harvest")) : kb,
                               pathJoin(root, "signatures"), pathJoin(root, "src/sss_engine.cpp"));
        if (r) return r;
        printf("\n=== [6/6] WebGUI gomme ===\n");
        r = embed_web::run(root);
        if (r) return r;
        printf("\nTAMAMINDE: imzalar + tablolar + hasat + web varliklari saf C++ hattiyla uretildi.\n");
        return 0;
    }
    usage();
    return 1;
}
