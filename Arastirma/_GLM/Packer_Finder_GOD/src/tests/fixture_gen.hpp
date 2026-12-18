// ============================================================================
// PackerFinderGOD — tests/fixture_gen.hpp
// Sentetik ikili fixture üreticisi — selftest'in kanıt makineleri.
// Tümü BELLEK İÇİNDE üretilir; disk kalıbı gerekmez. Amaç:
//  - doğrulanabilir pozitif/negatif vakalar (gerçek packer corpus'u değil,
//    YAPISAL doğrulama; gerçek örnek kalibrasyonu ROADMAP'te)
//  - raporlarda ASAN ile doğrulanan bozuk-girdi senaryolarının regresyonu
// ============================================================================
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>

namespace pfgtest {

using Bytes = std::vector<uint8_t>;

inline void put16(Bytes& b, size_t o, uint16_t v) { b[o] = (uint8_t)v; b[o+1] = (uint8_t)(v >> 8); }
inline void put32(Bytes& b, size_t o, uint32_t v) {
    b[o] = (uint8_t)v; b[o+1] = (uint8_t)(v >> 8);
    b[o+2] = (uint8_t)(v >> 16); b[o+3] = (uint8_t)(v >> 24);
}
inline void put64(Bytes& b, size_t o, uint64_t v) {
    put32(b, o, (uint32_t)v); put32(b, o + 4, (uint32_t)(v >> 32));
}
inline void app16(Bytes& b, uint16_t v) { size_t o = b.size(); b.resize(o + 2); put16(b, o, v); }
inline void app32(Bytes& b, uint32_t v) { size_t o = b.size(); b.resize(o + 4); put32(b, o, v); }

// CRC32 (ZIP yerel başlık için)
inline const uint32_t* crcTab() {
    static uint32_t t[256]; static bool init = false;
    if (!init) {
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            t[i] = c;
        }
        init = true;
    }
    return t;
}
inline uint32_t crc32Calc(const uint8_t* d, size_t n) {
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) c = crcTab()[(c ^ d[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

// ---------------------------------------------------------------------------
// minimal PE32/PE32+ üreticisi
// ---------------------------------------------------------------------------
struct PeBuildOpts {
    bool is64 = false;
    bool isDll = false;
    std::string vmpSection;      // ör. ".vmp0" (boş = yok)
    uint32_t vmpRawSize = 512;    // chip testi için birebir profil boyutu
    uint32_t vmpVirtSize = 410;
    uint32_t vmpChars   = 0x60000020;
    bool addVmpText = false;      // ek bir .vmp0 daha (double-protect)
    bool withImports = true;     // 3 fonksiyonlu tek DLL importu
    bool withExports = false;
    bool withTls = false;        // TLS dizini + 2 callback (VA yazımı!)
    bool relocate = false;       // .reloc bölümü ekle
    std::vector<uint8_t> extraTail;  // overlay
};

inline Bytes buildPe(const PeBuildOpts& o) {
    size_t nExtra = (!o.vmpSection.empty() ? 1 : 0) + (o.addVmpText ? 1 : 0) +
                    (o.withTls ? 1 : 0) + (o.relocate ? 1 : 0) + (o.withExports ? 1 : 0);
    const size_t NSEC = 1 + nExtra + (o.withImports ? 1 : 0);
    const size_t optSize = o.is64 ? 240 : 224;
    const size_t secTable = 0x100 + 24 + optSize;
    const size_t headers = 0x400;

    Bytes b(headers, 0);
    b[0] = 'M'; b[1] = 'Z';
    put32(b, 0x3C, 0x100);   // PE işareti 0x100'de; 0x40..0x60 SIFIR kalır
    // (crypt-pe KPA varsayımı: DOS-stub 40..40+klen bölgesi düz metin sıfır;
    //  dosya buraya hiçbir şey yazmaz, stub izi 0x60'tan başlar)
    b[0x60] = 0x0E; b[0x61] = 0x1F; b[0x62] = 0xBA; b[0x63] = 0x0E;
    b[0x64] = 0xB4; b[0x65] = 0x09; b[0x66] = 0xCD; b[0x67] = 0x21;
    memcpy(&b[0x70], "This program cannot be run in DOS mode.\r\r\n$", 44);

    size_t pe = 0x100;
    b[pe + 0] = 'P'; b[pe + 1] = 'E'; b[pe + 2] = 0; b[pe + 3] = 0;
    put16(b, pe + 4, o.is64 ? 0x8664 : 0x14C);
    put16(b, pe + 6, (uint16_t)NSEC);
    put16(b, pe + 20, (uint16_t)optSize);
    put16(b, pe + 22, o.isDll ? 0x2002 : 0x0002);

    size_t opt = pe + 24;
    put16(b, opt + 0, o.is64 ? 0x20B : 0x10B);
    put32(b, opt + 16, 0x1000);               // AddressOfEntryPoint (RVA)
    put32(b, opt + 20, 0x1000);              // BaseOfCode
    if (o.is64) put64(b, opt + 24, 0x140000000ull);
    else        put32(b, opt + 28, 0x400000);
    put32(b, opt + 32, 0x1000);              // SectionAlignment
    put32(b, opt + 36, 0x200);               // FileAlignment
    put32(b, opt + 56, 0x6000);              // SizeOfImage
    put32(b, opt + 60, (uint32_t)headers);   // SizeOfHeaders
    put16(b, opt + 68, o.isDll ? 3 : 2);     // Subsystem
    put16(b, opt + 70, o.isDll ? 0x8140 : 0x8100);
    size_t ddCountOff = o.is64 ? opt + 108 : opt + 92;
    size_t dd = o.is64 ? opt + 112 : opt + 96;
    put32(b, ddCountOff, 16);

    struct Sec { std::string name; uint32_t vsz, va, rsz, ro, ch; };
    std::vector<Sec> secs;
    uint32_t nextVa = 0x1000, nextRo = (uint32_t)headers;
    auto addSec = [&](const std::string& nm, uint32_t vsz, uint32_t rsz, uint32_t ch) {
        secs.push_back({nm, vsz, nextVa, rsz, nextRo, ch});
        nextVa += 0x1000; nextRo += 0x200;
    };
    addSec(".text", 0x200, 0x200, 0x60000020);
    if (!o.vmpSection.empty()) addSec(o.vmpSection, o.vmpVirtSize, o.vmpRawSize, o.vmpChars);
    if (o.addVmpText)         addSec(o.vmpSection, o.vmpVirtSize, o.vmpRawSize, o.vmpChars);
    if (o.withImports)        addSec(".idata", 0x400, 0x400, 0xC0000040);
    if (o.withTls)            addSec(".tls", 0x200, 0x200, 0xC0000040);
    if (o.relocate)          addSec(".reloc", 0x200, 0x200, 0x42000040);
    if (o.withExports)       addSec(".edata", 0x200, 0x200, 0x40000040);

    // .text: MSVC benzeri prolog + ret
    size_t textRo = secs[0].ro;
    b.resize(std::max(b.size(), (size_t)textRo + 0x200), 0);
    static const uint8_t prolog[] = {0x55, 0x8B, 0xEC, 0x5D, 0xC3};
    memcpy(&b[textRo + 0x10], prolog, sizeof prolog);

    if (o.withImports) {
        Sec& isc = *std::find_if(secs.begin(), secs.end(),
                                 [](const Sec& s) { return s.name == ".idata"; });
        b.resize(std::max(b.size(), (size_t)isc.ro + 0x400), 0);
        size_t io = isc.ro;
        uint32_t oft = isc.va + 0x100, nm = isc.va + 0x1C0, ft = isc.va + 0x200;
        put32(b, io + 0, oft); put32(b, io + 12, nm); put32(b, io + 16, ft);
        put32(b, io + 20, 0); put32(b, io + 24, 0); put32(b, io + 28, 0);
        size_t to = io + 0x100;
        uint32_t hnr = isc.va + 0x280;
        // [E] PE32 4 bayt / PE32+ 8 bayt thunk + NULL sonlayıcı
        for (int i = 0; i < 3; i++) {
            if (o.is64) put64(b, to + 8ull * i, hnr + (uint32_t)(i * 32));
            else       put32(b, to + 4ull * i, hnr + (uint32_t)(i * 32));
        }
        if (o.is64) put64(b, to + 24, 0); else put32(b, to + 12, 0);
        memcpy(&b[io + 0x1C0], "KERNEL32.DLL", 13);
        const char* fns[3] = {"ExitProcess", "GetModuleHandleA", "VirtualAlloc"};
        for (int i = 0; i < 3; i++) {
            size_t ho = io + 0x280 + (size_t)i * 32;
            put16(b, ho, 0);
            memcpy(&b[ho + 2], fns[i], strlen(fns[i]) + 1);
        }
        put32(b, dd + 1 * 8, isc.va);
        put32(b, dd + 1 * 8 + 4, 0x100);
    }

    if (o.withTls) {
        Sec& tsc = *std::find_if(secs.begin(), secs.end(),
                                 [](const Sec& s) { return s.name == ".tls"; });
        uint64_t imageBase = o.is64 ? 0x140000000ull : 0x400000ull;
        size_t toff = tsc.ro;
        b.resize(std::max(b.size(), (size_t)toff + 0x200), 0);
        uint32_t cbRva = tsc.va + 0x40;
        uint64_t startVa = imageBase + tsc.va + 0x80;
        uint64_t endVa   = imageBase + tsc.va + 0xC0;
        uint64_t idxVa   = imageBase + tsc.va + 0x100;
        uint64_t cbVa    = imageBase + cbRva;      // [F] AddressOfCallBacks VA olarak
        if (o.is64) {
            put64(b, toff + 0, startVa); put64(b, toff + 8, endVa);
            put64(b, toff + 16, idxVa); put64(b, toff + 24, cbVa);
        } else {
            put32(b, toff + 0, (uint32_t)startVa); put32(b, toff + 4, (uint32_t)endVa);
            put32(b, toff + 8, (uint32_t)idxVa);  put32(b, toff + 12, (uint32_t)cbVa);
        }
        size_t cbo = toff + 0x40;
        for (int i = 0; i < 2; i++) {
            uint64_t target = imageBase + 0x1000 + 0x10 + (uint32_t)(i * 8);
            if (o.is64) put64(b, cbo + 8ull * i, target);
            else       put32(b, cbo + 4ull * i, (uint32_t)target);
        }
        if (o.is64) put64(b, cbo + 16, 0); else put32(b, cbo + 8, 0);
        put32(b, dd + 9 * 8, tsc.va);
        put32(b, dd + 9 * 8 + 4, o.is64 ? 40 : 24);
    }

    if (o.withExports) {
        Sec& esc = *std::find_if(secs.begin(), secs.end(),
                                 [](const Sec& s) { return s.name == ".edata"; });
        size_t eo = esc.ro;
        b.resize(std::max(b.size(), (size_t)eo + 0x200), 0);
        put32(b, eo + 12, esc.va + 0x80);
        put32(b, eo + 24, 1);
        put32(b, eo + 28, esc.va + 0xA0);
        put32(b, eo + 32, esc.va + 0xC0);
        put32(b, eo + 36, esc.va + 0xE0);
        memcpy(&b[eo + 0x80], "TestDll", 8);
        put32(b, eo + 0xA0, esc.va + 0x1010);
        put32(b, eo + 0xC0, esc.va + 0x80);
        put16(b, eo + 0xE0, 0);
        put32(b, dd + 0 * 8, esc.va);
        put32(b, dd + 0 * 8 + 4, 0x40);
    }

    size_t st = secTable;
    b.resize(std::max(b.size(), st + secs.size() * 40), 0);
    for (size_t i = 0; i < secs.size(); i++) {
        size_t so = st + i * 40;
        char nm[8] = {0};
        memcpy(nm, secs[i].name.c_str(), std::min<size_t>(8, secs[i].name.size()));
        memcpy(&b[so], nm, 8);
        put32(b, so + 8, secs[i].vsz);
        put32(b, so + 12, secs[i].va);
        put32(b, so + 16, secs[i].rsz);
        put32(b, so + 20, secs[i].ro);
        put32(b, so + 36, secs[i].ch);
    }
    if (!o.extraTail.empty())
        b.insert(b.end(), o.extraTail.begin(), o.extraTail.end());
    return b;
}

// ---------------------------------------------------------------------------
// minimal ELF64 üreticisi
// ---------------------------------------------------------------------------
inline Bytes buildElf64(bool gnuStackExec) {
    Bytes b(0x400, 0);
    memcpy(&b[0], "\x7f" "ELF", 4);
    b[4] = 2; b[5] = 1; b[6] = 1; b[7] = 0;   // [v1.1.1] EI_VERSION=1 (ABI)
    put16(b, 16, 2);        // ET_EXEC
    put16(b, 18, 62);       // x86-64
    put32(b, 20, 1);
    put64(b, 24, 0x400000);
    put64(b, 32, 64);       // phoff
    put16(b, 52, 64);       // [v1.1.1] e_ehsize=64 (ELF64 ABI sabidi)
    put16(b, 54, 56);       // phentsize
    put16(b, 56, 3);        // phnum
    put32(b, 64, 1); put32(b, 64 + 4, 5); put64(b, 64 + 8, 0);
    put64(b, 64 + 16, 0x400000); put64(b, 64 + 24, 0x400);
    size_t gs = 64 + 56;                  // PT_GNU_STACK (ELF64: flags @+4)
    put32(b, gs, 0x6474E551u);
    put32(b, gs + 4, gnuStackExec ? 7 : 6);
    size_t gr = gs + 56;                  // PT_GNU_RELRO
    put32(b, gr, 0x6474E552u); put32(b, gr + 4, 4);
    return b;
}

// [DZ-ELF] Bölüm başlıklı ELF64: shoff/shnum/shstrndx parametrik.
// Yapı: ehdr(64) | phdr yok | shdr çizelgesi (shnum × shentsize) | shstrtab
// Bölüm isim tablosu: "\0.text\0.shstrtab\0"
inline Bytes buildElf64Sects(uint16_t shentsize, uint16_t shnum, uint16_t shstrndx) {
    Bytes b(64, 0);
    memcpy(&b[0], "\x7f" "ELF", 4);
    b[4] = 2; b[5] = 1; b[6] = 1; b[7] = 0;
    put16(b, 16, 2);        // ET_EXEC
    put16(b, 18, 62);       // x86-64
    put32(b, 20, 1);
    put64(b, 24, 0x400000);          // entry
    put64(b, 40, 64);                // e_shoff → hemen başlığın ardında
    put16(b, 52, 64);                // e_ehsize
    put16(b, 54, 0);                 // phentsize (phdr yok)
    put16(b, 56, 0);                 // phnum
    put16(b, 58, shentsize);         // e_shentsize (PARAMETRİK — bozuk testi için)
    put16(b, 60, shnum);             // e_shnum
    put16(b, 62, shstrndx);          // e_shstrndx (PARAMETRİK — ofset 62, 16-bit!)
    // shstrtab içerik konumu: shdr çizelgesinden sonra
    const std::string strtab = std::string("\0.text\0.shstrtab\0", 17);
    size_t shoff = 64;
    size_t strtabOff = shoff + (size_t)shentsize * shnum;
    b.insert(b.end(), (size_t)shentsize * shnum, 0);
    // Elf64_Shdr: name(4) type(4) flags(8) addr(8) offset(8) size(8) link(4)
    //             info(4) addralign(8) entsize(8) = 64 bayt
    auto shdr = [&](size_t i) {
        size_t o = shoff + (size_t)shentsize * i;
        // [DZ-ASAN] alan yazımı yalnız GİRDİYE SIĞIYAN uzunluklar için: shentsize
        // küçültülmüş (bozuk-çizelge varyantları) testlerinde taşan alan yazılmaz.
        auto w32 = [&](size_t f, uint32_t v) { if (o + f + 4 <= b.size()) put32(b, o + f, v); };
        auto w64 = [&](size_t f, uint64_t v) { if (o + f + 8 <= b.size()) put64(b, o + f, v); };
        if (i == 1) { w32(0, 1); w32(4, 1); w64(24, 64); w64(32, 0x100); }
        if (i == 2) { w32(0, 7); w32(4, 3); w64(24, strtabOff); w64(32, strtab.size()); }
    };
    for (uint16_t i = 0; i < shnum && i < 3; i++) shdr(i);
    b.insert(b.end(), strtab.begin(), strtab.end());
    return b;
}

// ---------------------------------------------------------------------------
// minimal DEX üreticisi (map_list ile)
// ---------------------------------------------------------------------------
inline Bytes buildDex(size_t extra = 0) {
    Bytes b(0x70 + extra, 0);
    memcpy(&b[0], "dex\n", 4);
    memcpy(&b[4], "035", 3); b[7] = 0;
    put32(b, 0x24, 0x70);                      // header_size
    put32(b, 0x28, 0x12345678);                // endian_tag
    for (size_t o : {0x3C, 0x44, 0x4C, 0x54, 0x5C})
        put32(b, o, 0x70);
    put32(b, 0x34, 0x70);                      // map_off
    // map listesi (0x70'te): 2 kayıt
    Bytes m;
    app32(m, 2);
    // map_item: type(2) unused(2) size(4) offset(4)
    app16(m, 0x1000); m.push_back(0); m.push_back(0); app32(m, 1); app32(m, 0x70);
    app16(m, 0x0001); m.push_back(0); m.push_back(0); app32(m, 1); app32(m, 0x70);
    b.insert(b.end(), m.begin(), m.end());
    put32(b, 0x20, (uint32_t)b.size());        // file_size = gerçek boyut
    return b;
}

// ---------------------------------------------------------------------------
// ZIP (APK) üreticisi: STORED + DEFLATE-stored-blok girdileri
// ---------------------------------------------------------------------------
// DEFLATE "stored block" akışı: [sonblok(1)+tip(2)=001][LEN][NLEN][veri]
inline Bytes deflateStored(const uint8_t* d, size_t n) {
    Bytes o;
    o.push_back(0x01);   // BFINAL=1, BTYPE=00 → bayt hizası (ilk 3 bit LSB)
    o.push_back((uint8_t)(n & 0xFF));
    o.push_back((uint8_t)(n >> 8));
    o.push_back((uint8_t)(~n & 0xFF));
    o.push_back((uint8_t)((~n >> 8) & 0xFF));
    o.insert(o.end(), d, d + n);
    return o;
}

struct ZipEntrySpec { std::string name; bool deflate; };
inline Bytes buildZip(const std::vector<std::pair<std::string, Bytes>>& files) {
    // yerel başlıklar + merkez dizin + EOCD (tümü STORED veya DEFLATE-stored)
    Bytes out;
    struct Cd { std::string name; uint32_t crc, csize, usize, off; uint16_t method; };
    std::vector<Cd> cds;
    for (const auto& [name, data] : files) {
        uint32_t off = (uint32_t)out.size();
        bool defl = (name == "classes.dex");          // DEX'i DEFLATE'la koy ([ZIP-DEX])
        Bytes payload = defl ? deflateStored(data.data(), data.size()) : data;
        uint32_t crc = crc32Calc(data.data(), data.size());
        auto w32 = [&](uint32_t v) { for (int i = 0; i < 4; i++) out.push_back((uint8_t)(v >> (8 * i))); };
        auto w16 = [&](uint16_t v) { for (int i = 0; i < 2; i++) out.push_back((uint8_t)(v >> (8 * i))); };
        w32(0x04034b50); w16(20); w16(0); w16(defl ? 8 : 0); w16(0); w16(0);
        w32(crc); w32((uint32_t)payload.size()); w32((uint32_t)data.size());
        w16((uint16_t)name.size()); w16(0);
        out.insert(out.end(), name.begin(), name.end());
        out.insert(out.end(), payload.begin(), payload.end());
        cds.push_back({name, crc, (uint32_t)payload.size(), (uint32_t)data.size(), off, (uint16_t)(defl ? 8 : 0)});
    }
    uint32_t cdOff = (uint32_t)out.size();
    for (const auto& c : cds) {
        auto w32 = [&](uint32_t v) { for (int i = 0; i < 4; i++) out.push_back((uint8_t)(v >> (8 * i))); };
        auto w16 = [&](uint16_t v) { for (int i = 0; i < 2; i++) out.push_back((uint8_t)(v >> (8 * i))); };
        w32(0x02014b50); w16(20); w16(20); w16(0); w16(c.method); w16(0); w16(0);
        w32(c.crc); w32(c.csize); w32(c.usize);
        w16((uint16_t)c.name.size()); w16(0); w16(0); w16(0); w16(0);
        w32(0); w32(c.off);
        out.insert(out.end(), c.name.begin(), c.name.end());
    }
    uint32_t cdSize = (uint32_t)out.size() - cdOff;
    auto w32 = [&](uint32_t v) { for (int i = 0; i < 4; i++) out.push_back((uint8_t)(v >> (8 * i))); };
    auto w16 = [&](uint16_t v) { for (int i = 0; i < 2; i++) out.push_back((uint8_t)(v >> (8 * i))); };
    w32(0x06054b50); w16(0); w16(0); w16((uint16_t)cds.size()); w16((uint16_t)cds.size());
    w32(cdSize); w32(cdOff); w16(0);
    return out;
}

} // namespace pfgtest
