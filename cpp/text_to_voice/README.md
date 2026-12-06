# TEXT_TO_VOICE v1.0.0 — C++ (kendi kullanımımız için)

**v1.1.0:** +`googlecloud` (WaveNet/Chirp3, 1M karakter/ay ücretsiz kota;
TR WaveNet A-E) + `deepgram` (Aura-2, $200 ücretsiz kredi; EN sesleri).
Dillerin tam listesi: [../a/text_to_voice/LANGUAGES.md](../a/text_to_voice/LANGUAGES.md)

Ücretsiz metin→ses (TTS) motorları tek C++ ikiliğinde. YouTube panel v1.5.2'deki
seslendirme çekirdeği (Edge Nöral WebSocket + Sec-MS-GEC v2 + Google Klasik TTS,
`cpp/userpanel/src/yt_tts.cpp`) buraya taşındı ve yeni motorlarla genişletildi.

## Derleme

```bash
./build_linux.sh                 # Linux  → text_to_voice
./build_windows_cross.sh          # Linux'ten Windows → text_to_voice.exe (tek dosya, DLL'siz)
build_windows_mingw.bat           # Windows'ta yerel MinGW derlemesi
```

Gereksinimler: g++ (C++17), OpenSSL, libcurl, zlib (`common/httpx.hpp` çekirdeği
— cpp/README_C++.md'ye bkz.). Windows exe'i 148 kök sertifikasını içine gömer
(`src/ca_bundle.h`) → sistemde CA yolu gerekmez.

## Kullanım

```bash
./text_to_voice "Merhaba dünya"                          # edge / tr-TR-AhmetNeural
./text_to_voice "Hello world" --voice en-US-AriaNeural
./text_to_voice "Metin" --engine gtranslate --lang tr     # anahtarsız klasik
./text_to_voice "Metin" --engine ttsmp3 --voice Filiz    # AWS Polly kapısı
./text_to_voice "Metin" --engine edge --rate -15          # yavaşlat
./text_to_voice --file kitap.txt --out kitap.mp3          # uzun metin (cümlelerden bölünür)
./text_to_voice "Merhaba" --engine gemini --api-key AIza... --voice Kore --style cheerful
./text_to_voice "Merhaba" --engine elevenlabs --api-key ...
./text_to_voice "Hello" --engine groq --api-key ...       # şimşek hızlı (EN/AR)
./text_to_voice "Test" --engine openai --api-key ...      # ÜCRETLİ — referans
./text_to_voice "Yedek" --engine espeak                   # çevrimdışı (espeak-ng kurulu)
./text_to_voice --list-engines
./text_to_voice --list-voices edge                        # 315 sesin canlı listesi
./text_to_voice "..." --json                              # makine çıktısı
```

Öntanımlı motor `auto` → zincir: **edge → gtranslate → ttsmp3 → espeak**
(biri düşerse sıradaki devralır).

## Motorlar ve S-tier sıralaması

| Tier | Motor | Anahtar | TR | Not |
|------|-------|---------|----|-----|
| **S** | `edge` | gerekmez | Ahmet, Emel | Azure sinir sesleri; 315 ses/75 dil; öntanımlı |
| **S** | `gemini` | gerekli (ücretsiz kota) | 130+ dil | 30 stüdyo sesi, stil kontrolü (`--style`) |
| **S** | `elevenlabs` | gerekli (10k kredi/ay) | çok dilli | en doğal seslerden; kota aşıp ücretlenmeyin |
| **S** | `openai` | gerekli (**ÜCRETLİ**) | var | ChatGPT'nin ücretsiz sesli sohbeti API'de YOK |
| **A** | `groq` | gerekli (ücretsiz kota) | yok (EN/AR) | CanopyLabs Orpheus; LPU hızlı |
| **A** | `ttsmp3` | gerekmez | Filiz (Polly) | ttsmp3.com kapısı; günlük kota; bazen anti-bot |
| **B+** | `gtranslate` | gerekmez | var | translate_tts; 190 karakter/istek; robotik ama net |
| **C** | `espeak` | gerekmez (yerel) | zayıf | son çare; `espeak-ng` kurulu olmalı |

Yerel motorlar (piper/kokoro) Python sürümündedir (a/text_to_voice) — C++
sürümü bulut + espeak içerir.

## Protokol notları

- **edge**: `speech.platform.bing.com` WebSocket — Sec-MS-GEC v2 DRM anahtarı
  (tuzlanmış SHA-256 + CS64), muid çerezi, Edg/143 UA; 403'te sunucu Date
  başlığından saat sapması hesaplanır ve TEK yeniden deneme yapılır; uzun metin
  cümle sınırlarından bölünüp MP3'ler birleştirilir.
- **gtranslate**: 190 karakterlik sözcük-sınırı parçaları; 429/5xx üstel geri çekilme.
- **ttsmp3**: ttsmp3.com iç ucu (POST form + JSON + MP3 indirme).
- **gemini**: `generateContent`; 2.5 modelleri ham PCM döndürür (WAV sarmalanır),
  3.8 modelleri tam WAV; model aday zinciri otomatik denenir.
- **groq/elevenlabs/openai**: OpenAI-uyumlu POST uçları.

## Testler (canlı, Linux)

- edge TR/EN, gtranslate TR, ttsmp3 Filiz, espeak, auto zinciri, 315 sesin
  canlı listesi, --file girdisi — hepsi gerçek isteklerle doğrulandı.
- Ses dosyaları ffprobe ile ve ASR-WER kalite ölçümüyle doğrulandı
  (kanıt: a/text_to_voice/README.md tablosu).
