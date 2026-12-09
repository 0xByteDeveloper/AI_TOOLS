# INVENTORY — Tam Zamanların Listesi (CF Geçenler + 34 Kayıtlı Öğe)

*Tür: tek dosyalık ana envanter · Güncelleme: 2026-12-09 · tur-12 sonrası*
*Kaynaklar: SCOREBOARD.md (sayılar), METHODS.md (kanıt zincirleri), evidence/matrix_results/ + evidence/godmode_audit/ + evidence/cf_results_*.json + evidence/cf_matrix/TUR11_FINAL.json (ham kanıt)*

---

## BÖLÜM 1 — CLOUDFLARE CHALLENGE GEÇENLER (kanıtlı)

**Kritik ders (tur-3, METHODS.md):** temiz oturum + temiz IP → CF çoğu zaman
challenge'ı HİÇ SORMAZ; JS-yamalı/riskli oturuma ise çözülebilir widget bile
sunmaz. Yani "challenge çözmek" değil "challenge'a düşmemek" ana silah.

### TUR-12 — iki katmanlı kalkan kırıldı + Turnstile kırıcı + KAYIT ZAFERİ (2026-12-09)

**CF tam atlama:** HAYIR — 36/36 probe duvar (RSS/sitemap/robots/AMP/Googlebot-UA/
Tapatalk/direct-IP hepsi challenge ya da blok). Mimari "bir kez çöz → istek hızı"
doğru kalmaya devam (evidence/cf_skip_probe_tur12.json).

**İKİ KATMANLI KALKAN (kilit keşif):** turkmmo = CF managed challenge (katman-1)
+ ORIGIN splash `wssplashchk` (katman-2: 12KB 请稍候 + 5sn-reload + JS çerezi).
tur-11 regression'ının sebebi: solve, clearance görünce erken çıkıp origin çerezi
kaçırıyordu. ONARIM: `_solved` splash reddi + 25sn origin-settle → turkmmo solve
artık 3 çerez taşır → get **200 · 1.023.738 bayt** (METHODS §47-B).

**turnstile_solver.py (YENİ ARAÇ, seçilen duvar):** 3 basamak — oto-geçiş →
bezier insan tık (KAPALI shadow DOM dersi: iframe görünmez, konteyner kutusu
tıklanır; lokal 3x interaktif anahtarla token alındı) → 2captcha hibrit
(TWOCAPTCHA_API_KEY). session.json çıktısı request_stealth uyumlu. godmode_stack
`turnstile` komutu oldu (scrapingcourse duman: cf_clearance VAR).

**KAYIT ZAFERİ (test görevi):** turkmmo XenForo'ya zairaale.ur@gmail.com ile
CANLI kayıt — hash adlı alanlar + honeypotlar + 10sn geri sayım butonu + görünmez
Turnstile (666 karakter otomatik token) aşıldı: AJAX
`{"status":"ok"}` → /kayit-ol/complete. (evidence/REGISTER_turkmmo_tur12.json)

### TUR-11 gerçek hedef zaferi (2026-12-09 — kullanıcının canlı siteleri)

**Soru:** "browsersiz şekilde CF challenge'yi atlayan yapımız var mı?
forum.turkmmo.com + metin2hub.com test et, browserle de."

**Cevap: EVET — 3/3 hedefte tarayıcısız 200:**
- `request_stealth.py solve` (camoufox × WARP) → session.json (cf_clearance +
  Firefox UA) → `get --session` (curl_cffi firefox TLS):
  - **forum.turkmmo.com: 200 · 1.036.362 bayt · "Oyun Forumu | Turkmmo" (5.1 sn)**
  - **metin2hub.com: 200 · 201.201 bayt · "Metin2Hub | Metin2 Forum Platform" (4.1 sn)**
  - **www.turkmmo.com: 200 · 277.767 bayt · "Oyun ve Teknoloji Haberleri" (3.7 sn)**
- Derin sayfa aynı oturumla: **200 · 1.9 sn** (gerçek konu sayfası) +
  **5/5 tekrar isteği 200 · ort. 2.2 sn/istek** — "bir kez çöz, istek hızında çek" mimarisi gerçek sitede kanıtlandı.
- Tarayıcılı taraf: **camoufox × WARP = 3/3 AUTO-PASS** (8/6/6 sn); aynı
  hedeflerde patchright-hard (Chrome 156) 0/2 — **motor farkı bu sitelerde
  belirleyici: Firefox çekirdeği (camoufox) geçiyor, Chrome imzası geçemiyor**.
- IP katmanı dersi: datacenter ASN **1005 ile yasaklı**; WARP tek geçer
  403-challenge zinciri; Opera challenge veriyor ama çözülebilir widget
  sunmuyor; Hola API banlı. (kanıt: `evidence/cf_matrix/TUR11_FINAL.json`)

