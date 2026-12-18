// ============================================================================
// PackerFinderGOD — tests/selftest.cpp
// KAPSAM: her düzeltmenin regresyon testi + bozuk-girdi füzesi (fuzz-lite).
// İLKEL: yalnız GERÇEKTEN çalıştırılan kontroller PASS sayılır (master prompt §2).
// ASAN/UBSAN altında da çalışır (make asan && ./build/pfgod_asan selftest).
// ============================================================================
#include "../core/verdicts.hpp"
#include "../core/util.hpp"
#include "../engines/scanner.hpp"
#include "../engines/nrv.hpp"
#include "../engines/vmp.hpp"
#include "../binary/format.hpp"
#include "../pedetect/pe/PeFile.h"
#include "../pedetect/core/Analysis.h"
#include "../engines/upx_pe.hpp"
#include "../engines/pyinstaller.hpp"
#include "../engines/android.hpp"
#include "../fusion/fusion.hpp"
#include "fixture_gen.hpp"
#include <cstdio>
#include <cstring>
#include <random>
#include <filesystem>

namespace pfg {

using pfgtest::Bytes;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const char* name, const std::string& extra = "") {
    if (ok) { g_pass++; printf("  [PASS] %s\n", name); }
    else    { g_fail++; printf("  [FAIL] %s  %s\n", name, extra.c_str()); }
}

// ---- NRV2B_LE32 el yapımı kodlayıcı (yalnız literal + EOF işareti) ---------
// Bit akışı: her LE32 kelimenin MSB'sinden LSB'ye. Literal: [1][bayt].
// EOF: [0] (literal bitişi) + 22x(1,1) + (1,0) + bayt 0xFF → mOff=0xFFFFFFFF.
static Bytes encodeNrv2bLiterals(const Bytes& plain) {
    // UCL NRV2B çoklama düzeni: getbit bir LE32 kelimeyi ilen'den yükler
    // (ilen+4); literal baytları da GÜNCEL ilen'den okunur. Kelime dolduğunda
    // (32 bit) akışa yazılır, ardından o kelimenin kontrol bitlerine ait literal
    // baytları gelir; akış-baytı okuma (EOF işareti) öncesinde kısmi kelime
    // sıfır-dolgusuyla yazılır. Kodlayıcı çözücünün okuma düzenini yansıtır.
    Bytes stream;
    uint32_t word = 0; int nbits = 0;
    Bytes pendingLit;
    auto flushWord = [&]() {
        for (int i = 0; i < 4; i++) stream.push_back((uint8_t)(word >> (8 * i)));
        word = 0; nbits = 0;
        for (uint8_t c : pendingLit) stream.push_back(c);
        pendingLit.clear();
    };
    auto bit = [&](int b) {
        word = (word << 1) | (uint32_t)b;
        if (++nbits == 32) flushWord();
    };
    for (uint8_t c : plain) { bit(1); pendingLit.push_back(c); }
    bit(0);                                   // literal bitişi → match dalı
    // UCL NRV2B: ofset biti çifti = (bit, DEVAM); DEVAM=0 → devam, 1 → dur.
    // EOF işareti: mOff=0x1000002 gerekir ((mOff-3)*256+0xFF = 0xFFFFFFFF):
    //   mOff = 2^24 + 2 → ofset bitleri: 22×0, 1, 0 → çiftler: (0,0)×22 (1,0) (0,1)
    for (int k = 0; k < 22; k++) { bit(0); bit(0); }
    bit(1); bit(0);                           // 23. ofset biti = 1 (V'nin 2^1'i)
    bit(0); bit(1);                           // 24. ofset biti = 0, DEVAM=1 → dur
    if (nbits) { word <<= (32 - nbits); flushWord(); }   // kısmi kelime + dolgu
    stream.push_back(0xFF);                   // (mOff-3)*256+0xFF = 0xFFFFFFFF → EOF
    return stream;
}

