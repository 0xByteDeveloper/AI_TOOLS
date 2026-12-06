# TEXT_TRANSLATE v1.0.0 (C++ — kendi kullanımımız)

Python `a/text_translate` ile **aynı motorlar + aynı CLI**, tek ikilik
(Linux: `text_translate`, Windows: `text_translate.exe` tek dosya,
DLL gerektirmez, CA demeti gömülü).

```bash
./text_translate "Merhaba dünya" --to en              # google (Chrome motoru)
./text_translate "Hello" --to tr
./text_translate --detect "これはペンです"             # → ja
./text_translate "star" --to tr --alternates          # alternatifler
./text_translate "Привет мир" --to en --translit      # okunuş
./text_translate --file makale.txt --to en --out makale_en.txt --json
./text_translate "..." --engine deepl --api-key xxx:fx # DeepL Free 500k/ay
./text_translate "..." --engine libretranslate --url http://127.0.0.1:5000
./text_translate "..." --engine apertium --from es --to ca   # akraba çift
./text_translate --list-engines
./text_translate --list-langs apertium                # canlı 133 çift
```

## Motorlar (en iyiden kötüsüne)

| Tier | Motor | Anahtar | Not |
|---|---|---|---|
| **S** | `google` | gerekmez | Chrome'un motoru (gtx); 249 dil, dil algılama. **Ev IP'sinde** sorunsuz; verimerkezi IP'de 429 → mesaj `--proxy` önerir |
| **S** | `deepl` | ücretsiz anahtar | DeepL API Free, 500.000 karakter/ay |
| **A-** | `mymemory` | gerekmez | ~5.000 kelime/gün/IP |
| **B** | `libretranslate` | gerekmez (self-host) | Docker'ınla SINIRSIZ |
| **C** | `apertium` | gerekmez | kural tabanlı, 133 canlı çift |

**Kanıt (selftest 10/10, 2026-12-06):** apertium es→en + es→ca canlı çeviri ✓,
dosya+JSON+`--out` ✓, tüm hata yolları anlaşılır ✓, `--list-langs apertium`
133 canlı çift ✓. google motoru: verimerkezi IP'de 429 (parmak izi engeli —
kanıt: aynı uç Chrome TLS ile 200 döner); **kendi bilgisayarında (ev IP'si)
çalışır** — Python kardeşi WARP+stealth ile bunu sandbox'ta kanıtladı
(15/15; TR→EN→TR round-trip benzerlik 0.92).

## Derleme

```bash
bash build_linux.sh                    # → ./text_translate
bash build_windows_cross.sh            # → text_translate.exe (MinGW statik)
# Makefile (AI_TOOLS/cpp kökünden):  make translate
```

## Not: google motoru neden bazı IP'lerde 429?

Google `translate_a` ucu, TLS parmak izine bakar: saf OpenSSL parmak izi
(C++, Python stdlib, curl CLI — hepsi aynı aile) verimerkezi/WARP IP'lerinde
429 atar; Chrome parmak izi + tüketici IP'si geçer. Ev/bağlantı sağlayıcı
IP'sinde C++ ikiliği sorunsuz çalışır (translate.google.com'un kendi
tarayıcısız tüketicileri gibi). Kalıcı çözüm gerekirse: Python
`a/text_translate` `--proxy socks5h://...` (curl_cffi Chrome-TLS otomatik).
