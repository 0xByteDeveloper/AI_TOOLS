// ============================================================================
// PackerFinderGOD — engines/android.cpp
// Android/APK katmanı — DEV_PLUS sss_engine.cpp + aph_forensics.cpp'den
// kanıt-üretici porta. Kapsam: PC değil ANDROID packer tespiti (unpack değil).
//
// DÜZELTMELER (denetim raporu 2.B / bölüm 3-4):
//  [ZIP-DEX] scanZipLayer yalnız method==0 (stored) DEX'i kabul ediyordu;
//    standart APK'lar classes.dex'i DEFLATE (method==8) saklar → paketlenmemiş
//    APK'nın içine inilemiyordu. Bu port ziparc::Inflator ile SIKIŞTIRILMIŞ
//    classes*.dex'i bellek içinde açar ve doğrular.
//  [DRX] isPackerCat listesinde "DRX" eksikti → APK packer bulgusu packedScore
//    etkisini kaybediyordu; bu motor kategori bilgisini kanıtın kendisine gömer.
//  [DEX-CARVE] dex_carve doğrulanamayan adaylara ham fileSize yazıp
//    up_main.cpp'te dosya sonunu aşan kopyalamaya yol açıyordu; carve bu
//    portta aday boyutunu daima kalan dosyaya KLİPLER.
//  [FP] temiz APK'da ZIP entropisi (H≈7.8) yüzünden "PACKED" kararı ÇIKMAZ:
//    konteyner kanıtı correlationGroup="zip-container" ile işaretlenir;
//    fusion ZIP-arşivlerini packer saymaz (ENGINEERING.md).
// ============================================================================
#include "engines/android.hpp"
#include "core/ziparc.hpp"
#include "core/util.hpp"
#include "pedetect/hash.h"
#include <cstring>

