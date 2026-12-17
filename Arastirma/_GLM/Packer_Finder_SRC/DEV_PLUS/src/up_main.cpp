// ============================================================================
// DEV_PLUS — up_main.cpp — thanos_up CLI'si
// THANOS_PLUS_HARDCORE_FULL_CPP — AVENGERS_PLUS_HARDCORE (v2.0)
//   bulucu (v5.0) + plan + envanter + GERÇEK statik açma + DEŞİFRE + CARVE
//   (95-depo satır-satır denetiminin tamamlanmış bütünleşik algoritma seti)
// ============================================================================
#include "fusion.hpp"
#include "analyzer.hpp"
#include "jsonw.hpp"
#include "sss_engine.hpp"
#include "up_engine.hpp"
#include "up_crypt.hpp"
#include "up_carve.hpp"
#include "up_gm_formats.hpp"
#include <memory>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>
#include <filesystem>

namespace thanos { namespace sssselftest { int run(); } }

using namespace thanos;
using namespace thanos::up;

// ---- GOD MOD köprüleri (gm ad-alanı basitleştirmesi)
static bool dex_repair_wrap(Bytes& dex) { return up::gm::dex_repair(dex); }
static std::string android_packer_wrap(const uint8_t* d, size_t n) { return up::gm::android_packer_from_dex(d, n); }
struct JsDetW { const char* engine; const char* detail; int conf; };
static std::vector<JsDetW> gmjs_detect_wrap(const uint8_t* d, size_t n);
struct JsDeobfW { bool ok = false; std::string engine, detail; size_t decodedCalls = 0; std::string output; };
static JsDeobfW gmjs_deobf_wrap(const uint8_t* d, size_t n);

static void usage() {
    printf("THANOS_PLUS_HARDCORE_FULL_CPP — AVENGERS_PLUS_HARDCORE (DEV_PLUS v2.0)\n");
    printf("Bulucu (v5.0, değişmedi) + UNPACK motoru + 95-depo forensiği:\n");
    printf("  thanos_up <komut> ...\n");
    printf("Komutlar:\n");
    printf("  sss <dosya>...                  v5.0 bulucu raporu (değişmedi)\n");
    printf("  tarama [seçenekler] <dosya>     v5.0 klasik tarama (olduğu gibi)\n");
    printf("  plan <dosya>                    kademeli plan (satır kanıtlarıyla)\n");
    printf("  envanter [aile|dosya]           araç envanteri (aile/dosya filtreli; boş=tümü)\n");
    printf("  unpack <dosya> [-o DIZIN] [--yontem N]   GERÇEK açma (statik yollar)\n");
    printf("  decrypt <dosya> [-o dosya]      şifreli-PE KPA deşifresi (XOR/ADD/SUB klen 1-20)\n");
    printf("  carve <dosya> [-o DIZIN]        gömülü nesne çıkarma (18+11 magic, boyut çözücülü)\n");
    printf("GOD MOD biçim motorları (796-depo denetimi):\n");
    printf("  a3x <dosya> [-o DIZIN]          AutoIt A3X (EA05/EA06, MT19937/RANROT-B + LZSS)\n");
    printf("  evb <dosya> [-o DIZIN]          Enigma Virtual Box (VFS + aPLib + parçalı)\n");
    printf("  steam <dosya>                   Steam DRM incelemesi (SteamXor/XTEA/AES anahtarları)\n");
    printf("  pyarmor <dosya> <runtime> [-o D] PyArmor v8 statik açma (PY0 + AES-CTR)\n");
    printf("  dex <dosya> [-o DIZIN] [--derin] DEX oyma + onarım (map_list + SHA1/adler)\n");
    printf("  jsdec <dosya>                   JS deobfuscation (obfuscator.io/p.a.c.k.e.r statik)\n");
    printf("  biçim <dosya>                   biçim kimliği (oyun/kurulum/firmware/HBC/CRX3)\n");
    printf("  wxadec <dosya> <wxid> [-o dosya] PC wxapkg AES-256-CBC çözme (V1MMWX)\n");
    printf("  yontemler <dosya>               bu tespit için seçilebilir yöntemler\n");
    printf("  graf                            bilgi grafi istatistikleri\n");
    printf("  ozdenetim                       öz-denetim paketi\n");
    printf("  --serve [--port N]              WebGUI + REST (v5.0)\n");
}

