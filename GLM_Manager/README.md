# GLM_Manager

chat.z.ai (GLM) hesap yöneticisi — **tek dosya, sıfır bağımlılık**.
Kullanıcının KENDİ hesabıyla, tamamen resmi chat.z.ai API uçları üzerinden:

```
x1  GİRİŞ     token (JWT) VEYA 30 günlük __Secure-owui_refresh cookie'si ile
              hesaba gir; token dolsa bile oturumdan otomatik yenile
x2  SOHBET    başlıkları listele + seçilen sohbetin TAM içeriğini kronolojik
              çek: Thought Process, Ran N Commands (araç çağrıları), Plan,
              dosya ekleri dahil
x3  DOSYA     görev dosyaları (storage/versions) + workspace ağacı (web-dev)
              + sohbet ekleri: listele ve bilgisayara indir
x4  SANDBOX   pod listesi/durumu, bağlan (up) / kopar (down), git geçmişi ve
              EFSANE ÖZELLİK: sıfırlanmış/uyuyan sandbox'ı yeniden bağlayıp
              dosyalarını KURTAR
```

## Neden bu araç var

| Sorun | Çözüm |
|---|---|
| z.ai token'ı 1 saatte döler | `__Secure-owui_refresh` (30 gün) her istek öncesi otomatik yeniler |
| z.ai Aralık 2026'da `auths/refresh`'e CSRF koruması ekledi — zai-orchestrator v2.14.1 bu yüzden **yenileyemez** | her istekte `X-WebUI-CSRF: 1` başlığı (canlı test: 12/12 hesap yenilendi) |
| Web arayüzünde eski sohbeti okumak uzun | tek komutla tüm sohbet (düşünce + komutlar) kronolojik txt/md/json |
| Görevde üretilen dosyaya panel açılmadan ulaşmak | `taskfiles` (storage/versions) + `wsfiles` (workspace) + `download` (ekler) |
| Sandbox sıfırlanınca dosyalar "kaybolur" | aslında sunucuda tutulur: `sandbox recover` saniyeler içinde diriltip indirir (35 günlük sandbox canlı testte kurtarıldı) |

## Kurulum

```bash
curl -fsSL -o glm_manager.py https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/GLM_Manager/glm_manager.py
python3 glm_manager.py --help      # Python 3.7+, başka hiçbir şey gerekmez
```

## Hızlı başlangıç

```bash
# 1) GİRİŞ — 30 günlük cookie tek başına yeter (chat.z.ai → F12 → Cookies → __Secure-owui_refresh)
python3 glm_manager.py login --owui "COOKIE_DEGERI"
#    VEYA token ile:
python3 glm_manager.py login --token "eyJ..." --owui "COOKIE_DEGERI"
#    VEYA zai-orchestrator mağazanı içe aktar:
python3 glm_manager.py login --accounts accounts.json --refresh

# 2) SOHBETLER
python3 glm_manager.py chats --limit 20
python3 glm_manager.py chats --chat CHAT_ID --out sohbet.txt    # TAM döküm: düşünce + komutlar dahil
python3 glm_manager.py chats --archive yedek/ --pages 3        # tüm sohbetleri dosyalara dök

# 3) DOSYALAR
python3 glm_manager.py taskfiles --chat CHAT_ID --download --out dosyalar/
python3 glm_manager.py wsfiles   --chat CHAT_ID --download --out workspace_yedegi/
python3 glm_manager.py download  --file-id FILE_ID --out rapor.pdf

# 4) SANDBOX
python3 glm_manager.py sandbox list
python3 glm_manager.py sandbox recover --chat CHAT_ID --out kurtarilan/

# 5) KOTA / MODEL
python3 glm_manager.py quota
python3 glm_manager.py models
```

## Komut haritası

| Komut | Ne yapar | Kritik bayraklar |
|---|---|---|
| `login` | hesap ekle | `--token`, `--owui`, `--accounts`, `--only`, `--refresh` |
| `status` | hesap/token/oturum tablosu | `--live` (her hesaba 1 canlı istek) |
| `refresh` | token'ı 30 günlük oturumdan yenile | `--all` |
| `use` / `logout` | aktif hesabı seç / sil | `--id`, `--all` |
| `chats` | liste VEYA tek sohbet dökümü | `--chat`, `--clean`, `--format txt\|md\|json`, `--raw`, `--out`, `--archive`, `--pages` |
| `search` | başlıkta ara | `--deep` (içerikte de), `--pages` |
| `taskfiles` | görev üretimi dosyaları | `--download`, `--all-folders`, `--out`, `--msg`, `--scan` |
| `wsfiles` | workspace ağacı + indirme | `--download`, `--out`, `--path`, `--json` |
| `download` | sohbet eki indir | `--file-id` veya `--url`, `--out` |
| `sandbox` | list / status / up / down / history / recover | `--chat`, `--out`, `--no-up` |
| `quota` / `models` | mesaj hakkı / model listesi | — |