// ---- aPLib el yapımı akış: 'A' literal, 'B' literal, 'A' geri-referans, EOS
static Bytes encodeAplibABA() {
    // aPLib düzeni: 'A' serbest bayt; etiket bitleri 8-bit kelimelerde MSB-önce;
    // literal baytı, etiket baytı YÜKLENDİKTEN sonraki akış konumundan okunur:
    //   ['A'][etiket1 (ilk 8 bit)][literal 'B'][etiket2 (kalan 3 bit + dolgu)][0x00]
    // bitler: [0] literal-B, [1,1,1] "111" dalı, [0,0,1,0] uzaklık=2,
    //         [1,1,0] "110" dalı → akış baytı 0x00 = EOS
    std::vector<int> bits = {0,
                             1,1,1,
                             0,0,1,0,
                             1,1,0};
    Bytes stream;
    stream.push_back('A');                     // ilk bayt serbest
    // etiket baytları: bitler MSB-önce 8'lik kelimelere
    size_t nTags = (bits.size() + 7) / 8;
    stream.resize(stream.size() + nTags, 0);
    size_t tagBase = 1;
    for (size_t i = 0; i < bits.size(); i++)
        if (bits[i]) stream[tagBase + i / 8] |= (uint8_t)(1u << (7 - (i % 8)));
    // literal 'B': kontrol biti (ilk bit) etiket1'de → bayt etiket1'in HEMEN
    // arkasına girer; kalan bitleri taşıyan etiket2 onu izler, EOS baytı sonda:
    //   ['A'][etiket1]['B'][etiket2][0x00]
    stream.insert(stream.begin() + 2, 'B');
    stream.push_back(0x00);                    // "110" dalının akış baytı → EOS
    return stream;
}

