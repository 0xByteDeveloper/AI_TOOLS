#include "heuristics.hpp"
#include <cstdio>
#include <cstring>
#include <set>

namespace thanos {

// ileri bildirim (aşağıda tanım)
static bool lfanewStubAnomaly(const BinaryInfo& bin);

// ----------------------------------------------------------------------------
// Bölüm adı → packer ailesi sözlüğü — THANOS+ v2
// BİRLİŞİM: PyPackerDetect (75 girişin tamamı) + pe-anomaly (30) + hesh-coder
// (76 satır) + neoz section_db (48 kural) + Spinel + DIE InterestingThings
// (XVolkolak/BoxedApp/SecuROM/obfus_h/SoftComp/XPack) + binscope
// v2 DÜZELTME: karşılaştırma BÜYÜK/küçük harf duyarsız (v1 duyarlıydı —
// 54 gerçek ad kaçırıyordu). Spinel '.vmp'+digit kuralı doğru uygulandı
// (v1 off-by-one'dan .vmp0/.vmp1/.vmp2 HİÇ eşleşmiyordu).
// ----------------------------------------------------------------------------
static const struct { const char* section; const char* family; bool prefix; bool digit; } PACKER_SECTIONS[] = {
    // exact eşleşmeler (küçük harfe indirgenerek karşılaştırılır)
    {".aspack", "ASPack", false, false}, {".adata", "ASPack", false, false}, {".aspack2", "ASPack", false, false},
    {"aspack", "ASPack", true, false},
    {"upx0", "UPX", true, false}, {"upx1", "UPX", true, false}, {"upx2", "UPX", true, false},
    {"upx!", "UPX", true, false}, {"_upx", "UPX", true, false}, {"__upx", "UPX", true, false},
    {".themida", "Themida", false, false}, {"themida", "Themida", true, false},
    {".boot", "Themida", false, false},
    {"winlicen", "WinLicense", true, false}, {".winlice", "WinLicense", true, false},
    {".enigma1", "Enigma Protector", false, false}, {".enigma2", "Enigma Protector", false, false},
    {".enigma", "Enigma Protector", true, false},
    {".mpress1", "MPRESS", false, false}, {".mpress2", "MPRESS", false, false}, {".mpress", "MPRESS", true, false},
    {"pec2to", "PECompact", false, false}, {"pecompact2", "PECompact", false, false},
    {"pec2", "PECompact", true, false}, {"pec1", "PECompact", false, false},
    {"pec2mo", "PECompact", false, false}, {".pec", "PECompact", true, false},
    {".nsp0", "NSPack", false, false}, {".nsp1", "NSPack", false, false}, {".nsp2", "NSPack", false, false},
    {"nsp0", "NSPack", true, false}, {"nsp1", "NSPack", true, false}, {"nsp2", "NSPack", true, false},
    {".nsp", "NSPack", true, false}, {"nspack", "NSPack", true, false},
    {".neolite", "NeoLite", false, false}, {".neolit", "NeoLite", true, false},
    {".petite", "Petite", false, false}, {"petite", "Petite", true, false},
    {"fsg!", "FSG", true, false}, {"fsg", "FSG", true, false},
    {"mew", "MEW", true, false}, {".mew0", "MEW", false, false}, {".mew1", "MEW", false, false},
    {".rlpack", "RLPack", false, false}, {".packed", "RLPack", false, false},
    {"!epack", "EPack", true, false}, {"epack", "EPack", true, false},
    {"kkrunchy", "kkrunchy", true, false},
    {".perplex", "Perplex", true, false},
    {"peshield", "PEShield", true, false}, {".peshield", "PEShield", true, false},
    {"procrypt", "ProCrypt", true, false},
    {".seau", "SeauSFX", true, false},
    {".sforce", "StarForce", true, false}, {".sforce3", "StarForce", true, false}, {".securom", "SecuROM", false, false},
    {".svkp", "SVKP", true, false}, {"svkp", "SVKP", true, false},
    {".taz", "PESpin", true, false},
    {".tsuarch", "TSULoader", true, false}, {".tsustub", "TSULoader", true, false},
    {".tsu", "TSULoader", true, false}, {".tsuarez", "TSULoader", false, false}, {".stub", "Unknown Packer", true, false},
    {".upack", "Upack", true, false}, {"upack", "Upack", true, false},
    {".bydwing", "Upack", true, false},
    {"vprotect", "VProtect", true, false},
    {".wwpack", "WWPack", true, false}, {".wwp32", "WWPack32", true, false},
    {".yp", "Y0da", true, false}, {".y0da", "Y0da", true, false}, {"yc", "Yoda Crypter", false, false},
    {"_winzip_", "WinZip SFX", true, false},
    {".rmnet", "Ramnit (malware)", true, false},
    {".ccg", "CCG", true, false},
    {".boom", "Boom", true, false},
    {".charmve", "PIN tool", true, false}, {".pinclie", "PIN tool", true, false}, {".winapi", "PIN tool", true, false},
    {"bitarts", "Crunch", true, false},
    {"dastub", "DAStub", true, false}, {".dastub", "DAStub", true, false},
    {".gentee", "Gentee Installer", true, false},
    {".mackt", "ImpRec", true, false},
    {".maskpe", "MaskPE", true, false},
    {"pebundle", "PEBundle", true, false},
    {"pepack!!", "PEPack", true, false},
    {"pelocknt", "PELock", true, false}, {".pelock", "PELock", true, false},
    {".obsidium", "Obsidium", true, false}, {"obsidium", "Obsidium", true, false},
    {".pklstb", "PkList", true, false},
    {".xscript", "XScript", true, false},
    {"rcryptor", "RPCrypt", true, false}, {".rpcrypt", "RPCrypt", true, false},
    {".spack", "Simple Pack", true, false},
    {".xvlk", "XVolkolak", false, false},                       // DIE InterestingThings
    {".bxpck", "BoxedApp", true, false},                         // DIE InterestingThings
    {".obfh", "obfus.h", true, false},                           // DIE InterestingThings
    {"softcomp", "Software Compress", true, false},              // DIE InterestingThings
    {".xpack", "XPack", true, false},                            // DIE InterestingThings
    {".confuser", "ConfuserEx", true, false},                    // neoz
    {".netshrink", ".netshrink", true, false},                   // neoz
    {"lzma", "LZMA SFX", true, false},                           // neoz
    {".obsidium", "Obsidium", true, false},
    // ELF/Mach-O tarafı (Spinel + binscope)
    {"__upx", "UPX", true, false}, {"__packed", "Unknown Packer", true, false},
    {"__text", "Mach-O (normal)", false, false},  // beyaz listeye düşen normal ad — atlanır
};

// İyi-niyetli bölüm adları (PyPackerDetect 86 beyaz liste + ELF/Mach-O yaygınları)
static bool isWhitelistedSection(const std::string& n0) {
    std::string n = toLower(n0);
    static const char* W[] = {
        ".00cfg",".arch",".autoload_text",".bindat",".bootdat",".bss",".buildid",".clr_uef",
        ".code",".cormeta",".complua",".crt",".cygwin_dll_common",".data",".data1",".data2",
        ".data3",".debug",".debug$f",".debug$p",".debug$s",".debug$t",".drectve",".didat",".didata",
        ".edata",".eh_fram",".export",".fasm",".flat",".gfids",".giats",".gljmp",".glue_7t",".glue_7",
        ".idata",".idlsym",".impdata",".itext",".ndata",".orpc",".pdata",".reloc",".rodata",".rsrc",
        ".sbss",".script",".shared",".sdata",".srdata",".stab",".stabstr",".sxdata",".text",".text0",
        ".text1",".text2",".text3",".textbss",".tls",".tls$",".udata",".vsdata",".xdata",".wixburn",
        ".wpp_sf","bss","code","data","dgroup","edata","idata","init","minatl","page","rdata","sdata",
        "shared","testdata","text","nv_fatb","nv_fatbi",
        // neoz STANDARD_SECTIONS (VMP3 sezgiseli muafiyeti — tamamı)
        ".qtmetad",".eh_fr",".init",".fini",".retplne",".voltbl",
        // ELF yaygınları
        ".text",".rodata",".data.rel.ro",".tdata",".tbss",".plt",".got",".got.plt",
        ".dynamic",".dynstr",".dynsym",".interp",".hash",".gnu.hash",".symtab",".strtab",".shstrtab",
        ".comment",".note",".note.gnu.property",".note.abi-tag",".eh_frame",".eh_frame_hdr",".gcc_except_table",
        ".init_array",".fini_array",".rela.dyn",".rela.plt",".rel.dyn",".rel.plt",".gnu.version",
        ".gnu.version_r",".plt.got",".plt.sec",".riscv.attributes","pt_load",
        // Mach-O
        "__text","__data","__data_const","__objc","__link_edit","__import","__text_exec","__auth",
        "__auth_const","__objc_const","__objc_catlist","__objc_classlist","__objc_imageinfo","__cstring",
        "__const","__unwind_info","__symbol_table","__module_info","__program_vars","__libc","__all_image_info",
    };
    for (const char* w : W) if (n == w) return true;
    if (n.rfind(".debug", 0) == 0) return true;
    if (n.rfind(".note", 0) == 0) return true;
    if (n.rfind(".gnu", 0) == 0) return true;
    if (n.rfind(".rela", 0) == 0) return true;
    if (n.rfind(".rel.", 0) == 0) return true;
    if (n.rfind(".zdebug", 0) == 0) return true;
    if (n.rfind("__objc", 0) == 0) return true;
    if (n.rfind("__swift", 0) == 0) return true;
    // MinGW ölü bölümleri: "/4", "/29", "/41"...
    if (n.size() >= 2 && n[0] == '/' && n.find_first_not_of("0123456789", 1) == std::string::npos) return true;
    return false;
}

// v2: küçük-harf duyarsız aile bulma + Spinel '.vmp'+digit kuralı doğru uygulama
static std::string findFamilyBySection(const std::string& name0) {
    std::string name = toLower(name0);
    // Spinel kuralı: ".vmp" öneki + name[4] rakam → VMProtect (.vmp0..9, .vmpx HAYIR)
    if (name.size() > 4 && name.compare(0, 4, ".vmp") == 0 && name[4] >= '0' && name[4] <= '9')
        return "VMProtect";
    for (const auto& e : PACKER_SECTIONS) {
        std::string needle = toLower(e.section);
        if (needle == "__text") continue;              // yer tutucu
        if (e.prefix) {
            size_t p = name.find(needle);
            if (p != std::string::npos) return e.family;
        } else if (name == needle) return e.family;
    }
    return "";
}

// ----------------------------------------------------------------------------
// THANOS+ v2: API kombinasyonları (binscope analyzer.rs — 5 set, birebir)
// ----------------------------------------------------------------------------
struct ApiCombo {
    const char* name;
    const char* severity;   // "critical" | "high" | "medium"
    const char* apis[6];    // NULL ile sonlanır — hepsi mevcut olmalı
    const char* src;
};
static const ApiCombo API_COMBOS[] = {
    {"injector", "critical", {"VirtualAlloc", "WriteProcessMemory", "CreateRemoteThread", nullptr},
     "binscope: klasik uzak-iplik enjeksiyon zinciri"},
    {"shellcode_loader", "high", {"VirtualAlloc", "VirtualProtect", "CreateThread", nullptr},
     "binscope: RWX tahsis + iş parçacığı başlatma"},
    {"process_hollowing", "critical", {"NtUnmapViewOfSection", "WriteProcessMemory", "SetThreadContext", "ResumeThread", nullptr},
     "binscope: process hollowing API seti"},
    {"credential_dumping", "high", {"OpenProcess", "MiniDumpWriteDump", nullptr},
     "binscope: LSASS erişim/döküm iş akışı"},
    {"dynamic_resolution", "medium", {"LoadLibraryA", "GetProcAddress", nullptr},
     "binscope: çalışma-zamanı API çözümlemesi (kaçınma)"},
};

static bool hasImport(const BinaryInfo& bin, const char* api) {
    for (const auto& d : bin.imports)
        for (const auto& f : d.funcs)
            if (f == api) return true;
    return false;
}

// ----------------------------------------------------------------------------
// THANOS+ v2: tam-dosya ASCII packer işaretleri (binscope detect_packers — 10)
// ----------------------------------------------------------------------------
static const struct { const char* marker; const char* family; } ASCII_MARKERS[] = {
    {"UPX!", "UPX"}, {"UPX0", "UPX"}, {"UPX1", "UPX"},
    {"MPRESS1", "MPRESS"}, {"MPRESS2", "MPRESS"},
    {"Themida", "Themida"}, {"Petite", "Petite"}, {"ASPack", "ASPack"},
    {"kkrunchy", "kkrunchy"}, {"PEC2", "PECompact"},
};

EngineResult HeuristicsEngine::run(const BinaryInfo& bin) {
    EngineResult r;
    r.stone = 'H';
    r.key = "heuristics";
    r.name = "H — Heuristik Yapı Analizi";
    double t0 = nowMs();
    int score = 0;
    auto add = [&](const char* id, const char* title, std::string detail, Sev sev, std::string fam = "", const char* src = "") {
        r.findings.push_back({id, title, detail, sev, fam, src});
        score += sev == Sev::CRITICAL ? 30 : sev == Sev::HIGH ? 20 : sev == Sev::MEDIUM ? 10 : 4;
    };

    if (bin.isPE) {
        // ---- THANOS+ v2: PE başlık anomalileri (DosX DiE_EnhancedHeuristics) ----
        if (bin.sizeOfOptHeader == 0)
            add("H.ZERO_OPT_SIZE", "OptionalHeader boyutu sıfır", "gerçek PE'de imkânsız", Sev::HIGH, "", "DIE-DosX");
        if (!bin.isDLL && bin.imageBase != 0x400000 && bin.imageBase != 0x10000000 &&
            bin.imageBase != 0x10000 && bin.imageBase != 0x1000000 &&
            bin.imageBase != 0x140000000ull && (bin.imageBase % 0x10000) != 0)
            add("H.SUSPICIOUS_BASE", "Şüpheli ImageBase", "0x" + [&]{ char b[32]; snprintf(b,32,"%llx",(unsigned long long)bin.imageBase); return std::string(b);}() + " — standart dışı/hizalanmamış", Sev::LOW, "", "DIE-DosX");
        if (bin.sizeOfImage && bin.entryRva >= bin.sizeOfImage)
            add("H.EP_BEYOND_IMAGE", "EP SizeOfImage dışında", "bozuk/kurcalanmış başlık", Sev::HIGH, "", "DIE-DosX");
        if (bin.sectionAlignment && bin.fileAlignment && bin.sectionAlignment < bin.fileAlignment)
            add("H.BAD_ALIGN", "SectionAlignment < FileAlignment", "geçersiz hizalama", Sev::MEDIUM, "", "DIE-DosX");
        if (bin.fileAlignment && bin.fileAlignment < 0x200 && bin.fileAlignment != bin.sectionAlignment)
            add("H.TINY_ALIGN", "Aşırı küçük FileAlignment", "el yapımı/boyut-optimized PE işareti", Sev::LOW, "", "DIE-DosX");
        if (bin.sizeOfImage == 0)
            add("H.ZERO_SIZE_IMAGE", "SizeOfImage sıfır", "geçersiz PE", Sev::HIGH, "", "DIE-DosX");
        if (bin.sections.size() > 40)
            add("H.TOO_MANY_SECTIONS", "Aşırı çok bölüm", std::to_string(bin.sections.size()) + " bölüm (>40)", Sev::LOW, "", "DIE-DosX");
        if (bin.subsystem == 0 || bin.subsystem > 14)
            add("H.BAD_SUBSYSTEM", "Geçersiz alt sistem", "subsystem=" + std::to_string(bin.subsystem), Sev::MEDIUM, "", "DIE-DosX");
        if ((bin.dllChars & 0x0080) != 0 && bin.subsystem != 1)
            add("H.FORCED_INTEGRITY", "FORCE_INTEGRITY bayrağı (sürücü değil)", "çok nadir", Sev::LOW, "", "DIE-DosX");
        if (bin.checksum != 0 && bin.computedChecksum != 0 && bin.checksum != bin.computedChecksum)
            add("H.CHECKSUM_MISMATCH", "Sağlama toplamı uyuşmuyor", "bağlandıktan sonra değiştirilmiş", Sev::LOW, "", "DIE-DosX");
        if (bin.securityDirPresent && bin.securityDirSize > 0 && bin.securityDirSize < 8)
            add("H.AUTHENTICODE_CORRUPT", "Güvenlik dizini bozuk", "boyut < 8 bayt", Sev::MEDIUM, "", "DIE-DosX");
        if (bin.securityDirPresent && bin.securityDirOff + bin.securityDirSize > bin.data.size() && bin.securityDirSize > 0)
            add("H.SECURITY_DIR_OOB", "Güvenlik dizini dosya dışında", "eklenmiş/bozuk", Sev::MEDIUM, "", "DIE-DosX");
        if (bin.data.size() < 1024)
            add("H.TINY_PE", "Mikroskobik PE", "1KB altı — derin anomalik", Sev::LOW, "", "DIE-DosX");
        if (lfanewStubAnomaly(bin))
            add("H.DOS_STUB_CUSTOM", "Standart dışı DOS stub", "özel araç işareti", Sev::LOW, "", "DIE-DosX");
        if (bin.duplicateSectionNames > 0)
            add("H.DUP_SECTIONS", "Yinelenen bölüm adları", std::to_string(bin.duplicateSectionNames) + " çift", Sev::LOW, "", "DIE-DosX");
        if (bin.emptySectionNames > 0)
            add("H.EMPTY_SECTION_NAME", "Adsız bölüm", "packer'lar adları siler", Sev::MEDIUM, "", "DIE-DosX");

        // ---- AVENGERS: DosX EnhancedHeuristics eksik anomalileri (yara :43-533) ----
        // Anomaly__SuspiciousImageBase — standart tabanlar dışında VE 64K hizalı değil
        if (bin.imageBase != 0x00400000 && bin.imageBase != 0x10000000 &&
            bin.imageBase != 0x00010000 && bin.imageBase != 0x01000000 &&
            bin.imageBase != 0x0000000140000000ull && (bin.imageBase % 0x10000) != 0)
            add("H.SUSPICIOUS_IMAGEBASE", "Şüpheli ImageBase", "standart taban değil ve 64K hizalı değil — elle üretilmiş", Sev::MEDIUM, "", "DIE-DosX yara :43");
        // Anomaly__ZeroSizedOptionalHeader
        if (bin.sizeOfOptHeader == 0)
            add("H.ZERO_OPTHEADER", "SizeOfOptionalHeader = 0", "gerçek PE'de imkânsız", Sev::HIGH, "", "DIE-DosX yara :37");
        // Anomaly__EntryPointBeyondImage
        if (bin.sizeOfImage && bin.entryRva >= bin.sizeOfImage)
            add("H.EP_BEYOND_IMAGE", "EP SizeOfImage dışında", "bozuk/elle düzenlenmiş başlık", Sev::HIGH, "", "DIE-DosX yara :57");
        // Anomaly__SectionNameNonPrintable
        for (const auto& s : bin.sections) {
            bool nonPrint = false;
            for (unsigned char c : s.name)
                if (c && (c < 0x20 || c > 0x7E)) { nonPrint = true; break; }
            if (nonPrint) {
                add("H.SECNAME_NONPRINTABLE", "Bölüm adı yazdırılamaz bayt içeriyor", s.name.size() ? "elle üretim işareti" : "", Sev::LOW, "", "DIE-DosX yara :173");
                break;
            }
        }
        // Anomaly__ResourceHighEntropy (>7.4 ∧ >4096 — PNG'i bile aşar)
        for (const auto& s : bin.sections)
            if (s.name == ".rsrc" && s.rawsize > 4096 && s.entropy > 7.4) {
                add("H.RSRC_HIGH_ENTROPY", "Kaynak bölümü aşırı entropili", "H=" + std::to_string(s.entropy).substr(0, 5) + " — şifreli yük olabilir", Sev::HIGH, "", "DIE-DosX yara :442");
                break;
            }
        // Anomaly__ResourceDominatedBinary (.rsrc > dosyanın %90'ı, DLL değil)
        if (!bin.isDLL)
            for (const auto& s : bin.sections)
                if (s.name == ".rsrc" && s.rawsize * 10 > bin.data.size() * 9) {
                    add("H.RSRC_DOMINATED", "Kaynaklar dosyaya hâkim", "rsrc > %90 — gömülü yük ikilisi", Sev::MEDIUM, "", "DIE-DosX yara :455");
                    break;
                }
        // Anomaly__DOSStubMissing (e_lfanew < 0x50 → stub'a yer yok)
        if (bin.data.size() >= 0x40) {
            uint32_t lfanew; memcpy(&lfanew, &bin.data[0x3C], 4);
            if (lfanew > 0 && lfanew < 0x50)
                add("H.DOS_STUB_MISSING", "DOS stub yok", "e_lfanew=" + std::to_string(lfanew) + " — elle üretilmiş/boyut-optimize PE", Sev::LOW, "", "DIE-DosX yara :478");
        }
        // Anomaly__SelfModifyingHeaders (bölüm[0] @0x1000 yazılabilir ∧ EP kapsıyor)
        if (!bin.sections.empty() && bin.sections[0].vaddr == 0x1000 &&
            (bin.sections[0].flags & 0x80000000u) != 0 &&
            bin.entryRva >= bin.sections[0].vaddr)
            add("H.SELF_MODIFYING_HEADERS", "Başlıklar yazılabilir bölümde", "çalışma anında başlık değiştirme mümkün", Sev::HIGH, "", "DIE-DosX yara :500");
        // Anomaly__CLRHeaderInNativePE (.NET dizini + >5 import — karışık araç)
        if (bin.isDotNet && bin.totalImports > 5)
            add("H.CLR_IN_NATIVE", ".NET dizini + ağır yerel import", ".NET yükleyici + yerel stub karışımı", Sev::LOW, "", "DIE-DosX yara :429");
        // ---- AVENGERS: RDTSC anti-VM göstergesi (elManto exec_mem_track.cpp:200-208) ----
        // statik vekil: EP bölümünde 0F 31 (RDTSC) opcode çifti
        if (bin.entrySection >= 0 && bin.entrySection < (int)bin.sections.size()) {
            const auto& es0 = bin.sections[(size_t)bin.entrySection];
            if (es0.rawoff + es0.rawsize <= bin.data.size() && es0.rawsize > 8) {
                int rdtsc = 0;
                size_t lim = std::min<uint64_t>(es0.rawsize, 8192);
                for (size_t i = 0; i + 1 < lim; ++i)
                    if (bin.data[es0.rawoff + i] == 0x0F && bin.data[es0.rawoff + i + 1] == 0x31) ++rdtsc;
                if (rdtsc >= 1)
                    add("H.RDTSC_PRESENT", "RDTSC zaman damgası okuma", std::to_string(rdtsc) + " kez EP bölümünde — anti-VM/anti-debug göstergesi", Sev::LOW, "", "elManto/PackerDetector");
            }
        }

        // ---- PyPackerDetect: EP bölüm analizi ----
        static const char* acceptable[] = {".text"};
        static const char* alternative[] = {".code", "text", ".text0", ".text1", ".text2", ".text3"};
        static const char* driverEntry[] = {"INIT"};
        // AVENGERS düzeltmesi: kaynak liste BÜYÜK-küçük HARF duyarlı ".BSS","BSS",".bss"
        // (BadEntryPointSectionDetector.py:10) — toLower sonrası "BSS" kayboluyordu
        static const char* delphiBssRaw[] = {".BSS", "BSS", ".bss"};
        static const char* delphiEntry[] = {".itext", "code"};
        auto inList = [](const std::string& n, const char** lst, int cnt) {
            std::string ln = toLower(n);
            for (int i = 0; i < cnt; ++i) if (ln == lst[i]) return true;
            return false;
        };
        bool hasText = false, hasDelphiBss = false;
        for (const auto& s : bin.sections) {
            if (toLower(s.name) == ".text") hasText = true;
            for (int k = 0; k < 3; ++k) if (s.name == delphiBssRaw[k]) hasDelphiBss = true;
        }
        if (bin.entryRva == 0) {
            if (!bin.isDLL)  // DosX: DLL'de EP=0 meşru
                add("H.NULL_EP", "Boş giriş noktası", "AddressOfEntryPoint == 0", Sev::LOW, "", "PyPackerDetect");
        } else if (bin.entrySection == -1) {
            add("H.ORPHAN_ENTRY", "EP hiçbir bölüm içinde değil", "orphan entry point", Sev::CRITICAL, "", "pe-anomaly");
        } else {
            // AVENGERS düzeltmesi (BadEntryPointSectionDetector.py:28): overlap sayımı
            // kaynakla aynı — UÇLAR DAHİL ve yalnız VirtualSize (rawsize fallback yok)
            int overlap = 0;
            for (const auto& s : bin.sections)
                if (s.vsize && bin.entryRva >= s.vaddr && bin.entryRva <= s.vaddr + s.vsize)
                    ++overlap;
            const std::string& en = bin.sections[(size_t)bin.entrySection].name;
            std::string fam = findFamilyBySection(en);
            if (overlap > 1)
                add("H.EP_OVERLAP", "EP çakışan bölümlerde", std::to_string(overlap) + " bölüm EP'yi kapsıyor", Sev::HIGH, "", "PyPackerDetect");
            if (!fam.empty()) {
                add("H.PACKER_ENTRY_SECTION", "EP packer bölümünde", "bölüm: " + en, Sev::HIGH, fam, "pe-anomaly");
            } else if (!inList(en, acceptable, 1)) {
                // AVENGERS düzeltmesi (:42-44): Delphi-BSS varken YALNIZ delphiEntry
                // kabul edilir — kaynakta alternatif/sürücü dallarına düşülmez
                if (hasDelphiBss) {
                    if (!inList(en, delphiEntry, 2))
                        add("H.EP_IRREGULAR", "EP olağan dışı bölümde (Delphi-BSS kuralı)", "bölüm: " + en, Sev::HIGH, "", "PyPackerDetect");
                } else if (!hasText && inList(en, alternative, 6)) { /* alternatif normal */ }
                else if (hasText && inList(en, driverEntry, 1)) { /* sürücü normal */ }
                else
                    add("H.EP_IRREGULAR", "EP olağan dışı bölümde", "bölüm: " + en, Sev::HIGH, "", "PyPackerDetect");
            }
            const auto& es = bin.sections[(size_t)bin.entrySection];
            if (!es.peCode && !es.peExec && toLower(es.name) != ".text")
                add("H.EP_NON_CODE", "EP kod olmayan bölümde", "bölüm: " + es.name, Sev::MEDIUM, "", "pe-anomaly");
            if (bin.entrySection == (int)bin.sections.size() - 1 && bin.sections.size() > 2)
                add("H.EP_LAST_SECTION", "EP son bölümde", "bölüm: " + en + " (packer stub deseni)", Sev::LOW, "", "yara-packer-detector");
            // THANOS+ v2: EP bayt desenleri (DosX EPStartsWithNops/Int3 + DIE Packed__EntryPoint)
            if (bin.entryFileOff != (uint64_t)-1 && bin.entryFileOff + 4 < bin.data.size()) {
                const uint8_t* ep = &bin.data[(size_t)bin.entryFileOff];
                if (ep[0] == 0x90 && ep[1] == 0x90 && ep[2] == 0x90 && ep[3] == 0x90)
                    add("H.EP_NOP_SLED", "EP NOP-sled ile başlıyor", "90 90 90 90 — shellcode/packer hilesi", Sev::MEDIUM, "", "DIE-DosX");
                if (ep[0] == 0xCC)
                    add("H.EP_INT3", "EP INT3 ile başlıyor", "hata ayıklama tuzağı / anti-debug", Sev::MEDIUM, "", "DIE-DosX");
                if (ep[0] == 0x60 || ep[0] == 0x61 || ep[0] == 0x9C || ep[0] == 0x9D)
                    add("H.EP_PUSHAD", "EP PUSHAD/PUSHFD/POPAD/POPFD ile başlıyor",
                        "kayıt koruma — klasik packer stub açılışı", Sev::MEDIUM, "", "DIE-DosX Packed__EntryPoint");
            }
        }

        // ---- import analizleri ----
        bool isMsCorEE = false;
        for (const auto& d : bin.imports) if (toLower(d.name).find("mscoree") != std::string::npos) isMsCorEE = true;
        if (!isMsCorEE && !bin.isDotNet) {
            if (bin.totalImports == 0)
                add("H.NO_IMPORTS", "İçe aktarma tablosu yok", "import count = 0", Sev::HIGH, "", "packlab");
            else if (bin.totalImports <= 10)
                add("H.LOW_IMPORTS", "Çok az import", "toplam " + std::to_string(bin.totalImports) + " import (≤10)", Sev::MEDIUM, "", "PyPackerDetect");
        }
        if (!bin.imports.empty()) {
            size_t ndll = bin.imports.size(), nfn = bin.totalImports;
            if (ndll <= 3 && nfn <= 15)
                add("H.SPARSE_IMPORTS", "Seyrek import tablosu", std::to_string(ndll) + " DLL / " + std::to_string(nfn) + " fonksiyon", Sev::HIGH, "", "pe-anomaly");
            else if (ndll <= 5 && nfn <= 30)
                add("H.SPARSE_IMPORTS2", "Az sayıda import", std::to_string(ndll) + " DLL / " + std::to_string(nfn) + " fonksiyon", Sev::MEDIUM, "", "pe-anomaly");
            // DosX SingleImportDll
            if (!bin.isDLL && ndll == 1)
                add("H.SINGLE_DLL", "Tek import DLL'i", bin.imports[0].name + " — geri kalanı elle çözülüyor", Sev::MEDIUM, "", "DIE-DosX");
        }
        if (bin.totalImports > 0 && bin.totalImports <= 6) {
            static const char* CORE[] = {"LoadLibraryA", "LoadLibraryW", "GetProcAddress", "VirtualAlloc", "VirtualProtect", "VirtualFree", "CreateProcessA"};
            int coreCnt = 0;
            for (const auto& d : bin.imports) for (const auto& f : d.funcs)
                for (const char* c : CORE) if (f == c) ++coreCnt;
            if (coreCnt >= 3)
                add("H.RESOLVER_IMPORTS", "Import tablosu yalnızca runtime çözümleme API'leri", "LoadLibrary/GetProcAddress/Virtual* ağırlıklı", Sev::HIGH, "", "yara-packer-detector");
        }
        // THANOS+ v2: binscope API kombinasyonları (5 set)
        for (const auto& combo : API_COMBOS) {
            bool all = true;
            for (const char* const* p = combo.apis; *p; ++p)
                if (!hasImport(bin, *p)) { all = false; break; }
            if (all) {
                Sev sev = std::string(combo.severity) == "critical" ? Sev::CRITICAL
                        : std::string(combo.severity) == "high" ? Sev::HIGH : Sev::MEDIUM;
                add("H.API_COMBO", (std::string("API kombinasyonu: ") + combo.name).c_str(),
                    combo.src, sev, "", "binscope");
            }
        }
        // DosX CLR-in-native
        if (bin.isDotNet && bin.imports.size() > 5)
            add("H.CLR_NATIVE_MIX", ".NET dizini + yoğun native import", "karma/elle yapılmış ikili", Sev::LOW, "", "DIE-DosX");

        // ---- bölüm adı taramaları ----
        int nonStd = 0, badNames = 0, execCnt = 0;
        bool hasTextSec = false;
        std::string sectionFam;
        for (const auto& s : bin.sections) {
            std::string fam = findFamilyBySection(s.name);
            if (!fam.empty()) {
                add("H.PACKER_SECTION", "Bilinen packer bölüm adı", "bölüm: " + s.name, Sev::HIGH, fam, "PyPackerDetect+neoz+DIE");
                if (sectionFam.empty()) sectionFam = fam;
            }
            if (toLower(s.name) == ".text") hasTextSec = true;
            if (s.peExec) ++execCnt;
            bool printable = true;
            for (char c : s.name) if (c != 0 && (c < 0x20 || (unsigned char)c > 0x7E)) { printable = false; break; }
            if (!printable) ++badNames;
            else if (!isWhitelistedSection(s.name) && s.name.find(',') == std::string::npos && !s.name.empty())
                ++nonStd;
            if (s.rawsize == 0 && s.vsize > 0 && !s.peUninit)
                add("H.VIRTUAL_SECTION", "Yalnızca bellekte genişleyen bölüm", s.name + " (raw=0, vsize=" + std::to_string(s.vsize) + ")", Sev::HIGH, "", "pe-anomaly");
            if (s.peWrite && s.peExec && s.rawsize > 0) {
                // AVENGERS düzeltmesi (pe-anomaly scanner.py:109-115): kod-adlı bölümde
                // (.text/.code/CODE) MEDIUM, diğer adlarda CRITICAL
                std::string sl = s.name;
                bool codeNamed = sl == ".text" || sl == ".code" || sl == "CODE";
                add("H.RWX_SECTION", "Yazılabilir + Çalıştırılabilir (RWX) bölüm", s.name,
                    codeNamed ? Sev::MEDIUM : Sev::CRITICAL, "", "pe-anomaly");
            }
            // THANOS_PLUS_HARDCORE DÜZELTMESİ: pe-anomaly gerçek formülü 5×'tir
            // (v1/v2'de 10× ana eşik konmuştu — kaynak scanner.py:236: vsize > raw*5 AND vsize > 1MB)
            if (s.rawsize > 0 && s.vsize > s.rawsize * 5 && s.vsize > 0x100000)
                add("H.SIZE_MISMATCH", "Sanal boyut > ham boyut (5×) ve >1MB",
                    s.name + " vsize=" + std::to_string(s.vsize) + " raw=" + std::to_string(s.rawsize) + " (pe-anomaly formülü)", Sev::MEDIUM, "", "pe-anomaly");
            else if (s.rawsize > 0 && s.vsize > s.rawsize * 10)
                add("H.SIZE_MISMATCH_X10", "Sanal boyut >> ham boyut (>10×)",
                    s.name + " vsize=" + std::to_string(s.vsize) + " raw=" + std::to_string(s.rawsize) + " (DosX şiddeti)", Sev::LOW, "", "DIE-DosX");
            if (s.rawsize > 0 && s.rawoff + s.rawsize > bin.data.size())
                add("H.RAW_OOB", "Bölüm ham verisi dosya dışında", s.name, Sev::MEDIUM, "", "DIE-DosX");
            // DosX ExecutableDataSection
            std::string ln = toLower(s.name);
            if ((ln == ".data" || ln == ".rdata" || ln == ".bss") && s.peExec)
                add("H.DATA_EXEC", "Veri bölümü çalıştırılabilir", s.name, Sev::HIGH, "", "DIE-DosX");
        }
        if (nonStd >= 3)
            add("H.NONSTD_SECTIONS", "Standart dışı bölüm adları", std::to_string(nonStd) + " bilinmeyen bölüm", Sev::HIGH, "", "PyPackerDetect");
        if (badNames >= 2)
            add("H.BAD_SECTION_NAMES", "Çözümlenemeyen bölüm adları", std::to_string(badNames) + " bölüm", Sev::HIGH, "", "PyPackerDetect");
        if (!hasTextSec && !bin.sections.empty() && !bin.isDotNet)
            add("H.NO_TEXT_SECTION", ".text bölümü yok", "PE dosyalarında olağan dışı", Sev::MEDIUM, "", "PE-Informer");
        if (execCnt > 5)
            add("H.MANY_EXEC", "Çok sayıda çalıştırılabilir bölüm", std::to_string(execCnt) + " exec bölüm (>5)", Sev::LOW, "", "pe-anomaly");
        if (bin.tlsCallbacks > 0)
            add("H.TLS_CALLBACKS", "TLS callback mevcut", std::to_string(bin.tlsCallbacks) + " callback", Sev::MEDIUM, "", "pe-anomaly");

        // ---- THANOS+ v2: neoz VMProtect 3.x sezgiseli ----
        // ≥2 'tuhafi' kısa noktalı bölüm (standart listede yok) + biri ≥100KiB → VMP3
        {
            std::vector<std::string> weird;
            bool weirdLarge = false;
            for (const auto& s : bin.sections) {
                const std::string& n = s.name;
                if (n.size() > 1 && n[0] == '.' && n.size() > 1) {
                    std::string after = toLower(n.substr(1));
                    if (!after.empty() && after.size() <= 5 && !isWhitelistedSection(n) && findFamilyBySection(n).empty()) {
                        weird.push_back(n);
                        uint64_t sz = s.vsize ? s.vsize : s.rawsize;
                        if (sz >= 100 * 1024) weirdLarge = true;
                    }
                }
            }
            if (weird.size() >= 2 && weirdLarge) {
                std::string joined;
                for (size_t i = 0; i < weird.size() && i < 6; ++i)
                    joined += (i ? ", " : "") + weird[i];
                add("H.VMP3_HEURISTIC", "VMProtect 3.x şüphesi (sezgisel)",
                    std::to_string(weird.size()) + " tuhaf kısa bölüm + ≥100KiB yığın: " + joined,
                    Sev::HIGH, "VMProtect", "neoz/peid-rs section_db");
            }
        }

        // ---- overlay (packlab + DosX >50%) ----
        if (bin.overlay.present) {
            double ratio = bin.data.size() ? double(bin.overlay.size) / double(bin.data.size()) : 0;
            if (ratio > 0.5)
                add("H.OVERLAY_HUGE", "Dev overlay (>dosyanın yarısı)", std::to_string(bin.overlay.size) + " bayt (%" + std::to_string(int(ratio * 100)) + ")", Sev::MEDIUM, "", "DIE-DosX");
            else if (bin.overlay.size > 1024 * 1024 || ratio > 0.20)
                add("H.OVERLAY", "Büyük overlay", std::to_string(bin.overlay.size) + " bayt (%" + std::to_string(int(ratio * 100)) + ")", Sev::MEDIUM, "", "packlab");
            else if (bin.overlay.size > 4096)
                add("H.OVERLAY_SMALL", "Overlay mevcut", std::to_string(bin.overlay.size) + " bayt", Sev::INFO, "", "packlab");
        }

        // ---- THANOS+ v2: tam-dosya ASCII packer işaretleri (binscope — memchr hızlı) ----
        {
            const uint8_t* d = bin.data.data();
            size_t n = std::min(bin.data.size(), (size_t)32 * 1024 * 1024);
            for (const auto& mk : ASCII_MARKERS) {
                size_t len = strlen(mk.marker);
                if (n < len) continue;
                const uint8_t* p = d;
                const uint8_t* end = d + n - len;
                bool found = false;
                while ((p = (const uint8_t*)memchr(p, (uint8_t)mk.marker[0], (size_t)(end - p + 1))) != nullptr) {
                    if (memcmp(p, mk.marker, len) == 0) { found = true; break; }
                    ++p;
                }
                if (found)
                    add("H.ASCII_MARKER", "ASCII packer işareti", std::string(mk.marker) + " → " + mk.family, Sev::HIGH, mk.family, "binscope");
            }
        }

        // ---- packlab: ayrıştırma hatası bulgu olarak ----
        if (!bin.error.empty())
            add("H.PARSE_FAIL", "PE ayrıştırma hatası", bin.error + " — bozuk başlık packer artefaktı olabilir", Sev::MEDIUM, "", "packlab");
    } else if (bin.isELF) {
        if (!bin.entryInSectionTable)
            add("H.ELF_NO_SECTIONS", "ELF bölüm tablosu yok", "UPX ile paketlenmiş ELF'lerin tipik özelliği", Sev::MEDIUM, "", "Spinel+lab");
        // Spinel: UPX! ilk min(len,4096) baytta (v2: küçük dosyalar da taranır)
        {
            size_t lim = std::min(bin.data.size(), (size_t)4096);
            for (size_t i = 0; i + 4 < lim; ++i)
                if (memcmp(&bin.data[i], "UPX!", 4) == 0) {
                    add("H.ELF_UPX_MAGIC", "UPX! imzası ilk 4KiB'de", "offset " + std::to_string(i), Sev::HIGH, "UPX", "Spinel");
                    break;
                }
        }
        for (const auto& s : bin.sections) {
            std::string fam = findFamilyBySection(s.name);
            if (!fam.empty())
                add("H.PACKER_SECTION", "Bilinen packer bölüm adı", "bölüm: " + s.name, Sev::HIGH, fam, "Spinel");
            if (s.peWrite && s.peExec && s.rawsize > 0 && s.name != ".text")
                add("H.RWX_SECTION", "RWX bölüm", s.name, Sev::MEDIUM, "", "pe-anomaly(ELF)");
        }
        if (bin.elfExecStack)
            add("H.ELF_EXEC_STACK", "PT_GNU_STACK çalıştırılabilir", "ExecStack açık", Sev::MEDIUM, "", "binscope");
        if (bin.sections.size() && bin.sections.size() <= 5 && bin.elfComment.empty() && !bin.entryInSectionTable)
            add("H.ELF_FEW_SECTIONS", "Çok az bölüm", std::to_string(bin.sections.size()) + " bölüm", Sev::LOW, "", "abhinavkishor9");
        if (!bin.error.empty())
            add("H.PARSE_FAIL", "ELF ayrıştırma hatası", bin.error, Sev::MEDIUM, "", "packlab");
    } else if (bin.isMachO) {
        for (const auto& s : bin.sections) {
            std::string fam = findFamilyBySection(s.name);
            if (!fam.empty())
                add("H.PACKER_SECTION", "Bilinen packer bölüm adı", "bölüm: " + s.name, Sev::HIGH, fam, "binscope");
        }
    }

    r.score = std::min(100, score);
    bool hasStrong = false;
    for (const auto& f : r.findings)
        if (f.sev == Sev::HIGH || f.sev == Sev::CRITICAL) hasStrong = true;
    r.verdict = hasStrong || r.score >= 45 ? Verdict::PACKED
              : r.score >= 20 ? Verdict::SUSPICIOUS
              : (bin.isPE || bin.isELF || bin.isMachO) ? Verdict::CLEAN : Verdict::UNKNOWN;
    r.ms = nowMs() - t0;
    return r;
}

// DOS stub yardımcısı: standart stub mesajı yok (DosX DOSStubCustom)
static bool lfanewStubAnomaly(const BinaryInfo& bin) {
    if (bin.data.size() < 0x100) return false;
    uint32_t lfanew; memcpy(&lfanew, &bin.data[0x3C], 4);
    if (lfanew < 0x80 || lfanew + 4 > bin.data.size()) return false;
    static const char* MSG1 = "This program cannot be run in DOS mode";
    static const char* MSG2 = "This program must be run under Win32";
    auto contains = [&](const char* needle) {
        size_t nl = strlen(needle);
        for (size_t i = 0; i + nl <= lfanew; ++i)
            if (memcmp(&bin.data[i], needle, nl) == 0) return true;
        return false;
    };
    return !contains(MSG1) && !contains(MSG2);
}

} // namespace thanos
