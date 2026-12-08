# SCOREBOARD — Browser_Stealth Çalışan/Çalışmayan Envanteri

*Güncelleme: 2026-12-08 · tur-8 (GOD MOD — Thanos dalgası: 4 sızıntı parçalandı)*

## 1) Motor × VPN kombinasyonları (7-sitelik canlı ölçüm matrisi)

| Durum | Sayı | Kombinasyonlar |
|---|---|---|
| **7/7 ŞAMPİYON** | 3 | camoufox+hola, camoufox+opera, camoufox+warp |
| **6/7 (yalnız iphey)** | 17 | apostate+warp, brave-stealth+warp, brave-vanilla+warp, nodriver-god+opera, nodriver-hard+hola, nodriver-hard+warp, opera-vanilla+warp, patchright-hard+hola, patchright-hard+opera, patchright-hard+warp, patchright-lvp+opera-18081, patchright-ultra+hola, patchright-ultra+opera, patchright-ultra+warp, playwright-stealth+hola, playwright-stealth+opera, playwright-stealth+warp |
| Diğer (tarihsel) | 4 | firefox-vanilla+warp (1/7), fpchromium+warp (5/7), nodriver-hard+opera (5/7→god ile 6/7 kurtarıldı), opera-stealth+warp (5/7) |

**Not:** 6/7 grubunun TEK düşen sitesi iphey (sunucu tarafı whale/butterfly — C++-persona forku gerekiyor). Tur-8'in SCREENLOCK + API_SURFACE kapanışları sonraki matris koşusunda teyit edilecek.

## 2) GOD MOD denetim pili (godmode_audit — 13 site)

| Motor | VPN | Bypass | sannysoft FAIL | fpscan bitmask | CleanTalk | Scamalytics |
|---|---|---|---|---|---|---|
| patchright-god (tur-7) | opera | 3/5 (%60) | PHANTOM_WINDOW_HEIGHT (gizli) | Audio Session=false, Sel.AudioOut=false | yanlış-pozitif FAIL | render yok |
| patchright-god (tur-8) | opera | **6/9 (%66,7)** | **0 FAIL satırı** | **Audio Session=true, Sel.AudioOut=true** | **PASS — karalistede değil** | fraud 25/High (IP kalitesi) |

**fpscan derinlemesine (tur-8 /events JSON kanıtı):** 8/8 bot sinyali TEMİZ
(webdriver, webdriverWritable, seleniumProperties, cdpStackCheck,
playwrightFlags, chromeDriverFlags, automationKeysCheck, evalLength=33) +
workerJSContext/iframeJSContext isSameAsMainJsContext=true. Kalan +68
Browser puanı tescilli sunucu referans-modeli — istemcide ölçülebilir
sinyal kalmadı.

## 3) Araç envanteri (çalışıyor mu?)

