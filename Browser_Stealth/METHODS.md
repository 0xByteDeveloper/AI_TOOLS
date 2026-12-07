# METHODS.md — Anti-Detect Yöntem Kataloğu (Tur-2)

> Bu dosya **ne yaptık, neden yaptık, nasıl kanıtladık** sorularının cevabıdır.
> Tur-2 (2026-12-08): "5/7 ve 6/7'yi 7/7'ye taşı + 7/7'yi koru" hedefi.
> Her yöntemin yanında **KANIT** zinciri var (ölçüm ID'leriyle).

---

## 0. Başlangıç durumu (Tur-1 sonucu)

| Motor | VPN'siz | VPN ile | Kalan fail |
|---|---|---|---|
| vanilla playwright | 1/7 | — | her şey |
| playwright-stealth | 5/7 | 6/7 | iphey |
| patchright | 3/7 | — | BrowserScan Robot |
| patchright-hard | 5/7 | 6/7 | iphey |
| nodriver | 5/7 | — | DC IP |
| nodriver-hard | — | 6/7 | iphey |
| camoufox | 6/7 | **7/7** | — (şampiyon) |

Tek fail: **iphey.com** "Unreliable/Suspicious". Tur-2'nin amacı bu son
fail'i kırmak + şampiyonu sağlamlaştırmak.

---

## 1. Teşhis yöntemi: iphey DERİN raporu

**Sorun:** `parse_iphey()` yalnız verdict'i ("Unreliable") okuyordu —
HANGİ kontrol bozuk bilinmiyordu.

**Yöntem (`iphey_diag.py`):** iphey sayfasının TAM gövdesini + arka plandaki
tüm JSON API + WebSocket trafiğini yakalayan teşhis aracı yazıldı.

**Bulgular (kanıtlı):**
- iphey raporu 6 bölümden oluşuyor: SIGNALS / HARDWARE / SOFTWARE /
  NETWORK / LOCATION / BOT. BOT bölümü hasCDP/hasWebdriver/hasUserAgent/
  hasNavigator açar.
- Fail eden motorlarda iki isimli dedektör: **whale** ve **butterfly**
  ("Detected an inconsistent browser fingerprint").
- playwright-stealth'de üçüncü dedektör: **jungle** ("automated browser
  environment signal") → `hasCDP=true` (vanilla playwright'in
  Runtime.enable sızıntısı).
- iphey'in çekirdeği **WASM** içinde (261KB, cdn.iphey.com/index.js'e
  gömülü) + rapor **wss://api.iphey.com** üzerinden **şifreli** akıyor →
  dedektör mantığı tersine mühendislik yerine **diferansiyel deney** ile
  çözüldü: geçen motor (camoufox) ile kalen motorun raporlarını satır
  satır karşılaştırdık.

---

## 2. WebRTC gerçek IP sızıntısı — ÖLDÜ (kritik, VPN'i bypass ediyor)

**Kanıt:** patchright-hard'ın iphey raporunda `WebRTC IP: 47.57.232.232`
(Alibaba DC = sandbox'ın GERÇEK IP'si!) — WARP proxy'si aktifken.
playwright-stealth'ta 47.57.242.119. **WebRTC STUN paketleri proxy'yi
bypass ediyor.**

**Bayrak testi (`webrtc_flag_test.py`):** Chrome 158'de
`--force-webrtc-ip-handling-policy=disable_non_proxied_udp`,
`default_public_interface_only` ve `--disable-webrtc` bayraklarının HEPSİ
ölü — 4 kombinasyonun tamamı gerçek IP'yi sızdırdı.

**Çözüm A — `udpguard.c` (LD_PRELOAD, kendi yazdığımız C kütüphanesi):**
`sendto/sendmsg/sendmmsg` çağrılarını yakalar; SOCK_DGRAM (UDP) paketleri
hedef resolver/loopback değilse **sessizce yutar** (gönderildi gibi
davranır ama yollamaz). STUN yanıtı gelmez → srflx candidate üretilmez →
WebRTC IP = null. Yan etki: QUIC/HTTP3 de düşer → TCP/h2 kalır (TLS
katmanı zaten h2 sunuyor — tls.peet.ws kanıtı: `HTTP/h2`).
- NOT: LD_PRELOAD, Chrome'un seccomp sandbox'lı çocuk süreçlerinde kilit
  yaratıyor → `--no-sandbox` şart (konteynerlerde standart; sayfa
  komut satırını okuyamaz).
