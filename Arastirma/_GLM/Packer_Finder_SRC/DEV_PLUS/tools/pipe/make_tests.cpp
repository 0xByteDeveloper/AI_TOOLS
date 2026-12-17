// ============================================================================
// make_tests.cpp — tools/pipe — "thanos_pipe make-tests [--v2|--hardcore]"
// Python make_test_pes.py (v2) + make_hardcore_tests.py (v3) birebir C++ portu.
//
// GOD MOD doğrulaması: pe_clean.exe, Python random.seed(42)+randrange(256)
// dizisini MT19937 ile birebir üreterek bayt-özdeş çıkar (CPython init_by_array).
//
// v2 varlıkları (v1-bug regresyonları): pe_vmp / pe_upx / pe_clean /
//   pe_aspack_nibble / pe_vmp3 / pe_themida_case / pe_mpress_case
// v3 (HARDCORE) varlıkları: pe_imphash_upx (NFD d4fdcab1) / pe_upxstruct
//   (DosX UPX-yaşı) / pe_size_mismatch (5×) / pe_encrypted (XOR kriptoanalizi)
//   / go_pclntab.elf / rust_marker.elf / crypto_aes.bin / pe_dosx_themida
// ============================================================================
#include "pipe_util.hpp"
#include <cstring>

using namespace pu;

