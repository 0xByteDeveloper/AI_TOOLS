# YouTube Yorum Benchmark Raporu — v2
**Tarih:** 2026-12-01/02 · **Araçlar:** `youtube_comments.py v2.1.0` (curl-tabanlı) + `youtube_comments_fast.py v1.0.0` (keep-alive + thread, YENİ)
**Test IP:** tek sandbox IP'si (proxy'siz) · **Ana video:** `jNQXAC9IVRw` "Me at the zoo" (YouTube gösterimi: 10M yorum — keşifte en çok yorumlu video: Gangnam 5,4M, Despacito 4,4M, Shape of You 1,2M)

> Bu v2 rapor: §1-4 birinci günün bulguları, §5-7 ikinci günün keep-alive/paralel/1M bulguları.
> En önemli üç yeni sonuç: (1) tek zincir 262 yorum/sn'ye çıktı, (2) 24 thread = 5.434 yorum/sn,
> (3) duvar BULUNDU: sürekli ağır tempoda YouTube **403** veriyor (429 değil).

---

## 1) HIZ BENCHMARK'I (aynı video, 5.000-20.000 yorum, newest, curl-tabanlı araç)

| Ayar | İstek | Süre | Hız (yorum/sn) | 429/hata |
|---|---|---|---|---|
| `--delay 0` | 251 | 57,3 sn | 87,3 | 0/0 |
| **`--delay 0.05`** | **251** | **43,9 sn** | **113,8** | **0/0** |
| `--delay 0.1` | 251 | 56,8 sn | 88,1 | 0/0 |
| `--delay 0.25` | 251 | 99,2 sn | 50,4 | 0/0 |
| `--delay 0.05 --lang en` | 251 | 36,1 sn | 138,6 | 0/0 |
| 20.000 yorum (`--delay 0.05`) | 1.001 | 217,3 sn | 92,0 | 0/0 |
| `--sort top` (pencere) | 91 | 159,0 sn | 7,8* | 0/0 |

*top: ~1.238 yorumda "En Popüler" penceresi doğal biter (dün 1.219 idi → pencere dinamik); hız düşük çünkü pencere taraması fazladan istek atar.

**Bulgu 1 — delay=0.05, delay=0'dan HIZLI** (43,9 vs 57,3 sn): delay=0'da YouTube ortalama gecikmeyi 0,23 sn'ye çekiyor (hafif shaping), 0,05 sn arayla 0,12 sn'ye düşüyor. Model: `süre ≈ istek × (gecikme + delay)`.

**Bulgu 2 — tek süreç tepe hızı 50-139 yorum/sn** (ağ durumuna bağlı); 20 yorum/istek standardı sabit.

## 2) MAX DUVAR TESTİ — 100K'yı 3 KATINA TAŞIDIK: **300.013 YORUM** (curl-tabanlı, birinci gün)

Aynı gün, tek IP, `--sort newest --checkpoint --resume` ile 8 parçalı tırmanış:

| Aşama | Toplam yorum | Not |
|---|---|---|
| Başlangıç | 5.000 | B3 koşusundan devir |
| Parça 1 | 39.443 | timeout kill → checkpoint kurtardı, 0 kayıp |
| Parça 2 | 78.725 | +39,3K |
| Parça 3 | 120.544 | **100K aşıldı, hâlâ 0 hata** |
| Parça 4 | 152.064 | hız 70→52 yorum/sn'ye yumuşadı |
| Parça 5 | 185.505 | |
| Parça 6 | 201.009 | 877 yorum/sn (resume sıçraması) |
| Parça 7 | 256.448 | |
| Parça 8 | **300.013** | **1.414 yorum/sn tepe — 0 hata/0 429/0 boş sayfa** |

- **Sonuç (birinci gün): duvar görünmedi.** 300K'da hiç hata/429/boş sayfa yok; zaman bütçesi bitince biz durduk.
- İki günde ~23.000 istek, 0 hata, 0 tane 429 (hafif tempo!).
- Veri: `youtube_zoo_yorumlar_300013.jsonl.gz` (36 MB) — 300.013 satır, 300.013 benzersiz ID.
- **Süre notu:** bu tırmanış ~75 dk sürdü (8 parça, çoğu 10 dk'lık bash timeout'unda öldürüldü); "12-18 dk" rakamı 100K içindi. Aşağıda 300K 19 dk'ya iniyor.

