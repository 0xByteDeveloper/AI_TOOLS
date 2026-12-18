# PackerFinderGOD — v1.1.1 (GOD SSS hedefli statik analiz motoru)

Üç packer-finder projesinin (**DEV_PLUS** + **MVPALGORITHM** +
**MVP_GOD_SSS_TIER_PACKER_FINDER**) birleştirilmiş, **kanıt-merkezli** C++17
tespit + statik açma motoru. Sıfır bağımlılık; Linux derlemesi + Windows-cross
hedefi; ASAN/UBSAN temiz.

```
pfgod scan <dosya|dizin> [--json] [--deep] [--no-tls] [--unpack] [--outdir DIR]
pfgod db info | db validate        # imza DB envanteri + kalkan sayaçları
pfgod selftest                     # 371 regresyon testi (PASS/FAIL/SKIP ayrımı)
make -j8 | make -j8 asan | make -j8 ubsan   # GERÇEK paralel, object-file tabanlı
python3 scripts/pf_upx_oracle.py   # gerçek UPX 4.2.4 oracle (bayt-özdeş kanıt)
```

## v1.1.1 — RELEASE HARDENING & VERIFICATION

v1.1.0'dan farkı **yeni özellik değil, doğruluk/güvenlik/tekrarlanabilirlik**
(side-audit raporunun tüm kaynak kodu bulguları kapatıldı):

