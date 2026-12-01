# SKILL — Net_VPN: IP/VPN/Proxy Aracı (AI Ajan Talimatı)

Bu dosya, bir AI ajanına "IP'miz engellendi / datacenter IP'den çıkıyoruz"
problemini nasıl teşhis edip çözeceğini öğretir. Araçlar sıfırdan
kodlanmaz; bu skill uygulanır.

| Özellik | Değer |
|---|---|
| IP teşhisi | `ip_check.py` (tek dosya) |
| Proxy testi | `proxy_test.py` (tek dosya) |
| **Bedava VPN (kurulum gerekmez!)** | `opera_vpn.py` — Opera VPN (SurfEasy) ağı: üyeliksiz, rootsuz, TUN'suz HTTPS-proxy |
| **Bedava VPN #2 (47 ÜLKE seçimi!)** | `hola_vpn.py` — Hola ağı, HOLA KURULMAZ uç noktalarıyla zagent proxy'lerine bağlanır |
| **Bedava VPN #3 (SINIRSIZ + YouTube)** | `warp_vpn.py` — Cloudflare WARP: saf Python kayıt (X25519 içte) + wireproxy (tek binary, sha256 doğrulamalı otomatik indirme) → lokal SOCKS5 |
| Bedava VPN sunucuları (gerçek VPN) | `vpngate.py` (tek dosya) — VPN Gate API: list / get-config / connect |
| Bağımlılık | `requests` (opera/ip_check); `curl_cffi` (hola bootstrap için önerilir); warp: YOK (curl yeterli) |
| İndirme (ham) | https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/Net_VPN/ip_check.py · .../Net_VPN/opera_vpn.py · .../Net_VPN/hola_vpn.py · .../Net_VPN/warp_vpn.py · .../Net_VPN/proxy_test.py · .../Net_VPN/vpngate.py |
| Depo | https://github.com/0xByteDeveloper/AI_TOOLS/tree/main/Net_VPN |
| Rehber | [`VPN_GUIDE.md`](VPN_GUIDE.md) — bedava VPN'ler, WARP/wgcf kurulumu, gerçekçi değerlendirme |

## 1) Kurulum

```bash
B=https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/Net_VPN
curl -fsSL -o ip_check.py   $B/ip_check.py
curl -fsSL -o opera_vpn.py  $B/opera_vpn.py
curl -fsSL -o hola_vpn.py   $B/hola_vpn.py
curl -fsSL -o warp_vpn.py   $B/warp_vpn.py
curl -fsSL -o proxy_test.py $B/proxy_test.py
curl -fsSL -o vpngate.py     $B/vpngate.py
pip install requests curl_cffi && python3 opera_vpn.py register
python3 opera_vpn.py check --all-regions
python3 hola_vpn.py check --cc us,nl,jp
python3 warp_vpn.py register && python3 warp_vpn.py check
```

## 2) Görev sözlüğü: kullanıcı cümlesi -> komut

### "IP'miz engellenmiş mi? / nerden çıkıyoruz?"

```bash
python3 ip_check.py
# veya: python3 ip_check.py --json
```

Çıktı kararları:

| Sonuç | Anlam | Ajan aksiyonu |
|---|---|---|
| RESIDENTIAL | temiz | engel başka nedendir (başlıklar/TLS → Net_Stealth) |
| DATACENTER | bulut IP'si | proxy/VPN şart → VPN_GUIDE.md |
| PROXY | herkese açık proxy | değiştir (residential/özel) |
| MOBİL | mobil ağ | genelde temiz, hız sınırlı |

### "bu proxyyle nerden çıkıyoruz?"

```bash
python3 ip_check.py --proxy socks5://127.0.0.1:1080
python3 ip_check.py --proxy http://kullanici:sifre@sunucu:8080
```

### "şu proxy listesinde çalışanlar hangileri?"

```bash
python3 proxy_test.py --file proxies.txt --top 10
python3 proxy_test.py http://1.2.3.4:8080 socks5://5.6.7.8:1080
python3 proxy_test.py --download proxies.txt --file proxies.txt   # bedava listeleri indir + test
python3 proxy_test.py --list        # bilinen güncel liste kaynakları
```

Çıktı: gecikmeye göre sıralı tablo — ÇIKIŞ IP, ülke, TİP sütunu:
`DC` (datacenter, bot filtreleri yine engelleyebilir) / `PROXY` (işaretli) /
`temiz` (datacenter değil).

### "bedava VPN bul / .ovpn config indir" (vpngate.py)

