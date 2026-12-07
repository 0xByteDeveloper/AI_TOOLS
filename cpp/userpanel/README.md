# YouTube Panel v1.8.1 — C++ Çekirdek + HTML Yönetim Paneli

## v1.8.1 — 🤖 AI ANALİZ: Ollama seçeneği KALDIRILDI — kullanıcı isteği: "Ollama değil… onu kaldıracak PC'im yok, sen kodla AI bağlanacak takılacak işte"

- **Kullanıcı raporu**: "OLLAMA DEĞİL — SENLE CANLI KONUŞTUĞUMDA SEN
  CEVAPLAYACAKSIN, Ollama'ya gerek yok, onu kaldıracak PC'im yok.
  SEN KODLA, AI BAĞLANACAK, TAKILACAK İŞTE."
- **Değişiklik**: AI sağlayıcı listesi artık **Z.ai GLM (varsayılan,
  glm-4.6) · OpenAI (gpt-4o-mini) · özel uç** — Ollama yerel seçeneği
  UI hazır listesinden (aşağı açılır menü + GM_AI_PRESETS) tamamen
  çıkarıldı; hata mesajları/banner/README'deki Ollama atıfları temizlendi.
- **Neden mantıklı**: panelin AI katmanı zaten bulut sözleşmesi
  (OpenAI-uyumlu chat/completions) konuşur — kullanıcı AI'la canlı
  konuştuğunda cevaplayan AI (GLM) bulutta çalışır; yerel model ağırlığı
  (llama3.1 = GB'larca RAM) kullanıcının PC'sinde zaten yoktu.
  İstenirse 'Özel uç' hâlâ HERHANGİ bir OpenAI-uyumlu uca işaret edebilir
  (davranış değişmedi, yalnız hazır seçenek azaldı).
- **Geriye dönük uyumluluk**: ayar dosyasında (panel_settings.json) kayıtlı
  `ai_url` / `ai_model` aynen korunur; zaten ayarlanmış uç sürer.

## v1.8.0 — 🏷️ ETİKET MOTORU + 🤖 AI ANALİZ — kullanıcı isteği: "algoritma ölçer, AI yorumlar"

- **Kullanıcı istekleri**: (1) "dürüst ol — bu algoritma işe yarar mı?" →
  dürüst cevap: motor ÖLÇÜM araçtır (erken uyarı radarı), kristal küre değil
  — kanıt: MOTOR SAĞLAMASI 32/32 + TAHMİN DEFTERİ günlük TUTTU/TUTMADI.
  (2) "başka bi sekmeye: (a) youtubede anlık hangi etiketler popüler,
  (b) arama → en iyi 1000 videonun etiketlerine bak, değerli etiketleri bul,
  videoda kullan" → 🏷️ ETİKET MOTORU. (3) "aisiz analiz yerine AI ile
  analiz eden skill — ai ya özel kod yaz" → 🤖 AI ANALİZ (kripto bot
  mantığı: bot algoritmaya uyar ama AI yorumlar).
