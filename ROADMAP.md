# ROADMAP — Sıradaki Araç Önerileri

Bu liste, mevcut araçlara (Cloud_Yandex, Cloud_Google, YouTube_Transcript,
Net_Stealth, Net_VPN) benzer felsefeyle eklenebilecek araç önerileridir:
tek dosya, sıfır bağımlılık, AI-dostu CLI, `SKILL.md` ile birlikte.
Tüm GitHub bağlantıları API ile doğrulandı (2026-11-30).

**Canlı test notu (2026-12-01):** mevcut araçların tamamı gerçek ortamda
denendi — sonuçlar ve "test etme yöntemi dersleri" için [TEST_RESULTS.md](TEST_RESULTS.md).

## TAMAMLANDI — GODMOD ENGINE (2026-12-06)

- ~~YouTube trend/tahmin motoru~~ **TAMAMLANDI** → [a/youtube_godmod](a/youtube_godmod/) +
  [cpp/youtube_godmod](cpp/youtube_godmod/) v1.0.0 + userpanel v1.6.0 🎯 Motor
  sekmesi. Sıfır AI/ML: Theil-Sen + MAD z + PAVA izotonik P tabloları + Δviews
  ölçümü. Kanıt: TEST_RESULTS §24 (Spearman 0.82, Δ-zemin 0.79, 2441 optimizasyon).

## Yüksek öncelik (bir AI ajanına en çok değer katanlar)

| # | Klasör önerisi | Ne yapar | Neden değerli | Başvuru |
|---|---|---|---|---|
| 1 | `Search_Meta` | Google engellerken anahtarsız web araması: SearXNG public instance'ları + DuckDuckGo HTML | Ajanın en sık ihtiyacı; API anahtarı yok, JSON çıkış | [searxng](https://github.com/searxng/searxng) (~40k), [ddgs](https://github.com/deedy5/ddgs) (~3.1k) |
| 2 | `Web_Reader` | URL → LLM dostu metin/markdown (ana içerik + metadata, reklam sil) | Her tıklı araştırma görevinde; readability + zero-dep | [trafilatura](https://github.com/adbar/trafilatura) (~7.3k), [markit-down](https://github.com/microsoft/markitdown) (~199k) |
| 3 | ~~`Media_Download`~~ **TAMAMLANDI** → `YouTube_Video/youtube_download.py` (2026-12-01) | video/ses indirme, kalite seçimi, ses-only/MP3 | yt-dlp EJS + bgutil GVS PO Token reçetesi otomatik (bölüm 9) | [yt-dlp](https://github.com/yt-dlp/yt-dlp) (~212k) |
| 4 | `Msg_Telegram` | Bot token ile mesaj/dosya gönder-al (kullanıcıya teslimat kanalı) | Ajan çıktılarını kullanıcıya/cihaza itmenin en basit yolu; API basit | [Telegram Bot API](https://core.telegram.org/bots/api) — zero-dep mümkün |
| 5 | `Archive_Wayback` | Wayback Machine'e kaydet / arşivden getir / ilk snapshot | Ölmüş/değişmiş sayfalar; kanıt saklama | [waybackpy](https://github.com/akamhy/waybackpy) (~0.6k) |

## Orta öncelik

| # | Klasör önerisi | Ne yapar | Başvuru |
|---|---|---|---|
| 6 | `Mail_Temp` | Geçici e-posta adresi + gelen kutusu okuma (kayıt akışları için) | mail.tm bedava API — zero-dep |
| 7 | ~~`Translate_Free`~~ **TAMAMLANDI** → [a/text_translate](a/text_translate/) + [cpp/text_translate](cpp/text_translate/) (v1.0.0) | Çeviri: Chrome motoru (gtx) anahtarsız + DeepL Free + MyMemory + LibreTranslate (self-host; genel örnekler 2026'da öldü) + Apertium — 15/15 + 10/10 canlı test | [TEST_RESULTS §23](TEST_RESULTS.md) |
| 8 | `Wiki_KB` | Wikipedia/MediaWiki arama + özet + madde getir | resmî API, anahtar yok |
| 9 | `Rates_Exchange` | Döviz + kripto fiyatları (exchangerate.host, CoinGecko bedava katman) | zero-dep, anahtar yok |
| 10 | `Code_GitHub` | PAT ile repo işlemleri: upload/commit/push/gist — bu repoya araç eklemeyi de otomatikleştirir | GitHub Contents API — zero-dep |
| 11 | `Convert_Pandoc` | docx/pdf/md dönüşümleri (pandoc + ffmpeg sarmalayıcı; ikisi de sistemde var) | pandoc, ffmpeg |
| 12 | `Data_QR` | QR üretimi (saf Python QR kodlayıcı yazılabilir, sıfır bağımlılık) | [python-qrcode](https://github.com/lincolnloop/python-qrcode) mantığı |

## Düşük öncelik / koşullu

| # | Klasör önerisi | Ne yapar | Not |
|---|---|---|---|
| 13 | `Data_Person` | Test için gerçekçi kişi/kimlik üretici | [faker](https://github.com/joke2k/faker) (~19.5k) mantığı; identity.py deneyimini paylaşır |
| 14 | `Net_Speedtest` | Bant genişliği ölçümü | [speedtest-cli](https://github.com/sivel/speedtest-cli) arşivlendi; Ookla resmî CLI var |
| 15 | `OCR_Image` | Resim → metin | tesseract gerekir (bağımlılık kırıyor; VLM API'lerle daha iyi) |
| 16 | `Scrape_Framework` | camoufox/patchright tabanlı gerçek-tarayıcı katmanı | Net_Stealth GUIDE.md'deki projeler; JS şart olan siteler |

## Yapım kuralları (mevcut repodan)

- Tek dosya `*.py`, yalnızca standart kütüphane (socks proxy gibi yerlerde curl'a düşülebilir).
- `SKILL.md` (ajan talimatı: cümle → komut sözlüğü, exit kodları, davranış kuralları) + `README.md` (insan dokümanı).
- `--json` her komutta; net exit kodları; hata mesajı çözüm önerisi içerir.
- Bot-engeli riski taşıyanlar `Net_Stealth` + `Net_VPN` ile birlikte çalışır (`--proxy`).
- Kimlik/çıktı dosyaları `.gitignore`'da (bkz. Cloud_Yandex).
