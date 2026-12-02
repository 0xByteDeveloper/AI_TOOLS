# AI_TOOLS — C++ Portları (cpp/)

Python araçlarının birebir C++ karşılıkları. **Aynı işlev, aynı CLI bayrakları,
aynı çıktı biçimleri** — amaç: *sıfır performans kaybı* (ölçümlü: yorum 3.0x,
kanal 2.4x daha hızlı, arama eşit; ayrıntı aşağıda).

## Derleme

```bash
cd AI_TOOLS/cpp
make            # 20 araç bin/ altına derlenir (~10 sn)
make youtube    # yalnız YouTube araçları
make clean
```

**Gereksinimler:** `g++ >= 11`, `libcurl-dev`, `libssl-dev`, `make`.

> **KRİTİK — libcurl flavor'ı:** Makefile `/usr/lib/*/libcurl.so.4` (OpenSSL
> flavor) seçer (`-l:libcurl.so.4`). Debian'da `-lcurl` GnuTLS flavor'ına işaret
> eder; YouTube, GnuTLS TLS parmak izini **aralıklı olarak ~0.5 sn/istek
> gecikmeyle cezalandırıyor** (ölçüm: 2026-12 — arama tavanı 52 tekil/sn'ye
> düşüyordu; OpenSSL flavor ile tutarlı 250+ tekil/sn). Flavor olmayan
> sistemlerde otomatik `-lcurl`'e düşer.

## Araç tablosu (Python ↔ C++)

| Python aracı | C++ ikiliği | Not |
|---|---|---|
| YouTube_Video/youtube_comments_fast.py | `bin/youtube_comments_fast` | speedmod zincir modeli + yanıt işçileri + checkpoint/resume + `--author` + wall-sleep + pace — birebir |
| YouTube_Video/youtube_comments.py | `bin/youtube_comments` | klasik: delta resume + token sıçrama + yanıtlar + sweep |
| YouTube_Video/youtube_search_fast.py | `bin/youtube_search_fast` | `--expand single/pairs/triples`, `--procs` (fork + paylaşımlı pace), `--stream-out`, POST-FILTER |
| YouTube_Video/youtube_search.py | `bin/youtube_search` | filtre paneli param'ları (protobuf), tüm renderer türleri |
| YouTube_Video/youtube_channel_videos_fast.py | `bin/youtube_channel_videos_fast` | speedmod_8 OFFSET zanaatı + pencere/sekme katmanları |
| YouTube_Video/youtube_data.py | `bin/youtube_data` | künye: innertube→piped→oembed + kapak |
| YouTube_Video/youtube_likes_probe.py | `bin/youtube_likes_probe` | 5 uçlu beğenenler sondajı |
| YouTube_Video/youtube_download.py | `bin/youtube_download` | innertube(6 istemci)→yt-dlp(PO token)→piped + ffmpeg |
| YouTube_Transcript/youtube_transcript.py | `bin/youtube_transcript` | 4 backend + json3/XML/VTT çözümleme + srt/vtt/json |
| Net_Stealth/stealth_get.py | `bin/stealth_get` | kimlik rotasyonu + proxy + `--check` (curl_cffi TLS taklidi yok — bkz. not) |
| Net_Stealth/identity.py | `bin/identity` | ağırlıklı rastgele gerçekçi kimlik + canlı sürüm |
| Cloud_Yandex/yandex_tool.py | `bin/yandex_tool` | 20 alt komut (upload/download/resumable yükleme, çöp kutusu, OAuth cihaz akışı) |
| Cloud_Yandex/get_token.py | `bin/get_token` | cookie→token otomatik onay akışı + `--paste` |
| Cloud_Google/gdrive_tool.py | `bin/gdrive_tool` | cookie→token mint, upload (multipart+resumable 8MB adımlı), Google Docs dışa aktarma |
| Cloud_Google/gpack_console.js | — | tarayıcı konsolu aracı — C++ portu yok (doğası gereği JS kalır) |
| Net_VPN/opera_vpn.py | `bin/opera_vpn` | SurfEasy API (digest auth) + CONNECT tüneli + serve |
| Net_VPN/hola_vpn.py | `bin/hola_vpn` | bg_init/zgettunnels + zagent tünelleri + bootstrap + serve |
| Net_VPN/warp_vpn.py | `bin/warp_vpn` | WARP kayıt/config/serve (OpenSSL X25519) |
| Net_VPN/vpngate.py | `bin/vpngate` | VPNGate list/get-config/connect |
| Net_VPN/proxy_test.py | `bin/proxy_test` | proxy gecikme/verim testleri |
| Net_VPN/ip_check.py | `bin/ip_check` | IP/ASN/datacenter öz-diagnostiği |

## Mimari

