# BUGFIX LEDGER — PackerFinderGOD v1.0.0

Bu defter, birleşik motora girişte yapılan **her düzeltmeyi** iki denetim
raporunun madde numaralarıyla ve **kanıtla** listeler. "Kanıt" sütunu
`pfgod selftest` içindeki somut regresyon testine karşılık gelir
(`docs/KANIT_SELFTEST.txt`: 46 PASS / 0 FAIL, ASAN+UBSAN altında).

## P0 — Bellek güvenliği (birleştirme ÖNCESİ zorunlu)

| # | Rapor maddesi | Kaynak projedeki yeri | Düzeltme | Kanıt |
|---|---|---|---|---|
| A | e_lfanew 32-bit taşması (ASAN doğrulamalı) | MVP_GOD vmpdet5.cpp:113 `e + 24 > n` | pedetect/PeFile.cpp: `inBounds` taşma-güvenli karşılaştırma; motor ham belleğe hiç erişmez | selftest `[A]`: e_lfanew=0xF0F0F0F0, 1-bayt MZ, kesik PE |
| B | NRV açıcılarında okuma-sonrası kontrol (ASAN: heap-buffer-overflow) | DEV_PLUS up_algo.cpp:31-55 | engines/nrv.cpp: BitSrc srcLen TAŞIR; her bayt/word okuması ÖNCE kendi sınırını kontrol eder, `err` bayrağı kilitlenir | `[B]`: srcLen=0 temiz hata + 200 rastgele bozuk akış, 0 crash |
| C | DEV_PLUS parsers.cpp PE/ELF kontrolleri | parsers.cpp, common.hpp:51-64 | Tamamen yeni sınır-önce PE (PeFile.cpp) + ELF (binary/format.hpp) ayrıştırıcı; 4-bayt magic'li dosya ELF64 sayılmaz; ELF32 p_flags doğru ofsetten | `[C]`: 4-bayt magic → geçersiz; PT_GNU_STACK W\|X doğru algılanır |
| D | MVPALGORITHM PeFile.cpp OOB riskleri | PeFile.cpp (opt header, rvaToOffset=SIZE_MAX, ordOff, debug) | PeFile.cpp yeniden yazıldı: blok-bütünü kontrol, ordinal/export/debug sınır kontrolleri | `[E]/[F]` testleri + ASAN korpus (42 gerçek örnek) |
| D+ | **BONUS-1**: TLS readTlsStruct 8 baytı 4 baytlık alana yazardı | TlsAlgoStatic.cpp:36-43 (raporlarda YOK — ASAN bu projede yakaladı) | 4+4 ayrı okumaya bölündü | ASAN selftest + korpus temiz |
| D+ | **BONUS-2**: TLS C08 Flags'i bool'a 4 bayt readAt | TlsAlgoCompiler.cpp:173 (raporlarda YOK — ASAN korpus turunda yakalandı) | `uint32_t cliFlags` geçicisi; ilOnly = flags & 1 | ASAN 42-örnek korpus temiz |
| D+ | **BONUS-3**: DEX map_list offset alanı SIZE'dan okunuyordu | DEV_PLUS sss_engine.cpp validateDex (raporlarda YOK) | engines/android.cpp: base+8 (gerçek offset alanı) | `[DEX] sentetik DEX doğrulanır` |

## P1 — Tespit doğruluğu

