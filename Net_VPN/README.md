# Net_VPN

IP/ASN teşhisi, proxy testi ve **bedava VPN bağlantısı** — "bot sanılıyoruz çünkü IP datacenter" probleminin çözüm merkezi.

## Dosyalar

| Dosya | Ne yapar |
|---|---|
| **`opera_vpn.py`** | **Opera VPN (SurfEasy) istemcisi — üyeliksiz, rootsuz, TUN'suz bedava VPN!** `register` → `check` → `serve` (lokal proxy: her araca takılır) |
| **`hola_vpn.py`** | **Hola VPN istemcisi — HOLA KURULMAZ, uç noktalarıyla doğrudan!** 47 ülke seçilebilir zagent çıkışı; `init` → `check` → `curl` → `serve`; API ban'ı varsa `--bootstrap opera` | 
| `ip_check.py` | IP / ASN / kuruluş / datacenter-proxy-mobil sınıflandırması (ip-api.com + ipwho.is yedeği) |
| `proxy_test.py` | Proxy listelerini paralel test eder: erişim + çıkış IP + ülke + DC işareti + gecikme |
| `vpngate.py` | VPN Gate: bedava .ovpn sunucu listesi + config üretici (bağlantı root/TUN ister) |
| `VPN_GUIDE.md` | Bedava VPN/proxy dünyasının dürüst rehberi: WARP+wgcf, wireproxy, ProtonVPN, Hola uyarısı |
| `SKILL.md` | AI ajan talimatı |

## Hızlı kullanım

```bash
# 1) BEDAVA VPN (Opera ağı) — kurulum yok, hesap yok:
pip install requests
python3 opera_vpn.py register              # anonim kayıt (~1 sn)
python3 opera_vpn.py check --all-regions   # VPNsiz vs EU/AM/AS karşılaştırması
python3 opera_vpn.py serve 18080 EU &      # LOKAL PROXY aç
curl -x http://127.0.0.1:18080 https://ipinfo.io/json   # artık her araçta

# 1b) BEDAVA VPN (Hola ağı, 47 ÜLKE SEÇİMİ — kurulmaz!):
pip install curl_cffi
python3 hola_vpn.py init --cc us           # oturum + zagent listesi
python3 hola_vpn.py countries               # 47 ülke
python3 hola_vpn.py check --cc us,nl,jp     # taban IP vs çıkış doğrulaması
python3 hola_vpn.py serve 18086 us &        # lokal proxy (US çıkış)
curl -x http://127.0.0.1:18086 https://ipinfo.io/json
# API "blocked: true" derse (datacenter ASN ban):
python3 hola_vpn.py init --cc us -b opera  # opera_vpn.py üzerinden bootstrap

# 2) Teşhis:
python3 ip_check.py                          # nerden çıkıyoruz? DC mi?
python3 ip_check.py --proxy socks5://127.0.0.1:1080   # proxy arkasından görünüm

# 3) Proxy listeleri:
python3 proxy_test.py --file proxies.txt --top 10
python3 proxy_test.py --download p.txt --file p.txt

# 4) Gerçek VPN (root + TUN gerekir):
python3 vpngate.py list --top 10
python3 vpngate.py get-config --index 1 --out vpn.ovpn
```

## Örnek çıktı

```
=== IP / ÇIKIŞ GÖRÜNÜMÜ ===
IP        : 47.57.232.232
Konum     : Hong Kong / Hong Kong  (HK)
ASN       : AS45102 Alibaba (US) Technology Co., Ltd.
Datacenter: EVET
SONUÇ: DATACENTER (risk: yüksek)
```

```
=== ÇALIŞANLAR: 1/1 (gecikmeye göre) ===
  #     ms  PROXY                     ÇIKIŞ IP         ÜLKE  TİP
  1     83  http://127.0.0.1:8790     47.57.232.232   Hong  DC
```

```
=============== WHAT IS MY IP — KARŞILAŞTIRMA ===============
servis          VPNsiz (gerçek IP)                Opera EU ...
ipinfo.io       47.57.242.119 (HK)                77.111.247.32 (NL)
ip-api.com      47.57.232.232 (HK)                77.111.247.32 (SE)
ipwho.is        8.212.10.159 (HK)                 2001:67c:2660:... (SE)
SONUÇ         : TÜM BÖLGELERDE IP DEĞİŞTİ ✔
```

## Testler

- `hola_vpn.py` canlı (2026-12-01, Alibaba HK DC IP): **protocol birebir
  çözüldü** (background_init + zgettunnels + zagent CONNECT; login
  `user-uuid-...-is_prem-0`, şifre `agent_key`, portlar 22222/22225).
  `check --cc us,nl,jp` → **3/3 ÜLKE DOĞRULANDI** (HK taban → US-Clifton /
  NL-Amsterdam / JP-Ebara; hepsi MATCH). `countries` → 47 ülke. Dikkat
  edilenler: (1) API datacenter ASN'lere temp ban atıyor (~30 dk) →
  `--bootstrap opera` veya bekle; (2) peer portları (P2P residential)
  ücretsiz oturumlara 407; (3) kötü itibarlı IP'den (ücretsiz paylaşımlı
  proxy) oluşturulan oturumla zagent'a direkt bağlanmak "407 suspicious"
  yiyor — temiz IP ile oturum aç, aynı IP ile bağlan.
- `opera_vpn.py` canlı (2026-12-01, Alibaba HK DC IP): anonim kayıt ilk
  denemede OK; 3 bölge (EU/AM/AS) keşfedildi; **YouTube VPNsizken tam
  LOGIN_REQUIRED bloklu iken Opera EU (Amsterdam) ve AM (ABD) üzerinden TR
  çevirili transcript TAM ÇEKİLDİ** (2636 kelime; kanıt:
  `../download/youtube_transcript_OPERA_VPN_EU_TR.txt`). AS (Singapur)
  YouTube'da bağlantı resetliyor — YouTube işi EU/AM ile yapın.
  Protokol notu: iç TLS Python'da çift-SSLSocket sarımı güvenilmez →
  MemoryBIO (wrap_bio) ile elle sıkışma yapılır (`_tls_handshake_bio`).
- `ip_check.py` canlı: Alibaba DC IP doğru teşhis; `--proxy` yolu canlı;
  socks hatası düzgün hata mesajı.
- `proxy_test.py`: canlı mini-proxy ile başarı yolu (1/1, çıkış IP + DC
  sınıflandırma), sahte proxy'lerde hata dağılımı, `--json`.
- `vpngate.py` canlı (2026-12-01): VPN Gate API datacenter IP'ye HTML engel
  sayfası döndü; **`--proxy` bootstrap ile 91 sunuculuk CSV geldi** (44 JP,
  21 KR...), `get-config` 10 KB gerçek `.ovpn` üretti (`proto tcp 443`);
  `connect` sandbox'ta root/TUN/binary eksikliğiyle net teşhis koydu.
- **DÜZELTME (2026-12-01):** önceki "300 bedava proxy'den 0'ı YouTube'ü
  geçti" bulgusu hatalı testten geliyordu (eski innertube clientVersion ile
  her yerde HTTP 400). Güncel istemcilerle yapılan yeni testte 1419
  örneklemden 360'ı ayakta çıktı ve 1 TANESI YouTube'ü geçti. Tam rapor:
  [`../TEST_RESULTS.md`](../TEST_RESULTS.md).

## Ayrıca

- Engeli teşhis etmenin bütünü için: `../Net_Stealth/stealth_get.py --check`
- Kurulum rehberi: [`VPN_GUIDE.md`](VPN_GUIDE.md)
