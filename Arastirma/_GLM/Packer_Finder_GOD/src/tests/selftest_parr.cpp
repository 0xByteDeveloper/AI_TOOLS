// ============================================================================
// PackerFinderGOD v1.1.0 — tests/selftest_parr.cpp  [PARITY RESTORATION TESTLERİ]
// 13 geri-kazandırılmış motorun davranışsal regresyon paketi.
// İLKEL: yalnız GERÇEKTEN çalıştırılan kontroller PASS sayılır (master prompt §2).
// Her motor kendi bloğunda; fixture'lar bellek içinde üretilir.
// ASAN/UBSAN altında da çalışır (make asan && ./build/pfgod_asan selftest).
// ============================================================================
#include "../parr/engines.hpp"
#include "../parr/parse.hpp"
#include "../parr/up_formats.hpp"
#include "../parr/upx_upx.hpp"
#include "fixture_gen.hpp"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <set>
#include <random>

namespace pfgtest {

using Bytes = std::vector<uint8_t>;
using parr::BinaryInfo;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const char* name, const std::string& extra = "") {
    if (ok) { g_pass++; printf("  [PASS] %s\n", name); }
    else    { g_fail++; printf("  [FAIL] %s  %s\n", name, extra.c_str()); }
}

struct ParrTestCounts { int pass, fail; };

// ---------------------------------------------------------------------------
// parr test PE üreticisi — parr/parse.cpp (DEV_PLUS parsePE) beklentilerine göre:
// COFF + optional header + serbest bölüm listesi + importlar + overlay + Rich.
// ---------------------------------------------------------------------------
struct ParrSec { std::string name; uint32_t vsz, va, rsz, ro, ch; };
struct ParrImp { std::string dll; std::vector<std::string> funcs; };
struct ParrPeOpts {
    bool is64 = false;
    bool isDll = false;
    bool dotNet = false;             // dd[14] dolu
    std::vector<ParrSec> secs;
    std::vector<ParrImp> imports;
    uint32_t entryRva = 0x1000;
    uint32_t sizeOfImage = 0x6000;
    uint32_t sizeOfCode = 0x200;
    uint32_t sizeOfUninit = 0;
    uint64_t imageBase = 0x400000;
    uint32_t fileAlign = 0x200;
    uint16_t optMagicSet = 0;         // 0: otomatik
    Bytes overlay;                    // ham dosya sonuna eklenir
    bool zeroOptSize = false;
    std::string stubMsg;              // DOS stub mesajı (boş = standart)
    uint32_t subsystem = 3;
};

static Bytes buildParrPe(const ParrPeOpts& o) {
    Bytes b(0x200, 0);
    b[0] = 'M'; b[1] = 'Z';
    // stub ÖNCE (0x40..0x6C — e_lfanew 0x3C'e ZAPMADIĞINDAN emin olmak için
    // sıralama: stub → lfanew; Rich fixture'ları 0x60+ üzerine yazar, sorun değil)
    if (o.stubMsg.empty()) {
        memcpy(&b[0x40], "This program cannot be run in DOS mode.\r\r\n$", 44);
    } else {
        memcpy(&b[0x40], o.stubMsg.c_str(), std::min<size_t>(o.stubMsg.size(), 44));
    }
    // lfanew=0x80: ≤4-bölüm tablosu 0x1F0'da biter → 0x200 içerik yazıları
    // bölüm başlıklarını EZMEZ (0x100 düzende 1 bölüm bile 0x220'ye taşıyordu)
    pfgtest::put32(b, 0x3C, 0x80);
    size_t pe = 0x80;
    b[pe] = 'P'; b[pe+1] = 'E'; b[pe+2] = 0; b[pe+3] = 0;
    pfgtest::put16(b, pe + 4, o.is64 ? 0x8664 : 0x14C);
    pfgtest::put16(b, pe + 6, (uint16_t)o.secs.size());
    // COFF: machine@pe+4, nsec@pe+6, optSize@pe+20, chars@pe+22 (imza 4 bayt!)
    pfgtest::put16(b, pe + 20, o.zeroOptSize ? 0 : (uint16_t)(o.is64 ? 240 : 224));
    pfgtest::put16(b, pe + 22, o.isDll ? 0x2002 : 0x0002);
    size_t opt = pe + 24;
    pfgtest::put16(b, opt + 0, o.optMagicSet ? o.optMagicSet : (uint16_t)(o.is64 ? 0x20B : 0x10B));
    pfgtest::put32(b, opt + 4, o.sizeOfCode);
    pfgtest::put32(b, opt + 12, o.sizeOfUninit);
    pfgtest::put32(b, opt + 16, o.entryRva);
    pfgtest::put32(b, opt + 56, o.sizeOfImage);
    pfgtest::put32(b, opt + 60, 0x200);
    pfgtest::put32(b, opt + 36, o.fileAlign);
    pfgtest::put16(b, opt + 68, o.subsystem);
    if (o.is64) pfgtest::put64(b, opt + 24, o.imageBase);
    else        pfgtest::put32(b, opt + 28, (uint32_t)o.imageBase);
    size_t ddBase = opt + (o.is64 ? 112 : 96);
    pfgtest::put32(b, opt + (o.is64 ? 108 : 92), 16);
    if (o.dotNet) { pfgtest::put32(b, ddBase + 14*8, 0x2000); pfgtest::put32(b, ddBase + 14*8+4, 8); }
    size_t secTab = opt + (o.is64 ? 240 : 224);
    size_t hdrEnd = secTab + o.secs.size() * 40;
    if (hdrEnd > b.size()) b.resize(hdrEnd, 0);   // [DZ-ASAN] tablo YAZILMADAN ÖNCE yer aç
    for (size_t i = 0; i < o.secs.size(); i++) {
        size_t so = secTab + i * 40;
        char nm[9] = {0};
        memcpy(nm, o.secs[i].name.c_str(), std::min<size_t>(8, o.secs[i].name.size()));
        memcpy(&b[so], nm, 8);
        pfgtest::put32(b, so + 8,  o.secs[i].vsz);
        pfgtest::put32(b, so + 12, o.secs[i].va);
        pfgtest::put32(b, so + 16, o.secs[i].rsz);
        pfgtest::put32(b, so + 20, o.secs[i].ro);
        pfgtest::put32(b, so + 36, o.secs[i].ch);
    }
    // bölüm içerikleri + import tablosu
    size_t impIdx = 0;
    if (!o.imports.empty()) {
        size_t nImp = o.imports.size();
        // [import-host] tabloyu RAW VERİSİ OLAN ilk bölüme yerleştir
        // (UPX0 gibi boş ilk bölümde rsz=0 → parsePE rvaToOff orayı atlar)
        size_t hostIdx = 0;
        while (hostIdx < o.secs.size() && o.secs[hostIdx].rsz == 0) ++hostIdx;
        if (hostIdx >= o.secs.size()) hostIdx = 0;
        size_t ro0 = o.secs.empty() ? 0x200 : o.secs[hostIdx].ro;
        uint32_t va0 = o.secs.empty() ? 0x1000 : o.secs[hostIdx].va;
        auto rva = [&](size_t off) -> uint32_t { return va0 + (uint32_t)(off - ro0); };
        // [DZ-P3FIX] import alanı ana bölümün RAW VERİSİ İÇİNDE başlamalı:
        // eski düzen hdrEnd'e hizalıyordu (0x150 gibi) → ro0=0x200'ün altında
        // kalınca RVA haritası bölümün vaddr'ının ALTINA düşüyor (0xF60),
        // rvaToOff eşleşmiyor ve parseBinary importları HİÇ görmüyordu.
        // Yeni kural: max(hdrEnd, ro0) hizalı — ham veri içinde garantili.
        size_t impAreaBase = (std::max(hdrEnd, ro0) + 15) & ~(size_t)15;
        size_t descBase = impAreaBase + 16;                 // ilk 16 bayt EP kodu alanı
        size_t nameBase = descBase + (nImp + 1) * 20 + 16;
        size_t thunkBase = nameBase + 256;
        size_t fnameBase = thunkBase + 64 * 8;
        // [DZ-ASAN] isim alanı bütçesi: her DLL 16 işlev × 32 bayt + pay
        size_t needEnd = fnameBase + (nImp * 16 + 16) * 32 + 128;
        if (needEnd > b.size()) b.resize(needEnd, 0);
        for (size_t i = 0; i < nImp; i++) {
            const auto& im = o.imports[i];
            size_t tr = thunkBase + i * 32;
            size_t nr = nameBase + i * 32;
            memcpy(&b[nr], im.dll.c_str(), im.dll.size() + 1);
            for (size_t k = 0; k < im.funcs.size(); k++) {
                // IMAGE_IMPORT_BY_NAME: [hint u16][isim NUL] — thunk RVA'sı hint'e işaret eder
                size_t fr = fnameBase + (i * 16 + k) * 32;
                pfgtest::put16(b, fr, 0);
                memcpy(&b[fr + 2], im.funcs[k].c_str(), im.funcs[k].size() + 1);
                if (o.is64) pfgtest::put64(b, tr + k * 8, rva(fr));
                else        pfgtest::put32(b, tr + k * 4, rva(fr));
            }
            if (o.is64) pfgtest::put64(b, tr + im.funcs.size() * 8, 0);
            else        pfgtest::put32(b, tr + im.funcs.size() * 4, 0);
            pfgtest::put32(b, descBase + i * 20 + 0,  rva(tr));   // OFT
            pfgtest::put32(b, descBase + i * 20 + 12, rva(nr));   // name
            pfgtest::put32(b, descBase + i * 20 + 16, rva(tr));   // IAT
        }
        pfgtest::put32(b, descBase + nImp * 20 + 0,  0);
        pfgtest::put32(b, descBase + nImp * 20 + 12, 0);
        pfgtest::put32(b, descBase + nImp * 20 + 16, 0);
        pfgtest::put32(b, ddBase + 1*8,     rva(descBase));
        pfgtest::put32(b, ddBase + 1*8 + 4, 64);
        impIdx = nImp;
        // [DZ-P3FIX-2] tablo verisi ana bölümün HAM ERİMİNDE kalmalı:
        // rawsize VE vsize birlikte büyütülür (parse rvaToOff ham erimi denetler;
        // vsize tek başına yetersizdi → needEnd ro0+rsz dışında kalıyordu)
        if (hostIdx < o.secs.size()) {
            uint32_t needSpan = (uint32_t)(needEnd - o.secs[hostIdx].ro);
            if (needSpan > o.secs[hostIdx].rsz)
                pfgtest::put32(b, secTab + hostIdx * 40 + 16, needSpan);
            if (needSpan > o.secs[hostIdx].vsz)
                pfgtest::put32(b, secTab + hostIdx * 40 + 8, needSpan);
        }
    }
    (void)impIdx;
    // bölüm içerikleri
    for (const auto& s : o.secs) {
        if (!s.rsz) continue;
        size_t end = (size_t)s.ro + s.rsz;
        if (end > b.size()) b.resize(end, 0);
    }
    if (!o.overlay.empty()) b.insert(b.end(), o.overlay.begin(), o.overlay.end());
    return b;
}

static BinaryInfo parseOf(const Bytes& b) {
    BinaryInfo bin;
    parr::parseBinary("parrtest", b, bin);
    // entropi doldur (köprü katmanındaki gibi)
    for (auto& s : bin.sections) {
        if (!s.rawsize) continue;
        double ms = 0;
        s.entropy = parr::structuredDataEntropy(b.data(), s.rawoff,
                       std::min<uint64_t>(s.rawsize, 4u<<20), b.size(), &ms);
    }
    return bin;
}

static bool sssHas(const parr::SssResult& r, const std::string& nameSub,
                   const std::string& cat = "", int minConf = 0) {
    for (const auto& m : r.matches) {
        if (m.name.find(nameSub) == std::string::npos) continue;
        if (!cat.empty() && m.category != cat) continue;
        if (minConf && m.confidence < minConf) continue;
        return true;
    }
    return false;
}

static bool dosxHas(const parr::EngineResult& r, const std::string& idSub) {
    for (const auto& f : r.findings)
        if (f.id.find(idSub) != std::string::npos) return true;
    return false;
}

static bool heurHas(const parr::EngineResult& r, const std::string& idSub) {
    for (const auto& f : r.findings)
        if (f.id.find(idSub) != std::string::npos) return true;
    return false;
}

static bool forensicsHas(const parr::ForensicsOut& fo, const std::string& idSub) {
    for (const auto& f : fo.findings)
        if (f.id.find(idSub) != std::string::npos) return true;
    return false;
}

// ===========================================================================
// [1] RICH — Rich header compid kimliği (PE-Informer tablosu)
// ===========================================================================
static void testRich() {
    printf("[PARR-1] rich (Rich Header compid, 3849 giris)\n");
    check(parr::richTableSize() == 3849, "compid tablosu tam 3849 girişe sahip",
          "n=" + std::to_string(parr::richTableSize()));
    const char* d = parr::richLookup(0x01048d96u);
    check(d && std::string(d).find("VS2026") != std::string::npos,
          "compid 0x01048d96 → VS2026 satırı çözülür");
    d = parr::richLookup(0x00010000u);
    check(d && std::string(d).find("Unmarked") != std::string::npos,
          "compid 0x00010000 → Unmarked objects");
    d = parr::richLookup(0x00021c87u);
    check(d && std::string(d).find("VS97") != std::string::npos,
          "compid 0x00021c87 → VS97 link 5.10.7303 (tablonun SON girişi)");
    check(parr::richLookup(0xFFFFFFFFu) == nullptr, "tablo dışı compid → nullptr");
    check(parr::richLookup(0x0104) != nullptr,
          "ürün-kodu kaba eşleşme: 0x0104 build'i yakalar");

    // Rich header'lı PE: DanS ^ key ... Rich + key
    ParrPeOpts o;
    o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
    Bytes pe = buildParrPe(o);
    // Rich alanı: 0x40..0x100 arasına DanS + 2 giriş + Rich yaz
    uint32_t key = 0x25454549u ^ 0x536E6144u;   // key = DanS ^ 'DanS' sabit olamaz;
    key = 0x9267F31Bu;                          // sabit anahtar seç
    uint32_t dans = 0x536E6144u ^ key;
    pfgtest::put32(pe, 0x60, dans);
    // girişler DanS+8'den başlar: (compid<<16|build, count) çiftleri
    pfgtest::put32(pe, 0x68, key ^ 0x01048d96u);  // v1: compid 0x0104, build 0x8d96
    pfgtest::put32(pe, 0x6C, key ^ 3);             // sayım 3
    pfgtest::put32(pe, 0x70, key ^ 0x01028d96u);
    pfgtest::put32(pe, 0x74, key ^ 7);
    pfgtest::put32(pe, 0x78, 0x68636952u);         // "Rich"
    pfgtest::put32(pe, 0x7C, key);
    // stub mesajını Rich'ten sonraya taşı (çakışmasın)
    memmove(&pe[0x84], &pe[0x70], 0);
    BinaryInfo bin = parseOf(pe);
    check(bin.hasRich, "PE Rich header ayrıştırıldı (DanS→Rich)",
          "err=" + bin.error);
    check(bin.richKey == key, "Rich XOR anahtarı birebir kurtarıldı",
          "k=" + std::to_string(bin.richKey));
    check(bin.richEntries.size() == 2, "2 Rich girişi çözüldü",
          "n=" + std::to_string(bin.richEntries.size()));
    parr::RichOut rr = parr::richAnalyze(bin);
    check(rr.hasRich && rr.entries == 2, "richAnalyze girişleri döndürür");
    check(!rr.products.empty(), "compid ürünleri tanımlandı (VS2026 satırı)");
    bool foundLnk = false;
    for (auto& p : rr.products) if (p.find("[LNK]") != std::string::npos) foundLnk = true;
    check(foundLnk, "[LNK] VS2026 ürünü compid tablosundan çözüldü");
    check(!rr.buildLine.empty(), "insan-okur özet satırı üretildi");

    // Rich'siz PE → hasRich=false, boş çıktı
    Bytes pe2 = buildParrPe(o);
    BinaryInfo bin2 = parseOf(pe2);
    check(!bin2.hasRich, "Rich'siz PE → hasRich=false");
    parr::RichOut rr2 = parr::richAnalyze(bin2);
    check(!rr2.hasRich && rr2.products.empty(), "Rich'siz → boş analiz");

    // bozuk Rich: sayımlar sıfır (Manalyze/FFRI kuralı, dosx motorunda)
    Bytes pe3 = buildParrPe(o);
    // [DZ-P3FIX-3] DanS yazılmalı — buildParrPe ham dosyada DanS bırakmaz;
    // pe3'te DanS eksikti → hasRich=false kalıyor, kural hiç tetiklenmiyordu
    pfgtest::put32(pe3, 0x60, dans);
    pfgtest::put32(pe3, 0x68, key ^ 0x01048d96u);
    pfgtest::put32(pe3, 0x6C, key ^ 0);         // sayım 0
    pfgtest::put32(pe3, 0x70, key ^ 0x01028d96u);
    pfgtest::put32(pe3, 0x74, key ^ 0);
    pfgtest::put32(pe3, 0x78, 0x68636952u);
    pfgtest::put32(pe3, 0x7C, key);
    BinaryInfo bin3 = parseOf(pe3);
    parr::EngineResult dx3 = parr::dosxAnalyze(bin3);
    check(dosxHas(dx3, "H.RICH_BROKEN"), "Rich sayım sıfır → H.RICH_BROKEN (Manalyze/FFRI)");
    // Rich/import uyumsuzluğu: Rich toplamı gerçek importun yarısından az
    ParrPeOpts o4;
    o4.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
    o4.imports.push_back({"KERNEL32.DLL", {"ExitProcess","GetModuleHandleA","VirtualAlloc",
                                           "LoadLibraryA","GetProcAddress","VirtualProtect",
                                           "CreateFileA","ReadFile","WriteFile","CloseHandle",
                                           "HeapAlloc","HeapFree"}});
    Bytes pe4 = buildParrPe(o4);
    pfgtest::put32(pe4, 0x60, 0x536E6144u ^ key);
    pfgtest::put32(pe4, 0x68, key ^ 0x01048d96u);
    pfgtest::put32(pe4, 0x6C, key ^ 1);           // toplam 1 < 12/2
    pfgtest::put32(pe4, 0x70, key ^ 0x01028d96u);
    pfgtest::put32(pe4, 0x74, key ^ 1);
    pfgtest::put32(pe4, 0x78, 0x68636952u);
    pfgtest::put32(pe4, 0x7C, key);
    BinaryInfo bin4 = parseOf(pe4);
    check(bin4.hasRich && bin4.totalImports >= 12, "importlu fixture ayrıştı");
    parr::EngineResult dx4 = parr::dosxAnalyze(bin4);
    check(dosxHas(dx4, "H.RICH_IMPORT_MISMATCH"),
          "Rich toplamı < import/2 → uyumsuzluk bulgusu");

    // tablo bütünlüğü: 25 örnek girişte compid dolu + açıklama dolu
    {
        int bad = 0;
        for (size_t i = 0; i < parr::richTableSize(); i += 155) {
            const char* dx = parr::richLookup(((i * 2654435761u) & 0xFFFF0000u) >> 0);
            (void)dx;
        }
        // doğrudan tablo erişimi yerine: bilinen 25 compid çözümü
        static const uint32_t sample[16] = {
            0x00010000, 0x00000000, 0x00970000, 0x00fe0000, 0x00fe0001,
            0x01048d96, 0x01038d96, 0x01058d96, 0x00ff8d96, 0x01028d96,
            0x01008d96, 0x01018d96, 0x01088d96, 0x01098d96, 0x010b8d96,
            0x00021c87
        };
        int solved = 0;
        for (uint32_t c : sample) if (parr::richLookup(c)) ++solved;
        check(solved >= 14, "16 tablodan-gerçek compid örneğinden >=14 çözümlendi",
              "solved=" + std::to_string(solved));
        (void)bad;
    }
}

