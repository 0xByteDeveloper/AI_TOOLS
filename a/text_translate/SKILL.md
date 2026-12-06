# SKILL — TEXT_TRANSLATE: Metin Çeviri Aracı (AI Ajan Talimatı)

Bu dosya, bir AI ajanına "bu metni X diline çevir" isteklerini nasıl
gerçekleştireceğini öğretir. Araç sıfırdan kodlanmaz; bu skill uygulanır.

| Özellik | Değer |
|---|---|
| Görev | metin → başka dil (249 dil; TR dahil), dil algılama, sözlük/alternatif/okunuş |
| Ana motor | `google` = **Chrome'un çeviri motoru**, anahtarsız |
| Dosya | `text_translate.py` (tek dosya, yalnız stdlib) |
| İndirme (ham) | https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/a/text_translate/text_translate.py |
| Depo | https://github.com/0xByteDeveloper/AI_TOOLS/tree/main/a/text_translate |
| C++ port | `cpp/text_translate/text_translate` (aynı CLI) |

## 1) Hızlı kullanım

```bash
curl -fsSL -o text_translate.py \
  https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/a/text_translate/text_translate.py

# anahtar istemiyorsanız (kullanıcının ev IP'si):
python3 text_translate.py "Merhaba dünya" -t en        # → "Hello world"
python3 text_translate.py --detect "これはペンです"      # → ja

# verimerkezi IP'den çıkıyorsanız (google captcha'ya düşerse):
python3 text_translate.py "Merhaba dünya" -t en --proxy socks5h://127.0.0.1:1080
#   proxy: Net_VPN/warp_vpn.py serve 1080   (WARP — tüketici IP'si)
#   not: --proxy verilince curl_cffi stealth (Chrome TLS) otomatik devrede
```

## 2) Motor seçimi kuralları

1. **Öntanımlı `auto`** kullan: google → mymemory → deepl → libretranslate
   → apertium zinciri; biri düşerse sıradaki dener.
2. Kullanıcı **"en iyi kalite"** istiyorsa: `google` (anahtarsız) veya
   `deepl` (kullanıcının `:fx` ücretsiz anahtarı varsa — 500.000 karakter/ay).
3. Kullanıcı **gizlilik/çevrimdışı** istiyorsa: `libretranslate` + kendi
   Docker'ı (`docker run -ti --rm -p 5000:5000 libretranslate/libretranslate`
   → `--url http://127.0.0.1:5000`).
4. **Sözlük/anlam** istiyorsa: `--dict --alternates` (google) — kelime →
   eş anlamlılar + ters çeviri puanları.
5. Latin olmayan alfabe okunuşu: `--translit` (google) — örn. Привет →
   Privet mir.
6. Uzun belge: `--file belge.txt -t hedef -o cikti.txt` (cümlelere bölüp
   birleştirir; --json ile makine çıktısı).

## 3) Hata mesajları → ne yapılır

| Mesaj | Anlamı | Aksiyon |
|---|---|---|
| `Google bu IP'ye captcha bastı` | verimerkezi IP'de parmak izi engeli | `--proxy socks5h://127.0.0.1:1080` (önce `Net_VPN/warp_vpn.py serve`) veya `-e mymemory` |
| `MyMemory günlük kotayı doldurdu (429)` | IP kotası bitti | yarın tekrar, `--email` ile 50k kelime/gün, veya `-e google` |
| `DeepL anahtarı yok` | kullanıcının free anahtarı yok | deepl.com/pro#api (ücretsiz 500k/ay) → `--api-key` |
| `LibreTranslate adresi yok` | genel örnekler kapalı | Docker ile kendi örneği → `--url` |
| `Apertium çift kurulu değil` | dil çifti yok | `--list-langs apertium` (canlı çiftler) veya başka motor |

## 4) Kütüphane olarak (ajan kodu içinden)

```python
from text_translate import translate
r = translate("Merhaba dünya", target="en")           # auto zincir
print(r["ok"], r["engine"], r["text"], r["detected"])  # True google Hello... tr
r = translate("star", source="en", target="tr", want=("t","bd","at"))  # sözlük
```

Dönüş: `dict(ok, engine, text, detected, target, translit, alternates,
dictionary, ms, tried)`. `tried` = düşen motorlar + nedenleri (raporda göster).

## 5) Çıkış formatı

- İnsan için: çeviri stdout'a; `[algılanan dil: tr]` vb. bilgiler stderr'e.
- Makine için: `--json` → `{ok, engine, text, detected, target, ms, tried}`.
- Dosya: `-o cikti.txt` (UTF-8).

## 6) Bilinmesi gereken sınırlar (2026-12 canlı test)

- `google` Chrome motorudur; Chrome Translate ile aynı kalite (249 dil).
  Verimerkezi IP'lerde saf istek 429 alır → stealth (curl_cffi, varsa
  otomatik) + gerekirse `--proxy` (WARP tüketici IP'si) geçer.
- `mymemory` IP başına günlük kotalı; kalite dile göre değişir (A-).
- `deepl` free anahtarla ayda 500.000 karakter; kota aşımı 456 kodu.
- `apertium` yalnız kurulu çiftlerde çalışır (133 çift, çoğu akraba dil).
