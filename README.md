# AI_TOOLS

AI ajanlarının (GLM, Claude, GPT vb.) **kod yazmadan** kullanabileceği hazır
araç kütüphanesi. Her aracın kendi klasöründe: araç kodu + ajanı kullanmayı
öğreten `SKILL.md` + insan için `README.md` bulunur.

Bir ajan bu repoyu kullanırken: ilgili aracın `SKILL.md` dosyasını oku,
araç dosyasını indir (`raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/<KLASOR>/<DOSYA>`),
kullanıcıdan gerekiyorsa kimlik bilgisini/token'ı al ve çalıştır.

**C++ portları:** TÜM araçlar ayrıca C++'ta mevcut ([cpp/](cpp/) — `make` ile
20 ikilik; aynı CLI bayrakları + aynı çıktılar). Ölçüm: yorum **3,0x**, kanal
videoları **2,4x** daha hızlı, arama eşit (ağ tavanı). Dikkat: OpenSSL
flavor'lı libcurl bağlayın (GnuTLS ~0,5 sn/istek ceza yiyor — Kapalı Kapılar
12, ayrıntı [cpp/README_C++.md](cpp/README_C++.md)).

## Araçlar

| Klasör | Araç | Amaç |
|---|---|---|
| [Cloud_Yandex](Cloud_Yandex/) | `yandex_tool.py` | Yandex Disk: yükle / indir / listele, klasör, isim değiştir, sil, çöp kutusu, publish, OAuth |
| [Cloud_Google](Cloud_Google/) | `gdrive_tool.py` | Google Drive: yükle / indir / listele, klasör, isim değiştir, taşı, sil, çöp kutusu — cookie→token mint (OAuth ekranı yok) |
| [YouTube_Transcript](YouTube_Transcript/) | `youtube_transcript.py` | YouTube transkripti: metin/SRT/VTT/JSON, diller, çeviri — 4 katmanlı backend + içerik-seviyesi aday düşürme + `--proxy` |
| [YouTube_Video](YouTube_Video/) | `youtube_data.py` + `youtube_comments.py` + `youtube_comments_fast.py` + `youtube_download.py` + `youtube_search.py` + `youtube_search_fast.py` + `youtube_likes_probe.py` | **Künye** (başlık, açıklama, kanal, tarih, beğeni, görüntülenme, TOPLAM YORUM SAYISI, kapak — proxy'siz çalışır) + **yorumlar** ("En Popüler"/"Son Yorumlar" sıralaması, 20 yorum/istek sayfalama, yanıtlar, hız/limit istatistikleri) + **FAST yorumlar v1.1** (keep-alive + çok thread + çok video: tek zincir 262 yorum/sn, 24 thread 5.434/sn — kanıt: 661K yorum/17,5 dk; `--pace` duvar-altı hız tavanı + `--wall-sleep` 403 soğuma uykusu ile 1M tek IP ≈ 26 dk duvarsız) + **video/ses indirme** (2026 n-challenge + GVS PO Token reçetesi: yt-dlp+EJS+bgutil zinciri otomatik) + **arama** (curl-seri `youtube_search.py` + FAST v1.1.0: `--expand single/pairs/triples` = 27/110/311 pencere/sorgu + `--procs` çok süreç — tek sorgu 613 → 13.055 tekil, 5 sorgu 40K/3,3 dk, duvar yok) + **beğenenler (liker) listesi sondajı** (ölçümlü KAPALI KAPI: YouTube sayı verir, kimlik hiçbir uçtan vermez — kanıt TEST_RESULTS §17); hız yöntemleri kataloğu: [SPEEDMODS.md](YouTube_Video/SPEEDMODS.md); ölçümler: [BENCHMARK_yorumlar.md](YouTube_Video/BENCHMARK_yorumlar.md) |
| [Net_Stealth](Net_Stealth/) | `identity.py` + `stealth_get.py` | Bota benzemeyen istekler: tutarlı tarayıcı kimliği + Chrome TLS taklidi (curl_cffi) + `--check` öz-diyagnosti + açık kaynak rehberi (GUIDE.md) |
| [Net_VPN](Net_VPN/) | `ip_check.py` + `proxy_test.py` + `vpngate.py` + `opera_vpn.py` + `hola_vpn.py` + `warp_vpn.py` | IP/ASN/datacenter teşhisi + proxy listesi testi + VPN Gate sunucuları (`--proxy` bootstrap) + **Opera VPN ağı (üyeliksiz, rootsuz; YouTube geçer)** + **Hola ağı KURULMADAN (47 ülke, canlı 6/6 doğrulandı)** + **Cloudflare WARP: saf Python kayıt + wireproxy — SINIRSIZ, üyeliksiz, YouTube dahil (65 dil + 4,5 saatlik transkript canlı kanıtı)** + WARP rehberi |
| [cpp/userpanel](cpp/userpanel/) | `cpp/userpanel/youtube_panel` (tek ikilik) | **YÖNETİM PANELİ — C++ sunucu + gömülü HTML UI** (zai-orchestrator modeli). Çalıştır → `http://127.0.0.1:8765/` (port doluysa otomatik boşa geçer). Her şey tek panelde: arama (tüm YouTube filtreleri + manuel post-filtre + `single/pairs/triples` pencere genişletme + kart/liste/ham görünüm), künye, transkript (dil/çeviri/biçim/backend), yorumlar (newest/top/both, hız, limit, **duraklat/durdur/kaldığı yerden devam**), kanal videoları, indirme (kalite/ses), proxy/fingerprint kombinasyonları + IP kontrolü, JSONL/CSV/JSON/TXT dışa aktarma. Çekirdek = C++ FAST araçlarla aynı (`yt_search/yt_comments/yt_channel` portları + CLI sarmalayıcıları) |

**Canlı test raporu:** [TEST_RESULTS.md](TEST_RESULTS.md) — 2026-12-01, Alibaba
HK datacenter IP'den birebir denendi (9 bölüm): hangi araç/arka plan çalışıyor
(65 dil TED transkripti proxy ile; Opera EU/AM ile TR çeviri; WARP ile 4,5
saatlik tam transkript; `next` uç noktasıyla proxy'siz künye + 2000 yorum/0
hata; n-challenge+PO Token reçetesiyle video/ses indirme; 300.013 yorum 0 hata;
661.392 yorum/17,5 dk fast araçla; parmak izi rotasyonu 403 duvarını
atlatamıyor — duvar (IP × uç nokta) durum bazlı), hangisi çalışmıyor
(yt-dlp ham hâliyle ve youtube-transcript-api proxy'siz bot engelli; 14 araç
bug'ı test sırasında bulundu ve düzeltildi).

Sıradaki araç önerileri: [ROADMAP.md](ROADMAP.md) — arama, web-okuyucu, medya indirme,
Telegram teslimatı, Wayback ve dahası (doğrulanmış kaynaklarla).

## Yeni araç ekleme kuralı

- Klasör adı: `<Servis>_<İşlev>` (örn. `Cloud_Yandex`, `Mail_Gmail`)
- İçerik: tek dosyalık, sıfır bağımlılıklı CLI + `SKILL.md` (ajan talimatı)
  + `README.md` (insan dokümanı) + varsa kimlik dosyalarını hariç tutan
  `.gitignore`