| Araç | Tür | Durum | Kanıt |
|---|---|---|---|
| camoufox motoru (3 VPN) | motor | ÇALIŞIYOR — 7/7 | matrix_results/camoufox_*.json (3 şampiyon + regresyon teyidi) |
| patchright-god motoru | motor | ÇALIŞIYOR — 6/7 (iphey) | sannysoft 57/57 + 0 FAIL; devbrowser isBot=false; fpscan 8/8 bot sinyali temiz |
| nodriver-god motoru | motor | ÇALIŞIYOR — 6/7 (iphey) | matrix_results/nodriver-god_opera.json (5/7'den kurtarıldı) |
| 17× 6/7 motor+VPN kombinasyonu | motor | ÇALIŞIYOR — 6/7 | matrix_results/ (tümü yalnız iphey'de düşer) |
| cdp_sidecar.py | protokol | ÇALIŞIYOR (runImmediately) | worker_probe: __MIN__=1; ana dünya Runtime.evaluate ölçümleri |
| stealth_js_v5 (+worker+API_SURFACE) | JS | ÇALIŞIYOR | ana=worker: hc4/dm8/Win32/nl-NL birebir; audioSession ✓ selectAudioOutput ✓ |
| **SCREENLOCK (tur-8)** | geometri | ÇALIŞIYOR | screen 1920x1080/avail 1040/outer≤screen; sannysoft PHANTOM hepsi ok |
| **API_SURFACE (tur-8)** | JS | ÇALIŞIYOR | fpscan bitmask 2 bit kapandı (Audio Session/Sel.AudioOut=true) |
| webrtc_shield.so (DLL) | LD_PRELOAD | ÇALIŞIYOR | srflx 2→0 (tur-5 A/B/C; gerçek IP sızıntısı öldü) |
| webrtc_shield_ext/ (MV3) | eklenti | ÇALIŞIYOR | srflx 0, WebRTC açık; branded Chrome profil-seeding ✓ |
| fakegpu_layer.so (+tur-8 ABI) | Vulkan katmanı | ÇALIŞIYOR | UNMASKED_RENDERER saf Intel; driverID=6 (önce 13=llvmpipe sızıyordu); renderer kuyruğu tam "Intel Corporation" |
| fakegpu_vk.so (v4 +tur-8 ABI) | Vulkan shim | ÇALIŞIYOR | çift arayüz + driver-props doğru ofsetler (20/276) |
| fakegpu_gl.so (x1 pointer hook) | LD_PRELOAD GL/GLX | ÇALIŞIYOR | PLT+poiyala+glGetStringi yolları Intel; iz 5/4/3→0 |
| win_fonts.py (Windows font evreni) | fontconfig | ÇALIŞIYOR | fpscan Fonts: 22/22 Windows |
| lvp_persona.py (icd/layer/shim/launch) | orkestratör | ÇALIŞIYOR | icd --check tüm kurulumlar LAVAPIPE |
| godmode_audit.py (13 site, v3) | ölçüm pili | ÇALIŞIYOR | 6/9 PASS; CleanTalk/scamalytics/fingerprint/creepjs gerçek ölçüm (tur-8) |
| profile_zoo.py (paralel profiller) | orkestrasyon | ÇALIŞIYOR | zoo_results/profile_zoo_tur7.json: 3/3 ajan |
| browser_stealth_mcp.py | MCP sunucusu | ÇALIŞIYOR | initialize/tools/list/4 araç çağrısı test edildi |
| challenge_port.py (CF çözücü) | challenge | KISMEN | scrapingcourse cf_clearance ALINDI (42s); 'her zaman challenge' IP kalitesine takılıyor |
| cf 2captcha turnstile | challenge | ÇALIŞIYOR | token alındı — cf_results_patchright_hard.json |
| human_behavior.py (WindMouse) | davranış | ÇALIŞIYOR | tur-2 matrisinde entegre (--humanize) |
| tls_shield.py / Net_Stealth | TLS | ÇALIŞIYOR | JA4 gerçek Chrome imzası (tlspeet PASS) |
| WARP/Hola/Opera zinciri | ağ | ÇALIŞIYOR | AS13335/Opera ASN; hosting=false (WARP) |

## 4) DUVARLAR (ölçülmüş sınırlar — dürüst kayıt)

| Duvar | Ölçülmüş durum |
|---|---|
| iphey whale/butterfly | MX 70 'unreliable' — sunucu tarafı veri tutarlılığı; istemci 8/8 bot sinyali TEMİZ + worker/iframe hizalı. Çözüm: C++-persona forku (§18-5) VE/VEYA gerçek profil klonlama. |
| fpscan Browser +68 | tescilli sunucu referans-modeli; bitmask 2 bit kapatıldı (tur-8), ölçülebilir istemci sinyali KALMADI. C++ forku toprakları. |
| fpscan/scamalytics network + IP kalitesi | scamalytics fraud 25/High (Opera paylaşımlı IP), fpscan network +65 'data center <30d' — tarayıcı değil, IP toprakları (WARP/temiz IP ile iyileşir). |
| Cloudflare 'her zaman challenge' | paylaşımlı IP'lerde çözülemez widget; temiz IP ile challenge_port çalışıyor. |
| gpuBench TAKEN+Intel | Chrome yazılım modunda WebGPU adapter birebir SwiftShader ister — bisect kanıtı (§18-5). |

## 5) Özet sayılar (x4'ün cevabı — tur-8)

- **Motor kombinasyonları:** 3 şampiyon (7/7), 17 kombinasyon 6/7, 4 tarihsel
- **Araç sayısı:** 24 kayıtlı → **23 ÇALIŞIYOR, 1 KISMEN, 0 ÇALIŞMIYOR**
- **13-sitelik pil:** patchright-god+opera **6/9 PASS (%66,7** — tur-7 %60)
- **Tur-8'de parçalanan sızıntılar:** PHANTOM_WINDOW_HEIGHT (geometri), Audio Session/Sel.AudioOutput bitmask (2 bit), fakegpu driver-props +4 ABI kayması + driverID=13 llvmpipe, 4 ölçüm körü (fingerprint/creepjs/cleantalk/scamalytics)
- **Kalan duvarlar:** iphey + fpscan Browser (ikisi sunucu tarafı, C++ forku) + IP kalitesi ailesi (WARP/temiz IP)
