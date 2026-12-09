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

## 3. ZOO MATRİSİ (7 gerçek tarayıcı × WARP) — kanıt: evidence/zoo_results/

| Motor | Sonuç | Fail | Not |
|---|---|---|---|
| brave-vanilla | **6/7** | iphey | otomasyon işareti temiz; Brave'in kendi farbling'i sannysoft/botd/browserscan'ı TEK BAŞINA geçiyor |
| brave-stealth | **6/7** | iphey | tur-3 yığını +6 yapıyor ama iphey duvarı aşılıyor değil |
| opera-vanilla | **6/7** | iphey | 142 bile 6/7 — Opera'nın kendi UA/sürüm tutarlılığı güçlü |
| opera-stealth | 5/7 | iphey, pixelscan | 142 + 158'e CDP UA basmak pixelscan'i bozuyor (uyumsuz kimlik) |
| firefox-vanilla | 1/7 | sannysoft, botd, browserscan, tlspeet, ipwho | geckodriver webdriver sinyalleri; VANİLA otomasyon = ölür (beklendiği gibi) |
| fpchromium | 5/7 | iphey, pixelscan | C++ parmak izi SAĞLAM (Win32 platform ✓) ama Chromium 150'nin TLS'i/yaşı pixelscan'e takılıyor |
| **apostate** | **6/7** | iphey | C++ persona 6/7 kulübüne giriyor — iphey teşhisi aşağıda |
| **camoufox (regresyon)** | **7/7 TAMAM MX=100** | — | **ŞAMPİYON KORUNDU** (evidence/matrix_results/champion_regression_tur4.json) |

**Sonuç:** hayvanat bahçesinde YENİ 7/7 yok; iphey duvarı yalnız
camoufox'ta kırılıyor. "Tek çalışan 7/7 yöntemi camoufox + WARP/Hola/Opera
mı?" → **EVET** (tur-4 itibarıyla hâlâ tek).

## 4. apostate'in iphey teşhisi — butterfly yine GPU'da

`iphey_diag` kanıtı (evidence/zoo_results/apostate_iphey_diag.json):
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

curl_cffi (Chrome BoringSSL taklidi) + ölçüm (evidence/zoo_results/tls_shield_check.txt):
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

---

# TUR-5 — "diğerleri niye geçmiyor?"nin tam otopsisi + WebRTC Shield paketi

Soru (kullanıcı, tur-5): kaç başarımız var, sadece camoufox mu geçiyor,
WebRTC sızdırmayan şey kodla (eklenti/tool/dll), diğerlerini ÇÖZ.

## 10. BAŞARI SAYIMI (2026-12-08, tüm sonuç dosyalarından sayıldı)

- **7/7 TAM GEÇEN: 3 kombinasyon = 1 motor (camoufox) × 3 VPN**
  (WARP/Hola/Opera) + regresyon teyidi (champion_regression_tur4.json).
  Kullanıcının okuması DOĞRU: motor bazında tek şampiyon camoufox.
- **6/7: 19 koşu / 15 kombinasyon** — HEPSİ tek duvarda: iphey.
  (patchright-ultra ×3, patchright-hard ×3, playwright-stealth ×3,
  nodriver-hard ×2, brave-vanilla, brave-stealth, opera-vanilla, apostate)
- 5/7: 3 (fpchromium, nodriver-opera, opera-stealth), 1/7: firefox-vanilla.
- Bugünkü ek denemeler: patchright-ultra+LVP ve patchright-lvp → 6/7
  (yine sadece iphey, MX 70), apostate+lvp → 6/7 (MX 80).

## 11. LAVAPIPE KEŞFİ — render kaynağını değiştirmek (duvara en yakın darbe)

**Kapı:** Chrome dizinindeki `vk_swiftshader_icd.json` → ICD değişimi.
Chrome'un ANGLE-Vulkan'ı HARİCİ Vulkan ICD dinler; statik SwiftShader
yerine mesa **lavapipe** (libvulkan_lvp.so, rootless
`apt-get download mesa-vulkan-drivers` + dpkg-deb -x) takılır.

**Ölçülen kanıtlar (probe_render.py):**
| rasterizer | UNMASKED_RENDERER | maxTex | readback hash |
|---|---|---|---|
| SwiftShader (statik) | ANGLE (Google, Vulkan 1.3.0 (SwiftShader Device (Subzero)...)) | 8192 | 2158560396 |
| lavapipe (ICD) | ANGLE (Mesa, Vulkan 1.4.305 (llvmpipe (LLVM 19.1.7...))) | **16384** | **3811818736** |

- `--use-angle=gl` KAPALI kapı: Chrome 158 Linux ANGLE GL arka ucunu
  DERLEMİYOR (LD_DEBUG kanıtı: libEGL.so.1 hiç yüklenmiyor; sistemde
  EGL/GLES de yoktu — tur-4'te bu yüzden gltest ancak GLX'te çalıştı).
