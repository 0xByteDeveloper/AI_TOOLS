# Browser_Stealth

AI ajanının sanal PC'sinde **bot sanılmadan** site gezebilmesi — anti-detect
browser + gerçekçi parmak izi + bedava VPN zinciri, tek dosyalık araç.

> **TUR-7 GÜNCELLEMESİ (GOD MOD, 2026-12-08)** — 6 yeni kapı + kritik onarım:
> 1. **`fakegpu_gl.c/.so`** — GPU'yu çeken POİNTER hook'u: glGetString
>    interposition + `glXGetProcAddress` trampoline + Mesa iz kazıma
>    (hex kanıtı: llvmpipe → "ANGLE (Intel, ...D3D11)"; iz 5/4/3→0;
>    render hash'i değişmedi).
> 2. **`godmode_audit.py` v2 — 13 SİTELİK sızıntı pili** + bypass-oranı +
>    "hangi sinyal nerede yakalandı" teşhisi (+rebrowser/CleanTalk/
>    fingerprint-scan/deviceandbrowserinfo/scamalytics).
> 3. **WORKER KALKANI** — devbrowser'in tek öldürücüsüydü
>    (`hasInconsistentWorkerValues`) → ana=worker birebir; artık
>    "isBot: false". fpscan Worker "Is Same As Main JS Context: true".
> 4. **`profile_zoo.py`** — paralel izole ajan orkestrasyonu (kalıcı
>    profiller + ajan başına deterministik tohum) ve
>    **`browser_stealth_mcp.py`** — MCP sunucusu (ajan bağlantısı).
> 5. **`nodriver-god` motoru** — tur-4'ün 5/7'lik enkazından 6/7 KURTARMA
>    (sannysoft 34/37→57/57). **`skorboard.py` → SCOREBOARD.md**: 20 araç
>    ÇALIŞIYOR / 1 KISMEN / 0 ölü; 3 şampiyon 7/7 + 17×6/7.
> 6. **KRİTİK onarım:** cdp_sidecar `runImmediately` — Chrome 158 ham
>    CDP'de init script onsuz sessizce hiç çalışmıyordu (worker_probe
>    ile yakalandı; tüm ultra/lvp/god motorlarını iyileştirdi).
>
> Yöntemlerin tam kanıt zinciri: **METHODS.md** (tur-1..9) · sayılar:
> **SCOREBOARD.md** · **tam liste (CF geçenler + 32 envanter): INVENTORY.md**.

**Problem:** AI ajanı Playwright'la site açtığında üç katmandan anında
yakalanır: (1) datacenter IP (Alibaba/AWS) → ASN engeli; (2) headless Chrome
sızıntıları (UA'da "HeadlessChrome", `navigator.webdriver=true`,
userAgentData yok, CDP `Runtime.enable`); (3) kimliksizlik (bozuk saat dilimi,
1280x720 viewport, SwiftShader WebGL → "bot" parmak izi havuzu).

## Klasör yapısı (tur-10 düzeni)

```
Browser_Stealth/
├── *.md                # README, SKILL (AI kullanımı), GUIDE, METHODS (kanıt zinciri),
│                       # SCOREBOARD + INVENTORY (32'lik envanter), antibot.md (proje havuzu)
├── *.py                # araçlar — hepsi kökte: komutlar değişmedi
│                       #   motor: browser_zoo, tur9_zoo, stealth_browser/combo, profile_zoo
│                       #   araç: godmode_audit, request_stealth, tls_shield, cdp_sidecar,
│                       #         human_behavior, win_fonts, lvp_persona, cf_challenge,
│                       #         turnstile_solver (tur-12 interaktif Turnstile kırıcı),
│                       #         challenge_port, stealth_agent/ext, skorboard, smoke_zoo,
│                       #         godmode_stack (TEK YUMRUK), browser_stealth_mcp
├── native/             # C kaynakları + derlenmiş .so + MV3 eklenti
│   │                   #   fakegpu(.so/_gl/_layer/_vk v4), webrtc_shield(.so), udpguard
│   └── legacy/         # eski sürümler (vk v2/v3) — tarih için
└── evidence/           # TÜM kanıtlar: matrix_results/ (7'li matris), godmode_audit/
                        # (13-sitelik pil PNG+JSON), cf_results_* (CF savaşları),
                        # zoo_results/, iphey_results_*/, fakegpu_gl_evidence/
```