- **🏷️ ETİKET MOTORU (yeni dock sekmesi — video GEREKMEZ)**:
  - İKİ KİP: **KONU** — oyun/konu adı ara (alaka/izlenme/tarih sıralaması ×
    pencere) → en iyi N (10-500) videonun etiketleri; **CANLI** — bölgeye
    (TR/EN) göre trend listesindeki videoların etiketleri.
  - Etiket kaynağı ŞEFFAFTIR: `innertube player → videoDetails.keywords` —
    kanalın videoya YÜKLEDİĞİ gerçek liste (tahmin/uydurma yok; player
    engellenirse watch sayfasındaki `ytInitialPlayerResponse` YEDEK yolundan
    okunur — veri merkezi IP'lerinde player LOGIN_REQUIRED dönebilir).
  - **DEĞER skoru (sıfır AI, her çarpan kartta görünür)**:
    `DEĞER = (kullanım%/100) × log10(10 + medyan izlenme/gün) × çeşitlilik`
    — kullanım% = N etiketli videonun kaçında geçiyor; MEDYAN hız tek viral
    şişirmez (KEŞİF v2.0 dersi); çeşitlilik = bağımsız kanal/k (tek kanal
    spam ödüllendirilmez).
  - Bayraklar: **YAYGIN** (≥%60 — standart, koymamak eksi puan) · **NİŞ ↑**
    (%10-60 VE hız ≥ genel medyan — fırsat) · **ZAYIF** (<%5 — gürültü).
  - Kanıt: her etiketin EN HIZLI 2 videosu (tıkla → YouTube'da aç) +
    kanal dağılımı + 📋 Tavsiye listeyi kopyala (top 20, virgüllü — video
    yüklemede etiket kutusuna yapıştır) + 🤖 AI ile yorumla düğmesi.
  - Dürüst not (UI'da yazıyor): etiketler keşfetmede KÜÇÜK rol oynar
    (başlık/açıklama/kapak baskın) — motor 'kim ne kullanıyor' sorusunu
    ölçer, büyüme garantisi vermez.
  - Doğrulama: sentetik bilinen-gerçek zemin (20 video, 4 etiket ailesi) —
    kullanım%/medyan/çeşitlilik/DEĞER/bayraklar elle hesapla birbiriyle
    TUTTU; NİŞ etiketin YAYGIN'ı geçmesi davranışı doğrulandı.
- **🤖 AI ANALİZ (yeni dock sekmesi — OPİSYONEL, sıfır zorunluluk)**:
  - **Mimar**: C++ motoru ÖLÇER (Theil-Sen, z, P(top %10), etiket DEĞER
    skoru) → ölçüm JSON'u + soru → `POST /api/ai/analyze` → OpenAI-uyumlu
    uç → AI'ın YORUMU panelde. AI kapalıysa/hatalıysa panelin hiçbir
    ölçümü bozulmaz — katman tamamen opsiyonel.
  - **Hazır sağlayıcılar**: Z.ai GLM (glm-4.6) · OpenAI (gpt-4o-mini) ·
    özel uç (v1.8.1: Ollama KALDIRILDI — kullanıcının yerel model
    çalıştıracak PC'si yok, AI bulutta). 🔌 Test düğmesi
    bağlantıyı tek mesajla doğrular.
  - **GİZLİLİK**: API anahtarı YALNIZ sunucu tarafında
    `panel_jobs/panel_settings.json`'da saklanır; tarayıcıya asla geri
    dönmez (yalnız `•••son4` maskesi); istek de sunucudan uca gider.
  - **Bağlam kaynakları**: 💬 Serbest soru · 🔎 Son KEŞİF · 🏷️ Son ETİKET
    · 🧠 Son MOTOR analizi — seçilen bağlam soruya JSON olarak eklenir;
    keşif kartındaki **🤖 AI'a sor** düğmesi kartı bağlam yapıp sekmeyi
    hazırlar. AI'a sabit sistem istemi: yalnız verideki sayıları kullan,
    uydurma, eksikse 'veri yetersiz' de, önerileri somut ver (başlık,
    açı, saat, etiket listesi).
- **Uçlar**: `POST /api/tags/analyze` (snapshot → etiket DEĞER analizi) ·
  `POST /api/ai/analyze` (OpenAI-uyumlu vekil) · `tag_scan` iş türü
  (İşler sekmesinde duraklat/durdur/kaldığı yerden devam aynen geçerli).
- **Çekirdek**: `httpx.hpp` HttpClient'a `extraHeaders` (Authorization
  başlığı — SslCore + libcurl yollarının ikisine de uygulanır, boşsa
  davranış öncekiyle birebir); ayarlara `ai_url/ai_key/ai_model`.

## v1.7.0 — 🔎 KEŞİF v2.0: 5-faktörlü şeffaf skor — "'2026' konusunda video yap" false positive ÖLDÜ (kullanıcı raporu)

- **Kullanıcı raporu**: "panel_v163_kesif_kartlari'ya baktım — '2026' konusunda
  video yap demiş, hiçbir anlamı yok, false positive. Daha gelişmiş algoritma
  yapamaz mıyız?"
- **Kök neden 1 — TOHUM ZEHİRLENMESİ**: v1.6.2'de `'2026'` bir TOHUM aramasıydı
  → o tohumdan dönen HER başlıkta '2026' geçiyordu → df('2026') şişti →
  anlamsız küme garantisi. **Kural: tohum asla konu olabilen kelime olamaz** —
  v1.7.0'da '2026' tohumdan çıkarıldı.
- **Kök neden 2 — ham df sıralaması**: sayıca kalabalık GENEL kelimeler
  (music/trailer/news/two...) gerçek konuları eziyordu (df'leri hep yüksekti).
  → sıralama artık **6-faktörlü Şeffaf skor** ile:
  1. **kanıt** = min(df, 8)/8 — 8 belgede doyar (kalabalık spam sayıyla EZEMEZ)
  2. **momentum** = 1 + log10(1 + medyan izlenme/sa) — ölçülen ilgi:
     kimse izlemiyorsa ×1, ölü konu sıralamada erir
  3. **özgüllük** = 1 − df/N — derlemin büyük kısmını kaplayan kelime
     'konu' değil 'zemin'dir
  4. **çeşitlilik** = 0.5 + 0.5·min(kanal,4)/4 — 1 kanal spam ≠ trend (red),
     4+ kanal ×1.0
  5. **özgünlük** = ×1.25 (2-3 kelimeli öbek — 'gta 6' gibi daha spesifik)
  6. **kategori** = ×0.6 (yalnız kategori kelimesi: music/trailer/maç... —
     FORMAT ipucu, gerçek konuların önüne geçemez)

  `skor = kanıt × momentum × özgüllük × çeşitlilik × özgünlük × kategori`
- **Yeni adaylık kapıları**: SAF RAKAM/YIL ('2026', '17') asla küme adı
  olamaz — canlı test: 8 başlığın TAMAMINDA '2026' varsa küme sayısı 0
  (motor çöp üretmektense hiç üretmemeyi seçer); kod-noktası
  uzunluk kapısı (bayet değil — 'ın' eki 3 bayt/2 harf, düşer); Türkçe İSİM
  EKLERİ durak listesinde; **TEK KANAL seri basması RED** (kanal çeşitliliği
  ≥2); **aynı-tür örtüşme dedup** (v2.1: 'trailer' KATEGORİSİ 'iron man'
  KONUSUNU YUTAMAZ — canlı keşifte 'gukesh' 'game'e yutulmuştu); **kategori
  kelimesi ×0.6 ceza** (format ipucu, konu değil).
- **Kök neden 3 — ASCII tokenizer**: Türkçe kelimeler KOPUYORDU ('seçim' →
  'se'+'im') → UTF-8 Türkçe-farkında tokenizer (ç ğ ı i ö ş ü â î û +
  İ→i, Ç→ç, Ğ→ğ, Ö→ö, Ş→ş, Ü→ü eşlemi) — 'seçim/türkiye/şampiyonu' tek
  parça; öbekler 'gta 6'/'2026 seçim' gibi kısa tokenları İÇİNDE taşır.
- **Kök neden 4 — dil bölgesi**: tek-harf tohumlar YouTube'un GLOBAL bugünkü
  yüklemesini getiriyordu (Hintçe dizi/klip kayası). ÇÖZÜM: **TR/EN bölge
  seçimi** (UI'da 🇹🇷/🌍) + **dil-ayrıcı tohumlar**: TR'de 've/bir/ile/için'
  gibi dilin İŞLEV kelimeleri neredeyse yalnız Türkçe başlıklarda geçer →
  gerçek Türk yüklemeleri; hl=tr/gl=TR bağlamı.
- **NEDEN BU KONU (şeffaflık)**: her kartta skor kırılımı açıkça yazar:
  skor = kanıt (df) × momentum (medyan izlenme/sa) × özgüllük × çeşitlilik
  (kanal sayısı) × özgünlük (×1.25 öbek) — keşif işi bunları `disc_meta`
  satırı olarak snapshot'a yazar, kart okur.
- **Canlı doğrulama zinciri (2026-12-06/07, 3 koşu)**: v1.6.3 → 6/6 genel
  kelime ('trailer/news/game/song/music/number') + kullanıcı raporlu '2026';
  v2.0 → 2 gerçek konu ('güller ve günahlar' TR dizisi, 'gukesh' satranç WCC)
  ama 4 işlev kelimesi sızdı; v2.1 → **4-6 gerçek çok kanallı konu** (güller
  ve günahlar skor 5.12, gukesh 5 kanal, hamari bhabhi, yapay=zeka, Süper
  Lig maç) + 1 KATEGORİ işaretli + 0 saf rakam + 0 ek + 0 tek kanal.
- **🔬 MOTOR SAĞLAMASI: 32 kontrol** (yeni 5: '2026' reddi, tek kanal reddi,
  momentum sıralaması, kategori konuyu yutamaz, Türkçe tokenizer; canlı
  koşulardan türetildiler — her biri kullanıcı raporunun veya canlı
  keşif dersinin ta kendisi).

## v1.6.3 — 🔬 MOTOR SAĞLAMASI + 📕 TAHMİN DEFTERİ (1 hafta günlük doğrulama) + MOTOR v1.0.2

- **Kullanıcı isteği**: "Bulduğu sonuçlar başarılı mı? sağlamasını yap,
  başarısızsa güncelle; eklenecek matematik algoritması/formül varsa ekle;
  1 hafta boyunca her gün doğrulamasını yapacağım — hangileri tuttu, hangileri
  tutmadı."
- **Sağlama sonucu (dürüst)**: motor çalışıyor AMA sağlama 2 gerçek bulgu verdi:
  1. **Wilson alt sınır formülünde hata vardı** — kök içinde `z²/(4n)` yerine
     `z²/(4n²)` olmalıydı (negatif alt sınır üretiyordu; ör. wilson(1,10) =
     −0.248 → düzeltildi 0.018). Öz-test bunu yakaladı → düzeltildi.
  2. **P tabloları keşif kümelerinde kurulamıyordu** (dün 6 kümenin 5'i
     AZ_KANIT) → keşif işine **yıl penceresi** eklendi (derin olgun bant) →
     bugün 6 kümenin 4'ünde P kuruldu (mature 11–20).
- **🔬 MOTOR SAĞLAMASI (`/api/godmod/selftest` + UI düğmesi)** — 27 sentetik
  kontrol, ağ yok, deterministik (sabit tohum; her çalıştırmada aynı sonuç):
  Theil-Sen β/C geri kazanımı (bilinen gerçek 0.75/1.6 → β̂=0.765), çok-tohum
  β sapması (12 küme: ort 0.051, maks 0.172), z medyan≈0 + z MAD-σ≈1,
  **P(top%10) kalibrasyonu** (zemin: kalıcılık varsayımı + sürüklenme — maks
  sapma 0.089 < 0.15; bin bin "motor %X vs gerçek %Y" detayı), skor↔gerçek
  Spearman (ρ=0.995), **jackknife β güven aralığı kapsaması** (%100, 40/40),
  Wilson LB (küçük n cezası), **dairesel ortalama** (23:00+01:00 → gece yarısı,
  R yoğunluğu), **katlanma süresi** (β=1 → t; β=0.75 → t·(2^(4/3)−1)), rejim
  eşikleri, BETA_BELIRSIZ bayrağı, keşif kümeleme + kategori işaretleme,
  AZ_KANIT (P yazılmaz), encodeParams/yaş parse/PAVA. Panel + CLI (17/17)
  aynı `engine.hpp` çekirdeğini sınar.
- **📕 TAHMİN DEFTERİ (`/api/godmod/ledger/*`)** — "ŞUNU YAP" önerisini
  ÖLÇÜLEBİLİR tahmine çevirir: keşif kartındaki **"Deftere Yaz"** → konu +
  kanıt videolar + motor eğrisi (β/logC/σ + her kanıtın z'si) kaydedilir;
  **her gün DOĞRULA** → kanıt videoların BUGÜNKÜ izlenmeleri yeniden ölçülür
  (ağ) + konu yeniden taranır → **TUTTU/TUTMADI**:
  - video kararı (şeffaf): `oran = gerçek/beklenen`, `beklenen =
    10^(logC + β·log10(yaş) + z·σ)` → oran ≥ 1.0 **TUTTU↑** · oran ≥
    10^(−σ) **TUTTU** · oran ≥ 10^(−2σ) **KISMEN** · altı **TUTMADI**
    (<24s yaşta kararsız: ERKEN — vurulan sayılmaz);
  - konu kararı: yeni videoların ESKİ eğriye göre ort. z'si → **SICAK**
    (≥ +0.2) / **ILIK** / **SOĞUK** (≤ −0.2);
  - kayıt durumu: BEKLEME → TUTTU / ÇOĞUNLUK TUTTU / KISMEN / TUTMADI +
    7 günlük son tarih; `panel_jobs/godmod_defter.json` kalıcı.
- **Yeni matematik (ENGINE v1.0.2)**: jackknife β standart hatası
  (leave-one-out, β±%95 CI kartlarda), Wilson %95 alt sınır (beğeni kalitesi),
  dairesel ortalama + R yoğunluğu (yayın saati — aritmetik ortalamanın gece
  yarısı hatasına düşmez), katlanma süresi t·(2^(1/β)−1), rejim sınıflandırması
  (PATLAMA/BÜYÜME/YAVAŞLAMA/DURAGAN), BETA_BELIRSIZ bayrağı (|β/se| < 2),
  keşif: bigram önceliği (+0.5) + unigram df≥4 + **kategori kelimesi işareti**
  (music/game/room/number... → "X HAKKINDA değil X FORMATINDA" uyarısı).
- **Canlı kanıt (2026-12-06/07)**: 222 video / 6 konu (yıl penceresiyle):
  satranç FIDE WCC 2026 + Game Awards 2026 + Abu Dhabi GP elemeleri (iki gün
  üst üste aynı trendler) — defter zinciri gerçek ölçümle test edildi:
  "music" TUTTU 3/3 (oranlar 1.0–1.004), "highlights" konu SICAK
  (yeni videolar ort. z=+0.51/+0.36), Abu Dhabi GP kanıtı 25 dakikada
  3.55M→3.74M izlenme.

## v1.6.2 — 🔎 KEŞİF: konu YAZMADAN trend bulma ("şunu yap" eylem planı)

- **Kullanıcı isteği**: "konu yazmasan bile popüler konuları/videoları bulsun;
  'şu video aşırı tutmuş — şundan yap, 1 hafta içinde' desin."
- **Yanıt — KEŞİF işi (`godmod_discover`)**, 3 aşama, sıfır kullanıcı girdisi:
  1. **Tarafsız tohum aramaları** (harf/rakam/geometrik kelime — KONU DEĞİL) ile
     `search(sort=date, date=today)` → bugünün taze yüklemeleri (~100-190 video,
     yaş <48s). Not: YouTube `browse`/Trending ucu bu IP kümesinden 400 döndürüyor
     (WEB/IOS/TVHTML5/ANDROID hepsi denendi) — keşif ÇALIŞAN arama ucuna kuruldu.
  2. **Otomatik kümeleme** (`engine.hpp discoverClusters`): başlıklardan
     unigram+bitişik bigram **belge sıklığı** (df); 3 ≤ df ≤ 0.6·N; Jaccard > 0.6
     örtüşme temizliği; TR+EN durak kelime listesi. Konular VERİDEN çıkar.
  3. **Derinleştirme**: her keşfedilen konu için `search(week)` + `search(month)`
     (ay = olgun videolar → P tablosu kurulabilir) + `next` zenginleştirme.
- **`/api/godmod/discover` EYLEM PLANI** (ısı sıralı): küme başına —
  **ISI skoru** (şeffaf: mean z + log10 izlenme/sa), **"ŞUNU YAP: X konusunda
  video yap — <7 gün sonra>'ya kadar"**, **yayın saati önerisi** (kanıt
  videoların yayın saatlerinin histogramı, YEREL saat), **KANIT videolar**
  (en yüksek skorlu 3: izlenme + z + skor + P(top %10) + bayraklar + 🎬 stüdyoda
  aç = transkript/künye/yorumlar otomatik = taklit malzemesi), AZ_KANIT'ta P
  yazılmaz (uydurma yok).
- **Canlı kanıt (2026-12-06)**: sıfır girdiyle 164 video → 6 konu: `highlights`
  (Abu Dhabi GP + LaLiga, 21.6B izl/sa medyan), `2026` (P tablosu olgun 9),
  `song`, `one` (One Piece Netflix fragmanı), `over` (KIIRAS MV, bot şüphesi
  bayrağı düştü), `number` (P=%57) — hepsi motorun KENDİSİ buldu, tek harf
  yazılmadan.
- v1.6.1 motor-tek yerleşim + Alt+6 + boot düğmesi aynen korundu.

## v1.6.1 — MOTOR ARTIK VIDEO YÜKLEMEDEN AÇILIYOR (kullanıcı raporu)

- **Sorun**: v1.6.0'da 🎯 Motor sekmesi GODMOD studyo dock'unun içine
  gömülüydü ve dock yalnızca bir video YÜKLENİNCE görünüyordu — kullanıcı
  paneli açtığında "godmod engine sekmesi yok" gibi görünüyordu.
- **Çözüm (3 giriş noktası)**:
  1. **Boot ekranında 🎯 GODMOD ENGINE'i Aç düğmesi** (video gerekmez),
  2. **Alt+6** — video yüklü değilken motoru doğrudan açar,
  3. **Ctrl+K paletinde "GODMOD ENGINE'i aç"** komutu.
- **engine-only yerleşim**: motor videodan bağımsız çalıştığı için sol
  oynatıcı sütunu gizlenir, dock tüm genişliğe yayılır; video yüklenince
  `gLoad()` sınıfı kaldırır → normal iki sütun geri döner.
- Banner artık MOTOR'u duyurur; yardım tablosu `Alt+1…6` olarak düzeltildi.
- **Test**: tarayıcıda boot → düğme/Alt+6 → motor paneli (engine-only,
  pcol gizli, sekme aktif) + canlı mini tarama (4 video) + 519 satırlık
  gerçek snapshot analizi — hepsi v1.6.1 ikilisinde doğrulandı.

## v1.6.0 — 🎯 GODMOD ENGINE: trend/tahmin motoru (sıfır AI/ML)

- **YENİ SEKME: 🎯 Motor** (GODMOD stüdyo, Alt+6):
  - **Tara**: küme (sorgu) × pencere (son 1 saat/bugün/hafta/ay) → her video
    InnerTube `next` ucuyla zenginleştirilir (KESİN izlenme + tarih + beğeni).
  - **🧠 Analiz Et**: küme başına — Theil-Sen yaş-izlenme eğrisi (β, C, σ-MAD),
    **P(top %10) kalibre olasılık tablosu** (yaş bantlı + Laplace + PAVA
    izotonik), sıralı öneriler + **6 bayraklı işe yaramaz öneri dedektörü**
    (çok erken / az kanıt / gürültülü küme / ufuk ekstrapolasyonu / dağılım
    dışı / etkileşim tutarsız).
  - **⚡ GERÇEK Hız (Δviews)**: iki farklı anda yapılan taramanın farkı =
    KESİN ölçüm (yuvarlama yok, tahmin yok) — "pasif ama zamana bağlı %100".
- **Aynı matematik CLI'da da**: `cpp/youtube_godmod` (engine.hpp paylaşılır —
  panelde ne varsa CLI'da da o; parite garantili).
- **Kanıt (2026-12-06, 535 video/12 küme/391 Δçift)**: skor↔izlenme Spearman
  0.82; skor@t0↔gerçek t0→t1 hızı ρ=0.79 — ayrıntı:
  [a/youtube_godmod/ORNEK_RAPOR.md](../../a/youtube_godmod/ORNEK_RAPOR.md).
- **Dürüstlük**: "%100 tutar" iddiası YOK — ölçümler kesin, tahminler kalibre
  olasılık; kanıt yetersizse motor susmaz, bayrak koyar
  ([DURUST_DENETIM.md](../../a/youtube_godmod/DURUST_DENETIM.md)).

## v1.5.2 — MEGA SES SENKRON + oynatıcı onarımları

- **⚡ MEGA SES ZAMANLAYICI** (kullanıcı mimarisi — "matematik sanat eseri"):
  - **HIZ SABİT**: playbackRate oturum boyunca değişmez — cümle cümle hızlanma/
    yavaşlama YOK. Konuşmacı sürekli daha hızlıysa başta BİR KEZ oturum hızı
    seçilir (1,00×–1,35×, kullanıcının hız ayarı korunur) ve kullanıcıya duyurulur.
  - **SÜRE MODELİ**: doğal süre = a·karakter + b — **Theil–Sen medyan regresyonu**
    ile kalibre edilir (her ölçülen cümle modeli besler; uç örnekler reddedilir);
    sentezlenen cümlelerde model yerine ÖLÇÜLMÜŞ gerçek süre kullanılır.
  - **ERKEN BAŞLATMA**: okuma süresi cümlenin slotundan uzunsa önceki slotun boş
    kuyruğuna sızınır (2 sn / %45 bütçe) → cümle konuşmacıyla BİTİŞİR.
  - **KESME YASAK**: konuşan cümle asla ortalan kesilmez (yalnız video 3+ cümle
    ilerlemişse yakalanır); yetişmeyen cümleler sessizce atlanır (gerçek dublaj
    geleneği). İstatistik şeridi: hız · model · konuşulan/atlanan/kesilen.
  - **İlk 10 cümle önceden sentezlenir + ölçülür** → hız kalibrasyonu İLK
    KELİMEDEN ÖNCE yapılır. Altyazı bindirmesi dublajcıyı izler (karaoke).
- **CANLI MOD: KARARTMA/BLUR BİTTİ** — bekleme kutusu artık videonun üstünü
  örtmeyen küçük bir hap; video her koşulda görünür ("YouTube gibi izle").
- **SES AYRI AKIŞ 404 + BOZUK DOSYA DÜZELTİLDİ**: split modda ses dosyası hazır
  değilse artık 404 yerine beklenir (`/api/video/file`); aynı vid+sid için çift
  cache işi açılamaz (iki iş aynı dosyaya yazıp bozması bitti); ayrı ses akışı
  hata verirse 2,5 sn'de bir otomatik yeniden denenir.
- **TAM İNDİR BEKLETMİYOR**: indirme sürerken izlenir (tamamlama arka planda).
- **Mod değiştirince ses korunumu**: dublaj kısıklığı mod geçişlerinde doğru
  uygulanır; her mod geçişinde ses düzeyi yeniden kurulur.

## v1.5.1 — DUBLAJ ONARIMI (Edge sunucu vekili + önceden-çeviri + debug)

- **Edge Nöral TTS artık SUNUCU VEKİLİYLE** (`POST /api/tts`): tarayıcı WebSocket'indeki
  Origin engeli bitti — kalite aynı, "bağlantı/Origin engeli" hatası yok. Tarayıcı-WS yedek.
- **☁ Google Klasik motoru** (`client=tw-ob`): her makinede Türkçe dahil 40+ dil —
  işletim sistemine ses paketi kurmak gerekmez.
- **Çeviri 429 çözümü**: `POST /api/translate` gtx vekili (anahtar yok) + MyMemory yedeği;
  dublajda **ilk 10 cümle ÖNCEDEN çevrilir**, kalanı arka planda (kayıt ilerler);
  3 deneme + beklemeli yeniden dene; yedekler: gtx → MyMemory → YouTube timedtext → orijinal.
- **HIZ EŞLEME** (kullanıcı mimarisi): her cümlenin konuşmacı süresi ölçülür, TTS sesinin
  doğal süresi ölçülür, playbackRate cümlenin süresine sığdırılır (0.55×–2.6×).
- **Dur/Duraklat senkronu**: kuşak (gen) belirteci — durdurunca bekleyen hiçbir ses sızmaz;
  Chrome'un hatalı `synth.pause()`'ı yerine tam iptal; sekme kapanınca dublaj durur;
  turbo hızda dublaj kapanır; ofset kaydırıcısı artık gerçekten çalışır.
- **🐞 Debug Kayıtları**: GODMOD araç çubuğundaki düğmeyle tüm olaylar (api/tts/çeviri/
  dublaj/oynatıcı/hata) görüntülenir, süzülür, kopyalanır, **.txt olarak kaydedilir**.
- Biçim listesi 2 denemeye çıktı (innertube 429 geçicidir); transkript + biçim sonuçları
  sunucuda 8–10 dk önbelleklenir; "çevirme" kutusu her koşulda dolu; dublaj panelinde
  canlı durum satırı (dil/motor/ses/çeviri).

## v1.5.0 — GODMOD 4 İZLEME MODU + SSL DÜZELTMESİ

**KRİTİK SSL düzeltmesi:** transkript *"Ağ hatası: SSL peer certificate or
SSH remote key was not OK"* hatası Windows'ta giderildi — gömülü Mozilla CA
demeti artık transkript aracının **ham libcurl katmanına da** bağlanıyor
(`CURLOPT_CAINFO_BLOB`; eski curl'lerde %TEMP% PEM dosyası yedeği).

**KRİTİK donma düzeltmesi:** Ayarlar kaydı (`POST /api/settings`) sunucuyu
TAMAMEN donduruyordu (mutex öz-kilitlenmesi; **v1.0.0'dan beri vardı**) —
düzeltildi.

**Proxy yetkilendirmesi:** kullanıcı adı/parolalı proxy'ler
(`http://user:pass@host:port`) artık SslCore CONNECT tüneliyle destekleniyor
(`Proxy-Authorization: Basic`).

**GODMOD 4 izleme modu:**

| Mod | Davranış |
|---|---|
| 🔴 Canlı | sunucu akış proxy'si, kalite değişir, ses/hız tam kontrol |
| ⏬ İzledikçe indir | YouTube gibi: izlerken dosyaya iner, ileri geri serbest |
| 💾 Tam indir | önce tamamen iner |
| 📂 Yerel dosya | bilgisayarındaki mp4/webm/mkv/m4a'yı tüm GODMOD özellikleriyle oynat |

Kalite seçici **GERÇEK biçim listesinden** (itag/boyut etiketli) çalışır —
YouTube iframe'inin taklidi değil. Hız **0.25×–16× gerçek + 24×/32×/50×
TURBO** (seek-ziplama; transkript + altyazı senkron akar). Yüksek kalite
(480p+) ayrı ses akışıyla **çift eleman senkron** oynatılır.

- **"İndirilenler" listesi:** videonun önbellek/indirme dosyaları tek menüden
  açılır.
- **İndirme kalite şeffaflığı:** 240p istenip 360p inerse artık açıkça
  görünüyor (kalite etiketi + itag + boyut iş durumunda).
- **Yorum analizi:** duygu sözlükleri TR/EN/PT/ES/FR/DE/IT/RU + emoji
  sinyalleri (Portekizce videolarda %3 olumlu görünme hatası giderildi);
  🏆 en beğenilen N yorum + 👤 en aktif N yorumcu artık textbox ile
  sınırlanır; yorumcuya tıklayınca yorumları açılır (video yorumu mu yanıt mı
  ayrımıyla).
- **Klip:** ✂ Dosyayı kes (sunucuda ffmpeg, mp4, saniyeler) + 🎥 Tarayıcıda
  kaydet (MediaRecorder webm, her modda).

---

## v1.4.0 — GODMOD: 10 lab deneyi TEK sekmede birleşti

Kullanıcı talebi: *"tüm eklediğin özellikleri 1 panelde birleştir — ayrı
panel yerine **GODMOD sekmesi** ekle; videoyu ister izlerim, ister kırparım,
ister fullscreen izlerim, ister sinematikte izlerim, istersem transcript
dilini değiştiririm, istersem dublaj dilini değiştiririm."*

Ana panelin sol menüsünde **⚡ GODMOD** (Arama'nın altında) — `/` ana sayfada,
`#godmod` adresiyle. İçinde:

| Bölüm | İçerik |
|---|---|
| 🎬 Oynatıcı | senkron oynatıcı (lab 1): cümleye tıkla-atla, canlı vurgu, 0.25×–2× hız, kalite önerisi (144p–1080p), orijinal ses kaydırıcısı, bölüm çubuğu (künye açıklamasından otomatik), cümle noktalı zaman çizgisi |
| 🎬 Sinema modu | **C** tuşu / düğme: tüm panel siyah perdeye döner, oynatıcı büyür, transkript alt şeride iner, **altyazı bindirmesi** (boyut/konum/zemin + **karaoke**: kelime kelime renklenir) otomatik açılır; **H** arayüzü saklar, **Esc** çıkar |
| 📝 Transkript | dil seçici (video altyazıları) + **çeviri dili → çift dil görünümü** (orijinal satır + çeviri altı), arama (lab 3: vurgu + önceki/sonraki), SRT (çeviri varsa ikisi) |
| 🎙️ Dublaj | **4 TTS motoru**: 🔊 tarayıcı (klasik, ücretsiz) · 🧠 **Edge Nöral** (Azure kalitesi — **ÜCRETSİZ, LİMİTSİZ, anahtar yok**; tr-TR-Ahmet/Emel dahil 26 ses, tarayıcıdan doğrudan WebSocket + Sec-MS-GEC DRM anahtarı) · 💎 ElevenLabs (kendi API anahtarın, 10 dk/ay ücretsiz) · 🤗 HuggingFace (Kokoro-82M vb., ücretsiz token). Çeviri + seslendirme + senkron (otofit hız, ofset, ducking), önden-getirme ile gecikme gizlenir |
| ✂️ Klip | A→B (I/O kısayolları), döngü, zaman linki, embed, Markdown alıntı, klip SRT, **yt-dlp kırpma komutu**, kalıcı alıntı koleksiyonu, videoyu kalitesiyle indir |
| 🧠 Analiz | **düğmeye basınca** (kullanıcı talebi): istatistik ızgarası, anahtar kelime çubukları, 10 sn zaman yoğunluğu haritası, **en ilginç anlar**, özet (en yoğun 5 cümle), SEO paketi |
| 💬 Yorumlar | arkada çeker + akarken analiz: duygu pastası, en beğenilenler, en aktif yorumcular |
| ⌘ Palet | **Ctrl+K**: oynat, hız, sinema, çevir X, dublaj başlat/durdur, motor değiştir, analiz, `video: ID`, lab aç, sayfa değiştir… |

Teknik: `html/godmod.js` (1521 satır, kendi başına) + `html/godmod.css`;
ana panelden `api()`, `toast()`, `copyText()` yeniden kullanılır. Yeni
sunucu rotaları: `/godmod.js`, `/godmod.css`. Edge Nöral motoru tarayıcıda
`crypto.subtle` ile Sec-MS-GEC üretir, ses MP3 blob olarak geri gelir.

---

## v1.3.0 — PANEL LAB: 10 deney sayfası (/1/ … /10/)

Panel artık **10 adet LAB sayfası** ile geliyor — hepsi panelin GERÇEK
API'leriyle (transkript/künye/yorum/indirme çekirdeği aynı) çalışır, adresten
doğrudan açılır: `http://127.0.0.1:8766/1/` … `/10/` (hub: `/lab`):

| # | Sayfa | Öne çıkan |
|---|---|---|
| 1 | **Senkron Oynatıcı** | video + zaman damgalı transkript; cümleye tıkla-atla, oynarken cümle vurgusu, 0.25×–2× hız, klavye kısayolları (J/L/←→/F/C/</>), "bu cümleyi kopyala" → t= li link |
| 2 | **Çift Dil Transkripti** | A: orijinal parça, B: YouTube çevirisi (veya başka dil) yan yana; senkron kaydırma, zaman-yakınlığı hizalama, çift SRT + paralel TXT dışa aktarma |
| 3 | **Arama & Analiz** | transkript içinde tam metin arama (önceki/sonraki + tıkla-atla), WPM/kelime istatistikleri, anahtar kelime çubukları, 10 sn'lik zaman yoğunluğu haritası |
| 4 | **Sinematik Mod** | panel transkriptinden kendi CC bindirmesi: boyut/opaklık/konum/arka plan + kelime kelime karaoke modu; H arayüzü saklar |
| 5 | **Dublaj Laboratuvarı** | çevrilen transkripti tarayıcı sesleriyle zamana senkron okuyan canlı dublaj önizlemesi; orijinal ses kısılır (ducking), ses/hız/perde/ofset ayarlı — sunucu tarafı TTS boru hattının provası |
| 6 | **AI Atölyesi** | özet, YouTube bölüm listesi (açıklamaya yapıştır → bölüm çubuğu), anahtar kelime + hashtag, X/LinkedIn/WhatsApp paylaşım paketi, SEO etiketleri, soru-cevap testi — hepsi tek tıkla, tek .md olarak indirilebilir |
| 7 | **Yorum Zekası** | yorumları ARKADA çeker (duraklat/durdur/kaldığı yerden devam) + akarken analiz: duygu pastası (TR/EN sözlük + emoji + olumsuzluk), en beğenilenler, en aktif yorumcular, kelime bulutu, soru/link filtreleri |
| 8 | **Video Radar** | çoklu video künyesini paralel çeker; beğeni %, etkileşim skoru (/1B izlenme), sıralanabilir karşılaştırma tablosu, beğeni erişim sondajı, CSV |
| 9 | **Klip Fabrikası** | cümleye tıkla → A→B döngüsü; zaman linki, embed kodu, klip SRT'si, kalıcı alıntı koleksiyonu (Markdown), videoyu kalitesiyle indir |
| 10 | **Komuta Merkezi** | oynatıcı + 5 sekme (transkript/çeviri/arama/yorumlar/künye) aynı anda; **Ctrl+K komut paleti** (hız, çevir, `video: ID`, lab aç…), Alt+1-5, alt durum şeridi — "X yaparken Y'yi kullanma" konsepti |

Ek: ana panelin üst çubuğuna **🧪 Lab** düğmesi eklendi; `/api/job/file`
indirme ucu artık .webm/.mkv doğru MIME ile sunar (video/webm, matroska);
lab sayfaları `html/lab/` altında, `tools/embed_assets.py` EXE'ye gömer.

**Windows EXE notu:** bu sürümün zip'inde Linux ikilisi + tam kaynak vardır.
Windows'ta EXE üretmek: `build_windows_mingw.bat` (MinGW-w64 kuruluysa tek
komut) ya da Linux'tan `build_windows_cross.sh` (yöntemi betiğin başında).

---

# sürüm geçmişi

## v1.5.1 — 8 kullanıcı raporu düzeltmesi (dublaj çekirdeği)

| # | Rapor | Kök neden | Düzeltme |
|---|---|---|---|
| 1 | **Edge Nöral "bağlantı/Origin engeli"** (2 kez) | Tarayıcı WebSocket'i Origin başlığını sahtelemez; Microsoft ucu chrome-extension Origin'i ister → tarayıcıdan doğrudan bağlanılamaz | TTS **sunucuya taşındı**: `POST /api/tts` (Edge WS istemcisi C++'ta, Sec-MS-GEC **v2** DRM'siyle); tarayıcı-WS yalnız yedek |
| 2 | **Çeviri HTTP 429** (1103 bayt "Sorry…") | YouTube timedtext IP'yi oranı sınırlıyor; retry yok; tek yol | `POST /api/translate` gtx vekili (anahtar yok) + MyMemory yedeği; **3 deneme** + beklemeli geri çekilme; yedek zinciri gtx→MyMemory→timedtext→orijinal; transkript/biçim sonuçları sunucuda 8–10 dk önbellek |
| 3 | **Dublaj durmuyor** ("video durdurulsa/sekme kapatılsa bile 1 dk sonra konuşuyor") | Chrome `synth.pause()` hatalı (kuyruk hayalet konuşur); bekleyen TTS promise'leri `dub.on` dışına sızıyor; sekme kapanınca kuyruk durmuyordu | **Kuşak (gen) belirteci**: her dur/seek/dil-değişimi bekleyenleri geçersiz kılar; duraklatma tam iptal eder; `pagehide`'da dublaj kapanır; turbo'da dublaj durur; video oynamıyorsa cümle tetiklenmez |
| 4 | **Türkçe yerine İngilizce seslendiriyor** | Çeviri 429 düşünce orijinal (İngilizce) metne düşüyordu — motor değil çeviri hatası | Çeviri artık 4 katmanlı (yukarıda); ayrıca **hedef = orijinal dil** ise gereksiz çeviri yapılmaz |
| 5 | **Türkçe ses listede yok** | Tarayıcı motoru işletim sistemindeki seslerle sınırlı; kullanıcının makinesinde TR sesi yok | Varsayılan motor **Edge Nöral** (sunucu vekili — TR dahil her dil, otomatik tek seferlik geçiş); **☁ Google Klasik** motoru eklendi (her makinede TR); listede TR sesi yoksa uyarı kaydı |
| 6 | **"biçimler alınamadı — gömük oynatıcı"** | innertube geçici 429/boş yanıtta tek denemeyle yedeğe düşülüyordu | Biçim listesi **2 deneme** (2,5 sn ara) + sunucuda 8 dk önbellek |
| 7 | **GODMOD transkript çeviri kutusu boş + dil yok + "dublaj dili görünmüyor"** | Dil listesi istediği başarısızsa `catch` boş bırakıyordu | Çeviri kutusu **her koşulda** 8 dille dolu; transkript çevirisi timedtext'ten gelmezse gtx'e düşer; dublaj panelinde **canlı durum satırı** (dil/motor/ses/çeviri) |
| 8 | **"debug log ekle — bastığımda göreyim, tümünü kaydedebileyim"** | Yoktu | **🐞 Debug düğmesi** + kayan pencere: kategori süzgeci (api/tts/çeviri/dublaj/oynatıcı/hata), tümünü kopyala, **.txt olarak kaydet**, temizle, konsol aynası; 5000 kayıt |

Ayrıca: **hız eşleme** mimarisi (kullanıcı isteği) — her cümlenin konuşmacı süresi ölçülür, TTS sesinin doğal süresi ölçülür, `playbackRate` cümleye sığdırılır; **ilk 10 cümle başlat anında çevrilir**, kalanı arka planda; senkron ofset kaydırıcısı artık gerçekten uygulanıyor.

## v1.2.3 — 2 kullanıcı raporu düzeltmesi

| # | Rapor | Kök neden (canlı kanıtla) | Düzeltme |
|---|---|---|---|
| 1 | **Künyede Beğeni "?"** (slFgVL4z2PQ ve e4V3EsPHrOE; "bi önceki versyonda çekebiliyodu") | YouTube 2026-12'de like düğümüne BİR `toggleButtonViewModel` katmanı daha ekledi: `…likeButtonViewModel → likeButtonViewModel → toggleButtonViewModel → toggleButtonViewModel → defaultButtonViewModel → buttonViewModel.title` (canlı dökümle doğrulandı; eski tek katmanlı yol artık yanıtta HİÇ YOK). Piped yedekleri de 2026'da ölü olduğundan künye yalnız innertube:next'e kalıyordu | Sabit yol yerine **katman sayısından bağımsız** arama: `likeButtonViewModel` alt ağacında `iconName=LIKE` ilk `buttonViewModel` bulunur; sayı önce `title`("234"/"0"/"1.2M"), yoksa erişilebilirlik metninden ("along with 234 other people"), o da yoksa "gizli" yazılır; eski tek katmanlı yol da yedekte. hl artık boşsa `en`e sabit ("B"=bin/TR kısaltması sayı ayrıştırmayı bozuyordu). Canlı: 0 / 234 / 20M doğru geliyor |
| 2 | **Transkript "Ağ hatası: SSL peer certificate or SSH remote key was not OK"** (Windows) | Transkript aracı ham `curl_easy_init()` kullanıyordu; Windows çapraz derlemesinde curl **CA demetsiz** (`--without-ca-bundle`) → HER https isteği 60 nolu sertifika hatasıyla ölüyordu. Ayrıca web backend'inin ağ hatası tüm backend zincirini anında öldürüyordu (ToolError yakalanmıyordu) | (a) **gömülü CA demeti transkripte takıldı**: künye/yorumların kullandığı, kullanıcının makinesinde kanıtlanmış yol (`embeddedCaPath()` → %TEMP%\ai_tools_cacert.pem → `CURLOPT_CAINFO`), (b) web backend'inin ağ hatası artık `BackendFail`'e çevrilir — zincir innertube/piped/invidious'a devam eder, (c) ana döngüde backend başına ToolError yakalanır. Canlı (proxy'li): TED 427 parça + kullanıcının videosu 2.520 parça (invidious yedeğinden) geldi |

**v1.2.3 ile birlikte** derleme betikleri kendi başına çalışır hale geldi (AI_TOOLS çekirdek yolu otomatik bulunur — `AITOOLS=/yol` ile de verilebilir).

## v1.2.2 — 4 kullanıcı raporu düzeltmesi

| # | Rapor | Kök neden | Düzeltme |
|---|---|---|---|
| 1 | **mod_6 "VPN sağlanamadı"** (AI_TOOLS Python'da VPN çalışıyor) | AI_TOOLS klasörü araması çok dardı (exe çevresi + birkaç klasik yer); SOCKS5 proxy'ler ham OpenSSL çekirdeğinde desteklenmiyordu (VPN bağlansa bile https istekleri hiç çıkmıyordu) | (a) geniş otomatik arama: exe'nin tüm üst klasörleri + Masaüstü/İndirilenler/Belgeler/OneDrive + **tüm diskler (C:..) sığ tarama**; ipucu artık tırnaklı/son eğik çizgili/`Net_VPN` dizinli/`opera_vpn.py` dosya yollu da normalleştirilir, (b) **bir kez girilen yol ayarlara YAZILIR** (panel_settings.json — tarayıcı değişse de gelir), (c) **SOCKS5 el sıkışması SslCore'a eklendi** (https POST'lar wireproxy/warp üzerinden artık gerçekten gider — canlı test: mod_6 132 sonuç/20 sn warp üzerinden), (d) yeni **"🛰 VPN bağlantı testi" düğmesi** (bağlan → IP önce/sonra → kapat) |
| 2 | **Panel kapayıp açınca geçmiş işler 0 sonuç görünüyor** | meta diskte SON DURUMDAN ÖNCE yazılıyordu ("running" kalıcılaşıyordu); eski/bozuk metalar ve meta'sız işler satır sayısını hiç saymıyordu; bitmiş işin süresi sonsuza kadar büyüyordu | (a) denetçi artık son durumu/süreyi/durum metnini BELİRLEDİKTEN SONRA meta'yı yazar, (b) süre iş bitince **dondurulur**, (c) her işin `.jsonl` satır sayısı açılışta akışarak sayılır — "sonuç" sütunu meta bayat olsa bile GERÇEK sayıyı gösterir, (d) indirme işlerinin baytları + çıktı dosyası + tam yolu da geri gelir (İşler tablosunda MB görünür), (e) benchmark her mod bitiminde meta yazar (çakılmaya dayanıklı) |
| 3 | **İndirme 403** ("video 360p — indirme başarısız HTTP 403") | ÜÇ ayrık kök neden ölçüldü (canlı, deterministik): (1) googlevideo **Range\'siz ve açık uçlu** ("bytes=0-") istekleri 403\'ler; (2) sınırlı aralık bile yalnız ~400-500 KB\'a kadar 206 verir ve URL\'ler **tek kullanımlık** olabilir (baskı altındaki IP\'lerde); (3) Linux dağıtım libcurl\'u çoğunlukla **GnuTLS** — googlevideo GnuTLS ClientHello\'yu doğrudan 403\'ler ("GnuTLS cezası") — v1.2.1 ayrıca Chrome UA ile ANDROID URL\'si istiyordu ve progressive biçimi "yalnız video" sanıyordu | indirme çekirdeği BAŞTAN YAZILDI: (a) **SslCore** (panelin arama/yorum çekirdeği — ham OpenSSL Python-parmak-izli, GnuTLS yok), (b) **384 KB\'lık sınırlı parçalar** (tavan aşılsa otomatik yarıya düşer), (c) URL tek-kullanımlıksa **aynı itag\'in taze URL\'si player\'dan basılır** (remint, 3 deneme tavanı), (d) biçimler TÜM istemcilerden toplanır — **her biçim kendi İSTEMCİ UA\'sıyla**; aday zinciri: progressive (tek dosya, en sağlam) → adaptive video+ses ayrık → sıradaki; 403 gören aday atlanır, (e) oynatılamıyorsa GERÇEK neden yazılır (LOGIN_REQUIRED "Sign in to confirm you\'re not a bot" gibi), (f) piped örnekleri canlılarla yenilendi. Canlı: 11,8 MB 360p tek dosya **1,8 sn**\'de; "en iyi" kalite 4K split\'i dener, olmazsa progressive\'e düşer
| 4 | **Beğenenler düğmesi paneli ÇÖKERTİYOR** | sondaj, CLI'yi sarmalayıp sonucu **stdout fd'sini ele geçirerek** (_dup/freopen) alıyordu + ayrıca CA demetsiz ham libcurl kullanıyordu — Windows'ta bu kombinasyon çöküyordu | sondaj **PANEL İÇİNDE çalışır** (yt_wrap_likes.cpp baştan yazıldı): künye/yorumların kullandığı, kullanıcının makinesinde kanıtlanmış `jt::HttpClient` yolu; stdout yakalama YOK, CLI YOK, özyineje derinlik tavanlı (64), proxy ayardan otomatik, kanıt JSON'u aynı |

---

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
│  ├─ POST /api/vpn/test    → VPN zinciri tek atımlık test      │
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
  açılır** (v1.2.1): yanıt continuation token'ı üst yorumun satırına gömülür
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

### ⚡ Benchmark (v1.2.1) — "benim PC'de nasıl çalışıyor?"
Aynı iş yükü (**arama sorgusu · video yorumları · kanal videoları**) TÜM hız
modlarında sırayla koşulur; her modun sonuç/sn'si canlı tabloda akar (en hızlı 🏆):
- **mod_1 temel** — tek zincir, gecikmesiz, parite UA
- **mod_2 gecikmeli** — 0,05 sn aralık (YouTube yumuşatma optimumu)
- **mod_3 çoklu** — 8 paralel zincir (kanal iş yükünde 8 paralel pencere bölgesi)
- **mod_4 parmak izli** — her istekte FARKLI gerçekçi tarayıcı kimliği
- **mod_5 pace'li** — 10 istek/sn tavanı + 403 duvar uykusu
- **mod_6 VPN'li** — **AI_TOOLS VPN zinciri otomatik**: (1) zaten açık yerel
  proxy (warp :1080 SOCKS5 / opera :18080 / hola :18086) bulunursa HİÇ
  dokunulmadan kullanılır; (2) `python opera_vpn.py serve` başlatılır (saf
  Python — Windows'ta da çalışır); (3) `python warp_vpn.py serve` (wireproxy
  SOCKS5 — wireproxy yoksa kendisi indirir, Windows asset desteği eklendi);
  (4) kurulu `warp-cli` istemcisi. IP önce/sonra kaydedilir; BİZİM
  başlattığımız süreç iş sonunda otomatik kapatılır, hazır olanına
  dokunulmaz. VPN kaynağı seçilebilir: auto (önerilen) / opera / warp /
  warp-cli / kapalı.
  **AI_TOOLS klasörü araması (v1.2.2)**: ipucu → `AI_TOOLS_DIR` ortamı → exe'nin
  tüm üst klasörleri → Masaüstü/İndirilenler/Belgeler/OneDrive (kendisi,
  `AI_TOOLS`, `AI_TOOLS-main`, `ai_tools` adlarıyla) → **tüm disklerde sığ
  tarama** (C:, D:, … + `Users/*/…` klasikleri). İpucu tırnaklı ya da sonunda
  eğik çizgili de olsa, `Net_VPN` dizinini ya da `opera_vpn.py` dosya yolunu
  da göstersen NORMALLEŞTİRİLİR. **Bulunan/girilen yol ayarlara yazılır —
  bir daha sorulmaz** (tarayıcı değişse de sunucudan gelir). Ölçümden önce
  hızlıca doğrulamak için **"🛰 VPN bağlantı testi" düğmesi**.
- **SOCKS5 + https (v1.2.2)**: ham OpenSSL çekirdeği (SslCore) artık
  `socks5://` proxy'lerle **https POST/GET** de yapıyor (RFC 1928 el
  sıkışması) — VPN arkasında arama/yorum/kanal/benchmark hepsi gerçekten
  çalışır (ölçüm: mod_6 arama 132 sonuç/20 sn warp SOCKS5 üzerinden, 0 hata).
- **mod_7 kombin** — parmak izi + çoklu zincir + pace hepsi birden
Her koşu `panel_jobs/benchmarks/bench_<zaman>.json` özetine kaydedilir;
"benchmark geçmişi" tablosu tüm koşuları hatırlar, özetler indirilebilir.
Duraklat/durdur her an; iş yükü ve mod seçimi serbest. Arka planda SOCKS5
proxy desteği httpx çekirdeğine eklendi (warp/wireproxy artık tüm araçlarla
`--proxy socks5://...` şeklinde çalışır).

### 💾 Otomatik kayıt / yükleme (v1.2.2)
- **Panel kapansa bile işler KAYBOLMAZ**: her işin durumu+sayaçları
  `panel_jobs/<iş>.meta.json`'a yazılır (çalışırken 3 sn'de bir + **her
  benchmark modu bitiminde** + bitişte — artık SON DURUM BELİRLENDİKTEN
  SONRA); panel yeniden açılınca TÜM işler İşler sekmesinde geri gelir
  (tamamlanan iş **tamamlandı** olarak, sayaçlar, süre donmuş hâlde ve
  "kaldığı yerden devam" yeteneğiyle). Satırlar yalnız işi görüntülerken
  diskten yüklenir (açılış hızlı kalır); **"sonuç" sütunu her koşulda
  gerçektir** — açılışta her `.jsonl` satır sayısı akışarak sayılır (meta
  bayat/bozuksa bile, v1.1'den kalma meta'sız işler dahil). İndirme
  işlerinde indirilen MB + çıktı dosyası + tam yolu da geri gelir.
  Eski işler (meta'sız) ilk satırdan türleri "koklanarak" geri gelir.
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
│   ├── yt_wrap_likes.cpp        # beğenenler sondajı — PANEL İÇİNDE (v1.2.2:
│   │                             CLI/stdout-yakalama kaldırıldı — Windows
│   │                             çökmesi bu yüzden oluyordu; HttpClient
│   │                             ile aynı 5 uç yoklanır)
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
- Transkript/künye, test edilmiş CLI araçlarının **birebir sarmalayıcısıdır**
  (mantık değişikliği sıfır; `main` makrosuyla yeniden adlandırılır; sonuç
  stdout yakalama ile alınır). Beğenenler sondajı v1.2.2'de panel-içi
  uygulamadır (Windows çökmesi giderildi).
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
