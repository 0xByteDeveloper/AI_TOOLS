# TEXT_TO_VOICE v1.1.0 (a/ — AI için Python)

**v1.1.0:** 2 yeni motor (anahtarlı ücretsiz kota): `googlecloud` (Google
Cloud TTS, WaveNet/Chirp3; 1M karakter/ay ücretsiz; TR WaveNet A-E) +
`deepgram` (Aura-2, $200 ücretsiz kredi; EN). Toplam 12 motor. Ayrıca
**desteklenen dillerin tam listesi**: [LANGUAGES.md](LANGUAGES.md) —
Edge 75 dil/315 ses tablosu: [edge_table.md](edge_table.md).

Metni sese çeviren **mega araç**: internetin ücretsiz TTS (text-to-speech) motorları
tek Python dosyasında. YouTube panel v1.5.2'deki seslendirme yöntemleri
(Edge Nöral WebSocket + Google Klasik TTS) buraya taşındı ve yeni motorlarla
genişletildi. Çekirdek bulut motorları **sıfır bağımlılıkla** (yalnız stdlib) çalışır.

```
python3 text_to_voice.py "Merhaba dünya"                  # edge/AhmetNeural (TR)
python3 text_to_voice.py "Hello" -v en-US-AriaNeural      # edge İngilizce
python3 text_to_voice.py "Metin" -e gtranslate -l tr      # Google klasik
python3 text_to_voice.py "Metin" -e ttsmp3 -v Filiz       # AWS Polly (ücretsiz kapı)
python3 text_to_voice.py "Metin" -e piper                 # yerel/çevrimdışı (TR)
python3 text_to_voice.py "Hello" -e kokoro                # yerel/çevrimdışı (EN)
python3 text_to_voice.py "Merhaba" -e gemini --api-key AIza... -v Kore
python3 text_to_voice.py "Merhaba" -e elevenlabs --api-key ...
python3 text_to_voice.py "Metin" -e googlecloud -v tr-wavenet-a --api-key ...
python3 text_to_voice.py "Hello" -e deepgram --api-key ...   # $200 ücretsiz kredi
python3 text_to_voice.py "Hello" -e groq --api-key ...    # şimşek hızlı (EN/AR)
python3 text_to_voice.py --file kitap.txt -o kitap.mp3    # uzun metin → tek dosya
python3 text_to_voice.py "..." --json                     # makine çıktısı (AI kullanımı)
python3 text_to_voice.py --list-engines                   # motor tablosu + tier
python3 text_to_voice.py --list-voices edge               # 315 sesin canlı listesi
```

Öntanımlı `auto` motoru zincirlenir: **edge → gtranslate → ttsmp3 → espeak**
(biri düşerse sıradaki devralır; `--no-fallback` ile kapatılır).

## S-Tier kalite sıralaması (canlı testle ölçüldü)

Kalite kanıtı: üretilen ses ASR'ye (konuşma tanıma) geri sokuldu ve
kelime hata oranı (WER) ölçüldü — 2026-12-06, sandboxtan gerçek isteklerle.
Düşük WER = net anlaşılır; tier = doğallık + kullanım kolaylığı.

| Tier | Motor | Anahtar | TR | Ölçüm | Not |
|------|-------|---------|----|-------|-----|
| **S** | `edge` | gerekmez | Ahmet, Emel | WER(TR ses) düşük, EN **0%** | Azure sinir sesleri; 315 ses/75 dil; anahtarsız ve ücretsiz; **öntanımlı** |
| **S** | `gemini` | gerekli (ücretsiz kota) | 130+ dil | canlı test edilemedi (anahtar yok) | 30 stüdyo sesi (Kore, Puck...), stil/tarz kontrolü; `--style "cheerful"` |
| **S** | `elevenlabs` | gerekli (10k kredi/ay) | çok dilli | canlı test edilemedi | Sınıfının en doğal sesi; kota aşıldığında ücretli |
| **S** | `openai` | gerekli (**ÜCRETLİ**) | var | — | "ChatGPT'nin ücretsiz sesli sohbeti" API olarak AÇIK DEĞİLDİR; api ücretli (~$15/1M karakter) |
| **A** | `groq` | gerekli (ücretsiz kota) | **yok** (EN/AR) | — | CanopyLabs Orpheus; Groq LPU = şimşek hızlı |
| **A** | `ttsmp3` | gerekmez | Filiz (Polly) | WER **12.5%** | ttsmp3.com ücretsiz kapısı; günlük ~3000 karakter kotası; bazen anti-bot |
| **A** | `kokoro` | gerekmez (yerel) | **yok** (EN+8 dil) | WER **0%** | Kokoro-82M, Apache-2.0; ~310 MB model (ilk kullanımda otomatik iner) |
| **A-** | `piper` | gerekmez (yerel) | tr_TR-dfki | WER **6.2%** | Hızlı CPU, çevrimdışı; ses otomatik iner |
| **B+** | `gtranslate` | gerekmez | var | WER **6.2%** | translate.google.com klasik sesi; 190 karakter/istek; robotik ama net |
| **C** | `espeak` | gerekmez (yerel) | zayıf | WER(TR) **87.5%**, EN 0% | Son çare; robotik |

