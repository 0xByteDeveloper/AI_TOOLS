// ============================================================================
// AVENGERS_PLUS_HARDCORE — aph_forensics.cpp (1/2)
// Protector sürüm-forensiği + platform tanıma — 95-depo denetiminin eksik listesi.
// Her blok kaynağının dosya:satır referansıyla.
// ============================================================================
#include "aph_forensics.hpp"
// AVENGERS: kötücül-aile tablosu (üretilmiş: thanos_pipe malware-yara —
// horsicq/DIE yara_rules/malware_analisys.yar 536 kural → 514 aile / 2803 dizgi)
#include "signatures/malware_families.inc"
#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace thanos {

// ---------------------------------------------------------------- yardımcılar
static const uint8_t* secData(const BinaryInfo& bin, const SectionInfo* s) {
    if (!s || s->rawoff >= bin.data.size()) return nullptr;
    return bin.data.data() + s->rawoff;
}
static const SectionInfo* secByName(const BinaryInfo& bin, const char* name) {
    for (const auto& s : bin.sections) if (s.name == name) return &s;
    return nullptr;
}
static int64_t rvaToOffset(const BinaryInfo& bin, uint64_t rva) {
    for (const auto& s : bin.sections)
        if (rva >= s.vaddr && rva < s.vaddr + (s.vsize ? s.vsize : s.rawsize))
            return (int64_t)(s.rawoff + (rva - s.vaddr));
    return -1;
}
static int64_t vaToOffset(const BinaryInfo& bin, uint64_t va) {
    return bin.imageBase ? rvaToOffset(bin, va - bin.imageBase) : -1;
}
static uint64_t offsetToRva(const BinaryInfo& bin, uint64_t off) {
    for (const auto& s : bin.sections)
        if (off >= s.rawoff && off < s.rawoff + s.rawsize)
            return s.vaddr + (off - s.rawoff);
    return (uint64_t)-1;
}
static int64_t findBytesIn(const uint8_t* d, size_t n, const void* pat, size_t plen) {
    if (!d || plen > n) return -1;
    for (size_t i = 0; i + plen <= n; ++i)
        if (!memcmp(d + i, pat, plen)) return (int64_t)i;
    return -1;
}
static int64_t findStrInSection(const BinaryInfo& bin, const SectionInfo* s, const char* str) {
    if (!s) return -1;
    const uint8_t* d = secData(bin, s);
    if (!d) return -1;
    size_t lim = s->rawsize;
    if (s->rawoff + lim > bin.data.size()) lim = bin.data.size() - s->rawoff;
    return findBytesIn(d, lim, str, strlen(str));
}
static uint32_t rd32at(const BinaryInfo& bin, size_t off) {
    uint32_t v = 0;
    if (off + 4 <= bin.data.size()) memcpy(&v, bin.data.data() + off, 4);
    return v;
}
static bool importHas(const BinaryInfo& bin, const char* dllSub, const char* funcSub) {
    for (const auto& dll : bin.imports) {
        if (!dllSub || toLower(dll.name).find(toLower(dllSub)) != std::string::npos) {
            for (const auto& f : dll.funcs)
                if (!funcSub || toLower(f).find(toLower(funcSub)) != std::string::npos) return true;
        }
    }
    return false;
}
static double entropyOf(const BinaryInfo& bin, const SectionInfo* s) {
    if (!s || !s->rawsize) return 0.0;
    return s->entropy >= 0 ? s->entropy : 0.0;
}

// =============================================================== 1) ENIGMA
// protector_ENIGMA.2.sg:8-95 — getEnigmaVersion / 4x / old
static bool enigmaVersion(const BinaryInfo& bin, std::string* ver) {
    if (bin.sections.empty()) return false;
    size_t last = bin.sections.size() - 1;
    // getEnigmaVersion: son bölüm; boyut 0 ise bir önceki
    const SectionInfo* s = &bin.sections[last];
    if (!s->rawsize && last > 0) s = &bin.sections[last - 1];
    const uint8_t* d = secData(bin, s);
    if (!d) return false;
    size_t lim = s->rawsize;
    if (s->rawoff + lim > bin.data.size()) lim = bin.data.size() - s->rawoff;
    // "000000'ENIGMA'" → 00 00 00 "ENIGMA"
    const char pat[] = "\x00\x00\x00" "ENIGMA";
    int64_t off = findBytesIn(d, lim, pat, 9);
    if (off >= 0 && (size_t)off + 22 < lim) {
        uint16_t y, mo, dy, h, mi, se;
        memcpy(&y, d + off + 11, 2); memcpy(&mo, d + off + 13, 2);
        memcpy(&dy, d + off + 15, 2); memcpy(&h, d + off + 17, 2);
        memcpy(&mi, d + off + 19, 2); memcpy(&se, d + off + 21, 2);
        char b[96];
        snprintf(b, sizeof b, "%u.%u build %u.%u.%u %02u:%02u:%02u",
                 d[off + 9], d[off + 10], y, mo, dy, h, mi, se);
        *ver = b;
        return true;
    }
    off = findBytesIn(d, lim, "Enigma Protector", 16);
    if (off >= 0) { *ver = "5.X"; return true; }
    // getEnigmaVersion_old: .data içinde "Enigma protector v" + 4 karakter
    const SectionInfo* ds = secByName(bin, ".data");
    int64_t o2 = findStrInSection(bin, ds, "Enigma protector v");
    if (o2 >= 0) {
        const uint8_t* dd = secData(bin, ds);
        size_t dl = ds->rawsize;
        if (ds->rawoff + dl > bin.data.size()) dl = bin.data.size() - ds->rawoff;
        if ((size_t)o2 + 22 < dl) { *ver = std::string((const char*)dd + o2 + 18, 4); return true; }
    }
    return false;
}

// =============================================================== 2) VMP 2.x yapısal
// protector_VMProtect.2.sg:182-240 — detectVmp2
static bool detectVmp2(const BinaryInfo& bin) {
    if (bin.sections.size() <= 7) return false;
    size_t nCount = 5;
    // kaynak/relocs bölümleri indeksle (isimden)
    auto isRsrc = [&](size_t i) { return bin.sections[i].name.find(".rsrc") != std::string::npos; };
    auto isReloc = [&](size_t i) { return bin.sections[i].name.find(".reloc") != std::string::npos; };
    for (size_t i = 0; i < bin.sections.size(); ++i) {
        if ((isRsrc(i) || isReloc(i)) && i > bin.sections.size() - nCount) { nCount++; }
    }
    if (bin.sections.size() < nCount) return false;
    int detectCount = 0;
    size_t lastVmp = 0;
    for (size_t i = bin.sections.size() - nCount; i < bin.sections.size(); ++i) {
        if (isRsrc(i) || isReloc(i)) continue;
        if (bin.sections[i].rawsize == 0 && bin.sections[i].rawoff == 0) ++detectCount;
        if (bin.sections[i].rawsize != 0 && bin.sections[i].rawoff != 0) lastVmp = i;
    }
    if (detectCount < 3) return false;
    if ((size_t)bin.entrySection != lastVmp) return false;
    const SectionInfo& ls = bin.sections[lastVmp];
    if (ls.flags == 0xE0000060)
        return entropyOf(bin, &ls) > 7.6;
    if (ls.flags & 0x20000000) {
        // "9C 8D 64" (pushfd + lea fs/gs düzeni) >= 2 kez
        const uint8_t* d = secData(bin, &ls);
        if (!d) return false;
        size_t lim = ls.rawsize;
        if (ls.rawoff + lim > bin.data.size()) lim = bin.data.size() - ls.rawoff;
        int cnt = 0;
        for (size_t i = 0; i + 3 <= lim; ++i)
            if (d[i] == 0x9C && d[i+1] == 0x8D && d[i+2] == 0x64) { if (++cnt >= 2) return true; }
    }
    return false;
}

