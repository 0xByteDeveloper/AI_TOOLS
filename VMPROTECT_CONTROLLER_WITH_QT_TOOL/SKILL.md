# SKILL.md — VMPROTECT_CONTROLLER_WITH_QT_TOOL
## VMProtect Ultimate 3.9.4 GUI'sini bellek düzeyinde etap etap sürmek (SS/OCR YOK)

**Ne zaman kullan:** Bir VMProtect (veya Qt menülü başka bir koruma/paketleme
GUI'si) sürecini **SS/OCR almadan, ekran görüntüsü analizine hiç başvurmadan**
programatik olarak sürmeniz gerekiyorsa: exe yükleme → sekme (tab) seçimi →
Options ayarlarını değiştirme → Compile → derleme aşamalarını izleme → çıktı
exeyi bulma/doğrulama. Bu skill **İKİ aracı birlikte** kullanır:

1. **uqt_agent V3.5** (repo: `https://github.com/0xByteDeveloper/UniversalMVPUIAlgorithm_QT`)
   — hedef süreç belleğine dışarıdan bağlanan, formu/widget'ı/özelliği bellekten
   okuyan, Qt çağrılarını uzaktan yürüten JSON-lines ajan.
2. **X11 yardımcıları** (`xclick`, `xwinlist`, `xkey`...) — XTEST koordinat
   tıklaması + pencere envanteri (ajanın ptrace'i riskli olduğu anlarda
   güvenli yol).

Bu klasörde: **etaplar/** (9 etap raporu — nasıl yapıldı), **scripts/**
(yeniden koşılabilir sürücüler), **kanit/** (gerçek koşu logları), **ss/**
(kanıt ekran görüntüleri — analizde KULLANILMADI, yalnızca insan kanıtı).

---

## BÖLÜM 1 — NE YAPMAN GEREKİR (kurulum + ortam)

### 1.1 Ortam şartnamesi (doğrulanmış koşunun birebir kopyası)

| Bileşen | Değer |
|---|---|
| OS | Linux sandbox (rootless; root GEREKMEZ) |
| Display | Xvfb `:95`, `1600x1000x24` (`Xvfb :95 -screen 0 1600x1000x24 &`) |
| Wine | rootless wine 10 (`wine64`), `wineshim.so` LD_PRELOAD ile |
| WINEPREFIX | `<vmprotect_root>/wineprefix` (drive_c/work içinde VMP kurulu) |
| VMProtect | **Ultimate 3.9.4** (statik MSVC Qt5, kendi koruması altında) `drive_c/work/VMP/VMProtect.exe` |
| Hedef exe | `C:\work\KonsolHelloworld_x64.exe` (PE32+ x64, ~12.800 bayt) |
| Ajan | `uqt_agent` + `umvpqt_cli` — UniversalMVPUIAlgorithm_QT (V3.5) derlemesi |
| Ek | capstone (disassembly), libXtst (XTEST), Python3+PIL (sürücüler) |

### 1.2 Ajanı derle (Linux sandbox; Windows için repo CMakeLists.txt)

```bash
git clone https://github.com/0xByteDeveloper/UniversalMVPUIAlgorithm_QT
cd UniversalMVPUIAlgorithm_QT
# capstone yoksa: git clone capstone 5.0.1 → make → CAP=<capstone-kok>
SRC="src/process_linux.cpp src/module.cpp src/qt_layouts.cpp src/qt_metaobject.cpp \
src/qt_scan.cpp src/qt_connections.cpp src/qt_items.cpp src/disasm.cpp \
src/analyzer.cpp src/report.cpp src/json.cpp src/invoke_common.cpp \
src/invoke_linux.cpp src/invoke_x11.cpp src/agent.cpp"
g++ -std=c++17 -O2 -Iinclude -Isrc -I$CAP/include $SRC cli/main.cpp \
    -L$CAP -lcapstone -o umvpqt_cli
g++ -std=c++17 -O2 -Iinclude -Isrc -I$CAP/include $SRC cli/agent_main.cpp \
    -L$CAP -lcapstone -o uqt_agent
# Windows: cmake -B build -G "Visual Studio 17 2022" -A x64 (MSVC) veya MinGW
#          — hazır ikililer repo içinde: bin/Win64/umvpqt_cli.exe, uqt_agent.exe
```

### 1.3 X yardımcılarını derle ve VMProtect'i başlat

```bash
cd scripts/
for s in xclick xwinlist xstate xwmove winat; do gcc -O2 $s.c -o $s -lX11; done
# (xkey/xsnap eşdeğer XTEST/XGetImage araçları da kullanılabilir)
source vmp_env2.sh      # WINEPREFIX, DISPLAY=:95, wineshim LD_PRELOAD, WINE64 tanımlar
bash vmp_baslat.sh      # VMProtect.exe'i 'C:\work\KonsolHelloworld_x64.exe'
                        # ARGV İLE başlatır → Linux PID'yi ve pencereleri basar
```

**Dikkat — argv ile yükleme şart değil ama en güvenli yoldur:** karşılama
ekranındaki "Open..." düğmesine tıklayıp modal QFileDialog'a X girdisi
enjekte etmek Wine 10 altında hedefi ÇÖKERTİYOR. VMProtect'in komut satırı
yükleme özelliğini (argv) kullan; "Open..." düğmesinin bellekte varolduğu
`propget text` ile KANITLANIR (SS'siz).

---

## BÖLÜM 2 — ETAP ZİNCİRİ (nasıl yapıldı — gerçek koşudan komutlarla)

Aşağıdaki her komut gerçek VMProtect koşusunda birebir çalıştırılmıştır
(kanıt: `kanit/etapZ789_agent.jsonl`, `kanit/fazKAL.log`). Sürücü kütüphane:
`scripts/agentlib.py` → `AgentSess(pid)` oturumu `cmd(dict)` ile JSON-lines.

### ETAP 0 — taze süreç + ajan bağlantısı
```python
s = AgentSess(PID)
s.cmd({"cmd":"attach","pid":PID})
s.cmd({"cmd":"analyze"}, timeout=150)     # 3700+ QObject, ~400 widget
r = s.cmd({"cmd":"forms"})
```

### ETAP 1 — karşılama analizi
```python
r = s.cmd({"cmd":"propget","addr":"<MainWindow>","prop":"windowTitle"})
#  → "VMProtect Ultimate [registered]"  ← windowTitle BELLEKTEN
# QuickStart düğmeleri: find/objects ile "Open...", "Examples...", "Help"
```
**Kontrol:** `windowTitle` yukarıdaki gibi dönüyor; QuickStart metinleri
`propget text` ile okunuyor. (`etaplar/etap1.md`, `ss/etap1_vmp_acilis.png`)

### ETAP 2 — exe yükleme
Wine argv'siyle yüklendi (1.3). Sonra:
```python
r = s.cmd({"cmd":"forms"})
# MainWindow title → "KonsolHelloworld_x64.exe.vmp — VMProtect Ultimate [registered]"
```
**Kontrol:** başlık `*.exe.vmp — ...` biçimine döndü; widget sayısı arttı
(≈117). Proje GUI tarafından **varsayılanlarla** oluşturuldu (elle yazılmış
.vmp DEĞİL — zincirin sırrı budur: yanlış ayarları yok sayıp gerçek UI
durumundan devam edilir). (`etaplar/etap2.md`)

### ETAP 3 — ETAPLARLA TAB SEÇİMİ (kullanıcının "tab" yapısı)
VMProtect sol panelinin **gerçek yapısı** (bellekten çözüldü):
- **1. TAB** = dikey radyo grubu: `project / functions / details` —
  **1. seçenek (project) KORUNUR** (varsayılan; `propget checked` ile doğrulanır).
- **1. tabın seçimi 2. tabı değiştirir** — **2. TAB** = `QTreeView objectName=project`
  @ (65,87,320×893): FFP/Licenses/Files/Script/**Options** düğümleri.
- **Options satırı:** satır bandı taraması (`xclick` + `propget currentIndex`):
  y≈216-243 satırı → idx4 → **`xclick(225,229)`** tıklaması.
```python
r = s.cmd({"cmd":"propget","addr":"0x2c8bf0","prop":"currentIndex"})
#  → 4  (Options sayfası = 4. içerik sayfası)
```
**Alternatif yol (kanıtlandı):** `vcall setCurrentIndex(1)` — vcall da
currentIndex=1 döndürdü; koordinat tıklaması da aynı sonucu verdi.
**Kontrol:** merkez sayfa `currentIndex=4`, Options grid görünür; poke-diff
kalibrasyonu tek satırın (y=225) sayfasını doğrular. (`etaplar/etap3.md`)

### ETAP 4 — Options özellik listesi (bellekten tam envanter)
```python
r = s.cmd({"cmd":"objects","class":"BoolProperty","fields":True})
# 18 BoolProperty + Enum/Value/String/CompilationType/Watermark... = 24 özellik
r = s.cmd({"cmd":"peek","addr":"<BoolProperty+0x38>","size":1})  # değer baytı
```
**Bulunan başlangıç durumu:** Yes = MemoryProtection, ImportProtection,
ResourceProtection, PackOutputFile, StripDebugInfo (5 adet);
No = VirtualizationTools + 12 diğer. (`etaplar/etap4.md`)

### ETAP 5 — AYARLARDAN HER ŞEYİ KAPATMA (tüm Yes → No)
**KRİTİK KURAL — poke YETMEZ:** `poke` (BoolProperty+0x38 baytına 1 yazmak)
yalnız **görüntü önbelleğini** değiştirir; VMProtect'in **çekirdek proje
nesnesine yazmaz** → derleyici derleme anında ÇEKİRDEĞİ okur → eski ayarlarla
derler (geçmiş hatanın kökü: "derlendi ama VM-tespit kodu yoktu" — bu yüzden).
**Kalıcı değişiklik = GERÇEK UI akışı:** Options sayfası açıkken her Yes
hücresi **çift tıklanır** (`xclick(715, satır_y)` iki kez) — combobox editörü
toggle üretir, setter çalışır, **çekirdek güncellenir**.
Satır y'leri poke-diff piksel kalibrasyonu ile bulunur (tek poke → sayfa
değiştir → geri → yerel piksel farkı olan satır = hedef satır).
```python
# kalibrasyon (fazKAL.py): değişim bantları → satır y'leri
# MemoryProtection:243, ImportProtection:268, ResourceProtection:293,
# PackOutputFile:318, VirtualizationTools:418, StripDebugInfo:493
# çift tık toggle: xclick(715, y); xclick(715, y)   # ~1sn ara ile
# doğrulama:
r = s.cmd({"cmd":"peek","addr":"<adres>","size":1})  # 1 → 0
```
**Kontrol:** 5 özellik peek=0, `ss/etap5_hepsi_no.png`. (`etaplar/etap5.md`)

### ETAP 6 — SADECE VIRTUALIZATION AÇMA
Aynı çift-tık toggle ile VirtualizationTools hücresi No→Yes.
```python
r = s.cmd({"cmd":"peek","addr":"<VirtTools+0x38>","size":1})   # → 1
```
**Kontrol:** peek=1; SON DURUM: 18 özellikte yalnız VirtualizationTools=1
(fazKAL.log "SON DURUM" bloğu 18 satır 0 + 1 adet 1). (`etaplar/etap6.md`)

### ETAP 7 — COMPILE DÜĞMESİ
```python
r = s.cmd({"cmd":"find","text":"Compile"})
# → QToolButton rect gx=320 gy=5 w=27 h=27 (bellekte)
r = s.cmd({"cmd":"geo","text":"Compile"})   # veya find sonucundan
# → araç çubuğu düğmesi: ekran = geo + 26 (başlık-çubuğu kalibrasyonu)
#   → tıklama noktası (333,67) = (320+13, 54+13)
xclick(333, 67)
```
**Dikkat:** (349,56,32×23) düğmesi ÇALIŞTIR'dır — düğme ayrımı boyut
imzasıyla (27×27) yapılır. `vcall MainWindow::compile()` da denenmişti;
derleme başlaktı ama koordinat tıklaması en güvenli sonuç veren yoldur.
**EN KRİTİK KURAL — AJANI KAPAT:** derleme tıklamasından ÖNCE ajan
oturumu tamamen kapatılır (`{"cmd":"quit"}` + süreç bitişi): derleme
sırasındaki ptrace müdahaleleri hedefi çökertiyordu; ajansız koşuda
derleme kesintisiz tamamlandı. (`etaplar/etap7.md`, kanıt:
`kanit/etap_formal_B.log` "ADAY (27x27): gx=320 gy=54")

### ETAP 8 — DERLEME AŞAMALARINI GÖRME + % LOG'LAMA
Derleme penceresi bellekte oluşur (ajan açıkken `watch` kanıtı):
```
[YENI FORM] QDialog / ProgressDialog @0x...
[YENI WIDGET] QProgressBar
[YENI WIDGET] QToolButton name=cancel
[YENI WIDGET] QLabel "SavingStartupCode..."
```
Üç aşama sırasıyla: **Compiling... → Saving... → Saving Startup Code...**
(her aşama %100'e ulaşınca sıradakine geçer) → sonunda **Confirmation**
(Yes/No) diyaloğu.

**% ve aşama izleme (ajan kapalıyken — güvenli yol):**
1. **Piksel analizi** (fazKAL.py): ilerleme çubuğu bölgesi y=456-510;
   dolu kısım RGB(179,201,230), boş kısım RGB(217,224,230) →
   `oran = dolu_piksel / bölge` = anlık %; **oranın 1.0'a ulaşıp sıfırlanması
   = yeni aşama başlangıcı** → 3 aşama otomatik tespit edilir.
2. **X11 pencere envanteri** (xwinlist): "VMProtect" ilerleme penceresi
   + "Confirmation" görünüm anları.
3. **QProgressBar propget value** (ajan açık koşulda): 0-100 doğrudan
   bellekten — derleme yoğunluğunda qt_metacall yanıtları >8sn zaman
   aşımına uğrayabilir; o durumda 1-2 numaralı yollar kullanılır.
4. **HelperDebug x3 dosya olayı** (aşağıda) → aşama saatleri + çıktı boyutu.

```python
# fazKAL.py özeti (piksel yolu)
bar = bar_fraction(crop(y=456..510))         # 0.0 .. 1.0
if bar > 0.95: asama += 1                     # aşama geçişi
L(f"t+{t:5.1f} oran={bar:.2f} aşama={asama}")
# 6 kanıt SS: her aşamanın ~%0 (1a/2a/3a) ve ~%90 (1b/2b/3b) anı
```
**Confirmation yanıtı:** `xwinlist`'te Confirmation görülünce SS alınır;
Yes düğmesi `forms deep` ile bellekten çözülüp merkezine `xclick`, ya da
`xkey Return` (varsayılan düğme Yes). → **korumalı exe ÇALIŞIR.**
**Kontrol:** `ss/etap8_1a...3b.png` (6 aşama SS) + `etap8_confirmation.png`;
aşama zaman çizelgesi: Compiling t+0→10.4, Saving t+10.9→27.8,
Saving Startup Code t+28.3→43.3, Confirmation t+43.8 (koşuya göre değişir).
(`etaplar/etap8.md`)

### ETAP 9 — EXEYİ NEREYE OLUŞTURDUĞUNU LOG'LAMA + NİHAİ DOĞRULAMA
**Çıktı yeri:** `C:\work\` (= `<WINEPREFIX>/drive_c/work/`) —
`KonsolHelloworld_x64.vmp.exe` (girdinin yanına, `.vmp.exe` ek-uzantısıyla).

**Oluşturulmayı olay-event olarak izleme — HelperDebug dış exe (x3):**
```bash
# derleme tıklamasından ÖNCE, ayrı süreçten:
<path>/HelperDebug64.exe --mode files --watchdir 'C:\work' --pid <VMP_pid>
# → DOSYA OLUSTURULDU: C:\work\KonsolHelloworld_x64.vmp.exe (0 bayt)
#   → yazımlar: +12.800 → +7.958.333 → ... → 13.536.768 bayt  (110 olay)
```
kanıt: `kanit/kanit_helperdebug_yaratma.log` — exe'nin nerede, ne zaman,
kaç baytla, hangi büyüme adımlarıyla oluşturulduğu tam kayıttır.
(X11 tarafında da çıktı exe'nin konsol penceresi `xwinlist`'te görünür.)

**Nihai doğrulama (dosya + PE + davranış):**
1. Dosya: `ls -la <WINEPREFIX>/drive_c/work/KonsolHelloworld_x64.vmp.exe`
   (≈12,9-13,5 MB; orijinal 12.800 bayt).
2. PE yapısı: orijinal bölümler `.text/.rdata/.data/.pdata` **ham yerinde**
   (paketleme kapalı: raw≠0) + 3 VMP bölümü `.vmp0/1/2` (VM kodu + çalışma
   zamanı) — paketleme açık olsaydı orijinal bölümler raw=0 olurdu.
3. **VM-tespit davranışı:** çıktıyı wine ile ÇALIŞTIR → CPUID hypervisor
   bayrağı olan makinede (sandbox dahil) **300×80 "Sorry, this application
   cannot run under a Virtual Machine."** diyaloğu açılır — mesaj süreç
   belleğinde UTF-16 olarak da bulunur (ajanla: `strings pattern="Virtual Machine"`).
   Bu diyalog = **Virtualization Tools Detection çalışıyor** = ayarlar
   gerçekten derleyiciye uygulandı. (`etaplar/etap9.md`)

---

## BÖLÜM 3 — KRİTİK KURALLAR (kanıtlanmış dersler)

| # | Kural | Kanıt |
|---|---|---|
| 1 | **poke kalıcı ayar DEĞİŞTİRMEZ** — görüntü önbelleğine yazar; çekirdek için gerçek UI toggle (çift tık) veya `propset` gerekir. Derleyici çekirdeği okur. | etap9.md §x1 (eski exe neden VM mesajı vermiyordu) |
| 2 | **Derleme sırasında ptrace/ajan KAPALI** — ajan müdahalesi derlemeyi çökertiyordu; ajansız koşu kesintisiz. Aşamalar piksel/pencere/HelperDebug yollarıyla izlenir. | fazKAL.log "AJAN KAPATILDI" |
| 3 | **Koordinat modeli:** içerik alanında ekran=geo; araç çubuğunda ekran=geo+26 (başlık ofseti). Compile tık noktası (333,67). | etap7.md |
| 4 | **Modal QFileDialog + X girdi = Wine 10 çökmesi** → exe'yi argv ile yükle. | etap2.md |
| 5 | **vcall riskli olabilir** (SIGSEGV fırtınası bir kez gözlendi) — hata olursa her şeyi temiz ortamda yeniden koş; güvenli yollar: XTEST tıklama, propget/peek okuma, poke bayt yazma (kod çalıştırmaz). | OKUBENI dürüst notlar |
| 6 | **Ajansız derlemede aşama/% izleme** = çubuk piksel analizi (dolu RGB 179,201,230 / boş RGB 217,224,230, y=456-510) + xwinlist envanteri + HelperDebug dosya saatleri. | etap8.md, fazKAL.log |
| 7 | **Süreç taze başlatılır** her zincirde (pkill VMProtect/wineserver + eski çıktı sil) — deterministik adresler ve temiz proje durumu. | fazKAL.py başlangıç bloğu |
| 8 | **SS'ler yalnız KANIT** — hiçbir analiz kararı SS/OCR'den alınmaz; her şey bellek/PE/dosya-olay düzeyinde doğrulanır. | tüm etaplar |

---

## BÖLÜM 4 — NASIL KONTROL EDİLİR (etap etap doğrulama listesi)

Bir koşunun "başarılı" sayılması için bu tablonun tamamı tutmalı:

| Etap | Kontrol (SS'siz, bellek/dosya düzeyinde) |
|---|---|
| 1 | `propget windowTitle` = "VMProtect Ultimate [registered]"; QuickStart düğme metinleri bellekten okunuyor |
| 2 | Başlık `KonsolHelloworld_x64.exe.vmp — ...`; widget sayısı ≈117 |
| 3 | `propget currentIndex` (merkez sayfa) = **4**; project radyosu `checked` |
| 4 | `objects class=BoolProperty` 18 kayıt; peek değerleri: 5×Yes + 13×No |
| 5 | 5 Yes hücresi peek=0 (çift-tık toggle sonrası) |
| 6 | VirtualizationTools peek=**1**; diğer 17 özellik 0 |
| 7 | Compile düğmesi bellekte `find text=Compile` → QToolButton; ekran koordinat (333,67) tıklandı |
| 8 | 3 aşama piksel/envanter kaydında görüldü (Compiling→Saving→Saving Startup Code); Confirmation görüldü ve yanıtlandı |
| 9 | `work/KonsolHelloworld_x64.vmp.exe` VAR (≈12,9-13,5 MB); PE: orijinal bölümler ham + .vmp0/1/2; HelperDebug kaydı 0→13,5 MB büyüme; çalıştırınca VM-tespit diyaloğu |
| LOG | Koşunun kendi log'u: ajan JSONL (kanit/etapZ789_agent.jsonl formatı) + sürücü logu (fazKAL.log formatı) |

**Otomatik koşum:** `scripts/fazKAL.py` bu zinciri (taze süreç → kalibrasyon
→ toggle'lar → compile → aşama izleme → Confirmation → çıktı kontrolü) tek
dosyadan koşar ve her kontrolü loglar. `scripts/etap789_v3.py` etap 7/8/9'u
mevcut sürece karşı koşar. İkisi de `/home/z/...` yollarını içerir — kendi
ortamınıza uyarlayın (`VMPD`, `WORK`, `AGENT` sabitleri).

---

## BÖLÜM 5 — KLASÖR ENVANTERİ

| Yol | İçerik |
|---|---|
| `etaplar/etap1..9.md` | 9 etap raporu: her etapta ne bulundu, hangi komutla, hangi kanıtla |
| `scripts/agentlib.py` | uqt_agent JSON-lines oturum sürücüsü (Python) |
| `scripts/fazKAL.py` | TAM ZİNCİR: kalibrasyon + 5/6 toggle + compile + aşama izleme + çıktı |
| `scripts/etap789_v3.py` | Etap 7/8/9 sürücüsü (watch + SS taraması + Confirmation) |
| `scripts/etap_final.py` | Etap 3-9 birleşik final sürücüsü |
| `scripts/vmp_env2.sh` | Rootless wine ortamı (WINEPREFIX, wineshim, DISPLAY=:95) |
| `scripts/vmp_baslat.sh` | VMProtect'i argv ile başlat + PID + pencere listesi |
| `scripts/xclick.c` | XTEST koordinat tıklaması (ajandan bağımsız) |
| `scripts/xwinlist.c` | X11 pencere envanteri (MAP+name satırları) |
| `scripts/xstate.c / xwmove.c / winat.c` | imleç altı pencere / pencere taşıma / pencere-altı sorgu |
| `kanit/fazKAL.log` | Temiz zincir koşu logu (satır kalibrasyonu → SON DURUM → aşamalar → çıktı boyutu) |
| `kanit/etapZ789_agent.jsonl` | Etap 7/8/9 ajan JSON-lines oturumu (komut-yanıt kaydı) |
| `kanit/etap_formal_A/B/C.log` | Üç formal koşu (options / compile düğme adayı / ajansız derleme+VM-tespit) |
| `kanit/bit_deneyi_VIRT.log` | VirtualizationTools bit'inin derleme boyutuna etkisi deneyi |
| `kanit/kanit_helperdebug_yaratma.log` | **exe oluşturma olay kaydı**: 0 → +12.800 → +7.958.333 → … → 13.536.768 bayt, 110 olay |
| `ss/*.png` | 13 kanıt SS (etap1-6 + 6 derleme aşaması + Confirmation; etap7 için SS yok — düğme bellekten geo ile çözüldü) — ANALİZDE KULLANILMADI |

**Kaynak repo (ajanın kendisi):** `https://github.com/0xByteDeveloper/UniversalMVPUIAlgorithm_QT`
(V3.5 — propget/propset/vcall/geo/poke/peek + kanit_v35/ klasöründe bu zincirin repo tarafı kanıtları).

**Kardeş araç:** HelperDebug (dış EXE, x1/x2/x3 izleme köprüsü) — ajan
oturumundan `{"cmd":"helperdebug",...}` komutuyla da çalıştırılabilir.