```bash
python3 vpngate.py list --top 10                  # en hızlı sunucular
python3 vpngate.py list --country JP --json       # ülke filtresi + JSON
python3 vpngate.py list --proxy http://u:p@h:port # API engellendiyse (bkz. not)
python3 vpngate.py get-config --index 1 --out vpn.ovpn
python3 vpngate.py connect vpn.ovpn               # root + /dev/net/tun gerekir
```

**Canlı doğrulanmış davranış (2026-12-01, Alibaba HK datacenter IP'den):**
- VPN Gate API direkt istekte 636 baytlık HTML engel sayfası döndü
  (datacenter IP'ye kapalı). **--proxy ile istenince tam CSV geldi** (91 sunucu:
  44 JP, 21 KR, ...) → bu "bootstrap" desenini unutma.
- `get-config` 10 KB'lık gerçek .ovpn üretti (`proto tcp`, `remote 219.100.37.1 443`).
- Sandbox/konteynerde `connect` 3 net nedenle reddeder: root yok, /dev/net/tun
  yok, openvpn binary yok. Bu ortamlarda IP değişimi = **opera_vpn.py** (aşağıda)
  veya proxy.

### "bedava VPN'e bağlan" (opera_vpn.py — Opera/SurfEasy ağı, DAHA İYİSİ)

Opera tarayıcısının "VPN"i aslında **kimlik doğrulamalı HTTPS CONNECT proxy ağı**
dır; TUN/root gerekmez, sandbox'ta bile çalışır. Üyelik yok: araç anonim
e-posta ile cihaz kaydı yapar (`register`), opera_creds.json'a kaydeder.

```bash
python3 opera_vpn.py register              # anonim kayıt (1 kez, ~1 sn)
python3 opera_vpn.py geos                  # bölgeler: EU / AM / AS
python3 opera_vpn.py discover EU           # bölge sunucuları (77.111.24x.x)
python3 opera_vpn.py check --all-regions   # VPNsiz vs 3 bölge IP karşılaştırması
python3 opera_vpn.py curl https://ipinfo.io/json EU   # tek istek tünelden
python3 opera_vpn.py serve 18080 EU         # LOKAL PROXY: her araca takılır!
```

**`serve` = herhangi bir aracı Opera VPN'e bağlamanın yolu:**

```bash
python3 opera_vpn.py serve 18080 EU &      # arka planda
# artık tüm --proxy destekleyen araçlarda:
python3 youtube_transcript.py VIDEO_ID --proxy http://127.0.0.1:18080
curl -x http://127.0.0.1:18080 https://ipinfo.io/json
yt-dlp --proxy http://127.0.0.1:18080 URL
```

**Canlı doğrulanmış davranış (2026-12-01, Alibaba HK datacenter IP'den):**
- Kayıt API'si (api2.sec-tunnel.com) datacenter IP'yi ENGELLEMEDİ (ilk denemede OK).
- 3 bölge: EU=Amsterdam (NL/SE çıkış havuzu), AM=ABD, AS=Singapur — hepsi
  AS205016 HERN Labs AB (Opera'nın ASN'i). IP her 3 bölgede de değişti.
- **YouTube (en sert engel): VPNsiz=LOGIN_REQUIRED tam blok iken; Opera EU ve
  AM üzerinden 65 dil altyazı + TR çeviri TAM ÇEKİLDİ** (transcript dosyası
  kanıtlarında). AS (Singapur) YouTube'da bağlantı seviyesinde reset yiyor —
  YouTube işi EU/AM bölgesiyle yap.
- ip-api işaretleri: Opera IP'lerinde de proxy=true, hosting=true →
  "temiz IP" DEĞİL ama YouTube innertube'i YİNE DE geçiyor (ip-api bayrağı
  her şey değildir).
- Sorun giderme: 401 → creds yok/eski → `register` yeniden; TLS hatası →
  `--insecure` deneyebilirsin; AS YouTube resetliyorsa EU/AM kullan.

### "bedava VPN'e bağlan ama ülke seçebileyim" (hola_vpn.py — Hola ağı, 47 ülke)

Hola'nın Windows/extension İSTEMCİSİ KURULMAZ; protokol uç noktaları
(2026-12-01'de canlı çözüldü) doğrudan kullanılır: `background_init` →
`zgettunnels` → zagent CONNECT proxy (şifre = agent_key). Peer portları
(P2P residential) ücretsiz oturumlara 407 — trial/direct portları kullanılır
(araç varsayılanı doğru).

```bash
python3 hola_vpn.py countries                # 47 ülke (ar, at, ..., tr YOK, uk, us...)
python3 hola_vpn.py init --cc us            # oturum + zagent listesi (hola_session.json)
python3 hola_vpn.py check --cc us,nl,jp    # taban IP vs çıkış IP/ülke matrisi
python3 hola_vpn.py curl https://ipinfo.io/json --cc nl
python3 hola_vpn.py serve 18086 de &        # lokal proxy: ALMANYA çıkışı
curl -x http://127.0.0.1:18086 https://ipinfo.io/json
```

**Canlı doğrulanmış davranış (2026-12-01, Alibaba HK datacenter IP):**
- `check --cc us,nl,jp` → **3/3 MATCH**: HK taban → US-Clifton, NL-Amsterdam,
  JP-Ebara (zagent Vultr/DO çıkışları; istenen ülke = alınan ülke).
- `client.hola.org` API'si datacenter ASN'lere **temp ban** atıyor
  (`{"blocked":true,"permanent":false}`, ~30 dk'da kalkıyor) → araç `blocked`
  görünce otomatik `-b opera`'ya yükseltir (opera_vpn.py yanındaysa) veya bekle.
- Kimlik İTİBARI kuralı: oturumu kötü itibarlı bir IP'den (paylaşımlı bedava
  proxy) açıp zagent'a BAŞKA IP'den bağlanmak → `407 Auth Failed suspicious`.
  Çözüm: aynı/temiz IP ile oturum aç (araç: otomatik aynı transport).
- `zgettunnels` rate-limit'li: ülke başına çağrı pahalı — araç oturumu
  `hola_session.json`'a önbellekler, `--pace` (8 sn) ile ülke arası bekler.
- ÇIKIŞLAR DATACENTER (Vultr/DO) — geo testi için ideal; YouTube gibi sert
  engellerde Opera EU/AM (canlı doğrulama: transcript geçiyor) daha iyi.

## 3) Bot engeli genel aksiyon planı (çok sık gerekir)

```text
1. python3 stealth_get.py --check        (Net_Stealth) → hangi katman ele veriyor?
2. IP datacenter ise:
   a) Kullanıcı proxy veriyorsa → tüm araçlarda --proxy kullan
   b) Hiçbir şey yoksa → python3 warp_vpn.py serve 1080 (bedava, SINIRSIZ,
      YouTube dahil; wireproxy binary'sini kendisi indirir) VEYA
      python3 opera_vpn.py serve 18080 EU (hiç indirme gerektirmez)
   c) Tüm araçlarda --proxy socks5://127.0.0.1:1080 kullan
3. IP temiz ama 403 alınıyorsa → Net_Stealth (başlık/TLS katmanı)
```

### "bedava + SINIRSIZ VPN (YouTube dahil)" (warp_vpn.py — Cloudflare WARP)

Cloudflare WARP hesabı **Android 1.1.1.1 uygulamasının API'siyle** saf
Python'da açılır (X25519 araç içinde, RFC 7748'e göre doğrulanmış); tünel
için **wireproxy** (userspace WireGuard — root/TUN YOK) kullanılır: resmî
GitHub release'inden sha256 doğrulamasıyla INDERİR (`install` komutu /
`serve` otomatik). Çıkış ASN'si **AS13335 Cloudflare** — "hosting" DC
sınıfı DEĞİL; YouTube dahil çoğu servis WARP çıkışına izin verir.

