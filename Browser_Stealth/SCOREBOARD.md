# SCOREBOARD — Browser_Stealth Çalışan/Çalışmayan Envanteri

*Oluşturma: 2026-12-07 23:59 · tur-7 (GOD MOD güncellemesi)*

## 1) Motor × VPN kombinasyonları (7-sitelik canlı ölçüm matrisi)

| Durum | Sayı | Kombinasyonlar |
|---|---|---|
| **7/7 ŞAMPİYON** | 3 | camoufox+hola, camoufox+opera, camoufox+warp |
| **6/7 (yalnız iphey)** | 17 | apostate+warp, brave-stealth+warp, brave-vanilla+warp, nodriver-god+opera, nodriver-hard+hola, nodriver-hard+warp, opera-vanilla+warp, patchright-hard+hola, patchright-hard+opera, patchright-hard+warp, patchright-lvp+opera-18081, patchright-ultra+hola, patchright-ultra+opera, patchright-ultra+warp, playwright-stealth+hola, playwright-stealth+opera, playwright-stealth+warp |
| Diğer (tarihsel) | 4 | firefox-vanilla+warp (1/7), fpchromium+warp (5/7), nodriver-hard+opera (5/7), opera-stealth+warp (5/7) |

**Not:** 6/7 grubunun TEK düşen sitesi iphey (sunucu tarafı whale/butterfly — C++-persona forku gerekiyor). Tur-4'te 5/7 olan nodriver-hard+opera, TUR-7'de **nodriver-god** ile 6/7'ye KURTARILDI.

## 2) GOD MOD denetim pili (godmode_audit — 13 site)

| Motor | VPN | Bypass | iphey | devbrowser 'bot değil' | fpscan worker=ana | Linux font sızıntısı |
|---|---|---|---|---|---|---|
| patchright-god | opera | 3/5 | unreliable/MX 70 | EVET ✓ | EVET ✓ | YOK ✓ |

## 3) Araç envanteri (çalışıyor mu?)

