// ============================================================================
// PackerFinderGOD — pedetect/PeFile.cpp  (GÜVENLİ YENİDEN YAZIM)
// MVPALGORITHM PeFile.cpp'nin arayüz-koruyucu (drop-in) yeniden yazımı.
// Arayüz birebir korunur (TlsEngine/PackerDetect/CompilerDetect derlenir),
// uygulama TAMAMEN sınırlar-önce (bounds-before-read) ilkesiyle yazılır.
//
// DÜZELTİLEN HATALAR (denetim raporu madde numaralarıyla):
//  [A/D] e_lfanew taşması      : `e + 24 > n` → `!bv.inBounds(e,24)` (görünüm
//        e+24 toplamı 32-bit taşabilir; inBounds taşma-güvenli toplar)
//  [D]   opt header okuma      : sihir doğrulandıktan sonra TÜM alan erişimleri
//        inBounds ile; rvaAndSizes sınırı; data dizin bloğu bütünüyle kontrol
//  [v1.1.1/OH] optSize denetimi : SizeOfOptionalHeader sabit alan bloğunu
//        kapsamıyorsa (PE32 <96, PE32+ <112) PE RED; data dizinleri optSize
//        SINIRINA göre da kısıtlanır (bölüm tablosuyla örtüşme engeli)
//  [v1.1.1/ST] kesik bölüm tablosu: NumberOfSections adedinin TAMAMI çözüm-
//        lenemiyorsa PE RED (eski kod `break` ile kısmi listeye true dönerdi)
//        — unpack sonrası "geçerli PE" kanıtının güvenilirliği için kritik
//  [E]   PE32 import thunk     : girişte 8 bayt oku → is64 ? 8 : 4 (ofset/ordinal
//        bayrağı: PE32 0x80000000, PE32+ 0x8000000000000000)
//  [F]   TLS callbacks VA      : AddressOfCallBacks VA'dır → imageBase düşülür,
//        sonra rvaToOffset (DEV_PLUS parsers.cpp 307-309 hatasının doğru hali
//        burada TEK yetki olarak yaşar)
//  [D]   rvaToOffset SIZE_MAX   : arayanlar her dönüşü kontrol eder; bölüm
//        rawOffset+rawSize taşmaları 64-bit toplamla önlenir
//  [D]   export ordinal         : ordOff == SIZE_MAX / sınırlar kontrol edilir
//  [D]   debug dizini           : geçersiz ofset hesapları kullanılmaz
// ============================================================================
#include "pedetect/pe/PeFile.h"
#include <cstdio>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <algorithm>

namespace pedetect {

// ---- ham erişim yardımcıları (hepsi ByteView benzeri kontrolle) -----------
namespace {

struct V {
    const uint8_t* d; size_t n;
    bool ok(size_t off, size_t len) const {
        size_t end;
        if (off > n || len > n - off) return false;
        (void)end;
        return off + len <= n;   // taşma imkânsız: yukarıda kalan kontrol edildi
    }
    uint8_t  u8 (size_t o) const { return ok(o,1) ? d[o] : 0; }
    uint16_t u16(size_t o) const { return ok(o,2) ? (uint16_t)(d[o] | (d[o+1] << 8)) : 0; }
    uint32_t u32(size_t o) const { return ok(o,4) ? (uint32_t)(d[o] | (d[o+1] << 8) | ((uint32_t)d[o+2] << 16) | ((uint32_t)d[o+3] << 24)) : 0; }
    uint64_t u64(size_t o) const {
        if (!ok(o,8)) return 0;
        uint32_t lo = u32(o), hi = u32(o + 4);
        return ((uint64_t)hi << 32) | lo;
    }
};

} // namespace

double shannonEntropy(const uint8_t* p, size_t len, size_t sampleStep) {
    if (!len) return 0.0;
    unsigned cnt[256] = {0};
    size_t total = 0;
    for (size_t i = 0; i < len; i += sampleStep) { cnt[p[i]]++; total++; }
    double H = 0;
    for (unsigned i = 0; i < 256; i++) {
        if (!cnt[i]) continue;
        double pr = (double)cnt[i] / (double)total;
        H -= pr * std::log2(pr);
    }
    return H;
}

std::string asciiMachineName(uint16_t m) {
    switch (m) {
        case 0x014C: return "x86 (i386)";
        case 0x8664: return "x64 (AMD64)";
        case 0x01C0: return "ARM";
        case 0xAA64: return "ARM64";
        case 0x01C4: return "ARMNT";
        case 0xEBC:  return "EFI byte code";
        case 0x5032: return "RISC-V 32";
        case 0x5064: return "RISC-V 64";
        default:     return "?";
    }
}

std::string asciiSubsystemName(uint16_t s) {
    switch (s) {
        case 1:  return "Native";
        case 2:  return "Windows GUI";
        case 3:  return "Windows CUI";
        case 5:  return "OS/2 CUI";
        case 7:  return "POSIX CUI";
        case 9:  return "Windows CE GUI";
        case 10: return "EFI application";
        case 16: return "Windows boot";
        default: return "?";
    }
}

bool PeInfo::loadFromFile(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return false; }
    buf_.resize((size_t)n);
    size_t rd = n ? fread(buf_.data(), 1, (size_t)n, f) : 0;
    fclose(f);
    return rd == (size_t)n;
}

