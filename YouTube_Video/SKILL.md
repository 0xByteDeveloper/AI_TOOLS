---
ad: YouTube_Video
aciklama: >-
  YouTube künye (başlık, açıklama, kanal, tarih, beğeni, görüntülenme, TOPLAM
  YORUM SAYISI, kapak) + yorum çekme ("En Popüler"/"Son Yorumlar", sayfalama,
  yanıtlar, CHECKPOINT + KESİNTİSİZ DEVAM — delta + siçrama, 100K+ kanıtlı) +
  FAST yorum çekme (keep-alive + çok thread + çok video: tek zincir 262 yorum/sn,
  24 thread 5.434/sn — 654K yorum/17 dk kanıtlı) + video/ses indirme (2026
  n-challenge + GVS PO Token reçetesi).
  Tek dosya, sıfır bağımlılık (indirme yt-dlp/node varsa onları kullanır).
sürüm: 2.1.0
---

# SKILL — YouTube_Video (ajan talimatı)

## Ne zaman kullan

- Kullanıcı bir YouTube videosunun **künyesini** (başlık, açıklama, kanal, tarih,
  beğeni, görüntülenme, yorum sayısı, kapak fotoğrafı) istiyorsa → `youtube_data.py`
- **Yorumları** istiyorsa (hangi sıralama, kaç tane) → `youtube_comments.py`;
  10K+ yorum veya birden çok video veya hız önemliyse → `youtube_comments_fast.py`
- **Video/ses dosyası** indirmek istiyorsa → `youtube_download.py`

## Kurulum (sıfır bağımlılık; indirme için ekler)

```bash
# künye + yorumlar: sadece python3 (curl sistemde var yeter)
python3 youtube_data.py jNQXAC9IVRw

# indirme ekleri (yalnız youtube_download.py için):
pip install yt-dlp                                   # n-challenge için
# node da gerekli (EJS çözücü): apt/https ile kur
# HD + ses-only için (bir kez): bgutil PO token sunucusu
git clone --depth 1 https://github.com/Brainicism/bgutil-ytdlp-pot-provider
cd bgutil-ytdlp-pot-provider/server && npm ci && npx tsc
node build/main.js &        # localhost:4416
```

## Komut desenleri

### 1) Künye (+ kapak, + tam sayılar)

```bash
python3 youtube_data.py <URL|ID>                       # okunur tablo
python3 youtube_data.py <ID> --json                    # yapılandırılmış (açıklama tam)
python3 youtube_data.py <ID> --save-thumb kapak.jpg    # maxres→sd→hq zinciri
python3 youtube_data.py <ID> --lang tr                  # Türkçe tarih/sayı biçimi
```

- Beğeni/görüntülenme piped kaynağından TAM SAYI gelir; piped ölmüşse `next`
  kaynağı kısaltmalı verir ("20M") — çıktıda kaynak etiketiyle ayrıştırılır.
- TOPLAM YORUM SAYISI YouTube arayüzündeki gibi kısaltmalıdır ("10M");
  kesin sayı gerekiyorsa yorumları uçuna kadar çek ya da Data API anahtarı iste.

### 2) Yorumlar (v2.0.0 — checkpoint + resume)

```bash
python3 youtube_comments.py <ID> --sort top    --max 1000 --out p.json  # En Popüler
python3 youtube_comments.py <ID> --sort newest --max 1000 --out n.json  # Son Yorumlar
python3 youtube_comments.py <ID> --max 500 --delay 0.25 --stats          # 250ms ritim
python3 youtube_comments.py <ID> --replies 10 --max 50                   # yanıtlar dahil
python3 youtube_comments.py <ID> --format csv --out y.csv               # csv|json|jsonl|txt

# ÇOK BÜYÜK ÇEKİMLER (çekiliş/analiz, 100K+ KANITLANMIŞ) — checkpoint'li:
python3 youtube_comments.py <ID> --sort newest --max 100000 \
    --checkpoint cekim.jsonl --stats
# yarım kaldıysa / arada yeni yorumlar geldiyse: AYNI komut + --resume
python3 youtube_comments.py <ID> --sort newest --max 100000 \
    --checkpoint cekim.jsonl --resume --stats
```

