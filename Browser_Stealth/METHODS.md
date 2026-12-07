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

---

# TUR-4 (2026-12-08) — hayvanat bahçesi + direncin antisini kodlamak

## 0. Soru (kullanıcı)

> "direnen şeye antisini yapacak tool kodla ... eklenti olur, dll olur,
> tls tcp bağlanma vs.. olur" + "başka browserleri de dene brave, chrome,
> opera, firefox" + "bilinmedik yani ai için anti bot browserler, camoufox
> gibi araştır onları da dene" + "belki ungoogled chromium + request
> yaparsın js challengeyi ungooglede portlayıp geçersin" + "ai ın
> kullanabileceği TOOL haline getir" + "sadece Browser_Stealth ye pushla"

## 1. Araştırma: yeni anti-bot tarayıcılar (GitHub taraması)

| Proje | Ne | Linux binary? | Sonuç |
|---|---|---|---|
| **apostate** (heretic-tech) v0.5.1 | Chromium 155 fork; persona C++'ta üretilir; patchright sürücüsü; **MCP sunucusu AI ajanlara** | ✅ 187MB tar.zst | TEST EDİLDİ → §5 |
| **fingerprint-chromium** (adryfish) 150 | **UNGOOGLED** Chromium + C++ parmak izi; CLI bayrakları: `--fingerprint=<seed> --fingerprint-platform=windows --disable-non-proxied-udp` | ✅ 139MB tar.xz | TEST EDİLDİ → §5 |
| **fury** (furyteamtop) v0.8.6 | Chromium 158 fork, C++ persona, BotBrowser'ın özgür halefi | ❌ çekirdek yalnız macOS/Windows (Linux'a yalnız fury-server) | BELGELENDİ — test edilemedi |
| donut / aliasmode / clawbrowser | GUI profil yöneticileri (motorları: chromium fork / camoufox tabanı) | GUI | katalog — CLI akışına uygun değil |

## 2. Bilindik tarayıcılar — kurulum (hepsi ROOTSUZ)

- **Brave 158.1.100.62**: S3 apt havuzundan `.deb` → `dpkg-deb -x`
  (Chrome 158 ile aynı ana sürüm — mükemmel karşılaştırma ikizisi).
- **Opera 142.0.6098.9**: get.opera.com FTP `.deb` → `dpkg-deb -x`.
- **Firefox 161.0.1**: Mozilla tarball (artık .tar.**xz**!) → saf binary,
  **geckodriver 0.37.1 + selenium** ile (playwright juggler YAMASI YOK —
  gerçek kullanıcı binary'si).
- **ungoogled 150** (fingerprint-chromium): GitHub releases tar.xz.
- Opera'nın çöküşü **TEŞHİS EDİLDİ VE ÇÖZÜLDÜ**: açılışta GNOME
  `org.gnome.desktop.background` şeması sorgulanıyor; konteynerde yok →
  `GLib-GIO-ERROR` → SIGTRAP. Çözüm: `gsettings-desktop-schemas` deb'i
  rootsuz çıkarıldı + `glib-compile-schemas` + `GSETTINGS_SCHEMA_DIR`
  (kanıt: /tmp/opr-a.log → opera artık açılıyor).

## 3. ZOO MATRİSİ (7 gerçek tarayıcı × WARP) — kanıt: zoo_results/

| Motor | Sonuç | Fail | Not |
|---|---|---|---|
| brave-vanilla | **6/7** | iphey | otomasyon işareti temiz; Brave'in kendi farbling'i sannysoft/botd/browserscan'ı TEK BAŞINA geçiyor |
| brave-stealth | **6/7** | iphey | tur-3 yığını +6 yapıyor ama iphey duvarı aşılıyor değil |
| opera-vanilla | **6/7** | iphey | 142 bile 6/7 — Opera'nın kendi UA/sürüm tutarlılığı güçlü |
| opera-stealth | 5/7 | iphey, pixelscan | 142 + 158'e CDP UA basmak pixelscan'i bozuyor (uyumsuz kimlik) |
| firefox-vanilla | 1/7 | sannysoft, botd, browserscan, tlspeet, ipwho | geckodriver webdriver sinyalleri; VANİLA otomasyon = ölür (beklendiği gibi) |
| fpchromium | 5/7 | iphey, pixelscan | C++ parmak izi SAĞLAM (Win32 platform ✓) ama Chromium 150'nin TLS'i/yaşı pixelscan'e takılıyor |
| **apostate** | **6/7** | iphey | C++ persona 6/7 kulübüne giriyor — iphey teşhisi aşağıda |
| **camoufox (regresyon)** | **7/7 TAMAM MX=100** | — | **ŞAMPİYON KORUNDU** (matrix_results/champion_regression_tur4.json) |

**Sonuç:** hayvanat bahçesinde YENİ 7/7 yok; iphey duvarı yalnız
camoufox'ta kırılıyor. "Tek çalışan 7/7 yöntemi camoufox + WARP/Hola/Opera
mı?" → **EVET** (tur-4 itibarıyla hâlâ tek).

## 4. apostate'in iphey teşhisi — butterfly yine GPU'da

`iphey_diag` kanıtı (zoo_results/apostate_iphey_diag.json):
- HARDWARE: "Everything is fine", SOFTWARE: "Everything is fine",
  MX=80 ama SIGNALS satırı: **"Detected an inconsistent browser
  fingerprint (butterfly)"** → verdict "Unreliable".
- GPU satırı: `ANGLE (Intel, Intel(R) UHD Graphics 62...)` — apostate
  Intel UHD **İDDİA EDİYOR** ama GPU'suz VM'de gerçek rasterizasyon Intel
  DEĞİL → iddia↔render çelişkisi = butterfly.
- Ders: C++ persona bile render TUTARLILIĞI çözmedikçe duvarı aşamaz.
  camoufox'un sırrı: render çıktısını da (host_rendering.py, tohumlu
  readback) C++'ta üretiyor.

