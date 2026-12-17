// ============================================================================
// DEV_PLUS — knowledge/unpack_graphs.inc — ÜRETİLDİ (gen_knowledge.py)
// Kaynak: DEEP 24 kategori TAM SÜPÜRME hasadı (kb2/knowledge*.jsonl)
// Her aşamanın SATIR KANITI (provenance) gerçek repo/dosya/satır'dan gelir.
// ============================================================================
#pragma once
#include <cstddef>

namespace thanos { namespace up {

struct KStage { const char* id; const char* title; const char* action; const char* src; };
struct KFamily { const char* key; const char* cat; const char* plantype; const char* warn;
               const KStage* stages; int nstages; };

// ---- VMProtect (kategori 1) — plan: dinamik
static const KStage st_VMProtect[] = {
    { "VMProt01", "Ortam hazırlığı (anti-analiz bypass)", "anti-debug/anti-VM baypası", "ivanpotatoes/VMProtect-Resource-Extractor:plugin/README.txt:5 | then start x64dbg. This build supports x64 targets only." },
    { "VMProt02", "OEP'e ulaşım", "izleme/kırılma noktasıyla OEP", "3H54N/vmprotect-dumper:vmprotect_dumper_universal.c:639 | /* Step 3: choose best OEP */" },
    { "VMProt03", "Bellek dökümü", "OEP anında dump", "alsgh5016/Unpacker:src/unpacker/unpackers/_qiling_shared.py:139 | # Dump memory after run (packed or partially unpacked)" },
    { "VMProt04", "IAT onarımı", "Scylla/ImpRec ile IAT rebuild", "CrackerCat/vmp-reverse-skill:references/pipeline-engineering.md:78 | → 需要看完整过程就出 full 版；需要真系统调用再叠 IAT" },
    { "VMProt05", "Bölüm/ başlık onarımı", "rawsize/virtualsize hizalama", "EGKrb/fathom-novmp:third_party/VTIL-Core/VTIL-Common/util/stack_container.hpp:70 | realigned_type* it;" },
    { "VMProt06", "Devirtualizasyon (opsiyonel)", "NoVmp/VTIL ile sanal kod kaldırma", "EGKrb/fathom-novmp:third_party/VTIL-Core/VTIL-Tests/dummy.cpp:703 | vtil::logger::log(\"After:\\n\");" },
};
static const KFamily fam_VMProtect = { "VMProtect", "1", "dinamik", "Sıkıştırmayı (LZMA vb.) önce çözersen IAT bağları kaybolur — dump→IAT sırası şart", st_VMProtect, 6 };

// ---- Themida (kategori 2) — plan: dinamik
static const KStage st_Themida[] = {
    { "Themid01", "Katman sıyırma", "çok katmanlı koruma aşama aşama", "123456789zws/nuitka-themida-unpacker:.github/ISSUE_TEMPLATE/bug_report.yml:41 | - Stage 3 (nuitka-static-unpacker / optional)" },
    { "Themid02", "OEP + dump", "OEP'i bul ve dök", "0x4d696e68/unlicense:unlicense/application.py:69 | # Block until OEP is reached" },
    { "Themid03", "IAT onarımı", "Scylla/ImpRec", "CrackerCat/magicmida-rs:crates/cli/src/unpacker/av_handler.rs:1264 | \"IAT protection before guard\"" },
};
static const KFamily fam_Themida = { "Themida", "2", "dinamik", "Themida sanallaştırması çok katmanlıdır — tek adımda açılmaz", st_Themida, 3 };

// ---- Enigma (kategori 3) — plan: dinamik
static const KStage st_Enigma[] = {
    { "Enigma01", "EVB kutu çıkarma", "geçici dosyaları topla", " | " },
};
static const KFamily fam_Enigma = { "Enigma", "3", "dinamik", "EVB sanal kutusu: dosyalar diskte geçicidir, ilk çalıştırmada toplanır", st_Enigma, 1 };

// ---- ConfuserEx (kategori 4) — plan: devirt-tekfonksiyon
static const KStage st_ConfuserEx[] = {
    { "Confus01", "de4dot ile tam devirt", "tek fonksiyon: de4dot", " | " },
};
static const KFamily fam_ConfuserEx = { "ConfuserEx", "4", "devirt-tekfonksiyon", "de4dot tek fonksiyonla tam devirt yapabilir", st_ConfuserEx, 1 };

// ---- de4dot .NET (kategori 8) — plan: devirt-tekfonksiyon
static const KStage st_de4dot__NET[] = {
    { "de4dot01", "de4dot ile açma", "tek fonksiyon: de4dot", " | " },
};
static const KFamily fam_de4dot__NET = { "de4dot .NET", "8", "devirt-tekfonksiyon", "de4dot: .NET devirt/unpack tek geçişte", st_de4dot__NET, 1 };

// ---- UPX (kategori 9) — plan: statik-tekfonksiyon
static const KStage st_UPX[] = {
    { "UPX01", "Statik açma", "upx -d eşdeğeri (DEV_PLUS gömülü)", "Tiggyin/UPX-Tools:src-tauri/src/main.rs:134 | // 不再需要嵌入式 UPX 支持" },
};
static const KFamily fam_UPX = { "UPX", "9", "statik-tekfonksiyon", "UPX tam statik açılır — upx -d eşdeğeri DEV_PLUS'ta gömülü", st_UPX, 1 };

// ---- Emülatör (kategori 11) — plan: dinamik
static const KStage st_Em_lat_r[] = {
    { "Emülat01", "OEP'e emülasyon", "Unipacker/Qiling ile koş", "mahamayashen/speakeasy.ai:README.md:19 | ## What's next for SpeakEasy" },
    { "Emülat02", "Dump + IAT", "emülasyon sonunda dump ve IAT onarımı", "PinDemonium/PinDemonium:PINdemoniumPlugins/PINdemoniumStolenAPIPlugin/PINdemoniumPluginTemplate/PINdemoniumStolenAPIPlugin.cpp:85 | //check the next row inthe IAT" },
};
static const KFamily fam_Em_lat_r = { "Emülatör", "11", "dinamik", "Unipacker/Qiling: OEP'e kadar emüle, sonra dump+IAT", st_Em_lat_r, 2 };

// ---- Android (kategori 13) — plan: dinamik
static const KStage st_Android[] = {
    { "Androi01", "Bellekte dex yakalama", "dexdump/frida yöntemi", " | " },
};
static const KFamily fam_Android = { "Android", "13", "dinamik", "360/Bangcle/Ijiami: dexdump yöntemi — bellekte dex yakala", st_Android, 1 };

// ---- PyInstaller (kategori 14) — plan: statik-tekfonksiyon
static const KStage st_PyInstaller[] = {
    { "PyInst01", "Arşiv çıkarma", "MEI cookie + TOC yürüyüşü (DEV_PLUS gömülü)", " | " },
};
static const KFamily fam_PyInstaller = { "PyInstaller", "14", "statik-tekfonksiyon", "Arşiv dosya sonunda iliştirilidir — statik çıkarım tam", st_PyInstaller, 1 };

// ---- JavaScript (kategori 16) — plan: devirt-tekfonksiyon
static const KStage st_JavaScript[] = {
    { "JavaSc01", "AST devirt", "de4js/synchrony/webcrack", " | " },
};
static const KFamily fam_JavaScript = { "JavaScript", "16", "devirt-tekfonksiyon", "de4js/synchrony/webcrack: AST tabanlı devirt", st_JavaScript, 1 };

// ---- Kurulum (kategori 19) — plan: statik
static const KStage st_Kurulum[] = {
    { "Kurulu01", "Statik çıkarma", "innoextract/lessmsi/7z", " | " },
};
static const KFamily fam_Kurulum = { "Kurulum", "19", "statik", "NSIS/Inno/MSI: innoextract/lessmsi envanteri", st_Kurulum, 1 };

// ---- wxapkg (kategori 20) — plan: statik-tekfonksiyon
static const KStage st_wxapkg[] = {
    { "wxapkg01", "Paket çıkarma", "0xBE başlıklı indeks (DEV_PLUS gömülü)", " | " },
};
static const KFamily fam_wxapkg = { "wxapkg", "20", "statik-tekfonksiyon", nullptr, st_wxapkg, 1 };

// ---- Firmware IoT (kategori 21) — plan: statik
static const KStage st_Firmware_IoT[] = {
    { "Firmwa01", "Sıkıştırma katmanı", "LZMA/squashfs vb. katman katman", " | " },
};
static const KFamily fam_Firmware_IoT = { "Firmware IoT", "21", "statik", "binwalk magic külliyatı — cihaza özel imajlar", st_Firmware_IoT, 1 };

// ---- Devirt VM (kategori 22) — plan: devirt-tekfonksiyon
static const KStage st_Devirt_VM[] = {
    { "Devirt01", "Statik devirt", "NoVmp/VTIL/Remill", "hlorDex/InxDeobfuscator-Devirtualizer:README.md:11 | ### After (Devirtualized & Cleaned)" },
    { "Devirt02", "Yeniden derleme", "VTIL çıktısını geri derle", "CZheXie/DeHendrix:bindings/mcp/dehendrix_mcp.py:135 | \"\"\"vm_devirt then clang -O2 over the emitted LLVM IR (end-to-end).\"\"\"" },
};
static const KFamily fam_Devirt_VM = { "Devirt VM", "22", "devirt-tekfonksiyon", "NoVmp: VMP 2.x/3.x statik devirt (VTIL)", st_Devirt_VM, 2 };

static const KFamily* const kFamilies[] = {
    &fam_VMProtect,
    &fam_Themida,
    &fam_Enigma,
    &fam_ConfuserEx,
    &fam_de4dot__NET,
    &fam_UPX,
    &fam_Em_lat_r,
    &fam_Android,
    &fam_PyInstaller,
    &fam_JavaScript,
    &fam_Kurulum,
    &fam_wxapkg,
    &fam_Firmware_IoT,
    &fam_Devirt_VM,
};
static const int kFamilyCount = 14;

}} // namespace
