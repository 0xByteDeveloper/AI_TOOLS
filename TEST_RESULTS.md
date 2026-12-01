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