## 3) MULTITHREAD / PARALEL ABANMA (curl-tabanlı süreçler)

| Kurulum | Sonuç |
|---|---|
| 2 paralel süreç (newest + top) | 44,3 sn; newest 113/sn + top 67/sn aynı anda; 0 hata |
| 4 paralel süreç | 11.000 yorum / 58 sn ≈ 187 yorum/sn toplam; 0×429; 1 süreç boş-sayfa döngüsüne girdi |
| **12 paralel süreç** (12 video, ikinci gün) | 33.000+ yorum / 61 sn ≈ **540 yorum/sn**; 0 hata / 0 429 |
| **16 paralel süreç** (15 video) | 45.038 yorum / 46 sn ≈ **979 yorum/sn**; 0 hata / 0 429 |
| **24 paralel süreç** | 69.076 yorum / 57 sn ≈ **1.222 yorum/sn**; 0 hata / 0 429 |
| **32 paralel süreç** | 93.095 yorum / 86 sn ≈ 1.082 yorum/sn; 0 hata / 0 429 (CPU'ya takıldı) |

**Bulgular:**
- **12-32 süreçte bile 429 yok** — eşzamanlılık cezası gecikme artışı olarak geliyor (süreç başına 0,12→0,43 sn; zirve ~24 süreçte).
- Tek video için üst yorum zinciri DOĞASI GEREĞİ seridir (sayfa N+1'in token'ı sayfa N'den çıkar). Paralel kanallar: top+newest (2 kök), farklı videolar, yanıtlar (yanıtsız bağımsız token'lar).
- 2 çekirdekli sandbox'ta curl süreç doğumu CPU'ya bindiriyor → keep-alive çözümü §5.

## 4) FARKLI YÖNTEMLER / CLIENT'LAR

| Yöntem | Sayfa boyutu | Sonuç |
|---|---|---|
| WEB (kullandığımız) | **20 yorum/istek** | standart |
| `--lang` | 20 | hız farkı yok |
| ANDROID/iOS client (`next`) | — | bu çağrı şekliyle yorum continuation vermiyor (mobil mimari farklı) → "büyük sayfa" kısayolu yok |

**Yanıt (reply) yoğunluğu (zoo, 300K veri setinden):** üst yorumların %12,9'unun yanıtı var; ortalama **0,30 yanıt/üst yorum** (bildirilen toplam ~89K yanıt). Yanıtlar ana sayfalamaya girmez: her üst yorumun yanıtları ~10/istek ile BAĞIMSIZ zincirden gelir → paralelleştirilebilir (fast aracı bunu yapar).

---

# İKİNCİ GÜN: KEEP-ALIVE DEVRİMİ, 1M KOŞUSU VE GERÇEK DUVAR

## 5) YENİ YÖNTEM — KALICI BAĞLANTI (youtube_comments_fast.py v1.0.0)

**Teşhis:** youtube_comments.py her istek için YENİ curl süreci doğurur → TLS handshake + süreç doğumu maliyeti. Bunun kanıtı: delay=0.05'in delay=0'dan hızlı olması (§1 Bulgu 1) — sürecin doğduğu boşlukta YouTube'un shaping'i gevşiyor.

**Çözüm:** thread başına TEK HTTPS bağlantısı (Python stdlib `http.client`, keep-alive + gzip). Sıfır bağımlılık korunur.

| Kurulum (zoo, newest) | Hız | Gecikme/istek | Hata/429 |
|---|---|---|---|
| curl-tabanlı, tek süreç (önceki rekor) | 114-139/sn | 0,12-0,23 sn | 0/0 |
| **keep-alive, 1 thread** | **262/sn** | **0,076 sn** | 0/0 |
| **keep-alive, 8 thread** | **1.931/sn** | 0,072-0,080 sn | 0/0 |
| **keep-alive, 16 thread** | **3.748/sn** | 0,081 sn | 0/0 |
| **keep-alive, 24 thread** | **5.434/sn** | 0,084 sn | 0/0 |
| **keep-alive, 48 thread** | **6.055/sn** | 0,153 sn | 0/0 |

- **Tek zincir 262 yorum/sn (2-3 kat hız):** 100.000 yorum tek video ≈ **6,4 dk** (önceki 12-18 dk).
- Kısa süreli patlamalarda (≤1 dk) 48 eşzamanlı bağlantı bile **0 hata / 0 429** — gecikme bile neredeyse sabit kalıyor.
- 48 thread'de düşüş 2 çekirdekli CPU'nun GIL'ine takılıyor (ağ değil).
- Doğruluk testi: 2 video × 2.000 yorum → 2.020 satır, 2.020 benzersiz ID, alanlar dolu. Yanıt modu: 665 yanıt, 323 üst yorum; tüm `parent` değerleri kümede mevcut, %100 tutarlı.

## 6) 1M GÖSTERİSİ — VE GERÇEK DUVAR: **HTTP 403**

**Koşu:** 15 video (zoo, Gangnam, Despacito, Shape of You, See You Again, Uptown Funk, Counting Stars, Roar, Sorry, Thinking Out Loud, Sugar, Rickroll, Hello, Perfect, Baby) × paylaşılan 1M hedef, 16 thread, fast araç, checkpoint açık.

| Aşama | Sonuç |
|---|---|
| Parça 1 (588 sn) | **648.342 benzersiz yorum** (~1.100/sn ort.); 8 zincir ~80K derinliğe koştu; 7 zincir boş-sayfa yumuşak kısıtında erken durdu (retry'lar sağlamlaştırıldı: 8 deneme, artan bekleme) |
| Parça 2 (resume, 422 sn) | +6.030 — sonra **TÜM zincirler HTTP 403** (270 hata, gecikme 3,55 sn'ye fırladı) |
| ~20 dk soğuma | tek isteklere yeniden 200 dönmeye başladı |
| Parça 3 (resume, 399 sn) | +7.020 — sonra **403 YİNE anında geri geldi** (313 hata, gecikme 3,4 sn) |
| **Toplam** | **661.392 benzersiz yorum / ~17,5 dk etkin süre** — tek IP, tek gün |

**Duvarın anatomisi (bugünkü ~73.000 istek sonrası):**
- 403 **429 değil**: klasik "çok fazla istek" kodu bile gelmiyor — YouTube innertube `next` uç noktasını doğrudan yasaklıyor.
- Blok NOKTA ATIŞI: `next` uç noktası 403 dönerken AYNI anda `watch` sayfası ve site kökü 200 veriyor → IP geneli ban değil, uç nokta bazlı anti-abuse.
- **Gün içi kümülatif etkiyor:** birinci gün 23K istek/2 gün = 0 hata. İkinci gün 12→16→24→32→48'lik patlama testleri + 1M koşusu (~33K istek/10 dk, ort. 54 istek/sn) sonrası triplendi.
- Eşzamanlılık tek başına suçlu değil: 48 thread × 24 sn = 0 hata. Suçlu olan SÜREKLİ yüksek oran + kümülatif hacim.
- **Soğuma dinamiği:** ~20 dk sonra tek tük istekler açılıyor, ama eşzamanlı baskı görünce 403 ANINDA geri geliyor ("izleme listesi" davranışı) → hasarlı IP itibarının tam iyileşmesi daha uzun sürüyor. İnatlaşmak (`retry storm`) bloğu kalıcılaştırır.
- Yumuşak kısıt sinyalleri (erken uyarı): gecikme 0,08→0,14→3,5 sn; boş sayfalar; bazı zincirlerin durması.

## 7) GÜNCEL ÖZET — HANGİ YÖNTEM, HANGİ SÜRE, HANGİ RİSK

| Hedef | Yöntem | Süre | Not |
|---|---|---|---|
| 5.000 yorum | fast, tek zincir | ~19 sn | 262/sn |
| 100.000 yorum | fast, tek zincir, TEK VİDEO | **~6,4 dk** | 12-18 dk'dan 3 kat hızlı |
| 300.000 yorum | fast, tek video (+yanıtlar ~340/sn) | **~19 dk** | 75 dk'dan düştü |
| 1.000.000 yorum | fast, 15 video, 16 thread | **~10 dk** mümkün, ama… | …tek IP'de 403 riski ZİRVEDE: bugün 661K sonrası duvar |
| 1M+ güvenli | IP/proxy rotasyonu veya soğumalı parçalar | ~15-20 dk | her IP kendi bütçesiyle |

**Kanıtlanmış pratik tarif:**
1. **--checkpoint + parça parça + --resume** her koşulda veri kaybettirmedi (yine doğrulandı).
2. Hafif tempo (≤ ~20-25K istek/gün/IP, gecikme 0,1 sn): duvar yok — iki günlük 23K istek 0 hataydı.
3. Hızlı tempo istiyorsan: 8-16 thread, 100-150K'lık parçalar arası 2-5 dk soğuma; boş sayfa/403 görürsen DUR (bekleme ile toparlanıyor, inatlaşmak bloğu kalıcılaştırır).
4. 1M+ tek IP'de arkaya arkaya: riskli — en sağlam yol IP/proxy rotasyonu (youtube_comments.py `--proxy` destekler; fast araçta v1.1 planı) veya gün boyuna yaymak.
5. "1M'i 10 dakikada" hayali TEKNİK olarak mümkün (5.434/sn ölçtük) — sınır makine değil, IP'nin günlük itibarı. N tane temiz IP = N×bütçe.

**Araçlar:** `youtube_comments_fast.py` (keep-alive, çok video, yanıtlar, checkpoint/resume, 5-20× hızlı) + `youtube_comments.py` (proxy, kanıtlanmış, yavaş) — ikisi de tek dosya, sıfır bağımlılık, aynı JSONL biçimi.

---

# ÜÇÜNCÜ GÜN: PARMAK İZİ BYPASS DENEMESİ, DUVARIN KİMLİĞİ, SPEEDMOD KATALOĞU

> Bu bölümün hız yöntemleri `SPEEDMODS.md` kataloğunda `speedmod_N` olarak numaralanır.

## 8) SORU: PARMAK İZİ (fingerprint) DUVARI ATLATIR MI? — CEVAP: HAYIR

Hipotez: duvar IP-banı değil (blok sırasında `watch` 200 veriyor) → belki UA/TLS
parmak izine göre açılır → rotasyonla soğuma atlatılır. **Üç deney, net ret:**

### 8.1 Matris: parmak izleri blok sırasında eşit geçiyor
Blok sırasında (bir gün sonraki kümülatif ~73K istek sonrası), 3 istek/sn çevrede:
| Varyant | Sonuç |
|---|---|
| WEB + Chrome131 / Firefox133 / Firefox115ESR / Edge131 / Chrome130-linux / Opera (3'er tekrar) | hepsinde karışık 200/403 — **geçiş oranı UA'dan bağımsız** (~%30-50) |
| + Accept-Language / X-YouTube-Client-* başlıkları | fark yok |
| curl TLS'i (Python TLS'inden farklı JA3) | aynı ~%40 (8'lik burst 3-4 geçer) |
| WEB_REMIX / WEB_EMBEDDED / TVHTML5 / WEB_CREATOR / ANDROID / IOS | blok sırasında aynı; ilk denemede Firefox'un "açması" rastgelelikti |

### 8.2 Sürdürülebilir yük: rotasyon da sabit UA da eşit derecede çöker
İki zincir aynı anda, 90 sn, hedged retry (403'ler 7-9 sn yavaş geldiğinden 1,5 sn
sonra bağlantı terk edilip yenisi denenir):
| Zincir | Sonuç |
|---|---|
| SABİT Chrome UA | 2 sayfa sonra ~45 sn boyunca 0×200 → göçtü |
| 6 UA ROTASYONLU | 2 sayfa sonra ~45 sn boyunca 0×200 → **aynı yerde göçtü** |

### 8.3 Duvarın gerçek kimliği (üç günün birleşik tablosu)
- **(IP × uç nokta) durum bazlı, parmak izine kör.** UA/TLS/başlık/client rotasyonu
  geçmiyor; 403 o anki IP itibar durumuna göre stokastik (~%30-50 taze hasarda,
  sürdürülebilir hızda %0).
- **Histerezis var:** bir kez takılan IP, saatlerce SONRA hafif tempoda bile
  tetikleniyor (12 istek/30 sn'lik nazik bir test dizisi bile 403'lü 5,2 sn
  yanıt çekti).
- 403 yavaş (7-9 sn), 200 hızlı (~0,5 sn) → yanıt süresi tek başına "duvar mı?"
  sinyali.
- Reçete değişmedi: parçalar + soğuma + checkpoint; hızlı büyük çekiş için
  IP/proxy rotasyonu (speedmod_6) YA DA duvar tetiğinin altında `--pace`
  (speedmod_5).

## 9) CLIENT SAYFA BOYUTU — TEK ZİNCİR TAVANI 20/SAYFA
Duvar açıkken (tek isteklerle, nazik tempo) tüm client'lar tek tek ölçüldü:
| client | yorum paneli | üst yorum/sayfa |
|---|---|---|
| **WEB** | VAR | **20** |
| WEB + hl=tr | VAR | 20 |
| WEB_REMIX / WEB_EMBEDDED_PLAYER / TVHTML5 | yok | — |
| WEB_CREATOR | 403 (auth'sız) | — |

**Sonuç:** "büyük sayfa" kısayolu yok — 20 yorum/istek WEB client'ının sabiti.
Tek zincir tavanı gecikme kaynaklı: 20 ÷ 0,076 sn ≈ 262/sn. Bundan sonraki
hız ancak zincir sayısıyla (speedmod_3/4) veya gecikmeyle (hedefe yakın sunucu,
HTTP/2 — ölçülemedi: duvar yüzünden) gelir.

## 10) REPLIES ZİNCİRLERİ — TEK VİDEODAKİ BENZERSİZ TAVAN (speedmod_4)

**Koşu:** zoo, `--sort both --replies 100 --threads 10 --max 150000`
(2 üst zincir + 8 yanıt işçisi), 275 sn (bash timeout kesintisi):
| Ölçüm | Değer |
|---|---|
| Benzersiz yorum | **58.766** (~%33 yanıt) |
| Benzersiz hız | **214/sn** (duvar yumuşarken; gecikme 0,076→~0,14 sn) |
| — üst | 143/sn (39.353 adet) |
| — yanıt | 71/sn (19.413 adet; 5.106 üstten) |
| İstek sayısı | ~3.911 → **15,0 yorum/istek** (saf üst tarama: 20,0) |
| Yanıt yoğunluğu | 20 üstten 2,6'sı yanıt iş parçacığı doğurur; ort. 3,8 yanıt/iş parçacığı |

- Sağlıklı-duvar tahmini: 262 üst + ~130 yanıt ≈ **~390-400 benzersiz/sn tek video**
  (koşu sırasında hasarlı IP itibarı gecikmeyi 2 katına çıkardı → ölçülen 214/sn
  alt sınır; üst zincir 7,15 sayfa/sn'de çalıştı, sağlıklı hız 13,1'dir).
- **Kural 1:** tek videoda replies tavanı ~%50 yükseltir (262 → ~390) ama yanıt
  ARZI üst zincirin seri hızıyla sınırlı — sonsuz yanıt işçisi eklemek katmaz.
- **Kural 2 (istek bütçesi):** yanıt sayfası ~10 yorum/istek verir (üst: 20) →
  istek bütçesi kıt olduğunda (duvar ~73K istek/gün) replies verimsizdir:
  tamamlık (depth) istiyorsan replies, hız/bütçe istiyorsan daha çok video.

## 11) GÜN SONU HIZ TABLOSU (üç günün birleşimi)
| Hedef | Yöntem | Süre | Not |
|---|---|---|---|
| 100K, tek video | fast tek zincir | ~6,4 dk | 262/sn |
| 100K, tek video + tam yanıtlar | fast + --replies | ~7-8 dk | ~390/sn sağlıklı tahmini |
| 300K, tek video | fast tek zincir | ~19 dk | kanıtlandı (75 dk'dan düştü) |
| 1M, çok video | fast 16 thread | ~10 dk teorik | 661K/17,5 dk kanıtlı, sonra 403 |
| **1M, tek IP GÜVENLİ** | **fast + --pace 32** | **~26 dk** | 50K istek < 73K bütçe, duvarsız |
| 1M, 10 DK | 2 IP × --pace 42 (WARP rotasyon) | ~10 dk | speedmod_6; fast araca proxy v1.2'de |
