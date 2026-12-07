# GUIDE.md — Anti-detect browser dünyası: GitHub araştırması + canlı testler

Bu rehber iki bölümdür: (A) GitHub'daki araçların 2026-12 itibarıyla
durumunu anlatan saha araştırması, (B) bu repoda kurulan test laboratuvarının
canlı sonuçları. Kaynaklar sonda.

## A. GitHub'da durum (2026-12)

### Değerlendirme ölçütleri

Anti-detect araçları üç katmanda yarışır; her araç farklı katmanda uzman:

1. **Browser sızıntıları** — `navigator.webdriver`, `HeadlessChrome` UA'sı,
   CDP `Runtime.enable` çağrısı, `--enable-automation` bayrağı
2. **TLS/HTTP imzası** — JA3/JA4, HTTP/2 SETTINGS (Akamai hash), başlık sırası
3. **Parmac izi + IP** — canvas/WebGL/fontlar + ASN/datacenter durumu

### Bağımsız benchmark (referans)

Ian Paterson'ın 2026 benchmark'u — 7 araç, 31 gerçek hedef, 651 verdict,
**residential IP'den 3 süp** (github.com/ianlpaterson/anti-detect-browser-bench):

| Sıra | Araç | OK | Gated | Blocked | Motor |
|---|---|---|---|---|---|
| 1 | **nodriver** | 28 | 3 | **0** | gerçek Chrome + saf CDP (Playwright yok!) |
| 2 | CloakBrowser | 26 | 3 | 2 | yamalı Chromium (lisans anahtarı istiyor!) |
| 3 | curl_cffi | 26 | 3 | 2 | tarayıcı yok — TLS taklidi |
| 4 | **patchright** | 25 | 3 | 3 | gerçek Chrome (channel=chrome) + Playwright API |
| 5 | **camoufox** | 25 | 3 | 3 | Firefox — C++ seviyesi yamalar |
| 6 | vanilla Playwright | 24 | 2 | 5 | (baz) |
| 6 | rebrowser-patches | 24 | 2 | 5 | son commit 2024-09 — ölü |

Dersler: (1) nodriver kazandı çünkü Playwright katmanı (Juggler/CDP shim)
hiç yok; (2) residential IP kullanıldığı için IP katmanı test dışı kaldı —
bizim senaryomuzda (datacenter IP) VPN katmanı kritik; (3) camoufox
Firefox TLS'i sayesinde Google Search'ü geçen tek araçlardan.

### Projeler kategorik

**Motor / framework (kullanımı önerilen):**

| Proje | Ne | Not |
|---|---|---|
| `patchright` (Vinyzu) | Playwright damarı; `Runtime.enable` + `Console.enable` sızıntısını protokol seviyesinde kapatır, `--enable-automation` sokmez, webdriver=false | 5,4k yıldız, Apache-2.0, Kasım 2026'da aktif. **DİKKAT: `add_init_script` bilinçli olarak çalışmaz** — parmak izi JS yaması yapılamıyor (test edildi) |
| `camoufox` (daijro) | Firefox'u C++ kaynağında yamar; parmak izini engine üretir; `geoip=True` ile saat dilimi+WebRTC+konumu exit IP'sine göre otomatik eşler | MPL-2.0. 2026-12'de aktif (v158/v159-beta). ~200 MB footprint |
| `nodriver` (ultrafunkamsterdam) | undetected-chromedriver'ın halefi; saf CDP, framework yok | AGPL-3.0 (ticari dikkat!) |
| `curl_cffi` (lexiforest) | Tarayıcı yok: Chrome'un TLS/HTTP2 imzası birebir | HTML yeterliyse en hızlısı → bizde `Net_Stealth/stealth_get.py` |
| `browserforge` (daijro) | Apify'ın ~1M gerçek ziyaretçi parmak izi veri setinden tutarlı parmak izi üretir (UA+platform+ekran+dil+GPU) | Camoufox'un kardeşi; patchright ile birlikte kullanılır |

**Test/tespit (kendimizi ölçmek için):**

| Site | Ne ölçer |
|---|---|
| bot.sannysoft.com | 57 satırlık klasik tablo (webdriver, plugins, WebGL, chrome.runtime...) |
| fingerprintjs.github.io/BotD/main | BotD: headless_chrome, phantom, selenium... JSON verdict |
| browserscan.net/bot-detection | Robot/WebDriver/CDP/Navigator taraması |
| tls.peet.ws/api/clean | JA4 + HTTP/2 (Akamai) imzası — tarayıcı TLS'i |
| abrahamjuliot.github.io/creepjs | Derin parmak izi + güven skoru (~120 sn) |
| iphey.com | IP + parmak izi bileşik "identity" kararı |
| pixelscan.net | Robot + tutarlılık (timezone/masking) kararı (tıklama ister) |

