# ROADMAP — GOD SSS TIER'a kalan yol (dürüst plan)

Bu sürüm v1.0.0, iki denetim raporundaki P0/P1 maddelerinin tamamını ve
kalite kalkanlarını uygular. **GOD SSS TIER iddiası için hâlâ gerekenler**
(aşağıdakiler tamamlanmadan "SSS" yalnızca özellik hedefidir, garanti değil):

## 1. Dinamik unpack köprüsü (en büyük açık)
VMProtect/Themida/ASProtect STATİK olarak açılamaz. Unicorn/Qiling veya native
debugger ile OEP yakalama + IAT onarımı (Scylla benzeri) + dump-unpack döngüsü.
Statik taraf hazır: NRV/aPLib/crypt-pe/PyInstaller/UPX-blok açıcıları sınırlar-
önce çalışır; `--unpack` kanal köprüsünü bekliyor.

## 2. .NET derin katman
ECMA-335 metadata + IL dökümü, AntiTamper/Constants devirt, de4dot eşdeğeri
string kurtarma. (ConfuserEx/Reactor tespiti var; açma yok.)

## 3. Gerçek corpus kalibrasyonu
- Desteklenen her aile için ≥30 GERÇEK örnek + temiz holdout (MSVC/MinGW/
  Clang/Delphi/Go/Rust çıktıları; DLL/EXE; PE32/PE32+; imzalı; overlay'li;
  yüksek entropili temiz dosyalar).
- Precision/Recall/F1 + karışıklık matrisi raporu; skorların olasılığa
  KALİBRASYONU (Platt/istatistiksel eşleme) — ancak o zaman "%X güven" gerçek
  olasılık söyleyebilir.
- APK/DEX tarafı: paketlenmiş/temiz APK korpusu.

## 4. Fuzzing + CI
libFuzzer/AFL++ harness'ları (parser, nrv, aplib, inflate, dex), OSS-Friend
CI (Linux+Windows cross), her crash için kalıcı fixture.

## 5. Tam PE rebuild
UPX-PE tam yeniden kurma (import/TLS/resource/reloc rebuild) — statik
açılmış blob'dan çalıştırılabilir PE üretimi.

## 6. Web/API (güvenli tasarım hazır)
HTTP sunucusu YOK (bilinçli). Eklenirse: localhost bind + token kimlik
doğrulama + allowlist kök dizin + CORS yok (denetim maddesi L gereksinimleri
ENGINEERING.md'de yazılıdır).

## Lisans uyumu (denetim notu)
UPX/UCL kaynaklı NRV kodu GPLv2+; DIE tabanlı .sig'ler MIT/GPLv2 karışık;
aPLib semantiği Ibsen referansı. Dağıtımda üçüncü-parti lisans bildirimleri
README'de listelenir; ticari birleştirmede yeniden değerlendirilmelidir.
