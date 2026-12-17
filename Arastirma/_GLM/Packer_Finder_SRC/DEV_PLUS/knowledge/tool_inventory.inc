// ============================================================================
// DEV_PLUS — knowledge/tool_inventory.inc — ÜRETİLDİ (gen_knowledge.py)
// Envanter: DEEP süpürmesinde gerçek depo teyidi olan araçlar;
// her kayıtın provenance'ı hasadın gerçek satırından gelir.
// ============================================================================
#pragma once
#include <cstddef>

namespace thanos { namespace up {

struct KTool { const char* id; const char* name; const char* role;
               const char* use; const char* packs; const char* src; };

static const KTool kTools[] = {
    { "scylla", "scylla", "IAT onarımı + dump", "scylla <dump>", "genel PE (dump sonrası)", "CrackerCat/magicmida-rs:crates/cli/src/args.rs:671 | assert!(!no_scylla, \"no-scylla must default to off\");" },
    { "scyllahide", "scyllahide", "anti-anti-debug (kullanıcı mod)", "-", "genel", "123456789zws/magicmida-rs:crates/cli/src/unpacker/mod.rs:309 | // Apply ScyllaHide.  Capture hook_delay_ms BEFORE the move" },
    { "imprec", "imprec", "IAT onarımı", "-", "genel", "1ndahous3/ImpREC_lite_v11:Doc/Loader.txt:13 | <L> i mean that after the file was rebuilt by imprec the file still crashes" },
    { "importrec", "importrec", "IAT onarımı", "-", "genel", "1ndahous3/ImpREC_lite_v11:Doc/ReadMe.txt:196 | run ImportREC at least once before running your target with this option enabled. You will" },
    { "x64dbg", "x64dbg", "dinamik hata ayıklama", "x64dbg dosya.exe", "genel", "ivanpotatoes/VMProtect-Resource-Extractor:plugin/README.txt:5 | then start x64dbg. This build supports x64 targets only." },
    { "x32dbg", "x32dbg", "araç", "-", "genel", "xiaoyu777-coder/VmpOepFinder:README.md:78 | 然后重启 x32dbg。" },
    { "ollydbg", "ollydbg", "dinamik hata ayıklama", "-", "genel", "EitaPreulaJhol/magicmida:README.md:33 | | Dump code | Overwrites `.text` in an already unpacked file with code from a running process. Useful after Oreans Unvirtualizer in OllyDbg. 32-bit ta" },
    { "windbg", "windbg", "dinamik hata ayıklama", "-", "genel", "bivex/ASGARD-5877:docs/PARALLELS_WINDOWS_DEBUGGING.md:131 | However, Windows Debuggers (CDB/WinDbg) intercept all `STATUS_BREAKPOINT` (`0x80000003`) events as first-chance exceptions before VEH handlers run." },
    { "ghidra", "ghidra", "statik analiz/decompiler", "analyzeHeadless . proje -import dosya", "genel", "fjqisba/VmpHelper:CMakeLists.txt:149 | \"src/Ghidra/loadimage.cc\"" },
    { "ida", "ida", "statik analiz/decompiler", "-", "genel", "3582730951/vmprotect:plan/2026-2-27-opt-any-vm-jit-cff-plan-v1.txt:21 | Phase 3: IDA 函数名处理（sub_）" },
    { "frida", "frida", "dinamik enstrümantasyon", "frida -l script.js dosya", "genel", "GxAditya/vestigo:dynamic_analysis/verify_module.py:7 | # Mock frida before importing instrumentation" },
    { "unicorn", "unicorn", "emülasyon çekirdeği", "-", "genel", "jesusxy/loupe:cmd/main.go:80 | // parse PE BEFORE creating unicorn" },
    { "qiling", "qiling", "ikili emülasyon", "python -m qiling dosya.exe", "PE/ELF çok biçimli", "alsgh5016/Unpacker:src/unpacker/unpackers/_qiling_shared.py:39 | # 2) Next to qiling package" },
    { "speakeasy", "speakeasy", "emülasyon", "-", "genel", "mahamayashen/speakeasy.ai:README.md:19 | ## What's next for SpeakEasy" },
    { "unipacker", "unipacker", "PE emülasyonu (OEP'e)", "unipacker dosya.exe", "VMProtect/Themida (OEP'e emülasyon)", "anpa1200/Unpacker:docs/history/SUPPORTED_MATRIX_PRE_RC10_HISTORICAL.json:146 | \"before\": \"Unipacker requires a valid PE32 file\"," },
    { "novmp", "novmp", "VMProtect statik devirt (VTIL)", "NoVmp dosya.exe", "VMProtect x64 3.0-3.5", "sexyiam/VMPLift:rolling_key.cpp:310 | // xor, mix, then key ^= plain. same skeleton as novmp rkey.hpp" },
    { "novmpy", "novmpy", "VMP devirt (python portu)", "-", "VMProtect 2.x/3.x", "wallds/NoVmpy:novmpy.py:18 | wanted_name = \"NoVmpy\"" },
    { "vtil", "vtil", "devirt ara temsil", "-", "genel", "EGKrb/fathom-novmp:third_party/VTIL-Core/VTIL-Tests/dummy.cpp:703 | vtil::logger::log(\"After:\\n\");" },
    { "de4dot", "de4dot", ".NET devirt/unpack (tek fonksiyon)", "de4dot dosya.exe", ".NET (ConfuserEx, Reactor, SmartAssembly...)", "mrT4ntr4/VirtualGuard-Devirt:README.md:16 | 1. Please use [de4dot-vg](https://github.com/mrT4ntr4/de4dot-vg) for deobfuscating the executable first." },
    { "dnspy", "dnspy", ".NET hata ayıklama/düzenleme", "-", "genel", "dawwinci/krypton-devirtualizer:README.md:52 | - remains executable and readable (in dnSpy/ILSpy) after full reconstruction," },
    { "dnspyex", "dnspyex", ".NET hata ayıklama (devam)", "-", "genel", "jgajek/cilantro:src/Cilantro.Core/Reporting/AnalystSummary.cs:81 | next.Add(new(\"Open the recommended cleaned assembly in ILSpy or dnSpyEx to inspect its code.\"));" },
    { "ilspy", "ilspy", ".NET decompiler", "-", "genel", "dawwinci/agile-net-devirtualizer:AgileDevirtualizer/Program.cs:143 | \"[!] --quality-report and --ilspy-directory must be supplied together.\");" },
    { "upx", "upx", "statik sıkıştırma/açma", "upx -d dosya.exe", "UPX", "Tiggyin/UPX-Tools:src-tauri/src/main.rs:134 | // 不再需要嵌入式 UPX 支持" },
    { "binwalk", "binwalk", "firmware imaj tarama", "binwalk -e imaj.bin", "firmware", "GxAditya/vestigo:backend/check_cfg_dependencies.sh:41 | if command -v binwalk &> /dev/null; then" },
    { "kozdbg", "kozdbg", "x64dbg anti-anti-debug eklentisi (VMP 3.3-3.10)", "-", "VMProtect 3.3-3.10", "Enze-say/KozDbg:plugin.cpp:679 | if(settingsWindow){log(\"Close KozDbg settings before unloading the plugin.\");return false;}" },
    { "kozvm", "kozvm", "x64dbg anti-anti-VM eklentisi", "-", "VMProtect 3.3-3.10", "ivanpotatoes/KozVM:README.md:42 | 3. Start x64dbg. Select the matching version under **Plugins → KozVM** before loading the protected executable." },
    { "retdec", "retdec", "makine kodu decompiler", "-", "genel", "imeiplus/UnlockTool-Research:README.md:80 | the prologue is normal, then it calls `0x554DF9F` and disappears into Themida bytecode. RetDec output" },
    { "angr", "angr", "sembolik yürütme", "-", "genel", "tomhamidi97-arch/vmp-devirtualization-lab:README.md:248 | In a real target you recover this table by symbolically executing each handler in Triton/angr and naming the opcode after its symbolic effect — not by" },
    { "remill", "remill", "LLVM yükseltici (devirt)", "-", "VMProtect (MogVMP tarzı)", "Rasetsuu/vmp-devirt:src/backend/lifter.rs:68 | /// Probes versioned names (`remill-lift-6.0`) then unversioned." },
    { "dynamorio", "dynamorio", "çalışma zamanı enstrümantasyon", "-", "genel", "anhed0nic/VMDragonSlayer:dragonslayer/fuzzing/instrumentation.lua:27 | elseif type == self.instrumentation_types.DYNAMORIO then" },
    { "pyinstxtractor", "pyinstxtractor", "PyInstaller arşiv çıkarıcı", "pyinstxtractor dosya.exe", "PyInstaller", "JuhnBaePe/apex-re:skills/apex-re/references/python-bytecodes.md:29 | `pyinstxtractor` extracts raw bytecode without the 16-byte `.pyc` header for the main script. To repair it for decompiler compatibility:" },
    { "blackdex", "blackdex", "Android dexdump (bellek)", "-", "Android 5-12", "hulunba/virbox-vmp-reversing:README.md:241 | - [`CodingGay/BlackDex`](https://github.com/CodingGay/BlackDex) — 免 root DEX 脱壳的通用思路参考。本样本因完整性校验无法走免 root 路线。" },
    { "jadx", "jadx", "Android decompiler", "-", "genel", "LeoChen-CoreMind/android-vmp-recovery-workflow:docs/使用方法.md:41 | `doctor` 报告缺少工具时，先修复本机 `PATH` 或项目配置，再开始案件。JADX、IDA Pro MCP、dexdump 的真实退出码和日志会写入案件报告，不能用“看起来能打开”代替验收。" },
    { "apktool", "apktool", "APK çözümleyici", "-", "genel", "LeoChen-CoreMind/android-vmp-recovery-workflow:docs/看雪论坛帖子.md:121 | 完整命令模板、Apktool/JADX/IDA Pro MCP 环境要求和每个阶段的输入输出见：" },
    { "gda", "gda", "Android hızlı decompiler", "-", "genel", "BigCoke233/upx:db.go:40 | return filepath.Join(xdgDataHome, \"upx\", \"upx.db\")" },
    { "7z", "7z", "genel arşiv", "-", "genel", "CrackerCat/magicmida-rs:docs/RUNBOOK.md:421 | 从 `repo.msys2.org/mingw/mingw32/` 取该 `.pkg.tar.zst`，7z 解 zstd 再解 tar，" },
};
static const int kToolCount = 36;

}} // namespace
