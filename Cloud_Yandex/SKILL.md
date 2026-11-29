# SKILL — Cloud_Yandex: Yandex Disk Aracı (AI Ajan Talimatı)

Bu dosya, bir AI ajanına (GLM, Claude, GPT vb.) Yandex Disk dosya işlemlerini
**kod yazmadan**, hazır `yandex_tool.py` aracıyla nasıl yapacağını öğretir.
Kullanıcı bir yükleme/indirme istediğinde araç sıfırdan kodlanmamalı; bu skill
uygulanır.

| Özellik | Değer |
|---|---|
| Araç dosyası | `yandex_tool.py` (tek dosya) |
| Bağımlılık | **Yok** — yalnızca Python 3.7+ standart kütüphanesi |
| İndirme (ham) | https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/Cloud_Yandex/yandex_tool.py |
| Depo | https://github.com/0xByteDeveloper/AI_TOOLS/tree/main/Cloud_Yandex |
| API | Yandex Disk REST (`cloud-api.yandex.net`) |

## 1) Kurulum (tek komut)

```bash
curl -fsSL -o yandex_tool.py https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/Cloud_Yandex/yandex_tool.py
python3 yandex_tool.py --help
```

## 2) Token nasıl bulunur ve verilir

Araç token'ı şu **öncelik sırasıyla** arar (ilk bulduğunu kullanır):

1. `--token` / `-t` argümanı
2. `YANDEX_DISK_TOKEN` ortam değişkeni
3. çalışma klasöründe `yandex_token.txt` veya `token.txt` (ilk boş olmayan satır)
4. `yandex_auth.json` (auth komutlarının kaydettiği dosya)
5. `~/.yandex_disk_token`, `~/.config/yandex-disk-tool/token.txt`

Kullanıcı token'ı genelde mesaj içinde verir:

> Yandex Token: y0_AgAAAAAxxxxxxxxxxxxxxxxxxxx

Bazen de "ClientID / Client secret" verir. **Dikkat:** ClientID ve Client
secret token DEĞİLDİR; bunlar OAuth akışında kullanılan uygulama kimlik
bilgileridir ve araç içinde hazırdır. Disk işlemleri için gerekli olan şey
OAuth token'dır. Token'ın başında "OAuth " yazıyorsa araç otomatik temizler.

Ajan için en pratik yöntem:

```bash
echo "y0_AgAAAAA..." > yandex_token.txt
python3 yandex_tool.py info        # doğrulama: kota + kullanıcı görünmeli
```

Token yoksa / 401 hatası alındıysa, kullanıcıdan yeni token isteyin VEYA
cihaz akışını başlatın (kullanıcı tarayıcıdan onaylar):

```bash
python3 yandex_tool.py auth-device
# Çıkan bağlantıyı (https://ya.ru/device) ve kodu kullanıcıya iletin,
# onaylamasını bekleyin. Araç token'ı otomatik alıp
# yandex_token.txt + yandex_auth.json dosyalarına yazar.
```

## 3) Görev sözlüğü: kullanıcı cümlesi -> komut

### "şu oluşturduğumuz proje.zip'i yandexe yükle"

```bash
python3 yandex_tool.py info                 # 1) boş alanı kontrol et
python3 yandex_tool.py upload proje.zip     # 2) /proje.zip olarak yükle
```

- Hedef yolu belirtmek için: `--remote /yedekler/proje.zip`
  (üst klasörler otomatik oluşturulur; mevcut bir klasör verilirse dosya
  adı korunarak içine atılır)
- Üstüne yazmak için: `--overwrite` (verilmedikse mevcut dosya korunur, exit 4)
- İlerleme stderr'e akar; script kullanımında `--json` ile makine okunur
  sonuç alınır.

### "yandex diskteki deneme.zip'i indir"

```bash
python3 yandex_tool.py download /deneme.zip
```

- Farklı kaydetmek için: `--out /tmp/deneme.zip`
- Yerel dosya varsa hata verir; üstüne yazmak için `--overwrite`.