| # | Düzeltme | Kanıt |
|---|---|---|
| 1 | TLS motorundaki **imkânsız bit-maskesi** `(p[2]&0xF8)==0x4C` → `0x48` + SIB formu kuralı; klasik `mov [rsp+8],rcx` prologu v1.1.0'da HİÇ eşleşmiyordu | selftest `[TLS-MASK]`: 6 gerçek x64 ModRM vakası |
| 2 | ELF **extended numbering** (e_shnum=0→Shdr[0].sh_size; SHN_XINDEX→sh_link; PN_XNUM→sh_info) + e_phentsize/phdr taşma denetimi | `[ELF-EXT]`: 6 vaka (3 çözüm + 3 kurgu red) |
| 3 | PE **SizeOfOptionalHeader** alt sınırı (PE32≥96, PE32+≥112) + data-dizinleri optSize'a kıstı + **kesik bölüm tablosu RED** | `[PE-OH]/[PE-ST]` |
| 4 | UPX-PE `u_file_size` **512 MB üst sınırı + oran denetimi** (4 GB reserve tuzağı) + reserve 64 MB'a bağlandı | `[UPX-GUARD]`: u_file_size=0xFFFFFF00 → kontrollü hata |
| 5 | UPX-ELF başlık sertliği: EI_CLASS/EI_DATA/EI_VERSION/e_ehsize/e_phentsize **sessiz varsayım YOK**; phoff taşma-tuzası kapatıldı | `[UPX-GUARD]`: 6 kırmızı vaka |
| 6 | NRV2B/D/E **UCL kopya sınırı** (`olen+mLen==oend` = 1 bayt heap taşması): parr + engines iki motorda da | oracle füzesi 1600 mutasyonda 3 ASAN bulgusu → düzeltildi; 1600/1600 temiz + deterministik sınır regresyonu |
| 7 | PyInstaller çıkarımı: **sürücü-harfi/UNC/NUL/':' red**, kanonik kök denetimi, **symlink tuzağı koruması**, 20000 girdi / 512 MB toplam / 256 MB tek-dosya limitleri | `[PYI-SEC]`: tuzak arşivi + symlink saldırısı simülasyonu |
| 8 | Unpack kararları: **OK yalnız tam kanıtla** — boyut kanıtı kapı oldu (UNVERIFIED), entropi düşüşü tek başına kanıt değil (UNVERIFIED), kısmi çıkarım **PARTIAL** | boru hattı testleri + `anyOk` yalnız OK sayar |
| 9 | Kanıt zinciri: her unpack işleminde **girdi SHA-256 + çıktı SHA-256** (dizin çıktıda ad+boyut+özet manifest zinciri) | JSON/metin raporlarda |
| 10 | Test sistemi **PASS/FAIL/SKIP** ayrımı: oracle korpusu dağıtımda yoksa FAIL basılmaz, SKIP basılır (çalışmayan test PASS da değildir) | `selftest` çıktısı |
| 11 | Oracle scripti: her koşuda **temiz geçici dizin** (FileAlreadyExistsException düzeltildi), fuzz'ta **stderr sanitizer taraması** (rc=1 ≠ güvenli), **SHA-256 manifesti** | `scripts/pf_upx_oracle.py` |
| 12 | Makefile: **gerçek object-file paralel derleme** (`make -j8` artık gerçek -j8'dir) + bağımlılık takibi | `build/obj/`, `-MMD -MP` |

## Ne yapar / ne yapmaz

**Yapar** — PE (PE32/PE32+), .NET CLI meta tespiti, ELF (32/64), ZIP/APK,
DEX, Mach-O algılama; VMProtect (4 aile kapısı + 310 profil CİPA + katman),
Themida/Enigma/ASPack/... aile tabloları, PEiD 4787 + DIE 1287 EP imzaları,
42 algoritmalı TLS analiz motoru, derleyici tespiti, entropi/bintropy,
Android koruyucu kütüphaneleri + DEFLATE'lı classes.dex tarama, DEX
carve/repair; **13 geri-kazandırılmış analiz motoru** (Rich/compid, ImportHash,
malware-family göstergeleri, DOSX, SSS, SSS-formats, heuristics, Authenticode
yapı analizi, FLOSS-türevi string analizi, forensics, unpack-planner, UPX-ELF,
UPX-PE); **gerçek açma**: `--unpack` UPX-PE ("upx -d" bayt-özdeşi, oracle
kanıtlı), UPX-ELF (NRV2B/D/E + LZMA, oracle kanıtlı), PyInstaller TOC→disk,
crypt-pe (XOR/ADD/SUB), aPLib sondajı (tetik kanıtıyla).

**Yapmaz** — hedef kodu ÇALIŞTIRMAZ; VMProtect/Themida'yı statik AÇMAZ
(dinamik köprü: docs/ROADMAP_GOD_SSS.md); Authenticode **şifreleme doğrulaması**
yapmaz (yalnız imza YAPISI analizi); malware-family motoru tam YARA
yorumlayıcısı değildir (string/gösterge eşleştirme + eşik); PYZ içeriği
marshal gerektirir — ham olarak raporlanır.

## Karar modeli (özet)

```
DETECTED    ≥2 BAĞIMSIZ motor aynı ailede uzlaşıyor (çapraz doğrulama)
PROBABLE    tek-motor güçlü kanıt
SUSPICIOUS  yalnız yapısal/sezgisel bulgu
NOT_DETECTED analiz tamamlandı, kanıt yok
UNKNOWN     kanıtlar zayıf/çelişkili
ERROR/UNSUPPORTED hata/biçim — asla tespitsizlik sayılmaz
```

`--unpack` durumları: **OK** (tam kanıt) · **PARTIAL** (kısmi çıkarım) ·
**UNVERIFIED** (çıktı var, tam açıldığı kanıtlanamadı) · **FAILED** · **ATLANDI**.
`anyOk` yalnız OK ile true olur.

## Test gerçeği (bu sürümün dürüst sayıları)

- `pfgod selftest` — **371 PASS / 0 FAIL / 0 SKIP** (bu depo FULL_TEST
  oracle örnekleriyle geldiği için SKIP=0; SRC-only dağıtımda oracle
  kontrolleri [UP-1]/[UP-2] ve symlink ortamı yoksa SKIP basar)
- Release: GCC 14 `-Wall -Wextra` **sıfır uyarı** (Clang bu ortamda yok —
  iddia GCC ile doğrulandı)
- ASAN+UBSAN ve bağımsız UBSAN: **371/0, sıfır sanitizer raporu**
- UPX oracle: **24/24 bayt-özdeş** (fd64 PE32+ / fd32 PE32 / sqlite3.dll ×
  default+NRV2B+NRV2D+NRV2E+LZMA, UPX 4.2.4 `upx -d` ile cmp)
- ASAN fuzz: **1600/1600 temiz** (4 gerçek paketli örnek × 400 mutasyon;
  ölçüt: rc∈{0,1} **VE** stderr'de sanitizer izi yok — bu sürümde yakalanan
  3 heap-buffer-overflow düzeltildi)
- SHA-256 manifesti: `scripts/pf_upx_oracle.py` çıktısı

## Dağıtım ilkesi (iki-ZIP)

- `Packer_Finder_GOD_SRC.zip` — kaynak + imza DB + test KODU + belge (Deflate)
- `Packer_Finder_GOD_FULL_TEST.zip` — gerçek örnekler, oracle korpusu,
  doğrulama materyalleri (bilinçli ayrım; selftest bu pakette SKIP=0)

## Belgeler

- docs/BUGFIX_LEDGER.md — v1.0.0 birleşim defteri + v1.1.1 hardening kaydı
- docs/ENGINEERING.md — mimari, kanıt modeli, güvenlik ilkeleri
- docs/SIGNATURE_POLICY.md — imza provenance/kalkanlar; unverified tablolar
- docs/ROADMAP_GOD_SSS.md — gerçek GOD SSS için kalan yol (v1.1.1 durumuyla)
- docs/KANIT_SELFTEST.txt — bu sürümün gerçek test çıktıları
- docs/KANIT_KORPUS.txt — 42-örnek gerçek korpus envanteri

## Kaynak projeler ve lisans notu

| parça | kaynak | lisans |
|---|---|---|
| TLS motoru (42 algoritma), PackerDetect, CompilerDetect, PeInfo arayüzü | MVPALGORITHM | proje lisansı |
| universal_tara.h + 5 imza DB başlığı, detektor_db5 (310 profil) | MVP_GOD_SSS_TIER_PACKER_FINDER | proje lisansı |
| ziparc.hpp (inflate), .sig tabloları, kAndroidSo, aile adları | DEV_PLUS | UPX/UCL GPLv2+ bileşenleri içerir |
| NRV2B/D/E | UCL 1.03 (M.F.X.J. Oberhumer) | GPLv2+ |
| UPX-PE/UPX-ELF açıcı türetmeleri | UPX 4.2.4 (pefile.cpp/p_lx_elf.cpp/p_unix.cpp) | GPLv2+ |
| aPLib semantiği | Jørgen Ibsen aPLib depack.c referansı | freeware kaynak |
| DIE imza tabloları | horsicq/Detect-It-Easy | MIT/GPLv2 |

Denetim raporlarındaki tüm düzeltmeler docs/BUGFIX_LEDGER.md'de madde
numaralarıyla eşleşir.
