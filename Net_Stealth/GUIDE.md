# GUIDE — Bot Tespidi Karşıtı Açık Kaynak Rehberi

Bu rehber, bir AI ajanının bot filtrelerini aşması için **doğrulanmış** açık
kaynak projeleri kategori kategori listeler. Tüm repolar GitHub API ile
doğrulandı (2026-11-30 itibarıyla; yıldızlar yaklaşık).

> Önce şu üç gerçek: (1) bot tespiti 3 katmandır — başlıklar, TLS imzası,
> IP/ASN; (2) TLS başlıkları düzeltir ama datacenter IP'yi düzeltmez;
> (3) en güçlü açık kaynak kombinasyonu: **curl_cffi (istekler) +
> camoufox/patchright (gerçek tıklama gerektiren siteler) + WARP/wgcf (IP)**.

## 1) TLS / HTTP istemci taklidi (istek katmanı)

| Proje | Yıldız | Ne için |
|---|---|---|
| [curl_cffi](https://github.com/lexiforest/curl_cffi) | ~6.9k | Python'da curl-impersonate: Chrome/Firefox/Safari TLS+HTTP2 birebir. **Bu repodaki `stealth_get.py`'nin motoru.** (Not: `yifeikong/curl_cffi` bu repoya taşındı) |
| [tls-client](https://github.com/bogdanfinn/tls-client) | ~2k | Go'da seçilebilir TLS parmak izi; HTTP API üzerinden başka dilden de kullanılır |
| [Python-Tls-Client](https://github.com/FlorianREGAZ/Python-Tls-Client) | ~0.8k | tls-client'ın sürdürülen Python sarmalayıcısı (orijinal FlorianREG silindi) |
| [hrequests](https://github.com/daijro/hrequests) | ~1k | requests benzeri API + taklit + tarayıcı yedeği (yavaşlıyor) |
| [curl-impersonate](https://github.com/lwthiker/curl-impersonate) | ~7.3k | curl_cffi'nin altındaki özel curl derlemesi (yukarı akış dondu; lexiforest fork'u sürdürüyor) |

## 2) Tarayıcı kimliği / parmak izi üretimi

| Proje | Yıldız | Ne için |
|---|---|---|
| [browserforge](https://github.com/daijro/browserforge) | ~1.3k | Gerçek veriden eğitilmiş başlık + parmak izi üreticisi. **`identity.py`'nin ilham kaynağı** (bizimki sıfır bağımlılık + canlı sürüm çekimiyle) |
| [apify/header-generator](https://github.com/apify/header-generator) | ~73 | Node: gerçekçi başlık sırası/değerleri (Crawlee'in kullandığı) |
| [fake-useragent](https://github.com/fake-useragent/fake-useragent) | ~4k | Basit UA havuzu — **arşivlendi**; browserforge'a geçin |
| [fingerprintjs](https://github.com/fingerprintjs/fingerprintjs) | ~29k | Tespit tarafı: kendi gizlenmenizi buna karşı test edin |

## 3) Anti-tespit tarayıcı otomasyonu (JS/captcha gerektiren siteler)

| Proje | Yıldız | Ne için |
|---|---|---|
| [camoufox](https://github.com/daijro/camoufox) | ~14k | Yamanmış Firefox, C seviyesinde sahte parmak izi + Playwright bağları. En güçlü açık kaynak seçim |
| [SeleniumBase (UC Mode)](https://github.com/seleniumbase/SeleniumBase) | ~13.3k | UC Mode ile tespit edilmeyen Chrome; aktif bakımda |
| [undetected-chromedriver](https://github.com/ultrafunkamsterdam/undetected-chromedriver) | ~12.9k | Klasik; yazar artık `nodriver`'a odaklı |
| [nodriver](https://github.com/ultrafunkamsterdam/nodriver) | ~5k | UC yazarının selenium'suz, async halefi (CDP üzerinden) |
| [patchright](https://github.com/Kaliiiiiiiiii-Vinyzu/patchright) | ~5.3k | Playwright'ın kaynak seviyesinde yamalı, tespit edilmeyen fork'u; aktif |
| [botasaurus](https://github.com/omkarcloud/botasaurus) | ~5.9k | Anti-tespit + captcha + proxy hepsi içinde kazıyıcı framework |
| [puppeteer-extra](https://github.com/berstend/puppeteer-extra) | ~7.4k | JS tarafının klasik stealth eklenti sistemi |
| [CloakBrowser](https://github.com/CloakHQ/CloakBrowser) | ~35k | Stealth Chromium, Playwright yerine geçer |
| [playwright_stealth](https://github.com/AtuboDad/playwright_stealth) | ~1k | Python klasik stealth — dondu; patchright kullanın |

## 4) Scraper framework'leri (anti-tespit dahil)

| Proje | Yıldız | Ne için |
|---|---|---|
| [Scrapling](https://github.com/D4Vinci/Scrapling) | ~107k | Stealth-önce kazıma: engellenince otomatik curl_cffi/camoufox ile yeniden dener |
| [FlareSolverr](https://github.com/FlareSolverr/FlareSolverr) | ~16k | Proxy sunucu olarak çalışan Cloudflare çözen proxy |
| [crawlee](https://github.com/apify/crawlee) | ~27k | Parmak izi + proxy rotasyonu dahil kazıma framework'ü |

## 5) IP / VPN / proxy katmanı

| Proje | Yıldız | Ne için |
|---|---|---|
| [wgcf](https://github.com/ViRb3/wgcf) | ~8.9k | Cloudflare WARP hesabını WireGuard profilin çevirir — **bedava, sınırsız, ASN'si Cloudflare** |
| [wireproxy](https://github.com/windtf/wireproxy) | ~5.9k | WireGuard yapılandırmasını **yerel SOCKS5 proxy'sine** çevirir (root yok! sandbox'a uygun) |
| [gluetun](https://github.com/passteque/gluetun) | ~16k | Docker'da 40+ VPN sağlayıcı (Windscribe dahil) — programatik IP rotasyonu |
| [proton-vpn-cli](https://github.com/ProtonVPN/proton-vpn-cli) | ~0.3k | ProtonVPN resmi Linux CLI (bedava katman var) |
| [monosans/proxy-list](https://github.com/monosans/proxy-list) | ~1.6k | Saatlik yeniden test edilen bedava proxy listeleri |
| [proxifly/free-proxy-list](https://github.com/proxifly/free-proxy-list) | ~7.1k | 5 dakikada bir güncellenen liste |
| [TheSpeedX/PROXY-List](https://github.com/TheSpeedX/PROXY-List) | ~5.9k | Günlük derin liste |

Ayrıntılı kurulum ve gerçekçi değerlendirme: [`../Net_VPN/VPN_GUIDE.md`](../Net_VPN/VPN_GUIDE.md)

## Seçim tablosu (duruma göre)

| Durum | Öneri |
|---|---|
| Basit istek, engel yok | urllib/requests yeterli |
| 403/captcha | `stealth_get.py` (curl_cffi) — başlık+TLS katmanı |
| 403 sürüyor | + `--proxy` (WARP/wireproxy veya residential) |
| JS/captcha şart | camoufox veya patchright (gerçek tarayıcı) |
| Kazıma framework'ü isteniyor | Scrapling (Python) veya botasaurus |
| Hacimli/üretim | gluetun + residential proxy havuzu |

## Yasal/etik not

Bu araçlar erişim yetkisi olmayan sisteme girmek için değil, yanlış-pozitif
bot filtrelerini aşmak ve kişisel otomasyon içindir. Sitelerin kullanım
koşulları ve hız sınırlarına uyun; bu rehber bir istismar kılavuzu değildir.
