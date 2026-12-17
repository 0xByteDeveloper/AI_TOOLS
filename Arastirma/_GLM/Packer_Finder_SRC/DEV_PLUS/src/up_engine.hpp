// ============================================================================
// DEV_PLUS — up_engine.hpp
// "AVENGERS GOD MOD SSS TIER" — planlayıcı + envanter + orkestratör
//   bulucu  : THANOS_PLUS_HARDCORE_FULL_CPP v5.0 (GOD MOD SSS TIER) — değişmeden
//   plan    : aile bazlı kademeli graf (kaynak satır kanıtlarıyla)
//   envanter: aile/yöntem uygulanabilir araç listesi (DEEP teyitli)
//   unpack  : statik yollar GERÇEKTEN açar (UPX/PyInstaller/asar/wxapkg);
//             statik yol yoksa plan + envanter (dinamik/devirt)
// ============================================================================
#pragma once
#include "common.hpp"
#include "sss_engine.hpp"
#include "up_upx.hpp"
#include "up_formats.hpp"
#include <string>
#include <vector>

namespace thanos { namespace up {

// Bir dosya için üretilen kademeli plan
struct PlanStage {
    int index = 0;
    std::string id, title, action, source;   // source: "repo:dosya:satır | kanıt"
    std::vector<std::string> tools;          // önerilen araçlar
};
struct UnpackPlan {
    bool valid = false;
    std::string family, version, plantype, warn;
    std::string fileFormat;
    std::vector<PlanStage> stages;
    std::string statikYol;                   // "upx" / "pyinstaller" / ... boş: statik yol yok
};

// Envanter kaydı görünürlüğü
struct ToolView {
    std::string id, name, role, use, packs, source;
};

// Dosya üzerinde bulucu + plan
UnpackPlan planForFile(const Bytes& data, const std::string& fileName);
// Aile adına göre plan (dosya olmadan — envanter sorgusu için)
UnpackPlan planForFamily(const std::string& familyKey);

// Envanter: aile filtresi (boş = tümü)
std::vector<ToolView> inventoryFor(const std::string& familyKey);

// Statik açma girişimi: başarır ise out doldurur, hangi motor çalıştı
struct StaticResult {
    bool ok = false;
    std::string engine;        // "upx-pe" | "upx-elf" | "pyinstaller" | "asar" | "wxapkg"
    std::string detail;
    std::vector<uint8_t> out;  // UPX için: orijinal dosya; formatlar için: dizin çıkarımı yapıldıysa motor açıklar
    size_t files = 0;          // format çıkarıcılarında dosya sayısı
};
StaticResult tryStaticUnpack(const Bytes& data, const std::string& fileName,
                             const std::string& outDir, int yontem);

// İnsan-okur raporlar
std::string planReportText(const UnpackPlan& p);
std::string inventoryReportText(const std::vector<ToolView>& tools, const std::string& family);
std::string graphStatsText();

}} // namespace
