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

## v1.1.0 düzeltmeleri (ÖZELLİK PARİTESİ oturumu — "hatalar ve eksikler var düzelteceksin")

### Bellek güvenliği (ASAN/UBSAN — düzeltme öncesi selftest 2 rapor üretiyordu)

| # | Bulgu | Yer | Düzeltme | Kanıt |
|---|---|---|---|---|
| DZ-ASAN-f | floss fixture 11 baytlık diziden 12 bayt memcpy (global-buffer-overflow) | selftest_parr.cpp floss pencere testi | `memcpy(..., sizeof code)` | ASAN selftest 0 rapor; parr 241/241 |
| DZ-ASAN-g | ".NETCoreApp,Version=v" kalıbı 23 bayt sayıldı, dizge değişmezi 22 bayt (memcmp 1 bayt taşma) + sürüm ofseti 23 | parr/forensics.cpp netTargetFramework | kalıp 22; sürüm o2+22 | ASAN temiz; `[T.-FORENSICS]` |

### UPX-PE tam açıcı (DEV_PLUS portu — ORACLE 4.2.4'e göre 9 düzeltme)

| # | Bulgu | Düzeltme |
|---|---|---|
| DZ-UPE1 | girdi-listesi 0x00 sonlandırıcısı atlanıyordu (DEV_PLUS for(++p) kaybı) → 2. kayıt bozuk | pass-2 sonuna `++p` |
| DZ-UPE2 | reloc sayma turu for(f++) artışını yitirmişti → sayı şişer, decode çöpe yamalar | sayma döngüsüne `++f` |
| DZ-UPE3 | unfilter rebuild'lerden SONRA çalışıyordu (UPX önce yapar) | sıra: unfilter → imports → relocs → exports → resources |
| DZ-UPE4 | RELOCS_STRIPPED packed bayrağından değil orijinal oh'tan okunuyordu | ih.flags'tan (UPX 0.92 yorumu) |
| DZ-UPE5 | exports relocs'tan ÖNCE kuruluyordu → reloc yamaları yeni bloğu bozuyordu | UPX unpack0 sırası |
| DZ-UPE6 | relocs packed dosyanın imagebase'iyle yamalanıyordu | orijinal oh.imagebase |
| DZ-UPE7 | edir 40-bayt kopyası YENİ RVA'ları eziyordu (DEV_PLUS sırası hatası) | kopya ÖNCE, RVA yazımları SONRA; blok ALIGN_UP(,4) |
| DZ-UPE8 | UPX devel dalına göre DEBUG sıfırlaması kaldırılmıştı; **v4.2.4 (oracle) sıfırlar** | DEBUG+IAT+BOUND sıfırlaması geri (4.2.4 birebir) |
| DZ-UPE9 | rebuildResources HİÇ YOKTU → kaynaklı DLL/EXE açılımında .rsrc sıfır | UPX Resource ağacı + rebuildResources portu (sınır-güvenli) |

Kanıt: `scripts/pf_upx_oracle.py` — gerçek upx 4.2.4 ile paketlenmiş
fd64.exe (PE32+ MinGW) + fd32.exe (PE32 MSVC, Rich) + sqlite3.dll (PE32+ DLL,
2900+ export) + hello ELF64; yöntemler default/NRV2B/NRV2D/NRV2E/LZMA →
**20/20 BAYT-ÖZDEŞ** (upx -d ile cmp) + 4×400 kesme/mutasyon füzesi ASAN+UBSAN
altında 0 çöküş → **24/24 PASS**.

### parr modülleri (düzeltme öncesi 15 test KIRMIZIYDI)

| # | Bulgu | Yer | Düzeltme | Kanıt |
|---|---|---|---|---|
| DZ-RLX1 | RegexLite TOK_GROUP 1 karakter fazla ilerletiyordu → `^\.tsu(?:stub|arch)$` gibi TÜM grup desenleri sessizce eşleşmiyordu | parr/regexlite.hpp matchSeq | `p = e2 - 1` (net ++p = e2) | `.tsuarch/.tsustub` eşleşir; sözlük 14/14 |
| DZ-P3FIX | buildParrPe import alanı hdrEnd hizasında başlıyordu → ana bölüm raw'ının (0x200) altında kalıyor → RVA 0xF60 bölümlerin dışında → parseBinary importları HİÇ görmüyordu (imp=0; 11 test kızarıydı) | selftest_parr.cpp fixture | imp alanı max(hdrEnd, ro0)'dan; rsz VE vsz büyütülür | imphash/Themida/injector testleri PASS |
| DZ-P3FIX-3 | pe3 fixture'ında DanS yazılmıyordu → hasRich=false, kural tetiklenmiyordu | " | put32(0x60, dans) | Rich sıfır-sayım testi PASS |
| DZ-P3FIX-4/5/6 | kurgu bölüm adı ".tsuarez" (kaynaklarda yok) / "Enigma" tam-ad uyuşmazlığı / injector denetimi detail alanına bakıyordu (ad title'da) | " | .tsuarch / "Enigma Protector" / f.title | 3 test PASS |

Ölçüm: `pfgod selftest` **299 PASS / 0 FAIL** (Release=ASAN=UBSAN aynı).

### --unpack GERÇEK boru hattı (v1.1.0 ana teslimi)

`src/engines/unpacker.cpp` — modüller: upx-pe, upx-elf, pyinstaller, crypt-pe,
aplib-probe. Dürüstlük sözleşmesi: OK yalnız doğrulama geçerse; her deneme
raporlanır; başarısız açıktan çıktı yazılmaz; yol-geçişi adları reddedilir;
bilinmeyen biçimlerde çıktı dizini bile kirlenmez. CLI: `scan <dosya> --unpack
[--outdir DIR]` (dizin modülü bilinçli reddeder); JSON'a `unpack` alanı gömülür.

Kanıt: selftest `[UNPACK-PIPE]` 33 yeni test (gerçek UPX 4.2.4 paketli PE32+ ve
ELF örnekleri kalıcı repoda; PyInstaller diske çıkarım + `../evil.txt` red +
pyc sihir doğrulaması; crypt-pe birebir + entropi kanıtı; aplib-probe için
literal-kodlayıcı birebir + kanıtsız spekülatif yok + tetikli sondaj OK;
kesik akışta yanlış-OK sıfır; okunamayan girdi attempted=false). Toplam
selftest: **332 PASS / 0 FAIL** (Release = ASAN = UBSAN).
