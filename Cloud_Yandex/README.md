# Cloud_Yandex — Yandex Disk Komut Satırı Aracı

Tek dosyalık, **sıfır bağımlılıklı** (yalnızca Python 3.7+ standart
kütüphanesi) Yandex Disk istemcisi. İnsanlar ve özellikle **AI ajanları**
için tasarlandı: GLM/Claude/GPT gibi bir ajan bu araç sayesinde Yandex
Disk'e dosya yükleme, indirme ve yönetim işlemlerini kod yazmadan saniyeler
içinde yapabilir.

AI ajanı için kullanım kılavuzu: [SKILL.md](SKILL.md)

## Öne çıkanlar

- **Yükleme / indirme** — büyük dosyalarda akış (streaming) + ilerleme raporu
- **Kota bilgisi** — toplam / kullanılan / boş alan (`info`)
- **Dosya yönetimi** — listele (`-R` ile tüm alt klasörler), klasör aç,
  isim değiştir, sil, taşı, kopyala
- **Çöp kutusu** — listele, geri yükle, tek ögeyi kalıcı sil veya tamamını
  boşalt (`trash-list`, `trash-restore`, `trash-delete`, `empty-trash`)
- **Yayınlama** — dosyaya herkese açık bağlantı ver (`publish`)
- **URL'den diske** — dosyayı bilgisayara indirmeden Yandex'e çektir (`save-url`)
- **OAuth dahili** — cihaz akışı (`auth-device`), kod değişimi (`auth-code`),
  token yenileme (`auth-refresh`); uygulama kimlik bilgileri gömülü
- **Cookie'den token** — `get_token.py --cookies cookies.json`: tarayıcı
  cookie'leriyle OAuth onayını otomatik verir, gerçek token'ı alıp
  doğrular (gerçek API üzerinde test edildi)
- **Ajan dostu** — `--json` makine çıktısı, anlamlı çıkış kodları, otomatik
  yeniden deneme (429/5xx), token'ı argüman/ortam değişkeni/dosyadan bulma
- **Bağımlılık yok** — `pip install` gerekmez

## Kurulum

```bash
curl -fsSL -o yandex_tool.py https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/Cloud_Yandex/yandex_tool.py
python3 yandex_tool.py --help
```

## Token

Araç token'ı şu sırayla arar: `--token` -> `YANDEX_DISK_TOKEN` ortam
değişkeni -> `yandex_token.txt` / `token.txt` -> `yandex_auth.json` ->
`~/.yandex_disk_token` vb. Örnek:

```bash
echo "y0_AgAAAAA..." > yandex_token.txt
python3 yandex_tool.py info
```