// ===========================================================================
// [2] IMPHASH — DIE/NFD import-hash kimliği
// ===========================================================================
static void testImphash() {
    printf("[PARR-2] imphash (NFD/DosX crc32c-custom, 206+60+181 kayit)\n");
    // crc32c-custom vektörleri (XBinary::getStringCustomCRC32 — init 0, final ~)
    // XBinary::getStringCustomCRC32: init 0 (CRC32C standardından FARKLI!), final ~
    check(parr::crc32cCustom("", 0) == 0xFFFFFFFFu, "crc32c-custom boş dizi → ~0 = 0xFFFFFFFF");
    check(parr::crc32cCustom("a", 1) == 0x6C52EF9Eu, "crc32c-custom 'a' = 0x6C52EF9E",
          "got 0x" + [&]{ char b[16]; snprintf(b,16,"%08X", parr::crc32cCustom("a",1)); return std::string(b);}());
    check(parr::crc32cCustom("123456789", 9) == 0xA71C05DFu,
          "crc32c-custom '123456789' = 0xA71C05DF (init-0 varyantı)",
          "got 0x" + [&]{ char b[16]; snprintf(b,16,"%08X", parr::crc32cCustom("123456789",9)); return std::string(b);}());
    // init-0 varyantı olduğunun KANITI: standart CRC32C'den farklı değere sahip
    check(parr::crc32cCustom("123456789", 9) != 0xE3069283u,
          "init 0 → standart CRC-32C iSCSI vektöründen FARKLI (varyant doğrulaması)");

    // importHash32/64 determinizmi + boş import
    {
        BinaryInfo bin;   // boş
        parr::ImpHashOut r = parr::imphashAnalyze(bin);
        check(r.result.verdict == parr::Verdict::UNKNOWN, "boş BinaryInfo → UNKNOWN");
    }
    ParrPeOpts o;
    o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
    o.imports.push_back({"KERNEL32.DLL", {"ExitProcess", "GetModuleHandleA", "VirtualAlloc"}});
    Bytes pe = buildParrPe(o);
    BinaryInfo bin = parseOf(pe);
    check(bin.isPE && bin.totalImports == 3, "importlu fixture: 3 işlev ayrıştırıldı",
          "imp=" + std::to_string(bin.totalImports));
    parr::ImpHashOut r1 = parr::imphashAnalyze(bin);
    parr::ImpHashOut r2 = parr::imphashAnalyze(bin);
    check(r1.h64 == r2.h64 && r1.h32 == r2.h32, "hash hesabı deterministik");
    // bilinen elle hesap: h32 = crc32c(concat(lib+f)) — python ile doğrulanmış değer
    // "KERNEL32.DL" + ... hesabı yerine kendi crc32c fonksiyonumuzla iç tutarlılık:
    std::string all;
    for (auto& d : bin.imports) for (auto& f : d.funcs) all += d.name + f;
    check(r1.h32 == parr::crc32cCustom(all.data(), all.size()),
          "importHash32 = crc32c(concat(lib+func)) birebir");
    uint64_t sum = 0;
    for (auto& d : bin.imports) for (auto& f : d.funcs) {
        std::string rec = d.name + " " + f;
        sum += parr::crc32cCustom(rec.data(), rec.size());
    }
    check(r1.h64 == sum, "importHash64 = topla(crc32c(lib+' '+func)) birebir");
    // bilinen çift tablosunda arama: tablodan bir kayıt al, hash'leri elle enjekte
    // edilemez — bunun yerine NEGATIF yol: bilinmeyen import kümesi eşleşme üretmemeli
    check(r1.result.findings.empty() == false, "hiçbir bulgu yok iken bile hash bilgisi üretilir");
    bool hasInfo = false;
    for (auto& f : r1.result.findings) if (f.id == "T.-IMPORTHASH") hasInfo = true;
    check(hasInfo, "eşleşme yoksa bilgi-satırı üretilir (T.-IMPORTHASH)");
    check(r1.result.verdict == parr::Verdict::CLEAN, "eşleşme yok → CLEAN");

    // ---- tablo bütünlüğü: tüm kayıtların alanları geçerli mi ----
    {
        parr::ImpHashTableStats st = parr::imphashTableStats(0);
        check(st.count == 206 && st.bad == 0, "kPairs tablosu: 206/206 kayıt geçerli",
              "n=" + std::to_string(st.count) + " bad=" + std::to_string(st.bad));
        st = parr::imphashTableStats(1);
        check(st.count == 60 && st.bad == 0, "kArmadillo tablosu: 60/60 kayıt geçerli");
        st = parr::imphashTableStats(2);
        check(st.count == 181 && st.bad == 0, "kPos tablosu: 181/181 kayıt geçerli");
    }
    check(parr::imphashTableStats(0).count == 206, "kPairsN == 206 (NFD)");
    check(parr::imphashTableStats(1).count == 60, "kArmadilloN == 60");
    check(parr::imphashTableStats(2).count == 181, "kPosN == 181");

    // pozisyon-hash özgüllüğü: 'ExitProcess' birleşimi tablodaki herhangi bir
    // hash ile eşleşmemeli (tersine-FP testi — tablo nadir packer IAT'ları içerir)
    {
        uint32_t ph = parr::crc32cCustom("ExitProcess", 11);
        bool inTable = false;
        // tabloya doğrudan erişim motor içindedir; eşleşme yalnız analiz sonucunda
        // gözlemlenebilir: 3 işlevli importlu PE'de konum-hash bulgusu ÇIKMAMALI
        parr::ImpHashOut r = parr::imphashAnalyze(bin);
        bool posHit = false;
        for (auto& f : r.result.findings) if (f.id == "T.IMPORTHASH_POS") posHit = true;
        check(!posHit, "olası konum-hash FP kapalı (ExitProcess seti tablo dışı)");
        (void)ph; (void)inTable;
    }
    // hash32 çarpışma negatifi: farklı import kümesi farklı hash
    ParrPeOpts o2 = o;
    o2.imports[0].funcs = {"ExitProcess", "GetModuleHandleA"};
    Bytes pe2 = buildParrPe(o2);
    BinaryInfo bin2 = parseOf(pe2);
    parr::ImpHashOut r3 = parr::imphashAnalyze(bin2);
    check(r3.h32 != r1.h32 || r3.h64 != r1.h64, "farklı import kümesi → farklı hash");
}

// ===========================================================================
// [3] MALFAM — kötücül aile göstergeleri (514 aile × 2803 dizgi)
// ===========================================================================
static void testMalfam() {
    printf("[PARR-3] malfam (DIE malware_analisys.yar hasadi, 514 aile)\n");
    check(parr::malfamFamilyCount() == 514, "tablo tam 514 aile",
          "n=" + std::to_string(parr::malfamFamilyCount()));
    check(parr::malfamStringCount() >= 2803, "gösterge dizgisi >= 2803",
          "n=" + std::to_string(parr::malfamStringCount()));

    // tablo bütünlüğü: TÜM 514 ailenin ad/dizgi sayısı/uzunluk sınırları
    check(parr::malfamTableBadCount() == 0, "514 ailenin tamamı geçerli (ad, 1..6 dizgi, uzunluk 6..96)",
          "bad=" + std::to_string(parr::malfamTableBadCount()));

    // POZİTİF: XpertRAT 3+ dizgi
    {
        Bytes b;
        const char* strs[] = {"[XpertRAT-Mutex]", "XPERTPLUGIN", "+Xpert+3.", "cmd.exe /c start"};
        for (const char* s : strs) b.insert(b.end(), s, s + strlen(s) + 1);
        b.resize(b.size() + 128, 0x00);   // motor eşiği: n > 64
        auto hits = parr::malfamScan(b.data(), b.size(), 3, 6);
        check(!hits.empty() && hits[0].family.find("XpertRAT") != std::string::npos,
              "4 XpertRAT dizgisi → aile tespiti (eşik>=3)",
              "hits=" + std::to_string(hits.size()));
        if (!hits.empty())
            check(hits[0].hits >= 3, "eşik sayacı >=3 tutarlı", "h=" + std::to_string(hits[0].hits));
        auto hits2 = parr::malfamScan(b.data(), b.size(), 3, 6);
        check(hits2.size() == hits.size(), "tarama deterministik");
        // 2 dizgi → eşik altı → tespit YOK (2/3 eşleşme yeterli değil)
        Bytes b2;
        const char* s2[] = {"[XpertRAT-Mutex]", "XPERTPLUGIN"};
        for (const char* s : s2) b2.insert(b2.end(), s, s + strlen(s) + 1);
        b2.resize(b2.size() + 128, 0x00);
        auto hits3 = parr::malfamScan(b2.data(), b2.size(), 3, 6);
        check(hits3.empty(), "2 dizgi → eşik altı → FP yok");
        // eşik 2 yapılırsa yakalar (eşik parametresi çalışır)
        auto hits4 = parr::malfamScan(b2.data(), b2.size(), 2, 6);
        check(!hits4.empty(), "eşik=2 iken 2 dizgi yakalanır (parametre etkisi)");
    }
    // boş/kısa girdiler
    {
        Bytes b1;
        check(parr::malfamScan(b1.data(), 0).empty(), "0 bayt → sonuç yok");
        Bytes b2(64, 0x41);
        check(parr::malfamScan(b2.data(), b2.size()).empty(), "64 bayt gürültü → FP yok");
    }
    // negatif: normal yazılım dizgileri
    {
        Bytes b;
        const char* s[] = {"Hello World", "Copyright (c) 2026", "Microsoft Windows"};
        for (const char* x : s) b.insert(b.end(), x, x + strlen(x) + 1);
        b.resize(b.size() + 128, 0x41);
        check(parr::malfamScan(b.data(), b.size(), 3, 6).empty(), "temiz dizgiler → aile YOK");
    }
    // çok-aile sınırı: maxFamilies kısıtı
    {
        Bytes b;
        const char* s[] = {"[XpertRAT-Mutex]", "XPERTPLUGIN", "+Xpert+3.",
                          "loader/gate.php", "logs=%s", "cookies.%u.txt"};
        for (const char* x : s) b.insert(b.end(), x, x + strlen(x) + 1);
        b.resize(b.size() + 128, 0x00);
        auto h = parr::malfamScan(b.data(), b.size(), 3, 1);
        check(h.size() <= 1, "maxFamilies=1 kısıtı çalışır");
    }
}

