#include "analyzer.hpp"
#include "hardcore.hpp"
#include "sigengine.hpp"
#include "up_carve.hpp"
#include <cstdio>
#include <cmath>
#include <cstring>

namespace thanos {

// ============================================================================
// [A] Entropi motoru — THANOS+ v2
// ============================================================================
EngineResult EntropyEngine::run(BinaryInfo& bin, EntropyDetail& detail) {
    EngineResult r;
    r.stone = 'A';
    r.key = "entropy";
    r.name = "A — Entropi & İstatistik Analizi";
    double t0 = nowMs();
    int score = 0;
    auto add = [&](const char* id, const char* title, std::string d, Sev sev, std::string fam = "", const char* src = "") {
        r.findings.push_back({id, title, d, sev, fam, src});
        score += sev == Sev::CRITICAL ? 30 : sev == Sev::HIGH ? 20 : sev == Sev::MEDIUM ? 10 : 4;
    };

    const size_t MAX_SCAN = 64 * 1024 * 1024;   // entropy-map MAX_SCAN
    size_t n = std::min(bin.data.size(), MAX_SCAN);
    if (!n) { r.verdict = Verdict::UNKNOWN; r.ms = nowMs() - t0; return r; }

    // Spinel bütçesi — v2: KÜMÜLATİF (her bölüm ölçümünde düşülür;
    // v1 bölüm-başına kontrol ediyordu → kuadratik patlama koruması yoktu)
    uint64_t budget = (uint64_t)bin.data.size() * 32 + 16ull * 1024 * 1024;

    // ---- dosya-geneli ----
    EntropyStats fs = entropyStats(bin.data.data(), n);
    detail.fileEntropy = fs.entropy;
    detail.chiSquare = fs.chiSquare;
    detail.printable = fs.printable;
    detail.zeroRatio = fs.zeroRatio;
    if (fs.entropy >= 7.8 && n >= 256)
        add("A.FILE_EXTREME", "Dosya entropisi aşırı yüksek — şifrelenmiş olabilir",
            std::string("H=") + std::to_string(fs.entropy).substr(0, 5) + " (≥7.8: sıkıştırma değil şifreleme bandı)",
            Sev::HIGH, "", "DIE-php/binscope");
    else if (fs.entropy >= 7.2 && n >= 256)   // Spinel: min_packed_size
        add("A.FILE_ENTROPY", "Dosya entropisi yüksek (sıkıştırılmış/şifreli)",
            std::string("H=") + std::to_string(fs.entropy).substr(0, 5) + " — " + entropyClass(fs.entropy),
            fs.entropy >= 7.5 ? Sev::HIGH : Sev::MEDIUM, "", "Spinel/pe-anomaly");
    else if (fs.entropy >= 6.8)
        add("A.FILE_ENTROPY_ELEV", "Dosya entropisi yükselmiş",
            std::string("H=") + std::to_string(fs.entropy).substr(0, 5), Sev::LOW, "", "pe-anomaly");

    // ---- THANOS+ v2: 5-parça segment profili (PacketDetector — log2 düzeltmesiyle) ----
    for (int seg = 0; seg < 5; ++seg) {
        size_t a = n * seg / 5, b = n * (seg + 1) / 5;
        if (b > a) detail.segProfile[seg] = entropyStats(bin.data.data() + a, b - a).entropy;
    }
    double segSpread = 0;
    for (int i = 0; i < 5; ++i) segSpread = std::max(segSpread, std::abs(detail.segProfile[i] - detail.segProfile[4]));
    // dosyanın yalnız bir kısmı yüksek entropili → kısmi paketleme
    if (detail.segProfile[0] < 5.0 && *std::max_element(detail.segProfile, detail.segProfile + 5) >= 7.2)
        add("A.PARTIAL_PACK", "Kısmi paketleme deseni", "ilk segment düşük, sonrası yüksek entropili (prof: " +
            std::to_string(detail.segProfile[0]).substr(0, 4) + " → " +
            std::to_string(*std::max_element(detail.segProfile, detail.segProfile + 5)).substr(0, 4) + ")",
            Sev::MEDIUM, "", "PacketDetector");

    // ---- THANOS+ v2: ilk 64×256B blok entropi min/max (DIE-php) ----
    {
        size_t bn = std::min<size_t>(n / 256, 64);
        if (bn >= 4) {
            detail.blockMin = 8.0; detail.blockMax = 0.0;
            for (size_t i = 0; i < bn; ++i) {
                double h = entropyStats(bin.data.data() + i * 256, 256).entropy;
                detail.blockMin = std::min(detail.blockMin, h);
                detail.blockMax = std::max(detail.blockMax, h);
            }
        }
    }

    // ---- bölüm bazlı ----
    auto isDebugSection = [&](const std::string& nm) {
        std::string l = toLower(nm);
        return l.find("debug") != std::string::npos || l.find("symtab") != std::string::npos ||
               l.find("strtab") != std::string::npos || l == ".comment" || l.find("note") == 0;
    };
    double maxCode = -1; std::string maxCodeName;
    for (auto& s : bin.sections) {
        if (!s.rawsize || s.rawoff >= bin.data.size()) continue;
        uint64_t meas = std::min<uint64_t>(s.rawsize, s.vsize ? s.vsize : s.rawsize);
        meas = std::min<uint64_t>(meas, 8 * 1024 * 1024);
        if ((uint64_t)s.rawoff + meas > bin.data.size()) meas = bin.data.size() - s.rawoff;
        if (isDebugSection(s.name)) continue;
        if ((uint64_t)meas > budget) { s.entropy = -1; continue; }  // v2: bütçe tükendi (kümülatif)
        budget -= meas;                                             // v2: düş
        detail.analyzedBytes += meas;
        if (meas < 16) continue;
        EntropyStats st = entropyStats(&bin.data[s.rawoff], (size_t)meas);
        s.entropy = st.entropy;
        bool rsrcExempt = toLower(s.name).find("rsrc") != std::string::npos;
        bool exec = s.peExec;
        // Spinel: entropi her boyutta hesaplanır; is_packed bayrağı ≥256 ister
        if (exec && !rsrcExempt) {
            if (st.entropy > maxCode) { maxCode = st.entropy; maxCodeName = s.name; }
            if (st.entropy >= 7.2 && meas >= 256)
                add("A.SEC_ENTROPY", "Kod bölümü entropisi yüksek",
                    s.name + " H=" + std::to_string(st.entropy).substr(0, 5) + " (" + entropyClass(st.entropy) + ")",
                    st.entropy >= 7.4 ? Sev::HIGH : Sev::MEDIUM, "", "Spinel/PE-Informer");
        } else if (!rsrcExempt) {
            // THANOS+ v2: exec olmayan bölümler için pe-anomaly yükselmiş bant (6.8-7.6)
            if (st.entropy >= 7.6 && meas >= 256)
                add("A.SEC_ENTROPY_HIGH", "Bölüm entropisi çok yüksek",
                    s.name + " H=" + std::to_string(st.entropy).substr(0, 5), Sev::MEDIUM, "", "DIE-Zprotect/VMProtect");
            else if (st.entropy > 6.8 && st.entropy <= 7.5 && meas >= 256)
                add("A.SEC_ENTROPY_ELEV", "Bölüm entropisi yükselmiş (exec değil)",
                    s.name + " H=" + std::to_string(st.entropy).substr(0, 5), Sev::LOW, "", "pe-anomaly");
        }
        if (st.entropy >= 7.5 && exec && meas >= 256)
            add("A.PROTECTOR_ENTROPY", "Protector-seviye entropi",
                s.name + " H=" + std::to_string(st.entropy).substr(0, 5) + " (Themida/VMProtect bandı)", Sev::HIGH, "", "DIE protector_*.sg");
        if (st.entropy >= 7.8 && meas >= 256)
            add("A.EXTREME_ENTROPY", "Aşırı entropi — şifreleme şüphesi",
                s.name + " H=" + std::to_string(st.entropy).substr(0, 5) + " (≥7.8)", Sev::HIGH, "", "DIE-php");
        // DosX ResourceHighEntropy: .rsrc >7.4 & >4096 (muafiyet TERSİ — kaynak şifrelemesi)
        if (toLower(s.name) == ".rsrc" && st.entropy > 7.4 && meas > 4096)
            add("A.RSRC_ENTROPY", "Kaynak bölümü entropisi yüksek",
                ".rsrc H=" + std::to_string(st.entropy).substr(0, 5) + " — gömülü şifreli yük", Sev::MEDIUM, "", "DIE-DosX");
    }
    detail.codeEntropy = maxCode;
    detail.codeSection = maxCodeName;

    // ---- overlay entropisi ----
    if (bin.overlay.present && bin.overlay.size >= 256 && bin.overlay.offset < bin.data.size()) {
        size_t ov = std::min<uint64_t>(bin.overlay.size, 4 * 1024 * 1024);
        EntropyStats os = entropyStats(&bin.data[bin.overlay.offset], ov);
        bin.overlay.entropy = os.entropy;
        if (os.entropy >= 7.0)
            add("A.OVERLAY_ENTROPY", "Overlay sıkıştırılmış görünüyor",
                "H=" + std::to_string(os.entropy).substr(0, 5), Sev::MEDIUM, "", "DIE overlay kuralları");
    }

    // ---- kayan pencere + bölgeler (Spinel varsayılanları) ----
    size_t win = std::min<size_t>(1024, n);
    size_t step = std::max<size_t>(win / 4, 1);
    detail.window = win; detail.step = step;
    detail.windowEntropy = slidingWindowEntropy(bin.data.data(), n, win, step);
    detail.hotRegions = findHighEntropyRegions(detail.windowEntropy, win, step, 7.2);
    detail.gaps = findLowEntropyGaps(detail.windowEntropy, win, step, 0.5, 4);  // entropy-map gaps
    if (detail.hotRegions.size() == 1 && detail.hotRegions[0].end - detail.hotRegions[0].start >= n / 2)
        add("A.UNIFORM_HIGH", "Dosyanın tamamı yüksek entropili tek bölge",
            "tekdüze sıkıştırma/şifreleme deseni", Sev::MEDIUM, "", "entropy-map regions");

    // ---- THANOS+ v2: carve — gömülü nesneler (entropy-map carve.py) ----
    // AVENGERS: up_carve ile BİRLEŞTİRİLDİ — boyut çözücüler (PNG IEND yürüyüşü,
    // ZIP EOCD+yorum, JPEG EOI), kabul-reddi, miras-boyut, neoz genişletilmiş
    // magic kümesi ve 64MiB tarama sınırı (carve.py:8/124-175)
    if (bin.isPE || bin.isELF || bin.isMachO) {
        up::CarveReport rep = up::carve_objects(bin.data.data(), bin.data.size());
        int peCnt = 0, zipCnt = 0, other = 0;
        size_t resolved = 0;
        for (const auto& o : rep.objects) {
            if (o.kind.find("PE") != std::string::npos) ++peCnt;
            else if (o.kind.find("ZIP") != std::string::npos || o.kind.find("7-Zip") != std::string::npos ||
                     o.kind.find("RAR") != std::string::npos) ++zipCnt;
            else ++other;
            if (o.sizeResolved) ++resolved;
        }
        if (peCnt > 0)
            add("A.EMBEDDED_PE", "Gömülü PE bulundu",
                std::to_string(peCnt) + " adet — dropper/paketçi yükü"
                + (resolved ? (" (" + std::to_string(resolved) + " boyutu çözülmüş)") : ""),
                Sev::HIGH, "", "entropy-map carve");
        if (zipCnt > 0)
            add("A.EMBEDDED_ARCHIVE", "Gömülü arşiv", std::to_string(zipCnt) + " adet ZIP/7z/RAR", Sev::LOW, "", "entropy-map carve");
        if (other > 0 && other + peCnt + zipCnt >= 3)
            add("A.EMBEDDED_MISC", "Gömülü nesneler (çeşitli)",
                std::to_string(other) + " ek nesne (PNG/JPEG/PDF/OLE/dex/MP4...)", Sev::LOW, "", "entropy-map carve + neoz fileinfo");
    }

    // ---- entropy-map sinyalleri ----
    if (fs.zeroRatio > 0.9) add("A.SPARSE", "Dosya çoğunlukla null bayt", "zero=" + std::to_string(int(fs.zeroRatio * 100)) + "%", Sev::INFO, "", "entropy-map");
    if (fs.printable > 0.8 && fs.entropy < 4.0) r.findings.push_back({"A.TEXT_LIKE", "Metin ağırlıklı içerik", "printable=" + std::to_string(int(fs.printable * 100)) + "%", Sev::INFO, "", "entropy-map"});

    r.score = std::min(100, score);
    bool strong = false;
    for (auto& f : r.findings) if (f.sev == Sev::HIGH || f.sev == Sev::CRITICAL) strong = true;
    r.verdict = strong || r.score >= 45 ? Verdict::PACKED : r.score >= 20 ? Verdict::SUSPICIOUS : Verdict::CLEAN;
    r.ms = nowMs() - t0;
    return r;
}

// ============================================================================
// [N] Metadata motoru — THANOS+ v2
// ============================================================================
std::string MetadataEngine::linkerFromRich(const BinaryInfo& bin) {
    if (!bin.hasRich) return "";
    uint32_t bestBuild = 0; std::string best;
    for (auto& [compid, build, count] : bin.richEntries) {
        if (build > bestBuild) {
            extern const char* richCompidLookup(uint32_t compid, uint16_t build);
            const char* nm = richCompidLookup(compid, build);
            if (nm && *nm) { bestBuild = build; best = nm; }
        }
    }
    return best;
}

// THANOS+ v2: PE-Informer GetLinkerStringWithoutRich tablosu (v1'de stub idi!)
// Rich yokken Major.Minor linker sürümünden derleyici/linker kimliği.
std::string MetadataEngine::linkerFromFallback(const BinaryInfo& bin) {
    int maj = bin.majorLinker, min = bin.minorLinker;
    char buf[160];
    // THANOS_PLUS_HARDCORE: radoi-teodor detect-it-easy-php detaylı linker haritası
    // (14.10-19 → VS2017 · 14.20-29 → VS2019 · 14.30-49 → VS2022)
    if (maj == 2 && min == 25) return "Borland Delphi / C++ Builder (2.25) — VEYA UPX (2.25 yazar!)";
    if (maj == 2 && min > 25)  { snprintf(buf, sizeof buf, "MinGW / GCC (GNU ld %d.%d)", maj, min); return buf; }
    if (maj == 3)              return "Go compiler";
    if (maj == 6 && min == 0)  return "Visual Studio 6.0";
    if (maj == 14 && min >= 10 && min <= 19) { snprintf(buf, sizeof buf, "Visual Studio 2017 (linker 14.%d)", min); return buf; }
    if (maj == 14 && min >= 20 && min <= 29) { snprintf(buf, sizeof buf, "Visual Studio 2019 (linker 14.%d)", min); return buf; }
    if (maj == 14 && min >= 30)              { snprintf(buf, sizeof buf, "Visual Studio 2022 (linker 14.%d)", min); return buf; }
    if (maj >= 8)              { snprintf(buf, sizeof buf, "Microsoft Visual Studio (%d)", maj); return buf; }
    if (maj == 0 && min == 0)  return "";
    snprintf(buf, sizeof buf, "Unknown Linker (%d.%d)", maj, min);
    return buf;
}

EngineResult MetadataEngine::run(const BinaryInfo& bin) {
    EngineResult r;
    r.stone = 'N';
    r.key = "metadata";
    r.name = "N — Nitelik & Metadata (Rich/Header)";
    double t0 = nowMs();
    int score = 0, negScore = 0;
    auto add = [&](const char* id, const char* title, std::string d, Sev sev, std::string fam = "", const char* src = "") {
        r.findings.push_back({id, title, d, sev, fam, src});
        if (sev == Sev::INFO) return;
        if (id[0] == 'N' && id[2] == '-') negScore += 6;
        else score += sev == Sev::CRITICAL ? 30 : sev == Sev::HIGH ? 20 : sev == Sev::MEDIUM ? 10 : 4;
    };

    // ---- THANOS_PLUS_HARDCORE: Go/Rust derleyici kimliği (FLOSS identify.py — biçim bağımsız) ----
    {
        CompilerDetect go = detectGoCompiler(bin);
        if (!go.language.empty())
            r.findings.push_back({"N.-GO_COMPILER", "Go ikilisi",
                "Go " + go.version + " — " + go.detail, Sev::INFO, "Go", "FLOSS/identify.py"});
        CompilerDetect rs = detectRustCompiler(bin);
        if (!rs.language.empty())
            r.findings.push_back({"N.-RUST_COMPILER", "Rust ikilisi",
                "Rust " + rs.version + " — " + rs.detail, Sev::INFO, "Rust", "FLOSS/identify.py"});
    }

    if (bin.isPE) {
        // ---- Rich header ----
        if (bin.hasRich && bin.richEntries.size() >= 3) {
            std::string linker = linkerFromRich(bin);
            if (linker.empty()) linker = linkerFromFallback(bin);   // v2: fallback
            add("N.-RICH_PRESENT", "Rich header mevcut ve geçerli",
                linker.empty() ? std::to_string(bin.richEntries.size()) + " giriş" : linker,
                Sev::INFO, "", "PE-Informer");
            // DosX: Rich var + debug dizini yok → bilgi kazıtılmış
            if (!bin.hasDebugDir)
                add("N.DEBUG_STRIPPED", "Rich var ama debug dizini yok", "bilgi kazıtılmış (bağlama-sonrası değişiklik)", Sev::LOW, "", "DIE-DosX");
        } else if (!bin.isDotNet) {
            bool msvcHint = false;
            for (const auto& d : bin.imports) {
                std::string l = toLower(d.name);
                if (l.find("msvcp") != std::string::npos || l.find("msvcrt") != std::string::npos ||
                    l.find("vcruntime") != std::string::npos || l.find("ucrtbase") != std::string::npos) msvcHint = true;
            }
            // v2: linker fallback ile MSVC/GCC tespiti — Rich yokluğu bağlamı zenginleşir
            std::string fb = linkerFromFallback(bin);
            if (msvcHint || (fb.find("Visual Studio") != std::string::npos))
                add("N.RICH_MISSING", "Rich header yok ama MSVC bağlamı var",
                    std::string("packer'lar Rich başlığını siler") + (fb.empty() ? "" : " (linker: " + fb + ")"),
                    Sev::MEDIUM, "", "PE-Informer/DIE");
        }
        // ---- PDB ----
        if (!bin.pdbPath.empty())
            add("N.-PDB", "Debug PDB yolu mevcut", bin.pdbPath, Sev::INFO, "", "DIE scanForDebugData");
        else if (bin.isPE && !bin.isDotNet)
            add("N.PDB_MISSING", "Debug dizini/PDB yok", "packer'lar debug bilgisini atar (zayıf sinyal)", Sev::LOW, "", "DIE scanForDebugData");
        // ---- .NET ----
        if (bin.isDotNet)
            add("N.DOTNET", ".NET derlemesi", "COM descriptor mevcut — packer taraması .NET akışlarına göre yorumlanır", Sev::INFO, "", "DIE isNet");
        // ---- version info içinde packer imleri ----
        for (auto& [k, v] : bin.versionInfo) {
            std::string lv = toLower(v);
            for (const char* kw : {"upx", "aspack", "themida", "vmprotect", "enigma", "nsis", "installshield", "inno", "mpress", "pecompact", "confuserex"}) {
                if (lv.find(kw) != std::string::npos) {
                    char buf[256];
                    snprintf(buf, sizeof buf, "%s = %s", k.c_str(), v.c_str());
                    std::string fam = normalizeFamily(kw);
                    add("N.VERSION_MARKER", "Version bilgisinde packer imi", buf, Sev::HIGH, fam, "DIE getVersionStringInfo");
                    break;
                }
            }
        }
        // ---- manifest imleri ----
        if (!bin.manifest.empty()) {
            std::string lm = toLower(bin.manifest);
            if (lm.find("nullsoft") != std::string::npos || lm.find("nsis") != std::string::npos)
                add("N.MANIFEST_MARKER", "Manifest'te NSIS imi", "Nullsoft Install System", Sev::HIGH, "NSIS", "DIE installer_NSS.1.sg");
        }
        // ---- zaman damgası anomalileri (v2: eski damga eklendi — DosX) ----
        if (bin.timestamp != 0 && bin.timestamp > 1900000000u)
            add("N.TIMESTAMP_FUTURE", "Gelecek tarihli zaman damgası", "packer/derleyici uydurma damgası", Sev::LOW, "", "genel");
        else if (bin.timestamp != 0 && bin.timestamp < 631152000u)
            add("N.TIMESTAMP_ANCIENT", "1990 öncesi zaman damgası", "PE biçimi 1993'ten önce yok — uydurma", Sev::LOW, "", "DIE-DosX");
        else if (bin.timestamp == 0)
            add("N.TIMESTAMP_ZERO", "Sıfır zaman damgası", "bazı packer'lar damgayı sıfırlar", Sev::LOW, "", "genel");
        // ---- THANOS_PLUS_HARDCORE: MSVC build-ID → sürüm (radoi-teodor php) ----
        if (bin.hasRich) {
            uint32_t bestBuild = 0;
            for (auto& [compid, build, count] : bin.richEntries) bestBuild = std::max<uint32_t>(bestBuild, build);
            const char* vs = nullptr;
            if (bestBuild == 50727) vs = "VS2005";
            else if (bestBuild == 21022) vs = "VS2008";
            else if (bestBuild == 30729) vs = "VS2008 SP1";
            else if (bestBuild == 40219) vs = "VS2010 SP1";
            else if (bestBuild >= 23026) vs = "VS2015+";
            if (vs) r.findings.push_back({"N.-MSVC_BUILD", "MSVC build kimliği",
                std::string(vs) + " (Rich build " + std::to_string(bestBuild) + ")", Sev::INFO, "", "radoi-teodor/php"});
        }
        // ---- THANOS_PLUS_HARDCORE: bilinen çalışma-zamanı DLL'leri (radoi-teodor) ----
        {
            static const struct { const char* dll; const char* runtime; } RT[] = {
                {"python3", "CPython"}, {"python27", "CPython 2.7"}, {"lua5", "Lua"},
                {"node.dll", "Node.js"}, {"qt5core", "Qt5"}, {"qt6core", "Qt6"},
                {"wxmsw30u", "wxWidgets"}, {"wxmsw28u", "wxWidgets"},
                {"libgcc_s_seh", "GCC (MinGW-w64)"}, {"libstdc++-6", "GCC (libstdc++)"},
                {"libwinpthread", "MinGW pthreads"}, {"vcruntime", "MSVC CRT"},
                {"mscoree", ".NET CLR"}, {"javavm", "Java"}, {"glib-2", "GLib"},
            };
            for (const auto& d : bin.imports) {
                std::string l = toLower(d.name);
                for (const auto& rt : RT)
                    if (l.find(rt.dll) != std::string::npos) {
                        r.findings.push_back({"N.-RUNTIME_DLL", "Çalışma-zamanı bağlamı",
                            std::string(rt.runtime) + " (" + d.name + ")", Sev::INFO, "", "radoi-teodor/php"});
                        break;
                    }
            }
        }
        // ---- v2: koruma bayrakları raporu (binscope — bilgi) ----
        if (!bin.aslrOn) r.findings.push_back({"N.NO_ASLR", "ASLR kapalı", "DYNAMIC_BASE bayrağı yok", Sev::INFO, "", "binscope"});
        if (!bin.nxOn)  r.findings.push_back({"N.NO_NX", "NX/DEP kapalı", "NX_COMPAT bayrağı yok", Sev::INFO, "", "binscope"});
        if (bin.data.size() > 65536 && !bin.hasResources && !bin.isDLL)
            r.findings.push_back({"N.NO_VERSIONINFO", "Version kaynağı yok", "üretim yazılımında seyrek (zayıf sinyal)", Sev::INFO, "", "DIE-DosX"});
    } else if (bin.isELF) {
        if (!bin.elfComment.empty())
            add("N.-ELF_COMMENT", "ELF .comment mevcut", bin.elfComment, Sev::INFO, "", "DIE compiler_gcc.4.sg");
        else if (bin.entryInSectionTable)
            add("N.ELF_NO_COMMENT", ".comment bölümü yok", "paketlenmiş ELF'lerde kaldırılır (zayıf sinyal)", Sev::LOW, "", "DIE ELF kuralları");
        if (!bin.neededLibs.empty()) {
            std::string libs;
            for (size_t i = 0; i < bin.neededLibs.size() && i < 8; ++i)
                libs += (i ? ", " : "") + bin.neededLibs[i];
            r.findings.push_back({"N.ELF_NEEDED", "DT_NEEDED kütüphaneleri", libs, Sev::INFO, "", "binscope/neoz"});
        }
        if (bin.elfStripped)
            r.findings.push_back({"N.ELF_STRIPPED", "Sembol tablosu yok (stripped)", "elfStripped — paketleyiciler sembolleri atar", Sev::LOW, "", "binscope"});
    }

    r.score = std::max(0, std::min(100, score - negScore));
    bool strong = false;
    for (auto& f : r.findings) if (f.sev == Sev::HIGH || f.sev == Sev::CRITICAL) strong = true;
    r.verdict = strong ? Verdict::PACKED : r.score >= 25 ? Verdict::SUSPICIOUS
               : (bin.isPE || bin.isELF || bin.isMachO) ? Verdict::CLEAN : Verdict::UNKNOWN;
    r.ms = nowMs() - t0;
    return r;
}

} // namespace thanos
