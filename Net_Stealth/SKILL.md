# SKILL — Net_Stealth: Gizlenmiş İstek + Tarayıcı Kimliği (AI Ajan Talimatı)

Bu dosya, bir AI ajanına web sitelerine **bota benzemeyen** istekleri nasıl
atacağını öğretir. Site 403/429/captcha döndüğünde veya "bot sanıyoruz"
dediğinde bu skill uygulanır; araçlar sıfırdan kodlanmaz.

| Özellik | Değer |
|---|---|
| Kimlik üreteci | `identity.py` (tek dosya) |
| İstemci | `stealth_get.py` (tek dosya) |
| Bağımlılık | Yok (isteğe bağlı: `pip install curl_cffi` — TLS taklidi için **şiddetle önerilir**) |
| İndirme (ham) | https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/Net_Stealth/identity.py · .../Net_Stealth/stealth_get.py |
| Depo | https://github.com/0xByteDeveloper/AI_TOOLS/tree/main/Net_Stealth |

## 1) Kurulum (iki dosya + önerilen paket)

```bash
B=https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/Net_Stealth
curl -fsSL -o identity.py    $B/identity.py
curl -fsSL -o stealth_get.py $B/stealth_get.py
pip install -q curl_cffi     # TLS parmak izi taklidi (JA3/JA4) — önerilir
python3 stealth_get.py --check   # öz-diyagnostik
```

## 2) Bot tespiti nasıl çalışır (ajanın bilmesi gerekenler)

Siteler 3 sinyalin **çelişmesinden** yakalar:

| Sinyal | Bot belirtileri | Aracın çözümü |
|---|---|---|
| Başlıklar | UA=Chrome ama sec-ch-ua yok / dil-saat dilimi çelişkisi | `identity.py` tutarlı kimlik üretir |
| TLS imzası | Python urllib → JA4 `...h1_...` (HTTP/1.1), curl → curl imzası | curl_cffi → Chrome JA3/JA4 + HTTP/2 |
| IP/ASN | datacenter (AWS/Azure/GCP/Alibaba) = hosting/proxy işaretli | `--proxy` (bkz. Net_VPN; en iyisi WARP/residential) |

**İlk 2 katman başlıkların ve TLS'in düzeltilmesini sağlar; IP katmanı
proxy'siz düzeltilemez.** YouTube/Google gibi sert engelleyiciler 3.'sünü de
şart koşar.

## 3) Görev sözlüğü: kullanıcı cümlesi -> komut

### "bu siteye erişemiyorsun / 403 veriyor / bot sanıyor"

```bash
# 1) Durumu teşhis et:
python3 stealth_get.py --check
# → IP datacenter mı? TLS Chrome mu? hangi backend aktif?

# 2) Gizlenmiş istek at:
python3 stealth_get.py https://site.com --browser chrome --os windows --locale tr-TR

# 3) Hâlâ 403 ise proxy gerekir (IP katmanı):
python3 stealth_get.py https://site.com --proxy socks5://127.0.0.1:1080
# proxy kaynağı için: AI_TOOLS/Net_VPN/VPN_GUIDE.md
```

### "gerçekçi tarayıcı bilgisi / parmak izi üret"

```bash
python3 identity.py                                        # rastgele tam kimlik (JSON)
python3 identity.py --browser chrome --os windows --locale tr-TR --format headers
python3 identity.py --count 5 --format json                # 5 farklı kimlik
python3 identity.py --browser firefox --os linux --format curl   # hazır curl komutu
python3 identity.py --list                                 # tarayıcı ağırlık tablosu
```

JSON'da: UA, sec-ch-ua seti, Accept-Language, timezone, ekran+DPR,
donanım çekirdekleri, mobil/masaüstü, nav_headers (navigasyon) ve
api_headers (fetch/XHR) setleri. Tümü birbiriyle tutarlıdır.

### "bu isteği Chrome gibi at" (GET/POST)

```bash
python3 stealth_get.py URL --browser chrome --os windows --locale tr-TR
python3 stealth_get.py URL --method POST --data '{"q":"test"}' --out cevap.json
python3 stealth_get.py URL --referer "https://www.google.com/"   # yönlendirme taklidi
python3 stealth_get.py URL --dump-identity k.json                 # kullanılan kimliği kaydet
```

## 4) --check çıktısını yorumlama

```
Datacenter mi (hosting): EVET   → IP katmanı engelli; --proxy şart (Net_VPN)
Aktif backend : curl            → TLS taklidi yok; pip install curl_cffi
Aktif backend : curl_cffi ...   → Chrome TLS ✓ (başlık+TLS katmanı tamam)
```

## 5) Backend seçimi

| Backend | TLS | Ne zaman |
|---|---|---|
| `curl_cffi` (önerilen) | Chrome birebir | kuruluysa otomatik seçilir |
| `curl` | curl imzası | curl_cffi yoksa |
| `urllib` | Python (hemen belli) | son çare — sadece engellemeyen sitelerde |

## 6) Ajan davranış kuralları

- Engel yiyince rastgele UA değiştirmekle uğraşma: önce `--check` ile hangi
  katmanın ele verdiğini bul. Datacenter IP → çözüm proxy'dir (Net_VPN).
- 403/429 sonrası hızlı seri denemeler YAPMA (durumu kötüleştirir); kimliği
  değiştir (`--seed`), proxy ekle, gerekirse beklet.
- Bir kimliği uzun oturumlarda YENİDEN KULLANMA: her görev için taze üret.
- Kimlik JSON'una kişisel veri ekleme; `--dump-identity` çıktısını logda
  saklamak serbesttir (kişisel veri içermez).
- Etik: gizlenme, erişim hakkını aşmayı değil; sitenin kurallarına ve
  hız sınırlarına uyunca bile yanlış pozitif bot filtrelerini aşmayı hedefler.

## 7) Ayrıntılı bilgi

Kategori kategori açık kaynak alternatifleri (camoufox, patchright,
browserforge, botasaurus, Scrapling, FlareSolverr...) için:
[`GUIDE.md`](GUIDE.md)