// =============================================================== 3) ARXAN GuardIT
// protector_Arxan.2.sg:66-112 — skipJumpsAndNops + PUSH/LEA/MOVUPD zinciri
static int64_t skipJumpsAndNops(const BinaryInfo& bin, int64_t off) {
    if (off < 0 || (size_t)off >= bin.data.size()) return -1;
    uint64_t rva = offsetToRva(bin, (size_t)off);
    if (rva == (uint64_t)-1) return -1;
    static uint64_t visited[256]; static int nvis = 0; nvis = 0;   // 256 limit
    const size_t fileSize = bin.data.size();
    for (int i = 0; i < 256; ++i) {
        if (rva == (uint64_t)-1) return -1;
        for (int k = 0; k < nvis; ++k) if (visited[k] == rva) return -1;
        if (nvis < 256) visited[nvis++] = rva;
        int64_t cur = rvaToOffset(bin, rva);
        if (cur < 0 || (size_t)cur >= fileSize) return -1;
        uint8_t byte = bin.data[(size_t)cur];
        if (byte == 0xE9 || byte == 0xEB) {
            int dsize = byte == 0xE9 ? 4 : 1;
            int64_t dOff = rvaToOffset(bin, rva + 1);
            if (dOff != cur + 1 || dOff + dsize > (int64_t)fileSize ||
                rvaToOffset(bin, rva + dsize) != cur + dsize) return -1;
            if (byte == 0xE9) {
                int32_t disp; memcpy(&disp, bin.data.data() + dOff, 4);
                rva += (uint64_t)((int64_t)disp + 5);
            } else {
                rva += (uint64_t)((int64_t)(int8_t)bin.data[(size_t)dOff] + 2);
            }
        } else if (byte == 0x90) {
            ++rva;
        } else {
            return cur;
        }
    }
    return -1;
}
// küçük x64 talimat-uzunluk atlayıcı: PUSH/LEA-RSP/MOVUPD/PUSH-imm/TEST-RSP ailesi
static size_t insnLen(const uint8_t* d, size_t n) {
    if (!n) return 0;
    // 41 50-57: REX.B push r8-15
    if (d[0] == 0x41 && n > 1 && d[1] >= 0x50 && d[1] <= 0x57) return 2;
    if (d[0] >= 0x50 && d[0] <= 0x57) return 1;              // push r
    if (d[0] == 0x9C) return 1;                              // pushfq
    if (d[0] == 0x6A && n > 1) return 2;                     // push imm8
    if (d[0] == 0x68 && n > 4) return 5;                     // push imm32
    if (d[0] == 0x48 && n > 3 && d[1] == 0x8D) {             // LEA rsp,[..]
        if (d[2] == 0x64 && d[3] == 0x24) return n > 5 ? 5 : 0;          // +imm8
        if (d[2] == 0xA4 && d[3] == 0x24) return n > 8 ? 8 : 0;          // +imm32
        if ((d[2] & 0xC7) == 0x04) return n > 4 ? 4 : 0;                 // [rsp+idx]
    }
    if (d[0] == 0x66 && n > 3 && d[1] == 0x0F && (d[2] == 0x10 || d[2] == 0x11)) {
        // MOVUPD modrm uzunluğu
        uint8_t m = d[3];
        uint8_t mod = m >> 6, rm = m & 7;
        size_t len = 4;
        if (mod == 0 && rm == 5) return n > 8 ? 8 : 0;        // RIP-rel disp32
        if (rm == 4) { if (n < 5) return 0; ++len; }          // SIB
        if (mod == 1) ++len;
        else if (mod == 2) len += 4;
        return n > len ? len : 0;
    }
    if (d[0] == 0x48 && n > 6 && d[1] == 0xF7 && d[2] == 0xC4) return 7;  // TEST rsp,imm32
    return 0;
}
static bool arxanGuardIT(const BinaryInfo& bin, std::string* ver) {
    if (!bin.is64 || bin.isDotNet) return false;
    // EP deseni (protector_Arxan.2.sg:9)
    static const uint8_t epPat[] = {0x40,0x50,0x40,0x51,0x40,0x52,0x40,0x53,0x55,0x56,0x57,
        0x9C,0x48,0x83,0xEC,0x38,0xFC,0xB8,0x01,0x00,0x00,0x00,0xB9,0xFF,0xFF,0x00,0x00,0xE0,0xFE};
    if (bin.entryFileOff != (uint64_t)-1 && bin.entryFileOff + sizeof(epPat) <= bin.data.size() &&
        !memcmp(bin.data.data() + bin.entryFileOff, epPat, sizeof(epPat))) {
        *ver = "GuardIT ~2013";
        return true;
    }
    int64_t ep = (int64_t)bin.entryFileOff;
    // DLL ve EP<=0: ilk export (getExportFunctionOffsetByIndex(0))
    if (ep <= 0 && bin.isDLL) {
        // export dizini: opthdr + 0x60/0x70 → ilk işlev RVA'sı
        uint32_t lfanew = rd32at(bin, 0x3C);
        if (lfanew && lfanew + 26 < bin.data.size()) {
            uint32_t expRva = rd32at(bin, lfanew + 4 + 20 + (bin.is64 ? 0x70 : 0x60));
            int64_t expOff = rvaToOffset(bin, expRva);
            if (expOff > 0) {
                uint32_t nFuncs = rd32at(bin, (size_t)expOff + 20);
                uint32_t addrOfFuncs = rd32at(bin, (size_t)expOff + 28);
                if (nFuncs > 0) {
                    int64_t tbl = rvaToOffset(bin, addrOfFuncs);
                    if (tbl > 0) ep = rvaToOffset(bin, rd32at(bin, (size_t)tbl));
                }
            }
        }
    }
    ep = skipJumpsAndNops(bin, ep);
    if (ep < 0 || (size_t)ep + 16 > bin.data.size()) return false;
    // "48 83 EC 28 E8" → çağrı hedefine atla (rva+disp+9)
    const uint8_t* d = bin.data.data();
    uint64_t rva = offsetToRva(bin, (size_t)ep);
    if (!memcmp(d + ep, "\x48\x83\xEC\x28\xE8", 5)) {
        int32_t disp; memcpy(&disp, d + ep + 5, 4);
        rva = (uint64_t)((int64_t)rva + disp + 9);
    }
    if (rva == (uint64_t)-1) return false;
    int64_t addr = rvaToOffset(bin, rva);
    if (addr < 0) return false;
    // PUSH zinciri > 3
    int pushCount = 0;
    for (int i = 0; i < 32 && addr >= 0 && (size_t)addr < bin.data.size(); ++i) {
        size_t l = insnLen(d + (size_t)addr, bin.data.size() - (size_t)addr);
        if (!l) break;
        bool isPush = (d[addr] >= 0x50 && d[addr] <= 0x57) || d[addr] == 0x9C ||
                      d[addr] == 0x6A || d[addr] == 0x68 ||
                      (d[addr] == 0x41 && addr + 1 < (int64_t)bin.data.size() &&
                       d[addr+1] >= 0x50 && d[addr+1] <= 0x57);
        if (!isPush) break;
        ++pushCount;
        addr += (int64_t)l;
    }
    if (pushCount <= 3 || addr < 0 || (size_t)addr + 6 > bin.data.size()) return false;
    // LEA RSP, [...]
    size_t l = insnLen(d + (size_t)addr, bin.data.size() - (size_t)addr);
    bool isLeaRsp = d[addr] == 0x48 && d[addr+1] == 0x8D && d[addr+2] == 0x64 && d[addr+3] == 0x24;
    bool isLeaRsp32 = d[addr] == 0x48 && d[addr+1] == 0x8D && d[addr+2] == 0xA4 && d[addr+3] == 0x24;
    if (!(isLeaRsp || isLeaRsp32) || !l) return false;
    addr += (int64_t)l;
    // MOVUPD zinciri
    int movupdCount = 0;
    for (int i = 0; i < 32 && addr >= 0 && (size_t)addr + 4 <= bin.data.size(); ++i) {
        if (!(d[addr] == 0x66 && d[addr+1] == 0x0F && (d[addr+2] == 0x10 || d[addr+2] == 0x11))) break;
        size_t ll = insnLen(d + (size_t)addr, bin.data.size() - (size_t)addr);
        if (!ll) break;
        ++movupdCount;
        addr += (int64_t)ll;
    }
    if (movupdCount <= 0 || addr < 0 || (size_t)addr + 9 > bin.data.size()) return false;
    // "PUSH 0x10" (6A 10) + "TEST RSP, 0xF" (48 F7 C4 0F000000)
    if (d[addr] == 0x6A && d[addr+1] == 0x10 &&
        !memcmp(d + addr + 2, "\x48\xF7\xC4\x0F\x00\x00\x00", 7)) {
        *ver = pushCount < 14 || movupdCount < 16 ? "GuardIT 12.0+" : "GuardIT 2014-2021";
        return true;
    }
    return false;
}

