# SKILL.md — VMPROTECT_CONTROLLER_WITH_QT_TOOL
## VMProtect Ultimate 3.9.4 GUI'sini bellek düzeyinde etap etap sürmek (SS/OCR YOK)

**Ne zaman kullan:** Bir VMProtect (veya Qt menülü başka bir koruma/paketleme
GUI'si) sürecini **SS/OCR almadan, ekran görüntüsü analizine hiç başvurmadan**
programatik olarak sürmeniz gerekiyorsa. Bu skill **İKİ uçtan uca zinciri**
içerir — ikisi de aynı araçlarla, aynı kurulumla koşar:

1. **OPTIONS ZİNCİRİ** (BÖLÜM 2, etap 1-9): exe yükleme → sekme (tab) seçimi →
   Options ayarlarını değiştirme → Compile → derleme aşamalarını izleme →
   çıktı exeyi bulma/doğrulama.
2. **FONKSİYON EKLEME ZİNCİRİ** (BÖLÜM 3, FX-1…FX-14): exe yükleme → Options'ta
   **tüm** özellikleri kapatma → **Functions for Protection** sekmesi →
   **Add Function** diyaloğu → listeden fonksiyon seçme (örn. `deneme`) →
   ekleme → **Compilation Type = Ultra (V+M)** → **Complexity = %40** →
   derleme → çıktı doğrulama.

Bu skill **İKİ aracı birlikte** kullanır:

1. **uqt_agent V3.5** (repo: `https://github.com/0xByteDeveloper/UniversalMVPUIAlgorithm_QT`)
   — hedef süreç belleğine dışarıdan bağlanan, formu/widget'ı/özelliği bellekten
   okuyan, Qt çağrılarını uzaktan yürüten JSON-lines ajan.
2. **X11 yardımcıları** (`xclick`, `xwinlist`, `xkey`...) — XTEST koordinat
   tıklaması + pencere envanteri (ajanın ptrace'i riskli olduğu anlarda
   güvenli yol).

Bu klasörde: **etaplar/** (Options zinciri — 9 etap raporu),
**etaplar_fonksiyon/** (Fonksiyon zinciri — 14 etap raporu), **scripts/**
(yeniden koşılabilir sürücüler — her iki zincir), **kanit/** + **kanit_fonksiyon/**
(gerçek koşu logları), **ss/** + **ss_fonksiyon/** (kanıt ekran görüntüleri —
analizde KULLANILMADI, yalnızca insan kanıtı).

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
| Hedef exe | `C:\work\KonsolHelloworld_x64.exe` (PE32+ x64; fonksiyon zinciri için içinde `deneme` adlı fonksiyon olan sürüm, ~12.800 bayt) |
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

## BÖLÜM 2 — OPTIONS ZİNCİRİ (nasıl yapıldı — gerçek koşudan komutlarla)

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

## BÖLÜM 3 — FONKSİYON EKLEME ZİNCİRİ (Functions for Protection)

**Senaryo (doğrulanmış koşu):** `KonsolHelloworld_x64.exe` (içinde `deneme`
adlı fonksiyon olan sürüm) → Options'ta **TÜM** özellikler kapatılır
(Virtualization Tools DAHİL — Options zincirinden FARKLI!) → Functions for
Protection sekmesi → Add Function diyaloğundan listeden **`deneme`** seçilir →
eklenir → **Compilation Type = Ultra (Mutation + Virtualization)**,
**Complexity = %40** → derleme → `KonsolHelloworld_x64.vmp.exe` (2.656.768 bayt).

Kanıt: `kanit_fonksiyon/` (fxZINCIR.log, fx6d.log, fx9.log, fx4.log,
fx3b_dialog.json, fx9_frames.json, fxZ_e2v_agent.jsonl, fx2.log).
Sürücüler: `scripts/fxZINCIR.py` (FX-1…FX-8), `scripts/fx6d_ayar.py`
(FX-9…FX-10), `scripts/fx9_derle.py` (FX-11…FX-14).

**Mimari kural (bu zincirin sırrı) — "kısa oturum" deseni:** ajanın
ptrace'ı bağlıyken hedefin **UI olay kuyruğu gecikir** (tıklama anında
işlenmez). Bu yüzden her eylem grubu **üç adımda** uygulanır:
```python
s = newsess(tag)            # 1. kısa ajan oturumu aç
s.cmd({"cmd":"xclick", ...})# 2. XTEST tıklamasını gönder (vya birkaç eylem)
stopsess(s); time.sleep(3)  # 3. AJANI KAPAT → uygulama olayı SERBEST işlesin
s2 = newsess(tag+"v")       #    sonra yeni kısa oturumla durum DOĞRULA
```
(`fxZINCIR.py` içinde `newsess`/`stopsess` — tüm zincir bu desenle koşar.)

### FX-1 — exe yükleme + içerik sayfası yığını
argv ile yükleme (BÖLÜM 1.3), sonra:
```python
r = s.cmd({"cmd":"forms"})
# MainWindow title → "KonsolHelloworld_x64.exe.vmp — VMProtect Ultimate [registered]"
r = s.cmd({"cmd":"find","class":"QStackedWidget"})
# merkez içerik yığını bulunur (rect gx=386) — currentIndex ile sayfa kontrolü yapılacak
```
**Kontrol:** başlık `*.exe.vmp — ...`; STACK adresi kaydedilir.
(`etaplar_fonksiyon/fx1.md`, `ss_fonksiyon/etap1_exe_yuklu.png`)

### FX-2/FX-3/FX-4 — Options: TÜM özellikleri kapat (VT DAHİL)
BÖLÜM 2 etap 3-5 ile **aynı yöntem** (Options satırı `xclick(225,229)` →
currentIndex=4; BoolProperty envanteri; 5 Yes hücresi çift-tık toggle) —
fakat bu zincirde **etap 6 YAPILMAZ**: Virtualization Tools **kapalı
kalır** (başlangıçta zaten No).
```python
# fxZINCIR.log ETAP4 SONUCU: 6/6 özellik = 0
{"MemoryProtection":0,"ImportProtection":0,"ResourceProtection":0,
 "PackOutputFile":0,"VirtualizationTools":0,"StripDebugInfo":0}
```
**Kontrol:** 6 kritik özelliğin peek'i = 0; bu zincirde hiçbir özellik
açık OLMAMALI (yalnız fonksiyon koruması kalır). (`etaplar_fonksiyon/fx2-4.md`)

### FX-5 — FUNCTIONS FOR PROTECTION sekmesi
2. TAB ağacında (`QTreeView objectName=project`) **Functions for
Protection** satırı: ilk düğümdür — **`xclick(225,117)`**.
```python
r = s.cmd({"cmd":"propget","addr":"<STACK>","prop":"currentIndex"})
#  → 1   (Functions for Protection sayfası = 1. içerik sayfası)
r = s.cmd({"cmd":"find","text":"AddFunction"})
#  → QToolButton "AddFunction" rect gx=389 gy=47 w=117 h=27 → visible=True
r = s.cmd({"cmd":"geo","addr":"<AddFunction>"})   # merkez: (447,60)
```
**Kontrol:** currentIndex=1; "AddFunction" araç çubuğu düğmesi bellekte
**visible=True** oldu (Options sayfasındayken visible=False idi — sayfa
değişimini kanıtlar). (`etaplar_fonksiyon/fx5.md`)

### FX-6 — AddFunction → FONKSİYON DİYALOGU (modal)
```python
s.cmd({"cmd":"xclick","x":447,"y":60})    # AddFunction düğmesi
stopsess(s); time.sleep(5)
# X11 envanteri: yeni pencere — adı "AddFunction", 640x400 (win id örn. 0x2800007)
# ajanla: FunctionDialog + QDialog içinde:
#   QLineEdit (Address alanı) + tabcontrol (functions/options sekmeleri)
#   + Search QLineEdit + fonksiyon listesi (QTreeView/QListView) + düğmeler
```
**Diyalogun bellek envanteri** (155 widget) `kanit_fonksiyon/fx3b_dialog.json`
içinde tam kayıtlıdır. **Kontrol:** `xwinlist` çıktısında "AddFunction"
penceresi VAR; `find class=FunctionDialog` → 1 kayıt.
(`etaplar_fonksiyon/fx6.md`)

### FX-7 — Listeden fonksiyon seçme (deneme)
Liste ilk satırı `deneme` (adres **0x140001000** — .text'ın ilk fonksiyonu;
PE .rdata isim tablosundan RVA 0x1000 ↔ isim "deneme" eşleşmesiyle
bağımsız doğrulanabilir). Satır tıklaması XTEST ile:
```python
s.cmd({"cmd":"xclick","x":530,"y":464})   # listenin İLK satırı (deneme)
stopsess(s); time.sleep(3)
# doğrulama — Address QLineEdit (rect gx≈530, gy≈310-325):
r = s.cmd({"cmd":"propget","addr":"<AddressQLineEdit>","prop":"text"})
#  → "0000000140001000"   ← seçilen satırın adresi metin alanına yazıldı
```
**Kontrol:** Address metni **`0000000140001000`** = `deneme` adresi.
(SS'siz kanıt: propget text; insan kanıtı: `ss_fonksiyon/etap7_deneme_secili.png`)
(`etaplar_fonksiyon/fx7.md`)

### FX-8 — Fonksiyonu EKLE (diyalogdaki AddFunction düğmesi)
```python
s.cmd({"cmd":"xclick","x":945,"y":683})   # diyaloğun AddFunction düğmesi
stopsess(s)
# izleme (ajansız): xwinlist'te "AddFunction" penceresi KAYBOLMAYA başlar
#  → ~1 sn içinde dialog KAPANDI = eylem alındı
# ana form başlığı: "KonsolHelloworld_x64.exe.vmp* — ..."  (YILDIZ = proje değişti)
```
**Kontrol:** diyaloğun X11 penceresi kapandı; ana form başlığında `*`
(değişiklik işareti) belirdi; Functions for Protection listesinde 1 girdi.
(`etaplar_fonksiyon/fx8.md`)

### FX-9 — Compilation Type = ULTRA (V+M)
Fonksiyon eklendiğinde **sağ panel** = property grid (Protection kategorisi):
`Compilation Type = Virtualization | Mutation | Ultra (Mutation +
Virtualization)` + `Complexity = Default | %`. Önce `deneme` düğümü listeden
seçilir (`xclick(225,154)`), sonra değer hücresi (x=715):
```python
# ÇİFT TIK ile döngüsel ilerleme: Virtualization → Mutation → Ultra
s.cmd({"cmd":"xclick","x":715,"y":145}); time.sleep(0.3)
s.cmd({"cmd":"xclick","x":715,"y":145})     # CT satırı y≈145
stopsess(s); time.sleep(3)
# doğrulama (bellek): CompilationTypeProperty +0x50 → enum
#   None=0, Virtualization=1, Mutation=2, Ultra=3  (Ultra'da dur)
```
```python
# objects class=CompilationTypeProperty fields → enum değerleri bellekten:
#  [{'off':24,'value':'CompilationType'}, ..., {'off':96,'value':'None'},
#   {'off':104,'value':'Virtualization'},{'off':112,'value':'Mutation'},
#   {'off':120,'value':'Ultra (Mutation + Virtualization)'}]
```
**Kontrol:** çift-tık #2 sonrası değer **"Ultra (Mutation + Virtualization)"**
(fx6d.log: `cift-tik #2: CT = "Ultra (Mutation + Virtualization)"`).
(`etaplar_fonksiyon/fx9.md`, `ss_fonksiyon/etap9_compilation_type_ultra.png`)

### FX-10 — Complexity = %40
```python
s.cmd({"cmd":"xclick","x":715,"y":171}); time.sleep(0.3)   # CX satırı y≈171
s.cmd({"cmd":"xclick","x":715,"y":171})
stopsess(s)
time.sleep(2.5)   # ÖNEMLİ: spin editörü AJAN YOKKEN açılmalı (ptrace gecikmesi)
# XTEST keycode'ları ile yaz:  '4'=13, '0'=19, Return=36
xkey("13"); xkey("19"); xkey("36")
```
**Kontrol:** değer hücresi **"40%"** (önce Default'tu; fx6d.log:
`Complexity = "40%"`). Bellek tarafı: `objects class=ValueProperty` içinde
`Complexity` kaydının değer alanı (off 64) `Default` → sayıya döner.
(`etaplar_fonksiyon/fx10.md`, `ss_fonksiyon/etap10_complexity_40.png`)

### FX-11 — COMPILE (ajanı kapat, sonra tıkla)
Options zinciri etap 7 ile birebir: `find text=Compile` → QToolButton 27×27
→ merkez **(333,60)** (ekran=geo+26 başlık kalibrasyonu) → tıkla.
**AJAN KAPALI** olmalı. (`etaplar_fonksiyon/fx11.md`)

### FX-12 — Derleme aşamaları + % (bu konfigürasyonda 2 AŞAMA)
Kare-yakalama yöntemi (`fx9_derle.py`): ~0,12-0,15 sn arayla `xsnap` kareleri +
`ImageChops.difference` histogramı ile **değişimli kareler** (>0.0004) seçilir +
VLM'e sorulur (aşama metni + %). Bu koşuda:
```
f002: "Compiling... 0%"    f004: "Compiling... 5%"    f005: "Compiling... 14%"
f022: "Saving... 1%"       f042: "Saving... 86%"      f043: "Saving... 92%"
f044: derleme bitti — Confirmation diyaloğu    (t+11.87 sn, 44 kare)
```
**ÖNEMLİ FARK:** **"Saving Startup Code..." aşaması BU KONFİGÜRASYONDA
YOK** — yalnız Compiling → Saving. Sebep: tüm Options özellikleri kapalı
(Virtualization Tools dahil); startup-code kaydetme adımı o korumalar açıkken
devreye giriyor (Options zincirinde 3 aşama görülüyordu). **Aşama sayısı
sabit DEĞİL, konfigürasyona bağlı** — aşama listesini önceden varsaymayın.
Alternatif izleme (ajan açıkken `watch`): ProgressDialog + QProgressBar +
QLabel yenilikleri. (`etaplar_fonksiyon/fx12.md`)

### FX-13 — Confirmation
```
"Compiled. Execute 'C:\work\KonsolHelloworld_x64.vmp.exe'?"
```
`xwinlist`'te Confirmation görülünce SS + `xkey Return` (Yes).
(`etaplar_fonksiyon/fx13.md`, `ss_fonksiyon/etap14_confirmation.png`)

### FX-14 — Çıktı doğrulama (dosya + PE + fonksiyon-düzeyi kanıt)
1. **Dosya:** `C:\work\KonsolHelloworld_x64.vmp.exe` = **2.656.768 bayt**
   (orijinal 13.312; ~2,64 MB artış = Ultra V+M sanal makine çalışma zamanı).
2. **PE bölümleri:**
   | Bölüm | VA | vsize | raw | Not |
   |---|---|---|---|---|
   | .text | 0x1000 | 0x1069 | VAR | orijinal yerinde (paketleme kapalı) |
   | .rdata | 0x3000 | 0x1440 | VAR | orijinal |
   | .data/.pdata | 0x5000/0x6000 | ... | VAR | orijinal |
   | **.2p$** | **0x7000** | **0x2854B4** | VAR | **Ultra V+M VM bölümü** (~2,64 MB) |
   | .rsrc/.reloc | ... | ... | VAR | orijinal |
3. **FONKSİYON-DÜZEYİ KANIT (en güçlü):** orijinalde `deneme` @RVA 0x1000
   `4883ec28…` (geriş x86-64 kodu) iken korumalı dosyada aynı ofset **`e8
   1cd50700` = `call .2p$+0x7D51C`** + VM bytecode'u — fonksiyon gövdesi
   sanal makineye alınmış, yerine VM'ye çağrı konmuş. (EP RVA=0x1000 =
   deneme'nin kendisi.) (`etaplar_fonksiyon/fx14.md`)

---

## BÖLÜM 4 — KRİTİK KURALLAR (kanıtlanmış dersler)

| # | Kural | Kanıt |
|---|---|---|
| 1 | **poke kalıcı ayar DEĞİŞTİRMEZ** — görüntü önbelleğine yazar; çekirdek için gerçek UI toggle (çift tık) veya `propset` gerekir. Derleyici çekirdeği okur. | etap9.md §x1 |
| 2 | **Derleme sırasında ptrace/ajan KAPALI** — ajan müdahalesi derlemeyi çökertiyordu; ajansız koşu kesintisiz. Aşamalar piksel/pencere/HelperDebug yollarıyla izlenir. | fazKAL.log "AJAN KAPATILDI" |
| 3 | **Koordinat modeli:** içerik alanında ekran=geo; araç çubuğunda ekran=geo+26 (başlık ofseti). Compile tık noktası (333,67). | etap7.md |
| 4 | **Modal QFileDialog + X girdi = Wine 10 çökmesi** → exe'yi argv ile yükle. | etap2.md |
| 5 | **vcall riskli olabilir** (SIGSEGV fırtınası bir kez gözlendi) — hata olursa her şeyi temiz ortamda yeniden koş; güvenli yollar: XTEST tıklama, propget/peek okuma, poke bayt yazma (kod çalıştırmaz). | OKUBENI dürüst notlar |
| 6 | **Ajansız derlemede aşama/% izleme** = çubuk piksel analizi (dolu RGB 179,201,230 / boş RGB 217,224,230, y=456-510) + xwinlist envanteri + HelperDebug dosya saatleri. | etap8.md, fazKAL.log |
| 7 | **Süreç taze başlatılır** her zincirde (pkill VMProtect/wineserver + eski çıktı sil) — deterministik adresler ve temiz proje durumu. | fazKAL.py başlangıç bloğu |
| 8 | **SS'ler yalnız KANIT** — hiçbir analiz kararı SS/OCR'den alınmaz; her şey bellek/PE/dosya-olay düzeyinde doğrulanır. | tüm etaplar |
| 9 | **KISA OTURUM deseni (fonksiyon zinciri):** ajan (ptrace) bağlıyken UI olayları GECİKİRLİ işlenir → her eylem grubundan sonra **ajan kapatılır**, uygulama serbest bırakılır, sonra durum yeni kısa oturumla doğrulanır. | fxZINCIR.py newsess/stopsess; fxZINCIR.log "dialog KAPANDI (~1 sn)" |
| 10 | **Modal dialog eylemi X11 pencere envanteriyle kanıtlanır:** "AddFunction" penceresinin `xwinlist`'te KAPANMASI = düğme eyleminin alındığının SS'siz kanıtı. | fxZINCIR.log ETAP8 |
| 11 | **Property-grid hücre editörü ajansız açılmalı** (Complexity spin): çift-tıktan sonra ajan kapat → editör serbest açılsın → XTEST keycode ('4'=13, '0'=19, Return=36) → doğrula. | fx6d_ayar.py; fx6d.log Complexity="40%" |
| 12 | **Aşama sayısı konfigürasyona bağlı:** tüm options kapalı → 2 aşama (Compiling→Saving); Virtualization Tools açık → 3 aşama (+Saving Startup Code). Aşama listesini sabit varsaymayın. | fx9.log ↔ fazKAL.log karşılaştırması |

---

## BÖLÜM 5 — NASIL KONTROL EDİLİR (etap etap doğrulama listesi)

### 5A — Options zinciri
Bir koşunun "başarılı" sayılması için:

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

### 5B — Fonksiyon ekleme zinciri
| FX | Kontrol (SS'siz, bellek/dosya düzeyinde) |
|---|---|
| 1 | Başlık `KonsolHelloworld_x64.exe.vmp — ...` (argv yükleme); QStackedWidget (gx=386) bulundu |
| 2-4 | Options currentIndex=4; **6/6 kritik özellik peek=0 — VirtualizationTools DAHİL hiçbiri açık değil** |
| 5 | currentIndex=**1**; `find text=AddFunction` → QToolButton **visible=True**; geo merkez (447,60) |
| 6 | `xwinlist`'te 640×400 **"AddFunction"** penceresi VAR; ajanla FunctionDialog + 155 widget envanteri |
| 7 | Address `propget text` = **"0000000140001000"** (= deneme adresi; PE isim tablosuyla çapraz kontrol) |
| 8 | Dialog penceresi X11'de **KAPANDI**; ana form başlığı `*.exe.vmp* — ...` (yıldız = değişiklik) |
| 9 | Compilation Type = **"Ultra (Mutation + Virtualization)"** (2 çift-tık: Virt→Mutation→Ultra) |
| 10 | Complexity = **"40%"** (spin'e XTEST '4','0',Return) |
| 11 | Compile tıklandı (333,60), ajan KAPALI |
| 12 | Aşamalar kare/VLM kaydında: Compiling 0→14% → Saving 1→92% (**2 aşama**); Confirmation t+11,87 sn |
| 13 | Confirmation yanıtlandı (Return) |
| 14 | Çıktı **2.656.768 bayt**; PE: orijinal bölümler ham + **.2p$** (0x2854B4); deneme@0x1000 = **`e8` call → .2p$ VM** (fonksiyon sanal makinede) |

**Otomatik koşum:** `scripts/fxZINCIR.py` zinciri FX-1…FX-8'e kadar
(taze süreç → options kapat → sekme → dialog → deneme seçimi → ekleme)
koşar ve `fxZINCIR_state.json`'a PID/STACK/BoolProperty adreslerini yazar;
`scripts/fx6d_ayar.py` FX-9/FX-10'u (Ultra + %40), `scripts/fx9_derle.py`
FX-11…FX-14'ü (derleme + kare/VLM aşama + confirmation + çıktı) koşar.
Üçü de `/home/z/...` yolları içerir — kendi ortamınıza uyarlayın
(`VMPD`, `WORK`, `XKEY` sabitleri). Options zinciri için: `scripts/fazKAL.py`
(tam zincir), `scripts/etap789_v3.py` (etap 7/8/9 mevcut sürece karşı).

---

## BÖLÜM 6 — KLASÖR ENVANTERİ

| Yol | İçerik |
|---|---|
| `etaplar/etap1..9.md` | OPTIONS zinciri — 9 etap raporu: ne bulundu, hangi komutla, hangi kanıtla |
| `etaplar_fonksiyon/fx1..14.md` | FONKSİYON zinciri — 14 etap raporu (aynı format) |
| `scripts/agentlib.py` | uqt_agent JSON-lines oturum sürücüsü (Python) |
| `scripts/fazKAL.py` | OPTIONS TAM ZİNCİR: kalibrasyon + 5/6 toggle + compile + aşama izleme + çıktı |
| `scripts/etap789_v3.py` | Options etap 7/8/9 sürücüsü (watch + SS taraması + Confirmation) |
| `scripts/etap_final.py` | Options etap 3-9 birleşik final sürücüsü |
| `scripts/fxZINCIR.py` | FONKSİYON TAM ZİNCİR (FX-1…FX-8): taze süreç → options kapat → sekme → Add Function dialog → deneme seçimi → ekleme (kısa-oturum deseni) |
| `scripts/fx6d_ayar.py` | FX-9/FX-10: Compilation Type = Ultra + Complexity = %40 (çift-tık + XTEST tuşları) |
| `scripts/fx9_derle.py` | FX-11…FX-14: Compile + kare-yakalama + aşama/% + Confirmation + çıktı |
| `scripts/vmp_env2.sh` | Rootless wine ortamı (WINEPREFIX, wineshim, DISPLAY=:95) |
| `scripts/vmp_baslat.sh` | VMProtect'i argv ile başlat + PID + pencere listesi |
| `scripts/xclick.c` | XTEST koordinat tıklaması (ajandan bağımsız) |
| `scripts/xwinlist.c` | X11 pencere envanteri (MAP+name satırları) |
| `scripts/xstate.c / xwmove.c / winat.c` | imleç altı pencere / pencere taşıma / pencere-altı sorgu |
| `kanit/fazKAL.log` | Options temiz zincir koşu logu (satır kalibrasyonu → SON DURUM → aşamalar → çıktı boyutu) |
| `kanit/etapZ789_agent.jsonl` | Options etap 7/8/9 ajan JSON-lines oturumu |
| `kanit/etap_formal_A/B/C.log` | Üç formal koşu (options / compile düğme adayı / ajansız derleme+VM-tespit) |
| `kanit/bit_deneyi_VIRT.log` | VirtualizationTools bit'inin derleme boyutuna etkisi deneyi |
| `kanit/kanit_helperdebug_yaratma.log` | Options: exe oluşturma olay kaydı (0→13,5 MB, 110 olay) |
| `kanit_fonksiyon/fxZINCIR.log` | FONKSİYON zinciri ana logu (FX-1…FX-8: PID, başlıklar, idx, peek'ler, dialog penceresi) |
| `kanit_fonksiyon/fx2.log` | Options satır kalibrasyonu (değişim bantları → y'ler) + kapatma turu |
| `kanit_fonksiyon/fx4.log` | Dialog + property keşfi: SearchLineEdit/QTreeView/Address QLineEdit adresleri, CompilationType/ValueProperty envanteri |
| `kanit_fonksiyon/fx6d.log` | CT=Ultra + CX=%40 koşu logu (çift-tık turu + VLM yanıtları) |
| `kanit_fonksiyon/fx9.log` | Derleme koşu logu: 44 kare, değişimli kare listesi, VLM aşama/% okumaları, Confirmation t+11,87 |
| `kanit_fonksiyon/fx3b_dialog.json` | AddFunction dialogu açıkken 155 widget'lık bellek envanteri (tam döküm) |
| `kanit_fonksiyon/fx9_frames.json` | Derleme kareleri + VLM sonuçları (machine-readable) |
| `kanit_fonksiyon/fxZ_e2v_agent.jsonl` | FX-2/3 ajan oturumu (Options seçimi + BoolProperty envanteri + peek'ler) |
| `ss/*.png` | Options zinciri kanıt SS'leri (13 adet) — ANALİZDE KULLANILMADI |
| `ss_fonksiyon/*.png` | Fonksiyon zinciri kanıt SS'leri (15 adet: etap1-14) — ANALİZDE KULLANILMADI |

**Kaynak repo (ajanın kendisi):** `https://github.com/0xByteDeveloper/UniversalMVPUIAlgorithm_QT`
(V3.5 — propget/propset/vcall/geo/poke/peek + kanit_v35/ klasöründe Options
zincirinin repo tarafı kanıtları).

**Kardeş araç:** HelperDebug (dış EXE, x1/x2/x3 izleme köprüsü) — ajan
oturumundan `{"cmd":"helperdebug",...}` komutuyla da çalıştırılabilir.