```
cpp/
  common/            — paylaşılan çekirdek (tek başlık dosyaları)
    json.hpp         — hızlı sıralı JSON ağacı: Python json.dumps(ensure_ascii=False)
                        ile BAYT-BAYT aynı çıktı (", " / ": " ayraçları) + indent=1/2
                        pretty paritesi (diff ile doğrulandı) + Jp(j,"a","b") zincirli
                        güvenli erişim + derin walk
    httpx.hpp        — HttpClient: thread başına TEK easy handle → kalıcı bağlantı
                        (HTTP/1.1 zorlanır, Expect: 100-continue kapatılır, gzip,
                        429/403 ayrı geri çekilme, Pace hız tavanı, --proxy)
    util.hpp         — num_from_text/views_num (TR NBSP toleranslı), base64,
                        protobuf varint (arama filtre + OFFSET param'ları), CSV,
                        HTML unescape, URL kod çözme
    args.hpp         — mini-argparse (store_true, choice, append, metavar, exit 2)
  YouTube_Video/search_common.hpp — arama ortak çekirdeği (Python'daki import'un karşılığı)
  Net_VPN/vpn_common.hpp           — VPN ortak (subprocess, TCP, OpenSSL memory-BIO)
  Net_Stealth/identity_core.hpp    — kimlik üreteci (her iki ikilikte gömülü)
  <Modül>/<arac>.cpp — her araç tek dosya, Python CLI ile aynı bayraklar
```

## Performans (ölçüm: 2026-12-02, sandbox 2 vCPU — TEST_RESULTS.md §20)

| İşlem | Python | C++ | Fark |
|---|---|---|---|
| **Yorum** (jNQXAC9IVRw, 2000 yorum, 8 zincir) | 79.2 yorum/sn (25.3 sn) | **235 yorum/sn (8.5 sn)** | **3.0x hızlı** |
| — ortalama istek gecikmesi | 0.247 sn | **0.081 sn** | keep-alive 3x |
| **Kanal videoları** (TED, 5915 video) | 506 video/sn (11.7 sn) | **1235 video/sn (4.8 sn)** | **2.4x hızlı** |
| **Arama** (27 pencere, --max 500) | 255.8 tekil/sn | 252.3 tekil/sn | eşit (platform tavanı) |

- Yorum/kanal tarafında C++'ın kazanması: GIL yok, thread başına gerçek kalıcı
  bağlantı (81 ms/istek), sıfır kopya JSON çözümleme.
- Arama tarafında hız **ağ tavanına** takılıyor (sunucu tarafı ~0.4 sn/istek;
  önceki ölçümle uyumlu: `--procs 2` kazanç YOK, §16) — Python da C++ da aynı
  tavana oturur; CPU farkı görünmez.

## Parite doğrulamaları (canlı)

- **comments_fast**: 120/120 yorum, alan alanı eşit, ham içerik hash kümeleri eşit.
- **search**: 17-22/25 ortak sonuç (kalan fark canlı veri kayması: like sayıları,
  A/B renderer seçimi — iki Python koşusu arasında da aynı fark var).
- **channel_videos_fast**: 5915/5915 video ID, 0 fazla/eksik; tek alan farkı
  `source` (hangi paralel pencere önce bulduysa — Python'da da koşumadan
  koşuya değişir).
- **comments (klasik)**: 60/60 yorum, ortak yorumlarda 0 alan farkı.
- **youtube_data**: künye çıktısı Python ile satır satır aynı.
- **transcript**: json3/XML/VTT çözümleyicileri çevrimdışı birim testten geçti
  (canlı test sandbox IP'sinde LOGIN_REQUIRED — Python da aynı hatayı verir).
- JSON serileştirme: `json.dumps` ile bayt-bayt aynı (pretty dahil, diff = 0).

## Bilinçli farklılıklar (ve nedenleri)

1. **stealth_get `--backend curl_cffi`**: curl_cffi Python'a özgü Chrome TLS
   taklididir. C++ tarafında libcurl TLS kullanılır ve uyarı yazılır. TLS
   katmanı taklidi istenirse `curl-impersonate` ikilisi önerilir (README'de).
2. **GnuTLS flavor uyarısı**: yukarıdaki libcurl notu — OpenSSL flavor kullanın.
3. **Python 3.12 `http.client`** davranışları (bağlantı başına sıralı istek)
   korunur; libcurl aynı semantiği verir (tek handle, tek bağlantı).
4. **gpack_console.js**: tarayıcı konsolu aracıdır, C++ ikiliği yoktur.
5. CLI yardım metinleri kısaltılmıştır (aynı bayraklar, aynı varsayılanlar);
   hata iletileri ve ana çıktı biçimleri birebirdir.
