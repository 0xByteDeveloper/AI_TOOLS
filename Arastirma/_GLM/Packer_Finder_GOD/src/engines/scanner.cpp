// ============================================================================
// PackerFinderGOD — engines/scanner.cpp  (orkestratör gövde)
// ============================================================================
#include "engines/scanner.hpp"
#include "engines/vmp.hpp"
#include "engines/parr_run.hpp"
#include "engines/android.hpp"
#include "engines/nrv.hpp"
#include "engines/upx_pe.hpp"
#include "engines/pyinstaller.hpp"
#include "core/util.hpp"
#include "core/jsonw.hpp"
#include "binary/format.hpp"
#include "sig/sigengine.hpp"
#include "fusion/fusion.hpp"
#include "pedetect/core/Analysis.h"
#include "evren/universal_tara.h"
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <algorithm>
#include <filesystem>

namespace pfg {

// ileri bildirim (gövde dosyanın sonunda)
Cat catFromName(const std::string& fam);
namespace vmp { bool standartAdExposed(const std::string& ad); }

// ---------------------------------------------------------------------------
// imza dizini çözümü
// ---------------------------------------------------------------------------
std::string resolveSigDir(std::string hint) {
    namespace fs = std::filesystem;
    auto tryDir = [](const std::string& d) -> bool {
        std::error_code ec;
        return d.empty() ? false : fs::exists(fs::path(d) / "peid_master_v3.sig", ec);
    };
    if (!hint.empty() && tryDir(hint)) return hint;
    const char* env = std::getenv("PFGOD_SIG_DIR");
    if (env && tryDir(env)) return env;
    // exe yanındaki data/signatures
    std::string exeDir = ".";
    {
#if defined(_WIN32)
        char buf[MAX_PATH]; DWORD n = GetModuleFileNameA(NULL, buf, MAX_PATH);
        if (n && n < MAX_PATH) { exeDir = buf; size_t p = exeDir.find_last_of("\\/");
            if (p != std::string::npos) exeDir = exeDir.substr(0, p); }
#else
        char buf[4096] = {0};
        ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
        if (n > 0) { exeDir = buf; size_t p = exeDir.find_last_of('/');
            if (p != std::string::npos) exeDir = exeDir.substr(0, p); }
#endif
    }
    if (tryDir(exeDir + "/data/signatures")) return exeDir + "/data/signatures";
    if (tryDir("./data/signatures")) return "./data/signatures";
    if (tryDir("../data/signatures")) return "../data/signatures";
    return "";
}

// ---------------------------------------------------------------------------
// imza motorları — tek yükleme (process ömrü)
// ---------------------------------------------------------------------------
static sig::SigEngine* sigMaster() {
    static sig::SigEngine* e = nullptr;
    static bool tried = false;
    if (!tried) {
        tried = true;
        std::string dir = resolveSigDir("");
        if (!dir.empty()) {
            e = new sig::SigEngine();
            e->load(dir + "/peid_master_v3.sig");
            e->load(dir + "/die_fmt_sigs.sig");
            e->load(dir + "/die_ep_sigs.sig");
            e->load(dir + "/crypto_constants.sig");
        }
    }
    return e;
}

// ---------------------------------------------------------------------------
// evren adaptörü — universal_tara.h (S0..S12, 6 imza DB'si)
// ---------------------------------------------------------------------------
struct EvSec { std::string ad; uint32_t vsz = 0, va = 0, rsz = 0, ro = 0, oz = 0; };

// koruyucu bölge bağlamı: evren'in dizgi araması YALNIZCA standart-olmayan
// bölümlerin ham veri aralıklarında geçerli sayılır (vmpdet5 dizgi_bolgede
// politikası — başka programın .rdata'sındaki paketleyici adı FP vermez)
struct EvrenKopru {
    const std::vector<uint8_t>* veri;
    std::vector<std::pair<size_t, size_t>> araliklar;   // [bas, son)
};

static bool evrenKorudeAra(const std::vector<uint8_t>&, const char* dizgi, void* bag) {
    EvrenKopru* bk = (EvrenKopru*)bag;
    size_t n = strlen(dizgi);
    const auto& v = *bk->veri;
    for (auto& ar : bk->araliklar) {
        size_t bas = ar.first, son = ar.second;
        if (son > v.size()) son = v.size();
        if (bas >= son || son - bas < n) continue;
        for (size_t i = bas; i + n <= son; i++)
            if (!memcmp(&v[i], dizgi, n)) return true;
    }
    return false;
}

static evren::EvrenTarama evrenTara(const pedetect::PeInfo& pe, const std::vector<uint8_t>& data) {
    std::vector<EvSec> bolumler;
    for (const auto& s : pe.sections)
        bolumler.push_back({s.name, s.virtualSize, s.rva, s.rawSize, s.rawOffset, s.characteristics});
    EvrenKopru bk;
    bk.veri = &data;
    for (const auto& s : pe.sections)
        if (s.rawSize && s.rawOffset < data.size())
            bk.araliklar.push_back({s.rawOffset,
                std::min<size_t>((size_t)s.rawOffset + s.rawSize, data.size())});
    evren::Girdi g;
    g.giris_rva = pe.entryPointRva;
    g.cli_rva = pe.dirRVA[14];
    g.cli_boy = pe.dirSize[14];
    g.makine64 = (pe.machine == 0x8664);
    if (data.size() > 0x40) {
        uint32_t lf = (uint32_t)(data[0x3C] | ((uint32_t)data[0x3D] << 8) |
                    ((uint32_t)data[0x3E] << 16) | ((uint32_t)data[0x3F] << 24));
        if (lf < data.size()) g.e_lfanew = lf;
    }
    for (const auto& i : pe.imports) g.ithalat_toplam += (uint32_t)i.functions.size();
    for (const auto& i : pe.imports) {
        std::string dll = i.dll;
        for (auto& c : dll) if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
        for (const auto& f : i.functions)
            g.ithalat_fonksiyonlar.push_back(dll + "!" + f);
        g.ithalat_dll.push_back(dll);
    }
    g.kaynak_boy = pe.dirSize[2];
    g.reloc_rva = pe.dirRVA[5];
    g.net_mscoree = false;
    for (const auto& f : g.ithalat_fonksiyonlar) {
        std::string k = f;
        for (auto& c : k) if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
        if (k.rfind("mscoree.dll!", 0) == 0 && k.find("_corexemain") != std::string::npos) {
            g.net_mscoree = true;
            break;
        }
    }
    return evren::tara<EvSec>(data, bolumler,
        [](const std::string& ad) { return vmp::standartAdExposed(ad); },
        evrenKorudeAra, &bk, g);
}

// ---------------------------------------------------------------------------
// ana tarama
// ---------------------------------------------------------------------------
DetectionReport scanFile(const std::string& path, const ScanOptions& opt) {
    DetectionReport rep;
    rep.path = path;
    namespace fs = std::filesystem;
    size_t sep = path.find_last_of("/\\");
    rep.notes.push_back({"file", sep == std::string::npos ? path : path.substr(sep + 1)});

    std::vector<uint8_t> data;
    std::string err;
    if (!readFile(path, data, err)) {
        rep.verdict = Verdict::ERROR;               // [G] hata ≠ tespitsizlik
        rep.error = "dosya okunamadi: " + err;
        return rep;
    }
    rep.fileSize = data.size();

    FormatInfo fi = detectFormat(data.data(), data.size());
    rep.fileType = fi.desc;

    // ---- [v1.1.0 PARITY] 13 geri-kazandırılmış motor (rich/imphash/malfam/
    //      dosx/sss/sssf/heur/auth/floss/forensics/plan/upx_elf/formats köprüsü)
    runParrEngines(rep, data.data(), data.size(), opt);

    // ======================================================= PE
    if (fi.isPE) {
        pedetect::AnalysisResult ar;
        if (!pedetect::runAnalysis(path, ar)) {
            rep.verdict = Verdict::ERROR;
            rep.error = "PE ayristirma basarisiz (bozuk baslik)";
            return rep;
        }
        const pedetect::PeInfo& pe = ar.pe;
        rep.architecture = pe.machineName;

        // --- derleyici (MVPALGORITHM CompilerDetect) → COMPILER kanıtı
        if (!ar.compiler.family.empty() && ar.compiler.family.rfind("Bilinmiyor", 0) != 0) {
            DetectionEvidence e;
            e.ruleId = "COMPILER-001";
            e.engine = "compiler";
            e.family = ar.compiler.family;
            e.category = Cat::COMPILER;
            e.description = "derleyici: " + ar.compiler.product + " " + ar.compiler.version;
            e.rawScore = 30;   // derleyici bilgisi tespit KANITI değildir — düşük ağırlık
            e.correlationGroup = "compiler:rich";
            rep.evidence.push_back(e);
        }

        // --- imza motoru (peid/die/crypto .sig DB'leri)
        sig::SigEngine* sig = sigMaster();
        if (sig) {
            sig::BinCtx bc;
            bc.d = data.data(); bc.n = data.size();
            bc.fmt = sig::BinFmt::PE; bc.isPE = true;
            // EP dosya ofseti
            size_t epOff = (size_t)-1;
            {
                pedetect::PeInfo tmp; tmp.buf_ = data;
                // rvaToOffset uses sections; re-use parsed pe:
                (void)tmp;
                size_t off = (size_t)-1;
                // pe.sections hazır olduğundan:
                for (const auto& s : pe.sections) {
                    uint64_t span = s.virtualSize ? s.virtualSize : s.rawSize;
                    if (span && pe.entryPointRva >= s.rva &&
                        pe.entryPointRva < s.rva + span &&
                        (uint64_t)(pe.entryPointRva - s.rva) < s.rawSize) {
                        off = (size_t)s.rawOffset + (pe.entryPointRva - s.rva);
                        break;
                    }
                }
                if (off == (size_t)-1 && pe.entryPointRva < data.size())
                    off = pe.entryPointRva;
                epOff = off;
            }
            bc.entryFileOff = (epOff == (size_t)-1) ? UINT64_MAX : (uint64_t)epOff;
            for (const auto& s : pe.sections)
                bc.sections.push_back({s.rawOffset, s.rawSize});
            for (size_t i = 0; i < pe.sections.size(); i++) {
                const auto& s = pe.sections[i];
                uint64_t span = s.virtualSize ? s.virtualSize : s.rawSize;
                if (span && pe.entryPointRva >= s.rva && pe.entryPointRva < s.rva + span) {
                    bc.entrySection = (int)i; break;
                }
            }
            std::vector<sig::Match> ms = sig->matchDeep(bc, 1 << 20);
            // [PFGOD-J] EP BELIRSIZLIK ÇÖZÜMÜ: aynı ofsette birden çok FARKLI aileye
            // ait imza vurabiliyorsa (temiz dosyada 8 aile aynı EP'yi vuruyordu)
            // ofset bazında aile sayılır; >=3 ayrı aile = "genel prolog" kümesi →
            // aile iddiaları düşer, tavan 40 özgüllüklü ailesiz kanıt kalır.
            {
                std::map<size_t, std::map<std::string, const sig::Match*>> byOffset;
                for (const auto& m : ms) byOffset[m.offset][m.family] = &m;
                for (size_t i = 0; i < ms.size() && i < 32; i++) {
                    const auto& m = ms[i];
                    size_t distinct = byOffset[m.offset].size();
                    // >=3 farklı aile aynı ofste → TEK özet kanıt; aile iddiası YOK.
                    // (Bu kümeler tek tek sayılırsa genericScore şişer ve temiz
                    // dosya SUSPICIOUS+%100 gibi anlamsız sonuçlar üretirdi.)
                    if (distinct >= 3 && !m.family.empty()) continue;
                    DetectionEvidence e;
                    e.ruleId = "SIG-" + std::to_string(i);
                    e.engine = "sig";
                    e.fileOffset = m.offset;
                    e.correlationGroup = "sig:" + m.family;
                    e.provenance = "sig-db";
                    e.family = m.family;
                    e.category = catFromName(m.family);
                    e.description = m.label + ": " + m.name + " (ozgulluk " +
                                    std::to_string((int)m.specificity) + ")" +
                                    (distinct == 2 ? " (2 aile aday: zayif)" : "");
                    e.rawScore = (distinct == 2) ? std::min(75.0, m.specificity) : m.specificity;
                    rep.evidence.push_back(e);
                }
                for (auto& kv : byOffset)
                    if (kv.second.size() >= 3) {
                        DetectionEvidence e;
                        e.ruleId = "SIG-AMBIG";
                        e.engine = "sig";
                        e.category = Cat::GENERIC;
                        e.fileOffset = kv.first;
                        e.description = "BELIRSIZ EP imza kumesi: " +
                                        std::to_string(kv.second.size()) +
                                        " farklı aile aynı ofste (genel prolog) — aile atfi yapilmaz";
                        e.rawScore = 35;
                        e.correlationGroup = "sig-ambig:" + std::to_string(kv.first);
                        e.provenance = "sig-db";
                        rep.evidence.push_back(e);
                        char b[32];
                        snprintf(b, sizeof b, "%zX", kv.first);
                        rep.limitations.push_back(std::string("EP ofset 0x") + b + ": " +
                            std::to_string(kv.second.size()) + " aile imzasi cakisiyor — genel prolog");
                    }
            }
            for (const auto& m : sig->matchSectionStarts(bc)) {
                DetectionEvidence e;
                e.ruleId = "SIG-SEC";
                e.engine = "sig";
                e.family = m.family;
                e.category = catFromName(m.family);
                e.fileOffset = m.offset;
                e.description = "bolum-basi imzasi: " + m.name;
                e.rawScore = m.specificity;
                e.correlationGroup = "sig:" + m.family;
                e.provenance = "sig-db";
                rep.evidence.push_back(e);
            }
            if (opt.deep) {
                auto msf = sig->matchFullFile(bc, 2u << 20);
                // [PFGOD-J] tam-dosya eşleşmeleri de KÜMELenir: PEiD'in "MZ
                // başlık kalıbı" imzaları temiz her PE'de 0. ofsette yüzlerce
                // vurur (ölçüm: 512 eşleşme @0x0) — aile iddiası üretmez.
                std::map<size_t, int> famsAt;
                std::map<size_t, std::string> firstAt;
                for (const auto& m : msf) {
                    if (m.family.empty()) continue;
                    if (famsAt.find(m.offset) == famsAt.end()) firstAt[m.offset] = m.family;
                    famsAt[m.offset]++;
                }
                int famIdx = 0;
                for (const auto& m : msf) {
                    if (m.family.empty()) continue;
                    famIdx++;
                    int distinct = famsAt[m.offset];
                    if (distinct >= 3) {
                        if (famIdx <= 2) {   // küme başına tek özet kanıt (ilk 2 kayıt taşır)
                            DetectionEvidence e;
                            e.ruleId = "SIG-FULL-AMBIG";
                            e.engine = "sig";
                            e.category = Cat::GENERIC;
                            e.fileOffset = m.offset;
                            e.description = "BELIRSIZ tam-dosya kumesi: " +
                                            std::to_string(distinct) +
                                            " aile ayni ofste (baslik kalibi) — aile atfi yapilmaz";
                            e.rawScore = 30;
                            e.correlationGroup = "sigfull-ambig:" + std::to_string(m.offset);
                            e.provenance = "sig-db";
                            rep.evidence.push_back(e);
                        }
                        continue;
                    }
                    DetectionEvidence e;
                    e.ruleId = "SIG-FULL";
                    e.engine = "sig";
                    e.family = m.family;
                    e.category = catFromName(m.family);
                    e.fileOffset = m.offset;
                    e.description = "tam-dosya imzasi: " + m.name +
                                    " (ozgulluk " + std::to_string((int)m.specificity) + ")";
                    e.rawScore = (distinct == 2) ? std::min(75.0, m.specificity) : m.specificity;
                    e.correlationGroup = "sig:" + m.family;
                    e.provenance = "sig-db";
                    rep.evidence.push_back(e);
                }
            }
        }

        // --- evren (S0..S12; PEiD 4787 + DIE 1287 EP imzaları dahil)
        evren::EvrenTarama ev = evrenTara(pe, data);
        if (ev.tespit_edildi && !ev.aile.empty()) {
            DetectionEvidence e;
            e.ruleId = "EVREN-001";
            e.engine = "evren";
            e.family = ev.aile;
            e.category = catFromName(ev.aile);
            e.description = "evrensel motor: " + ev.aile + " (" + ev.kategori +
                            ", kanit seviyesi " + ev.kanit_seviyesi + ")";
            e.rawScore = ev.ep_kararli ? 95 : 88;
            e.correlationGroup = "evren:" + ev.aile;
            e.provenance = ev.kanit_seviyesi;   // K1/K2/K3
            rep.evidence.push_back(e);
        } else if (!ev.ep_aile.empty()) {
            DetectionEvidence e;
            e.ruleId = "EVREN-EP";
            e.engine = "evren";
            e.family = ev.ep_aile;
            e.category = catFromName(ev.ep_aile);
            e.description = "EP imzasi: " + ev.ep_aile + " " + ev.ep_surum +
                            " [" + ev.ep_tablo + " " + ev.ep_imza + "]";
            e.rawScore = 92;
            e.correlationGroup = "evren:" + ev.ep_aile;
            e.provenance = "sig-db";
            rep.evidence.push_back(e);
        }
        for (size_t i = 0; i < ev.yapisal.size() && i < 8; i++) {
            DetectionEvidence e;
            e.ruleId = "EVREN-YAPISAL";
            e.engine = "evren-struct";
            e.category = Cat::GENERIC;
            e.description = ev.yapisal[i];
            e.rawScore = 50;
            e.correlationGroup = "struct:" + std::to_string(i);
            e.provenance = "K3";
            rep.evidence.push_back(e);
        }
        if (ev.rich_header_gecersiz) {
            DetectionEvidence e;
            e.ruleId = "EVREN-RICH-INVALID";
            e.engine = "evren-struct";
            e.category = Cat::GENERIC;
            e.description = "RICH header checksum uyusmazligi (Manalyze kurali)";
            e.rawScore = 45;
            e.correlationGroup = "rich:invalid";
            rep.evidence.push_back(e);
        }
        if (ev.sahte_imza_demeti) {
            DetectionEvidence e;
            e.ruleId = "EVREN-SAHITE-DEMET";
            e.engine = "evren";
            e.category = Cat::GENERIC;
            e.description = "SAHTE IMZA DEMETI: >=2 ureticiye ait bolum adi ayni dosyada "
                            "(obfus.h FAKE_SIGNATURES) — aile raporlanmaz";
            e.rawScore = 60;
            e.correlationGroup = "fake-bundle";
            rep.evidence.push_back(e);
        }

        // --- VMProtect uzman motoru + aile tablosu
        vmp::VmpResult vr = vmp::analyze(pe, data);
        for (const auto& e : vr.evidence) rep.evidence.push_back(e);
        for (const auto& e : vmp::packerTableScan(pe, data)) rep.evidence.push_back(e);
        if (vr.chipExact)
            rep.notes.push_back({"vmp-chip", vr.chipVersion + " / " + vr.chipBuildType});

        // --- TLS motoru (42 algoritma) — TLS KANITI olarak (packer kanıtı değil)
        if (opt.withTls && ar.tls.tlsDetected) {
            DetectionEvidence e;
            e.ruleId = "TLS-001";
            e.engine = "tls";
            e.category = Cat::TLS;
            e.description = ar.tls.verdictTr;
            e.rawScore = 40;    // TLS bulgusu tek başına packer demek değildir
            e.correlationGroup = "tls:dir";
            rep.evidence.push_back(e);
            rep.notes.push_back({"tls", "callback=" + std::to_string(ar.tls.callbackCount) +
                                " guven=" + std::to_string((int)ar.tls.confidence) + "%"});
        }

        // --- PackerDetect (genişletilmiş, düzeltilmiş) — kanıt olarak
        if (ar.packer.packed) {
            DetectionEvidence e;
            e.ruleId = "PACKER-HEUR-001";
            e.engine = "packerdetect";
            e.family = ar.packer.name;
            e.category = catFromName(ar.packer.name);
            e.description = ar.packer.detail;
            e.rawScore = ar.packer.name.rfind("Unknown", 0) == 0 ||
                         ar.packer.name.rfind("Suspect", 0) == 0 ? 55 : 85;
            e.correlationGroup = "heur:" + ar.packer.name;
            e.provenance = "K3";
            rep.evidence.push_back(e);
        }

        // --- entropi (dosya + bölüm bazlı) — ZIP/benzeri konteyner istisnası yok
        {
            double H = shannon(data.data(), data.size());
            double hi = 0; double avg = bintropyBlockAvg(data.data(), data.size(), &hi);
            if (H > 7.2 || (avg >= 6.677 && hi >= 7.199)) {
                DetectionEvidence e;
                e.ruleId = "ENTROPY-001";
                e.engine = "entropy";
                e.category = Cat::GENERIC;
                char b[160];
                snprintf(b, sizeof b,
                    "dosya entropisi %.2f | bintropy blok-ort %.3f / en-yuksek %.3f "
                    "(IEEE 4140989 esikleri: 6.677/7.199)", H, avg, hi);
                e.description = b;
                e.rawScore = 45;   // entropi TEK başına aile kanıtı DEĞİL
                e.correlationGroup = "entropy:file";
                rep.evidence.push_back(e);
            }
            for (const auto& s : pe.sections) {
                if (s.rawSize >= 4096 && s.entropy > 7.4) {
                    DetectionEvidence e;
                    e.ruleId = "ENTROPY-SEC";
                    e.engine = "entropy";
                    e.category = Cat::GENERIC;
                    e.description = "bolum entropisi yuksek: " + s.name +
                                    " (" + std::to_string((int)(s.entropy * 100) / 100.0) + ")";
                    e.rawScore = 40;
                    e.correlationGroup = "entropy:sec:" + s.name;
                    rep.evidence.push_back(e);
                }
            }
        }

        // --- UPX packheader (sürüm/yöntem kanıtı)
        {
            size_t epOff = (size_t)-1;
            for (const auto& s : pe.sections) {
                uint64_t span = s.virtualSize ? s.virtualSize : s.rawSize;
                if (span && pe.entryPointRva >= s.rva && pe.entryPointRva < s.rva + span &&
                    (uint64_t)(pe.entryPointRva - s.rva) < s.rawSize) {
                    epOff = (size_t)s.rawOffset + (pe.entryPointRva - s.rva);
                    break;
                }
            }
            up::UpxInfo ui = up::upxPeParse(data.data(), data.size(),
                                           epOff, pe.isPE32Plus);
            if (ui.found) {
                DetectionEvidence e;
                e.ruleId = "UPX-HDR-001";
                e.engine = "upx";
                e.family = "UPX";
                e.category = Cat::PACKER;
                e.description = ui.versionStr + " / " + ui.methodStr +
                                " (orijinal boyut kanidi: " + std::to_string(ui.originalSize) + ")";
                e.rawScore = 88;
                e.correlationGroup = "packer:upx";
                e.provenance = "K2";
                rep.evidence.push_back(e);
                if (opt.unpack) {
                    up::UnpackResult ur = up::upxFirstBlock(data.data(), data.size(), ui, 0);
                    rep.notes.push_back({"unpack", ur.ok ? ur.detail : ("UPX blok acma: " + ur.error)});
                }
            }
        }

        // --- PyInstaller
        {
            up::PyiResult py = up::pyinstallerList(data.data(), data.size());
            if (py.tespit) {
                DetectionEvidence e;
                e.ruleId = "PYI-001";
                e.engine = "pyinstaller";
                e.family = "PyInstaller";
                e.category = Cat::PACKER;
                e.description = "MEI cookie bulundu; TOC " + std::to_string(py.entries.size()) +
                                " girdi" + (py.v6 ? " (v6 BE duzen)" : " (klasik LE duzen)") +
                                (py.isPyc ? "; PYZ kutuphanesi mevcut" : "");
                e.rawScore = 92;
                e.correlationGroup = "packer:pyinstaller";
                e.provenance = "K2";
                rep.evidence.push_back(e);
            }
        }

        // --- şifreli-PE (crypt-pe, klen maskesi düzeltilmiş)
        {
            up::UnpackResult cr = up::cryptpeDecrypt(data.data(), data.size());
            if (cr.ok) {
                DetectionEvidence e;
                e.ruleId = "CRYPTPE-001";
                e.engine = "cryptpe";
                e.family = "sifreli-PE (XOR/ADD/SUB)";
                e.category = Cat::CRYPTER;
                e.description = cr.detail;
                e.rawScore = 95;
                e.correlationGroup = "crypter:pe";
                e.provenance = "K2";
                rep.evidence.push_back(e);
                if (opt.unpack)
                    rep.notes.push_back({"unpack", "crypt-pe desifre edildi (" +
                                        std::to_string(cr.out.size()) + " bayt)"});
            }
        }

        // --- .NET biçimi
        if (pe.dirRVA[14] && pe.dirSize[14]) {
            DetectionEvidence e;
            e.ruleId = "DOTNET-001";
            e.engine = "format";
            e.category = Cat::FORMAT;
            e.description = ".NET CLI dizini mevcut (metadata korumasi/obfuskasyon "
                            "degerlendirmesi icin temel bilgi)";
            e.rawScore = 10;
            e.correlationGroup = "dotnet:dir";
            rep.evidence.push_back(e);
        }
        // --- overlay
        if (pe.overlaySize > 4096) {
            double oh = shannon(data.data() + pe.overlayOffset, (size_t)pe.overlaySize);
            DetectionEvidence e;
            e.ruleId = "OVERLAY-001";
            e.engine = "entropy";
            e.category = Cat::FORMAT;
            char b[128];
            snprintf(b, sizeof b, "overlay %s (entropi %.2f) — ek veri katmani",
                     fmtKb(pe.overlaySize).c_str(), oh);
            e.description = b;
            e.rawScore = oh > 7.2 ? 45 : 25;
            e.correlationGroup = "overlay";
            rep.evidence.push_back(e);
        }

        // sınırlama notları (dürüst rapor)
        rep.limitations.push_back("imza taramasi statiktir; calisma ani davranisi olcumlenmez");
        rep.limitations.push_back("bilinen imza yoklugu 'paketlenmemis' KANITI degildir");
    }

    // ======================================================= ZIP / APK
    else if (fi.kind == FileKind::ZIP_APK) {
        android::ApkScan a = android::scanApk(data);
        rep.fileType = a.hasManifest ? "ZIP (APK)" : "ZIP";
        // [FP] ZIP konteynerinde dosya-genel entropi packer KANITI sayılmaz:
        // kısmi-sıfır dosyalarla inflate edilmiş girdiler yüksek H üretir.
        DetectionEvidence ne;
        ne.negative = true;
        ne.ruleId = "ZIP-CONTAINER";
        ne.engine = "android";
        ne.category = Cat::FORMAT;
        ne.description = "ZIP/APK konteyner — dosya-genel entropi paketlenme kanidi SAYILMAZ";
        ne.rawScore = 50;
        ne.correlationGroup = "entropy:file";
        rep.negativeEvidence.push_back(ne);

        for (const auto& f : a.soFindings) {
            DetectionEvidence e;
            e.ruleId = "APK-SO-001";
            e.engine = "android";
            e.family = f.family;
            e.category = Cat::PROTECTOR;
            e.description = "Android koruyucu kutuphanesi: " + f.soname +
                            " (kaynak: " + f.source + ")";
            e.rawScore = f.score;
            e.correlationGroup = "apk:so:" + f.soname;
            e.provenance = "K3";
            rep.evidence.push_back(e);
        }
        if (!a.stubPacker.empty()) {
            DetectionEvidence e;
            e.ruleId = "APK-STUB-002";
            e.engine = "android";
            e.family = a.stubPacker;
            e.category = Cat::PROTECTOR;
            e.description = "DEX stub sinifi: " + a.stubPacker;
            e.rawScore = 90;
            e.correlationGroup = "apk:stub";
            e.provenance = "K3";
            rep.evidence.push_back(e);
        }
        for (const auto& dx : a.dexEntries)
            rep.notes.push_back({"dex", dx.name + " v" + dx.version + " (" +
                                std::to_string(dx.size) + " B" +
                                (dx.wasCompressed ? ", DEFLATE'dan acildi" : ", stored") + ")"});
        if (!a.dexBroken.empty())
            rep.limitations.push_back("acilamayan/gecersiz DEX: " +
                                      std::to_string(a.dexBroken.size()) + " girdi");
        for (const auto& fw : a.frameworks) {
            DetectionEvidence e;
            e.ruleId = "APK-FW-003";
            e.engine = "android";
            e.family = fw;
            e.category = Cat::COMPILER;
            e.description = "APK framework: " + fw;
            e.rawScore = 20;
            e.correlationGroup = "apk:fw:" + fw;
            rep.evidence.push_back(e);
        }
        if (!a.isZip) rep.limitations.push_back("merkez dizin okunamadi (kisa/bozuk ZIP)");
    }

    // ======================================================= ELF
    else if (fi.isELF) {
        ElfInfo elf = parseElf(data.data(), data.size());
        rep.architecture = elf.machine == 62 ? "x86-64" : elf.machine == 3 ? "x86" :
                           elf.machine == 40 ? "ARM" : elf.machine == 183 ? "ARM64" : "?";
        if (!elf.valid) {
            rep.verdict = Verdict::ERROR;
            rep.error = "ELF ayrıştırma başarısız: " + elf.error;
            return rep;
        }
        if (elf.sectionsCorrupt) {
            // [DZ-ELF3] bozuk çizelge bir ANOMALİ kanıtıdır; ayrıştırma devam eder.
            DetectionEvidence e;
            e.ruleId = "ELF-SHDR-CORRUPT-001";
            e.engine = "elf";
            e.category = Cat::GENERIC;
            e.description = "bozuk ELF section tablosu (shentsize/shnum/shstrndx "
                            "tutarsız) — packer elleme / anti-analiz göstergesi";
            e.rawScore = 35;
            e.correlationGroup = "elf:shdr-corrupt";
            rep.evidence.push_back(e);
            rep.notes.push_back({"elf", "section çizelgesi tutarsız; bölüm tabanlı "
                                "bulgular bu taramada atlandı"});
        }
        if (elf.gnuStackExec) {
            DetectionEvidence e;
            e.ruleId = "ELF-GNUSTACK-001";
            e.engine = "elf";
            e.category = Cat::GENERIC;
            e.description = "PT_GNU_STACK W|X — yurutulebilir yigin (packer/davranisrisk "
                            "gostergesi; tek basina kanit degil)";
            e.rawScore = 40;
            e.correlationGroup = "elf:gnustack";
            rep.evidence.push_back(e);
        }
        // ELF UPX bölümleri
        bool upx0 = false, upx1 = false;
        for (const auto& s : elf.sections) {
            if (s.name == "UPX0") upx0 = true;
            if (s.name == "UPX1") upx1 = true;
        }
        if (upx0 && upx1) {
            DetectionEvidence e;
            e.ruleId = "ELF-UPX-002";
            e.engine = "elf";
            e.family = "UPX";
            e.category = Cat::PACKER;
            e.description = "UPX0/UPX1 bolumleri (ELF)";
            e.rawScore = 90;
            e.correlationGroup = "packer:upx";
            e.provenance = "K2";
            rep.evidence.push_back(e);
        }
        // ELF .so Android koruyucu izleri
        auto bytesIn2 = [&](const char* s) { return bytesIn(data.data(), data.size(), s); };
        if (bytesIn2("libjiagu")) {
            DetectionEvidence e; e.ruleId = "ELF-AND-003"; e.engine = "elf";
            e.family = "360 Jiagu"; e.category = Cat::PROTECTOR;
            e.description = "libjiagu izi (Android ELF koruyucu)"; e.rawScore = 85;
            e.correlationGroup = "apk:so:libjiagu"; rep.evidence.push_back(e);
        }
        if (bytesIn2("libsecexe") || bytesIn2("libsecmain")) {
            DetectionEvidence e; e.ruleId = "ELF-AND-004"; e.engine = "elf";
            e.family = "Bangcle"; e.category = Cat::PROTECTOR;
            e.description = "Bangcle SecShell izi"; e.rawScore = 85;
            e.correlationGroup = "apk:so:libsecexe"; rep.evidence.push_back(e);
        }
        double H = shannon(data.data(), data.size());
        if (H > 7.2) {
            DetectionEvidence e;
            e.ruleId = "ELF-ENT-005";
            e.engine = "entropy";
            e.category = Cat::GENERIC;
            e.description = "dosya entropisi " + std::to_string((int)(H * 100) / 100.0) +
                            " — sikistirma/sifreleme olasilik";
            e.rawScore = 45;
            e.correlationGroup = "entropy:file";
            rep.evidence.push_back(e);
        }
        rep.limitations.push_back("ELF imza tabani PE kadar genis degil (DIE-elf alt kumesi)");
    }

    // ======================================================= DEX (çıplak)
    else if (fi.kind == FileKind::DEX) {
        std::string ver;
        if (android::validateDex(data.data(), data.size(), &ver)) {
            rep.fileType = "DEX " + ver;
            std::string pk = android::dexPackerFromStubs(data.data(), data.size());
            if (!pk.empty()) {
                DetectionEvidence e;
                e.ruleId = "DEX-STUB-001";
                e.engine = "android";
                e.family = pk;
                e.category = Cat::PROTECTOR;
                e.description = "DEX stub sinifi: " + pk;
                e.rawScore = 90;
                e.correlationGroup = "apk:stub";
                rep.evidence.push_back(e);
            }
        } else {
            rep.verdict = Verdict::ERROR;
            rep.error = "DEX basligi gecersiz (bozuk/eksik)";
            return rep;
        }
    }

    // ======================================================= diğer
    else {
        if ((fi.kind == FileKind::UNKNOWN || data.size() < 64) && rep.evidence.empty()) {
            // [v1.1.0] yalnız parr motorları da kanıt üretemediyse "desteklenmez"
            rep.verdict = Verdict::UNSUPPORTED;
            rep.error = "bilinmeyen/kisa dosya (" + fmtKb(data.size()) + ")";
            rep.limitations.push_back("PE/ELF/Mach-O/ZIP/DEX disindaki bicimler desteklenmez");
            return rep;
        }
        if (rep.evidence.empty()) {
            rep.limitations.push_back("bicim destegi disinda; yalniz entropi raporlandi");
            double H = shannon(data.data(), data.size());
            DetectionEvidence e;
            e.ruleId = "GEN-ENT-001";
            e.engine = "entropy";
            e.category = Cat::FORMAT;
            e.description = "dosya entropisi " + std::to_string((int)(H * 100) / 100.0);
            e.rawScore = 15;
            e.correlationGroup = "entropy:file";
            rep.evidence.push_back(e);
        }
    }

    // ---- fusion
    FusionDecision d = fuse(rep);
    rep.verdict = d.verdict;
    rep.primaryFamily = d.primaryFamily;
    rep.primaryCategory = d.primaryCategory;
    rep.primaryDetail = d.primaryDetail;
    rep.confidence = d.confidence;
    for (const auto& rz : d.reasons) rep.notes.push_back({"karar", rz});
    return rep;
}

// ---------------------------------------------------------------------------
// kategori çıkarımı (aile adından)
// ---------------------------------------------------------------------------
Cat catFromName(const std::string& fam) {
    std::string f = toLower(fam);
    auto has = [&](const char* k) { return f.find(k) != std::string::npos; };
    if (has("vmprotect") || has("themida") || has("enigma") || has("asprotect") ||
        has("safengine") || has("starforce") || has("denuvo") || has("jiagu") ||
        has("bangcle") || has("ijiami") || has("legu") || has("baidu") ||
        has("yidun") || has("dingxiang") || has("nq ") || has("nagain") ||
        has("chaosvm") || has("secneo") || has("dexguard") || has("virbox"))
        return Cat::PROTECTOR;
    if (has("confuser") || has("reactor") || has("obfuscator") || has("babel") ||
        has("dotfuscator") || has("eazfuscator"))
        return Cat::OBFUSCATOR;
    if (has("nsis") || has("inno") || has("installshield") || has("wise") ||
        has("7-zip sfx") || has("winrar sfx"))
        return Cat::INSTALLER;
    if (has("msvc") || has("gcc") || has("mingw") || has("go") || has("rust") ||
        has("delphi") || has("borland") || has("clang") || has("watcom") ||
        has("visual basic") || has("flutter") || has("unity") || has("godot") ||
        has("kotlin") || has("react native") || has("xamarin"))
        return Cat::COMPILER;
    if (has("pyinstaller") || has("py2exe") || has("nuitka"))
        return Cat::PACKER;
    return Cat::PACKER;   // bilinen packer aileleri varsayılanı
}

// ---------------------------------------------------------------------------
// dizin taraması
// ---------------------------------------------------------------------------
std::vector<DirRow> scanDir(const std::string& dir, const ScanOptions& opt) {
    namespace fs = std::filesystem;
    std::vector<DirRow> out;
    ScanOptions o = opt;
    o.withJson = false;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec), end;
         it != end; it.increment(ec)) {
        if (ec) break;
        if (!it->is_regular_file(ec)) continue;
        std::string p = it->path().string();
        if (p.size() > 4 && (p.substr(p.size() - 4) == ".rar" || p.substr(p.size() - 4) == ".zip" ||
            p.substr(p.size() - 4) == ".png" || p.substr(p.size() - 4) == ".jpg"))
            continue;
        DetectionReport r = scanFile(p, o);
        DirRow row;
        row.path = p;
        row.verdict = verdictStr(r.verdict);
        row.family = r.primaryFamily;
        row.fileType = r.fileType;
        row.confidence = r.confidence;
        out.push_back(std::move(row));
    }
    return out;
}