bool PeInfo::readAt(size_t off, size_t count, void* out) const {
    if (off > buf_.size() || count > buf_.size() - off) return false;
    memcpy(out, buf_.data() + off, count);
    return true;
}

std::string PeInfo::readCString(size_t off, size_t maxLen) const {
    std::string s;
    if (off >= buf_.size()) return s;
    size_t end = std::min(buf_.size(), off + (maxLen ? maxLen : 512));
    for (size_t i = off; i < end; i++) {
        uint8_t c = buf_[i];
        if (!c) break;
        s.push_back((char)c);
    }
    return s;
}

size_t PeInfo::rvaToOffset(uint64_t rva) const {
    for (const auto& s : sections) {
        uint64_t span = s.virtualSize ? s.virtualSize : s.rawSize;
        if (span == 0) continue;
        if (rva >= s.rva && rva < s.rva + span) {
            uint64_t delta = rva - s.rva;
            if (delta >= s.rawSize) return SIZE_MAX;    // ham veri yok (BSS benzeri)
            uint64_t off = (uint64_t)s.rawOffset + delta;
            if (off >= buf_.size()) return SIZE_MAX;
            return (size_t)off;
        }
    }
    if (rva < sizeOfHeaders && rva < buf_.size()) return (size_t)rva;   // başlık bölgesi
    return SIZE_MAX;
}

bool PeInfo::loadAndParse(const std::string& path) {
    if (!loadFromFile(path)) return false;
    return parse();
}

