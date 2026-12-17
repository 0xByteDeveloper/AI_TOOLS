// ============================================================================
// THANOS — pe_meta.cpp
// Rich Header comp.id çözümleme tablosu
//
// Tablo kaynağı: usevel/PE-Informer (MIT License, Copyright (c) 2026 usevel)
// PEInformer/source/PEParser/CompId.h — 3.849 giriş, tools ile dönüştürüldü.
// Orijinal tablo 32-bit tam değerle anahtarlanır: (compid << 16) | build.
// ============================================================================
#include "common.hpp"
#include "analyzer.hpp"
#include <unordered_map>
#include <mutex>

namespace thanos {

#include "compid_table.inc"

static std::unordered_map<uint32_t, const char*>& table() {
    static std::unordered_map<uint32_t, const char*> m;
    static std::once_flag once;
    std::call_once(once, [] {
        for (size_t i = 0; i < RICH_COMPID_COUNT; ++i)
            m.emplace(RICH_COMPID_TABLE[i].first, RICH_COMPID_TABLE[i].second);
    });
    return m;
}

const char* richCompidLookup(uint32_t compid, uint16_t build) {
    uint32_t full = (uint32_t(compid) << 16) | build;
    auto& m = table();
    auto it = m.find(full);
    if (it != m.end()) return it->second;
    // ürün-kodu bazlı kaba eşleşme (build farklıysa): compid yüksek yarısı
    // PE-Informer 32-bit anahtar kullandığı için burada ürün satırını arıyoruz:
    // aynı compid'in farklı build'lerinden herhangi biri
    for (const auto& [k, v] : m) {
        if ((k >> 16) == compid) {
            static thread_local std::string cached;
            cached = std::string(v) + " (yaklaşık build)";
            return cached.c_str();
        }
    }
    return nullptr;
}

} // namespace thanos
