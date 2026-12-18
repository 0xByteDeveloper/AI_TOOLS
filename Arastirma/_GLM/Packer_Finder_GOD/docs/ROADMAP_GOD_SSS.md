# ROADMAP — GOD SSS TIER'a kalan yol (dürüst plan; v1.1.1 durumu)

v1.1.1 itibarıyla TAMAMLANAN temel şartlar: statik tespit çekirdeği (3 proje
birleşimi) + 13 geri-kazandırılmış analiz motoru + GERÇEK unpack boru hattı
(UPX-PE bayt-özdeş açıcı — "upx -d" ile 24/24 oracle; UPX-ELF; PyInstaller
çıkarımı; crypt-pe) + parser/unpack sertleştirme (side-audit kapanışı) +
ASAN/UBSAN + tekrarlanabilir oracle/fuzz altyapısı (371/0 selftest).
**GOD SSS TIER iddiası için hâlâ gerekenler** (aşağıdakiler tamamlanmadan
"SSS" yalnızca özellik hedefidir, garanti değil):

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

## 5. ~~Tam PE rebuild~~ (v1.1.0-1.1.1'de TAMAMLANDI)
UPX-PE tam yeniden kurma (import/TLS/resource/reloc rebuild) teslim edildi:
`parr/upx_pe.cpp` "upx -d" bayt-özdeşi — gerçek UPX 4.2.4 oracle'ında
15 PE vakası (fd64/fd32/sqlite3.dll × 5 yöntem) bayt-özdeş doğrulandı.
Kalan: PE korpusunu genişletmek (resource/relocation ağırlıklı DLL'ler,
MinGW/MSVC çeşitliliği) — FULL_TEST paketindeki oracle örnekleriyle.

## 6. Web/API (güvenli tasarım hazır)
HTTP sunucusu YOK (bilinçli). Eklenirse: localhost bind + token kimlik
doğrulama + allowlist kök dizin + CORS yok (denetim maddesi L gereksinimleri
ENGINEERING.md'de yazılıdır).

## Lisans uyumu (denetim notu)
UPX/UCL kaynaklı NRV kodu GPLv2+; DIE tabanlı .sig'ler MIT/GPLv2 karışık;
aPLib semantiği Ibsen referansı. Dağıtımda üçüncü-parti lisans bildirimleri
README'de listelenir; ticari birleştirmede yeniden değerlendirilmelidir.