- İstek başına **20 yorum**; `--max` kadar sayfalar. `--stats` ile hız/throttle raporu.
- `--sort top` ~1220 yorumda token'ı kendiliğinden keser (61 sayfa × 20,
  "popüler penceresi"); `--sort newest` SİNİRSIZ — derin arşiv için newest.
- **Limit gerçekliği (2026-12-02/03)**: hafif tempo (≈23K istek/2 gün) = 0 hata;
  48 eşzamanlı kısa patlama = 0 hata; ama sürekli ağır tempo (~54 istek/sn
  sürekli, ~60K+/gün kümülatif) sonrası innertube `next` **HTTP 403** verdi
  (watch sayfası 200 kaldı → uç nokta bazlı anti-abuse). Reçete: 100-150K'lık
  parçalar + 2-5 dk soğuma + checkpoint/resume; çok IP gerekirse
  `youtube_comments.py --proxy`.
- **--resume algoritması**: (1) taze p1'den yürüyüp son checkpoint'ten sonra
  gelen YENİ yorumları topla (delta), (2) kayıtlı derin token ile bilinen
  bölgeyi tek istekte atla (token'lar idempotent konum imlecidir — 31 dk sonra
  bile aynı sayfa), (3) kaldığın yerden sürdür. Ölü token sessizce 0 yorum
  döner → otomatik fallback. Her yerde ID-dedup → kopya/boşluk imkânsız.
