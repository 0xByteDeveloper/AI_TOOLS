# PackerFinderGOD — GOD SSS ENGINE v1.0.0

Üç packer-finder projesinin (**DEV_PLUS** + **MVPALGORITHM** +
**MVP_GOD_SSS_TIER_PACKER_FINDER**) denetim raporlarındaki tüm P0/P1 hataları
düzeltilerek birleştirilmiş, **kanıt-merkezli** C++17 tespit motoru.
Sıfır bağımlılık; Linux + Windows-cross derleme; ASAN/UBSAN temiz.

```
pfgod scan <dosya|dizin> [--json] [--deep] [--unpack] [--no-tls]
pfgod db info | db validate        # imza DB envanteri + kalkan sayaçları
pfgod selftest                     # 46 regresyon testi (bozuk-girdi füzesi dahil)
make | make asan | make ubsan
```

## Ne yapar / ne yapmaz

**Yapar** — PE (PE32/PE32+), .NET CLI meta tespiti, ELF (32/64), ZIP/APK,
DEX, Mach-O algılama; VMProtect (4 aile kapısı + 310 profil CİPA + katman),
Themida/Enigma/ASPack/... aile tabloları, PEiD 4787 + DIE 1287 EP imzaları,
42 algoritmalı TLS analiz motoru, derleyici tespiti, entropi/bintropy,
Android koruyucu kütüphaneleri (23 kural) + DEFLATE'lı classes.dex tarama,
DEX carve/repair, statik açma yardımı (NRV2B/D/E, aPLib, crypt-pe XOR/ADD/SUB
klen 1-20, PyInstaller TOC, UPX blok).

**Yapmaz** — hedef kodu ÇALIŞTIRMAZ; VMProtect/Themida'yı statik AÇMAZ
(dinamik köprü: docs/ROADMAP_GOD_SSS.md); skorlar olasılık iddiası taşımaz.

## Karar modeli (özet)

```
DETECTED    ≥2 BAĞIMSIZ motor aynı ailede uzlaşıyor (çapraz doğrulama)
PROBABLE    tek-motor güçlü kanıt
SUSPICIOUS  yalnız yapısal/sezgisel bulgu
NOT_DETECTED analiz tamamlandı, kanıt yok
UNKNOWN     kanıtlar zayıf/çelişkili
ERROR/UNSUPPORTED hata/biçim — asla tespitsizlik sayılmaz
```

## Belgeler

- docs/BUGFIX_LEDGER.md — iki raporun A..L maddeleri + 6 BONUS bulgu, kanıtlarıyla
- docs/ENGINEERING.md — mimari, kanıt modeli, güvenlik ilkeleri
- docs/SIGNATURE_POLICY.md — imza provenance/kalkanlar; unverified tablolar
- docs/ROADMAP_GOD_SSS.md — gerçek GOD SSS için kalan yol
- docs/KANIT_*.txt — selftest (46/0), 42-örnek gerçek korpus, DB envanteri

## Kaynak projeler ve lisans notu

| parça | kaynak | lisans |
|---|---|---|
| TLS motoru (42 algoritma), PackerDetect, CompilerDetect, PeInfo arayüzü | MVPALGORITHM | proje lisansı |
| universal_tara.h + 5 imza DB başlığı, detektor_db5 (310 profil) | MVP_GOD_SSS_TIER_PACKER_FINDER | proje lisansı |
| ziparc.hpp (inflate), .sig tabloları, kAndroidSo, aile adları | DEV_PLUS | UPX/UCL GPLv2+ bileşenleri içerir |
| NRV2B/D/E | UCL 1.03 (M.F.X.J. Oberhumer) | GPLv2+ |
| aPLib semantiği | Jørgen Ibsen aPLib depack.c referansı | freeware kaynak |
| DIE imza tabloları | horsicq/Detect-It-Easy | MIT/GPLv2 |

Denetim raporlarındaki tüm düzeltmeler docs/BUGFIX_LEDGER.md'de madde
numaralarıyla eşleşir.
