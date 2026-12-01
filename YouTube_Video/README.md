# YouTube_Video — künye + yorumlar + video/ses indirme

YouTube'un 2026'da halen **açık** uç noktalarını (`next` + CDN) kullanan üç araç:

| Araç | Ne yapar | Proxy gerekir mi?* |
|---|---|---|
| `youtube_data.py` | Başlık, açıklama, kanal (+ID/abone), tarih, görüntülenme, beğeni (+dislike), **TOPLAM YORUM SAYISI**, süre, **kapak fotoğrafı** | **Hayır** |
| `youtube_comments.py` **v2** | Yorumları çek: **"En Popüler" / "Son Yorumlar"** sıralaması, 20 yorum/istek sayfalama, yanıt (reply) çekme, hız/limit istatistikleri, **CHECKPOINT + KESİNTİSİZ DEVAM (delta + siçrama)** — kanıt: tek IP 100.004 yorum / 0 hata | **Hayır** |
| `youtube_download.py` | Video/ses indir: kalite seçimi, ses-only, MP3, birleştirme — 2026 n-challenge + GVS PO Token reçetesiyle | **Evet** (datacenter IP'de) |

\* "Proxy" = `Net_VPN/opera_vpn.py serve 18080 EU` gibi bir tünel ya da kendi
temiz IP'in. `next` uç noktası (künye + yorumlar) datacenter IP'de bile açıktır;
`player`/`watch`/`timedtext` uç noktaları kısıtlıdır.

## Hızlı başlangıç

```bash
# 1) Künye + kapak (proxy'siz, datacenter IP'de bile)
python3 youtube_data.py https://youtu.be/jNQXAC9IVRw --save-thumb kapak.jpg
python3 youtube_data.py iG9CE55wbtY --json

# 2) Yorumlar: 1000 tane, iki sıralama
python3 youtube_comments.py iG9CE55wbtY --sort top    --max 1000 --out populer.json
python3 youtube_comments.py iG9CE55wbtY --sort newest --max 1000 --out yeni.json
python3 youtube_comments.py dQw4w9WgXcQ --max 500 --delay 0.25 --stats   # 250ms ritmi
python3 youtube_comments.py jNQXAC9IVRw --replies 10 --max 50            # yanıtlar da

# 3) Video / ses indir
python3 youtube_download.py jNQXAC9IVRw --quality 360 --proxy http://127.0.0.1:18080
python3 youtube_download.py iG9CE55wbtY --quality 1080 --proxy http://127.0.0.1:18080
python3 youtube_download.py dQw4w9WgXcQ --audio-only --mp3 --proxy http://127.0.0.1:18080
```

## Yorum limitleri (2026-12-01 iki tur canlı ölçüm — TEST_RESULTS.md bölüm 9.3+9.7)

- **İstek başına 20 yorum** (sabit; `next` continuation).
- **SAYI/SAAT LİMİTİ YOK**: "150 istek / 3400 yorum" sadece testin durduğu
  yerdi. İkinci turda aynı IP'ten **≈ 5.400 istek / 103.000+ yorum / 0 hata /
  0 throttle / 0 boş sayfa** ölçüldü; 100.004 benzersiz yorum ~35 dakikada indi
  (son parçada 875 yorum/sn'ye kadar hızlandı). `--delay 0.25` yine de risk
  sigortasıdır: burst-paralel kullanımda yumuşak kısıt tetiklenirse 429'da
  üstel geri çekilme + checkpoint ile kayıpsız devam devreye girer.
- **Asıl sınır sıralamada**: `--sort top` ~1220 yorumda token'ı kendiliğinden
  kesiyor (61 sayfa × 20 — "popüler yorumlar penceresi", dinamik; dün 1219,
  bugün 1220/1227); `--sort newest` SİNİRSİZ (100K+ kanıtlandı). Derin arşiv
  için `newest` kullan.
- **Yarım kalan çekim = sorun değil**: `--checkpoint cekim.jsonl` ile her
  sayfa diske yazılır; `--resume` ile (1) arada gelen YENİ yorumlar delta ile
  toplanır, (2) kayıtlı derin token bilinen bölgeyi tek istekte atlar (token'lar
  idempotent konum imlecidir — 31 dk sonra bile aynı sayfayı döndürdüler),
  (3) derinden devam edilir. Ölü token sessizce 0 yorum döner → otomatik
  fallback. Kopya/boşluk yok: her yerde ID-dedup.
- TOPLAM yorum sayısı YouTube'un gösterdiği değerle gelir ("10M" gibi
  kısaltmalı); kesin sayı için tüm sayfaları çek (`--max 99999`) ya da
  [YouTube Data API](https://developers.google.com/youtube/v3) anahtarı kullan
  (videos.list → statistics.commentCount tam sayı verir).

### 100 bin yorum reçetesi (kanıtlanmış)

```bash
# tek seferde (~30 dk) veya parça parça — hepsi aynı komut kalıbı:
python3 youtube_comments.py VIDEO_ID --sort newest --max 100000 \
    --checkpoint cekim.jsonl --stats
# yarıda kaldıysa / yeni yorumlar gelmişse: AYNI komut + --resume
python3 youtube_comments.py VIDEO_ID --sort newest --max 100000 \
    --checkpoint cekim.jsonl --resume --stats
# çekiliş/analiz çıktısı:
python3 youtube_comments.py VIDEO_ID --sort newest --max 100000 \
    --checkpoint cekim.jsonl --resume --format csv --out cekilis.csv
```

## Video indirme — 2026 gerçekleri (hepsi canlı kanıtlı)

Google'ın 2026'daki üç katmanı ve çözümleri:

| Koruma | Belirti | Çözüm |
|---|---|---|
| `player` API bot engeli | `LOGIN_REQUIRED` (datacenter/WARP IP) | temiz IP ya da proxy (Opera VPN EU/AM çalıştı; WARP player'ı çoğunlukla reddediyor) |
| **n-challenge** (URL imzası) | biçim var, indirme `HTTP 403` | `yt-dlp --js-runtimes node --remote-components ejs:github` |
| **GVS PO Token** (HD/ses akışları için) | 240p/360p "tek dosya" (itag 18) iner, HD/ses-only 403 | bgutil-ytdlp-pot-provider sunucusu (aşağıda) + `po_token=android_vr.gvs+TOKEN` |

Kazanan reçete (araç bunları otomatik yapar):

1. `pip install yt-dlp` + sistemde `node` (JS çözücü için)
2. HD/ses-only isteniyorsa bir kez:
   ```bash
   git clone --depth 1 https://github.com/Brainicism/bgutil-ytdlp-pot-provider
   cd bgutil-ytdlp-pot-provider/server && npm ci && npx tsc
   node build/main.js          # localhost:4416'da PO Token sunucusu
   ```
3. `python3 youtube_download.py VIDEO --quality 1080 --proxy http://...`
   (araç: innertube → yt-dlp → piped zincirini dener; bgutil sunucusunu
   algılayıp token'ı `visitorData`'ya bağlı üretir ve yt-dlp'ye enikler)

Tek başına (aracsız) eşdeğer komutlar:

```bash
# 240p/360p tek dosya (token GEREKMEZ):
yt-dlp --proxy http://... --js-runtimes node --remote-components ejs:github \
       --extractor-args "youtube:player_client=mweb,android_vr" -f "best" URL

# HD + ses-only: innertube'dan visitorData al, bgutil /get_pot ile token üret,
# po_token + visitor_data argümanlarını geç (araç bunu otomatik yapar).
```

## Veri kaynakları

| Veri | Kaynak zinciri |
|---|---|
| Künye + toplam yorum | innertube `WEB next` → piped `/streams` (KESİN sayılar) → oembed |
| Beğeni (tam sayı) | piped (ör. 20.159.563); `next` yalnız kısaltma verir ("20M") |
| Yorumlar | innertube `WEB next` continuation (entity-payload modeli) |
| Kapak | `i.ytimg.com` CDN (proxy'siz): maxres → sd → hq → mq zinciri |
| Video akışları | innertube `player` (temiz IP) → yt-dlp+EJS+PO → piped |

## Ayrıca: transkript alternatifleri (bölüm 9'da canlı test edildi)

1. `youtube-transcript-api` paketi + `HTTPS_PROXY` (Opera tüneli) → **çalıştı**
2. Piped `/streams` → `subtitles[].url` (proxy CDN'li timedtext) → **çalıştı**
3. innertube `get_transcript` (WEB next panel token'ı) → **oynak** (çoğunlukla
   `Precondition check failed`; bir kez gerçek 300KB+ yanıt geldi)
4. `yt-dlp --write-auto-subs --js-runtimes node ...` → mekanizma çalışıyor,
   timedtext çekimi tükenmiş IP'lerde 429 veriyor (temiz IP'de çalışır)

## Çıkış kodları

`0` başarı · `2` kötü argüman · `3` video yok/özel · `4` veri/biçim yok ·
`5` ağ/indirme hatası · `6` bot engeli (player) — ayrıntılar her aracın `--help`'inde.

### Yanıt (reply) mimarisi (canlı ölçüm — TEST_RESULTS.md 9.8)

- Yanıtlar ana `p1..pN` saygılamasına **girmez**: her üst yorumun yanıtları
  **kendi zincirinde** gelir (ilk sayfa 10 yanıt, sonra 20/istek).
- Yanıt zincirinin devam token'ı `button.buttonRenderer.command` içindedir
  (ana zincirin `continuationEndpoint` yolunda değil).
- Ağaç 2 seviyedir: "yanıtın yanıtına" yazmak da aynı zincire düz yanıt olarak
  düşer. YouTube'un toplam sayısı yanıtları da içerir.
- `--replies N` maliyeti: her yanıtlı üst yorum 1+ istek (her 20 yanıt 1 istek).
  Ölçüm: 40 üst yorum → 2 ana istek + 88 yanıt isteği = 1.690 yanıt.
- Resume'da eski yanıtlar checkpoint'ten geri takılır (yeniden istek atılmaz);
  yarım kalan yanıt çekimleri `--replies-sweep` ile onarılır.
- Silinmiş yorumlar algoritmayı bozmaz (ID-tabanlı): ölü token → otomatik
  fallback, kayıp 0; silinen eski yorum DB'de yaşamaya devam eder.

## Arama: youtube_search.py v1.0.0 (bölüm 10'da canlı test edildi)

Innertube `/youtubei/v1/search` — anahtar/giriş/proxy GEREKMEZ, tek dosya, `curl`.

```bash
# ilk 100 sonucu (tum turler: video+shorts+kanal+playlist+kurs)
python3 youtube_search.py "python tutorial" --max 100 --stats

# sadece VIDEO, izlenme sirali, bu yil yuklenen, 4K
python3 youtube_search.py "doga belgeseli" --type video --sort views \
    --date year --features 4k --max 200 --format csv --out doga.csv

# kanallari bul (abone sayilariyla) / canli yayinlari yakala
python3 youtube_search.py "python egitim" --type channel --max 50
python3 youtube_search.py "haber" --type video --date hour --max 50
```

Filtreler tarayicidaki "Filtreler" menüsünün birebir protobuf karşılığı
(saf Python kodlayıcı; bilinen YouTube değerleriyle birebir doğrulandı):
`--type video|channel|playlist|movie|all` · `--date hour|today|week|month|year`
`--duration short|medium|long` · `--sort relevance|date|views|rating`
`--features hd,subtitles,live,4k,3d,cc,360,location,hdr,vr180,purchased`
`--lang tr --gl TR` (dil/ülke sonuçları etkiler) · `--delay --retries --proxy`

Sonuç başına: tür, ID, başlık, kanal(+ID), izlenme (metin+sayı), tarih,
süre (metin+saniye), canlı rozeti, açıklama kırıntısı, URL; kanallarda
abone sayısı+kullanıcı adı; playlist/kursta video sayısı. ID-dedup.

### Ölçülmüş sınırlar (TEST_RESULTS.md §10, hepsi canlı)

- **Sayfa ~20 sonuç** (11-20; bazı slotlar shorts rafı/kanal kartı)
- **Derinlik tavanı: ~34-40 sayfa → ~370-620 tekil sonuç, orada token**
  **kendiliğinden ölür.** Sorgu farkı etmiyor ("python tutorial", "müzik",
  "yemek tarifi", dar sorgu — hepsi 34-40 sayfada biter). YouTube arayüzü
  "10,8M sonuç" der ama WEB arama API'si ~500-600 penceresinin ötesini vermez.
- 429/hata: 400+ arama isteğinde 0 (yorum API'siyle aynı gün)
- Hız: ~0,6 sn/istek → 100 sonuç ≈ 3 sn, tam pencere (~600) ≈ 30 sn
- **Pencere genişletme**: her filtre kombinasyonu KENDİ penceresini açar
  (temel 565 · +type=video 428 · +date=year 523 · +duration=long 417...
  → aynı konuda filtreleri kombinleyerek ~4 pencere = ~2.000 sonuç toplanır)