namespace pfg { namespace android {

using pedetect::sha1Hex;

// ---- kAndroidSo — DEV_PLUS tablosu (kaynak korumalı) -----------------------
static const AndroidSoRule kAndroidSo[] = {
    {"libjiagu",            "360 Jiagu (Qihoo)",        95, "DragonJAR/Fortinet"},
    {"libsecexe",           "Bangcle",                  95, "Fortinet AndroidPackers"},
    {"libsecmain",          "Bangcle",                  95, "Fortinet AndroidPackers"},
    {"libRSProtect",        "Ijiami",                   90, "Ijiami ekosistem literaturu"},
    {"libexecmain",         "Ijiami",                   90, "Ijiami ekosistem literaturu"},
    {"libshella",           "Tencent Legu",             95, "romainthomas Legu analizi"},
    {"libtup",              "Tencent Legu",             85, "Legu/LeguRT cikti yapisi"},
    {"libtprt",             "Tencent Legu (TP RT)",     85, "Legu tprt modulu"},
    {"libexec",             "Tencent Legu",             65, "legu yukleme zinciri"},
    {"libmix",              "Tencent Legu",             65, "legu karistirici"},
    {"libmobisec",          "Tencent mobisec",          95, "DexHunter libmobisecy1.zip"},
    {"libbaiduprotect",     "Baidu Protect",           95, "DragonJAR tablo"},
    {"libnesec",            "NetEase Yidun",            95, "Yidun ekosistem literaturu"},
    {"libDexHelper",        "Dingxiang",                95, "Dingxiang DexHelper"},
    {"libegis",             "PayEgis (Tongfudun)",      80, "egis ekosistem literaturu"},
    {"libnqshield",         "NQ Mobile Shield",        80, "NQ Shield"},
    {"libNPHandler",        "NQ Mobile Shield",        80, "NQ Shield"},
    {"libfish",             "Nagain",                   75, "Nagain fish serisi"},
    {"libchaosvmp",         "Nagine ChaosVM",           80, "ChaosVM"},
    {"libddog",             "Nagain",                   75, "Nagain ddog/fdog serisi"},
    {"libfdog",             "Nagain",                   75, "Nagain ddog/fdog serisi"},
    {"libtosprotection",    "Tencent TOS",              70, "TOS Protection"},
    {"libpreverify",        "Jiagu/Bangcle ortak DLL",  40, "coklu-marka uyumluluk katmani"},
};

// DEX stub sınıf adları (up_gm_formats2.cpp android_packer_from_dex)
static const struct { const char* sig; const char* name; } kDexStub[] = {
    {"com.stub.StubApp", "360 Jiagu"},
    {"s.h.e.l.l.S", "Ijiami"},
    {"com.secneo.apkwrapper.ApplicationWrapper", "Bangcle/SecNeo"},
    {"com.tencent.StubShell.TxAppEntry", "Tencent Legu"},
    {"com.tencent.StubShell", "Tencent Legu"},
    {"com.baidu.protect.StubApplication", "Baidu"},
};

// ---- DEX doğrulama (sss_engine validateDex — sınırlar sıkılaştırılmış) -----
bool validateDex(const uint8_t* d, size_t n, std::string* verOut) {
    if (n < 0x70) return false;
    if (memcmp(d, "dex\n", 4) != 0) return false;
    const char* v = (const char*)d + 4;
    if (!(v[0] >= '0' && v[0] <= '9' && v[1] >= '0' && v[1] <= '9' &&
          v[2] >= '0' && v[2] <= '9' && v[3] == 0))
        return false;
    auto rd32 = [&](size_t o) { return (uint32_t)(d[o] | ((uint32_t)d[o+1] << 8) |
                                       ((uint32_t)d[o+2] << 16) | ((uint32_t)d[o+3] << 24)); };
    auto rd16 = [&](size_t o) { return (uint16_t)(d[o] | (d[o+1] << 8)); };
    if (rd32(0x24) != 0x70) return false;              // header_size
    if (rd32(0x28) != 0x12345678u) return false;       // endian_tag
    uint32_t fileSize = rd32(0x20), mapOff = rd32(0x34);
    if (fileSize < 0x70 || fileSize > 0x40000000u) return false;
    if (fileSize > n) return false;                    // [DEX-CARVE] kalan dosyadan büyük → aday değil
    if (mapOff < 0x70 || mapOff >= fileSize || (uint64_t)mapOff + 4 > n) return false;
    uint32_t mapCnt = rd32(mapOff);
    if (mapCnt < 2 || mapCnt > 50) return false;
    bool mapOk = false;
    // [PFGOD-DÜZELTME] map_list girdisi: type(2) unused(2) size(4) OFFSET(4).
    // DEV_PLUS kodu offset'i base+4'ten (SIZE alanından) okuyordu → GERÇEK dex
    // dosyaları (size=1) bu kontrolde eleniyordu. Doğru alan base+8.
    for (uint32_t k = 0; k < mapCnt && (uint64_t)mapOff + 4 + (uint64_t)k * 12 + 12 <= n; ++k) {
        if (rd16(mapOff + 4 + k * 12) == 0x1000 &&
            rd32(mapOff + 4 + k * 12 + 8) == mapOff) { mapOk = true; break; }
    }
    if (!mapOk) return false;
    static const size_t idOffs[] = {0x3C, 0x44, 0x4C, 0x54, 0x5C};
    for (size_t o : idOffs) {
        uint32_t off = rd32(o);
        if (off < 0x70 || off >= fileSize) return false;
    }
    if (verOut) verOut->assign(v, 3);
    return true;
}

std::string dexPackerFromStubs(const uint8_t* dex, size_t n) {
    if (n < 0x70) return "";
    for (auto& e : kDexStub)
        for (size_t p = 0; p + strlen(e.sig) <= n; ++p)
            if (memcmp(dex + p, e.sig, strlen(e.sig)) == 0) return e.name;
    return "";
}

// ---- DEX oyma (carve) — ham bellek dökümünden ------------------------------
// [DEX-CARVE] her adayın BOYUTU kalan dosyaya kırpılır (eski dex_carve ham
// fileSize yazıp up_main.cpp'in dosya sonu aşan kopyalatmasına yol açıyordu).
std::vector<DexBlob> dexCarve(const uint8_t* d, size_t n) {
    std::vector<DexBlob> out;
    if (n < 0x70) return out;
    for (size_t p = 0; p + 0x70 <= n; p++) {
        if (d[p] == 'd' && d[p + 1] == 'e' && d[p + 2] == 'x' && d[p + 3] == '\n') {
            uint32_t fileSize = (uint32_t)(d[p+0x20] | ((uint32_t)d[p+0x21] << 8) |
                               ((uint32_t)d[p+0x22] << 16) | ((uint32_t)d[p+0x23] << 24));
            size_t avail = n - p;
            size_t size = std::min<size_t>(fileSize ? fileSize : avail, avail);   // KLIPLER
            std::string ver;
            if (validateDex(d + p, size, &ver)) {
                DexBlob b;
                b.offset = p;
                b.data.assign(d + p, d + p + size);
                b.version = ver;
                out.push_back(std::move(b));
            }
            p += std::max<size_t>(0x70 - 1, (size >= 8 ? 8 : 1) - 1);
        }
    }
    return out;
}

// ---- DEX onarım: header fileSize + SHA1(signature) + adler32(checksum) ----
bool dexRepair(std::vector<uint8_t>& dex) {
    if (dex.size() < 0x70) return false;
    auto put32 = [&](size_t o, uint32_t v) {
        dex[o] = (uint8_t)v; dex[o+1] = (uint8_t)(v >> 8);
        dex[o+2] = (uint8_t)(v >> 16); dex[o+3] = (uint8_t)(v >> 24);
    };
    put32(0x20, (uint32_t)dex.size());                 // file_size
    // [PFGOD-DÜZELTME] signature TEK 20-baytlık alandır (0x0C..0x1F); eski
    // çeviri 0x0C+i VE 0x14+i yazarak file_size/header_size/endian_tag'ı da
    // sıfırlıyordu. Yalnız checksum(8..12) + signature(12..32) sıfırlanır.
    for (size_t i = 0; i < 20; i++) dex[0x0C + i] = 0;
    std::string h = sha1Hex(dex.data() + 32, dex.size() - 32);
    for (size_t i = 0; i < 20; i++) {
        unsigned b;
        sscanf(h.c_str() + i * 2, "%2x", &b);
        dex[0x0C + i] = (uint8_t)b;                    // signature
    }
    // checksum = adler32(tüm dosya; 8..12 bayt hariç) — dexlib2 semantiği
    uint32_t a = 1, b2 = 0;
    for (size_t i = 0; i < dex.size(); i++) {
        if (i >= 8 && i < 12) continue;                // checksum alanının kendisi hariç
        a = (a + dex[i]) % 65521;
        b2 = (b2 + a) % 65521;
    }
    put32(8, (b2 << 16) | a);                          // checksum
    return validateDex(dex.data(), dex.size(), nullptr);
}

// ---- APK taraması ----------------------------------------------------------
ApkScan scanApk(const std::vector<uint8_t>& data) {
    ApkScan r;
    // merkez dizin taraması — bellekten (ziparc::Archive dosya tabanlı olduğundan
    // aynı EOCD/CD kuralları burada sınır kontrollü elle uygulanır; INFLATE
    // ziparc::Inflator ile yapılır — sınır kontrollü RFC1951)
    const uint8_t* d = data.data();
    size_t n = data.size();
    if (n < 22) { r.isZip = false; return r; }
    auto rd32 = [&](size_t o) { return (uint32_t)(d[o] | ((uint32_t)d[o+1] << 8) |
                                    ((uint32_t)d[o+2] << 16) | ((uint32_t)d[o+3] << 24)); };
    auto rd16 = [&](size_t o) { return (uint16_t)(d[o] | (d[o+1] << 8)); };
    size_t scanBegin = n >= 22 + 65536 ? n - 22 - 65536 : 0;
    size_t eocd = (size_t)-1;
    for (size_t i = n - 22 + 1; i-- > scanBegin; )
        if (rd32(i) == 0x06054b50u) { eocd = i; break; }
    if (eocd == (size_t)-1) { r.isZip = false; return r; }
    r.isZip = true;
    uint16_t count = rd16(eocd + 10);
    uint32_t cdOff = rd32(eocd + 16);
    size_t p = cdOff;
    for (uint16_t i = 0; i < count; i++) {
        if (p + 46 > n || rd32(p) != 0x02014b50u) break;
        uint16_t method = rd16(p + 10);
        uint32_t csize = rd32(p + 20), usize = rd32(p + 24);
        uint16_t nlen = rd16(p + 28), elen = rd16(p + 30), clen = rd16(p + 32);
        uint32_t localOff = rd32(p + 42);
        if (p + 46 + nlen > n) break;
        std::string name((const char*)d + p + 46, nlen);
        r.entryNames.push_back(name);
        // lib/*.so ADLARINDAN Android packer tespiti (byte taramasından önce —
        // kesin kanıt: ad girdinin kendisidir)
        std::string lname = toLower(name);
        for (const auto& rule : kAndroidSo) {
            if (lname.find(rule.soname) != std::string::npos) {
                r.soFindings.push_back({rule.soname, rule.family, (double)rule.score, rule.source});
                break;
            }
        }
        // classes*.dex: SIKIŞTIRILMIŞ da açılır ([ZIP-DEX] düzeltmesi)
        if (lname.rfind("classes", 0) == 0 && lname.find(".dex") != std::string::npos) {
            if (localOff + 30 > n || rd32(localOff) != 0x04034b50u) { p += 46 + (size_t)nlen + elen + clen; continue; }
            uint16_t lnlen = rd16(localOff + 26), lelen = rd16(localOff + 28);
            size_t dataOff = localOff + 30 + lnlen + lelen;
            std::vector<uint8_t> raw;
            bool okData = false;
            if (dataOff + csize <= n) {
                if (method == 0) { raw.assign(d + dataOff, d + dataOff + csize); okData = true; }
                else if (method == 8) {
                    okData = ziparc::Inflator::inflateRaw(d + dataOff, csize, raw) &&
                             (usize == 0 || raw.size() == usize);
                }
            }
            if (okData) {
                std::string ver;
                if (validateDex(raw.data(), raw.size(), &ver)) {
                    r.dexEntries.push_back({name, ver, (int)raw.size(), method == 8});
                    std::string pk = dexPackerFromStubs(raw.data(), raw.size());
                    if (!pk.empty()) r.stubPacker = pk;
                } else {
                    r.dexBroken.push_back(name);
                }
            }
        }
        p += 46 + (size_t)nlen + elen + clen;
    }
    // framework izleri (adlar üzerinden — ham byte taramasından daha kesin;
    // tekil tutulur: aynı framework çok girdide tekrar sayılmaz)
    auto pushUnique = [&](const char* f) {
        for (const auto& x : r.frameworks) if (x == f) return;
        r.frameworks.push_back(f);
    };
    for (const auto& nm : r.entryNames) {
        std::string l = toLower(nm);
        if (l.find("libflutter.so") != std::string::npos) pushUnique("Flutter");
        else if (l.find("libil2cpp.so") != std::string::npos) pushUnique("Unity IL2CPP");
        else if (l.find("libgodot") != std::string::npos) pushUnique("Godot");
        else if (l.find("libreactnative") != std::string::npos) pushUnique("React Native");
        else if (l.find("libmonodroid") != std::string::npos) pushUnique("Xamarin");
        else if (l.find("libopencv") != std::string::npos) pushUnique("OpenCV");
        else if (l.find("kotlin/") == 0) pushUnique("Kotlin");
        else if (l.find("assets/cordova.js") != std::string::npos) pushUnique("Cordova");
        else if (l.find("capacitor.config.json") != std::string::npos) pushUnique("Capacitor");
        else if (l.find("index.android.bundle") != std::string::npos) pushUnique("React Native");
    }
    // AndroidManifest.xml varlığı → gerçek APK (yoksa sadece ZIP)
    r.hasManifest = false;
    for (const auto& nm : r.entryNames)
        if (nm == "AndroidManifest.xml") { r.hasManifest = true; break; }
    return r;
}

}} // namespace pfg::android