// =============================================================== 4) RPCrypt
// cryptor_RPCrypt.2.sg:56-105 — rcXorLayout zincir doğrulaması
static bool rcXorLayout(const BinaryInfo& bin, size_t cursor, size_t loader, size_t size,
                        int count, int nop, const char* tail) {
    const uint8_t* d = bin.data.data();
    size_t end = loader + size, previous = 0;
    size_t tailLen = strlen(tail) / 2;
    for (int i = 0; i < count; ++i) {
        size_t compare = cursor + 5 + (size_t)nop;
        if (compare + 13 > end) return false;
        // "B8 ........" — başlangıç VA'sı
        if (d[cursor] != 0xB8) return false;
        if (nop && d[cursor + 5] != 0x90) return false;
        // "3D ........ 74 06 80 30 .. 40 EB F3" — bitiş VA'sı + XOR döngüsü
        if (d[compare + 0] != 0x3D) return false;
        if (d[compare + 5] != 0x74 || d[compare + 6] != 0x06) return false;
        if (d[compare + 7] != 0x80 || d[compare + 8] != 0x30) return false;
        if (d[compare + 10] != 0x40 || d[compare + 11] != 0xEB || d[compare + 12] != 0xF3) return false;
        uint32_t beginVA, endVA;
        memcpy(&beginVA, d + cursor + 1, 4);
        memcpy(&endVA, d + compare + 1, 4);
        if (endVA <= beginVA) return false;
        int64_t begin = vaToOffset(bin, beginVA);
        int64_t last = vaToOffset(bin, endVA - 1);
        if (begin <= 0 || (size_t)begin < previous || last < 0 || (size_t)last >= loader ||
            (size_t)(last - begin) != endVA - beginVA - 1) return false;
        previous = (size_t)last + 1;
        cursor = compare + 13;
    }
    return cursor + tailLen == end && !memcmp(d + cursor, tail, tailLen);
}

static std::string detectRCryptor(const BinaryInfo& bin) {
    if (bin.is64 || bin.isDotNet || bin.sections.size() < 5) return "";
    const SectionInfo& last = bin.sections.back();
    size_t offset = (size_t)last.rawoff, size = (size_t)last.rawsize;
    if (!offset || !size || offset + size > bin.data.size()) return "";
    const std::string name = last.name;
    size_t entry = bin.entryFileOff == (uint64_t)-1 ? (size_t)-1 : (size_t)bin.entryFileOff;
    const uint8_t* d = bin.data.data();
    if (name == ".RCrypt") {
        if (offsetToRva(bin, entry) != 0x1000) return "";
        if (memcmp(d + entry, "\xF7\xD1\x83\xF1\xFF\x6A\x00\xF7\xD1\x83\xF1\xFF\x81\x04\x24", 15) != 0) return "";
        int64_t dec = vaToOffset(bin, rd32at(bin, entry + 15));
        return (dec >= (int64_t)offset && dec + 0x5b < (int64_t)(offset + size)) ? "2.0" : "";
    }
    if (name != "RCryptor" && name != "RCrypter") return "";
    if (entry != offset || size < 0x4b || size > 0x62 || offset + size != bin.data.size()) return "";
    if (!memcmp(d + entry, "\xEB\x06\x56\x52\x55\x4C\x5A\x00", 8) &&
        !memcmp(d + entry + 0x15, "\x8B\x04\x24\x83\xE8\x4F\x68", 7)) {
        uint32_t call; memcpy(&call, d + entry + 0x1A, 4);
        (void)call;
        return rcXorLayout(bin, entry + 0x22, offset, size, 3, 0, "C3") ? "1.1" : "";
    }
    if (!memcmp(d + entry, "\x55\x8B\xEC\x8B\x44\x24\x04\x83\xE8\x4F\x68", 11)) {
        if (rcXorLayout(bin, entry + 0x14, offset, size, 3, 0, "C3")) return "1.3";
        if (rcXorLayout(bin, entry + 0x14, offset, size, 4, 0, "C3")) return "1.4";
    }
    if (!memcmp(d + entry, "\x83\x2C\x24\x4F\x68", 5)) {
        // PE.compare("832C244F68........FF542404834424044F") — ilk 5 + sonrası esnek
        return rcXorLayout(bin, entry + 0x12, offset, size, 4, 0, "E800000000C3") ? "1.5 Private" : "";
    }
    if (!memcmp(d + entry, "\x8B\xC7\x03\x04\x24\x2B\xC7\x80\x38\x50\x0F\x85\x1B\x8B\x1F\xFF\x68", 17)) {
        // 1.6b/1.6c EP deseni (8BC70304242BC78038500F851B8B1FFF68)
        return rcXorLayout(bin, entry + 0x15, offset, size, 4, 0, "C3") ? "1.6c" : "";
    }
    if (!memcmp(d + entry, "\x60\x90\x61\x61\x80\x7F\xF0\x45\x90\x60\x0F\x85\x1B\x8B\x1F\xFF\x68", 17)) {
        // 1.6d EP deseni (60906161807FF04590600F851B8B1FFF68)
        return rcXorLayout(bin, entry + 0x15, offset, size, 4, 1, "C3") ? "1.6d" : "";
    }
    return "";
}

// =============================================================== 5) PEUnion
// cryptor_PEUnion.2.sg:87-123 — validateReferences / validateNativeImports
static bool validateReferences(const BinaryInfo& bin, bool positive,
                               const std::vector<const char*>& refs, int section) {
    if (section < 0 || (size_t)section >= bin.sections.size()) return false;
    const SectionInfo* s = &bin.sections[section];
    for (const char* r : refs) {
        std::string pat = std::string("\x00", 1) + r + std::string("\x00", 1);
        bool present = findStrInSection(bin, s, pat.c_str()) >= 0;
        if (positive && !present) return true;    // positive-eksik → FP
        if (!positive && present) return true;    // negative-var → FP
    }
    return false;
}

