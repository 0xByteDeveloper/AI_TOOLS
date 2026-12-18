// ============================================================================
// PackerFinderGOD v1.1.0 — parr/rich.cpp  [PARITY RESTORATION — motor 1/13]
// DEV_PLUS pe_meta.cpp portu: Rich Header comp.id kimliği.
// Tablo: usevel/PE-Informer (MIT License) CompId.h — 3.849 giriş.
// Anahtar: 32-bit (compid << 16) | build.
// ============================================================================
#include "engines.hpp"
#include <unordered_map>
#include <mutex>
#include <set>

namespace parr {

#include "tables/compid_table.inc"

static std::unordered_map<uint32_t, const char*>& table() {
    static std::unordered_map<uint32_t, const char*> m;
    static std::once_flag once;
    std::call_once(once, [] {
        for (size_t i = 0; i < RICH_COMPID_COUNT; ++i)
            m.emplace(RICH_COMPID_TABLE[i].first, RICH_COMPID_TABLE[i].second);
    });
    return m;
}

size_t richTableSize() { return RICH_COMPID_COUNT; }

const char* richLookup(uint32_t compid) {
    auto& m = table();
    auto it = m.find(compid);
    if (it != m.end()) return it->second;
    // ürün-kodu bazlı kaba eşleşme (build farklıysa): compid yüksek yarısı
    // PE-Informer 32-bit anahtar kullandığı için burada ürün satırını arıyoruz
    for (const auto& [k, v] : m) {
        if ((k >> 16) == compid) {
            static thread_local std::string cached;
            cached = std::string(v) + " (yaklaşık build)";
            return cached.c_str();
        }
    }
    return nullptr;
}

RichOut richAnalyze(const BinaryInfo& bin) {
    RichOut out;
    out.hasRich = bin.hasRich;
    if (!bin.hasRich) return out;
    out.key = bin.richKey;
    out.entries = bin.richEntries.size();
    std::set<std::string> uniq;
    std::string top;
    int topCount = 0;
    std::unordered_map<uint32_t, int> counts;
    for (auto& [compid, build, count] : bin.richEntries) {
        uint32_t full = ((uint32_t)compid << 16) | build;
        const char* desc = richLookup(full);
        if (desc) {
            uniq.insert(desc);
            counts[(uint32_t)compid << 16] += (int)count;
        }
    }
    for (auto& [k, c] : counts)
        if (c > topCount) { topCount = c; const char* d = richLookup(k); if (d) top = d; }
    for (const auto& s : uniq) out.products.push_back(s);
    out.toolset = top;
    out.buildLine = std::to_string(out.entries) + " Rich girişi, " +
                    std::to_string(out.products.size()) + " farklı nesne tipi" +
                    (top.empty() ? "" : (", en sık: " + top));
    return out;
}

} // namespace parr
