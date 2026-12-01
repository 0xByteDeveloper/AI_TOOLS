# SKILL — Net_VPN: IP/VPN/Proxy Aracı (AI Ajan Talimatı)

Bu dosya, bir AI ajanına "IP'miz engellendi / datacenter IP'den çıkıyoruz"
problemini nasıl teşhis edip çözeceğini öğretir. Araçlar sıfırdan
kodlanmaz; bu skill uygulanır.

| Özellik | Değer |
|---|---|
| IP teşhisi | `ip_check.py` (tek dosya) |
| Proxy testi | `proxy_test.py` (tek dosya) |
| Bedava VPN sunucuları | `vpngate.py` (tek dosya) — VPN Gate API: list / get-config / connect |
| Bağımlılık | **Yok** (socks proxy için curl; bağlanmak için openvpn) |
| İndirme (ham) | https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/Net_VPN/ip_check.py · .../Net_VPN/proxy_test.py · .../Net_VPN/vpngate.py |
| Depo | https://github.com/0xByteDeveloper/AI_TOOLS/tree/main/Net_VPN |
| Rehber | [`VPN_GUIDE.md`](VPN_GUIDE.md) — bedava VPN'ler, WARP/wgcf kurulumu, gerçekçi değerlendirme |

## 1) Kurulum

```bash
B=https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/Net_VPN
curl -fsSL -o ip_check.py   $B/ip_check.py
curl -fsSL -o proxy_test.py $B/proxy_test.py
curl -fsSL -o vpngate.py     $B/vpngate.py
python3 ip_check.py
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
  yok, openvpn binary yok. Bu ortamlarda IP değişimi = proxy (yukarıda).

## 3) Bot engeli genel aksiyon planı (çok sık gerekir)

```text
1. python3 stealth_get.py --check        (Net_Stealth) → hangi katman ele veriyor?
2. IP datacenter ise:
   a) Kullanıcı proxy veriyorsa → tüm araçlarda --proxy kullan
   b) Kullanıcı WARP/wireproxy kuruluysa → --proxy socks5://127.0.0.1:1080
      (kurulum: VPN_GUIDE.md — wgcf + wireproxy, bedava)
   c) Hiçbiri yoksa → kullanıcıya VPN_GUIDE.md'den kurulum önerebilirsin
3. IP temiz ama 403 alınıyorsa → Net_Stealth (başlık/TLS katmanı)
```

## 4) Doğrulanmış gerçekler (ajan bunları ezberlesin)

- **Canlı test (2026-12-01, Alibaba DC IP; tam rapor: ../TEST_RESULTS.md):**
  YouTube innertube istemcilerinin TÜMÜ `LOGIN_REQUIRED` döndü. Bedava
  proxy örnekleminden (1419) 360'ı ayakta kaldı ve **1 tanesi YouTube'ü geçti**
  (FR, AS5065, datacenter olmayan IP) → `youtube_transcript.py --proxy ...`
  ile 65 dil altyazı çekildi. DİKKAT: önceki '0/300 geçti' bulgusu hatalı
  testten geliyordu (eski innertube clientVersion → her yerde HTTP 400);
  testler her zaman GÜNCEL istemci parametreleriyle yapılmalı.
- Bedava proxy ile YouTube MÜMKÜN ama isabet oranı çok düşük (~1/1400) ve
  kota hızlı dolar (timedtext 429). Ciddi kullanım için: WARP (wgcf) veya
  residential proxy.
- **Hola VPN KULLANMA:** P2P modeli — cihazınızın IP'si başkalarına çıkış
  olarak satılır; güvenlik riski (botnet davaları). VPN_GUIDE.md'ye bakın.
- **Opera VPN betiklenemez:** tarayıcı içi proxy'dir; betiklere SOCKS5
  vermez. Alternatif: WARP + wireproxy.
- Bedava proxy'ler saat içinde ölür; kullanmadan önce daima
  `proxy_test.py` ile test et.

## 5) Çıkış kodları

`ip_check.py`: 0 başarı, 1 IP bilgisi alınamadı.
`proxy_test.py`: 0 test bitti (çalışan 0 olsa bile), 2 proxy verilmedi.
`vpngate.py`: 0 başarı, 1 ağ/veri hatası, 2 geçersiz argüman, 3 ortam/bağımlılık eksik.

## 6) Ajan davranış kuralları

- "VPN kur" isteklerinde önce `ip_check.py` ile DURUMU doğrula; gereksiz
  kurulum yapma (residential IP'de gerek yok).
- Proxy kimlik bilgilerini loglara/commit'lere yazma; yalnız komutta taşı.
- Bedava proxy ile YouTube gibi sert engelli servisleri zorlamaya çalışma;
  WARP/wireproxy veya kullanıcı proxy'si iste.
- Proxy bulunduktan sonra `ip_check.py --proxy ...` ile ÇIKIŞ TEMİZLİĞİNİ
  doğrula (DC işaretliyse YouTube yine engelleyebilir).