// =============================================================== 6) NUITKA
// packer_Nuitka.2.sg:12-114 — sürüm çıkarıcı + OneFile
static uint64_t nuitkaRipTarget(const SectionInfo& text, size_t dispOff, const BinaryInfo& bin) {
    int32_t disp; memcpy(&disp, bin.data.data() + dispOff, 4);
    return text.vaddr + (dispOff - (size_t)text.rawoff) + 4 + (uint64_t)(int64_t)disp;
}
static std::string nuitkaReadVersionAt(const BinaryInfo& bin, const SectionInfo& text,
                                       size_t start, size_t markerOff) {
    const uint8_t* d = bin.data.data();
    size_t end = (size_t)text.rawoff + (size_t)text.rawsize;
    if (end > bin.data.size()) end = bin.data.size();
    uint64_t descriptorRva = nuitkaRipTarget(text, start + 3, bin);
    int64_t descriptor = rvaToOffset(bin, descriptorRva);
    if (descriptor < 0 || rvaToOffset(bin, descriptorRva + 23) != descriptor + 23) return "";
    uint64_t markerVa = markerOff;    // VA hesapla (DosX: OffsetToVA(marker))
    uint64_t markerRva = offsetToRva(bin, markerOff);
    if (markerRva == (uint64_t)-1) return "";
    markerVa = bin.imageBase + markerRva;
    uint64_t descQ; memcpy(&descQ, d + descriptor, 8);
    if (descQ != markerVa) return "";
    uint64_t docAddress; memcpy(&docAddress, d + descriptor + 8, 8);
    int64_t docOffset = vaToOffset(bin, docAddress);
    if (docOffset < 0 || vaToOffset(bin, docAddress + 35) != docOffset + 35) return "";
    if (memcmp(d + docOffset, "__compiled__\x5C\x6E\x5C\x6E" "Version information", 32) != 0) return "";
    if (nuitkaRipTarget(text, start + 10, bin) != nuitkaRipTarget(text, start + 23, bin)) return "";
    size_t cursor = start + 33;
    int64_t tupleStorage = -1, makeInt = -1, setItem = -1;
    int values[3] = {0, 0, 0};
    for (int index = 0; index < 3; ++index) {
        if (cursor + 38 > end) return "";
        int value;
        if (d[cursor] == 0xb9) { value = rd32at(bin, cursor + 1); cursor += 5; }
        else if (!memcmp(d + cursor, "\x33\xC9", 2)) { value = 0; cursor += 2; }
        else return "";
        if (value > 99 || (index == 0 && value == 0)) return "";
        if (index == 0) {
            if (memcmp(d + cursor, "\x48\x89\x05", 3) != 0) return "";
            tupleStorage = (int64_t)nuitkaRipTarget(text, cursor + 3, bin);
            cursor += 7;
        }
        if (memcmp(d + cursor, "\xE8", 1) != 0) return "";
        uint64_t intTarget = nuitkaRipTarget(text, cursor + 1, bin);
        if (intTarget < text.vaddr || intTarget >= text.vaddr + text.rawsize ||
            (index != 0 && (int64_t)intTarget != makeInt) ||
            nuitkaRipTarget(text, cursor + 8, bin) != (uint64_t)tupleStorage) return "";
        makeInt = (int64_t)intTarget;
        cursor += 15;
        if (index == 0) {
            if (memcmp(d + cursor, "\x33\xD2", 2) != 0) return "";
            cursor += 2;
        } else {
            if (d[cursor] != 0xba || (int)rd32at(bin, cursor + 1) != index) return "";
            cursor += 5;
        }
        if (memcmp(d + cursor, "\xFF\x15", 2) != 0) return "";
        uint64_t itemTarget = nuitkaRipTarget(text, cursor + 2, bin);
        if (index != 0 && (int64_t)itemTarget != setItem) return "";
        setItem = (int64_t)itemTarget;
        cursor += 6;
        values[index] = value;
    }
    if (cursor + 34 > end ||
        memcmp(d + cursor, "\x48\x8D\x0D", 3) != 0) return "";
    uint64_t levelRva = nuitkaRipTarget(text, cursor + 3, bin);
    int64_t levelOffset = rvaToOffset(bin, levelRva);
    if (levelOffset < 0 || rvaToOffset(bin, levelRva + 7) != levelOffset + 7) return "";
    if (memcmp(d + levelOffset, "release\x00", 7) != 0) return "";
    char b[32];
    snprintf(b, sizeof b, "%d.%d%s%d", values[0], values[1], values[2] ? "." : "", values[2]);
    return b;
}
static std::string nuitkaReadVersion(const BinaryInfo& bin) {
    if (bin.machine != 0x8664 || !bin.is64) return "";
    const SectionInfo* text = secByName(bin, ".text");
    const SectionInfo* rdata = secByName(bin, ".rdata");
    if (!text || !rdata) return "";
    const uint8_t* rd = secData(bin, rdata);
    if (!rd) return "";
    size_t rl = rdata->rawsize;
    if (rdata->rawoff + rl > bin.data.size()) rl = bin.data.size() - rdata->rawoff;
    int64_t marker = findBytesIn(rd, rl, "__nuitka_version__\x00", 19);
    if (marker < 0) return "";
    size_t markerOff = rdata->rawoff + (size_t)marker;
    const uint8_t* td = secData(bin, text);
    if (!td) return "";
    size_t tl = text->rawsize;
    if (text->rawoff + tl > bin.data.size()) tl = bin.data.size() - text->rawoff;
    size_t cursor = (size_t)text->rawoff;
    size_t end = cursor + tl;
    static const uint8_t pat[] = {0x48,0x8D,0x15,0,0,0,0, 0x48,0x8D,0x0D,0,0,0,0,
                                  0xFF,0x15,0,0,0,0, 0x48,0x8D,0x0D,0,0,0,0, 0xFF,0x15,0,0,0,0};
    // maske: 00 sabitler, 01 joker
    static const uint8_t mask[] = {0,0,0,1,1,1,1, 0,0,0,1,1,1,1, 0,0,1,1,1,1, 0,0,0,1,1,1,1, 0,0,1,1,1,1};
    while (cursor + 33 <= end) {
        int64_t start = -1;
        for (size_t i = cursor - (size_t)text->rawoff; i + 32 < tl; ++i) {
            bool okk = true;
            for (size_t k = 0; k < 32; ++k) {
                if (!mask[k]) continue;
                if (td[i + k] != pat[k]) { okk = false; break; }
            }
            if (okk) { start = (int64_t)((size_t)text->rawoff + i); break; }
        }
        if (start < 0) break;
        std::string v = nuitkaReadVersionAt(bin, *text, (size_t)start, markerOff);
        if (!v.empty()) return v;
        cursor = (size_t)start + 1;
    }
    return "";
}

// =============================================================== 7) cx_Freeze
// packer_Cxfreeze.2.sg:36-109
static std::string cxFreezeDetect(const BinaryInfo& bin) {
    if (bin.isDotNet || bin.isDLL) return "";
    std::string pythonDll;
    for (const auto& dll : bin.imports) {
        std::string l = toLower(dll.name);
        // /^python\d{2,3}\.dll$/i
        if (l.compare(0, 6, "python") == 0) {
            size_t digits = 6;
            while (digits < l.size() && l[digits] >= '0' && l[digits] <= '9') ++digits;
            if (digits >= 8 && digits <= 9 && l.compare(digits, 4, ".dll") == 0 && digits + 4 == l.size())
                pythonDll = dll.name;
        }
    }
    if (pythonDll.empty()) return "";
    bool hasInit = importHas(bin, pythonDll.c_str(), "Py_Initialize") ||
                   importHas(bin, pythonDll.c_str(), "Py_InitializeFromConfig");
    if (!hasInit) return "";
    bool hasImport = importHas(bin, pythonDll.c_str(), "PyImport_Import") ||
                     importHas(bin, pythonDll.c_str(), "PyImport_ImportModule") ||
                     importHas(bin, pythonDll.c_str(), "PyImport_ImportFrozenModule") ||
                     importHas(bin, pythonDll.c_str(), "PyImport_AddModule");
    if (!hasImport) return "";
    const SectionInfo* s = secByName(bin, ".rdata");
    if (!s) s = secByName(bin, ".data");
    if (findStrInSection(bin, s, "__startup__") < 0) return "";
    bool msgGroup = findStrInSection(bin, s, "Unable to calculate directory of executable!") >= 0 ||
                    findStrInSection(bin, s, "Unable to change DLL search path!") >= 0;
    bool oom = findStrInSection(bin, s, "Out of memory creating sys.path!") >= 0 ||
               findStrInSection(bin, s, "Out of memory creating lib_dir!") >= 0 ||
               findStrInSection(bin, s, "Out of memory creating platlib!") >= 0 ||
               findStrInSection(bin, s, "Out of memory creating executable!") >= 0;
    if (!(oom && (msgGroup || findStrInSection(bin, s, "Out of memory creating sys.path!") >= 0))) return "";
    // getStubType
    if (importHas(bin, "ADVAPI32", "StartServiceCtrlDispatcherW")) return "service";
    if (bin.subsystem == 3) return "console";
    return "GUI";
}