- NOT 2: `--no-sandbox` performance.now çözünürlüğünü Windows
  kanoniğinden saptırıyor (0.09999999962747097 vs 0.09999999986030161) →
  tur-2 sonunda varsayılan **kapalı**, `STEALTH_UDPGUARD=1` ile açılır.

**Çözüm B (varsayılan) — JS candidate filtresi:** `RTCPeerConnection`
constructor'ı sarılır; `icecandidate` olayında `typ srflx`/`typ relay`
(gerçek IP içeren) ve `typ host` (mDNS'siz) candidate'lar **hiç
yayılmaz**. uBlock Origin'in yaptığı şey = milyonlarca gerçek kullanıcının
deseni. Kanıt: iphey `WebRTC IP: null` gösterdi.

**Sonuç:** iki yol da çalışıyor; sandbox'ı açık tutmak için B varsayılan.

---

## 3. Font katmanı — GERÇEK Windows font evreni (fontconfig beyaz listesi)

**Kanıt:** İki Chrome motorun iphey `Client Rects` hash'i BİREBİR AYNI
(9d8fd6fcd4169946) = Linux font metrikleriyle render ediliyorlar;
`SVG Computed Style: 124.4063` (camoufox: 125.0000 = Windows metrikleri).

**Yöntem (`win_fonts.py`) — camoufox'un C++ fontconfig yönteminin ortam
seviyesi portu:**
1. **Gerçek MS fontları**: corefonts projesi (Arial, Times New Roman,
   Courier New, Georgia, Verdana, Trebuchet, Comic Sans, Impact, Webdings)
   + Wine projesi klonları (Tahoma, Marlett, Symbol, Wingdings, MS Sans
   Serif) + GitHub LFS aynasından GERÇEK Microsoft dosyaları (Segoe UI
   3 stil, Calibri 6 stil, Candara 4, Consolas 4, Corbel 4, Constantia 4,
   Gadugi, Segoe MDL2/Print/Script, Palatino Linotype, Lucida...).
   Toplam **77 dosya / 35 gerçek aile**.
2. **Klon yeniden adlandırma** (fonttools name tablosu): Selawik→"Segoe
   UI", Carlito→"Calibri", Caladea→"Cambria" (gerçekleri indikten sonra
   klonlar devre dışı — metrik birebirlik için gerçek dosya şart).
3. **FONTCONFIG_FILE beyaz listesi**: Chrome SADECE bu 77 dosyayı görür —
   Linux fontları (DejaVu/Noto/URW) tarayıcıdan tamamen kaybolur.
4. **Alias'lar** (varlık testi için): Consolas, Bahnschrift, Segoe UI
   Symbol, Sitka, Ebrima... → yakın gerçek fontlara.

**Kanıt (test):** Chrome'da genişlik-ölçüm font sonda: Arial/Segoe UI/
Calibri/Consolas/Tahoma ✓ bulunur; DejaVu/Noto/Liberation ✓ hiçbiri
yok; `SVG Computed Style: 125.0000` = Windows değeri; fontconfig
`fc-match` tüm Windows adlarını doğru dosyaya çözüyor.

---

## 4. WebGL DERİN profili (whale/butterfly'yi besleyen sızıntı)

**Kanıt 1:** playwright-stealth'ın GPU satırı RTX 2060 (yamalı!) ama
iphey `WebGL` hash'i, yamasız SwiftShader koşusuyla BİREBİR AYDI
(88106e7984aa0e8a) → **hash vendor/renderer'dan değil, getParameter
CAPS'lerinden + render çıktısından hesaplanıyor** → yalnız kimlik yamak
yetmiyor.

**Kanıt 2 (ölçüm, `webgl_probe.py`):** SwiftShader caps'leri gerçek
NVIDIA D3D11'den sapanlar: MAX_TEXTURE_SIZE 8192 (gerçek 32768),
MAX_VIEWPORT_DIMS [8192,8192] ([32768,32768]), MAX_RENDERBUFFER_SIZE
8192 (32768), MAX_FRAGMENT_UNIFORM_VECTORS 4096 (1024),
MAX_COMBINED_TEXTURE_IMAGE_UNITS 64 (32), MAX_CUBE_MAP 16384 (32768),
STENCIL_BITS 0 (8), + ARM/soft-renderer uzantıları (astc/etc/etc1/
pixel_local_storage) NVIDIA'da yok, NVIDIA'da olanlar (KHR_parallel,
EXT_disjoint_timer_query_webgl2, EXT_render_snorm, EXT_texture_norm16,
WEBGL_provoking_vertex) SwiftShader'da yok.

