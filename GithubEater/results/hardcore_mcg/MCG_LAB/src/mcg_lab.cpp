// ============================================================================
//  mcg_lab.cpp — MCG_LAB orkestratör: teknik tablosu → motor seçimi → rapor
//  Ölçüm: NtQIP ailesi 1.1K repoda görüldü · evren 178.3K repo
//  Ekosistem (en yaygın bağımlılıklar): numpy, react, react-dom, @types/react, @types/node, requests, @types/react-dom, typescript
// ============================================================================
#include "mcg_hardcore.h"
#include "engine_pick.h"
#include <cstdio>

int main() {
    std::printf("MCG_LAB — multiclient teknik evreni (%ld repo olcumu)
",
                mcg_hard::totalRepos());
    for (auto& t : mcg_hard::kMeasured)
        std::printf("  %-18s %ld repo
", t.family, t.repos);
    std::printf("motor: %d (engine_pick)
", (int)mcg_hard::pickEngine());
    return 0;
}