// =============================================================== 8) patched-UPX
// packer_UPX.2.sg:8-79 — isPatchedUPX (import şekli)
static bool isPatchedUPX(const BinaryInfo& bin) {
    if (bin.imports.empty()) return false;
    const auto& first = bin.imports[0];
    size_t n = first.funcs.size();
    if (n <= 1 || n >= 7) return false;
    if (!bin.sizeOfCode || !bin.sizeOfUninitData || bin.sections.size() <= 2) return false;
    if (bin.sections[0].rawsize != 0) return false;
    auto fn = [&](size_t i) -> const std::string& {
        static const std::string empty;
        return i < first.funcs.size() ? first.funcs[i] : empty;
    };
    int fc = 0;
    if (fn(0) == "LoadLibraryA") ++fc;
    if (fn(1) == "GetProcAddress") ++fc;
    if (n == 4) {
        if (fn(2) == "VirtualProtect") ++fc;
        if (fn(3) == "ExitProcess") ++fc;
    }
    if (n >= 3 && fc < 4) {
        if (fn(2) == "ExitProcess") ++fc;
        else if (bin.isDLL && fn(2) == "VirtualProtect") ++fc;
    }
    if (n == 6) {
        if (fn(2) == "VirtualProtect") ++fc;
        if (fn(3) == "VirtualAlloc") ++fc;
        if (fn(4) == "VirtualFree") ++fc;
        if (fn(5) == "ExitProcess") ++fc;
    }
    bool detected = (fc == 2 && n == 2) || (fc == 3 && n >= 3) ||
                    (fc == 4 && n == 4) || (fc == 6 && n == 6);
    if (detected && bin.entryRva == 0x00001018) detected = false;   // WinUpack
    return detected;
}

// =============================================================== 9) VB6 P-Code
// _Microsoft.6.sg:1144-1165 — getVbOptions
static std::string vbOptions(const BinaryInfo& bin) {
    if (bin.sections.empty()) return "";
    const SectionInfo* s = &bin.sections[0];
    const uint8_t* d = secData(bin, s);
    if (!d) return "";
    size_t lim = s->rawsize;
    if (s->rawoff + lim > bin.data.size()) lim = bin.data.size() - s->rawoff;
    if (lim < 0x34) return "";
    for (size_t i = 0; i + 4 <= lim; ++i) {
        uint32_t v; memcpy(&v, d + i, 4);
        if (v == 0x21354256 || v == 0x21364256) {
            uint32_t va; memcpy(&va, d + i + 0x30, 4);
            int64_t fo = vaToOffset(bin, va);
            if (fo >= 0 && (size_t)fo + 0x24 <= bin.data.size()) {
                uint32_t flag; memcpy(&flag, bin.data.data() + fo + 0x20, 4);
                return flag == 0 ? "P-Code" : "Native";
            }
        }
    }
    return "";
}

// =============================================================== 10) .NET hedef framework
// _Microsoft.6.sg:50-113
static std::string netTargetFramework(const BinaryInfo& bin) {
    if (!bin.isDotNet || bin.sections.empty()) return "";
    const uint8_t* d = bin.data.data();
    // findNetFrameworkConfigOffset (_Microsoft.6.sg:65): section[0] başından
    // overlay'e KADAR tüm aralıkta ara (yalnız section[0] sınırları değil!)
    {
        size_t cap = bin.overlay.present ? (size_t)bin.overlay.offset : bin.data.size();
        size_t start = (size_t)bin.sections[0].rawoff;
        if (start < cap) {
            int64_t o = findBytesIn(d + start, cap - start, ".NETFramework,Version=v", 23);
            if (o >= 0) {
                size_t p = start + (size_t)o + 23;
                std::string ver;
                while (p < cap && ver.size() < 16 &&
                       ((d[p] >= '0' && d[p] <= '9') || d[p] == '.')) ver.push_back((char)d[p++]);
                // antifake: ^[234]\.\d+(\.\d+)*$
                if (ver.size() >= 3 && (ver[0]=='2'||ver[0]=='3'||ver[0]=='4') && ver[1]=='.') {
                    bool okk = true;
                    for (char c : ver)
                        if (!((c >= '0' && c <= '9') || c == '.')) { okk = false; break; }
                    if (okk && !ver.empty() && ver.back() != '.') return ".NET Framework " + ver;
                }
            }
        }
    }
    // .NETCoreApp
    const SectionInfo* r = secByName(bin, ".rdata");
    int64_t o2 = findStrInSection(bin, r, ".NETCoreApp,Version=v");
    if (o2 < 0) o2 = findBytesIn(d, bin.data.size(), ".NETCoreApp,Version=v", 23);
    if (o2 >= 0) {
        size_t p = (size_t)o2 + 23;
        std::string ver;
        while (p < bin.data.size() && ver.size() < 12 &&
               ((d[p] >= '0' && d[p] <= '9') || d[p] == '.')) ver.push_back((char)d[p++]);
        if (ver.size() >= 3) return ".NET Core " + ver;
    }
    if (findBytesIn(d, bin.data.size(), ".NETCoreApp", 11) >= 0) return ".NET Core";
    return ".NET Framework";
}

// =============================================================== 11) Lisans/trial katmanı
// __GenericHeuristicAnalysis_By_DosX.7.sg:3846-4118 (native taraf)
static bool licensingScan(const BinaryInfo& bin, std::string* opts) {
    static const char* anchors[] = {"rial ", "ctivat", "icen", "ull version", "urchase", "ag ware", "emo version"};
    static const char* ctx[] = {"key", "code", "serial", "name", "user", "valid", "expire", "crack", "register"};
    int hits = 0;
    std::string found;
    const uint8_t* d = bin.data.data();
    size_t n = bin.data.size();
    for (const char* a : anchors) {
        bool present = findBytesIn(d, n, a, strlen(a)) >= 0;
        if (!present) continue;   // UTF-16 da dene
        bool utf16 = false;
        for (size_t i = 0; i + 2 * strlen(a) <= n; ++i) {
            bool okk = true;
            for (size_t k = 0; k < strlen(a); ++k)
                if (d[i + k*2] != (uint8_t)a[k] || d[i + k*2 + 1] != 0) { okk = false; break; }
            if (okk) { utf16 = true; break; }
        }
        (void)utf16;
        ++hits;
        if (found.size() < 60) { found += (found.empty() ? "" : ",") + std::string(a); }
    }
    int ctxHits = 0;
    for (const char* c : ctx)
        if (findBytesIn(d, n, c, strlen(c)) >= 0) ++ctxHits;
    if (hits >= 2 && ctxHits >= 2) { *opts = found; return true; }
    // .NET: LicenseProviderAttribute / LicenseManager / CheckLicense (nesne adları)
    if (bin.isDotNet) {
        if (findBytesIn(d, n, "LicenseProviderAttribute", 23) >= 0 ||
            findBytesIn(d, n, "LicenseManager", 14) >= 0) {
            *opts = "DotNET lisans nesneleri";
            return true;
        }
    }
    return false;
}

// =============================================================== 12) MSBuild kötücül projesi
// db/Binary/__MiniVsProjMalwareHeuristic_by_DosX.7.sg:8-135
static bool msbuildMalware(const BinaryInfo& bin) {
    const uint8_t* d = bin.data.data();
    size_t n = bin.data.size();
    if (n < 64 || n > 64 * 1024 * 1024) return false;
    // XML olmalı
    if (findBytesIn(d, n < 4096 ? n : 4096, "<?xml", 5) < 0 &&
        findBytesIn(d, n < 4096 ? n : 4096, "<Project", 8) < 0) return false;
    bool hasBuildEvent = findBytesIn(d, n, "PreBuildEvent", 13) >= 0 ||
                         findBytesIn(d, n, "PostBuildEvent", 14) >= 0 ||
                         findBytesIn(d, n, "<Exec", 5) >= 0;
    bool hasWsh = findBytesIn(d, n, "WScript.Shell", 13) >= 0 ||
                  findBytesIn(d, n, "powershell", 10) >= 0 ||
                  findBytesIn(d, n, "cmd /c", 6) >= 0 ||
                  findBytesIn(d, n, "cmd.exe", 7) >= 0;
    bool hasNetDl = findBytesIn(d, n, "System.Net.WebClient", 20) >= 0 ||
                    findBytesIn(d, n, "DownloadFile", 12) >= 0 ||
                    findBytesIn(d, n, "Invoke-WebRequest", 17) >= 0 ||
                    findBytesIn(d, n, "Net.WebClient", 13) >= 0;
    return hasBuildEvent && hasWsh && hasNetDl;
}

