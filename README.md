# AI_TOOLS

AI ajanlarının (GLM, Claude, GPT vb.) **kod yazmadan** kullanabileceği hazır
araç kütüphanesi. Her aracın kendi klasöründe: araç kodu + ajanı kullanmayı
öğreten `SKILL.md` + insan için `README.md` bulunur.

Bir ajan bu repoyu kullanırken: ilgili aracın `SKILL.md` dosyasını oku,
araç dosyasını indir (`raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/<KLASOR>/<DOSYA>`),
kullanıcıdan gerekiyorsa kimlik bilgisini/token'ı al ve çalıştır.

## Araçlar

| Klasör | Araç | Amaç |
|---|---|---|
| [Cloud_Yandex](Cloud_Yandex/) | `yandex_tool.py` | Yandex Disk: yükle / indir / listele, klasör, isim değiştir, sil, çöp kutusu, publish, OAuth |
| [Cloud_Google](Cloud_Google/) | `gdrive_tool.py` | Google Drive: yükle / indir / listele, klasör, isim değiştir, taşı, sil, çöp kutusu — cookie→token mint (OAuth ekranı yok) |

## Yeni araç ekleme kuralı

- Klasör adı: `<Servis>_<İşlev>` (örn. `Cloud_Yandex`, `Mail_Gmail`)
- İçerik: tek dosyalık, sıfır bağımlılıklı CLI + `SKILL.md` (ajan talimatı)
  + `README.md` (insan dokümanı) + varsa kimlik dosyalarını hariç tutan
  `.gitignore`
