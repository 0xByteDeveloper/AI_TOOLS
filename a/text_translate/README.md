# TEXT_TRANSLATE v1.0.0 (a/ — AI için Python)

Metin çeviri **mega araç**: internetin ücretsiz çeviri motorları tek Python
dosyasında, S-tier kalite sıralamalı. Kullanıcının özel isteği: **"Google
Chrome'daki çeviri olayını browsersiz çevirme olarak ekle"** — `google`
motoru tam olarak bu: Chrome'un çeviri motoru (translate.googleapis.com
`translate_a/single?client=gtx`), tarayıcı yok, anahtar yok.

```bash
python3 text_translate.py "Merhaba dünya" -t en            # auto → google
python3 text_translate.py "Hello" -t tr                    # İngilizce→Türkçe
python3 text_translate.py "Guten Tag" -f de -t es          # dil çifti seç
python3 text_translate.py "..." -e mymemory                # MyMemory
python3 text_translate.py "..." -e deepl --api-key xxx:fx   # DeepL Free (500k/ay)
python3 text_translate.py "..." -e libretranslate --url http://127.0.0.1:5000
python3 text_translate.py --detect "これはペンです"          # → ja
python3 text_translate.py "star" -t tr --dict --alternates # sözlük + alternatif
python3 text_translate.py "Привет мир" -t en --translit     # okunuş: Privet mir
python3 text_translate.py --file makale.txt -t en -o makale_en.txt
python3 text_translate.py "..." --proxy socks5h://127.0.0.1:1080   # WARP (captcha çözümü)
python3 text_translate.py "..." -t en --json                # makine çıktısı
python3 text_translate.py "..." -t en --speak edge          # çevir + SESLENDİR
python3 text_translate.py --list-engines
```

Öntanımlı `auto` zinciri: **google → mymemory → deepl → libretranslate →
apertium** (biri düşerse sıradaki devralır; `--no-fallback` ile kapatılır).

## Motorlar — en iyiden kötüsüne (2026-12-06 canlı test)

| Tier | Motor | Anahtar | Türkçe | Not |
|------|-------|---------|--------|-----|
| **S** | `google` | gerekmez | VAR | **Chrome'un motoru** (gtx) — 249 dil, otomatik dil algılama, alternatif çeviri + sözlük + okunuş. Verimerkezi IP'de captcha atarsa `--proxy socks5h://...` (WARP) veya ev IP'si ile geçer (canlı kanıt: Chrome-TLS taklidi + WARP ile TR→EN/EN→TR/JA/AR 200 OK) |
| **S** | `deepl` | gerekli (ücretsiz 500.000 karakter/ay) | VAR | DeepL API Free — en doğal çeviri; deepl.com/pro#api ücretsiz anahtar (`:fx` bitişli) → `--api-key` veya `DEEPL_API_KEY` |
| **A-** | `mymemory` | gerekmez (~5.000 kelime/gün/IP; `--email` ile 50.000) | VAR | Çeviri bellekli; kalite dile göre değişir. Paylaşımlı/verimerkezi IP'de günlük kota çabuk dolar (anlaşılır hata verir, yarın sıfırlanır) |
| **B** | `libretranslate` | gerekmez (self-host) | VAR | Kendi Docker'ın = **SINIRSIZ + ücretsiz + metin dışarı çıkmaz**. 2026'da genel örnekler çoğunlukla kapalı/kilitli — `--url` ile kendi sunucun |
| **C** | `apertium` | gerekmez | çift yok | Kural tabanlı (çeviri bilimi); akraba dil çiftlerinde iyi (es→ca benzerlik 1.00), uzak çiftlerde kaba (es→en gramer bozuk). Canlı 133 çift |

**Round-trip kanıt (selftest):** google TR→EN→TR benzerlik **0.92**;
apertium ES→CA→ES **1.00**. Ayrıca: dil algılama (ja ✓), sözlük (star→yıldız,
ters çevirilerle ✓), okunuş (Привет→Privet mir ✓), dosya modu ✓, JSON ✓,
uzun metin çok parça birleştirme ✓, kota/anahtar hata yolları anlaşılır ✓ —
**15/15 geçti**.

## 2026 arama durumları (araştırma notları)

Denendi ve **kapalı/uygun değil**: Bing ttranslate (arama sayfasına
yönlendiriyor — token akışı öldürülmüş), DeepL web (www2.deepl.com
verimerkezi IP'ye 404), Lingva aynaları (Cloudflare engeli), Reverso
(Cloudflare), LibreTranslate genel örnekleri (502/404 — ekosistem çökmüş),
Yandex (oturum bağımlı — anahtarsız yok), Google `translate_a` (saf
Python/curl TLS parmak izine 429; Chrome parmak izi + tüketici IP'si
geçiyor → `curl_cffi` otomatik stealth + `--proxy`).

## Seslendirme entegrasyonu

`--speak edge` bayrağı çeviriyi kardeş araç
[a/text_to_voice](../text_to_voice/) ile seslendirir:
`python3 text_translate.py "Merhaba" -t de --speak edge` → Almanca ses
(.mp3). `--speak-voice`, `--speak-speed` ile özelleştir.

## Kurulum

Sıfır bağımlılık (yalnız stdlib). Opsiyonel: `pip install curl_cffi` —
google motorunun stealth modu için (captcha'lı IP'lerde); `--proxy`
verildiğinde da otomatik kullanılır.
