# SKILL.md — stealth_browser (AI ajan talimatı)

**Ne zaman kullan:** Bir siteye tarayıcıyla girmen gerekiyorsa (JS çalıştırma,
cookie oturumu, buton tıklama, captcha sayfası, SPA içeriği) VEYA sitenin sizi
bot sanması/engellemesi söz konusuysa. **HTML yeterliyse önce**
`../Net_Stealth/stealth_get.py` kullan (ucuz + hızlı); o engellenirse bu araç.

## Kurulum (bir kere, kalıcı)

```bash
python3 stealth_browser.py setup      # gerçek Google Chrome (dpkg -x, root YOK)
python3 stealth_browser.py doctor     # ne eksik kontrolü
# Python motorları:
pip install patchright browserforge nodriver
pip install 'camoufox[geoip]' && python3 -m camoufox fetch
```

## EN HIZLI YOL (tur-4): stealth_agent.py — tek kapı

```bash
python3 stealth_agent.py session <url> --vpn warp        # ŞAMPİYON ZİNCİR: camoufox+WARP
#   → JSON: title + metin + içerik dosyası + çerezler (cf_clearance dahil)
python3 stealth_agent.py get <url> --vpn warp            # hızlı yol: Chrome-TLS istek
#   → challenge görürse çözümü söyler: solve
python3 stealth_agent.py solve <url> --vpn warp          # CF challenge portlama
#   → request→tarayıcı(camoufox)→çöz→içerik; çerez taşınırsa request'ten
python3 stealth_agent.py check --engine camoufox        # 7-sitelik tespit süiti
python3 stealth_agent.py engines                        # motor karar notları (JSON)
```

`session` çıktısı makine okunur JSON'dur — ajan bunu doğrudan işler.
`--humanize` (katman 7 bezier fare), `--shot` (ekran görüntüsü), `--save`.

## Tur-4 ek araçları (özel görevler)

