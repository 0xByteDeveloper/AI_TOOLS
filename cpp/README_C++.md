# AI_TOOLS — C++ Portları (cpp/)

Python araçlarının birebir C++ karşılıkları. **Aynı işlev, aynı CLI bayrakları,
aynı çıktı biçimleri** — ve C++'ın Python'ın ALTINA düşmesi yapısal olarak
imkânsız: HTTP çekirdeği Python ile **aynı TLS parmak izini** (ham OpenSSL)
kullanır, parsing/iş parçacığı avantajı C++'ta kalır.

## Derleme

```bash
cd AI_TOOLS/cpp
make            # 20 araç bin/ altına derlenir (~15 sn)
make youtube    # yalnız YouTube araçları
make clean
```

**Gereksinimler:** `g++ >= 11`, `libcurl-dev`, `libssl-dev`, `zlib1g-dev`, `make`.

## HTTP çekirdeği v2 — neden ham OpenSSL? (ÖNEMLİ)

`common/httpx.hpp` **v2**: https istekleri libcurl yerine **doğrudan OpenSSL**
üzerinden gider ve Python'ın `http.client + ssl.create_default_context()`
yığınıyla **birebir aynı parmak izini** üretir:

| Katman | Python | C++ v2 |
|---|---|---|
| TLS kütüphanesi | OpenSSL (`ssl` modülü) | **aynı OpenSSL (libssl)** |
| Şifre listeleri | OpenSSL varsayılanı | OpenSSL varsayılanı (dokunulmaz) |
| ALPN | gönderilmez | gönderilmez |
| SNI + sertifika doğrulama | var (create_default_context) | var (SSL_set1_host + VERIFY_PEER) |
| HTTP sürümü | 1.1 keep-alive | 1.1 keep-alive |
| Başlık sırası | Host, CT, UA, A-E, C-L | birebir aynı |

**Neden:** Debian/Ubuntu'da `-lcurl` çoğu zaman **GnuTLS** flavor'ına işaret
eder ve YouTube, GnuTLS TLS parmak izini aralıklı olarak ~0,5-0,9 sn/istek
gecikmeyle cezalandırır (ölçüm: TEST_RESULTS §20: arama 250 → **52 tekil/sn**'ye
düşüyordu — aynı komutla, rastgele!). Yani libcurl'e bağlı kalırsak C++, bazı
makinelerde Python'ın 5 katı altına inebiliyordu. v2 çekirdek bu ruleti kökünden
kaldırır: GnuTLS **kullanılmaz**, fingerprint sınıfı Python ile aynı olur
(Python da hiçbir zaman bu cezayı yemiyor).

- libcurl hâlâ içeride, sadece: `http://` URL'ler + `AI_TOOLS_HTTP=curl`
  kaçış kapısı (teşhis için eski yolu zorlar) + socks proxy durumları.
