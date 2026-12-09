# SCOREBOARD — Browser_Stealth Çalışan/Çalışmayan Envanteri

*Güncelleme: 2026-12-09 · tur-12 (İKİ KATMANLI KALKAN KIRILDI + turnstile_solver + KAYIT ZAFERİ; tur-11 tarayıcısız 200)*

## 0) TUR-12 hızlı pano (2026-12-09)

| Yeni sonuç | Durum | Kanıt |
|---|---|---|
| CF tam atlama (solve'sız 36 probe) | **0/36 — mimari doğru: bir kez çöz** | evidence/cf_skip_probe_tur12.json |
| turkmmo İKİ KATMAN (CF + origin wssplashchk) | **KIRILDI** — solve 3 çerez → get 200 · 1.023.738 bayt | evidence/turnstile/SOLVE_forum_turkmmo_*.json |
| turnstile_solver.py bezier tık | **ÇALIŞIYOR** — lokal 3x interaktif anahtar: tur-1 tık → token | evidence/turnstile/SOLVE_localhost_*.json |
| turkmmo görünmez Turnstile (kayıt formu) | **OTO-ÇÖZÜLÜYOR** — 666 karakter / 5-8sn, tık gerekmez | evidence/REGISTER_turkmmo_tur12.json |
| **turkmmo CANLI KAYIT (zairaale.ur@gmail.com)** | **ZAFER** — AJAX {"status":"ok"} → /kayit-ol/complete | evidence/REGISTER_turkmmo_tur12.json |
| godmode_stack `turnstile` komutu | **ÇALIŞIYOR** — scrapingcourse cf_clearance VAR 36.7sn | evidence/turnstile/SOLVE_www_scrapingcourse_*.json |

## 1) Motor × VPN kombinasyonları (7-sitelik canlı ölçüm matrisi, tur-7)

| Durum | Sayı | Kombinasyonlar |
|---|---|---|
| **7/7 ŞAMPİYON** | 3 | camoufox+hola, camoufox+opera, camoufox+warp |
| **6/7 (yalnız iphey)** | 17 | apostate+warp, brave-stealth+warp, brave-vanilla+warp, nodriver-god+opera, nodriver-hard+hola, nodriver-hard+warp, opera-vanilla+warp, patchright-hard+hola, patchright-hard+opera, patchright-hard+warp, patchright-lvp+opera-18081, patchright-ultra+hola, patchright-ultra+opera, patchright-ultra+warp, playwright-stealth+hola, playwright-stealth+opera, playwright-stealth+warp |
| Diğer (tarihsel) | 4 | firefox-vanilla+warp (1/7), fpchromium+warp (5/7), nodriver-hard+opera (5/7→god ile 6/7 kurtarıldı), opera-stealth+warp (5/7) |

**Not:** 6/7 grubunun TEK düşen sitesi iphey (sunucu tarafı whale/butterfly — C++-persona forku gerekiyor).

## 2) GOD MOD denetim pili (godmode_audit — 13 site, opera zinciri)

### TUR-9 yeni motorlar (hepsi sannysoft 0 FAIL ile doğrulandı)

| Motor | Bypass | Öne çıkan |
|---|---|---|
| **rebrowser-hard** | **6/9 (%66,7) — ŞAMPİYON EŞİTİ** | rebrowser-patches CDP + SC2 v5 + WebRTC eklentisi |
| ungoogled-god | 6/10 (%60) | upstream ungoogled + TAM god yığını (kullanıcı tarifi) |
| shard-god | 5/8 (%62,5) | **fpscan bot_score=66 — arsenaldaki EN İYİ** (diğerleri 97-100); p0f TCP sahteciliği motor tarafında |
| invisible-fox | 5/8 (%62,5) | ~200 alan motor seviyesinde, headless-safe |
| sbase-uc | 5/9 (%55,6) | UC Mode (reconnect onarımı tur-9) |
| mullvad | 5/9 (%55,6) | RFP referans — devbrowser "bot" dersi: RFP=anomali |

### TUR-9 bilindik tarayıcılar (tur-8 yığını, aynı pil)

| Motor | Bypass |
|---|---|
| brave-vanilla | 5/9 (%55,6) |
| opera-vanilla | 5/9 (%55,6) — opera-142 gschemas onarımı sonrası |
| brave-stealth | 4/9 (%44,4) |
| opera-stealth | 4/9 (%44,4) |
| firefox-vanilla | 3/9 (%33,3) |
| patchright-god (referans) | 6/9 (%66,7) |

**request_stealth (TUR-9 silahı — istek hızı, tarayıcısız):**
chatgpt.com **200 CHALLENGESIZ** (Opera zinciri; WARP'tan 403) ·
dash.cloudflare.com **200** (WARP) · JA4=t13d1517h2_8daaf6152771_cb7bf5808d99 (Chrome birebir)

## 3) Araç envanteri (çalışıyor mu?)

| Araç | Tür | Durum | Kanıt |
|---|---|---|---|
| camoufox motoru (3 VPN) | motor | ÇALIŞIYOR — 7/7 | evidence/matrix_results/camoufox_*.json (3 şampiyon + regresyon teyidi) |
| patchright-god motoru | motor | ÇALIŞIYOR — 6/9 pil | sannysoft 57/57 + 0 FAIL; fpscan 8/8 bot sinyali temiz |
| nodriver-god motoru | motor | ÇALIŞIYOR — 6/7 (iphey) | evidence/matrix_results/nodriver-god_opera.json |
| 17× 6/7 motor+VPN kombinasyonu | motor | ÇALIŞIYOR — 6/7 | evidence/matrix_results/ (tümü yalnız iphey'de düşer) |
| **rebrowser-hard (tur-9)** | motor | ÇALIŞIYOR — 6/9 pil | godmode_audit_rebrowser-hard_opera.json |
| **ungoogled-god (tur-9)** | motor | ÇALIŞIYOR — 6/10 pil | sannysoft 0 FAIL; kullanıcı tarifi (ungoogled+yığın) |
| **shard-god (tur-9)** | motor | ÇALIŞIYOR — 5/8 + fpscan 66 | p0f TCP sahteciliği; 220 ücretsiz profil |
| **invisible-fox (tur-9)** | motor | ÇALIŞIYOR — 5/8 pil | ~200 alan motor seviyesinde |
| **sbase-uc (tur-9)** | motor | ÇALIŞIYOR — 5/9 pil | reconnect onarımı; Turnstile canlı çözer |
| **mullvad (tur-9)** | motor | ÇALIŞIYOR — 5/9 pil | RFP referans ölçümü |
| **request_stealth.py (tur-9)** | istek silahı | ÇALIŞIYOR | chatgpt 200 challengesız + dash.cf 200 + solve/get hibrit |
| cdp_sidecar.py | protokol | ÇALIŞIYOR (runImmediately) | worker_probe: __MIN__=1 |
| stealth_js_v5 (+worker+API_SURFACE) | JS | ÇALIŞIYOR | ana=worker hizalı; audioSession ✓ selectAudioOutput ✓ |
| SCREENLOCK (tur-8) | geometri | ÇALIŞIYOR | screen/avail/outer fiziksel tutarlı; sannysoft PHANTOM öldü |
| API_SURFACE (tur-8) | JS | ÇALIŞIYOR | fpscan bitmask 2 bit kapandı |
| webrtc_shield.so (DLL) | LD_PRELOAD | ÇALIŞIYOR | srflx 2→0 (gerçek IP sızıntısı öldü) |
| webrtc_shield_ext/ (MV3) | eklenti | ÇALIŞIYOR | srflx 0, WebRTC açık; branded Chrome profil-seeding ✓ |
| fakegpu_layer.so (+tur-8 ABI) | Vulkan katmanı | ÇALIŞIYOR | UNMASKED_RENDERER saf Intel; driverID=6 |
| fakegpu_vk.so (v4 +tur-8 ABI) | Vulkan shim | ÇALIŞIYOR | çift arayüz + doğru ofsetler (20/276) |
| fakegpu_gl.so (x1 pointer hook) | LD_PRELOAD GL/GLX | ÇALIŞIYOR | PLT+poiyala+glGetStringi Intel; iz 5/4/3→0 |
| win_fonts.py (Windows font evreni) | fontconfig | ÇALIŞIYOR | fpscan Fonts: 22/22 Windows |
| lvp_persona.py (icd/layer/shim/launch) | orkestratör | ÇALIŞIYOR | icd --check tüm kurulumlar LAVAPIPE (tur-9 os-gölgeleme hatası onarıldı) |
| godmode_audit.py (13 site, v3) | ölçüm pili | ÇALIŞIYOR | 11 motor tur-9'da aynı pille ölçüldü |
| profile_zoo.py (paralel profiller) | orkestrasyon | ÇALIŞIYOR | evidence/zoo_results/profile_zoo_tur7.json: 3/3 ajan |
| browser_stealth_mcp.py (+tur-9 2 araç) | MCP sunucusu | ÇALIŞIYOR | stealth_request + stealth_engines live test edildi |
| cf 2captcha turnstile | challenge | ÇALIŞIYOR | token alındı — evidence/cf_results_patchright_hard.json |
| human_behavior.py (WindMouse) | davranış | ÇALIŞIYOR | tur-2 matrisinde entegre (--humanize) |
| tls_shield.py / Net_Stealth | TLS | ÇALIŞIYOR | JA4 gerçek Chrome imzası (tlspeet PASS) |
| WARP/Hola/Opera zinciri | ağ | ÇALIŞIYOR | AS13335/Opera ASN; hosting=false (WARP) |
| challenge_port.py (CF çözücü) | challenge | KISMEN | scrapingcourse hedefi ÖLDÜ (404); mekanizma request_stealth solve'a taşındı |

## 4) DUVARLAR (ölçülmüş sınırlar — dürüst kayıt)

| Duvar | Ölçülmüş durum |
|---|---|
| iphey whale/butterfly | TÜM motorlarda düşer (19 kombinasyon + 6 yeni motor) — sunucu tarafı; çözüm C++-persona forku VE/VEYA gerçek profil klonlama |
| fpscan Browser modeli | tescilli sunucu referans-modeli; shard-god 66'ya indirdi (rekor), patchright-god 97; istemcide ölçülebilir sinyal KALMADI |
| IP kalitesi | scamalytics fraud 25/High (Opera paylaşımlı), WARP'ta chatgpt 403 iken Opera'da 200 — zincir seçimi sonucu değiştiriyor |
| BotBrowser 150+ profilleri | abonelik/paid (README kanıtı) — ücretsiz alternatif olarak ShardBrowser kullanıldı |
| scrapingcourse/nowsecure hedefleri | ÖLDÜ (404/DNS) — challenge test hedefi olarak canlı CF siteleri kullanılıyor |

## 5) Özet sayılar (x4'ün cevabı — tur-9)

- **Motor kombinasyonları (tur-7 matrisi):** 3 şampiyon (7/7), 17 kombinasyon 6/7
- **Tur-9 yeni motor:** +6 (rebrowser-hard 6/9 şampiyon eşi, ungoogled-god, shard-god, invisible-fox, sbase-uc, mullvad — hepsi sannysoft 0 FAIL)
- **Araç sayısı:** **32 kayıtlı → 31 ÇALIŞIYOR, 1 KISMEN (challenge_port — hedef öldü), 0 ÇALIŞMIYOR**
- **Tur-9 onarımları:** sbase-uc UC-reconnect, opera-142 gschemas, lvp icd os-hatası
- **Kalan duvarlar:** iphey + fpscan Browser (sunucu tarafı) + IP kalitesi ailesi

## 6) TUR-10 — TEK YUMRUK + düzen (2026-12-09)

- **godmode_stack.py** — 31 aracı tek komutta orkestra eden üst katman:
  launch (tarayıcılı) / request (browsersız JA4) / cfmatrix (CF matrisi) /
  status / manifest. **25 motor TEK imzayla**, persona kontrol yüzeyi
  (chain/fp_mode/headed/locale/tz/seed/profile/impersonate).
- **Klasör düzeni (x3):** native/ + evidence/; komutlar kökte değişmedi.
- **Canlı (yeni sandbox):** zincirler otomatik açıldı (WARP IPv6-exit
  istikrarsız bugün, Opera 77.111.247.80 NL sağlam); camoufox+Opera launch
  4.6 sn → scrapingcourse "Just a moment..." (uçtan uca yumruk).
- **Araç sayısı: 33 kayıtlı → 32 ÇALIŞIYOR / 1 KISMEN / 0 ÖLÜ**
  (godmode_stack.py = #33; kanıt: evidence/cf_matrix/cf_matrix_tur10.json)

## 7) TUR-11 — GERÇEK HEDEF ZAFERİ (2026-12-09 · kanıt: evidence/cf_matrix/TUR11_FINAL.json)

**Soru:** "browsersiz CF geçen yapımız var mı? turkmmo + metin2hub, browserle de."

| Test | Sonuç |
|---|---|
| Tarayıcısız `solve`→`get --session` (camoufox×WARP çöz, curl_cffi firefox taşı) | **forum.turkmmo.com 200 (1.036.362 bayt) · metin2hub.com 200 (201.201 bayt) · www.turkmmo.com 200 (277.767 bayt)** |
| Derin sayfa aynı oturumla | **200 · 1.9 sn** (gerçek konu sayfası) |
| Oturum tekrarı | **5/5 istek 200 · ort. 2.2 sn/istek** |
| Tarayıcılı camoufox×WARP | **3/3 AUTO-PASS** (8/6/6 sn) |
| Tarayıcılı camoufox×Opera | 0/3 — widget sunulmadı |
| Tarayıcılı patchright-hard×WARP | 0/2 — widget tıklandı, geçmedi (Chrome 156 yetersiz) |
| Direct datacenter IP | 403 · **error 1005** (ASN yasağı) — IP katmanı şart |

**Motor dersi:** gerçek Türk oyun forumlarında camoufox (Firefox çekirdeği)
geçiyor, Chrome-156 patchright-hard geçemiyor. Tarayıcısız taşımada da
çözüm motoru ile TLS şahsiyeti aile uyumunda olmalı (camoufox→firefox TLS).

**Envanter (tur-11): 34 kayıtlı → 33 ÇALIŞIYOR / 1 KISMEN / 0 ÖLÜ**