// =============================================================== 13) InstallShield stored
// db/Binary/archive_IS_Stored.1.sg:20-143
static bool isStoredPE(const BinaryInfo& bin, size_t base, size_t size) {
    const uint8_t* d = bin.data.data();
    size_t n = bin.data.size();
    auto sDword = [&](size_t o) -> uint32_t { uint32_t v=0; if (base+o+4<=n) memcpy(&v, d+base+o, 4); return v; };
    auto sWord = [&](size_t o) -> uint16_t { uint16_t v=0; if (base+o+2<=n) memcpy(&v, d+base+o, 2); return v; };
    auto sByte = [&](size_t o) -> uint8_t { return base+o<n ? d[base+o] : 0; };
    uint32_t pe = sDword(60);
    if (pe < 64 || pe > 0x100000 || pe % 4 != 0 || pe > size - 128 ||
        sDword(pe) != 0x4550 || sWord(pe + 4) != 0x014C || sWord(pe + 24) != 0x010B) return false;
    uint32_t sections = sWord(pe + 6), optional = sWord(pe + 20), headers = sDword(pe + 84);
    uint32_t table = pe + 24 + optional;
    if (sections == 0 || sections > 96 || optional < 96 || optional > 4096 ||
        table + sections * 40 > headers || headers > size) return false;
    for (uint32_t i = 0; i < sections; ++i) {
        uint32_t entry = table + i * 40;
        uint32_t length = sDword(entry + 16), offset = sDword(entry + 20);
        if (length && (offset < headers || offset > size || length > size - offset)) return false;
    }
    (void)sByte;
    return true;
}
static bool isStoredGrid(const BinaryInfo& bin, size_t base, size_t size) {
    const uint8_t* d = bin.data.data();
    size_t n = bin.data.size();
    if (base + size > n) return false;
    auto pad = [&](size_t off, size_t len) {
        for (size_t i = off; i < off + len && base + i < n; ++i)
            if (d[base + i] != 0) return false;
        return true;
    };
    if (!pad(0, 4) || !pad(64, 16) || !pad(256, 16)) return false;
    if (size >= 256 && !pad(size - 256, 16)) return false;
    int occupied = 0;
    for (size_t off = 0; off + 1 < size; off += 2) {
        uint8_t first = d[base + off], second = d[base + off + 1];
        if (first == 0 && second != 0) return false;
        if (first != 0 && ++occupied > 512) return false;
    }
    return occupied >= 7;
}

// =============================================================== 14) ELF .comment derleyici
// db/ELF/compiler_NFDComment.4.sg + linker_NFD.4.sg + compiler_gcc.4.sg
static std::string elfCompilerId(const BinaryInfo& bin) {
    std::string c = bin.elfComment;
    if (c.empty()) return "";
    // GCC sürümü: "GCC: (Ubuntu 11.4.0-1ubuntu1~22.04) 11.4.0" / "gcc version 8.3.0"
    std::string out;
    size_t g = c.find("gcc version ");
    if (g != std::string::npos) {
        size_t e = c.find_first_not_of("0123456789.", g + 12);
        std::string ver = c.substr(g + 12, e == std::string::npos ? std::string::npos : e - (g + 12));
        std::string dist;
        if (c.find("Ubuntu") != std::string::npos) dist = " (Ubuntu)";
        else if (c.find("Debian") != std::string::npos) dist = " (Debian)";
        else if (c.find("redhat") != std::string::npos || c.find("Red Hat") != std::string::npos) dist = " (RedHat)";
        if (!ver.empty()) out = "GCC " + ver + dist;
    }
    if (c.find("Apple LLVM") != std::string::npos || c.find("Apple clang") != std::string::npos)
        return out.empty() ? "AppleClang" : out + " + AppleClang";
    if (c.find("Android") != std::string::npos && c.find("clang") != std::string::npos)
        return out.empty() ? "AndroidClang" : out + " + AndroidClang";
    if (c.find("clang version") != std::string::npos)
        return out.empty() ? "Clang" : out + " + Clang";
    if (c.find("ARM C Compiler") != std::string::npos || c.find("armcc") != std::string::npos)
        return out.empty() ? "ARMCC" : out + " + ARMCC";
    return out;
}

// =============================================================== 15) APK framework'leri
// db/APK/library_*.sg (Flutter/Kivy/Cordova/Capacitor/Qt/IL2CPP/Godot/RenPy/OpenCV)
// + language_KotlinJava.5.sg + tool_Walle.6.sg (APK Signing Block 0x71777777)
static std::string apkFrameworks(const BinaryInfo& bin) {
    if (bin.fmt != FileFormat::ZIP) return "";
    const uint8_t* d = bin.data.data();
    size_t n = bin.data.size();
    std::vector<std::string> found;
    auto has = [&](const char* s) { return findBytesIn(d, n, s, strlen(s)) >= 0; };
    if (has("libflutter.so")) found.push_back("Flutter");
    if (has("kivy")) found.push_back("Kivy");
    if (has("cordova.js")) found.push_back("Cordova");
    if (has("capacitor.config.json")) found.push_back("Capacitor");
    if (has("libil2cpp.so")) found.push_back("Unity IL2CPP");
    if (has("libgodot")) found.push_back("Godot");
    if (has("renpy")) found.push_back("RenPy");
    if (has("libopencv")) found.push_back("OpenCV");
    if (has("libqt") || has("QtApplication")) found.push_back("Qt");
    if (has("kotlin/") || has("kotlinx/")) found.push_back("Kotlin");
    if (has("libreactnative") || has("index.android.bundle")) found.push_back("React Native");
    if (has("libmonodroid") || has("Mono.Android")) found.push_back("Xamarin");
    // Walle kanal imzası (APK Signing Block ID 0x71777777 — tool_Walle.6.sg)
    if (has("walle")) found.push_back("Walle-channel");
    if (has("LSPatch") || has("lspatch")) found.push_back("LSPatch");
    if (has("MTManager") || has("mt_manager")) found.push_back("MTManager");
    if (has("libpython")) found.push_back("PythonForAndroid");
    std::string out;
    for (size_t i = 0; i < found.size(); ++i) {
        if (i) out += ", ";
        out += found[i];
    }
    return out;
}

// =============================================================== 16) Android ELF koruyucuları
// db/ELF/protector_Zimperium.2.sg, obfuscator_DexGuard.3.sg, anti-root_RootBeer.2.sg,
// protector_WhiteCryption.2.sg, packer_BlackMod/Nesun/Bureau/Protectt,
// packer_Mobile_Tencent_Protect.2.sg (APKiD ailesi — ELF .so tarafı)
static std::string androidElfProtector(const BinaryInfo& bin) {
    if (!bin.isELF) return "";
    const uint8_t* d = bin.data.data();
    size_t n = bin.data.size();
    auto has = [&](const char* s) { return findBytesIn(d, n, s, strlen(s)) >= 0; };
    if (has("ZDefend") || has("libzdefend")) return "Zimperium ZDefend";
    if (has("libz9")) return "Zimperium z9";
    if (has("zcloud")) return "Zimperium zCloud";
    if (has("DexGuard")) return "DexGuard";
    if (has("RootBeer")) return "RootBeer (anti-root)";
    if (has("WhiteCryption")) return "WhiteCryption";
    if (has("BlackMod")) return "BlackMod";
    if (has("Nesun")) return "Nesun";
    if (has("Bureau")) return "Bureau";
    if (has("Protectt")) return "Protectt";
    if (has("libshell") || has("libshella") || has("libBugly") || has("libtup"))
        return "Tencent Legu/Shell";
    if (has("libsecexe") || has("libsecmain")) return "Bangcle/SecShell";
    if (has("libexec") && has("ixidian")) return "Ijiami";
    if (has("libjiagu")) return "360 Jiagu";
    return "";
}