```bash
python3 warp_vpn.py register              # anonim hesap (hesap/üyelik YOK)
python3 warp_vpn.py account               # hesap türü/kota (canlı API)
python3 warp_vpn.py install               # wireproxy binary (sha256 doğrulanmış)
python3 warp_vpn.py serve 1080            # lokal SOCKS5 (kendi kendine kurar)
python3 warp_vpn.py check                 # taban IP vs WARP çıkışı raporu
python3 warp_vpn.py curl https://ipinfo.io/json   # tek istek tünelden
curl -x socks5h://127.0.0.1:1080 https://youtube.com   # her araçla
```

**Canlı doğrulanmış davranış (2026-12-01, Alibaba HK datacenter IP):**
- Kayıt API'si (`api.cloudflareclient.com`, v0a5641) datacenter IP'den
  İLK DENEMEDE HTTP 200 (Hola'nın aksine ASN banı yok; bootstrap gereksiz).
- El sıkışma **TEMBELDİR**: wireproxy ancak VERİ AKINCA WireGuard el
  sıkışması başlatır. Araç bunu bilir: SOCKS5 probası yollar, el sıkışmayı
  tetikler, logdan onaylar (1 sn tipik).
- El sıkışma takılırsa (kaynak IP başına hız limiti — sık yeniden başlatma
  sonrası) araç ENDPOINT ROTASYONU yapar: engage:2408 → 162.159.192.1:2408
  → engage:500 → engage:4500. Hepsi takılırsa ~5 dk bekle.
- Çıkış: IPv6 öncelikli (2a09:bac0::/... WARP havuzu) veya IPv4 104.28.x;
  ip-api: `org=Cloudflare WARP, hosting=FALSE` (Opera/Hola çıkışlarının
  aksine "hosting" işaretli değil!).
- **YouTube: 65 dil altyazı + 4 SAAT 34 DAKİKALIK videonun TAM
  transkripti (226 KB, 83 sn'de) çekildi** — tek istisna yok, süre limiti yok.
- Hız: ölçülen ~1-8 MB/s (video indirme için yeterli, geo-test için fazlasıyla).

## 4) Doğrulanmış gerçekler (ajan bunları ezberlesin)

- **Canlı test (2026-12-01, Alibaba DC IP; tam rapor: ../TEST_RESULTS.md):**
  YouTube innertube istemcilerinin TÜMÜ `LOGIN_REQUIRED` döndü. Bedava
  proxy örnekleminden (1419) 360'ı ayakta kaldı ve **1 tanesi YouTube'ü geçti**
  (FR, AS5065, datacenter olmayan IP) → `youtube_transcript.py --proxy ...`
  ile 65 dil altyazı çekildi. DİKKAT: önceki '0/300 geçti' bulgusu hatalı
  testten geliyordu (eski innertube clientVersion → her yerde HTTP 400);
  testler her zaman GÜNCEL istemci parametreleriyle yapılmalı.
- Bedava proxy ile YouTube MÜMKÜN ama isabet oranı çok düşük (~1/1400) ve
  kota hızla dolar (timedtext 429). **Daha iyisi: warp_vpn.py serve**
  (Cloudflare çıkışı, SINIRSIZ, canlı doğrulandı: 4,5 saatlik transkript
  bile tam indi) VEYA **opera_vpn.py serve EU** (hiç indirme gerektirmez,
  YouTube doğrulandı).
- **Hola'YI KURMA, uç noktalarını kullan:** Hola'nın P2P istemcisi cihaz IP'nizi
  başkalarına satışa çıkarır + Şubat-Mart 2026'da kendi update/zagent zinciri
  compromised olup kullanıcılara cryptominer dağıttı (resmi itiraf: hola.org blog,
  2026-05-18). `hola_vpn.py` SADECE TÜKETİCİDİR: P2P havuzuna IP vermez,
  istemci kurmaz. Çıkışları datacenter olduğundan geo-test için idealdir.
- **Opera VPN betiklenemez** ~~~ÇÜRÜTÜLDÜ~~~ → `opera_vpn.py` tam çalışıyor:
  üyeliksiz, rootsuz, sandbox'ta bile; YouTube dahil (bkz. yukarıda).
- Bedava proxy'ler saat içinde ölür; kullanmadan önce daima
  `proxy_test.py` ile test et.

## 5) Çıkış kodları

`ip_check.py`: 0 başarı, 1 IP bilgisi alınamadı.
`proxy_test.py`: 0 test bitti (çalışan 0 olsa bile), 2 proxy verilmedi.
`vpngate.py`: 0 başarı, 1 ağ/veri hatası, 2 geçersiz argüman, 3 ortam/bağımlılık eksik.
`opera_vpn.py`: 0 başarı (check: tüm bölgelerde IP değişti), 1 hata, 2 kullanım hatası.
`hola_vpn.py`: 0 başarı (check: tüm ülkeler MATCH), 1 hata/ban, 2 kullanım hatası.
`warp_vpn.py`: 0 başarı (check: WARP çıkışı doğrulandı), 1 hata (el sıkışma/hepsi
stalled → ~5 dk bekleyip tekrar), 2 kullanım hatası.

## 6) Ajan davranış kuralları

- "VPN kur" isteklerinde önce `ip_check.py` ile DURUMU doğrula; gereksiz
  kurulum yapma (residential IP'de gerek yok).
- Proxy kimlik bilgilerini loglara/commit'lere yazma; yalnız komutta taşı.
- Bedava proxy ile YouTube gibi sert engelli servisleri zorlamaya çalışma;
  WARP/wireproxy veya kullanıcı proxy'si iste.
- Proxy bulunduktan sonra `ip_check.py --proxy ...` ile ÇIKIŞ TEMİZLİĞİNİ
  doğrula (DC işaretliyse YouTube yine engelleyebilir).
