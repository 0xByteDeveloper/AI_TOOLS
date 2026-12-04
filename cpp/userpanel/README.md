# YouTube Panel v1.2.0 — C++ Çekirdek + HTML Yönetim Paneli

**Tek ikilik.** C++ HTTP sunucusu + içine gömülü HTML kontrol paneli.
Çalıştır, tarayıcıda aç — YouTube ile ilgili **her şey tek panelde**:
arama (tüm filtreler + manuel filtreler + **otomatik pencere genişletme**),
video künyesi (**beğeni sayısı dahil**), transkript, yorumlar (mod/hız/limit/
**duraklat**/**durdur**/**kaldığı yerden devam** + **💬 tıklayınca tek tıkla
yanıt çekme**), kanal videoları, indirme, proxy/fingerprint kombinasyonları,
IP kontrolü, **⚡ benchmark (7 hız modu + otomatik parmak izi/VPN)** ve
**otomatik kayıt/yükleme** (panel kapansa bile işler ve girdiğin her şey
geri gelir). **Devam işlerinde tek birleşik liste** + **sağ tık menüsü**.

```
┌──────────────────────────────────────────────────────────────┐
│  C++ SUNUCU (ham soket, 127.0.0.1)                           │
│  ├─ GET /                → gömülü HTML panel (assets.h)      │
│  ├─ POST /api/job/start  → arama | yorum | kanal | indirme   │
│  ├─ GET  /api/job/status → canlı akış (satır satır)          │
│  ├─ POST /api/job/control→ duraklat | sürdür | durdur | sil  │
│  ├─ POST /api/video/data | transcript | likes                │
│  ├─ POST /api/comment/replies → 💬 tıklayınca yanıt çekme    │
│  ├─ POST /api/job/start type=benchmark → ⚡ 7 hız modu koşusu │
│  ├─ GET  /api/bench/list | /api/bench/file → benchmark geçmişi │
│  ├─ POST /api/net/*      → ipcheck | identity | stealth-get │
│  └─ GET  /api/job/file   → JSONL / CSV / JSON / TXT / dosya  │
└──────────────────────────────────────────────────────────────┘
```

## Çalıştırma

```bash
# Linux (önce derle)
bash build_linux.sh
./youtube_panel                # → http://127.0.0.1:8765/

# Port doluysa OTOMATİK boş olana geçer (8765..8864).
# Doluluk ÇİFT kontrolle anlaşılır: porta bağlanma sondası + Windows'ta
# SO_EXCLUSIVEADDRUSE — başka bir uygulamanın portunu asla gasp etmez.
# İstersen: --port N   (belirli port)  |  --open  (tarayıcıyı aç)
```

### Windows — HAZIR EXE (kod derlemek YOK)
**`youtube_panel.exe`** hazır gelir: **tek dosya, hiçbir DLL gerektirmez**
(OpenSSL 3.5.10 + libcurl 8.16.0 + zlib + 148 kök sertifikası içine gömülü).

```
1. youtube_panel.exe'i indir
2. ÇİFT TIKLA  → tarayıcı otomatik açılır → panel hazır
   (Windows Defender "bilinmeyen uygulama" derse: Diğer bilgi → Yine de çalıştır)
3. Durdurmak için: siyah konsol penceresini kapat
```

Siyah pencerede sunucu çalışır; **kapatma paneli öldürür**. Port doluysa
otomatik boşa geçer. `--port N` belirli port, `--no-open` tarayıcıyı
otomatik açma. Antivirüs uyarısı normaldir (imzasız derleme).

EXE'yi kendin derlemek istersen:
- **Windows'ta**: `build_windows_mingw.bat` (MinGW-w64 + statik openssl/curl/zlib)
- **Linux'tan çapraz**: `build_windows_cross.sh` (dağıtılan EXE'nin birebir
  üretimi; betiğin başındaki notta kütüphane kurulumu da var)

Panel yalnızca **127.0.0.1**'e bağlanır (dışarıya açık değil).

## Neler var?