| # | Rapor maddesi | Düzeltme | Kanıt |
|---|---|---|---|
| E | PE32 import thunk 8 bayt sabiti | pedetect/PeFile.cpp: `is64 ? 8 : 4` genişlik + ordinal bayrağı biçime göre | `[E]`: PE32 ve PE32+ 3'er import, ADLARI ile |
| F | TLS AddressOfCallBacks VA yorumu | pedetect/PeFile.cpp TLS bloğu: imageBase düşülüp RVA'ya çevrilir (tek TLS yetkisi) | `[F]`: callback=2 |
| G | "Dosya açılamadı = VMProtect YOK" negatifi | core/verdicts.hpp: 7 ayrı karar; fusion hatayı asla tespitsizliğe çevirmez | `[K]`: ERROR korunur; 0-bayt dosya ERROR |
| H | TLS dizin varlığı = %100 güven | tls/TlsEngine.cpp: kademeli kanıt modeli (+35 dizin, +25 yapı, +25 dizi, +15 prolog, +10 exec; cezalar) VE tavan %95 | `[H]`: guven < %100 |
| I | PackerDetect substring bölüm eşleşmesi + smallImports kararsız | detect/PackerDetect.cpp: TAM ad/prefix eşleşmesi; iskelet import KARAR ŞARTINA girdi | selftest fixture taraması |
| J | sigengine güven = token sayısı; LE kapısı; bilinmeyen format kapıları | sig/sigengine.cpp: özgüllük = SOMUT BİT bazlı skor (olasılık iddiası YOK); `le` gerçek LE/LX biçimine bağlandı; bilinmeyen kapılar RED + `db validate` sayacı | `db validate` çıktısı |
| J+ | **BONUS-4**: tokEncode/tokMatch byte-order ters takılmıştı → her somut bayt her bayta eşleşiyordu (bu port sırasında oluşan hata; canlı ölçümle yakalandı: temiz dosyada 512 sahte eşleşme @0x0) | (mask<<8)\|val düzenine düzeltildi + '?X'/'X?' maskeleri doğru yönde | KANIT_KORPUS: temiz dosyalar UNKNOWN, sahte aile iddiaları sıfırlandı |
| J+ | **BONUS-5**: ep_only imzaları EP bölümünün HER ofsetinde gezdiriliyordu (DEV_PLUS scanEntrySection) → temiz dosyada ACProtect FP | sigengine: bölüm içi tarama yalnız fullRoot; ep_only yalnız GERÇEK EP ofsetinde | KANIT_KORPUS holdout |
| J+ | **BONUS-6**: import-kalıbı çöp imzaları (KERNEL32.DLL + sıfır dolgu, ep_only=false) tam-dosya taramasında temiz dosyaları vuruyor | sigengine load: import-boilerplate kalkanı + `db validate` sayacı; tam-dosya kümeleri ≥3 aile çakışması → tek SIG-AMBIG kanıtı | KANIT_KORPUS holdout |
| K | Fusion aynı kanıtı çok sayar (`min(99, score+agree*5)`) | fusion.cpp: correlationGroup'a göre GRUPLAMA; her gruptan en iyi skor bir kez; bağlam kategorileri (compiler/format/tls) aile iddiası üretemez; **DETECTED için ≥2 bağımsız motor** (çapraz doğrulama); tek motor → en fazla PROBABLE | `[K]`: 3 kanıt→2 grup; tek-motor→PROBABLE |
| — | ZIP-DEX: sıkıştırılmış classes.dex okunmuyordu | engines/android.cpp: ziparc::Inflator ile DEFLATE'dan bellek içinde açma | `[ZIP-DEX]`: wasCompressed=true doğrulandı |
| — | DEX carve boyut kırpma (up_main.cpp çökmesi) | dexCarve: aday boyutu daima kalan dosyaya klip | `[DEX] carve` |
| — | aPLib 4 hata (geri-referans, 110 dalı, getgamma, else-if zinciri) | engines/aplib.cpp: kanonik Ibsen depack.c semantiği + sınır kontrolleri | `[aPLib] 'ABA'` birebir |
| — | crypt-pe klen 5/10/20 maskesinde 1-bit kayma | engines/crypt_pe.cpp: `(1u<<4)\|(1u<<5)\|(1u<<10)\|(1u<<20)` | `[crypt-pe]`: klen=10 VE klen=5 kurtarıldı (eski maske bunları bulamıyordu) |
| — | PyInstaller TOC 25 bayt (sss_engine) | engines/pyinstaller.cpp: kanonik 18-bayt girdi | `[TOC]`: 2 girdi, adlar harfi harfine |

## Uygulanan yapı kararları

- **Tek PE yetkisi**: üç projenin parser'ı → tek sınır-önce `pedetect::PeFile`
  (arayüz korundu; TLS/Packer/Compiler motorları değişmeden derlendi).
- **Kanıt-merkezli model**: `DetectionEvidence{ruleId, engine, family, category,
  correlationGroup, provenance, rawScore}` + 7 karar durumu (verdicts.hpp).
- **Provenance taşınır**: evren DB K1/K2/K3 seviyeleri kanıtta yaşar;
  `harvest_*.inc` gibi doğrulanmamış tablolar `data/signatures/unverified/`
  altında durur ve **yüklenmez**.
- **Sahte-imza demeti** (obfus.h FAKE_SIGNATURES) korunur: aynı dosyada ≥2
  üreticinin bölüm adı → demet raporlanır, aile raporlanmaz.
- **Ana dilde çıktı**: CLI raporu Türkçe, JSON `pfgod-report-1` şemalı.

## Ölçüm (17-18.12.2026, bu depo)

- `pfgod selftest`: **46 PASS / 0 FAIL** (Release ve ASAN+UBSAN derlemelerinde aynı)
- 42 gerçek örneklik korpus (vmpdet ornekler/; gerçek Themida 3.2.4 + Enigma 7.80
  Wine çıktıları dahil): ASAN altında **0 sanitizer raporu**, Release ile birebir
  aynı kararlar (`docs/KANIT_KORPUS.txt`).
- Temiz holdout (7 dosya): **0 yanlış DETECTED**; zayıf kanıtlı dosyalar
  UNKNOWN/PROBABLE ile dürüst işaretlenir.
- Bilinm sınırları: skorlar KALİBRE EDİLMEMİŞ özgüllük değerleridir;
  gerçek-olay-olasılığı iddiası taşımaz (ROADMAP'te corpus kalibrasyonu).
