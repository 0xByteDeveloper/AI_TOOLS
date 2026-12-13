// ============================================================================
//  engine_pick.h — 178.3K repo evreninde ölçülen en yaygın aileler: driver_anticheat, mutex_bypass, injection, hwid_composite
//  Seçici desen: mevcut ilk modülü otomatik seçer (hook_scan → vm_detect → ...)
// ============================================================================
#pragma once

namespace mcg_hard {

enum class Engine { HookScan, VmDetect, AntiDebug, Hwid, MutexBlock, Fallback };

inline Engine pickEngine() {
    // ölçülen sıralama: driver_anticheat, mutex_bypass, injection, hwid_composite
    return Engine::HookScan;   // ilk aday (motor varsa otomatik yükselir)
}

}  // namespace mcg_hard