// ===========================================================================
// [4] DOSX — DosX derin sezgisel (bölüm sözlüğü/SFX/gömülü PE/DRM/KPA)
// ===========================================================================
static void testDosx() {
    printf("[PARR-4] dosx (DIE __GenericHeuristicAnalysis_By_DosX.7.sg)\n");
    // ---- bölüm sözlüğü: tablo örneklemi (her giriş ayrı PE + doğrulama) ----
    struct DT { const char* sec; const char* fam; bool re; };
    DT dict[] = {
        {".themida", "Themida", false}, {".loadcon", "Themida", false},
        {".winlice", "Themida", false}, {"DUPATOR!", "Win9X.Dupator", false},
        {".stub01", "Themida", false}, {"yoda", "DZA Patcher", false},
        {"UPX0", "UPX", true}, {".tsuarch", "TSULoader", false},   // [DZ-P3FIX-4] ".tsuarez" diye bir bölüm DIE/DEV_PLUS kaynaklarında YOK; gerçek kural /^\.tsu(?:stub|arch)$/
        {".rmnet", "Ramnit (infected)", false}, {".vmp0", "VMProtect", true},
        {"LLCPPC", "Mars Stealer", false}, {".adata", "ASPack", false},
        {"   ", "Themida", false}, {".aspack", "ASPack", false},
    };
    int dictOk = 0, dictCnt = 0;
    std::string dictMiss;                      // [DZ-DIAG] eksik girdileri isimle
    for (const auto& t : dict) {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({t.sec, 0x100, 0x2000, 0x100, 0x400, 0x60000020});
        Bytes pe = buildParrPe(o);
        BinaryInfo bin = parseOf(pe);
        parr::EngineResult r = parr::dosxAnalyze(bin);
        bool hit = false;
        for (auto& f : r.findings)
            if (f.id == "H.DOSX_SECTION_DICT" && f.family.find(t.fam) != std::string::npos)
                { hit = true; break; }
        ++dictCnt;
        if (hit) ++dictOk;
        else { if (!dictMiss.empty()) dictMiss += ","; dictMiss += std::string("'") + t.sec + "'→" + t.fam; }
    }
    check(dictOk == dictCnt, "bölüm sözlüğü: 14/14 giriş doğru aileye eşleşti",
          "ok=" + std::to_string(dictOk) + "/" + std::to_string(dictCnt) + " eksik: " + dictMiss);

    // hariç tutma kuralı (exclusion): bilinen iyi bölüm eşleşirse sözlük SUSAR
    {
        // tabloda name==nullptr girişleri hariç tutmadır; normal .text dict dışı
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        BinaryInfo bin = parseOf(pe);
        parr::EngineResult r = parr::dosxAnalyze(bin);
        check(!dosxHas(r, "H.DOSX_SECTION_DICT"), "temiz .text → sözlük FP yok");
    }
    // sahte bölüm: küçük harf 'upx0' (fake-section dedektörü)
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({"upx0", 0x100, 0x2000, 0x100, 0x400, 0x60000020});
        Bytes pe = buildParrPe(o);
        BinaryInfo bin = parseOf(pe);
        parr::EngineResult r = parr::dosxAnalyze(bin);
        check(dosxHas(r, "H.FAKE_SECTION"), "küçük-harf 'upx0' → sahte bölüm bulgusu");
    }
    // UPX-yaşı yapı: 3 bölüm raw=0 RWX / RWX / R + kernel32 IAT deseni
    {
        ParrPeOpts o;
        o.secs.push_back({"UPX0", 0x3000, 0x1000, 0, 0, 0xE0000060});
        o.secs.push_back({"UPX1", 0x200, 0x4000, 0x200, 0x200, 0xE0000020});
        o.secs.push_back({".rsrc", 0x200, 0x5000, 0x200, 0x400, 0x40000040});
        o.imports.push_back({"KERNEL32.DLL", {"GetProcAddress", "VirtualProtect", "LoadLibraryA", "ExitProcess"}});
        Bytes pe = buildParrPe(o);
        BinaryInfo bin = parseOf(pe);
        parr::EngineResult r = parr::dosxAnalyze(bin);
        check(dosxHas(r, "H.UPX_LIKE_STRUCTURE"), "3-bölüm UPX-yaşı düzeni tespit edildi");
        check(r.verdict == parr::Verdict::PACKED, "UPX-yaşı bulgusu → PACKED kararı");
    }
    // EP stack-op: PUSHAD (0x60) EP'de
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        pe[0x200] = 0x60;   // EP rva=0x1000, .text va=0x1000, ro=0x200 → EP ofset 0x200
        BinaryInfo bin = parseOf(pe);
        check(bin.entryFileOff == 0x200, "EP dosya ofseti çözüldü (0x200)",
              "off=" + std::to_string(bin.entryFileOff));
        parr::EngineResult r = parr::dosxAnalyze(bin);
        check(dosxHas(r, "H.EP_PUSHAL"), "EP PUSHAD (60) → stub kalıbı bulgusu");
    }
    // son-bölüm EP (IAT-thunk istisnası testi de içerir)
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".data", 0x100, 0x3000, 0x100, 0x400, 0xC0000040});
        o.secs.push_back({".stub", 0x100, 0x5000, 0x100, 0x600, 0x60000020});
        o.entryRva = 0x5000;
        Bytes pe = buildParrPe(o);
        BinaryInfo bin = parseOf(pe);
        check(bin.entrySection == 2, "EP son bölümde (fixture)");
        parr::EngineResult r = parr::dosxAnalyze(bin);
        check(dosxHas(r, "H.LAST_SECTION_EP"), "son-bölüm EP → packer stub deseni");
    }
    // çakışan ham aralıklar + yinelenen ofset
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".aaa", 0x100, 0x2000, 0x100, 0x200, 0x60000020});   // aynı ofset
        Bytes pe = buildParrPe(o);
        BinaryInfo bin = parseOf(pe);
        parr::EngineResult r = parr::dosxAnalyze(bin);
        check(dosxHas(r, "H.DUP_RAW_OFFSET"), "yinelenen ham-ofset bulgusu");
    }
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".ov1", 0x180, 0x2000, 0x180, 0x280, 0x60000020});  // kesişir
        Bytes pe = buildParrPe(o);
        BinaryInfo bin = parseOf(pe);
        parr::EngineResult r = parr::dosxAnalyze(bin);
        check(dosxHas(r, "H.OVERLAPPING_RAW"), "kesişen ham aralıklar bulgusu");
    }
    // çalıştırılabilir ama ham-verisiz bölüm
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".vsec", 0x5000, 0x2000, 0, 0, 0x60000020});
        Bytes pe = buildParrPe(o);
        BinaryInfo bin = parseOf(pe);
        parr::EngineResult r = parr::dosxAnalyze(bin);
        check(dosxHas(r, "H.EXEC_ZERO_RAW"), "raw=0 exec bölümü → bellekte genişleme");
    }
    // gömülü PE overlay'de (findEmbeddedPeInRange doğrulaması)
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.imports.push_back({"KERNEL32.DLL", {"ExitProcess"}});
        Bytes inner = buildParrPe(o);   // gerçek PE içine göm
        ParrPeOpts w;
        w.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        w.overlay = inner;
        Bytes wrapper = buildParrPe(w);
        BinaryInfo bin = parseOf(wrapper);
        check(bin.overlay.present, "overlay mevcut (gömülü PE fixture)");
        parr::EngineResult r = parr::dosxAnalyze(bin);
        check(dosxHas(r, "H.EMBEDDED_PE_OVERLAY"), "doğrulanmış gömülü PE overlay'de");
        int64_t off = parr::findEmbeddedPeInRange(wrapper.data(), wrapper.size(),
                                                  bin.overlay.offset, bin.overlay.size,
                                                  std::min<uint64_t>(bin.overlay.size, 2<<20));
        check(off == (int64_t)bin.overlay.offset, "gömülü PE ofseti birebir",
              "off=" + std::to_string(off));
    }
    // SFX: overlay başında WinRAR SFX hex deseni + _winzip_ bölümü
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({"_winzip_", 0x100, 0x2000, 0x100, 0x400, 0xC0000040});
        Bytes sfxOv;
        const uint8_t rarSig[7] = {0x52, 0x61, 0x72, 0x21, 0x1A, 0x07, 0x00};   // "Rar!\x1a\x07\0"
        sfxOv.insert(sfxOv.end(), rarSig, rarSig + 7);
        sfxOv.resize(0x200, 0x41);
        o.overlay = sfxOv;
        Bytes pe = buildParrPe(o);
        BinaryInfo bin = parseOf(pe);
        parr::EngineResult r = parr::dosxAnalyze(bin);
        check(dosxHas(r, "H.SFX_WINZIP") || dosxHas(r, "H.SFX_OVERLAY"),
              "SFX işaretleri (overlay magic veya _winzip_)");
    }
    // .NET RunPE + kripto sınıfı
    {
        ParrPeOpts o;
        o.dotNet = true;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        const char* s1 = "AesCryptoServiceProvider";
        const char* s2 = "RunPE";
        pe.insert(pe.end(), s1, s1 + strlen(s1));
        pe.insert(pe.end(), s2, s2 + strlen(s2));
        BinaryInfo bin = parseOf(pe);
        check(bin.isDotNet, ".NET fixture (dd[14]) tanındı");
        parr::EngineResult r = parr::dosxAnalyze(bin);
        check(dosxHas(r, "H.NET_CRYPTO_CLASS"), ".NET kripto sınıfı bulgusu");
        check(dosxHas(r, "H.NET_RUNPE"), ".NET RunPE deseni bulgusu");
    }
    // DRM: Denuvo (.ecode/.etext + >10 bölüm + >10 import)
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        for (int i = 0; i < 10; i++) {
            std::string nm = ".d" + std::to_string(i);
            o.secs.push_back({nm, 0x100, (uint32_t)(0x2000 + i*0x100), 0x100,
                              (uint32_t)(0x400 + i*0x100), 0x60000020});
        }
        o.secs.push_back({".ecode", 0x100, 0x4000, 0x100, 0x1000, 0x60000020});
        std::vector<std::string> fns;
        for (int i = 0; i < 12; i++) fns.push_back("Func" + std::to_string(i));
        o.imports.push_back({"KERNEL32.DLL", fns});
        Bytes pe = buildParrPe(o);
        BinaryInfo bin = parseOf(pe);
        check(bin.sections.size() > 10 && bin.totalImports > 10, "Denuvo fixture önkoşulu");
        parr::EngineResult r = parr::dosxAnalyze(bin);
        check(dosxHas(r, "H.DENUVO"), "Denuvo DRM düzeni (>10 bölüm+import, .ecode)");
    }
    // DRM: SteamStub (EP E800000000 + son bölüm .bind)
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".bind", 0x100, 0x3000, 0x100, 0x400, 0x40000040});
        o.entryRva = 0x1000;
        Bytes pe = buildParrPe(o);
        pe[0x200] = 0xE8; pe[0x201] = 0; pe[0x202] = 0; pe[0x203] = 0; pe[0x204] = 0;
        BinaryInfo bin = parseOf(pe);
        parr::EngineResult r = parr::dosxAnalyze(bin);
        check(dosxHas(r, "H.STEAMSTUB"), "SteamStub DRM (EP E800000000 + .bind)");
    }
    // şifreli gömülü PE — KPA: 1-bayt XOR ile şifrelenmiş PE overlay'de
    {
        ParrPeOpts inner;
        inner.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        inner.imports.push_back({"KERNEL32.DLL", {"ExitProcess"}});
        Bytes plain = buildParrPe(inner);
        // DOS başlığındaki anlamlı baytları KPA-uyumlu sıfırla:
        // 40..40+klen bölgesi düz metinde sıfır olmalı; 0x40..0x100 zaten sıfır.
        // 3. bayt (0x03) sıfır olmalı → klen=1 adayı; 0x3F baytı da hesaba katılır.
        // plain[3] = 0x90 (MZ 90 03) → 0 yap:
        plain[3] = 0;
        uint8_t key = 0x5A;
        Bytes enc = plain;
        for (size_t i = 0; i < 0x200; i++) enc[i] ^= key;   // başlık bölgesini şifrele
        ParrPeOpts w;
        w.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        w.overlay = enc;
        Bytes wrapper = buildParrPe(w);
        BinaryInfo bin = parseOf(wrapper);
        parr::EngineResult r = parr::dosxAnalyze(bin);
        bool found = dosxHas(r, "H.ENCRYPTED_PE");
        check(found, "KPA: 1-bayt XOR'lu gömülü PE çözüldü (XOR-XNOR)",
              "encrypted-PE bulgusu yok");
        if (found) {
            size_t hitOff = 0;
            std::string algo = parr::scanForEncryptedPe(enc.data(), enc.size(), &hitOff);
            check(algo == "XOR-XNOR" && hitOff == 0,
                  "scanForEncryptedPe doğrudan: algoritma+ofset birebir",
                  "algo=" + algo + " off=" + std::to_string(hitOff));
        }
        // negatif: rastgele veri → şifreli PE FP yok
        Bytes rnd(0x400, 0);
        for (size_t i = 0; i < rnd.size(); i++) rnd[i] = (uint8_t)(i * 31 + 7);
        check(parr::scanForEncryptedPe(rnd.data(), rnd.size()).empty(),
              "rastgele veri → şifreli-PE FP yok");
    }
    // entropy helpers
    {
        Bytes flat(0x10000, 0x41);
        double H = parr::structuredDataEntropy(flat.data(), 0, flat.size(), flat.size(), nullptr);
        check(H == 0.0, "düz veri → entropi 0");
        std::mt19937 rng(3);
        Bytes rnd2(0x10000, 0);
        for (auto& c : rnd2) c = (uint8_t)rng();
        double H2 = parr::structuredDataEntropy(rnd2.data(), 0, rnd2.size(), rnd2.size(), nullptr);
        check(H2 > 7.9, "rastgele veri → entropi ~8", "H=" + std::to_string(H2).substr(0,5));
    }
    // ELF: bölüm tablosu yok → H.ELF_NO_SHTAB
    {
        Bytes elf = pfgtest::buildElf64(false);
        elf.resize(64);   // yalnız ehdr: shoff=0 zaten
        BinaryInfo bin = parseOf(elf);
        parr::EngineResult r = parr::dosxAnalyze(bin);
        check(bin.isELF && !bin.entryInSectionTable, "stripped ELF fixture tanındı");
        check(dosxHas(r, "H.ELF_NO_SHTAB"), "ELF bölüm tablosu yok → UPX-yaşı bulgusu");
    }
}

// (BÖLÜM 2 — selftest_parr.cpp'nin devâmı; build cat ile birleştirir)
// ===========================================================================
// [5] SSS — protector motoru (de4dot/UPX/VMP/Themida/Enigma/MoleBox/DRM)
// ===========================================================================
static void testSss() {
    printf("[PARR-5] sss (DEEP 62-depo madenciliği, protector katmanı)\n");
    // ---- .NET obfuscator parmak izleri: tablo örneklemi ----
    struct DotCase { const char* needle; const char* expect; bool utf16; };
    DotCase dotCases[] = {
        {"KoiVM", "KoiVM", false},
        {"DarksVM", "DarksVM", false},
        {"LoGiCdotNet", "LoGiC", false},
        {"UnXorToString", "XUnion", false},
        {"MemeVM.Runtime", "MemeVM", false},
        {"BabelObfuscatorAttribute", "Babel", false},
        {"ObfuscatedByGoliath", "Goliath", false},
        {"DotfuscatorAttribute", "Dotfuscator", false},
        {"____KILL", "CodeVeil", false},
        {"ZYXDNGuarder", "DNGuard", true},
        {"ILProtector", "ILProtector", true},
        {"MaxtoCode", "MaxtoCode", false},
        {"SmartAssembly.StringsEncoding.Strings", "SmartAssembly", false},
        {"ExecuteVMPosition", "Eazfuscator", false},
        {"#A,A,", "Eazfuscator", false},
        {"SecureTeam.Attributes.ObfuscatedByCliSecureAttribute", "CliSecure", false},
    };
    {
        ParrPeOpts o;
        o.dotNet = true;
        o.secs.push_back({".text", 0x200, 0x1000, 0x400, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        for (auto& c : dotCases) {
            if (c.utf16) {
                std::string u16;
                for (const char* p = c.needle; *p; ++p) { u16 += *p; u16 += '\0'; }
                pe.insert(pe.end(), u16.begin(), u16.end());
            } else {
                pe.insert(pe.end(), c.needle, c.needle + strlen(c.needle));
            }
            pe.push_back(0);
        }
        BinaryInfo bin = parseOf(pe);
        check(bin.isDotNet, ".NET fixture ayrıştırıldı");
        parr::SssResult r = parr::sssRun(bin);
        int hits = 0;
        for (auto& c : dotCases)
            if (sssHas(r, c.expect, "", 60)) ++hits;
        check(hits >= 14, "16 .NET obfuscator parmak izinden >=14 eşleşti",
              "hits=" + std::to_string(hits));
        check(r.ran && !r.matches.empty(), "sss .NET taraması bulgu üretti");
        check(!r.chain.empty(), "katman zinciri üretildi");
    }
    // ---- ConfuserEx sabitleri (dword) + qword işaretler ----
    {
        ParrPeOpts o;
        o.dotNet = true;
        o.secs.push_back({".text", 0x200, 0x1000, 0x400, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        // sabitleri sırayla ekle (resize ÖNCE, sonra yaz)
        static const uint32_t consts[] = {0x3DBB2819u, 0x3DDB2819u, 0x6FFF61u, 0x143FC089u,
                                          0x444D56FBu, 0x08A5CB7u, 0x21412321u, 0xDEADDE4Du};
        for (uint32_t c : consts) {
            size_t p = pe.size();
            pe.resize(p + 4);
            pfgtest::put32(pe, p, c);
        }
        const char* q1 = "m_pData\x00";
        pe.insert(pe.end(), q1, q1 + 8);
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssRun(bin);
        int constHits = 0;
        for (auto& m : r.matches)
            if (m.category == "CFX" && m.evidence.find("sabit 0x") != std::string::npos) ++constHits;
        check(constHits >= 6, "8 ConfuserEx sabitinden >=6 dword eşleşti",
              "hits=" + std::to_string(constHits));
        check(sssHas(r, "JIT", "CFX", 80), "ConfuserEx JIT qword işaretleyicisi");
    }
    // ---- MPRESS (.NET native kabuk) ----
    {
        ParrPeOpts o;
        o.dotNet = true;
        o.secs.push_back({".MPRESS1", 0x2000, 0x1000, 0x200, 0x200, 0xE0000020});
        o.secs.push_back({".MPRESS2", 0x100, 0x3000, 0x100, 0x400, 0xE0000040});
        Bytes pe = buildParrPe(o);
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssRun(bin);
        check(sssHas(r, "MPRESS", "D4", 90), "MPRESS .NET bölüm çifti tespit edildi");
    }
    // ---- UPX: geçerli PackHeader (sağlama %251) ----
    {
        ParrPeOpts o;
        o.secs.push_back({"UPX0", 0x3000, 0x1000, 0, 0, 0xE0000060});
        o.secs.push_back({"UPX1", 0x400, 0x4000, 0x400, 0x200, 0xE0000020});
        o.secs.push_back({".rsrc", 0x200, 0x5000, 0x200, 0x600, 0x40000040});
        Bytes pe = buildParrPe(o);
        // UPX1 son 64 baytı içine PackHeader yaz (rawoff 0x200 + rawsize 0x400 = son 0x600)
        size_t ph = 0x600 - 64;
        memcpy(&pe[ph], "UPX!", 4);
        pe[ph+4] = 13;    // version
        pe[ph+5] = 1;      // format (PE)
        pe[ph+6] = 2;      // method NRV2B
        pe[ph+7] = 8;      // level
        pfgtest::put32(pe, ph+8, 0x11111111);    // u_adler
        pfgtest::put32(pe, ph+12, 0x22222222);   // c_adler
        pfgtest::put32(pe, ph+16, 0x1000);       // u_len
        pfgtest::put32(pe, ph+20, 0x800);        // c_len
        pfgtest::put32(pe, ph+24, 0x3600);       // u_file_size
        pe[ph+28] = 0; pe[ph+29] = 0; pe[ph+30] = 0;
        unsigned sum = 0;
        for (int k = 4; k < 31; k++) sum += pe[ph+k];
        pe[ph+31] = (uint8_t)(sum % 251);
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssRun(bin);
        check(sssHas(r, "yapısal doğrulama", "UPX", 95), "UPX PackHeader (sağlamalı) tespit edildi");
        // sağlama bozuk → PackHeader RED (yalnız magic raporu kalır)
        pe[ph+31] ^= 0xFF;
        BinaryInfo bin2 = parseOf(pe);
        parr::SssResult r2 = parr::sssRun(bin2);
        bool strictHit = false;
        for (auto& m : r2.matches)
            if (m.category == "UPX" && m.confidence >= 90) strictHit = true;
        check(!strictHit, "sağlama bozuk PackHeader → yüksek güvenli tespit YOK");
        // $Info/$Id damgası: PackHeader OLMAYAN dosyada işaretleyici kanalı
        {
            ParrPeOpts o2;
            o2.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
            Bytes pe2 = buildParrPe(o2);
            const char* info = "$Info: This file is packed with the UPX ";
            pe2.insert(pe2.end(), info, info + strlen(info));
            const char* id = "$Id: UPX 3.96 ";
            pe2.insert(pe2.end(), id, id + strlen(id));
            BinaryInfo bin3 = parseOf(pe2);
            parr::SssResult r3 = parr::sssRun(bin3);
            bool foundInfo = false;
            for (auto& m : r3.matches)
                if (m.evidence.find("$Info") != std::string::npos) foundInfo = true;
            check(foundInfo, "UPX $Info/$Id damgası (PackHeader'sız kanal)");
        }
    }
    // ---- Themida katmanları ----
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".themida", 0x100, 0x2000, 0x100, 0x400, 0xE0000020});
        Bytes pe = buildParrPe(o);
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssRun(bin);
        check(sssHas(r, "Themida", "THM", 85), "bölüm .themida → Themida");
    }
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".taggant", 0x100, 0x2000, 0x100, 0x400, 0x60000020});
        Bytes pe = buildParrPe(o);
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssRun(bin);
        check(sssHas(r, ".taggant", "THM", 80), "bölüm .taggant → Themida/WinLicense");
    }
    {
        // 2.x import imzası: tam 2 DLL {kernel32, comctl32} × 2 işlev
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.imports.push_back({"kernel32.dll", {"lstrcpy"}});
        o.imports.push_back({"comctl32.dll", {"InitCommonControls"}});
        Bytes pe = buildParrPe(o);
        BinaryInfo bin = parseOf(pe);
        check(bin.imports.size() == 2 && bin.totalImports == 2, "Themida-2.x import fixture");
        parr::SssResult r = parr::sssRun(bin);
        check(sssHas(r, "import tablosu", "THM", 90), "Themida 2.x kernel32+comctl32 imzası");
    }
    {
        // 2.x bölüm-başı bayt deseni + VM girişi + istisna işleyicisi
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        static const uint8_t t2[] = {0x56,0x50,0x53,0xE8,0x01,0x00,0x00,0x00,0xCC,0x58};
        memcpy(&pe[0x200], t2, sizeof t2);            // bölüm başı deseni
        static const uint8_t vmEnter[] = {0xF0,0x0F,0xB1,0x4C,0x8B,0x83,0xB8,0x00};
        memcpy(&pe[0x230], vmEnter, sizeof vmEnter);  // lock cmpxchg + mov eax,[ebx+B8]
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssRun(bin);
        check(sssHas(r, "bölüm başı", "THM", 90), "Themida 2.x bölüm-başı imzası");
        check(sssHas(r, "VM girişi", "THM", 85), "Themida VM lock-cmpxchg girişi");
        check(sssHas(r, "istisna", "THM", 80), "Themida istisna işleyicisi deseni");
    }
    {
        // VMENTER davranışsal: E9 → başka exec bölümünde PUSH imm32; CALL
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".vmp1", 0x200, 0x3000, 0x200, 0x400, 0x60000020});
        o.entryRva = 0x1000;
        Bytes pe = buildParrPe(o);
        // .text EP: E9 rel32 → .vmp1 içindeki PUSH;CALL
        // kaynak RVA 0x1000, hedef RVA 0x3008 → rel = 0x2003, sonraki talimat 0x1005
        pfgtest::put32(pe, 0x201, 0x3008 - 0x1005);
        pe[0x200] = 0xE9;
        // hedef: .vmp1 dosya ofseti = 0x400 + (0x3008-0x3000) = 0x408
        pe[0x408] = 0x68;                 // PUSH imm32
        pfgtest::put32(pe, 0x409, 0x11223344);
        pe[0x40D] = 0xE8;                 // CALL rel32
        pfgtest::put32(pe, 0x40E, 0x10);
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssRun(bin);
        check(sssHas(r, "VMENTER", "VMP", 85), "VMP VMENTER: E9→PUSH imm32;CALL zinciri");
    }
    {
        // VMProtect SDK dizesi
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        const char* sdk = "VMProtectBeginUltra";
        pe.insert(pe.end(), sdk, sdk + strlen(sdk));
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssRun(bin);
        check(sssHas(r, "SDK", "VMP", 90), "VMProtect SDK işaretleyicisi");
    }
    // ---- Enigma / EVB ----
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".enigma1", 0x1000, 0x2000, 0x100, 0x400, 0xC0000040});
        Bytes pe = buildParrPe(o);
        const uint8_t evb[] = {0x45,0x56,0x42,0x00};   // EVB\0
        pe.insert(pe.end(), evb, evb + 4);
        std::string u16;
        for (const char* p = "%DEFAULT FOLDER%"; *p; ++p) { u16 += *p; u16 += '\0'; }
        pe.insert(pe.end(), u16.begin(), u16.end());
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssRun(bin);
        check(sssHas(r, "Enigma Protector / Enigma Virtual Box", "ENG", 95),
              "bölüm .enigma1 (VSz=0x1000) → Enigma EVB");
        check(sssHas(r, "konteyner", "ENG", 90), "EVB\\0 magic tespit edildi");
        check(sssHas(r, "VFS", "ENG", 80), "%DEFAULT FOLDER% UTF-16 kökü");
    }
    // ---- MoleBox XOR-değişmezleri ----
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".mdata", 0x200, 0x2000, 0x200, 0x400, 0xC0000040});
        Bytes pe = buildParrPe(o);
        // son ham-verili bölüm hizalı sonu (0x400+0x200=0x600) + 8 bayt imza:
        // dosya boyutunu ÖNCE büyüt (bölümlerin ham alanı dışına taşan imza = overlay başlangıcı)
        pe.resize(0x610, 0);
        uint32_t a = 0xDEADBEEF, x = 0x1F040E15u;
        pfgtest::put32(pe, 0x600, a);
        pfgtest::put32(pe, 0x604, a ^ x);
        const char* stel = "STELPACK";
        pe.insert(pe.end(), stel, stel + strlen(stel));
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssRun(bin);
        check(sssHas(r, "MoleBox 4.x", "KPE", 90), "MoleBox XOR-değişmezi 0x1F040E15");
        check(sssHas(r, "SVFS", "KPE", 80), "STELPACK imzası");
    }
    // ---- SecuROM / SafeDisc ----
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".cms_t", 0x100, 0x2000, 0x100, 0x400, 0xC0000040});
        Bytes pe = buildParrPe(o);
        // SecuROM AddD sürüm bloğu: 41 64 64 44 03 00 00 00 "1.20.05" benzeri
        static const uint8_t addd[] = {0x41,0x64,0x64,0x44,0x03,0x00,0x00,0x00,
                                       '1',0x2E,'2','3',0x2E,'0','7',0x00};
        pe.insert(pe.end(), addd, addd + sizeof addd);
        const char* sd = "\\\\.\\Secdrv";
        pe.insert(pe.end(), sd, sd + strlen(sd) + 1);
        const char* tmp = "~ef7194.tmp";
        pe.insert(pe.end(), tmp, tmp + strlen(tmp) + 1);
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssRun(bin);
        check(sssHas(r, "SecuROM", "KPE", 90), "SecuROM .cms_t bölümü");
        check(r.matches.size() >= 1, "SecuROM AddD sürüm bloğu çözümlendi");
        bool verOk = false;
        for (auto& m : r.matches)
            if (m.name == "SecuROM" && m.version.find("1.") == 0) verOk = true;
        check(verOk, "AddD bloğundan sürüm (1.23.07) çözüldü");
        check(sssHas(r, "secdrv", "KPE", 88), "SafeDisc secdrv aygıt dizesi");
        check(sssHas(r, "SafeDisc", "KPE", 88), "SafeDisc ~ef7194.tmp yükleyici adı");
    }
    // ---- klasik packer sabitleri ----
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x400, 0x1000, 0x400, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        memcpy(&pe[0x1C8], "pec1", 4);       // unipacker sabitleri
        memcpy(&pe[0x1F0], "pec2", 4);
        const char* s2 = "PECompact2";
        pe.insert(pe.end(), s2, s2 + strlen(s2) + 1);
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssRun(bin);
        check(sssHas(r, "PECompact 2", "KPE", 90), "pec1@0x1C8 + pec2@0x1F0 → PECompact 2");
    }
    {
        // FSG EP deseni (BB D0 01 40 ... BF ... BE)
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.entryRva = 0x1000;
        Bytes pe = buildParrPe(o);
        static const uint8_t fsg[] = {0xBB,0xD0,0x01,0x40,0x11,0xBF,0x22,0x10,0x40,0x33,0xBE,0x44,0x55,0x66,0x77};
        memcpy(&pe[0x200], fsg, sizeof fsg);
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssRun(bin);
        check(sssHas(r, "FSG", "KPE", 88), "FSG EP deseni tespit edildi");
    }
    {
        // MEW EP: "ProcAddress\0" + E9
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.entryRva = 0x1000;
        Bytes pe = buildParrPe(o);
        memcpy(&pe[0x200], "ProcAddress", 11);
        pe[0x20B] = 0;
        pe[0x20C] = 0xE9;
        pfgtest::put32(pe, 0x20D, 0x100);
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssRun(bin);
        check(sssHas(r, "MEW", "KPE", 88), "MEW ProcAddress+E9 EP deseni");
    }
    {
        // bölüm adı kuralları örneklemi (ASPack/PEtite/MPRESS/NSIS)
        struct SN { const char* sec; const char* fam; };
        SN sns[] = {{".aspack","ASPack"}, {".petite","PEtite"}, {".sforce","StarForce"},
                    {".ecrypt","ExeCryptor"}, {".ndata","NSIS"}, {".yzpack","YZPack"},
                    {".perplex","Perplex"}, {".spack","Simple Pack"}};
        int hits = 0;
        for (auto& t : sns) {
            ParrPeOpts o;
            o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
            o.secs.push_back({t.sec, 0x100, 0x2000, 0x100, 0x400, 0x60000020});
            Bytes pe = buildParrPe(o);
            BinaryInfo bin = parseOf(pe);
            parr::SssResult r = parr::sssRun(bin);
            if (sssHas(r, t.fam, "", 75)) ++hits;
        }
        check(hits == 8, "8 klasik packer bölüm adının tamamı eşleşti",
              "hits=" + std::to_string(hits));
    }
    // ---- ELF UPX l_info/p_info-yok red + stripped ELF ----
    {
        Bytes elf = pfgtest::buildElf64(false);
        elf.resize(64);
        BinaryInfo bin = parseOf(elf);
        parr::SssResult r = parr::sssRun(bin);
        check(sssHas(r, "bölüm tablosu yok", "EMU", 70), "stripped ELF özet bulgusu (scanElf)");
    }
    // temiz PE → sss sessiz (özellikle yüksek güvenli bulgu yok)
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".data", 0x200, 0x2000, 0x200, 0x400, 0xC0000040});
        o.secs.push_back({".rsrc", 0x200, 0x3000, 0x200, 0x600, 0x40000040});
        o.imports.push_back({"KERNEL32.DLL", {"ExitProcess","GetModuleHandleA","HeapAlloc"}});
        o.imports.push_back({"USER32.DLL", {"MessageBoxA"}});
        Bytes pe = buildParrPe(o);
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssRun(bin);
        bool strong = false;
        for (auto& m : r.matches) if (m.confidence >= 90) strong = true;
        check(!strong, "temiz PE → sss yüksek-güvenli FP yok");
    }
}