**Yöntem (stealth_js_v3):** camoufox'un C++ `webgl.py` yaklaşımının JS
portu — getParameter'da NVIDIA D3D11 caps seti + UNMASKED vendor/
renderer + getSupportedExtensions filtresi (fpgen'in GERÇEK RTX 4090
Windows kaydından uzantı listesi: sil 4 ARM uzantısı, ekle 6 masaüstü
uzantısı). Kanıt: iphey GPU satırı artık `ANGLE (Intel UHD...)` /
`RTX 2060` gösteriyor, caps'ler 32768.

**Render/readback katmanı:** gerçek GPU ≠ iddia edilen GPU iken canvas
readback SwiftShader imzası taşır. camoufox'un `host_rendering.py`
sırrı: Tor/LibreWord tarzı `privacy.resistFingerprinting` canvas
placeholder (readback = rastgele veri). JS portu: WebGL canvas'larında
toDataURL/toBlob → oturum-kararlı rastgele PNG; readPixels → tohumlu
bayt gürültüsü. **Tohum profilden gelir** → aynı profil ziyaretler
arası AYNI hash üretir (kanıt: iki ziyaret üst üste
cc49d1a146a7c21 = cc49d1a146a7c21).

---

## 5. CDP Sidecar — patchright'a JS enjekte etmenin yolu

**Kanıt zinciri (ham websocket deneyleri):**
1. patchright `ctx.add_init_script`'i BİLİNÇLİ çalıştırmıyor (tur-1);
   ham CDP `Page.addScriptToEvaluateOnNewDocument` kendi oturumundan
   da bloklu (tur-2 test).