**Ölü / işe yaramayan / kısıtlı:**

- `rebrowser-patches` — Runtime.enable yaması güzel fikirdi; son commit
  Eylül 2024, benchmark'ta vanilla Playwright ile eşit. Ölü.
- `undetected-chromedriver` — Selenium çağı; nodriver'a taşındı.
- `playwright-stealth` / puppeteer-extra-stealth — sadece init script kataloğu;
  modern dedektörler (BotD "detectNavigatorAPIs") descriptor override'ı yakalar.
- `CloakBrowser` (CloakHQ) — 108 C++ yaması iddiası gerçek: benchmark'ta 2.
  sırada; ama lisans anahtarı + e-posta doğrulaması istiyor (ücretsiz katman
  sınırlı) → açık zincir için elendi, GUIDE kapsamı dışı.
- `Donut Browser` — Rust Chromium anti-detect; otomasyon katmanı YOK
  (Playwright/Puppeteer'i sen bağlarsın) → ajan kullanımı için ek iş.
- `invisible_playwright` (feder-cr) — camoufox'u Playwright'a saran ince
  damar; güzel wiki ama camoufox'un kendisi + bizim araç aynı işi yapıyor.
- Clawbrowser/ClawHQ vb. ticari "AI agent browser" pazarlama siteleri —
  kapalı kaynak/ücretli, bu rehberin kapsamı dışı.

### Yöntem kataloğu (neyi kim kapatıyor)

```
SIZINTI                          ÇÖZÜM                            UYGULAYAN
──────────────────────────────────────────────────────────────────────────
navigator.webdriver=true    → protokol seviyesinde kapatma    → patchright
UA/appVersion'da             → Xvfb'de HEADED çalıştır         → bu araç (Xvfb)
  "HeadlessChrome"             (headless'in kendisi sızıntı)
navigator.userAgentData yok  → gerçek Chrome + secure context  → bu araç (setup)
CDP Runtime.enable çağrısı   → izole execution context / saf   → patchright,
                               CDP                             → nodriver
--enable-automation bayrağı  → ignore_default_args             → chrome motoru
JA4 ≠ gerçek Chrome          → GERÇEK Chrome binary kur        → bu araç (setup)
UA sürümü ≠ brands sürümü    → UA'yı binary sürümüne eşitle    → bu araç
SwiftShader WebGL            → BrowserForge GPU + JS yaması    → chrome motoru
  (GPU'suz konteynerde)        (patchright'ta yama çalışmaz!)
cores/RAM gerçek kalıyor     → BrowserForge + init script      → chrome motoru
WebRTC STUN proxy bypass     → disable_non_proxied_udp /       → bu araç
  (gerçek DC IP sızar)          exit-IP taklidi               → camoufox (geoip)
saat dilimi ≠ IP konumu      → tz'yi exit IP'sinden çöz        → bu araç, camoufox
datacenter ASN               → WARP (AS13335, hosting=false)  → Net_VPN/warp_vpn
```

## B. Canlı testler (bu repoda, 2026-12-07)

Ortam: Linux konteyner (2 core/4 GB), **Alibaba HK datacenter IP** taban,
Xvfb headed (headless DEĞİL — tuzak #1'e bak), gerçek Google Chrome 158
(`stealth_browser.py setup` ile dpkg -x), WARP = `warp_vpn.py serve 1080`.

### Tur 1 — vanilla Playwright (baz; hatayı göstermek için)

- `chromium.launch(headless=True)`: sannysoft **FAIL** ("Chrome (New):
  missing", PluginArray), BotD **"headless_chrome"**, BrowserScan **Robot**
- JA4 `t13d1516h2_...` ≠ gerçek Chrome (`t13d1517h2_..._cb7bf5808d99`) —
  playwright chromium'u 1 TLS eklentisi farklı imza veriyor!
- `headless=False` + Xvfb: UA düzelir ama `webdriver=true` kalır

### Tur 2 — gerçek Chrome + Patchright + Xvfb + Windows FP (varsayılan motor)

- sannysoft **57/57**, BotD **bot=false**, BrowserScan **Normal**,
  tls.peet **gerçek Chrome JA4 birebir** — headless sızıntılarının TAMAMI kapalı
- Zayıf nokta: patchright `add_init_script`'i çalıştırmaz → cores=2/RAM=4 ve
  SwiftShader WebGL GERÇEK kalır → iphey MX=0 (derin parmak izi siteleri uykuyla yakalar)

### Tur 3 — "chrome" (DIY: vanilla Playwright + init script yamaları)

- cores=8/RAM=8/WebGL=ANGE kart/plugins=5 yamaları ÇALIŞTI
- AMA sannysoft 56/57 ve BrowserScan **Robot**: `navigator.webdriver`
  getter override'ının KENDİSİ tespit edildi ("WebDriver (New): present")
  → descriptor tampering modern dedektörlerin ilk dersi

### Tur 4 — **camoufox + WARP (KAZANAN: 7/7)**

- sannysoft 57/57 + BotD bot=false + BrowserScan Normal + Firefox TLS JA4
  + ipwho **temiz (AS13335, tüketici çıkışı)** + **iphey MX=100** +
  pixelscan **"otomasyon yok"**
- Neden: parmak izini C++ seviyesinde kendisi üretir (JS yaması yok →
  descriptor tampering tuzakları yok), geoip exit IP'sine göre saat
  dilimi+WebRTC+konumu otomatik eşler
- Kalan kozmetik: pixelscan "masking detected" uyarısı (canvas-noise koruması
  Windows kimliği + Linux GPU çelişkisinden) → `--fingerprint native` ile azalır

### Tur 5 — nodriver + WARP

- sannysoft 57/57, BotD bot=false, BrowserScan Normal, gerçek Chrome JA4,
  ipwho temiz — **5/6 temiz** (iphey verdict'i render etmedi)
- Dersler: (a) nodriver'a proxy `--proxy-server=` bayrağıyla geçmeli
  (Config'de proxy parametresi yok); (b) tünelden çıkan Chrome'da `DISPLAY`
  env'in sürece görünür olması gerekir

### Tur 6 — VPN karşılaştırması (IP katmanı)

| VPN | Çıkış | ASN | ip-api `hosting` | Datacenter damgası |
|---|---|---|---|---|
| (yok) | 47.57.x.x | AS45102 Alibaba | **true** | VAR — anında bot muamelesi |
| **WARP** (warp_vpn.py) | 104.28.x.x | **AS13335 Cloudflare** | **false** | YOK — tüketici çıkışı |
| Opera VPN EU (opera_vpn.py) | 77.111.247.32 | AS205016 HERN Labs | **true** | VAR — ASN engelini AŞMAZ |
| Hola (hola_vpn.py) | residential P2P | ülkedeş AS | — | temiz ama ücretsizde 407 sıkıyor |

Sonuç: **ASN engeli için WARP**. ip-api `proxy=true` gösterebilir (paylaşımlı
VPN IP'si) ama `hosting=false` = datacenter damgası yok → Cloudflare/YouTube
engelleri kalkar (repo TEST_RESULTS §8-11 ile uyumlu). iphey/pixelscan gibi
itibar skoru veren sitelerde paylaşımlı WARP IP'si MX düşürebilir; residential
(Hola ücretli katmanı) tek çare.

### WARP operasyon dersleri

- Tüneli kapat/aç yapmayın: Cloudflare kaynak IP'ye handshake rate-limit
  koyar (~5 dk, tekrarlarsa daha uzun). Betik hata mesajında söylüyor.
- ip-api.com tarayıcının IPv6 bağlantısına **boş JSON** döner → araç ipwho.is
  kullanıyor (https + dual-stack).

## Kaynaklar (2026-12-07 açıldı)

- github.com/daijro/camoufox — v159.0-beta.43'e kadar aktif
- github.com/Kaliiiiiiiiii-Vinyzu/patchright — 5,4k yıldız, Apache-2.0
- github.com/ultrafunkamsterdam/nodriver — AGPL-3.0
- github.com/daijro/browserforge — parmak izi üreteci (Apify veri seti)
- github.com/lexiforest/curl_cffi — TLS taklidi (Net_Stealth'de zaten var)
- github.com/ianlpaterson/anti-detect-browser-bench — bağımsız benchmark
- ianlpaterson.com/blog/anti-detect-browser-benchmark-patchright-nodriver-curl-cffi
- github.com/rebrowser/rebrowser-patches — Runtime.enable yaması (öldü,
  ders olarak duruyor)
- github.com/fingerprintjs/botd + fingerprintjs.github.io/BotD/main — tespit
- github.com/CloakHQ/cloakbrowser — güçlü ama lisanslı (elendi, not düşüldü)
- github.com/donutbrowser/donut — otomasyonsuz anti-detect (ajan için değil)
- BotD playground: fingerprintjs.github.io/BotD/main
- bot.sannysoft.com, browserscan.net/bot-detection, tls.peet.ws/api/clean,
  abrahamjuliot.github.io/creepjs, iphey.com, pixelscan.net