Token edinme yolları (önemli gerçekler gerçek API testleriyle doğrulandı —
ClientID/secret ile alınan app token'ı Disk'e erişemez, cookie'ler API'ye
DOĞRUDAN gönderilemez ama token'a çevrilebilir):

1. **Kullanıcıdan almak** — en hızlısı; kullanıcı OAuth token'ını mesajla verir
   (`Yandex Token: y0__...`).
2. **Tarayıcı cookie'lerinden** — `python3 get_token.py --cookies
   cookies.json` → onay formu otomatik onaylanır, token `yandex_token.txt`
   dosyasına yazılır ve Disk API ile doğrulanır.
3. **Cihaz akışı** — `python3 yandex_tool.py auth-device`; çıkan kodu
   `https://ya.ru/device` adresinde onaylayın, araç token'ı alıp kaydeder.
4. **Yetkilendirme kodu** — `auth-url` ile açılan sayfada izin verin,
   yönlendirme adresindeki `?code=...` değerini `auth-code <KOD>` ile
   değiştirin (uygulamada Redirect URI tanımlı olmalı).

Gömülü uygulama kimlik bilgileri (`ClientID` / `Client secret`) yalnızca
OAuth akışlarında kullanılır; hesap erişimi sağlamaz (hesap erişimi için
kullanıcının onayıyla alınan token gerekir). Farklı bir Yandex OAuth
uygulaması kullanmak isterseniz: `--client-id` / `--client-secret` veya
`YANDEX_CLIENT_ID` / `YANDEX_CLIENT_SECRET` ortam değişkenleri.

## Komut referansı

| Komut | Örnek | Açıklama |
|---|---|---|
| `info` | `yandex_tool.py info` | Kota: toplam/kullanılan/boş alan, kullanıcı |
| `upload` | `yandex_tool.py upload proje.zip -r /yedekler/ --overwrite` | Yerel dosyayı diske yükle (üst klasörler otomatik açılır) |
| `download` | `yandex_tool.py download /deneme.zip -o /tmp/` | Diskten dosyayı indir |
| `list` | `yandex_tool.py list / --recursive` | Klasör içeriği (`-R`: alt klasörler dahil) |
| `exists` | `yandex_tool.py exists /deneme.zip` | Yol var mı? (exit 3 = yok) |
| `mkdir` | `yandex_tool.py mkdir /a/b/c` | Klasör oluştur (üstler dahil) |
| `delete` | `yandex_tool.py delete /eski.zip --permanently` | Sil (varsayılan: çöp kutusu) |
| `rename` | `yandex_tool.py rename /deneme.zip yeni.zip` | İsmini değiştir (yerinde) |
| `trash-list` | `yandex_tool.py trash-list` | Çöp kutusu içeriği |
| `trash-restore` | `yandex_tool.py trash-restore trash:/eski.zip` | Çöpten geri yükle |
| `trash-delete` | `yandex_tool.py trash-delete trash:/eski.zip` | Çöpten kalıcı sil |
| `empty-trash` | `yandex_tool.py empty-trash` | Çöp kutusunu tamamen boşalt |
| `move` / `copy` | `yandex_tool.py move /a.zip /arsiv/a.zip` | Taşı / kopyala |
| `publish` | `yandex_tool.py publish /proje.zip` | Herkese açık bağlantı üret |
| `unpublish` | `yandex_tool.py unpublish /proje.zip` | Yayını kaldır |
| `save-url` | `yandex_tool.py save-url https://... /arsiv/x.zip` | URL'i diske sunucu tarafında çektir |
| `auth-url` | `yandex_tool.py auth-url` | OAuth yetkilendirme adresini yazdır |
| `auth-code` | `yandex_tool.py auth-code <KOD>` | Tek kullanımlık kodu token'a çevir |
| `auth-device` | `yandex_tool.py auth-device` | Cihaz akışı: onay bekler, token'ı kaydeder |
| `auth-refresh` | `yandex_tool.py auth-refresh` | Access token'ı yenile |
| `get_token.py` | `get_token.py --cookies cookies.json` | Cookie'den otomatik OAuth token (`--paste` ile manuel URL de)

**Uygulama izinleri:** Disk API'sinin tüm komutları çalışsın diye OAuth
uygulamasında `cloud_api:disk.read` + `cloud_api:disk.write` +
`cloud_api:disk.info` izinlerinin işaretli olması gerekir (bu deponun
uygulamasında zaten etkin). Eksikse `oauth.yandex.com.tr` → uygulama →
"Yandex.Disk REST API" bölümünden ekleyin.

Ortak bayraklar (alt komuttan önce veya sonra kullanılabilir):
`-t/--token`, `--json`, `--timeout`, `--retries`, `--client-id`,
`--client-secret`, `-q/--quiet`.

### Çıkış kodları

`0` başarı · `1` kullanım/genel · `2` kimlik doğrulama (401/403) ·
`3` bulunamadı (404) · `4` çakışma/zaten var (409) · `5` kota dolu (507) ·
`6` ağ/sunucu hatası

### Örnek oturum

```console
$ python3 yandex_tool.py info
User:   Ahmet Yılmaz (ayilmaz)
Total:  10.00 GB
Used:   5.12 GB (51.2%)
Free:   4.88 GB
Trash:  230.00 MB

$ python3 yandex_tool.py upload proje.zip --json
{
  "ok": true,
  "local": "proje.zip",
  "remote": "/proje.zip",
  "bytes": 10485760,
  "remote_size": 10485760
}

$ python3 yandex_tool.py download /deneme.zip
Downloaded: /deneme.zip -> deneme.zip (3.20 MB)
```

## Güvenlik notları

- OAuth token hesabınızın Disk erişimidir; paylaşmayın. `yandex_token.txt`,
  `token.txt` ve `yandex_auth.json` bu klasördeki `.gitignore` ile repoya
  girmeye karşı korunur.
- Repoda gömülü olan `ClientID` / `Client secret` çifti tek başına hesabınıza
  erişim sağlamaz; yalnızca OAuth akışlarında kullanılır. İsterseniz
  Yandex OAuth konsolundan uygulamayı silip yenisiyle değiştirebilir ve
  ortam değişkenleriyle araç üzerinden geçebilirsiniz.
- `--no-save` ile auth komutları token'ı diske yazmadan yalnızca çıktı verir.
- Tarayıcı cookie'leri hesabınızın TAM OTURUMUDUR (şifre gibidir):
  `cookies.json` dosyasını asla repoya koymayın, kimseyle paylaşmayın
  (`.gitignore` kapsamındadır); işiniz bitince tarayıcıda oturumu
  yenileyerek geçersiz kılabilirsiniz.

## Teknik notlar

- REST API: `https://cloud-api.yandex.net/v1/disk` (yükleme/indirme için
  API'nin verdiği geçici `href` adresleri kullanılır).
- OAuth: `https://oauth.yandex.ru` — cihaz akışı `POST /device/code` ve
  `POST /token` uç noktaları üzerinden doğrulanmıştır.
- 429 ve 5xx yanıtlarında üstel bekleme ile otomatik yeniden deneme;
  aktarım kesişirse indirme otomatik yeniden başlar (`.part` geçici dosyası
  üzerinden atomik kayıt).
- Yandex tarafında istek sınırları vardır; araç 429 yanıtlarında
  `Retry-After` başlığına saygı duyar.
