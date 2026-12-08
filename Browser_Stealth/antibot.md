# antibot.md — Antibot Tarayıcı Yetenekleri: GitHub Araştırması + Algoritma Kataloğu

> **Amaç:** AI ajanının kendi sanal PC'sinde / workspace'inde site gezmesi, istek atması
> sırasında **bot olarak anlaşılmaması**. Bu döküman GitHub'daki tüm ilgili projeleri
> kataloglar; içlerindeki **algoritma ve fonksiyonları birleştirip** tek tool yapacağımız
> için her projeden **ne alınacağı** yazılıdır.
>
> **Araştırma tarihi:** 2026-12-07 · **Yöntem:** GitHub Search/Repos API (yıldız sıralı
> tarama, 25+ sorgu), kurasyon listeleri (TheGP/untidetect-tools), bağımsız benchmark
> (techinz/browsers-benchmark, 2026-12-01 koşusu) ve AI_TOOLS canlı testleri (2026-12-07).
> Tüm yıldız sayıları API'den aynı gün doğrulandı.

---

## 1. Düşman haritası: bizi yakalayan 7 katman

Antibot sistemleri (Cloudflare Bot Management/Turnstile, DataDome, Akamai, Kasada,
PerimeterX/HUMAN, F5 Shape, reCAPTCHA v3, fingerprintjs Pro) bizi şu katmanlarda arar:

| # | Katman | Sinyal | Kim çözüyor |
|---|--------|--------|-------------|
| 1 | **IP / ASN** | datacenter ASN (AWS/Alibaba), `hosting=true`, VPN işaretli IP, IP reputation | WARP (AS13335, hosting=FALSE), residential proxy |
| 2 | **DNS / sızıntı** | DNS leak, WebRTC STUN gerçek IP'yi sızdırır | WebRTC engeli, disable_non_proxied_udp |
| 3 | **TLS / HTTP2** | JA3/JA4 ClientHello imzası ≠ gerçek tarayıcı, HTTP/2 SETTINGS frame sırası | curl_cffi, tls-client, gerçek Chrome binary |
| 4 | **HTTP başlıkları** | Başlık sırası, sec-ch-ua, Accept-Language ↔ IP konumu tutarlılığı | identity üretici (header order + eş zamanlı dil) |
| 5 | **JS / CDP sızıntıları** | `navigator.webdriver=true`, CDP `Runtime.enable` çağrısı, `cdc_` property, `HeadlessChrome` UA, descriptor override, `document.$cdc_...` | patchright (protokol seviyesi), nodriver (saf CDP), Xvfb headed |
| 6 | **Parmak izi** | canvas/WebGL (SwiftShader!), fontlar, AudioContext, ekran+availHeight, hardwareConcurrency, deviceMemory, timezone ↔ IP, UA sürümü ↔ brands sürümü | Camoufox (C++ seviyesi), BrowserForge (istatistiksel üretim) |
| 7 | **Davranış** | Mouse yolu (düz çizgi!), klavye ritmi, `history.length`, scroll deseni, hızsız tıklama | ghost-cursor (bezier+overshoot), WindMouse |

**Altın kural:** JS ile property override etmek (`Object.defineProperty`) artık yakalanıyor
(BotD "detectNavigatorAPIs", anti-mage "runtime coherence"). Çözümler ya **protokol
seviyesinde** (patchright) ya **C++ seviyesinde** (Camoufox) ya da **gerçek ortam**
(Xvfb + gerçek Chrome) olmak zorunda. Bu yüzden kataloğumuzda "engine-level" projeler
üstte, "init script" projeleri tamamlayıcı olarak duruyor.

---

## 2. Proje kataloğu

### 2.1 Engine-level anti-detect tarayıcılar (C++ kaynak yamalı)

En güçlü sınıf: parmak izini JS yamasıyla değil, **motorun kaynağında** üretiyorlar.