namespace make_tests {

// küçük yardımcılar — Python struct.pack_into karşılığı
static void p16(std::vector<uint8_t>& b, size_t off, uint16_t v) { memcpy(&b[off], &v, 2); }
static void p32(std::vector<uint8_t>& b, size_t off, uint32_t v) { memcpy(&b[off], &v, 4); }
static void p64(std::vector<uint8_t>& b, size_t off, uint64_t v) { memcpy(&b[off], &v, 8); }
static void p8(std::vector<uint8_t>& b, size_t off, uint8_t v) { b[off] = v; }
static void put(std::vector<uint8_t>& b, size_t off, const void* d, size_t n) {
    if (off + n > b.size()) b.resize(off + n, 0);
    memcpy(&b[off], d, n);
}

static const uint32_t CODE = 0x60000020, DATA = 0xC0000040;
static const uint32_t R = 0x40000040, W = 0x80000040, X = 0x20000060, RWX = 0xE0000060, RW = 0xC0000040;

// Python bytearray dilim-ataması: buf[a : a+oldLen] = data (uzunluk farkı → büzülme/genişleme)
// v2 make_pe'in rawsize=0'da dosyadan 13 bayt SİLEN talihsiz davranışını da birebir üretir.
static void pySplice(std::vector<uint8_t>& b, size_t a, size_t oldLen, const uint8_t* d, size_t newLen) {
    if (oldLen == newLen) { memcpy(&b[a], d, newLen); return; }
    b.erase(b.begin() + a, b.begin() + a + oldLen);
    b.insert(b.begin() + a, d, d + newLen);
}

// ===========================================================================
// v2 üretici — make_test_pes.py::make_pe
// ===========================================================================
struct V2Sec { std::string name; uint32_t vsize, rawsize, chars; };

static std::vector<uint8_t> makePeV2(const std::vector<V2Sec>& sections, uint32_t epRva,
                                     const std::vector<uint8_t>& epBytes) {
    const size_t peOff = 0x80;
    size_t numSec = sections.size();
    size_t optSize = 224;
    size_t secTab = peOff + 24 + optSize;
    size_t hdrEnd = secTab + numSec * 40;
    const size_t fileAlign = 0x200;

    size_t rawOff = hdrEnd;
    struct Ent { std::string name; uint32_t vsize, rawsize, chars; size_t roff; };
    std::vector<Ent> ents;
    for (const auto& s : sections) {
        rawOff = (rawOff + fileAlign - 1) & ~(fileAlign - 1);
        ents.push_back({s.name, s.vsize, s.rawsize, s.chars, rawOff});
        rawOff += std::max((size_t)s.rawsize, (size_t)0x10);
    }
    size_t totalSize = rawOff + 0x200;
    std::vector<uint8_t> buf(totalSize, 0);

    buf[0] = 'M'; buf[1] = 'Z';
    p32(buf, 0x3C, (uint32_t)peOff);
    const char* stub = "This program cannot be run in DOS mode.\r\r\n$";
    put(buf, 0x40, stub, strlen(stub));

    p32(buf, peOff, 0x4550);
    p16(buf, peOff + 4, 0x14C);
    p16(buf, peOff + 6, (uint16_t)numSec);
    p32(buf, peOff + 8, 0x67000000);
    p16(buf, peOff + 20, (uint16_t)optSize);
    p16(buf, peOff + 22, 0x0102);

    size_t opt = peOff + 24;
    p16(buf, opt, 0x10B);
    p8(buf, opt + 2, 2);          // linker major 2 (v2 gerçeği)
    p8(buf, opt + 3, 0);
    p32(buf, opt + 4, 0x200);
    p32(buf, opt + 16, epRva);
    p32(buf, opt + 20, 0x1000);
    p32(buf, opt + 28, 0x400000);
    p32(buf, opt + 32, 0x1000);
    p32(buf, opt + 36, 0x200);
    uint32_t sizeImg = 0x1000;
    for (const auto& e : ents) sizeImg += (e.vsize + 0xFFF) & ~0xFFFu;
    p32(buf, opt + 56, sizeImg);
    p32(buf, opt + 60, (uint32_t)hdrEnd);
    p16(buf, opt + 68, 3);
    p16(buf, opt + 70, 0x8160);
    p32(buf, opt + 92, 16);

    size_t st = secTab;
    uint32_t vaddr = 0x1000;
    for (const auto& e : ents) {
        std::string nb = e.name.substr(0, 8);
        put(buf, st, nb.data(), nb.size());
        if (nb.size() < 8) put(buf, st + nb.size(), std::string(8 - nb.size(), '\0').data(), 8 - nb.size());
        p32(buf, st + 8, e.vsize);
        p32(buf, st + 12, vaddr);
        p32(buf, st + 16, e.rawsize);
        p32(buf, st + 20, (uint32_t)e.roff);
        p32(buf, st + 36, e.chars);
        vaddr += (e.vsize + 0xFFF) & ~0xFFFu;
        st += 40;
    }
    if (!epBytes.empty() && !ents.empty()) {
        size_t roff = ents[0].roff;
        size_t n = std::min(epBytes.size(), (size_t)ents[0].rawsize);
        pySplice(buf, roff, epBytes.size(), epBytes.data(), n);   // buf[roff:roff+len(ep)] = ep[:rawsize]
    }
    return buf;
}

// ===========================================================================
// v3 (HARDCORE) üretici — make_hardcore_tests.py::make_pe
// ===========================================================================
struct V3Sec { std::string name; uint32_t vsize, rawsize, chars; std::vector<uint8_t> extra; };
struct ImpDll { std::string dll; std::vector<std::string> funcs; };

static std::vector<uint8_t> makePeV3(const std::vector<V3Sec>& sections, uint32_t epRva,
                                     const std::vector<uint8_t>& epBytes = {},
                                     const std::vector<ImpDll>* importsDll = nullptr,
                                     uint16_t machine = 0x14C, std::pair<uint8_t,uint8_t> linker = {9, 0},
                                     const std::vector<uint8_t>* overlay = nullptr) {
    const size_t peOff = 0x80;
    size_t numSec = sections.size();
    size_t optSize = 224;
    size_t secTab = peOff + 24 + optSize;
    size_t hdrEnd = secTab + numSec * 40;
    const size_t fileAlign = 0x200;

    size_t rawOff = hdrEnd;
    struct Ent { std::string name; uint32_t vsize, rawsize, chars; size_t roff; const std::vector<uint8_t>* extra; };
    std::vector<Ent> ents;
    for (const auto& s : sections) {
        rawOff = (rawOff + fileAlign - 1) & ~(fileAlign - 1);
        ents.push_back({s.name, s.vsize, s.rawsize, s.chars, rawOff, &s.extra});
        rawOff += std::max((size_t)s.rawsize, (size_t)0x10);
    }
    size_t overlayLen = overlay ? overlay->size() : 0;
    size_t totalSize = rawOff + 0x200 + overlayLen;
    std::vector<uint8_t> buf(totalSize, 0);

    buf[0] = 'M'; buf[1] = 'Z';
    p32(buf, 0x3C, (uint32_t)peOff);
    const char* stub = "This program cannot be run in DOS mode.\r\r\n$";
    put(buf, 0x40, stub, strlen(stub));

    p32(buf, peOff, 0x4550);
    p16(buf, peOff + 4, machine);
    p16(buf, peOff + 6, (uint16_t)numSec);
    p32(buf, peOff + 8, 0x67000000);
    p16(buf, peOff + 20, (uint16_t)optSize);
    p16(buf, peOff + 22, 0x0102);

    size_t opt = peOff + 24;
    p16(buf, opt, 0x10B);
    p8(buf, opt + 2, linker.first);
    p8(buf, opt + 3, linker.second);
    p32(buf, opt + 4, 0x200);
    p32(buf, opt + 16, epRva);
    p32(buf, opt + 20, 0x1000);
    p32(buf, opt + 28, 0x400000);
    p32(buf, opt + 32, 0x1000);
    p32(buf, opt + 36, 0x200);
    p32(buf, opt + 56, (uint32_t)(sections.size() * 0x1000 + 0x2000));
    p32(buf, opt + 92, 16);
    p32(buf, opt + 60, (uint32_t)hdrEnd);

    // imports: [(dll, [fonksiyonlar])] — son bölüme yerleşim
    if (importsDll && !importsDll->empty()) {
        size_t n = importsDll->size();
        size_t cur = 0;
        size_t descOff = cur; cur += 20 * (n + 1);
        std::vector<size_t> intOffs, nameOffs, dllOffs;
        for (const auto& d : *importsDll) { intOffs.push_back(cur); cur += 4 * (d.funcs.size() + 1); }
        for (const auto& d : *importsDll)
            for (const auto& fn : d.funcs) { nameOffs.push_back(cur); cur += 2 + fn.size() + 1; if (cur & 1) ++cur; }
        for (const auto& d : *importsDll) { dllOffs.push_back(cur); cur += d.dll.size() + 1; }
        size_t contentSz = (cur + 0x0F) & ~(size_t)0x0F;
        size_t idataFileOff = ents.back().roff;
        uint32_t secVaddr = (uint32_t)(ents.size() * 0x1000);
        auto rva = [&](size_t off) { return secVaddr + (uint32_t)off; };
        std::vector<uint8_t> c(contentSz, 0);
        for (size_t i = 0; i < n; ++i) {
            size_t dd = descOff + i * 20;
            p32(c, dd + 0, rva(intOffs[i]));
            p32(c, dd + 12, rva(dllOffs[i]));
            p32(c, dd + 16, rva(intOffs[i]));   // IAT = INT kopyası
            for (size_t k = 0; k < (*importsDll)[i].funcs.size(); ++k)
                p32(c, intOffs[i] + k * 4, rva(0));   // ilk geçiş — sonra gerçek RVA ile güncellenir
        }
        size_t idx = 0;
        for (size_t i = 0; i < n; ++i) {
            for (size_t k = 0; k < (*importsDll)[i].funcs.size(); ++k) {
                size_t no = nameOffs[idx]; ++idx;
                c[no] = 0; c[no + 1] = 0;
                memcpy(&c[no + 2], (*importsDll)[i].funcs[k].data(), (*importsDll)[i].funcs[k].size());
                p32(c, intOffs[i] + k * 4, rva(no));
            }
            size_t dd = dllOffs[i];
            memcpy(&c[dd], (*importsDll)[i].dll.data(), (*importsDll)[i].dll.size() + 1);
        }
        p32(buf, opt + 96 + 8, rva(descOff));
        p32(buf, opt + 96 + 12, (uint32_t)(20 * (n + 1)));
        size_t need = idataFileOff + contentSz;
        if (buf.size() < need) buf.resize(need, 0);
        memcpy(&buf[idataFileOff], c.data(), contentSz);
        size_t shLast = secTab + (ents.size() - 1) * 40;
        p32(buf, shLast + 16, (uint32_t)std::max(contentSz, (size_t)0x10));
    }

    for (size_t i = 0; i < ents.size(); ++i) {
        const auto& e = ents[i];
        size_t sh = secTab + i * 40;
        std::string nb = e.name.substr(0, 8);
        put(buf, sh, nb.data(), nb.size());
        if (nb.size() < 8) put(buf, sh + nb.size(), std::string(8 - nb.size(), '\0').data(), 8 - nb.size());
        p32(buf, sh + 8, e.vsize);
        p32(buf, sh + 12, (uint32_t)((i + 1) * 0x1000));
        p32(buf, sh + 16, e.rawsize);
        p32(buf, sh + 20, (uint32_t)e.roff);
        p32(buf, sh + 36, e.chars);
        if (e.extra && !e.extra->empty()) put(buf, e.roff, e.extra->data(), e.extra->size());
    }

    // EP baytları — EP'yi içeren bölüme
    for (size_t i = 0; i < ents.size(); ++i) {
        uint32_t lo = (uint32_t)((i + 1) * 0x1000), hi = (uint32_t)((i + 2) * 0x1000);
        if (lo <= epRva && epRva < hi) {
            size_t fo = ents[i].roff + (epRva - lo);
            put(buf, fo, epBytes.data(), epBytes.size());
        }
    }
    if (overlay && !overlay->empty())
        memcpy(&buf[totalSize - overlay->size()], overlay->data(), overlay->size());
    return buf;
}

// ELF üretici — make_hardcore_tests.py::make_elf
struct ElfSec { std::string name; std::vector<uint8_t> content; uint64_t flags; };

static std::vector<uint8_t> makeElf(const std::vector<ElfSec>& sections, uint64_t entry = 0x1000) {
    size_t shoff = 0x1000;
    std::vector<uint8_t> data(0x2000, 0);
    data[0] = 0x7F; data[1] = 'E'; data[2] = 'L'; data[3] = 'F';
    data[4] = 2; data[5] = 1;
    data[6] = 1; data[7] = 0;
    p16(data, 16, 64);
    p16(data, 54, 56);
    p16(data, 56, 1);
    p64(data, 40, shoff);
    p64(data, 24, entry);
    p16(data, 58, 64);
    p16(data, 60, (uint16_t)(sections.size() + 1));
    for (size_t i = 0; i < sections.size(); ++i) {
        size_t o = 0x1200 + i * 0x400;
        if (data.size() < o) data.resize(o, 0);
        data.insert(data.end(), sections[i].content.begin(), sections[i].content.end());
        p32(data, shoff + (i + 1) * 64 + 4, 1);
        p64(data, shoff + (i + 1) * 64 + 8, sections[i].flags);
        p64(data, shoff + (i + 1) * 64 + 24, o);
        p64(data, shoff + (i + 1) * 64 + 32, sections[i].content.size());
    }
    return data;
}

// ===========================================================================
static void writeOut(const std::string& dir, const std::string& name, const std::vector<uint8_t>& data) {
    std::string p = pathJoin(dir, name);
    if (!writeFileStr(p, std::string((const char*)data.data(), data.size())))
        fprintf(stderr, "yazilamadi: %s\n", p.c_str());
    else printf("  %s  (%zu bayt)\n", p.c_str(), data.size());
}

int run(const std::string& outDir, bool v2, bool hardcore) {
    makeDirs(outDir);

    if (v2) {
        printf("v2 test varliklari (v1-bug regresyonlari):\n");
        {   // 1) VMProtect — .vmp0/.vmp1
            std::vector<uint8_t> ep = {0x68,0x00,0x00,0x40,0x00,0xE8,0x00,0x00,0x00,0x00,0xC3};
            auto pe = makePeV2({{".vmp0", 0x2000, 0x200, CODE}, {".vmp1", 0x8000, 0x1000, CODE}, {".rdata", 0x400, 0x200, DATA}}, 0x1000, ep);
            writeOut(outDir, "pe_vmp.exe", pe);
        }
        {   // 2) UPX — UPX0/UPX1 + klasik stub EP
            std::vector<uint8_t> ep = {0x60,0xBE,0x00,0x00,0x40,0x00,0x8D,0xBE,0x00,0x00,0x00,0x00,0x57};
            auto pe = makePeV2({{"UPX0", 0x2000, 0x00, CODE}, {"UPX1", 0x4000, 0x1200, CODE}, {".rsrc", 0x400, 0x200, DATA}}, 0x2000, ep);
            writeOut(outDir, "pe_upx.exe", pe);
        }
        {   // 3) temiz — MT19937 (Python random.seed(42) birebir)
            PyRandom rng;
            rng.seed(42);
            std::vector<uint8_t> code = {0x55, 0x8B, 0xEC, 0x6A, 0x00, 0xE8};
            for (int i = 0; i < 0x5f00; ++i) code.push_back((uint8_t)rng.randrange(256));
            code.resize(0x6000);
            auto pe = makePeV2({{".text", 0x6000, 0x6000, CODE}, {".data", 0x2000, 0x800, DATA},
                                {".rsrc", 0x400, 0x200, DATA}, {".reloc", 0x200, 0x200, 0x42000040}},
                               0x1000, std::vector<uint8_t>(code.begin(), code.begin() + 0x100));
            writeOut(outDir, "pe_clean.exe", pe);
        }
        {   // 4) Aspack v2.12 yarım-bayt joker
            std::vector<uint8_t> ep = {0x60, 0x03, 0x30, 0x00, 0x00, 0x00, 0xE8};
            ep.resize(7 + 40, 0);
            auto pe = makePeV2({{".aspack", 0x3000, 0x600, CODE}, {".adata", 0x800, 0x200, DATA}}, 0x1000, ep);
            writeOut(outDir, "pe_aspack_nibble.exe", pe);
        }
        {   // 5) VMP 3.x — tuhaf kısa bölümler
            std::vector<uint8_t> ep = {0x60, 0xE8, 0x00, 0x00, 0x00, 0x00};
            auto pe = makePeV2({{".xkq", 0x20000, 0x20000, CODE}, {".bza", 0x800, 0x400, CODE}, {".pl", 0x200, 0x200, DATA}}, 0x1000, ep);
            writeOut(outDir, "pe_vmp3.exe", pe);
        }
        {   // 6) themida KÜÇÜK HARF
            std::vector<uint8_t> ep = {0x60, 0xE8};
            auto pe = makePeV2({{"themida", 0x4000, 0x1000, CODE}, {".data", 0x1000, 0x400, DATA}}, 0x1000, ep);
            writeOut(outDir, "pe_themida_case.exe", pe);
        }
        {   // 7) MPRESS küçük harf + native magic
            std::vector<uint8_t> ep = {0x60, 0x57};
            auto pe = makePeV2({{".mpress1", 0x3000, 0x800, CODE}, {".mpress2", 0x1000, 0x400, DATA}}, 0x1000, ep);
            const char* magic = "Win\x00\x00 .";
            memcpy(&pe[0x50], magic, 7);
            writeOut(outDir, "pe_mpress_case.exe", pe);
        }
    }

    if (hardcore) {
        printf("HARDCORE test varliklari:\n");
        {   // 1) import konum-hash: kernel32!LoadLibraryA,GetProcAddress → d4fdcab1
            std::vector<ImpDll> imps = {{"KERNEL32.dll", {"LoadLibraryA", "GetProcAddress"}}};
            auto pe = makePeV3({{".text", 0x1000, 0x200, X}, {".rdata", 0x1000, 0x400, R}},
                               0x1000, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, &imps);
            writeOut(outDir, "pe_imphash_upx.exe", pe);
        }
        {   // 2) UPX-yaşı yapısı
            std::vector<ImpDll> imps = {{"KERNEL32.dll", {"GetProcAddress", "VirtualProtect", "ExitProcess"}}};
            auto pe = makePeV3({{"UPX0", 0x1000, 0x0, RWX}, {"UPX1", 0x2000, 0x600, RWX}, {".rsrc", 0x400, 0x200, R}},
                               0x2000, {0x60, 0xBE, 0x10, 0x30, 0x40, 0x00, 0x8D, 0xBE}, &imps);
            writeOut(outDir, "pe_upxstruct.exe", pe);
        }
        {   // 3) pe-anomaly 5× formülü
            auto pe = makePeV3({{".text", 0x1000, 0x200, X}, {".bigsec", 0x120000, 0x200, R}},
                               0x1000, {0x55, 0x8B, 0xEC});
            writeOut(outDir, "pe_size_mismatch.exe", pe);
        }
        {   // 4) XOR-şifreli gömülü PE
            auto inner = makePeV3({{".text", 0x1000, 0x200, X}}, 0x1000, {0x55, 0x8B, 0xEC, 0xC3});
            const uint8_t key[] = {0x37, 0xA5, 0x12, 0x99, 0x4C};
            std::vector<uint8_t> enc(inner.size());
            for (size_t i = 0; i < inner.size(); ++i) enc[i] = inner[i] ^ key[i % 5];
            auto pe = makePeV3({{".text", 0x1000, 0x200, X}, {".data", 0x1000, 0x200, RW}},
                               0x1000, {0x55, 0x8B, 0xEC}, nullptr, 0x14C, {9, 0}, &enc);
            writeOut(outDir, "pe_encrypted.exe", pe);
        }
        {   // 5) Go pclntab ELF
            std::vector<uint8_t> pclntab = {0xF0, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x02, 0x08};
            pclntab.resize(0x108, 0);
            std::vector<uint8_t> rd = pclntab;
            const uint8_t names[] = {'r','u','n','t','i','m','e','.','m','a','i','n',0,
                                     'r','u','n','t','i','m','e','.','m','o','r','e','s','t','a','c','k',0};
            for (int i = 0; i < 4; ++i) rd.insert(rd.end(), names, names + sizeof names);
            std::vector<uint8_t> text = {0x55, 0x48, 0x89, 0xE5};
            text.resize(0x104, 0x90);
            auto elf = makeElf({{".text", text, 6}, {".rdata", rd, 2}});
            writeOut(outDir, "go_pclntab.elf", elf);
        }
        {   // 6) Rust rustc dizesi
            std::vector<uint8_t> rd = {'r','u','s','t','c','/','1','.','7','5','.','0',' ','(','8','2','e','1','6','0','8','a','6',')', 0,
                                       'l','i','b','r','a','r','y','/','c','o','r','e',0};
            rd.resize(rd.size() + 0x100, 0x90);
            std::vector<uint8_t> text = {0x55, 0x48, 0x89, 0xE5};
            text.resize(0x104, 0x90);
            auto elf = makeElf({{".text", text, 6}, {".rdata", rd, 2}});
            writeOut(outDir, "rust_marker.elf", elf);
        }
        {   // 7) AES S-box ilk 32 bayt
            const uint8_t SBOX[] = {0x63,0x7C,0x77,0x7B,0xF2,0x6B,0x6F,0xC5,0x30,0x01,0x67,0x2B,0xFE,0xD7,0xAB,0x76,
                                    0xCA,0x82,0xC9,0x7D,0xFA,0x59,0x47,0xF0,0xAD,0xD4,0xA2,0xAF,0x9C,0xA4,0x72,0xC0};
            std::vector<uint8_t> bin(0x100, 0x90);
            bin.insert(bin.end(), SBOX, SBOX + 32);
            bin.insert(bin.end(), 0x100, 0x90);
            writeOut(outDir, "crypto_aes.bin", bin);
        }
        {   // 8) DosX '.themida' bölümü
            auto pe = makePeV3({{".text", 0x1000, 0x200, X}, {".themida", 0x2000, 0x600, RWX}},
                               0x1000, {0xE8, 0x00, 0x00, 0x00, 0x00});
            writeOut(outDir, "pe_dosx_themida.exe", pe);
        }
    }
    return 0;
}

} // namespace make_tests