- VK_ICD_FILENAMES Chrome'un kendi loader'ını YÖNLEMLEMİYOR (Chrome kendi
  vk_swiftshader_icd.json'unu kullanıyor) → dosya takası tek yol.
- `lvp_persona.py icd --swap` sistemdeki 10 Chromium kurulumunun
  (chrome-opt, brave, opera, fpchromium×2, apostate, playwright×2,
  puppeteer, agent-browser) ICD'sini tek komutla değiştirir.

## 12. iphey'in WebGL hash'i CAPS'ten hesaplanıyor — render DEĞİL (devrim)

Diferansiyel kanıtlar:
- apostate (SwiftShader, Intel-persona caps) = **7e27048b4fd3629b**
- lvp-v4 (llvmpipe, doğal caps 16384) = **7e27048b4fd3629b** (aynı!)
- ultra+LVP (llvmpipe + JS RTX caps iddiası) = **dcc49d1a146a7c21**
- tur-4 v2 (SwiftShader doğal 8192 caps) = 88106e7984aa0e8a (dünkü kanıt)

→ hash = f(**getParameter CAPS seti**); JS readback tohumu hash'i ayrı
değiştiriyor (e7c40846) yani okuma kanalı readPixels/toDataURL'dan
geçiyor; AMA butterfly CAPS+render SINIFI ayrı kontrol ediyor:
llvmpipe da 'yazılım rasterizer' sınıfında (apostate+lvp testi: MX 80'de
kaldı, butterfly düştü ama ölmedi).

## 13. Tur-5 düzeltmeleri (hepsi ölçüldü)

1. **tz yedeği**: geoip çöktüğünde ülke→tz (Opera NL çıkışı 'America/New_York'
   profil tz'i ile çelişiyordu → 'masked location' sinyali).
2. **winfonts yeniden kurulum**: /tmp silinince font dizini yok oluyordu —
   SVG Computed Style 124.4063 (Linux) → 125.0000 (Windows) düzeltildi.
3. **Doğal cihaz hikâyesi**: mediaDevices 3 cihaz, storage.estimate ~121GB
   (512GB iddiası VM-sıyrığıydı), voices SAPI 3 liste.
4. **Zayıf makine personası** (camoufox şampiyon profili birebir):
   Intel(R) HD Graphics 400 + 4 çekirdek + 8GB — llvmpipe caps (16384)
   ile TUTARLI; RTX caps iddiası bırakıldı (Basic Render Driver + RTX
   caps + 16GB üçlü-çelişkisi whale'i besliyordu).
5. Sonuç: iphey MX 60 → 70. Whale+butterfly hâlâ direniyor (aşağıda
   neden). patchright-lvp motoru kayıtlı (lvp_persona.py).

## 14. fakegpu_vk.c/.so — Vulkan ICD vekili (v2 "dll" cevabı)

llvmpipe üstüne vekil ICD: (a) VkPhysicalDeviceProperties(2) vendorID/
deviceID/deviceName → Intel profili (ANGLE kimliği kaynaktan); (b)
**vkQueueWaitIdle sonrası eşlenmiş HOST_VISIBLE TRANSFER_DST tamponlarına
KONUMSAL-DETERMİNİSTİK tohumlu pertürbasyon** — JS'in ERİŞEMEDİĞİ
kanallar (captureStream, OffscreenCanvas, drawImage→2D) dahil TÜM
readback kanalları aynı tohumlu pikselleri görür (camoufox
host_rendering'inin Vulkan seviyesi karşılığı).
- Kanıt: readback hash ham llvmpipe 3811818732 → vekil ile 2786590720,
  çift okumada aynı (konumsal determinizm ✓).
- Loader sızıntıları çözüldü: negotiate sürüm tavanı 3 (v4 hızlı yolu
  bypass ediyordu), GetInstance/GetDeviceProcAddr sarmaları, P2 ofsetleri
  (properties@+16). gpuBench dahil init sorunsuz.
- SINIR: iphey yine 70'te — whale 'JS maskingleme tespiti' (apostate JS
  yığını olmadan whale almıyor), butterfly ise CAPS+render sınıfı
  kontrolü; ikisi de JS/DLL seviyesinden tam kapatılamadı (ölçüldü:
  gpuBench bizim Chrome'da SKIPPED, apostate'te TAKEN — nedeni çözülemedi).
  Chrome'da 7/7 hâlâ yalnız C++-persona forku (camoufox sınıfı) verebilir.

## 15. WebRTC Shield paketi — "eklenti olur, dll olur" cevabı (ÜÇ form)

Kullanıcı talebi: "WebRTC GERÇEK IP sızdırıyordu… sızdırmayan birşey
kodla eklenti tool dll". Üç form da kodlandı VE ölçüldü
(test_webrtc_shield.py, A/B/C):

| form | dosya | kanıt |
|---|---|---|
| **DLL** | webrtc_shield.c → webrtc_shield.so (LD_PRELOAD) | STUN UDP yutuldu: srflx 2→**0**, sadece mDNS host; DNS karadeliği: stun.*/turn.* + 27 sağlayıcı → 0.0.0.0 |
| **Eklenti** | webrtc_shield_ext/ (MV3, Chrome+Firefox) | srflx **0**, WebRTC AÇIK (disabled sinyali yok) — v3 JS filtresinin eklenti formu |
| **JS** | stealth_js_v5 içinde (v3'ün kanıtlı filtresi) | ultra+LVP koşusunda 'WebRTC IP: null' |

**Kritik yeni bilgi (ölçüldü):**
- Gerçek Google Chrome (brand) `--load-extension`u reddediyor:
  "‑-disable-extensions-except is not allowed in Google Chrome" →
  branded Chrome'da eklenti yolu ancak profil-seeding/policy ile
  (otomasyonda: launch_persistent_context).
- Chrome 137+ EPHEMERAL profilde uzantı YÜKLEMEZ + playwright default
  `--disable-extensions` içerir → eklenti testi
  `launch_persistent_context + ignore_default_args=['--disable-extensions']`
  gerektirir. Chromium build'lerinde (fpchromium/playwright chromium)
  --load-extension çalışır.
- Korumasız A koşusu bugün de sızdırdı: 47.57.242.119 (Alibaba gerçek IP).

## 16. Tur-5 dersleri

1. iphey duvarı TEK sinyal değil: whale (JS maskingleme) + butterfly
   (CAPS+render sınıfı) ikizi; render kaynağını lavapipe'a çevirmek
   hash'i değiştirdi ama sınıf kontrolünü tek başına geçmedi.
2. Chrome motorlarında 6/7 → 7/7 için kalan mesafe: (a) JS maskinglemeyi
   C++'a indirmek (patchright/CDP değil fork), (b) gpuBench skip'inin
   nedeni. İkisi de camoufox'un C++ katmanına denk iş — teyit: camoufox
   yine tek 7/7 (MX 100), apostate C++ persona ile 80.
3. "Ekran/özellik ne kadar doğal olursa olsun CAPS iddiala uyumlu
   kalmalı" — v5'in caps-sah telessiz + zayıf persona düzeni MX 60→70
   getirdi (en yakın Chrome-sonucu).
4. Rootless Vulkan ICD takası: Chrome'un her kurulumunda ayrı json var
   (10 adet) — lvp_persona icd --swap hepsini döndürür; --restore
   orijinale döner.


---

# TUR-6 — GOD MODE: iphey'in kaynağına iniş + Vulkan katman devrimi

Emir (kullanıcı, tur-6): "GOD MOD güncelleme yapacaksın: güçlendir, engel
olan yapılar için tool/dll/eklenti kodla, yöntemlerin hepsini METHODS'a
yaz, çalışan başarılıları kaydet, ne sızdırıyorsa parçala sızdırmasını
engelle. Elimizdeki yöntemler çoğalsın, engelleri thanos eldiveniyle
yok edelim."

## 17. iphey'in MOTORU TERSİNE MÜHENDİSLİĞİ (mv.js deobfuscate)

Kaynak: `https://ef.iphey.com/mv.js` (MixVisit motoru, 86 KB obfuscate).
**Yöntem (tekrarlanabilir):** `scripts/dump_mv_table.js` — mv.js'in
string tablosu fonksiyonu `a()` + decoder `b(i)` + shuffle IIFE'sini
Node'da kesip `b(0x74..)` tablosunu döktük, sonra tüm `b(0x…)` çağrılarını
çözülmüş string literalleriyle değiştirdik → `mv_deob.js` okunur hale geldi.

**Çıkan istihbarat (her biri ölçülü):**
- **gpuBench = WebGPU'da çalışıyor** (WebGL DEĞİL!): `navigator.gpu.
  requestAdapter({powerPreference:"high-performance"})` → `requestDevice`
  → WGSL fma compute shader (8192 iter, workgroup 256) → groups 256→65535
  ölçeklenir, ms>25'te durur → `{vendor, architecture, groups, ms, tflops}`
  gönderilir. Adapter bilgisi `adapter.info{vendor, architecture,
  description, device}` — dawn bunu **Vulkan Properties'ten** üretir
  (JS erişemez).
- **gpuGate (adapter filtresi)**: `!adapter || adapter.isFallbackAdapter ||
  /swiftshader|llvmpipe|lavapipe|softpipe|basic render|software/i.test(
  [vendor,architecture,description].join(' '))` → "no_gpu" → gpuBench
  SKIPPED. **P regex'i = yazılım-rasterizer kara listesi.**
- **Bot dedektörleri (istemci tarafı):** a5 = window anahtar taraması
  `(cdc_|\$cdc_|\$wdc_|__webdriver|__selenium|__fxdriver|__driver_|
  _Selenium|callPhantom|_phantom|__nightmare|domAutomation|__playwright|
  __pw|__puppeteer)` + tüm window fonksiyonlarının toString'inde
  `callPuppeteer` / `callBinding(bindingName` (playwright binding sızıntısı!)
  + puppeteer_X/X fonksiyon çifti karşılaştırması; a6 = console.context
  Error-getter yığını sondası.
- **Toplama görevleri:** task (worker hız eğrisi), cores (paralel
  hızlanma ölçümü → gerçek çekirdek taraması), fontCount, eme, drm,
  gpuCache (worker'dan ikinci GPU bilgisi), visible/whenVisible (sekme
  görünürlüğü), + ham `fast()` parmak izi (canvas/audio/webgl/screen/
  tz/locale/fonts/touch/brands...).
- whale/butterfly kararları **sunucuda** — istemci yalnız veri taşır.

## 18. gpuBench SKIPPED gizemi ÇÖZÜLDÜ (5 kapılı zincir)

1. `navigator.gpu` YOK: chrome://gpu → "WebGPU has been disabled via
   blocklist" (GPU süreci "Software only" + blocklist).
2. `--ignore-gpu-blocklist` YETMEZ: **dawn'ın KENDİ adapter blocklist'i
   ayrı** — çözüm: `--enable-dawn-features=allow_unsafe_apis,
   disable_adapter_blocklist --disable-dawn-features=disallow_unsafe_apis
   --enable-unsafe-webgpu --enable-features=Vulkan --use-angle=vulkan
   --disable-vulkan-surface --disable-gpu-sandbox` (kaynak: tigerabrodi.
   blog 2025 ölçümü + bizim webgpu_probe.py A/B testleri).
3. Bayraklarla navigator.gpu CANLANDI (hasGPU=true) — adapter
   google/swiftshader raporladı → P regex'iyle reddedildi → SKIPPED.
4. **KRİTİK ÖLÇÜM:** gpuBench SKIPPED bir FELAKET DEĞİL — camoufox
   (Firefox, navigator.gpu yok) 7/7'yi SKIPPED ile alıyor. AMA Chrome-158-
   Windows UA ile SKIPPED tutarsızlık sinyali olabilir (gerçek Windows
   Chrome'da WebGPU açıktır) → butterfly beslenmesi plausible.
5. **SON KAPI (bisect, 2026-12-08):** adapter'ın var olması için
   vendorID=0x1AE0 VE deviceID=0xC0DE (SwiftShader) OLMALI — Intel
   (0x8086/0x5A84) VEYA NVIDIA (0x10de/0x2484) kimliği adapter'ı NULL
   eder. deviceName/apiVersion/maxTex/deviceType yamaları zararsız.
   → **Chrome yazılım modunda WebGPU adapterını birebir SwiftShader'a
   kilitler; gpuBench'i Chrome-UA ile TAKEN+Intel almak C++-persona
   forku olmadan İMKANSIZ (tur-5 §16 tespiti adapter düzeyinde kanıt).**

## 19. VULKAN ABI ARKEOLOJİSİ (v2'nin üç sessiz hatası — kanıtlı)

İzole C testi (`scripts/test_icd_direct.c` hex dökümü) + VK_LOADER_DEBUG:
1. **VkPhysicalDeviceProperties gerçekte:** `deviceType@16, deviceName@20`
   (v2 ismi +16'ya yazıyordu → deviceType'ın üstüne "Inte" yazıp kalan
   string "l(R) HD Graphics 400" sızıyordu — loader günlüğünde görüldü).
2. **vkGetPhysicalDeviceProperties VOID döner** — v2 onu VkResult
   sandı, dönüş kaydedicisindeki çöpü `r==VK_SUCCESS` diye kontrol etti
   → Properties2 yaması KOŞMADAN geçiyordu (iz: r=37002240).
3. **lavapipe yalnız "vkGetPhysicalDeviceProperties2KHR" bilir** — KHR'sız
   core ada gipa NULL döner → loader Properties2'yi v1'den taklit eder →
   pNext driverProperties HİÇ dolmaz → çözüm: NULL'da KHR takma adını
   denemek (v3/v4 + katmanda `alias_of()`).
4. **Loader 1.4.309 (LDP_DRIVER_7):** api_version 1.4 manifesti ICD
   interface ≥5 ister — v2'nin negotiate tavanı 3 loader uyarısıyla
   reddediliyordu → v3/v4 tavanı 5 (pdpa sarmalı da export edildi).
5. **VkPhysicalDeviceDriverProperties ofsetleri:** driverName@16,
   driverInfo@272 (v2: 24/280 → 8 bayt kaymış yazma → boş string).
   (ANGLE-Chrome158 sürücü adını +20'den okur gibi davranıyor —
   "l Corporation" izi; iphey driverName okumadığından kozmetik.)

## 20. fakegpu_layer.c — ÖRTÜK VULKAN KATMANI (yeni mimari)

ICD yerine **loader'ın birinci sınıf mekanizması**: `implicit layer`.
Kurulum: `lvp_persona.py layer --install` → XDG yolunda
implicit_layer.d/fakegpu.json (FAKEGPU_LAYER=1 env kapısı — yalnız bizim
lansmanlar etkilenir). Katman zincirde ZORUNLU durur: Properties,
Properties2 (KHR dahil), MemoryProperties2 + vkQueueWaitIdle readback —
hepsi sarmalanır; loader emülasyonuna takılmaz.

**Kanıt (izole + Chrome):** `test_icd_direct` v2 sorgusu → api=1.3.1
vid=0x8086 did=0x5A84 type=1(INTEGRATED) name='Intel(R) HD Graphics 400'
driverName='Intel Corporation' driverInfo='Intel build 31.0.101.2115' ✓;
Chrome'ta UNMASKED_RENDERER = "ANGLE (Intel, Vulkan 1.3.1 (Intel(R) HD
Graphics 400 (0x00005A84)), l Corporation)" — llvmpipe/Mesa izi YOK.

## 21. fakegpu_vk.c v4 — ÇİFT ARAYÜZLÜ SwiftShader SHIMİ

Keşif (nm -D kanıtı): Chrome'un gerçek libvk_swiftshader.so'su HEM
`vkGetInstanceProcAddr` (kütüphane arayüzü — Chrome yazılım modunda
kütüphaneyi DOĞRUDAN böyle kullanıyor) HEM `vk_icd*` (loader arayüzü)
ihraç eder. v3 yalnız icd ihraç ediyordu → doğrudan yol KHR_surface'sız
öldü. v4 ikisini de ihraç eder + `dladdr` ile kendi dizinindeki
`libvk_swiftshader_real.so`'yu bulur (her Chromium kurulumuna kopyalanır).
Kurulum: `lvp_persona.py shim --install` (geri almak: --restore).

Persona yamaları: deviceType=1, deviceName=Intel HD 400, vendor/deviceID
SwiftShader kalır (§18-5 kapısı), **apiVersion=1.3.1, maxTex 8192→16384
(HD 400 caps sınıfı — iphey hash=f(CAPS) tur-5 §12)**, tohumlu readback
pertürbasyonu aynen.

## 22. patchright-god motoru + ölçülen sonuçlar

Yığın: ICD→lavapipe + fakegpu KATMANI (XDG env) + SwiftShader SHIMİ v4 +
GOD_DAWN_FLAGS + v5 zayıf persona JS + cdp_sidecar. Kayıt:
`lvp_persona.py` (`launch_patchright_god`, `--engine patchright-god`).

Ölçüm (opera EU çıkışı, Amsterdam):
- **sannysoft: TAM GEÇİŞ** — WebDriver missing ✓, Chrome present ✓,
  Permissions prompt ✓, PluginArray ✓, WebGL Intel D3D11 ✓, languages
  nl-NL ✓ (IP tutarlı), PHANTOM/HEADCHR çiftleri ok ✓.
- **iphey: MX 70, whale+butterfly devam** — GPU ham zincir artık saf
  Intel olmasına rağmen ikizler sunucu tarafında direniyor (§24).
- api `/v1/more`: taken=[webrtc, eme, cores], skipped=[gpuBench] ✓.

## 23. godmode_audit.py — SIZINTI PİLİ ("parçala" emrinin aracı)

Tek komutla 8 site koşusu + ayrıştırma + ekran görüntüsü + JSON rapor:
sannysoft, iphey, pixelscan, creepjs, browserleaks/js, browserleaks/webgl,
fingerprint.com, EFF CoverYourTracks. İlk koşu raporu:
`evidence/godmode_audit/godmode_audit_patchright-god_opera.json` (+ PNG'ler).
Bulgular: browserleaks maxTex=16384 ✓ (persona caps), UA Chrome 158 ✓.

## 24. whale izleme — istemci tarafı TEMİZ, duvar sunucuda

`whale_probe.py` (mv.js'ten kopyalanmış dedektörlerle) patchright-lvp'de:
marker_keys=[] ✓, ts_callBinding=null ✓, puppeteer_pairs=[] ✓,
toString zinciri native ✓, webdriver descriptor şekli doğal ✓, iframe
değeri tutarlı ✓ (window[0] farkı gerçek tarayıcıda da olur).
→ whale, JS maskinglemeyi istemcide YAKALAMIYOR; sunucu veri çapraz
kontrolü (olası kaynaklar: Canvas hash + readback tohumu + audio hash
f31a375ca2588a50 + Stack Overflow Counter 9070 kombinasyonlarının
MixVisit DB'sindeki gerçek kullanıcı kümeleriyle uyumu).
Chrome motorlarında 7/7 = C++-persona forku (§18-5 kanıt zinciriyle).

## 25. Tur-6 dersleri

1. iphey'i anlamak istiyorsan MOTORUNU deobfuscate et — 1 saatlik
   string-tablosu dökümü, 5 tura mal olan soruları 15 dakikada çözdü.
2. ICD oyunu loader emülasyonuna yenilir; KATMAN (implicit layer)
   her çağrıyı zorunlu yakalar — persona için doğru mimari.
3. Chrome yazılım-GPU'da WebGPU adapterını SwiftShader kimliğine
   kilitler — bu, Chrome-UA ile gpuBench TAKEN alınamayacağının
   adapter düzeyinde kanıtıdır (bisect: Intel/NVIDIA → null).
4. gpuBench SKIPPED tek başına ölümcül değil (camoufox kanıtı) ama
   Chrome-Windows UA ile tutarsızlık sinyali olabilir.
5. ABI ofsetleri HEX İLE DOĞRULA: v2'nin üç sessiz hatası da
   "çalışıyor" görünen kodun içine gömülüydü.
6. Klasik bot dedektörleri (sannysoft) TAM geçiliyor — kalan duvar
   tamamen sunucu tarafı veri tutarlılığı (whale/butterfly).


## 26. Branded Chrome eklenti kapısı AÇILDI (profil-seeding, ölçülü)

Tur-5 §15'te kalan son eklenti engeli kapandı: `webrtc_shield_ext/
seed_profile.py --seed` (Chromium build + --load-extension ile kalıcı
profil bir kez açılır → eklenti profilin Preferences'ına gömülür) sonra
**branded Google Chrome aynı --user-data-dir ile açılır → eklenti MEVCUT
ve etkin kalır** (ölçüm: "Default/Preferences: eklenti MEVCUT (etkin
görünüyor)"). `--check` ile doğrulanır. Branded Chrome'un
`--load-extension` reddi böyle bypass edilir.

## 27. Tur-6 çıktı envanteri (çalışan başarılılar kaydı)

| varlık | tür | kanıt |
|---|---|---|
| fakegpu_layer.so | DLL/so (implicit layer) | Chrome UNMASKED_RENDERER saf Intel |
| fakegpu_vk.so (v4) | DLL/so (çift arayüz shim) | yüklenme logu + persona alanları |
| patchright-god | motor | sannysoft TAM geçiş; iphey MX 70 |
| godmode_audit.py | tool | 8 site JSON raporu + PNG |
| webgpu_probe/god_probe/whale_probe | tool | WebGPU/adapter/whale ölçümleri |
| seed_profile.py | tool | branded Chrome eklenti taşındı |
| mv_deob bilgisi | istihbarat | P regex + gpuBench WGSL + a5/a6 |

## 28. TUR-7 / x1 — fakegpu_gl.c: GPU'YU ÇEKEN POİNTER HOOK'U

Kullanıcı emri: "GPU'yu çeken pointerı hooklayıp kendi istediğini
yazdırabilirsin istersen." → LD_PRELOAD GL/GLX katmanı (webrtc_shield
mimarisiyle aynı aile). ÜÇ saldırı yüzeyi:

1. **DOĞRUDAN interposition**: `glGetString`/`glGetStringi` sembolleri
   preload kütüphanesinden çözülür (linker kuralı) → GL_RENDERER/VENDOR/
   VERSION/GLSL persona stringleri döner.
2. **POİNTER ÇÖZÜMÜ (x1'in kalbi)**: `glXGetProcAddress`/`...ARB` sarmalanır;
   "glGetString"/"glGetStringi" istendiğinde persona yazan TRAMPOLINE
   döndürülür — tarayıcılar (ANGLE/WebRender/eklentiler) GL'i ÇÖZÜLMÜŞ
   POİNTER üzerinden çağırır, PLT asla kullanmaz.
3. **MESA İZ KAZIMA**: GL_EXTENSIONS + glGetStringi + glXQueryExtensions-
   String'deki GL_MESA_*/llvmpipe/swrast/zink/virgl ihbarcıları ayıklanır.

Persona (varsayılan; motor hikâyesiyle BİREBİR): VENDOR "Google Inc.
(Intel)", RENDERER "ANGLE (Intel, Intel(R) HD Graphics 400 Direct3D11
vs_5_0 ps_5_0, D3D11)". Env: FAKEGL_VENDOR/RENDERER/VERSION/GLSL/STRIP/
DISABLE/LOG + FAKEGL_CLAMP_MAXTEX (üst kırpma 16384 = HD 400 sınıfı).

**İzole kanıt** (`test_fakegpu_gl.c`, Xvfb+LIBGL_ALWAYS_SOFTWARE, hex döküm):
| Yol | Hooksuz | Hook'lu |
|---|---|---|
| A) PLT renderer | "llvmpipe (LLVM 19.1.7, 256 bits)" | ANGLE Intel D3D11 ✓ |
| B) POİNTER renderer | llvmpipe | **AYNI persona ✓ (trampoline)** |
| GL_EXTENSIONS iz sayacı | 5 | 0 |
| glGetStringi (ES3 core) iz | 4 | 0 |
| GLX server ext iz | 3 | 0 |
| D) render piksel hash | 27694621 | 27694621 (DEĞİŞMEDİ → render bozulmuyor) |

Kanıt dosyaları: evidence/fakegpu_gl_evidence/ (baseline_hooksuz.txt,
hooklu_persona.txt, fakegpu_gl_kanit.json). Mimari ders: dlsym(handle)
yolu preload'ı BYPASS eder (kontrol amaçlı ölçüldü) — gerçek tarayıcılar
PLT/poıntla yolu kullanır, ikisi de kapalıdır.

## 29. TUR-7 — üç sessiz sızıntı bulundu ve ÖLDÜRÜLDÜ (13-sitelik pil v2)

godmode_audit v2: 8 → **13 site** (+ rebrowser bot-detector, CleanTalk
blacklists, fingerprint-scan.com, deviceandbrowserinfo.com/are_you_a_bot,
scamalytics.com/ip — APIVoid'un halka açık tek-tık testi yok: curl 404
kanıtı /api/ip-threat-test/ ve /ip-threat-test/). + BYPASS-ORANI skoru
+ wafprobe tarzı teşhıs ("hangi sinyal nerede yakalandı").

### 29.1 cdp_sidecar runImmediately — TUR-7'NİN EN KRİTİK DÜZELTMESİ
**Semptom:** worker_probe, patchright-god'da `__SC2__`/`__SC5__`
işaretlerini HİÇ bulamadı (hc=2 gerçek host) — ama CDP UA override
çalışıyordu (platform=Win32). **Bisect:** minik `window.__MIN__=1`
script'i bile koşmuyor; `runImmediately: true` eklenince about:blank'de
ANINDA + her navigasyonda çalışıyor. **Sonuç:** Chrome 158 (8127.107)
ham CDP oturumlarında `addScriptToEvaluateOnNewDocument` bu bayrak
olmadan SESSİZCE hiç ateşlenmiyor. Tüm ultra/lvp/god motorları bu
düzeltime bağlı — önceki koşuların kısmi başarısı UA override'ından
geliyordu, JS yaması rastgele çalışıyordu. Kanıt: `worker_probe.py`.

### 29.2 WORKER KALKANI — devbrowser'in TEK öldürücü sinyali
**Ölçüm (13-sitelik pil):** deviceandbrowserinfo.com/are_you_a_bot →
"❌ You are a bot!" — 21 kontrolün 20'si PASS, tek sinyal:
`hasInconsistentWorkerValues: true`. fpscan ayrıca Worker context'te
"Is Same As Main JS Context: false" (worker platform='Linux x86_64',
languages='en-US,en', hc=2/dm=4, WebGL=Vulkan flavor) raporluyordu.
**Kök neden:** Worker'ın AYRI global scope'unda navigator yamaları yok
(CDP UA override worker platform/languages/hc/dm'yi kapsamıyor).
**Anti (V5_EXTRA'da):** Worker/SharedWorker constructor sarmalanır;
worker kaynağı (blob:/data:/same-origin) senkron okunur (XHR-sync),
başına ana sayfanın O ANKİ persona değerlerini yazan önyazı eklenir:
platform/hc/dm/language/languages + WebGL UNMASKED_VENDOR/RENDERER
(D3D11) getParameter override. Module worker'lar ve CSP engeli →
sorunsuz ham yol. Worker.toString() native string döner.
**Ölçülen sonuç:** ana=worker BİREBİR (hc=4/dm=8/Win32/nl-NL/en),
devbrowser **"isBot": false**, fpscan Worker context
**"Is Same As Main JS Context: true"** + worker WebGL D3D11 flavor.

### 29.3 Linux font sızıntısı — 12 → 22 saf Windows fontu
fpscan Fonts bölümü (düzeltmeden önce): Calibri, **DejaVu Sans,
Liberation Sans, Nimbus Sans, FreeSans...** — Linux font evreni sızıyordu
(win_fonts whitelist'i sandbox dönüşünde silinmişti + cabextract
libmspack0t64 eksikti). Kurulum onarıldı (gerçek MS corefonts + Segoe UI
ailesi + LFS winreal seti). Sonra: **Segoe UI, Calibri, Candara,
Consolas, Tahoma, Marlett, Wingdings... 22/22 Windows** — tek Linux
yazı tipi YOK.

### 29.4 Pencere geometrisi — outer > screen anomalisinin ölümü
fpscan Display bölümü (önce): screen 1920x1080 ama **outer 1928x1165
> screen, inner 1920x1080 = tam ekran** — tarayıcı UI'sı olmayan pencere
= başsız makine deseni. Anti: Xvfb = persona ekranı, viewport = (w-16,
h-220) → pencere ekranın içinde, inner ≠ screen (gerçek tarayıcı deseni).
nodriver-god: --window-size=1264,640 (Xvfb 1280x720 içinde).

### 29.5 fpscan skor gelişimi (ölçülmüş etki)
| Sinyal | Tur-7 öncesi | Tur-7 sonrası |
|---|---|---|
| Hardware/OS | +108 High | **+58 Medium** |
| Network/proxy | +50-65 | +50 Medium (IP geçmişi — tarayıcı dışı) |
| Browser | +68 High | +68 High (Linux Chromium API-bitmask — C++ forku) |
| Worker context | false (tutarsız) | **true ✓** |
| Fonts | 12 (Linux sızıntı) | **22 Windows ✓** |
| bot_score | 100 | 100 (Browser+Network katmanları direniyor) |

## 30. TUR-7 — kurtarma + orkestrasyon + ajan bağlantısı + skorbord

1. **nodriver-god motoru (x3 kurtarma):** tur-4'te nodriver-hard+opera
   5/7 idi (sannysoft WebDriver LEAK + iphey). God yığını nodriver'a
   taşındı (ICD+katman+shim+dawn+v5+--window-size; JS yolu UZANTI —
   tur-2 kanıtı: nodriver'da CDP init script navigasyonlarda ölür).
   **Sonuç: 6/7** (sannysoft 34/37→**57/57**, tek düşen iphey).
   Kanıt: evidence/matrix_results/nodriver-god_opera.json.
2. **profile_zoo.py (antibot §6-7):** N paralel izole ajan — her biri
   kendi kalıcı profili (~/.browser-stealth/zoo_profiles/agent_K →
   returning-device), kendi DETERMİNİSTİK tohumu (0x5EED0000+K·0x13571101
   → profil başına farklı canvas hash), kendi Xvfb/CDP portu; URL'ler
   round-robin. Ölçüm: 3/3 ajan sağlıklı (evidence/zoo_results/profile_zoo_tur7.json).
   launch_patchright_god artık user_data_dir + seed alıyor
   (launch_persistent_context + _CtxAsBrowser adaptörü).
3. **browser_stealth_mcp.py (antibot §6-8):** MCP stdio sunucusu
   (stdlib-only, newline JSON-RPC): stealth_open / stealth_check /
   stealth_audit / stealth_ip / profile_zoo / methods_lookup. Protokol
   testi: initialize + tools/list + 4 araç çağrısı ✓ — her ajan
   çerçevesi (Claude Desktop vb.) `python3 browser_stealth_mcp.py` ile
   bağlanır.
4. **skorboard.py + SCOREBOARD.md (x4):** tüm sonuç dosyalarından
   çalışan/çalışmayan envanteri — tek komutla yeniden üretilir.
5. **Kalıcı dürüst sınır:** iphey whale/butterfly MX 70 (sunucu tarafı),
   fpscan Browser +68 (API-bitmask → C++-persona forku), Cloudflare
   'her zaman challenge' (IP kalitesi). Araç envanteri: 20 ÇALIŞIYOR,
   1 KISMEN (challenge_port — IP'ye bağlı), 0 ölü.

# TUR-8 (2026-12-08) — GOD MOD güncellemesi: Thanos dalgası — 4 sızıntı parçalandı

> Emir: *"Güçlendir + Engel olan yapılar için tool, dll, eklenti, ne gerekiyosa
> kodla, yöntemlerin hepsini methods'a yaz, çalışan başarılıları da yöntemlere
> kaydet, ne sızdırıyorsa parçala sızdırmasını engelle."*
>
> Tur-7 pilinin (§23, §29) ham gövdeleri yeniden otopsi edildi + canlı iz
> (FAKEVK_TRACE hex dökümü) alındı. DÖRT sızıntı kök nedeninden öldürüldü.

## 31. SCREENLOCK — imkânsız ekran geometrisinin ölümü (sannysoft PHANTOM_WINDOW_HEIGHT)

**Belirti (tur-7 pilinde gizli kalan):** sannysoft tablosunda
`PHANTOM_WINDOW_HEIGHT FAIL` — verdict ayrıştırıcısı yalnız `(failed)`
bakıyordu, `FAIL` bloğunu görmüyordu (bu körük de kapatıldı: verdict artık
`\bFAIL\b` de yakalar).

**Ölçülen kök neden:** Playwright `new_context(viewport=...)`,
`Emulation.setDeviceMetricsOverride`'ı **screenWidth/screenHeight = viewport**
değerleriyle çağırır → `screen.*` = 1904x860 (pencere boyutu!). SC2'nin
eski §8 yaması da `availHeight = FP.sh-40 = 1040` yazınca sonuç:
`avail(1040) > screen.height(860)` — gerçekte İMKÂNSIZ fizik + pencere
`outer(945) > screen(860)`. Scanners bu geometriyi "bot" diye okur.

**Çözüm (iki katman):**
1. `new_context(..., screen={"width": w, "height": h})` — 6 motor
   (patchright-god/lvp/ultra, playwright-stealth, patchright-hard,
   fpchromium-zoo): monitör = persona ekranı (1920x1080), pencere =
   viewport (1904x860) — gerçek masaüstü deseni.
2. SC2 §8 → **SCREENLOCK (prototype seviyesi):** `Screen.prototype`
   üzerinde `width/height/availWidth/availHeight/availLeft/availTop`
   native-görünümlü getter'lara sabitlenir (idempotent: değer zaten
   personasaysa dokunmaz; tüm iframe realm'leri kapsar).

**Kanıt (canlı, sidecar Runtime.evaluate — ana dünya):**
`screen=1920x1080, avail=1920x1040, outer=1912x945, avail_gt_total=false,
outer_gt_screen=false` + sannysoft PHANTOM blokları **hepsi ok**
(`evidence/godmode_audit/godmode_audit_patchright-god_opera.json`).

## 32. API_SURFACE — Windows Chrome 158 bitmask kapanışı (fpscan Browser +68 kökü)

**Ölçülen kök:** fpscan Browser özellik tablosunda Linux Chromium'da olmayan
ama gerçek Windows Chrome'da olan iki masaüstü API'si FALSE:
`Audio Session=false`, `Select Audio Output=false`. (Kalan false'lar —
Buffer/ShowModalDialog/BarcodeDetector/ApplePay — gerçek Windows
Chrome'da da false: DOKUNULMAZ; aşırı yamalama yeni tutarsızlık yaratır.)

**Çözüm (V5_EXTRA'ya eklendi):** `navigator.audioSession` (AudioSession
nesnesi: state='running', suspended=false, defaultTransferralState,
native-görünümlü addEventListener vb.) prototype'a tanımlanır —
`'audioSession' in navigator` prototip zincirinden true döner; ve
`navigator.mediaDevices.selectAudioOutput` (native-görünümlü fonksiyon,
gerçek çağrı Windows'un davranışıyla aynı şekilde `NotAllowedError` reddi).
toString maskesi: V5_EXTRA'nın kendi `__nat` maskeri — SC2 maskerine
ZİNCİRLENMİŞ `Function.prototype.toString` (SC2-maskeli fonksiyonlar
kendi maskelerini korur — zincir kırılmaz).

**Kanıt:** fpscan bit maskesi `10001111000101111000111111111` →
`10001111000101111110111111` (2 bit kapandı), `Audio Session: true`,
`Select Audio Output: true` (audit JSON). Ayrıca /events JSON'unun CDP ile
yakalanmasıyla fpscan'in **8 bot sinyalinin TAMAMI temiz** kanıtlandı:
webdriver=false, webdriverWritable=false, seleniumProperties=false,
cdpStackCheck=false, playwrightFlags=false, chromeDriverFlags=false,
automationKeysCheck={detected:false}, evalLength=33 (native değer) —
ve workerJSContext/iframeJSContext `isSameAsMainJsContext: true`
(tur-7 worker kalkanı + iframe bütünlüğü teyit).
**Kalan +68 High: sunucu tarafı referans-model karşılaştırması (tescilli)
— JS/DLL seviyesi ölçülebilir hiçbir sinyal bırakmadı. C++-persona forku
duvarı (§18-5) buFamilya; dürüst kayıt.**

## 33. fakegpu +4 ABI DÜZELTMESİ — "l Corporation" kayması + driverID=13 llvmpipe sızıntısı

**Keşif yöntemi (tur-8'nin en derin kazısı):** izole dünya (page.evaluate)
ham ANGLE dizesini gösterdi:
`ANGLE (Intel, Vulkan 1.3.1 (Intel(R) HD Graphics 400 (0x00005A84)),
l Corporation)` — "Intel Corporation"dan 'Inte' eksik!
FAKEVK_TRACE=1 ile zincir düğümünün ham hex'i döküldü:
`drvRAW: a0c79d3b 0000000000000000 00000000 0d000000 6c6c766d70697065...`
= sType=1000196000, pNext=0, **@16'da 13 (VK_DRIVER_ID_MESA_LLVMPIPE!)**,
@20'de "llvmpipe".

**Kök neden:** `VkPhysicalDeviceDriverProperties` gerçek düzeni
`sType@0 pNext@8 **driverID@16** driverName[256]@**20** driverInfo[320]@**276**`
— katman ve v4 shim, driverID alanını UNUTMUŞ, driverName'i @16'ya
(4 bayt kayma) ve driverInfo'yu @272'ye yazıyordu. Sonuç: okuyucu (ANGLE)
driverName'i @20'den okuyunca "l Corporation" görüyor + driverID ham
13=MESA_LLVMPIPE sızıyordu (tarayıcılardaki en değerli "yazılım
rasterizer" sinyali!).

**Çözüm:** `fakegpu_layer.c` + `fakegpu_vk.c` (v4) aynı düzeltme:
`P_DRIVER_ID=6 (VK_DRIVER_ID_INTEL_OPEN_SOURCE_MESA)` @16'ya yazılır,
driverName@20, driverInfo@276 (memset 320). Yeni env anahtarı
`FAKEVK_DRIVER_ID`. İkisi de yeniden derlendi + 6 kurulumda yeniden
kuruldu (shim_install).

**Kanıt (canlı, ham izole dünya):** renderer kuyruğu artık TAM
`...0x00005A84)), Intel Corporation)` — kayma yok, driverID=6.
(browserleaks ana dünya değeri zaten JS override ile D3D11 persona:
`ANGLE (Intel, Intel(R) HD Graphics 400 Direct3D11 vs_5_0 ps_5_0, D3D11)`)

## 34. DENETİM PİLİ v3 — ölçemediğimiz siteleri ölçülebilir yaptık

1. **fingerprint.com → FingerprintJS açık kaynak demosu:** playground 404
   ("Ooops" sayfası) — değişti: fingerprintjs.github.io, visitorId DOM'a
   basılır. **Ölçüldü: `a0d75c61b62ab9b50246e9f4a23f3c5d`** (PASS).
2. **browserleaks '!' artefaktı:** UNMASKED satırlarındaki '!' ikonu
   default.js'in `ico(3)` TİP göstergesi — TÜM tarayıcılarda çıkar
   (kaynak okundu: `-1!==e.id.indexOf("UNMASKED_")&&t===d[c][e.id]` —
   string-tip kontrolü). Sızıntı değil; parser temizlendi.
3. **CleanTalk:** eski akış (düğme tıkla + 'spam activity' ara) DB
   İSTATİSTİK metnini yanlış-pozitif yakalıyordu. Yeni: doğrudan
   `/blacklists/<çıkış-IP>` — anti-crawler interstitial'i gerçek
   tarayıcıda JS ile kendiliğinden geçer, verdict sunucuda render.
   **Ölçüldü: "karalistede değil" (PASS)** — Opera NL IP temiz.
4. **Scamalytics:** doğrudan `/ip/<çıkış-IP>` — **fraud 25, risk High**
   (Opera paylaşımlı IP kalitesi; tarayıcı tarafı değil — IP toprakları
   duvarı, dürüst kayıt).
5. **_exit_ip(proxy) yardımcısı:** ipwho.is üzerinden (socks/http
   destekli) — dinamik IP sayfalarını besler.
6. **creepjs:** FP ID + headless%/stealth% ayrıştırma → **PASS**
   (headless %<40).

## 35. TUR-8 ÖLÇÜMÜ — 13-site pil (evidence/godmode_audit/godmode_audit_patchright-god_opera.json)

| Site | Tur-7 | Tur-8 | Delta |
|---|---|---|---|
| sannysoft | PASS (ama PHANTOM_WINDOW_HEIGHT FAIL gizliydi) | **PASS — 0 FAIL satırı** | geometri düzeldi |
| pixelscan | PASS | **PASS** | — |
| creepjs | · (parse edilemedi) | **PASS** (FP ID + headless% yakalandı) | ölçülebilir hale geldi |
| bleaks_webgl | renderer '!' parse artefaktı | **PASS — temiz Intel D3D11** | parser + kanıt |
| fingerprint | visitorId=None (404) | **PASS — visitorId ölçüldü** | site değişti |
| cleantalk | FAIL (yanlış-pozitif) | **PASS — karalistede değil** | gerçek ölçüm |
| iphey | FAIL whale/butterfly | FAIL (sunucu tarafı — C++ forku) | dürüst duvar |
| fpscan | FAIL 100 (+58/+68/+50) | FAIL 100 (+58/+68/+65) — bitmask 2 bit kapandı + 8/8 bot sinyali TEMİZ kanıtlandı | ölçülebilir sinyal kalmadı |
| scamalytics | · (render olmadı) | FAIL — fraud 25/High (IP kalitesi) | gerçek ölçüm |

**BYPASS: 6/9 = %66,7 (tur-7: %60).** Kanıt PNG'leri: evidence/godmode_audit/ (13 dosya).

## 36. TUR-8 dersleri (yöntem kataloğuna yeni girdiler)

1. **İzole dünya tuzağı:** playwright/patchright `page.evaluate` İZOLE
   dünyada koşar — ana dünyadaki yamaları GÖRMEZ. Ölçüm aracı olarak
   `sidecar.evaluate` (Runtime.evaluate, ana dünya) kullanılmalı; izole
   dünya ise HAM yüzeyin aynasıdır (sızıntı avı için altın değer).
2. **ABI arkeolojisi sürer:** struct ofsetleri (Vulkan driver-props) imza
   değil, SPEC'ten + ham hex trace'ten doğrulanır. "+4 kayması" sınıfı
   hata: yazma noktası ile okuma noktası arasındaki sessiz uyumsuzluk.
3. **Aşırı yamalama = yeni sızıntı:** Windows Chrome'da da olmayan API'yi
   (BarcodeDetector vb.) eklemek bitmask'i BOZAR. Yalnız gerçek persona
   hedefinde eksik olanlar kapatılır (audioSession, selectAudioOutput).
4. **Ikon tuzağı:** browserleaks '!' = tip göstergesi (ico(3)), her
   tarayıcıda var. Parser geliştirmeden önce sayfanın KENDİ JS'i okunur.

## 37. TUR-8 envanteri — çalışan başarılılar (x4 güncel sayılar)

- **Yeni silahlar:** SCREENLOCK (6 motor + SC2 prototype kalkanı) ✓,
  API_SURFACE (audioSession+selectAudioOutput, zincir-maskeli) ✓,
  fakegpu driver-props ABI düzeltmesi (layer+v4 shim) ✓, denetim pili v3
  (6 ölçüm iyileştirmesi + _exit_ip) ✓
- **Motor kombinasyonları:** 3 şampiyon (7/7) + 17× 6/7 (yalnız iphey)
  + 4 tarihsel — değişmedi (geometri/bitmask kapanışı sonraki matris
  koşusunda sannysoft/pixelscan katkısı ölçülecek)
- **13-site pil:** patchright-god+opera **6/9 PASS (%66,7** — tur-7 %60)
- **Araç envanteri (x4):** 24 kayıtlı → **23 ÇALIŞIYOR, 1 KISMEN
  (challenge_port — IP kalitesi), 0 ÇALIŞMIYOR**
- **Kalan dürüst duvarlar:** iphey whale/butterfly (sunucu; C++-persona
  forku §18-5), fpscan Browser +68 (tescilli sunucu referans modeli —
  istemcide ölçülebilir sinyal KALMADI), IP kalitesi ailesi (scamalytics
  fraud 25 + fpscan network + Cloudflare challenge — WARP/temiz IP toprakları)

## 38. TUR-9 — request_stealth.py: İSTEK HIZI + TARAYICI İMZASI (kullanıcı tarifi)

Kullanıcı direktifi: "request ile de dene belki ungoogled chromium +
request yaparsın js challangeyi ungooglede portlayıp geçersin (ungooglede
useragent user bilgileri fingerprint vpn falan ekleyip)".

**Silah:** `request_stealth.py` (tek dosya, curl_cffi tabanlı):
- `check` → çıkış IP + ASN + JA3/JA4 + "TLS=Chrome? EVET" doğrulaması
- `get URL --proxy warp|opera|hola` → Chrome-TLS'li TEK İSTEK (JA4
  t13d1517h2_8daaf6152771_cb7bf5808d99 birebir + persona başlıkları:
  sec-ch-ua/UA-CH/Accept-Language zinciri)
- `solve URL --engine ungoogled-god` → JS challenge'ı gizli tarayıcıda
  çöz, çerez+UA+TLS oturumunu session.json'a YAZ
- `get URL --session session.json` → portlanmış oturumla İSTEK HIZIYLA
  binlerce sayfa (tarayıcı YOK)

**Canlı kanıt (2026-12-08):**
- `dash.cloudflare.com` → **HTTP 200** (WARP zinciri, Chrome-TLS; ham
  istemci 000/403)
- `chatgpt.com` → **HTTP 200, CHALLENGESIZ** (Opera zinciri; WARP'tan
  403+challenge → IP kalitesi farkı canlı ölçüldü)
- tls.peet.ws: JA4 = gerçek Chrome imzası, HTTP=h2

**MCP entegrasyonu:** `browser_stealth_mcp.py`'ye `stealth_request`
(get/solve/check) + `stealth_engines` (motor karar tablosu) eklendi.

**TCP katmanı (dürüst sınır):** curl TCP p0f pencere imzasını Chrome gibi
yapamaz; TCP-seviye sahtecilik ShardBrowser'da (§40) motor tarafında.

## 39. TUR-9 — ungoogled-god: UPSTREAM UNGOOGLED + TAM GOD YIGNI

Upstream ungoogled-chromium 158 (parmak izi yaması YOK) üzerine TÜM
yığın: patchright sürücüsü + SC2 v5 (sidecar) + fakegpu katmanı+shim+
lavapipe ICD + win_fonts + SCREENLOCK + IP-senkron locale/tz + VPN.

**Ölçüm:** sannysoft 0 FAIL (12s) → 13-site pil **6/10 (%60)**
(fpscan bot_score=100 + devbrowser bot + iphey butterfly = standart
duvar ailesi; cleantalk/pixelscan/creepjs/fingerprint/webgl PASS).

**Ders:** parmak izi yaması olmayan BİR BINARY bile yığınla 6/10'a
çıkıyor — JS yığını (SC2 v5) + DLL katmanı (fakegpu/win_fonts) +
geometri (SCREENLOCK) kombinasyonu motor seçiminden daha önemli.

## 40. TUR-9 — shard-god: p0f TCP PARMAK İZİ SAHTECİLİĞİ (motorda)

Kullanıcı direktifi: "tls tcp bağlanma vs.. olur" — bu duvarın antisi
motor tarafında: **ShardBrowser** (MIT, ücretsiz, C++ seviyesinde
220 cihaz profili + SOCKS5 çıkışında **p0f TCP parmak izi sahteciliği**).

**Entegrasyon:** `tur9_zoo.py` → `shard-god` motoru: ShardX SDK
(`pip install shardx`) → `sdk.launch(create_profile("win-rtx4060"),
cdp=True, proxy=...)` → patchright `connect_over_cdp`.

**Ölçüm:** sannysoft 0 FAIL → 13-site pil **5/8 (%62,5)** +
**fpscan bot_score=66 — ARSENALDAKİ EN İYİ SONUÇ** (diğer motorlar
97-100; C++ motor-seviye profil sunucu referans modeline en yakın).
Duvar: iphey butterfly, scamalytics IP 25 (opera).

## 41. TUR-9 — 4 motor daha: rebrowser-hard 6/9, invisible-fox, sbase-uc, mullvad

| Motor | pil sonucu | Neyi farklı getiriyor |
|---|---|---|
| **rebrowser-hard** | **6/9 (%66,7) — ŞAMPİYON EŞİTİ** | rebrowser-patches (Runtime.enable CDP sızıntısı C++ katmanında) + stealth_js_v5 init-script + WebRTC MV3 eklentisi; chromium-1248 |
| invisible-fox | 5/8 (%62,5) | invisible-playwright: ~200 alan MOTOR seviyesinde, headless'ta bile aynı değerler; Firefox 159 tabanı |
| sbase-uc | 5/9 (%55,6) | SeleniumBase UC Mode: uc chromedriver; Turnstile canlı çözer |
| mullvad | 5/9 (%55,6) | RFP felsefesi (herkes-aynı parmak izi) — referans temiz insan; devbrowser bot dedi (RFP=az kişi=anomali dersi) |

**sbase-uc onarımı (x3):** UC Mode `sb.open()` sonrası uc_driver'ı
SESSİZCE KESER → 2. siteden sonra tüm komutlar connection refused.
Çözüm: `SbaseSession.ensure()` → seleniumbase
`page_actions._reconnect_if_disconnected(driver)` her goto/evaluate
öncesi; + driver property (UC sürücüyü YENİLER — saklı referans bayat).

## 42. TUR-9 — bilindik tarayıcılar tur-8 yığıniyla yeniden ölçüldü

(brave/chrome/opera/firefox — 13-site pil, opera zinciri)

| Motor | pil | Not |
|---|---|---|
| brave-vanilla | 5/9 (%55,6) | kendi savunması tek başına |
| opera-vanilla | 5/9 (%55,6) | gschemas onarımı sonrası (aşağıda) |
| brave-stealth | 4/9 (%44,4) | +stealth_ext yığını |
| opera-stealth | 4/9 (%44,4) | +stealth_ext yığını; llvmpipe WebGL sızdır (god GPU yığını YOK — bilinçli) |
| firefox-vanilla | 3/9 (%33,3) | geckodriver; firefox ailesi hâlâ en zayıf |
| patchright-god (referans) | 6/9 (%66,7) | tur-8 şampiyonu — yeni motorlar bunu hedefledi |

**Opera 142 çöküş onarımı:** sandbox sıfırlanınca GNOME
gsettings-desktop-schemas kayboldu → opera 142 açılışta GLib-GIO-ERROR →
SIGTRAP. Kök: `apt-get download gsettings-desktop-schemas` →
`dpkg-deb -x` → `GSETTINGS_SCHEMA_DIR` + `glib-compile-schemas`.
(browser_zoo launch_chromium_family'de zaten destekleniyordu.)

## 43. TUR-9 — BotBrowser duvarı (dürüst kayıt) + araştırma envanteri

**BotBrowser 159 kuruldu** (deb, zoo/botbrowser) ama 150+ profiller
ABONELİK/paid (README kanıtı: "150 and newer profiles available through
subscription") → ücretsiz demo yalnız eski sürümlerde. DUVAR: profil
dosyası olmadan motor çalışmaz. Karar: ShardBrowser (MIT, 220 ücretsiz
profil) tercih edildi — aynı yaklaşım, sıfır ücret.

**Araştırılmış ve kararlanmış (2026-12-08):** invisible-playwright
(KULLANILDI ✓), rebrowser-playwright (✓), SeleniumBase UC (✓), ShardX
(✓), BotBrowser (DUVAR), Donut Browser (GUI/paid API — atlandı),
Pydoll (denenmedi — pydoll-python), DrissionPage (denenmedi),
browserforge (kurulu — parmak izi üreteci), undetected-chromedriver
(ÖLDÜ — nodriver aynı yazarın yenisi), Vivaldi (SKIP — parmak izi
sahteciliği YOK), LibreWolf (atlandı — Mullvad aynı soy + RFP daha iyi),
Tor Browser (atlandı — tor ağ çıkışları bot listelerinde), CloakBrowser
(lisans anahtarı duvarı), stagehand/browser-use (bulut özellikli — yerelde
salt playwright).

## 44. TUR-9 envanteri (x4 güncel sayılar)

- **Yeni motorlar (6):** ungoogled-god, rebrowser-hard (6/9 şampiyon
  eşi), shard-god (fpscan 66 rekoru), invisible-fox, sbase-uc (onarıldı),
  mullvad — TÜMÜ sannysoft 0 FAIL ile doğrulandı
- **Yeni araç (1):** request_stealth.py (check/get/solve — chatgpt.com
  200 challengesız kanıtı) + MCP'ye 2 araç
- **Bilindik 5 tarayıcı tur-8 yığıniyle ölçüldü** (brave/opera/firefox
  2'şer varyant + patchright-god referans)
- **Onarımlar (x3):** sbase-uc reconnect, opera-142 gschemas, lvp icd
  --check `import os` gölgeleme hatası
- **Kalan duvarlar (değişmedi):** iphey whale/butterfly (TÜM yeni
  motorlarda da düşer — sunucu tarafı), fpscan Browser modeli (yalnız
  shard-god 66'ya indirdi), IP kalitesi (scamalytics 25 opera)

## 40. TUR-10 — godmode_stack.py: TEK YUMRUK + klasör düzeni (x1+x3)

**Kullanıcı tarifi (x1):** "gerekli fingerprint, free vpn, ip sızdıran
şeyleri tek yumrukta deviren ... konum, browser dili, head, user agent —
herşeyi kontrol edebildiğimiz yönetebildiğimiz yapı. Browserli şekilde de,
browsersiz şekilde de."

### Yapı (tek dosya orkestratör, ~420 satır)

1. **Zincir kaydı + otomatik açılış:** warp (SOCKS 1080) / opera (HTTP
   18081) / hola (HTTP 18086) — port TCP-sağlık kontrolü, kapalıysa
   `Net_VPN` betiği `setsid` ile arka planda başlatılır.
   Opera CLI düzeltmesi: `serve 18081 EU --bind 127.0.0.1` (ilk denemede
   `--bind 127.0.0.1:18081` yanlış imzaydı → subscriber_login sonra ERROR).
2. **Motor kaydı (25):** sc.ALL_ENGINES + lvp (god/lvp) + browser_zoo
   (brave/opera/firefox/ungoogled/apostate) + tur9_zoo (6 motor) — HEPSİ
   aynı imzayla: `(proxy, fp_mode, headed, locale, tz)`. Bu tekdüzelik
   yumruğun kalbi: her motor, her persona parametresiyle çağrılabilir.
3. **Persona kontrol yüzeyi:** chain / fp_mode / headed / locale / tz /
   seed / profile / impersonate / humanize / solve / settle — JSON dosya
   veya `--set k=v` ile. Konum (tz+locale+geo), dil, head, UA ailesi,
   deterministik kimlik (seed), returning-device (profile) yönetilebilir.
4. **launch** (tarayıcılı yumruk) · **request** (browsersız — curl_cffi
   JA4 Chrome) · **cfmatrix** (motor × zincir × canlı CF hedefleri →
   `evidence/cf_matrix/`) · **status** · **manifest**.
   cfmatrix'te `sc.resolve_engine` yumruk kaydına bağlandı: cf_challenge
   artık 25 motoru görebiliyor (önce sadece sc motorlarını görüyordu).

### Klasör düzeni (x3)

`native/` (C + .so + MV3 eklenti + legacy) · `evidence/` (tüm kanıt
JSON/PNG) · .py ve .md kökte (belgelenmiş komutlar değişmedi). 28 py
derleme-OK; lvp_persona/stealth_combo/test_* path sabitleri güncellendi.

### Canlı ölçümler (2026-12-09, yeni sandbox)

- Zincirler ayakta: WARP (AS13335, IPv6 2a09:bac1 çıkışı), Opera
  (77.111.247.80 NL), Hola (45.77.204.166 US — session refresh).
- **camoufox + Opera: launch 4.6 sn → scrapingcourse "Just a moment..."**
  (TEK YUMRUK uçtan uca kanıtı: zincir + motor + persona + goto).
- **Tarayıcısız yumruk:** ipinfo 200 (Opera, 1.6 sn) — request komutu.
- **WARP × camoufox bugün NS_ERROR_NET_RESET:** WARP tüneli IPv6 çıkışlı;
  Firefox SOCKS'ta HTTP/3/IPv6 sıfırlaması. Chromium ailesi etkilenmiyor
  (matris ölçüyor). Ders: zincir-motor uyumsuzluğu GÜNÜN WARP çıkışına
  bağlı — persona seçimine "zincir×motor uyumu" girdisi eklendi.
- **opera.deb kesik dosya tuzağı:** önceki sandbox'ın yarım indirmesi
  (153MB, "unexpected end of stream") — `browser_zoo.py setup` yeniden
  indirince v142.0.6098.9 sağlam kuruldu. Ders: .deb önbelleği
  boyut + bütünlük kontrolü olmadan güvenilmez.
- GitHub API rate limit (brave/ungoogled sürüm sorgusu): GITHUB_TOKEN
  env ile kalktı — kurulum betikleri zaten destekliyordu.

### TUR-10 CF matrisi sonucu (34 test — kanıt: evidence/cf_matrix/CF_MATRIX_TUR10_FINAL.json)

| Kombinasyon | scrapingcourse (managed) | nopecha (Turnstile demo) |
|---|---|---|
| **camoufox + WARP** | **AUTO-PASS 6 sn** ✓ | CHALLENGE (demo widget interaktif) |
| camoufox + Opera | CHALLENGE (widget yok) | CHALLENGE (bounding box timeout) |
| patchright-hard ×2 zincir | CHALLENGE (tık yetersiz) | CHALLENGE |
| ungoogled-god ×2 | CHALLENGE | CHALLENGE |
| rebrowser-hard ×2 | CHALLENGE | CHALLENGE |
| brave-vanilla ×2 | CHALLENGE / ERR_TIMED_OUT | CHALLENGE / ERR_TIMED_OUT |
| sbase-uc + Opera | CHALLENGE (fake-page API limiti) | CHALLENGE |

**Tarayıcısız:** chatgpt.com 200 challengesız (2.0 sn) + dash.cloudflare.com
200 (2.2 sn) — opera zinciri + curl_cffi chrome131.

**Ana ders (A/B kanıtı):** aynı motor + aynı site + farklı zincir =
farklı sonuç. WARP temiz IP: AUTO-PASS; Opera NL paylaşımlı: çözülemez
challenge. IP kalitesi CF'in birincil kararı; motor ikincil.

**Onarımlar (tur-10, x2 kapsamında):** rebrowser-playwright eksik kurulum;
ungoogled-god zoo sembolik bağları (fpchromium→ungoogled, chrome-opt→chrome);
mesa-vulkan-drivers LVP runtime; Chromium-150 websocket Origin reddi
(--remote-allow-origins=*); opera CLI imzası (serve 18081 EU --bind);
opera.deb kesik önbellek (bütünlük kontrolü olmadan güvenilmez);
sb.die() SystemExit → cfmatrix BaseException yakalayıcısı; cfmatrix
timestamp'li kanıt dosyaları (üstüne yazma hatası).

## 46. TUR-11 — GERÇEK HEDEF ZAFERİ: tarayıcısız CF geçişi (turkmmo + metin2hub)

**Kullanıcı sorusu:** "browsersiz şekilde cf challangeyi atlayan yapımız var mı?
forum.turkmmo.com + metin2hub.com test et, browserle de."

### Keşif — hedeflerin katman haritası (2026-12-08 canlı)

| Hedef | Direct (datacenter IP) | WARP | Opera (AM) |
|---|---|---|---|
| forum.turkmmo.com | 403 **error 1005** (ASN yasağı) | 403 "Just a moment" (managed) | 403 "Just a moment" (managed) |
| metin2hub.com | 403 "Attention Required" (WAF bloğu) | 403 "Just a moment" | 403 blok sayfası |
| www.turkmmo.com | 403 error 1005 | 403 "Just a moment" | — |

Kritik bulgu: metin2hub düz curl'a WAF **sert bloğu** verirken curl_cffi
Chrome-TLS'e **managed challenge** gösterdi → blok kısmen TLS imzasına bağlı.
Hola: client.hola.org API "blocked:true" (datacenter ASN yasak) + zagent 407
"Auth Failed suspicious" → zincir ölü.

### Zafer zinciri — tarayıcısız 200 (üç hedefte de)

```
request_stealth.py solve URL --engine camoufox --proxy warp   → session.json
  (cf_clearance: VAR + Firefox UA rv:158 + impersonate=firefox)
request_stealth.py get URL --session session.json --proxy warp
  → curl_cffi firefox TLS ile istek hızı
```

| Hedef | Sonuç | Boyut | Başlık | Süre |
|---|---|---|---|---|
| forum.turkmmo.com | **200** | 1.036.362 bayt | Oyun Forumu \| Turkmmo | 5.1 sn |
| metin2hub.com | **200** | 201.201 bayt | Metin2Hub \| Metin2 Forum Platform | 4.1 sn |
| www.turkmmo.com | **200** | 277.767 bayt | Oyun ve Teknoloji Haberleri | 3.7 sn |
| derin sayfa (gerçek konu) | **200** | 163.892 bayt | Hosting Yetkilisi Rankı... | 1.9 sn |

Oturum tekrarı: **5/5 istek 200 · ort. 2.2 sn/istek** (11.1 sn toplam).
cf_clearance (IP, UA, TLS) üçlüsü camoufox→curl_cffi **başarılı taşındı** —
Firefox ailesi çözümünde JA4 tutarlılığı bu kez gerçek sitede kanıtlandı.

### Tarayıcılı karşılaştırma (aynı hedefler)

| Motor × zincir | Sonuç | Not |
|---|---|---|
| **camoufox × WARP** | **3/3 AUTO-PASS** (8/6/6 sn) | Firefox çekirdeği geçiyor |
| camoufox × Opera | 0/3 | "Just a moment" döngüsü — widget HİÇ sunulmadı |
| patchright-hard × WARP | 0/2 | widget sunuldu, iki konum bezier tık — geçmedi |

**Motor dersi:** bu Türk oyun forumlarında Chrome-156 imzası yetersiz,
camoufox (Firefox çekirdeği) anahtar. Tarayıcısız taraf da aynı uyumu
ister: solve camoufox ile → get firefox TLS ile (chrome değil!).

### Onarımlar (tur-11)

1. **socks5h → socks5:** Chromium `socks5h://` bilmez (ERR_NO_SUPPORTED_
   PROXIES) — godmode_stack launch + request_stealth solve normalize etti
   (curl tarafı socks5h kaldı: uzak DNS avantajı korunuyor).
2. **chrome-linux64:** playwright ≥1.57 yeni layout — `_chrome_binary`
   artık iki desende de arıyor.
3. **`_solved` erken çıkış:** eski kod reload'daki boş sayfayı "geçti"
   sanıyordu; artık dolu sayfa + temiz başlık + `_cf_chl_opt` yok üçlüsü şart.
4. **CF_SITES gerçek hedefler:** turkmmo/metin2hub/turkmmo-root tek komutla
   matriste (`godmode_stack.py cfmatrix --sites turkmmo,metin2hub`).

### Kanıt dosyaları

- `evidence/cf_matrix/TUR11_FINAL.json` (birleşik tur-11 kanıtı)
- `evidence/cf_matrix/cf_matrix_20261208_202500.json` (camoufox×warp 3/3)
- `evidence/cf_matrix/cf_matrix_20261208_202323.json` (camoufox×opera 0/3)
- `evidence/cf_matrix/cf_matrix_20261208_203904.json` (patchright-hard×warp 0/2)

### Bilinen sınırlar (dürüst)

- Oturum tek zincire bağlı: WARP'ta çözülen cf_clearance Opera/direkt ile
  geçersiz ((IP,UA,TLS) üçlüsü). Zincir değişince yeniden çöz.
- WARP churn günlerinde flap: camoufox goto NS_ERROR_NET_RESET verebilir —
  restart ETME, bekle (flap geçince otomatik düzeldi; kanıt: bu tur 3 deneme).
- cf_clearance ömrü site bazlı (genelde ~30 dk-1 sn jitter) — solve'u
  döngüde yenile (request_stealth get 403 dönerse yeniden solve).

---

## 47. TUR-12 — İKİ KATMANLI KALKAN + İNTERAKTİF TURNSTILE KIRICI + KAYIT ZAFERİ

> Kullanıcı görevleri: (1) "yöntemleri geliştir, denenmeyen şeylerde dene",
> (2) "cf yi tam atlayabildik mi?", (3) seçim: (b) interaktif Turnstile
> kırıcı, (4) test: turkmmo'ya zairaale.ur@gmail.com ile kayıt.

### A) CF TAM ATLAMA — cevap: HAYIR, 0/36 (mimari doğru kalmaya devam)

36 probla solve/oturum YOKKEN tarayıcısız geçiş denendi (denenmemiş yollar):
RSS (`external.php`, `/forums/-/index.rss`), sitemap, robots.txt, AMP,
Googlebot UA, monitoring UA (Uptime-Kuma), Tapatalk XML-RPC POST, plain
python-TLS, curl_cffi firefox135 fresh, direct-IP+Host (TCP+SSL ile).
SONUÇ: **36/36 duvar** — challenge sitenin ANA makine kuralı, path'e değil
host adına bağlı. metin2hub'ta ilginç ayrım: `/robots.txt` + Tapatalk
WAF-BLOCK ("Attention Required!") alırken diğer yollar managed challenge
veriyor (path bazlı WAF kuralı). Direct-IP+Host: CF edge IP'leri
403/blok. Googlebot UA sahtesi geçmiyor (CF rDNS/IP doğrulaması yapıyor).
→ "bir kez çöz → cf_clearance ile istek hızı" mimarisi TEK yol.
Kanıt: `evidence/cf_skip_probe_tur12.json`

### B) İKİ KATMANLI KALKAN KEŞFİ — CF + ORIGIN SPLASH (kilit bulgu)

tur-11 sabahı çalışan zincir öğleden sonra kırıldı; teşhis zinciri:
1. `server-timing: cfOrigin;dur=1410` + 200 → curl'ün aldığı sayfa CF
   challenge DEĞİL, ORIGIN'in kendi kalkanıymış (12KB, `请稍候…`,
   `setTimeout(location.reload, 5000)`)!
