# Cloud_Google — Google Drive Aracı

Google Drive'ı **OAuth kurulumu olmadan** (consent screen, client secret,
redirect URI yok) yöneten tek dosyalık Python aracı: `gdrive_tool.py`.

## Nasıl çalışıyor? (cookie → token mint)

Google resmi Drive v3 API'si yalnızca OAuth token kabul eder; tarayıcı
cookie'leri reddedilir. Bu araç aradaki köprüyü kurar:

```
tarayıcı cookie'leri (SID, HSID, SSID, SAPISID, ...)
        │
        ▼  accounts.google.com/o/oauth2/iframerpc?action=issueToken
        │  (Google Cloud SDK birinci parti client'ı + drive scope)
        ▼
gerçek OAuth access token (ya29...)  ──▶  resmi Drive v3 API
```

Bu yöntem (`issueToken` + cookie) canlı API testleriyle doğrulanmıştır:
- Geçerli client/scope kombinasyonları: `32555940559.apps.googleusercontent.com`
  (Google Cloud SDK) + `drive`, `cloud-platform`, `openid`, `userinfo.email`
- Kayıtlı olmayan scope'lar (`drive.file`, `drive.readonly`, `mail`,
  `youtube`...) → 403 `restricted_client`
- İlk kullanımda hesap bazında **tek seferlik** "İzin ver" gerekebilir:
  `python3 gdrive_tool.py consent-url` adresini tarayıcıda aç, izin ver.
  Sonrası kalıcı olarak sessiz (localhost yönlendirme hatası normaldir).

Token yaklaşık 1 saat yaşar; cookie'ler `gdrive_cookies.txt`'te durduğu
sürece araç süresi dolunca otomatik yeniler.

## Kurulum

```bash
curl -fsSL -o gdrive_tool.py https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/Cloud_Google/gdrive_tool.py
python3 gdrive_tool.py --help
```

Sıfır bağımlılık: yalnızca Python 3.7+ standart kütüphanesi.

## Kimlik doğrulama

Üç yoldan biri:

1. **Hazır token** (hızlı): `echo "ya29..." > gdrive_token.txt`
2. **Cookie export** (kalıcı): `gdrive_cookies.txt` — EditThisCookie JSON'u,
   `{domain:{k:v}}` JSON'u, `k=v; k=v` metni veya Netscape formatı.
   GAIA hesap numarası da gerekir (`gdrive_gaia.txt` veya `GDRIVE_GAIA`;
   çoğu zaman myaccount'tan otomatik bulunur).
3. **GPACK tarayıcı script'i**: `gpack_console.js`'i
   `accounts.google.com` ve `drive.google.com`'da F12 Console'da
   çalıştır; çıkan `GPACK>` satırını ajana ver. Token'ı tarayıcıdan
   doğrudan alır (en temiz yol).

Doğrulama: `python3 gdrive_tool.py auth-test`

## Komutlar

```
auth-test                     kimlik matrisi + canlı doğrulama
info [yol]                    hesap, kota, (dosya bilgisi)
list [yol] [-l] [-r]          listele (uzun / özyinelemeli)
mkdir <yol>                   klasör oluştur (ara yollar dahil)
upload <yerel> [uzak] [--mkdirs]   yükle (5MB+ resumable)
download <uzak> [yerel]       indir (Docs/Sheets otomatik dönüştürülür)
rename <yol> <yeni_ad>        yeniden adlandır
move <yol> <hedef_klasör>     taşı
rm <yol> [--hard]             çöpe at / kalıcı sil
trash-list                    çöp kutusunu listele
empty-trash                   çöp kutusunu boşalt
mint                          cookie'den token üret (önbelleğe yazar)
consent-url                   tek seferlik izin adresini yazdır
```

Örnekler:

```bash
python3 gdrive_tool.py list /
python3 gdrive_tool.py mkdir /deneme
python3 gdrive_tool.py upload deneme.zip /deneme/deneme.zip
python3 gdrive_tool.py download /deneme/deneme.zip .
python3 gdrive_tool.py rm /deneme/deneme.zip --hard
python3 gdrive_tool.py empty-trash
```

## Dosyalar

| Dosya | Amaç |
|---|---|
| `gdrive_tool.py` | CLI aracı (tek dosya, sıfır bağımlılık) |
| `gpack_console.js` | F12 tarayıcı script'i (cookie→token + trafik yakalama) |
| `SKILL.md` | AI ajan talimatı |
| `.gitignore` | kimlik dosyalarını repo dışında tutar |

## Güvenlik

`gdrive_cookies.txt` ve `gdrive_token.txt` Google hesabınızın anahtarıdır;
asla repoya eklemeyin, kimseyle paylaşmayın. Tarayıcıdan çıkış yapmak
cookie oturumunu öldürür — export aldıktan sonra çıkış yapmayın.