// ---------------------------------------------------------------------------
// rapor çıktıları
// ---------------------------------------------------------------------------
std::string reportToText(const DetectionReport& r) {
    std::string o;
    auto line = [&](const std::string& s) { o += s + "\n"; };
    line("================================================================");
    line(" PACKER FINDER GOD — " + (r.path.empty() ? std::string("( bellek )") : r.path));
    line("================================================================");
    line(" bicim        : " + r.fileType + (r.architecture.empty() ? std::string() : std::string(" / ") + r.architecture));
    line(" boyut        : " + fmtKb(r.fileSize));
    line(std::string(" KARAR        : ") + verdictStr(r.verdict) + " — " + verdictTr(r.verdict));
    if (!r.primaryFamily.empty())
        line(" ana aile     : " + r.primaryFamily + " (" + r.primaryCategory + ")");
    if (!r.primaryDetail.empty())
        line(" ana kanit    : " + r.primaryDetail);
    if (r.confidence > 0)
        line(" ozgulluk     : %" + std::to_string((int)r.confidence) +
             "  (KALIBRE EDILMEMIS skor — gercek olasilik iddia edilmez)");
    if (!r.error.empty())
        line(" hata         : " + r.error);
    if (!r.evidence.empty()) {
        line("");
        line(" KANITLAR (" + std::to_string(r.evidence.size()) + "):");
        for (const auto& e : r.evidence) {
            std::string off = e.fileOffset != UINT64_MAX ?
                (" @0x" + ([&]{ char b[32]; snprintf(b, sizeof b, "%llX",
                    (unsigned long long)e.fileOffset); return std::string(b); })()) : "";
            line("  [" + e.engine + "] " + e.ruleId + (e.family.empty() ? "" : (" (" + e.family + ")")) +
                 off + (e.provenance.empty() ? "" : (" {kanit: " + e.provenance + "}")));
            line("        " + e.description);
        }
    }
    if (!r.negativeEvidence.empty()) {
        line("");
        line(" NEGATIF KANITLAR (" + std::to_string(r.negativeEvidence.size()) + "):");
        for (const auto& e : r.negativeEvidence)
            line("  [" + e.engine + "] " + e.ruleId + " — " + e.description);
    }
    if (!r.notes.empty()) {
        line("");
        line(" NOTLAR:");
        for (const auto& n : r.notes) line("  " + n.first + ": " + n.second);
    }
    if (!r.limitations.empty()) {
        line("");
        line(" SINIRLAMALAR:");
        for (const auto& l : r.limitations) line("  - " + l);
    }
    return o;
}

