// ============================================================================
// THANOS_PLUS_HARDCORE_FULL_C++ v5.0 — GOD MOD SSS TIER
// sss_engine.hpp / sss_engine.cpp
//
// DEEP listesi (24 kategori / ~70.000 depo) amiral gemisi projelerinden
// satır-satır madencilikle çıkarılan TÜM packer/paketleyici tespit
// algoritmalarının tek motorda birleştirilmesi:
//
//   [Ω] SssEngine — çok katmanlı, dosya-türü-bağımsız GOD MOD taraması:
//   PE → .NET koruyucu parmak izleri (de4dot 22-obfuscator tablosu,
//        ConfuserEx sabitleri, .NET Reactor, SmartAssembly, Eazfuscator...)
//   PE → native koruyucu yapısal doğrulama (UPX PackHeader + %251 sağlama,
//        VMProtect VMENTER taraması, Themida 1.x/2.x/3.x ayırt etme,
//        Enigma EVB magic, MoleBox XOR-değişmezleri, SecuROM "AddD"...)
//   PE → kurulum paketleri (Inno@0x30, NSIS NullsoftInst, InstallShield ISc(),
//        MSI/OLE akış-adı şifre çözümü, WinRAR/7z SFX)
//   PE → gömülü betik/bytecode (PyInstaller MEI cookie + TOC yürüyüşü,
//        py2exe PYTHONSCRIPT + 0x78563412, PyArmor, Nuitka, AutoIt A3X
//        AU3Sig + EA04/05/06/JB00/JB01 + MTX anahtar yapıları)
//   ZIP → APK (Android paketleyici SO-ad tablosu: 360/Bangcle/Ijiami/Tencent
//        Legu/Baidu/Yidun/Dingxiang/Nagain/PayEgis/NQ; DEX doğrulama
//        frida-dexdump tarifi; AXML/arsc magic; Hermes bundle)
//   ZIP → JAR (Java + obfuscator damgaları)
//   Bağımsız biçimler: DEX/ODEX/cdex, CLASS (CAFEBABE sürüm tablosu),
//        PYC (pycdc 1.0–3.13 magic tablosu), PYZ, ASAR (pickle başlığı),
//        JSC (V8 DE C0@2), Hermes HBC (8-bayt magic + sürüm 51–99),
//        WXAPKG (BE..ED + V1MMWX şifreli varyant), A3X, OLE/MSI, RPA/RPYC,
//        Unity (UnityFS/UnityRaw + global-metadata 0xFAB11BAF), RGSSAD, GDPC
//   Firmware/IoT: binwalk v3 magic külliyatı (TRX/uImage/SquashFS/JFFS2/
//        CramFS/YAFFS/LZMA/LZ4/LZO/XZ/Zstd/DLOB/Seama/TP-Link/U-Boot/CFE/
//        UBI/DTB/eCos/VxWorks/QNX/WinCE/PackImg/...)
//   ELF → UPX l_info/p_info/b_info doğrulaması + VMProtect rastgele-AX-bölüm
//   Betik → obfuscator.io merdiveni (de4js/synchrony/webcrack), JSFuck,
//        jjencode, aaencode, Dean Edwards packer, webpack
//   XAntiDebug → anti-analizi yapısal işaretleyicileri (0xDEADC0DE, syscall
//        stubları, ThreadHideFromDebugger, STATUS_PORT_NOT_SET)
//
// Kaynak: 62 klonlanmış depo — bkz. docs/GOD_MOD_SSS_TIER.md (kanıt tablosu)
// ============================================================================
#pragma once
#include "common.hpp"
#include <string>
#include <vector>

namespace thanos {

class SssEngine {
public:
    // Tüm GOD MOD SSS taraması — dosya baytları + önceden ayrıştırılmış PE/ELF
    // bilgisi (bölümler, importlar, .NET bayrağı) üzerinden çalışır.
    SssResult run(const BinaryInfo& bin);

    // Yalnız öznitelik yoksa (ham baytlardan): en küçük BinaryInfo üretir.
    SssResult run(const Bytes& data, const std::string& fileName);

    // SSS test istatistikleri (--info için)
    static size_t knowledgePointCount();

    // v5.0 — DEEP FULL-SWEEP hasat katmanı sayaçları
    static size_t harvestSigCount();
    static size_t harvestNameCount();
    // öz-denetim için: en çok teyitli hasat belirteci (boş: tablo yok)
    static std::string harvestTopToken(std::string* fam, std::string* cat);
    // öz-denetim için: ilk hasat imzasının ailesi + değer-bayt deseni
    static bool harvestFirstSig(std::string* fam, std::vector<uint8_t>* pattern);
};

// SSS sonucunu insan-okur rapora dönüştürür (thanos sss <dosya>)
std::string sssReportText(const SssResult& s, const std::string& fileName);

// SSS sonucunu JSON'a dönüştürür (jsonw.hpp içinde ana çıktıya gömülür)
std::string sssReportJson(const SssResult& s);

} // namespace thanos
