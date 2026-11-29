# SKILL — Cloud_Yandex: Yandex Disk Aracı (AI Ajan Talimatı)

Bu dosya, bir AI ajanına (GLM, Claude, GPT vb.) Yandex Disk dosya işlemlerini
**kod yazmadan**, hazır `yandex_tool.py` aracıyla nasıl yapacağını öğretir.
Kullanıcı bir yükleme/indirme istediğinde araç sıfırdan kodlanmamalı; bu skill
uygulanır.

| Özellik | Değer |
|---|---|
| Araç dosyası | `yandex_tool.py` (tek dosya) |
| Token alma yardımcısı | `get_token.py` (tek dosya) |
| Bağımlılık | **Yok** — yalnızca Python 3.7+ standart kütüphanesi |
| İndirme (ham) | https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/Cloud_Yandex/yandex_tool.py |
| Depo | https://github.com/0xByteDeveloper/AI_TOOLS/tree/main/Cloud_Yandex |
| API | Yandex Disk REST (`cloud-api.yandex.net`) |

## 1) Kurulum (tek komut)

```bash
curl -fsSL -o yandex_tool.py https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/Cloud_Yandex/yandex_tool.py
curl -fsSL -o get_token.py   https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/Cloud_Yandex/get_token.py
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

Bazen de "ClientID / Client secret" ya da **tarayıcı cookie'ları** verir.
**Dikkat — gerçek API testleriyle doğrulanmış gerçekler:**

| Verilen | Disk API'de işe yarar mı? | Yapılacak şey |
|---|---|---|
| OAuth token (`y0__...` / `y0_Ag...`) | ✅ EVET — tek geçerli kimlik | doğrudan kullan |
| Tarayıcı cookie'ları | ⚠️ Doğrudan HAYIR (API 401 verir), AMA `get_token.py` ile otomatik OAuth token'a çevrilebilir | `get_token.py --cookies` çalıştır |
| ClientID + Client secret | ❌ HAYIR — bunlarla alınan app token'ı kullanıcı verisine yetkisiz (401) | kullanıcıdan token/cookie iste |

### a) Token mesajda verilmişse

```bash
echo "y0__wgBE..." > yandex_token.txt
python3 yandex_tool.py info        # doğrulama: kota + kullanıcı görünmeli
```

### b) Tarayıcı cookie'ları verilmişse (otomatik yöntem)

Kullanıcı `disk.yandex.com.tr` adresindeki cookie'ları kopyalayıp verdiyse
(JSON ya da `k=v; k=v` metni), cookie'yi `cookies.json` dosyasına kaydedin ve:

```bash
python3 get_token.py --cookies cookies.json
# → oauth onay formu otomatik onaylanır, gerçek OAuth token alınır,
#   yandex_token.txt'e yazılır ve Disk API ile doğrulanır.
python3 yandex_tool.py info
```

- Cookie'ler hesabın TAM OTURUMUDUR; asla repoya commit etmeyin, loga yazmayın
  (`.gitignore` cookies.json'ı kapsar).
- "Oturum bulunamadı" hatası: cookie süresi dolmuş → kullanıcıdan güncel cookie iste.

### c) Token yoksa / 401 alındıysa

```bash
python3 yandex_tool.py auth-device
# Çıkan bağlantıyı (https://ya.ru/device) ve kodu kullanıcıya iletin,
# onaylamasını bekleyin. Araç token'ı otomatik alıp
# yandex_token.txt + yandex_auth.json dosyalarına yazar.
```

Alternatif: `python3 get_token.py` yetkilendirme URL'si basar; kullanıcı
tarayıcıda onayladıktan sonra son URL'yi `get_token.py --paste` ile işleyin.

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
python3 yandex_tool.py list / --recursive          # tüm alt klasörler dahil
python3 yandex_tool.py list /yedekler --limit 100
python3 yandex_tool.py exists /deneme.zip          # var mi? (exit 3 = yok)
python3 yandex_tool.py mkdir /yedekler/2026        # üst klasörler dahil
python3 yandex_tool.py move /proje.zip /arsiv/proje.zip   # üst klasörler açilir
python3 yandex_tool.py copy /proje.zip /yedek/proje.zip   # üst klasörler açilir
python3 yandex_tool.py rename /deneme.zip yeni.zip # isim degistir (yerinde)
python3 yandex_tool.py delete /eski.zip            # çöp kutusuna
python3 yandex_tool.py delete /eski.zip --permanently   # direkt kalici sil
python3 yandex_tool.py trash-list                  # çöp kutusu içerigi
python3 yandex_tool.py trash-restore trash:/eski.zip    # çöpten geri yükle
python3 yandex_tool.py trash-delete trash:/eski.zip     # çöpten KALICI sil
python3 yandex_tool.py empty-trash                 # çöp kutusunu tamamen bosalt
python3 yandex_tool.py publish /proje.zip          # herkese açik bağlanti
python3 yandex_tool.py unpublish /proje.zip
python3 yandex_tool.py save-url https://site.com/dosya.zip /arsiv/dosya.zip
# save-url: dosyayı önce İNDİRMEDEN Yandex'in sunucusuna çeker
python3 yandex_tool.py auth-refresh                # token yenile (refresh token ile)
```