int main(int argc, char** argv) {
    if (argc < 2) { usage(); return 1; }
    std::string cmd = argv[1];

    // ---- v5.0 devralınan komutlar
    if (cmd == "sss") {
        if (argc >= 3 && !strcmp(argv[2], "--selftest")) return sssselftest::run();
        if (argc < 3) { fprintf(stderr, "Kullanım: thanos_up sss <dosya>...\n"); return 1; }
        for (int i = 2; i < argc; ++i) {
            Bytes data;
            if (!loadFile(argv[i], data)) { fprintf(stderr, "HATA: okunamadı: %s\n", argv[i]); return 2; }
            SssEngine eng;
            SssResult r = eng.run(data, argv[i]);
            printf("%s", sssReportText(r, argv[i]).c_str());
            fflush(stdout);
        }
        return 0;
    }
    if (cmd == "tarama" || cmd == "scan") {
        // v5.0 main.cpp'in tarama yolu — core'u burada kur (basit tut)
        Thanos::Config cfg;
        bool json = false;
        std::vector<std::string> targets;
        for (int i = 2; i < argc; ++i) {
            std::string a = argv[i];
            if (a == "--json") json = true;
            else if (a == "--deep") cfg.deepScan = true;
            else if (a == "--hardcore") cfg.mode = ScanMode::HARDCORE;
            else if (a == "--mode" && i + 1 < argc) {
                std::string m = argv[++i];
                if (m == "deep") cfg.mode = ScanMode::DEEP;
                else if (m == "hardcore") cfg.mode = ScanMode::HARDCORE;
            }
            else targets.push_back(a);
        }
        auto tryOpen = [&](const std::string& p, const std::string& d) { return fopen(p.c_str(), "rb") || fopen(d.c_str(), "rb"); };
        (void)tryOpen;
        {
            std::string exeDir = ".";
            std::string a = argv[0] ? argv[0] : "thanos_up";
            size_t s = std::string(a).find_last_of("/\\");
            if (s != std::string::npos) exeDir = std::string(a).substr(0, s);
            auto fix = [&](std::string& p) {
                FILE* f = fopen(p.c_str(), "rb");
                if (f) { fclose(f); return; }
                std::string alt = exeDir + "/signatures/" + p.substr(p.find_last_of('/') + 1);
                FILE* g = fopen(alt.c_str(), "rb");
                if (g) { fclose(g); p = alt; return; }
                alt = "./signatures/" + p.substr(p.find_last_of('/') + 1);
                g = fopen(alt.c_str(), "rb");
                if (g) { fclose(g); p = alt; }
            };
            fix(cfg.sigdb); fix(cfg.rules); fix(cfg.fmtSigdb); fix(cfg.cryptoSigdb); fix(cfg.harvestSigdb);
        }
        Thanos core;
        std::string err;
        if (!core.init(cfg, &err)) { fprintf(stderr, "HATA: %s\n", err.c_str()); return 2; }
        if (targets.empty()) { usage(); return 1; }
        int rc = 0;
        for (const auto& t : targets) {
            ScanResult r = core.scanFile(t);
            if (!r.error.empty()) { fprintf(stderr, "HATA: %s\n", r.error.c_str()); return 2; }
            if (json) { printf("%s\n", scanResultJson(r).c_str()); continue; }
            printf("%-9s %-28s %s — aile: %s\n", verdictStr(r.verdict), t.c_str(),
                   r.summary.c_str(), r.family.c_str());
            rc = r.verdict == Verdict::PACKED ? 1 : rc;
        }
        return rc;
    }

    // ---- DEV_PLUS komutları
    if (cmd == "plan" && argc >= 3) {
        Bytes data;
        if (!loadFile(argv[2], data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        UnpackPlan p = planForFile(data, argv[2]);
        printf("%s", planReportText(p).c_str());
        if (!p.statikYol.empty())
            printf("  → statik yol VAR: thanos_up unpack %s\n", argv[2]);
        return p.valid ? 0 : 1;
    }
    if (cmd == "envanter") {
        std::string arg = argc >= 3 ? argv[2] : "";
        // dosya mı aile mi? dosya ise tespit üzerinden
        struct stat st;
        if (!arg.empty() && stat(arg.c_str(), &st) == 0) {
            Bytes data;
            if (!loadFile(arg, data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
            UnpackPlan p = planForFile(data, arg);
            auto tools = inventoryFor(p.family);
            printf("%s", inventoryReportText(tools, p.family + " (" + arg + ")").c_str());
            return 0;
        }
        auto tools = inventoryFor(arg);
        printf("%s", inventoryReportText(tools, arg).c_str());
        return 0;
    }
    // ================= GOD MOD biçim motorları =================
    if (cmd == "a3x" && argc >= 3) {
        Bytes data;
        if (!loadFile(argv[2], data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        std::string outDir;
        for (int i = 3; i < argc; ++i) if (!strcmp(argv[i], "-o") && i + 1 < argc) outDir = argv[++i];
        gm::A3xResult r;
        bool ok = gm::a3x_extract(data.data(), data.size(), outDir, &r);
        printf("%s: %s\n", ok ? "AÇILDI" : "HATA", ok ? r.detail.c_str() : r.error.c_str());
        printf("  %zu kayıt, %zu dosya yazıldı\n", r.files.size(), r.written);
        for (auto& f : r.files) {
            printf("  %-6s %-40s %8zu bayt%s\n", f.isScript ? "BETİK" : "DOSYA",
                   f.path.substr(0, 40).c_str(), f.data.size(),
                   f.compressed ? " (LZSS çözüldü)" : "");
        }
        return ok ? 0 : 1;
    }
    if (cmd == "evb" && argc >= 3) {
        Bytes data;
        if (!loadFile(argv[2], data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        std::string outDir;
        for (int i = 3; i < argc; ++i) if (!strcmp(argv[i], "-o") && i + 1 < argc) outDir = argv[++i];
        gm::EvbResult r;
        bool ok = gm::evb_extract(data.data(), data.size(), outDir, &r);
        printf("%s: %s\n", ok ? "AÇILDI" : "HATA", ok ? r.detail.c_str() : r.error.c_str());
        printf("  %zu dosya (%zu aPLib ile çözüldü), %zu yazıldı\n",
               r.files.size(), r.decompressed, r.written);
        return ok ? 0 : 1;
    }
    if (cmd == "steam" && argc >= 3) {
        Bytes data;
        if (!loadFile(argv[2], data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        gm::SteamResult r;
        bool ok = gm::steam_unpack(data.data(), data.size(), &r);
        printf("%s\n", ok ? r.detail.c_str() : r.error.c_str());
        if (ok) {
            printf("  appId=%u  OEP=0x%llx  payload=%zu bayt\n", r.appId,
                   (unsigned long long)r.oep, r.payload.size());
        }
        return ok ? 0 : 1;
    }
    if (cmd == "pyarmor" && argc >= 4) {
        Bytes data, rt;
        if (!loadFile(argv[2], data) || !loadFile(argv[3], rt)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        std::string outDir;
        for (int i = 4; i < argc; ++i) if (!strcmp(argv[i], "-o") && i + 1 < argc) outDir = argv[++i];
        gm::PyArmorResult r;
        bool ok = gm::pyarmor_v8_unpack(data.data(), data.size(), rt, outDir, &r);
        printf("%s: %s\n", ok ? "AÇILDI" : "HATA", ok ? r.detail.c_str() : r.error.c_str());
        if (ok) printf("  %zu blob, %zu dosya yazıldı (marshal akışları)\n", r.blobs, r.written);
        return ok ? 0 : 1;
    }
    if (cmd == "dex" && argc >= 3) {
        Bytes data;
        if (!loadFile(argv[2], data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        std::string outDir;
        bool deep = false;
        for (int i = 3; i < argc; ++i) {
            if (!strcmp(argv[i], "-o") && i + 1 < argc) outDir = argv[++i];
            else if (!strcmp(argv[i], "--derin") || !strcmp(argv[i], "--deep")) deep = true;
        }
        std::vector<gm::DexHit> hits;
        gm::dex_carve(data.data(), data.size(), hits, deep);
        printf("DEX oyma: %zu aday\n", hits.size());
        std::error_code ec;
        if (!outDir.empty()) std::filesystem::create_directories(outDir, ec);
        for (size_t i = 0; i < hits.size() && i < 64; ++i) {
            auto& h = hits[i];
            Bytes dex(data.begin() + h.off, data.begin() + h.off + (h.size ? h.size : 0x70));
            if (h.size && dex_repair_wrap(dex))
                printf("  @%-8zu %8zu bayt  %s [ONARILDI]  %s\n", h.off, h.size,
                       h.mapValid ? "map ✓" : "map ✗", android_packer_wrap(data.data() + h.off, data.size() - h.off).c_str());
            else
                printf("  @%-8zu %8zu bayt  %s  %s\n", h.off, h.size,
                       h.mapValid ? "map ✓" : "map ✗", h.note.c_str());
            if (!outDir.empty() && h.size) {
                char nm[64]; snprintf(nm, sizeof nm, "dex_%zu.dex", i);
                FILE* f = fopen((outDir + "/" + nm).c_str(), "wb");
                if (f) { fwrite(dex.data(), 1, dex.size(), f); fclose(f); }
            }
        }
        std::string apkDet;
        if (gm::apk_sigblock(data.data(), data.size(), &apkDet))
            printf("APK imza bloğu: %s\n", apkDet.c_str());
        std::vector<gm::ZipEntry> zes;
        std::string zdet;
        if (gm::zip_parse(data.data(), data.size(), zes, &zdet)) {
            printf("ZIP: %s\n", zdet.c_str());
            size_t dexN = 0, soN = 0;
            for (auto& e : zes) {
                if (e.name.size() > 4 && e.name.compare(e.name.size()-4, 4, ".dex") == 0) ++dexN;
                if (e.name.size() > 3 && e.name.compare(e.name.size()-3, 3, ".so") == 0) ++soN;
            }
            printf("  %zu .dex · %zu .so girdisi\n", dexN, soN);
        }
        return !hits.empty() || !zes.empty() ? 0 : 1;
    }
    if (cmd == "jsdec" && argc >= 3) {
        Bytes data;
        if (!loadFile(argv[2], data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        // tespit tablosu
        for (auto& t : gmjs_detect_wrap(data.data(), data.size()))
            printf("TESPIT %-24s güven=%d  %s\n", t.engine, t.conf, t.detail);
        auto r = gmjs_deobf_wrap(data.data(), data.size());
        if (r.ok) {
            printf("ÇÖZÜM: %s — %s\n", r.engine.c_str(), r.detail.c_str());
            printf("  %zu çağrı çözüldü, çıktı %zu bayt\n", r.decodedCalls, r.output.size());
            for (size_t i = 0; i < r.output.size() && i < 400; ++i) putchar(r.output[i]);
            printf("\n");
        } else printf("statik çözüm yolu yok (tespit tablosuna bakın)\n");
        return r.ok ? 0 : 1;
    }
    // RNC (Rob Northen Compression) — aybe/RNCUnpacker P03 el denetimi
    if (cmd == "rnc" && argc >= 3) {
        Bytes data;
        if (!loadFile(argv[2], data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        gm::RncResult rr;
        if (!gm::rnc_detect(data.data(), data.size(), &rr)) {
            printf("RNC imzası yok (RNC\\x01 / RNC\\x02 bekleniyor)\n");
            return 1;
        }
        printf("TESPIT %s — %s\n", rr.version == 1 ? "RNC v1" : "RNC v2", rr.detail.c_str());
        if (rr.version != 1) { printf("RNC v2 paketleyici algoritması henüz motorda değil (yalnız tespit)\n"); return 0; }
        Bytes out; std::string err;
        if (gm::rnc1_unpack(data.data(), data.size(), out, &err)) {
            printf("AÇILDI: %zu bayt (CRC16 çift doğrulama geçti)\n", out.size());
            const char* of = (argc >= 5 && std::string(argv[3]) == "-o") ? argv[4] : "/tmp/rnc_out.bin";
            FILE* f = fopen(of, "wb");
            if (f) { fwrite(out.data(), 1, out.size(), f); fclose(f); printf("  yazıldı: %s\n", of); }
            return 0;
        }
        printf("AÇMA HATASI: %s\n", err.c_str());
        return 1;
    }
    if ((cmd == "bicim" || cmd == "format") && argc >= 3) {
        Bytes data;
        if (!loadFile(argv[2], data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        printf("== Biçim kimliği (GOD MOD — 796-depo algoritmaları) ==\n");
        std::string det;
        gm::GameResult g;
        if (gm::game_detect(data.data(), data.size(), &g))
            printf("  OYUN   : %s — %s\n", g.family.c_str(), g.detail.c_str());
        gm::FwResult f;
        if (gm::fw_detect(data.data(), data.size(), &f))
            printf("  IOT    : %s — %s\n", f.format.c_str(), f.detail.c_str());
        gm::InnoResult inno;
        if (gm::inno_detect(data.data(), data.size(), &inno))
            printf("  KURULUM: Inno Setup %s (%s) %s\n", inno.version.c_str(), inno.unicode.c_str(), inno.detail.c_str());
        gm::NsisResult nsis;
        if (gm::nsis_detect(data.data(), data.size(), &nsis))
            printf("  KURULUM: NSIS (%s)\n", nsis.detail.c_str());
        gm::IscResult isc;
        if (gm::isc_detect(data.data(), data.size(), &isc))
            printf("  KURULUM: InstallShield CAB %s\n", isc.detail.c_str());
        gm::MsiResult msi;
        if (gm::msi_cfb_detect(data.data(), data.size(), &msi))
            printf("  KURULUM: MSI %s\n", msi.detail.c_str());
        if (gm::inx_detect(data.data(), data.size(), &det))
            printf("  KURULUM: InstallShield InstallScript %s\n", det.c_str());
        gm::HbcResult hbc;
        if (gm::hbc_detect(data.data(), data.size(), &hbc))
            printf("  HERMES : %s (SHA1 altbilgi: %s)\n", hbc.detail.c_str(),
                   hbc.sha1FooterValid ? "doğrulandı" : "yok/hatalı");
        if (gm::bytenode_detect(data.data(), data.size(), &det))
            printf("  NODE   : %s\n", det.c_str());
        if (gm::crx3_detect(data.data(), data.size(), &det))
            printf("  CRX    : %s\n", det.c_str());
        gm::RepkgResult rr;
        if (gm::repkg_detect(data.data(), data.size(), &rr))
            printf("  WALLP. : %s\n", rr.detail.c_str());
        std::string mdet;
        if (gm::mscf_detect(data.data(), data.size(), &mdet))
            printf("  KABIN  : %s\n", mdet.c_str());
        if (gm::avb_detect(data.data(), data.size(), &mdet))
            printf("  ANDROID: %s\n", mdet.c_str());
        if (gm::steam_detect(data.data(), data.size()))
            printf("  STEAM  : Steam DRM (.bind)\n");
        if (gm::a3x_detect(data.data(), data.size()))
            printf("  AUTOIT : A3X imzası\n");
        std::string var;
        if (gm::evb_detect(data.data(), data.size(), &var))
            printf("  EVB    : Enigma Virtual Box (%s)\n", var.c_str());
        if (gm::pyarmor_v8_detect(data.data(), data.size()))
            printf("  PYARMOR: v8 PY0 blob\n");
        if (data.size() >= 8 && memcmp(data.data(), "V1MMWX", 6) == 0)
            printf("  WXAPKG : PC şifreli (V1MMWX) — wxadec <dosya> <wxid> ile çözün\n");
        std::vector<gm::DexHit> dh;
        if (gm::dex_carve(data.data(), data.size(), dh))
            printf("  DEX    : %zu aday (dex komutu ile oyma yapın)\n", dh.size());
        return 0;
    }
    if (cmd == "wxadec" && argc >= 4) {
        Bytes data;
        if (!loadFile(argv[2], data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        std::string out;
        for (int i = 4; i < argc; ++i) if (!strcmp(argv[i], "-o") && i + 1 < argc) out = argv[++i];
        gm::WxaDecryptResult r;
        bool ok = gm::wxapkg_pc_decrypt(data.data(), data.size(), argv[3], &r);
        printf("%s\n", ok ? "ÇÖZÜLDÜ: V1MMWX AES-256-CBC + XOR kuyruk" : r.error.c_str());
        if (ok) {
            if (out.empty()) out = std::string(argv[2]) + ".dec.wxapkg";
            FILE* f = fopen(out.c_str(), "wb");
            if (f) { fwrite(r.plain.data(), 1, r.plain.size(), f); fclose(f); }
            printf("  %zu bayt -> %s (artık unpack ile açılabilir)\n", r.plain.size(), out.c_str());
        }
        return ok ? 0 : 1;
    }
    if (cmd == "unpack" && argc >= 3) {
        Bytes data;
        if (!loadFile(argv[2], data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        std::string outDir;
        int yontem = 0;
        for (int i = 3; i < argc; ++i) {
            if (!strcmp(argv[i], "-o") && i + 1 < argc) outDir = argv[++i];
            else if (!strcmp(argv[i], "--yontem") && i + 1 < argc) yontem = atoi(argv[++i]);
        }
        // tespit + plan (rapor bağlamı)
        UnpackPlan p = planForFile(data, argv[2]);
        if (p.valid) printf("%s", planReportText(p).c_str());
        printf("---- STATIK ACMA ----\n");
        up::StaticResult r = up::tryStaticUnpack(data, argv[2], outDir, yontem);
        if (r.ok) {
            printf("AÇILDI ✓ motor=%s · %s\n", r.engine.c_str(), r.detail.c_str());
            if (r.engine.find("upx") == 0)
                printf("  orijinal dosya: %zu bayt%s\n", r.out.size(),
                       outDir.empty() ? " ( bellekte; -o ile yazdırın)" : " (yazıldı)");
            else
                printf("  %zu girdi çıkarıldı%s\n", r.files,
                       outDir.empty() ? " ( bellekte; -o ile yazdırın)" : (" → " + outDir).c_str());
            return 0;
        }
        printf("statik yol yok — dinamik/devirt planı geçerli (yukarıda)\n");
        if (!r.detail.empty()) printf("  not: %s\n", r.detail.c_str());
        return 1;
    }
    if (cmd == "decrypt" && argc >= 3) {
        Bytes data;
        if (!loadFile(argv[2], data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        std::string outFile;
        for (int i = 3; i < argc; ++i)
            if (!strcmp(argv[i], "-o") && i + 1 < argc) outFile = argv[++i];
        if (outFile.empty()) outFile = std::string(argv[2]) + ".dec";
        CryptResult cr;
        printf("---- ŞİFRELİ-PE DEŞİFRESİ (DIE/DosX KPA: scanBufferForEncryptedPe) ----\n");
        if (cryptpe_decrypt(data.data(), data.size(), &cr)) {
            printf("DEŞİFRE ✓ %s · anahtar uzunluğu %d · %zu bayt\n",
                   cr.algo.c_str(), cr.keyLen, cr.out.size());
            printf("  kanıt: %s\n", cr.detail.c_str());
            FILE* f = fopen(outFile.c_str(), "wb");
            if (f) {
                fwrite(cr.out.data(), 1, cr.out.size(), f);
                fclose(f);
                printf("  yazıldı: %s\n", outFile.c_str());
                // anahtarı da raporla
                printf("  anahtar: ");
                for (uint8_t k : cr.key) printf("%02X ", k);
                printf("\n");
                return 0;
            }
            fprintf(stderr, "HATA: %s yazılamadı\n", outFile.c_str());
            return 2;
        }
        printf("şifreli-PE bulunamadı — %s\n", cr.error.c_str());
        return 1;
    }
    if (cmd == "carve" && argc >= 3) {
        Bytes data;
        if (!loadFile(argv[2], data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        std::string outDir;
        for (int i = 3; i < argc; ++i)
            if (!strcmp(argv[i], "-o") && i + 1 < argc) outDir = argv[++i];
        printf("---- GÖMÜLÜ NESNE ÇIKARMA (entropy-map carve.py + neoz fileinfo) ----\n");
        up::CarveReport rep = up::carve_objects(data.data(), data.size());
        if (rep.objects.empty()) { printf("gömülü nesne bulunamadı\n"); return 1; }
        size_t i = 0;
        for (const auto& o : rep.objects) {
            printf("  [%03zu] @0x%08zx  %-22s %-5s  %zu bayt%s\n", i++, o.offset,
                   o.kind.c_str(), o.ext.c_str(), o.size,
                   o.sizeResolved ? " (çözümlü)" : " (miras)");
        }
        // metin sınıflama (neoz fileinfo.rs:227-481)
        {
            TextClass tc = up::classify_text(data.data(), std::min<size_t>(data.size(), 65536));
            if (tc.isText)
                printf("  kapsayıcı metin: %s %s%s%s\n", tc.encoding.c_str(),
                       tc.lineEndings.c_str(),
                       tc.shebang.empty() ? "" : (" shebang=" + tc.shebang).c_str(),
                       tc.sourceLang.empty() ? "" : (" lang=" + tc.sourceLang).c_str());
        }
        if (!outDir.empty()) {
            size_t written = up::carve_extract(rep, data.data(), data.size(), outDir);
            printf("  %zu nesne → %s\n", written, outDir.c_str());
            return written ? 0 : 1;
        }
        printf("  (çıKARMAK için: -o DIZIN)\n");
        return 0;
    }
    if (cmd == "yontemler" && argc >= 3) {
        Bytes data;
        if (!loadFile(argv[2], data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        UnpackPlan p = planForFile(data, argv[2]);
        printf("%s", planReportText(p).c_str());
        printf("---- YONTEMLER ----\n");
        printf("  1) statik açma (varsa): %s\n",
               p.statikYol.empty() ? "yok" : p.statikYol.c_str());
        printf("  2) dinamik plan: %s\n", p.plantype.c_str());
        printf("  3) devirt: ");
        if (p.plantype.find("devirt") != std::string::npos) printf("tek fonksiyon mümkün\n");
        else if (!p.statikYol.empty()) printf("gerekmez (statik yol tam)\n");
        else printf("aileye göre envanterde listelenir\n");
        auto tools = up::inventoryFor(p.family);
        printf("  seçilebilir araçlar (%zu): ", tools.size());
        for (size_t i = 0; i < tools.size(); ++i) printf("%s%s", i ? ", " : "", tools[i].name.c_str());
        printf("\n");
        return 0;
    }
    if (cmd == "graf") {
        printf("%s", up::graphStatsText().c_str());
        return 0;
    }
    if (cmd == "ozdenetim") {
        int rc = sssselftest::run();
        printf("DEV_PLUS öz-denetim:\n");
        printf("  up_algo: NRV2B/D/E (UCL birebir) + LZMA1 (SDK semantiği) + DEFLATE + UPX filtreleri\n");
        printf("  up_upx : PE32/PE32+ + ELF32/64 — 'upx -d' bayt-özdeş hedefi (oracle testli)\n");
        printf("  up_formats: PyInstaller (5.x LE + 6.x BE cookie) · asar · wxapkg\n");
        printf("  up_crypt: şifreli-PE KPA deşifresi (XOR-XNOR/ADD-SUB/SUB-REV · klen 1-20)\n");
        printf("  up_carve: 18+11 magic gömülü-nesne çıkarma + PNG/ZIP/JPEG boyut çözücüleri\n");
        printf("  aph_forensics: Enigma/VMP2/Arxan/RPCrypt/Nuitka/cx_Freeze/patched-UPX/\n");
        printf("                VB6-PCode/.NET-hedef/lisans/MSBuild/IS-Stored/ELF-derleyici/\n");
        printf("                APK-framework/Android-ELF-koruyucu/Mach-O araç zinciri\n");
        printf("  aph_authenticode: WIN_CERTIFICATE→DER→CMS imzalayan çözümleme\n");
        printf("  aph_floss: FLOSS statik kod çözücü puanlama + Go stack-string\n");
        printf("  bilgi grafi: %s", up::graphStatsText().c_str());
        return rc;
    }
    if (cmd == "-h" || cmd == "--help" || cmd == "help") { usage(); return 0; }
    // v5.0 --serve vb. için main.cpp'e düşürme: kısa bilgi
    if (cmd == "--serve") {
        fprintf(stderr, "WebGUI: DEV_PLUS paketindeki 'thanos' (v5.0) ikilisini kullanın "
                        "(-serve aynı kalır); thanos_up CLI odaklıdır.\n");
        return 1;
    }
    usage();
    return 1;
}


// ---- GOD MOD köprü uygulamaları (up_gm_js.cpp arayüzü)
namespace thanos { namespace up { namespace gmjs {
    struct JsDetect { const char* engine; const char* detail; int conf; };
    std::vector<JsDetect> js_detect(const uint8_t* d, size_t n);
    struct JsDeobfResult { bool ok = false; std::string engine, detail; size_t decodedCalls = 0; std::string output; };
    JsDeobfResult js_deobfuscate(const uint8_t* d, size_t n);
}}}
static std::vector<JsDetW> gmjs_detect_wrap(const uint8_t* d, size_t n) {
    std::vector<JsDetW> out;
    for (auto& t : up::gmjs::js_detect(d, n)) out.push_back({t.engine, t.detail, t.conf});
    return out;
}
static JsDeobfW gmjs_deobf_wrap(const uint8_t* d, size_t n) {
    auto r = up::gmjs::js_deobfuscate(d, n);
    JsDeobfW w; w.ok = r.ok; w.engine = r.engine; w.detail = r.detail;
    w.decodedCalls = r.decodedCalls; w.output = r.output;
    return w;
}