2. Chrome 158: `--load-extension` KALDIRILDI (gerçek Chrome + playwright
   chromium'unda ölçüldü) → uzantı yolu ölü.
3. nodriver 0.50.8: script KAYDI navigasyonlarda sessizce çalışmıyor
   (script id döner ama uygulanmaz — title/DOM testiyle kanıt);
   `run_immediately=True` ise iphey CSP'sine takılıyor.
4. **Page.enable ÇAĞRILMADAN** addScriptToEvaluateOnNewDocument kaydı
   ölü; enable'lı doğrudan target websocket'inde çalışıyor.
5. Script **yalnız KAYDI YAPAN istemcinin açtığı navigasyonlarda**
   çalışıyor (playwright navigasyonunda değil — `__MINE__` testi).
6. playwright `evaluate` İZOLE DÜNYADA çalışır; **DOM paylaşımlı** →
   okuma/tıklama ana sürücüde kalabilir.

**Çözüm (`cdp_sidecar.py` + `patchright-ultra` motoru):**
- patchright Chrome'u `--remote-debugging-port=NNN` ile başlatır
  (Runtime.enable HİÇ çağrılmaz → hasCDP=false).
- Sayfa benzersiz marker'a açılır (`about:blank#SCARM`) → sidecar
  `/json/list`'ten O target'ı bulur, DOĞRUDAN target websocket'ine
  bağlanır.
- Sidecar: `Page.enable` + `addScriptToEvaluateOnNewDocument(stealth_js_v3)`
  + `Emulation.setUserAgentOverride` (UA + platform + acceptLanguage +
  **tam UA-CH metadata** — architecture boş kalıyordu, kanıtlı) +
  `Emulation.setTimezoneOverride`.
- **Navigasyonu sidecar yapar** (`UltraSession.goto`) → init script
  document_start'ta ÇALIŞIR; DOM okuma + tıklama patchright'ta kalır.

Bu mimari nodriver'ın ölü init-script yolunu da çözer (aynı sidecar
nodriver'a da takılabilir).

---

## 6. Tutarlılık senkronizasyonu (coherence) — "gerçek kullanıcı" deseni

camoufox'un `geoip=True`'sı ne yapıyorsa JS/CDP katmanında aynısı:
- **locale ↔ IP ülke**: WARP HK çıkışı → `navigator.languages=[en-HK,en]`,
  Accept-Language `en-HK,en;q=0.9` (CDP acceptLanguage + Chrome `--lang`).
  Kanıt: Language Tag satırı en-HK; "en-US ↔ HK IP" uyumsuzluğu kapandı.
  (Chrome `;q=0.9`'u kendisi ekler — elle ekleyince `;q=0.9;q=0.9` çifte
  q çıkıyordu, kanıtlı düzeltme.)
- **timezone ↔ IP**: `Emulation.setTimezoneOverride` (nodriver'da TZ env'i
  çalışmıyor — kanıt: iphey 'UTC' gördü; CDP override şart).
- **profesyonel profil kalıcılığı**: iphey GEÇMİŞ tutuyor (aliasmode
  analizi): sabit sinyaller aynı kalırken GPU/ekran ziyaretten ziyarete
  değişirse "inconsistent" basıyor → `gen_fingerprint_valid(profile=...)`
  parmak izini `~/.browser-stealth/profiles/<ad>.json`'a yazar ve
  YENİDEN KULLANIR. Canvas/WebGL readback tohumu da profilden gelir.

---

## 7. Ek kapatmalar (hepsi kanıtlı ihtiyaçtan)

| Sızıntı | Kanıt | Yamalar |
|---|---|---|
| `navigator.deviceMemory`=4, cores=2 (host) | iphey HARDWARE satırları | v2 prototype getter (BrowserForge fp) |
| Media Devices boş | iphey satırı boş; camoufox dolu | `enumerateDevices` → 2×audioinput+audiooutput+videoinput |
| `Voices: 0` (Linux'ta speech-dispatcher yok) | gerçek Windows Chrome 6+ ses | `getVoices` → David/Mark/Zira/George/Hazel (SAPI listesi) |
| `Storage: 10` (sandbox kota anomalisi) | iphey satırı; camoufox 1 | `storage.estimate` → 512GB kota / 90GB kullanım |
| navigator.platform=Linux ↔ UA Windows | tur-1 BrowserScan Robot | CDP setUserAgentOverride(platform=Win32) + UA-CH |

---

## 8. VPN/IP katmanı (tur-1 sonuçları geçerli)

- **WARP (AS13335)**: hosting=false, tüketici çıkışı — ASN katmanının tek
  temiz ücretsiz yolu. Bazen idle stall → `warp_watchdog.sh` (ölünce
  yeniden başlatır + 30 sn'de bir keepalive).
- **Opera (AS205016) / Hola zagent**: hosting=true (bulut VPS çıkışı) —
  iphey IP riskini DÜŞÜK görüyor (Risk 9/100) ama "Datacenter: true".
  camoufox bunlarla bile 7/7 geçiyor → **IP katmanı tek başına öldürücü
  değil; tutarlılık + C++ katmanı yeterince güçlüyse tolere ediliyor.**

---

## 9. Sonuç mimarisi (tur-2)

```
patchright-ultra  = patchright (CDP temiz) + cdp_sidecar (document_start
                    stealth_js_v3) + winfonts (gerçek MS fontları) +
                    IP-senkron locale/tz + kalıcı profil + WebRTC JS filtresi
playwright-stealth = vanilla playwright + add_init_script(v3) + winfonts +
                    aynı senkron seti (hasCDP=true kalır → jungle tavanı)
patchright-hard    = CDP platform/UA-CH + winfonts + IP-senkron (JS yok)
nodriver-hard      = CDP init script + winfonts + IP-senkron
camoufox           = C++ katmanı (dokunulmadı, şampiyon)
```

**Kalıcı dersler:**
1. JS seviyesinde tavan: Chrome motorlarında whale/butterfly'de
   direnen sinyal WebGL'in gerçek RENDER imzasıdır (SwiftShader) —
   JS yamasıyla tam kapatılamıyor; camoufox'un C++ katmanı şampiyon
   olmasının sebebi bu.
2. Tek tek özellikler değil TUTARLILIK kazanırıyor: her satır
   (dil/saat/GPU/font/WebRTC/kota) diğerleriyle AYNI hikâyeyi anlatmalı.
3. Kanıt olmadan yama yapma: her değişiklik önce ölçüldü (hash satırları,
   bayrak testleri, title/DOM deneyleri), sonra uygulandı.
