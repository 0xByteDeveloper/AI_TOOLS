# SKILL — YouTube_Transcript: YouTube Transkript Aracı (AI Ajan Talimatı)

Bu dosya, bir AI ajanına (GLM, Claude, GPT vb.) YouTube videolarının
**transkriptini (altyazısını) kod yazmadan** nasıl çıkaracağını öğretir.
Kullanıcı "bu videonun transkriptini çıkar" dediğinde araç sıfırdan
kodlanmamalı; bu skill uygulanır.

| Özellik | Değer |
|---|---|
| Araç dosyası | `youtube_transcript.py` (tek dosya, v1.1.0) |
| Bağımlılık | **Yok** — yalnızca Python 3.7+ (socks proxy için curl) |
| İndirme (ham) | https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/YouTube_Transcript/youtube_transcript.py |
| Depo | https://github.com/0xByteDeveloper/AI_TOOLS/tree/main/YouTube_Transcript |
| API | YouTube innertube + watch sayfası + Invidious + Piped (4 katman) |

## 1) Kurulum (tek komut)

```bash
curl -fsSL -o youtube_transcript.py https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/YouTube_Transcript/youtube_transcript.py
python3 youtube_transcript.py --help
```

## 2) Kullanıcı cümlesi -> komut sözlüğü

### "bu videonun transkriptini çıkar" / "ne diyor bu videoda"

```bash
python3 youtube_transcript.py "https://www.youtube.com/watch?v=VIDEO_ID"
```

URL biçimi önemli değildir: `watch?v=`, `youtu.be/`, `/shorts/`, `/embed/`,
`/live/` ve çıplak 11 karakterli ID'nin hepsi kabul edilir.

### "altyazılarını listele" / "hangi dillerde altyazı var"

```bash
python3 youtube_transcript.py VIDEO --list
```

### "Türkçe altyazıyı SRT olarak kaydet"

```bash
python3 youtube_transcript.py VIDEO --lang tr --format srt --out video.srt
```

### "İngilizce konuşuyor, Türkçe'ye çevir"

```bash
python3 youtube_transcript.py VIDEO --lang en --translate tr
```

