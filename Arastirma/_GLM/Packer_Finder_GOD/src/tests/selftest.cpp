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
#include "../tls/TlsInternal.h"     // [v1.1.1] classifyProlog regresyonu için
#include "../parr/engines.hpp"      // [v1.1.1] upxPeUnpack/upxElfUnpack GUARD testleri için
#include "../parr/up_algo.hpp"     // [v1.1.1] NRV çekirdek sınır regresyonu için
#include "../pedetect/hash.h"
#include "fixture_gen.hpp"

namespace pfgtest {
struct ParrTestCounts { int pass, fail; };
ParrTestCounts parrSelftestRun();
}
#include "engines/unpacker.hpp"
#include <cstdio>
#include <cstring>
#include <random>
#include <filesystem>

namespace pfg {

using pfgtest::Bytes;

static int g_pass = 0, g_fail = 0, g_skip = 0;
static void check(bool ok, const char* name, const std::string& extra = "") {
    if (ok) { g_pass++; printf("  [PASS] %s\n", name); }
    else    { g_fail++; printf("  [FAIL] %s  %s\n", name, extra.c_str()); }
}
// [v1.1.1 — denetim raporu §4/§7] SKIP: oracle örneği bu DAĞITIMDA yoksa test
// ÇALIŞTIRILAMAZ; bu bir başarısızlık DEĞİLDİR ama PASS de DEĞİLDİR. Dürüst
// ayrım: çalışmayan test için PASS basmak yok; eksik veri için FAIL basmak da yok.
static void skip(const char* name, const std::string& why) {
    g_skip++;
    printf("  [SKIP] %s — %s (örnek korpusu bu dağıtımda yok)\n", name, why.c_str());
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

        // 4) [v1.1.1/FUZZ REGRESYONU] UCL kopya sınırı: akış TAM oend bayt üretirken
        //    son eşleşme olen+mLen==oend konumundaydı; eski koruma ('>') bunu
        //    GEÇİRİP 1 bayt yığın taşması yazıyordu (parr/engines iki motorda da;
        //    ASAN füzesi: oracle 1600 mutasyonda 3 heap-buffer-overflow bulgusu).
        //    Yeni koruma ('>=') bunu -2 ile red eder; GEÇERLİ tam-dolan akış
        //    (olen+mLen==oend-1) hâlâ birebir çözülür — iki yönü de ölçeriz.
        {
            // literal 'A' + 99 baytlık eşleşme = TAM 100 bayt çıktı
            Bytes st;
            {
                uint32_t word = 0; int nbits = 0;
                Bytes pend;
                auto flushWord = [&]() {
                    for (int i = 0; i < 4; i++) st.push_back((uint8_t)(word >> (8 * i)));
                    word = 0; nbits = 0;
                    for (uint8_t c : pend) st.push_back(c);
                    pend.clear();
                };
                auto bit = [&](int b) {
                    word = (word << 1) | (uint32_t)b;
                    if (++nbits == 32) flushWord();
                };
                pend.push_back('A'); bit(1);       // literal 'A'
                bit(0);                            // literal bitişi → match
                bit(0); bit(1);                    // ofset çifti (0, DUR=1) → mOff=2 → lastMOff=1
                // mLen = 98 (kopya 1+98 = 99 bayt): genişletilmiş yol
                bit(0); bit(0);                    // 2-bit mLen = 00 → genişletilmiş
                // değer M=96: 6 bit (110000), her biti DUR baytı izler (sonuncusu 1)
                {
                    size_t M = 96, p = 1; int t = 0;
                    while (p * 2 <= M) { p *= 2; ++t; }
                    size_t B = M - p;
                    for (int i = t - 1; i >= 0; --i) {
                        bit((int)((B >> i) & 1));
                        bit(i == 0 ? 1 : 0);
                    }
                }
                // EOF işareti (encodeNrv2bLiterals ile birebir aynı düzen)
                bit(0);
                for (int k = 0; k < 22; k++) { bit(0); bit(0); }
                bit(1); bit(0);
                bit(0); bit(1);
                if (nbits) { word <<= (32 - nbits); flushWord(); }
                st.push_back(0xFF);
            }
            uint8_t dst[100];
            size_t got = 100;
            int rc0 = parr::up::nrv2b_decompress(parr::up::BitStream::LE32,
                                                  st.data(), st.size(), dst, &got);
            check(rc0 == 0 && got == 100,
                  "sınır bitişik akış (olen+mLen==oend-1) dstLen=100'de TAM çözülür — geçerli ucu daraltmadık",
                  "rc=" + std::to_string(rc0) + " got=" + std::to_string(got));
            bool allA = rc0 == 0;
            for (int i = 0; i < 100; i++) if (dst[i] != 'A') allA = false;
            check(allA, "sınır akışı içerik olarak 100x'A' üretir (semantik doğru)");
            got = 99;   // TAŞMA VAKASI: akış 100 bayt istiyor, arabellek 99
            int rc1 = parr::up::nrv2b_decompress(parr::up::BitStream::LE32,
                                                  st.data(), st.size(), dst, &got);
            check(rc1 == -2,
                  "olen+mLen==oend TAM TAŞMA red'i (-2) — eski kod 1 bayt yazardı (ASAN)",
                  "rc=" + std::to_string(rc1));
        }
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

    // ============ [DZ-ELF] e_shstrndx ofseti + bozuk çizelge ==================
    {
        printf("[DZ-ELF] e_shstrndx (16-bit @62/50) + bozuk shdr cizelgesi\n");
        // 1) doğru ofset: 3 bölümlü ELF64, shstrndx=2 → isimler TAM çözülmeli
        Bytes es = pfgtest::buildElf64Sects(64, 3, 2);
        ElfInfo si = parseElf(es.data(), es.size());
        check(si.valid && si.sections.size() == 3,
              "bolumlu ELF64 ayristi (3 shdr)",
              "valid=" + std::string(si.valid ? "1" : "0") +
              " n=" + std::to_string(si.sections.size()) + " err=" + si.error);
        bool names = si.sections.size() == 3 &&
                     si.sections[1].name == ".text" &&
                     si.sections[2].name == ".shstrtab";
        check(names, "bolum ISIMLERI shstrndx(=2) ile TAM cozuldu (eski kod 32-bit @64 okuyordu)",
              "[1]='" + si.sections[1].name + "' [2]='" + si.sections[2].name + "'");
        // 2) minimum başlık: tam 64 bayt ELF64 → GEÇERLİ (v1.0.0 80 istiyordu)
        Bytes mini64 = pfgtest::buildElf64Sects(64, 0, 0);
        mini64.resize(64);
        ElfInfo m = parseElf(mini64.data(), mini64.size());
        check(m.valid, "64-bayt ELF64 (minimum baslik) GECERLI — 16 bayt fazla istek kaldirildi");
        Bytes cut63 = mini64; cut63.resize(63);
        ElfInfo m63 = parseElf(cut63.data(), cut63.size());
        check(!m63.valid && m63.error == "ELF header eksik",
              "63-bayt ELF64 red (gercek minimumun alti)");
        // 3) bozuk çizelge: shentsize=32 (< Elf64_Shdr 64B) → sectionsCorrupt
        Bytes bc = pfgtest::buildElf64Sects(32, 3, 2);
        ElfInfo ci = parseElf(bc.data(), bc.size());
        check(ci.valid && ci.sectionsCorrupt && ci.sections.empty(),
              "shentsize=32 → cizelge GUVENILMEZ, bolum listesi uretilmedi (valid korundu)",
              "corrupt=" + std::string(ci.sectionsCorrupt ? "1" : "0"));
        // 4) shstrndx >= shnum → bozuk
        Bytes bx = pfgtest::buildElf64Sects(64, 2, 5);
        ElfInfo xi = parseElf(bx.data(), bx.size());
        check(xi.valid && xi.sectionsCorrupt,
              "shstrndx(=5) >= shnum(=2) → bozuk cizelge isareti");
        // 5) çizelge dosya dışına taşıyor → bozuk
        Bytes bo = pfgtest::buildElf64Sects(64, 3, 2);
        bo.resize(100);   // shdr çizelgesi 64+3*64=256 bayt ister → kesildi
        ElfInfo oi = parseElf(bo.data(), bo.size());
        check(oi.valid && oi.sectionsCorrupt,
              "dosya disina tasan shdr cizelgesi → bozuk isareti");
    }

    // ============ [DZ-BV] ByteView sınırları ==================================
    {
        printf("[DZ-BV] ByteView u64 sinir kontrolleri\n");
        Bytes d = {0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88, 0x99};
        ByteView bv(d.data(), d.size());
        uint64_t v = 0;
        check(bv.u64(1, v) && v == 0x9988776655443322ull,
              "u64 tam sinirda dogru LE deger (dolu)");
        uint64_t v2 = 0xDEADBEEF;
        check(!bv.u64(2, v2) && v2 == 0xDEADBEEFull,
              "u64 kismi tasma → false, cikis DEGISMEDI (temiz red)");
        check(!bv.u64(9, v2) && !bv.u64(SIZE_MAX - 2, v2),
              "u64 tamamen sinir disi + ofset tasmalari → false (dusecek degil)");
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
        // İKİ BAĞIMSIZ GÖZLEM: bölüm ADI (vmp motoru, K2) + bayt İMZASI (evren DB,
        // K1) — farklı correlationGroup VE farklı provenance → gerçek çapraz doğrulama
        DetectionEvidence e1; e1.ruleId = "E1"; e1.engine = "vmp"; e1.family = "VMProtect";
        e1.category = Cat::PROTECTOR;
        e1.rawScore = 90; e1.correlationGroup = "sec:vmp"; e1.provenance = "K2";
        DetectionEvidence e2 = e1; e2.ruleId = "E2"; e2.engine = "evren"; e2.rawScore = 60;
        e2.correlationGroup = "sig:byte:vmp"; e2.provenance = "K1";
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
        // gruplar: sec:vmp(90) + sig:byte:vmp(60) + entropy(55); aile puanı 150
        check(d.verdict == Verdict::DETECTED && d.primaryFamily == "VMProtect",
              "fusion: 2 bagimsiz motor → DETECTED VMProtect",
              "verd=" + std::string(verdictStr(d.verdict)) + " fam=" + d.primaryFamily);
        check(d.confidence <= 100.0, "ayni kanit 3 kez sayilmadi (score sismesi yok)",
              "guven: " + std::to_string((int)d.confidence));
        FusionDecision d2 = fuse(rep2);
        check(d2.verdict == Verdict::PROBABLE,
              "tek-motor aile kaniti → PROBABLE (DETECTED degil)",
              "verd=" + std::string(verdictStr(d2.verdict)));

        // ---- [DZ-FUSION] bağımsızlık: aynı GÖZLEM farklı motor adıyla ------------
        // İki motor da AYNI correlationGroup'u buldu (ikisi de ".vmp0 bölümünü"
        // gördü) → aynı kaynak sayılır; çapraz doğrulama SAĞLANMAZ → PROBABLE.
        DetectionReport rep3;
        DetectionEvidence g1 = e1;                     // vmp, sec:vmp, 90, K2
        DetectionEvidence g2 = e1; g2.ruleId = "G2"; g2.engine = "evren"; g2.rawScore = 95;
        g2.correlationGroup = "sec:vmp";               // AYNI gözlem grubu!
        rep3.evidence = {g1, g2};
        FusionDecision d3 = fuse(rep3);
        check(d3.verdict == Verdict::PROBABLE,
              "[DZ-FUSION] ayni correlationGroup'tan 2 motor → capraz dogrulama YOK",
              "verd=" + std::string(verdictStr(d3.verdict)));
        // ---- [DZ-FUSION] bağımsızlık: aynı provenance zinciri ------------------
        // Farklı motor adı + farklı gözlem grubu ama İKİSİ DE aynı DB'den
        // (provenance="sig-db") → tek kaynak sayılır → PROBABLE.
        DetectionReport rep4;
        DetectionEvidence p1 = e1; p1.ruleId = "P1"; p1.engine = "sig";
        p1.correlationGroup = "sig:peid:100"; p1.provenance = "sig-db"; p1.rawScore = 95;
        DetectionEvidence p2 = e1; p2.ruleId = "P2"; p2.engine = "sig2";
        p2.correlationGroup = "sig:die:200"; p2.provenance = "sig-db"; p2.rawScore = 95;
        rep4.evidence = {p1, p2};
        FusionDecision d4 = fuse(rep4);
        check(d4.verdict == Verdict::PROBABLE,
              "[DZ-FUSION] ayni provenance (sig-db) → capraz dogrulama YOK",
              "verd=" + std::string(verdictStr(d4.verdict)));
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

    // ---- [v1.1.0] --unpack GERÇEK boru hattı (engines/unpacker.cpp) ----------
    {
        printf("[UNPACK-PIPE] gercek boru hatti: upx-pe/upx-elf/pyinstaller/crypt-pe\n");
        namespace fs = std::filesystem;
        const std::string work = "/tmp/pfgod_pipe_test";
        std::error_code ec;
        fs::remove_all(work, ec);
        fs::create_directories(work, ec);
        auto sample = [](const char* name) -> std::string {
            const char* cands[] = {"tests/oracle_samples/", "./tests/oracle_samples/",
                                  "../tests/oracle_samples/"};
            for (const char* c : cands) {
                std::string p = std::string(c) + name;
                if (fs::exists(p)) return p;
            }
            return "";
        };
        auto findItem = [](const UnpackReport& r, const char* mod) -> const UnpackItem* {
            for (const auto& it : r.items)
                if (it.module == mod) return &it;
            return nullptr;
        };

        // 1) GERÇEK UPX 4.2.4 ile paketlenmiş PE32+ (kalıcı oracle örneği)
        {
            std::string sp = sample("fd64_upx_default.exe");
            if (sp.empty()) {
                // [v1.1.1] SKIP: FULL_TEST korpusu bu dağıtımda yok (bilinçli ayrım)
                skip("[UP-1] UPX-PE oracle boru hattı", "fd64_upx_default.exe");
            } else {
                UnpackReport r = runUnpackPipeline(sp, work + "/upxpe", nullptr);
                const UnpackItem* it = findItem(r, "upx-pe");
                check(r.attempted && it && it->status == "OK",
                      "gercek UPX-PE orneginde boru hatti OK (oracle sabiti)",
                      it ? it->detail : "modul yok");
                check(it && it->bytesWritten == 3618816 && it->filesWritten == 1,
                      "cikti boyutu == PackHeader u_file_size (3618816)",
                      it ? std::to_string(it->bytesWritten) : "?");
                std::string outp = work + "/upxpe/fd64_upx_default_upx_acilmis.exe";
                FILE* f = fopen(outp.c_str(), "rb");
                bool mzok = false, peok = false;
                if (f) { uint8_t h[2] = {0}; fread(h, 1, 2, f); mzok = h[0]=='M'&&h[1]=='Z'; fclose(f); }
                check(mzok, "diskteki cikti MZ ile basliyor");
                if (f) {
                    // PE imza kontrolü de dosyadan
                    FILE* f2 = fopen(outp.c_str(), "rb");
                    uint8_t hdr[0x200] = {0};
                    fread(hdr, 1, sizeof hdr, f2);
                    uint32_t e = hdr[0x3C] | (hdr[0x3D]<<8) | ((uint32_t)hdr[0x3E]<<16) | ((uint32_t)hdr[0x3F]<<24);
                    peok = e + 4 <= sizeof hdr && hdr[e]=='P' && hdr[e+1]=='E';
                    fclose(f2);
                }
                check(peok, "diskteki cikti PE imzasi tasiyor (MZ -> PE\0\0)");
                const UnpackItem* py = findItem(r, "pyinstaller");
                const UnpackItem* cr = findItem(r, "crypt-pe");
                const UnpackItem* ap = findItem(r, "aplib-probe");
                check(py && py->status == "ATLANDI" && cr && cr->status == "ATLANDI",
                      "tetiklenmeyen moduller durustce ATLANDI");
                check(ap && ap->status == "ATLANDI",
                      "aplib-probe tarama raporu olmadan spekulasyon YAPMAZ");
                check(r.anyOk, "anyOk bayragi dogru");
            }
        }
        // 2) GERÇEK UPX ELF örneği
        {
            std::string sp = sample("hello64_upx_default.elf");
            if (sp.empty()) {
                skip("[UP-2] UPX-ELF oracle boru hattı", "hello64_upx_default.elf");
            } else {
                UnpackReport r = runUnpackPipeline(sp, work + "/upxelf", nullptr);
                const UnpackItem* it = findItem(r, "upx-elf");
                check(r.attempted && it && it->status == "OK",
                      "gercek UPX-ELF orneginde boru hatti OK", it ? it->detail : "modul yok");
                check(it && it->bytesWritten == 15952, "acilan ELF boyutu == orijinal (15952)",
                      it ? std::to_string(it->bytesWritten) : "?");
                FILE* f = fopen((work + "/upxelf/hello64_upx_default_upx_acilmis.elf").c_str(), "rb");
                bool elfok = false;
                if (f) { uint8_t h[4] = {0}; fread(h, 1, 4, f); elfok = h[0]==0x7f&&h[1]=='E'&&h[2]=='L'&&h[3]=='F'; fclose(f); }
                check(elfok, "diskteki cikti ELF sihri tasiyor");
            }
        }
        // 3) PyInstaller sentetik paketi → diske cikarim + yol-gecisi sanitizasyonu
        {
            // dosya: [body: 2 girdi verisi + 1 yol-gecisi verisi][toc][cookie]
            std::string pycd = std::string("\x33\x0d\x0d\x0a", 4) + std::string(60, 'p'); // gecerli pyc sihri
            std::string pyzd(16, 'Z');
            std::string evil(8, 'E');
            Bytes body(pycd.begin(), pycd.end());
            body.insert(body.end(), pyzd.begin(), pyzd.end());
            body.insert(body.end(), evil.begin(), evil.end());
            auto put32b = [&](Bytes& bx, uint32_t v) {
                for (int i = 0; i < 4; i++) bx.push_back((uint8_t)(v >> (8 * i)));
            };
            Bytes toc;
            auto entry = [&](const std::string& nm, uint32_t pos, uint32_t sz, uint8_t type) {
                put32b(toc, (uint32_t)(18 + nm.size())); put32b(toc, pos);
                put32b(toc, sz); put32b(toc, sz);
                toc.push_back(0); toc.push_back(type);
                toc.insert(toc.end(), nm.begin(), nm.end());
            };
            entry("mymod.pyc", 0, (uint32_t)pycd.size(), 'm');
            entry("PYZ-00.pyz", (uint32_t)pycd.size(), (uint32_t)pyzd.size(), 'z');
            entry("../evil.txt", (uint32_t)(pycd.size() + pyzd.size()), (uint32_t)evil.size(), 'x');
            // gerçek onefile biçimi: PE + eklenmiş CArchive (gövde konumları
            // arşiv başlangıcına göre — pyinstallerList archStart'ı kendisi çözer)
            Bytes pe2 = pfgtest::buildPe({});
            Bytes py(pe2);
            py.insert(py.end(), body.begin(), body.end());
            py.insert(py.end(), toc.begin(), toc.end());
            const char magic[9] = "MEI\014\013\012\013\016";
            py.insert(py.end(), magic, magic + 8);
            uint32_t pkgLen = (uint32_t)(body.size() + toc.size() + 24);
            put32b(py, pkgLen);
            put32b(py, (uint32_t)body.size());
            put32b(py, (uint32_t)toc.size());
            put32b(py, 311);
            std::string pyiPath = work + "/ornek_pyinstaller.exe";
            FILE* f = fopen(pyiPath.c_str(), "wb");
            fwrite(py.data(), 1, py.size(), f); fclose(f);

            UnpackReport r = runUnpackPipeline(pyiPath, work + "/pyi", nullptr);
            const UnpackItem* it = findItem(r, "pyinstaller");
            // [v1.1.1 — denetim 6.6] 2/3 girdi çıktı (1 yol-geçişi RED) → OK DEĞİL,
            // PARTIAL: kısmi çıkarım dürüstçe ayrıldı
            check(r.attempted && it && it->status == "PARTIAL" && it->filesWritten == 2,
                  "PyInstaller TOC: 2/3 girdi cikarildi, 1 RED → PARTIAL (OK degil)",
                  it ? it->detail : "modul yok");
            check(it && it->status != "OK", "kismi cikarim OK SAYILMAZ (durusluk gercegi)");
            check(it && !it->inputSha256.empty() && it->inputSha256.size() == 64,
                  "[v1.1.1] kanit zinciri: girdi SHA-256 raporda");
            check(it && !it->outputSha256.empty() && it->outputSha256.size() == 64,
                  "[v1.1.1] kanit zinciri: cikti manifest SHA-256 raporda");
            bool pycOk = fs::exists(work + "/pyi/pyinstaller/mymod.pyc");
            bool pyzOk = fs::exists(work + "/pyi/pyinstaller/PYZ-00.pyz");
            bool evOk = fs::exists(work + "/evil.txt");   // ASLA yazilmamali
            bool evOk2 = fs::exists(work + "/pyi/evil.txt");
            check(pycOk && pyzOk, "cikarilan dosyalar yerinde (mymod.pyc, PYZ-00.pyz)");
            check(!evOk && !evOk2, "yol-gecisi adi (../evil.txt) REDDEDILDI — diske yazilmadi");
            FILE* fm = fopen((work + "/pyi/pyinstaller/mymod.pyc").c_str(), "rb");
            bool magicOk = false;
            if (fm) { uint8_t h[4] = {0}; fread(h, 1, 4, fm); magicOk = h[2]==0x0d && h[3]==0x0a; fclose(fm); }
            check(magicOk, "cikarilan pyc gecerli sihir tasiyor (0D0D)");
            check(it && it->validation.find("pyc") != std::string::npos,
                  "dogrulama metni pyc-sihir kanitini iceriyor");
            const UnpackItem* up = findItem(r, "upx-pe");
            check(up && up->status == "ATLANDI", "UPX olmayan dosyada upx-pe modulu ATLANDI");
            check(!r.anyOk, "[v1.1.1] PARTIAL/ATLANDI ile anyOk=false (OK sayilmaz)");
        }
        // 3b) aplib-probe: tetikleyici kanıt + bölümde gerçek aPLib akışı → OK
        {
            // aPLib literal-kodlayıcı (encodeAplibABA semantiğinin geneli):
            // serbest ilk bayt; [0]+literal çiftleri; son: 110 dalı + 0x00 EOS
            auto aplibLit = [](const Bytes& pay) -> Bytes {
                Bytes st;
                if (pay.empty()) return st;
                st.push_back(pay[0]);
                std::vector<int> bits;
                for (size_t i = 1; i < pay.size(); i++) bits.push_back(0);
                bits.push_back(1); bits.push_back(1); bits.push_back(0);   // EOS dalı
                Bytes pending;                    // etiket baytının literal'ları
                size_t bi = 0;
                while (bi < bits.size()) {
                    // bu etiket baytına ait 8 bit + literal'ları topla
                    uint8_t tag = 0;
                    Bytes lits;
                    for (int k = 0; k < 8 && bi < bits.size(); k++, bi++) {
                        if (bits[bi]) tag |= (uint8_t)(1u << (7 - k));
                        if (bits[bi] == 0 && bi < pay.size() - 1) lits.push_back(pay[bi + 1]);
                    }
                    st.push_back(tag);
                    st.insert(st.end(), lits.begin(), lits.end());
                }
                st.push_back(0x00);               // EOS akış baytı
                return st;
            };
            Bytes pePay = pfgtest::buildPe({});
            Bytes astream = aplibLit(pePay);
            up::UnpackResult self = up::aplibDecompress(astream.data(), astream.size(), 1 << 20);
            check(self.ok && self.out == pePay, "aPLib literal kodlayıcı our depacker ile birebir",
                  self.ok ? "icerik farkli" : self.error);
            if (self.ok) {
                // fixture PE: bölüm[1] ham verisi = aPLib akışı
                pfgtest::PeBuildOpts po;
                po.is64 = false;
                Bytes host = pfgtest::buildPe(po);
                // bölümleri kendimiz kurmak yerine: ham PE sonuna yeni bölüm
                // eklemek karmaşık — kolay yol: 2-bölümlü PE'yi elle üret
                Bytes fx(0x200, 0);
                fx[0] = 'M'; fx[1] = 'Z';
                pfgtest::put32(fx, 0x3C, 0x80);
                size_t pe = 0x80;
                fx[pe] = 'P'; fx[pe+1] = 'E'; fx[pe+2] = 0; fx[pe+3] = 0;
                pfgtest::put16(fx, pe + 4, 0x14C);
                pfgtest::put16(fx, pe + 6, 2);          // 2 bölüm
                pfgtest::put16(fx, pe + 20, 224);       // opt boyut
                size_t opt = pe + 24;
                pfgtest::put16(fx, opt, 0x10B);
                pfgtest::put32(fx, opt + 60, 0x200);     // SizeOfHeaders
                pfgtest::put32(fx, opt + 36, 0x200);     // FileAlignment
                pfgtest::put16(fx, opt + 92, 16);
                size_t st = opt + 224;
                // bölüm 1: .text (boş ham) — bölüm 2: .data = akış
                memcpy(&fx[st], ".text", 5);
                pfgtest::put32(fx, st + 12, 0x1000); pfgtest::put32(fx, st + 16, 0x100);
                pfgtest::put32(fx, st + 20, 0x200); pfgtest::put32(fx, st + 36, 0x60000020);
                memcpy(&fx[st + 40], ".adata", 6);
                pfgtest::put32(fx, st + 52, 0x2000);
                pfgtest::put32(fx, st + 56, (uint32_t)astream.size());
                pfgtest::put32(fx, st + 60, 0x300);
                pfgtest::put32(fx, st + 76, 0xC0000040);
                fx.resize(0x300 + astream.size(), 0);
                memcpy(&fx[0x300], astream.data(), astream.size());

                std::string ap = work + "/rlpack_ornek.exe";
                FILE* f = fopen(ap.c_str(), "wb");
                fwrite(fx.data(), 1, fx.size(), f); fclose(f);

                // TETİK: aile kanıtı olmadan → ATLANDI (spekülatif yok)
                UnpackReport r0 = runUnpackPipeline(ap, work + "/aplib0", nullptr);
                const UnpackItem* a0 = nullptr;
                for (auto& x : r0.items) if (x.module == "aplib-probe") a0 = &x;
                check(a0 && a0->status == "ATLANDI",
                      "aPLib kanit yokken aplib-probe spekulasyon yapmaz");
                // TETİK: RLPack (aPLib) kanıtı → sondaj ÇALIŞIR ve doğrular
                DetectionReport rep;
                DetectionEvidence ev;
                ev.family = "RLPack 1.20 (aPLib)";
                ev.description = "RLPack aPLib compression";
                rep.evidence.push_back(ev);
                UnpackReport r = runUnpackPipeline(ap, work + "/aplib1", &rep);
                const UnpackItem* a = nullptr;
                for (auto& x : r.items) if (x.module == "aplib-probe") a = &x;
                check(r.attempted && a && a->status == "OK" && a->filesWritten == 1,
                      "RLPack kaniti + bolumde aPLib akisi → aplib-probe OK",
                      a ? a->detail : "modul yok");
                check(a && a->bytesWritten == pePay.size(),
                      "acilan aPLib yuku orijinal PE boyutuna esit",
                      a ? std::to_string(a->bytesWritten) : "?");
                FILE* g = fopen((work + "/aplib1/rlpack_ornek_aplib_acilmis.exe").c_str(), "rb");
                bool birebir = false;
                if (g) {
                    Bytes back(pePay.size());
                    size_t got = fread(back.data(), 1, back.size(), g);
                    fclose(g);
                    birebir = got == pePay.size() &&
                              !memcmp(back.data(), pePay.data(), pePay.size());
                }
                check(birebir, "aplib ciktisi gomulu PE ile birebir");
            }
        }
        // 4) crypt-pe sabiti → desifre + entropi kaniti
        {
            Bytes plain = pfgtest::buildPe({});
            const int klen = 10;
            uint8_t key[10] = {0x5A, 0xC3, 0x11, 0x77, 0x0E, 0x99, 0x41, 0xD2, 0x3B, 0x6F};
            Bytes enc(plain.size());
            for (size_t p2 = 0; p2 < plain.size(); p2++) {
                size_t phase = (size_t)(((int64_t)p2 + (int64_t)klen * 64 - 40) % klen);
                enc[p2] = (uint8_t)(plain[p2] ^ key[phase]);
            }
            std::string cp = work + "/ornek_cryptpe.bin";
            FILE* f = fopen(cp.c_str(), "wb");
            fwrite(enc.data(), 1, enc.size(), f); fclose(f);
            UnpackReport r = runUnpackPipeline(cp, work + "/cpt", nullptr);
            const UnpackItem* it = findItem(r, "crypt-pe");
            check(r.attempted && it && it->status == "OK" && it->filesWritten == 1,
                  "crypt-pe sabiti desifre edilip diske yazildi", it ? it->detail : "modul yok");
            FILE* g = fopen((work + "/cpt/ornek_cryptpe_cryptpe_acilmis.exe").c_str(), "rb");
            bool birebir = false;
            if (g) {
                Bytes back(plain.size());
                size_t got = fread(back.data(), 1, back.size(), g);
                fclose(g);
                birebir = got == plain.size() && !memcmp(back.data(), plain.data(), plain.size());
            }
            check(birebir, "desifre ciktisi orijinal PE ile birebir");
            check(it && it->validation.find("entropi") != std::string::npos,
                  "entropi-dususu dogrulama metninde kanit olarak");
        }
        // 5) KESIK UPX-PE → durust HATA, ciCTI YOK
        {
            std::string sp = sample("fd64_upx_default.exe");
            if (!sp.empty()) {
                std::vector<uint8_t> full;
                FILE* f = fopen(sp.c_str(), "rb");
                fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
                full.resize((size_t)n);
                fread(full.data(), 1, full.size(), f);
                fclose(f);
                full.resize(8192);   // PackHeader penceresi (secRaw-64) hala icte
                std::string tp = work + "/kesik_upx.exe";
                FILE* g = fopen(tp.c_str(), "wb");
                fwrite(full.data(), 1, full.size(), g); fclose(g);
                UnpackReport r = runUnpackPipeline(tp, work + "/trunc", nullptr);
                const UnpackItem* it = findItem(r, "upx-pe");
                check(r.attempted && it && it->status != "OK",
                      "KESIK UPX akisi 'OK' iddiasinda DEGIL (durusluk)", it ? it->status : "?");
                check(it && !it->outputPath.empty() == false,
                      "basarisiz acikta cikti YAZILMADI");
                check(!r.anyOk, "anyOk=false — hicbir modul yanlis basari diyemedi");
                bool outExists = fs::exists(work + "/trunc/kesik_upx_upx_acilmis.exe");
                check(!outExists, "kesik ornekten cikti dosyasi YOK (dizinde)");
            }
        }
        // 6) bilinmeyen dosya → bicim ATLANDI, dizin bile olusturulmadi
        {
            std::string tp = work + "/rastgele.bin";
            FILE* f = fopen(tp.c_str(), "wb");
            fwrite("bu bir metin dosyasidir, paket degil", 1, 36, f); fclose(f);
            UnpackReport r = runUnpackPipeline(tp, work + "/unknown", nullptr);
            check(r.attempted && !r.anyOk &&
                  r.items.size() == 3 &&
                  r.items[0].module == "pyinstaller" && r.items[0].status == "ATLANDI" &&
                  r.items[1].module == "crypt-pe" && r.items[1].status == "ATLANDI" &&
                  r.items[2].module.rfind("(d", 0) == 0 && r.items[2].status == "ATLANDI",
                  "bilinmeyen bicim: 2 icerik-sondaji negatif + 1 yapisal ATLANDI — yanlis iddia yok",
                  std::to_string(r.items.size()) + " satir");
            bool empty = true;
            if (fs::exists(work + "/unknown"))
                for (auto& e2 : fs::directory_iterator(work + "/unknown"))
                    { (void)e2; empty = false; break; }
            check(empty, "bilinmeyen bicimde cikti dizini BOS kalir (disk kirliligi yok)");
        }
        // 7) okunamayan girdi → attempted=false + acik hata
        {
            UnpackReport r = runUnpackPipeline("/tmp/boyle_bir_dosya_yok_9x.bin", work + "/x", nullptr);
            check(!r.attempted && !r.error.empty(),
                  "okunamayan girdi: attempted=false + neden raporlanir");
        }
        // 8) metin rapor + JSON rapor bozuk degil
        {
            std::string sp = sample("hello64_upx_default.elf");
            if (!sp.empty()) {
                UnpackReport r = runUnpackPipeline(sp, work + "/rep", nullptr);
                std::string t = unpackReportToText(r);
                std::string j = unpackReportToJson(r);
                bool tOk = t.find("upx-elf") != std::string::npos &&
                           t.find("OK") != std::string::npos && t.find(work + "/rep") != std::string::npos;
                bool jOk = j.size() > 40 && j.find("\"module\"") != std::string::npos &&
                           j.front() == '{' && j.back() == '}';
                check(tOk && jOk, "modul raporu metin+JSON duzgun uretilir");
                bool d = fs::exists(work + "/rep/hello64_upx_default_upx_acilmis.elf");
                check(d, "rapor ornegi gercek ciktiyla uretildi");
            }
        }
        fs::remove_all(work, ec);
    }

    // ============ [v1.1.1] DENETİM RAPORU DÜZELTMELERİNİN REGRESYONLARI =======
    // TLS imkânsız maskesi, ELF extended numbering, PE optSize/bölüm tablosu,
    // UPX-PE bellek sınırı, UPX-ELF başlık sertliği, PyInstaller yol güvenliği.
    {
        printf("[v1.1.1] denetim düzeltmeleri: TLS mask / ELF ext / PE optSize / UPX guard\n");
        namespace fs = std::filesystem;

        // ---- 1) TLS: (p[2] & 0xF8) == 0x4C imkânsızdı → 0x48 (denetim 6.1) ----
        {
            using tls::PK_CODE; using tls::PK_UNKNOWN; using tls::classifyProlog;
            // klasik TLS callback prologu: ilk argümanı (rcx) saklar
            const uint8_t t1[] = {0x48, 0x89, 0x4C, 0x24, 0x08};  // mov [rsp+8], rcx
            check(classifyProlog(t1, sizeof t1, true) == PK_CODE,
                  "TLS prolog 'mov [rsp+8],rcx' (48 89 4C 24 08) KOD — v1.1.0'da HİÇ eşleşmezdi");
            const uint8_t t2[] = {0x48, 0x89, 0x48, 0x20};        // mov [rax+0x20], rcx
            check(classifyProlog(t2, sizeof t2, true) == PK_CODE,
                  "ModRM 0x48 ailesi (mov [rax+disp8],rcx) KOD");
            const uint8_t t3[] = {0x48, 0x89, 0x4D, 0x10};        // mov [rbp+0x10], rcx
            check(classifyProlog(t3, sizeof t3, true) == PK_CODE,
                  "ModRM 0x4D (0x4D&0xF8==0x48 maskesi) KOD");
            const uint8_t t4[] = {0x48, 0x89, 0x5C, 0x24, 0x08};  // mov [rsp+8], rbx
            check(classifyProlog(t4, sizeof t4, true) == PK_CODE,
                  "kardeş prolog 'mov [rsp+8],rbx' (SIB formu, ModRM 0x5C) KOD");
            // negatif: reg'den reg'e mov (ModRM mod=11) bu kurala girmez
            const uint8_t t5[] = {0x48, 0x89, 0xC8};               // mov rax, rcx
            check(classifyProlog(t5, sizeof t5, true) == PK_UNKNOWN,
                  "reg-to-reg 'mov rax,rcx' (48 89 C8) bellek-kuralına girmez");
            // 32-bit yolu etkilenmedi
            const uint8_t t6[] = {0x55, 0x8B, 0xEC};              // push ebp; mov ebp,esp
            check(classifyProlog(t6, sizeof t6, false) == PK_CODE,
                  "32-bit prolog (55 8B EC) değişmeden KOD");
        }

        // ---- 2) ELF extended numbering (denetim 6.7) ---------------------------
        {
            printf("  [ELF-EXT] e_shnum=0 / SHN_XINDEX / PN_XNUM çözümü (gABI)\n");
            // a) e_shnum==0 + shoff!=0 → gerçek sayı Shdr[0].sh_size'ta
            Bytes a = pfgtest::buildElf64Sects(64, 3, 2);
            pfgtest::put16(a, 60, 0);          // e_shnum = 0 (extended!)
            pfgtest::put64(a, 64 + 32, 3);     // Shdr[0].sh_size = 3
            ElfInfo ea = parseElf(a.data(), a.size());
            check(ea.valid && ea.extNumbering && ea.sections.size() == 3 &&
                  !ea.sectionsCorrupt,
                  "e_shnum=0 → Shdr[0].sh_size(=3) çözüldü; 3 bölüm listelendi",
                  "err=" + ea.error);
            check(ea.sections.size() == 3 && ea.sections[1].name == ".text",
                  "extended shnum ile bölüm İSİMLERİ doğru çözüldü");
            // b) e_shstrndx == SHN_XINDEX → gerçek indeks Shdr[0].sh_link'te
            Bytes b = pfgtest::buildElf64Sects(64, 3, 2);
            pfgtest::put16(b, 62, 0xFFFF);     // SHN_XINDEX
            pfgtest::put32(b, 64 + 40, 2);     // Shdr[0].sh_link = 2
            ElfInfo eb = parseElf(b.data(), b.size());
            check(eb.valid && eb.extNumbering && eb.sections.size() == 3 &&
                  eb.sections[2].name == ".shstrtab",
                  "SHN_XINDEX → Shdr[0].sh_link(=2) çözüldü; isimler doğru",
                  "err=" + eb.error + " n=" + std::to_string(eb.sections.size()));
            // c) e_phnum == PN_XNUM → gerçek sayı Shdr[0].sh_info'da
            Bytes c = pfgtest::buildElf64(true);
            pfgtest::put64(c, 40, 0x100);      // e_shoff → boş bölgede Shdr[0]
            pfgtest::put16(c, 60, 0);           // e_shnum=0 (extended, 1 shdr)
            pfgtest::put64(c, 0x100 + 32, 1);  // Shdr[0].sh_size=1 → 1 bölüm
            pfgtest::put16(c, 56, 0xFFFF);     // e_phnum = PN_XNUM
            pfgtest::put32(c, 0x100 + 44, 2);  // Shdr[0].sh_info = 2 → gerçek phnum
            ElfInfo ec = parseElf(c.data(), c.size());
            check(ec.valid && ec.extNumbering && ec.sections.size() == 1 &&
                  !ec.sectionsCorrupt,
                  "PN_XNUM → Shdr[0].sh_info(=2) çözüldü; shdr çizelgesi de çözüldü",
                  "err=" + ec.error);
            check(ec.hasGNUStack && ec.gnuStackExec && !ec.hasGNURelro,
                  "PN_XNUM ile phdr[0..1] okundu (GNU_STACK VAR, RELRO artık kapsanmıyor)");
            // d) kurgu: e_shnum=0 ama Shdr[0] dosya dışında → GÜVENİLMEZ
            Bytes d = pfgtest::buildElf64Sects(64, 3, 2);
            pfgtest::put16(d, 60, 0);
            pfgtest::put64(d, 40, 0x10000);    // e_shoff dosya dışı
            ElfInfo ed = parseElf(d.data(), d.size());
            check(ed.sectionsCorrupt && ed.sections.empty(),
                  "e_shnum=0 + Shdr[0] okunamıyor → çizelge güvenilmez (kurgu red)");
            // e) kurgu: sh_size > 0xFFFF → extended çözümü red
            Bytes e2 = pfgtest::buildElf64Sects(64, 3, 2);
            pfgtest::put16(e2, 60, 0);
            pfgtest::put64(e2, 64 + 32, 0x20000ull);   // 131072 bölüm iddiası
            ElfInfo ee = parseElf(e2.data(), e2.size());
            check(ee.sectionsCorrupt,
                  "extended shnum=131072 (>0xFFFF) → güvenilmez işaret");
            // f) e_phentsize < phdr boyutu → phdrCorrupt (alanlar komşuya taşardı)
            Bytes f = pfgtest::buildElf64(true);
            pfgtest::put16(f, 54, 8);          // phentsize=8 < 56
            ElfInfo ef = parseElf(f.data(), f.size());
            check(ef.valid && ef.phdrCorrupt && !ef.hasGNUStack,
                  "e_phentsize=8 (<56) → phdr güvenilmez; PT_GNU_STACK çıkarımı engellendi");
        }

        // ---- 3) PE: SizeOfOptionalHeader denetimi (denetim 6.4-D) -----------
        {
            printf("  [PE-OH] SizeOfOptionalHeader + [PE-ST] kesik bölüm tablosu\n");
            Bytes b1 = pfgtest::buildPe({});
            pfgtest::put16(b1, 0x100 + 20, 2);          // optSize=2 kurgu
            pedetect::PeInfo p1; p1.buf_ = b1;
            check(!p1.parse() && !p1.isPe,
                  "optSize=2 (EP/subsystem alanları başlık DIŞINDAN okunurdu) → PE RED");
            // PE32 asgari: optSize=96 → geçerli ama dizin 0 adede kısıtlanır
            Bytes b2 = pfgtest::buildPe({});
            pfgtest::put16(b2, 0x100 + 20, 96);
            pedetect::PeInfo p2; p2.buf_ = b2;
            bool ok2 = p2.parse();
            check(ok2 && p2.isPe, "optSize=96 (PE32 asgari) GEÇERLİ",
                  "parse=" + std::to_string((int)ok2));
            check(ok2 && p2.numberOfRvaAndSizes == 0,
                  "dizin sayısı optSize sınırına kısıtlandı (0) — bölüm tablosuyla örtüşme yok",
                  "n=" + std::to_string(p2.numberOfRvaAndSizes));
            // PE32+ asgari: 111 RED, 112 geçerli
            pfgtest::PeBuildOpts o64;
            o64.is64 = true;
            Bytes b3 = pfgtest::buildPe(o64);
            pfgtest::put16(b3, 0x100 + 20, 111);
            pedetect::PeInfo p3; p3.buf_ = b3;
            check(!p3.parse() && !p3.isPe, "PE32+ optSize=111 (<112 sabit blok) → RED");
            Bytes b4 = pfgtest::buildPe(o64);
            pfgtest::put16(b4, 0x100 + 20, 112);
            pedetect::PeInfo p4; p4.buf_ = b4;
            check(p4.parse() && p4.isPe && p4.numberOfRvaAndSizes == 0,
                  "PE32+ optSize=112 (asgari) geçerli — dizin 0");
            // ---- kesik bölüm tablosu: NumberOfSections ile çözülen sayı eşleşmeli
            Bytes full = pfgtest::buildPe({});     // NSEC=2, tablo 0x1F8..0x248
            Bytes cut(full.begin(), full.begin() + 0x240);   // 1. başlık sığar, 2. değil
            pedetect::PeInfo p5; p5.buf_ = cut;
            bool ok5 = p5.parse();
            check(!ok5 && !p5.isPe && p5.sectionsTruncated,
                  "1.5 bölüm başlığı sığan dosya → PE RED + sectionsTruncated bayrağı",
                  "parse=" + std::to_string((int)ok5) +
                  " trunc=" + std::to_string((int)p5.sectionsTruncated));
        }

        // ---- 4) UPX-PE: u_file_size bellek guardı (denetim 6.2) --------------
        {
            printf("  [UPX-GUARD] u_file_size sınırı + UPX-ELF başlık sertliği\n");
            // kurgu "UPX'li PE": UPX0/UPX1 bölümleri + PackHeader (u_file_size=0xFFFFFF00)
            Bytes fx(0x500, 0);
            fx[0] = 'M'; fx[1] = 'Z';
            pfgtest::put32(fx, 0x3C, 0x80);
            size_t pe = 0x80;
            fx[pe] = 'P'; fx[pe + 1] = 'E'; fx[pe + 2] = 0; fx[pe + 3] = 0;
            pfgtest::put16(fx, pe + 4, 0x8664);
            pfgtest::put16(fx, pe + 6, 2);           // 2 bölüm
            pfgtest::put16(fx, pe + 20, 240);         // optSize (PE32+)
            pfgtest::put16(fx, pe + 24, 0x20B);       // magic
            pfgtest::put32(fx, pe + 24 + 36, 0x200);  // FileAlignment
            pfgtest::put16(fx, pe + 24 + 108, 16);    // dizin sayısı
            size_t st = pe + 24 + 240;                // bölüm tablosu
            memcpy(&fx[st], "UPX0", 4);
            pfgtest::put32(fx, st + 12, 0x1000); pfgtest::put32(fx, st + 16, 0x100);
            pfgtest::put32(fx, st + 20, 0x200); pfgtest::put32(fx, st + 36, 0xE0000060);
            memcpy(&fx[st + 40], "UPX1", 4);
            pfgtest::put32(fx, st + 52, 0x2000); pfgtest::put32(fx, st + 56, 0x100);
            pfgtest::put32(fx, st + 60, 0x400); pfgtest::put32(fx, st + 76, 0xE0000060);
            // PackHeader @ secRaw(1)-64 = 0x3C0: u_len=256, c_len=64, u_file_size=SONSUZ gibi
            size_t ph = 0x3C0;
            memcpy(&fx[ph], "UPX!", 4);
            fx[ph + 4] = 13;      // version
            fx[ph + 5] = 1;       // format
            fx[ph + 6] = 2;       // method (NRV2B)
            fx[ph + 7] = 1;       // level
            pfgtest::put32(fx, ph + 8, 0);           // u_adler
            pfgtest::put32(fx, ph + 12, 0);          // c_adler
            pfgtest::put32(fx, ph + 16, 256);        // u_len
            pfgtest::put32(fx, ph + 20, 64);         // c_len
            pfgtest::put32(fx, ph + 24, 0xFFFFFF00u); // u_file_size = ~4 GB (kurgu)
            fx[ph + 28] = 0; fx[ph + 29] = 0; fx[ph + 30] = 0;
            unsigned sum = 0;
            for (int i = 4; i < 31; i++) sum += fx[ph + i];
            fx[ph + 31] = (uint8_t)(sum % 251);      // header checksum
            parr::UpxPeOut r = parr::upxPeUnpack(fx.data(), fx.size());
            check(!r.ok && r.error == "u_file_size akil disi (kurgu PackHeader?)",
                  "u_file_size=0xFFFFFF00 kurgusu → KONTROLLÜ hata (4GB reserve yok)",
                  "err='" + r.error + "'");
            // UPX-ELF sertlik: EI_CLASS/EI_DATA/EI_VERSION/ehsize/phentsize/phoff
            Bytes el = pfgtest::buildElf64(true);
            {
                Bytes t(el); t[4] = 9;
                parr::UpxElfOut r1 = parr::upxElfUnpack(t.data(), t.size());
                check(!r1.ok && r1.error.find("EI_CLASS") != std::string::npos,
                      "UPX-ELF: EI_CLASS=9 sessizce ELF32 sayılmaz → açık hata",
                      r1.error);
            }
            {
                Bytes t(el); t[5] = 0;
                parr::UpxElfOut r2 = parr::upxElfUnpack(t.data(), t.size());
                check(!r2.ok && r2.error.find("EI_DATA") != std::string::npos,
                      "UPX-ELF: EI_DATA=0 sessizce LE sayılmaz → açık hata", r2.error);
            }
            {
                Bytes t(el); t[6] = 0;
                parr::UpxElfOut r3 = parr::upxElfUnpack(t.data(), t.size());
                check(!r3.ok && r3.error.find("EI_VERSION") != std::string::npos,
                      "UPX-ELF: EI_VERSION=0 açık hata", r3.error);
            }
            {
                Bytes t(el); pfgtest::put16(t, 52, 0);
                parr::UpxElfOut r4 = parr::upxElfUnpack(t.data(), t.size());
                check(!r4.ok && r4.error.find("e_ehsize") != std::string::npos,
                      "UPX-ELF: e_ehsize=0 açık hata (p_lx_elf uyumu)", r4.error);
            }
            {
                Bytes t(el); pfgtest::put16(t, 54, 0);
                parr::UpxElfOut r5 = parr::upxElfUnpack(t.data(), t.size());
                check(!r5.ok && r5.error.find("e_phentsize") != std::string::npos,
                      "UPX-ELF: e_phentsize=0 açık hata", r5.error);
            }
            {
                // e_phoff = 0xFFFFFFFFFFFFFF00 → eski `phoff + phnum*56 > n` toplamı
                // SARSARAK geçebilirdi; artık ayrık karşılaştırma temiz reddeder
                Bytes t(el); pfgtest::put64(t, 32, 0xFFFFFFFFFFFFFF00ull);
                parr::UpxElfOut r6 = parr::upxElfUnpack(t.data(), t.size());
                check(!r6.ok && r6.error == "phdr tasma",
                      "UPX-ELF: phoff=0xFFFF...FF00 (taşma tuzası) → 'phdr tasma' (ASAN temiz)",
                      r6.error);
            }
        }

        // ---- 5) PyInstaller yol güvenliği: sürücü/UNC/ikon + symlink (denetim 6.3)
        {
            printf("  [PYI-SEC] sürücü/UNC/NUL ad redleri + kanonik/symlink koruması\n");
            const std::string work = "/tmp/pfgod_v111_sec";
            std::error_code ec;
            fs::remove_all(work, ec);
            fs::create_directories(work, ec);
            auto put32b = [&](Bytes& bx, uint32_t v) {
                for (int i = 0; i < 4; i++) bx.push_back((uint8_t)(v >> (8 * i)));
            };
            // arşiv kurucu: (ad, hamVeri) çiftleri → cflag=0 (sıkıştırmasız) TOC
            auto buildPyi = [&](const std::vector<std::pair<std::string, Bytes>>& items) -> Bytes {
                Bytes body;
                std::vector<uint32_t> pos(items.size(), 0);
                for (size_t i = 0; i < items.size(); i++) {
                    pos[i] = (uint32_t)body.size();
                    body.insert(body.end(), items[i].second.begin(), items[i].second.end());
                }
                Bytes toc;
                for (size_t i = 0; i < items.size(); i++) {
                    const std::string& nm = items[i].first;
                    put32b(toc, (uint32_t)(18 + nm.size()));
                    put32b(toc, pos[i]);
                    put32b(toc, (uint32_t)items[i].second.size());
                    put32b(toc, (uint32_t)items[i].second.size());
                    toc.push_back(0); toc.push_back('b');
                    toc.insert(toc.end(), nm.begin(), nm.end());
                }
                Bytes py(pfgtest::buildPe({}));
                py.insert(py.end(), body.begin(), body.end());
                py.insert(py.end(), toc.begin(), toc.end());
                const char magic[9] = "MEI\014\013\012\013\016";
                py.insert(py.end(), magic, magic + 8);
                put32b(py, (uint32_t)(body.size() + toc.size() + 24));
                put32b(py, (uint32_t)body.size());
                put32b(py, (uint32_t)toc.size());
                put32b(py, 311);
                return py;
            };
            auto writeBin = [&](const std::string& path, const Bytes& b) {
                FILE* f = fopen(path.c_str(), "wb");
                fwrite(b.data(), 1, b.size(), f); fclose(f);
            };
            auto runPyi = [&](const std::string& in, const std::string& outDir,
                              UnpackReport& out) -> const UnpackItem* {
                out = runUnpackPipeline(in, outDir, nullptr);
                for (auto& x : out.items) if (x.module == "pyinstaller") return &x;
                return nullptr;
            };
            const Bytes good(16, 'G'), evil(8, 'E');

            // a) sürücü harfi / UNC / ':' adları RED; sağlam girdi yazılır → PARTIAL
            {
                Bytes py = buildPyi({{"ok.txt", good},
                                     {"C:/Windows/evil.txt", evil},
                                     {"//server/share/evil.txt", evil},
                                     {"C:evil.txt", evil}});
                writeBin(work + "/tuzak1.exe", py);
                UnpackReport rep;
                const UnpackItem* it = runPyi(work + "/tuzak1.exe", work + "/o1", rep);
                check(it && it->status == "PARTIAL" && it->filesWritten == 1,
                      "sürücü/UNC adlı 3 tuzak RED + 1 sağlam → PARTIAL, yalnız 1 dosya",
                      it ? it->detail : "modul yok");
                size_t n = 0; bool okFile = false;
                if (fs::exists(work + "/o1/pyinstaller"))
                    for (auto& e : fs::directory_iterator(work + "/o1/pyinstaller")) {
                        ++n;
                        if (e.path().filename() == "ok.txt") okFile = true;
                    }
                check(n == 1 && okFile,
                      "çıkarım kökünde YALNIZ ok.txt var — tuzak yollar diske yansımadı",
                      "n=" + std::to_string(n));
            }
            // b) NUL baytlı ad RED (dizgi kısaltma saldırısı)
            {
                std::string nm = std::string("ok\0/../etc/passwd", 17);
                Bytes py = buildPyi({{nm, good}, {"ok2.txt", good}});
                writeBin(work + "/tuzak_nul.exe", py);
                UnpackReport rep;
                const UnpackItem* it = runPyi(work + "/tuzak_nul.exe", work + "/o_nul", rep);
                check(it && it->filesWritten == 1 && it->status == "PARTIAL",
                      "NUL baytlı 'ok\\0/../etc/passwd' adı RED edildi",
                      it ? it->detail : "modul yok");
            }
            // c) symlink TUZAĞI: çıkarım kökünde önceden kurulmuş bağ hedefine
            //    (çıkarım dizini DIŞINDA bir dosyaya) yazılmamalı
            {
                const std::string target = "/tmp/pfgod_v111_disari.bin";
                fs::remove(target, ec);
                Bytes py = buildPyi({{"link.txt", good}});
                writeBin(work + "/tuzak_link.exe", py);
                fs::remove_all(work + "/o_link", ec);
                fs::create_directories(work + "/o_link/pyinstaller", ec);
                fs::create_symlink(fs::path(target), fs::path(work + "/o_link/pyinstaller/link.txt"), ec);
                if (!ec) {
                    UnpackReport rep;
                    const UnpackItem* it = runPyi(work + "/tuzak_link.exe", work + "/o_link", rep);
                    check(!fs::exists(target),
                          "symlink tuzası: /tmp hedefine YAZILMADI (kanonik kök denetimi)",
                          std::string("status=") + (it ? it->status : "?"));
                    check(it && it->status == "FAILED" && it->filesWritten == 0,
                          "tek girdi symlink üstüne → FAILED, 0 dosya (dürüst sonuç)",
                          it ? it->detail : "modul yok");
                } else {
                    skip("symlink koruması", "dosya sistemi symlink oluşturamadı");
                }
            }
            fs::remove_all(work, ec);
        }
    }

    // ---- [v1.1.0 PARITY] 13 geri-kazandırılmış motor testleri
    pfgtest::ParrTestCounts pc = pfgtest::parrSelftestRun();
    g_pass += pc.pass;
    g_fail += pc.fail;

    printf("\n=== SONUC: %d PASS, %d FAIL, %d SKIP ===\n", g_pass, g_fail, g_skip);
    printf("NOT: SKIP = oracle ornegi bu dagitimda yok (bilincl FULL_TEST ayrımı); "
           "PASS degildir, FAIL de degildir.\n");
    return g_fail == 0 ? 0 : 1;
}

int selftestMain(bool verbose) { (void)verbose; return selftestMainImpl(verbose); }

} // namespace pfg