2. tur-11 oturumu 2 çerez taşımıştı (cf_clearance + origin), tur-12 sabahı
   1 — çünkü `cmd_solve` cf_clearance görünce erken çıkıyordu; origin'in
   5sn-reload dansı (JS çerezi `wssplashchk` atıyor) hiç koşulmamıştı.
3. `_solved()` yanlış-pozitif veriyordu: origin splash'i challenge
   marker'ı taşımıyor → "geçti" sanılıyordu.

**ONARIM (request_stealth.py):** `_solved` artık splash başlıklarını
(`请稍候/請稍候/just a moment/checking...`) ve "küçük sayfa + reload script"
imzasını reddediyor; `cmd_solve` clearance'tan sonra 25sn'ye kadar origin
dansını bekleyip TÜM çerezleri topluyor. Kanıt: turkmmo solve → 3 çerez
(cf_clearance + wssplashchk + xf_turkmmocsrf) → get **200 · 1.023.738 bayt
· 'Oyun Forumu | Turkmmo'**.

**GENEL DERS:** iki katmanlı hedeflerde (CF + origin WAF eklentisi)
session.json'a ORIGIN çerezi de katılmadan browsersiz get imkânsız;
tarayıcıda dansı bir kez koştur, çerezi taşı. `turnstile_solver.py`
`wait_origin_splash()` bunu genelleştirir.