| Araç | Tür | Durum | Kanıt |
|---|---|---|---|
| camoufox motoru (3 VPN) | motor | ÇALIŞIYOR — 7/7 | matrix_results/camoufox_*.json (3 şampiyon + regresyon teyidi) |
| patchright-god motoru | motor | ÇALIŞIYOR — 6/7 (iphey) | sannysoft 57/57, devbrowser isBot=false, fpscan worker=ana ✓ |
| nodriver-god motoru | motor | ÇALIŞIYOR — 6/7 (iphey) | matrix_results/nodriver-god_opera.json (5/7'den kurtarıldı) |
| 19× 6/7 motor+VPN kombinasyonu | motor | ÇALIŞIYOR — 6/7 | matrix_results/ (tümü yalnız iphey'de düşer) |
| cdp_sidecar.py | protokol | ÇALIŞIYOR (TUR-7 düzeltmesi: runImmediately) | worker_probe: __MIN__=1 null → 1; __SC5__ ✓ |
| stealth_js_v5 (+worker kalkanı) | JS | ÇALIŞIYOR | ana=worker: hc4/dm8/Win32/nl-NL birebir |
| webrtc_shield.so (DLL) | LD_PRELOAD | ÇALIŞIYOR | srflx 2→0 (tur-5 A/B/C ölçümü, gerçek IP sızıntısı öldü) |
| webrtc_shield_ext/ (MV3) | eklenti | ÇALIŞIYOR | srflx 0, WebRTC açık kalır; branded Chrome profil-seeding ✓ |
| fakegpu_layer.so | Vulkan katmanı | ÇALIŞIYOR | UNMASKED_RENDERER saf Intel (hex kanıt) |
| fakegpu_vk.so (v4 çift arayüz) | Vulkan shim | ÇALIŞIYOR | kurulum logu + persona alanları (tur-6) |
| fakegpu_gl.so (TUR-7/x1) | LD_PRELOAD GL/GLX | ÇALIŞIYOR | PLT+poiyala+glGetStringi yolları Intel; iz 5/4/3→0; render hash'i değişmedi (fakegpu_gl_evidence/) |
| win_fonts.py (Windows font evreni) | fontconfig | ÇALIŞIYOR | fpscan Fonts: 22/22 Windows (önce Linux fontları sızıyordu) |
| lvp_persona.py (icd/layer/shim/launch) | orkestrator | ÇALIŞIYOR | icd --check tüm kurulumlar LAVAPIPE |
| godmode_audit.py (13 site + bypass skoru) | ölçüm pili | ÇALIŞIYOR | godmode_audit/*.json + PNG'ler |
| profile_zoo.py (paralel profiller) | orkestrasyon | ÇALIŞIYOR | zoo_results/profile_zoo_tur7.json: 3/3 ajan |
| browser_stealth_mcp.py | MCP sunucusu | ÇALIŞIYOR | initialize/tools/list/4 araç çağrısı test edildi |
| challenge_port.py (CF çözücü) | challenge | KISMEN | scrapingcourse cf_clearance ALINDI (42s); 'her zaman challenge' hedefleri IP kalitesine takılıyor |
| cf 2captcha turnstile | challenge | ÇALIŞIYOR | token alındı (tık @418,380) — cf_results_patchright_hard.json |
| human_behavior.py (WindMouse) | davranış | ÇALIŞIYOR | tur-2 matrisinde entegre (--humanize) |
| tls_shield.py / Net_Stealth | TLS | ÇALIŞIYOR | JA4 t13d1517h2... gerçek Chrome imzası (tlspeet PASS) |
| WARP/Hola/Opera zinciri | ağ | ÇALIŞIYOR | ipwho: AS13335/Opera ASN temiz; hosting=false |

## 4) DUVARLAR (ölçülmüş sınırlar — dürüst kayıt)

| Duvar | Ölçülmüş durum |
|---|---|
| iphey whale/butterfly | MX 70 'unreliable' — sunucu tarafı veri tutarlılığı; JS/DLL seviyesi TEMİZ (whale_probe: marker yok). Çözüm yolu: C++-persona forku (§18-5: WebGPU adapter SwiftShader'a kilitli) VE/VEYA gerçek kullanıcı profili klonlama. |
| fpscan bot_score 100 | Hardware/OS +108→+58 (kalkanlar işledi), Browser +68 High (Linux Chromium API-bitmask farkı — C++ seviyesi), Network +50 (Opera IP'si 'data center <30d' geçmişi — IP kalitesi). |
| Cloudflare 'her zaman challenge' | paylaşımlı IP'lerde çözülemez widget (cf_results_pwcaptcha.json notu); temiz IP ile challenge_port çalışıyor. |
| gpuBench TAKEN+Intel | Chrome yazılım modunda WebGPU adapter'ı birebir SwiftShader (0x1AE0/0xC0DE) ister — bisect kanıtı (§18-5). |
| APIVoid/CleanTalk tarayıcı testi | APIVoid'un tek-tık halka açık testi yok (curl 404); CleanTalk hız limitine takıldı — tekrar ölçülecek. |

## 5) Özet sayılar (x4'ün cevabı)

- **Motor kombinasyonları:** 3 şampiyon (7/7), 17 kombinasyon 6/7, 4 tarihsel (≤5/7; nodriver-hard+opera tur-7'de kurtarıldı)
- **Araç sayısı:** 21 kayıtlı → **20 ÇALIŞIYOR**, **1 KISMEN**, **0 ÇALIŞMIYOR**
- **13-sitelik pil:** patchright-god+opera 60% bypass (3/5 kesin verdictli); devbrowser isBot=FALSE ✓
- **Kalan duvar:** iphey (sunucu tarafı) + fpscan Browser katmanı + IP kalitesi — hepsi C++-persona forku / temiz IP topraklarında