### TUR-10 canlı teyitler (2026-12-09, yeni sandbox, godmode_stack cfmatrix)

- **camoufox + WARP × scrapingcourse (AKTİF managed 403): AUTO-PASS 6 sn**
  — şampiyonun tacı taze ölçümle doğrulandı
  (kanıt: evidence/cf_matrix/CF_MATRIX_TUR10_FINAL.json, 34 test).
- **Tarayıcısız yumruk (godmode_stack.py request, opera zinciri):**
  chatgpt.com **200 CHALLENGESIZ** (2.0 sn) + dash.cloudflare.com **200**
  (2.2 sn) — curl_cffi Chrome JA4 ile.
- Aynı motor (camoufox), aynı site (scrapingcourse), farklı zincir:
  WARP temiz IP → AUTO-PASS; Opera NL paylaşımlı → çözülemez CHALLENGE.
  **IP kalitesi = CF'in ana kartı (canlı A/B kanıtı).**
- İnteraktif Turnstile duvarı (nopecha/2captcha demo) tarayıcılı tüm
  motorlarda sürüyor: widget sunuluyor ama tık geçmiyor (11 kombinasyon 0'da).
- Altyapı dersleri: WARP tüneli engage-endpoint churn günlerinde flap'li —
  RESTART ETMEK cezayı büyütür (5 dk bekle, tek atış); Opera upstream
  (SurfEasy) ağır CONNECT altında 500 flap'ler, dinlenince düzelir.

### A) Managed challenge 403 / CF korumalı site (zor mod)

| # | Geçen | Kanıt | Detay |
|---|---|---|---|
| 1 | **camoufox + WARP** | `evidence/cf_results_camoufox.json` + `challenge_port_scrapingcourse.json` | scrapingcourse.com/cloudflare-challenge (AKTİF managed 403): **AUTO-PASS 6 sn**; solve modunda **cf_clearance 38–42 sn**, `solved:true` |
| 1b | **camoufox + WARP × GERÇEK HEDEFLER (tur-11)** | `evidence/cf_matrix/TUR11_FINAL.json` + `cf_matrix_20261208_202500.json` | forum.turkmmo.com + metin2hub.com + www.turkmmo.com: **3/3 AUTO-PASS** (8/6/6 sn) — kullanıcı canlı hedeflerinde |
| 2 | **camoufox + WARP** (stealth_agent session) | METHODS.md §8 | nowsecure.nl: **200 + cf_clearance otomatik, 17.5 sn** (kalıcı profil şampiyon zinciri) |

### B) Normal CF koruması (tarayıcısız, istek katmanı — TUR-9 silahı)

| # | Geçen | Kanıt | Detay |
|---|---|---|---|
| 3 | **request_stealth.py `get`** (Opera zinciri + Chrome JA4) | METHODS.md tur-9 | **chatgpt.com HTTP 200 CHALLENGESIZ** — tarayıcı YOK; aynı URL WARP'tan 403+challenge (IP kalitesi farkı canlı ölçüldü) |
| 4 | **request_stealth.py `get`** (WARP zinciri) | METHODS.md tur-9 | **dash.cloudflare.com HTTP 200** (Cloudflare'ın kendi paneli!) |
| 5 | **curl_cffi / tls_shield.py (Net_Stealth)** | METHODS.md §7.5 | nowsecure.nl düz istek **200** (WARP temiz IP, 7.4 sn) |
| 5b | **request_stealth.py `solve`→`get --session`** (tur-11 ZAFER) | `evidence/cf_matrix/TUR11_FINAL.json` | GERÇEK hedeflerde tarayıcısız: turkmmo **200** (1.036.362 bayt) + metin2hub **200** (201.201 bayt) + www.turkmmo **200** (277.767 bayt) + derin sayfa 200 (1.9 sn) + 5/5 tekrar **2.2 sn/istek** — cf_clearance (IP,UA,TLS) üçlüsü camoufox→curl_cffi taşındı |

### C) İnteraktif Turnstile (checkbox widget)

| # | Geçen | Kanıt | Detay |
|---|---|---|---|
| 6 | **patchright-hard + human_behavior.py** | `evidence/cf_results_patchright_hard.json` | 2captcha demosunda **TOKEN ALINDI** (bezier tık @ 418,380 — widget sol-orta!) |
| 7 | **sbase-uc (SeleniumBase UC Mode)** | SCOREBOARD §3 | Turnstile canlı çözer (tur-9 reconnect onarımı sonrası 5/9 pil) |
| 8 | **cf 2captcha turnstile aracı** | `evidence/cf_results_patchright_hard.json` | token alındı (API tabanlı çözüm) |

### D) 7/7 tam matris şampiyonları (CF ailesi tespit siteleri dâhil: tlspeet/CleanTalk/Scamalytics)

| # | Geçen | Kanıt | Detay |
|---|---|---|---|
| 9 | **camoufox + WARP** | `evidence/matrix_results/camoufox_warp.json` | 7/7: sannysoft 57/57, botd bot=false, iphey MX=100, ASN AS13335 hosting=false |
| 10 | **camoufox + Hola** | `evidence/matrix_results/camoufox_hola.json` | 7/7 — aynı süit |
| 11 | **camoufox + Opera** | `evidence/matrix_results/camoufox_opera.json` | 7/7 — aynı süit (kullanıcının bildiği kombinasyon) |

### DÜRÜST DUVARLAR (CF tarafı)

- **"Her zaman challenge" modu:** HİÇBİR kombinasyon geçemedi (94 sn + fare
  hareketiyle bile) → harici çözücü şart; antibot.md'de #1 öncelik.
- **WARP paylaşımlı IP churn:** riskli oturuma CF çözülebilir widget sunmaz
  (pw-captcha "Cloudflare iframes not found", 2 koşu).
- **cf_clearance taşınamaz:** çerez (IP, UA, **TLS**) üçlüsüne bağlı — Firefox
  UA + Chrome TLS = çerez ölür; JA4 birebir kopyalanmadan katı sitelerde
  taşınmaz → request_stealth bu yüzden `browser-fallback` garanti verir.

---

## BÖLÜM 2 — TAM ENVANTER: 35 KAYITLI → 34 ÇALIŞIYOR / 1 KISMEN / 0 ÖLÜ (tur-12)

### Motorlar (13)

| # | Öğe | Sonuç | Kanıt |
|---|---|---|---|
| 1 | camoufox + WARP / Hola / Opera | **7/7 — 3 ŞAMPİYON** (tek 7/7) | evidence/matrix_results/camoufox_{warp,hola,opera}.json |
| 2 | patchright-god | 6/9 pil; sannysoft 57/57 0 FAIL | godmode_audit + fpscan 8/8 sinyal temiz |
| 3 | nodriver-god | 6/7 (yalnız iphey) | evidence/matrix_results/nodriver-god_opera.json |
| 4 | 17× motor+VPN kombinasyonu | 6/7 (hepsi yalnız iphey'de düşer) | evidence/matrix_results/ (apostate, brave, opera, patchright-hard/lvp/ultra, playwright-stealth, nodriver-hard…) |
| 5 | rebrowser-hard (tur-9) | 6/9 (%66,7) — ŞAMPİYON EŞİTİ | godmode_audit_rebrowser-hard_opera.json |
| 6 | ungoogled-god (tur-9) | 6/10 (%60) — kullanıcının tarifi | sannysoft 0 FAIL |
| 7 | shard-god (tur-9) | 5/8 + **fpscan bot_score=66 REKOR** (diğerleri 97-100) | p0f TCP sahteciliği motor tarafında |
| 8 | invisible-fox (tur-9) | 5/8 | ~200 alan motor seviyesinde |
| 9 | sbase-uc (tur-9) | 5/9 | UC Mode + reconnect onarımı |
| 10 | mullvad (tur-9) | 5/9 | RFP referansı — devbrowser dersi: RFP=anomali |
| 11 | patchright-god (referans, tur-8 pili) | 6/9 (%66,7) | tur-8 battery |
| 12 | rebrowser-hard = şampiyon eşi | 6/9 | yukarıda |
| 13 | tur-9 toplam: 11 motor aynı 13-sitelik pille ölçüldü | — | evidence/godmode_audit/ |

### Ağ / VPN zincirleri (3)

| # | Öğe | Kanıt |
|---|---|---|
| 14 | WARP zinciri (AS13335, hosting=false) | chatgpt 403ↄ200 zincir farkı; dash.cf 200 |
| 15 | Hola zinciri | camoufox_hola 7/7 |
| 16 | Opera zinciri | camoufox_opera 7/7; 13-sitelik pilin ana zinciri |

### Protokol / JS katmanı (4)

| # | Öğe | Kanıt |
|---|---|---|
| 17 | cdp_sidecar.py (runImmediately) | worker_probe: __MIN__=1 |
| 18 | stealth_js_v5 (+worker+API_SURFACE) | ana=worker hizalı; audioSession/selectAudioOutput stub |
| 19 | SCREENLOCK (geometri kilidi) | screen/avail/outer fiziksel tutarlı; PHANTOM öldü |
| 20 | API_SURFACE (fpscan bitmask 2 bit) | fpscan /events 8/8 temiz |

### DLL / eklenti katmanı (5)

| # | Öğe | Kanıt |
|---|---|---|
| 21 | webrtc_shield.so (LD_PRELOAD) | srflx 2→0 (gerçek IP sızıntısı öldü) |
| 22 | webrtc_shield_ext/ (MV3) | srflx 0, WebRTC açık |
| 23 | fakegpu_layer.so (Vulkan katmanı + ABI tur-8) | UNMASKED_RENDERER saf Intel, driverID=6 |
| 24 | fakegpu_vk.so v4 (ABI 20/276) | çift arayüz; driverID@16 Intel |
| 25 | fakegpu_gl.so (x1 pointer hook) | glGetStringi Intel; iz 5/4/3→0 |

### Araçlar (6)

| # | Öğe | Kanıt |
|---|---|---|
| 26 | request_stealth.py (tur-9 — check/get/solve) | chatgpt 200 challengesız + dash.cf 200 + Chrome JA4 + **tur-11: 3 gerçek hedef 200 session-taşimalı** |
| 27 | win_fonts.py + lvp_persona.py | fpscan Fonts 22/22 Windows; icd --check LAVAPIPE |
| 28 | godmode_audit.py v3 (13 site) + profile_zoo.py | 11 motor aynı pille; 3/3 ajan paralel |
| 29 | browser_stealth_mcp.py (+2 tur-9 araç) | stealth_request + stealth_engines canlı test |
| 30 | cf 2captcha turnstile + human_behavior.py (WindMouse) | token alındı; --humanize entegre |
| 31 | tls_shield.py / Net_Stealth (JA4 Chrome) | tlspeet PASS: t13d1517h2_8daaf6152771_cb7bf5808d99 |

### Araçlar (devam)

| # | Öğe | Kanıt |
|---|---|---|
| 33 | **godmode_stack.py (tur-10 — TEK YUMRUK)** | 25 motor tek imza; launch/request/cfmatrix/status/manifest; zincir otomatik-aç; camoufox+Opera 4.6 sn launch kanıtı |
| 34 | **TUR-11 gerçek hedef seti + onarımlar** | CF_SITES'e turkmmo/metin2hub/turkmmo-root; socks5h→socks5 normalize; chrome-linux64 layout; `_solved` erken çıkış onarımı (kanıt: TUR11_FINAL.json) |
| 35 | **TUR-12 turnstile_solver.py + origin-splash onarımı + godmode `turnstile`** | 3 basamak (oto→bezier tık→2captcha); kapalı shadow DOM konteyner dersi; turkmmo iki katman 3 çerez → get 1.023.738 bayt; canlı kayıt AJAX ok; kanıt: evidence/turnstile/ + REGISTER_turkmmo_tur12.json |

### Kısmen (1)

| # | Öğe | Durum |
|---|---|---|
| 32 | challenge_port.py | KISMEN — scrapingcourse hedefi ÖLDÜ (404); mekanizma request_stealth `solve`'a taşındı (browser-fallback:camoufox kanıtıyla) |

---

## BÖLÜM 3 — DUVARLAR (ölçülmüş sınırlar)

| Duvar | Durum |
|---|---|
| iphey whale/butterfly | TÜM motorlarda düşer (25 kombinasyon) — sunucu tarafı; çözüm C++-persona forku VE/VEYA gerçek profil klonlama |
| fpscan Browser modeli | tescilli sunucu referansı; shard-god 66 (rekor), istemcide ölçülebilir sinyal KALMADI |
| IP kalitesi | scamalytics fraud 25/High (Opera paylaşımlı); zincir seçimi sonucu değiştiriyor (chatgpt: WARP 403 ↔ Opera 200) |
| CF "her zaman challenge" | çözücü şart (antibot.md #1) |
| BotBrowser profilleri | abonelik/paid → ücretsiz alternatif: ShardBrowser |
| scrapingcourse/nowsecure | hedefler öldü → canlı CF siteleri kullanılıyor |

## BÖLÜM 4 — HIZLI KULLANIM (AI TOOL)

```bash
# tarayıcısız istek (CF korumalı sitelere): zincir + Chrome JA4
python3 request_stealth.py check
python3 request_stealth.py get https://chatgpt.com --chain opera

# challenge'lı site: tarayıcıda çöz → oturumu istek katmanına taşı
python3 request_stealth.py solve https://hedef.com --engine ungoogled-god

# TUR-11 kanıtlı akış (gerçek hedefte tarayıcısız 200):
python3 request_stealth.py solve https://forum.turkmmo.com/ --engine camoufox --proxy warp
python3 request_stealth.py get https://forum.turkmmo.com/ --session session.json --proxy warp

# gerçek hedef matrisi (tek komut — turkmmo/metin2hub/turkmmo-root)
python3 godmode_stack.py cfmatrix --engines camoufox --chains warp --sites turkmmo,metin2hub

# tam tespit matrisi: 11 motor
python3 godmode_audit.py --engine rebrowser-hard
python3 tur9_zoo.py sannysoft --engine ungoogled-god

# MCP (ajan için): stealth_request + stealth_engines araçları
python3 browser_stealth_mcp.py
```