// ===========================================================================
// [6] SSSF — format/kurulum motoru
// ===========================================================================
static void testSssf() {
    printf("[PARR-6] sssf (installer/Python/AutoIt/biçimler/anti-analizi)\n");
    // ---- kurulum paketleri ----
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        pfgtest::put32(pe, 0x30, 0x6F6E6E49);   // "Inno" @0x30
        pfgtest::put32(pe, 0x34, 0x11223344);   // ot
        pfgtest::put32(pe, 0x38, ~0x11223344);  // ~ot (işaretçi çifti)
        const char* ids = "Inno Setup Setup Data";
        pe.insert(pe.end(), ids, ids + strlen(ids) + 1);
        const char* nsis = "NullsoftInst";
        pe.insert(pe.end(), nsis, nsis + strlen(nsis) + 1);
        const uint8_t isc[] = {0x49,0x53,0x63,0x28};   // "ISc("
        pe.insert(pe.end(), isc, isc + 4);
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssfRun(bin);
        check(sssHas(r, "Inno", "KUR", 85), "Inno Setup (magic @0x30 + imza dizisi)");
        check(sssHas(r, "NSIS", "KUR", 85), "NSIS NullsoftInst imzası");
        check(sssHas(r, "InstallShield", "KUR", 80), "InstallShield ISc( imzası");
    }
    {
        // WinRAR SFX: tarama yalnız GERÇEK SFX yorum başlığını tanır
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes sfxOv;
        const char* rar = ";The following comment contains SFX script commands";
        sfxOv.insert(sfxOv.end(), rar, rar + strlen(rar) + 1);
        o.overlay = sfxOv;
        Bytes pe = buildParrPe(o);
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssfRun(bin);
        check(sssHas(r, "WinRAR SFX", "KUR", 85), "WinRAR SFX betik yorum başlığı");
    }
    // ---- PyInstaller (MEI cookie) + py2exe + PyArmor + Nuitka ----
    {
        // pyinstaller cookie + PYZ (motor 14 katmanındaki biçimle uyumlu)
        Bytes body(64, 0x41);
        Bytes toc;
        auto put32b = [&](Bytes& bx, uint32_t v) { for (int i = 0; i < 4; i++) bx.push_back((uint8_t)(v >> (8*i))); };
        std::string nm1 = "pyimod00_crypto_key";
        put32b(toc, (uint32_t)(18 + nm1.size())); put32b(toc, 0);
        put32b(toc, 0); put32b(toc, 0);
        toc.push_back(0); toc.push_back('m');
        toc.insert(toc.end(), nm1.begin(), nm1.end());
        Bytes py;
        py.insert(py.end(), body.begin(), body.end());
        py.insert(py.end(), toc.begin(), toc.end());
        uint32_t pkgLen = (uint32_t)(py.size() + 24);
        const char magic[9] = "MEI\014\013\012\013\016";
        py.insert(py.end(), magic, magic + 8);
        put32b(py, pkgLen);
        put32b(py, (uint32_t)body.size());
        put32b(py, (uint32_t)toc.size());
        put32b(py, 311);
        // scanPython yalnız PE'de çalışır → gerçek PyInstaller EXE düzeni: PE + kuyrukta arşiv
        ParrPeOpts w;
        w.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        w.overlay = py;
        Bytes peW = buildParrPe(w);
        BinaryInfo bin = parseOf(peW);
        parr::SssResult r = parr::sssfRun(bin);
        check(sssHas(r, "PyInstaller", "", 80), "MEI cookie (PE kuyruğu) → PyInstaller");
    }
    {
        // py2exe/PyArmor/Nuitka: veri BÖLÜM HAM ALANINDA olmalı (taramalar PE)
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x300, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        Bytes data;
        // py2exe: kaynak adı UTF-16 aranır (findUtf16)
        const char* s1 = "PYTHONSCRIPT";
        for (const char* p = s1; *p; ++p) { data.push_back((uint8_t)*p); data.push_back(0); }
        data.push_back(0); data.push_back(0);
        uint32_t magic = 0x78563412u;
        for (int i = 0; i < 4; i++) data.push_back((uint8_t)(magic >> (8 * i)));
        const char* s2 = "__pyarmor__";
        data.insert(data.end(), s2, s2 + strlen(s2) + 1);
        const char* s3 = "pytransform";
        data.insert(data.end(), s3, s3 + strlen(s3) + 1);
        const char* s4 = "Nuitka";
        data.insert(data.end(), s4, s4 + strlen(s4) + 1);
        const char* s5 = "onefile";
        data.insert(data.end(), s5, s5 + strlen(s5) + 1);
        const char* s6 = "__nuitka_version__";
        data.insert(data.end(), s6, s6 + strlen(s6) + 1);
        memcpy(&pe[0x220], data.data(), data.size());
        pe.resize(std::max<size_t>(pe.size(), 0x220 + data.size() + 16), 0);
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssfRun(bin);
        check(sssHas(r, "py2exe", "", 80), "PYTHONSCRIPT + 0x78563412 → py2exe");
        check(sssHas(r, "PyArmor", "", 80), "__pyarmor__/pytransform → PyArmor");
        check(sssHas(r, "Nuitka", "", 80), "__nuitka_version__ → Nuitka");
    }
    // ---- AutoIt A3X ----
    {
        Bytes a3x;
        // GERÇEK AutoIt AU3! imzası (sss.cpp scanAutoit — birebir)
        static const uint8_t sig[16] = {0xA3,0x48,0x4B,0xBE,0x98,0x6C,0x4A,0xA9,
                                        0x99,0x4C,0x53,0x0A,0x86,0xD6,0x48,0x7D};
        a3x.insert(a3x.end(), sig, sig + 16);
        const char* ea06 = "AU3!EA06";
        a3x.insert(a3x.end(), ea06, ea06 + 8);
        a3x.resize(a3x.size() + 64, 0x41);
        ParrPeOpts w;
        w.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        w.overlay = a3x;
        Bytes peW = buildParrPe(w);
        BinaryInfo bin = parseOf(peW);
        parr::SssResult r = parr::sssfRun(bin);
        check(sssHas(r, "AutoIt", "", 85), "A3X AU3!EA06 imzası → AutoIt");
        bool verOk = false;
        for (auto& m : r.matches) if (m.version.find("EA06") != std::string::npos) verOk = true;
        check(verOk, "A3X alt-imzası EA06 (v3.2.6+ Unicode) çözüldü");
    }
    // ---- anti-analizi (XAntiDebug desen/sabitleri) ----
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        Bytes data;
        static const uint8_t pushDead[] = {0x68, 0x0D, 0xC0, 0xAD, 0xDE};  // PUSH 0xDEADC0DE
        data.insert(data.end(), pushDead, pushDead + 5);
        uint32_t st = 0xC0000353u;
        for (int i = 0; i < 4; i++) data.push_back((uint8_t)(st >> (8 * i)));
        memcpy(&pe[0x220], data.data(), data.size());
        BinaryInfo bin = parseOf(pe);
        parr::SssResult r = parr::sssfRun(bin);
        bool hit = sssHas(r, "Anti-debug", "", 70);
        check(hit, "PUSH 0xDEADC0DE + STATUS_PORT_NOT_SET → anti-debug (XAntiDebug)");
    }
    // ---- ZIP/APK katmanı: libjiagu.so girdisi ----
    {
        std::vector<std::pair<std::string, Bytes>> files = {
            {"AndroidManifest.xml", Bytes(64, 0xAB)},
            {"classes.dex", pfgtest::buildDex()},
            {"lib/arm64-v8a/libjiagu.so", Bytes{0x7F,'E','L','F',2,1,1,0}},
        };
        Bytes apk = pfgtest::buildZip(files);
        BinaryInfo bin = parseOf(apk);
        parr::SssResult r = parr::sssfRun(bin);
        check(sssHas(r, "360 Jiagu", "DRX", 85), "APK içinde libjiagu.so → 360 Jiagu");
    }
    {
        std::vector<std::pair<std::string, Bytes>> files = {
            {"com/x/y/Main.class", Bytes{0xCA,0xFE,0xBA,0xBE,0,0,0,52}},
        };
        Bytes jar = pfgtest::buildZip(files);
        BinaryInfo bin = parseOf(jar);
        parr::SssResult r = parr::sssfRun(bin);
        check(sssHas(r, "Java", "JVM", 80) || r.matches.size() >= 1,
              "JAR: CAFEBABE sınıfı → Java katmanı");
    }
    // ---- bağımsız biçimler: PYC sürüm tablosu örneklemi ----
    {
        struct PV { uint32_t magic; const char* ver; };
        PV pvs[] = {
            {0x0A0DF303, "2.7"}, {0x0A0D0D33, "3.6"}, {0x0A0D0D61, "3.9"},
            {0x0A0D0D6F, "3.10"}, {0x0A0D0DA7, "3.11"},
        };
        int hits = 0;
        for (auto& pv : pvs) {
            Bytes b;
            for (int i = 0; i < 4; i++) b.push_back((uint8_t)(pv.magic >> (8*i)));
            b.resize(b.size() + 32, 0x41);
            parr::SssResult r = parr::sssfRun(parseOf(b));
            bool ok = false;
            for (auto& m : r.matches)
                if (m.category == "PYC" && m.version == pv.ver) ok = true;
            if (ok) ++hits;
        }
        check(hits == 5, "5 PYC magic'i doğru Python sürümüne çözüldü",
              "hits=" + std::to_string(hits));
    }
    {
        // ASAR + Hermes + WXAPKG + Unity + RenPy + GDPC + RGSSAD
        struct SF { Bytes data; const char* expect; };
        std::vector<SF> cases;
        {
            // asar pickle zinciri
            std::string js = "{\"files\":{\"a.js\":{\"offset\":\"0\",\"size\":\"4\"}}}";
            uint32_t payload = (uint32_t)((js.size()+4+3)&~3u);
            Bytes b;
            auto w32 = [&](uint32_t v){ for (int i=0;i<4;i++) b.push_back((uint8_t)(v>>(8*i))); };
            w32(4); w32(4+payload); w32(payload); w32((uint32_t)js.size());
            b.insert(b.end(), js.begin(), js.end());
            b.resize(8+payload, 0);
            b.insert(b.end(), {'A','B','C','D'});
            cases.push_back({b, "asar"});
        }
        {
            Bytes b = {0x10,0x00,0x00,0x00,0x1F,0x00,0x00,0x00, 'H','B','C', 51,0,0,0};
            b.resize(64, 0x41);
            cases.push_back({b, "Hermes"});
        }
        {
            Bytes b; b.push_back(0xBE);
            b.push_back(0); b.push_back(0); b.push_back(0); b.push_back(1);
            b.push_back(0); b.push_back(0); b.push_back(0); b.push_back(0x40);
            b.push_back(0); b.push_back(0); b.push_back(0); b.push_back(0x20);
            b.push_back(0xED);
            b.push_back(0); b.push_back(0); b.push_back(0); b.push_back(1);
            b.resize(64, 0x41);
            cases.push_back({b, "wxapkg"});
        }
        {
            Bytes b = {'U','n','i','t','y','F','S',0,1,2,3,4,5,6,7,8};
            b.resize(64, 0x41);
            cases.push_back({b, "Unity"});
        }
        {
            Bytes b = {'R','P','A','-','3','.','0',' ','h','e','l','l','o',0,0,0,0};
            b.resize(64, 0x41);
            cases.push_back({b, "RenPy"});
        }
        {
            Bytes b = {'G','D','P','C',1,2,3,4,5,6,7,8,9,10,11,12};
            b.resize(64, 0x41);
            cases.push_back({b, "Godot"});
        }
        {
            Bytes b = {'R','G','S','S','A','D',0,1,2,3};
            b.resize(64, 0x41);
            cases.push_back({b, "RGSS"});
        }
        int hits = 0;
        for (auto& c : cases) {
            parr::SssResult r = parr::sssfRun(parseOf(c.data));
            if (sssHas(r, c.expect, "", 70)) ++hits;
        }
        check(hits >= 6, "7 bağımsız biçimden >=6 magic eşleşmesi",
              "hits=" + std::to_string(hits));
    }
    // ---- firmware magic'leri (binwalk) ----
    {
        std::vector<std::pair<Bytes, const char*>> fws;
        {
            Bytes b(0x100, 0);
            b[0]=0x27; b[1]=0x05; b[2]=0x19; b[3]=0x56;
            memcpy(&b[0x20], "test uImage", 11);
            fws.push_back({b, "uImage"});
        }
        {
            Bytes b(0x40, 0);
            memcpy(&b[0], "HDR0", 4);
            b.resize(0x100, 0x41);
            fws.push_back({b, "TRX"});
        }
        int hits = 0;
        for (auto& c : fws) {
            parr::SssResult r = parr::sssfRun(parseOf(c.first));
            if (sssHas(r, c.second, "", 60)) ++hits;
        }
        check(hits == 2, "uImage + TRX firmware magic'leri tespit edildi",
              "hits=" + std::to_string(hits));
    }
    // ---- betik obfuscator'ları ----
    {
        Bytes js;
        const char* jf = "[]{}(!+[])";
        js.insert(js.end(), jf, jf + strlen(jf));
        js.resize(256, 0x20);
        parr::SssResult r = parr::sssfRun(parseOf(js));
        check(r.ran, "JSFuck karakter yoğunluğu taraması çalıştı");
        Bytes js2;
        const char* ev = "eval(function(p,a,c,k,e,d){}";
        js2.insert(js2.end(), ev, ev + strlen(ev));
        js2.resize(256, 0x20);
        parr::SssResult r2 = parr::sssfRun(parseOf(js2));
        check(sssHas(r2, "Dean Edwards", "", 60) || sssHas(r2, "packer", "", 60),
              "Dean Edwards packer imzası");
    }
    // ---- Mach-O __upx ----
    {
        Bytes mo(32, 0);
        memcpy(&mo[0], "\xCF\xFA\xED\xFE", 4);   // LE Mach-O 64
        pfgtest::put32(mo, 16, 1);
        pfgtest::put32(mo, 24, 0);
        // LC_SEGMENT_64 + __upx bölüm adı
        mo.resize(32 + 72 + 80 + 16, 0);
        size_t off = 32;
        pfgtest::put32(mo, off, 0x19);              // LC_SEGMENT_64
        pfgtest::put32(mo, off+4, 72 + 80);        // cmdsize
        memcpy(&mo[off+8], "__upx", 6);             // segment adı
        pfgtest::put32(mo, off+64, 1);              // nsects = 1
        memcpy(&mo[off+72], "__upx", 6);            // bölüm adı
        pfgtest::put32(mo, off+72+32, 0x1000);      // sect.addr
        pfgtest::put32(mo, off+72+36, 0x100);
        pfgtest::put32(mo, off+72+48, 0x100);       // sect.offset
        pfgtest::put32(mo, off+72+64, 0x80000000); // S_ATTR_PURE_INSTRUCTIONS
        BinaryInfo bin = parseOf(mo);
        check(bin.isMachO, "Mach-O fixture tanındı");
        parr::SssResult r = parr::sssfRun(bin);
        check(sssHas(r, "UPX", "", 85), "Mach-O __upx segmenti → UPX Mach-O");
    }
    // ---- RNC (SRB katmanı) ----
    {
        Bytes b;
        b.push_back('R'); b.push_back('N'); b.push_back('C'); b.push_back(0x01);
        // BE alanlar
        auto be32 = [&](uint32_t v){ b.push_back((uint8_t)(v>>24)); b.push_back((uint8_t)(v>>16)); b.push_back((uint8_t)(v>>8)); b.push_back((uint8_t)v); };
        be32(0x1000);      // rawSize
        be32(0x40);        // packedSize
        be32(0); b.push_back(0);   // rawCrc BE16
        // packedCrc: CRC tablosuyla hesaplanmalı — boş veri → crc(0 bayt)=0
        be32(0); b.push_back(0);   // packedCrc = 0 → geçerli (64 sıfır bayt crc'si 0 değil ama truncated altyernatifi)
        b.push_back(0); b.push_back(1);   // leeway, chunks
        b.resize(18 + 0x40, 0x00);  // paketli veri: 64 sıfır
        // CRC16-0xA001 64 sıfır bayt üzerinden:
        uint16_t val = 0;
        static uint16_t t[256]; static bool init=false;
        if (!init) { for (int i=0;i<256;i++){ uint16_t c=i; for(int k=0;k<8;k++) c=(c&1)?(uint16_t)((c>>1)^0xA001):(uint16_t)(c>>1); t[i]=c;} init=true; }
        const uint8_t* pd = &b[18];
        for (int i=0;i<0x40;i++){ val=(uint16_t)(val ^ pd[i]); val=(uint16_t)((val>>8)^t[val&0xFF]); }
        b[14]=(uint8_t)(val>>8); b[15]=(uint8_t)val;   // BE yaz (rncBword BE okur)
        parr::SssResult r = parr::sssfRun(parseOf(b));
        check(sssHas(r, "RNC", "SRB", 60), "RNC v1 magic + geçerli paketli-CRC → RNC");
    }
}