### "diskte ne kadar yerim var?" / "normalde şuan 10 gb depolama ama 5 gb boş yer kaldı, istediğin gibi kullanabilirsin"

Kullanıcı kotayı kendi cümlesiyle söylediğinde bile **mutlaka** şu komutla
doğrulayın (bilgi bayat olabilir):

```bash
python3 yandex_tool.py info
# veya: python3 yandex_tool.py info --json
```

### Diğer işlemler

```bash
python3 yandex_tool.py list /                      # klasör içerigi
python3 yandex_tool.py list /yedekler --limit 100
python3 yandex_tool.py exists /deneme.zip          # var mi? (exit 3 = yok)
python3 yandex_tool.py mkdir /yedekler/2026        # üst klasörler dahil
python3 yandex_tool.py move /proje.zip /arsiv/proje.zip
python3 yandex_tool.py copy /proje.zip /yedek/proje.zip
python3 yandex_tool.py delete /eski.zip            # çöp kutusuna
python3 yandex_tool.py delete /eski.zip --permanently   # kalici sil
python3 yandex_tool.py publish /proje.zip          # herkese açik bağlanti
python3 yandex_tool.py unpublish /proje.zip
python3 yandex_tool.py save-url https://site.com/dosya.zip /arsiv/dosya.zip
# save-url: dosyayı önce İNDİRMEDEN Yandex'in sunucusuna çeker
python3 yandex_tool.py auth-refresh                # token yenile (refresh token ile)
```

## 4) Çıkış kodları ve aksiyonlar

| Exit | Anlam | Ajan aksiyonu |
|---|---|---|
| 0 | başarı | sonucu kullanıcıya bildir |
| 1 | kullanım/genel hata | komutu ve yolları kontrol et |
| 2 | kimlik doğrulama (401/403) | token geçersiz/süresi geçmiş: kullanıcıdan yeni token iste veya `auth-device` başlat; `auth-refresh` dene |
| 3 | bulunamadı (404) | `list` ile doğru yolu bul, kullanıcıya sor |
| 4 | çakışma/var (409) | `--overwrite` gerekli mi diye kullanıcıya sor |
| 5 | kota dolu (507) | `info` ile yeri kontrol et, gereksiz dosya sil (`delete`), kullanıcıyı bilgilendir |
| 6 | ağ/sunucu | araç zaten 3 kez dener; yine olursa bekleyip tekrar dene |

`--json` bayrağı her komutta çalışır: `{"ok": true, ...}` ya da
`{"ok": false, "error": {...}}` döndürür. Script/ajan kullanımında tercih edin.

## 5) Ajan davranış kuralları

- Yüklemeden önce `info` ile boş alanı kontrol et; dosya boyutunu
  (`stat`/`du`) boş alanla karşılaştır. Yetersizse kullanıcıya sor.
- Token'ı asla loglara, commit'lere veya kullanıcıya gereksiz yere
  tekrar yazma. `yandex_token.txt` ve `yandex_auth.json` `.gitignore`
  kapsamındadır; repoya ekleme.
- Uzak yollar daima `/` ile başlar (araç `disk:/` önekini ve `/`-sız
  yazımları da otomatik düzeltir).
- Kullanıcı "yandexe yükle" dediğinde hedef belirtmezse dosyayı disk
  köküne (`/dosyaadı`) yükle; yalnızca düzenli arşiv gerekiyorsa klasör aç.
- Token'ın süresi biterse (401): önce `auth-refresh` dene; olmazsa
  kullanıcıya `auth-device` çıktısındaki bağlantıyı gönderip onay iste.

## 6) Güvenlik notu

- OAuth token, hesabın Disk erişimidir: sadece dosya/ortam değişkeni olarak
  taşı, ekrana gereksiz yere yazma.
- `--no-save` bayrağı ile auth komutları token'ı diske yazmadan sadece
  çıktı verir (token'ı bellekte tutmak isteyen ajanlar için).
