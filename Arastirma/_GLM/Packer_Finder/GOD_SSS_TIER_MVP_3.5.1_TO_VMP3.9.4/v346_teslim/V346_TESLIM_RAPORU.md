# V346 TESLIM RAPORU — VARSAYILAN ÇIKTI ÇÖKÜŞÜ DÜZELTİLDİ (vm_count 1→2)

## Sorun (kullanıcı ölçümü, 2026-11-29 — test641.exe + alltrue + MovePlayer Ultra)
| Motor | Çıktı | ORJ 3.9.4'e oran |
|---|---|---|
| **ORJ VMProtect 3.9.4** | **12,690,432 B (12.1MB)** | %100 |
| V341 (vm_count=10) | 6,373,888 B | %50 |
| **V345 (vm_count=1)** | **3,398,656 B (3.2MB)** | **%27 — ÇÖKÜŞ** |

V345'in "%96-98 ORJ" kalibrasyonu **`-vi 2` bayrağıyla** alınmıştı. Kullanıcı bayrak/belirteç
VERMEDEN çalıştırdığında motor `core.cc:1812`'deki koşulsuz `vm_count = 1`'e düşüyordu →
VM ayak izi ikiye bölünüyor, koruma fiilen %27'ye iniyordu. **Kullanıcı haklı: bu bir downgrade'di.**

## Kök neden + çözüm (2 satır kod + 1 teslimat düzeltmesi)
1. **core.cc:1812** — `options.vm_count = 1` → **`options.vm_count = 2`**
   (ORJ'nin etkili varsayılanı: ORJ çıktısında ZATEN iki çalıştırılabilir VM bölümü var —
   vmp0 6.60MB + vmp2 6.07MB; fileALLTRUE vi=2 kalibrasyonu %98'in taşıyıcısı buydu.
   `VMInstances` özniteliği / `-vi` bayrağı verilirse yine o kazanır — 1817-1818 değişmedi.)
2. **intel.cc:28203** — junk tabanı 555 → **580** (V345 raporunda belgelenmiş %96→%100 adımı:
   2,428,416 × 1.045 ≈ 2,531,840 = ORJ ULTRA; kısa-ALU junk üretimini ölçekler)
3. **vmprotect_con.exe statik link** — önceki MinGW derlemesi libgcc_s_seh-1.dll /
   libstdc++-6.dll bekliyordu (wine testinde yakalandı: c0000135). Artık `-static`:
   yalnız KERNEL32/ADVAPI32/SHELL32/msvcrt — kullanıcı makinesinde çalışır.

## V346 doğrulama (Test_64.exe, alltrue eşdeğeri: Options=131840 + MovePlayer Ultra)
| Çalıştırma | Çıktı | Not |
|---|---|---|
| **Varsayılan (hiç bayrak yok)** | **11,817,984 B** | Eski V345 varsayılanı 3.24MB bandındaydı → **3.5 KAT** düzeltme |
| Windows vmprotect_con.exe (wine'da ÇALIŞTI) | 11,815,424 B | Linux ile aynı (%0.02 junk varyansı) |
| -vi 1 | 6,759,936 B | Eski vi=1 ölçeği (karşılaştırma için) |
| -vi 2 | 11,880,960 B | Varsayılan = kalibre değer ✓ |
| -vi 3 | 16,905,216 B | İstenirse daha yüksek bant |
| Paketlemesiz (Options=131584) | 13,585,408 B | Yapı ORJ ile birebir (aşağıda) |

### Paketlemesiz bölüm yapısı — ORJ 3.9.4 ile karşılaştırma
| Bölüm | V346 | ORJ 3.9.4 (kullanıcı dosyası) |
|---|---|---|
| orijinaller (.text/.rdata/.data/.pdata) | duruyor ✓ | duruyor ✓ |
| vmp0 (X, rastgele ad) | 6,918,656 B | 6,605,312 B (%105) |
| vmp1 (RW) | 2,560 B | 512 B |
| vmp2 (X, rastgele ad) | 6,650,880 B | 6,070,784 B (%110) |
| rastgele bölüm adları | ✓ | ✓ |

ORJ'nin kendi koşuları arası varyansı ±10'dur (11.54MB ↔ 12.69MB iki gerçek ORJ ölçümü).
V346 varsayılan çıktısı bu bandın içindedir.

## teslim edilenler
- VMProtect_3_5_1_Windows_V346_ULTIMATE.zip — GUI + konsol + SDK + ornekler + kanit
- vmp_3.5.1_yamali_V346_kaynak.zip — V346 yamalı tam kaynak
- (GitHub) vmprotect_con_linux — Linux ikilisi (ayrı dosya)
- MD5'ler: MD5LER.txt + MD5LER_PARCA.txt

## kullanım (kullanıcının senaryosu — bayrak GEREKMEZ)
```
vmprotect_con.exe giris.exe cikis.exe -pf alltrue.vmp
```
GUI'de de aynı: proje ayarı yapılmadıysa motor artık ORJ eşdeğeri ölçekte çalışır.
`-vi N` / GUI Instances / .vmp `VMInstances` verilirse yine o kazanır (1..10).

## dürüst notlar
- GUI (VMProtect.exe) bu pakette V346 motoruyla YENİDEN derlendi (V345 paketindeki GUI
  eski V344 motorunu taşıyordu — kullanıcının 3.24MB'lık çıktısı o motordan gelmiş olabilir).
- wine'da yalnızca motor koşusu doğrulandı (çıkış boyutu + PE yapısı). Korunan dosyanın
  Windows'ta çalışma testi kullanıcı tarafında yapılmalı (wine self-protect unpack'te
  page-fault veriyor — V307'den bilinir).
- Junk üretimi rastgele olduğundan çıktı boyutu koşu başına ±%0.5 oynar (ORJ'de de böyledir).