std::string reportToJson(const DetectionReport& r, const std::string& extraField) {
    JsonWriter w;
    w.beginObject();
    w.key("schema");  w.val("pfgod-report-1");
    w.key("path");    w.val(r.path);
    w.key("fileType"); w.val(r.fileType);
    w.key("architecture"); w.val(r.architecture);
    w.key("fileSize"); w.val(r.fileSize);
    w.key("verdict"); w.val(verdictStr(r.verdict));
    w.key("verdictTr"); w.val(verdictTr(r.verdict));
    w.key("family");  w.val(r.primaryFamily);
    w.key("category"); w.val(r.primaryCategory);
    w.key("confidence"); w.val(r.confidence);
    if (!r.error.empty()) { w.key("error"); w.val(r.error); }
    w.key("evidence"); w.beginArray();
    for (const auto& e : r.evidence) {
        w.beginObject();
        w.key("ruleId"); w.val(e.ruleId);
        w.key("engine"); w.val(e.engine);
        w.key("family"); w.val(e.family);
        w.key("category"); w.val(catStr(e.category));
        if (e.fileOffset != UINT64_MAX) { w.key("offset"); w.val(e.fileOffset); }
        if (e.rva != UINT64_MAX)        { w.key("rva");    w.val(e.rva); }
        w.key("description"); w.val(e.description);
        w.key("correlationGroup"); w.val(e.correlationGroup);
        w.key("provenance"); w.val(e.provenance);
        w.key("specificity"); w.val(e.rawScore);
        w.endObject();
    }
    w.endArray();
    w.key("negativeEvidence"); w.beginArray();
    for (const auto& e : r.negativeEvidence) {
        w.beginObject();
        w.key("ruleId"); w.val(e.ruleId);
        w.key("description"); w.val(e.description);
        w.key("correlationGroup"); w.val(e.correlationGroup);
        w.endObject();
    }
    w.endArray();
    w.key("notes"); w.beginArray();
    for (const auto& n : r.notes) { w.beginObject(); w.key("k"); w.val(n.first); w.key("v"); w.val(n.second); w.endObject(); }
    w.endArray();
    w.key("limitations"); w.beginArray();
    for (const auto& l : r.limitations) w.val(l);
    w.endArray();
    // [v1.1.0] --unpack gerçek boru hattı raporu (opsiyonel alan)
    if (!extraField.empty()) {
        w.key("unpack");
        w.raw(extraField);   // önceden-oluşturulmuş JSON gövdesi (unpackReportToJson)
    }
    w.endObject();
    return w.str();
}

} // namespace pfg
