// ============================================================================
// PackerFinderGOD — engines/vmp.cpp  (gövde; hpp'de düzeltme gerekçeleri)
// ============================================================================
#include "engines/vmp.hpp"
#include "pedetect/pe/PeFile.h"
#include "evren/detektor_db5.h"
#include "evren/bolum_db.h"
#include <cstring>
#include <algorithm>

namespace pfg { namespace vmp {

using pedetect::PeInfo;

// ---- standart bölüm adları (vmpdet5 standart_ad — aynen) ------------------
static bool standartAd(const std::string& ad) {
    static const char* S[] = {".text",".rdata",".data",".pdata",".tls",".rsrc",".reloc",
        ".edata",".idata",".bss",".gfids",".qtmetad","_RDATA",".xdata",".CRT",
        ".UPX0",".UPX1",".UPX2","UPX0","UPX1","UPX2",".didat",".xc",".clr",".sdata",
        ".00cfg",".textbss",".eh_fram",".eh_frame",".gcc_except_table",
        ".debug_a",".debug_i",".debug_l",".debug_f",".debug_s",".debug_r",".debug_p",
        ".debug_t",".drectve",".idata$4",".idata$5",".buildid",".mintable", nullptr};
    for (int i = 0; S[i]; i++) if (ad == S[i]) return true;
    if (ad.rfind(".rdata$", 0) == 0 || ad.rfind(".text$", 0) == 0 ||
        ad.rfind(".data$", 0) == 0 || ad.rfind(".CRT$", 0) == 0 ||
        ad.rfind(".debug", 0) == 0 || ad.rfind(".idata$", 0) == 0)
        return true;
    if (ad.size() > 1 && ad[0] == '/') {
        bool rakam = true;
        for (size_t i = 1; i < ad.size(); i++)
            if (!isdigit((unsigned char)ad[i])) { rakam = false; break; }
        if (rakam) return true;
    }
    return false;
}

static bool vmpBolumAdMi(const std::string& ad) {
    std::string k;
    k.reserve(ad.size());
    for (char c : ad) k.push_back((char)tolower((unsigned char)c));
    return k == ".vmp0" || k == ".vmp1" || k == ".vmp2" || k == ".vmp3" ||
           k == "vmp0"  || k == "vmp1"  || k == "vmp2" || k == ".vmp";
}

// ---- bölge kısıtlı dizgi araması (vmpdet5 dizgi_bolgede) ------------------
// yalnız (a) ilk 4 KB başlık damgası + (b) standart-olmayan bölümlerin verisi
static bool dizgiBolgede(const std::vector<uint8_t>& v, const char* s,
                          const std::vector<const pedetect::SectionInfo*>& korp) {
    size_t ilen = strlen(s);
    if (v.size() < ilen) return false;
    size_t sinir = std::min(v.size(), (size_t)0x1000);
    for (size_t i = 0; i + ilen <= sinir; i++)
        if (!memcmp(v.data() + i, s, ilen)) return true;
    for (auto* b : korp) {
        size_t bas = b->rawOffset;
        size_t son = (size_t)b->rawOffset + b->rawSize;
        if (son > v.size()) son = v.size();
        for (size_t i = bas; i + ilen <= son; i++)
            if (!memcmp(v.data() + i, s, ilen)) return true;
    }
    return false;
}
static bool kuyruktaAra(const std::vector<uint8_t>& v, const char* s, size_t kuyruk) {
    size_t ilen = strlen(s);
    if (v.size() < ilen) return false;
    size_t bas = v.size() > kuyruk ? v.size() - kuyruk : 0;
    for (size_t i = bas; i + ilen <= v.size(); i++)
        if (memcmp(v.data() + i, s, ilen) == 0) return true;
    return false;
}
static bool dosyadaAra(const std::vector<uint8_t>& v, const char* s, size_t sinir) {
    size_t ilen = strlen(s);
    if (v.size() < ilen) return false;
    size_t in = std::min(v.size(), sinir);
    for (size_t i = 0; i + ilen <= in; i++)
        if (memcmp(v.data() + i, s, ilen) == 0) return true;
    return false;
}

// ---- aile kapısı (vmpdet5 aile_bul) --------------------------------------
static int aileBul(const PeInfo& p) {
    bool dll = (p.characteristics & 0x2000) != 0;
    if (p.machine == 0x14C)  return dll ? 1 : 0;
    if (p.machine == 0x8664) return dll ? 3 : 2;
    return -1;
}

VmpResult analyze(const PeInfo& pe, const std::vector<uint8_t>& data) {
    VmpResult r;
    // 1) .vmp* bölümleri (KORUNMUŞ bölüm kümesi = standart-olmayan adlar)
    std::vector<const pedetect::SectionInfo*> korp;
    std::string vmpAdlar;
    int vmpAdet = 0;
    bool textVar = false, relocVar = false;
    for (const auto& s : pe.sections) {
        if (standartAd(s.name)) {
            if (s.name == ".text" || s.name.rfind(".text$", 0) == 0) textVar = true;
            if (s.name == ".reloc") relocVar = true;
            continue;
        }
        korp.push_back(&s);
        if (vmpBolumAdMi(s.name)) {
            r.hasVmpSections = true;
            vmpAdet++;
            if (!vmpAdlar.empty()) vmpAdlar += ",";
            vmpAdlar += s.name;
        }
    }
    r.vmpSections = vmpAdlar;

    if (r.hasVmpSections) {
        DetectionEvidence e;
        e.ruleId = "VMP-SECTION-001";
        e.engine = "vmp";
        e.family = "VMProtect";
        e.category = Cat::PROTECTOR;
        e.pattern = vmpAdlar;
        e.description = "VMProtect korumalı bölüm adları: " + vmpAdlar;
        e.rawScore = 95;
        e.correlationGroup = "sec:vmp";                 // [K] tek grup
        e.provenance = "K3";
        r.evidence.push_back(e);
    }

    // 2) katman analizi — aynı adlı iki bölüm = double-protect
    if (vmpAdet >= 2) {
        std::vector<std::string> adlar;
        for (const auto& s : pe.sections) if (vmpBolumAdMi(s.name)) adlar.push_back(s.name);
        std::sort(adlar.begin(), adlar.end());
        bool dup = false;
        for (size_t i = 1; i < adlar.size(); i++) if (adlar[i] == adlar[i - 1]) dup = true;
        if (dup) {
            r.layered = true;
            DetectionEvidence e;
            e.ruleId = "VMP-LAYER-002";
            e.engine = "vmp";
            e.family = "VMProtect";
            e.category = Cat::PROTECTOR;
            e.description = "CIFTLI KATMAN: ayni .vmp adi iki kez (double-protect)";
            e.rawScore = 80;
            e.correlationGroup = "layer:vmp";
            e.provenance = "K3";
            r.evidence.push_back(e);
        }
    }

    // 3) aile kapısı + CİPA (detektor_db5 310 profil) — birebir boyut eşleşmesi
    r.family = aileBul(pe);
    if (r.family >= 0) r.familyName = vmpdb::AILE_TARIF[r.family];
    if (r.family >= 0 && !korp.empty() && korp.size() <= 3) {
        for (int i = 0; i < vmpdb::PROFIL5_SAYI; i++) {
            const vmpdb::Profil5& pr = vmpdb::PROFIL5[i];
            if (pr.aile != (uint8_t)r.family) continue;
            if ((int)pr.bolum_sayi != (int)korp.size()) continue;
            bool es = true;
            for (int b = 0; b < (int)pr.bolum_sayi; b++) {
                if (korp[(size_t)b]->rawSize != pr.raw[b] ||
                    korp[(size_t)b]->virtualSize != pr.vsz[b] ||
                    korp[(size_t)b]->characteristics != pr.kar[b]) { es = false; break; }
            }
            if (es) {
                r.chipVersion = vmpdb::SURUM[pr.surum];
                r.chipEdition = vmpdb::EDISYON[pr.surum];
                r.chipBuildType = vmpdb::TIP_AD[pr.tip];
                r.chipExact = true;
                DetectionEvidence e;
                e.ruleId = "VMP-CHIP-003";
                e.engine = "vmp";
                e.family = "VMProtect";
                e.category = Cat::PROTECTOR;
                e.pattern = r.chipVersion + std::string(" / ") + r.chipBuildType;
                e.description = "AILE CIPASI: birebir boyut+ozellik eslesmesi -> " +
                                r.chipVersion + " (" + r.familyName + ", build: " + r.chipBuildType + ")";
                e.rawScore = 97;
                e.correlationGroup = "chip:vmp";
                e.provenance = "K2";                   // kullanıcı GERÇEK çıktı corpusundan
                r.evidence.push_back(e);
                break;
            }
        }
    }

    // 4) yapısal kanıtlar — her biri ayrı correlationGroup (yapay şişirme YOK)
    if (!korp.empty()) {
        int importCount = 0;
        for (const auto& i : pe.imports) importCount += (int)i.functions.size();
        if (!textVar) {
            DetectionEvidence e;
            e.ruleId = "VMP-STRUCT-004";
            e.engine = "vmp";
            // [PFGOD-K] ".text yok" Themida dahil birçok koruyucuda da görülür:
            // aile iddiası YOK; aile yalnız .vmp* bölüm/cipa kanıtlarından gelir.
            e.family = "";
            e.category = Cat::GENERIC;
            e.description = ".text bolumu yok — koruyucu Pack/birlestirme göstergesi (ailesiz)";
            e.rawScore = 70;
            e.correlationGroup = "struct:text-yok";
            e.provenance = "K3";
            r.evidence.push_back(e);
        }
        if (!relocVar) {
            DetectionEvidence e;
            e.ruleId = "VMP-STRUCT-005";
            e.engine = "vmp";
            e.family = "";          // genel koruyucu göstergesi — ailesiz
            e.category = Cat::GENERIC;
            e.description = ".reloc bolumu yok — StripFixups yapi göstergesi (ailesiz)";
            e.rawScore = 65;
            e.correlationGroup = "struct:reloc-yok";
            e.provenance = "K3";
            r.evidence.push_back(e);
        }
        if (importCount > 0 && importCount <= 12) {
            DetectionEvidence e;
            e.ruleId = "VMP-STRUCT-006";
            e.engine = "vmp";
            e.category = Cat::GENERIC;
            e.description = "iskelet import tablosu (" + std::to_string(importCount) +
                            " fonksiyon) — koruyucu IAT gizleme deseni";
            e.rawScore = 55;
            e.correlationGroup = "struct:import-skelet";
            e.provenance = "K3";
            r.evidence.push_back(e);
        }
    }

    // 5) NEGATİF kanıt: VMProtect'ten beklenen izlerin YOKLUĞU (kararlılığı artırır)
    {
        DetectionEvidence n;
        n.negative = true;
        n.engine = "vmp";
        if (relocVar) {
            n.ruleId = "VMP-NEG-RELOC";
            n.description = ".reloc MEVCUT — StripFixups kapali/yok";
            n.rawScore = 30;
            n.correlationGroup = "struct:reloc-yok";
            r.evidence.push_back(n);
        }
        if (textVar && !r.hasVmpSections) {
            DetectionEvidence n2 = n;
            n2.ruleId = "VMP-NEG-STANDART";
            n2.description = "standart .text mevcut + .vmp bolumu yok — klasik VMProtect yapisindan uzak";
            n2.rawScore = 40;
            n2.correlationGroup = "sec:vmp";
            r.evidence.push_back(n2);
        }
    }
    return r;
}

// ---------------------------------------------------------------------------
// PACKER_TABLO (vmpdet5) — diğer aileler, bölge kısıtlı
// ---------------------------------------------------------------------------
struct PackerImza {
    const char* ad;
    const char* bolumler[4];
    const char* dizgi[3];
    Cat kat;
    const char* not_;
};

static const PackerImza PACKER_TABLO[] = {
    { "Themida / WinLicense", {".themida",".boom",".taz",".tsuarch"},
      {"Themida","WinLicense","Oreans"}, Cat::PROTECTOR, "Themida ailesi izleri" },
    { "Enigma Protector", {".enigma1",".enigma2"},
      {"Enigma protector","EnigmaVirtualBox","enigma_"}, Cat::PROTECTOR, "" },
    { "ASProtect / ASPack", {".aspack",".adata"},
      {"ASPack","ASProtect","aSPack"}, Cat::PACKER, "" },
    { "MPRESS", {".mpress1",".mpress2"}, {"MPRESS","mpress1"}, Cat::PACKER, "" },
    { "PECompact", {"pecompact2","PECompact2"}, {"PECompact2","PECompact2 2"}, Cat::PACKER, "" },
    { "Obsidium", {".obsidium"}, {"Obsidium","obsidium"}, Cat::PROTECTOR, "" },
    { "ExeCryptor", {".ecode",".edata"}, {"ExeCryptor","ECRYPT"}, Cat::PACKER, "" },
    { "nSpack", {".nsp0",".nsp1","nsp0"}, {"nSpack","NsPack"}, Cat::PACKER, "" },
    { "Petite", {"petite"}, {"Petite","petite"}, Cat::PACKER, "" },
    { "FSG", {".fsg","fsg"}, {"FSG"}, Cat::PACKER, "" },
    { "MEW", {".mew","mew"}, {"MEW11 SE","MEW."}, Cat::PACKER, "" },
    { "Nullsoft NSIS", {".ndata","ndata"}, {"Nullsoft","NSIS Error"}, Cat::INSTALLER, "kurulum paketi" },
    { "Inno Setup", {}, {"Inno Setup","JR.Inno.Setup"}, Cat::INSTALLER, "kurulum paketi" },
    { "ConfuserEx", {}, {"ConfuserEx","confuser"}, Cat::OBFUSCATOR, ".NET obfuscator" },
    { "VMProtect (kaynak isareti)", {}, {"VMProtect begin","VMProtect end","VMProtectEnd"},
      Cat::PROTECTOR, "kaynak isaretleri — motor KANITI DEGIL (girdiden kalmis olabilir)" },
};

std::vector<DetectionEvidence> packerTableScan(const PeInfo& pe,
                                                const std::vector<uint8_t>& data) {
    std::vector<DetectionEvidence> out;
    std::vector<const pedetect::SectionInfo*> korp;
    for (const auto& s : pe.sections)
        if (!standartAd(s.name)) korp.push_back(&s);

    auto kucuk = [](const std::string& x) { std::string r;
        for (char c : x) r.push_back((char)tolower((unsigned char)c));
        return r; };

    for (const auto& imza : PACKER_TABLO) {
        bool bolumVur = false;
        for (auto* b : korp)
            for (const char* bn : imza.bolumler)
                if (bn && kucuk(b->name) == kucuk(bn)) { bolumVur = true; break; }
        bool dizgiVur = false;
        for (const char* sg : imza.dizgi)
            if (sg && dizgiBolgede(data, sg, korp)) { dizgiVur = true; break; }
        if (bolumVur || dizgiVur) {
            bool kaynakIzi = (strstr(imza.ad, "kaynak isareti") != nullptr);
            DetectionEvidence e;
            e.ruleId = "VMP-TABLE-010";
            e.engine = "vmp-table";
            e.family = kaynakIzi ? "" : imza.ad;
            e.category = imza.kat;
            e.description = std::string(imza.ad) +
                            (bolumVur ? " (bolum adi kaniti)" : " (bölge-kisitli dizgi kaniti)") +
                            (imza.not_ && *imza.not_ ? std::string(" — ") + imza.not_ : std::string(""));
            e.rawScore = kaynakIzi ? 40 : (bolumVur ? 90 : 75);   // kaynak işareti düşük skor
            e.correlationGroup = std::string("packer:") + kucuk(imza.ad);
            e.provenance = "K3";
            out.push_back(std::move(e));
        }
    }

    // UPX — kuyruk/başlık kısıtlı (kod içindeki "UPX!" sabitleri FP vermez)
    bool upxBolum = false;
    for (const auto& s : pe.sections) {
        std::string k = kucuk(s.name);
        if (k == ".upx0" || k == ".upx1" || k == ".upx2" || k == "upx0" ||
            k == "upx1" || k == "upx2") { upxBolum = true; break; }
    }
    bool upxKuyruk = dosyadaAra(data, "UPX!", 0x1000) ||
                     kuyruktaAra(data, "UPX!", 8192) ||
                     kuyruktaAra(data, "$Info: This file is packed with the UPX", 8192);
    if (upxBolum || upxKuyruk) {
        DetectionEvidence e;
        e.ruleId = "VMP-UPX-011";
        e.engine = "vmp-table";
        e.family = "UPX";
        e.category = Cat::PACKER;
        e.description = upxBolum ?
            "UPX bolumleri (UPX0/UPX1)" : "UPX sihri (baslik/kuyruk bolgesinde)";
        e.rawScore = upxBolum ? 90 : 80;
        e.correlationGroup = "packer:upx";
        e.provenance = "K2";
        out.push_back(std::move(e));
    }
    return out;
}

// scanner'ın evren adaptörüne dışa aktarılan standart-ad yargıcı
bool standartAdExposed(const std::string& ad) { return standartAd(ad); }

}} // namespace pfg::vmp