**Çözüm (üç katman birden):**

| Katman | Araç |
|---|---|
| IP/ASN | `--proxy socks5://127.0.0.1:1080` → `../Net_VPN/warp_vpn.py` (Cloudflare WARP: **AS13335, hosting=FALSE** — datacenter damgası kalkar; üyeliksiz, sınırsız, root yok) |
| Browser | **Gerçek Google Chrome** (dpkg -x, root gerektirmez) + **Xvfb'de headed** (headless sızıntıları kökten yok) + 5 motor: patchright / chrome / camoufox / nodriver / playwright |
| Parmak izi | **BrowserForge** (milyonlarca gerçek ziyaretçi dağılımından UA+platform+ekran+dil+GPU). UA sürümü gerçek binary'ye eşitlenir; Xvfb çözünürlüğü parmak izinin ekranına göre açılır; saat dilimi çıkış IP'sinden çözülür |

## Hızlı başlangıç

```bash
python3 stealth_browser.py setup          # gerçek Chrome'u kur (~1 dk)
pip install patchright browserforge 'camoufox[geoip]' nodriver
python3 -m camoufox fetch

# 1) Teşhis: bot muyum? (8 sitelik tespit süiti)
python3 stealth_browser.py check

# 2) VPN katmanını aç (datacenter IP'lerde ŞART):
cd ../Net_VPN && python3 warp_vpn.py register && \
  (python3 warp_vpn.py serve 1080 &)      # WARP → SOCKS5 :1080
cd ../Browser_Stealth

# 3) Temiz tarama: camoufox + WARP (canlı testte 7/7 TAMAM):
python3 stealth_browser.py check --engine camoufox \
  --proxy socks5://127.0.0.1:1080

# 4) Günlük kullanım:
python3 stealth_browser.py open "https://www.google.com/search?q=test" \
  --engine camoufox --proxy socks5://127.0.0.1:1080 --text -
python3 stealth_browser.py open URL --shot /tmp/sayfa.png
python3 stealth_browser.py eval URL "document.title"
```

## Komutlar

```
doctor                     bağımlılık + kurulum teşhisi
setup                      gerçek Google Chrome kur (dpkg -x, root YOK)
ipcheck [--proxy ...]      IP/ASN/datacenter teşhisi
open URL [--text F|--html F|--shot F|--links] [--wait s]
eval URL "JS"              sayfada JavaScript çalıştır, sonucu bas
check [--engine E] [--proxy P] [--fingerprint F] [--json F] [--fast]
                           8 sitelik bot tespit süiti (sannysoft, BotD,
                           BrowserScan, tls.peet.ws JA4, ipwho ASN, CreepJS,
                           iphey, pixelscan)
```

Ortak bayraklar: `--engine patchright|chrome|camoufox|nodriver|playwright|auto`,
`--proxy socks5://...|http://...`, `--fingerprint windows|macos|linux|native`,
`--headless` (KULLANMA — Xvfb headed varsayılan ve sızıntısız), `--locale`,
`--timezone`, `--tz-auto`.

Python içinden:

```python
from stealth_browser import launch_stealth
with launch_stealth(engine="camoufox", proxy="socks5://127.0.0.1:1080") as page:
    page.goto("https://iphey.com")
    print(page.evaluate("() => document.title"))
```

## Tur-2 araçları (2026-12-07): başarısız motorları KURTARMA

```bash
# Sıkılaştırılmış motorlar (stealth_combo.py):
python3 stealth_combo.py check --engine nodriver-hard --vpn warp
python3 stealth_combo.py matrix                     # 19 kombinasyon tamamı

# Katman 7 — insanlaştırılmış davranış (human_behavior.py):
python3 human_behavior.py demo                      # bezier yolunu SVG'de gör

# Cloudflare challenge savaş aracı (cf_challenge.py):
python3 cf_challenge.py check --engine camoufox --vpn warp --solve
python3 cf_challenge.py check --engine patchright-hard --vpn warp --solver pwcaptcha
```