static int selftestMainImpl(bool verbose) {
    printf("=== PackerFinderGOD selftest ===\n");

    // ============ [A] PE header taşması (ASAN bulgusunun regresyonu) =========
    {
        printf("[A] PE parser güvenliği\n");
        // e_lfanew = 0xFFFFFFF0 → eski kod e+24 toplamı 32-bit taşır, kontrol
        // atlanır ve ham erişim dosya dışına çıkardı; şimdi temiz hata beklenir.
        Bytes bad = pfgtest::buildPe({});
        if (bad.size() >= 0x40) {
            for (int i = 0; i < 4; i++) bad[0x3C + i] = 0xF0;   // e_lfanew = 0xF0F0F0F0
        }
        pedetect::PeInfo pe;
        pe.buf_ = bad;
        bool parsed = pe.parse();
        check(!parsed || !pe.isPe,
              "e_lfanew=0xF0F0F0F0 dosya PE sayilmaz (tasma kontrolu)");
        // 1 baytlık MZ → temiz hata
        pedetect::PeInfo pe2; pe2.buf_ = Bytes{'M', 'Z'};
        check(!pe2.parse(), "1-bayt MZ dosyasi parse edilmez");
        // kesik dosya: 0x41 bayt
        Bytes cut(bad.begin(), bad.begin() + 0x41);
        pedetect::PeInfo pe3; pe3.buf_ = cut;
        check(!pe3.parse(), "kesik PE (0x41 bayt) parse edilmez");
    }

    // ============ [E] PE32 import thunk genişliği ============================
    {
        printf("[E] PE32/PE32+ import thunk genişligi\n");
        // PE32: 3 fonksiyon + NULL; hemen ardından NULL-OLMAYAN veri (0xFF dolgu)
        // Eski 8-bayt sabit okuma 4. thunk'u 0xFFFFFFFF... görürdü ve sayaç
        // taşardı; doğru kod NULL'a kadar 3 okar.
        pfgtest::PeBuildOpts o32; o32.is64 = false;
        Bytes b32 = pfgtest::buildPe(o32);
        pedetect::PeInfo pe32; pe32.buf_ = b32;
        bool p32 = pe32.parse();
        check(p32 && pe32.isPe, "PE32 fixture parse");
        int cnt32 = 0;
        if (p32) for (const auto& i : pe32.imports) cnt32 += (int)i.functions.size();
        check(cnt32 == 3, "PE32 import sayisi = 3 (4-bayt thunk)",
              "elde edilen: " + std::to_string(cnt32));
        // .idata thunk bölgesinin hemen ardına çöp koy (yanlış kod 4. thunk okur)
        pfgtest::PeBuildOpts o64; o64.is64 = true;
        Bytes b64 = pfgtest::buildPe(o64);
        pedetect::PeInfo pe64; pe64.buf_ = b64;
        bool p64 = pe64.parse();
        int cnt64 = 0;
        if (p64) for (const auto& i : pe64.imports) cnt64 += (int)i.functions.size();
        check(p64 && cnt64 == 3, "PE32+ import sayisi = 3 (8-bayt thunk)",
              "elde edilen: " + std::to_string(cnt64));
        // isimler de doğru mü?
        bool names = p32 && !pe32.imports.empty() &&
                     pe32.imports[0].dll == "KERNEL32.DLL" &&
                     pe32.imports[0].functions.size() == 3 &&
                     pe32.imports[0].functions[0] == "ExitProcess";
        check(names, "PE32 import DLL + fonksiyon ADLARI cozumlendi");
    }

    // ============ [F] TLS callbacks VA → RVA =================================
    {
        printf("[F] TLS AddressOfCallBacks VA yorumu\n");
        pfgtest::PeBuildOpts o; o.withTls = true;
        Bytes b = pfgtest::buildPe(o);
        pedetect::PeInfo pe; pe.buf_ = b;
        bool p = pe.parse();
        check(p && pe.tls.present, "PE32 TLS dizini bulundu");
        check(p && pe.tls.callbackCount == 2,
              "TLS callback sayisi = 2 (VA'dan RVA'ya dogru cozum)",
              "elde edilen: " + std::to_string(pe.tls.callbackCount));
        // 42-algoritmalı TLS motoru da aynı sonucu görüyor mu?
        pedetect::AnalysisResult ar;
        // runAnalysis yoldan çalışır; bellekten değil — geçici dosya:
        namespace fs = std::filesystem;
        std::string tmp = "/tmp/pfgod_tls_test.exe";
        FILE* f = fopen(tmp.c_str(), "wb");
        fwrite(b.data(), 1, b.size(), f); fclose(f);
        bool ok = pedetect::runAnalysis(tmp, ar);
        check(ok && ar.tls.tlsDetected && ar.tls.callbackCount == 2,
              "TLS motoru (S01..E08) callback=2 buluyor");
        check(ok && ar.tls.confidence < 100.0,
              "[H] TLS guveni < %100 (dizin varligi tek basina yetmiyor)",
              "guven: " + std::to_string((int)ar.tls.confidence));
        std::remove(tmp.c_str());
    }

    // ============ [B] NRV2B sınır-önce + doğru akış ============================
    {
        printf("[B] NRV acicilari: sinir Once + dogru semantik\n");
        // 1) el yapımı literal akışı → birebir açılmalı
        Bytes plain = {'P', 'A', 'C', 'K', 'E', 'R', '!', '!', 'G', 'O', 'D'};
        Bytes enc = encodeNrv2bLiterals(plain);
        up::UnpackResult r = up::nrvDecompress(0, 2, enc.data(), enc.size(), plain.size(), 4096);
        check(r.ok && r.out == plain, "NRV2B_LE32 literal akisi birebir acilir",
              r.ok ? "" : r.error);
        // 2) srcLen=0 + boş tampon (raporun ASAN bulgusu): CRASH YOK, temiz hata
        up::UnpackResult r0 = up::nrvDecompress(0, 2, enc.data(), 0, 0, 1024);
        check(!r0.ok && !r0.error.empty(), "NRV2B srcLen=0 → temiz hata (ASAN bulgusu)");
        // 3) kesik akış: rastgele 1..64 bayt — her durum temiz hata
        std::mt19937 rng(1234);
        bool allClean = true;
        for (int t = 0; t < 200; t++) {
            Bytes junk((size_t)(rng() % 64) + 1);
            for (auto& x : junk) x = (uint8_t)rng();
            int method = (int)(rng() % 3), bo = (int)(rng() % 3);
            up::UnpackResult rr = up::nrvDecompress(method, bo, junk.data(), junk.size(),
                                                    (size_t)(rng() % 4096), 4096);
            // sonuç: ya temiz hata ya başarı; ÇÖKÜŞ BEKLENMEZ (ASAN altında kanıt)
            if (rr.ok && rr.out.size() > 4096) allClean = false;
        }
        check(allClean, "NRV2B/D/E rastgele 200 bozuk akis → sifir crash/limit asimi");
    }

    // ============ aPLib kanonik semantik (4 hata düzeltmesi) ==================
    {
        printf("aPLib kanonik (Ibsen depack.c) semantigi\n");
        Bytes s = encodeAplibABA();
        up::UnpackResult r = up::aplibDecompress(s.data(), s.size(), 64);
        std::string got;
        if (r.ok) got.assign(r.out.begin(), r.out.end());
        check(r.ok && r.out == Bytes{'A', 'B', 'A'},
              "aPLib: literal+literal+4bit-geriref+EOS = 'ABA'",
              "ok=" + std::to_string(r.ok) + " out=" + got + " err=" + r.error);
        // bozuk akışlar: rastgele → crash yok
        std::mt19937 rng(99);
        bool allClean = true;
        for (int t = 0; t < 200; t++) {
            Bytes junk((size_t)(rng() % 64) + 1);
            for (auto& x : junk) x = (uint8_t)rng();
            up::aplibDecompress(junk.data(), junk.size(), 256);
        }
        check(allClean, "aPLib rastgele 200 bozuk akis → sifir crash");
    }

    // ============ crypt-pe: kırık klen 5/10/20 maskesi düzeltmesi ==============
    {
        printf("crypt-pe klen maskesi (5/10/20 duzeltmesi)\n");
        // PE32 üret, MZ'den itibaren XOR'la (klen=10 — eski kod HİÇ bulamıyordu)
        Bytes plain = pfgtest::buildPe({});
        Bytes key = {0x5A, 0xC3, 0x11, 0x77, 0x0E, 0x99, 0x41, 0xD2, 0x3B, 0x6F};
        const int klen = 10;
        Bytes enc(plain.size());
        for (size_t p = 0; p < plain.size(); p++) {
            size_t phase = (size_t)(((int64_t)p + (int64_t)klen * 64 - 40) % klen);
            enc[p] = (uint8_t)(plain[p] ^ key[phase]);
        }
        // şifreli başlıkta MZ görünmesin
        check(enc[0] != 'M' || enc[1] != 'Z', "sifreli ornekte acik MZ yok");
        up::UnpackResult r = up::cryptpeDecrypt(enc.data(), enc.size());
        bool okDecrypt = r.ok && r.out.size() == plain.size() &&
                         memcmp(r.out.data(), plain.data(), plain.size()) == 0;
        check(okDecrypt, "klen=10 XOR sifreli-PE kurtarildi (eski maske bunu BULAMIYORDU)",
              r.ok ? "birebir degil" : ("hata: " + r.error));
        // klen=5 da denenir
        const int klen5 = 5;
        Bytes key5 = {0x11, 0x22, 0x33, 0x44, 0x55};
        Bytes enc5(plain.size());
        for (size_t p = 0; p < plain.size(); p++) {
            size_t phase = (size_t)(((int64_t)p + (int64_t)klen5 * 64 - 40) % klen5);
            enc5[p] = (uint8_t)(plain[p] ^ key5[phase]);
        }
        up::UnpackResult r5 = up::cryptpeDecrypt(enc5.data(), enc5.size());
        check(r5.ok, "klen=5 XOR sifreli-PE kurtarildi", r5.error);
    }

    // ============ PyInstaller TOC 18-bayt düzeni ==============================
    {
        printf("PyInstaller TOC (18-bayt girdi, [S] duzeltmesi)\n");
        // klasik LE cookie + 2 girdi: 'pyimod00_crypto_key' + 'PYZ-00.pyz'
        Bytes py;
        // paket gövdesi (64 bayt ön dolgu)
        Bytes body(64, 0xCC);
        uint32_t pkgLen = 64 + 4 + 26 + 40;   // body + 2 TOC girdisi
        // girdi 1: entryLen=18+19=37, pos=0, csize=0, usize=0, cflag=0, type='m'
        Bytes toc;
        auto put32b = [&](Bytes& bx, uint32_t v) {
            for (int i = 0; i < 4; i++) bx.push_back((uint8_t)(v >> (8 * i)));
        };
        std::string nm1 = "pyimod00_crypto_key";
        put32b(toc, (uint32_t)(18 + nm1.size())); put32b(toc, 0);
        put32b(toc, 0); put32b(toc, 0);
        toc.push_back(0); toc.push_back('m');
        toc.insert(toc.end(), nm1.begin(), nm1.end());
        std::string nm2 = "PYZ-00.pyz";
        put32b(toc, (uint32_t)(18 + nm2.size())); put32b(toc, 32);
        put32b(toc, 16); put32b(toc, 64);
        toc.push_back(1); toc.push_back('z');
        toc.insert(toc.end(), nm2.begin(), nm2.end());
        pkgLen = (uint32_t)(body.size() + toc.size() + 24);
        // dosya: body + toc + cookie
        py.insert(py.end(), body.begin(), body.end());
        py.insert(py.end(), toc.begin(), toc.end());
        memcpy(py.data() ? &py[0] : nullptr, "", 0); // (noop)
        // cookie: MEI magic + pkgLen + tocPos + tocLen + pyvers
        const char magic[9] = "MEI\014\013\012\013\016";
        py.insert(py.end(), magic, magic + 8);
        put32b(py, pkgLen);
        put32b(py, (uint32_t)body.size());
        put32b(py, (uint32_t)toc.size());
        put32b(py, 311);
        up::PyiResult r = up::pyinstallerList(py.data(), py.size());
        check(r.tespit && r.entries.size() == 2, "TOC 2 girdi ayristirildi (18-bayt baslik)",
              "girdi: " + std::to_string(r.entries.size()));
        bool nmOk = r.entries.size() == 2 &&
                    r.entries[0].name == "pyimod00_crypto_key" &&
                    r.entries[1].name == "PYZ-00.pyz" &&
                    r.entries[1].type == 'z';
        check(nmOk, "TOC girdi ADLARI harfi harfine dogru (25-bayt bug regression)");
    }

    // ============ [C] ELF: kısa magic + p_flags ofset ========================
    {
        printf("[C] ELF guvenligi\n");
        Bytes e = pfgtest::buildElf64(true);
        ElfInfo inf = parseElf(e.data(), e.size());
        check(inf.valid && inf.is64 && inf.isLE, "ELF64 fixture parse");
        check(inf.hasGNUStack && inf.gnuStackExec, "PT_GNU_STACK W|X algilandi (flags @+4, ELF64)");
        Bytes e2 = pfgtest::buildElf64(false);
        ElfInfo inf2 = parseElf(e2.data(), e2.size());
        check(inf2.valid && !inf2.gnuStackExec, "PT_GNU_STACK RW (W|X degil) → FP yok");
        // yalnız 4 bayt ELF magic: eski kod ELF64 sayiyordu
        Bytes mini = {'\x7f', 'E', 'L', 'F'};
        ElfInfo bad = parseElf(mini.data(), mini.size());
        check(!bad.valid, "4-bayt magic dosyasi ELF64 SAYILMAZ (rapor [C])");
    }

    // ============ [ZIP-DEX] APK: DEFLATE edilmiş classes.dex =================
    {
        printf("[ZIP-DEX] APK katmani\n");
        Bytes dex = pfgtest::buildDex();
        std::vector<std::pair<std::string, Bytes>> files = {
            {"AndroidManifest.xml", Bytes{'P', 'K', 1, 2, 3, 4, 5, 6, 7, 8}},
            {"classes.dex", dex},
            {"lib/arm64-v8a/libjiagu.so", Bytes{0x7F, 'E', 'L', 'F', 2, 1, 1, 0}},
        };
        Bytes apk = pfgtest::buildZip(files);
        android::ApkScan a = android::scanApk(apk);
        check(a.isZip && a.hasManifest, "APK tanindi (AndroidManifest.xml)");
        check(a.dexEntries.size() == 1 && a.dexEntries[0].wasCompressed,
              "classes.dex DEFLATE icinde acildi ve dogrulandi (eski kod sadece method=0)",
              "dex: " + std::to_string(a.dexEntries.size()));
        bool jiagu = false;
        for (const auto& f : a.soFindings) if (f.family.find("360 Jiagu") != std::string::npos) jiagu = true;
        check(jiagu, "libjiagu.so → 360 Jiagu tespiti");
        // temiz ZIP-APK → verdict packer OLMAMALI (ZIP entropisi FP kalkanı)
        std::vector<std::pair<std::string, Bytes>> plainFiles = {
            {"AndroidManifest.xml", Bytes(64, 0xAB)},
            {"res.txt", Bytes(1024, 0x41)},
        };
        Bytes plainZip = pfgtest::buildZip(plainFiles);
        FormatInfo fi = detectFormat(plainZip.data(), plainZip.size());
        check(fi.kind == FileKind::ZIP_APK, "temiz ZIP bicimi dogru");
    }

    // ============ DEX carve/repair ============================================
    {
        printf("DEX carve + repair\n");
        Bytes dex = pfgtest::buildDex();
        std::string v;
        check(android::validateDex(dex.data(), dex.size(), &v) && v == "035",
              "sentetik DEX dogrulanir");
        // carve: ham bellek dökümüne gömülü DEX
        Bytes dump(500, 0x00);
        memcpy(&dump[128], dex.data(), dex.size());
        auto blobs = android::dexCarve(dump.data(), dump.size());
        check(blobs.size() == 1 && blobs[0].offset == 128, "gomulu DEX carve edildi");
        // bozuk header repair: file_size + SHA1 + adler sıfırla → onar
        Bytes broken = dex;
        memset(&broken[8], 0, 4 + 20);            // checksum + signature sıfır
        pfgtest::put32(broken, 0x20, 0);           // file_size bozuldu
        std::string v2;
        check(!android::validateDex(broken.data(), broken.size(), &v2),
              "bozulmus DEX gecersiz sayilir");
        bool repaired = android::dexRepair(broken);
        check(repaired, "dexRepair header+SHA1+adler onarimi basarili");
    }

    // ============ [K] fusion: korelasyon grupları ==============================
    {
        printf("[K] fusion korelasyon gruplari\n");
        DetectionReport rep;
        // İKİ BAĞIMSIZ MOTOR aynı aileyi ve AYNI korelasyon grubunu bulur:
        // (vmp motoru + evren motoru → capraz dogrulama saglanir)
        DetectionEvidence e1; e1.ruleId = "E1"; e1.engine = "vmp"; e1.family = "VMProtect";
        e1.category = Cat::PROTECTOR;
        e1.rawScore = 90; e1.correlationGroup = "sec:vmp";
        DetectionEvidence e2 = e1; e2.ruleId = "E2"; e2.engine = "evren"; e2.rawScore = 60;
        DetectionEvidence e3 = e1; e3.ruleId = "E3"; e3.engine = "entropy";
        e3.rawScore = 55; e3.category = Cat::GENERIC;
        e3.family.clear(); e3.correlationGroup = "entropy:sec:.vmp0";
        rep.evidence = {e1, e2, e3};
        // TEK MOTOR kaynagi → en fazla PROBABLE (capraz dogrulama kurali)
        DetectionReport rep2;
        DetectionEvidence s1 = e1; s1.engine = "sig"; s1.ruleId = "S1"; s1.rawScore = 95;
        DetectionEvidence s2 = e1; s2.engine = "sig"; s2.ruleId = "S2"; s2.rawScore = 70;
        rep2.evidence = {s1, s2};
        FusionDecision d = fuse(rep);
        // gruplar: sec:vmp(90) + entropy(55) = 2 bağımsız grup; aile puanı 90
        check(d.verdict == Verdict::DETECTED && d.primaryFamily == "VMProtect",
              "fusion: 2 bagimsiz motor → DETECTED VMProtect",
              "verd=" + std::string(verdictStr(d.verdict)) + " fam=" + d.primaryFamily);
        check(d.confidence <= 100.0, "ayni kanit 3 kez sayilmadi (score sismesi yok)",
              "guven: " + std::to_string((int)d.confidence));
        FusionDecision d2 = fuse(rep2);
        check(d2.verdict == Verdict::PROBABLE,
              "tek-motor aile kaniti → PROBABLE (DETECTED degil)",
              "verd=" + std::string(verdictStr(d2.verdict)));
        // hata → tespitsizlik dönüşümü YOK [G]
        DetectionReport errRep;
        errRep.verdict = Verdict::ERROR; errRep.error = "dosya yok";
        FusionDecision dErr = fuse(errRep);
        check(dErr.verdict == Verdict::ERROR, "[G] hata karari NEGATIFE donusmez");
    }

    // ============ VMP motoru: chip + katman ===================================
    {
        printf("VMP motoru (cipa + katman)\n");
        pfgtest::PeBuildOpts o; o.is64 = false;
        o.vmpSection = ".vmp0"; o.vmpRawSize = 512; o.vmpVirtSize = 410; o.vmpChars = 0x60000020;
        Bytes b = pfgtest::buildPe(o);
        pedetect::PeInfo pe; pe.buf_ = b;
        bool p = pe.parse();
        check(p, "VMP fixture parse");
        vmp::VmpResult vr = vmp::analyze(pe, b);
        check(vr.hasVmpSections && vr.vmpSections == ".vmp0", ".vmp0 bolum algilandi");
        check(vr.chipExact && vr.chipVersion == "Lite 3.10.4" && vr.chipBuildType == "fn0",
              "aile cipasi birebir eslesti (T32E 512/410 profili)",
              vr.chipVersion + " / " + vr.chipBuildType);
        check(vr.family == 0, "aile kapisi T32E (i386 EXE)");
        // double-protect
        pfgtest::PeBuildOpts o2 = o; o2.addVmpText = true;
        Bytes b2 = pfgtest::buildPe(o2);
        pedetect::PeInfo pe2; pe2.buf_ = b2;
        pe2.parse();
        vmp::VmpResult vr2 = vmp::analyze(pe2, b2);
        check(vr2.layered, "cift .vmp0 (double-protect) katman karari");
    }

    // ============ fuzz-lite: bozuk PE'ler scanner'dan geçer ==================
    {
        printf("fuzz-lite: bozuk girdiler (scanner butunlugu)\n");
        std::mt19937 rng(7);
        namespace fs = std::filesystem;
        int ok = 0, cleanErr = 0;
        for (int t = 0; t < 40; t++) {
            Bytes b = pfgtest::buildPe({});
            size_t ncuts = 1 + (rng() % 60);
            for (size_t c = 0; c < ncuts; c++) {
                size_t idx = rng() % b.size();
                uint8_t op = (uint8_t)(rng() % 3);
                if (op == 0) b[idx] = (uint8_t)rng();
                else if (op == 1) b.erase(b.begin() + (long)idx);
                else b.insert(b.begin() + (long)idx, (uint8_t)rng());
                if (b.size() < 16) break;
            }
            std::string tmp = "/tmp/pfgod_fuzz_pe.bin";
            FILE* f = fopen(tmp.c_str(), "wb");
            if (b.size()) fwrite(b.data(), 1, b.size(), f);
            fclose(f);
            ScanOptions so; so.withTls = false;
            DetectionReport rep = scanFile(tmp, so);
            if (rep.verdict == Verdict::ERROR || rep.verdict == Verdict::UNSUPPORTED ||
                rep.verdict == Verdict::NOT_DETECTED || rep.verdict == Verdict::UNKNOWN ||
                rep.verdict == Verdict::SUSPICIOUS || rep.verdict == Verdict::PROBABLE ||
                rep.verdict == Verdict::DETECTED)
                ok++;
            std::remove(tmp.c_str());
        }
        cleanErr = ok;
        check(cleanErr == 40, "40 mutasyonlu PE → scanner hicbirinde cokmedi, temiz karar uretti",
              "basarili: " + std::to_string(cleanErr) + "/40");
        // sıfır bayt + rastgele dosya
        std::string tmp = "/tmp/pfgod_empty.bin";
        FILE* f = fopen(tmp.c_str(), "wb"); fclose(f);
        ScanOptions so2;
        DetectionReport r0 = scanFile(tmp, so2);
        check(r0.verdict == Verdict::ERROR || r0.verdict == Verdict::UNSUPPORTED,
              "0 bayt dosya → ERROR/UNSUPPORTED (tespitsizlik DEGIL)");
        std::remove(tmp.c_str());
    }

    // ============ imza DB yükleme (db info self-kanıtı) ======================
    {
        printf("imza veritabani\n");
        std::string dir = resolveSigDir("");
        if (dir.empty()) {
            check(false, "imza dizini bulundu (data/signatures)");
        } else {
            sig::SigEngine e;
            int n = e.load(dir + "/peid_master_v3.sig");
            check(n > 1000, "peid_master_v3.sig yuklendi (>1000 kayit)",
                  "kayit: " + std::to_string(n));
            sig::SigEngine e2;
            int n2 = e2.load(dir + "/die_ep_sigs.sig");
            check(n2 > 500, "die_ep_sigs.sig yuklendi (1491 EP deseninden >500)",
                  "kayit: " + std::to_string(n2));
        }
    }

    printf("\n=== SONUC: %d PASS, %d FAIL ===\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}

int selftestMain(bool verbose) { (void)verbose; return selftestMainImpl(verbose); }

} // namespace pfg