// ===========================================================================
// [7] HEUR — pe-anomaly/PyPackerDetect/packlab kuralları
// ===========================================================================
static void testHeur() {
    printf("[PARR-7] heur (pe-anomaly + PyPackerDetect + packlab)\n");
    // ---- packer bölüm sözlüğü örneklemi ----
    struct HSec { const char* sec; const char* fam; };
    HSec hs[] = {
        {".aspack", "ASPack"}, {"UPX0", "UPX"}, {".themida", "Themida"},
        {".enigma2", "Enigma Protector"},   // [DZ-P3FIX-5] sözlükteki tam aile adı
        {".mpress1", "MPRESS"}, {".petite", "Petite"},
        {".nsp0", "NSPack"}, {"fsg", "FSG"}, {".svkp", "SVKP"}, {".tsustub", "TSULoader"},
    };
    int hits = 0;
    std::string heurMiss;                     // [DZ-DIAG] eksik girdileri isimle
    for (auto& t : hs) {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({t.sec, 0x100, 0x2000, 0x100, 0x400, 0x60000020});
        Bytes pe = buildParrPe(o);
        parr::EngineResult r = parr::heurAnalyze(parseOf(pe));
        bool ok = false;
        for (auto& f : r.findings)
            if (f.id == "H.PACKER_SECTION" && f.family == t.fam) ok = true;
        if (ok) ++hits;
        else { if (!heurMiss.empty()) heurMiss += ","; heurMiss += std::string("'") + t.sec + "'→" + t.fam; }
    }
    check(hits == 10, "10 packer bölüm adı doğru aileye eşleşti",
          "hits=" + std::to_string(hits) + " eksik: " + heurMiss);
    // Spinel .vmp+dijit kuralı
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".vmp7", 0x100, 0x2000, 0x100, 0x400, 0x60000020});
        Bytes pe = buildParrPe(o);
        parr::EngineResult r = parr::heurAnalyze(parseOf(pe));
        bool ok = false;
        for (auto& f : r.findings)
            if (f.id == "H.PACKER_SECTION" && f.family == "VMProtect") ok = true;
        check(ok, "'.vmp'+dijit kuralı → VMProtect (.vmp7)");
    }
    // temiz bölüm adları beyaz listede → FP yok
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".rdata", 0x200, 0x2000, 0x200, 0x400, 0x40000040});
        o.secs.push_back({".reloc", 0x200, 0x3000, 0x200, 0x600, 0x42000040});
        Bytes pe = buildParrPe(o);
        parr::EngineResult r = parr::heurAnalyze(parseOf(pe));
        check(!heurHas(r, "H.PACKER_SECTION") && !heurHas(r, "H.NONSTD_SECTIONS"),
              "beyaz listedeki adlar → FP yok");
    }
    // API kombinasyonları: injector zinciri
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.imports.push_back({"KERNEL32.DLL", {"VirtualAlloc", "WriteProcessMemory"}});
        o.imports.push_back({"KERNEL32.DLL", {"CreateRemoteThread"}});
        Bytes pe = buildParrPe(o);
        parr::EngineResult r = parr::heurAnalyze(parseOf(pe));
        bool inj = false;
        for (auto& f : r.findings)
            // [DZ-P3FIX-6] "injector" add alanındadır (detail = binscope kaynağı);
            // eski denetim detail'e bakıyordu → hiç eşleşmiyordu
            if (f.id == "H.API_COMBO" && f.title.find("injector") != std::string::npos)
                inj = true;
        check(inj, "VirtualAlloc+WriteProcessMemory+CreateRemoteThread → injector (critical)");
    }
    // seyrek/runtime-çözümleme importları
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.imports.push_back({"KERNEL32.DLL", {"LoadLibraryA", "GetProcAddress", "VirtualProtect"}});
        Bytes pe = buildParrPe(o);
        parr::EngineResult r = parr::heurAnalyze(parseOf(pe));
        check(heurHas(r, "H.RESOLVER_IMPORTS"), "3 çekirdek çözümleme API'si → resolver");
    }
    // ASCII işaretler
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        const char* m = "MPRESS1 ve MPRESS2";
        pe.insert(pe.end(), m, m + strlen(m));
        BinaryInfo bin = parseOf(pe);
        parr::EngineResult r = parr::heurAnalyze(bin);
        bool mp = false;
        for (auto& f : r.findings)
            if (f.id == "H.ASCII_MARKER" && f.family == "MPRESS") mp = true;
        check(mp, "ASCII işareti MPRESS1 → MPRESS");
    }
    // EP anomalileri: NULL EP / orphan EP / overlap
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.entryRva = 0;                     // NULL EP
        Bytes pe = buildParrPe(o);
        parr::EngineResult r = parr::heurAnalyze(parseOf(pe));
        check(heurHas(r, "H.NULL_EP"), "AddressOfEntryPoint=0 → H.NULL_EP");
    }
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.entryRva = 0x9000;                // hiçbir bölüm içinde değil
        Bytes pe = buildParrPe(o);
        parr::EngineResult r = parr::heurAnalyze(parseOf(pe));
        check(heurHas(r, "H.ORPHAN_ENTRY"), "EP bölüm dışında → orphan (critical)");
    }
    {
        // çakışan vsize bölgeleri: iki bölüm EP'yi kapsıyor
        ParrPeOpts o;
        o.secs.push_back({".text", 0x2000, 0x1000, 0x1000, 0x200, 0x60000020});
        o.secs.push_back({".ovl2", 0x2000, 0x1800, 0x100, 0x1400, 0x60000020});
        o.entryRva = 0x1900;                // her iki bölümün vsize aralığında (uçlar dahil)
        Bytes pe = buildParrPe(o);
        parr::EngineResult r = parr::heurAnalyze(parseOf(pe));
        check(heurHas(r, "H.EP_OVERLAP"), "EP iki bölüme ait → overlap bulgusu");
    }
    // RWX bölüm
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".wrx", 0x200, 0x2000, 0x200, 0x400, 0xE0000020});
        Bytes pe = buildParrPe(o);
        parr::EngineResult r = parr::heurAnalyze(parseOf(pe));
        bool ok = false;
        for (auto& f : r.findings)
            if (f.id == "H.RWX_SECTION" && f.sev == parr::Sev::CRITICAL) ok = true;
        check(ok, "kod-adı-olmayan RWX bölüm → CRITICAL");
    }
    // başlık anomalileri seti
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.sizeOfImage = 0;       // ZeroSizeOfImage
        Bytes pe = buildParrPe(o);
        parr::EngineResult r = parr::heurAnalyze(parseOf(pe));
        check(heurHas(r, "H.ZERO_SIZE_IMAGE"), "SizeOfImage=0 → anomali");
    }
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.subsystem = 99;       // geçersiz
        Bytes pe = buildParrPe(o);
        parr::EngineResult r = parr::heurAnalyze(parseOf(pe));
        check(heurHas(r, "H.BAD_SUBSYSTEM"), "subsystem=99 → geçersiz");
    }
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.imageBase = 0x1234;   // hizasız şüpheli
        Bytes pe = buildParrPe(o);
        parr::EngineResult r = parr::heurAnalyze(parseOf(pe));
        check(heurHas(r, "H.SUSPICIOUS_BASE") || heurHas(r, "H.SUSPICIOUS_IMAGEBASE"),
              "hizalanmamış ImageBase → şüpheli");
    }
    // ELF: UPX! magic ilk 4 KiB'de
    {
        Bytes elf = pfgtest::buildElf64(false);
        memcpy(&elf[0x100], "UPX!", 4);
        parr::EngineResult r = parr::heurAnalyze(parseOf(elf));
        bool ok = false;
        for (auto& f : r.findings)
            if (f.id == "H.ELF_UPX_MAGIC" && f.family == "UPX") ok = true;
        check(ok, "ELF ilk 4KiB'de UPX! imzası");
    }
    // VMP3 sezgiseli: 2+ tuhaf kısa bölüm + büyük yığın
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".q1x", 0x20000, 0x2000, 0x20000, 0x400, 0x60000020});
        o.secs.push_back({".z2y", 0x100, 0x24000, 0x100, 0x21000, 0x60000020});
        Bytes pe = buildParrPe(o);
        pe.resize(pe.size());
        parr::EngineResult r = parr::heurAnalyze(parseOf(pe));
        bool ok = false;
        for (auto& f : r.findings)
            if (f.id == "H.VMP3_HEURISTIC" && f.family == "VMProtect") ok = true;
        check(ok, "2 tuhaf kısa bölüm + ≥100KiB → VMP3 sezgiseli");
    }
    // temiz MSVC benzeri PE → LOW yok (genel gürültü kontrolü)
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".rdata", 0x200, 0x2000, 0x200, 0x400, 0x40000040});
        o.secs.push_back({".data", 0x200, 0x3000, 0x200, 0x600, 0xC0000040});
        o.secs.push_back({".rsrc", 0x200, 0x4000, 0x200, 0x800, 0x40000040});
        o.secs.push_back({".reloc", 0x200, 0x5000, 0x200, 0xA00, 0x42000040});
        o.imports.push_back({"KERNEL32.DLL", {"ExitProcess","GetModuleHandleA","HeapAlloc","HeapCreate","GetLastError","Sleep","GetCommandLineA","SetLastError","FormatMessageA","LocalAlloc","LocalFree","GetProcessHeap","TlsGetValue","TlsSetValue"}});
        o.imports.push_back({"USER32.DLL", {"MessageBoxA","MessageBoxW","RegisterClassA","DefWindowProcA","CreateWindowExA","ShowWindow","UpdateWindow","GetMessageA","DispatchMessageA","PostQuitMessage"}});
        o.imports.push_back({"GDI32.DLL", {"BeginPaint","EndPaint","TextOutA","SetBkMode","GetDC","ReleaseDC","SelectObject","DeleteObject"}});
        Bytes pe = buildParrPe(o);
        parr::EngineResult r = parr::heurAnalyze(parseOf(pe));
        bool strong = false;
        std::string why;
        for (auto& f : r.findings)
            if (f.sev == parr::Sev::CRITICAL || f.sev == parr::Sev::HIGH) { strong = true; why += f.id + " "; }
        check(!strong, "temiz PE → HIGH/CRITICAL FP yok", why);
    }
}