| Proje | ★ | Durum (2026-12-07) | Ne yapıyor | Bizden ne alınacak |
|---|---|---|---|---|
| [CloakHQ/CloakBrowser](https://github.com/CloakHQ/CloakBrowser) | 35,6k | aktif (12-05) | Stealth Chromium, "drop-in Playwright replacement", source-level fingerprint patch'leri (108 C++ yaması iddiası) | Patch listesi referansı; ama **lisans anahtarı + e-posta ister** (free tier kısıtlı) → açık zincir için elendi, patch fikirleri alınacak |
| [daijro/camoufox](https://github.com/daijro/camoufox) | 14,3k | aktif (12-04), v158 | Firefox'u C++ seviyesinde yamar; `geoip=True` ile timezone+locale+WebRTC+geolocation'i exit IP'sinden otomatik eşler | **AI_TOOLS'ta canlı test edildi, 7/7 PASS (WARP ile)** → ana motor. Kullanıcı "artık işe yaramıyor" dedi; benchmark'ta hâlâ top-3 (86.3) — **durum: ÇALIŞIYOR** |
| [jo-inc/camofox-browser](https://github.com/jo-inc/camofox-browser) | 12,6k | aktif (12-03) | Camoufox engine'ini npm'e sarıp headless "AI agent browser" yapar; Puppeteer/Playwright API | Camoufox'un Node.js hali gerekiyorsa; Python'da zaten bizde |
| [donutbrowser/donutbrowser](https://github.com/donutbrowser/donutbrowser) | 4,8k | aktif (12-06), v0.28.x | Rust yapımı Chromium (Wayfern fork) anti-detect, profil yönetimi | Otomasyon katmanı yok (Playwright'i sen bağlarsın) → profil izolasyon modeli alınabilir |
| [adryfish/fingerprint-chromium](https://github.com/adryfish/fingerprint-chromium) | 3,4k | aktif (12-04) | Ungoogled Chromium tabanlı açık kaynak parmak izi tarayıcısı | **TUR-4'TE TEST EDİLDİ (Browser_Stealth/browser_zoo.py 'fpchromium')**: Linux tar.xz kuruldu, CLI bayrakları (`--fingerprint=<seed> --fingerprint-platform=windows --disable-non-proxied-udp`) çalışıyor, navigator.platform=Win32 ✓ ama WARP ile **5/7** (iphey butterfly + pixelscan) — Chromium 150 yaşı/TLS'i takılıyor; C++ fp API referansı değerli |
| [botswin/BotBrowser](https://github.com/botswin/BotBrowser) | 2,7k | aktif (12-06) | Chromium C++ motor, "Unified Fingerprint Defense" (Cloudflare, Akamai, Kasada, Shape, DataDome, PerimeterX'e karşı) | **2026-12 TEŞHİS: ücretsiz hat KAPANDI** — 150+ sürümlerde profiller şifreli `.enc` + abonelik; `--fingerprint` JSON devri bitti. Yerine fury/clearcote (aşağıda) geçti |
| [oss-invisible/playwright](https://github.com/oss-invisible/playwright) ("invisible playwright") | 2,6k | aktif (12-07) | Patched Firefox + Playwright, source-level spoof; **bağımsız benchmark lideri (89.2, 0/9 yakalanma)** | Benchmark lideri; Camoufox alternatifi ikinci Firefox damarı; ghost-cursor entegrasyonu var |
| [ProxyShard/ShardBrowser](https://github.com/ProxyShard/ShardBrowser) | 1,9k | aktif (12-06) | Patched Chromium + Patchright CDP sürücü; parmak izi kütüphanesi + proxy'ye göre otomatik timezone/dil/konum | Benchmark 78.1; "proxy'ye göre otomatik kimlik" mimarisi bizde zaten var — teyit |
| [EchoHS/GeekezBrowser](https://github.com/EchoHS/GeekezBrowser) | 1,2k | aktif (11-01) | Electron+Puppeteer anti-detect, gömülü Xray-core (proxy katmanı tarayıcı içinde) | Xray-core gömme fikri: tarayıcı+proxy tek proses |
| [HeadlessXLabs/hexium-browser](https://github.com/HeadlessXLabs/hexium-browser) | 27 | alpha (11-07) | Patched Chromium 151, C++ persona, kalıcı profil | Erken aşama; izlenecek |
| [feder-cr/firefox-stealth](https://github.com/feder-cr/firefox-stealth) | — | listeli | mozilla-central'e karşı 15 C++ yaması (Canvas, WebGL, Fonts, Audio, WebRTC, Timezone) | **Firefox C++ yama seti** → Camoufox'a ek fingerprint alanları |
| [clearcotelabs/clearcote-browser](https://github.com/clearcotelabs/clearcote-browser) | 297 | aktif (12-04), BSD-3 | Açık build + lisanslı build; motor seviyesi parmak izi spoofing (de-Googled) | Benchmark'ta 5. (77.8); açık kaynak hali test edilebilir |
| [snaberino/pota-browser](https://github.com/snaberino/pota-browser) | — | kurasyon listesinde | Patched Chromium | Alternatif referans |
| [heretic-tech/apostate](https://github.com/heretic-tech/apostate) | 1k+ | **YENİ 12-08, GPL-3.0** | Chromium 155 fork; platform/GPU/font/voice/locale/tz C++'ta üretilir; Python paketi patchright üzerinden sürer; **MCP sunucusu AI ajanlara**; `fingerprint=<seed>` → her açılışta AYNI makine | **TUR-4'TE TEST EDİLDİ (browser_zoo.py 'apostate')**: Linux tar.zst (187MB) + `apostate install` + `apostate fonts install windows` → WARP ile **6/7** (tek fail iphey); teşhis: butterfly, GPU satırı 'ANGLE (Intel UHD...)' iddia ediyor ama GPU'suz VM'de render eşleşmiyor → **render tutarlılığı C++ persona'da da şart** (METHODS.md tur-4 §4); MCP entegrasyonu AI ajanlar için hazır avantaj |
| [furyteamtop/fury-antidetect-browser](https://github.com/furyteamtop/fury-antidetect-browser) | 242→**YENİ 12-07, v0.8.6 (12-07'de güncel!), AGPL-3.0** | Chromium 158 fork, açık kaynak anti-detect; C++ seviyesi parmak izi (BotBrowser'ın ücretsiz halefi hedefi) | **BotBrowser ücretlenince bunun yerine geçti**; 2026-12 release'leri: fury-core yalnız macOS-arm64 (104MB) + Windows-x64 (147MB), Linux'a YALNIZ fury-server (3MB) → **Linux masaüstü çekirdeği YOK, test edilemedi** (tur-4 teyit); macOS/Windows ajanlarında ilk tercih olabilir |
| [MaestroOfAutomation/AntidetectBrowserSolution](https://github.com/MaestroOfAutomation/AntidetectBrowserSolution) | 69 | **YENİ 12-07** | Chromium tabanlı antidetect çözüm seti | Motivasyon/kod incelemesi |
| [h4ckf0r0day/obscura](https://github.com/h4ckf0r0day/obscura) | 39,2k | aktif (12-07), Apache-2.0 | "AI ajanları için headless browser" — büyük topluluk, cloud-first | AI-tarayıcı pazarının büyüklüğü kanıtı; lokal kullanım araştırılacak |

**Benchmark sıralaması (bağımsız, 2026-12-01, techinz/browsers-benchmark):**
1. invisible-playwright headless — **89.2** (80% bypass, 0/9 test)
2. invisible-playwright — 88.1
3. **Camoufox headless — 86.3** (80% bypass, 0/9)
4. Camoufox — 81.2
5. ShardBrowser headless — 78.1
6. Clearcote headless — 77.8
7. Dolphin Anty (kapalı) — 76.2
8. Kameleo Chroma (kapalı) — 75.7

> Not: Kullanıcının "Camoufox artık işe yaramıyor" bilgisine karşı: Aralık 2026
> bağımsız benchmark'ında Camoufox hâlâ açık kaynaklar arasında 1-2 sırada; AI_TOOLS
> canlı testinde WARP ile 7/7 geçti. Sorun Camoufox'un kendisi değil, **IP/ASN
> katmanı ve headless kullanımı** — doğru zincirle çalışıyor. (Bazı WAF'lar Firefox'u
> hedefliyorsa Chromium damarı da beslenmeli.)

### 2.2 Yamalı otomasyon kütüphaneleri (driver seviyesi)

| Proje | ★ | Durum | Ne yapıyor | Bizden ne alınacak |
|---|---|---|---|---|
| [D4Vinci/Scrapling](https://github.com/D4Vinci/Scrapling) | **108,4k** | çok aktif (12-06) | Tüm scrapping stack'i: `stealthy` fetcher (Camoufox tabanlı) CDP leak bypass + WebRTC + **izole JS execution**; AI Skill ZIP + MCP server | **stealthy fetcher'ın izole JS mimarisi** + AI Skill/MCP dağıtım modeli |
| [SeleniumBase](https://github.com/seleniumbase/SeleniumBase) | 13,3k | aktif (12-07) | UC Mode ile undetected Selenium | UC Mode flag seti referansı |
| [ultrafunkamsterdam/undetected-chromedriver](https://github.com/ultrafunkamsterdam/undetected-chromedriver) | 12,9k | **PASF: son push 2025-07 → ölü** | Tarihi cdc_ yaması + `--enable-automation` sökümü | Sadece tarih ders: binary patch yaklaşımının sınırları |
| [g1879/DrissionPage](https://github.com/g1879/DrissionPage) | 12,6k | aktif (11-28) | Chromium'u kendi protokolüyle süren Çin ekosistemi aracı | Alternatif sürücü mimarisi |
| [pinchtab/pinchtab](https://github.com/pinchtab/pinchtab) | 10,6k | aktif (11-24) | Çoklu instance orkestrasyon + gelişmiş stealth injection | **Çoklu profil/orkestrasyon katmanı** (paralel ajan taraması) |
| [autoscrape-labs/pydoll](https://github.com/autoscrape-labs/pydoll) | 7,2k | aktif (11-08) | WebDriver'sız, doğrudan CDP asenkron otomasyon | CDP doğrudan kullanım deseni (nodriver benzeri) |
| [Kaliiiiiiiiii-Vinyzu/patchright](https://github.com/Kaliiiiiiiiii-Vinyzu/patchright) | 5,4k (+py 1,6k, +node 820) | aktif (12-02) | Playwright fork: `Runtime.enable` + `Console.enable` sızıntısını **protokol seviyesinde** kapatır, isolated world, webdriver=false | **AI_TOOLS ana motoru**. DİKKAT: `add_init_script` bilinçli çalışmaz → JS parmak izi yaması chrome motoruna yapılıyor |
| [ultrafunkamsterdam/nodriver](https://github.com/ultrafunkamsterdam/nodriver) | 5,0k | aktif (10-26) | UC'nin halefi; framework'süz saf CDP; en az iz | İkinci şans motoru; **AGPL-3.0 lisansına dikkat** |
| [omkarcloud/botasaurus](https://github.com/omkarcloud/botasaurus) | 5,9k | aktif (11-13) | "Undefeatable scraper" framework: proxy, captcha, fingerprint hepsi gömülü | Gömülü anti-detect kombinasyon mimarisi |
| [rebrowser/rebrowser-patches](https://github.com/rebrowser/rebrowser-patches) | 1,5k | **aktif (11-02)** — GUIDE.md'deki "2024'te öldü" bilgisi GÜNCEL DEĞİL | Puppeteer+Playwright'e `Runtime.enable` leak yaması | CDP leak patch tekniği; rebrowser-antibot-testleri test repertuvarı |
| [cdpdriver/zendriver](https://github.com/cdpdriver/zendriver) | 1,5k | aktif (12-05) | nodriver fork, async-first, güncel | nodriver durursa yedek damar |
| [berstend/puppeteer-extra](https://github.com/berstend/puppeteer-extra) | 7,4k | **PASF: 2024-07'den beri push yok** | Efsane stealth plugin sistemi | **18+ evasion modül kataloğu hâlâ kıymetli** (aşağıda 4.1) |
| [tinyfish-io/tf-playwright-stealth](https://github.com/tinyfish-io/tf-playwright-stealth) | — | benchmark listesinde | Playwright init script kataloğu | Tek başına yetersiz (descriptor override yakalanır) — sadece tamamlayıcı |

### 2.3 Parmak izi üretimi / enjeksiyonu

| Proje | ★ | Durum | Ne yapıyor | Bizden ne alınacak |
|---|---|---|---|---|
| [apify/fingerprint-suite](https://github.com/apify/fingerprint-suite) | 2,7k | aktif (12-03) | `fingerprint-generator` (gerçek ziyaretçi verisinden tutarlı FP üretir: UA+screen+dil+headers) + `fingerprint-injector` (context'e init script ile **her dokümandan önce** enjekte eder) | Generator'ın veri modeli + header order üretimi; injector'ın browser-pool hook'ları |
| [daijro/browserforge](https://github.com/daijro/browserforge) | 1,3k | aktif (10-29) | ~1M gerçek ziyaretçi dağılımından tutarlı parmak izi (UA+platform+ekran+dil+GPU) | **AI_TOOLS'ta zaten kullanılıyor** — parmak izi damarı bu |
| [CheshireCaat/puppeteer-with-fingerprints](https://github.com/CheshireCaat/puppeteer-with-fingerprints) | — | kurasyon listesinde | Bablosoft parmak izi veritabanını Puppeteer'a bağlar | Yıldız doğrulanamadı; PerfectCanvas yaklaşımı için referans |
| Bablosoft PerfectCanvas (kapalı) | — | servis | **Gerçek cihazlardan toplanmış canvas/WebGL render verisi** enjekte eder | Fikir: canvas'a noise yerine GERÇEK veri — anti-mage'in "runtime coherence"ından kurtulmanın yolu |
| **AI_TOOLS `Net_Stealth/identity.py`** | — | bizde | `fetch_latest_versions()` + `build_accept_language()` + `sec_ch_ua()` + `generate()` → tutarlı header kimliği | Kendi üreticimiz; fingerprint-suite'in veri modeliyle zenginleştirilecek |

### 2.4 Ağ katmanı: TLS / HTTP2 kimliklendirme (tarayıcısız istekler)

| Proje | ★ | Durum | Ne yapıyor | Bizden ne alınacak |
|---|---|---|---|---|
| [lexiforest/curl_cffi](https://github.com/lexiforest/curl_cffi) | 7,0k | çok aktif (12-07) | curl-impersonate fork'unun Python bağı; Chrome/Safari TLS+JA3+HTTP2+başlık sırası birebir; WebSocket de aynı session'dan | **AI_TOOLS `Net_Stealth/stealth_get.py` zaten kullanıyor** → sürüm hedefleri güncel tutulacak |
| [lwthiker/curl-impersonate](https://github.com/lwthiker/curl-impersonate) | 7,3k | **PASF (2024-07)**; ruhu curl_cffi'de yaşıyor | Orijinal TLS impersonation derlemeleri | Tarihi referans |
| [XTLS/Xray-core](https://github.com/XTLS/Xray-core) | 43,4k | çok aktif (12-07) | VLESS/Reality protokollü proxy çekirdeği | **GeekezBrowser'da gömülü** — WARP'tan sonra ikinci ASN damarı olarak incelenebilir |
| [FlareSolverr/FlareSolverr](https://github.com/FlareSolverr/FlareSolverr) | 16,4k | aktif (10-24) | Proxy sunucu: Cloudflare challenge'ı gerçek tarayıcıda çözüp cookie döner | Challenge-cookie farm'ı modeli |
| [ThePhaseless/Byparr](https://github.com/ThePhaseless/Byparr) | 2,2k | aktif (12-06) | Hafif FlareSolverr V2 alternatifi | Daha ucuz challenge servisi |
| [refraction-networking/utls](https://github.com/refraction-networking/utls) | 2,7k | aktif (11-18) | Go TLS kütüphanesi: JA3 fingerprint'i elle kurmanı sağlar | tls-client'ın temeli |
| [bogdanfinn/tls-client](https://github.com/bogdanfinn/tls-client) | — (API'den doğrulanamadı, repo aktif) | aktif | Go HTTP client; HTTP/1.1-2-3, tarayıcı TLS profilleri | hrequests'in motoru |
| [sardanioss/httpcloak](https://github.com/sardanioss/httpcloak) | 1,4k | aktif (11-14) | Go TLS kimlik gizleme katmanı | Alternatif damar |
| [deedy5/primp](https://github.com/deedy5/primp) | 642 | aktif (12-02) | Rust impersonation client | Rust gerekiyorsa |
| [daijro/hrequests](https://github.com/daijro/hrequests) | 1,0k | **PASF (2024-12)** | requests API'si + tls-client + gerçek tarayıcı fallback | Tarihi referans; aynı yazarın camoufox'u tercih edilir |
| [NotChaosuu/wafprobe](https://github.com/NotChaosuu/wafprobe) | — | aktif | İstek başına TEK fingerprint sinyali değiştirip 403'ün hangi sinyalden geldiğini bulur (27 vendor) | **Teşhis aracı**: hangi WAF neye bakıyor → tool'a "diagnose" modu |
| [apify/got-scraping](https://github.com/apify/got-scraping) / [CycleTLS](https://github.com/Danny-Dasilva/CycleTLS) | — | — | Node.js damarları | Node tarafı gerekiyorsa |

### 2.5 CAPTCHA / challenge çözücüler

| Proje | ★ | Durum | Ne yapıyor | Bizden ne alınacak |
|---|---|---|---|---|
| [NopeCHALLC/nopecha-extension](https://github.com/NopeCHALLC/nopecha-extension) | 11,2k | aktif (10-02) | Tarayıcı extension'ı olarak captcha çözücü (ücretli API'si var) | Extension enjeksiyon yaklaşımı |
| [chris124567/cfsolve](https://github.com/chris124567/cfsolve) | 1,0k | aktif (12-04) | **Rust ile full-reverse edilmiş, request-based** Turnstile/challenge çözücü | Turnstile sensor-data üretim mantığı |
| [Theyka/Turnstile-Solver](https://github.com/Theyka/Turnstile-Solver) | 993 | aktif (10-28) | Patchright tabanlı çok thread'li Turnstile çözücü + API | Patchright ile çözüm deseni |
| [xHossein/PyPasser](https://github.com/xHossein/PyPasser) | 649 | aktif (10-24) | Ücretsiz captcha çözücü (reCAPTCHA v2/v3, GeeTest v4...) | Algorithm referansı |
| [xvertile/akamai-bmp-generator](https://github.com/xvertile/akamai-bmp-generator) | 479 | 2026-05 | Akamai BMP sensor data üretimi | En zor vendor için joker kart |
| [techinz/playwright-captcha](https://github.com/techinz/playwright-captcha) | 376 | aktif (12-07), PyPI 0.1.5 | Playwright için Turnstile+Interstitial otomasyonu; **ClickSolver ÜCRETSİZ+lokal**, camoufox/patchright/playwright FrameworkType'ları | **AI_TOOLS'a entegre edildi** (`cf_challenge.py --solver pwcaptcha`) — Cloudflare Interstitial + Turnstile için canlı test ediliyor |
| [D3-vin/Turnstile-Solver-NEW](https://github.com/D3-vin/Turnstile-Solver-NEW) | 330 | aktif (10-23) | REST API'li Turnstile+IUAM çözücü, proxy rotasyonlu | Servis mimarisi |
| [Esonhugh/pydoll-cf-waf-bypasser-skills](https://github.com/Esonhugh/pydoll-cf-waf-bypasser-skills) | 260 | 2026-08 | pydoll tabanlı CF/WAF bypass skill'i | AI-skill formatında WAF bypass |
| [2captcha/2captcha-python](https://github.com/2captcha/2captcha-python) | 815 | aktif (10-20) | Ücretli captcha API | Son çare fallback (ücretli) |
| [henryzawadzki6542/cloudflare-turnstile-bypass](https://github.com/henryzawadzki6542/cloudflare-turnstile-bypass) | 233 | **YENİ 12-02**, MIT | Python: sitekey bulma + geçerli cf-turnstile-token üretimi | Token üretim hattı |
| [ismoiloffS/EzSolver](https://github.com/ismoiloffS/EzSolver) | 167 | **YENİ 10-29**, MIT | Turnstile çözücü — gerçek Chrome, ücretli API YOK, lokal | Lokal çözüm deseni |
| [moonfy/moonfy.github.io](https://github.com/moonfy/moonfy.github.io) | 525 | 11-23 | hcaptcha/recaptcha/turnstile/5s çözücü karşılaştırması | Kaynak |

### 2.6 İnsanlaştırma (davranış katmanı)

| Proje | ★ | Durum | Ne yapıyor | Bizden ne alınacak |
|---|---|---|---|---|
| [Xetera/ghost-cursor](https://github.com/Xetera/ghost-cursor) | 1,6k | aktif (11-04) | Bezier eğrileri + gerçekçi hızlanma + overshoot'lu mouse yolu | **Ana insanlaştırma motoru olarak eklenecek** (7. katman) |
| [MIMIC-LOGICS/Mouse-Synthesizer](https://github.com/MIMIC-LOGICS/Mouse-Synthesizer) | 108 | 2023 | İnsan eli biyomekaniği teorisine dayalı hareket | Biyomekanik model referansı |
| [puffinsoft/mousecrack](https://github.com/puffinsoft/mousecrack) | 86 | 2026-08 | Deep learning ile insan mouse hareketi | ML yaklaşımı |
| [ck0i/SigmaDrift](https://github.com/ck0i/SigmaDrift) | 80 | aktif (10-08) | WindMouse'un önünde biyomekanik hareket algoritması | WindMouse v2 |
| [AsfhtgkDavid/windmouse](https://github.com/AsfhtgkDavid/windmouse) | 71 | aktif (10-06) | WindMouse algoritması implementasyonu | Klasik, hafif çözüm |
| [Tomotsugu-dev/HumanMoveMouse](https://github.com/Tomotsugu-dev/HumanMoveMouse) | 65 | aktif (10-04) | 300 gerçek insan örneğinden istatistik model | Gerçek veri dağılımı |
| [jason-snell/humanized-cursor-trajectory-gen](https://github.com/jason-snell/humanized-cursor-trajectory-gen) | 54 | 2026-05 | ONNX model ile cursor yolu | ML-model yaklaşımı |
| [patrikoss/pyclick](https://github.com/patrikoss/pyclick) | 195 | pasif (2023) | Python mouse üretimi | Tarihi |
| [kkoooqq/fakebrowser](https://github.com/kkoooqq/fakebrowser) | — | kurasyon listesinde | Puppeteer + insan davranışı + site sahipleri için `dumpDD.js` parmak izi toplayıcı | Hem insanlaştırma hem **kendi tarafımızda FP doğrulama** aracı |
| [riflosnake/HumanCursor](https://github.com/riflosnake/HumanCursor) / [CloverLabsAI/human-cursor](https://github.com/CloverLabsAI/human-cursor) | — | — | Python ghost-cursor karşılığı | Python damarı |
| [TheGP/Imposter](https://github.com/TheGP/Imposter) | — | geliştirmede | Sayfada insan aksiyonu emülasyonu | İzlenecek |
| [dougwithseismic/npm-definitely-not-a-robot](https://github.com/dougwithseismic/npm-definitely-not-a-robot) / [force-adverse/puppeteer-humanize](https://github.com/force-adverse/puppeteer-humanize) | — | — | Puppeteer humanize | Referans |

### 2.7 AI ajanları için tarayıcı projeleri (kullanım senaryomuzun kalbi)

| Proje | ★ | Durum | Ne yapıyor | Bizden ne alınacak |
|---|---|---|---|---|
| [browser-use/browser-use](https://github.com/browser-use/browser-use) | **122,8k** | çok aktif (12-05), MIT | Açık kaynak AI ajan tarayıcı altyapısı (Python+TS); cloud tarafında stealth + CAPTCHA çözümü + residential proxy'li $0.06/saat browser | **AI ajan katmanı**: Browser_Stealth motorlarını browser-use'a motor olarak bağlamak → ajan doğal şekilde antibot gezsin |
| [D4Vinci/Scrapling](https://github.com/D4Vinci/Scrapling) | **108,4k** | çok aktif (12-06) | stealthy fetcher + **resmî AI Skill ZIP + MCP server** ("Claude Code, Codex, Hermes, Openclaw'a yapıştır" talimatı) | Skill/MCP dağıtım formatı birebir taklit edilecek |
| [browserbase/stagehand](https://github.com/browserbase/stagehand) | 26,3k | çok aktif (12-07) | AI ajan SDK'sı (`act/extract/observe`), Claude Code/Codex entegrasyonlu | Ajan API tasarımı referansı |
| [browser-use/jev-ultrafast](https://github.com/browser-use/jev-ultrafast) | 24,9k | aktif | "En hızlı ve en ucuz web ajan" | Hız odaklı mimari |
| [browser-use/browser-harness](https://github.com/browser-use/browser-harness) | 19,4k | aktif | Claude Code/Codex/Cursor'ı **giriş yapılmış gerçek Chrome'una** bağlar | "Gerçek tarayıcıyı ajana verme" modeli — sanal PC senaryosuyla birebir uyumlu |
| [apify/crawlee](https://github.com/apify/crawlee) | 26,7k | çok aktif (12-07) | Crawler framework; fingerprint-suite entegrasyonlu browser-pool | Pool+fingerprint hook'ları |
| [pinchtab/pinchtab](https://github.com/pinchtab/pinchtab) | 10,6k | aktif (11-24) | Çoklu browser instance orkestrasyonu, stealth injection | Paralel ajan taraması orkestrasyonu |
| [steel-dev/steel-browser](https://github.com/steel-dev/steel-browser) | 8,1k | aktif (12-05) | AI ajanlar için açık kaynak Browser API (sandbox) | Self-host browser-API modeli |
| [vibheksoni/stealth-browser-mcp](https://github.com/vibheksoni/stealth-browser-mcp) | 3,4k | aktif (11-30) | AI ajanları için MCP + CDP üzerinden stealth otomasyon (nav, network hook, DOM) | **MCP sunucu mimarisi** — AI_TOOLS aracının MCP'si böyle olacak |
| [Anakin-Inc/anakin](https://github.com/Anakin-Inc/anakin) | 3,7k | 2026-08 | Anti-detect browser'lı scraping API | Servis modeli |
| [saifyxpro/HeadlessX](https://github.com/saifyxpro/HeadlessX) | 2,4k | aktif (11-30) | **Camoufox tabanlı** self-hosted platform, "0% detection" | Camoufox'un platformlaşması — doğrulama |
| [oss-invisible/playwright_mcp](https://github.com/oss-invisible/playwright_mcp) | 693 | aktif (11-24) | Anti-bot'ların göremediği Playwright MCP server | MCP + engine ikilisi |
| [Bin-Huang/camoufox-cli](https://github.com/Bin-Huang/camoufox-cli) | 366 | aktif (11-10) | **AI ajan Skill'i olarak** anti-detect browser CLI (Grade-A puan almış skill) | Skill formatı: `camoufox-cli skill` → kullanım kılavuzu basar; AI_TOOLS SKILL.md formatıyla aynı fikir |
| [ombralabs/ombra](https://github.com/ombralabs/ombra) | 280 | aktif (11-28) | 8 dilde stealth SDK (Python, Node, .NET, Java, Go, PHP, Ruby, Rust) | Çok dilli dağıtım |
| [unbrowse-ai/unbrowse](https://github.com/unbrowse-ai/unbrowse) | 964 | aktif (12-05) | Ajanları antibot'u tamamen atlayıp uygulama API'lerine direkt bağlar | "Antibot'a hiç girme" alternatif damarı |
| [Esonhugh/pydoll-cf-waf-bypasser-skills](https://github.com/Esonhugh/pydoll-cf-waf-bypasser-skills) | 260 | 2026-08 | pydoll tabanlı CF bypass skill | WAF bypass skill şablonu |
| [germondai/trawl](https://github.com/germondai/trawl) | 1,3k | **YENİ 12-06**, AGPL-3.0 | Self-hosted scraping motoru — "her JS challenge & captcha'yı geçer: Cloudflare, Turnstile..." | Self-hosted challenge motoru mimarisi |
| [WhiteNightShadow/camoufox-reverse-mcp](https://github.com/WhiteNightShadow/camoufox-reverse-mcp) | 599 | **YENİ 12-07** | Camoufox üstüne 39 JS-araç + C++ katmanı JSVMP parmak izi takibi — MCP server | MCP + engine katmanı kombinasyonu |
| [whit3rabbit/camoufox-mcp](https://github.com/whit3rabbit/camoufox-mcp) | 60 | **YENİ 12-06** | Camoufox MCP server | MCP şablonu |
| [sardanioss/httpcloak](https://github.com/sardanioss/httpcloak) | 1,4k | **YENİ 11-14** | Go HTTP client — tarayıcıyla birebir TLS/HTTP2 parmak izi | Go damarı (TLS katmanı) |
| [cloutlab-studio/cloutfox](https://github.com/cloutlab-studio/cloutfox) | 77 | **YENİ 12-04** | Camoufox üstüne ücretsiz antidetect profil yöneticisi (parmak izi/proxy/cookıe) | Profil izolasyon deseni |
| [chienbm98/foxprofile](https://github.com/chienbm98/foxprofile) | 216 | **YENİ 12-03** | Ücretsiz antidetect profil yöneticisi | Profil izolasyon deseni |

### 2.8 Tespit tarafı (düşmanı anlamak + kendimizi test etmek)

| Proje | ★ | Ne yapıyor | Neden önemli bize |
|---|---|---|---|
| [fingerprintjs/fingerprintjs](https://github.com/fingerprintjs/fingerprintjs) | 28,9k | Açık kaynak parmak izi kütüphanesi | Sinyallerin kaynağını öğrenmek |
| [jason5ng32/MyIP](https://github.com/jason5ng32/MyIP) | 12,5k | Self-host IP kalitesi/ASN/WebRTC/DNS leak test aracı | **AI_TOOLS test süitine self-host kopyalanabilir** |
| [niespodd/browser-fingerprinting](https://github.com/niespodd/browser-fingerprinting) | 5,2k | Bot protection sistemlerinin analizi + countermeasure'ları | En derin teknik analiz koleksiyonu |
| [N4darae/anti-mage](https://github.com/N4darae/anti-mage) | 2,0k | Anti-detect browser'ları **runtime coherence** ile yakalar | Parmak izi değerleri ARASINDAKİ tutarlılığı bozmamak için kendi FP doğrulayıcımız |
| [TheGP/untidetect-tools](https://github.com/TheGP/untidetect-tools) | 2,1k | Kurasyon listesi (browser, lib, humanizer, captcha, proxy, SMS) | Bu dökümanın kaynaklarından biri |
| [scrapfly/Antibot-Detector](https://github.com/scrapfly/Antibot-Detector) | 646 | URL'ye bakıp sitede hangi antibot sistemi + fingerprint tekniği var dediğir | Hedef analizi motoru |
| [techinz/browsers-benchmark](https://github.com/techinz/browsers-benchmark) | 463 | 40 setup, 9 bot testi, 31 gerçek Cloudflare hedefi; her motora skor | **Test metodolojisi birebir alınacak** (bkz. 5. bölüm) |
| [ttlns/brotector](https://github.com/ttlns/brotector) | 283 | "En gelişmiş" webdriver dedektörü | En sert test ortamı |
| [rebrowser/rebrowser-bot-detector](https://github.com/rebrowser/rebrowser-bot-detector) | 168 | Otomasyon görevleri yaptırıp seni yakalamaya çalışır | Davranış testi |

**Kendini test siteleri (test süitimize girecek):** bot.sannysoft.com · BotD (fingerprintjs) ·
browserscan.net/bot-detection · tls.peet.ws (JA4+HTTP2) · abrahamjuliot.github.io/creepjs ·
pixelscan.net · iphey.com · coveryourtracks.eff.org · browserleaks.com ·
bot.incolumitas.com · bot-detector.rebrowser.net · CleanTalk · APIVoid ·
Fingerprint-Scan · DeviceAndBrowserInfo · undetectedlabs.com/tools/stealth +
/proxy + /echo · ipqualityscore.com · dnsleaktest.com · WebRTC leak testleri

---

## 3. Algoritma & fonksiyon kataloğu (birleştirilecek envanter)

Birleşik tool'a **hangi projeden hangi algoritma/fonksiyon** girecek — sırayla:

1. **`Runtime.enable` + `Console.enable` sızıntısını protokol seviyesinde kapatma**
   → patchright (uygulandı) + rebrowser-patches'in IsolatedWorld tekniği (CDP event
   dinleme, `Runtime.enable` çağırmadan). Chrome motoru zaten patchright; saf CDP
   gerektiren yerlerde nodriver.

2. **Headless'i tamamen terk → Xvfb'de headed**
   → AI_TOOLS Browser_Stealth (uygulandı). HeadlessChrome UA, `navigator.userAgentData`
   yokluğu, headless font eksikleri kökten çözülür.

3. **Gerçek Chrome binary + JA4 eşitleme**
   → AI_TOOLS `setup` (uygulandı): dpkg -x ile kurulum, JA4 = `t13d1517h2_...` gerçek
   Chrome imzası; UA sürümü = brands sürümü = binary sürümü.

4. **C++ seviyesi parmak izi spoof seti**
   → Camoufox (ana) + BotBrowser'ın açık `patches/` klasörü + firefox-stealth'in 15
   yaması: canvas, WebGL, fontlar, AudioContext, ekran, locale, timezone, WebRTC.
   JS yaması YOK → descriptor override tespitinden (BotD) ve runtime coherence
   tespitinden (anti-mage) kaçınırız.

5. **geoip senkronizasyonu**
   → Camoufox `geoip=True`: timezone + WebRTC IP + geolocation + dil, exit IP'sinden
   otomatik. AI_TOOLS'ta `--tz-auto` ile de yapılıyor; ikisi teyit.

6. **İstatistiksel parmak izi üretimi**
   → BrowserForge (1M gerçek ziyaretçi) + fingerprint-generator veri modeli:
   UA + platform + ekran + dil + GPU + header order BİRBİRİYLE tutarlı tek kimlik.
   AI_TOOLS `identity.py`'nin `sec_ch_ua()`/`build_accept_language()` fonksiyonları
   fingerprint-suite'in header-order üretimiyle birleştirilecek.

7. **TLS/HTTP2 impersonation (tarayıcısız istekler)**
   → curl_cffi `impersonate="chrome"` (sürüm hedefleri güncel release'ten seçilir);
   `stealth_get.py` damarı. HTML yeterliyken tarayıcı AÇMA prensibi.

8. **ASN temizleme**
   → `Net_VPN/warp_vpn.py`: Cloudflare WARP (AS13335, hosting=FALSE) → datacenter
   damgası kalkar. Opera VPN ❌ (hosting=true), Hola ❌ (P2P risk), VPNGate ❌
   (reputation). Zincir: motor → SOCKS5 :1080 → WARP.

9. **WebRTC STUN bypass engeli**
   → `disable_non_proxied_udp` bayrağı + camoufox WebRTC exit-IP taklidi (uygulandı).

10. **Bezier mouse + overshoot (davranış katmanı — EKLENECEK)**
    → ghost-cursor: `createPath()` bezier, hızlanma, overshoot, rastgele tıklama
    noktası. Python damarında HumanCursor / WindMouse. Ajanın tıklamalarından önce
    yürütülecek.

11. **Turnstile/challenge çözümü — EKLENECEK**
    → tarayıcılı: Theyka/Turnstile-Solver (patchright) veya techinz/playwright-captcha;
    request-based (hızlı yol): cfsolve Rust reverse'i. Fallback: FlareSolverr servisi.

12. **WAF teşhis modu — EKLENECEK**
    → wafprobe yaklaşımı: istek başına tek sinyal değiştir → 403'ün kaynağını bul;
    + scrapfly/Antibot-Detector: hedef site hangi vendor'ı kullanıyor.

13. **Parmak izi iç-tutarlılık denetimi — EKLENECEK**
    → anti-mage'in "runtime coherence" saldırısını kendimize karşı çalıştır:
    üretilen FP'nin değerleri birbiriyle (GPU↔WebGL↔ekran, UA↔platform, tz↔dil↔konum)
    çelişmesin; kkoooqq/fakebrowser'in `dumpDD.js`'i ile FP dök → doğrula.

14. **İzole JS execution**
    → Scrapling stealthy fetcher: sayfa scriptleri enjekte edilen kodu görmesin diye
    izolasyon; bot taramalarına karşı ek katman.

15. **Test süiti genişletme**
    → techinz/browsers-benchmark metodolojisi: 9 bot test sitesi + gerçek korumalı
    hedefler (Cloudflare, DataDome, Akamai, Kasada, PerimeterX) + bypass-rate skoru.
    AI_TOOLS `check` komutu şu an 8 site; CleanTalk, APIVoid, Fingerprint-Scan,
    DeviceAndBrowserInfo, bot-detector.rebrowser.net eklenecek.

16. **AI ajan katmanı — EKLENECEK**
    → browser-use'a Browser_Stealth motoru bağlamak; + MCP server
    (vibheksoni/stealth-browser-mcp + oss-invisible/playwright_mcp mimarisi);
    + Skill formatı (Scrapling Skill ZIP + camoufox-cli "skill" komutu modeli):
    ajan SKILL.md'yi okur, `stealth_browser.py` çağırır.

---

## 4. Ölü / yetersiz kalan (ders alınıp kenara atılanlar)

- **undetected-chromedriver** — son push 2025-07; Selenium çağı kapandı → nodriver.
- **puppeteer-extra(-stealth)** — 2024-07'den beri push yok; init-script yaklaşımı
  modern dedektörlerce yakalanıyor. **AMA** 18 evasion modül listesi (chrome.app,
  chrome.csi, chrome.loadTimes, chrome.runtime, iframe.contentWindow, media.codecs,
  navigator.hardwareConcurrency, navigator.languages, navigator.permissions,
  navigator.plugins, sourceurl, user-agent-override, user-agent, webgl.vendor,
  webdriver, wheel smoothing...) hâlâ "hangi sinyal var" kontrol listesi olarak kıymetli.
- **hrequests** — 2024-12'den pasif; curl_cffi yeterli.
- **playwright-stealth / puppeteer-stealth tek başına** — descriptor override
  yakalanıyor (AI_TOOLS canlı testte "chrome" DIY motoru 56/57 kaldı, 1 tespit geldi).
- **Opera VPN** — datacenter işaretli (hosting=true) → ASN engelini GEÇMEZ (canlı test).
- **rebrowser-patches hakkında GUIDE.md'deki not** ("ölü, son commit 2024-09") güncel
  DEĞİL: API 2026-11-02 push gösteriyor → canlı, takip edilecek.
- **Camoufox "işe yaramıyor" söylentisi** — Aralık 2026 verisiyle DOĞRU DEĞİL;
  benchmark 86.3, canlı test 7/7. Asıl ölümlü katman: headless + datacenter IP.

## 5. Ölçüler: kim ne kadar geçiyor

**Bağımsız benchmark (2026-12-01, techinz/browsers-benchmark, 31 gerçek hedef):**
- invisible-playwright headless: **89.2** skor, 80% bypass, 0/9 bot testi
- Camoufox headless: **86.3**, 80% bypass, 0/9
- ShardBrowser headless: 78.1, 70%
- ianlpaterson.com benchmark'ı (31 Cloudflare hedefi): **nodriver tüm kapıları temiz geçen tek motor**
- Ticari anti-detect'ler (Dolphin 76.2, Kameleo 75.7, Octo 73.9) açık kaynak liderlerinden DAHA DÜŞÜK

**AI_TOOLS canlı testleri (2026-12-07, Alibaba HK datacenter IP tabanında):**

| Motor | Ağ | sannysoft | BotD | BrowserScan | TLS/JA4 | IP/ASN | iphey | pixelscan |
|---|---|---|---|---|---|---|---|---|
| playwright (baz) | direkt | FAIL | headless_chrome | Robot | gerçek değil | DC | boş | ? |
| patchright + FP | direkt | 57/57 | bot=false | Normal | gerçek Chrome JA4 | **DC** | MX boş | temiz* |
| patchright + FP | WARP | 57/57 | bot=false | Normal | gerçek Chrome JA4 | **temiz** | MX=0 | temiz* |
| chrome (DIY) | WARP | 56/57 | bot=false | **Robot** | gerçek | temiz | MX=0 | temiz* |
| **camoufox** | **WARP** | **57/57** | **bot=false** | **Normal** | **Firefox** | **temiz** | **MX=100** | **temiz*** |
| nodriver | WARP | 57/57 | bot=false | Normal | gerçek Chrome JA4 | temiz | verdict boş | — |

Sonuç formülü: **(patchright|camoufox) + Xvfb headed + BrowserForge FP + WARP** = ASN engeli
yok, bot tespiti yok. Zayıf halkalar sırayla: davranış katmanı (mouse), challenge
çözümü, parmak izi iç-tutarlılık denetimi — 3. bölümdeki eklenecekler tam bunlar.

### 5.1 İkinci canlı test turu (2026-12-07, ikinci oturum — motor karşılaştırması + VPN + Cloudflare)

Tam rapor: `antibot_test_results.md`. Özet matris:

| Kombinasyon | Süit sonucu | Not |
|---|---|---|
| playwright (baz) direkt | **1/7** | headless_chrome, Robot, DC IP |
| patchright direkt | **3/7** | BrowserScan `WebDriver Advance` yakalar |
| camoufox direkt | **6/7** | tek fail: DC IP (tarayıcı %100 temiz) |
| nodriver direkt | **5/7** | tek fail: DC IP |
| playwright + Opera | **2/7** | VPN tek başına yetmez — kanıtlandı |
| patchright + Opera | **4/7** | BrowserScan devam, iphey MX=0 |
| **camoufox + Opera** | **7/7 ✅** | tam geçiş |

VPN kalitesi (canlı): **Opera** (AS205016) ipwho'da temiz ama ip-api `hosting=True`
+ **Cloudflare challenge'ında işaretli**; **Hola** (DigitalOcean AS14061) ❌;
**VPNGate** rootsuz çalışmaz (TUN ister); **WARP** kazanan ama paylaşımlı IP'de
handshake churn cezasına duyarlı (tüneli asla restart etme).

Cloudflare duvarı (canlı): **normal CF koruması** her motor geçti; **curl_cffi
impersonate=chrome bile HTTP 200 aldı** (TLS katmanı). Ama **"her zaman challenge"
modu** (scrapingcourse demo'su) hiçbir kombinasyonu geçemedi (94 sn + fare hareketi
dahil) → **challenge çözücü (Turnstile-Solver/playwright-captcha) ZORUNLU**.

### 5.2 Üçüncü canlı tur (2026-12-07, üçüncü oturum — başarısızlar KURTARILDI)

**Girdi sorunu:** 5.1'deki başarısız kombinasyonlar (vanilla playwright 1/7,
patchright 3/7, patchright+Opera 4/7, playwright+Opera 2/7) geçer hale
getirilebilir mi? + tam 7 katman tool'larıyla + Cloudflare challenge.

**Yeni araçlar (hepsi AI_TOOLS Browser_Stealth/'a kodlandı):**
- `stealth_combo.py` — patchright-hard (CDP `Emulation.setUserAgentOverride`
  platform=Win32 + UA-CH metadata; JS yaması yok — patchright felsefesi),
  playwright-stealth (baz + TAM DIY stealth JS: prototype-seviye native
  görünümlü getter'lar, toString maskesi, WebGL/cores/RAM yaması, ignore
  --enable-automation), nodriver-hard (ham CDP `addScriptToEvaluateOnNewDocument`
  + Emulation UA override — Runtime.enable GEREKTİRMEZ), 19 kombinasyon matris
  koşucusu
- `human_behavior.py` — katman 7 (bezier+overshoot fare, ritimli klavye)
- `cf_challenge.py` — CF challenge aracı (dile bağımsız teşhis + insan tık
  çözücü + playwright-captcha ClickSolver entegre)

**Matris sonucu (19 kombinasyon):**

| Kombinasyon | 5.1 | 5.2 (yeni) | Kalan fail |
|---|---|---|---|
| playwright baz | 1/7 | 1/7 (teyit) | her şey |
| playwright-stealth | — | 5/7 | DC IP, iphey |
| **playwright-stealth + WARP/Hola/Opera** | 2/7 (opera) | **6/7** | iphey |
| patchright baz | 3/7 | 3/7 (teyit) | BrowserScan Robot (platform yalanı) |
| patchright-hard | — | 5/7 | DC IP, iphey |
| **patchright-hard + WARP/Hola/Opera** | 4/7 (opera) | **6/7** | iphey |
| nodriver baz | 5/7 | 5/7 (teyit) | DC IP, iphey |
| **nodriver-hard + WARP/Hola/Opera** | — | **6/7** | iphey |
| **camoufox + WARP/Hola/Opera** | 7/7 (opera) | **7/7** | — (şampiyon) |

**Teşhisler (kanıtlı):**
1. patchright'ta BrowserScan Robot = `navigator.platform Linux` ↔ UA Windows
   çelişkisi → CDP platform override ile KAPANDI (BrowserScan Normal oldu)
2. patchright add_init_script ÇALIŞMAZ; route-fulfill script'leri de
   çalıştırmaz (vanilla'da çalışıyor — çift kör test) → JS yaması için
   nodriver-hard (Runtime.enable'siz init script) kullan
3. Chrome 139+ `--enable-unsafe-swiftshader` şart (yoksa WebGL null)
4. BrowserForge arada `videoCard=None` üretir → yeniden üret (swiftshader/llvmpipe reddet)
5. **JS yamalı motorların tavanı iphey** (masking analizi); camoufox (C++)
   7/7 tutuyor → motor seçimi hâlâ: **camoufox ana, diğerleri taktiksel**
6. **Cloudflare challenge (canlı):** nowsecure.nl üç motorla DİREKT geçildi;
   scrapingcourse (aktif managed 403) **yalnız camoufox+WARP otomatik geçti**
   (6-12sn); interaktif Turnstile **patchright-hard + bezier insan tıkı ile
   TOKEN ALINDI** (2captcha demosunda kanıtlı — checkbox widget'ın SOL-ortası,
   alt-orta DEĞİL); JS-yamalı motora widget render edilmedi bile → **temiz
   oturum challenge'dan iyidir: turnstile çözmeye çalışma, oturumu temiz tut**
7. Turnstile demo widget'ları WARP çıkışında hiç render edilmiyor (CF riskli
   oturuma çözülebilir challenge sunmuyor) — playwright-captcha ClickSolver da
   bu yüzden "iframes not found" atıyor

**"Fingerprint mi VPN mi?" — KANITLANMIŞ CEVAP: ikisi de, ama ayrı ayrı
yetersiz:** patchright-hard tek başına 5/7 (IP çöker), playwright+Opera tek
başına VPN'le 2/7 (tarayıcı çöker); her ikisi birlikte 6/7; C++ parmak izi
(camoufox) + WARP = 7/7.

### 5.3 Dördüncü canlı tur (2026-12-08 — iphey'in kalbine inildi: whale/butterfly)

**Hedef:** 6/7'lik motorların tek fail'i iphey'i kırmak. **Yöntem: diferansiyel
teşhis** — geçen (camoufox) ve kalan motorların iphey raporları satır satır
karşılaştırıldı (iphey_diag.py: tam gövde + API + WebSocket yakalama; rapor
wss://api.iphey.com'dan ŞİFRELİ akıyor, çekirdek WASM'de — o yüzden tersine
mühendislik yerine diferansiyel deney yapıldı).

**Kök teşhisler (hepsi ölçüldü, tahmin değil):**
1. **WebRTC gerçek IP sızıntısı**: WARP aktifken `WebRTC IP: 47.57.232.232`
   (Alibaba = gerçek IP!). Chrome 158'de TÜM WebRTC bayrakları ölü
   (`--force-webrtc-ip-handling-policy`, `--disable-webrtc` dahil 4 kombinasyon
   test edildi, hepsi sızdırdı) → STUN UDP proxy'yi bypass ediyor.
   ÇÖZÜM: (a) `udpguard.c` (LD_PRELOAD, kendi yazdığımız — UDP paketlerini
   sessizce yutar) veya (b) JS candidate filtresi (uBlock tarzı srflx/relay
   yutma). İkisi de kanıtlandı: `WebRTC IP: null`.
2. **Linux font metrikleri**: iki Chrome motorun Client Rects/SVG metrikleri
   Linux'tu (SVG Computed Style 124.4063 vs camoufox 125.0000).
   ÇÖZÜM: `win_fonts.py` — GERÇEK Microsoft font dosyaları (corefonts + Wine
   klonları + GitHub LFS aynasından gerçek Segoe UI/Calibri/Candara/Consolas/
   Corbel/Constantia/Gadugi/Segoe MDL2 + fonttools ile klon yeniden adlandırma
   + FONTCONFIG_FILE beyaz listesi: 77 dosya/35 gerçek Windows ailesi,
   Linux fontları tarayıcıdan tamamen kaybolur).
3. **WebGL DERİN hash**: vendor/renderer yamalı motorun WebGL hash'i yamamsız
   SwiftShader koşusuyla BİREBİR AYDI (88106e7984aa0e8a) → hash getParameter
   CAPS'lerinden + render'dan hesaplanıyor. ÇÖZÜM: NVIDIA D3D11 caps seti
   (MAX_TEXTURE_SIZE 32768, FRAGMENT_UNIFORM 1024, STENCIL 8...) + gerçek
   RTX 4090 Windows kaydından uzantı listesi (fpgen) + Tor-RFP tarzı
   tohumlu readback randomizasyonu (tohum profilden → ziyaretler arası
   AYNI hash, kanıt: cc49d1a146a7c21 = cc49d1a146a7c21).
4. **CDP sidecar keşfi** (tur-2'nin mimari buluşu): patchright add_init_script
   VE ham CDP script'i blokluyor; Chrome 158 --load-extension'ı KALDIRDI;
   nodriver'ın init script kaydı navigasyonlarda ölü; Page.enable ÇAĞRILMADAN
   addScriptToEvaluateOnNewDocument çalışmıyor; script yalnız KAYDI YAPAN
   istemcinin navigasyonlarında çalışıyor. ÇÖZÜM: `cdp_sidecar.py` — ikinci
   ham websocket (Runtime.enable YOK → hasCDP=false), marker'lı target'a
   bağlanır, document_start'ta stealth_js_v3 + tam UA-CH + TZ kurar VE
   navigasyonu kendisi yapar → `patchright-ultra` motoru.
5. **Tutarlılık senkronu**: locale ↔ IP (en-HK ↔ WARP-HK), TZ ↔ IP (CDP
   override), kalıcı parmak izi profilleri (`~/.browser-stealth/profiles/` —
   iphey geçmiş tutuyor: GPU/ekran ziyaretten ziyarete değişirse
   'inconsistent' basıyor), Media Devices 4 cihaz, SAPI ses listesi,
   storage.estimate 512GB (sandbox kotası 10 anomaliydi).

**Yeni araçlar (repo'ya eklendi):** `cdp_sidecar.py` (ham CDP sidecar),
`udpguard.c/.so` (UDP yangın duvarı), `win_fonts.py` (Windows font evreni),
`iphey_diag.py` (derin teşhis), `warp_watchdog.sh` (WARP stall bakıcı),
`stealth_ext.py` (Chrome 158'de ölü yolu belgeleyen uzantı denemesi),
`patchright-ultra` motoru + `stealth_js_v3` (WebGL derin profil + readback
randomizasyonu + WebRTC filtresi + sesler/kota/cihazlar).

**KALAN DERS (tavan):** Chrome motorlarında whale/butterfly hâlâ direniyor —
kalan sinyal WebGL'in gerçek RENDER imzası (SwiftShader); camoufox'un C++
katmanı bu yüzden şampiyon. Chrome'un JS seviyesinden ulaşılamayan duvarı
burası; tam çözüm C++ kaynak yaması (camoufox/BotBrowser sınıfı).

### 5.4 Beşinci canlı tur (2026-12-08 — hayvanat bahçesi + direncin antisini kodlamak)

**Soru:** "direnen şeye antisini yapacak tool kodla (eklenti/dll/tls-tcp)"
+ "brave, chrome, opera, firefox bilindik browserleri dene" + "camoufox
gibi bilinmeyen anti-bot browserleri araştır dene" + "ungoogled + request
ile js challenge'i portla" + "AI'ın kullanabileceği TOOL yap".

**Zoo matrisi (7 gerçek tarayıcı × WARP; kanıt: evidence/zoo_results/):**

| Motor | Sonuç | Tek cümle teşhis |
|---|---|---|
| brave-vanilla | 6/7 | Brave'in kendi farbling'i sannysoft/botd/browserscan'ı tek başına geçiyor; iphey butterfly |
| brave-stealth | 6/7 | tur-3 yığını ek katkı yapamıyor — duvar tarayıcı değil, render imzası |
| opera-vanilla | 6/7 | 142 bile; Opera'nın kendi kimlik tutarlılığı güçlü |
| opera-stealth | 5/7 | 142'ye 158 CDP UA basmak pixelscan'i bozuyor (uyumsuz kimlik) |
| firefox-vanilla | 1/7 | geckodriver webdriver sinyalleri (vanilla otomasyon = ölür) |
| fpchromium (ungoogled+C++ fp) | 5/7 | navigator.platform=Win32 ✓ ama Chromium 150 TLS/yaş pixelscan'e takılıyor |
| apostate (C++ persona) | 6/7 | HARDWARE+SOFTWARE temiz ama butterfly: GPU Intel UHD İDDİA ↔ GPU'suz render |
| **camoufox (regresyon)** | **7/7 MX=100** | **ŞAMPİYON KORUNDU** |

**Cevap (kullanıcı sorusu: "elimizdeki tek çalışan 7/7 bu mu?"):** EVET —
camoufox + temiz VPN (WARP/Hola/Opera) kombinasyonu tur-4'te de TEK 7/7.
Yeni C++ rakipler (apostate 6/7, fpchromium 5/7) duvara çarptı; duvarın
adı: **render tutarlılığı** (iddia edilen GPU ↔ gerçek rasterizasyon).

**Direncin antisi (kodlanan 5 araç):**
1. `fakegpu.c/.so` (DLL cevabı) — LD_PRELOAD GL katmanı: sistem GL'ine
   NVIDIA kimliği + tohumlu glReadPixels pertürbasyonu. KANIT: gltest
   (GLX/Xvfb) RTX 4090 rapor ediyor. DÜRÜST SINIR: Chrome'un dahili
   Vulkan-SwiftShader'ı statik bağlı (LD_PRELOAD erişemez; --use-angle=gl
   bu ortamda bağlam açmıyor); Firefox dlsym ile çözüyor (bypass). v2
   yolu: libGL.so.1 vekil kütüphanesi (~600 sembol proxy).
2. `tls_shield.py` (TLS/TCP cevabı) — curl_cffi ja4=t13d1517h2_...,
   akamai h2=1:65536;2:0;... (Chrome kanonu, tls.peet.ws ölçümü).
3. `challenge_port.py` (ungoogled+request cevabı) — request→tarayıcı→
   çerez→request; camoufox 38 sn'de cf_clearance alıyor; katı TLS
   bağlamalı CF'te çerez JA4 birebir olmadan taşınamıyor → İÇERİK
   GÜVENCESİ: çözülmüş tarayıcı oturumundan sayfa çekilir (solved: true,
   browser-fallback).
4. `browser_zoo.py` (bilindik+bilinmeyen zoo) — rootsuz kurulum zinciri
   (dpkg-deb -x + tar + glib-compile-schemas Opera çöküş düzeltmesi:
   GLib 'org.gnome.desktop.background' şeması eksikse Opera SIGTRAP
   çöküyor — kanıt /tmp/opr-a.log).
5. `stealth_agent.py` (AI TEK KAPI aracı) — session/get/solve/check/
   engines; şampiyon zinciri tek komut, JSON çıktı.

## 6. AI_TOOLS mevcut durum ve birleştirme hedefi

**Repoda hazır olan (0xByteDeveloper/AI_TOOLS):**
- `Browser_Stealth/stealth_browser.py` — 5 motor (patchright, chrome, camoufox, nodriver,
  playwright) + Xvfb + gerçek Chrome kurulumu + BrowserForge FP + 8 sitelik test süiti
  (7/7 kazanan: camoufox+WARP)
- `Net_VPN/` — warp_vpn.py (kazanan), hola_vpn.py, opera_vpn.py, vpngate.py, ip_check.py
- `Net_Stealth/` — identity.py (tutarlı header kimliği), stealth_get.py (curl_cffi)

**Birleşik tool için ekleme sırası (öncelik — 5.1 canlı test sonrası güncellendi):**
1. **Challenge çözücü** (Theyka/Turnstile-Solver veya techinz/playwright-captcha) — 5.1
   testinde "her zaman challenge" modundaki CF duvarı hiçbir kombinasyonla geçilemedi;
   mevcut zincirin tek KIRMIZI halkası bu. Ana motor camoufox olduğundan çözücünün
   camoufox damarına da bağlanması gerekir.
2. **WARP restart disiplini**: warp_vpn.py'ye "tünel açıksa yeniden başlatma + handshake
   retry backoff'u" — churn cezası bugünkü tek WARP arızasının kökü (Opera yedek olarak
   kalır ama CF nezdinde işaretli).
3. ghost-cursor/WindMouse davranış katmanı
4. Parmak izi iç-tutarlılık doğrulayıcı (anti-mage + dumpDD.js)
5. Test süitine +5 site (CleanTalk, APIVoid, Fingerprint-Scan, DeviceAndBrowserInfo,
   rebrowser-bot-detector) ve bypass-rate skorlaması
6. wafprobe tarzı "hangi sinyal yakalandı" teşhis modu
7. botasaurus/pinchtab tarzı çoklu profil orkestrasyonu (paralel ajanlar)
8. browser-use motoru olarak Browser_Stealth + MCP server + Skill ZIP dağıtımı
9. (Opsiyonel) Scrapling'in izole JS execution tekniği chrome motoruna

---

## 7. Kaynaklar

- GitHub projeleri: yukarıdaki tablolarda linkli (yıldızlar 2026-12-07 API verisi)
- Benchmark: [techinz/browsers-benchmark](https://github.com/techinz/browsers-benchmark) ·
  [undetectedlabs.com/benchmark](https://undetectedlabs.com/benchmark) ·
  [ianlpaterson.com anti-detect benchmark](https://ianlpaterson.com/blog/anti-detect-browser-benchmark-patchright-nodriver-curl-cffi)
- Analizler: [rebrowser: Runtime.enable fix](https://rebrowser.net/blog/how-to-fix-runtime-enable-cdp-detection-of-puppeteer-playwright-and-other-automation-libraries) ·
  [crawlex: nodriver/undetected-chromedriver içi](https://blog.crawlex.net/blog/nodriver-undetected-chromedriver) ·
  [incolumitas BotOrNot](https://incolumitas.com/pages/BotOrNot/) ·
  [prescience-data/dark-knowledge](https://github.com/prescience-data/dark-knowledge)
- Kurasyon: [TheGP/untidetect-tools](https://github.com/TheGP/untidetect-tools) ·
  [TheGP/Proxy-Providers-List](https://github.com/TheGP/Proxy-Providers-List)
- AI_TOOLS içi: `Browser_Stealth/GUIDE.md` (canlı testler), `TEST_RESULTS.md`

## 8. Tur-5 (2026-12-08): "diğerlerini çöz" + WebRTC Shield paketi

**Başarı sayımı (tüm sonuç dosyalarından):** 7/7 = **3 kombinasyon / 1 motor
(camoufox × WARP/Hola/Opera)** + regresyon teyidi. 6/7 = 19 koşu (patchright-
ultra/hard, playwright-stealth, nodriver-hard, brave×2, opera-vanilla,
apostate, patchright-lvp) — HEPSİ yalnız iphey'de. Motor bazında tek şampiyon
hâlâ camoufox; kullanıcı okuması doğru.

**Duvarın tam otopsisi (tur-5 ölçümleri):**
- iphey WebGL hash'i **getParameter CAPS setinden** hesaplanıyor, render
  piksellerinden değil (apostate-SwiftShader = lvp-llvmpipe = aynı hash
  7e27048b; RTX caps iddiası → dcc49d1a). JS readback tohumu hash'i ayrı
  değiştiriyor (e7c40846) ama **butterfly** (CAPS+render SINIFI) ve **whale**
  (JS maskingleme) ayrı kontroller — v5 zayıf-makine + caps-sah-telessiz
  düzen MX 60→70 getirdi, Chrome'da 6/7'de kilitlendi.
- **LAVAPIPE keşfi**: Chrome'un GPU süreci vk_swiftshader_icd.json üzerinden
  HARİCİ Vulkan ICD dinliyor → statik SwiftShader yerine mesa lavapipe
  takıldı (renderer "ANGLE (Mesa, Vulkan 1.4.305 (llvmpipe...))", maxTex
  8192→16384, readback hash 2158560396→3811818736). `--use-angle=gl` Chrome
  158'de ÖLÜ (ANGLE GL arka ucu Linux'ta derlenmiyor; LD_DEBUG kanıtı).
- **fakegpu_vk.so (Vulkan ICD vekili — v2 "dll")**: lavapipe üstüne vekil;
  Intel kimlik + vkQueueWaitIdle sonrası KONUMSAL-DETERMİNİSTİK tohumlu
  readback pertürbasyonu → JS'in erişemediği kanallar (captureStream,
  OffscreenCanvas, drawImage→2D) dahil TÜM readback yolları tohumlu.
  Kanıt: hash 3811818736→2786590720, çift-okuma aynı. Loader sızıntıları
  çözüldü (negotiate sürüm tavanı 3, GetInstance/DeviceProcAddr sarmaları,
  Properties2 ofsetleri).
- **WebRTC Shield paketi** ("eklenti olur, dll olur" — üçü de kodlandı ve
  A/B/C ile ölçüldü): **DLL** webrtc_shield.so (STUN UDP yutma + stun.*/turn.*
  DNS karadeliği → srflx 2→0) · **Eklenti** webrtc_shield_ext/ (MV3 MAIN-world,
  Chrome+Firefox → srflx 0, WebRTC açık kalır) · **JS** stealth_js_v5 filtresi.
  Yeni kritik bilgi: gerçek Google Chrome (brand) `--load-extension`u
  REDDEDİYOR; Chrome 137+ ephemeral profilde uzantı yok →
  launch_persistent_context + ignore_default_args=['--disable-extensions'].
- **patchright-lvp motoru** (lvp_persona.py): llvmpipe + zayıf-makine
  personası (camoufox profili: Intel HD 400 + 4 çekirdek + 8GB) + caps
  sahtelemesiz + tz-ülke yedeği + doğal media/storage → 6/7 (sadece iphey).
  Tüm ICD'ler tek komutla: `lvp_persona.py icd --swap / --restore / --check`.
- **Sonuç**: Chrome motorlarında 7/7 için kalan mesafe JS/DLL seviyesinin
  dışında: JS maskinglemeyi C++'a indirmek + gpuBench skip nedeni
  (bizim Chrome'da SKIPPED, apostate'te TAKEN). Kanıt zinciri METHODS.md §10-16.

## 9. Tur-6 (2026-12-08): GOD MODE — mv.js deobfuscate + Vulkan KATMANI

Kullanıcı emri: güçlendir, tool/dll/eklenti kodla, yöntemleri yaz, ne
sızdırıyorsa parçala. Çıkanlar (tam teknik detay METHODS.md §17–25):

### 9.1 Yeni araçlar (hepsi ölçüldü)
- **fakegpu_layer.c/.so — ÖRTÜK VULKAN KATMANI**: loader'ın implicit-layer
  mekanizmasıyla Properties/Properties2/MemoryProps2 + QueueWaitIdle
  readback'i ZORUNLU sarmalar. ANGLE'ın ham renderer'ı artık
  "ANGLE (Intel, Vulkan 1.3.1 (Intel(R) HD Graphics 400 (0x5A84))…)" —
  llvmpipe izi YOK. Kurulum: `lvp_persona.py layer --install`
  (FAKEGPU_LAYER=1 env kapısı; XDG keşif yolu).
- **fakegpu_vk.c v4 — ÇİFT ARAYÜZLÜ SHIM**: Chrome'un
  libvk_swiftshader.so'sunun yerine geçer (gerçeği _real.so'ya yedekler);
  hem `vkGetInstanceProcAddr` (Chrome doğrudan kütüphane kullanımı!)
  hem `vk_icd*` ihraç eder; deviceName/apiVersion/maxTex(16384)/
  deviceType Intel'e döner, readback tohumu devrede.
  `lvp_persona.py shim --install / --restore`.
- **patchright-god motoru**: lavapipe ICD + katman + shim + WebGPU dawn
  bayrakları + v5 persona. `--engine patchright-god`.
- **godmode_audit.py**: 8 sitelik sızıntı pili (sannysoft/iphey/
  pixelscan/creepjs/browserleaks×2/fingerprint/EFF) + JSON rapor +
  ekran görüntüleri — "ne sızdırıyoruz" sorusunun tek komutluk cevabı.
- **webgpu_probe.py / god_probe.py / whale_probe.py**: WebGPU adapter
  + gpuBench çekirdeği + mv.js birebir whale dedektörleri (ölçüm
  sondaları); scripts/dump_mv_table.js + test_icd_direct.c (keşif aracı).

### 9.2 Ölçüm tur-6 (opera EU)
- sannysoft: **TAM GEÇİŞ** (WebDriver yok, Chrome var, Intel D3D11,
  nl-NL=Amsterdam tutarlı, PHANTOM/HEADCHR ok).
- iphey: MX 70 (değişmedi), whale+butterfly sunucu tarafında dirençli.
- Kanıtlanan sınır: Chrome yazılım modunda WebGPU adapterını birebir
  SwiftShader (vid 0x1AE0/did 0xC0DE) ister — Intel/NVIDIA kimliği
  adapter'ı NULL eder (bisect). gpuBench TAKEN+Intel yalnız C++-persona
  forkunda mümkün. gpuBench SKIPPED Firefox için normal (camoufox 7/7).

### 9.3 Yöntem listesi büyüdü (thanos envanteri)
mevcut 12 katman + yeni: implicit Vulkan layer, dual-interface SwiftShader
shim, loader-ABI arkeolojisi (deviceType@16/name@20, void dönüş, KHR
takma adı, LDP_DRIVER_7 interface-5), dawn bayrak zinciri, mv.js
string-tablosu deobfuscate yöntemi, 8-sitelik sızıntı pili.

## 10. Tur-7 (2026-12-08): GOD MOD güncellemesi — pointer hook'u + kurtarma + orkestrasyon

Kullanıcı emirleri: (x1) GPU'yu çeken pointerı hookla, (x2) §6
geliştirilecekleri geliştir, (x3) çalışmayanları çalıştır, (x4) çalışan/
çalışmayan say. Çıkanlar (tam teknik detay METHODS.md §28–30):

### 10.1 x1 — fakegpu_gl.c (ÖRTÜK GL/GLX KATMANI)
LD_PRELOAD: glGetString/glGetStringi interposition + glXGetProcAddress
TRAMPOLINE (poınter çözen yol!) + Mesa iz kazıma. Hex kanıtı: renderer
"llvmpipe (LLVM 19.1.7...)" → "ANGLE (Intel, Intel(R) HD Graphics 400
Direct3D11...)" hem PLT hem POİNTER yolunda; iz sayaçları 5/4/3→0;
render piksel hash'i DEĞİŞMEDİ (27694621).

### 10.2 x2 — §6 geliştirilecekler kapanışı
- **5. +5 site → 13-sitelik pil** (godmode_audit v2): rebrowser, CleanTalk,
  fingerprint-scan, deviceandbrowserinfo/are_you_a_bot, scamalytics
  (APIVoid tek-tık testi YOK — curl 404). + bypass-oranı + wafprobe tarzı
  teşhis modu.
- **7. profile_zoo.py:** paralel izole ajan orkestrasyonu (kalıcı
  profiller + ajan başına deterministik tohum). 3/3 ölçüldü.
- **8. browser_stealth_mcp.py:** MCP stdio sunucusu (6 araç) — ajan
  bağlantısı hazır; protokol testi geçti.
- (1-4, 6, 9 önceki turlarda zaten kapalıydı: challenge çözücü
  kısmen-çalışıyor, WARP watchdog, ghost-cursor/WindMouse,
  tutarlılık doğrulama (whale_probe/iphey_diag), teşhis modu = bu tur,
  orkestrasyon = bu tur, MCP = bu tur, Scrapling izole JS = Chrome
  motorunda CDP-uygulama maliyeti/nasıl değerlendirileceği kayıtlı.)

### 10.3 x3 — kurtarma (ölçülü)
- **nodriver-hard+opera 5/7 → nodriver-god 6/7** (sannysoft 34/37→57/57).
- **deviceandbrowserinfo 'you are a bot' → 'isBot: false'** (tek sinyal
  hasInconsistentWorkerValues idi → WORKER KALKANI yazıldı: ana=worker
  birebir — platform/hc/dm/dil/WebGL D3D11).
- **fpscan Hardware/OS +108 High → +58 Medium** (worker kalkanı + Windows
  font evreni + pencere geometrisi düzeltmesi). Kalan: Browser +68
  (API-bitmask — C++ forku), Network +50 (IP geçmişi).
- **KRİTİK onarım:** cdp_sidecar arm() artık runImmediately=true —
  Chrome 158 ham CDP'de init script onsuz SESSİZCE hiç çalışmıyor (tüm
  ultra/lvp/god motorlarını etkileyen regression; worker_probe ile
  yakalandı).

### 10.4 x4 — sayılar (SCOREBOARD.md)
- Motor×VPN: **3 şampiyon 7/7** (camoufox×WARP/Hola/Opera), **17× 6/7**
  (hepsi yalnız iphey'de), 4 tarihsel ≤5/7.
- Araçlar: **20 ÇALIŞIYOR / 1 KISMEN / 0 ölü** (challenge_port — IP
  kalitesine bağlı).
- 13-sitelik pil şampiyon turu: bypass 60% (kesin verdictli 5 sitede
  3), devbrowser isBot=false ✓, worker=ana ✓, Linux font YOK ✓.
- Kalıcı duvarlar: iphey whale/butterfly (sunucu), fpscan Browser
  katmanı, CF 'her zaman challenge' — hepsi C++-persona forku VE/VEYA
  temiz IP topraklarında (§5.4/§9.2 dersleriyle uyumlu).

## 11. Tur-8 (2026-12-08): GOD MOD — Thanos dalgası: 4 sızıntı parçalandı

> Emir: "Güçlendir + engel olan yapılar için tool, dll, eklenti, ne
> gerekiyosa kodla... ne sızdırıyorsa parçala sızdırmasını engelle."

### 11.1 Parçalanan sızıntılar (hepsi kök neden + kanıt)
1. **PHANTOM_WINDOW_HEIGHT (sannysoft):** Playwright viewport CDP
   deviceMetrics screenWidth/Height'ini de YAZIYOR → screen=pencere
   (1904x860), SC2 avail yaması 1040 → avail>height İMKÂNSIZ geometri.
   ÇÖZÜM: `new_context(screen=...)` (6 motor) + SC2 SCREENLOCK
   (prototype Screen getters). Kanıt: 0 FAIL satırı, screen 1920x1080.
2. **fpscan API-bitmask (2 bit):** audioSession + selectAudioOutput
   Linux Chromium'da yok → API_SURFACE (V5_EXTRA; zincir-maskeli
   toString). Kanıt: iki bit true, bitmask değişti.
3. **fakegpu driver-props +4 ABI kayması:** VkPhysicalDeviceDriver
   Properties gerçekte driverID@16/driverName@20/driverInfo@276 —
   eski kod @16/@272 yazıyordu → "l Corporation" kayması + driverID=13
   MESA_LLVMPIPE HAM SIZINTI (FAKEVK_TRACE hex kanıtı). ÇÖZÜM: doğru
   ofsetler + driverID=6 (INTEL_OPEN_SOURCE_MESA), layer+v4 shim.
   Kanıt: renderer kuyruğu tam "Intel Corporation".
4. **Ölçüm körleri:** fingerprint.com 404 → FingerprintJS demo
   (visitorId ölçüldü); creepjs FP ID+headless% (PASS); CleanTalk
   doğrudan /blacklists/<ip> (PASS — karalistede değil); Scamalytics
   /ip/<ip> (fraud 25/High — IP kalitesi); browserleaks '!' = ico(3)
   tip göstergesi (tüm tarayıcılarda — parser temizlendi).

### 11.2 fpscan derinlemesine (/events JSON, CDP ile yakalandı)
8/8 bot sinyali TEMİZ (webdriver/webdriverWritable/seleniumProperties/
cdpStackCheck/playwrightFlags/chromeDriverFlags/automationKeysCheck/
evalLength=33-native) + worker/iframe isSameAsMainJsContext=true.
Kalan Browser +68: tescilli sunucu referans modeli → C++ forku toprakları.

### 11.3 x4 güncel sayılar (SCOREBOARD.md)
- 13-sitelik pil: **6/9 PASS (%66,7** — tur-7 %60)
- Araçlar: **23 ÇALIŞIYOR / 1 KISMEN / 0 ölü**
- Kalan duvarlar: iphey (sunucu), fpscan Browser (tescilli model),
  IP kalitesi (scamalytics 25/High, fpscan network, CF challenge).
- Yöntem kataloğu: METHODS.md §31–37 (SCREENLOCK, API_SURFACE, ABI
  düzeltmesi, pil v3, izole dünya dersi, envanter).

## 12. Tur-9 (2026-12-08): GOD MOD — 6 yeni motor + request silahı + bilindik tarayıcı yeniden ölçüm

> Emir: "GOD MOD Güncelleme yapacaksın bu sefer: Güçlendir + Engel olan
> yapılar için tool, dll, eklenti, ne gerekiyosa kodla, yöntemlerin
> hepsini methods a yaz, çalışan başarılıları da yöntemlere kaydet, ne
> sızdırıyorsa parçala sızdırmasını engelle. ... direnen şeye antisini
> yapacak tool kodla yani direnmesini engelleyen eklenti olur, dll olur,
> tls tcp bağlanma vs.. olur. ... tüm browserleri de dene brave, chrome,
> opera, firefox bilindik browser. ve bilinmedik yani ai için anti bot
> browserler, camoufox gibi araştır onları da dene. request ile de dene
> belki ungoogled chromium + request yaparsın js challangeyi ungooglede
> portlayıp geçersin."

### 12.1 Yeni silahlar (hepsi live doğrulandı)

1. **request_stealth.py** — kullanıcı tarifi birebir: Chrome-TLS'li
   hızlı istek + JS-challenge'ı ungoogled-god'da çözüp oturumu
   request'e portlama. Kanıt: chatgpt.com 200 CHALLENGESIZ (Opera
   zinciri; WARP'tan 403 — IP kalitesi canlı ölçümü),
   dash.cloudflare.com 200 (WARP), JA4=Chrome birebir.
2. **ungoogled-god** — upstream ungoogled-chromium 158 + TAM god
   yığını. sannysoft 0 FAIL, pil 6/10.
3. **rebrowser-hard** — CDP-yamalı playwright + SC2 v5 + WebRTC MV3.
   Pil 6/9 (%66,7) — patchright-god şampiyonluğuna EŞİT.
4. **shard-god** — ShardBrowser (MIT): p0f TCP parmak izi sahteciliği
   motor tarafında ("tls tcp bağlanma" duvarının antisi). Pil 5/8 +
   fpscan bot_score=66 ARSENAL REKORU (diğerleri 97-100).
5. **invisible-fox** — ~200 alan motor seviyesinde, headless-safe. 5/8.
6. **sbase-uc** — SeleniumBase UC Mode. 5/9 (UC-reconnect onarımı).
7. **mullvad** — RFP referansı. 5/9 (devbrowser dersi: RFP=anomali).

### 12.2 Bilindik tarayıcılar (tur-8 yığını, 13-site pil)

brave-vanilla 5/9, opera-vanilla 5/9 (gschemas onarımı), brave-stealth
4/9, opera-stealth 4/9, firefox-vanilla 3/9, patchright-god 6/9 (ref).

### 12.3 Onarımlar (x3 — "çalışmayanları çalışana sok")

- **sbase-uc:** UC Mode sb.open() sonrası uc_driver'ı sessizce keser →
  SbaseSession.ensure() (page_actions._reconnect_if_disconnected) +
  canlı driver property. 2 verdis → tam 13-site pil.
- **opera-142 çöküşü:** GNOME gsettings-desktop-schemas yok → GLib-GIO
  SIGTRAP; rootsuz deb + glib-compile-schemas ile onarıldı.
- **lvp_persona icd --check:** `import os` gölgeleme (fonksiyon içi
  import) — UnboundLocalError onarıldı.

### 12.4 Dürüst duvarlar (yeni)

- **BotBrowser 150+ profilleri** abonelik/paid → ShardBrowser (ücretsiz)
  tercih edildi. Aynı yaklaşım, sıfır ücret.
- **scrapingcourse/nowsecure** hedefleri öldü → challenge testleri
  canlı CF hedeflerine taşındı.

### 12.5 Sayılar (x4)

Envanter: 32 kayıtlı → **31 ÇALIŞIYOR, 1 KISMEN, 0 ÇALIŞMIYOR**
(+9 tur-9'da). Motor: 3 şampiyon (7/7) + 17× 6/7 + 6 yeni motor.
Yöntem kataloğu: METHODS.md §38-44.
