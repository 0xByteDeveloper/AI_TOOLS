// ============================================================================
// DEV_PLUS — up_engine.cpp
// Planlayıcı + envanter + orkestratör — knowledge/*.inc ile beslenir.
// ============================================================================
#include "up_engine.hpp"
#include "knowledge/unpack_graphs.inc"
#include "knowledge/tool_inventory.inc"
#include "up_crypt.hpp"
#include "up_carve.hpp"
#include <cstdio>
#include <cstring>
#include <algorithm>

namespace thanos { namespace up {

// ---------------------------------------------------------------- aile eşleme
// v5.0 bulucunun SssMatch'inden (family/version) aile anahtarı çıkar
static const char* familyFromDetect(const std::string& f, const std::string& ver) {
    std::string fl;
    for (char c : f) fl.push_back(char(c >= 'A' && c <= 'Z' ? c + 32 : c));
    if (fl.find("vmprotect") != std::string::npos || fl.find("vmp") == 0) return "VMProtect";
    if (fl.find("themida") != std::string::npos || fl.find("winlicense") != std::string::npos) return "Themida";
    if (fl.find("enigma") != std::string::npos) return "Enigma";
    if (fl.find("confuserex") != std::string::npos) return "ConfuserEx";
    if (fl.find("eazfuscator") != std::string::npos) return "Eazfuscator";
    if (fl.find("reactor") != std::string::npos) return ".NET Reactor";
    if (fl.find("smartassembly") != std::string::npos) return "SmartAssembly";
    if (fl.find("de4dot") != std::string::npos || (fl.find(".net") != std::string::npos))
        return "de4dot .NET";
    if (fl.find("upx") != std::string::npos) return "UPX";
    if (fl.find("asprotect") != std::string::npos || fl.find("armadillo") != std::string::npos ||
        fl.find("telock") != std::string::npos || fl.find("pecompact") != std::string::npos ||
        fl.find("mpress") != std::string::npos || fl.find("nspack") != std::string::npos ||
        fl.find("aspack") != std::string::npos || fl.find("molebox") != std::string::npos ||
        fl.find("exeprotor") != std::string::npos || fl.find("petite") != std::string::npos)
        return "Klasik PE";
    if (fl.find("pyinstaller") != std::string::npos || fl.find("pyi") == 0) return "PyInstaller";
    if (fl.find("electron") != std::string::npos || fl.find("asar") != std::string::npos) return "Electron asar";
    if (fl.find("wxapkg") != std::string::npos || fl.find("wechat") != std::string::npos) return "wxapkg";
    if (fl.find("nsis") != std::string::npos || fl.find("inno") != std::string::npos ||
        fl.find("installshield") != std::string::npos || fl.find("msi") != std::string::npos)
        return "Kurulum";
    if (fl.find("android") != std::string::npos || fl.find("dex") != std::string::npos ||
        fl.find("apk") != std::string::npos || fl.find("legu") != std::string::npos ||
        fl.find("bangcle") != std::string::npos || fl.find("ijiami") != std::string::npos ||
        fl.find("360") != std::string::npos || fl.find("nagain") != std::string::npos)
        return "Android";
    if (fl.find("javascript") != std::string::npos || fl.find("jsfuck") != std::string::npos ||
        fl.find("obfuscator.io") != std::string::npos) return "JavaScript";
    if (fl.find("java") != std::string::npos || fl.find("jar") != std::string::npos) return "Java JVM";
    if (fl.find("autoit") != std::string::npos || fl.find("a3x") != std::string::npos) return "AutoIt";
    if (fl.find("binwalk") != std::string::npos || fl.find("firmware") != std::string::npos ||
        fl.find("squashfs") != std::string::npos || fl.find("uimage") != std::string::npos ||
        fl.find("trx") != std::string::npos) return "Firmware IoT";
    if (fl.find("novmp") != std::string::npos || fl.find("vtil") != std::string::npos ||
        fl.find("devirt") != std::string::npos) return "Devirt VM";
    if (fl.find("unipacker") != std::string::npos || fl.find("qiling") != std::string::npos ||
        fl.find("speakeasy") != std::string::npos || fl.find("emulator") != std::string::npos)
        return "Emülatör";
    if (fl.find("hermes") != std::string::npos || fl.find("bytenode") != std::string::npos)
        return "Electron asar";
    if (fl.find("renpy") != std::string::npos || fl.find("unity") != std::string::npos ||
        fl.find("godot") != std::string::npos || fl.find("il2cpp") != std::string::npos ||
        fl.find("unreal") != std::string::npos) return "Oyun";
    (void)ver;
    return "";
}

static const KFamily* findFamily(const char* key) {
    for (int i = 0; i < kFamilyCount; ++i)
        if (strcmp(kFamilies[i]->key, key) == 0) return kFamilies[i];
    return nullptr;
}

// aileye uygulanabilir araçlar (rolls/packs eşleşmesi)
static std::vector<const KTool*> toolsForFamily(const std::string& famKey, const KFamily* fam) {
    std::vector<const KTool*> out;
    std::string fk = famKey;
    for (char& c : fk) c = char(c >= 'A' && c <= 'Z' ? c + 32 : c);
    for (int i = 0; i < kToolCount; ++i) {
        const KTool* t = &kTools[i];
        std::string pk = t->packs;
        for (char& c : pk) c = char(c >= 'A' && c <= 'Z' ? c + 32 : c);
        bool hit = false;
        if (fam) {
            std::string fkey = fam->key;
            for (char& c : fkey) c = char(c >= 'A' && c <= 'Z' ? c + 32 : c);
            if (pk.find(fkey) != std::string::npos) hit = true;
        }
        if (!hit && fk.find("vmprotect") != std::string::npos &&
            (pk.find("vmp") != std::string::npos || pk.find("vmprotect") != std::string::npos ||
             strcmp(t->id, "scylla") == 0 || strcmp(t->id, "scyllahide") == 0 ||
             strcmp(t->id, "kozdbg") == 0 || strcmp(t->id, "unipacker") == 0 ||
             strcmp(t->id, "novmp") == 0 || strcmp(t->id, "x64dbg") == 0)) hit = true;
        if (!hit && fk.find("themida") != std::string::npos &&
            (strcmp(t->id, "unipacker") == 0 || strcmp(t->id, "scylla") == 0 ||
             strcmp(t->id, "x64dbg") == 0)) hit = true;
        if (!hit && fk.find(".net") != std::string::npos &&
            (strcmp(t->id, "de4dot") == 0 || strcmp(t->id, "dnspy") == 0 ||
             strcmp(t->id, "ilspy") == 0)) hit = true;
        if (!hit && fk.find("upx") != std::string::npos && strcmp(t->id, "upx") == 0) hit = true;
        if (!hit && fk.find("pyinstaller") != std::string::npos &&
            strcmp(t->id, "pyinstxtractor") == 0) hit = true;
        if (!hit && fk.find("kurulum") != std::string::npos &&
            (strcmp(t->id, "innoextract") == 0 || strcmp(t->id, "lessmsi") == 0)) hit = true;
        if (!hit && fk.find("wxapkg") != std::string::npos &&
            (strcmp(t->id, "killwxapkg") == 0 || strcmp(t->id, "wxappunpacker") == 0)) hit = true;
        if (!hit && fk.find("javascript") != std::string::npos &&
            (strcmp(t->id, "webcrack") == 0 || strcmp(t->id, "synchrony") == 0 ||
             strcmp(t->id, "de4js") == 0)) hit = true;
        if (!hit && fk.find("android") != std::string::npos &&
            (strcmp(t->id, "blackdex") == 0 || strcmp(t->id, "dex2jar") == 0 ||
             strcmp(t->id, "jadx") == 0 || strcmp(t->id, "apktool") == 0)) hit = true;
        if (!hit && fk.find("firmware") != std::string::npos && strcmp(t->id, "binwalk") == 0) hit = true;
        if (!hit && fk.find("devirt") != std::string::npos &&
            (strcmp(t->id, "novmp") == 0 || strcmp(t->id, "vtil") == 0 ||
             strcmp(t->id, "remill") == 0)) hit = true;
        if (!hit && fk.find("emlat") != std::string::npos || fk.find("emülat") != std::string::npos) {
            if (strcmp(t->id, "unipacker") == 0 || strcmp(t->id, "qiling") == 0 ||
                strcmp(t->id, "speakeasy") == 0) hit = true;
        }
        if (!hit && fk.find("autoit") != std::string::npos && strcmp(t->id, "myaut2exe") == 0) hit = true;
        if (hit) out.push_back(t);
    }
    return out;
}

// ---------------------------------------------------------------- plan
UnpackPlan planForFamily(const std::string& familyKey) {
    UnpackPlan p;
    const KFamily* f = findFamily(familyKey.c_str());
    if (!f) { p.valid = false; return p; }
    p.valid = true;
    p.family = f->key;
    p.plantype = f->plantype;
    p.warn = f->warn ? f->warn : "";
    auto tools = toolsForFamily(p.family, f);
    for (int i = 0; i < f->nstages; ++i) {
        const KStage& s = f->stages[i];
        PlanStage ps;
        ps.index = i + 1;
        ps.id = s.id;
        ps.title = s.title;
        ps.action = s.action;
        ps.source = s.src;
        // aşama anahtar eşleşmesiyle araç öner
        std::string tl = s.title;
        for (char& c : tl) c = char(c >= 'A' && c <= 'Z' ? c + 32 : c);
        std::string al = s.action;
        for (char& c : al) c = char(c >= 'A' && c <= 'Z' ? c + 32 : c);
        for (const KTool* t : tools) {
            std::string rn = t->role;
            for (char& c : rn) c = char(c >= 'A' && c <= 'Z' ? c + 32 : c);
            if (tl.find("iat") != std::string::npos &&
                rn.find("iat") != std::string::npos) { ps.tools.push_back(t->name); continue; }
            if (tl.find("anti") != std::string::npos &&
                (rn.find("anti") != std::string::npos || rn.find("hata ayik") != std::string::npos))
                { ps.tools.push_back(t->name); continue; }
            if (tl.find("devirt") != std::string::npos && rn.find("devirt") != std::string::npos)
                { ps.tools.push_back(t->name); continue; }
            if ((tl.find("dump") != std::string::npos) && rn.find("iat") != std::string::npos)
                { ps.tools.push_back(t->name); continue; }
            if (tl.find("emülasyon") != std::string::npos && rn.find("emül") != std::string::npos)
                { ps.tools.push_back(t->name); continue; }
            if (tl.find("statik") != std::string::npos && rn.find("statik") != std::string::npos)
                { ps.tools.push_back(t->name); continue; }
        }
        // tekrarları ayıkla
        std::sort(ps.tools.begin(), ps.tools.end());
        ps.tools.erase(std::unique(ps.tools.begin(), ps.tools.end()), ps.tools.end());
        p.stages.push_back(std::move(ps));
    }
    // statik yol?
    std::string fk = p.family;
    for (char& c : fk) c = char(c >= 'A' && c <= 'Z' ? c + 32 : c);
    if (fk.find("upx") != std::string::npos) p.statikYol = "upx";
    else if (fk.find("pyinstaller") != std::string::npos) p.statikYol = "pyinstaller";
    else if (fk.find("asar") != std::string::npos) p.statikYol = "asar";
    else if (fk.find("wxapkg") != std::string::npos) p.statikYol = "wxapkg";
    return p;
}

UnpackPlan planForFile(const Bytes& data, const std::string& fileName) {
    UnpackPlan p;
    // biçim
    FileFormat ff = detectFormat(data);
    const char* ffs = ff == FileFormat::PE32 ? "PE32" : ff == FileFormat::PE32_PLUS ? "PE32+"
                    : ff == FileFormat::ELF32 ? "ELF32" : ff == FileFormat::ELF64 ? "ELF64"
                    : ff == FileFormat::ZIP ? "ZIP/APK" : ff == FileFormat::OLE ? "OLE/MSI" : "?";
    // bulucu (v5.0)
    SssEngine eng;
    SssResult sss = eng.run(data, fileName);
    std::string famKey, version;
    if (!sss.matches.empty()) {
        famKey = familyFromDetect(sss.matches[0].name, sss.matches[0].version);
        version = sss.matches[0].version;
    }
    // UPX doğrudan sınama (imza bulucudan güçlü olabilir)
    if (famKey.empty()) {
        UpxPh ph;
        if (data.size() >= 4 && memcmp(data.data(), "\x7f" "ELF", 4) == 0 &&
            upx_elf_is_packed(data.data(), data.size(), &ph)) famKey = "UPX";
        else if (data.size() >= 2 && memcmp(data.data(), "MZ", 2) == 0 &&
                 upx_pe_is_packed(data.data(), data.size(), &ph)) famKey = "UPX";
        else {
            PyiResult pr;
            std::vector<uint8_t> tmp;   // (pyi sınama — kopyasız küçük kontrol aşağıda)
            if (data.size() > 24) {
                // hızlı MEI taraması
                for (size_t i = data.size() - 24 + 1; i-- > (data.size() > 4096 ? data.size() - 4096 : 0); )
                    if (memcmp(data.data() + i, "MEI\x0c\x0b\x0a\x0b\x0e", 8) == 0) { famKey = "PyInstaller"; break; }
            }
            if (famKey.empty() && data.size() >= 14 && data[0] == 0xBE) famKey = "wxapkg";
            if (famKey.empty() && data.size() >= 16 && getbe32(data.data()) >= 8 &&
                getbe32(data.data()) < data.size()) famKey = "Electron asar";
        }
    }
    p = planForFamily(famKey);
    p.fileFormat = ffs;
    if (!p.valid) { p.valid = false; p.family = famKey; p.version = version; return p; }
    p.version = version;
    return p;
}

// ---------------------------------------------------------------- envanter
std::vector<ToolView> inventoryFor(const std::string& familyKey) {
    std::vector<ToolView> out;
    std::string fk = familyKey;
    for (char& c : fk) c = char(c >= 'A' && c <= 'Z' ? c + 32 : c);
    const KFamily* fam = findFamily(familyKey.c_str());
    auto list = toolsForFamily(familyKey, fam);
    if (fk.empty() || fk == "tum" || fk == "--tum") {
        for (int i = 0; i < kToolCount; ++i)
            list.push_back(&kTools[i]);
        std::sort(list.begin(), list.end(), [](const KTool* a, const KTool* b) { return strcmp(a->id, b->id) < 0; });
        list.erase(std::unique(list.begin(), list.end()), list.end());
    } else if (list.empty()) {
        // aile bulunamadi: ad-uzayinda ara
        for (int i = 0; i < kToolCount; ++i) {
            std::string pk = kTools[i].packs;
            for (char& c : pk) c = char(c >= 'A' && c <= 'Z' ? c + 32 : c);
            if (pk.find(fk) != std::string::npos) list.push_back(&kTools[i]);
        }
    }
    for (const KTool* t : list)
        out.push_back({t->id, t->name, t->role, t->use, t->packs, t->src});
    return out;
}

// ---------------------------------------------------------------- statik açma
StaticResult tryStaticUnpack(const Bytes& data, const std::string& fileName,
                             const std::string& outDir, int yontem) {
    StaticResult r;
    // 1) UPX (yöntem seçimi yok — imza güdümlü)
    UpxPh ph;
    if (data.size() >= 2 && memcmp(data.data(), "MZ", 2) == 0 &&
        upx_pe_is_packed(data.data(), data.size(), &ph)) {
        UpxResult ur;
        std::vector<uint8_t> out;
        if (upx_pe_unpack(data.data(), data.size(), out, &ur)) {
            r.ok = true; r.engine = "upx-pe"; r.detail = ur.detail; r.out = std::move(out);
            if (!outDir.empty()) {
                std::string path = outDir + (outDir.back() == '/' ? "" : "/") + fileName + ".upx";
                FILE* f = fopen(path.c_str(), "wb");
                if (f) { fwrite(r.out.data(), 1, r.out.size(), f); fclose(f); r.files = 1; }
            }
            return r;
        }
        r.detail = "upx-pe: " + ur.error;
    }
    if (data.size() >= 4 && memcmp(data.data(), "\x7f" "ELF", 4) == 0 &&
        upx_elf_is_packed(data.data(), data.size(), &ph)) {
        UpxResult ur;
        std::vector<uint8_t> out;
        if (upx_elf_unpack(data.data(), data.size(), out, &ur)) {
            r.ok = true; r.engine = "upx-elf"; r.detail = ur.detail; r.out = std::move(out);
            if (!outDir.empty()) {
                std::string path = outDir + (outDir.back() == '/' ? "" : "/") + fileName + ".upx";
                FILE* f = fopen(path.c_str(), "wb");
                if (f) { fwrite(r.out.data(), 1, r.out.size(), f); fclose(f); r.files = 1; }
            }
            return r;
        }
        r.detail = "upx-elf: " + ur.error;
    }
    // 2) PyInstaller
    {
        PyiResult pr;
        if (pyinstaller_extract(data.data(), data.size(), outDir, &pr)) {
            r.ok = true; r.engine = "pyinstaller"; r.detail = pr.detail;
            r.files = pr.entries.size();
            return r;
        }
    }
    // 3) wxapkg
    {
        WxaResult wr;
        if (data.size() >= 14 && data[0] == 0xBE && wxapkg_extract(data.data(), data.size(), outDir, &wr)) {
            r.ok = true; r.engine = "wxapkg"; r.detail = wr.detail;
            r.files = wr.entries.size();
            return r;
        }
    }
    // 4) asar
    {
        AsarResult ar;
        if (data.size() >= 16 && getbe32(data.data()) >= 8 &&
            asar_extract(data.data(), data.size(), outDir, &ar)) {
            r.ok = true; r.engine = "asar"; r.detail = ar.detail;
            r.files = ar.entries.size();
            return r;
        }
    }
    // 5) AVENGERS: şifreli-PE deşifre (DIE/DosX KPA → up_crypt)
    {
        CryptResult cr;
        if (cryptpe_decrypt(data.data(), data.size(), &cr)) {
            r.ok = true; r.engine = "crypt-pe"; r.detail = cr.detail;
            r.out = std::move(cr.out);
            if (!outDir.empty()) {
                std::string path = outDir + (outDir.back() == '/' ? "" : "/") + fileName + ".dec";
                FILE* f = fopen(path.c_str(), "wb");
                if (f) { fwrite(r.out.data(), 1, r.out.size(), f); fclose(f); r.files = 1; }
            }
            return r;
        }
    }
    // 6) AVENGERS: gömülü-nesne çıkarma (entropy-map carve + neoz magic)
    //    yalnız EYLEM ALINABİLİR yükler (PE/ELF/ZIP/7z/RAR/dex/OLE) başarılı sayılır —
    //    simge/font gibi gömülü varlıklar raporlanır ama 'unpack başarılı' yapmaz
    {
        up::CarveReport rep = up::carve_objects(data.data(), data.size());
        if (!rep.objects.empty()) {
            size_t resolved = 0, actionable = 0;
            for (const auto& o : rep.objects) {
                if (o.sizeResolved) ++resolved;
                if (o.ext == "exe" || o.ext == "elf" || o.ext == "zip" || o.ext == "7z" ||
                    o.ext == "rar" || o.ext == "dex" || o.ext == "ole") ++actionable;
            }
            size_t written = 0;
            if (!outDir.empty()) written = up::carve_extract(rep, data.data(), data.size(), outDir);
            r.engine = "carve";
            char b[160];
            snprintf(b, sizeof b, "%zu gömülü nesne (%zu eylem-alınabilir: PE/ELF/arşiv, %zu boyut-çözümlü)%s",
                     rep.objects.size(), actionable, resolved, written ? " — diske yazıldı" : "");
            r.detail = b;
            r.files = written ? written : rep.objects.size();
            if (actionable > 0) { r.ok = true; return r; }
        }
    }
    (void)yontem;
    return r;
}

// ---------------------------------------------------------------- raporlar
std::string planReportText(const UnpackPlan& p) {
    std::string o;
    char buf[256];
    if (!p.valid) {
        snprintf(buf, sizeof buf, "PLAN: aile '%s' için kademeli graf yok (envanteri deneyin)\n",
                 p.family.c_str());
        o += buf;
        return o;
    }
    snprintf(buf, sizeof buf, "PLAN — %s%s%s [%s] — %s\n",
             p.family.c_str(), p.version.empty() ? "" : (" " + p.version).c_str(),
             p.fileFormat.empty() ? "" : (" (" + p.fileFormat + ")").c_str(),
             p.plantype.c_str(),
             p.statikYol.empty() ? "statik yol yok (dinamik/devirt)" :
             ("STATIK YOL: " + p.statikYol).c_str());
    o += buf;
    if (!p.warn.empty()) {
        o += "  UYARI: ";
        o += p.warn;
        o += "\n";
    }
    for (const auto& s : p.stages) {
        snprintf(buf, sizeof buf, "  %d) [%s] %s — %s\n", s.index, s.id.c_str(),
                 s.title.c_str(), s.action.c_str());
        o += buf;
        o += "      kanıt: " + s.source + "\n";
        if (!s.tools.empty()) {
            std::string tl;
            for (size_t i = 0; i < s.tools.size(); ++i) { if (i) tl += ", "; tl += s.tools[i]; }
            o += "      öneri: " + tl + "\n";
        }
    }
    return o;
}

std::string inventoryReportText(const std::vector<ToolView>& tools, const std::string& family) {
    std::string o;
    char buf[192];
    snprintf(buf, sizeof buf, "ENVANTER (%s) — %zu kayıt\n",
             family.empty() ? "tümü" : family.c_str(), tools.size());
    o += buf;
    for (const auto& t : tools) {
        snprintf(buf, sizeof buf, "  %-16s %-34s paket: %s\n    kullanım: %s\n    kanıt: %s\n",
                 t.id.c_str(), t.role.c_str(), t.packs.c_str(), t.use.c_str(), t.source.c_str());
        o += buf;
    }
    return o;
}

std::string graphStatsText() {
    char buf[256];
    snprintf(buf, sizeof buf,
             "BİLGİ GRAFI: %d aile · %d aşama (kaynak satır kanıtlı) · %d araç (DEEP teyitli)\n",
             kFamilyCount,
             [] { int n = 0; for (int i = 0; i < kFamilyCount; ++i) n += kFamilies[i]->nstages; return n; }(),
             kToolCount);
    return std::string(buf);
}

}} // namespace
