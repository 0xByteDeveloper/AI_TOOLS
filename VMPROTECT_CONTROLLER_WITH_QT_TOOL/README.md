# VMPROTECT_CONTROLLER_WITH_QT_TOOL
## VMProtect Ultimate 3.9.4 — QT aracıyla uçtan uca bellek-düzeyi kontrol (2 zincir: 9 + 14 etap)

**Ne yapar:** VMProtect GUI'sini **ekran görüntüsü/OCR KULLANMADAN**, tamamen
bellek düzeyinde (dış süreçten okuma/yazma + Qt çağrı enjeksiyonu + XTEST
koordinat girdisi) sürer:

### Zincir 1 — Options akışı (etap 1-9)
1. **Etaplarla tab seçimi** — sol panelin gerçek yapısı bellekten çözülür
   (1. tab: project/functions radyoları — korundu; 2. tab: project ağacı
   QTreeView — Options satırı tıklanır, currentIndex=4 ile doğrulanır).
2. **Options ayarları** — 24 özellik `objects class=BoolProperty` ile
   envanterlenir; **tüm Yes'ler kapatılır, yalnız Virtualization açılır**
   (gerçek UI çift-tık toggle — çekirdeğe yazan yol; poke değil).
3. **Compile** — düğme bellekte bulunur (QToolButton, geo kalibrasyonu),
   XTEST tıklama; **derleme sırasında ajan kapalı** (ptrace derlemeyi
   çökertiyordu).
4. **Derleme aşamaları** — Compiling / Saving / **Saving Startup Code**
   aşamaları: `watch` rescan-diff olayları + ilerleme çubuğu **piksel analizi
   (% log'lama)** + X11 pencere envanteri.
5. **Çıktı takibi** — exeyi **nerede oluşturduğu** HelperDebug x3 dosya-olay
   kaydıyla loglanır (0 → +12.800 → +7.958.333 → … → 13.536.768 bayt,
   110 olay) → `C:\work\KonsolHelloworld_x64.vmp.exe`; PE yapısı + **VM-tespit
   davranışı** doğrulanır.

### Zincir 2 — Functions for Protection akışı (FX-1…FX-14)
1. **Options'ta TÜM özellikler kapatılır** — Virtualization Tools DAHİL
   (Zincir 1'den farklı: hiçbir seçenek açık kalmaz; yalnız fonksiyon
   koruması kalır).
2. **Functions for Protection sekmesi** — 2. tab ağacında ilk satır
   (`xclick(225,117)` → currentIndex=1); **AddFunction** QToolButton'ı
   bellekte visible=True olur (geo merkez 447,60).
3. **Add Function diyaloğu** — XTEST tıklama → 640×400 modal "AddFunction"
   penceresi (X11 envanteri + bellekte 155 widget'lık FunctionDialog yapısı:
   Address alanı + functions/options sekmeleri + Search + liste).
4. **Listeden fonksiyon seçme** — ilk satır `deneme` (adres 0000000140001000)
   tıklanır; seçim **Address alanından** doğrulanır (`propget text` =
   "0000000140001000" — SS/OCR'siz).
5. **Ekleme** — diyaloğun AddFunction düğmesi → pencerenin **X11'de
   kapanması** = eylemin alındığının kanıtı; ana form başlığında `*`
   (değişiklik işareti).
6. **Compilation Type = Ultra (Mutation + Virtualization)** — property grid
   hücresine 2 çift-tık (Virtualization→Mutation→Ultra); enum bellekten
   (CompilationTypeProperty) de okunabilir.
7. **Complexity = %40** — çift-tık → spin editörü **ajansız** açılır → XTEST
   '4','0',Return → "40%".
8. **Derleme + aşamalar** — ajan kapalı; kare-yakalama (~0,15 sn) + değişim
   analizi ile **Compiling → Saving (2 aşama; bu konfigürasyonda Saving
   Startup Code YOK)** + % okuma; Confirmation ~12 sn'de.
9. **Çıktı doğrulama** — `KonsolHelloworld_x64.vmp.exe` **2.656.768 bayt**;
   PE: orijinal bölümler ham + **.2p$** VM bölümü (2,64 MB); **deneme
   fonksiyonu @0x140001000 artık `call → .2p$`** = fonksiyon sanal makineye
   alındı (bayt-düzeyi kanıt).

**Kullandığı araçlar:** `uqt_agent` V3.5
(UniversalMVPUIAlgorithm_QT repo'su) + X11 yardımcıları (xclick/xkey/xwinlist)
+ HelperDebug (x3 dosya izleyici). Rootless wine 10 + Xvfb üzerinde GERÇEK
VMProtect Ultimate 3.9.4 (statik MSVC Qt5) hedefine karşı doğrulandı.

**AI ajan talimatı:** `SKILL.md` (kurulum + iki zincirin komut zincirleri +
kritik kurallar + kontrol listeleri). Etap detayları: `etaplar/` (Options) +
`etaplar_fonksiyon/` (Fonksiyon). Yeniden koşum: `scripts/`. Kanıtlar:
`kanit/` + `ss/` (Options), `kanit_fonksiyon/` + `ss_fonksiyon/` (Fonksiyon)
— SS'ler yalnız insan kanıtı, hiçbir analiz SS/OCR'den alınmadı.

**Yeni koşunun en kısa yolu:**
```bash
source scripts/vmp_env2.sh && bash scripts/vmp_baslat.sh   # PID öğren
python3 scripts/fazKAL.py <PID>        # Zincir 1: Options akışı (tümü tek dosya)
# Zincir 2: Fonksiyon akışı (PID'yi kendisi bulur, 3 dosya sırayla):
python3 scripts/fxZINCIR.py           # FX-1..8: yükle+kapat+sekme+dialog+deneme+ekle
python3 scripts/fx6d_ayar.py           # FX-9..10: Ultra (V+M) + Complexity %40
python3 scripts/fx9_derle.py           # FX-11..14: derleme+aşamalar+çıktı
```

**Doğrulanmış sonuçlar:**
- **Zincir 1:** tüm koruma seçenekleri No + yalnız Virtualization Tools
  Detection Yes bellek durumuyla derlendi; çıktı exe VM-altında
  çalıştırıldığında 300×80 "Sorry, this application cannot run under a
  Virtual Machine." diyaloğu açıldı — ayarlar derleyiciye GERÇEKTEN
  uygulandı (`etaplar/etap9.md`).
- **Zincir 2:** tüm seçenekler No + yalnız `deneme` fonksiyonu Ultra (V+M)
  %40 ile korundu; çıktı 2.656.768 bayt, `.2p$` VM bölümlü, deneme gövdesi
  VM'ye taşınmış (`etaplar_fonksiyon/fx14.md`).
