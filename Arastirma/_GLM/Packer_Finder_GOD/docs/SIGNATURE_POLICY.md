# SIGNATURE POLICY — PackerFinderGOD

## Yüklenen tablolar (data/signatures/)

| dosya | içerik | kaynak | durum |
|---|---|---|---|
| peid_master_v3.sig | 8.542 PEiD EP/bölüm imzası | PEiD projesi mirası | loaded (süzgeçli) |
| die_fmt_sigs.sig | 1.096 DIE çok-biçim imzası | horsicq/Detect-It-Easy (MIT) | loaded |
| die_ep_sigs.sig | 1.188 DIE EP deseni | DIE `db/PE/*.sg` karşılaştırma çıkarımı | loaded |
| crypto_constants.sig | 185 kripto sabiti katmanı | DIE YARA crypto kuralları (GPLv2) | loaded |

## Yüklenmeyen tablolar (data/signatures/unverified/)

| dosya | neden yüklenmiyor |
|---|---|
| harvest_master.sig | 70K-repo otomatik hasat, doğrulanmamış; sahte ondalık-hex kayıtları raporlandı |
| harvest_names.inc.txt | "not packed", "MSIE" gibi gürültü dizgiler; FP kaynağı |

Bunlar KORUNUR ama yüklenmez — provenance kaybı yaşanmaz; ileride elle
doğrulanıp `verified/` altına taşınabilir.

## Yükleme kalkanları (sig/sigengine.cpp)

1. **somut bayt < 6** → red (DEV_PLUS kalkanı; korunur)
2. **bozuk token** → kayıt tümüyle red
3. **bilinmeyen `; format = x` kapısı** → red (eski kod sessizce GEÇİRİYORDU);
   `db validate` sayacı görünür kılar
4. **import-kalıbı** (ep_only=false + düz "KERNEL32.DLL" kalıbı) → red:
   her 32-bit PE'nin import tablosunda bulunur; canlı FP kanıtlı
5. PEiD iç çöp kayıtları ("* [MSLRH]") → aile ADI üretemez ("" aile)

## Eşleşme semantiği

- `ep_only = true` imzalar YALNIZCA giriş noktası ofsetinde eşleşir (PEiD/DIE
  tanımı; DEV_PLUS bölüm içinde gezdiriyordu — düzeltildi).
- Eşleşme kümeleri: aynı ofsette ≥3 FARKLI aile → "genel prolog" kümesi,
  aile atfı YOK (tek SIG-AMBIG kanıtı); 2 aile → tavan 75; tek aile → tam özgüllük.
- Özgüllük = somut bit ağırlıklı skor; **olasılık iddiası taşımaz**.
- Fusion'da aile kararı için ≥2 bağımsız motor şartı (çapraz doğrulama).

## Provenance kaydı

Evren DB'si (universal_db.h vb.) kayıtları K1/K2/K3 kanıt seviyesi taşır ve
raporda görünür. Sürüm profil DB'si (detektor_db5.h) kullanıcının GERÇEK
Test_32/64 çıktısından (K2) üretilmiştir; 310 profil birebir boyut eşleşmesi
yapmadan aile/sürüm atmaz.