Global bayraklar: `--store` (mağaza dosyası), `--token`, `--owui`, `--account`,
`--proxy`, `--debug`, `--timeout`.

## Kullanılan chat.z.ai uçları (zai-orchestrator v2.14.1 + glm-model-switcher v2'yi aştık)

```
POST   /api/v1/auths/refresh                    — Cookie: __Secure-owui_refresh (+X-WebUI-CSRF: 1)
GET    /api/v1/chats/?page=N&type=all...        — sohbet listesi
GET    /api/v1/chats/{id}                       — sohbet ağacı (içerik yok)
POST   /api/v1/chats/{id}/messages/batch        — içerikler ({ids:[...]}, 30'luk paket)
GET    /api/v1/storage/versions/{msgId}/files   — görev dosyaları listesi
GET    /api/v1/storage/versions/{msgId}/file    — görev dosyası içeriği
POST   /api/v1/web-dev/workspaces/files/ls-tree — workspace ağacı
POST   /api/v1/web-dev/workspaces/files/content — workspace dosyası içeriği
GET    /api/v1/web-dev/workspaces/user-fc       — bağlı (sıcak) sandbox'lar
POST   /api/v1/web-dev/workspaces/status        — pod durumu
POST   /api/v1/web-dev/workspaces/up            — sandbox bağla/dirilt (SSE)
DELETE /api/v1/web-dev/workspaces/{chatId}      — sandbox kopar
GET    /api/v1/web-dev/workspaces/git/log       — çalışma geçmişi
GET    /api/v1/files/{id}/content               — sohbet eki
GET    /api/v1/dashboard/feature-quota/summary  — kota
GET    /api/models                              — model listesi
```

## Mekanizma notları (canlı testle bulunan z.ai gerçekleri)

1. **Token 1 saat; owui 30 gün.** Her istek öncesi bitişe <5 dk kalmışsa
   otomatik yenilenir; 401/403'te bir kez yenileyip istek tekrar edilir.
   Bearer'sız refresh çağrısı her zaman yeni token basar (Bearer'lı aynen
   geri dönebilir — orchestrator v2.14.1 bulgusu).
2. **CSRF**: Aralık 2026'dan itibaren `auths/refresh` başlıksız çağrıya
   `403 CSRF_HEADER_REQUIRED` döner → araç `X-WebUI-CSRF: 1` gönderir
   (chat.z.ai kök HTML'sindeki bootstrap'ten bulundu).
3. **Sıcak/soğuk pod**: `user-fc` yalnızca ayakta olan pod'ları listeler.
   Soğuyan sandbox kaybolmaz — `workspaces/up` "existing" ile anında dirilir,
   dosyalar son git commit'inden geri gelir. 35 gün sonra bile (test edildi).
4. **Eski rev içerik yok**: `files/content`'in `rev` parametresi yok sayılır
   (sahte rev bile HEAD döner — test edildi); kurtarma = son kayıtlı durum.
5. **Soğuk OSS eki**: uzun süre dokunulmamış `/files/{id}/content` önce dosya
   KAYDI (JSON) döner; araç içerik gelene dek bekleyip yeniden dener
   (`OSS_SOGUK` = birkaç saniye sonra tekrar dene).

## Güvenlik / mahremiyet

- Yalnızca kullanıcının kendi kimlik bilgileriyle çalışır; hiçbir veri üçüncü
  tarafa gitmez, uçlar chat.z.ai'nin kendisidir.
- Mağaza (`glm_accounts.json`) `chmod 600` ile yazılır, `.gitignore`'dadir.
- `status` çıktısı token'ı göstermez (yalnız kalan süre).

## Canlı test raporu (17.12.2026)

12 gerçek hesapla uçtan uca: içe aktar 12/12 · `refresh --all` **12/12** ·
`status --live` CANLI · 356 KB / 151 mesajlık sohbet dökümü (11,2 MB txt) ·
taskfiles: 4,9 MB exe birebir indirildi (PE32+ doğrulandı) · wsfiles: 2388
dosyalık ağaç + 13 dosya klasör yapısıyla · sohbet eki: md + png (1458×866)
· **kurtarma: 35 gün önce sıfırlanmış sandbox diriltildi, 34 dosya geri geldi**
· sahte owui ile giriş → düzgün `OTURUM_YOK` hatası. Ayrıntı:
[kök TEST_RESULTS.md](../TEST_RESULTS.md) §18.

## Dosyalar

| Dosya | İçerik |
|---|---|
| `glm_manager.py` | aracın kendisi (tek dosya, ~2.3K satır, stdlib) |
| `SKILL.md` | AI ajan talimatı (ajanlar bunu okur) |
| `README.md` | bu dosya |
| `.gitignore` | `glm_accounts.json` vb. kimlik dosyalarını repodan uzak tutar |
