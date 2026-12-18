// ============================================================================
// PackerFinderGOD — binary/format.hpp
// Biçim algılama + SINIR KONTROLLÜ ELF ayrıştırıcı + Mach-O algılama.
// [C] DEV_PLUS common.hpp hatasının düzeltilmiş hali: yalnız 4 bayt ELF magic
// içeren dosya ARTIK "ELF64" sayılmaz; EI_CLASS/EI_DATA okunmadan önce minimum
// header uzunluğu (e_ident + 16 + header) kontrol edilir. ELF32 Phdr p_flags
// doğru ofsetten (+24, +4 DEĞİL) okunur.
// ============================================================================
#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <cstring>
#include "../core/byteview.hpp"
#include "sig/sigengine.hpp"

namespace pfg {

struct ElfInfo {
    bool valid = false;
    bool is64 = false;
    bool isLE = true;
    uint16_t machine = 0;
    uint16_t type = 0;
    uint64_t entry = 0;
    bool hasInterp = false;          // PT_INTERP
    bool hasGNUStack = false;       // PT_GNU_STACK
    bool hasGNURelro = false;       // PT_GNU_RELRO
    bool gnuStackExec = false;      // PT_GNU_STACK W|X (packer göstergesi)
    bool sectionsCorrupt = false;   // [DZ-ELF3] bozuk çizelge (stripped ile karışmaz)
    bool phdrCorrupt = false;       // [DZ-ELF5] bozuk program header tablosu
    bool extNumbering = false;      // [DZ-ELF4] extended numbering kullanıldı (Shdr[0])
    struct Shdr { std::string name; uint64_t off = 0, size = 0; uint32_t type = 0; uint64_t flags = 0; };
    std::vector<Shdr> sections;
    std::string error;
};

enum class FileKind { UNKNOWN, PE, ELF, MACHO, FAT_MACHO, ZIP_APK, DEX, MSDOS, COM, LE_LX, PYC, OTHER };

struct FormatInfo {
    FileKind kind = FileKind::UNKNOWN;
    std::string desc;      // "PE32+", "ELF64 LE x86-64", "ZIP (APK)", "DEX 035" ...
    bool isPE = false, isELF = false, isMachO = false;
    bool pe32plus = false;
    uint16_t peMachine = 0;
};

inline FormatInfo detectFormat(const uint8_t* d, size_t n) {
    FormatInfo fi;
    if (n >= 2 && d[0] == 'M' && d[1] == 'Z') {
        // PE mi? (e_lfanew sınır kontrolü ile — ByteView)
        ByteView bv(d, n);
        if (n >= 0x40) {
            uint32_t e = bv.at32(0x3C);
            if (e >= 0x40 && bv.inBounds(e, 4) && d[e] == 'P' && d[e + 1] == 'E' &&
                d[e + 2] == 0 && d[e + 3] == 0) {
                fi.kind = FileKind::PE; fi.isPE = true;
                fi.peMachine = bv.at16(e + 4);
                uint16_t magic = bv.at16(e + 24);
                fi.pe32plus = (magic == 0x20B);
                fi.desc = fi.pe32plus ? "PE32+" : "PE32";
                if (fi.peMachine == 0x8664) fi.desc += " (x64)";
                else if (fi.peMachine == 0x14C) fi.desc += " (x86)";
                return fi;
            }
        }
        fi.kind = FileKind::MSDOS;
        fi.desc = "MS-DOS MZ";
        return fi;
    }
    if (n >= 4 && d[0] == 0x7F && d[1] == 'E' && d[2] == 'L' && d[3] == 'F') {
        fi.kind = FileKind::ELF; fi.isELF = true;
        // [C] DÜZELTME: sınıflandırma yalnız e_ident tamamen okunabiliyorsa yapılır.
        if (n < 16) { fi.desc = "ELF (kırık: e_ident bile yok)"; return fi; }
        fi.desc = (d[4] == 2) ? "ELF64" : (d[4] == 1) ? "ELF32" : "ELF (geçersiz EI_CLASS)";
        return fi;
    }
    if (n >= 4) {
        uint32_t m32 = (uint32_t)(d[0] | (d[1] << 8) | ((uint32_t)d[2] << 16) | ((uint32_t)d[3] << 24));
        if (m32 == 0xFEEDFACEu || m32 == 0xCEFAEDFEu || m32 == 0xFEEDFACEu) {
            fi.kind = FileKind::MACHO; fi.isMachO = true; fi.desc = "Mach-O 32";
            return fi;
        }
        if (m32 == 0xFEEDFACFu || m32 == 0xCFFAEDFEu) {
            fi.kind = FileKind::MACHO; fi.isMachO = true; fi.desc = "Mach-O 64";
            return fi;
        }
        if (m32 == 0xCAFEBABEu) {
            fi.kind = FileKind::FAT_MACHO; fi.isMachO = true; fi.desc = "Fat Mach-O";
            return fi;
        }
        // ZIP: yerel imza ya da EOCD (APK/JAR/zip)
        if (m32 == 0x04034b50u) { fi.kind = FileKind::ZIP_APK; fi.desc = "ZIP"; return fi; }
        ByteView bv(d, n);
        if (n >= 22) {
            for (size_t i = n - 22 + 1; i-- > 0; ) {
                if (bv.at32(i) == 0x06054b50u) { fi.kind = FileKind::ZIP_APK; fi.desc = "ZIP"; return fi; }
                if (n - i > 65536 + 22) break;
            }
        }
    }
    if (n >= 4 && d[0] == 'd' && d[1] == 'e' && d[2] == 'x' && d[3] == '\n') {
        fi.kind = FileKind::DEX;
        fi.desc = n >= 8 ? ("DEX " + std::string((const char*)d + 4, 3)) : "DEX";
        return fi;
    }
    if (n >= 2 && d[0] == 'L' && (d[1] == 'E' || d[1] == 'X')) {
        fi.kind = FileKind::LE_LX;
        fi.desc = (d[1] == 'E') ? "OS/2 LE (Linear EXE)" : "OS/2 LX";
        return fi;
    }
    if (n >= 4 && d[0] == 0x55 && d[1] == 0x50 && d[2] == 0x58 && (d[3] == 0x21 || d[3] == 0x30)) {
        fi.kind = FileKind::OTHER; fi.desc = "UPX kabuğu izi (UPX! sihri)";
        return fi;
    }
    if (n >= 2 && d[0] == 0x4D && d[1] == 0x5A) { fi.kind = FileKind::MSDOS; fi.desc = "MS-DOS"; return fi; }
    fi.kind = FileKind::UNKNOWN;
    fi.desc = "bilinmeyen";
    return fi;
}

// ---------------------------------------------------------------------------
// ELF ayrıştırıcı — SINIRLAR ÖNCE. [C] p_flags ofset düzeltmesiyle.
// ---------------------------------------------------------------------------
inline ElfInfo parseElf(const uint8_t* d, size_t n) {
    ElfInfo e;
    ByteView bv(d, n);
    // [C] magic'ten SONRA ilk gerçek kontrol: tam e_ident (16) + sınıf başlığı
    if (n < 16 || memcmp(d, "\x7f" "ELF", 4) != 0) { e.error = "ELF magic yok"; return e; }
    uint8_t cls = d[4], dat = d[5];
    if (cls != 1 && cls != 2) { e.error = "EI_CLASS gecersiz"; return e; }
    if (dat != 1 && dat != 2) { e.error = "EI_DATA gecersiz"; return e; }
    e.is64 = (cls == 2);
    e.isLE = (dat == 1);

    auto rd16 = [&](size_t o) -> uint16_t { uint16_t v; if (!bv.u16(o, v)) return 0;
        return e.isLE ? v : (uint16_t)((v >> 8) | (v << 8)); };
    auto rd32 = [&](size_t o) -> uint32_t { uint32_t v; if (!bv.u32(o, v)) return 0;
        return e.isLE ? v : __builtin_bswap32(v); };
    auto rd64 = [&](size_t o) -> uint64_t { uint64_t v; if (!bv.u64(o, v)) return 0;
        return e.isLE ? v : __builtin_bswap64(v); };

    // [DZ-ELF2] sınıf başlığı TOPLAM boyut: ELF64=64, ELF32=52 (e_ident DAHİL).
    // (v1.0.0 hatası: 16+eh isteniyordu → 16 bayt fazla gereklilik.)
    size_t eh = e.is64 ? 64 : 52;
    if (n < eh) { e.error = "ELF header eksik"; return e; }
    e.type = rd16(16);
    e.machine = rd16(18);
    e.entry = e.is64 ? rd64(24) : rd32(24);

    uint16_t phentsize = rd16(e.is64 ? 54 : 42);
    uint16_t phnum = rd16(e.is64 ? 56 : 44);
    uint64_t phoff = e.is64 ? rd64(32) : rd32(28);

    uint16_t shentsize = rd16(e.is64 ? 58 : 46);
    uint16_t shnum = rd16(e.is64 ? 60 : 48);
    uint16_t shstrndx = rd16(e.is64 ? 62 : 50);
    uint64_t shoff = e.is64 ? rd64(40) : rd32(32);

    // [DZ-ELF4] EXTENDED NUMBERING (ELF gABI §4-5): e_shnum==0 (shoff!=0) →
    // gerçek sayı Shdr[0].sh_size; e_shstrndx==SHN_XINDEX(0xFFFF) → Shdr[0].sh_link;
    // e_phnum==PN_XNUM(0xFFFF) → Shdr[0].sh_info. Burada ÇÖZÜLÜR (phdr döngüsünden önce),
    // çünkü PN_XNUM phnum'un kendisini etkiler.
    const size_t shdrMin = e.is64 ? 64 : 40;   // Elf64_Shdr=64B, Elf32_Shdr=40B
    const size_t phdrMin = e.is64 ? 56 : 32;   // Elf64_Phdr=56B, Elf32_Phdr=32B
    if (shnum == 0 && shoff != 0)          e.extNumbering = true;
    if (shstrndx == 0xFFFF)                 e.extNumbering = true;
    if (phnum == 0xFFFF)                    e.extNumbering = true;
    if (e.extNumbering) {
        // Shdr[0]'ı okuyabilmeliyiz: tablo konumu+boyut geçerli olmalı
        if (shoff == 0 || shoff >= n ||
            !bv.inBounds((size_t)shoff, shentsize < shdrMin ? shdrMin : shentsize)) {
            e.sectionsCorrupt = true;
            e.error = "extended numbering: Shdr[0] okunamiyor";
        } else {
            size_t s0 = (size_t)shoff;
            if (shnum == 0) {           // gerçek sayı → Shdr[0].sh_size
                uint64_t real = e.is64 ? rd64(s0 + 32) : rd32(s0 + 20);
                // çok büyük sayı = kurgu; tablo zaten dosyaya sığmaz
                if (real == 0 || real > 0xFFFFull) { e.sectionsCorrupt = true; e.error = "ext shnum==0 ama sh_size gecersiz"; }
                else shnum = (uint16_t)real;
            }
            if (shstrndx == 0xFFFF) {    // gerçek indeks → Shdr[0].sh_link
                uint32_t link = e.is64 ? rd32(s0 + 40) : rd32(s0 + 24);
                if (shnum == 0 || link >= shnum) { e.sectionsCorrupt = true; e.error = "SHN_XINDEX ama sh_link gecersiz"; }
                else shstrndx = (uint16_t)link;
            }
            if (phnum == 0xFFFF) {        // gerçek sayı → Shdr[0].sh_info
                uint32_t info = e.is64 ? rd32(s0 + 44) : rd32(s0 + 28);
                if (info == 0 || info > 0xFFFEu) { e.phdrCorrupt = true; e.error = "PN_XNUM ama sh_info gecersiz"; }
                else phnum = (uint16_t)info;
            }
        }
    }

    // [DZ-ELF5] program header sağlamlığı: phentsize biçime ait asgari boyuttan
    // küçükse phdr alanları (ör. p_flags @+24 ELF32) komşu kayıtlara taşar →
    // güvenilmez. Ayrıca phoff+phnum*phentsize TAŞMA-GÜVENLİ denetlenir.
    if (phnum && phoff) {
        if (phentsize < phdrMin) {
            e.phdrCorrupt = true;
            if (e.error.empty()) e.error = "e_phentsize phdr boyutundan kucuk";
        } else {
            uint64_t phEnd;
            if (!addOv((size_t)phoff, (size_t)((uint64_t)phnum * phentsize), phEnd) ||
                phEnd > (uint64_t)n) {
                e.phdrCorrupt = true;
                if (e.error.empty()) e.error = "phdr tablosu dosya disina tasiyor";
            }
        }
    }

    // program headers — PT_INTERP / PT_GNU_STACK / PT_GNU_RELRO
    if (phnum && !e.phdrCorrupt && phnum < 96 && phoff && phoff < n) {
        for (uint16_t i = 0; i < phnum; i++) {
            size_t o = (size_t)phoff + (size_t)phentsize * i;
            if (!bv.inBounds(o, (size_t)phentsize)) break;
            uint32_t ptype = rd32(o);
            if (ptype == 3) e.hasInterp = true;                       // PT_INTERP
            if (ptype == 0x6474E551u) {                                // PT_GNU_STACK
                e.hasGNUStack = true;
                // [C] DÜZELTME: p_flags phdr içinde tipten sonraki alan.
                // ELF32 phdr: type(4) offset(4) vaddr(4) paddr(4) filesz(4)
                //             memsz(4) flags(4) align(4) → flags @ +24
                // ELF64 phdr: type(4) flags(4) ... → flags @ +4
                uint32_t flags = e.is64 ? rd32(o + 4) : rd32(o + 24);
                e.gnuStackExec = (flags & 1) && (flags & 2);           // W|X
            }
            if (ptype == 0x6474E552u) e.hasGNURelro = true;             // PT_GNU_RELRO
        }
    }

    // section headers + isim tablosu
    // [DZ-ELF1] e_shstrndx 16-BİT alandır: ELF32 @50, ELF64 @62 (yukarıda okundu).
    // [DZ-ELF3] bozuk section tablosu algılama: shentsize beklenen minimumdan
    // küçükse veya tablo dosya dışına taşıyorsa çizelge güvenilmez sayılır.
    // (Stripped ELF — shnum=0, shoff=0 — GEÇERLİDİR; "bozuk" ile karıştırılmaz.)
    bool sectionsCorrupt = e.sectionsCorrupt;
    if ((shoff || shnum) && !sectionsCorrupt) {
        if (shnum && shentsize && shentsize < shdrMin) sectionsCorrupt = true;
        size_t tableEnd;
        if (shnum && !addOv((size_t)shoff, (size_t)shentsize * shnum, tableEnd))
            sectionsCorrupt = true;
        else if (shnum && tableEnd > n) sectionsCorrupt = true;
        if (shstrndx != 0xFFFF && shnum && shstrndx >= shnum) sectionsCorrupt = true;
        if (sectionsCorrupt && e.error.empty())
            e.error = "bozuk ELF section tablosu (shentsize/shnum/shstrndx tutarsiz)";
    }
    e.sectionsCorrupt = sectionsCorrupt;
    if (sectionsCorrupt) {
        // güvenilmez çizelge: bölüm listesi üretme (phdr bulguları geçerli kalır)
    } else if (shnum && shnum < 256 && shoff && shoff < n) {
        uint64_t strOff = 0, strSize = 0;
        if (shstrndx < shnum) {
            size_t so = (size_t)shoff + (size_t)shentsize * shstrndx;
            if (bv.inBounds(so, (size_t)shentsize)) {
                strOff = e.is64 ? rd64(so + 24) : rd32(so + 16);
                strSize = e.is64 ? rd64(so + 32) : rd32(so + 20);
            }
        }
        for (uint16_t i = 0; i < shnum; i++) {
            size_t o = (size_t)shoff + (size_t)shentsize * i;
            if (!bv.inBounds(o, (size_t)shentsize)) break;
            ElfInfo::Shdr s;
            uint32_t nm = rd32(o);
            s.type = rd32(o + 4);
            s.flags = e.is64 ? rd64(o + 8) : rd32(o + 8);
            s.off = e.is64 ? rd64(o + 24) : rd32(o + 16);
            s.size = e.is64 ? rd64(o + 32) : rd32(o + 20);
            if (strOff && nm < strSize && strOff + nm < n)
                bv.cstr((size_t)strOff + nm, 32, s.name);
            e.sections.push_back(std::move(s));
        }
    }
    e.valid = true;
    return e;
}

} // namespace pfg
