# AI_TOOLS — Canlı Test Raporu

**Tarih:** 2026-12-01
**Ortam:** chat.z.ai Linux sandbox (Python 3.12, root YOK, `/dev/net/tun` YOK,
openvpn BINARY YOK — gerçek VPN bağlantısı bu ortamda FİZİKEN kurulamaz)
**Test IP'si:** Alibaba HK datacenter — `AS45102`, ip-api işaretleri:
`proxy=true, hosting=true` → YouTube/Google gözünde "bulut bot" kategorisi.
**Kazanan proxy:** `144.56.22.78:42000` (Fransa/Paris, AS5065 Bunny
Communications, ip-api: **Datacenter=YOK**) — bedava proxy listelerinden.

---

## ÖZET TABLO — hangisi çalışıyor, hangisi çalışmıyor?

| # | Araç / Yöntem | Proxy'siz | Proxy'li | Durum |
|---|---|---|---|---|
| 1 | `youtube_transcript.py` v1.0.0 (eski innertube clientlar) | 429 + LOGIN_REQUIRED + ANDROID/IOS HTTP 400 | — | ÇALIŞMIYORDU (6 bug bulundu, düzeltildi) |
| 2 | `youtube_transcript.py` **v1.1.0** | exit 6 (temiz teşhis: tüm backendler denendi) | **BAŞARILI** — 65 dil, EN/TR çıktılar | **ÇALIŞIYOR** |
| 3 | yt-dlp 2026.11.23 | "Sign in to confirm you're not a bot" | **YİNE bot engelli** (visionos/TV clientları PoToken+JS runtime istiyor) | ÇALIŞMIYOR (bu senaryoda) |
| 4 | youtube-transcript-api 1.2.5 | `IpBlocked` ("IP belongs to a cloud provider") | `RequestBlocked` (proxy arkasında bile) | ÇALIŞMIYOR (bu senaryoda) |
| 5 | `identity.py` (fingerprint üretici) | — | — | **ÇALIŞIYOR** |
| 6 | `stealth_get.py --check` (öz-teşhis) | — | — | **ÇALIŞIYOR** |
| 7 | curl_cffi Chrome TLS taklidi (JA3/JA4) | — | — | **ÇALIŞIYOR** (objektif kanıt aşağıda) |
| 8 | Invidious/Piped public instance'lar | 403/5xx | invidious (nadeko) 1 kez 65 parça verdi; çoğu 403/500/502 | **ÖLÜYOR/YETERSİZ** (yedek aday olarak kalır) |
| 9 | Bedava proxy listeleri (1419 örneklem) | 360 ayakta, **1 tanesi YouTube'ü geçti** | — | KISMEN ÇALIŞIYOR (~%0.07 isabet) |
| 10 | `vpngate.py` (VPN Gate API) — direkt | 636 bayt HTML engel sayfası (datacenter IP'ye kapalı) | **--proxy bootstrap ile tam CSV: 91 sunucu** | **ÇALIŞIYOR** (proxy bootstrap ile) |
| 11 | VPN Gate / OpenVPN **bağlantısı** | sandbox'ta imkânsız (root yok, TUN yok, binary yok) — 3 nedenle net teşhis | — | ORTAM ENGELLİ (kendi makinende çalışır) |
| 12 | `ip_check.py` (+`--proxy`) | — | — | **ÇALIŞIYOR** |

---

## 1) YOUTUBE TRANSKRIPT — hata -> düzeltme -> başarı zinciri

Test videoları:
- `iG9CE55wbtY` — *"Do schools kill creativity? | Sir Ken Robinson | TED"* (65 dil altyazı)
- `jNQXAC9IVRw` — *"Me at the zoo"* (YouTube'un ilk videosu, otomatik altyazı)
- `dQw4w9WgXcQ` — Rick Astley, *"Never Gonna Give You Up"*

### Adım 1 — her şey reddedildi (datacenter IP)

| Deneme | Hata |
|---|---|
| watch sayfası (web backend) | `HTTP 429` |
| innertube ANDROID/IOS (v19.44) | `HTTP 400` — **BUG: eski clientVersion** |
| innertube ANDROID_VR/TVHTML5/WEB/MWEB | `LOGIN_REQUIRED` — "Sign in to confirm you're not a bot" |
| yt-dlp | 429 + aynı bot mesajı |
| youtube-transcript-api | `IpBlocked` — "IP belongs to a cloud provider" |
| Invidious (5 instance) | 403 / RemoteDisconnected / network unreachable |
| Piped (4 instance) | 403 / 500 / 502 |

### Adım 2 — bug'lar bulundu ve düzeltildi (v1.0.0 → v1.1.0)

1. **Crash: `RemoteDisconnected`** — urllib, `getresponse()` hatalarını
   `URLError`'a sarmıyor; ham exception zinciri öldürüyordu.
   → `http_fetch`'e ek katman: `http.client.HTTPException/OSError/TimeoutError`
   (+ `import http.client`).
2. **ANDROID/IOS `HTTP 400`** — clientVersion 19.44.x artık geçersiz.
   → yt-dlp 2026.11.23 ile birebir hizalandı: ANDROID `21.26.364`,
   IOS `21.26.4`, ANDROID_VR `1.65.10`, TVHTML5 `7.20260707.07.00`,
   WEB `2.20260708.00.00` + osName/osVersion alanları. PoToken istemeyenler
   (ANDROID_VR, TVHTML5) listenin başına alındı. Düzeltme sonrası ANDROID/IOS
   artık düzgün yanıt veriyor (bu IP'de LOGIN_REQUIRED ama doğru teşhisle).
3. **`timedtext` 200 + 30138 bayt ama parse edilemedi** — ANDROID_VR'in
   verdiği `<timedtext format="3">` (`<p t="27103" d="2575">` stili) eski
   XML parser'ın bilmediği formattı.
   → `parse_timedtext_xml`'e format=3 deseni eklendi.
4. **`timedtext` 200 + 0 bayt (watch sayfası URL'leri)** — watch sayfasının
   imzalı altyazı URL'leri kimliksiz isteklere PoToken istiyor, boş dönüyor.
   → Backend zinciri "aday toplama"ya çevrildi: parça listesi veren her
   backend ADAY oluyor; birinin içeriği boş gelirse zincirdeki SONRAKİ aday
   (ör. innertube:WEB) devraliyor.
5. **0 parça dönen backend zinciri koparıyordu** (exit 4'e düşüyordu) →
   yumuşak başarısızlık: zincir devam ediyor, yalnız TÜM adaylar boşsa exit 4.
6. **Invidious dil kodları boş geldi** (bazı instance'lar `?fields=` ile
   `languageCode`'u düşürüyor) → `languageCode`/`language_code`/URL'den
   çözümleme zinciri eklendi.

### Adım 3 — proxy avı (testin kendisi de düzeltildi!)

Geçen oturumun "300 bedava proxy'den 0'ı YouTube'ü geçti" bulgusu **hatalı
testten** kaynaklanıyordu: av, innertube ANDROID **19.44.38** ile denemişti —
bu clientVersion zaten proxy'siz de HTTP 400 veriyor (Adım 1'de kanıtlandı);
yani proxy'ler geçemedi değil, İSTEK bozuktu.

Yeni av (güncel istemcilerle, 2026-12-01):
- Kaynaklar: monosans http/socks5/socks4 + proxifly + TheSpeedX (1419 benzersiz)
- Aşama 1 — ayakta kalan: **360 / 1419** (~%25, ip-api üzerinden)
- Aşama 2 — YouTube innertube'ü geçen: **1 tanesi** — Fransa çıkışlı,
  `AS5065 Bunny Communications`, **Datacenter işareti YOK** (YouTube'un onu
  geçirmesinin sebebi bu; yine de ip-api `proxy=true` diyor → bedava proxy
  işareti taşımıyor değil).

### Adım 4 — BAŞARI (birebir komutlar ve çıktılar)

```bash
P="http://...@144.56.22.78:42000"

python3 youtube_transcript.py iG9CE55wbtY --proxy "$P" --list
# => Video: Do schools kill creativity? | Sir Ken Robinson | TED
#    65 altyazı parçası (kaynak: innertube:WEB)

python3 youtube_transcript.py iG9CE55wbtY --proxy "$P" --lang en --out ken_robinson_ted_en.txt
# => 17.5 KB düz metin: "Good morning. How are you? (Audience) Good. ..."

python3 youtube_transcript.py iG9CE55wbtY --proxy "$P" --lang en --timestamps --out ..._zamanli.txt
# => "[00:00:27.103 Good morning. How are you?" — 23.5 KB

python3 youtube_transcript.py iG9CE55wbtY --proxy "$P" --lang tr --format srt --out ..._tr.srt
# => 34.3 KB Türkçe SRT (manuel altyazı: "Günaydın. Nasılsınız? Harika gidiyor, değil mi?")

python3 youtube_transcript.py jNQXAC9IVRw --proxy "$P"   # => "All right, so here we are, in front of the elephants..."
python3 youtube_transcript.py dQw4w9WgXcQ --proxy "$P"    # => "[♪♪♪] ♪ We're no strangers to love..."
```

Üretilen dosyalar (raporla birlikte teslim): `ken_robinson_ted_en.txt`,
`ken_robinson_ted_en_zamanli.txt`, `ken_robinson_ted_tr.srt`,
`me_at_the_zoo_en.txt`, `rick_astley_en.txt`.

Zincirin kendi hikâyesi (aynı gün içinde iki farklı desen görüldü):
- 1. istekte: web başarılı oldu (65 parça), içerik innertube:WEB'den geldi.
- Sonraki istekte: web LOGIN_REQUIRED düştü → innertube + invidious aday
  oldu → içerik yine innertube:WEB'den geldi. **Aday zinciri tam istendiği
  gibi çalıştı.**

### Dürüst bulgular (başarısız olanlar)

- **YouTube otomatik çevirisi (`--translate en->tr`)**: ilk denemelerde
  çalıştı mekanizma test edildi; ancak bedava proxy IP'si ağır kullanım
  sonrası `timedtext` uç noktasında **429 (rate limit)** yemeye başladı ve
  son denemelerde youtube-tipi adayların içeriği boş döndü. Sonuç: mekanizma
  sağlam, bedava proxy'nin **kotası** yetersiz — kalıcı kullanımda WARP veya
  residential proxy gerekir.
- **yt-dlp** aynı proxy arkasında bile engellendi: 2026.11'in varsayılan
  istemcileri (visionos/TV) PoToken/JS runtime (deno) istiyor. Bizim aracın
  kazandıran farkı: PoToken'sız istemciler + içerik seviyesinde aday düşürme.
- **youtube-transcript-api** proxy arkasında `RequestBlocked` — tek istemcili
  ve tek uç noktalı tasarımı bu senaryoda yetersiz.

---

## 2) FINGERPRINT (Net_Stealth) — objektif kanıtla ÇALIŞIYOR

`stealth_get.py --check` çıktısı (datacenter IP teşhisi + aktif katmanlar):

```
IP        : ... (Hong Kong)    ASN: AS45102 Alibaba — DATACENTER + PROXY işaretli
HTTP       : h2   JA4: t13d1517h2_8daaf6152771_cb7bf5808d99
Aktif backend: curl_cffi (Chrome TLS taklidi ✓)
```

İki bağımsız parmak izi servisiyle doğrulama (`tls.peet.ws/api/all`,
`tls.browserleaks.com/json`):

| Katman | JA3 | JA4 | Anlamı |
|---|---|---|---|
| urllib (ham Python) | `a1ebe7f9...` | `t13d1713h1_...` | TLS1.3 ama **HTTP/1.1** — anında "python" |
| curl_cffi `impersonate=chrome` | `f05035cc...` | `t13d1517h2_8daaf6152771_cb7bf5808d99` | **Gerçek Chrome masaüstü imzası** (iki servis tutarlı) |

`identity.py --browser chrome --os windows --locale tr-TR` → tutarlı kimlik
seti üretir: UA Chrome/159 + `sec-ch-ua` v159 + Windows platform hintleri +
tr-TR/Accept-Language + Europe/Istanbul + ekran/DPR/çekirdek değerleri —
hepsi birbirini tutar (çelişen kimlik = anında bot).

**Kritik ders:** TLS parmak izi mükemmel olsa bile YouTube **IP katmanında**
engelliyor — fingerprint GEREKLİ ama tek başına YETERLİ DEĞİL. Cloudflare
arkasındaki Invidious instance'larına da Chrome TLS ile açılamadı (403
sürdü; CF challenge JS çalıştırıyor). Yani: fingerprint + temiz IP birlikte
çalışır.

---

## 3) VPN / IP DEĞİŞTİRME — ne mümkün, ne değil

### Bu sandbox'ta imkânsız olan (dürüst rapor)

- root YOK + `/dev/net/tun` YOK + openvpn binary YOK → klasik VPN
  (OpenVPN/WireGuard/WARP) bağlantısı FİZİKEN kurulamaz. `vpngate.py connect`
  bunu 3 net gerekçeyle teşhis eder ve kullanıcıya doğru yolu gösterir.
- Cloudflare WARP/wgcf de aynı gerekçeyle bu ortamda test edilemedi
  (kendi makinende kurulum: `Net_VPN/VPN_GUIDE.md`).

### Çalışan yol 1 — bedava proxy (canlı doğrulandı)

- 1419 örneklemden 360 ayakta; **1 tanesi** YouTube innertube'ü geçti.
- `ip_check.py --proxy ...` → çıkış: Fransa/Paris, AS5065, Datacenter=YOK,
  Proxy işareti=EVET. Karar: "PROXY (risk: yüksek)". YouTube onu geçiriyor.
- Sınırlar: ~%0.07 isabet, hızlı çürüme, ağır kullanımda 429 kotası,
  herkese açık proxy işareti (bazı siteler yine reddeder).

### Çalışan yol 2 — VPN Gate (vpngate.py, YENİ araç, canlı doğrulandı)

- **Bulgu:** `www.vpngate.net/api/iphone/` datacenter IP'ye 636 baytlık
  HTML engel sayfası döndürüyor. **Çözüm (doğrulandı): isteği aynı FR proxy
  üzerinden at** → tam CSV geldi: **91 sunucu** (44 Japonya, 21 Kore,
  7 Rusya, ...; en hızlısı 1.2 Gbps). Bu "proxy bootstrap" deseni araca
  `--proxy` parametresi olarak gömüldü.
- `get-config` → 10 KB gerçek `.ovpn` üretti (`proto tcp`, `remote 219.100.37.1 443`,
  SoftEther oto-config) — teslim: `vpngate_japan.ovpn`.
- Sandbox'ta `connect` → 3 net engel teşhisi (root/TUN/binary).
  Kendi makinende/VM'inde: `sudo openvpn --config vpngate_japan.ovpn`.

---

## 4) GENEL DERSLER (ajan bunları ezberlesin)

1. **Datacenter IP = YouTube'ta kesin engel.** TLS, başlık, istemci ne
   düzeltilse de IP katmanı veto eder. Tek istisna: PoToken istemeyen
   innertube istemcileriyle DENEMEK bedava — hepsi LOGIN_REQUIRED dönerse
   exit 6 teşhisi kesindir.
2. **Test ederken araç parametrelerinin güncelliğini kanıtla.** Bu projede
   "0/300 proxy geçti" gibi YANLIŞ bir sonuç, eski innertube
   clientVersion'lı bozuk testten kalmıştı. Aynı test güncel istemcilerle
   1/1419 geçti → araç v1.1.0, proxy yolu canlı doğrulandı.
3. **Çok katmanlı düşürme kazandırır:** watch → innertube (PoToken'sız
   istemciler önce) → invidious → piped; parça listesi ≠ içerik, her aday
   içerik aşamasında yeniden denenmeli.
4. **Fingerprint iki bağımsız servislerle objektif doğrulanmalı** (JA4
   `t13d1517h2_...` = Chrome; `t13d1713h1_...` = Python ifşa).
5. **Bedava kaynak hiyerarşisi:** bedava proxy (isabet düşük, kota dar) <
   VPN Gate + proxy bootstrap (liste/config bedava, bağlantı kendi
   makineni ister) < WARP (kendi makinen) < residential proxy (kalıcı çözüm).
6. **Sandbox/konteyner sınırları dürüstçe raporlanmalı:** TUN/root yoksa
   "VPN bağlanamadı" demek yerine NEDENLERİ listele ve alternatifi ver.

## 5) Regresyon durumu

- `yt_mock_test.py`: **23/23 PASS** (v1.1.0 refaktöründen sonra).
- `python3 -m py_compile`: tüm araçlar temiz.
- Canlı doğrulanan CLI'lar: `youtube_transcript.py` (--list/--lang/--format
  srt/--timestamps/--translate/--out/--proxy/--verbose), `identity.py`,
  `stealth_get.py --check`, `ip_check.py` (+--proxy), `vpngate.py`
  (list/get-config/connect/--proxy/--json).

---

## 6) OPERA VPN (2026-12-01, ikinci tur) — bedava VPN sandmarkta BAĞLANDI

**Yeni araç: `Net_VPN/opera_vpn.py`** — Opera tarayıcısı KURMADAN Opera VPN'in
(SurfEasy) proxy ağına bağlanır. Önceki "Opera VPN betiklenemez" notu ÇÜRÜTÜLDÜ.

| Adım | Sonuç | Kanıt |
|---|---|---|
| register (anonim, üyeliksiz) | İLK DENEMEDE OK — API datacenter IP'yi engellemedi | device_id `se0316-...`, creds dosyaya yazıldı |
| geos | OK — 3 bölge: EU / AM / AS | `AM Americas, AS Asia, EU Europe` |
| discover | OK — her bölgede 4 sunucu (77.111.24x.x:443) | TLS sertifika `*.sec-tunnel.com` CA-valid |
| **VPN bağlantısı (HTTPS CONNECT tüneli)** | **OK — sandbox'ta, root/TUN olmadan!** | ipinfo: `77.111.247.29 Amsterdam NL` |
| check --all-regions | **TÜM BÖLGELERDE IP DEĞİŞTİ** | HK/Alibaba → EU=NL, AM=US, AS=SG (AS205016 HERN Labs AB) |
| serve (lokal proxy 18080) | OK — curl dahil her araç tünelden geçti | `curl -x http://127.0.0.1:18080 ipinfo.io` = Amsterdam |
| **YouTube transcript via Opera VPN** | **EU=BAŞARILI, AM=BAŞARILI, AS=başarısız** | TR çeviri 2636 kelime indi (EU ve AM) |

### YouTube karşılaştırması (video: iG9CE55wbtY — TED, Sir Ken Robinson)

| Bağlantı | Sonuç |
|---|---|
| VPNsiz (Alibaba HK DC) | LOGIN_REQUIRED — 6 innertube istemcisinin TÜMÜ bot bloğu (exit 6) |
| Opera EU (Amsterdam NL) | BAŞARILI — `--lang tr` 2636 kelimelik çeviri dosyayı yazdı |
| Opera AM (ABD) | BAŞARILI — aynı şekilde |
| Opera AS (Singapur SG) | BAŞARISIZ — YouTube bağlantı seviyesinde reset (HTTP 000, 0.25sn) |

Kanıt dosyaları: `download/youtube_transcript_OPERA_VPN_EU_TR.txt`,
`download/youtube_transcript_OPERA_VPN_AM_TR.txt`.

### Karşılaşılan hatalar + çözümleri (ajman eğitimi için)

1. `geo_list: HTTP 401` (boş gövde) → kayıt ile liste arasında **subscriber_login**
   eksikti; creds'e anonim e-posta+şifre kaydedilip süreç başında login eklendi.
2. `SSLError: certificate is not valid for '77.111.247.80'` → proxy sertifikası
   `*.sec-tunnel.com` adına; IP ile bağlanınca SNI/hostname uyuşmuyor. Çözüm:
   elle TLS bağlantısında `server_hostname="eu0.sec-tunnel.com"` gönder
   (DNS'te çözümlenmez, keşfedilen IP'ye bağlan ama SNI'yi elle ver).
3. `SSLError: UNEXPECTED_MESSAGE` (iç TLS el sıkışması) → Python'da
   SSLSocket'i SSLSocket'e sarmak güvenilmez. Çözüm: **MemoryBIO** ile elle
   sıkışma (`ssl.SSLContext.wrap_bio`) + ham tünelden `inb.write(chunk)`.
4. Süreç SIGKILL (exit 137) + "takılma" → aslında **meşgul döngüsü**: iç TLS'te
   `close_notify` gelince `obj.read()` sonsuza dek `b""` döndürüyor ve bellek
   `parts.append` ile şişiyordu. Çözüm: `if not data: break` (temiz kapanış).
5. reallyfreegeoip.org ve whatismyipaddress.com tünelden 403 (proxy bloklama) —
   bunlar "whatismyip" doğrulaması için KULLANILMAZ; ipinfo.io + ip-api.com +
   ipwho.is kullan.
6. ip-api.com Opera IP'lerinde de `proxy=true, hosting=true` bayrağı veriyor —
   ama YouTube innertube YİNE DE geçiyor: **bayrak ≠ otomatik engel**.

### Sonuç hiyerarşisi (bedava çözümler, sandbox'ta kanıtlanmış)

1. **Opera VPN (opera_vpn.py)** — anında, üyeliksiz, kurulusuz; YouTube dahil (EU/AM)
2. Bedava proxy listeleri — isabet ~1/1400, kota dar
3. VPN Gate — liste+config OK; bağlantı root/TUN ister (sandbox'ta imkânsız)

---

## 7) HOLA VPN (2026-12-01, üçüncü tur) — HOLA KURULMADAN, uç noktalarıyla BAĞLANDI

**Yeni araç: `Net_VPN/hola_vpn.py`** — Hola'nın istemcisi/extension'ı HİÇ
indirilmeden, tersine mühendislikle çözülmüş protokol uç noktaları kullanıldı
(kaynak: hola-proxy açık kaynak istemcisi + canlı deney; Chrome Web Store'dan
doğrulanan extension sürümü `1.263.77`).

### Protokol (canlı çözüldü + doğrulandı)

| Adım | Uç nokta | Sonuç |
|---|---|---|
| 1 | `POST client.hola.org/client_cgi/background_init?uuid=<32hex>` (body: `login=1&ver=1.263.77`) | `{key, country}` — session anahtarı |
| 2 | `POST client.hola.org/client_cgi/zgettunnels?country=us&...&session_key=...` (browser=chrome, product=cws, is_premium=0) | `agent_key` (şifre) + `ip_list` (zagent'lar) + port haritası |
| 3 | `CONNECT <zagent ip>:22225` (TLS, **SNI yok**, cert `*.hola.org`), `Proxy-Authorization: basic b64(user-uuid-<uuid>-is_prem-0 : agent_key)` | **HTTP 200 = tünel** |
| 4 | `vpn_countries.json` | **47 ülke** (ar, at, au, ... uk, us) |

Port haritası: direct=22222, peer=22223, hola=22224, **trial=22225**, trial_peer=22226.
**peer/trial_peer portları (P2P residential çıkış) ücretsiz oturumlara
`407 Auth Failed suspicious`** — yalnız trial/direct (datacenter zagent) çalışır.

### whatismyip doğrulaması (VPN'siz taban vs Hola tünelleri)

Taban (VPN'siz): **47.57.232.232 — Hong Kong, AS45102 Alibaba** (datacenter).

| İstenen ülke | zagent | Çıkış IP'si | Görülen ülke | Doğrulama |
|---|---|---|---|---|
| us | zagent2681 (Vultr) | 104.131.179.223 | US, Clifton | **MATCH** |
| nl | zagent2810 (DO) | 165.22.195.21 | NL, Amsterdam | **MATCH** |
| jp | zagent1001 (DO) | 139.180.192.151 | JP, Ebara | **MATCH** |
| gb | zagent2850 (DO) | 188.166.145.130 | GB, London | **MATCH** |
| fr | zagent512 (OVH) | 141.94.17.28 | FR, Gravelines | **MATCH** |
| ca | zagent2793 (DO) | 159.203.40.97 | CA, Toronto | **MATCH** |

**6/6 ülke doğrulandı** (ipinfo.io + ip-api.com + ipwho.is üçlüsüyle; istenen
ülke = çıkış ülkesi). `serve` lokal proxy'si (18086/18087) https + http
trafiğini taşıdı (curl testleri OK). Hız: ~376 KB/s (trial portu; geo-test için
yeterli, video için değil).

### Karşılaşılan engeller + çözümleri (ajan eğitimi)

1. **API datacenter ASN'lere ban**: `background_init` direkt istekte
   `{"blocked":true,"permanent":false}` (Alibaba HK + Vultr AS'leri;
   TLS parmak izi önemsiz — Chrome TLS ile de aynı cevap). **Geçici**: ~30-40
   dk'da kalkıyor. Kalıcı çözüm: `--bootstrap opera` (API çağrılarını
   opera_vpn.py tünellinden geçirme — aracın `-b auto` modu bunu kendiliğinden
   yapar; gb/fr/ca koşusunda canlı tetiklendi: "[bootstrap] escalated to
   opera"). Hola'nın resmî fallback'i (cloud_failover.conf → 49 zagent, port
   22224) ise datacenter kaynaklı olduğundan **bu banı aşamaz**.
2. **Kimlik itibarı kuralı**: oturumu KÖTÜ itibarlı bir IP'den (paylaşımlı
   bedava proxy) açıp zagent'a BAŞKA IP'den bağlanınca `407 Auth Failed
   suspicious`. Temiz IP ile açılan oturumla (Opera çıkışı veya direkt
   ev IP'si) zagent'a direkt bağlantı **kabul ediliyor**. Yani Hola "sahte
   IP" istemez — kimliği açan ile tünelenin bağlanan aynı/temiz olması yeter.
3. **zgettunnels rate-limit**: art arda ~3-4 çağrıdan sonra exit IP
   `blocked:true` yiyor. Araç oturumu `hola_session.json`'a önbellekler,
   `--pace 8` (sn) ile ülkeler arasında bekler, ban gelince transport yükseltir.
4. **YouTube Hola çıkışlarında reset**: US (Vultr) ve NL (DO) tünellerinde
   innertube istekleri bağlantı seviyesinde timeout/reset yiyor (Opera'nın AS
   bölgesindeki davranışla aynı). **YouTube işi için Opera EU/AM kalır**;
   Hola = geo/IP testi aracı (6/6 ülke), YouTube aracı değil.
5. **Python iç TLS çoklu sarması**: `SSLSocket` içinde `SSLSocket` sarmak
   `UNEXPECTED_MESSAGE` veriyor (bilinen Python sorunu, opera_vpn.py'de de
   yaşandı) → tüm iç TLS'ler `wrap_bio` (MemoryBIO) ile elle pompalanır.
6. **Sertifika SAN bug'ı**: `getpeercert()` SAN demetini `(tip, değer)`
   ikilileri olarak verir; "değer listesi" sanıp karakter karakter gezmek
   yanlış negatif üretti → doğrusu `for typ, v in san_listesi`.

### Güvenlik notu (aracın tasarım gerekçesi)

- Hola'nın Windows istemcisi **kurulmadı** — hem P2P satış modelinden
  (bedava kullanıcıların IP/bant genişliği başkalarına satılır) hem de
  Şubat-Mart 2026 olayından kaçınıldı: Hola'nın zagent + BunnyCDN update
  zinciri ele geçirildi ve kullanıcılara cryptominer dağıtıldı (resmî itiraf:
  hola.org blog, 2026-05-18). `hola_vpn.py` saf tüketici: P2P havuzuna IP
  vermez, Hola yazılımı çalıştırmaz.

---

## 8) CLOUDFLARE WARP (2026-12-01, dördüncü tur) — SINIRSIZ bedava VPN, saf Python + wireproxy; YouTube 4,5 SAAT kanıtlı

**Yeni araç: `Net_VPN/warp_vpn.py`** — Cloudflare WARP hesabı Android
1.1.1.1 uygulamasının kayıt API'siyle SAF PYTHON'da açılır (X25519 RFC 7748
Montgomery merdiveni araç içinde — `cryptography` bile gerekmez, RFC test
vektörleriyle öz-doğrulama); tünel userspace WireGuard (wireproxy, resmî
GitHub release'inden sha256 doğrulamasıyla otomatik iner) → lokal SOCKS5.
root yok, TUN yok, hesap yok, üyelik yok.

### Protokol (wgcf v2 açık kaynağından çözüldü + canlı doğrulandı)

| Adım | Uç nokta | Sonuç |
|---|---|---|
| 1 | `POST https://api.cloudflareclient.com/v0a5641/reg` — başlıklar: `User-Agent: 1.1.1.1/6.38.9-5641 (Android 16.0.0)`, `CF-Client-Version: a-6.38.9-5641`; gövde: X25519 pubkey + `tunnel_type=wireguard`, `key_type=curve25519` | HTTP 200 — `token`, `account.license`, `config.interface.addresses` (172.16.0.2 + IPv6), `config.peers[0].endpoint` (engage.cloudflareclient.com:2408) |
| 2 | wireproxy: `[Interface] Address/PrivateKey` + `[Peer] Endpoint=engage:2408` + `[Socks5]` | SOCKS5 açılır; WireGuard el sıkışması VERİ AKINCA başlar |
| 3 | Doğrulama: `ip-api.com` tünel çıkışından | `org=Cloudflare WARP, as=AS13335, hosting=FALSE` |

Not: wgcf v2, API'yi Android TLS parmak iziyle (uTLS/Conscrypt, TLS 1.2)
çağırıyor — AMA canlı testte **saf Python urllib bile HTTP 200 aldı**
(datacenter IP'den, ilk denemede; Hola'nın ASN banı gibi bir engel yok).

### Canlı sonuçlar (Alibaba HK datacenter IP'den)

| Test | Sonuç |
|---|---|
| Kayıt API'si | **OK ilk denemede** — ASN/TLS engeli yok (Hola'nın aksine bootstrap gereksiz) |
| wireproxy indirme (GitHub release) | OK — v1.1.3, sha256 checksums.txt ile doğrulandı |
| UDP el sıkışma (engage:2408) | **OK, tipik 1 sn** (proba trafiğiyle tetiklenince) |
| Çıkış IP | `2a09:bac1:...` (WARP IPv6 havuzu) / `104.28.x` (IPv4) — **AS13335 Cloudflare** |
| ip-api sınıflandırma | `proxy=true` AMA **`hosting=FALSE`** — Opera/Hola DC çıkışlarından farklı: "hosting" sınıfı değil |
| `check` komutu | taban 47.57.232.232 (Alibaba HK DC) → WARP çıkışı AS13335 raporlandı |
| **YouTube `--list`** | **65 dil altyazı (kaynak: web), rc=0** |
| **YouTube UZUN video** | **4 SAAT 34 DAKİKALIK "The Art of War" tam audiobook transkripti: 226.499 bayt, 83 saniyede, eksiksiz (Bölüm 1'den sona kadar)** — kanıt: `download/art_of_war_4sa_en.txt` |
| YouTube innertube SEARCH | OK — uzun video avı bile tünelden yapıldı (4:34:26'lık video bulundu) |
| `serve` komutu | OK — SOCKS5 11094 dinlemede; curl doğrulaması AS13335 |

### Karşılaşılan sorunlar + çözümleri (ajan eğitimi)

1. **TEMBEL EL SIKIŞMA (en büyük ders):** wireproxy, WireGuard el sıkışmasını
   ancak ilk VERİ paketinde başlatır. Logda "Received handshake response"
   beklerken hiç istek göndermezsen sonsuza dek beklersin — bu, "Cloudflare
   beni blokladı" sanılan vakaların asıl nedeni. Çözüm: tünel açılır açılmaz
   SOCKS5 CONNECT probası at (araç `_probe()` bunu yapar: ip-api.com:80).
   Probadan sonra el sıkışma tipik 1 sn'de tamam.
2. **Gerçek hız limiti (sık yeniden başlatmada):** kill + restart döngüsü
   (10 dk'da ~10 kez) sonrası kaynak IP başına el sıkışma reddi geldi
   (proba trafiği de yetmedi, taze anahtar da etkisiz). Çözüm: endpoint
   rotasyonu **+ sabır**: engage:2408 → 162.159.192.1:2408 → engage:500 →
   engage:4500 (araç sırayla dener; canlı testte rotasyon kurtardı). Hâlâ
   takılıyorsa ~5 dk bekle. Tüneli bir kez aç, kapatma.
3. **Çalışan endpointler (canlı ölçüldü):** engage:2408 ✓, 162.159.192.1:2408 ✓,
   engage:500 ✓, engage:4500 ✓; 162.159.193.10:2408 ✗, engage:1701 ✗.
4. **Süreç yaşam döngüsü (sandbox):** arka plan süreçleri Bash çağrıları
   arasında kesilebilir → `serve` çıktısını `python3 -u` ile izle; ayrıca
   print çıktıları dosyaya giderken tamponlanır (`-u` veya PYTHONUNBUFFERED).
5. **X25519 bağımlılığı:** `cryptography` paketi olmadan da hesap açılabilir —
   saf Python RFC 7748 merdiveni (~30 satır) + öz-test vektörleri; kayıt
   başına 1 anahtar üretimi için yeterince hızlı.

### Sınırlar (dürüst rapor)

- **Ülke seçimi YOK:** WARP çıkışı en yakın PoP'tan (bizde HK) — TR/US/NL
  gibi ülke zorlamak için `hola_vpn.py` (47 ülke) veya `opera_vpn.py`
  (EU/AM/AS) kullanılmalı.
- Resmî bir ürün değildir (kayıt API'si Android uygulamasınınkisi);
  Cloudflare değiştirirse araç bozulur (wgcf de aynı riskte).
- IPv6 öncelikli çıkış: IPv4 zorlamak isteyen bazı servisler için ek
  çalışma gerekebilir.

### Sağlayıcı araştırması (bu turda taranan adaylar)

- **Psiphon** (Psiphon-Labs/psiphon-tunnel-core, açık kaynak, sağlam temel):
  resmî release'lerde Linux console client BINARY YOK (yalnız
  Android/iOS/Client kütüphane zip'leri — expanded_assets parse edildi) →
  Go ile derleme gerekir. Derlendiğinde güçlü aday: üyeliksiz, root/TUN
  gerektirmez, lokal SOCKS5+HTTP proxy sunar.
- **Tor**: binary gerekir; YouTube innertube'u Tor çıkışlarına izin vermez
  (genel bilgi + işaretli çıkışlar) — anonim tarama için iyi, YouTube için değil.
- **Urban VPN**: Hola tarzı P2P (aynı risk sınıfı), uç noktaları belgelenmemiş.
- **Browsec**: extension tabanlı, uç noktaları belgesiz — ayrı RE turu gerekir.
- **ProtonVPN/Windscribe bedava katmanları**: hesap + root/TUN (kendi
  makine); sunucu sahibi için gluetun (qdm12/gluetun) standart çözüm.
- Ayrıntılı tablo: `Net_VPN/VPN_GUIDE.md` bölüm 3.

---

## 9) YOUTUBE_VIDEO (2026-12-01, beşinci tur) — künye + YORUMLAR + video indirme; canlı kanıtlarla

**Yeni modül: `YouTube_Video/`** — üç araç: `youtube_data.py` (künye+kapak),
`youtube_comments.py` (yorumlar, sıralama+limit), `youtube_download.py`
(video/ses). Test IP'si aynı: Alibaba HK datacenter + WARP (AS13335) + Opera EU
(SurfEasy 77.111.247.80).

### 9.1 KRİTİK KEŞİF — hangi YouTube uç noktası açık, hangisi kapalı?

| Uç nokta | Datacenter IP (direkt) | WARP çıkışı | Opera EU |
|---|---|---|---|
| `player` (akış+künye) | ✗ LOGIN_REQUIRED | ✗ LOGIN_REQUIRED (itibar dalgalı: bazen format verir) | ✓ (istemciden bağımsız bazen ANDROID_VR bazen IOS geçer) |
| `watch` sayfası | ✗ | ✗ | ✓ |
| **`next`** (künye+yorumlar+beğeni) | **✓ AÇIK (proxy'siz!)** | ✓ | ✓ |
| `i.ytimg.com` (kapak CDN) | **✓ AÇIK** | ✓ | ✓ |
| `oembed` | **✓ AÇIK** | ✓ | ✓ |
| `timedtext` (transkript) | ✗/429 | ~ | ~ (kota hızlı doluyor) |
| googlevideo akışı | — (URL alınamıyor) | **✗ 403 (n-challenge çözülmeden)** | ✓* |

\* yalnız n-challenge çözülmüşse (EJS) ve HD/ses için GVS PO Token ile.

**Sonuç:** künye + TOPLAM yorum sayısı + yorumların TÜMÜ `next` uç noktasından
DATACENTER IP'DEN PROXY'SİZ çekilebildi. Proxy şartı yalnız indirme (player)
için geçerli.

### 9.2 youtube_data.py — künye (canlı çıktı, jNQXAC9IVRw "Me at the zoo")

```
Başlık       : Me at the zoo
Kanal        : jawed  (6.75M subscribers)  [UC4QobU6STFB0P71PMvOGN5A]
Tarih        : Apr 23, 2005  (21 years ago)
Görüntülenme : 449.893.141          <- piped, TAM SAYI
Beğeni       : 20.159.563           <- piped, TAM SAYI
Dislike      : 453.033 (piped tahmini)
TOPLAM YORUM : ~10.000.000 (10M)    <- YouTube arayüz değeri (kısaltmalı)
Kapak        : hqdefault.jpg 15.921 bayt (maxres/sd yok → hq'ya düştü)
```

- Kaynak zinciri: innertube `WEB next` (proxy'siz çalışır) → piped `/streams`
  (kesin sayılar; çalışan instance: `api.piped.private.coffee`) → oembed (yedek).
  Kapak `i.ytimg.com`'dan proxy'siz maxres→sd→hq→mq zinciriyle.
- `youtube-transcript-api` paketi DC IP'de `RequestBlocked` (geçen turdaki
  bulgu aynen sürüyor) — künye aracı bunu yaşamaz, `next` kullanır.

### 9.3 youtube_comments.py — sıralama + SAYFALAMA LİMİTLERİ (kullanıcının soruları)

**Soru: "1 IP ile kaç yorum? zaman limiti var mı? part+Nms bekle+part deseni
sınırsız mı?"**

| Ölçüm (canlı) | Sonuç |
|---|---|
| İstek başına yorum | **20** (sabit, her istekte) |
| Direkt DC IP, 15 sayfa art arda | 300 yorum / 7.0 sn istek süresi, **0 hata** |
| Direkt DC IP, 1000 yorum `--sort top` | 51 istek / 30.3 sn / **33.0 yorum/sn**, **0 hata, 0 throttle** |
| Direkt DC IP, 1000 yorum `--sort newest` | 51 istek / 23.6 sn / **42.4 yorum/sn**, **0 hata, 0 throttle** |
| 250ms bekleme deseni (`--delay 0.25`) | 500 yorum / 26 istek / 18.7 sn, **0 hata** — desen çalışır AMA GEREKMEZ (0 gecikme de 0 hata) |
| Sert IP/saat limiti | **GÖZLENMEDİ** — aynı gün tek IP'den toplam ~150+ `next` isteği / 3400+ yorum / 0 adet 429 |
| ASIL SINIR: sıralama penceresi | `--sort top` TED videosunda (13K yorum) **1219'da kendiliğinden bitti** (YouTube "popüler yorumlar penceresi"); `--sort newest` **2000/2000 eksiksiz** |

**Cevap özeti:** part1+250ms bekle+part2 deseni fiilen sınırsız çalışıyor; saatlik
/IP limiti bu ölçekte yok (101 istek üst üste 0 hata). Gerçek duvar, istek sayısı
değil, **"En Popüler" sıralamasının ~1200 civarındaki pencere sınırı** — derin
arşiv için "Son Yorumlar" (`newest`) kullan.

**İki sıralamanın gerçekten farklı olduğu kanıtı (jNQXAC9IVRw):**

```
TOP ilk 5    : 4.8M, 423K, 116K, 49, 215K beğenili yorumlar (ort. ilk-20 yaşı 1070 gün)
NEWEST ilk 5 : 3, 5, 6, 7 DAKİKA önce yazılmış yorumlar   (ort. ilk-20 yaşı 109 gün)
kesişim 756 / yalnız-top 244 / yalnız-newest 244  → iki akış gerçekten farklı
```

- Yorum başına alanlar: metin, yazar, kanal ID, göreli tarih, beğeni ("4.8M"),
  yanıt sayısı, doğrulanmış/kanal sahibi bayrakları, commentId.
- `--replies N`: her yorumun N yanıtını da çeker (yanıtlar `commentViewModel`
  olarak gelir — sarmasız; v1.0'daki bu bug canlı testte bulundu, düzeltildi).
- `--lang tr`: "6 yıl önce", "4,8 Mn beğeni", "985 yanıt" — Türkçe arayüz çalışıyor.

### 9.4 youtube_download.py — video indirme (2026'nın ÜÇ katmanı ve reçetesi)

Canlı test zinciri (her adım kanıtlı):

1. **innertube player zinciri** (ANDROID_VR→TVHTML5→IOS→ANDROID→WEB→MWEB):
   DC IP + WARP: LOGIN_REQUIRED. Opera EU: bazen ANDROID_VR, bazen IOS geçer
   (itibar dalgalı) → akış URL'leri gelir ama **n-challenge'siz indirme 403**.
2. **yt-dlp 2026.11.23** `player_client=android_vr`: format 18 (240p, sesli)
   listelendi; indirme **403** — 2026'da akış URL'leri imzalı (n-challenge).
   **Çözüm: `--js-runtimes node --remote-components ejs:github`** (yt-dlp'nin
   EJS çözücüsü GitHub'dan iner, node'da çalışır) → **240p MP4 İNDİ: 614 KB,
   h264+aac 18.9 sn, ffprobe doğrulaması ✓**.
3. **HD + ses-only**: 2026 bunlara da **GVS PO Token** istiyor. Çözüm:
   `bgutil-ytdlp-pot-provider` sunucusu (git clone + `npm ci` + `npx tsc` +
   `node build/main.js` → localhost:4416). Token **visitorData'ya bağlı**
   üretilmeli (`POST /get_pot {"content_binding": visitorData, "proxy": ...}` —
   proxy alanı ZORUNLU: token'ı kullanacak tünelin IP'sinden üretilmeli!).
   Sonuç: **720p+ video+ses ayrı akışlardan inip ffmpeg ile birleştirildi**
   (474 KB webm, av1+opus, ffprobe ✓) ve **ses-only** (opus, 19.0 sn, 246 KB) ✓.
   NOT: mweb istemcisi SABR-only deneyinde (URL'siz format), tv istemcisi
   "page needs to be reloaded" — istemci sıralaması: android_vr + token.
4. **Piped `/streams` video URL'leri**: `proxy.piped.private.coffee/videoplayback`
   **403** döndürüyor (instance googlevideo'a PoToken'siz gidemiyor; görsel
   proxy'si `/vi/` ÇALIŞIYOR — kapak için güvenli). Piped indirme kaynağı
   olarak güvenilmez, künye kaynağı olarak mükemmel.
5. **Opera tünel hızı**: ~37 KB/s — 1 saatlik video için değil; WARP hızlı
   ama player'ı reddediyor. Kalıcı çözüm: temiz IP + yt-dlp reçetesi.

Araç bu dansın tamamını yapar: innertube → yt-dlp(+EJS) → (+bgutil token) → piped.

### 9.5 Transkript ALTERNATİFLERİ (istek üzerine tarandı — 6 yol)

| # | Yol | Sonuç (canlı) | Not |
|---|---|---|---|
| 1 | `youtube_transcript.py` v1.1.0 (ana araç, watch→innertube→invidious→piped) | ✓ ÇALIŞIYOR (regresyon OK: Opera EU ile "Me at the zoo" tam metin) | mevcut referans |
| 2 | **youtube-transcript-api paketi** + `HTTPS_PROXY=http://127.0.0.1:18080` | **✓ ÇALIŞTI** (6 parça: "All right, so here we are, in front of the elephants") | DC IP'de `RequestBlocked`; proxy env'yi dinliyor |
| 3 | **Piped `/streams` → `subtitles[].url`** (proxy CDN'li timedtext XML) | **✓ ÇALIŞTI** (200, 1204 bayt tt XML; zoo: en+de) | dil listesi instance'a/videoya göre değişiyor (TED: 0 dil geldi) |
| 4 | innertube **`get_transcript`** (WEB next paneli `params`'ı) | ⚠️ OYNAK | çoğunlukla `400 Precondition check failed`; bir kez 311 KB gerçek yanıt geldi (oturum bağlılığı şüpheli) — dene, tutmazsa vazgeç |
| 5 | **yt-dlp** `--write-auto-subs --js-runtimes node --remote-components ejs:github` | ⚠️ mekanizma ✓, içerimi ✗ | parça listesi geldi; timedtext çekimi **429** (IP kotası doldu — bu test gününde yüzlerce istek attık; temiz IP'de çalışır) |
| 6 | Invidious `/api/v1/captions` | ✓ (ana aracın 3. backend'i; WARP üzerinden yine çalıştı) | `/api/v1/videos` ise tüm instance'larda kapalı/ölü |

### 9.6 Bu turda bulunan ve düzeltilen bug'lar (ajan eğitimi)

1. **Sayfa 2+ yanıtları `appendContinuationItemsAction`** (Command değil Action!)
   anahtarını kullanıyor — yanlış anahtar arayınca sayfa 2 boş görünüyordu.
2. **Yanıt yorumları `commentViewModel` olarak SARMASIZ** gelir (üst seviye
   `commentThreadRenderer` ile karıştırılmamalı).
3. **Beğeni sayısı yeni API'de `segmentedLikeDislikeButtonViewModel`**
   içindedir: `...toggleButtonViewModel.defaultButtonViewModel.buttonViewModel.title`
   = "20M" (eski "like this video along with N people" kalıbı WEB'de yok).
4. **TOPLAM yorum sayısı** video seviyesi `next` yanıtının
   `engagementPanels[].header.contextualInfo`'sundadır ("10M"); sayfalama
   yanıtlarındaki `commentsHeaderRenderer` BOŞ gelir.
5. **GVS PO Token `proxy` alanıyla üretilmelidir**: bgutil `/get_pot`'ya
   `{"proxy": <indirmenin yapılacağı tünel>}` geçilmezse token IP uyuşmazlığı
   yüzünden 403 verir.
6. **Opera/WARP tünelleri boşta bayatlayınca sessizce ölüyor** (HTTP 000):
   her uzun test öncesi proba at, gerekirse yeniden başlat (`warp_restart.sh`).
7. **yt-dlp mweb SABR-only + tv "page needs to be reloaded"**: 2026 istemci
   tablosu hızla değişiyor; kazanan kombinasyon: `mweb,android_vr` + EJS
   (240p/360p için), HD/ses için `android_vr` + manuel `po_token`.
8. **Piped görsel proxy'si (`/vi/`) çalışırken video proxy'si (`/videoplayback`)
   403 verir** — kapak için piped güvenli, akış için değil.

### 9.7 YORUM ÇEKİM DERİN ANALİZ (altıncı tur — kullanıcının 3 kesin sorusu)

**Tarih:** 2026-12-01 · **Araç:** `youtube_comments.py` **v2.0.0** (bu turda yazıldı:
checkpoint + resume + delta + sıçrama) · **Test IP:** aynı Alibaba DC IP'si
(dünkü "150 istek" testiyle AYNI IP — karşılaştırma için kritik)

---

**SORU 1: "1219 dediğin şey 1219 yorum mu, 1219 part mı?"**

**CEVAP: 1219 YORUM (= 61 part × 20).** Kanıt (TED `iG9CE55wbtY`, 13K yorum,
`--sort top`, 120 sayfalık izole yürüyüş, sayfa sayfa "yeni yorum" sayımı):

```
sayfa   1..61 : her biri 20 öğe, 20 YENİ  → 61×20 = 1220 benzersiz
sayfa  61 sonunda: YouTube "devam token"ı VERMEZ (kendiliğinden biter)
tekrar sayfası: YOK (61. sayfa = doğal son)
```

Pencere sınırı dinamiktir: dün 1219, bugün 1220/1227 ölçüldü (beğeniler
değiştikçe "popüler penceresi" hafifçe kayar). Mantık da imkânsızı eler:
1219 part olsaydı 1219×20 = 24.380 yorum gerekirdi — videonun TOPLAMI 13K.

---

**SORU 2: "p1..p200'ü biliyorum, 218 yeni geldi; yenip1→eskip1 delta + eski
p200'e sıçrama + devam. Bu doğru yol mu, yapabilir misin?"**

**CEVAP: YOL DOĞRU — ve artık YAPILIYOR.** Önce token doğası ölçüldü:

| Test | Sonuç |
|---|---|
| Aynı token iki kez çağrıldı | **BİREBİR AYNI sayfa** (ID dizisi aynı) → token = stateless konum imleci, sunucu oturumu DEĞİL |
| 31 dk önce kaydedilen token (arada onlarca yeni yorum) yeniden çağrıldı | **YİNE birebir aynı sayfa** → token konum-çapası sabit, yeni yorumlar sayfayı kaydırmıyor; günler sonra bile aynı noktaya döner |
| Bozuk/eskimiş token | **HTTP hatası YOK** — sessizce 0 yorum + token yok döner → v2 bunu yakalar, otomatik fallback |

Simülasyon (zoo `jNQXAC9IVRw`, ground truth = newest p1..p15 düz yürüyüş):
eski DB = pozisyon 21..200 + kayıtlı derin token; "sonra gelenler" = p1 (20
yeni). Resume çalıştı: **delta 20 yeni + sıçrama + derin devam 100 → birleşim
300/300 ground truth ile ÖRTÜŞTÜ (0 eksik, 0 fazla, 0 kopya).**

v2.0.0 algoritması (gerçek çekimlerde 10 kez üst üste çalıştı):
```
1. DELTA : taze p1'den yürü → checkpoint'in en yeni ID'sine (boundary) değinceye
           kadar SADECE yeni yorumları topla
2. SIÇRAMA: kayıtlı derin token geçerliyse (idempotent!) bilinen bölgenin dibine
           ATLA (bilinen 500 sayfayı tek istekte geç)  — ölçüm: "siçrama: OK"
3. DERİN : kaldığın yerden hedefe (100K) kadar sürdür — ID dedup her yerde
           token ölmüşse (sessiz boş sayfa): delta imleciyle otomatik devam
```
`top` sıralamasında yeni yorumlar ARAYA girer (en üste gelmez) → delta
yalnız `newest` için geçerlidir; `top` için tam yeniden çekim + ID dedup yapılır
(pencere ~1220 olduğu için zaten ucuz).

---

**SORU 3: "150 istek × 20 = 3000 mü, 3400+ mı? Sınıra gelince timeout mu olur?
100 bin yorumu nasıl çekerim?"**

**CEVAP: KALICI SAYI/SAAT LİMİTİ YOK — "sınır" dün testin durduğu yerdi.**
Aynı IP'ten bugün tek gün (düne ek olarak):

| Aşama | İstek | Yorum | Hata/429 | Süre |
|---|---|---|---|---|
| TED `top` pencere analizi (2 koşu) | 327 | ~2.400 | 0 / 0 | 37+18 sn |
| Token/resume simülasyon testleri | ~50 | ~600 | 0 / 0 | — |
| Zoo `newest` 10K (tek koşu) | 501 | 10.000 | 0 / 0 | 162 sn |
| 9 × resume parçası (20K→100K) | 4.518 | 90.000 | 0 / 0 | ~19 dk |
| **TOPLAM (bugün, tek IP)** | **≈ 5.400** | **≈ 103.000** | **0 / 0** | ~35 dk |

- **100.004 benzersiz yorum** (39 MB checkpoint) tek IP, datacenter kategorisi,
  0 bekleme (`--delay 0`) ile **0 hata / 0 throttle / 0 boş sayfa**.
- Hız: ilk parça 62 yorum/sn → son parça 875 yorum/sn (YouTube yavaşlatmak
  bir yana, ısınıp HIZLANDI — bakış açısı: throttle YOK, dizilim ısınması var).
- "150 istek/3400 yorum" dünkü ÖLÇÜM sınırıydı, YouTube sınırı değil.
- Teorik tavan yok; `next` uç noktası quota'sız (Data API 3'ün 10.000/gün
  birim kotası BURADA GEÇERLİ DEĞİL — innertube iç API'dir).
- **Risk hâlâ gerçek** (ölçülmedi çünkü tetiklenmedi): IP başına ANLIK İSTEK
  HIZI çok aşıldığında (paralel/ani patlama) yumuşak kısıt (429/boş yanıt)
  gelir. v2 karşılığı hazır: `--delay 0.25` yumuşatma, 429'da üstel geri
  çekilme, boş sayfada 10 sn + aynı token tekrarı (idempotent olduğundan
  güvenli), proxy ile IP rotasyonu (Net_VPN modülü), checkpoint sayesinde
  yarıda kalan çekim saniyesiyle kaybetsiz devam.

**100K reçetesi (kanıtlanmış):** `--sort newest --max 100000 --checkpoint
cekim.jsonl` → tek seferde ~30 dk; tek Bash çağrısı kesiyorsa 10 binlik
parçalarla `--resume` (yukarıdaki tablo aynen budur).

---

**Bu turda doğrulanan yeni bulgular (ajan eğitimi):**

9. **Yorum continuation token'ları STATELESS konum imlecidir** (idempotent,
   31+ dk sonra bile aynı sayfa) → checkpoint'e kaydedilip sonra oynatılabilir.
10. **Ölü token sessiz ölüyor** (HTTP hatası değil, 0 yorum + token yok) →
    resume mantığı "boş sayfa" durumunu token-ölümü sanmalı ve fallback'e geçmeli.
11. **`--sort top` ~1220 yorumda token'ı KESER** (popülerlik penceresi):
    derin arşiv için `newest` şart; `top` için tam yeniden çekim ucuz.
12. **Süreklilik (v2 dosya düzeni):** `--checkpoint c.jsonl` yorumları satır
    satır yazar; `c.jsonl.state` = atomik yazılan imleç (token/boundary/sayıç).
    Yarım kalan son satır JSONL okunurken atlanır → çekim asla bozulmaz.

### 9.8 YANIT (REPLY) MİMARİSİ + SİLİNME DAYANIKLILIĞI (yedinci tur — takip soruları)

**Soru A: "eskip1'e giderken arada silinmiş yorumlar varsa?"**

**CEVAP: Algoritma ID-tabanlı, konum-tabanlı değil → silinmelere karşı kendini
onarır.** Kanıt senaryosu (gerçek silme yapamayacağımız için en ağır eşdeğerleri
test edildi — state'e bilerek BOZUK derin token + sahte boundary_id yazıldı):
1. 40 üst yorum + 14 yanıt checkpoint'e alındı, state sabote edildi
   (derin token öldü + boundary "silindi").
2. `--resume`: "siçrama: ESKİMİŞ (fallback: delta imleciyle devam)" — ölü
   token sessizce yakalandı, delta fazı boundary YOKKEN bile "tamamen-bilinen
   sayfa" kuralıyla doğru yerde durdu, derin faz doğal imleçle sürdü → 60 üst.
3. Doğrulama: eski 40'tan KAYBOLAN = **0**; yanıtlar 14 → 18 (eski 14
   checkpoint'ten geri takıldı, yeni 4 eklendi).

Silinme mantığı: yeni yorumlar daima en üste gelir → delta yürüyüşü bilinen
İLK sayfada durur (hangi yorumun silindiği önemsiz); silinen eski yorumlar
DB'mizde yaşamaya DEVAM EDER (YouTube'dan silinmiş yorumun kopyası = arşiv
avantajı); ölü token'ın etkisi = atlamak yerine doğal yürüyüş = yavaş ama
asla kayıpsız.

**Soru B: "yorumlara yapılan yorumlar p saygısına nasıl girer?"**

**CEVAP: HİÇ GİRMEZ — yanıt zincirleri ana sayfalamadan BAĞIMSIZ.** Canlı ölçüm
(SanDiegoZoo'un 4.8M beğenili sabit yorumu, "1K yanıt"):

```
ana zincir (p1..pN) : 20 ÜST yorum/istek — yanıtlar bu sayfalarda YOK
yanıt zinciri s.1   : 10 yanıt
yanıt zinciri s.2+  : 20 yanıt/istek ("Show more replies" buton token'ı)
```

- Yanıt sayfalarının devam token'ı **`continuationItemRenderer.button.buttonRenderer.command.continuationCommand.token`** içindedir (ana zincirin `continuationEndpoint` yolunda DEĞİL!) — bunu bilmeyen kod her başlıktan sadece ilk 10 yanıtı görür (v1'in gizli bug'ı böyleydi; v2.1.0'da düzeltildi).
- YouTube ağacı 2 SEVİYEDİR: üst yorum → yanıt. "Yanıtın yanıtına" yazmak da AYNI zincire düz yanıt olarak düşer (3. seviye yoktur) → yanıt sayfalama hep tek liste.
- TOPLAM yorum sayısı ("10M") yanıtları DAHİL eder.
- Maliyet matematiği: `--replies N` = her yanetlı üst yorum için 1 istek (≤10 yanıt) + her 20 yanıt için +1 istek. Ölçüm: 40 üst yorum → 2 ana istek + 88 yanıt isteği = 1.690 yanıt.

**v2.1.0 değişiklikleri:** `--replies` artık checkpoint/resume akışına tam
bağlı (yanıtlar `parent` alanıyla JSONL'ye ayrı satır; resume'da geri takılır,
yeniden istek ATMAZ); yarım kalmış yanıt çekimleri için `--replies-sweep`
(ana zinciri yeniden tarar, eksik yanıtları tamamlar); `_`-önekli iç alanlar
checkpoint'e yazılmaz (temiz dosya).

**Ekipman eğitim notları:**
13. Yanıt zinciri token'ı BUTON içindedir (`button.buttonRenderer.command`),
    `continuationEndpoint`'te değil.
14. `--replies` resume'da eski üst yorumların yanıtlarını yeniden ÇEKMEZ
    (checkpoint'ten geri takar); eski üst yoruma SONRADAN gelen yeni yanıtlar
    için `--replies-sweep` gerekir (ana zincir yeniden taranır).
15. İlk yanıt sayfası 10, "Show more replies" sayfaları 20 yanıt verir.

## 10. YouTube ARAMA sonuçları — youtube_search.py v1.0.0 (2026-12-02)

### 10.1 Uç nokta ve erişim
- `POST /youtubei/v1/search` (innertube WEB, anahtar YOK, giriş YOK, proxy YOK) → HTTP 200.
- `next` ile aynı çerçeve; sandbox IP'sinde sorunsuz. 400+ arama isteği / 0 hata / 0 adet 429.

### 10.2 Yanıt yapısı (ölçüldü)
- İlk yanıt: `contents.twoColumnSearchResultsRenderer.primaryContents.sectionListRenderer
  .contents[0].itemSectionRenderer.contents[]` (~20 öge) + `[1].continuationItemRenderer` (token).
- Devam yanıtı: `onResponseReceivedCommands[].appendContinuationItemsAction
  .continuationItems[]` (dikkat: `next`'in `onResponseReceivedEndpoints`'i DEĞİL;
  continuation item'ları sarmalayan `itemSectionRenderer` de gelebilir).
- Öge türleri: `videoRenderer` (klasik video) + `lockupViewModel` (yeni format:
  PLAYLIST/COURSE contentType) + `gridShelfViewModel.contents[].shortsLockupViewModel`
  (shorts rafı) + `channelRenderer` + `playlistRenderer` + `radioRenderer` (miks).
- Kanal sonuçunda YouTube'un alan adları TERS: `videoCountText`='418 B abone'
  (ABONE sayısı), `subscriberCountText`='@GitarDersiOG' (kullanıcı adı).
- 'B' kısaltması yerelere göre ters anlamda: TR'de 'B'=bin, EN'de 'B'=billion —
  çözümleyici metindeki TR/EN ipuçlarına göre ayırt eder.

### 10.3 Filtre params kodlayıcı (birim testi: bilinen UI değerleriyle birebir)
- type=video→`EgIQAQ==` · date=today→`EgIIAg==` · date=week→`EgIIAw==`
- duration=long→`EgIYAg==` · duration=short→`EgIYAQ==` · features=hd→`EgIoAQ==`
- sort=views+type=video→`CAMSAhAB` — 8/8 eşleşti.
- Çoklu filtre canlı: "week+video"→hepsi ≤7 gün; "hour+short"→hepsi son saat + <4dk.
- Yerleşim notu: YouTube'un gerçek UI params'ında alt mesaj alanı 2'nin İÇİNE
  koymakla eşdeğer anlamlı kodlamalar geçerlidir (canlı doğrulandı).

### 10.4 DERİNLİK TAVANI — bu bölümün ana bulgusu
Aynı gün, aynı IP, `--delay 0.05`, ölçüm: token ölünceye dek yürütüldü:

| Sorgu | Sayfa | Tekil sonuç |
|---|---|---|
| python tutorial (filtresiz) | 38 | 587 |
| python tutorial (tekrar) | 38 | 616 |
| müzik | 40 | 467 |
| gitar dersi | 38 | 600 |
| python tutorial (views sıralı) | 36 | 618 |
| yemek tarifi | 34 | 373 |
| zx spectrum 1980 mikro | 37 | 505 |

- **Sonuç: sorgudan bağımsız ~34-40 sayfa / ~370-620 tekil sonuçta continuation
  token kendiliğinden ölür (doğal son).** "YouTube tahmini: 10,8M sonuç"
  gösterimini API karşılamıyor — WEB arama penceresi ~500-600'de kapanıyor.
- `--type video` filtresiyle pencere biraz daralır (27 sayfa / 430).
- Hata ayıklama notu: continuationCommand token'ları yanıtta ÇOĞUL gelir
  (raflarınkiler de dahil); DOĞRU token yalnızca ana listedeki
  `continuationItemRenderer`'dandır (yoksa aynı raf tekrar döner).
- **Pencere genişletme (ölçüldü):** her filtre kombinasyonu ayrı pencere açar —
  temel 565 · +type=video 428 · +date=year 523 · +type+year 413 · +duration=long 417.
  Aynı konuda 4-5 kombinasyon = ~2.000+ tekil sonuç (ID-dedup ile birleşir).

### 10.5 Hız
- ~0,6 sn/istek · 100 sonuç ≈ 3 sn (6 istek) · tam pencere ~600 ≈ 30 sn (38 istek).

### 10.6 Teslim edilen örnek veri setleri
- `download/arama_python_tutorial_tum_sonuclar.jsonl` — 607 tekil
  (533 video, 39 kurs, 25 playlist, 10 kanal), doğal dibe kadar.
- `download/arama_python_views_top100.csv` — izlenme sıralı ilk 100 video.

## 11. Yorum Benchmark'ı — hız / max duvar / paralel (2026-12-01)

### 11.1 Keşif: en çok yorumlu video
Arama ("100k comments", "most commented video", "giveaway çekiliş") + künye taraması:
jNQXAC9IVRw (Me at the zoo) **10M gösterimiyle lider** → benchmark ve max testi bu videoda.
Gangnam Style 5,4M · Despacito 4,4M · Shape of You 1,2M. (Künye aramada yorum sayısı
görünmez; aday → künye doğrulaması zinciri çalışır.)

### 11.2 Hız (aynı video, 5K yorum)
- delay 0 / 0.05 / 0.1 / 0.25 → 87 / **114** / 88 / 50 yorum/sn (0 hata hepsinde)
- **delay=0.05 > delay=0**: arka arkaya isteklerde YouTube ort. gecikmeyi 0,23 sn'ye
  çeker; 0,05 sn arayla 0,12 sn'ye düşer. `süre ≈ istek × (gecikme + delay)`.
- 20K uzun koşu: 92/sn (1.001 istek, 0 hata). lang=en: 139/sn (ağ şansı, dil etkisi yok).
- top pencere bu gün 1.238 yorumda bitti (dinamik; dün 1.219 idi).

### 11.3 MAX DUVAR: 300.013 YORUM, 0 HATA/0 429/0 BOŞ SAYFA
8 parçalı checkpoint+resume tırmanışı: 39.443 → 78.725 → 120.544 → 152.064 →
185.505 → 201.009 → 256.448 → **300.013**. Birçok parça 600 sn bash timeout'unda
kill edildi — checkpoint hiçbir şey kaybettirmedi (parça sonrası resume 3 istekle
devam). Tepe hız 1.414 yorum/sn (resume sıçrama fazı). **Duvar yok: YouTube
10M gösteriyor, biz süre bütçesinde durduk.** İki günlük toplam ~23.000 istek,
0 hata, 0 tane 429. Veri: download/youtube_zoo_yorumlar_300013.jsonl.gz (36 MB).

### 11.4 Paralel (aynı IP)
- 2 süreç (zoo newest+top): duvar saati 44,3 sn, ikisi de 0 hata.
- 4 süreç (zoo+Gangnam × newest+top): 3'ü bitti (11.000 yorum/58 sn ≈ 187/sn
  toplam verim), 1'i (zoo top) boş-sayfa yumuşak kısıt döngüsüne girdi; 429: 0.
- Yorum zinciri stateless token dizisi olduğundan **tek video tek zincir = seri**
  (sayfa N+1'in token'ı sayfa N'den çıkar). Paralel kanallar: top+newest,
  çoklu video, replies (bağımsız token'lar), dil varyantları.

### 11.5 Client karşılaştırması
WEB: 20 yorum/istek (tüm ölçümler). ANDROID/IOS `next` çağrısı bu şekliyle
yorum continuation döndürmez (mobil mimarisi farklı) → "büyük sayfa" kısayolu yok.

Rapor: download/youtube_yorum_benchmark_raporu.md

## 12. FAST araç + 1M koşusu + GERÇEK DUVAR: 403 (2026-12-02/03, yedinci tur)

**Araç:** `YouTube_Video/youtube_comments_fast.py v1.0.0` (YENİ) — keep-alive +
çok thread + çok video + paralel yanıt zincirleri. Tek dosya, stdlib, youtube_comments.py
ile aynı JSONL biçimi. Detaylı rapor: `YouTube_Video/BENCHMARK_yorumlar.md` §5-7.

### 12.1 Keep-alive ölçümleri (zoo, newest, aynı IP)
| Kurulum | Hız | Gecikme/istek | Hata/429 |
|---|---|---|---|
| curl-tabanlı tek süreç (önceki rekor) | 114-139/sn | 0,12-0,23 sn | 0/0 |
| keep-alive 1 thread | 262/sn | 0,076 sn | 0/0 |
| keep-alive 8 thread | 1.931/sn | 0,072-0,080 sn | 0/0 |
| keep-alive 16 thread | 3.748/sn | 0,081 sn | 0/0 |
| keep-alive 24 thread | 5.434/sn | 0,084 sn | 0/0 |
| keep-alive 48 thread | 6.055/sn | 0,153 sn | 0/0 |

Teşhis: curl süreç doğumu + TLS handshake her istekte ~0,05-0,15 sn yiyordu; kalıcı
bağlantıyla gecikme 0,076 sn'ye düştü → tek zincir 2-3 kat hızlandı. Süreç-paralel
testler (12/16/24/32 süreç): zirve ~1.222 yorum/sn @24 süreç (CPU'ya takıldı).

### 12.2 Doğruluk
- 2 video × 2.000: 2.020 satır = 2.020 benzersiz ID; alanlar dolu.
- Yanıt modu: 2.340 üst + 665 yanıt; 323 parent'ın tamamı kümede + hepsinin
  replyCount>0; parent-child tutarlılığı %100.

### 12.3 1M koşusu (15 video × 16 thread, paylaşımlı hedef)
- Parça 1 (588 sn): 648.342 benzersiz (~1.100/sn ort.) — 7 zincir boş-sayfa
  yumuşak kısıtında erken durdu; retry sağlamlaştırıldı (8 deneme, artan bekleme).
- Parça 2 (resume): +6.030 sonra **tüm zincirler HTTP 403** (gecikme 3,55 sn).
- Parça 3 (~20 dk soğuma sonrası resume): +7.020 sonra 403 ANINDA geri döndü (313 hata) — soğuma tek istekleri açıyor, eşzamanlı baskıyı hâlâ reddediyor ("izleme listesi" davranışı).
- Toplam: **661.392 benzersiz / ~17,5 dk etkin süre / tek IP**; bugünkü kümülatif ~73.000 istek.

### 12.4 DUVARIN ANATOMİSİ (asıl bulgu)
- Duvar 429 DEĞİL: innertube `next` **403**; aynı anda `watch` sayfası 200 →
  uç nokta bazlı anti-abuse, IP geneli ban değil.
- Eşzamanlılık suçlu değil: 48 thread × 24 sn = 0 hata. Suçlu: SÜREKLİ yüksek
  oran (54 istek/sn × 10 dk) + kümülatif günlük hacim (~60K+).
- Hafif tempo temiz: 23K istek/2 gün = 0 hata. Kısa patlamalar temiz.
- Erken uyarı: gecikme tırmanışı (0,08→0,14→3,5 sn), boş sayfalar, zincir ölümleri.
- Reçete: 100-150K'lık parçalar + 2-5 dk soğuma + checkpoint/resume; çok IP =
  `youtube_comments.py --proxy` (fast araca v1.1'de proxy).

### 12.5 Güncel hız tablosu
| Hedef | Yöntem | Süre |
|---|---|---|
| 100K (tek video) | fast, tek zincir | ~6,4 dk |
| 300K (tek video) | fast, tek zincir | ~19 dk |
| 1M (çok video) | fast, 16 thread | ~10 dk teorik; 654K/17 dk kanıtlı (403'e çarptı) |
| 1M+ (güvenli) | IP rotasyonu / soğumalı parçalar | ~15-20 dk |

## 13. Parmak izi bypass ret + SPEEDMOD kataloğu + v1.1.0 (2026-12-02, sekizinci tur)

**Soru:** duvar IP-banı değilse (watch 200 dönerken next 403), UA/TLS parmak
izi rotasyonu 20 dk'lık soğumayı atlatır mı? **Cevap: HAYIR** (BENCHMARK §8).

### 13.1 Kanıt zinciri
- 6 UA × 3 tekrar + Accept-Language + X-YouTube-* başlıkları (blok sırasında):
  hepsinde ~%30-50 RASTGELE geçiş — UA'dan bağımsız.
- curl TLS'i (Python'dan farklı JA3): aynı ~%40.
- İki zincir 90 sn (sabit Chrome vs 6 UA rotasyonlu, hedged retry): ikisi de
  2 sayfada göçtü — rotasyon duvarı geciktiremiyor.
- Histerezis: bir kez takılan IP, saatlerce sonra 12 istek/30 sn'lik
  nazik dizide bile 403'lü 5,2 sn yanıt çekiyor.
- Duvarın kimliği: **(IP × uç nokta) durum bazlı, parmak izine kör**; 403
  yavaş (7-9 sn), 200 hızlı (~0,5 sn) → yanıt süresi duvar sinyali.

### 13.2 Client sayfa boyutu (duvar açıkken ölçüldü)
WEB: 20 üst yorum/sayfa (sabit); WEB+hl: aynı; WEB_REMIX/EMBEDDED/TVHTML5:
yorum paneli yok; WEB_CREATOR: 403. → "büyük sayfa" kısayolu yok, tek zincir
tavanı gecikme kaynaklı: 20 ÷ 0,076 ≈ 262/sn.

### 13.3 SPEEDMOD kataloğu doğdu
Yeni yöntemler artık `YouTube_Video/SPEEDMODS.md`'de speedmod_N olarak
numaralanıyor (kullanıcı sözleşmesi): speedmod_1 delay=0.05 · _2 keep-alive
· _3 çok zincir · _4 replies · _5 duvar-farkında --pace/--wall-sleep · _6
IP/proxy rotasyonu. Negatif sonuçlar "Kapalı Kapılar"da.

### 13.4 youtube_comments_fast.py v1.1.0
- `--pace İST/SN`: küresel istek/sn tavanı (duvar tetiği ~54 istek/sn'nin
  altında kalır; --pace 32 → ~640 yorum/sn sürekli, duvarsız).
- `--wall-sleep SN` + `--wall-tries N`: kalıcı 403'te uyu + AYNI token'la
  devam (token idempotent → güvenli; checkpoint zaten kaydeder).
- 1M tek IP reçetesi: 1M ≈ 50K istek < ~73K günlük bütçe → `--pace 32` ile
  ~26 dk, tek günde, duvara hiç çarpmadan.

### 13.5 Replies ölçümü (speedmod_4 — BENCHMARK §10)
zoo, `--sort both --replies 100 --threads 10`, 275 sn: **58.766 benzersiz**
(214/sn; üst 143/sn + yanıt 71/sn; %33 yanıt). ~3.911 istek → 15,0 yorum/istek
(saf üst tarama 20,0). Sağlıklı-duvar tahmini ~390-400 benzersiz/sn tek video.
Kural: replies tek videoda tavanı ~%50 artırır ama yanıt arzı seri üst zincirle
sınırlı; istek bütçesi kıtsa daha çok video, veri tamamlığı isteniyorsa replies.

## 14. MOD evrim çizelgesi — hız kataloğu iki katmanlı oldu (2026-12-02, dokuzuncu tur)

**Kullanıcı istedi:** evreler ayrı ayrı modlaşsın — "ilk hal mod_1, hızlısı
mod_2, mega hızlısı mod_3, 3.'cü mod + parmak izi mod_4, xx li mod..."

**Yapıldı:** `SPEEDMODS.md` başına MOD EVRİM ÇİZELGESİ eklendi; her mod
commit geçmişiyle eşleştirildi (kullanıcı talimatı: "commit geçmişine bak,
dosya geçmişinden anlarsın nerenin değiştiğinden"):

| MOD | Evre | Kanıt commit'i | Ölçüm |
|---|---|---|---|
| mod_1 | ilk hal (curl çağı, seri) | `1349f36` | 87,3/sn |
| mod_2 | hızlı (delay=0.05) | `1652f61` | 114-139/sn; 300.013 yorum |
| mod_3 | mega hızlı (fast v1.0.0: keep-alive + thread) | `224e2c4` | 262/sn tek zincir; 5.434/sn @24 thr |
| mod_4 | mod_3 + parmak izi rotasyonu → **GEÇEMEDİ** | `12de72e` | duvar (IP × uç nokta) durum bazlı |
| mod_5 | duvar-farkında (fast v1.1.0: --pace/--wall-sleep) | `12de72e` | ~640/sn sürekli; 1M ≈ 26 dk |
| mod_6 | derinlik (--replies) | `12de72e` | 214 benzersiz/sn tek video |
| mod_7 | kota çoğaltma (IP/proxy rotasyonu) | yol haritası | 2 IP × --pace 42 ≈ 1.700/sn |

Sözleşme iki katmanlı netleşti: araç kodunu değiştiren evre = `mod_N` (bir
commit'e eşleşir); evrenin içindeki ölçülmüş teknik = `speedmod_N` (kanıt
yoksa numara yok; işe yaramayanlar "Kapalı Kapılar"da). fast.py başlığındaki
speedmod_5/speedmod_6 çapraz referans hatası düzeltildi; README/SKILL güncel.

**Evrimin özeti:** mod_1→mod_3 hızı 62 kat artırdı (87 → 5.434/sn tepe);
mod_4 kapandı (duvar parmak izine kör); mod_5 hızlı+SÜRDÜRÜLEBİLİR reçeteyi
verdi; kalan tek gerçek hız yolu mod_7 (çok IP = çok kota = çok hız).

## 15. Arama hız modu — youtube_search_fast.py v1.0.0 (2026-12-02, onuncu tur)

**Kullanıcı istedi:** "searchda da yapacağız — max kaç aratabiliriz, kaç
hızda; yorumdaki mod tekniklerinin aynılarını kullanabilir misin; işe
yaramazsa gereken düzeltmeyi/güçlendirmeyi yapar denersin."

**Soru 1 — speedmod teknikleri aramaya transfer mi?**
- speedmod_2 (keep-alive): GECİKME KAZANCI YOK — tek zincirde curl 0,52 sn vs
  keep-alive 0,65 sn; arama darboğazı SUNUCU taraflı işleme (~0,5-0,66
  sn/istek), yorumlardaki 0,12→0,076 düşüşü burada YOK → Kapalı Kapılar 6.
- speedmod_3 (çok zincir): TAM ÇALIŞIR — düzeltme/güçlendirme: aramanın doğal
  paralellik birimi "PENCERE"dir (sorgu × filtre kombinasyonu), her pencere
  bağımsız kök. Yeni araç: `youtube_search_fast.py` — `--expand single/pairs`
  (27/110 pencere otomatik) + `--windows` (elle 3'lü+ çaprazlar) + çok sorgu
  positional + keep-alive + `--pace`/`--wall-sleep` (speedmod_5 analogu) →
  speedmod_7 / mod_8.
- speedmod_5 (duvar-farkında): taşındı ama duvar TETİKLENMEDİ (aşağıda);
  savunmada hazır.

**Soru 2 — max kaç aratabiliriz?** (tek sorgu penceresi ~610-650 tekil;
YouTube "10.935.848" der, WEB penceresi ~600-650 tekille sınırlı)

| Yapı | Pencere | İstek | Tekil | Süre | Tekil/sn | Gecikme | Hata |
|---|---|---|---|---|---|---|---|
| curl kardeşi (taban) | 1 | 2 | 40 | 1,0 sn | 38,1 | 0,52 sn | 0 |
| fast, 1 zincir | 1 | 37 | 613 | 24,6 sn | 24,9 | 0,658 sn | 0 |
| fast, 16 thread | 27 | 751 | 4.522 | 39,8 sn | 113,6 | 0,574 sn | 0 |
| fast, 32 thread | 110 | 2.235 | 10.072 | 47,8 sn | 210,5 | 0,535 sn | 0 |
| fast, 32 thr, 3 sorgu | 330 | 6.009 | 25.465 | 136,1 sn | 187,2 | 0,619 sn | 0 |
| fast, 64 thr (per-win 15) | 110 | 357 | 1.856 | 7,5 sn | 246,5 | 0,467 sn | 0 |
| fast, 32 thr, 5 sorgu | 550 | 9.954 | 40.462 | 195,6 sn | 206,8 | 0,586 sn | 0 |
| 3'lü çapraz (--windows) | 5 | 96 | 1.537 | 17,9 sn | 86,0 | 0,505 sn | 0 |

- Tek sorgu derinlik merdiveni: 613 (1 pencere) → 4.522 (27) → **10.072
  (110 pencere, ~16×)**; 3'lü çapraz pencere ~307 YENİ tekil/pencere verir
  (pairs'te olmayan derinlik: type×date×duration, ×sort...).
- Çok sorgu doğrusal: 5 sorgu × 110 pencere = **40.462 tekil / 3,3 dk**.
- Not: arka plan koşusundan biri süreç katliyle öldü — `--stream-out`
  veriyi KURTARDI (16.019 tekil dosyada kaldı), istatistikler kayboldu:
  uzun koşularda `--stream-out --out` reçete.

**Soru 3 — kaç hızda?** kutu tavanı ~50 istek/sn (2 çekirdek + GIL/JSON):
32 ve 64 thread aynı toplam istek hızında (~47-51/sn); sunucu gecikmesi
1→64 thread'de SABİT (0,47-0,66 sn) — eşzamanlılık cezası yok, darboğaz
kendi kutumuz. Sürekli tavan: **~210-250 tekil/sn** (yeni pencerelerde
tekil/istek yüksek: ~6-16; doygun pencerelerde düşer).

**Duvar:** yorumlardaki tetik bölgesinde (~50 istek/sn sürekli + ~25K
istek/gün kümülatif) arama uç noktası hiç tepki vermedi: **0 hata / 0 429 /
0 403**. Yorumlardaki 403 duvarı aramada (bu tempoda) tetiklenmiyor;
`--pace`/`--wall-sleep` yine de savunmada hazır.

**Maksimum derinlik reçetesi:** 1 sorgu: `--expand pairs` (110 pencere)
≈ 10K tekil · daha derin: `--windows` ile 3'lü çaprazlar · çok sorgu:
positional, doğrusal ölçek (5 sorgu ≈ 40K / 3,3 dk).

## 16. Arama FAST v1.1.0 — 3'lü çaprazlar + çok süreç + KUTU TAVANI ANALİZİ (2026-12-02, on birinci tur)

**Kullanıcı istedi:** "çok çekirdekli kutuda test (tavan muhtemelen 3-5 kat
çıkar) ya da --expand'ı 3'lü çaprazlara otomatik genişletmek — tamam yap."

### 16.1 --expand triples (3'lü çaprazlar otomatik)
`_cross_specs(k)` genel üretici: type(4)×date(5)×duration(3)×sort(3) boyutları
arasında k'lı TÜM kombinasyonlar (relevance hariç; features bilinçli olarak tek
boyut kalır — patlamayı önler). Ölçülen pencere sayıları (birim testi):
- single=27 · pairs=110 (27+83) · **triples=311 (110+201)** — docs'taki ilk
  "264" tahmini yanlıştı, gerçek 311 (sort=3 kullanılabilir değer).
- `--windows` 3'lü ölçümüyle tutarlı: 3'lü pencere pairs'te olmayan derinlik
  açar (~300+ yeni tekil/pencere).

| Yapı (tek sorgu, tek IP) | Pencere | İstek | Tekil | Süre | Tekil/sn | İstek/sn | Hata |
|---|---|---|---|---|---|---|---|
| pairs (v1.0.0 taban) | 110 | 2.235 | 10.072 | 47,8 sn | 210,5 | ~47 | 0 |
| **triples, 1 süreç × 32 zincir** | 311 | 4.340 | **13.055** | 95,2 sn | 137,1 | 45,6 | 0 |
| **triples, 2 süreç × 16 zincir** | 311 | 4.340 | **13.121** | 96,3 sn | 136,2 | 45,1 | 0 |

- Derinlik merdiveni (tek sorgu): 613 → 4.522 (27) → 10.072 (110) →
  **13.055 (311 pencere, 21×)**. Marjinal getiri düşüyor (dar 3'lü pencereler
  küçük) ama toplam hâlâ büyüyor; iki koşunun tekil kümeleri ∩=11.939
  (fark ~%9 = arama indeksi kararması, tekrarlanabilirlik kanıtı).
- İki koşu da 311/311 pencere DOĞAL SON, 0 hata / 0 429 / 0 403 (duvar yok).

### 16.2 --procs N (çok süreç) — mekanizma ✓, bu kutuda hız Δ=0
Mimari: pencere listesi round-robin bölünür; her çocuk süreç kendi GIL'i +
`--threads` zinciri; küresel stop (mp.Event) + `--pace` (MPace: mp.Lock +
mp.Value) süreçler arası; sonuçlar ID-dedup'la birleşir; `--stream-out`
paylaşılan dosyaya akar, bitişte küresel dedup + atomik yeniden yaz
(os.replace) — kill'e dayanıklılık korundu. Smoke: 3 pencere/2 süreç dedup ✓,
stream-out çapraz kopya=0 ✓, istatistik birleşimi ✓.

**SONUÇ (dürüst):** 2 süreç × 16 = 45,1 istek/sn vs 1 süreç × 32 = 45,6 —
sıfır kazanç. Tavan Python-dışı; elenen adaylar (ölçüldü):
| Hipotez | Ölçüm | Hüküm |
|---|---|---|
| GIL/JSON | 2 GIL = aynı hız; json.loads 10-24 ms + parse 0,4-1 ms (derin sayfa ~500-650 KB) | DEĞİL |
| Python CPU | /proc utime+stime = 18,5 sn CPU / 88,8 sn koşu (16 zincir) = **8,4 ms CPU/istek, ~%21 çekirdek** | DEĞİL |
| Bant genişliği | Cloudflare 50 MB: **84 MB/sn** (koşu sadece ~4 MB/sn kullanıyor) | DEĞİL |
| cgroup kısıtı | cpu.max = -1 (limitsiz) | DEĞİL |
| Sunucu gecikmesi | 16→64 zincirde SABİT ~0,47-0,66 sn; 0 hata/429/403 | ceza YOK |
Kalan şüpheli: sanal ağ yolu (veth overlay, MTU 1450) — bu kutuda ~45-50
istek/sn'yi Python dışında biçimliyor. **"Çok çekirdek 3-5×" hipotezi bu
2-vCPU sandbox'ta DOĞRULANAMAZ; --procs mekanizması hazır ve doğru — gerçek
çok çekirdekli kutuda procs=çekirdek ile test edilmeli.**

### 16.3 Çıktı/kanıt
- `/tmp` koşuları: bench_triples_p1.jsonl (13.055 satır), bench_triples_p2.jsonl
  (13.121), spy_test/cpu_split kanıt zinciri (yukarıdaki ölçümler).

## 17. "Videoyu kimler beğendi?" — liker listesi KAPALI KAPI (2026-12-02, on birinci tur)

**Kullanıcı istedi:** "bir videoya beğeni atanların listesini görebilir miyiz?"

**Yanıt: HAYIR — ölçümlü.** Yeni araç `youtube_likes_probe.py` (YouTube_Video/)
5 uç yüzeyini yoklar; kanıt: `liker_sondaj_kanit.json` (2 video).

| Uç nokta | HTTP | Beğeni SAYISI | Beğenen KİMLİKLERİ |
|---|---|---|---|
| `next` (WEB) — dQw4w9WgXcQ | 200 | ✓ "19.527.218 other people" (erişilebilirlik metni) | **YOK** — 37 like düğümü (likeButtonViewModel, likeCountEntity, likeEndpoint, likeStatus, dynamicLikeCountUpdateData...) hiçbirinde author*/channelId/username YOK |
| `next` (WEB) — jNQXAC9IVRw | 200 | ✓ 20.161.749 | **YOK** — 36 like düğümü, aynı |
| `player` (WEB) | 200 | videoDetails'ta like alanı yok (oynatılabilirlik LOGIN_REQUIRED/UNPLAYABLE ayrı) | **YOK** |
| `get_video_metadata` | 404 | uç kapalı | — |
| `like/like` (YAZMA, oturumsuz) | 401 | "You must be signed in" — beğeni YAZMA ucu; kimse LİSTE vermez | **YOK** |
| `browse` LL (beğendiklerim) | 400 | LL = OTURUM SAHİBİNİN kendi beğendikleri — videoya beğenenler değil | — kavram farkı |

Ek bilgi: Data API v3 `videos.list` yalnız `statistics.likeCount` döndürür;
kanal sahibi Studio'da bile yalnız sayıyı görür (liste tüm yüzeylerden gizli).

**En yakın alternatifler (hepsi mevcut):** beğeni SAYISI → `youtube_data.py`
(watch `next` + piped /streams, tam sayı); kamuya açık tek kimlik izdüşümü
**YORUMCULAR** → `youtube_comments.py` / `youtube_comments_fast.py`
(author + authorChannelId + avatar, sıralama + sayfalama + 1M/26 dk reçetesi).

## 18. KANALIN TÜM VİDEOLARI — youtube_channel_videos_fast.py v1.0.0 (2026-12-02, on ikinci tur)

**Soru:** bir kanala ait videoların HEPSİ (10 bin - 1 milyon+) çekilebilir mi, hangi hız gücü?

### Yüzey haritası (keşif, InnerTube browse — hepsi ölçüldü)

| Yüzey | Sayfa boyutu | Erişim | Derinlik | Not |
|---|---|---|---|---|
| UU/UULF/UUSH/UULV playlist (`browse` `VL`+id) | **100 video/istek** | **RASTGELE (offset!)** | **~20.000 pencere** | her tipin KENDİ 20K penceresi var |
| Videolar/Canlı sekmeleri | 30/istek | seri imleç (SABR UUID) | **sınırsız** (CNN 45K+ hâlâ gidiyordu) | Latest/Popular/Oldest çipleri |
| Shorts sekmesi | 48/istek | seri imleç | **sınırsız** (CNN 17.023 doğal son; Aaj Tak 5.760+ durmuyor) | çip yok (tek uçlu) |
| `next` paneli (izleme sayfası) | ~89 toplam | seri | **~89'da ölür** | elendi (Kapalı Kapılar) |
| kanal araması (browse search) | raf bazlı ~108 | yok (raf continuation'ları playlist bölümüne ait) | yüzeysel | elendi |

### speedmod_8 — OFFSET ZANAATI (anahtar buluş, doğrulandı)
`browse` VL playlist `params`'ine PT offset GÖMÜLEBİLİR: `params=b64({1:1,
15:"PT:"+b64({1: offset})})` → **istediğin konuma zıpla**, continuation token'a
gerek yok, session'a gerek yok. KANIT: elle üretilmiş offset=400 == gerçek
zincirin 400. konumu (TED, birebir); offset=50/100/150/10000/19900 hepsi tuttu.
Sonuç: **TEK playlist N paralel zincire bölünür** (yorum aracının çok-video
tekniğinin playlist uyarlaması). Sayfalama = offset aritmetiği (100'er).
- Pencere tavanı ~20.000 (tüm client'lar: WEB/ANDROID/IOS/TVHTML5 aynı; ikili
  arama: TEDx UU son item 19.9xx; CNN UU 20000)
- **Delikler:** pencerede ~200-400'lük boş aralıklar oluşabiliyor (TEDx UU:
  [8000,8300) ve [16200,16400) ölçüldü; delik = sunucu gecikmesi, delik
  öncesi/sonrası VERİLİ) → araç deliği atlar + raporlar; kalan itemler sekme
  katmanından gelir
- UUSH bazı dev kanallarda tamamen boş (CNN, Aaj Tak, ABP, India Today: hepsi
  0 item — shorts yalnız sekmede)

### Ölçümler (tek IP, 2 vCPU, 2026-12-02)

| Kanal | Beyan | Sonuç | Süre | Hız |
|---|---|---|---|---|
| TED | 5,9K | **5.915 video (%100)** | **13,0 sn** | **456 video/sn** |
| CNN | 190K | 19.775 (pencere) | 26,7 sn | **739 video/sn** |
| CNN (--max 60K) | 190K | 60.022 | 366,8 sn | 164 video/sn (pencere+sekme karışık) |
| TEDx | 275K | 19.648 pencere + 30.022 (--max 30K) | 129,4 sn | 232 video/sn |
| Aaj Tak | 787K | pencere 20K; shorts sekmesi **142 item/sn**, videos **138/sn** sürekli | — | tek zincir tavanı |

- Pencere katmanı: 16 zincir × 100/istek → 19.775 video/27 sn (CNN); tavan
  kutunun ~45-50 istek/sn'i: **~4.500 video/sn teorik** (20K'lık pencere
  saniyeler içinde biter)
- Sekme katmanı: 3,0-4,6 sayfa/sn/zincir (~90-150 item/sn); zincirler paralel
  (3 sekme + Videos iki uçlu: Latest + **Oldest çipi**)
- **Oldest çipi** küçük/orta kanallarda ÇALIŞIYOR (TEDx: tab_videos 243 sayfa
  + tab_videos_old 332 sayfa → ortada buluşma, 0 hata), dev kanallarda (CNN
  170K) sunucu BOŞ dönüyor (reload zinciri boş — Kapalı Kapılar 10)
- 1M+ kanal ekstrapolasyonu: pencere 20K (~1 dk) + kalan ~980K tek uçlu
  shorts imleci 142/sn ≈ **~2 saat** (Aaj Tak 787K ölçümünden)

### Çıktı alanları
video_id, title, length_s, length (badge'den), source (uu/uulf/uush/uulv/
tab_videos[_old]/tab_shorts/tab_live), channel, channel_id.
NOT: playlist/sekme item'leri görüntülenme/tarih TAŞIMAZ (lockup render'da yok;
bu veri youtube_search_fast.py sonuçlarında views/published olarak mevcut —
video_id üzerinden birleştirilebilir).

## 19. Arama detay filtreleri + takip/kullanıcı soruları (2026-12-02, on ikinci tur)

### Sunucu tarafı filtreler (hepsi ölçüldü, youtube.com filtre panelinden çözüldü)
- **Kategori (type):** video(1) / channel(2) / playlist(3) / movie(4) /
  **shorts(5, EgIQCQ== — 2024+ UI çipi)** → shorts filtresi KISITLAMA DEĞİL
  yeniden-sıralama (15 shorts + 16 video döndü) → gerçek shorts-only için
  post-filter (süre proxy)
- **Süre:** sunucuda 5 aralık: **3dkdan az(4)**, **3-20dk(5)** (2025 UI),
  >20dk(2), <4dk(1, eski), 4-20dk(3=medium, eski — UI'da gizli ama sunucu
  Kabul ediyor, ölçüldü) → **kullanıcının istediği "2dkdan az" gibi aralıklar
  post-filter ile** (sonuçta length_s zaten var)
- **Sıralama:** relevance / **views=popularity(sp=CAM=)** / date / rating
  — UI'da "Popularity" çipi artık bağımsız
- **Kombine:** --windows "type=video,sort=views" vb. her kombinasyon çalışıyor
  (video+views doğrulandı: en çok izlenen döndü) — **İSTİSNA: playlist+views
  SUNUCUDA BOŞ DÖNER** (ölçüldü; Kapalı Kapılar 9)
- **POST-FILTER (v1.2.0):** --min-len/--max-len SN, --min-views/--max-views,
  --shorts-only/--no-shorts --shorts-max SN (proxy: 60=kesin eski shorts,
  180=2024+ 3dk dahil). Ölçüm: "python tutorial" 2-20dk + 100K+ görüntüleme
  = 318 sonuç/6,3 sn; shorts-only(60sn) = 286 sonuç/1,8 sn (160/sn)

### Kanalın takip ettikleri / takipçiler (ölçüldü)
- **Featured channels ÇALIŞIYOR:** `browse(channelId, params=b64({2:"channels"}))`
  — Lofi Girl: 5 alt kanal; MrSuicideSheep: 2; ama kanalın KENDİ seçtiği
  küratörlü liste (sekmelerde "Channels" görünmüyorsa bile uç çalışıyor)
- TAM abonelik listesi: YOK (gizlilik; Data API de oturum ister)
- **Takipçi (subscriber) LİSTESİ: YOK** — yalnız SAYI (header subscriberCountText;
  liste yalnız kanal sahibinin kendi oturumunda)

### Kullanıcının kanaldaki yorumları (ölçüldü)
- Mobil uygulama: profil sayfası sheet'i **son ~3 yorumu** "N comments on
  this channel" ile gösterir (Reddit kaynaklı doğrulama) — ama bu ucun
  InnerTube karşılığı YOK: browse(user, params=b64({2:"comments"})) →
  profil-sheet döner, yorumu ayrı çağrıda — o çağrı bulunamadı (token About
  paneline çıkıyor; Kapalı Kapılar 11)
- **PRATİK YOL (yazıldı):** youtube_comments_fast.py **v1.2.0 --author** UC-id
  veya isim parçası → kanalın tüm videolarının yorumlarını hızla çekip
  yazarda süz: ölçüm @paulchambers8135 → 2.940 üst yoruma 147 istekte 30 sn'de
  1 isabet. Kombin: youtube_channel_videos_fast.py → video listesi →
  comments --author (günlük IP bütçesi ~73K istek ile sınırlı: 1M yorum ≈
  50K istek ≈ tek IP'te ~26 dk, --pace 32)

## 20. C++ PORTLARI — TÜM ARAÇLAR + PERFORMANS PARİTESİ (2026-12-02, on üçüncü tur)

**Hedef:** AI_TOOLS'un TÜM araçları C++'a taşındı (cpp/ altında 20 ikilik +
gpack_console.js doğası gereği JS kalır). Aynı CLI bayrakları, aynı çıktı
biçimleri; JSON serileştirmesi Python `json.dumps` ile BAYT-BAYT aynı
(diff ile doğrulandı, pretty dahil).

### Ölçüm (sandbox 2 vCPU, Python 3.12 vs g++ -O2 + libcurl OpenSSL flavor)
| İşlem | Python | C++ | Fark |
|---|---|---|---|
| Yorum 2000 adet (8 zincir) | 79,2 yorum/sn (25,3 sn) | **235 yorum/sn (8,5 sn)** | **3,0x** |
| — istek gecikmesi | 0,247 sn | **0,081 sn** | 3x (keep-alive) |
| Kanal videoları (TED 5.915) | 506 video/sn (11,7 sn) | **1.235 video/sn (4,8 sn)** | **2,4x** |
| Arama (27 pencere, max 500) | 255,8 tekil/sn | 252,3 tekil/sn | eşit (ağ tavanı) |

Aramada fark yok: hız ağ tavanına takılı (sunucu ~0,4 sn/istek; §16'daki
"procs=2 kazanç YOK" bulgusuyla uyumlu) — Python da C++ da aynı tavana oturur.

### KRİTİK BULGU — libcurl flavor'ı (Kapalı Kapılar 12)
Debian'da `-lcurl` → **GnuTLS flavor**. YouTube, GnuTLS TLS parmak izini
**aralıklı olarak ~0,5-0,9 sn/istek gecikmeyle cezalandırıyor**: GnuTLS
derlemesi bazen 252 tekil/sn, bazen **52 tekil/sn** tutuyordu (aynı komut!).
`libcurl.so.4` (OpenSSL flavor, `-l:libcurl.so.4`) ile derlenince tutarlı
250+ tekil/sn. Makefile bunu otomatik seçer; ipucu README_C++.md'de.

### Parite doğrulamaları (canlı)
- comments_fast: 120/120 yorum, alan alanı ==, ham hash kümeleri ==
- channel_videos_fast: 5.915/5.915 video ID, 0 fark (tek fark `source` —
  paralel pencere yarışı, Python'da da koşumadan koşumaya değişir)
- comments klasik: 60/60, ortak yorumlarda 0 alan farkı
- youtube_data: künye çıktısı satır satır aynı
- transcript: json3/XML/VTT çözümleyicileri birim testten geçti (canlı
  sandbox IP'sinde LOGIN_REQUIRED — Python da aynı)
- python_vs_c++ çıktı farkları yalnız canlı veri kayması (like sayıları,
  A/B renderer) — iki Python koşusu arasındaki farkla aynı

### C++ tarafında bilinçli olmayan farklılıklar
- stealth_get: curl_cffi TLS taklidi Python'a özgü → libcurl TLS + uyarı
- gpack_console.js: tarayıcı konsolu aracı → C++ portu yok

## 21. C++ HIZ PARİTESİ — v2 ÇEKİRDEK: HAM OpenSSL + 2 KÖK NEDEN (2026-12-02, on dördüncü tur)

**Hedef:** "C++'daki hızı Python'la aynıya çek" — C++ hiçbir araçta/hiçbir
makinede Python'ın altına düşmemeli. §20'deki tablo aramada "eşit" görünüyordu
ama taze ölçümlerde C++ aramada %10-22 GERİDEYDİ (295 vs 230 tekil/sn) —
araştırıldı, İKİ kök neden bulundu ve ikisi de düzeltildi.

### Kök neden 1 — ölçüm hatası: gecikme istatistiği el sıkışmayı sayıyordu
Python `KeepAlive.post`: `t0 = time.time()` BAĞLANTI kurulduktan SONRA başlar
(el sıkışma hariç). C++ v1 `doRequest`: `curl_easy_perform` başında başlar →
her iş parçacığının İLK isteği TCP+TLS kurulumunu (~0,2 sn) sayaca katar.
8 iş parçacığı / ~33 istekte bu, ortalama gecikmeyi ~+60 ms şişirir (0,411 vs
0,353 ölçüldü) → C++ "yavaş" görünür. v2: sayaç bağlantı kurulduktan sonra
başlar; `reconnects` da artık Python gibi her bağlantıyı (ilki dahil) sayar.

### Kök neden 2 — pencere SIRASI paritesi: `unordered_map` ruleti
C++ `singleSpecs()/crossSpecs()` `std::unordered_map` üzerinde döndüğü için
pencere LİSTESİNİN SIRASI Python'ın `dict` ekleme sırasından farklıydı
(unordered_map yineleme sırası belirsizdir). Sonuç: aynı komutla C++ BAŞKA
filtre pencerelerini işliyordu (ör. Python `da=hour,da=today`'yi işlerken C++
`da=year,da=week` işledi) → farklı kopya deseni (147 vs 89 kopya) → fazladan
istekler → gerçek duvar zamanı kaybı. Bu aynı zamanda bir ÇIKTI PARİTESİ
hatasıydı: `--max` kesince hangi pencerelerin işlendiği Python/C++'ta
farklıydı. v2: `TYPE_KEYS()/DATE_KEYS()/DURATIONS()/SORT_KEYS()/FEATURE_KEYS()`
sıralı listeleri (Python dict ekleme sırasının birebir karşılığı).
**Doğrulama:** `--threads 1 --per-window 1 --max 0` ile her iki araç 27
pencereyi AYNI sırada işledi (temel → ty=video..ty=shorts → da=hour..da=year
→ du=... → so=... → f=...; diff = 0).

### Flavor ruleti KÖKTEN kapatıldı — libcurl https yolundan çıkarıldı
§20'deki GnuTLS bulgusu (Debian `-lcurl` → GnuTLS → YouTube cezası 250 → 52
tekil/sn, ARALIKLI) libcurl'e bağlı kalındıkça her kullanıcı makinesinde
geri gelebilirdi. v2 `common/httpx.hpp`: https yolu **ham OpenSSL**
(`SslCore`) — Python'ın `http.client + ssl.create_default_context()`
yığınıyla AYNI TLS parmak izi: aynı OpenSSL, varsayılan şifre listeleri,
SNI, sertifika doğrulama AÇIK, **ALPN YOK**, aynı başlık sırası, HTTP/1.1
keep-alive. Tek bağlantılı izole prob: Python 440 ms ≈ ham OpenSSL 432 ms ≈
libcurl 420 ms (bugün ceza yok) — ama v2'de ceza İHTİMALİ kalmaz: Python ne
yiyorsa C++ da onu yer. libcurl yalnız `http://` + socks-proxy +
`AI_TOOLS_HTTP=curl` kaçış kapısında; http-proxy SslCore'dan CONNECT tüneliyle.

### Ölçüm (v2 çekirdek, sandbox 2 vCPU, Python 3.12 vs g++ -O2)

| İşlem | Python | C++ v2 | Fark |
|---|---|---|---|
| Arama (max 400, single, 8 zincir; 4 tur ort.) | 1,76 sn — gecikme 0,363 | **1,65 sn — gecikme 0,342** | **%6 hızlı** (v1: %7-22 geride) |
| Arama — istek/yanıt deseni | 32-33 istek, kopya 77-95 | 32-33 istek, kopya 95-102 | eşit (v1'de 35 istek/147 kopya) |
| Yorum (jNQXAC9IVRw, 1200, 8 zincir) | 69,3/sn (17,6 sn) | **239/sn (5,0 sn)** | **3,5x** (v1: 3,0x) |
| — ortalama istek gecikmesi | 0,283 sn | **0,079 sn** | 3,6x |
| Kanal (TED, 5.915) | 255/sn (23,2 sn) | **1.188/sn (5,0 sn)** | **4,7x** (v1: 2,4x) |

### Parite doğrulamaları (v2 çekirdek, canlı)
- comments_fast: 1200/1200 — alan kümeleri eşit, içerik hash'leri 1200/1200.
- search: pencere sırası birebir (diff = 0); ortak ID'lerde alan farkları
  yalnız canlı veri kayması (views/published/window) — iki Python koşusu
  arasındaki farkla aynı sınıfta.
- channel: 5.915/5.915 video ID, 0 fazla/eksik.
- youtube_data: views/likes eşit; kapak dosyası BAYT-BAYT aynı (sha1 eşit);
  `_source`/`description` innertube↔piped backend yarışına göre değişir
  (Python'da da koşudan koşuya değişir — sources dizisi eşit).
- transcript: iki taraf aynı IP engelinde aynı hatayı/çıkış kodunu verir
  (exit 4) — parite.
- `--procs 2` (fork + paylaşımlı pace): 469 tekil, 30 istek — çalışıyor.
- `AI_TOOLS_HTTP=curl` kaçış kapısı: eski libcurl yolu da çalışıyor.

### Yan düzeltmeler
- `common/args.hpp`: yardımda konumsal argümanların bozuk dilimlenmesi
  ("queries eries") düzeltildi; metavar argparse gibi BÜYÜK harf
  (`--max MAX`, `--per-window PER_WINDOW`).
- (Python) `youtube_download.py`: `--quality 240p` çökmüyordu → `int('240p')`
  ValueError; artık kabul/temiz hata (C++ ile hizalı).

### Sonuç
C++ hiçbir ölçümdü Python'ın altında değil: arama %6, yorum 3,5x, kanal 4,7x
önde — ve TLS fingerprint Python'la yapısal olarak aynı olduğu için başka
makinelerde (GnuTLS flavor ruleti, macOS LibreSSL, Schannel...) geri düşme
riski de kalmadı.

## 22. TÜM METRİKLER CANLI BENCHMARK + 3 KRİTİK C++ DÜZELTMESİ (2026-12-03, on beşinci tur)

**Hedef:** "hangi metrikte hangi hızda Python ve C++? listele + geride olan
yerleri güncelle" ve bekleyen liste ("çok çekirdekli benchmark, --expand
3'lü çapraz canlı test, video beğenenler listesi, kanal takip ilişkileri
— hepsini test et"). Tümü CANLI ölçüldü (sandbox 2 vCPU, Python 3.12.16 vs
g++ 14.2 -O2; sürücü: `scripts/tum_metrik_bench.py`, ham sonuçlar
`/tmp/tmb/*.json`).

### Ana metrik tablosu (canlı, 2026-12-03)

| Metrik | Python | C++ | Fark |
|---|---|---|---|
| Arama single 400 (8 zincir; 3 tur ort. duvar) | 1,73 sn | **1,69 sn** | **%2,7 hızlı** |
| — ortalama istek gecikmesi | 0,360 sn | **0,350 sn** | %2,8 |
| Arama TRIPLES 1200 (--expand triples, 3 tur ort.) | 4,74 sn | **4,53 sn** | **%4,3 hızlı** (86 istek ≡ 86 istek; tekil 1317 ≈ 1314) |
| Yorum 1200 (8 zincir; 2 tur ort. duvar) | 6,32 sn / 194,7 yorum/sn | **5,39 sn / 223,3 yorum/sn** | **%15 duvar, %15 throughput** |
| Yorum 2400, TEK zincir | 13,07 sn / 184,5/sn | **10,26 sn / 234,0/sn** | **%27 throughput** |
| Yorum 2400, 32 zincir (ağ tavanı) | 9,32 sn / 259,3/sn | **9,26 sn / 259,3/sn** | eşit (tavan) |
| Kanal TED TÜMÜ (5.915 video, duvar) | 18,0 sn (iç 11,5) / 514/sn | **4,55 sn (iç 4,1) / 1.431/sn** | **3,95x duvar, 2,8x iç** |
| Arama --procs 2 × 8 zincir (16 zincir) | 2,09 sn / 405,7 tekil/sn | **1,93 sn / 426,7 tekil/sn** | **%5** |
| Beğenenler probu (5 uç × 2 video) | 2,06 sn | **1,98 sn** | %4 (aynı bulgu: liste YOK) |
| Künye youtube_data (JSON + kapak) | 2,93 sn | **2,43 sn** | **%17** (views/likes eşit, kapak sha1 BİREBİR) |
| Transkript (bu IP'de engelli) | 28,73 sn, exit 4 | **27,05 sn, exit 4** | parite (aynı hata, aynı kod) |

**Sonuç: C++ hiçbir metrikte Python'ın altında değil** — bugünkü ağ
koşullarında yorum tarafı ~260/sn tavana oturduğu için küçük hacimlerde
fark daralıyor (eşit), ama tek zincir ve büyük hacimde C++ %15-27 önde;
kanal 4x; arama %3-4 önde.

### Çok çekirdek ölçekleme (yorum 2400, sandbox 2 vCPU)

| Zincir | PY /sn | C++ /sn | C++ farkı |
|---|---|---|---|
| 1 | 184,5 | **234,0** | +%27 |
| 4 | 234,0 | **259,3** | +%11 |
| 8 | 239,8 | **252,5** | +%5 |
| 16 | 72,7 (!) | **259,3** | Python bir tur 403/429 dalgalanması yaşadı, C++ sabit |
| 32 | 259,3 | **259,3** | eşit — ağ tavanı |

- Tavan ~259/sn SUNUCU tarafı (istek gecikmesi 0,073-0,104 sn): 2 vCPU'da
  daha fazla zincir hız eklemez, doluluk arttıkça gecikme büyür.
- C++ her zincir sayısında Python ≥; Python'un t=16 dalgası (gecikme
  0,27 sn'ye fırladı) C++'ta görülmedi — yeniden deneme/keep-alive yolu
  daha kararlı.
- Önceki oturumdaki "3-5x tavan" beklentisi bu ağ koşulunda (sunucu istek
  başına ~80-100 ms ceza) realize olmuyor: darboğaz CPU değil bağlantı
  gecikmesi. Farklı gün/tavan ölçümleriyle karşılaştırılmalı.

### Bulgu: C++ kanal aracında 3 GERÇEK hata (düzeltildi — "geride kalan yer")

1. **numFromTextB ondalık hatası (PARİTE + hız):** "5.9K" → nokta silinip
   "59"×1000 = 59.000 bulunuyordu (doğrusu 5.900; Python `_num_from_text`
   5.900 buluyor). Sonuç: `skipTabs` tetiklenmedi → C++ gereksiz SEKME
   katmanına girdi (Python sekmeleri atlıyordu) → ek istekler + duvar
   süresi 8,15 sn + aşağıdaki çökme. Düzeltme: ondalık nokta korunur,
   binler ayracı atılır ("1,234"→1234, "5.9"→5.9).
2. **Thread çökmesi (SIGABRT, exit -6):** sekme zincirinin İLK isteği HTTP
   400 ("Request contains an invalid argument") döndüğünde `jt::HttpError`
   yakalanmıyordu → std::thread içinde yakalanmayan istisna → terminate.
   Python'da thread sessizce ölür, süreç yaşar. Düzeltme: Python semantiği
   ("zincir hatası yalnız zinciri öldürür") tüm 3 araca işlendi — kanal
   (pencere/sekme/probe), yorum (zincir/yanıt/writer), arama (pencere/
   çocuk iş parçacıkları) = 9 call-site try/catch sigortası.
3. **Sarkan referans yakalama (UB):** `TabWalkCtx t` döngü yereli lambda'da
   `[&]` ile yakalanıyordu → sonraki tur üstüne yazar (dangling). Python
   karşılığı `def run_tab(tw=tw)` değerle bağler. Düzeltme: `[&, t]` değer
   yakalama; yorum/arama tarafında aynı desen (v, s, i, name) düzeltildi.

**Düzeltme sonrası kanal ölçümü:** çöken (exit -6, 5.913/5.915, 8,15 sn)
yerine **temiz 5.915/5.915 (fark 0), 4,55 sn, 1.431 video/sn** — hem
daha hızlı hem tam parite.

### Kanal takip ilişkileri (canlı doğrulama, 0,39 sn)
- **Featured channels ÇALIŞIYOR:** @LofiGirl kanallar sekmesi 53 lockup
  döndürür: **5 alt kanal** (Lofi Girl - Guitar/Piano/Ambient/Synthwave +
  Lofi Records; UC-id'li) + 48 ortak çalma listesi/kilidi — uç
  `browse(channelId, params=b64({2:"channels"}))`; §19 bulgusu canlı
  doğrulandı (5 alt kanal birebir tutuyor).
- **Takipçi (abone) LİSTESİ YOK:** yalnız sayı — gizlilik; kanal sahibinin
  oturumu dışında hiçbir uç listeyi vermiyor (Kapalı Kapılar 10 sürüyor).

### Beğenenler probu (canlı, PY 2,06 sn vs C++ 1,98 sn)
İki taraf aynı ölçüme ulaştı: like düğümleri yalnız SAYI taşır,
`like_dugumu_icinde_kimlik = 0` — beğenen KİMLİK listesi hiçbir uçtan
çıkmıyor (Kapalı Kapılar 13 sürüyor). Kamuya açık tek kimlik izdüşümü
yorumcular (youtube_comments*.py).

### transkript paritesi
Bu sandbox IP'sinde iki taraf da aynı engeli yer (exit 4, ~27-29 sn;
backend zinciri tükenene dek denemeler). Hata YOLU ve çıkış kodu birebir.

## 23. TEXT_TRANSLATE v1.0.0 — ÜCRETSİZ ÇEVİRİ API'LERİ + TTS v1.1.0 (2026-12-06, on altıncı tur)

Kullanıcı isteği: (1) "Google Chrome'daki çeviri olayını browsersiz çevirme
olarak ekle", (2) tüm ücretsiz çeviri API'lerini bul + en iyiden kötüsüne
sırala, (3) hepsini dene/test et, başarılı olanları ekle; (4) TEXT_TO_VOICE'e
daha fazla kaliteli API + hangi dilleri desteklediği yazılsın.

### 23.1 Ücretsiz çeviri API'leri — 2026 keşif haritası (hepsi denendi)

| API | Durum (canlı deneme) | Sonuç |
|---|---|---|
| **Google translate_a (gtx)** — Chrome'un motoru | Saf Python/curl TLS: **429** (Alibaba HK datacenter IP'de); **Chrome TLS (curl_cffi) + WARP tüketici IP: 200 ✓** | **EKLENDİ (S-tier)** — ev IP'sinde saf istekle çalışır; verimerkezi IP'de stealth + proxy reçetesi |
| Google clients5 `dict-chrome-ex` | 302 → /sorry (aynı captcha ailesi) | atlandı (gtx yeterli) |
| **DeepL API Free** (api-free.deepl.com) | Anahtar gerekli (`:fx`); anahtarsız istek 403 | **EKLENDİ (S-tier, 500.000 karakter/ay ücretsiz anahtar)** |
| **MyMemory** | API çalışıyor; bu IP'de günlük kota dolu (429 + "YOU USED ALL AVAILABLE FREE TRANSLATIONS FOR TODAY") | **EKLENDİ (A-)** — kota mesajı anlaşılır; ev IP'sinde taze kota |
| **LibreTranslate** genel örnekleri | libretranslate.com: anahtar istiyor; libretranslate.de 301; terraprint 502; lt.vern.cc SSL; disroot 404; odysee/privacydev/flossboxin bağlanmıyor | **Genel örnekler ÖLDÜ (2026)** → EKLENDİ ama self-host (Docker) modunda |
| **Apertium APy** (www.apertium.org/apy) | es→en, es→ca **çalışıyor**; tr→en çifti kurulu değil; `listPairs` → **133 canlı çift** | **EKLENDİ (C-tier, kural tabanlı)** |
| Bing ttranslate (2-adım IG/IID) | IG/IID sayfadan alınabiliyor ama POST yanıt olarak ÇİNCE arama sayfası dönüyor (uç kapanmış) | atlandı |
| DeepL web (www2.deepl.com/jsonv2) | Verimerkezi IP'ye "Not Found" HTML — uç kapatılmış | atlandı |
| Lingva aynaları (lingva.ml, garudalinux) | Cloudflare "Just a moment..." engeli | atlandı |
| Reverso (api.reverso.net) | Cloudflare engeli | atlandı |
| Yandex (translate.yandex.*) | "Session is invalid" — anahtarsız oturum yok | atlandı |

**Önemli bulgu (TLS parmak izi):** Google `translate_a` ucu IP × parmak izi
ikilisine bakıyor: aynı WARP IP'sinde saf OpenSSL parmak izi **429**, Chrome
parmak izi (curl_cffi `impersonate=chrome`) **200**. Ev IP'sinde iki parmak
izi de geçiyor. Bu yüzden Python aracında: saf istek → olmazsa curl_cffi
stealth (kuruluysa) → olmazsa `--proxy` (WARP) üçlüsü var.

### 23.2 TEXT_TRANSLATE canlı testleri (hepsi gerçek istek)

**Python (`a/text_translate`, selftest 15/15, 44-46 sn, WARP+stealth proxy ile):**

1. google TR→EN: "Merhaba dünya, bugün hava çok güzel ve biz parkta yürüyüş
   yapıyoruz." → **"Hello world, the weather is beautiful today and we are
   taking a walk in the park."** ✓
2. google dil algılama: これはペンです。→ **ja** ✓
3. google sözlük+alternatif: "star"→"yıldız"; isim: star/yıldız/şans +
   ters çeviriler (star←star,headliner; şans←chance,luck) ✓
4. google okunuş: "Привет мир, как дела" → translit **"Privet mir, kak dela"** ✓
5. dosya modu `--file` + `--out` ✓ 6. JSON modu ✓ 7. uzun metin çok parça
   (216 kelime) ✓ 8. mymemory kota hata yolu (anlaşılır mesaj) ✓
9. apertium es→en canlı ✓ 10. apertium es→ca canlı ✓ 11. deepl anahtar
   mesajı ✓ 12. libretranslate Docker mesajı ✓ 13. auto zincir ✓
14. **round-trip google TR→EN→TR benzerlik 0.92** ✓
15. **round-trip apertium ES→CA→ES benzerlik 1.00** ✓

**C++ (`cpp/text_translate`, selftest 10/10):** list-engines ✓, apertium
es→en + es→ca canlı ✓, dosya+JSON+`--out` ✓, google 429 hata mesajı (DC
IP'de; ev IP'sinde çalışır) ✓, mymemory kota ✓, deepl/libretranslate
yönlendirme mesajları ✓, `--list-langs apertium` **133 canlı çift** ✓.

**Derleme:** Linux `build_linux.sh` ✓; Windows çapraz `build_windows_cross.sh`
→ `text_translate.exe` **tek dosya PE32+ (8,4 MB, DLL'siz, gömülü CA)** ✓;
`make translate` Makefile hedefi eklendi.

### 23.3 TEXT_TO_VOICE v1.1.0 — daha fazla kaliteli API (denendi + eklendi)

| API | Canlı deneme sonucu | Karar |
|---|---|---|
| **Google Cloud TTS** (WaveNet/Chirp3) | Anahtar gerekiyor; free kota: 1M karakter/ay (WaveNet), TR dili dahil | **EKLENDİ** `googlecloud` (S-tier; TR: tr-TR-Wavenet-A..E) |
| **Deepgram Aura-2** | Anahtar gerekiyor; $200 ücretsiz kredi | **EKLENDİ** `deepgram` (A-tier; EN) |
| StreamElements (kappa/v2/speech — ünlü anahtarsız Polly kapısı) | 6 kez denendi: **401 {"message":"No API key was found"}** — anahtarsız kapı KAPANDI (2026) | BELGELENDİ (kapalı) |
| TikTok TTS (api16-...tiktokv.com) | 404 — uç taşınmış | BELGELENDİ (kapalı) |
| TTSMaker / Luvvoice | Sayfa JS'e bağlı (uç yok); Playwright ile datacenter IP'den Cloudflare engeli | BELGELENDİ (CLI için uygun değil) |
| Argos Translate (yerel çevrimdışı çeviri) | Kurulum multi-GB (torch/CUDA) — sandbox diski yetmedi | belgelendi, eklenmedi |

**Sonuç:** TEXT_TO_VOICE artık **12 motor**: edge, gemini, elevenlabs,
openai (ücretli), **googlecloud (YENİ)**, groq, **deepgram (YENİ)**, ttsmp3,
kokoro, piper, gtranslate, espeak. Python + C++ + Linux + Windows PE32+ hepsi
yeniden derlendi; `--list-voices googlecloud/deepgram` ses listeleri eklendi.

### 23.4 Dil desteği belgelendi

Kullanıcı sorusu "hangi dilleri destekliyor?":
- `a/text_to_voice/LANGUAGES.md` — motor motor tam dil listesi (yeni)
- `a/text_to_voice/edge_table.md` — Edge'in **75 dil / 142 yerel / 315 ses**
  tablosu (canlı listeden üretildi: K/E cinsiyetli ses adları)

### 23.5 Kalite sıralaması (özet — en iyiden kötüsüne)

**Çeviri:** google (S, Chrome motoru, anahtarsız) ≥ deepl (S, anahtarlı
ücretsiz 500k/ay) > mymemory (A-) > libretranslate self-host (B) >
apertium (C).
**TTS (v1.1.0):** edge (S) ≈ gemini (S) ≈ elevenlabs (S) ≈ googlecloud (S)
> groq (A) ≈ deepgram (A) ≈ ttsmp3 (A) > kokoro (A) > piper (A-) >
gtranslate (B+) > espeak (C).

## 24. GODMOD ENGINE v1.0.0 + USERPANEL v1.6.0 — TREND MOTORU GERÇEK VERİYLE (2026-12-06, on yedinci tur)

**Görev:** kullanıcının "bizim YouTube panelindeki algoritma hesaplaması basit ve
temel mi, dürüst ol; güçsüzse en mükemmeli yap; kendin dış göz olarak test et;
olasılık hesapla, algoritmayı test et, güçlendir" isteği.

**Dış göz denetimi** (önce dürüst teşhis): panel v1.5.2'nin "algoritması" =
TF-sayım (IDF'siz) + elle yazılmış duygu sözlükleri. Karne: özetleme B, duygu
C-, trend/tahmin/doğrulama **F** — kanıt: [a/youtube_godmod/DURUST_DENETIM.md](a/youtube_godmod/DURUST_DENETIM.md).

**Yeni motor (sıfır AI/ML):** Theil-Sen eğri + MAD z-skor + Laplace+PAVA
P(top %10) tablosu + iki-snapshot Δviews (kesin ölçüm) + TF-IDF + koordinat
tırmanışı ağırlık öğrenimi + 6 bayraklı işe yaramaz öneri dedektörü.
Python (`a/youtube_godmod`) + C++ (`cpp/youtube_godmod` + panel sekmesi) aynı
matematik başlığını paylaşır (`engine.hpp`).

**Canlı ölçüm (gerçek veri):**
- Tarama: 12 küme × 3 pencere (InnerTube search + `next` zenginleştirme) =
  **535 tekil video**; 13 dk sonra ikinci tarama = **391 örtüşen çift**.
- GERÇEK Δviews örnek: bir Marvel fragmanı **+44.467 izlenme / 0,22 saat ≈
  201 bin izlenme/saat** (ölçüm — tahmin değil).
- Walk-forward doğrulama (skorlar yalnız t1'den, zemin yalnız t2'den):
  skor@t0 ↔ gerçek t0→t1 hızı **Spearman ρ=0,79**; küme içi skor↔izlenme
  **0,779 → 0,821** (2441 değerlendirme ağırlık optimizasyonuyla, loss
  0,2158→0,2001).
- Selftest: Python **20/20**, C++ **17/17** (Theil-Sen geri kazananim, z
  normalizasyonu, PAVA monotonluğu, Δviews, dedektör bayrakları...).

**Test sırasında bulunan ve düzeltilen 3 hata (kendi kendine denetim):**
1. `encode_params` uzunluk öneki ham varint değil alan-varint'i yazıyordu
   (`EgIIAQ==` doğrulamasıyla yakalandı).
2. Theil-Sen yalnız olgun (≥24s) noktalara uydurulunca kesit menzili
   daralıp β sapması 0,75→0,52 çıkabiliyormuş — tüm noktalara uydurma + dx≥0,15
   çift filtresi; toleranslar 30-tohum ölçümüyle (β σ=0,052) kalibre edildi.
3. Backtest'in "yerel minimumdan kaçış tekmesi" kötü loss'u da kabul edip
   en iyi ağırlıkları ezebiliyordu → best_ever ayrı izlenir (Python + C++).

**Sonuç:** panelin algoritma yeteneği F→S-tier (ölçülmüş kanıtla); "%100
tutar" iddiası dürüstçe reddedildi — ölçümler kesin, tahminler kalibre
olasılık + bayrak. Dürüstlük raporu: [a/youtube_godmod/ORNEK_RAPOR.md](a/youtube_godmod/ORNEK_RAPOR.md).

## 25. BROWSER STEALTH — anti-detect tarayıcı: motorlar + parmak izi + WARP zinciri (2026-12-07, on sekizinci tur)

**Soru:** AI ajanı tarayıcıyla (Playwright) site açınca neden anında "bot"
sanılıyor ve bu üç katmanlı sorun (datacenter IP + headless sızıntıları +
kimliksizlik) nasıl kapanır? **Yeni araç:** [Browser_Stealth/stealth_browser.py](Browser_Stealth/stealth_browser.py) — 5 motor (patchright / chrome-DIY / camoufox / nodriver / playwright-baz), Xvfb'de headed gerçek Google Chrome (dpkg -x, root yok), BrowserForge parmak izi (UA sürümü gerçek binary'ye eşitlenir), WARP proxy entegrasyonu + 8 sitelik tespit süiti.

**Canlı sonuç matrisi (Alibaba HK DC IP taban; süit: sannysoft 57 satır,
BotD, BrowserScan, tls.peet.ws JA4, ipwho.is ASN, iphey, pixelscan):**

| Motor | Ağ | Sonuç |
|---|---|---|
| playwright (baz, headless) | direkt | sannysoft FAIL, BotD **headless_chrome**, BrowserScan **Robot**, JA4 ≠ gerçek Chrome |
| playwright + Xvfb headed | direkt | UA düzelir ama webdriver=true kalır |
| patchright + gerçek Chrome + FP | direkt | tarayıcı katmanı TAM temiz (57/57, bot=false, Normal, **JA4 birebir gerçek Chrome**) ama IP DC |
| patchright + gerçek Chrome + FP | WARP | tarayıcı + IP temiz; iphey MX=0 (patchright'ta init script çalışmaz → cores=2/SwiftShader gerçek kalır) |
| chrome (DIY init script'ler) | WARP | cores/RAM/WebGL/plugins yamaları ÇALIŞTI ama **webdriver descriptor override'ının kendisi tespit edildi** (56/57, Robot) |
| **camoufox + WARP** | — | **7/7 TAMAM — iphey MX=100, pixelscan "otomasyon yok", ASN AS13335 tüketici çıkışı** (KAZANAN) |
| nodriver + WARP | — | 5/6 temiz (iphey verdict render etmedi) |

**Keşfedilen 8 tuzak (hepsi araca işlendi):**
1. `headless=True` → UA + appVersion'da `HeadlessChrome`, `userAgentData`
   yok (secure context'te bile) → BotD anında "headless_chrome". Çözüm: Xvfb'de headed.
2. `headless=new` bayrağı bile UA'da `HeadlessChrome` bırakıyor (Chrome 158'de test edildi) — headless'in tedavisi YOK, headed şart.
3. Playwright'ın chromium binary'si gerçek Chrome'tan **1 TLS eklentisi
   farklı** JA4 veriyor (`t13d1516h2_...` vs `t13d1517h2_...`); gerçek Chrome
   .deb'ini `dpkg -x` ile kurmak imzayı birebir yapıyor.
4. BrowserForge UA'sı (156) ile gerçek binary (158) sürüm çelişkisi =
   bot sinyali; araç UA'yı binary sürümüne eşitliyor (brands zaten gerçek).
5. **patchright `add_init_script`'i bilinçli çalıştırmıyor** (CDP sızıntısı
   yok, ama JS parmak izi yaması da yok) — cores/RAM/WebGL yamaları
   gerekiyorsa `--engine chrome` (DIY) veya camoufox.
6. **WebRTC STUN, SOCKS5 proxy'yi bypass ediyor**: HTTP IP'si WARP (104.28.x)
   ama STUN gerçek DC IP'yi (47.57.x) sızdırıyor → "proxy detected". Çözüm:
   `--force-webrtc-ip-handling-policy=disable_non_proxied_udp` (camoufox
   WebRTC IP'yi exit IP'siyle taklit ediyor).
7. Saat dilimi ≠ IP konumu → pixelscan "timezone spoofed"; araç tz'yi çıkış
   IP'sinden çözüyor (`--tz-auto` davranışı varsayılan).
8. **Opera VPN'in kendisi datacenter işaretli** (77.111.x, ip-api
   `hosting=true`); ASN engelini aşan WARP (`hosting=false`, AS13335) —
   Hola residential ama ücretsiz katmanda 407 sıkıyor.

**WARP operasyon notu:** tüneli sık kapat/aç yapmayın — Cloudflare kaynak
IP'ye handshake rate-limit koyuyor (~5 dk+); betik bunu hata mesajında
söylüyor. ip-api.com tarayıcının IPv6 bağlantısına boş JSON dönüyor → araç
ipwho.is kullanıyor.

Derinlemesine saha araştırması + bağımsız benchmark (7 araç / 31 hedef /
651 verdict) + tüm kaynaklar: [Browser_Stealth/GUIDE.md](Browser_Stealth/GUIDE.md).

**Google Search nüansı (aynı turda, canlı):** `google.com/search` WARP'ın
paylaşımlı IP havuzuna "unusual traffic" CAPTCHA'sı koyuyor (camoufox VE
patchright, ikisinde de) — ama **camoufox VPN'siz, Alibaba DC IP'den bile
sonuç sayfasını açıyor** (Firefox TLS imzası Chrome'dan daha az işaretli;
bağımsız benchmark'ın "Firefox TLS Google Search'ü geçti" bulgusuyla
uyumlu). Karar ağacına işlendi: arama → direkt camoufox; Cloudflare-korumalı
→ WARP + motor.

---

## 26. BROWSER STEALTH TUR-2 — başarısız motorlar KURTARILDI + tam matris + Cloudflare challenge (2026-12-07, on dokuzuncu tur)

**Girdi:** 25. turdaki matriste başarısız sayılan motorları (vanilla playwright
1/7, patchright 3/7, nodriver 5/7) "geçer" hale getirme + kullanıcı sorusu:
"sitelere girerkenki cloudflare'yi geçebilecek miyiz?"

### 26.1 Teşhis (canlı, BrowserScan DOM + sinyal propları)
1. **patchright'ın BrowserScan "Robot" sebebi = UA/platform yalanı:**
   `new_context(user_agent=Windows)` UA'yı değiştirir ama `navigator.platform
   "Linux x86_64"` kalır → BrowserScan genel verdict Robot. **Çözüm: CDP
   `Emulation.setUserAgentOverride(platform="Win32", userAgentMetadata=...)`
   — patchright'ta ÇALIŞIYOR (kanıtlandı; Runtime.enable'e dokunmaz).**
2. **patchright `add_init_script` bilinçli çalıştırmıyor; route-fulfill ile
   gömülen script'leri de çalıştırmıyor** (vanilla playwright'te aynı script
   çalışıyor — çift kör test). JS parmak izi yaması = patchright'ta YOK.
3. **nodriver ham CDP'de `Page.addScriptToEvaluateOnNewDocument` Runtime.enable
   GEREKTİRMEZ** → nodriver'a init script + Emulation UA override eklendi
   (nodriver-hard motoru).
4. **Chrome 139+ WebGL için `--enable-unsafe-swiftshader` şart** — yoksa
   `getContext('webgl')` null döner (swiftshader'a rağmen).
5. **WebGL yaması PROTOTYPE'e yapılır** (`window.WebGLRenderingContext
   .prototype.getParameter`) — constructor'a değil; + BrowserForge bazen
   `videoCard.vendor=None` üretir (VM ziyaretçi dağılımı) → geçerli kart
   gelene kadar yeniden üretim (gen_fingerprint_valid).
6. **Turnstile/Captcha demo sayfalarında widget WARP çıkışında render
   edilmiyor** (api.js yüklenir ama iframe gelmez) → Cloudflare riskli
   oturuma çözülebilir challenge sunmuyor.

### 26.2 Yeni araçlar (Browser_Stealth/)
- **stealth_combo.py** — 4 sıkılaştırılmış motor + 19 kombinasyonluk matris
  koşucusu: `playwright-stealth` (baz + TAM DIY stealth JS: native görünümlü
  getter'lar, WebGL/cores/RAM yaması), `patchright-hard` (CDP platform fix),
  `nodriver-hard` (CDP init script), `camoufox`.
- **human_behavior.py** — katman 7: bezier fare + overshoot + mikro titreme
  + ritimli klavye + kaydırma (ghost-cursor/WindMouse fikirlerinin saf
  Python portu; sync + async köprüsü).
- **cf_challenge.py** — Cloudflare challenge savaş aracı: 4 hedef, dile
  bağımsız teşhis (Çince challenge sayfası canlı yakalandı!), insan tık
  çözücüsü + playwright-captcha ClickSolver entegrasyonu (PyPI 0.1.5).

### 26.3 TAM MATRİS (19 kombinasyon × 7 site; Alibaba HK DC taban IP)

| Kombinasyon | Önceki | Şimdi | Kalan fail |
|---|---|---|---|
| playwright (baz) | 1/7 | **1/7** (teyit) | 6 katman da açık |
| playwright-stealth | — | **5/7** | ipwho (DC IP), iphey |
| patchright | 3/7 | **3/7** (teyit) | browserscan, ipwho, iphey, pixelscan |
| **patchright-hard** | — | **5/7** | ipwho, iphey |
| nodriver | 5/7 | **5/7** (teyit) | ipwho, iphey |
| **nodriver-hard** | — | **5/7** | ipwho, iphey |
| camoufox | 6/7 | **6/7** (teyit) | ipwho |
| **playwright-stealth + WARP** | (baz+opera: 2/7) | **6/7** | iphey |
| **playwright-stealth + Hola** | — | **6/7** | iphey |
| **playwright-stealth + Opera** | 2/7 | **6/7** | iphey |
| **patchright-hard + WARP** | (baz+opera: 4/7) | **6/7** | iphey |
| **patchright-hard + Hola** | — | **6/7** | iphey |
| **patchright-hard + Opera** | 4/7 | **6/7** | iphey |
| **nodriver-hard + WARP** | (baz: 5/7) | **6/7** | iphey |
| **nodriver-hard + Hola** | — | **6/7** | iphey |
| **nodriver-hard + Opera** | — | **6/7** | iphey |
| **camoufox + WARP** | 7/7 | **7/7** (teyit) | — |
| **camoufox + Hola** | — | **7/7** | — |
| **camoufox + Opera** | 7/7 | **7/7** (teyit) | — |

**Sonuç: KULLANICININ BAŞARISIZ LİSTESİNİN TAMAMI KURTARILDI:**
- vanilla playwright 1/7 → 6/7 (3 VPN ile)
- patchright+Opera 4/7 → 6/7; playwright+Opera 2/7 → 6/7
- nodriver/camoufox direkt 5-6/7 → +VPN 6-7/7

**Kalan tek fail (iphey) ders:** JS yamalı motorlar (playwright-stealth,
nodriver-hard) iphey'in "masking" analizine takılıyor — JS seviyesi parmak
izi yamasının tavanı bu. C++ seviyesi (camoufox) 7/7'yi tutuyor. patchright-hard
(yama yok, her şey gerçek) iphey'de SwiftShader/cores gerçekliği yüzünden
Unreliable — iphey "gerçek ama VM gibi" profili sevüyor.

### 26.4 Cloudflare challenge (canlı, 2026-12-07 — son batarya)
| Hedef | camoufox+WARP | patchright-hard+WARP | playwright-stealth+WARP |
|---|---|---|---|
| nowsecure.nl (interstitial) | **DİREKT GEÇTİ** | **DİREKT GEÇTİ** | **DİREKT GEÇTİ** |
| scrapingcourse.com (AKTİF managed 403) | **OTO-GEÇTİ (6-12sn)** | ENGEL (tık yetersiz) | ENGEL (widget render edilmedi) |
| 2captcha Turnstile demo | nav hatası (WARP) | **ÇÖZÜLDÜ — TOKEN ALINDI** (bezier tık @ sol-orta) | widget render edilmedi |
| nopecha Turnstile demo | widget render edilmiyor | ENGEL (tık yetersiz) | widget render edilmedi |
| playwright-captcha ClickSolver | iframes not found | iframes not found | — |

**Cevap (kullanıcı sorusu): EVET — Cloudflare'li siteler açılıyor:*
1. **Normal CF koruması:** üç motor da direkt geçti (nowsecure.nl)
2. **Aktif managed challenge:** yalnız **camoufox+WARP** otomatik geçiyor
   (6-12sn) — C++ parmak izi + tüketici ASN kombinasyonu
3. **İnteraktif Turnstile:** patchright-hard + bezier insan tıkı ile **token
   alındı** (2captcha demosunda kanıtlı) — checkbox widget'ın SOL-orta
   noktasındadır, alt-orta DEĞİL (canlı yakalanan tuzak)
4. **Ders:** JS-yamalı oturumlara (playwright-stealth) Cloudflare çözülebilir
   widget bile sunmuyor → **turnstile çözmeye çalışmaktan oturumu temiz tutmak
   üstün strateji**; tık çözücü son çare (cf_challenge.py --solve)

### 26.5 WARP/Opera/Hola IP katmanı (ip-api, canlı)
| VPN | ASN | hosting | proxy | Not |
|---|---|---|---|---|
| WARP | AS13335 Cloudflare | **false** | true | tüketici sınıfı — kazanan |
| Opera | AS205016 HERN Labs | true | true | datacenter işaretli |
| Hola (us/nl/de/gb/fr/tr) | AS20473 Vultr, DO, OVH | true | true | zagent'lar hep bulut VPS |

**Ders:** Opera/Hola ipwho.testinden geçiyor (org adları DC listesinde yok)
ama ip-api `hosting=true` veriyor — gerçek WAF kararı WARP'ın lehine.
**"Fingerprint mi VPN mi?" cevabı: İKİSİ DE — ama ayrı ayrı:** tarayıcı
katmanı tek başına (patchright-hard 5/7) ve IP tek başına (playwright+Opera
2/7) yetmiyor; ikisi birlikte 6-7/7.

## 27. BROWSER STEALTH TUR-3 — iphey'in kalbine iniş: whale/butterfly + WebRTC sızıntısı öldü + 5 yeni araç (2026-12-08, yirminci tur)

**Hedef:** 6/7'lerin tek fail'i iphey'i kırmak + 7/7 şampiyonu sağlamlaştırmak.

**Yöntem: diferansiyel teşhis.** iphey raporu wss://api.iphey.com'dan ŞİFRELİ
akıyor + çekirdek WASM'de (261KB) → tersine mühendislik yerine geçen motorla
(camoufox) satır satır karşılaştırma yapıldı (`iphey_diag.py`).

### Kök teşhisler (tamamı ölçüldü)
1. **WebRTC GERÇEK IP sızdırıyordu** (en kritik): WARP aktifken
   `WebRTC IP: 47.57.232.232` (Alibaba = sandbox'ın gerçek IP'si!). Chrome
   158'de TÜM WebRTC bayrakları ölü (4 kombinasyon test edildi).
2. **Linux font metrikleri**: SVG Computed Style 124.4063 (Windows: 125.0000).
3. **WebGL hash vendor/renderer yamasından etkilenmiyor**: yamalı ve yamasız
   motor AYNI hash (88106e7984aa0e8a) → hash CAPS + render'dan geliyor.
4. **hasCDP=true** (playwright-stealth): vanilla playwright Runtime.enable
   sızıntısı → iphey 'jungle' dedektörü.
5. **Locale/TZ/UA-CH kopuklukları**: en-US ↔ HK IP, TZ=UTC, Architecture boş.

### Yazılan yeni araçlar
- **udpguard.c** (LD_PRELOAD): UDP'yi yutan C yangın duvarı — STUN'a yanıt
  gelmez → srflx candidate yok → WebRTC IP=null (kanıtlandı). `--no-sandbox`
  ister (seccomp çakışması ölçüldü) → varsayılan kapalı, STEALTH_UDPGUARD=1.
- **JS WebRTC candidate filtresi** (stealth_js_v3): uBlock tarzı srflx/relay
  yutma — sandbox açık kalır, kanıt: iphey `WebRTC IP: null`.
- **win_fonts.py**: GERÇEK Windows font evreni (77 dosya/35 aile — corefonts
  + Wine klonları + GitHub LFS'ten gerçek Segoe UI/Calibri/Candara/Consolas/
  Corbel/Constantia/Gadugi; klonlar fonttools'la yeniden adlandırılır;
  FONTCONFIG_FILE beyaz listesiyle Linux fontları tarayıcıdan SİLİNİR).
  Kanıt: SVG Computed Style 125.0000, fc-match tüm Windows adlarını çözüyor.
- **cdp_sidecar.py + patchright-ultra motoru**: patchright'ın JS bloğunu ham
  websocket'le aşan mimari (keşif zinciri: Page.enable ŞART → script kaydı
  dirilir; script yalnız KENDİ navigasyonlarında çalışır → navigasyonu
  sidecar yapar; Runtime.enable YOK → hasCDP=false). document_start'ta
  stealth_js_v3 + tam UA-CH + TZ.
- **stealth_js_v3**: WebGL DERİN profili (NVIDIA D3D11 caps: MAX_TEXTURE
  32768 vs SwiftShader 8192; uzantı listesi fpgen'in gerçek RTX 4090 Windows
  kaydından) + Tor-RFP tarzı tohumlu readback randomizasyonu (tohum
  profilden: ziyaretler arası hash SABİT — cc49d1a146a7c21 iki koşuda aynı)
  + mediaDevices 4 cihaz + SAPI ses listesi + storage.estimate 512GB.
- **Kalıcı profiller** (~/.browser-stealth/profiles/): iphey geçmiş tutuyor —
  GPU/ekran ziyaretten ziyarete değişirse 'inconsistent' basıyor → parmak
  izi profil başına sabitlendi.
- **warp_watchdog.sh**: WARP idle stall'ını otomatik yeniden başlatır.

### Tur-3 matris sonucu (2026-12-08)

| Kombinasyon | ÖNCEKİ | ŞİMDİ | Kalan fail |
|---|---|---|---|
| **camoufox + WARP** | 7/7 | **7/7 (MX 100)** ✓ teyit | — |
| **camoufox + Hola** | 7/7 | **7/7** ✓ | — |
| **camoufox + Opera** | 7/7 | **7/7** ✓ | — |
| patchright-ultra + WARP (YENİ) | — | 6/7 | iphey (whale/butterfly) |
| patchright-hard + WARP | 6/7 | 6/7 | iphey |
| playwright-stealth + WARP | 6/7 | 6/7 | iphey (hasCDP tavanı) |
| nodriver-hard + WARP | 6/7 | 6/7 | iphey |
| nodriver-hard + Hola | 6/7 | 6/7 | iphey |

### Sonuç değerlendirme
- **7/7 üç şampiyon teyidi** (camoufox × 3 VPN) — şampiyon SAĞLAM.
- Chrome motorları 6/7 tavanında: kalan tek fail iphey'in whale/butterfly
  dedektörleri. Kapatılan sızıntılar: WebRTC gerçek IP (EN kritik — VPN'i
  bypass ediyordu), fontlar, GPU caps, locale/TZ/UA-CH, storage, voices,
  media devices, CDP görünürlüğü (ultra'da), profil kararsızlığı.
- **Kalıcı tavan (ölçüldü):** WebGL'in gerçek RENDER imzası SwiftShader'dır;
  JS katmanından değiştirilemez (readback randomizasyonu hash'i stabilize
  eder ama iphey'in C++ seviyesindeki çapraz kontrolüne takılır). Camoufox'un
  C++ katmanı bu yüzden tek 7/7. Chrome motoruyla 7/7 isteyen tek yol: C++
  kaynak yaması (camoufox/BotBrowser/fury sınıfı).

---

## 28. GLM_MANAGER — chat.z.ai HESAP YÖNETİCİSİ (2026-12-17, yirmi beşinci tur)

Araç: [GLM_Manager/glm_manager.py](GLM_Manager/) — tek dosya, sıfır bağımlılık
(stdlib urllib). Uç bilgisi: zai-orchestrator v2.14.1 (C++) + glm-model-switcher
v2 (JS eklenti) dokümanları; her ikisi de aşıldı (aşağıda).

Test: **12 gerçek hesap** (kullanıcının orchestrator `accounts.json` mağazası),
bu sandbox (Alibaba HK datacenter IP), 17.12.2026 13:35–13:55.

### x1 — GİRİŞ / OTOMATİK YENİLEME: 12/12

- İçe aktarma: 12 hesap (token + owui + cookie jar) → `glm_accounts.json`.
- Test anında 6 token DOLMUŞ, 6'sı canlıydı.
- `refresh --all` → **12/12 yeni token** (30 günlük `__Secure-owui_refresh`
  oturumundan; oturum bitişleri Ocak 2027).
- **YENİ KEŞİF — z.ai CSRF koruması:** `POST /api/v1/auths/refresh` başlıksız
  çağrıya `403 {"detail":{"code":"CSRF_HEADER_REQUIRED"}}` döner. Gerekli
  başlık: **`X-WebUI-CSRF: 1`** (chat.z.ai kök HTML'sinin inline
  bootstrap'inden bulundu). zai-orchestrator v2.14.1 (4 Aralık) bunu bilmiyor
  → günümüzde yenileyemez; glm_manager her istekte gönderir → 12/12.
- owui-tek-başına giriş (`login --owui`, token YOK): yeni token basıldı →
  canlı doğrulama (3 sohbet). Sahte owui: düzgün `OTURUM_YOK` (401).
- Otomatik akış: dolmuş token + geçerli owui → `status --live` sessizce
  yenileyip CANLI ✓ bastı; <5 dk marj: "token otomatik yenilendi (esnasına
  98 sn kalmıştı)" — repo konumundan regresyonda da kanıtlandı.

### x2 — SOHBET DÖKÜMÜ: Thought Process + Ran N Commands, kronolojik

- Liste: model rozetleri + `updated_at` sıralı.
- TAM döküm (MVPimgui chat, 35,9 KB): `── Thought Process ──` +
  `── Ran 1 command ──` (aracın adı + JSON argümanı) akış sırasında;
  `--clean` → 13 → 0 düşünce bloğu.
- Büyük sohbet: **151 mesaj → 11,2 MB txt**; `--format md` (33,8 KB);
  `--format json --raw` (21,5 MB).
- Arşiv: 3 sohbet klasöre (4,7 MB dahil) + `_index.json`.
- Arama: `search "Sandbox"` → 2 eşleşme.

### x3 — DOSYALAR: üç ayrı uç, gerçek içerikle

- **taskfiles** (`storage/versions`): MVPimgui chat'inden
  `download_MVPimguiForm_NormalForm.exe` (4,9 MB) bulundu + **birebir
  indirildi** — `file`: `PE32+ executable for MS Windows 6.00 (GUI), x86-64`
  (5.147.136 bayt).
- **wsfiles** (`ls-tree`): bu testin kendi sandbox'ında 2.388 dosya;
  `--download --path hola_re` → 13 dosya **klasör yapısı korunarak** (50,2 KB;
  içerik gerçek).
- **download** (`/files/{id}/content`): 4,8 KB md raporu birebir; PNG eki
  ilk denemede 628 B dosya KAYDI döndü — **soğuk OSS bulgusu**: `/content`
  uzun dokunulmamış dosyada önce JSON kayıt verir. Araca ısınma-retry
  eklendi → 505,3 KB `PNG image data, 1458 x 866` indi.

### x4 — SANDBOX + EFSANE KURTARMA: 35 GÜNLÜK POD DİRİLTİLDİ

- `sandbox list` → sıcak pod'lar 4 hesapta; **öğrenme**: `user-fc` yalnızca
  AYAKTA pod'ları listeler (2 dk önce up'lanan pod soğuyunca listeden düşer).
- `sandbox status` → `Running` + `chat_id` önekli döner (öneksiz gönderim
  kuralı orchestrator ile aynı, kanıtlandı).
- `sandbox history` → gerçek alan adları bulundu (`commit_hash`, `short_hash`,
  `subject`, `committed_at`): 35 gün önceki sohbetin **git geçmişi hâlâ
  sunucuda** (5 commit, 11–24 Kasım).
- **`sandbox recover`** ("Sandbox Geldi Mi_", 35,6 gün önce, pod yok):
  `user-fc` → bağlı değil → `workspaces/up` → **"Workspace already exists
  (existing)"** → `ls-tree` 35 dosya → **34 dosya geri geldi** (109 KB python,
  74 KB zip, worklog'lar; tek kayıp sunucudaki 0 baytlık dosya, düzgün
  atlandı). 2. çalıştırma 35/35.
- **KAPALI KAPI — eski rev içerik:** `files/content` ucunun `rev` parametresi
  YOK SAYILIYOR (sahte `xyz123q` rev bile HEAD içeriğini döndürür; 5 gerçek
  eski hash aynı). Eski sürüm indirme mümkün değil; kurtarma = son commit.
  `--revs` özelliği bu nedenle dürüstçe kaldırıldı.

### Kenar durumları + güvenlik

- Olmayan sohbet → `SOHBET_YOK` (404); olmayan hesap → `HESAP_YOK`; eksik
  `--chat` → `CHAT_GEREKLI`; WAF (405/429/502/503) geri çekilme + yeniden
  deneme kodda.
- Kota (`agent_mode` 8/10 + sıfırlanma) ve `models` (glm-5.4, 5.3-flash, 5.3).
- Mağaza `chmod 600` + `.gitignore`; token'lar hiçbir çıktıda tam yazılmıyor.

---

## 29. GLM_DENETLEYICI_PRO v2.0 — SOHBET DENETİM KALESİ: paket + tek-dosya + döngü-dedektörü (2026-12-23, yirmi altıncı tur)

**Ne:** chat.z.ai sohbet dökümü + teslimat yakalama + denetçi-beyin girdi paketi üreten mekanik kol (`glm_denetci.py` tek dosya / `glm_denetci_pro/` 14 modül paket) + hükmü veren beyin (`skills/GOD_MOD_DENETCI_SKILL.md` v2.0). v1.0'ın kanıtlanmış motoru (token refresh `X-WebUI-CSRF:1`, ağaç+alternatif dal, TIP 1/2, batch 30'luk+tekil yedek, storage tespit/indirme, GitHub tespit/klon) birebir korunup paketleştirildi; tek dosya artık `tools/build_single.py` ile paketten ÜRETİLİR (py_compile + --help + version + sürüm paritesi her derlemede zorunlu).

**v2.0 yenilikleri (hepsi canlı):**
- **DÖNGÜ-DEDEKTÖRÜ:** kullanıcı eko'ları (normalize edilmiş aynı istek ≥2), farklı turlarda tekrarlanan "yaptım/çalışıyor" iddiaları, "sıradaki tur/sonraki adımda" erteleme dili, son görev listesinde AÇIK kalan maddeler, özür yoğunluğu, 429/timeout darbeleri → `LOOP_BULGULARI.md` (her sinyal mesaj numarasıyla kanıtlı). Gerçek sohbet testi (Hesap 9): **27 sinyal — "çalışıyor" iddiası 17 farklı turda, 9 erteleme, 7 özür, 1 kullanıcı eko'su**; beyne F3/F4 girdisi + onarım zorunluluğu.
- **SPARSE-SELECTIVE-INDİRME:** kullanıcı reçetesi (`clone --filter=blob:none --no-checkout` + `sparse-checkout init --cone` + `set <dirs>` + `checkout`) `sparse` alt komutu + `--clone-mode sparse` olarak; git engelliyse codeload zip-carve yedeği (kök şeridi soyulmuş). Canlı: AI_TOOLS'tan SADECE `GLM_Manager` klasörü — 43 dosya.
- **accounts.json ÇOKLU HESAP:** `--accounts ... --account "Hesap 9"` — glm-model-switcher v2 şeması (13 hesap) + toleranslı varyantlar; tokenler asla log'a tam basılmaz (`eyJh...51tw (530 kr)`).
- **ZIP BÜTÜNLÜK + ENVANTER:** inen her zip `testzip`'ten geçer — `TEMİZ (testzip) · 36 dosya · üst: CMakeLists.txt, bin, src` sütunu DOSYA_LISTESI.md'de.
- **DEV-REPO GUARD `--max-repo-mb` (default 512):** 541MB'lik AI_TOOLS + 1431MB'lik reposeninicin klonu ölçümde 500+ sn tıkandı; guard dürüstçe atlayıp sparse reçetesi yazınca uçtan-uca **62,8 sn**'ye indi.
- **GitHub kota dürüstlüğü:** 403 rate-limit "repo yok" SANILMAZ (bu IP anonim kotası 0/60 ölçüldü) — `BELİRSİZ (kota?)` + `GITHUB_TOKEN` reçetesi; `doctor` kota göstergesi basar. Not: v1.0'da "var: HAYIR" olan reposeninicin bugün EVET olduğu yeniden ölçüldü — veri değişimi dürüstçe raporlandı.
- **Alt komutlar:** `sparse` · `list-chats` (id bulma) · `doctor` (python/git/ağ/kota/state/accounts tek tablo) · `version`.

**Canlı uçtan-uca (gerçek hesaplar, `accounts.json`dan):** Hesap 13 — 2 gün bayat token oto-yenilendi (59 dk taze), 32/32 mesaj, 4 repo tespit, WorkSpace_2 + unicorn KLON, 2 dev-repo dürüst atlama, 1719 dosya listesi, 18 döngü sinyali — 62,8 sn. Hesap 9 — 93 düğüm, **pencere kuralı: son 50/88**, 1119 dosya tespit, `--filter aegis` 24 seçici indirme, **19 zip testzip TEMİZ / 0 BOZUK** — 65,1 sn. **34/34 offline ünite test** (redaksiyon/JWT/ağaç/pencere/TIP/loop/repo-regex/zip-carve stub/accounts şemaları/build sökümü). Kanıt klasörü: `GLM_Denetleyici_PRO/results/canli_test_2026-12-23/` (sohbet metinleri gizlilik gereği HARİÇ — yalnız mekanik envanterler); kanıt tablosu: `GLM_Denetleyici_PRO/TEST_KANITLARI.md`.