| Araç | Ne için |
|---|---|
| `browser_zoo.py` | bilindik (Brave/Opera/Firefox gerçek binary) + bilinmedik (apostate, fingerprint-chromium=ungoogled+fp) tarayıcıları kurar ve süitten geçirir |
| `tls_shield.py` | TLS katmanı: JA3/JA4/H2 ölçümü (`check`) + Chrome-TLS'li istek (`get`) + çerez-TLS uyum testi (`port-test`) |
| `challenge_port.py` | JS challenge portlama: request→tarayıcı→çerez→request + içerik güvencesi |
| `fakegpu.c/.so` | LD_PRELOAD GL katmanı: sistem GL'ine NVIDIA kimliği + tohumlu readback (Chrome dahili Vulkan-SwiftShader'a GİREMEZ — METHODS.md tur-4 §5) |
| `cf_challenge.py` | CF hedefleri (nowsecure/scrapingcourse/Turnstile/2captcha) |
| `human_behavior.py` | katman 7: bezier fare + klavye ritmi |
| `stealth_ext.py` | MV3 document_start uzantısı (patchright'a JS enjekte etmenin yolu) |
| `cdp_sidecar.py` | patchright-ultra'nın sidecar'ı (Page.enable + init script) |

## TUR-10: godmode_stack.py — TEK YUMRUK (ANA ARACI)

**31 aracı tek komutta birleştiren orkestratör: zincir otomatik açılır →
win_fonts + fakegpu + webrtc_shield + SCREENLOCK + stealth_js_v5 + cdp_sidecar
→ 25 motordan seçtiğin ayağa kalkar → human_behavior → CF solve.**

```bash
# TARAYICILI — tek komut = her katman birden:
python3 godmode_stack.py launch --engine camoufox --chain warp --url https://site.com --humanize
python3 godmode_stack.py launch --engine ungoogled-god --chain opera --locale en-US --tz Europe/Amsterdam

# TARAYICISIZ — CF korumalı sitelere istek hızı (JA4 Chrome):
python3 godmode_stack.py request https://chatgpt.com --chain opera

# CF SAVAŞ MATRİSİ — motor × zincir × canlı CF hedefleri (kanıt: evidence/cf_matrix/):
python3 godmode_stack.py cfmatrix --engines camoufox,ungoogled-god,rebrowser-hard --chains opera,warp

# durum + kontrol yüzeyi:
python3 godmode_stack.py status      # zincirler (warp/opera/hola) + 25 motor + 5 native .so
python3 godmode_stack.py manifest    # persona anahtarları (chain/fp_mode/headed/locale/tz/seed/profile)
```

**Kontrol yüzeyi (persona.json veya --set k=v):** `chain` (IP/ASN) ·
`fp_mode` (UA ailesi + UA-CH) · `headed` (Xvfb/headless) · `locale` (dil +
Accept-Language) · `tz` (konum sinyali) · `seed` (deterministik parmak izi —
aynı ajan = aynı PC) · `profile` (returning-device) · `impersonate` (browserless
JA4) · `humanize` · `solve` · `settle`.

Notlar (canlı, 2026-12-09): zincirler otomatik başlar (warp=SOCKS 1080,
opera=HTTP 18081, hola=HTTP 18086); opera.deb kesikse setup yeniden indirir;
WARP IPv6 çıkışlı günlerde camoufox SOCKS'ta NS_ERROR_NET_RESET verebilir —
Opera zinciri o gün daha güvenilir.

## TUR-9: request_stealth.py + 6 yeni motor (GOD MOD)

**İstek hızı + tarayıcı imzası (hibrit):**

```bash
python3 request_stealth.py check --proxy opera     # IP/ASN + JA3/JA4 (Chrome? EVET)
python3 request_stealth.py get URL --proxy warp --json   # Chrome-TLS'li hızlı istek
python3 request_stealth.py solve URL --engine ungoogled-god --proxy opera
python3 request_stealth.py get URL --session session.json --proxy opera  # portlanmış oturum
```

Canlı ölçüm: `dash.cloudflare.com` 200 (WARP), `chatgpt.com` 200 (Opera,
CHALLENGESIZ — Chrome JA4 + temiz IP). Aynı URL ham istemcide 403+challenge.

**Yeni motorlar** (`--engine`, hepsi sannysoft 0 FAIL ile doğrulandı):

| Motor | Ne için |
|---|---|
| `ungoogled-god` | upstream ungoogled-chromium + TAM god yığını (kullanıcı tarifi: ungoogled+UA+fp+vpn) |
| `shard-god` | C++ motor-seviye profil + **p0f TCP parmak izi sahteciliği** (TLS/TCP duvarı) |
| `sbase-uc` | SeleniumBase UC Mode (CF Turnstile canlı çözer) |
| `invisible-fox` | Firefox motor-seviye ~200 alan, headless'ta bile tutarlı |
| `rebrowser-hard` | rebrowser-playwright CDP yamaları + SC2 v5 + WebRTC eklentisi |
| `mullvad` | Tor Browser soyu, RFP referansı (herkes-aynı parmak izi) |

**MCP yeni araçlar:** `stealth_request` (get/solve/check), `stealth_engines`
(motor karar tablosu) — browser_stealth_mcp.py.

## 60 saniyede karar ağacı

```
Site açılacak / engellendi mi?
├─ Sadece HTML/API gerekiyorsa → ../Net_Stealth/stealth_get.py --proxy ...
├─ JS/cookies/tıklama gerekiyorsa → stealth_browser.py
│   ├─ AŞAMA 0: python3 stealth_browser.py check
│   │   → 8 sitelik tespit süiti: hangi katman sızıyor gör
│   ├─ AŞAMA 1 (IP katmanı çöktüyse: ipwho 'DATACENTER'):
│   │   cd ../Net_VPN && python3 warp_vpn.py register && python3 warp_vpn.py serve 1080 &
│   │   → --proxy socks5://127.0.0.1:1080   (AS13335, hosting=FALSE)
│   │     NOT: Opera VPN (18080) datacenter işaretli çıkıyor; WARP'ı kullan.
│   │     Hola (18086) residential ama ücretsizde 407 sıkıyor.
│   ├─ AŞAMA 2 (tarayıcı katmanı sızmaları):
│   │   → --headless KULLANMA (varsayılan Xvfb headed = sızıntısız)
│   │   → --engine camoufox (en temiz: kendi parmak izini C++ seviyesinde üretir)
│   │   → hâlâ sızmıyorsa --engine nodriver (saf CDP)
│   └─ AŞAMA 3 (fingerprint uyuşmazlığı uyarıları: pixelscan 'timezome spoofed'):
│       → --tz-auto yoksa araç saat dilimini ZATEN çıkış IP'sinden çözer
│       → camoufox'ta 'masking detected' görürsen --fingerprint native dene
└─ Hiçbiri yetmiyorsa → site özel bot duvarı (PerimeterX/DataDome):
    motor kombinasyonunu değiştir + gündüz vakti tekrar dene (IP havuzu ısınır)
```

**İstisna (canlı test):** Google Search WARP'ın paylaşımlı IP havuzuna
"unusual traffic" CAPTCHA'sı koyuyor; ama **camoufox'u VPN'siz (direkt DC
IP'den bile) çalıştırınca sonuç sayfası geliyor** (Firefox TLS'i Cloudflare
duvarlarında da avantaj). Yani: Google/arama → önce direkt camoufox;
YouTube/Cloudflare- korumalı site → WARP + motor seçimi.