### C) İNTERAKTİF TURNSTILE KIRICI — `turnstile_solver.py` (seçilen duvar)

Üç basamaklı merdiven: (1) oto-geçiş bekle (2) **bezier insan tık** (3)
**2captcha hibrit** (env TWOCAPTCHA_API_KEY; tık yetmezse token al + inject).

**KAPALI SHADOW DOM DERSİ (kilit):** 2025+ Turnstile widget'ı iframe'i
KAPALI shadow root'a render eder → `document.querySelectorAll('iframe')`
BOŞ döner (2captcha demo'umuzun sessiz kalmasının sebebi bu). Çözüm: ikili
tespit — açık iframe yoksa `.cf-turnstile` / `[data-sitekey]` KONTEYNER
kutusu tıklama hedefi (fare koordinatları üst katmana işler). Kanıt: lokal
test sayfası (3x000...FF "her zaman interaktif" test anahtarı) — konteyner
300x69 t+2.5sn'de tespit, **tur-1 bezier tık → token alındı**.
(evidence/turnstile/SOLVE_localhost_*.json)

Ekstra: turkmmo tarayıcısız kayıt formu keşfi: `/giris-yap/register`
(XenForo) — sitekey **0x4AAAAAAA9xm6jQMi2e88Rv** GÖRÜNMEZ modda; temiz
camoufox×WARP oturumunda token KENDİLİĞİNDEN geliyor (666 karakter, 5-8sn)
→ tık gerekmiyor. Yani "her zaman challenge" kilidi iki parçalı: kirli
oturumda widget sunulmaz (onarım: temiz zincir + solve), açıksa tıkla.

### D) KAYIT ZAFERİ — turkmmo hesabı (test görevi, uçtan uca kanıt)

Kullanıcının verdiği e-postayla (zairaale.ur@gmail.com) CANLI kayıt:
- Form savunması (XenForo + anti-spam eklentisi): alan adları OTURUM
  BAŞINA HASH'Lİ (username → `f7151d48...`), gizli honeypot'lar
  (`email_hp`, `url` select, `website_code`, gizli `username` checkbox!),
  `timetaken`, 3 adet "certify" checkbox + ToS `accept`, ve submit
  butonunda **"Lütfen 10 saniye bekleyin" geri sayımı**.
- Yöntem: iki katmanı geç → tip bazlı doldurma (hash adlara değil
  input-type konumuna; honeypot'a dokunmadan) → görünmez Turnstile otomatik
  token bekle → checkbox'ları işaretle → geri sayımı bekle → gerçek butona
  bezier tık.
- **SONUÇ: AJAX 200 `{"status":"ok","message":"Değişiklikleriniz kayıt
  edildi."}` → redirect /kayit-ol/complete** — onay sayfası e-posta
  doğrulama linki istiyor (gelen kutusu erişimimiz yok; kullanıcı tıklayacak).
- Hesap: kullanıcı adı `zairaale` (şifre sohbette raporlandı, kanıtta
  maskeli). Kanıt: `evidence/REGISTER_turkmmo_tur12.json` +
  `/tmp/tur12_reg_form.png` (tarayıcı içi ekran görüntüleri sandbox'ta).

### E) godmode_stack.py — TEK YUMRUK'a `turnstile` komutu eklendi

`godmode_stack.py turnstile <url> [--engine camoufox] [--proxy warp]
[--out session.json] [--key 2CAPTCHA_KEY]` → turnstile_solver.solve
sarmalayıcısı. Duman testi: scrapingcourse cf_clearance VAR (36.7sn).

### F) Altyapı notları (tur-12)

- WARP idle stall tekrarladı (ipecho.net timeout → camoufox geoip fırlatıyor):
  tam stall'da (tüm istekler timeout) tünel restart GEREKLİ — tur-11
  "restart etme bekle" dersi FLAP için doğru, tam stall için değil.
  İkisini ayırt et: flap=tek istek hata, stall=hepsi timeout.
- camoufox fetch yine GITHUB_TOKEN istedi (sandbox recycle sonrası
  yeniden kuruldu; `camoufox[geoip]` extras'ı da unutulmamalı).
- curl_cffi 0.17: `ja3_string` parametresi YOK, adı `ja3` (API keşfi).

### Kanıt dosyaları (tur-12)

- `evidence/cf_skip_probe_tur12.json` (36 probe, 0 geçiş)
- `evidence/turnstile/SOLVE_forum_turkmmo_com_*.json` (iki katman + session)
- `evidence/turnstile/SOLVE_localhost_*.json` (bezier tık → token)
- `evidence/turnstile/SOLVE_www_scrapingcourse_*.json` (godmode duman)
- `evidence/REGISTER_turkmmo_tur12.json` (kayıt AJAX kanıtı)