(`--translate` YouTube'nın kendi otomatik çevirisini kullanır; yalnızca
youtube backend'lerinde çalışır.)

### "zaman damgalarıyla ver"

```bash
python3 youtube_transcript.py VIDEO --timestamps
# çıktı: [00:01:23.456 cümle cümle...
```

## 3) Çıktı biçimleri

| Format | Ne için |
|---|---|
| `--format text` (varsayılan) | LLM'e verilecek akıcı düz metin |
| `--format text --timestamps` | alıntıya zaman damgası gerekince |
| `--format srt` | video altyazısı olarak kullanılacaksa |
| `--format vtt` | web player / subtitle formatı |
| `--format json` | yapılandırılmış: meta + events (start_ms/dur_ms/text) |

`--json` bayrağı her komutta çalışır: `{"ok": true, ...}` döndürür —
script/ajan kullanımında tercih edin.

## 4) Backend zinciri ve bot engeli (ÖNEMLİ GERÇEKLER)

Araç sırayla dener: **web (watch sayfası) → innertube (ANDROID_VR →
TVHTML5 → ANDROID → IOS → WEB → MWEB — PoToken istemeyenler önce) →
Invidious instance'ları → Piped instance'ları.**

Parça listesi veren backend'ler ADAY olarak toplanır; birinin imzalı
altyazı URL'si boş dönerse (PoToken) zincirdeki SONRAKİ aday devreye girer.

**Canlı testlerle doğrulanmış gerçekler (2026-12-01, Alibaba HK datacenter
IP AS45102'den; tam rapor: ../TEST_RESULTS.md):**

| Durum | Sonuç |
|---|---|
| Datacenter IP (AWS/Azure/GCP/Alibaba...) | TÜM innertube istemcileri `LOGIN_REQUIRED` döner; watch sayfası HTTP 429 |
| Datacenter IP'den Invidious/Piped | instance'lar da 403/5xx döner (onlar da Cloudflare arkasında) |
| yt-dlp 2026.11.23 (aynı datacenter IP) | bot-blocked; hatta FR proxy arkasında bile "Sign in to confirm you're not a bot" |
| youtube-transcript-api 1.2.5 (aynı IP) | `IpBlocked`; FR proxy arkasında bile `RequestBlocked` |
| Bedava proxy (1419 örneklem, 2026-12-01) | 360'sı ayakta; **1 tanesi YouTube'ü geçti** (FR, AS5065, datacenter DEĞİL) → `--proxy` ile TAM BAŞARI (65 dil, EN/TR çıktılar) |
| Bedava proxy'nin kotası | ağır kullanımda timedtext uç noktası 429 yemeye başlar → aday zinciri sonraki backend'e düşer |
| Temiz/residential IP veya WARP | zincirin ilk adımı (web/innertube) genelde çalışır |

**Birebir çalışmış komut (canlı doğrulandı, 2026-12-01):**

```bash
python3 youtube_transcript.py iG9CE55wbtY \
  --proxy "http://KULLANICI:SIFRE@144.56.22.78:42000" \
  --lang tr --format srt --out ken_robinson_ted_tr.srt
# => 65 dil mevcut; 34 KB Türkçe SRT (manuel altyazı, zaman damgalı) üretti
```

### exit 6 (BOT ENGELİ) alınırsa — ajan aksiyon planı

```text
1. Kullanıcıya durumu açıkla: "YouTube bu sunucunun IP'sini bot sanıyor."
2. Çözüm sırası:
   a) Kullanıcı proxy verebilir → --proxy http://kullanici:sifre@sunucu:port
      veya --proxy socks5://127.0.0.1:1080 (WARP+wireproxy kuruluysa)
   b) Kullanıcının KENDİ makinesinde araç çalışır (residential IP temizdir) —
      komutu kullanıcıya ver.
   c) Cloudflare WARP kurulumu: AI_TOOLS/Net_VPN/VPN_GUIDE.md (wgcf + wireproxy)
3. Tekrar dene: python3 youtube_transcript.py VIDEO --proxy ...
```

## 5) Çıkış kodları ve aksiyonlar

| Exit | Anlam | Ajan aksiyonu |
|---|---|---|
| 0 | başarı | sonucu ver; `--format json` ile events'i al |
| 1 | genel hata | mesajı oku, tekrar dene |
| 2 | geçersiz argüman/URL | URL biçimini düzelt (watch, youtu.be, shorts...) |
| 3 | video yok / özel | ID'yi kontrol et; "özel video mu?" diye kullanıcıya sor |
| 4 | altyazı yok (veya istenen dil yok) | `--list` ile mevcut dilleri göster; dil belirtmeden tekrar dene |
| 5 | ağ hatası | birkaç saniye bekle, tekrar dene |
| 6 | **BOT ENGELİ** | yukarıdaki aksiyon planı (proxy / WARP / kullanıcının IP'si) |

## 6) Ajan davranış kuralları

- Kullanıcı dil belirtmediyse önce `--list` ÇALIŞTIRMA; doğrudan dene — araç
  manuel altyazıyı otomatik tercih eder.
- Dil istendi ama yoksa (exit 4): mevcut dilleri kullanıcıya sun ve
  "otomatik altyazı + YouTube çevirisi (`--translate tr`)" alternatifini öner.
- LLM özetleyecekse `--format text` (varsayılan) en verimlisidir; JSON'a gerek yok.
- Bir video birden çok oturumda çekilecekse sonucu dosyaya yaz (`--out`).
- Hız: zincirin ilk adımı saniyeler içinde döner; exit 6 alınırsa gereksiz
  5-10 deneme YAPMA — doğrudan proxy/WARP yoluna geç.
- Etik: transkriptleri yalnızca kullanıcının istediği videolar için çek;
  toplu/hacimli çekimde videolar arası bekleme koy.
