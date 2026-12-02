# YouTube_Video — künye + yorumlar + video/ses indirme

YouTube'un 2026'da halen **açık** uç noktalarını (`next` + `search` + CDN) kullanan beş araç (tam hız/limit ölçümleri: [BENCHMARK_yorumlar.md](BENCHMARK_yorumlar.md); hız kataloğu: [SPEEDMODS.md](SPEEDMODS.md) — MOD evrim çizelgesi `mod_1` ilk hal → `mod_8` arama hız modu + teknik kataloğu `speedmod_1`...`speedmod_N`):

| Araç | Ne yapar | Proxy gerekir mi?* |
|---|---|---|
| `youtube_data.py` | Başlık, açıklama, kanal (+ID/abone), tarih, görüntülenme, beğeni (+dislike), **TOPLAM YORUM SAYISI**, süre, **kapak fotoğrafı** | **Hayır** |
| `youtube_comments.py` **v2** | Yorumları çek: **"En Popüler" / "Son Yorumlar"** sıralaması, 20 yorum/istek sayfalama, yanıt (reply) çekme, hız/limit istatistikleri, **CHECKPOINT + KESİNTİSİZ DEVAM (delta + siçrama)**, `--proxy` — kanıt: tek IP 300.013 yorum / 0 hata | **Hayır** |
| `youtube_comments_fast.py` **v1.2** | Aynı iş, **5-20× daha hızlı**: keep-alive + çok thread + çok video + paralel yanıt zincirleri + `--pace`/`--wall-sleep` + **v1.2: `--author` yazar filtresi** (kullanıcının kanldaki tüm yorumları). Tek zincir 262/sn, 24 thread 5.434/sn | **Hayır** (proxy: youtube_comments.py) |: keep-alive kalıcı bağlantı + çok thread + çok video + paralel yanıt zincirleri + `--pace` (duvar-altı hız tavanı) + `--wall-sleep` (403 soğuma uykusu + aynı token'la devam). Tek zincir 262 yorum/sn, 24 thread = 5.434/sn; 15 video × 16 thread ile 661.392 yorum ~17,5 dk | **Hayır** (v1.1'de proxy yok — proxy için youtube_comments.py) |
| `youtube_search.py` **v1.0** | Arama: tüm türler, filtreler (tür/tarih/süre/sıralama/özellik), CSV/JSONL — tek zincir ~0,6 sn/istek | **Hayır** |
| `youtube_search_fast.py` **v1.2** | Aynı iş **ÇOK daha derin + hızlı**: pencere genişletme (`--expand single`=27, `pairs`=110, `triples`=311 pencere/sorgu) + çok sorgu + keep-alive + thread + `--pace`/`--wall-sleep` + **v1.2 POST-FILTER: `--min-len`/`--max-len`/`--min-views`/`--shorts-only`/`--no-shorts`**. Tek sorgu 613 → **13.055 tekil** (311 pencere); 5 sorgu = **40.462 / 3,3 dk**; `--stream-out` anında diske | **Hayır** |
| `youtube_channel_videos_fast.py` **v1.0** | **Kanalın TÜM videoları** (10K - 1M+): pencere katmanı (UU/UULF/UUSH/UULV playlist ~20K pencere, 100 video/istek, RASTGELE offset'li çok zincir) ∪ sekme katmanı (Videolar/Shorts/Canlı imleci sınırsız derinlik). TED **5.915 video/13 sn (%100)**; CNN pencere 19.775/27 sn; 1M+ kanal ≈ ~2 saat. Delik atlama + iki uçlu Videos yürüyüşü (Oldest çipi) | **Hayır** |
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

## Yorum limitleri (2026-12-01/02 üçü tur canlı ölçüm — TEST_RESULTS.md §9.3+9.7+§12)

- **İstek başına 20 yorum** (sabit; `next` continuation — WEB dışı client'lar
  yorum paneli bile vermiyor: WEB_REMIX/embedded/TV/creator ölçüldü, BENCHMARK §9).
- **Eşzamanlılık cezası yok — duvar SÜREKLİLİKTE:** 48 eşzamanlı keep-alive
  bağlantısıyla bile kısa süre 0 hata / 0 429; ama aynı IP'ten aynı gün
  ~60K+ istek + ~54 istek/sn sürekli tempo sonrası innertube `next`
  **HTTP 403** verdi (watch sayfası aynı anda 200 → uç nokta bazlı
  anti-abuse, IP geneli ban değil). Hafif tempo: 23K istek/2 gün = 0 hata.
  Erken uyarı sinyalleri: gecikme 0,08→0,14 sn, boş sayfalar, zincirlerin
  durması. Reçete: parça parça (100-150K) + parçalar arası 2-5 dk soğuma
  + checkpoint/resume; çok IP gerekirse `youtube_comments.py --proxy`.
- **Sıralama sınırı**: `--sort top` ~1238 yorumda token'ı kendiliğinden
  kesiyor ("popüler yorumlar penceresi", dinamik); `--sort newest` SİNİRSIZ
  (300K+ kanıtlandı). Derin arşiv için `newest` kullan.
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

### 100 bin yorum reçetesi (kanıtlanmış — iki seçenek)

```bash
# HIZLI (önerilen, ~6,4 dk): tek zincir keep-alive 262 yorum/sn
python3 youtube_comments_fast.py VIDEO_ID --max 100000 \
    --checkpoint cekim.jsonl --stats
# yarıda kaldıysa: AYNI komut + --resume
python3 youtube_comments_fast.py VIDEO_ID --max 100000 \
    --checkpoint cekim.jsonl --resume --stats

# YAVAŞ AMA EMİN (~35 dk, proxy + delta+siçrama resume'lı):
python3 youtube_comments.py VIDEO_ID --sort newest --max 100000 \
    --checkpoint cekim.jsonl --stats
python3 youtube_comments.py VIDEO_ID --sort newest --max 100000 \
    --checkpoint cekim.jsonl --resume --stats
# çekiliş/analiz çıktısı:
python3 youtube_comments.py VIDEO_ID --sort newest --max 100000 \
    --checkpoint cekim.jsonl --resume --format csv --out cekilis.csv
```

### 1M+ yorum reçetesi (paralel zincirler — dikkatli kullan)

```bash
# DUVARSIZ (önerilen, v1.1): --pace 32 tetiğin altında (sürdürülebilir
# ~54 istek/sn duvar tetikliyor) → ~640 yorum/sn sürekli, 1M ≈ 26 dk;
# yine de 403 gelirse --wall-sleep otomatik uyandırıp kaldığı token'dan
# sürdürür (token idempotent → aynı sayfa güvenli)
python3 youtube_comments_fast.py V1 V2 V3 ... --max 1000000 \
    --threads 16 --pace 32 --wall-sleep 1200 --wall-tries 6 \
    --checkpoint cekim.jsonl --stats
# yarıda kaldıysa: AYNI komut + --resume

# MAKSİMUM HIZLI (~10 dk teorik; 654K/17 dk kanıtlı — ama tek IP'de
# gün içi ağır tempo 403 duvarına çarpar, BENCHMARK §6):
python3 youtube_comments_fast.py V1 V2 V3 ... --max 1000000 \
    --threads 16 --checkpoint cekim.jsonl --stats
```

**Not:** UA/TLS parmak izi rotasyonu duvarı ATLATAMAZ (ölçüldü — BENCHMARK §8:
6 UA + curl TLS + başlık/client varyantları, hepsi aynı ~%30-50 rastgele
geçiş; sürekli yükte hepsi %0'a sertleşir). Duvar (IP × uç nokta) durum
bazlı; tek yol --pace ya da IP/proxy rotasyonu.

Zincir fiziği: bir videonun üst yorum sayfaları doğası gereği SERİDİR
(sayfa N+1'in token'ı sayfa N'den çıkar) → tek videoda benzersiz üst
yorum hızı tek zincirle sınırlı (~262/sn). Paralelliği şöyle açarsın:
(a) çok video (doğrusal), (b) newest+top (2 bağımsız kök), (c) `--replies`
(her üst yorumun yanıtları ayrı bağımsız zincir, ~10/istek). Aynı zinciri
çok thread'le baştan yürümek güvenli (token'lar idempotent) ama aynı veriyi
verir — yalnız stres testi için işe yarar.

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

## Kanalın TÜM videoları: youtube_channel_videos_fast.py v1.0.0 (mod_9 / speedmod_8 — TEST_RESULTS §18)

Bir kanala ait (10 bin - 1 milyon+) tüm videoları iki katmanla çeker:

```bash
# kanalın tüm videoları (pencere + sekmeler otomatik, --max ile sınırlanabilir)
python3 youtube_channel_videos_fast.py @TED --out ted.jsonl --stats

# sadece hızlı pencere (yeni ~20K, saniyeler sürer)
python3 youtube_channel_videos_fast.py https://youtube.com/@CNN --no-tabs

# derin geçmiş (sekmeler: videolar iki uçlu + shorts + canlı)
python3 youtube_channel_videos_fast.py @TEDx --tabs videos,shorts --max 100000
```

- **Pencere katmanı (speedmod_8 offset zanaati):** UU/UULF/UUSH/UULV
  playlist'leri `browse` ile 100 video/istek + RASTGELE offset → tek playlist
  N paralel zincire bölünür; ~20K item/playlist pencere; delikleri atlar
- **Sekme katmanı:** imleç sınırsız derinlik; Videos iki uçlu (Latest +
  Oldest çipi ortada buluşur), Shorts/Live paralel
- Ölçüm: **TED 5.915 video / 13 sn (%100)** · CNN pencere 19.775 / 27 sn ·
  TEDx 30K / 129 sn · Aaj Tak (787K): shorts 142 item/sn → **1M+ kanal ≈ ~2 saat**
- Çıktı: video_id, title, length_s, length, source (hangi yüzeyden geldi)

## Kanal/kullanıcı istihbaratı (TEST_RESULTS §19)

- **Kanalın öne çıkardığı (featured) kanallar:** `browse(channelId,
  params=b64({2:"channels"}))` — küratörlü liste (Lofi Girl: 5 alt kanal).
  TAM abonelik listesi YOK (gizli); **takipçi LİSTESİ de yok** (yalnız sayı)
- **Bir kullanıcının kanaldaki tüm yorumları:** mobildeki 'son 3 yorum'
  sheet'inin ucu kapalı → pratik yol: `youtube_comments_fast.py V1 V2 ...
  --author UC...` (v1.2 yazar filtresi; kanalın tüm videolarını
  youtube_channel_videos_fast.py ile listeleyip birlikte kullan)

## Arama FAST: youtube_search_fast.py v1.2.0 (mod_8 / speedmod_7-8 — TEST_RESULTS §15-16, §19)

Pencere genişletmenin OTOMATİK hali + paralellik: her (sorgu × filtre
kombinasyonu) bağımsız zincir, thread'ler pencere kuyruğunu eşzamanlı tarar.

```bash
# tek sorguyu 27 pencereye aç (~4,5K tekil, ~40 sn)
python3 youtube_search_fast.py "python tutorial" --expand single --stats

# 110 pencere (~10K tekil tek sorguda) — ~48 sn
python3 youtube_search_fast.py "python tutorial" --expand pairs \
    --threads 32 --out sonuc.jsonl --format jsonl --stats

# 5 sorgu × 110 pencere: 40.462 tekil / 3,3 dk — her sonuç ANINDA diske
python3 youtube_search_fast.py "python tutorial" "müzik" "yemek tarifi" \
    "haber" "spor" --expand pairs --threads 32 \
    --stream-out --out hepsi.jsonl --stats

# elle 3'lü+ çapraz pencere (pairs'te olmayan derinlik)
python3 youtube_search_fast.py "doga belgeseli" \
    --windows "type=video,date=year,duration=long" \
    --windows "type=video,date=year,sort=views" --threads 6 --stats

# v1.2 FILTER SETİ: type=video|channel|playlist|movie|shorts ·
#   duration=short|medium|long|under3|3to20 · sort=relevance|views|date|rating
#   (playlist+views sunucuda boş döner — SPEEDMODS Kapalı Kapılar 9)

# v1.2 POST-FILTER (2. yol): istediğimiz ARALIK — sonuçta length_s var
python3 youtube_search_fast.py "python tutorial" --expand pairs \
    --min-len 120 --max-len 1200 --min-views 100000 --stats   # 2-20dk, 100K+
python3 youtube_search_fast.py "müzik" --expand single \
    --shorts-only --shorts-max 60 --stats                      # sadece kısa


Ölçülmüş (tek IP, 2 çekirdek): 16 thr 114 · 32 thr **210** · 64 thr 247
tekil/sn sürekli (kutu tavanı ~50 istek/sn — darboğaz kendi CPU/GIL'imiz,
sunucu gecikmesi 1→64 thread'de sabit ~0,5-0,66 sn). **Duvar yok**: ~25K
istek/gün, 50,8 istek/sn sürekli tempo → 0 hata / 0 429 / 0 403
(`--pace`/`--wall-sleep` yine de savunmada hazır). keep-alive tek zinciri
hızlandırmıyor (arama darboğazı sunucu tarafı — SPEEDMODS Kapalı Kapılar 6);
hız ve derinlik PENCERE PARALELLİĞİNDEN gelir. Not: arka plan süreç katli
durumunda `--stream-out` veriyi kurtardı (16.019 tekil) — uzun koşularda
`--stream-out --out` reçete.
