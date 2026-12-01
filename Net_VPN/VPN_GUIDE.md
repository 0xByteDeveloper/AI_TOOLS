# VPN_GUIDE — Bedava VPN / IP Rotasyonu: Dürüst Rehber

Bu rehber bir AI ajanının / sunucunun datacenter IP'sinden kurtulması için
gerçekçi yolları listeler. Tüm bilgiler 2026-11-30 civarı canlı
doğrulamalara dayanır; abartılı vaat yok.

## İçindekiler

1. [Önce teşhis](#1-önce-teşhis)
2. [1. tercih: Cloudflare WARP + wgcf + wireproxy](#2-1-tercih-cloudflare-warp--wgcf--wireproxy)
3. [ProtonVPN bedava katmanı](#3-protonvpn-bedava-katmanı)
4. [Bedava proxy listeleri](#4-bedava-proxy-listeleri)
5. [Gluetun (Docker'da VPN)](#5-gluetun-dockerda-vpn)
6. [Kaçınılacaklar: Hola VPN, Opera VPN, "bedava sınırsız VPN" siteleri](#6-kaçınılacaklar)
7. [Gerçekçi karşılaştırma tablosu](#7-gerçekçi-karşılaştırma)

## 1) Önce teşhis

```bash
python3 ip_check.py        # datacenter mı? hangi ASN?
```

- Çıktı **RESIDENTIAL** ise VPN'e gerek yok; sorun başlıklarda/TLS'tedir
  (`../Net_Stealth`).
- **DATACENTER** ise aşağıdaki yollardan birine geçin.

## 2) 1. tercih: Cloudflare WARP + wgcf + wireproxy

**Neden en iyi bedava seçenek:** resmî, sınırsız trafik, hızlı; çıkış ASN'si
Cloudflare'dir (AS13335). AWS/Azure/GCP "hosting" ASN'leri gibi otomatik
engellenmez — YouTube da dahil birçok servis WARP çıkışlarına izin verir.

```
wgcf  → WARP hesabını WireGuard yapılandırmasına çevirir (8.9k yıldız)
wireproxy → WireGuard'ı SOCKS5 proxy olarak sunar (root/TUN gerektirmez!)
```

Kurulum (root'suz, sandbox/VPS uyumlu — wireproxy tek binary):

```bash
# 1) wgcf ile WARP kaydı + profil
wgcf register && wgcf generate        # wgcf-profile.conf üretir
# 2) wireproxy: profili yerel SOCKS5'e bağla (root yok, TUN yok)
wireproxy -c wgcf-profile.conf --socks5 127.0.0.1:1080
# 3) tüm AI_TOOLS araçlarında kullan:
python3 ip_check.py --proxy socks5://127.0.0.1:1080
python3 stealth_get.py URL --proxy socks5://127.0.0.1:1080
python3 youtube_transcript.py VIDEO --proxy socks5://127.0.0.1:1080
```

- wgcf: https://github.com/ViRb3/wgcf (Go, tek binary)
- wireproxy: https://github.com/windtf/wireproxy (Go, tek binary)
- Doğrulama: `python3 ip_check.py --proxy socks5://127.0.0.1:1080` →
  kuruluş "Cloudflare" görünmeli.

## 3) ProtonVPN bedava katmanı

- Resmî Linux CLI: https://github.com/ProtonVPN/proton-vpn-cli (aktif bakımda)
- Bedava: 5-6 sunucu (NL/US/JP...), sınırsız trafik, hız kısıtlı.
- Topluluk CLI'si (`Rafficer/linux-cli-community`) **arşivlendi** — resmî
  CLI kullanın.
- root gerektirir (TUN); sandbox'ta değil, kendi Linux makinenizde.

## 4) Bedava proxy listeleri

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

## 5) Gluetun (Docker'da VPN)

https://github.com/passteque/gluetun (~16k yıldız) — 40+ sağlayıcı
(Windscribe, ProtonVPN, Mullvad, ...) tek Docker konteynerinde; içinde
SOCKS5/HTTP proxy sunar. Programatik IP rotasyonu (rotasın = konteyner
yeniden başlat) için standart çözüm; **hesap gerekir** (Windscribe'in bedava
10GB/ay katmanı dahil). Windscribe'in resmî CLI'si yoktur; betikle
kullanılacak VPN'in cevabı gluetun'dur.

## 6) Kaçınılacaklar

| Şey | Neden kaçınılmalı |
|---|---|
| **Hola VPN (İSTEMCİSİNİ KURMAK)** | P2P modeli: cihazınızın IP'si başkalarına çıkış olarak satılır (sizi botnet parçası yapar). Üstelik Şubat-Mart 2026'da Hola'nın kendi update/zagent zinciri ele geçirilip kullanıcılara cryptominer dağıtıldı (resmî itiraf). **İSTEMCİ KURMADAN uç nokta kullanımı için: `hola_vpn.py`** — P2P havuzuna IP vermez, sadece tüketir; 47 ülke seçilebilir datacenter çıkışı (~3 Mbps). |
| **Opera "VPN" (tarayıcı)** | Tarayıcı içi proxy'dir; tarayıcı kurmadan betiklerinize SOCKS5/HTTP proxy veremezsiniz... **AMA ağın kendisi betiklenebilir: `opera_vpn.py`** (üyeliksiz, rootsuz, sandbox'ta bile; YouTube EU/AM çıkışlarıyla geçiyor). |
| "sınırsız bedava VPN" siteleri / eklentiler | Çoğu trafiğinizi satan MITM proxy'dir. Açık kaynak olmayan hiçbirine güvenmeyin. |
| Bedava proxy + giriş/şifre | HTTPS dışına çıkamaz ama HTTP trafiğinizi okuyabilir/çarpıtabilir. |

## 7) Gerçekçi karşılaştırma

| Yol | Bedava | Hız | Engelleri aşar mı? | Root | Betik dostu |
|---|---|---|---|---|---|
| **WARP + wgcf + wireproxy** | ✅ sınırsız | iyi | YouTube dahil çoğu servis | ❌ (wireproxy) | ✅ SOCKS5 |
| **opera_vpn.py (Opera ağı)** | ✅ sınırsız | orta | **YouTube: EU/AM geçiyor (canlı)** | ❌ | ✅ HTTP serve |
| **hola_vpn.py (Hola ağı)** | ✅ sınırsız | ~3 Mbps (trial) | geo-test: 47 ülke; YouTube: DC çıkışta reset | ❌ | ✅ HTTP serve |
| ProtonVPN bedava | ✅ (5 sunucu) | orta | çoğu | ✅ TUN | CLI ile |
| Windscribe + gluetun | 10GB/ay | iyi | çoğu | Docker | ✅ SOCKS5/HTTP |
| Bedava proxy listeleri | ✅ | kötü-orta | nadiren (~1/1400) | ❌ | ✅ (test ederek) |
| Residential proxy (satın) | ❌ | iyi | en iyisi | ❌ | ✅ |

**Altın kural:** datacenter IP'den YouTube'a ulaşmanın bedava yolları: WARP
(rootsuz makinede **opera_vpn.py serve EU/AM** — canlı doğrulandı) veya iyi
görünümlü bedava proxy. Ülke seçilebilir geo/IP testi için: **hola_vpn.py**
(47 ülke, kurulmaz).