### "ChatGPT'nin ücretsiz seslendirme API'si var mı?" (kullanıcı sorusu)

**Hayır.** ChatGPT uygulamasındaki ücretsiz sesli sohbet bir *ürün özelliğidir*;
OpenAI bu sesi API üzerinden ücretsiz vermiyor. Resmî TTS API'si
(`gpt-4o-mini-tts`, `tts-1`, `tts-1-hd`) **ücretlidir** (~$15/1M karakter).
ÜCRETSİZ S-tier alternatifler:
1. **Edge Nöral** — anahtar bile gerekmez (bu aracın öntanımlısı)
2. **Gemini TTS** — aistudio.google.com'dan ücretsiz API anahtarı (kota sınırlı)
3. **Groq TTS** — console.groq.com'dan ücretsiz anahtar (EN/AR)
4. **ElevenLabs** — ayda 10.000 kredi ücretsiz

## Motorlar ve protokol detayları

- **edge** — `speech.platform.bing.com` WebSocket ucuna ham protokol (stdlib
  `socket`+`ssl`): Sec-MS-GEC v2 DRM anahtarı (tuzlanmış SHA-256 + CS64 sözde-özet),
  `muid` çerezi, Edg/143 UA, 403'te sunucu Date başlığından saat sapması düzeltmesi.
  403 dönerse otomatik yeniden deneme. Uzun metin cümlelerden parçalanıp birleştirilir.
- **gtranslate** — `translate.google.com/translate_tts?client=tw-ob`; 190
  karakterlik sözcük-sınırı parçaları; 429/5xx'te üstel geri çekilme.
- **ttsmp3** — ttsmp3.com sitesinin iç ucu (AWS Polly + Azure sesleri);
  TR için `Filiz`, EN için `Brian`/`Joanna`...
- **piper** — `piper-tts` paketi (opsiyonel); ses dosyası yoksa
  HuggingFace'ten otomatik iner (`~/.text_to_voice/piper/`).
- **kokoro** — `kokoro-onnx` paketi (opsiyonel); model otomatik iner
  (`~/.text_to_voice/kokoro/`, ~310 MB, bir kez).
- **gemini** — `generativelanguage.googleapis.com` `generateContent`;
  2.5 modelleri ham PCM (24 kHz) döndürür → WAV sarmalanır; 3.8 modelleri
  tam WAV döndürür; ikisi de otomatik ele alınır. Model aday zinciri:
  `gemini-2.5-flash-preview-tts → 2.5-pro → 3.8-flash-lite → 3.8-flash`.
- **groq** — `api.groq.com/openai/v1/audio/speech` (OpenAI uyumlu);
  model `canopylabs/orpheus-v1-english` / `-arabic-saudi`.
- **elevenlabs** — `eleven_multilingual_v2` (TR dahil).
- **openai** — referans amaçlı; ÜCRETLİ.
- **espeak** — `espeak-ng` binary'si; çevrimdışı son çare.

## Kütüphane olarak (AI kullanımı)

```python
from text_to_voice import synthesize, ENGINES, edge_voices

r = synthesize("Merhaba! Bu bir test.", engine="auto")  # zincir: edge→gtranslate→ttsmp3→espeak
if r["ok"]:
    print(r["engine"], r["voice"], r["bytes"], "bayt →", r["file"])
    open("baska_ad.mp3", "wb").write(r["audio"])   # ya da baytları doğrudan kullan

r = synthesize("Nasılsın?", engine="edge", voice="tr-TR-EmelNeural", rate="+10%")
r = synthesize("Read this.", engine="gemini", api_key="AIza...", style="cheerful")

# Edge'in 315 sesi: edge_voices() → [{voice, locale, gender, name}, ...]
```

`--json` çıktısı aynı sözlüktür (audio baytları hariç) — ajan/betik entegrasyonu için.

## Kurulum

```bash
# çekirdek (edge/gtranslate/ttsmp3/espeak): hiçbir paket gerekmez
# opsiyonel yerel motorlar:
pip install piper-tts        # piper
pip install kokoro-onnx      # kokoro (numpy da gerekir)
# espeak-ng (espeak motoru için): sudo apt install espeak-ng  (Windows: kurmayabilirsin)
```

## Test

```bash
python3 selftest.py            # anahtarsız motorların canlı öz-testü
python3 selftest.py --wer       # + ASR-WER kalite ölçümü (z-ai asr gerekir)
```

## Dosyalar

- `text_to_voice.py` — tek dosya: CLI + kütüphane (~1100 satır)
- `selftest.py` — canlı motor öz-testleri (kanıt üretir)
- `requirements-optional.txt` — opsiyonel paketler

Üretim kanıtı: tüm anahtarsız motorlar gerçek isteklerle çalıştırıldı;
çıktılar `ffprobe` ile doğrulandı; edge/gtranslate/ttsmp3/piper/kokoro/espeak
çıkışları ASR'ye sokulup WER ölçüldü (yukarıdaki tablo).
