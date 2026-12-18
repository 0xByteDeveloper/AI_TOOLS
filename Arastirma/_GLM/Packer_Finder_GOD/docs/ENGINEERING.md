# ENGINEERING — PackerFinderGOD

## Mimari (tek çekirdek + motor takıları)

```
pfgod CLI
   └── engines/scanner.cpp        orkestratör: dosya → biçim → motorlar → kanıt raporu
         ├── binary/format.hpp     biçim algılama + SINIR-ÖNCE ELF ayrıştırıcı
         ├── pedetect/            TEK PE yetkisi (PeFile.cpp — yeniden yazım)
         │     ├── tls/            42 algoritmalı TLS motoru (S01..E08, C, P)
         │     └── detect/         PackerDetect (tam-ad eşleşme) + CompilerDetect
         ├── evren/               universal_tara.h S0..S12 (PEiD 4787 + DIE 1287
         │                        EP imzası; bolum atlasi; sahte-demet kalkanı;
         │                        bintropy; yapisal; obfus; DRM) + 5 imza DB başlığı
         ├── sig/                 .sig userdb motoru (peid/die/crypto, çalışma anı)
         ├── engines/vmp.cpp      VMProtect uzmanı (4 aile kapısı, 310 profil
         │                        CİPA, katman, aile tablosu)
         ├── engines/android.cpp   APK/DEX: kAndroidSo 23 kural, framework,
         │                        DEFLATE'lı classes.dex, carve/repair
         └── engines/unpack helpers: nrv/aplib/crypt_pe/pyinstaller/upx_pe
         └── engines/unpacker.cpp  GERÇEK --unpack boru hattı (v1.1.1 dürüst
                        durumlar: OK/PARTIAL/UNVERIFIED/FAILED/ATLANDI;
                        girdi+çıktı SHA-256 kanıt zinciri; sürücü/UNC/symlink
                        güvenliği; girdi/boyut limitleri)
         └── parr/                 13 geri-kazandırılmış analiz motoru +
                        UPX-PE/UPX-ELF tam açıcılar + asar/wxapkg formats
   └── fusion/fusion.cpp          kanıt birleştirme + karar (tek YETKİLİ karar verici)
```

## Kanıt modeli

Her motor `DetectionEvidence` üretir; hiçbir motor "PACKED/CLEAN" kararı vermez.

- `correlationGroup`: aynı yapısal bulgunun farklı motorlarda tekrar sayılmasını
  önleyen anahtar (ör. `sec:vmp`). Fusion her gruptan YALNIZ en iyi skoru alır.
- `provenance`: `K1` (packer'ın kendi kaynağında satır kanıtı), `K2` (gerçek
  paketlenmiş çıktı), `K3` (miras/detektör sözlüğü), `sig-db`, `unverified`.
- Kategoriler karışmaz: packer / protector / compiler / installer /
  obfuscator / crypter / tls / format. Derleyici bilgisi ("MSVC", "Delphi")
  AİLE iddiası üretemez.
- Kararlar: `DETECTED / PROBABLE / SUSPICIOUS / NOT_DETECTED / UNKNOWN /
  ERROR / UNSUPPORTED`. Hata asla tespitsizliğe dönüşmez.
- **DETECTED için çapraz doğrulama**: aile kanıtının ≥2 BAĞIMSIZ motordan
  gelmesi gerekir. Tek-motor kaynaklı en güçlü imza bile en fazla PROBABLE
  üretir (temiz dosyada tek-imza FP'si canlı ölçümle kanıtlandığı için).

## Güven/özgüllük politikası

- Raporlardaki `%` değerleri **kalibre edilmemiş özgüllük skorlarıdır**;
  gerçek olay olasılığı iddiası YOKTUR.
- TLS dizini varlığı tek başına %100 vermez (kademeli kanıt + tavan %95).
- SUSPICIOUS tavanı %70, UNKNOWN tavanı %50 — belirsizlik kendini belli eder.

## Güvenlik ilkesi (tüm parser'larda)

1. Her erişim ÖNCE sınır/taşma kontrolü (ByteView / inBounds / readAt).
2. Bit akışları kaynak uzunluğunu taşır; okumadan önce kontrol, kilitlenir.
3. Hedef kod ASLA çalıştırılmaz (statik analiz; sandbox-yaklaşım).
4. Bozuk girdi = temiz hata; ASAN+UBSAN altında 371/371 test + 42-örnek korpus
   + UPX oracle 24/24 bayt-özdeş + 1600 mutasyonlu fuzz temiz (v1.1.1).

## Derleme / kullanım

```
make            # build/pfgod (C++17, -Wall -Wextra)
make asan       # build/pfgod_asan (address+undefined)
pfgod scan <dosya|dizin> [--json] [--deep] [--unpack] [--no-tls]
pfgod db info | db validate
pfgod selftest [-v]
```

Çıkış kodları: 0=BULUNAMADI, 1=tespit/PROBABLE+, 2=hata, 3=kullanım.
İmza dizini çözümü: `PFGOD_SIG_DIR` → `<exe>/data/signatures` → `./data/signatures`.