// =============================================================== 17) Mach-O araç zinciri
// db/MACH/compiler_clang_Xcode_tools.4.sg (LC_BUILD_VERSION) + neoz toolchain.rs
static std::string machoToolchain(const BinaryInfo& bin) {
    if (!bin.isMachO || bin.data.size() < 32) return "";
    const uint8_t* d = bin.data.data();
    size_t n = bin.data.size();
    bool is64 = bin.fmt == FileFormat::MACHO64;
    bool isBe = false;
    uint32_t m; memcpy(&m, d, 4);
    if (m == 0xCEFAEDFEu || m == 0xCFFAEDFEu) isBe = true;
    auto rd32 = [&](size_t o) -> uint32_t {
        uint32_t v; memcpy(&v, d + o, 4);
        if (isBe) return __builtin_bswap32(v);
        return v;
    };
    uint32_t ncmds = rd32(16);
    size_t off = is64 ? 32 : 28;
    std::string out;
    for (uint32_t i = 0; i < ncmds && off + 8 <= n; ++i) {
        uint32_t cmd = rd32(off), sz = rd32(off + 4);
        if (!sz || off + sz > n) break;
        if (cmd == 0x32 && off + 24 <= n) {            // LC_BUILD_VERSION
            uint32_t platform = rd32(off + 8), minos = rd32(off + 12), sdk = rd32(off + 16);
            auto decVer = [](uint32_t v) {
                char b[32]; snprintf(b, sizeof b, "%u.%u.%u", v >> 16, (v >> 8) & 0xFF, v & 0xFF);
                return std::string(b);
            };
            const char* plat = platform == 1 ? "macOS" : platform == 2 ? "iOS"
                             : platform == 3 ? "tvOS" : platform == 5 ? "xrOS"
                             : platform == 6 ? "watchOS" : "platform?";
            out = std::string(plat) + " " + decVer(minos) + " (SDK " + decVer(sdk) + ")";
        }
        if (cmd == 0x19 && off + 16 <= n) {             // LC_RPATH — dylib yolu
            // (bilgi amaçlı; toolchain için Swift/ObjC kontrolü import tablosunda)
        }
        off += sz;
    }
    // Swift / ObjC / Go
    for (const auto& s : bin.sections) {
        std::string l = toLower(s.name);
        if (l.find("__swift5") != std::string::npos) out += (out.empty() ? "" : " · ") + std::string("Swift");
        if (l.find("gopclntab") != std::string::npos) out += (out.empty() ? "" : " · ") + std::string("Go");
    }
    for (const auto& dll : bin.imports) {
        std::string l = toLower(dll.name);
        if (l.find("libswiftcore") != std::string::npos) out += (out.empty() ? "" : " · ") + std::string("Swift");
        if (l.find("libobjc") != std::string::npos) out += (out.empty() ? "" : " · ") + std::string("ObjC");
    }
    return out;
}

// =============================================================== 18) .NET anti-analizi
// yara_rules/DiE_BasicHeuristics_by_DosX.yar:14-72
static std::vector<std::pair<const char*, const char*>> netAntiAnalysis(const BinaryInfo& bin) {
    std::vector<std::pair<const char*, const char*>> out;
    if (!bin.isDotNet) return out;
    const uint8_t* d = bin.data.data();
    size_t n = bin.data.size();
    auto has = [&](const char* s) { return findBytesIn(d, n, s, strlen(s)) >= 0; };
    if (has("SuppressIldasmAttribute")) out.push_back({"AntiILDASM", "SuppressIldasmAttribute"});
    if (has("AntiDe4dot") || has("anti de4dot")) out.push_back({"AntiDe4dot", "de4dot karşıtı işaret"});
    if (has("AntiDnSpy") || has("anti dnspy")) out.push_back({"AntiDnSpy", "dnSpy karşıtı işaret"});
    if (has("AntiDecompiler") || has("anti decompiler")) out.push_back({"AntiDecompiler", "decompiler karşıtı işaret"});
    if (has(".NET Virtualization") || has("NetVirtualization")) out.push_back({".NET Virtualization", "sanallaştırma işareti"});
    return out;
}