- http-proxy: SslCore'dan CONNECT tüneliyle (aynı davranış).
- İstek gecikmesi istatistiği artık el sıkışmayı **içermez** (Python'ın t0'ı
  `_connect`'ten sonra başlar; v1'de ilk istek TLS kurulumunu sayaca
  katıyordu → C++'ın kendisi hızlıyken "yavaş" görünüyordu).
- Her bağlantı (ilki dahil) `reconnects` sayacına girer (Python paritesi).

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
| a/text_to_voice/text_to_voice.py (cloud motorları) | `bin/text_to_voice` | ücretsiz TTS motorları: Edge Nöral (WS + Sec-MS-GEC v2) + Gemini/Groq/ElevenLabs/OpenAI + ttsmp3/Polly + gtranslate + espeak; auto zinciri edge→gtranslate→ttsmp3→espeak; `make tts` |

## Mimari

```
cpp/
  common/            — paylaşılan çekirdek (tek başlık dosyaları)
    json.hpp         — hızlı sıralı JSON ağacı: Python json.dumps ile BAYT-BAYT
                       aynı çıktı + Jp(j,"a","b") zincirli güvenli erişim
    httpx.hpp        — v2: SslCore (ham OpenSSL, Python ssl parmak izi: ALPN yok,
                       doğrulama açık, keep-alive, chunked+gzip, CONNECT proxy,
                       yönlendirme izleme, saydam ölü-bağlantı yeniden dene)
                       + HttpClient (eski API yüzeyi; libcurl geri dönüş yolu)
    util.hpp          — num_from_text/views_num (TR NBSP toleranslı), base64,
                       protobuf varint (arama filtre + OFFSET param'ları), CSV,
                       HTML unescape, URL kod çözme
    args.hpp          — mini-argparse (store_true, choice, append, argparse
                       tarzı BÜYÜK HARF metavar, exit 2)
  YouTube_Video/search_common.hpp — arama ortak çekirdeği; SIRALI anahtar
                       listeleri (TYPE_KEYS/DATE_KEYS/...) Python dict EKLEME
                       sırasının birebir karşılığı — pencere sırası paritesi
                       için kritik (unordered_map sırası belirsizdi)
  Net_VPN/vpn_common.hpp           — VPN ortak (subprocess, TCP, OpenSSL memory-BIO)
  Net_Stealth/identity_core.hpp    — kimlik üreteci (her iki ikilikte gömülü)
  <Modül>/<arac>.cpp — her araç tek dosya, Python CLI ile aynı bayraklar
```

## Performans (ölçüm: 2026-12-02, sandbox 2 vCPU — TEST_RESULTS §21, v2 çekirdek)

| İşlem | Python | C++ | Fark |
|---|---|---|---|
| **Arama** (max 400, single, 8 iş parçacığı; 4 tur ort.) | 1,76 sn (gecikme 0,363 sn) | **1,65 sn (gecikme 0,342 sn)** | **%6 hızlı** |
| **Yorum** (jNQXAC9IVRw, 1200, 8 zincir) | 69,3 yorum/sn (17,6 sn) | **239 yorum/sn (5,0 sn)** | **3,5x hızlı** |
| — ortalama istek gecikmesi | 0,283 sn | **0,079 sn** | 3,6x |
| **Kanal videoları** (TED, 5.915) | 255 video/sn (23,2 sn) | **1.188 video/sn (5,0 sn)** | **4,7x hızlı** |

- v1 ölçümünde arama "eşit" görünüyordu (ve bazen C++ %10-20 geride):
  iki nedeni vardı ve İKİSİ DE DÜZELTİLDİ: (1) C++ gecikme istatistiği ilk
  istekte TLS el sıkışmasını içine katıyordu (Python katmıyor), (2) C++
  pencere sırası `unordered_map` yüzünden Python'dan farklıydı → farklı
  filtre pencereleri işleyip farklı kopya/yeniden-istek deseni üretiyordu.
  v2'de pencere sırası birebir (deterministik doğrulandı), gecikme ölçümü
  Python'la aynı noktadan başlar.
- Yorum/kanal tarafındaki C++ kazanımı: GIL yok, thread başına gerçek kalıcı
  bağlantı, sıfır kopya JSON çözümleme — 79 ms/istek.

## Parite doğrulamaları (canlı, v2 çekirdek)

- **comments_fast**: 1200/1200 yorum, alan kümesi eşit, içerik hash'leri
  1200/1200 eşit (likes canlı değiştiği için hariç).
- **search**: pencere SIRASI birebir aynı (tek iş parçacığı + per-window
  deterministik doğrulama, `diff` = 0); ortak sonuçlarda alan farkları
  yalnız canlı veri (views/published) ve pencere kaynağı (`window`) —
  iki Python koşusu arasında da aynı farklar.
- **channel_videos_fast**: 5.915/5.915 video ID, 0 fazla/eksik.
- **youtube_data**: views/likes eşit, kapak dosyası BAYT-BAYT aynı
  (sha1 eşit); `_source`/`description` biçimi innertube↔piped backend
  yarışına göre değişir (Python'da da koşudan koşuya değişir).
- **transcript**: iki taraf da aynı IP engelinde aynı hatayı/çıkış kodunu
  verir (exit 4) — parite.
- JSON serileştirme: `json.dumps` ile bayt-bayt aynı (pretty dahil, diff = 0).

## Bilinçli farklılıklar (ve nedenleri)

1. **stealth_get `--backend curl_cffi`**: curl_cffi Python'a özgü Chrome TLS
   taklididir. C++ tarafında libcurl/OpenSSL TLS kullanılır ve uyarı yazılır.
   TLS katmanı taklidi istenirse `curl-impersonate` ikilisi önerilir.
2. **GnuTLS flavor uyarısı ARTIK GEÇERŞİL DEĞİL** (v2 çekirdek): https yolu
   OpenSSL'e sabitlendi; `-lcurl` hangi flavor'a işaret ederse etsin hız
   etkilenmez. libcurl yalnız http:// + kaçış kapısında.
3. **`AI_TOOLS_HTTP=curl`**: ortam değişkeniyle eski libcurl yoluna dönülür
   (teşhis/karşılaştırma için).
4. **gpack_console.js**: tarayıcı konsolu aracıdır, C++ ikiliği yoktur.
5. CLI yardım metinleri kısaltılmıştır (aynı bayraklar, aynı varsayılanlar);
   hata iletileri ve ana çıktı biçimleri birebirdir. Metavar'lar argparse
   gibi BÜYÜK harftir (`--max MAX`, `--per-window PER_WINDOW`).

## v2 değişiklik günlüğü (2026-12-02)

1. `common/httpx.hpp`: ham OpenSSL `SslCore` (yukarıda). Tüm https yolu bu
   çekirdeğe taşındı; istatistik zamanlaması Python'la hizalandı.
2. `search_common.hpp` + `youtube_search_fast.cpp`: pencere üretimi sıralı
   anahtar listeleriyle (Python dict ekleme sırası) — pencere sırası ve
   dolayısıyla kopya/istek deseni birebir parite.
3. `common/args.hpp`: yardım metninde konumsal argümanların bozuk dilimlenmesi
   (`queries eries`) düzeltildi; metavar argparse tarzı BÜYÜK harf oldu.
4. (Python tarafı) `youtube_download.py`: `--quality 240p` artık çökmek
   yerine kabul edilir/temiz hata (C++ portu ile hizalı).

- **text_translate/** — ÇEVİRİ (Chrome motoru gtx anahtarsız + DeepL Free + MyMemory + LibreTranslate + Apertium; Python a/text_translate ile aynı CLI; `make translate`)
