# VPN_GUIDE — Bedava VPN / IP Rotasyonu: Dürüst Rehber

Bu rehber bir AI ajanının / sunucunun datacenter IP'sinden kurtulması için
gerçekçi yolları listeler. Tüm bilgiler 2026-11-30 civarı canlı
doğrulamalara dayanır; abartılı vaat yok.

## İçindekiler

1. [Önce teşhis](#1-önce-teşhis)
2. [1. tercih: Cloudflare WARP — artık ARAÇ: warp_vpn.py](#2-1-tercih-cloudflare-warp--artık-araç-warp_vpnpy)
3. [Araştırılan diğer sağlayıcılar (adaylar)](#3-arastırılan-diger-sağlayıcılar)
4. [ProtonVPN bedava katmanı](#4-protonvpn-bedava-katmanı)
5. [Bedava proxy listeleri](#5-bedava-proxy-listeleri)
6. [Gluetun (Docker'da VPN)](#6-gluetun-dockerda-vpn)
7. [Kaçınılacaklar: Hola VPN İSTEMCİSİ, "bedava sınırsız VPN" siteleri](#7-kaçınılacaklar)
8. [Gerçekçi karşılaştırma tablosu](#8-gerçekçi-karşılaştırma)

## 1) Önce teşhis

```bash
python3 ip_check.py        # datacenter mı? hangi ASN?
```

- Çıktı **RESIDENTIAL** ise VPN'e gerek yok; sorun başlıklarda/TLS'tedir
  (`../Net_Stealth`).
- **DATACENTER** ise aşağıdaki yollardan birine geçin.

## 2) 1. tercih: Cloudflare WARP — artık ARAÇ: `warp_vpn.py`

**Neden en iyi bedava seçenek:** resmî, sınırsız trafik, hızlı; çıkış ASN'si
Cloudflare'dir (AS13335). AWS/Azure/GCP "hosting" ASN'leri gibi otomatik
engellenmez — YouTube da dahil birçok servis WARP çıkışlarına izin verir
(**canlı kanıtlandı**: 65 dil + 4,5 saatlik transkript, TEST_RESULTS bölüm 8).
ip-api, WARP çıkışında `hosting=FALSE` der (Opera/Hola DC çıkışlarının aksine).

**Eskiden:** wgcf register + wgcf generate + wireproxy elle kurulumu.
**Şimdi:** tek araç hepsini yapar — kayıt saf Python (X25519 araç içinde,
RFC 7748 test vektörleriyle doğrulanmış), wireproxy binary'sini resmî GitHub
release'inden **sha256 doğrulamasıyla kendisi indirir**, tüneli başlatır,
el sıkışmayı proba trafiğiyle tetikler, takılırsa endpoint rotasyonu yapar:

```bash
python3 warp_vpn.py register              # anonim WARP hesabı (1 sn)
python3 warp_vpn.py serve 1080 &          # lokal SOCKS5 — wireproxy'yi de indirir
# tüm AI_TOOLS araçlarında:
python3 ip_check.py --proxy socks5://127.0.0.1:1080
python3 stealth_get.py URL --proxy socks5://127.0.0.1:1080
python3 youtube_transcript.py VIDEO --proxy socks5://127.0.0.1:1080
```

- Kendi binary'ni istersen: `python3 warp_vpn.py install`
- wg-quick profili de üretilir: `python3 warp_vpn.py config`
- wireproxy: https://github.com/pufferffish/wireproxy (tek binary, ISC
  lisansı, userspace WireGuard — root/TUN gerektirmez)
- Protokol kaynağı: Android 1.1.1.1 uygulamasının kayıt API'si
  (`api.cloudflareclient.com/v0a5641/reg`; wgcf açık kaynağından çözüldü)
- Bilinen sınır: WARP çıkışı **ülke seçilmez** (en yakın PoP); ülke seçimi
  için `hola_vpn.py` (47 ülke, geo-test).

## 3) Araştırılan diğer sağlayıcılar

Opera/Hola tarzı "istemci kurmadan uç nokta" avında 2026-12-01'de taranan
adaylar (kaynaklar doğrulandı; ayrıntı TEST_RESULTS bölüm 8):

| Sağlayıcı | Uç noktadan kullanılabilir mi? | Not |
|---|---|---|
| **Cloudflare WARP** | **EVET — `warp_vpn.py` (yukarıda)** | sınırsız, üyeliksiz, YouTube kanıtlı |
| **Psiphon** (Psiphon-Labs/psiphon-tunnel-core, açık kaynak) | KISMEN | resmî release'lerde Linux console client BINARY YOK (yalnızca Android/iOS kütüphane zip'leri) → Go'dan derleme gerekir. Derlenirse güçlü aday: üyeliksiz, root/TUN istemez, lokal SOCKS5+HTTP proxy |
| **Tor** | EVET ama | `tor` binary gerekir; çıkış IP'leri her yerde işaretli — YouTube innertube'u Tor çıkışlarına izin vermez; anonim tarama için iyi |
| **Urban VPN** | Hayır (şimdilik) | Hola tarzı P2P; uç noktaları belgelenmemiş; P2P modeli = Hola'nın risk sınıfı |
| **Browsec** | Araştırılmadı | extension tabanlı; uç noktaları belgesiz — ayrı bir RE turu ister |
| **ProtonVPN bedava** | Hesap + root/TUN | resmî CLI var; 5-6 sunucu, sınırsız ama yavaş |
| **Windscribe bedava** (10GB/ay) | Hesap + gluetun | Docker'da 40+ sağlayıcı → SOCKS5/HTTP; sunucu sahibi için temiz yol |
| **VPN Gate** (`vpngate.py`) | Liste/config EVET; bağlantı root+TUN | `.ovpn` üretimi kanıtlı; kendi makinende |
| Bedava "sınırsız VPN" siteleri | Hayır | trafiği satan MITM proxy'ler — kaçının |

## 4) ProtonVPN bedava katmanı

- Resmî Linux CLI: https://github.com/ProtonVPN/proton-vpn-cli (aktif bakımda)
- Bedava: 5-6 sunucu (NL/US/JP...), sınırsız trafik, hız kısıtlı.
- Topluluk CLI'si (`Rafficer/linux-cli-community`) **arşivlendi** — resmî
  CLI kullanın.
- root gerektirir (TUN); sandbox'ta değil, kendi Linux makinenizde.

## 5) Bedava proxy listeleri

```bash
python3 proxy_test.py --list        # kaynaklar
python3 proxy_test.py --download p.txt --file p.txt --top 10
```

- Saatlik/günlük yeniden test edilen listeler: `monosans/proxy-list`,
  `proxifly/free-proxy-list`, `TheSpeedX/PROXY-List`.
- **Gerçekçi beklenti:** 2026-12'de Alibaba DC IP'den 300 proxy test edildi,
  YouTube innertube'u geçen 0. Bedava proxy'ler hızlı ölür, çoğu datacenter
  çıkışlıdır, kimlik avı yapanları da vardır (HTTPS trafiğine giremez ama
  HTTP'i koklayabilir).
- **Kural:** (a) yalnızca HTTPS hedeflerde kullan, (b) kullanmadan önce
  mutlaka `proxy_test.py` ile test et, (c) hassas veri taşıma.

## 6) Gluetun (Docker'da VPN)

https://github.com/qdm12/gluetun (~16k yıldız) — 40+ sağlayıcı
(Windscribe, ProtonVPN, Mullvad, ...) tek Docker konteynerinde; içinde
SOCKS5/HTTP proxy sunar. Programatik IP rotasyonu (rotasyon = konteyner
yeniden başlat) için standart çözüm; **hesap gerekir** (Windscribe'in bedava
10GB/ay katmanı dahil). Windscribe'in resmî CLI'si yoktur; betikle
kullanılacak VPN'in cevabı gluetun'dur.

## 7) Kaçınılacaklar

| Şey | Neden kaçınılmalı |
|---|---|
| **Hola VPN (İSTEMCİSİNİ KURMAK)** | P2P modeli: cihazınızın IP'si başkalarına çıkış olarak satılır (sizi botnet parçası yapar). Üstelik Şubat-Mart 2026'da Hola'nın kendi update/zagent zinciri ele geçirilip kullanıcılara cryptominer dağıtıldı (resmî itiraf). **İSTEMCİ KURMADAN uç nokta kullanımı için: `hola_vpn.py`** — P2P havuzuna IP vermez, sadece tüketir; 47 ülke seçilebilir datacenter çıkışı (~3 Mbps). |
| **Opera "VPN" (tarayıcı)** | Tarayıcı içi proxy'dir; tarayıcı kurmadan betiklerinize SOCKS5/HTTP proxy veremezsiniz... **AMA ağın kendisi betiklenebilir: `opera_vpn.py`** (üyeliksiz, rootsuz, sandbox'ta bile; YouTube EU/AM çıkışlarıyla geçiyor). |
| "sınırsız bedava VPN" siteleri / eklentiler | Çoğu trafiğinizi satan MITM proxy'dir. Açık kaynak olmayan hiçbirine güvenmeyin. |
| Bedava proxy + giriş/şifre | HTTPS dışına çıkamaz ama HTTP trafiğinizi okuyabilir/çarpıtabilir. |

## 8) Gerçekçi karşılaştırma

| Yol | Bedava | Hız | Engelleri aşar mı? | Root | Betik dostu |
|---|---|---|---|---|---|
| **warp_vpn.py (Cloudflare WARP)** | ✅ sınırsız | iyi | **YouTube dahil (canlı: 65 dil + 4,5 saat transkript)** | ❌ | ✅ SOCKS5 |
| **opera_vpn.py (Opera ağı)** | ✅ sınırsız | orta | **YouTube: EU/AM geçiyor (canlı)** | ❌ | ✅ HTTP serve |
| **hola_vpn.py (Hola ağı)** | ✅ sınırsız | ~3 Mbps (trial) | geo-test: 47 ülke; YouTube: DC çıkışta reset | ❌ | ✅ HTTP serve |
| ProtonVPN bedava | ✅ (5 sunucu) | orta | çoğu | ✅ TUN | CLI ile |
| Windscribe + gluetun | 10GB/ay | iyi | çoğu | Docker | ✅ SOCKS5/HTTP |
| Bedava proxy listeleri | ✅ | kötü-orta | nadiren (~1/1400) | ❌ | ✅ (test ederek) |
| Residential proxy (satın) | ❌ | iyi | en iyisi | ❌ | ✅ |

**Altın kural:** datacenter IP'den YouTube'a ulaşmanın bedava yolları:
1. **warp_vpn.py serve** (sınırsız, Cloudflare çıkışı — en güçlüsü),
2. **opera_vpn.py serve EU/AM** (hiç indirme gerektirmez),
3. iyi görünümlü bedava proxy (isabet ~1/1400).
Ülke seçilebilir geo/IP testi için: **hola_vpn.py** (47 ülke, kurulmaz).
