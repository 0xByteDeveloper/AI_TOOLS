# SKILL.md — YouTube Panel (C++ sunucu + HTML UI)

## Ne zaman kullan

- Kullanıcı **görsel panel** ile YouTube verisi çekmek isterse (CLI değil).
- Kullanıcı şunları isterse: arama (filtreli/manuel filtreli/akıllı görünüm
  filtreli, kart görünümü), video künyesi (beğeni dahil), transkript, yorumlar
  (duraklat/durdur/kaldığı yerden devam + 💬 tıklayınca tek tıkla yanıt
  çekme), kanal videoları, video/ses indirme, proxy/fingerprint kombinasyonu,
  IP kontrolü, hız benchmark'u (7 mod, otomatik VPN/parmak izi).

## Kurulum ve çalıştırma

```bash
# AI_TOOLS repo kökünden:
cd cpp/userpanel
bash build_linux.sh        # derler (g++ C++17, openssl, libcurl, zlib)
./youtube_panel            # → http://127.0.0.1:8765/
```

**Windows:** hazır `youtube_panel.exe` çift tıklanır — DLL gerekmez, tarayıcı
otomatik açılır. Kendin derlemek için: `build_windows_mingw.bat` (Windows'ta)
ya da `build_windows_cross.sh` (Linux'tan çapraz; dağıtılan EXE'nin üretimi).

- Port doluysa otomatik 8766, 8767… boş olana geçer. `--port N` ile zorlanır.
- `--open` tarayıcıyı açar (Windows'ta varsayılan açık), `--no-open` kapatır.
- Sunucu SADECE 127.0.0.1'e bağlanır.
- Ayarlar ve iş dosyaları `cpp/userpanel/panel_jobs/` altındadır.

## GODMOD sekmesi (v1.5.1) — her şey tek ekranda

- **Dublaj v1.5.1**: Edge Nöral + Google Klasik **sunucu vekilleri**
  (`POST /api/tts` — tarayıcı Origin engeli yok), önceden-çeviri
  (`POST /api/translate` gtx + MyMemory yedeği; ilk 10 cümle başlat anında),
  hız eşleme (cümle süresine playbackRate sığdırma), 🐞 debug kayıtları
  (görüntüle + .txt kaydet).

Ana panelde `⚡ GODMOD` (sol menü, `/` + `#godmod`). 10 lab deneyinin TÜMÜ
tek sekmede birleşir; `html/godmod.js` + `html/godmod.css` (sunucu rotaları
`/godmod.js`, `/godmod.css` — assets.h'a gömülür).

- **Oynatıcı — 4 izleme modu (v1.5.0)**: 🔴 Canlı (sunucu akış proxy'si,
  kalite değişir) · ⏬ İzledikçe indir (YouTube gibi: izlerken dosyaya iner,
  ileri geri serbest) · 💾 Tam indir (önce tamamen iner) · 📂 Yerel dosya
  (mp4/webm/mkv/m4a tüm GODMOD özellikleriyle). Kalite seçici GERÇEK biçim
  listesinden (itag/boyut etiketli). Hız 0.25×–16× gerçek + 24×/32×/50× TURBO
  (seek-ziplama); yüksek kalite (480p+) ayrı ses akışıyla çift eleman senkron.
  Cümleye tıkla-atla, canlı vurgu, orijinal ses, bölüm çubuğu (künye
  açıklamasından), I/O = A/B.
- **Sinema modu (C)**: tüm panel siyah perde, oynatıcı büyür, transkript alt
  şeride iner, altyazı bindirmesi (boyut/konum/zemin + karaoke) açılır.
  H arayüzü saklar, Esc çıkar.
- **Transkript**: dil + çeviri = çift dil görünümü; arama (vurgu); SRT ×2.
- **Dublaj**: 4 TTS motoru — tarayıcı (klasik) / **Edge Nöral (ÜCRETSİZ,
  limitsiz, Sec-MS-GEC DRM anahtarı tarayıcıda üretilir, WSS → MP3)** /
  ElevenLabs (kullanıcının xi-api-key'i) / HuggingFace (Kokoro-82M vb.).
  Çeviri + seslendirme videoya senkron (otofit hız, ofset, ducking).
- **Klip**: A→B döngü, link/embed/Markdown/SRT, yt-dlp komutu, alıntılar,
  video indirme (kalite seçili gerçek dosya), ✂ dosyayı kes (sunucuda ffmpeg,
  mp4, saniyeler) + 🎥 tarayıcıda kaydet (MediaRecorder webm, her modda).
- **Analiz (düğmeyle)**: istatistikler, anahtar kelimeler, zaman yoğunluğu,
  en ilginç anlar, özet, SEO paketi.
- **Yorumlar**: arkada çeker + duygu/top/aktif yorumcu analizi (v1.5.0:
  duygu sözlükleri TR/EN/PT/ES/FR/DE/IT/RU + emoji; 🏆/👤 listeleri textbox
  ile sınırlanır; yorumcuya tıkla → yorumları).
- **v1.5.0 ağ**: SSL CA demeti artık transkriptin ham libcurl katmanına da
  bağlı (Windows "SSL peer certificate" hatası giderildi); kullanıcı
  adı/parolalı proxy'ler (SslCore CONNECT, Proxy-Authorization: Basic);
  ayarlar kaydı donması düzeltildi. "İndirilenler" menüsü önbellek/indirme
  dosyalarını tek listede açar; indirme kalite şeffaflığı (itag + boyut).
- **Ctrl+K palet**: her şeyi yazarak komuta et (`video: ID`, `hız 1.5`,
  `çevir tr`, `dublaj başlat`, lab aç…).

## LAB sayfaları (v1.3.0)

Adres çubuğundan doğrudan erişilen 10 deney sayfası — hepsi panelin GERÇEK
API'leriyle çalışır (mock yok; transkript/künye/yorum motoru aynı çekirdek):

| Adres | Sayfa | Ne yapar (özet) |
|---|---|---|
| `/lab` | Lab hub | 10 sayfanın kart dizini |
| `/1/` | Senkron Oynatıcı | video + zaman damgalı transkript: cümleye tıkla-atla, oynarken vurgu, 0.25×–2× hız, kalite önerisi, klavye (J/L/←→/F/C), cümle kopyala + t= linki |
| `/2/` | Çift Dil Transkripti | orijinal + YouTube çevirisi (veya başka dil) yan yana; senkron kaydırma, kaynaşık görünüm, hizalama, çift SRT + paralel TXT |
| `/3/` | Arama & Analiz | tam metin arama (önce/sonraki gezinme), WPM/kelime istatistikleri, anahtar kelime çubukları, zaman yoğunluğu haritası, eşleşme CSV'si |
| `/4/` | Sinematik Mod | kendi CC bindirmemiz: yazı boyutu/opaklık/konum/arka plan ayarları + kelime kelime KARAOKE modu |
| `/5/` | Dublaj Laboratuvarı | canlı Türkçe dublaj önizlemesi: çevrilmiş transkripti tarayıcı sesleriyle zamana senkron okur, orijinal ses kısılır (ducking), ses/hız/perde/ofset ayarlı |
| `/6/` | AI Atölyesi | transkriptten 6 üretici: özet, YouTube bölüm listesi (0:00 formatında yapıştırılır), anahtar kelimeler + hashtag, X/LinkedIn/WhatsApp paketi, SEO etiketleri, soru-cevap testi |
| `/7/` | Yorum Zekası | yorumları arkada çeker (duraklat/durdur/kaldığı yerden devam) + AKARKEN analiz: duygu pastası (TR/EN sözlük + emoji + olumsuzluk), en beğenilenler, en aktif yorumcular, kelime bulutu, soru/link filtreleri, CSV |
| `/8/` | Video Radar | çoklu video künye karşılaştırma (paralel çekim), beğeni oranı + etkileşim skoru, sıralanabilir tablo, beğeni sondajı, CSV |
| `/9/` | Klip Fabrikası | cümleye tıkla → A→B döngüsü, zaman linki, embed kodu, klip SRT, alıntı koleksiyonu (Markdown), videoyu kalitesiyle indir |
| `/10/` | Komuta Merkezi | oynatıcı + 5 sekmeli panel (transkript/çeviri/arama/yorumlar/künye) aynı anda; Ctrl+K komut paleti (hız, çevir, video: ID, lab aç…), Alt+1-5 sekmeler, alt durum şeridi |

Lab kaynakları `html/lab/` altındadır (1.html…10.html, hub.html, lab.css,
lab.js) ve `tools/embed_assets.py` ile EXE'ye gömülür. `/N`, `/N/`, `/N/index.html`
bicimlerinin hepsi aynı sayfayı verir.

## API (panel HTML'i bunları kullanır; ajan da kullanabilir)

| Uç | Ne yapar |
|---|---|
| `GET /api/hello` | sürüm + ayarlar |
| `POST /api/settings` | genel proxy/UA/dil kaydet |
| `POST /api/job/start` | iş başlat: `{type: search\|comments\|channel\|download, ...parametreler, resume_from?: işId}` |
| `GET /api/job/status?id=&since=N&limit=500` | meta + N'den sonraki yeni satırlar (JSONL) + olay günlüğü |
| `POST /api/job/control` | `{id, action: pause\|resume\|stop\|delete}` |
| `GET /api/job/list` | tüm işler |
| `GET /api/job/file?id=&kind=jsonl\|csv\|json\|txt\|out\|state` | sonuç dosyası indir |
| `POST /api/video/data` | künye: `{video, lang?, thumb?}` (beğeni sayısı dahil) |
| `POST /api/comment/replies` | 💬 tıkla-çek: `{video, token, parent, max?, lang?}` → üst yorumun yanıtları (iş bitmiş olsa bile; token üst yorum satırındaki `_reply_token` alanından gelir) |
| `POST /api/job/start` (type=benchmark) | ⚡ hız benchmark: `{workload: search\|comments, query\|video, target?, modes?: "mod_1,mod_3,mod_6", lang?, proxy?}` — 7 hız modu sırayla koşar, her mod bir JSONL satırı olarak akar |
| `GET /api/bench/list` | benchmark geçmişi (kayıtlı koşular + mod bazlı hızlar) |
| `GET /api/bench/file?name=bench_….json` | benchmark özetini indir |
| `POST /api/video/transcript` | transkript: `{video, list?, lang, translate, format, timestamps, backend, timeout}` |
| `POST /api/video/likes` | beğenenler sondajı: `{videos: [...]}` |
| `POST /api/net/ipcheck` | çıkış IP teşhisi: `{proxy?}` |
| `POST /api/net/identity` | kimlik üret: `{browser, os, locale, count, seed}` |
| `POST /api/net/fetch` | stealth GET: `{url, proxy?, browser, os, locale, timeout}` |

Statik varlıklar: `/` `/index.html` `/app.js` `/style.css` `/lab` `/lab.css`
`/lab.js` `/1/` … `/10/` (hepsi EXE'ye gömülü).

### İş parametreleri (özet)

- **search**: `queries[]`, `sort, date, video_type, duration, features[]`
  (taban filtreler → GERÇEK native pencere + birebir post-filtre türetmesi;
  `date: manual` + `date_days: N`, `duration: under3|m3to20|over20|manual` +
  post_filter min/max_len saniye), `expand (auto|none|single|pairs|triples)`
  — `auto` hedef dolana kadar seviye atlar (varsayılan), `windows[]`,
  `max, per_window, threads, pace, delay, retries, wall_sleep, wall_tries,
  lang, gl`, `post_filter {min_views, max_views, min_len, max_len,
  shorts_only, no_shorts, title_has, author_has, kind}`
- **comments**: `videos[]`, `sort (newest/top/both)`, `max, threads, replies,
  author, pace, delay, retries, wall_sleep, wall_tries, lang`
- **channel**: `channel (@handle|URL|UC…|ad)`, `threads, max, tabs
  (videos,shorts,live,force)`, `pace, wall_sleep, window_probe`
- **download**: `video, quality (best|1080|720|360|240), audio_only`
- Hepsi opsiyonel: `proxy` (boşsa genel ayar), `ua_mode (parity|custom|identity)`, `ua_text`

## Sınırlar / notlar

- Transkript/künye/beğenenler uçları CLI araçların birebir sarmalayıcısıdır.
- `resume_from` yalnızca aynı tür işle çalışır (yorum: token'dan; arama/kanal:
  görülen ID'lerden; indirme: kısmi dosyadan Range ile). Devam işi önceki
  işin satırlarını bellekte VE kendi dosyasında taşır — zincir tek listede
  birleşir, export + yeniden başlatma sonrası da eksiksizdir.
- Arama sonuçlarında shorts'lar `length_s`/`published` taşımaz; süre/yükleme
  filtrelerinde kısa kurallarla ele alınır (görünüm filtresi eler).
- İndirmede bot engeli çıkarsa panel yönlendirir (proxy ya da CLI'ın yt-dlp yolu).
- Çekirdek hız = C++ FAST araçlarla aynı (aynı httpx.hpp).