### 🔍 Arama — tüm metrikler + akıllı filtre + otomatik genişletme
- **Taban filtreler (form comboboxları → GERÇEK native filtre)**:
  sıralama (gelişişi/en çok izlenen/en yeni/puan), yükleme tarihi
  (bugün/hafta/ay/yıl/son saat/**manuel gün**), video süresi
  (3dk altı/3-20dk/20dk üstü/**manuel min-max dk**), tip (videolar/shorts/
  kanallar/oynatma listeleri/filmler), özellikler (HD, altyazı, CC, 3B,
  canlı, 4K, 360°, HDR, VR180…)
- **Otomatik pencere genişletme (varsayılan)**: hedef sayıya ULAŞANA kadar
  seviye atlar (temel → single → pairs → triples); taban filtreyle çelişen
  pencereleri atlar; kaynak tükenirse not düşer — **manuel durdur-devam
  gerektirmez**
- **Pencere genişletme (elle)**: `single` (27), `pairs` (110), `triples` (311)
  pencere/sorgu — aynı sorguyu HER filtre kombinasyonuyla tarar
- **Kendi manuel filtren**: min/maks izlenme, min/maks süre, sadece shorts /
  shorts'ları ele, başlıkta/yazarda geçen kelime, tür seçimi
- **Sonuç görünümünde akıllı filtreler (combobox)**: yükleme tarihi (preset +
  manuel gün), video süresi (preset + manuel min-max), tip, **en çok izlenen**
  sıralaması, tarih sıralaması — çekilmiş sonuçlar üzerinde ANINDA
- Sonuçlar: **YouTube benzeri kart görünümü** (kapak, süre, başlık, açıklama,
  izlenme) · liste görünümü · ham JSON · hızlı metin filtresi ·
  JSONL/CSV/JSON indirme
- **Kart eylemleri**: karta tıkla → künye · **başlığa orta/ctrl tık →
  YouTube'da aç · başlığa sağ tık → tarayıcının “bağlantı adresini
  kopyala”sı · karta sağ tık → panel menüsü: bağlantıyı kopyala,
  YouTube'da aç, başlığı kopyala, künye, yorumlar, transkript, indir,
  kanal videoları · kanal ismine tıkla → kanal sekmesi dolu gelir**
- Hız: zincir sayısı, istek/sn tavanı, gecikme, yeniden deneme, 403 duvar uykusu

### 🎬 Video merkezi
Link ya da ID gir; kart arama sonuçlarından da tıklayabilirsin:
- **Künye**: başlık, kanal (+abone), tarih, izlenme, **beğeni** (2026-12
  YouTube şema değişikliği düzeltildi: çift iç içe toggleButtonViewModel),
  TOPLAM YORUM SAYISI, açıklama, kaynaklar (innertube/piped/oembed)
- **Transkript**: dilleri listele, dil seç, çevir (`--translate`), biçim
  (text/srt/vtt/json), zaman damgaları, backend (web/innertube/invidious/piped)
- **Yorumlar**: newest/top/both · hedef sayı · zincir sayısı · her üst yorumun
  yanıtları · yazar filtresi (UC-id veya isim) · hız tavanı
- **Beğenenler sondajı**: beğenenler listesi erişilebilir mi ölçer

### 💬 Yorum işleri — tam kontrol + TEK TIKLA YANIT
- **Duraklat** → sayı donar, **Sürdür** → kaldığı yerden sayar
- **Durdur** → çekilen kadarı panelde ve diskte (JSONL)
- **Kaldığı yerden devam** → yorum ID'leri + sayfa token'ları diskte tutulur;
  yeni iş ÖNCEKİ İŞİN TOKEN'INDAN sürer (baştan başlamaz)
- Canlı: her yeni yorum anında panelde; hız/istek/hata sayaçları
- **💬 N'ye tıkla → o yorumun yanıtları TEK TIKLA çekilir ve kartın altında
  açılır** (v1.2.0): yanıt continuation token'ı üst yorumun satırına gömülür
  (`_reply_token`) → iş BİTMİŞ olsa bile tıklandığı an `/api/comment/replies`
  ile çekilir; yanıt kartı üst yorumun altında açılır/kapanır. Örnek: video
  27 yorum diyor, 19 üst yorum çekildiyse eksik 8 = yanıtlar; 💬'lerle
  teker teker ya da "yanıtları çek" ayarıyla toplu çekilir.
- Yanıtlar artık ağaç görünümünde: **her yanıt kendi üst yorumunun altında**
  gruplanır (düz liste değil)

### 📺 Kanal videoları
`@handle`, URL, `UC…` id ya da düz ad. OFFSET zanaatı (VL playlist + PT
offset = rastgele erişim) + 4 paralel pencere (UU/UULF/UUSH/UULV) ~20.000
videoya kadar hızlı katman + sekmeler (videos/shorts/live, Latest+Oldest
çipi buluşması, %98 kapsama buluşmasında otomatik atlama).

### ⬇️ İndirme
innertube (6 istemci) → piped kaynak zinciri; kalite seçimi (240p..best),
yalnız-ses; canlı bayt ilerlemesi; durdurulabilir; dosya panelden indirilir.
(Bot engeli çıkarsa panel yönlendirir: proxy ya da CLI'ın yt-dlp yolu.)

### 🛡️ Bağlantı & kimlik (kombinasyon laboratuvarı)
- **Genel proxy** (http/https/socks5 + kullanıcı:şifre) — tüm işlere otomatik
  uygulanır; iş başına da geçersiz kılınabilir
- **IP kontrolü**: çıkış IP'si, ülke, şehir, ISP, AS, datacenter/proxy işareti
- **Kimlik üreteci** (Net_Stealth portu): tarayıcı × işletim sistemi × yerel
  ayar → gerçekçi UA + tam nav başlık seti; "bu UA'yı kullan" ile arama
  işlerine uygula
- **Stealth GET**: üretilen kimlikle herhangi bir URL'yi çek

### ⚡ Benchmark (v1.2.0) — "benim PC'de nasıl çalışıyor?"
Aynı iş yükü (arama sorgusu ya da video yorumları) **TÜM hız modlarında**
sırayla koşulur; her modun sonuç/sn'si canlı tabloda akar (en hızlı 🏆):
- **mod_1 temel** — tek zincir, gecikmesiz, parite UA
- **mod_2 gecikmeli** — 0,05 sn aralık (YouTube yumuşatma optimumu)
- **mod_3 çoklu** — 8 paralel zincir
- **mod_4 parmak izli** — her istekte FARKLI gerçekçi tarayıcı kimliği
- **mod_5 pace'li** — 10 istek/sn tavanı + 403 duvar uykusu
- **mod_6 VPN'li** — **warp-cli otomatik bağlanır** (yoksa not düşer / genel
  proxy'ye düşer): IP önce/sonra kaydedilir, ölçüm sonrası eski haline döner
- **mod_7 kombin** — parmak izi + çoklu zincir + pace hepsi birden
Her koşu `panel_jobs/benchmarks/bench_<zaman>.json` özetine kaydedilir;
"benchmark geçmişi" tablosu tüm koşuları hatırlar, özetler indirilebilir.
Duraklat/durdur her an; iş yükü ve mod seçimi serbest.

### 💾 Otomatik kayıt / yükleme (v1.2.0)
- **Panel kapansa bile işler KAYBOLMAZ**: her işin durumu+sayaçları
  `panel_jobs/<iş>.meta.json`'a yazılır (çalışırken 3 sn'de bir + bitişte);
  panel yeniden açılınca TÜM işler İşler sekmesinde geri gelir (durum,
  sayaçlar, "kaldığı yerden devam" yeteneğiyle). Satırlar yalnız işi
  görüntülerken diskten yüklenir (açılış hızlı kalır). Eski işler
  (meta'sız) ilk satırdan türleri "koklanarak" geri gelir.
- **Girdiğin her şey hatırlanır**: sorgular, tüm ayar alanları, açık
  sekmeler ve panel genişletmeleri tarayıcıda otomatik kaydedilir ve
  panel açılınca otomatik geri yüklenir.
- 🗑 **sil artık diskten de siler** (sonuç dosyaları dahil — önce sorar);
  yoksa silinen iş yeniden başlatmada geri gelirdi.

### 🗂️ İşler
Tüm işler tabloda: durum (çalışıyor/duraklatıldı/tamamlandı/durduruldu/hata),
sonuç, hız, süre, YouTube tahmini; duraklat/sürdür/durdur/sil/görüntüle;
JSONL/CSV/JSON/TXT indirme; olay günlüğü.
**Kaldığı yerden devam → zincir TEK LİSTEDE birleşir**: devam işi önceki
işin sonuçlarını bellekte VE kendi dosyasında taşır (export'ta + sunucu
yeniden başlatıp tekrar devam alsa bile zincir eksiksiz).

## Mimari (zai-orchestrator-v2 modeli)

```
cpp/userpanel/                     # AI_TOOLS deposunda panelin evi
├── src/
│   ├── main.cpp                 # HTTP sunucu + API yönlendirme + iş yöneticisi
│   ├── panel_core.hpp           # İş motoru: durum, duraklat/durdur, JSONL akışı
│   ├── yt_search.cpp            # arama işi (youtube_search_fast çekirdeği)
│   ├── yt_comments.cpp          # yorum işi (youtube_comments_fast çekirdeği)
│   ├── yt_channel.cpp           # kanal işi (youtube_channel_videos_fast çekirdeği)
│   ├── yt_download.cpp          # indirme işi (youtube_download çekirdeği)
│   ├── yt_wrap_transcript.cpp   # CLI sarmalayıcı: transkript (birebir)
│   ├── yt_wrap_data.cpp         # CLI sarmalayıcı: künye (birebir)
│   ├── yt_wrap_likes.cpp        # CLI sarmalayıcı: beğenenler sondajı (birebir)
│   ├── yt_net.cpp               # IP kontrolü, kimlik, stealth GET, yardımcılar
│   └── assets.h                 # ÜRETİLEN: gömülü HTML (tools/embed_assets.py)
├── html/                        # PANEL KAYNAĞI (assets.h'a gömülür)
│   ├── index.html
│   ├── style.css
│   └── app.js
├── tools/
│   ├── embed_assets.py        # html/ → src/assets.h
│   └── embed_ca.py            # CA demeti → src/ca_bundle.h (Windows)
├── build_linux.sh              # Linux derleme
├── build_windows_mingw.bat     # Windows (MinGW) statik derleme
└── build_windows_cross.sh      # Linux → Windows çapraz derleme (EXE üretimi)
```

- Çekirdekler `AI_TOOLS/cpp/common/` üstlerini (`httpx.hpp` ham OpenSSL
  Python-parmak-izli çekirdek, `json.hpp`, `util.hpp`) kullanır —
  CLI araçlarla AYNI ağ katmanı, AYNI hız.
- Transkript/künye/beğenenler, test edilmiş CLI araçlarının **birebir
  sarmalayıcısıdır** (mantık değişikliği sıfır; `main` makrosuyla yeniden
  adlandırılır).
- Arama/yorum/kanal çekirdekleri CLI'lardan panele uyarlanmıştır:
  dosya yazıcı yerine canlı iş deposu + duraklat/durdur kontrol noktaları.
- İş verileri `panel_jobs/` altında: `<iş>.jsonl` (sonuçlar),
  `<iş>.state` (yorum token'ları), `<iş>.seen` (tekilleştirme).
- Ayarlar `panel_jobs/panel_settings.json` içinde kalıcıdır.

## Hız (aynı çekirdekler)

Önceki ölçümler: arama C++ %6 hızlı (1,65 sn vs 1,76 sn), yorum 3,5×
(239/sn vs 69/sn), kanal 4,7× (1.188/sn vs 255/sn) — panel bu çekirdeklerin
üzerinde çalışır; ek maliyeti sadece yerel HTTP yoklamasıdır (1,2 sn'de bir
JSON satır paketi).

## Gereksinimler

- Linux: g++ (C++17), OpenSSL + zlib + libcurl başlıkları
  (`sudo apt install g++ libssl-dev libcurl4-openssl-dev zlib1g-dev`)
- Windows: **hiçbir şey** — hazır `youtube_panel.exe` DLL gerektirmez;
  derlemek istersen MinGW-w64 + statik openssl/curl/zlib (bkz. betikler)
- python3 — **isteğe bağlı** (HTML/CA'yı yeniden gömmek için; `src/assets.h`
  ve `src/ca_bundle.h` hazır gelir, python yoksa betikler hazır olanı kullanır)
- Tarayıcı (panel gömülüdür; internet gerekmez)

## Sorumluluk notu

Araç yalnızca YouTube'un herkese açık innertube/oembed uçlarını kullanır;
API anahtarı gerekmez. Kullanım YouTube'un hizmet şartlarına ve yerel
yasalara tabidir.

## Sürüm geçmişi

- **v1.1.1** — Sıralama pencereleme düzeltmesi (500+ sonuçta liste yanlış
  yerden kesiliyordu): v1.1.0'da görünüm her zaman son 500'e
  (`slice(-500)`) kırpılıyordu; sonuç sayısı 500'ü geçince **sıralamanın
  en iyileri (en çok izlenen / en uzun videolar) görünmez oluyor**, canlı
  arama sürerken listeye yalnızca "yeni gelen küçük sonuçlar" doluyor ve
  1 saatlik videolar kayboluyormuş gibi görünüyordu (dosyada hiçbir veri
  kaybı yoktu — 1.044 sonuçlu test işinde tümü doğrulandı). Artık:
  (1) **sıralı görünümde pencere sıralamanın TEPESİNDEN açılır**
  (izlenme ↓ ilk kart = en çok izlenen, süre ↓ ilk kart = en uzun);
  (2) sıralama yoksa canlı kuyruk korunur (en yeni sonuçlar altta);
  (3) **+500 göster / tümünü göster** düğmeleri eklendi;
  (4) akıllı filtre bildirimi artık gerçekten görünüyor (önce
  innerHTML değişimiyle siliniyordu);
  (5) canlı akışta kartlar yalnızca YENİ sonuç geldiğinde yeniden
  kurulur (binlerce kartın boşuna titremesi engellendi);
  (6) üst üste binen poll'lar engellendi (buton tıklaması + zamanlanmış
  poll çakışırsa aynı satırlar iki kez yüklenme riski vardı);
  (7) çapraz derleme betiği `x86_64-w64-mingw32-g++-posix` (Debian
  alternatifi) derleyicisini de tanır.
- **v1.1.0** — Arama devrimi: (1) **form comboboxları artık GERÇEK native
  filtre** (önceki sürümde motor bunları okumuyordu — sıralama/yükleme
  tarihi/tür/süre/özellikler ölüydü); (2) **otomatik pencere genişletme**
  (varsayılan): hedef dolana kadar temel → single → pairs → triples seviye
  atlar, taban filtreyle çelişen pencereleri atlar, kaynak tükenince not
  düşer; (3) **post-filtre `active` bayrağı düzeltmesi** — min/maks süre ve
  izlenme filtreleri sessizce yok sayılıyordu, artık uygulanır + yükleme
  yaşı filtresi (preset + manuel gün); (4) **devam zinciri tek listede
  birleşir** — bellekte VE dosyada (JSONL export + yeniden başlatma sonrası
  devam zinciri eksiksiz); (5) **sonuç görünümünde akıllı filtre
  comboboxları** (yükleme tarihi / video süresi / tip / en çok izlenen +
  manuel kutular); (6) **kart tıklamaları düzeltildi** (işleyiciler ayrık
  elemanlara bağlanıp innerHTML ile kayboluyordu — tıklamalar hiç
  çalışmıyordu) + **sağ tık menüsü** (bağlantıyı kopyala, YouTube'da aç,
  başlık kopyala, künye, yorumlar, transkript, indir, kanal videoları),
  başlık gerçek bağlantı (orta/ctrl tık YouTube, sağ tık tarayıcı kopyala),
  kanal ismine tıkla → kanal sekmesi.
- **v1.0.1** — Port doluluk tespiti sağlamlaştırıldı: 8765 başka bir
  uygulama tarafından kullanılıyorsa panel artık onu **asla gasp etmez**;
  bağlanma sondası + Windows'ta `SO_EXCLUSIVEADDRUSE` ile dolu portlar
  doğru tespit edilir, ilk boş porta otomatik geçilir (8765..8864) ve
  hangi portun seçildiği konsola yazılır.
- **v1.0.0** — İlk sürüm: C++ sunucu + gömülü HTML panel, arama (tüm
  filtreler), künye, transkript, yorumlar (duraklat/devam), kanal listesi,
  indirme, proxy/fingerprint, IP kontrolü.
