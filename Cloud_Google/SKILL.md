# SKILL — Cloud_Google: Google Drive Aracı (AI Ajan Talimatı)

Bu dosya, bir AI ajanına (GLM, Claude, GPT vb.) Google Drive dosya
işlemlerini **kod yazmadan**, hazır `gdrive_tool.py` aracıyla nasıl
yapacağını öğretir. Kullanıcı yükleme/indirme/listeleme istediğinde araç
sıfırdan kodlanmamalı; bu skill uygulanır. **OAuth client kurulumu,
consent screen, redirect URI yok** — kimlik doğrulama cookie→token mint
üzeridir.

| Özellik | Değer |
|---|---|
| Araç dosyası | `gdrive_tool.py` (tek dosya) |
| Tarayıcı yardımcısı | `gpack_console.js` (F12 script) |
| Bağımlılık | **Yok** — yalnızca Python 3.7+ standart kütüphanesi |
| İndirme (ham) | https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/Cloud_Google/gdrive_tool.py |
| Depo | https://github.com/0xByteDeveloper/AI_TOOLS/tree/main/Cloud_Google |
| API | Google Drive REST v3 (`googleapis.com/drive/v3`) |

## 1) Kurulum (tek komut)

```bash
curl -fsSL -o gdrive_tool.py      https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/Cloud_Google/gdrive_tool.py
curl -fsSL -o gpack_console.js    https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/Cloud_Google/gpack_console.js
python3 gdrive_tool.py --help
```

## 2) Kimlik nasıl bulunur ve verilir

Araç token'ı şu **öncelik sırasıyla** arar (ilk bulduğunu kullanır):

1. `--token` / `-t` argümanı
2. `GDRIVE_TOKEN` ortam değişkeni
3. çalışma klasöründe `gdrive_token.txt` veya `token.txt` (ilk boş olmayan satır)
4. `.gdrive_token_cache.json` önbelleği (mint edilmiş token, ~1 saat)
5. **mint**: cookie'lerden otomatik token üretimi (aşağıda)

**Dikkat — canlı API testleriyle doğrulanmış gerçekler:**

| Verilen | Drive API'de işe yarar mı? | Yapılacak şey |
|---|---|---|
| OAuth access token (`ya29....`) | ✅ EVET — resmi Drive v3 ile tam yetenek | `gdrive_token.txt`'e yaz |
| Tarayıcı cookie'leri (SID, HSID, SSID, SAPISID, __Secure-1PSID...) | ⚠️ Doğrudan HAYIR, AMA araç bunları `iframerpc issueToken` ile **gerçek ya29 token'a çevirir** | `gdrive_cookies.txt`'e kaydet, `auth-test` çalıştır |
| SAPISIDHASH / Drive iç API (v2internal) | ⚠️ Deneysel — Drive web'in kendi yöntemi | yalnızca tanı gerektiğinde |
| Google OAuth ClientID + secret | ❌ gereksiz — bu araç OAuth client KURMAZ | - |

### a) Token mesajda verilmişse (en hızlı)

```bash
echo "ya29.a0Af..." > gdrive_token.txt
python3 gdrive_tool.py auth-test     # kullanıcı adı + kota görünmeli
```

Token ~1 saat geçerlidir; süresi dolunca cookie varsa araç otomatik yeniler.

### b) Tarayıcı cookie'leri verilmişse (kalıcı yöntem)

Kullanıcı `.google.com` + `drive.google.com` cookie export'u verdiyse
(EditThisCookie JSON'u, `{domain:{k:v}}` JSON'u, `k=v; k=v` metni veya
Netscape formatı — hepsi kabul edilir):

```bash
# cookie'yi kaydet (ör. kullanıcı mesaja JSON yapıştırdıysa)
cat > gdrive_cookies.txt <<'EOF'
[{"name":"SID","value":"..."},{"name":"HSID","value":"..."},...]
EOF

# GAIA (hesap numarası) gerekiyor — GPACK çıktısından ya da myaccount'tan
# otomatik bulunur; bulunamazsa elle ver:
echo "108100827861020766651" > gdrive_gaia.txt

python3 gdrive_tool.py auth-test
# → [5] Cookie→token mint: BAŞARILI — token: ya29...
# → [6] Drive v3 doğrulama: kullanıcı + kota
```

**Mint nasıl çalışır:** `accounts.google.com/o/oauth2/iframerpc?action=issueToken`
çağrısı, Google Cloud SDK birinci parti client'ı (`32555940559.apps.googleusercontent.com`)
+ `drive` scope ile cookie oturumunu gerçek bir OAuth token'a çevirir.
Bu kombinasyon canlı API testleriyle doğrulanmıştır; `drive.file`,
`drive.readonly`, `mail`, `youtube` gibi scope'lar bu client'ta **kayıtlı
değildir** (403 `restricted_client` döner) — yalnızca `drive`,
`cloud-platform`, `openid`, `userinfo.email` geçerlidir.

**"Tek seferlik izin" gerekebilir:** mint `consent`/`access_denied` hatası
verirse kullanıcıdan şu tek seferlik adımı iste:

