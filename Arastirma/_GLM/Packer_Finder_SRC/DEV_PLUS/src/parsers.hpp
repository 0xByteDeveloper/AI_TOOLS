// ============================================================================
// THANOS — parsers.hpp / parsers.cpp
// PE / ELF / Mach-O ayrıştırıcılar
//
// Kaynaklar:
//  - packing-box/peid exe/pe.py (GPL-3)      : EP RVA→dosya offset dönüşümü
//  - omakasekim/Spinel sections.zig (MIT)    : bounds-check, uzun bölüm adları,
//        min(RawSize,VirtualSize) ölçüsü, PT_LOAD fallback, bütçe
//  - songshiyu777/pe-anomaly parser.py (MIT) : bağımsız PE spec'i, karakteristik bitleri
//  - usevel/PE-Informer (MIT)                : Rich header çözümü (ölü-döngü hatası düzeltildi)
//  - horsicq/DIE-engine davranışsal sözleşme : overlay, .NET, TLS, debug dizinleri
// ============================================================================
#pragma once
#include "common.hpp"

namespace thanos {

// BinaryInfo'yu doldurur (format tespiti + ayrıştırma). Hata olsa da kısmi doldurur.
void parseBinary(const std::string& path, const Bytes& data, BinaryInfo& bin);

} // namespace thanos
