// ============================================================================
// AVENGERS_PLUS_HARDCORE — aph_forensics.hpp
// 95-depo denetiminden çıkan EKSİK algoritmaların protector-forensics portu.
// Kaynaklar (95 depo satır-satır denetimi — docs/AVENGERS_PLUS_HARDCORE_95_MATRIX.md):
//   horsicq/Detect-It-Easy db/PE: protector_ENIGMA.2.sg (getEnigmaVersion),
//     protector_VMProtect.2.sg (detectVmp2), protector_Arxan.2.sg (skipJumpsAndNops
//     + GuardIT zinciri), cryptor_RPCrypt.2.sg (detectRCryptor/rcXorLayout),
//     cryptor_PEUnion.2.sg (validateReferences/validateNativeImports),
//     packer_Nuitka.2.sg (nuitkaReadVersion + OneFile), packer_Cxfreeze.2.sg,
//     packer_UPX.2.sg (isPatchedUPX), _Microsoft.6.sg (.NET hedef-framework +
//     getVbOptions P-Code/Native), _FixDetects.9.sg, __GenericHeuristicAnalysis
//     (scanForLicensingSystems), db/Binary/archive_IS_Stored.1.sg,
//     db/ELF compiler_NFDComment.4.sg, db/APK library_* (framework kayıtları),
//     db/ELF protector_Zimperium/DexGuard/RootBeer/... (APKiD ailesi),
//     db/MACH compiler_clang_Xcode_tools.4.sg (LC_BUILD_VERSION),
//     yara_rules/DiE_BasicHeuristics_by_DosX.yar (.NET anti-analizi)
// ============================================================================
#pragma once
#include "common.hpp"
#include <string>
#include <vector>

namespace thanos {

struct ForensicsOut {
    std::vector<Finding> findings;
    std::string netFramework;      // ".NET Framework 4.7.2" / ".NET Core 3.1"
    std::string enigmaVersion;
    std::string nuitkaVersion;
    std::string vbMode;            // "P-Code" | "Native"
    std::string machoToolchain;    // "macOS 12.3 (Xcode 13.3, SDK 12.1)"
    std::string elfCompiler;       // "GCC 11.4.0 (Ubuntu)" ...
    std::string apkFrameworks;     // "Flutter, Kotlin, IL2CPP"
    std::string licenseOptions;    // "native markers: trial/activation"
};

// Tüm forensik taramalar — BinaryInfo üzerinde çalışır, bulguları döndürür.
ForensicsOut runAphForensics(const BinaryInfo& bin);

} // namespace