```bash
python3 gdrive_tool.py consent-url
# çıkan adresi tarayıcıda (giriş yapılı hesapla) aç → "Google Cloud SDK"
# izin ekranında İZİN VER → localhost yönlendirme hatası ÖNEMSİZ.
# Sonra auth-test tekrar: mint artık kalıcı olarak sessiz çalışır.
```

### c) Hiçbir şey verilmemişse → GPACK script'ini iste

Kullanıcıya `gpack_console.js` içeriğini ver ve şöyle de:

> 1. `https://accounts.google.com`'u aç (giriş yapılı olsun), F12 > Console
> 2. Kodu yapıştır (Chrome "allow pasting" isterse yazıp Enter, tekrar yapıştır)
> 3. Mavi `GPACK> {...}` satırı panoya kopyalanır — o satırı bana gönder
> 4. Aynı şeyi `https://drive.google.com`'da da bir kez yap

GPACK çıktısında:
- `minted.token` varsa → `gdrive_token.txt`'e yaz, `auth-test` ile doğrula — **bitti**
- `mint` hataları `invalid login_hint` ise → cookie'ler ölü, güncel export iste
- `consent` benzeri hata → `consent-url` akışını uygula
- `gaia` değeri → `gdrive_gaia.txt`'e yaz
- `bearer` yakalandıysa → geçerli bir ya29 var demektir, direkt kullan

## 3) Yetenekler ve komutlar

| İstek (doğal dil) | Komut |
|---|---|
| "Drive'ı listele / içinde ne var" | `python3 gdrive_tool.py list /` |
| "deneme klasörü oluştur" | `python3 gdrive_tool.py mkdir /deneme` |
| "deneme.zip'i deneme klasörüne yükle" | `python3 gdrive_tool.py upload deneme.zip /deneme/deneme.zip` |
| "deneme.zip'i indir" | `python3 gdrive_tool.py download /deneme/deneme.zip .` |
| "ismini arsiv.zip yap" | `python3 gdrive_tool.py rename /deneme/deneme.zip arsiv.zip` |
| "yedekler klasörüne taşı" | `python3 gdrive_tool.py move /deneme/arsiv.zip /yedekler` |
| "sil" (çöpe) | `python3 gdrive_tool.py rm /deneme/deneme.zip` |
| "kalıcı sil" | `python3 gdrive_tool.py rm /deneme/deneme.zip --hard` |
| "çöp kutusunu göster/boşalt" | `trash-list` / `empty-trash` |
| "kaç GB kaldı / hesap bilgisi" | `info` |
| "alt klasörlerle birlikte listele" | `list /deneme --recursive` |

Notlar:
- Yol her zaman `/` ile başlar; klasörler `/deneme`, dosyalar `/deneme/x.zip`.
- `upload` 5 MB altı tek istekte, üstü **resumable** (8 MB parça) ile yükler.
- Google-native dosyalar (Docs/Sheets/Slides) indirilirken otomatik
  docx/xlsx/pptx'e çevrilir.
- `--mkdirs` ile hedef klasör yoksa otomatik oluşturulur.
- Dosya ID'si doğrudan da verilebilir (son yol parçası ID ise).

## 4) Canlı doğrulama akışı (yeni kurulumda bir kez)

```bash
python3 gdrive_tool.py auth-test          # kimlik matrisi
python3 gdrive_tool.py info               # hesap + kota
python3 gdrive_tool.py mkdir /deneme      # test klasörü
python3 gdrive_tool.py upload deneme.zip /deneme/deneme.zip
python3 gdrive_tool.py list /deneme
python3 gdrive_tool.py download /deneme/deneme.zip /tmp/
```

## 5) Sorun giderme

| Belirti | Neden | Çözüm |
|---|---|---|
| mint: `invalid login_hint` | cookie oturumu ölmüş ya da GAIA yanlış | güncel cookie export'u al; GAIA'yı GPACK'ten doğrula |
| mint: `restricted_client` | client/scope uyuşmuyor | `GDRIVE_CLIENT_ID`/`GDRIVE_ORIGIN` ortam değişkenlerini kontrol et |
| mint: consent/izin hatası | hesap bu client'a hiç izin vermemiş | `consent-url` akışı (tek seferlik İzin ver) |
| 401 (v3 çağrılarında) | token ~1 saatte öldü | cookie varsa araç otomatik yeniler; yoksa yeni token/GPACK iste |
| `Google oturum sayfasına yönleniyor` | cookie'ler çıkış yapılmış | kullanıcıdan yeni export; tarayıcıdan ÇIKIŞ YAPMAMASINI söyle |

## 6) Güvenlik

- Cookie'ler Google hesabının **TAM OTURUMUDUR**; asla repoya commit
  etmeyin, loga/çıktıya yazmayın (`.gitignore` bunları kapsar).
- `gdrive_token.txt`, `gdrive_cookies.txt`, `gdrive_gaia.txt`,
  `.gdrive_token_cache.json` dosyaları repoya eklenmez.
- Cookie'yi yalnızca kullanıcının açık talimatıyla işleyin.