- Checkpoint dosyaları: `cekim.jsonl` (yorumlar, satır satır) + `cekim.jsonl.state`
  (imleç: son token, sınır ID'si, sayaçlar — atomik yazılır).
- Yorum alanları: `id, text, author, author_channel_id, published (göreli),
  likes, replies (sayı), verified, is_creator, replies_data (--replies ile metinleri)`.
- `next` uç noktası datacenter IP'de bile açıktır: yorumlar için proxy ŞART DEĞİL.

### 2b) FAST yorumlar (v1.1.0 — keep-alive + çok thread; 10K+ için ÖNERİLEN)

```bash
# tek video, tek zincir: 100K ≈ 6,4 dk (262 yorum/sn)
python3 youtube_comments_fast.py <ID> --max 100000 --checkpoint c.jsonl --stats
# yarım kaldıysa: AYNI komut + --resume
python3 youtube_comments_fast.py <ID> --max 100000 --checkpoint c.jsonl --resume --stats

# 1M+ DUVARSIZ (v1.1): --pace 32 ile tetiğin altında (~640 yorum/sn sürekli,
# 1M ≈ 26 dk, tek IP, tek gün); 403 gelirse --wall-sleep uykudan sonra
# kaldığı token'dan devam eder (token idempotent → aynı sayfa güvenli)
python3 youtube_comments_fast.py ID1 ID2 ID3 ... --max 1000000 \
    --threads 16 --pace 32 --wall-sleep 1200 --wall-tries 6 \
    --checkpoint c.jsonl --stats

# ÇOK VİDEO MAKSİMUM HIZ (≈10 dk teorik; tek IP'de gün içi ağır tempo
# 403 duvarını tetikler — BENCHMARK §6-8)
python3 youtube_comments_fast.py ID1 ID2 ID3 ... --max 1000000 \
    --threads 16 --checkpoint c.jsonl --stats

# yanıtlar dahil (yanıt zincirleri paralel akar; parent alanıyla üstüne bağlanır)
python3 youtube_comments_fast.py <ID> --max 50000 --replies 20 --threads 12 \
    --checkpoint c.jsonl
```

- Çıktı biçimi `youtube_comments.py` ile aynı (+ çok videoda `video` alanı,
  yanıtlarda `parent`); `--format jsonl|json|csv|txt --out dosya`.
- Zincir fiziği: tek videonun üst yorum zinciri doğası gereği SERİDİR (sayfa
  N+1'in token'ı sayfa N'den çıkar) → tek videoda benzersiz üst yorum hızı
  ~262/sn tavan. Paralelliği açan: çok video, newest+top (2 kök), --replies.
- 403/boş sayfa görürsen DUR ve soğuma ver; inatlaşmak bloğu kalıcılaştırır.
- **Parmak izi rotasyonu duvarı atlatamaz** (ölçüldü: 6 UA + curl TLS + client
  varyantları — BENCHMARK §8). Duvar (IP × uç nokta) durum bazlı: tek çare
  `--pace` (altında kal) veya IP/proxy rotasyonu.
- Hız kataloğu: `SPEEDMODS.md` — MOD evrim çizelgesi (`mod_1` ilk hal 87/sn →
  `mod_7` IP rotasyonu; her mod bir commit'e eşleşir) + teknik kataloğu
  (`speedmod_1`...N).

### 3) İndirme

```bash
python3 youtube_download.py <ID> --list-formats
python3 youtube_download.py <ID> --quality 360  --proxy http://127.0.0.1:18080
python3 youtube_download.py <ID> --quality 1080 --proxy http://127.0.0.1:18080  # token dansı otomatik
python3 youtube_download.py <ID> --audio-only --mp3 --proxy http://127.0.0.1:18080
```

- **Proxy kuralı**: datacenter IP'de `player` engelli → Opera VPN EU/AM
  (`Net_VPN/opera_vpn.py serve 18080 EU`) veya WARP/temiz IP kullan.
- Kalite kuralı: `--quality 240|360` token GEREKMEZ (tek dosya, itag 18);
  `720|1080|best` + `--audio-only` için bgutil sunucusu (--pot-server) çalışır
  olmalı, araç token'ı kendisi üretip yt-dlp'ye enikler.
- WARP çıkışı `player`'ı çoğunlukla reddeder; Opera EU/AM geçti (canlı kanıt).

## Hata teşhisi (exit kodları)

| Kod | Anlamı | Yapılacak |
|---|---|---|
| 6 | player bot engeli | `--proxy` ver (Opera EU önerilir); `youtube_comments.py`/`youtube_data.py` zaten proxy'siz çalışır |
| 4 | veri yok (yorumlar kapalı / kalite yok) | `--list-formats` ile bak; yorumlar için videoya açılmış mı kontrol et |
| 5 | ağ/indirme | `--verbose`; timedtext 429 ise IP tükenmiştir → proxy değiştir |
| 3 | video özel/silinmiş | başka kaynak yok, kullanıcıya bildir |

## Bilinmesi gereken 2026 gerçeği

Google üç koruma katmanı kullandı: (1) `player`'ı datacenter IP'lerine kapatır,
(2) akış URL'lerinde **n-challenge** imzası ister (yt-dlp + node EJS çözer),
(3) HD/ses akışları için **GVS PO Token** ister (bgutil sunucusu üretir).
`next` (künye+yorumlar) ve `i.ytimg.com` (kapak) açık kaldı — araçların
sıralaması bu gerçeğe göre tasarlandı. Ayrıntılı canlı kanıt: TEST_RESULTS.md bölüm 9.

### Yanıtlar (--replies) — mimari notlar

- Yanıtlar ana saygılamaya girmez: her üst yorumun yanıtları kendi zincirinde
  (ilk sayfa 10, sonra 20 yanıt/istek; token `button.buttonRenderer.command` içinde).
- `--replies N` + `--checkpoint`: yanıtlar `parent` alanıyla ayrı JSONL satırları;
  `--resume` onları geri takar (istek atmadan). Yarım kalanlar: `--replies-sweep`.
- Silinme dayanıklılığı: ID-tabanlı algoritma; ölü/sabote token testinde 0 kayıp
  ("siçrama: ESKİMİŞ" → otomatik doğal yürüyüş devamı).

## Arama sonuçları — youtube_search.py v1.0.0

- Anahtar/giriş gereksiz, `next` gibi her IP'de açık: `/youtubei/v1/search`.
- Çekim: `python3 youtube_search.py "sorgu" [--type video] [--sort views]
  [--date year] [--features 4k,hd] [--max N] [--format csv] [--out f]`
- Filtreler = tarayıcı Filtreler menüsü (protobuf params, saf Python üretir).
- **Derinlik tavanı (canlı):** sorgu ne olursa olsun ~34-40 sayfa /
  ~370-620 tekil sonuçta continuation token kendiliğinden ölür; "10M sonuç"
  gösterimi aldatıcıdır. Daha fazlası için filtre kombinasyonları
  (type/date/duration/sort her biri ayrı ~500-600'lük pencere açar)
  veya sorgu varyasyonları (sen/çeviriler, yazım çeşitleri) kullan.
- Çıktı alanları: kind/id/title/author/channel_id/views(+sayı)/published/
  length(+sn)/live/badges/snippet/url (+kanalda subscribers+handle,
  playlist/kursta video_count). json|jsonl|csv|txt.
- Hız ~20-34 sonuç/sn; 429 hiçbir ölçümde görülmedi.

## Kanalın tüm videoları — youtube_channel_videos_fast.py v1.0.0 (mod_9 / speedmod_8)

Bir kanalın (10K-1M+ video) TÜM videolarını çeker; pencere katmanı
(UU/UULF/UUSH/UULV playlist browse 100 video/istek + offset zanaati ile
N paralel zincir, ~20K pencere) ∪ sekme katmanı (imleç sınırsız derinlik,
Videos iki uçlu: Latest + Oldest çipi). TED 5.915/13 sn (%100); 1M+ ≈ ~2 saat.

```bash
python3 youtube_channel_videos_fast.py @KANAL --out v.jsonl --stats
python3 youtube_channel_videos_fast.py @KANAL --no-tabs        # hızlı pencere
python3 youtube_channel_videos_fast.py @KANAL --tabs videos,shorts --max 50000
```

## Arama FAST v1.2 — filtreler + post-filter

- Sunucu filtreleri: type=video|channel|playlist|movie|shorts ·
  duration=short|medium|long|under3|3to20 · sort=relevance|views|date|rating
  (playlist+views boş döner)
- POST-FILTER (istediğimiz aralık): --min-len/--max-len SN ·
  --min-views/--max-views · --shorts-only/--no-shorts --shorts-max SN
- Yorumlarda yazar filtresi: youtube_comments_fast.py --author UC...|isim

## Arama FAST — youtube_search_fast.py v1.1.0 (mod_8 / speedmod_7)

- Derin pencere + paralel: `python3 youtube_search_fast.py "s1" "s2" ...
  --expand single|pairs|triples --threads 32 [--procs 2] [--per-window N]
  [--pace R] [--wall-sleep S] [--stream-out --out f.jsonl]`
- Pencere genişletme: `--expand single` = 27, `pairs` = 110, `triples` = 311
  pencere/sorgu; `--windows "type=video,date=year,duration=long"` ile 3'lü+
  çaprazlar. Her pencere ~600-650 tekil kendi penceresini açar; ID-dedup
  birleştirir.
- Ölçüm (tek IP): tek sorgu 613 → 10.072 (110 pencere) → **13.055 tekil
  (311 pencere, 21×)**; 5 sorgu = 40.462 / 3,3 dk; ~210-250 tekil/sn sürekli
  (yeni pencerelerde); duvar yok (25K+ istek 0×403).
- `--procs N` (v1.1.0): çok süreç — her süreç kendi GIL'i + zincirleri;
  pencere kovaları round-robin, küresel stop/pace paylaşımlı, sonuç dedup'la
  birleşir, stream-out kill'e dayanıklı. BU 2-vCPU kutuda kazanç YOK
  (45,1 vs 45,6 istek/sn — tavan Python-dışı: utime 8,4 ms/istek, bant 84 MB/s,
  cgroup sınırsız); gerçek çok çekirdekli kutuda procs=çekirdek dene.
- keep-alive tek zincir hızlandırmaz (arama darboğazı sunucu tarafı);
  hız/derinlik pencere paralelliğinden gelir. Uzun koşularda `--stream-out`.

## Beğenenler (liker) listesi — KAPALI KAPI — youtube_likes_probe.py

- Kullanıcı sorusu "videoyu kimler beğendi?" → YANIT: HAYIR (ölçümlü,
  TEST_RESULTS §17): `next` yanıtı 36-37 like düğümü taşır (likeCountEntity,
  likeButtonViewModel, likeEndpoint...) ve HİÇBİRİNDE kimlik (author/
  channelId/username) yok; `player`'da like alanı yok; `like/like` YAZMA ucu
  oturum ister (401); Data API de yalnız sayı verir.
- `python3 youtube_likes_probe.py VIDEO_ID [--json kanit.json]` — sözdizimi
  kanıtı toplar (like düğüm sayısı, sayı metni, uç HTTP'leri).
- Alternatifler: beğeni SAYISI → `youtube_data.py`; kamuya açık tek kimlik
  izdüşümü YORUMCULAR → `youtube_comments*.py`.