## 5. fakegpu.c — "dll" cevabı: LD_PRELOAD GL katmanı

**Kanıt 1 (çalışıyor):** `gcc -shared -fPIC fakegpu.c -ldl` → gltest
(GLX/Xvfb): `VENDOR=NVIDIA Corporation, RENDERER=NVIDIA GeForce RTX
4090/PCIe/SSE2, VERSION=4.6.0 NVIDIA 566.36` — sistem GL seviyesinde
tam NVIDIA kimliği (llvmpipe üstünden, kanıt test_fakegpu.py akışı).
glReadPixels hook'u tohumlu deterministik pertürbasyon yapıyor (profil
sabit → ziyaretler arası tutarlı).

**Kanıt 2 (Chrome'a giremiyor — dürüst sınır):**
- Chrome 158 varsayılan WebGL arka ucu **Vulkan-SwiftShader** (chrome://gpu
  ölçümü: "ANGLE (Google, Vulkan 1.3.0 (SwiftShader Device (Subzero)))").
- `--use-angle=gl` ile SİSTEM GL'ine zorlama girişimi → **WebGL bağlamı
  hiç açılmıyor** (libEGL eksikti; libglvnd deb'leri rootsuz eklendi,
  yine açılmadı — ANGLE GL arka ucu bu ortamda init olmuyor).
- Chrome'un dahili SwiftShader'ı **statik bağlı** → LD_PRELOAD fiziksel
  olarak erişemez.

**Kanıt 3 (Firefox'a da giremiyor):** Firefox WebGL'i sistem GL'i
kullanıyor (renderer "llvmpipe, or similar" göründü — kanıt
test_fakegpu_fx.py) AMA fonksiyonları **dlsym ile özel handle üstünden**
çözüyor → LD_PRELOAD interpozisyonu bypass edilir (FAKEGPU_LOG hiç
çıkmadı = hook hiç çağrılmadı).
- Sonraki adım (v2 için not): LD_LIBRARY_PATH'e **libGL.so.1 vekil
  (shim) kütüphanesi** koymak — dlopen "libGL.so.1" yoluyla yakalanır;
  ~600 GL/GLX sembolünü ileriye bağlayan proxy üretmek gerekir.
- İkili yama fikri (dizge uzunluğu kısıtı): libgallium-25.0.7
  içindeki "llvmpipe (LLVM 19.1.7, 256 bits)" 30 bayt → NVIDIA adı
  sığdırılabilir AMA vendor dizgesi "Mesa" (4 bayt) uzatılamaz →
  yarı-çözüm, uygulanmadı.

## 6. tls_shield.py — "tls tcp" cevabı: TLS/H2 kalkanı

curl_cffi (Chrome BoringSSL taklidi) + ölçüm (zoo_results/tls_shield_check.txt):
- **ja4 = t13d1517h2_8daaf6152771_cb7bf5808d99** (Chrome kanonu ✓)
- **akamai h2 = 1:65536;2:0;4:6291456;6:262144|15663105|0|m,a,s,p** (Chrome ✓)
- http_version = h2 ✓ → WARP üstünden bile tarayıcı-TLS'li istek.
- tls.peet.ws v2 API şeması DÜZ ja3/ja4/akamai kök seviyede (parser buna
  göre düzeltildi).

## 7. challenge_port.py — "ungoogled + request" cevabı (kullanıcının tarifi)

5 adım: curl_cffi hızlı istek → challenge tespiti (403 +
cf-mitigated/"Just a moment") → tarayıcı çözücü (fpchromium/apostate/
camoufox) → UA + çerezler taşınır → istek tekrar.

**Kanıt zinciri (scrapingcourse.com/cloudflare-challenge, WARP):**
1. fpchromium (ungoogled): challenge'ı ÇÖZEMEDİ (çerez boş, 108 sn) —
   Chromium 150 çok eski / managed challenge reddediyor.
2. camoufox: challenge'ı **38 sn'de çözdü, cf_clearance alındı** ✓
3. çerez + UA → curl_cffi (Chrome TLS): **403** — cf_clearance
   (IP, UA, **TLS**) üçlüsüne bağlı; UA Firefox iken Chrome TLS yollamak
   çerezi öldürüyor.
4. UA ailesine göre TLS seçimi eklendi (Firefox UA → impersonate=firefox135):
   yine 403 — JA4 birebir değil (camoufox FF158 vs curl_cffi FF135).
   **Sonuç:** katı TLS-bağlamalı CF sitelerinde çerez request katmanına
   TAŞINAMAZ (JA4 kopyalanmadan); ama araç İÇERİK GÜVENCESİ veriyor:
   port reddedilirse çözülmüş tarayıcı oturumundan sayfa çekilir →
   **solved: true, via: browser-fallback:camoufox** (kanıt:
   challenge_port_scrapingcourse.json, sayfa başlığı "Cloudflare
   Challenge - ScrapingCourse.com" = geçilmiş içerik).
5. nowsecure.nl: WARP temiz IP sayesinde DÜZ istek bile 200 (7.4 sn).

## 8. stealth_agent.py — AI'IN TEK KAPI ARACI

AI_TOOLS formatına uygun: altkomut CLI + JSON çıktı + SKILL.md.
- `session <url>` → şampiyon zinciri (camoufox+WARP+kalıcı profil) ile
  açar; başlık/metin/içerik dosyası/çerezler JSON döner (test:
  nowsecure.nl 200 + cf_clearance otomatik, 17.5 sn).
- `get <url>` → TLS kalkanı hızlı yol; challenge görürse `solve` önerisi.
- `solve <url>` → challenge portlama (§7).
- `check` / `engines` → süit + motor karar notları.

## 9. Tur-4 dersleri

1. **Render tutarlılığı**, C++ persona ile bile çözülmedikçe iphey
   butterfly'i düşmüyor (apostate kanıtı) — camoufox hâlâ tek 7/7.
2. Gerçek popüler tarayıcılar (Brave/Opera) tur-3 yığınıyla 6/7'ye
   ulaşıyor: duvar tarayıcı değil, RENDER imzası.
3. WebRTC artık kapanıyor (tur-3), fontlar gerçek (tur-3), TLS kalkanı
   Chrome kanonu (tur-4 §6) — kalan TEK sızıntı render imzası ve onun da
   tek cevabı C++ katmanı.
4. cf_clearance üçlüsü: (IP, UA, TLS-JA4) — request katmanına çerez
   taşımak için JA4 birebir gerekir; pratikte tarayıcı-fallback en
   güvenilir yol (§7).
5. Rootsu ortamda bile tam zoo kurulabilir: dpkg-deb -x + tarball +
   glib-compile-schemas (Opera düzeltmesi) — hepsi browser_zoo.py setup
   içinde otomatik.
