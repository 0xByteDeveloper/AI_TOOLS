# YouTube_Transcript

YouTube transkript (altyazı) aracı — tek dosya, sıfır bağımlılık, AI-dostu.

```bash
curl -fsSL -o youtube_transcript.py https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/YouTube_Transcript/youtube_transcript.py

python3 youtube_transcript.py https://youtu.be/VIDEO_ID            # düz metin
python3 youtube_transcript.py VIDEO_ID --list                      # diller
python3 youtube_transcript.py VIDEO_ID --lang tr --format srt --out t.srt
python3 youtube_transcript.py VIDEO_ID --lang en --translate tr    # çevir
```

## Ne yapar

- **Transkript**: düz metin / `--timestamps` / SRT / VTT / JSON
- **`--list`**: videodaki tüm altyazı parçaları (manuel / otomatik ayrımı ile)
- **`--lang xx`**: dil seçimi (başlangıç eşleşir: `tr` → `tr`, `tr-TR`)
- **`--translate xx`**: YouTube'nın otomatik çevirisi (tlang)
- **`--proxy http://|https://|socks5://`**: bot engeli asıl çözümü
- **4 katmanlı backend zinciri**: watch sayfası → innertube istemcileri
  (ANDROID→IOS→ANDROID_VR→WEB→MWEB) → Invidious instance'ları → Piped
  instance'ları. İlk başarılı olan kullanılır.
- **`--json`**: her komutta yapılandırılmış çıktı; net exit kodları

## Çıkış kodları

| 0 | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| başarı | genel | geçersiz URL | video yok | altyazı yok | ağ | **bot engeli** |

`exit 6` = YouTube IP'yi bot sanıyor (LOGIN_REQUIRED). Çözüm: `--proxy`
(residential/WARP en iyisi) — ayrıntı: `AI_TOOLS/Net_VPN/VPN_GUIDE.md`.

## Test

Mock sunuculu E2E bataryası: **23/23 geçti** (URL çözümleme, web/innertube/
invidious/piped backend'leri, SRT/VTT/JSON biçimleri, çeviri, dil seçimi,
hata yolları: exit 2/3/4/6, proxy plombası).

Canlı gerçek: datacenter IP'lerde (AWS/Azure/Alibaba...) YouTube innertube
istemcilerinin tümü LOGIN_REQUIRED döner; araç bu durumu exit 6 + çözüm
önerisiyle raporlar. Temiz IP'de zincirin ilk adımı çalışır.

## Gelişmiş

- `YT_BASE_URL` / `YT_INVIDIOUS_BASE` / `YT_PIPED_BASE` ortam değişkenleri:
  uç noktaları ez (test veya self-hosted instance).
- `--backend web|innertube|invidious|piped` ile tek katman zorlanabilir.

## Canlı test durumu (2026-12-01 — v1.1.0)

Alibaba HK datacenter IP'den (AS45102) birebir denendi; tam hikâye:
[`../TEST_RESULTS.md`](../TEST_RESULTS.md).

- Datacenter IP, proxysiz: tüm innertube istemcileri LOGIN_REQUIRED, watch
  429 → temiz exit 6 teşhisi. (yt-dlp ve youtube-transcript-api de aynı
  ortamda başarısız.)
- Bedava FR proxy ile (`--proxy`): **TAM BAŞARI** — 65 dil listelendi; TED
  videosundan EN düz metin (17.5 KB), EN zaman damgalı (23.5 KB), TR SRT
  (34.3 KB, manuel altyazı) üretildi; "Me at the zoo" ve Rick Astley de
  çekildi.
- Test sırasında 6 araç bug'ı bulundu ve düzeltildi (crash, eski istemci
  sürümleri, format=3 XML, PoToken için aday zinciri, 0-parça, invidious
  dil kodları). Mock suite: 23/23 PASS.

## Ajan kullanımı

Aynı klasördeki [`SKILL.md`](SKILL.md) bir AI ajana aracı öğretir.