| Yeni motor | Ne yaptık | Sonuç |
|---|---|---|
| **playwright-stealth** | baz 1/7 idi → TAM DIY stealth JS (native görünümlü getter'lar + toString maskesi + WebGL/cores yaması) + CDP platform/UA-CH + `--enable-automation` sökümü | **5/7 direkt, 6/7 VPN ile** |
| **patchright-hard** | BrowserScan "Robot" sebebi = platform(Linux)↔UA(Windows) yalanı → CDP `Emulation.setUserAgentOverride(platform=Win32, metadata)` | **5/7 direkt, 6/7 VPN ile** |
| **nodriver-hard** | nodriver + ham CDP init script (Runtime.enable GEREKTİRMEZ) + Emulation UA override | **6/7 VPN ile** |
| camoufox + WARP/Hola/Opera | (önceki kazanan) | **7/7** |

**Cloudflare cevabı (canlı):** nowsecure.nl üç motorla direkt geçti;
scrapingcourse.com (aktif managed challenge) **camoufox+WARP ile 6-12sn'de
otomatik geçildi**; interaktif Turnstile **patchright-hard + bezier tık ile
TOKEN ALINDI** (2captcha demosu). JS-yamalı oturumlara widget render bile
edilmiyor → strateji challenge çözmek değil **temiz oturum** tutmak.

## Motorlar

| Motor | Ne | Ne zaman |
|---|---|---|
| **patchright** (varsayılan) | Playwright API'si + `Runtime.enable` sızıntısı yok + webdriver=false + gerçek Chrome | Genel kullanım; CDP taraması olan siteler |
| **camoufox** | Firefox motoru; parmak izini C++ seviyesinde üretir; proxy verince saat dilimi + WebRTC + konumu exit IP'sinden otomatik eşler | **En temiz sonuç (7/7)**; Chrome TLS'ini engelleyen siteler |
| **rebrowser-hard** (tur-9) | rebrowser-playwright CDP yamaları + SC2 v5 + WebRTC MV3 | **6/9 pil — şampiyon eşi**; chromium tabanlı CDP-sıkı duvarlar |
| **ungoogled-god** (tur-9) | upstream ungoogled-chromium + TAM god yığını | parmak izi yamasız binary + bizim yığın (6/10) |
| **shard-god** (tur-9) | ShardBrowser C++ motor + **p0f TCP sahteciliği** | TLS/TCP seviye duvarlar; fpscan 66 (rekor) |
| **sbase-uc** (tur-9) | SeleniumBase UC Mode | CF Turnstile canlı çözüm |
| **invisible-fox** (tur-9) | Firefox motor-seviye ~200 alan | headless zorunlu senaryolar |
| **mullvad** (tur-9) | Tor Browser soyu, RFP | referans "temiz insan" ölçümü |
| **chrome** | DIY: vanilla Playwright + `--enable-automation` sökümü + init script yamaları | Parmak izi yaması şart olan yerler — AMA webdriver descriptor override'ı tespit edilir (56/57) |
| **nodriver** | Playwright'sız saf CDP | En az otomasyon izi; patchright'ın da yetmediği duvarlar |
| **playwright** | Baz motor | Karşılaştırma/debug |

## request_stealth.py (tur-9): istek hızı + tarayıcı imzası

```bash
python3 request_stealth.py check --proxy opera     # IP/ASN + JA4 (Chrome? EVET)
python3 request_stealth.py get URL --proxy warp --json
python3 request_stealth.py solve URL --engine ungoogled-god --proxy opera
python3 request_stealth.py get URL --session session.json --proxy opera
```

Canlı: chatgpt.com 200 CHALLENGESIZ (Opera zinciri), dash.cloudflare.com 200 (WARP).

## Test sonuçları (canlı, 2026-12-07; Alibaba HK datacenter IP taban)

| Motor | Ağ | sannysoft | BotD | BrowserScan | TLS/JA4 | IP/ASN | iphey | pixelscan |
|---|---|---|---|---|---|---|---|---|
| playwright (baz) | direkt | FAIL | headless_chrome | Robot | gerçek değil | DC | boş | ? |
| patchright + FP | direkt | **57/57** | bot=false | Normal | gerçek Chrome JA4 | **DC** | MX boş | otomasyon yok* |
| patchright + FP | WARP | **57/57** | bot=false | Normal | gerçek Chrome JA4 | **temiz** (AS13335) | MX=0 | otomasyon yok* |
| chrome (DIY) | WARP | 56/57 | bot=false | **Robot** | gerçek | temiz | MX=0 | otomasyon yok* |
| **camoufox** | **WARP** | **57/57** | **bot=false** | **Normal** | **Firefox** | **temiz** | **MX=100** | **otomasyon yok*** |
| nodriver | WARP | 57/57 | bot=false | Normal | gerçek Chrome JA4 | temiz | verdict boş | — |

\* pixelscan "otomasyon yok" = bot tespiti yok; yanında "masking detected /
proxy detected" gibi TUTARLILIK uyarıları gelebilir (camoufox'un canvas-noise
koruması ve WARP'ın paylaşımlı IP itibarı). Uyarıları azaltmak:
`--fingerprint native` (GPU kozmetiğini kapatır).

Ham JSON kanıtları: `check_*.json` çıktıları —
`stealth_browser.py check --json dosya.json` her turda üretir.

## Bilinen tuzaklar ve çözümleri

1. **headless = anında yakalanır** (UA/appVersion'da `HeadlessChrome`,
   userAgentData yok). Araç Xvfb'de headed çalışır; Xvfb yoksa uyarır.
2. **JA4 imzası binary'ye göre değişir**: `setup` gerçek Chrome kurar
   (`t13d1517h2_8daaf6152771_cb7bf5808d99`); playwright chromium'u farklı
   imza verir.
3. **UA sürümü ≠ brands sürümü** = bot sinyali; araç UA'yı binary sürümüne
   eşitler (Chrome/158 + brands 158).
4. **WebRTC STUN, SOCKS5 proxy'yi bypass eder** ve gerçek DC IP'yi sızdırır;
   araç proxy varken `disable_non_proxied_udp` bayrağı ekler, camoufox WebRTC
   IP'yi exit IP'siyle taklit eder.
5. **Saat dilimi ≠ IP konumu** = "timezone spoofed"; araç saat dilimini çıkış
   IP'sinden (ip-api timezone) çözer.
6. **Opera VPN datacenter işaretli** (77.111.x, hosting=true) — ASN engeli
   için WARP (hosting=false) kullanın.
7. **WARP tüneli sık restart'a kırılır** (Cloudflare kaynak-IP handshake
   limiti): tüneli açık tutun, `warp_vpn.py` hata mesajında yazar.