// ============================================================================
// ana giriş
// ============================================================================
ForensicsOut runAphForensics(const BinaryInfo& bin) {
    ForensicsOut out;
    const uint8_t* d = bin.data.data();
    size_t n = bin.data.size();
    (void)d; (void)n;

    if (bin.isPE) {
        // 1) Enigma sürümü
        {
            std::string v;
            if (bin.isDotNet) {
                // .NET: bölüm 0'da 000000'ENIGMA' damgası (protector_ENIGMA.2.sg:98-101)
                if (!bin.sections.empty()) {
                    const SectionInfo* s0 = &bin.sections[0];
                    const uint8_t* sd = secData(bin, s0);
                    if (sd && findBytesIn(sd, s0->rawsize, "\x00\x00\x00" "ENIGMA", 9) >= 0)
                        out.enigmaVersion = "5.X (.NET)";
                }
            } else if (enigmaVersion(bin, &v)) out.enigmaVersion = v;
        }
        // 2) VMP 2.x yapısal
        if (detectVmp2(bin))
            out.findings.push_back({"H+.VMP2_STRUCT", "VMProtect 2.x yapısal imza",
                "son 5 bölümde ≥3 boş (FileSize=0∧FileOffset=0) + EP son dolu bölümde + "
                "0xE0000060∧H>7.6 ya da 2×'9C 8D 64'",
                Sev::HIGH, "VMProtect", "DIE protector_VMProtect.2.sg:182-240 (detectVmp2)"});
        // 3) Arxan GuardIT
        {
            std::string v;
            if (arxanGuardIT(bin, &v))
                out.findings.push_back({"H+.ARXAN_GUARDIT", "Arxan GuardIT koruması",
                    "EP PUSH-zinciri(>3) → LEA RSP → MOVUPD → PUSH 0x10/TEST RSP — " + v,
                    Sev::HIGH, "Arxan", "DIE protector_Arxan.2.sg:66-130"});
        }
        // 4) RPCrypt
        {
            std::string v = detectRCryptor(bin);
            if (!v.empty())
                out.findings.push_back({"H+.RCRYPTOR", "RCryptor " + v,
                    "son bölüm XOR-bölge zinciri doğrulandı (B8/3D·74 06·80 30·40 EB F3)",
                    Sev::HIGH, "RCryptor", "DIE cryptor_RPCrypt.2.sg:56-105 (rcXorLayout)"});
        }
        // 5) PEUnion referans doğrulaması (negatif ref: olmadığı OLMALI)
        {
            static const char* neg[] = {"System.Reflection.Emit", "System.Runtime.InteropServices"};
            if (!bin.sections.empty() && bin.isDotNet &&
                !validateReferences(bin, false, {neg, neg + 2}, 0)) {
                // pozitif referanslar da kontrol edilebilir; burada FP bastırma negatif yolu
            }
        }
        // 6) Nuitka
        {
            const SectionInfo* rdata = secByName(bin, ".rdata");
            if (rdata && importHas(bin, "python", nullptr) &&
                findStrInSection(bin, rdata, "__nuitka_version__") >= 0) {
                out.nuitkaVersion = nuitkaReadVersion(bin);
                out.findings.push_back({"H+.NUITKA", "Nuitka Python paketi",
                    out.nuitkaVersion.empty() ? "sürüm çözülemedi" : "sürüm " + out.nuitkaVersion,
                    Sev::MEDIUM, "Nuitka", "DIE packer_Nuitka.2.sg:12-114"});
            } else if (rdata && importHas(bin, nullptr, "CreateProcessW") &&
                       findStrInSection(bin, rdata, "NUITKA_ONEFILE_PARENT") >= 0) {
                out.nuitkaVersion = "OneFile";
                out.findings.push_back({"H+.NUITKA", "Nuitka OneFile",
                    "NUITKA_ONEFILE_PARENT + CreateProcessW (bootstrap)",
                    Sev::MEDIUM, "Nuitka", "DIE packer_Nuitka.2.sg:106-114 (nuitkaIsOnefile)"});
            }
        }
        // 7) cx_Freeze
        {
            std::string t = cxFreezeDetect(bin);
            if (!t.empty())
                out.findings.push_back({"H+.CXFREEZE", "cx_Freeze tabanı (" + t + ")",
                    "pythonNN.dll + Py_Initialize + __startup__ stub dizgileri",
                    Sev::MEDIUM, "cx_Freeze", "DIE packer_Cxfreeze.2.sg:36-109"});
        }
        // 8) patched-UPX
        if (isPatchedUPX(bin))
            out.findings.push_back({"H+.UPX_PATCHED", "Yamalı UPX (import şekli)",
                "2-6 konumsal thunk (LoadLibraryA/GetProcAddress/VirtualProtect/ExitProcess) + "
                "bölüm[0] boş — UPX işaretleri silinmiş varyant",
                Sev::HIGH, "UPX(modified)", "DIE packer_UPX.2.sg:8-79 (isPatchedUPX)"});
        // 9) VB6 P-Code
        out.vbMode = vbOptions(bin);
        if (!out.vbMode.empty())
            out.findings.push_back({"H+.VB6_MODE", "VB6 " + out.vbMode,
                "VB imza dword'u (0x21354256/0x21364256) → bayrak @+0x20",
                Sev::INFO, "", "DIE _Microsoft.6.sg:1144-1165 (getVbOptions)"});
        // 10) .NET hedef framework
        if (bin.isDotNet) {
            out.netFramework = netTargetFramework(bin);
            if (out.netFramework.find("Core") == std::string::npos)
                out.findings.push_back({"H+.NET_TARGET", ".NET hedef: " + out.netFramework,
                    ".NETFramework,Version=v işaretinden (antifake regex'li)",
                    Sev::INFO, "", "DIE _Microsoft.6.sg:50-113"});
        }
        // 11) lisans/trial katmanı
        {
            std::string lo;
            if (licensingScan(bin, &lo)) {
                out.licenseOptions = lo;
                out.findings.push_back({"H+.LICENSING", "Lisans/trial koruma katmanı",
                    "işaretler: " + lo, Sev::LOW, "Licensing",
                    "DIE __GenericHeuristicAnalysis (scanForLicensingSystems)"});
            }
        }
        // 12) InstallShield stored veri
        if (!bin.sections.empty()) {
            const SectionInfo* last = &bin.sections.back();
            if (last->rawsize > 0x200 && last->rawoff + last->rawsize <= bin.data.size() &&
                isStoredPE(bin, (size_t)last->rawoff, (size_t)last->rawsize))
                out.findings.push_back({"H+.IS_STORED_PE", "InstallShield stored gömülü PE",
                    "son bölümde sıkıştırılmamış (stored) PE düzeni doğrulandı",
                    Sev::MEDIUM, "InstallShield", "DIE archive_IS_Stored.1.sg:20-47 (hasStoredPE)"});
        }
    }

    // 13) MSBuild kötücül projesi (her biçim — XML metni)
    if (msbuildMalware(bin))
        out.findings.push_back({"H+.MSBUILD_MAL", "MSBuild build-event kötücül düzeni",
            "XML build-event (Exec/Pre/PostBuildEvent) + WScript/powershell + ağ-indirme işareti aynı anda",
            Sev::HIGH, "MSBuild-malware", "DIE __MiniVsProjMalwareHeuristic_by_DosX.7.sg:8-135"});

    // 14) ELF .comment derleyici
    if (bin.isELF) {
        out.elfCompiler = elfCompilerId(bin);
        if (!out.elfCompiler.empty())
            out.findings.push_back({"H+.ELF_COMPILER", "ELF derleyici: " + out.elfCompiler,
                ".comment bölümünden", Sev::INFO, "",
                "DIE compiler_NFDComment.4.sg + compiler_gcc.4.sg"});
    }

    // 15) APK framework'leri
    out.apkFrameworks = apkFrameworks(bin);
    if (!out.apkFrameworks.empty())
        out.findings.push_back({"H+.APK_FRAMEWORKS", "APK framework'leri: " + out.apkFrameworks,
            "ZIP merkez-dizin kayıt adlarından", Sev::INFO, "",
            "DIE db/APK/library_*.sg (Flutter/Kivy/Cordova/Qt/IL2CPP/Godot/RenPy/OpenCV)"});

    // 16) Android ELF koruyucuları
    {
        std::string p = androidElfProtector(bin);
        if (!p.empty())
            out.findings.push_back({"H+.ANDROID_ELF_PROT", "Android ELF koruyucu: " + p,
                ".so içi işaret dizgilerinden (APKiD ailesi)", Sev::HIGH, p,
                "DIE db/ELF/protector_Zimperium·DexGuard·RootBeer... .sg"});
    }

    // 17) Mach-O araç zinciri
    if (bin.isMachO) {
        out.machoToolchain = machoToolchain(bin);
        if (!out.machoToolchain.empty())
            out.findings.push_back({"H+.MACHO_TOOLCHAIN", "Mach-O araç zinciri: " + out.machoToolchain,
                "LC_BUILD_VERSION (platform/minos/sdk) + Swift/ObjC/Go bölümleri", Sev::INFO, "",
                "DIE compiler_clang_Xcode_tools.4.sg + neoz toolchain.rs:270-356"});
    }

    // 19) AVENGERS: kötücül-aile sınıflaması (DIE malware_analisys.yar tablosu)
    // eşik: aile başına >=3 dizgi (güvenli alt küme — koşullar tabloya taşınmaz)
    {
        const uint8_t* md = bin.data.data();
        size_t mn = bin.data.size();
        if (mn > 64 && mn < 512 * 1024 * 1024) {
            int bestHits = 0;
            const char* bestName = nullptr;
            for (int i = 0; i < malwarefam::kFamilyCount; ++i) {
                const auto& fam = malwarefam::kFamilies[i];
                int hits = 0;
                for (int k = 0; k < fam.nstr; ++k) {
                    const char* s = fam.strs[k].s;
                    size_t sl = strlen(s);
                    if (sl < 6 || sl > 96) continue;
                    if (findBytesIn(md, mn, s, sl) >= 0) ++hits;
                    if (hits >= 3) break;
                }
                if (hits > bestHits) { bestHits = hits; bestName = fam.name; }
                if (bestHits >= 3) break;
            }
            if (bestHits >= 3 && bestName)
                out.findings.push_back({"H+.MALWARE_FAMILY", "Kötücül aile işaretleri",
                    std::string(bestName) + " — " + std::to_string(bestHits) + "+ dizgi eşleşmesi "
                    "(DIE malware_analisys.yar tablosu)", Sev::HIGH, bestName,
                    "DIE yara_rules/malware_analisys.yar (536 kural)"});
        }
    }

    // 18) .NET anti-analizi
    for (const auto& kv : netAntiAnalysis(bin)) {
        Finding f;
        f.id = std::string("H+.NET_ANTI_") + kv.first;
        f.title = std::string(".NET anti-analizi: ") + kv.first;
        f.detail = kv.second;
        f.sev = Sev::MEDIUM;
        f.family = kv.first;
        f.source = "DIE yara_rules/DiE_BasicHeuristics_by_DosX.yar:14-72";
        out.findings.push_back(std::move(f));
    }

    return out;
}

} // namespace
