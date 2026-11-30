# Net_Stealth

"Bota benzemeyen" HTTP istekleri: tutarlı tarayıcı kimliği + TLS parmak izi
taklidi + proxy. İki tek dosyalık araç, sıfır zorunlu bağımlılık.

## Dosyalar

| Dosya | Ne yapar |
|---|---|
| `identity.py` | Tutarlı, gerçekçi tarayıcı kimliği üretir (UA + client-hints + Accept-Language + saat dilimi + ekran + donanım) |
| `stealth_get.py` | Bu kimlikle istek atar; curl_cffi kuruluysa Chrome'un TLS/HTTP2 imzasını (JA3/JA4) birebir taklit eder |
| `GUIDE.md` | Kategori kategori açık kaynak anti-tespit rehberi (projeler + seçim tablosu) |
| `SKILL.md` | AI ajan talimatı (cümle -> komut sözlüğü) |

## Hızlı başlangıç

```bash
python3 identity.py --browser chrome --os windows --locale tr-TR
python3 stealth_get.py --check                     # bot tespit öz-diyagnostiği
python3 stealth_get.py https://site.com --browser chrome --locale tr-TR
python3 stealth_get.py https://site.com --proxy socks5://127.0.0.1:1080
```

## Bot tespitinin 3 katmanı

```
1) Başlıklar    → identity.py          (tutarlı UA + sec-ch-ua + dil + saat dilimi)
2) TLS imzası   → curl_cffi            (Chrome JA3/JA4, HTTP/2)
3) IP/ASN       → --proxy              (Net_VPN: WARP/wgcf, residential)
```

Kanıt (canlı, 2026-12 — tls.peet.ws):

| Backend | JA4 | HTTP |
|---|---|---|
| urllib (python) | `t13d1713h1_ab0a1bf427ad_89ab6efea773` | **HTTP/1.1** — anında belli |
| curl_cffi (chrome taklidi) | `t13d1517h2_8daaf6152771_cb7bf5808d99` | HTTP/2 — Chrome imzası |

## identity.py

```
python3 identity.py [--browser chrome|edge|firefox|safari|auto]
                    [--os windows|macos|linux|android|ios|auto]
                    [--locale tr-TR] [--count N] [--seed N]
                    [--format json|headers|curl|python] [--list] [--no-live]
```

- Gerçek dünya paylarına göre ağırlıklı rastgele (chrome ~60%, safari ~16%,
  edge ~13%, firefox ~5%); tarayıcı-OS eşleşmesi her zaman geçerli.
- Chrome/Edge sürümleri **canlı** çekilir (versionhistory.googleapis.com),
  çekilmezse 2026-12 itibarıyla doğrulanmış yerleşik değerler kullanılır.
- Tutarlılık garantili: UA'daki sürüm = sec-ch-ua sürümü; firefox/safari
  client-hint göndermez; mobil/masaüstü + dil + saat dilimi her zaman eşleşir.
- Test: 50/50 kimlik tutarlı, 13 tarayıcı-OS kombinasyonu, curl çıktısı
  geçerli bash.

## stealth_get.py

```
python3 stealth_get.py URL [--method GET|POST] [--data JSON] [--referer URL]
    [--browser ...] [--os ...] [--locale ...] [--seed N | --identity FILE]
    [--backend auto|curl_cffi|curl|urllib] [--proxy http://|socks5://]
    [--out FILE] [--headers '{"X":"y"}'] [--json] [--check]
```

- `--check`: IP/ASN/datacenter durumu + TLS imzası + değerlendirme raporu.
- `--dump-identity`: kullanılan kimliği dosyaya yazar (test/yeniden kullanım).
- 401/403/429 alınca stderr'e proxy önerisi basar.
- Test: `--check` canlı (Alibaba DC IP doğru teşhis), POST canlı (201),
  TLS karşılaştırması yukarıdaki tablo.

## Ne bu aracı çözemez

Datacenter IP'den YouTube/Google — IP katmanını TLS düzeltmez. Çözüm
proxy/WARP: [`../Net_VPN/VPN_GUIDE.md`](../Net_VPN/VPN_GUIDE.md)