## Komut sözlüğü

| İhtiyaç | Komut |
|---|---|
| "Şu siteyi aç, ne diyor bak" | `python3 stealth_browser.py open URL --text -` |
| Sayfanın ekran görüntüsü | `python3 stealth_browser.py open URL --shot /tmp/s.png` |
| Sayfadaki linkler | `python3 stealth_browser.py open URL --links` |
| Sayfada JS çalıştır | `python3 stealth_browser.py eval URL "document.title"` |
| "Bot muyum? Engellenir miyim?" | `python3 stealth_browser.py check` (önce VPN'siz, sonra `--proxy` ile) |
| IP'm datacenter mı? | `python3 stealth_browser.py ipcheck [--proxy socks5://127.0.0.1:1080]` |
| Kurulum/ne eksik | `python3 stealth_browser.py doctor` / `setup` |

Tüm komutlarda ortak bayraklar:
- `--engine patchright|chrome|camoufox|nodriver|playwright|auto` (auto=patchright)
- `--proxy socks5://127.0.0.1:1080` (WARP) veya `http://127.0.0.1:18080` (Opera)
- `--fingerprint windows|macos|linux|native` (native = override yok, en tutarlı)
- `--headless` KULLANMA (Xvfb headed varsayılan ve sızıntısız; headless UA'da
  'HeadlessChrome' yazar + userAgentData yok olur → BotD anında yakalar)
- `--locale tr-TR`, `--timezone Europe/Istanbul`, `--tz-auto`

## Python içinden (ajanın kod yazarken kullandığı arayüz)

```python
from stealth_browser import launch_stealth
with launch_stealth(engine="camoufox", proxy="socks5://127.0.0.1:1080") as page:
    page.goto("https://ornek.com")
    baslik = page.evaluate("() => document.title")
    metin = page.evaluate("() => document.body.innerText")
    page.screenshot(path="/tmp/sayfa.png")
# çıkmak: with bloğu biterken tarayıcı + Xvfb otomatik kapanır
```

`page` gerçek bir Playwright page'dir (camoufox dahil): `page.click`,
`page.fill`, `page.wait_for_selector`, `page.request`... hepsi çalışır.
nodriver motorunda `page` yerine `tab` döner (async) — `launch_stealth`
kullanmak yerine motoru `nodriver` seçip `Session` döndürmesini bekleyin.

## Test süiti sonuçlarını okuma (check çıktısı)

| Test | Ne ölçer | FAIL ise ne yapılır |
|---|---|---|
| sannysoft | 57 satırlık klasik tablo (webdriver, plugins, WebGL, chrome.runtime...) | --headless kapat; motor değiştir |
| botd | FingerprintJS BotD (headless_chrome, phantom, selenium...) | Xvfb kur (headed çalıştır) |
| browserscan | robot/webdriver/CDP taraması | motor değiştir; --fingerprint native |
| tlspeet | Tarayıcının TLS/JA4 + HTTP/2 imzası | motor değiştir (camoufox = Firefox TLS) |
| ipwho | IP/ASN/datacenter katmanı | WARP: ../Net_VPN/warp_vpn.py serve 1080 |
| creepjs | Derin parmak izi + güven skoru (YAVAŞ ~120 sn) | bilgi amaçlı; uyarı al |
| iphey | IP + parmak izi bileşik karar | VPN + motor kombinasyonu |
| pixelscan | Robot + tutarlılık (tıklama gerektirir, araç tıklar) | uyarı kelimelerine bak |

## Bilinen tuzaklar (canlı testlerden)

1. **headless=True → anında yakalanır**: UA'da `HeadlessChrome` yazar
   (`navigator.appVersion`'da bile), `navigator.userAgentData` hiç yok olur.
   BotD 'headless_chrome' der, sannysoft 2-3 satır düşer. Çözüm: Xvfb'de headed
   (araç varsayılanı). Xvfb yoksa `apt install xvfb`.
2. **Playwright'ın chromium'u değil GERÇEK Chrome**: `chromium-1248` binary'si
   ile JA4 imzası `..._d8a2da3f94cd`; gerçek Chrome 158 `..._cb7bf5808d99`
   verir. `setup` ikincisini kurar (`~/.browser-stealth/chrome-opt`).
3. **UA sürümü eşleşmeli**: BrowserForge UA'sı 156, gerçek binary 158 →
   `brands: 158` ile çelişir = bot sinyali. Araç UA'yı binary sürümüne eşitler.
4. **WebRTC proxy'yi bypass eder**: SOCKS5 proxy arkasında bile STUN UDP'si
   doğrudan gider, gerçek DC IP'yi sızdırır → "proxy detected". Araç proxy
   varken `--force-webrtc-ip-handling-policy=disable_non_proxied_udp` ekler;
   camoufox WebRTC IP'yi exit IP'siyle taklit eder.
5. **Saat dilimi ≠ IP konumu** = "timezone spoofed" (pixelscan). Araç saat
   dilimini çıkış IP'sinden otomatik çözer (ip-api timezone sorgusu).
6. **Opera VPN datacenter işaretli**: çıkışı 77.111.x `hosting=true` dönüyor.
   ASN engelini aşmak için WARP kullanın (`hosting=false`).
7. **WARP'ın kendisi rate limit yer**: tüneli sık kapat/aç yapmayın —
   Cloudflare kaynak IP'ye handshake yasağı koyar (~5 dk+). Betik bunu söyler.
8. **camoufox + Windows kimliği**: canvas-noise açılır (GPU kozmetiği) →
   pixelscan 'masking detected' uyarısı verebilir. `--fingerprint native`
   (Linux kimliği) bunu kaldırır.

## Motor seçimi (canlı test özetleri, 2026-12-08 tur-2 matrisi)

| Motor | Ağ | Süit sonucu |
|---|---|---|
| playwright (baz) | direkt DC | sannysoft FAIL, botd: headless_chrome, browserscan: Robot |
| patchright + Windows FP | WARP | tarayıcı katmanı temiz; iphey: CDP platform çelişkisi kapatıldı |
| playwright-stealth | WARP/Hola | 6/7 — tek fail iphey (hasCDP=true: vanilla playwright'in Runtime.enable sızıntısı → 'jungle' dedektörü) |
| patchright-ultra (YENİ) | WARP | 6/7 — tek fail iphey; sidecar mimarisi: hasCDP=false + document_start JS + tam tutarlılık |
| nodriver-hard | WARP/Hola | 6/7 — tek fail iphey |
| **camoufox** | **WARP** | **7/7 TAMAM (MX 100)** — ŞAMPİYON; C++ katmanı JS'ten ulaşılamayan tavan |

**Motor önceliği:** camoufox → patchright-ultra → nodriver-hard → patchright-hard
→ playwright-stealth. Chrome motorlarında iphey tavanının sebebi WebGL'in gerçek
render imzası (SwiftShader) — JS'ten kapatılamıyor; C++ katmanı şart (METHODS.md
§4). iphey/derin tutarlılık gerekmiyorsa (çoğu site) patchright-ultra yeter.

## Tur-2 araçları (ayrıntı: METHODS.md)

- `stealth_combo.py` — sıkılaştırılmış motorlar + 15 kombinasyon matrisi
  (`matrix`), tek kontrol (`check --engine patchright-ultra --vpn warp`)
- `cdp_sidecar.py` — patchright'a JS enjekte etmenin yolu (ham websocket:
  Page.enable şart; navigasyonu sidecar yapar; Runtime.enable YOK)
- `win_fonts.py` — GERÇEK Windows font evreni (77 dosya/35 aile; kurulum:
  `setup`, doğrulama: `test`) — Chrome'a FONTCONFIG_FILE beyaz listesi
- `udpguard.c/.so` — LD_PRELOAD UDP yangın duvarı (WebRTC STUN sızıntısını
  kökten keser; `STEALTH_UDPGUARD=1` ile; --no-sandbox ister)
- `iphey_diag.py` — iphey derin teşhis (SIGNALS/dedektörler + WS yakalama)
- `warp_watchdog.sh` — WARP idle stall bakıcısı (ölünce yeniden başlatır)
- Kalıcı profiller: `~/.browser-stealth/profiles/<motor>.json` — parmak izi
  ziyaretten ziyarete SABİT (iphey geçmiş tutuyor; GPU/ekran değişimi
  'inconsistent' basıyor)
- `human_behavior.py` — katman 7: bezier fare + insan klavye/kaydırma

## AI_TOOLS entegrasyonu

- VPN: `../Net_VPN/` (warp_vpn.py = AS13335 hosting=false; opera_vpn.py =
  datacenter işaretli; hola_vpn.py = residential ama ücretsizde 407)
- HTTP katmanı: `../Net_Stealth/stealth_get.py` (tarayıcısız istekler)
- Kimlik üretimi: `../Net_Stealth/identity.py` (HTTP başlıkları için; browser
  için araç kendi BrowserForge parmak izini üretir)

## TUR-11: GERÇEK HEDEFLERDE TARAYICISIZ CF GEÇİŞİ (kanıtlı)

Kullanıcının canlı hedeflerinde (forum.turkmmo.com, metin2hub.com,
www.turkmmo.com) tarayıcısız 200 + tarayıcılı AUTO-PASS doğrulandı.

```bash
# 1) WARP zincirini kaldır (datacenter IP ASN 1005 ile bloklu!)
python3 ../Net_VPN/warp_vpn.py serve 1080 &

# 2) TARAYICISIZ ZAFER AKIŞI: camoufox çözer → oturumu istek hızına taşı
python3 request_stealth.py solve https://forum.turkmmo.com/ --engine camoufox --proxy warp
python3 request_stealth.py get https://forum.turkmmo.com/ --session session.json --proxy warp
# → 200 · 1.036.362 bayt · "Oyun Forumu | Turkmmo" · 5.1 sn
# → derin sayfalar aynı oturumla 200, ort. 2.2 sn/istek (5/5)

# 3) TARAYICILI: camoufox×WARP gerçek hedeflerde 3/3 AUTO-PASS (8/6/6 sn)
python3 godmode_stack.py cfmatrix --engines camoufox --chains warp --sites turkmmo,metin2hub,turkmmo-root

# 4) DİĞER HEDEF EKLEMEK: godmode_stack.py CF_SITES sözlüğüne bir satır
```

**Kurallar (ölçülmüş):**
- solve motoru ile get şahsiyeti AİLE uyumunda olmalı: camoufox çözüyor →
  `get` firefox TLS kullanmalı (session.json impersonate alanı otomatik).
- cf_clearance (IP, UA, TLS) üçlüsüne bağlı → zincir değişince yeniden solve.
- get 403/challenge dönerse cf_clearance ölmüş demektir → yeniden solve.
- Bu hedeflerde Chrome-156 (patchright-hard) geçemiyor; camoufox şart.
- camoufox[geoip] ve patchright kurulu olmalı; camoufox fetch için
  GITHUB_TOKEN ortam değişkeni (rate limit koruması).