### "diskimdeki dosya ve klasörlerin isimlerini göster"

```bash
python3 yandex_tool.py list /               # kök klasör
python3 yandex_tool.py list /yedekler       # belirli bir klasör
python3 yandex_tool.py list / --recursive   # TÜM alt klasörler (ağaç görünümü)
```

`--json` ile her ögenin tam yolu (`disk:/...`) da gelir.

### "şunun adını değiştir"

```bash
python3 yandex_tool.py rename /deneme.zip yeni.zip
```

- Yeni ad düz bir ad olmalı (`/` içeremez; başka klasöre taşımak için `move`).
- Aynı adda öge varsa exit 4 gelir; üzerine yazmak istiyorsa `--overwrite`.

### "sil" + "çöpten de sil"

```bash
python3 yandex_tool.py delete /eski.zip                 # 1) çöp kutusuna atar
python3 yandex_tool.py trash-list                       # 2) çöpte ne var?
python3 yandex_tool.py trash-restore trash:/eski.zip    # geri getirmek istersen
python3 yandex_tool.py trash-delete trash:/eski.zip     # çöpten KALICI sil
python3 yandex_tool.py empty-trash                      # çöp kutusunun TAMAMINI boşalt
```

- `trash-delete` / `trash-restore` yolları `trash:/` ile başlar. Yandex çöpteki
  ögeleri `<ad>_<40-hex-hash>` olarak yeniden adlandırır; araç **düz adı
  otomatik çözümler** — `trash:/eski.zip` yazmanız yeterli (hash'li gerçek
  yolu kendisi bulur). Aynı adlı birden çok öge varsa en son silinen seçilir.
- Kalıcı silme geri alınamaz: kullanıcı açıkça istemedikçe `delete`
  (çöpe atma) tercih et; `trash-delete`/`empty-trash`/`--permanently`
  öncesi kullanıcıdan teyit al.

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
- Kalıcı silme (`--permanently`, `trash-delete`, `empty-trash`) geri alınamaz:
  kullanıcı açıkça istemedikçe kullanma; şüphede kal çöpe at (`delete`).
- Token'ın süresi biterse (401): önce `auth-refresh` dene; olmazsa
  kullanıcıya `auth-device` çıktısındaki bağlantıyı gönderip onay iste.

## 6) Güvenlik notu

- OAuth token, hesabın Disk erişimidir: sadece dosya/ortam değişkeni olarak
  taşı, ekrana gereksiz yere yazma.
- `--no-save` bayrağı ile auth komutları token'ı diske yazmadan sadece
  çıktı verir (token'ı bellekte tutmak isteyen ajanlar için).
