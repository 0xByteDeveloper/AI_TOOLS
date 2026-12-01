# AI_TOOLS

AI ajanlarının (GLM, Claude, GPT vb.) **kod yazmadan** kullanabileceği hazır
araç kütüphanesi. Her aracın kendi klasöründe: araç kodu + ajanı kullanmayı
öğreten `SKILL.md` + insan için `README.md` bulunur.

Bir ajan bu repoyu kullanırken: ilgili aracın `SKILL.md` dosyasını oku,
araç dosyasını indir (`raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/<KLASOR>/<DOSYA>`),
kullanıcıdan gerekiyorsa kimlik bilgisini/token'ı al ve çalıştır.

## Araçlar

| Klasör | Araç | Amaç |
|---|---|---|
| [Cloud_Yandex](Cloud_Yandex/) | `yandex_tool.py` | Yandex Disk: yükle / indir / listele, klasör, isim değiştir, sil, çöp kutusu, publish, OAuth |
| [Cloud_Google](Cloud_Google/) | `gdrive_tool.py` | Google Drive: yükle / indir / listele, klasör, isim değiştir, taşı, sil, çöp kutusu — cookie→token mint (OAuth ekranı yok) |
| [YouTube_Transcript](YouTube_Transcript/) | `youtube_transcript.py` | YouTube transkripti: metin/SRT/VTT/JSON, diller, çeviri — 4 katmanlı backend + içerik-seviyesi aday düşürme + `--proxy` |
| [Net_Stealth](Net_Stealth/) | `identity.py` + `stealth_get.py` | Bota benzemeyen istekler: tutarlı tarayıcı kimliği + Chrome TLS taklidi (curl_cffi) + `--check` öz-diyagnosti + açık kaynak rehberi (GUIDE.md) |
| [Net_VPN](Net_VPN/) | `ip_check.py` + `proxy_test.py` + `vpngate.py` + `opera_vpn.py` + `hola_vpn.py` + `warp_vpn.py` | IP/ASN/datacenter teşhisi + proxy listesi testi + VPN Gate sunucuları (`--proxy` bootstrap) + **Opera VPN ağı (üyeliksiz, rootsuz; YouTube geçer)** + **Hola ağı KURULMADAN (47 ülke, canlı 6/6 doğrulandı)** + **Cloudflare WARP: saf Python kayıt + wireproxy — SINIRSIZ, üyeliksiz, YouTube dahil (65 dil + 4,5 saatlik transkript canlı kanıtı)** + WARP rehberi |

**Canlı test raporu:** [TEST_RESULTS.md](TEST_RESULTS.md) — 2026-12-01, Alibaba
HK datacenter IP'den birebir denendi (8 bölüm): hangi araç/arka plan çalışıyor
(65 dil TED transkripti proxy ile; Opera EU/AM ile TR çeviri; WARP ile 4,5
saatlik tam transkript), hangisi çalışmıyor (yt-dlp ve
youtube-transcript-api proxy arkasında bile bot engelli; 6 araç bug'ı test
sırasında bulundu ve düzeltildi).

Sıradaki araç önerileri: [ROADMAP.md](ROADMAP.md) — arama, web-okuyucu, medya indirme,
Telegram teslimatı, Wayback ve dahası (doğrulanmış kaynaklarla).

## Yeni araç ekleme kuralı

- Klasör adı: `<Servis>_<İşlev>` (örn. `Cloud_Yandex`, `Mail_Gmail`)
- İçerik: tek dosyalık, sıfır bağımlılıklı CLI + `SKILL.md` (ajan talimatı)
  + `README.md` (insan dokümanı) + varsa kimlik dosyalarını hariç tutan
  `.gitignore`