8. **ip-api tarayıcı IPv6'sına boş döner** → araç ipwho.is kullanır.

## Dosyalar

| Dosya | Ne yapar |
|---|---|
| `stealth_browser.py` | Tek dosyalık CLI + kütüphane (5 motor, Xvfb yönetimi, Chrome kurulumu, parmak izi, tespit süiti) |
| `stealth_combo.py` | Sıkılaştırılmış motorlar (playwright-stealth / patchright-hard / nodriver-hard) + 19 kombinasyon matris koşucusu |
| `human_behavior.py` | Katman 7: bezier fare + overshoot + ritimli klavye + kaydırma (ghost-cursor/WindMouse port) |
| `cf_challenge.py` | Cloudflare challenge/Turnstile savaş aracı (dile bağımsız teşhis + insan tık + playwright-captcha ClickSolver) |
| `turnstile_solver.py` | tur-12: 3 basamaklı Turnstile kırıcı (oto-geçiş → bezier tık [kapalı shadow DOM konteyner dersi] → 2captcha hibrit) + origin-splash dansı + session.json |
| `antibot.md` | Düşman haritası (7 katman) + ~70 proje kataloğu + algoritmalar + ölçüm sonuçları |
| `evidence/matrix_results/` | 19 kombinasyonun ham JSON kanıtları |
| `SKILL.md` | AI ajan talimatı (karar ağacı + komut sözlüğü) |
| `GUIDE.md` | GitHub araştırması: projeler, canlı test matrisi, yöntemler, kaynaklar |