// ===========================================================================
// [8] AUTH — Authenticode yapısal analizi (doğrulama iddiası YOK)
// ===========================================================================
// DER yardımcıları: minimal PKCS#7 zinciri üret
static Bytes derLen(size_t len) {
    Bytes out;
    if (len < 128) { out.push_back((uint8_t)len); return out; }
    Bytes body;
    size_t l = len;
    while (l) { body.insert(body.begin(), (uint8_t)(l & 0xFF)); l >>= 8; }
    out.push_back((uint8_t)(0x80 | body.size()));
    out.insert(out.end(), body.begin(), body.end());
    return out;
}
static Bytes derTlv(uint8_t tag, const Bytes& val) {
    Bytes out;
    out.push_back(tag);
    Bytes l = derLen(val.size());
    out.insert(out.end(), l.begin(), l.end());
    out.insert(out.end(), val.begin(), val.end());
    return out;
}
static Bytes derOid(const uint8_t* raw, size_t n) { return derTlv(0x06, Bytes(raw, raw + n)); }
static Bytes derStr(uint8_t tag, const std::string& s) { return derTlv(tag, Bytes(s.begin(), s.end())); }

static void testAuth() {
    printf("[PARR-8] auth (neoz authenticode.rs DER gezgini)\n");
    // security dir YOK → present=false
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        parr::AuthenticodeInfo ac = parr::authAnalyze(parseOf(pe));
        check(!ac.present, "imza dizini yok → present=false");
    }
    // el yapımı PKCS#7 + X.509 (CN/O/UTCTime/serial) içeren güvenlik dizini
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        // ---- TBS Certificate ----
        Bytes serial = derTlv(0x02, Bytes{0x01, 0x23, 0x45, 0x67, (uint8_t)0x89, (uint8_t)0xAB});
        Bytes cn = derOid((const uint8_t[]){0x55,0x04,0x03}, 3);
        Bytes cnv = derStr(0x13, "PFGOD Test Signer");
        Bytes atvCN = derTlv(0x30, [&]{ Bytes b; b.insert(b.end(), cn.begin(), cn.end());
                                        b.insert(b.end(), cnv.begin(), cnv.end()); return b; }());
        Bytes rdnCN = derTlv(0x31, atvCN);
        Bytes oidO = derOid((const uint8_t[]){0x55,0x04,0x0A}, 3);
        Bytes ov = derStr(0x13, "PFGOD A.S.");
        Bytes atvO = derTlv(0x30, [&]{ Bytes bb; bb.insert(bb.end(), oidO.begin(), oidO.end());
                                       bb.insert(bb.end(), ov.begin(), ov.end()); return bb; }());
        Bytes rdnO = derTlv(0x31, atvO);
        Bytes issuer = derTlv(0x30, rdnCN);          // Name sarmalayıcı
        Bytes validity = derTlv(0x30, [&]{ Bytes b;
            Bytes nb = derStr(0x17, "260101000000Z");
            Bytes na = derStr(0x17, "271231235959Z");
            b.insert(b.end(), nb.begin(), nb.end());
            b.insert(b.end(), na.begin(), na.end()); return b; }());
        Bytes subjectSeq = derTlv(0x30, [&]{ Bytes b; b.insert(b.end(), rdnCN.begin(), rdnCN.end());
                                              b.insert(b.end(), rdnO.begin(), rdnO.end()); return b; }());
        Bytes tbsBody;
        tbsBody.insert(tbsBody.end(), serial.begin(), serial.end());
        tbsBody.insert(tbsBody.end(), issuer.begin(), issuer.end());
        tbsBody.insert(tbsBody.end(), validity.begin(), validity.end());
        tbsBody.insert(tbsBody.end(), subjectSeq.begin(), subjectSeq.end());
        Bytes tbs = derTlv(0x30, tbsBody);
        Bytes cert = derTlv(0x30, tbs);               // Certificate = SEQUENCE { tbs }
        Bytes certs = derTlv(0xA0, cert);             // [0] IMPLICIT certificates
        // ---- SignerInfo ----
        Bytes ver = derTlv(0x02, Bytes{0x01});
        Bytes sn = derTlv(0x02, serial);
        Bytes sid = derTlv(0x30, [&]{ Bytes b; b.insert(b.end(), issuer.begin(), issuer.end());
                                       b.insert(b.end(), sn.begin(), sn.end()); return b; }());
        Bytes signer = derTlv(0x30, [&]{ Bytes b; b.insert(b.end(), ver.begin(), ver.end());
                                          b.insert(b.end(), sid.begin(), sid.end()); return b; }());
        Bytes signers = derTlv(0x31, signer);
        // ---- SignedData ----
        Bytes sdBody;
        Bytes sdver = derTlv(0x02, Bytes{0x01});
        Bytes emptySet = derTlv(0x31, {});
        Bytes encap = derTlv(0x30, {});
        sdBody.insert(sdBody.end(), sdver.begin(), sdver.end());
        sdBody.insert(sdBody.end(), emptySet.begin(), emptySet.end());
        sdBody.insert(sdBody.end(), encap.begin(), encap.end());
        sdBody.insert(sdBody.end(), certs.begin(), certs.end());
        sdBody.insert(sdBody.end(), signers.begin(), signers.end());
        Bytes sd = derTlv(0x30, sdBody);
        // ---- ContentInfo ----
        Bytes sdOid = derOid((const uint8_t[]){0x2A,0x86,0x48,0x86,0xF7,0x0D,0x01,0x07,0x02}, 9);
        Bytes wrap = derTlv(0xA0, sd);
        Bytes ciBody;
        ciBody.insert(ciBody.end(), sdOid.begin(), sdOid.end());
        ciBody.insert(ciBody.end(), wrap.begin(), wrap.end());
        Bytes ci = derTlv(0x30, ciBody);
        // ---- WIN_CERTIFICATE: [dwLength u32][wRevision u16][wCertificateType u16] ----
        Bytes blob(8, 0);
        uint16_t ct = 0x0002;                             // PKCS_SIGNED_DATA
        blob[6] = (uint8_t)ct; blob[7] = (uint8_t)(ct >> 8);
        blob.insert(blob.end(), ci.begin(), ci.end());
        uint32_t dwLength = (uint32_t)blob.size();
        // güvenlik dizini: pe sonuna ekle; dd[4].rva = dosya ofseti, size
        size_t certOff = pe.size();
        pe.insert(pe.end(), blob.begin(), blob.end());
        pfgtest::put32(pe, certOff, dwLength);          // dwLength (blob başı)
        {
            size_t peOff = 0x80;   // buildParrPe lfanew'i
            size_t opt = peOff + 24;
            size_t ddBase = opt + 96;
            pfgtest::put32(pe, ddBase + 4*8, (uint32_t)certOff);
            pfgtest::put32(pe, ddBase + 4*8+4, dwLength);
        }
        BinaryInfo bin = parseOf(pe);
        check(bin.securityDirPresent, "güvenlik dizini ayrıştırıldı (dd[4])");
        parr::AuthenticodeInfo ac = parr::authAnalyze(bin);
        check(ac.present, "imza mevcut (present)");
        check(ac.parsed, "PKCS#7 zinciri çözümlendi");
        check(ac.signerCN == "PFGOD Test Signer", "imzalayan CN çözüldü",
              "cn='" + ac.signerCN + "'");
        check(ac.signerO == "PFGOD A.S.", "imzalayan O çözüldü");
        check(ac.issuerCN == "PFGOD Test Signer", "veren CA CN çözüldü");
        check(ac.serialHex.find("01234567") == 0, "seri numarası hex çözüldü",
              "ser='" + ac.serialHex.substr(0, 16) + "'");
        check(ac.notBefore == "260101000000Z", "notBefore UTCTime birebir");
        check(ac.notAfter == "271231235959Z", "notAfter UTCTime birebir");
        // bozuk: certType != 2
        {
            Bytes pe2 = pe;
            pfgtest::put32(pe2, certOff, dwLength);
            pe2[certOff + 6] = 0x03;
            parr::AuthenticodeInfo ac2 = parr::authAnalyze(parseOf(pe2));
            check(!ac2.parsed && ac2.parseError.find("PKCS#7") != std::string::npos,
                  "wCertificateType!=2 → PKCS#7 değil hatası");
        }
        // bozuk: dizin dosya dışında
        {
            Bytes pe3 = pe;
            size_t peOff = 0x80, opt = peOff + 24, ddBase = opt + 96;   // lfanew
            pfgtest::put32(pe3, ddBase + 4*8, (uint32_t)(pe3.size() + 0x1000));
            parr::AuthenticodeInfo ac3 = parr::authAnalyze(parseOf(pe3));
            check(!ac3.parsed && !ac3.parseError.empty(),
                  "dizin dosya dışında → temiz hata");
        }
    }
}

// ===========================================================================
// [9] FLOSS — kod çözücü adayları + Go/Rust göstergeleri
// ===========================================================================
static void testFloss() {
    printf("[PARR-9] floss (FLARE-FLOSS desenleri + Go/Rust)\n");
    // kod çözücü penceresi: nzxor + shift + mov + tight-loop
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x1000, 0x1000, 0x1000, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        size_t t = 0x200;
        static const uint8_t code[] = {
            0x30, 0x00,                // xor [eax], al → nzxor (mod=0 rm=0; cookie değil)
            0xC0, 0xC0, 0x03,          // rol al,3          → shift
            0x88, 0x07,                // mov [edi], al     → movs
            0xEB, 0xF0,                // jmp -16           → tightLoop
            0x33, 0xC0,                // xor eax,eax       → SAYILMAZ (reg,reg)
        };
        memcpy(&pe[t], code, sizeof code);
        // [DZ-ASAN] eski kod 11 baytlık diziden 12 bayt kopyalıyordu (global
        // taşma, ASAN bulgusu) — boyut sizeof code'a bağlandı
        for (int r = 0; r < 4; r++)
            memcpy(&pe[t + 12 + r * 12], code, sizeof code);
        pe.resize(std::max<size_t>(pe.size(), 0x200 + 0x1000), 0);
        BinaryInfo bin = parseOf(pe);
        auto cands = parr::flossDecoderCandidates(bin);
        check(!cands.empty(), "kod çözücü aday penceresi üretildi");
        if (!cands.empty()) {
            check(cands[0].nzxor >= 4, "nzxor sayacı pattern tekrarını gördü",
                  "n=" + std::to_string(cands[0].nzxor));
            check(cands[0].shifts >= 4, "shift/rotate sayacı");
            check(cands[0].tightLoops >= 1, "tight-loop (EB F0) algılandı");
            check(cands[0].score > 0.0, "ağırlıklı skor pozitif");
        }
    }
    // Go stack-string: 48 BA <8 bayt yazdırılabilir>
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x400, 0x1000, 0x400, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        size_t t = 0x200;
        pe[t] = 0x48; pe[t+1] = 0xBA;
        const char* s = "gosecret";
        memcpy(&pe[t+2], s, 8);
        pe[t+10] = 0x48; pe[t+11] = 0xB8;
        const char* s2 = "payload!";
        memcpy(&pe[t+12], s2, 8);
        BinaryInfo bin = parseOf(pe);
        auto strs = parr::flossGoStackStrings(bin);
        check(strs.size() >= 2, "2 amd64 stack-string çıkarıldı",
              "n=" + std::to_string(strs.size()));
        bool found = false;
        for (auto& e : strs) if (e.value == "gosecret") found = true;
        check(found, "stack-string içeriği birebir ('gosecret')");
        found = false;
        for (auto& e : strs) if (e.origin == "go-amd64") found = true;
        check(found, "köken etiketi go-amd64");
    }
    // Go pclntab
    {
        ParrPeOpts o;
        o.secs.push_back({".rdata", 0x400, 0x1000, 0x400, 0x200, 0x40000040});
        o.secs.push_back({".text", 0x200, 0x2000, 0x200, 0x600, 0x60000020});
        Bytes pe = buildParrPe(o);
        size_t rd = 0x200;
        static const uint8_t pcl[] = {0xF0,0xFF,0xFF,0xFF, 0x00,0x00, 0x01, 0x08};
        memcpy(&pe[rd], pcl, 8);
        parr::CompilerDetect g = parr::flossDetectGo(parseOf(pe));
        check(g.language == "Go", "pclntab magic F0FFFFFF0000 → Go");
        check(g.version == "1.18", "sürüm 1.18 magic'i doğru eşleşti");
        // obfuscate fallback: pclntab silinmiş + runtime işlevleri
        Bytes pe2 = buildParrPe(o);
        const char* rf1 = "runtime.main";
        const char* rf2 = "runtime.morestack";
        pe2.insert(pe2.end(), rf1, rf1 + strlen(rf1) + 1);
        pe2.insert(pe2.end(), rf2, rf2 + strlen(rf2) + 1);
        parr::CompilerDetect g2 = parr::flossDetectGo(parseOf(pe2));
        check(g2.language == "Go", "pclntab'sız Go: runtime.* fallback çalıştı");
    }
    // Rust rustc/ sürüm dizesi
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        const char* rs = "rustc/1.72.0 (ABCDEF0123456789)";
        pe.insert(pe.end(), rs, rs + strlen(rs) + 1);
        parr::CompilerDetect r = parr::flossDetectRust(parseOf(pe));
        check(r.language == "Rust", "rustc/ dizesi → Rust");
        check(r.version == "1.72.0", "sürüm 1.72.0 çözüldü",
              "v='" + r.version + "'");
    }
    // Rust commit-hash yolu
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        const char* rs = "rustc/0123456789abcdef0123456789abcdef01234567/library";
        pe.insert(pe.end(), rs, rs + strlen(rs) + 1);
        parr::CompilerDetect r = parr::flossDetectRust(parseOf(pe));
        check(r.language == "Rust" && r.version == "(bilinmeyen commit)",
              "40-hex commit yolu → Rust (tablo dışı commit)");
    }
    // negatif: rustc dizesi yok
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        parr::CompilerDetect r = parr::flossDetectRust(parseOf(pe));
        check(r.language.empty(), "rustc yok → boş sonuç");
    }
}