bool PeInfo::parse() {
    sections.clear(); imports.clear(); exports.clear(); richEntries.clear();
    debugEntries.clear(); resources = ResourceStats(); loadConfig = LoadConfigInfo();
    tls = TlsInfo(); pdbPath.clear(); fpoRecordCount = -1;
    overlayOffset = overlaySize = 0; authenticodeSigned = false; certTableSize = 0;
    sectionsTruncated = false;

    fileSize = buf_.size();
    V v{buf_.data(), buf_.size()};
    if (v.n < 0x40) return false;
    if (v.u8(0) != 'M' || v.u8(1) != 'Z') { isDos = true; return false; }
    isDos = true;

    // [A] e_lfanew: KONTROL ÖNCE, okuma sonra (önceki kodda `e + 24 > n`
    // 32-bit toplama taşabilirdi → saldırgan e_lfanew=0xFFFFFFF0 ile kontrolü
    // atlatıp dosya dışına okutabilirdi; ASAN bunu doğruladı)
    uint32_t e_lfanew = v.u32(0x3C);
    if (e_lfanew < 0x40) return false;
    if (e_lfanew + 4 > v.n || e_lfanew > v.n - 4) return false;
    if (v.u8(e_lfanew) != 'P' || v.u8(e_lfanew + 1) != 'E' ||
        v.u8(e_lfanew + 2) != 0 || v.u8(e_lfanew + 3) != 0) return false;

    isPe = true;
    machine           = v.u16(e_lfanew + 4);
    numberOfSections  = v.u16(e_lfanew + 6);
    timeStamp         = v.u32(e_lfanew + 8);
    characteristics   = v.u16(e_lfanew + 22);
    uint16_t optSize  = v.u16(e_lfanew + 20);
    size_t opt        = (size_t)e_lfanew + 24;
    if ((uint64_t)opt + optSize > v.n) { isPe = false; return false; }   // opt bloğu sığmalı
    if (numberOfSections > 96) { isPe = false; return false; }

    uint16_t magic = v.u16(opt);
    if (magic != 0x10B && magic != 0x20B) { isPe = false; return false; }
    isPE32Plus = (magic == 0x20B);

    // [v1.1.1/OH] SizeOfOptionalHeader, okunan TÜM sabit alanları kapsamalı.
    // PE32 sabit bölüm Magic..NumberOfRvaAndSizes = 96 bayt; PE32+ = 112 bayt.
    // optSize=2 gibi kurgu başlıklarda eski kod EP/imageBase/subsystem'ı başlık
    // DIŞINDAN (bölüm verisinden) okuyordu → "parse OK" üretiyordu. Artık RED.
    const size_t optFixed = isPE32Plus ? 112 : 96;
    if (optSize < optFixed) { isPe = false; return false; }

    entryPointRva  = v.u32(opt + 16);
    imageBase       = isPE32Plus ? v.u64(opt + 24) : v.u32(opt + 28);
    sizeOfImage     = v.u32(opt + 56);
    sizeOfHeaders   = v.u32(opt + 60);
    subsystem       = v.u16(opt + 68);
    dllCharacteristics = v.u16(opt + 70);
    sectionAlignment   = v.u32(opt + 32);
    fileAlignment      = v.u32(opt + 36);
    linkerMajor        = v.u8(opt + 2);
    linkerMinor        = v.u8(opt + 3);

    size_t ddOff = isPE32Plus ? opt + 112 : opt + 96;
    numberOfRvaAndSizes = v.u32(ddOff - 4);
    if (numberOfRvaAndSizes > 16) numberOfRvaAndSizes = 16;
    // [v1.1.1/OH] data dizinleri SizeOfOptionalHeader SINIRINI aşamaz (spec:
    // bölüm tablosu opt+optSize'tan başlar; ötesi başlık DEĞİL, bölümdür)
    if (optSize >= optFixed && 8ull * numberOfRvaAndSizes > optSize - optFixed)
        numberOfRvaAndSizes = (uint32_t)((optSize - optFixed) / 8);
    // [D] data dizin bloğunun TAMAMI görünümde mi (tek tek değil blok bütünü)
    if ((uint64_t)ddOff + 8ull * 16 > v.n) {
        // kırpılmış dosya: yalnız sığan sayıyı oku
        size_t sif = (v.n > ddOff) ? (v.n - ddOff) / 8 : 0;
        if (sif > 16) sif = 16;
        numberOfRvaAndSizes = (uint32_t)sif;
    }
    for (uint32_t i = 0; i < numberOfRvaAndSizes; i++) {
        dirRVA[i] = v.u32(ddOff + 8 * i);
        dirSize[i] = v.u32(ddOff + 8 * i + 4);
    }

    machineName    = asciiMachineName(machine);
    subsystemName   = asciiSubsystemName(subsystem);

    // ---- bölümler ------------------------------------------------------------
    size_t secOff = opt + optSize;
    uint16_t sectionsParsed = 0;
    for (uint16_t i = 0; i < numberOfSections; i++) {
        size_t o = secOff + 40ull * i;
        if ((uint64_t)o + 40 > v.n) break;
        sectionsParsed++;
        SectionInfo s;
        char nb[9] = {0};
        for (int k = 0; k < 8; k++) nb[k] = (char)v.u8(o + k);
        s.name = nb;
        s.virtualSize    = v.u32(o + 8);
        s.rva             = v.u32(o + 12);
        s.rawSize         = v.u32(o + 16);
        s.rawOffset       = v.u32(o + 20);
        s.characteristics = v.u32(o + 36);
        // [D] rawOffset+rawSize 32-bit taşabilir → 64-bit kontrol
        uint64_t rawEnd = (uint64_t)s.rawOffset + s.rawSize;
        if (s.rawOffset >= v.n) { s.rawSize = 0; }
        else if (rawEnd > v.n)  s.rawSize = (uint32_t)(v.n - s.rawOffset);
        if (s.rawSize)
            s.entropy = shannonEntropy(buf_.data() + s.rawOffset, s.rawSize);
        sections.push_back(std::move(s));
    }
    // [v1.1.1/ST] NumberOfSections ile ÇÖZÜMLENEN sayı eşleşmeli: tablo kesikse
    // (1 bölüm bildirir ama 0 başlık sığar) PE "geçerli" sayılamaz. Windows
    // yükleyicisi de tam tablo ister. Kısmi listeye true dönmek unpack-sonrası
    // doğrulamada "PE parse OK" üretirdi — denetim raporu 6.4/D maddesi.
    if (sectionsParsed != numberOfSections) {
        sectionsTruncated = (sectionsParsed < numberOfSections);
        isPe = false;
        return false;
    }

    // ---- overlay / imza -------------------------------------------------------
    {
        uint64_t maxRaw = 0;
        for (const auto& s : sections)
            maxRaw = std::max(maxRaw, (uint64_t)s.rawOffset + s.rawSize);
        maxRaw = std::max<uint64_t>(maxRaw, sizeOfHeaders);
        if (maxRaw < buf_.size()) { overlayOffset = maxRaw; overlaySize = buf_.size() - maxRaw; }
    }
    if (dirRVA[DD_SECURITY] && dirSize[DD_SECURITY]) {
        authenticodeSigned = true;
        certTableSize = dirSize[DD_SECURITY];
    }

    // ---- Rich header ----------------------------------------------------------
    {
        // DANS sentinel: e_lfanew'den geriye "Rich" + key; "DanS" başlangıcı
        uint32_t key = 0;
        size_t richOff = (size_t)-1;
        for (size_t o = 0; o + 16 <= (size_t)e_lfanew; o += 4) {
            if (v.u32(o) == 0x68636952 /*"Rich"*/) {          // "Rich" LE
                richOff = o;
                key = v.u32(o + 4);
                break;
            }
        }
        if (richOff != (size_t)-1) {
            // DanS'i bul: key ile XOR'lu "DanS" = 0x536E6144 ^ key
            uint32_t dansXor = 0x536E6144u ^ key;
            for (size_t o = 0; o + 8 <= richOff; o += 4) {
                if (v.u32(o) == dansXor) {
                    dansOffset = (uint32_t)o;
                    hasRich = true;
                    break;
                }
            }
            if (hasRich) {
                for (size_t o = dansOffset + 16; o + 8 <= richOff; o += 8) {
                    uint32_t pid = v.u32(o) ^ key;
                    uint32_t cnt = v.u32(o + 4) ^ key;
                    if (!(pid >> 16)) break;                    // sonlandırıcı sıfır
                    RichEntry re;
                    re.prodId = pid >> 16;
                    re.build  = pid & 0xFFFF;
                    re.count  = cnt;
                    richEntries.push_back(re);
                }
                richKey = key;
            }
        }
    }

    // ---- import tablosu ([E] PE32 4 bayt / PE32+ 8 bayt thunk) --------------
    if (dirRVA[DD_IMPORT]) {
        size_t dOff = rvaToOffset(dirRVA[DD_IMPORT]);
        if (dOff != SIZE_MAX) {
            for (uint32_t i = 0; i < 4096; i++) {
                size_t o = dOff + 20ull * i;
                if (o + 20 > v.n) break;                        // [E] her descriptor yeniden kontrol
                uint32_t oftRva = v.u32(o + 0);
                uint32_t nameRva = v.u32(o + 12);
                uint32_t ftRva = v.u32(o + 16);
                if (!oftRva && !nameRva && !ftRva) break;       // boş descriptor dizisi sonu
                size_t no = rvaToOffset(nameRva);
                ImportInfo ii;
                if (no != SIZE_MAX) {
                    ii.dll = readCString(no, 256);
                    for (auto& c : ii.dll) if (c >= 'a' && c <= 'z') c = (char)(c - 32);
                } else ii.dll = "?";
                size_t tOff = rvaToOffset(oftRva ? oftRva : ftRva);
                if (tOff != SIZE_MAX) {
                    const uint32_t TW = isPE32Plus ? 8 : 4;     // [E] DÜZELTME: genişlik biçime göre
                    const uint64_t ORD_FLAG = isPE32Plus ? 0x8000000000000000ull : 0x80000000u;
                    for (uint32_t k = 0; k < 8192; k++) {
                        size_t to = (size_t)tOff + (uint64_t)TW * k;
                        uint64_t val = isPE32Plus ? v.u64(to) : v.u32(to);
                        if (!val) break;
                        if (val & ORD_FLAG) continue;           // ordinal → ad yok
                        size_t fo = rvaToOffset(val);
                        if (fo == SIZE_MAX || fo + 2 > v.n) continue;
                        std::string fn = readCString(fo + 2, 256);   // hint/2 bayt atlama
                        if (!fn.empty()) ii.functions.push_back(std::move(fn));
                    }
                }
                imports.push_back(std::move(ii));
            }
        }
    }

    // ---- export tablosu ([D] ordOff kontrolü) --------------------------------
    if (dirRVA[DD_EXPORT]) {
        size_t eo = rvaToOffset(dirRVA[DD_EXPORT]);
        if (eo != SIZE_MAX && eo + 40 <= v.n) {
            uint32_t nameRva = v.u32(eo + 12);
            uint32_t nn = v.u32(eo + 24);
            uint32_t afRva = v.u32(eo + 28);
            uint32_t anRva = v.u32(eo + 32);
            uint32_t aoRva = v.u32(eo + 36);
            size_t no = rvaToOffset(nameRva);
            if (no != SIZE_MAX) exportModuleName = readCString(no, 256);
            size_t namesOff = rvaToOffset(anRva);
            size_t ordOff = rvaToOffset(aoRva);                  // [D] SIZE_MAX kontrolü
            size_t fnsOff = rvaToOffset(afRva);
            if (namesOff != SIZE_MAX && ordOff != SIZE_MAX && nn && nn < 8192) {
                for (uint32_t i = 0; i < nn; i++) {
                    if ((uint64_t)namesOff + 4ull * (i + 1) > v.n) break;
                    if ((uint64_t)ordOff + 2ull * (i + 1) > v.n) break;
                    uint32_t nrva = v.u32(namesOff + 4ull * i);
                    uint16_t ord = v.u16(ordOff + 2ull * i);
                    size_t o2 = rvaToOffset(nrva);
                    if (o2 == SIZE_MAX) continue;
                    ExportInfo ex;
                    ex.name = readCString(o2, 512);
                    ex.ordinal = ord;
                    if (fnsOff != SIZE_MAX && (uint64_t)fnsOff + 4ull * (ord + 1) <= v.n)
                        ex.rva = v.u32(fnsOff + 4ull * ord);
                    // forwarder: RVA export aralığına düşüyorsa ileri götürme
                    if (ex.rva >= dirRVA[DD_EXPORT] &&
                        ex.rva < dirRVA[DD_EXPORT] + (uint64_t)dirSize[DD_EXPORT]) {
                        size_t fo = rvaToOffset(ex.rva);
                        if (fo != SIZE_MAX) ex.forwarder = readCString(fo, 256);
                    }
                    exports.push_back(std::move(ex));
                }
            }
        }
    }

    // ---- debug/PDB ([D] geçersiz ofset hesapları kullanılmaz) ---------------
    if (dirRVA[DD_DEBUG]) {
        size_t dOff = rvaToOffset(dirRVA[DD_DEBUG]);
        if (dOff != SIZE_MAX) {
            uint32_t cnt = dirSize[DD_DEBUG] / 28;
            if (cnt > 256) cnt = 256;
            for (uint32_t i = 0; i < cnt; i++) {
                size_t o = dOff + 28ull * i;
                if (o + 28 > v.n) break;
                uint32_t type = v.u32(o + 12);
                uint32_t sz = v.u32(o + 16);
                uint32_t ptr = v.u32(o + 24);
                DebugEntryInfo de;
                de.type = type; de.size = sz;
                if (type == 2 /*CODEVIEW*/) {
                    size_t po = rvaToOffset(ptr);
                    if (po != SIZE_MAX && po + 8 <= v.n) {
                        if (v.u32(po) == 0x53445252 /*RSDS*/) {  // "RSDS"
                            de.typeName = "RSDS";
                            pdbPath = readCString(po + 24, 512);
                            de.detail = pdbPath;
                        } else if (v.u32(po) == 0x30304E42 /*NB10*/) {
                            de.typeName = "NB10";
                            de.detail = readCString(po + 16, 512);
                        }
                    }
                }
                debugEntries.push_back(std::move(de));
            }
        }
    }

    // ---- load config ---------------------------------------------------------
    if (dirRVA[DD_LOAD_CONFIG]) {
        size_t co = rvaToOffset(dirRVA[DD_LOAD_CONFIG]);
        if (co != SIZE_MAX) {
            uint32_t lcs = v.u32(co);
            if (lcs && lcs <= dirSize[DD_LOAD_CONFIG]) {
                loadConfig.valid = true;
                loadConfig.size = lcs;
                size_t need = isPE32Plus ? 112 : 72;   // cookie'yi kapsayan asgari blok
                if (co + need <= v.n) {
                    loadConfig.securityCookie = isPE32Plus ? v.u64(co + 60) : v.u32(co + 48);
                    if (isPE32Plus && lcs >= 128) {
                        loadConfig.guardCFCheckFunctionPointer = v.u64(co + 112);
                        loadConfig.guardCFFunctionTable = v.u64(co + 120);
                        loadConfig.guardCFFunctionCount = v.u64(co + 128);
                        loadConfig.hasCFGTable = loadConfig.guardCFFunctionCount > 0;
                    }
                }
            }
        }
    }

    // ---- TLS ([F] AddressOfCallBacks VA'dır: imageBase DÜŞÜLÜR) ------------
    if (dirRVA[DD_TLS]) {
        size_t to = rvaToOffset(dirRVA[DD_TLS]);
        if (to != SIZE_MAX) {
            tls.present = true;
            size_t need = isPE32Plus ? 40 : 24;
            if (to + need <= v.n) {
                uint64_t cbva = isPE32Plus ? v.u64(to + 24) : v.u32(to + 12);
                uint64_t cbRva = (cbva >= imageBase) ? cbva - imageBase : cbva;   // [F] VA→RVA
                tls.callbacksVA = cbva;
                size_t cbo = rvaToOffset(cbRva);
                if (cbo != SIZE_MAX) {
                    const uint32_t TW = isPE32Plus ? 8 : 4;
                    for (uint32_t i = 0; i < 64; i++) {
                        size_t oo = cbo + (uint64_t)TW * i;
                        uint64_t cv = isPE32Plus ? v.u64(oo) : v.u32(oo);
                        if (!cv) break;
                        tls.callbackCount++;
                    }
                }
            }
        }
    }

    return true;
}

} // namespace pedetect
