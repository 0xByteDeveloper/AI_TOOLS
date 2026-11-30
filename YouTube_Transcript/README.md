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

## Ajan kullanımı

Aynı klasördeki [`SKILL.md`](SKILL.md) bir AI ajana aracı öğretir.