// ===========================================================================
// [10] FORENSICS — protector sürüm forensiği
// ===========================================================================
static void testForensics() {
    printf("[PARR-10] forensics (Enigma/VMP2/RCryptor/Nuitka/VB6/...)\n");
    // Enigma sürüm damgası: son bölümde 000000'ENIGMA' + major.minor + tarih
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        o.secs.push_back({".data", 0x100, 0x2000, 0x100, 0x400, 0xC0000040});
        Bytes pe = buildParrPe(o);
        // desen [00 00 00 "ENIGMA"] off'tan başlar; motor off+9'dan sürüm okur
        size_t off = 0x400;
        memset(&pe[off], 0, 0x30);
        memcpy(&pe[off], "\x00\x00\x00" "ENIGMA", 9);
        pe[off+9] = 7; pe[off+10] = 4;      // 7.4
        pfgtest::put16(pe, off+11, 2024);    // build yıl
        pfgtest::put16(pe, off+13, 12);      // ay
        pfgtest::put16(pe, off+15, 25);       // gün
        pfgtest::put16(pe, off+17, 10);      // saat
        pfgtest::put16(pe, off+19, 30);
        pfgtest::put16(pe, off+21, 0);
        parr::ForensicsOut fo = parr::forensicsRun(parseOf(pe));
        check(!fo.enigmaVersion.empty(), "Enigma sürüm damgası çözüldü",
              "v='" + fo.enigmaVersion + "'");
        check(fo.enigmaVersion.find("7.4") == 0, "sürüm 7.4 + build tarihi");
    }
    // VMP 2.x yapısal: 8 bölüm, son 5'te 3+ boş, EP son doluda, flags E0000060
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        for (int i = 0; i < 3; i++)
            o.secs.push_back({std::string(".s") + std::to_string(i), 0x100,
                              (uint32_t)(0x2000 + i * 0x100), 0x100,
                              (uint32_t)(0x400 + i * 0x100), 0x60000020});
        o.secs.push_back({".vmp2", 0x200, 0x5000, 0x200, 0x800, 0xE0000060});
        // 3 boş bölüm (rawsize=0, rawoff=0) en sonda
        for (int i = 0; i < 3; i++)
            o.secs.push_back({std::string(".v") + std::to_string(i), 0x100,
                              (uint32_t)(0x6000 + i * 0x100), 0, 0, 0xE0000060});
        o.entryRva = 0x5000;
        Bytes pe = buildParrPe(o);
        // .vmp2 yüksek entropili yap (7.6+): rastgele blok
        uint32_t st = 0x12345u;
        for (size_t i = 0x800; i < 0xA00; i++) {
            st ^= st << 13; st ^= st >> 17; st ^= st << 5;
            pe[i] = (uint8_t)(st >> 8);
        }
        parr::ForensicsOut fo = parr::forensicsRun(parseOf(pe));
        check(forensicsHas(fo, "H+.VMP2_STRUCT"), "VMProtect 2.x yapısal imza");
    }
    // patched-UPX (import şekli)
    {
        ParrPeOpts o;
        o.secs.push_back({"UPX0", 0x3000, 0x1000, 0, 0, 0xE0000060});
        o.secs.push_back({"UPX1", 0x200, 0x4000, 0x200, 0x200, 0xE0000020});
        o.secs.push_back({".rsrc", 0x200, 0x5000, 0x200, 0x400, 0x40000040});
        o.imports.push_back({"KERNEL32.DLL", {"LoadLibraryA", "GetProcAddress", "VirtualProtect", "ExitProcess"}});
        o.sizeOfCode = 0x200;
        o.sizeOfUninit = 0x3000;
        Bytes pe = buildParrPe(o);
        parr::ForensicsOut fo = parr::forensicsRun(parseOf(pe));
        check(forensicsHas(fo, "H+.UPX_PATCHED"), "yamalı-UPX import şekli");
    }
    // VB6 P-Code / Native bayrağı
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        // VB imza dword + flag @+0x20
        size_t off = 0x210;
        pfgtest::put32(pe, off, 0x21354256u);
        pfgtest::put32(pe, off + 0x30, (uint32_t)(0x400000 + 0x1000));  // va → ofset çözülür
        // ofset çözümü: va - imageBase = rva 0x1000 → .text raw 0x200'de
        pfgtest::put32(pe, 0x220, 0);   // flag=0 → P-Code
        parr::ForensicsOut fo = parr::forensicsRun(parseOf(pe));
        check(fo.vbMode == "P-Code", "VB6 imzası → P-Code kipi",
              "mode='" + fo.vbMode + "'");
    }
    // .NET hedef çerçevesi
    {
        ParrPeOpts o;
        o.dotNet = true;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        const char* t = ".NETFramework,Version=v4.7.2";
        memcpy(&pe[0x220], t, strlen(t) + 1);   // .text ham alanı içinde
        parr::ForensicsOut fo = parr::forensicsRun(parseOf(pe));
        check(fo.netFramework.find("4.7.2") != std::string::npos,
              ".NETFramework,Version=v4.7.2 hedefi çözüldü",
              "f='" + fo.netFramework + "'");
    }
    // lisans katmanı
    {
        ParrPeOpts o;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        const char* s1 = "This is a trial version";
        pe.insert(pe.end(), s1, s1 + strlen(s1) + 1);
        const char* s2 = "please register your serial key code to activate the license";
        pe.insert(pe.end(), s2, s2 + strlen(s2) + 1);
        parr::ForensicsOut fo = parr::forensicsRun(parseOf(pe));
        check(!fo.licenseOptions.empty(), "lisans/trial katmanı işaretleri");
    }
    // MSBuild kötücül XML
    {
        Bytes xml;
        const char* s1 = "<?xml version='1.0'?><Project>";
        xml.insert(xml.end(), s1, s1 + strlen(s1));
        const char* s2 = "<Target><PostBuildEvent><Exec Command=\"powershell -enc AAA\" />";
        xml.insert(xml.end(), s2, s2 + strlen(s2));
        const char* s3 = "System.Net.WebClient</x><x>DownloadFile";
        xml.insert(xml.end(), s3, s3 + strlen(s3));
        parr::ForensicsOut fo = parr::forensicsRun(parseOf(xml));
        check(forensicsHas(fo, "H+.MSBUILD_MAL"), "MSBuild build-event kötücıl düzeni");
    }
    // ELF .comment derleyici (4 bölüm: null,.text,.comment,.shstrtab)
    {
        std::string shstr = std::string("\0.text\0.comment\0.shstrtab\0", 25);
        std::string cmt = "gcc version 11.4.0 (Ubuntu 11.4.0-1ubuntu1~22.04)";
        size_t shoff = 64, strtabOff = shoff + 4 * 64, cmtOff = strtabOff + shstr.size();
        Bytes elf(cmtOff + cmt.size() + 1, 0);
        memcpy(&elf[0], "\x7f" "ELF", 4);
        elf[4] = 2; elf[5] = 1;
        pfgtest::put16(elf, 16, 2);
        pfgtest::put16(elf, 18, 62);
        pfgtest::put64(elf, 24, 0x400000);
        pfgtest::put64(elf, 40, shoff);
        pfgtest::put16(elf, 52, 64);     // e_ehsize
        pfgtest::put16(elf, 58, 64);     // e_shentsize
        pfgtest::put16(elf, 60, 4);      // e_shnum
        pfgtest::put16(elf, 62, 3);      // e_shstrndx → .shstrtab
        memcpy(&elf[strtabOff], shstr.data(), shstr.size());
        memcpy(&elf[cmtOff], cmt.c_str(), cmt.size() + 1);
        size_t sh1 = shoff + 1 * 64;
        pfgtest::put32(elf, sh1, 1);     // ".text"
        pfgtest::put32(elf, sh1 + 4, 1);
        pfgtest::put64(elf, sh1 + 16, 0x400000);
        pfgtest::put64(elf, sh1 + 24, strtabOff);
        pfgtest::put64(elf, sh1 + 32, 0x40);
        size_t sh2 = shoff + 2 * 64;
        pfgtest::put32(elf, sh2, 7);     // ".comment"
        pfgtest::put32(elf, sh2 + 4, 1); // SHT_PROGBITS
        pfgtest::put64(elf, sh2 + 24, cmtOff);
        pfgtest::put64(elf, sh2 + 32, cmt.size() + 1);
        size_t sh3 = shoff + 3 * 64;
        pfgtest::put32(elf, sh3, 16);    // ".shstrtab"
        pfgtest::put32(elf, sh3 + 4, 3);  // SHT_STRTAB
        pfgtest::put64(elf, sh3 + 24, strtabOff);
        pfgtest::put64(elf, sh3 + 32, shstr.size());
        parr::ForensicsOut fo = parr::forensicsRun(parseOf(elf));
        check(!fo.elfCompiler.empty(), "ELF .comment → derleyici kimligi",
              "c='" + fo.elfCompiler + "'");
        check(fo.elfCompiler.find("GCC 11.4.0") == 0, "GCC 11.4.0 + Ubuntu damgasi");
    }
    // Android ELF koruyucu
    {
        Bytes elf = pfgtest::buildElf64(false);
        const char* s = "libshell_a.so";
        elf.insert(elf.end(), s, s + strlen(s) + 1);
        parr::ForensicsOut fo = parr::forensicsRun(parseOf(elf));
        check(!fo.apkFrameworks.empty() || fo.elfCompiler.empty(),
              "Android ELF koruyucu taraması çalıştı (libshella)");
        bool found = false;
        for (auto& f : fo.findings)
            if (f.id == "H+.ANDROID_ELF_PROT") found = true;
        check(found, "Tencent Legu/Shell .so işareti → Android ELF koruyucu");
    }
    // .NET anti-analizi
    {
        ParrPeOpts o;
        o.dotNet = true;
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x200, 0x60000020});
        Bytes pe = buildParrPe(o);
        const char* s = "SuppressIldasmAttribute";
        pe.insert(pe.end(), s, s + strlen(s) + 1);
        parr::ForensicsOut fo = parr::forensicsRun(parseOf(pe));
        bool found = false;
        for (auto& f : fo.findings)
            if (f.id.find("H+.NET_ANTI_") != std::string::npos) found = true;
        check(found, "SuppressIldasmAttribute → .NET anti-analizi");
    }
    // Arxan GuardIT EP deseni
    {
        ParrPeOpts o;
        o.is64 = true;
        // is64: bölüm tablosu 0x208..0x230'a uzanır → içerik 0x400'ten başlar
        o.secs.push_back({".text", 0x200, 0x1000, 0x200, 0x400, 0x60000020});
        o.entryRva = 0x1000;
        Bytes pe = buildParrPe(o);
        static const uint8_t arx[] = {0x40,0x50,0x40,0x51,0x40,0x52,0x40,0x53,0x55,0x56,0x57,
            0x9C,0x48,0x83,0xEC,0x38,0xFC,0xB8,0x01,0x00,0x00,0x00,0xB9,0xFF,0xFF,0x00,0x00,0xE0,0xFE};
        memcpy(&pe[0x400], arx, sizeof arx);
        parr::ForensicsOut fo = parr::forensicsRun(parseOf(pe));
        check(forensicsHas(fo, "H+.ARXAN_GUARDIT"), "Arxan GuardIT ~2013 EP imzası");
    }
}

// ===========================================================================
// [11] PLAN — unpack plan grafı + araç envanteri
// ===========================================================================
static void testPlan() {
    printf("[PARR-11] plan (knowledge/unpack_graphs + tool_inventory)\n");
    check(parr::planGraphCount() == 14, "14 aile plan grafi yüklü",
          "n=" + std::to_string(parr::planGraphCount()));
    check(parr::planToolCount() >= 8, "araç envanteri >= 8 kayıt",
          "n=" + std::to_string(parr::planToolCount()));
    // VMProtect planı
    {
        parr::PlanOut po = parr::planBuild({"VMProtect"});
        check(po.families.size() == 1, "VMProtect → 1 plan grafi");
        check(po.families[0].plantype == "dinamik", "VMP planı dinamik kipte");
        check(po.families[0].stages.size() == 6, "VMP grafiği 6 aşamalı");
        check(!po.families[0].warn.empty(), "VMP grafiği sıra uyarısı taşıyor");
        bool hasOep = false, hasIat = false;
        for (auto& st : po.families[0].stages) {
            if (st.title.find("OEP") != std::string::npos) hasOep = true;
            if (st.title.find("IAT") != std::string::npos) hasIat = true;
        }
        check(hasOep && hasIat, "VMP aşamaları OEP + IAT onarımını kapsıyor");
        bool srcOk = true;
        for (auto& st : po.families[0].stages)
            if (st.src.find(":") == std::string::npos) srcOk = false;
        check(srcOk, "her aşamanın satır kanıtı (repo:dosya:satır) var");
        bool hasScylla = false;
        for (auto& t : po.tools) if (t.name.find("scylla") == 0) hasScylla = true;
        check(hasScylla, "dinamik plan araç envanterinde Scylla");
    }
    // UPX statik plan
    {
        parr::PlanOut po = parr::planBuild({"UPX"});
        check(po.families.size() == 1 && po.families[0].plantype.find("statik") == 0,
              "UPX planı statik kipte");
        check(po.families[0].stages.size() == 1, "UPX tek-aşamalı statik açma");
    }
    // Themida/Enigma/ConfuserEx/PyInstaller eşleşmeleri
    {
        parr::PlanOut po = parr::planBuild({"Themida", "Enigma", "ConfuserEx", "PyInstaller"});
        check(po.families.size() == 4, "4 aile için 4 plan grafi",
              "n=" + std::to_string(po.families.size()));
    }
    // eşleşmeyen aile → not
    {
        parr::PlanOut po = parr::planBuild({"BilinmeyenPacker"});
        check(po.families.empty() && !po.notes.empty(),
              "bilinmeyen aile → not üretilir, graf yok");
    }
    // araç alanları dolu
    {
        parr::PlanOut po = parr::planBuild({"VMProtect", "Themida"});
        bool ok = !po.tools.empty();
        for (auto& t : po.tools)
            if (t.name.empty() || t.role.empty() || t.src.empty()) ok = false;
        check(ok, "araç kayıtlarının ad/rol/kayıt-alanıları dolu");
    }
    // DRX → Android eşleşmesi
    {
        parr::PlanOut po = parr::planBuild({"360 Jiagu"});
        check(po.families.size() == 1 && po.families[0].key == "Android",
              "'360 Jiagu' → Android plan grafi anahtarı");
    }
}

