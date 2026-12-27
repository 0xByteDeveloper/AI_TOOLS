# VMPROTECT_CONTROLLER_WITH_QT_TOOL
## VMProtect Ultimate 3.9.4 — QT aracıyla uçtan uca bellek-düzeyi kontrol (9 etap)

**Ne yapar:** VMProtect GUI'sini **ekran görüntüsü/OCR KULLANMADAN**, tamamen
bellek düzeyinde (dış süreçten okuma/yazma + Qt çağrı enjeksiyonu + XTEST
koordinat girdisi) sürer:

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
   aşamaları: `watch` rescan-diff olayları (ProgressDialog + QProgressBar
   + QLabel bellekte) + ajansız koşuda ilerleme çubuğu **piksel analizi
   (% log'lama)** + X11 pencere envanteri.
5. **Çıktı takibi** — exeyi **nerede oluşturduğu** HelperDebug x3 dosya-olay
   kaydıyla loglanır (0 → +12.800 → +7.958.333 → … → 13.536.768 bayt,
   110 olay) → `C:\work\KonsolHelloworld_x64.vmp.exe`; PE yapısı (orijinal
   bölümler ham + .vmp0/1/2) + **VM-tespit davranışı** doğrulanır.

**Kullandığı araçlar:** `uqt_agent` V3.5
(UniversalMVPUIAlgorithm_QT repo'su) + X11 yardımcıları (xclick/xwinlist)
+ HelperDebug (x3 dosya izleyici). Rootless wine 10 + Xvfb üzerinde GERÇEK
VMProtect Ultimate 3.9.4 (statik MSVC Qt5) hedefine karşı doğrulandı.

**AI ajan talimatı:** `SKILL.md` (kurulum + 9 etap komut zinciri + kontrol
listesi). Etap detayları: `etaplar/`. Yeniden koşum: `scripts/`. Kanıtlar:
`kanit/` + `ss/` (SS'ler yalnız insan kanıtı — hiçbir analiz SS/OCR'den
alınmadı).

**Yeni koşunun en kısa yolu:**
```bash
source scripts/vmp_env2.sh && bash scripts/vmp_baslat.sh   # PID öğren
python3 scripts/fazKAL.py <PID>   # taze süreçle tüm zinciri koşar
```

**Doğrulanmış sonuç:** tüm koruma seçenekleri No + yalnız Virtualization
Tools Detection Yes bellek durumuyla derlendi; çıktı exe VM-altında
çalıştırıldığında 300×80 "Sorry, this application cannot run under a Virtual
Machine." diyaloğu açıldı (mesaj süreç belleğinde UTF-16 olarak da bulundu) —
yani ayarlar derleyiciye GERÇEKTEN uygulandı (eski zincirin "sessizce
çalışan" hatası giderildi; bkz. `etaplar/etap9.md`).