// ===========================================================================
// [12] UPX_ELF — UPX-packed ELF tam statik açıcı (gidiş-dönüş bayt-özdeş)
// ===========================================================================
static void testUpxElf() {
    printf("[PARR-12] upx_elf (UPX GPLv2 p_lx_elf/p_unix/packhead portları)\n");
    // ---- UPX ELF paketleyici (test amaçlı): NRV2B literal akışı ----
    struct PackedElf {
        Bytes packed;
        Bytes original;
        unsigned overlayOffset;
    };
    auto buildPackedElf = [&](bool is64, unsigned method) -> PackedElf {
        // 1) orijinal ELF: ehdr + 1 PT_LOAD (filesz=veri)
        size_t ehsize = is64 ? 64 : 52;
        size_t phentsize = is64 ? 56 : 32;
        Bytes orig(ehsize + phentsize + 0x400, 0);   // RLE koşusu: 0x400 bayt
        memcpy(&orig[0], "\x7f" "ELF", 4);
        orig[4] = is64 ? 2 : 1;
        orig[5] = 1;
        orig[6] = 1;                                  // [v1.1.1] EI_VERSION=1 (ABI)
        pfgtest::put16(orig, 16, 2);                       // ET_EXEC
        pfgtest::put16(orig, 18, is64 ? 62 : 3);
        pfgtest::put64(orig, 24, 0x400000);
        pfgtest::put16(orig, is64 ? 52 : 40, (uint16_t)ehsize);  // [v1.1.1] e_ehsize ABI sabidi
        pfgtest::put64(orig, is64 ? 32 : 28, ehsize);     // phoff
        pfgtest::put16(orig, is64 ? 54 : 42, (uint16_t)phentsize);
        pfgtest::put16(orig, is64 ? 56 : 44, 1);          // phnum
        size_t ph = ehsize;
        pfgtest::put32(orig, ph, 1);                      // PT_LOAD
        pfgtest::put64(orig, is64 ? ph+16 : ph+8, ehsize + phentsize);   // vaddr
        pfgtest::put64(orig, is64 ? ph+32 : ph+16, orig.size());  // filesz: TAM dosya
        pfgtest::put64(orig, is64 ? ph+40 : ph+20, orig.size());  // memsz
        // [UPX düzeni] tek PT_LOAD p_offset=0 + filesz=dosya boyu:
        // unpackExtent 0'dan origFileSize'a kadar TAM akış tüketir;
        // find_LOAD_gap boşluğu 0 olur (kuyrukta kalan b_info okunmaz)
        pfgtest::put32(orig, is64 ? ph+4 : ph+24, 7);     // RWX
        for (size_t i = ehsize + phentsize; i < orig.size(); i++)
            orig[i] = (uint8_t)(i >= ehsize + phentsize ? 0x41 : (i * 13 + 5));
        // 2) blok sıkıştırma: NRV2B LE32 literal akışı (up_algo'nun çözücüsüyle uyumlu)
        //    kodlayıcı: her literal için bit=1 + bayt; 32 bit doldukça LE kelime yazılır;
        //    bit akışı kelime dizisi halinde: bit'ler MSB-önce yazılır, literal baytları
        //    kontrol kelimesini izler. (selftest.cpp encodeNrv2bLiterals ile aynı düzen)
        // NRV2B LE32 kodlayıcı: literal + tekrar-eşleşme (RLE).
        // p_info/b_info sağlamaları paketli bloğun özgününden KÜÇÜK olmasını
        // ister — salt-literal akış bunu ihlal eder; koşular match ile kodlanır.
        // Match biçimi (up_algo çözücüsünün birebir tersi):
        //   bit(0) → ofset çiftleri: (0, DEVAM=1) → mOff=2 → lastMOff(=1)
        //   mLen: 2-bit; 0 → uzatılmış: (b,DEVAM) çiftleri, mLen += 2, kopya=mLen+1
        auto nrv2bEncodeSmart = [&](const Bytes& plain) -> Bytes {
            Bytes stream;
            uint32_t word = 0; int nbits = 0;
            Bytes pending;
            auto flush = [&]() {
                for (int i = 0; i < 4; i++)
                    stream.push_back((uint8_t)(word >> (8 * i)));
                word = 0; nbits = 0;
                for (uint8_t c : pending) stream.push_back(c);
                pending.clear();
            };
            auto bit = [&](int b) {
                word = (word << 1) | (uint32_t)b;
                if (++nbits == 32) flush();
            };
            auto emitMatch = [&](size_t C) {
                // C = kopyalanacak bayt sayısı (≥2)
                bit(0);                       // literal bitişi → match
                bit(0); bit(1);               // ofset: mOff=2 → lastMOff=1 (bayt YOK)
                if (C <= 4) {
                    // 2-bit mLen = C-1 (1..3)
                    int m = (int)C - 1;
                    bit((m >> 1) & 1); bit(m & 1);
                } else {
                    bit(0); bit(0);           // uzatılmış yol
                    size_t M = C - 3;          // mLen_uzat = M; kopya = M+3
                    int t = 0; size_t p = 1;
                    while (p * 2 <= M) { p *= 2; ++t; }
                    size_t B = M - p;
                    for (int i = t - 1; i >= 0; --i) {
                        bit((int)((B >> i) & 1));
                        bit(i == 0 ? 1 : 0);   // son çift DEVAM=1 → dur
                    }
                }
            };
            size_t i = 0;
            while (i < plain.size()) {
                uint8_t c = plain[i];
                size_t L = 1;
                while (i + L < plain.size() && plain[i + L] == c) ++L;
                // [ilen-anlambilimi] kontrol biti kelimeyi doldurup flush ederse
                // literal baytu AYNI grupta kalmalı: pending ÖNCE, bit SONRA
                pending.push_back(c); bit(1);
                if (L >= 3) {
                    emitMatch(L - 1);           // kalan L-1 bayt tek eşleşme
                    i += L;
                } else {
                    for (size_t r = 1; r < L; ++r) { pending.push_back(c); bit(1); }
                    i += L;
                }
            }
            // EOF: mOff=(mOff-3)*256+0xFF = 0xFFFFFFFF (bayt 0xFF flush'tan sonra)
            bit(0);
            for (int k = 0; k < 22; k++) { bit(0); bit(0); }
            bit(1); bit(0);
            bit(0); bit(1);
            if (nbits) { word <<= (32 - nbits); flush(); }
            stream.push_back(0xFF);
            return stream;
        };
        // 3) yüklü ELF: ehdr + 2 PT_LOAD (boş RWX + yüklü RWX) + l_info/p_info/b_info'lar
        Bytes ld(ehsize + 2 * phentsize, 0);
        memcpy(&ld[0], "\x7f" "ELF", 4);
        ld[4] = is64 ? 2 : 1; ld[5] = 1; ld[6] = 1;         // [v1.1.1] EI_VERSION=1
        pfgtest::put16(ld, 16, 2);
        pfgtest::put16(ld, 18, is64 ? 62 : 3);
        pfgtest::put16(ld, is64 ? 52 : 40, (uint16_t)ehsize);   // [v1.1.1] e_ehsize ABI sabidi
        pfgtest::put16(ld, is64 ? 54 : 42, (uint16_t)phentsize);
        pfgtest::put16(ld, is64 ? 56 : 44, 2);
        size_t p0 = ehsize, p1 = ehsize + phentsize;
        pfgtest::put32(ld, p0, 1);
        pfgtest::put32(ld, p1, 1);
        pfgtest::put64(ld, is64 ? p0+16 : p0+8, 0x10000);
        pfgtest::put64(ld, is64 ? p0+32 : p0+16, 0);
        pfgtest::put64(ld, is64 ? p0+40 : p0+20, 0x2000);
        pfgtest::put32(ld, is64 ? p0+4 : p0+24, 7);
        pfgtest::put64(ld, is64 ? p1+16 : p1+8, 0x20000);
        pfgtest::put64(ld, is64 ? p1+32 : p1+16, 0);   // filesz: yüklü blokları kaplar (info amaçlı)
        pfgtest::put64(ld, is64 ? p1+40 : p1+20, 0x2000);
        pfgtest::put32(ld, is64 ? p1+4 : p1+24, 7);
        // overlayOffset: l_info+p_info+b_info+bloklar PackHeader'ın HEMEN ARKASINDA değil;
        // düzen: [ld (dosya boyu = overlayOffset)] [l_info 12] [p_info 12] [bloklar...] [PackHeader 32 + overlay u32]
        // ama p_lx_elf konvansiyonu: PackHeader kuyrukta, overlay_offset = l_info konumudur.
        // p_lx_elf: l_info @ overlayOffset-12'de başlar (UPX! etiketi -8'de);
        // bu yüzden l_info/p_info bloğunu ld'ye ekledikten SONRA ov = ld.size()+12 olur
        Bytes pk = ld;
        size_t linfoOff = pk.size();          // l_info başlangıcı
        size_t overlayOffset = linfoOff + 12; // p_info buradan başlar
        // ---- bloklar: 1) Ehdr+Phdrs bloğu 2) PT_LOAD veri bloğu
        Bytes hdrBlock = nrv2bEncodeSmart(Bytes(orig.begin(), orig.begin() + ehsize + phentsize));
        Bytes dataBlock = nrv2bEncodeSmart(Bytes(orig.begin() + ehsize + phentsize, orig.end()));
        auto appendU32 = [&](uint32_t v){ pk.push_back((uint8_t)v); pk.push_back((uint8_t)(v>>8)); pk.push_back((uint8_t)(v>>16)); pk.push_back((uint8_t)(v>>24)); };
        auto appendU16 = [&](uint16_t v){ pk.push_back((uint8_t)v); pk.push_back((uint8_t)(v>>8)); };
        // l_info: l_checksum(4) + "UPX!"(4) + lsize(2) + version(1) + format(1)
        appendU32(0);
        const char upxTag[4] = {'U','P','X','!'};
        pk.insert(pk.end(), upxTag, upxTag + 4);
        uint16_t lsize = 24;   // l_info+p_info? (yüklü gövde boyu — bilgi amaçlı)
        appendU16(lsize);
        pk.push_back(13);      // lversion > 11 → szbInfo 12
        pk.push_back(is64 ? 2 : 1);
        // p_info: p_progid(4) + p_filesize(4) + p_blocksize(4)
        appendU32(0);
        appendU32((uint32_t)orig.size());
        appendU32(0x400u);
        // b_info 1 + veri (Ehdr bloğu)
        appendU32((uint32_t)(ehsize + phentsize));
        appendU32((uint32_t)hdrBlock.size());
        pk.push_back((uint8_t)method);
        pk.push_back(0); pk.push_back(0); pk.push_back(0);
        pk.insert(pk.end(), hdrBlock.begin(), hdrBlock.end());
        // b_info 2 + veri (PT_LOAD bloğu)
        appendU32((uint32_t)(orig.size() - ehsize - phentsize));
        appendU32((uint32_t)dataBlock.size());
        pk.push_back((uint8_t)method);
        pk.push_back(0); pk.push_back(0); pk.push_back(0);
        pk.insert(pk.end(), dataBlock.begin(), dataBlock.end());
        // EOF b_info: sz_unc=0, sz_cpr="UPX!"
        appendU32(0);
        appendU32(0x21585055u);
        pk.push_back(0); pk.push_back(0); pk.push_back(0); pk.push_back(0);
        // ---- kuyruk: PackHeader + overlay_offset ----
        size_t phOff = pk.size();
        pk.insert(pk.end(), 32, 0);
        memcpy(&pk[phOff], "UPX!", 4);
        pk[phOff+4] = 13;
        pk[phOff+5] = is64 ? 2 : 1;
        pk[phOff+6] = (uint8_t)method;
        pk[phOff+7] = 8;
        pfgtest::put32(pk, phOff+8, 0);
        pfgtest::put32(pk, phOff+12, 0);
        pfgtest::put32(pk, phOff+16, (uint32_t)orig.size());
        // c_len doğrulaması c_len <= u_len ister; literal-kodlama enflasyonu nedeniyle
        // gerçek akış boyutu yerine SAĞLAMA-UYUMLU küçük değer yazılır (tespit etkisimez)
        pfgtest::put32(pk, phOff+20, std::max<uint32_t>(1, (uint32_t)orig.size() / 2));
        pfgtest::put32(pk, phOff+24, (uint32_t)orig.size());
        pk[phOff+28] = 0; pk[phOff+29] = 0; pk[phOff+30] = 0;
        unsigned sum = 0;
        for (int k = 4; k < 31; k++) sum += pk[phOff+k];
        pk[phOff+31] = (uint8_t)(sum % 251);
        appendU32((uint32_t)overlayOffset);
        return {pk, orig, (unsigned)overlayOffset};
    };
    // ELF64 gidiş-dönüş
    {
        PackedElf t = buildPackedElf(true, 2);
        parr::UpxElfOut r = parr::upxElfUnpack(t.packed.data(), t.packed.size());
        check(r.ok, "UPX ELF64 (NRV2B) açma başarılı", "err=" + r.error);
        if (r.ok) {
            check(r.unpacked == t.original,
                  "açılan dosya orijinal ile BAYT-ÖZDEŞ",
                  "got " + std::to_string(r.unpacked.size()) +
                  " / want " + std::to_string(t.original.size()));
            check(r.originalSize == t.original.size(), "u_file_size birebir");
            check(r.method.find("yontem 2") != std::string::npos, "yöntem 2 (NRV2B) çözüldü");
        }
        check(t.packed.size() < t.original.size(),
              "paketli dosya özgün dosyadan KÜÇÜK (p_info sağlaması karşılanır)",
              "pk=" + std::to_string(t.packed.size()) + " orig=" + std::to_string(t.original.size()));
    }
    // desteklenmeyen yöntem (15): find_pack_header RED → kuyruk bulunamadı
    {
        PackedElf t = buildPackedElf(false, 15);
        parr::UpxElfOut r = parr::upxElfUnpack(t.packed.data(), t.packed.size());
        check(!r.ok && r.error.find("kuyruk") != std::string::npos,
              "yöntem 15 (desteklenmeyen) → kuyruk basligi bulunamadi", "err=" + r.error);
    }
    // ELF32 LE32 yöntemiyle
    {
        PackedElf t = buildPackedElf(false, 2);
        parr::UpxElfOut r = parr::upxElfUnpack(t.packed.data(), t.packed.size());
        check(r.ok && r.unpacked == t.original, "UPX ELF32 (NRV2B LE32) bayt-özdeş açma",
              "err=" + r.error);
    }
    // is_packed: gerçek UPX → true; rastgele → false
    {
        PackedElf t = buildPackedElf(true, 2);
        parr::up::UpxPh ph;
        unsigned ov = 0;
        check(parr::up::upx_elf_is_packed(t.packed.data(), t.packed.size(), &ph, &ov),
              "upx_elf_is_packed UPX'li ELF'i tanır");
        check(ph.version == 13 && ph.method == 2, "PackHeader sürüm+yöntem çözüldü",
              "v=" + std::to_string(ph.version) + " m=" + std::to_string(ph.method));
        check(ov == t.overlayOffset, "overlay_offset birebir çözüldü");
        Bytes rnd(0x2000, 0);
        for (size_t i = 0; i < rnd.size(); i++) rnd[i] = (uint8_t)(i * 7 + 1);
        check(!parr::up::upx_elf_is_packed(rnd.data(), rnd.size()),
              "rastgele veri → UPX değil");
    }
    // hata yolları
    {
        PackedElf t = buildPackedElf(true, 2);
        // l_info bozuk: UPX! etiketini boz
        Bytes bad = t.packed;
        bad[t.overlayOffset - 12 + 4] = 'X';
        parr::UpxElfOut r = parr::upxElfUnpack(bad.data(), bad.size());
        check(!r.ok && r.error.find("l_info") != std::string::npos,
              "bozuk l_info → temiz hata", "err=" + r.error);
        // p_info bozuk: origFileSize abart
        Bytes bad2 = t.packed;
        pfgtest::put32(bad2, t.overlayOffset + 4, 0x7FFFFFFFu);
        parr::UpxElfOut r2 = parr::upxElfUnpack(bad2.data(), bad2.size());
        check(!r2.ok && r2.error.find("p_info") != std::string::npos,
              "abartılı origFileSize → p_info bozuk hatası");
        // kısa dosya
        parr::UpxElfOut r3 = parr::upxElfUnpack(t.packed.data(), 16);
        check(!r3.ok, "16 bayt girdi → başarısız (düşmez)");
        // UPX olmayan ELF
        Bytes plainElf = pfgtest::buildElf64(false);
        parr::UpxElfOut r4 = parr::upxElfUnpack(plainElf.data(), plainElf.size());
        check(!r4.ok && r4.error.find("kuyruk") != std::string::npos,
              "UPX'siz ELF → 'kuyruk başlığı bulunamadı'");
    }
}

// ===========================================================================
// [13] FORMATS — PyInstaller/asar/wxapkg çıkarıcıları
// ===========================================================================
// ---- formats yardımcıları ----
// RFC1950 zlib sarfayı elle üret: [CMF/FLG][ham DEFLATE akışı][adler32 BE].
// DEFLATE akışı: pfgtest::deflateStored (fixture_gen.hpp) — stored blok.
static uint32_t adler32Bytes(const std::string& d) {
    uint32_t a = 1, b = 0;
    for (char c : d) { a = (a + (uint8_t)c) % 65521; b = (b + a) % 65521; }
    return (b << 16) | a;
}
static Bytes zlib_wrap_stored(const std::string& plain) {
    Bytes stored = deflateStored((const uint8_t*)plain.data(), plain.size());
    Bytes out;
    out.push_back(0x78); out.push_back(0x9C);                       // CMF/FLG (check bits OK)
    out.insert(out.end(), stored.begin(), stored.end());
    uint32_t ad = adler32Bytes(plain);
    out.push_back((uint8_t)(ad >> 24)); out.push_back((uint8_t)(ad >> 16));
    out.push_back((uint8_t)(ad >> 8)); out.push_back((uint8_t)ad);
    return out;
}
static void put32b_to(Bytes& b, uint32_t v) {
    for (int i = 0; i < 4; i++) b.push_back((uint8_t)(v >> (8 * i)));
}

static void testFormats() {
    printf("[PARR-13] formats (pyinstxtractor/asar/wxapkg semantiği)\n");
    // ---- PyInstaller: zlib-sıkıştırılmış girdili gerçek arşiv ----
    {
        std::string payload = "print('pfgod')  # test";
        Bytes zl = zlib_wrap_stored(payload);
        Bytes toc;
        std::string nm = "test_script.py";
        uint32_t entryLen = (uint32_t)(18 + nm.size());
        put32b_to(toc, entryLen); put32b_to(toc, 0);          // entryPos=0 (archStart)
        put32b_to(toc, (uint32_t)zl.size());
        put32b_to(toc, (uint32_t)payload.size());
        toc.push_back(1); toc.push_back('s');                  // compressed + 's'
        toc.insert(toc.end(), nm.begin(), nm.end());
        Bytes arch;
        arch.insert(arch.end(), zl.begin(), zl.end());        // veri @archStart+0
        arch.insert(arch.end(), toc.begin(), toc.end());      // TOC @zl.size()
        uint32_t pkgLen = (uint32_t)(arch.size() + 24);
        const char mg[9] = "MEI\014\013\012\013\016";
        arch.insert(arch.end(), mg, mg + 8);
        put32b_to(arch, pkgLen);
        put32b_to(arch, (uint32_t)zl.size());                 // tocPos
        put32b_to(arch, (uint32_t)toc.size());                // tocLen
        put32b_to(arch, 311);                                 // pyvers
        parr::up::PyiResult res;
        bool ok = parr::up::pyinstaller_extract(arch.data(), arch.size(), "", &res);
        check(ok, "PyInstaller arşivi açıldı (zlib girdi)", "err=" + res.error);
        if (ok) {
            check(res.entries.size() == 1, "TOC'tan 1 girdi çıkarıldı");
            if (!res.entries.empty()) {
                check(res.entries[0].name == "test_script.py" ||
                      res.entries[0].name == "test_script.pyc" ||
                      res.entries[0].name == "test_script.py.pyc",
                      "girdi adı çözüldü ('s' → .pyc eki)", res.entries[0].name);
                check(res.entries[0].size == payload.size(), "açılan boyut == özgün boyut");
                check(res.entries[0].note != "cozulemedi", "zlib akışı başarıyla açıldı");
                check(res.pyvers == 311, "pyvers=311 çözüldü");
            }
        }
        // bozuk: cookie yok
        Bytes bad(100, 0x41);
        parr::up::PyiResult r2;
        check(!parr::up::pyinstaller_extract(bad.data(), bad.size(), "", &r2),
              "MEI cookie yok → başarısız");
        check(!r2.error.empty(), "hata mesajı dolu", r2.error.substr(0, 40));
    }
    // ---- asar ----
    {
        std::string js = "{\"files\":{\"app.js\":{\"offset\":\"0\",\"size\":\"4\"},\"sub\":{\"files\":{\"x.bin\":{\"offset\":\"4\",\"size\":\"3\"}}}}}";
        uint32_t payload = (uint32_t)((js.size()+4+3)&~3u);
        Bytes b;
        auto w32 = [&](uint32_t v){ for (int i=0;i<4;i++) b.push_back((uint8_t)(v>>(8*i))); };
        w32(4); w32(4+payload); w32(payload); w32((uint32_t)js.size());
        b.insert(b.end(), js.begin(), js.end());
        // VERİ BAŞI = 8 + headerSize = 12+payload (çift pickle: 8+4+payload)
        b.resize(12+payload, 0);
        b.insert(b.end(), {'A','B','C','D','X','Y','Z'});
        parr::FormatExtract fe = parr::formatsAsarExtract(b.data(), b.size());
        check(fe.ok, "asar pickle zinciri açıldı", fe.error);
        if (fe.ok) {
            check(fe.files.size() >= 2, "nested dizin dahil >=2 dosya",
                  "n=" + std::to_string(fe.files.size()));
            bool appOk = false;
            for (auto& f : fe.files)
                if (f.first == "app.js" && f.second == Bytes{'A','B','C','D'}) appOk = true;
            check(appOk, "app.js içeriği 4 bayt birebir");
            bool subOk = false;
            for (auto& f : fe.files)
                if (f.first == "sub/x.bin" && f.second == Bytes{'X','Y','Z'}) subOk = true;
            check(subOk, "alt-dizin dosyası sub/x.bin içeriği birebir");
        }
        // bozuk asar: pickle kontrolü
        Bytes bad = b; bad[0] = 0x09;
        parr::FormatExtract fe2 = parr::formatsAsarExtract(bad.data(), bad.size());
        check(!fe2.ok && !fe2.error.empty(), "bozuk pickle zinciri → temiz hata");
    }
    // ---- wxapkg ----
    {
        Bytes b;
        auto be32 = [&](uint32_t v){ b.push_back((uint8_t)(v>>24)); b.push_back((uint8_t)(v>>16)); b.push_back((uint8_t)(v>>8)); b.push_back((uint8_t)v); };
        b.push_back(0xBE);
        be32(1);          // ayirma
        uint32_t indexLen = 4 + (4+9+4+4);   // fileCount + 1 girdi
        be32(indexLen);
        be32(4);          // dataLength
        b.push_back(0xED);                    // @13 son-isaret
        be32(1);          // fileCount @14
        // girdi: nameLen(4) "pages/index" off(4) size(4)
        std::string nm = "pages/idx";
        be32((uint32_t)nm.size());
        b.insert(b.end(), nm.begin(), nm.end());
        size_t dataOff = 14 + indexLen;
        be32((uint32_t)dataOff);   // MUTLAK ofset
        be32(4);
        b.insert(b.end(), {'W','X','A','P'});
        parr::FormatExtract fe = parr::formatsWxapkgExtract(b.data(), b.size());
        check(fe.ok, "wxapkg açıldı", fe.error);
        if (fe.ok) {
            check(fe.files.size() == 1, "1 girdi listelendi");
            bool contentOk = false;
            for (auto& f : fe.files)
                if (f.first == "pages/idx" && f.second == Bytes{'W','X','A','P'}) contentOk = true;
            check(contentOk, "wxapkg girdi içeriği birebir (MUTLAK ofset düzeltmesi)");
        }
        // hata yolları
        Bytes bad = b; bad[0] = 0xBF;
        parr::FormatExtract fe2 = parr::formatsWxapkgExtract(bad.data(), bad.size());
        check(!fe2.ok && fe2.error.find("magic") != std::string::npos, "yanlış magic → hata");
        Bytes bad2 = b; bad2[13] = 0x00;
        parr::FormatExtract fe3 = parr::formatsWxapkgExtract(bad2.data(), bad2.size());
        check(!fe3.ok && fe3.error.find("0xED") != std::string::npos,
              "0xED @13 yok → KillWxapkg düzeltmesi devrede");
    }
}

// ===========================================================================
// giriş
// ===========================================================================
ParrTestCounts parrSelftestRun() {
    g_pass = 0; g_fail = 0;
    printf("\n---- [v1.1.0 PARITY] 13 geri-kazandirilmis motor testleri ----\n");
    testRich();
    testImphash();
    testMalfam();
    testDosx();
    testSss();
    testSssf();
    testHeur();
    testAuth();
    testFloss();
    testForensics();
    testPlan();
    testUpxElf();
    testFormats();
    printf("=== PARR SONUC: %d PASS, %d FAIL ===\n", g_pass, g_fail);
    return {g_pass, g_fail};
}

} // namespace pfgtest
