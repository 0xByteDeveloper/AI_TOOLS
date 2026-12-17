# SKILL — GLM_Manager: chat.z.ai Hesap Yöneticisi (AI Ajan Talimatı)

Bu dosya, bir AI ajanına (GLM, Claude, GPT vb.) kullanıcının **kendi**
chat.z.ai hesaplarını `glm_manager.py` aracıyla kod yazmadan nasıl
yöneteceğini öğretir: hesaba giriş (x1), sohbet dökümü (x2), dosya indirme
(x3), sandbox kurtarma (x4). Kullanıcı "sohbetimi çek", "sandbox'taki
dosyaları indir", "eski sandbox'ı kurtar" dediğinde araç sıfırdan
kodlanmamalı; bu skill uygulanır.

| Özellik | Değer |
|---|---|
| Araç dosyası | `glm_manager.py` (tek dosya) |
| Bağımlılık | **Yok** — yalnızca Python 3.7+ standart kütüphanesi |
| İndirme (ham) | https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/GLM_Manager/glm_manager.py |
| Depo | https://github.com/0xByteDeveloper/AI_TOOLS/tree/main/GLM_Manager |
| API | chat.z.ai (Open WebUI çatalı) — Bearer JWT (1 saatlik) + 30 günlük `__Secure-owui_refresh` |
| Doğrulama | 17.12.2026 canlı test — 12 hesap: refresh 12/12, sohbet/dosya/sandbox uçları gerçek veriyle |

## 0) ÖNEMLİ — kimlik bilgisi etiği

- Araç SADECE kullanıcının kendi hesap/token/cookie'siyle çalışır; kimlik
  bilgisi asla sohbet metnine yazılmaz, `glm_accounts.json` mağazasında
  (chmod 600) tutulur. Mağazayı repoya/ekrana yazma.
- Kullanıcı kimlik vermediyse **kendin üretme/uydurma**; istemeyi bekleyen
  "ipucu" satırlarını kullanıcıya göster.

## 1) Kimlik bilgisi nasıl bulunur ve verilir

Kullanıcı şu ikisinden birini (veya ikisini) verir:

1. **token** (JWT, `eyJ...` ile başlar) — chat.z.ai → F12 → Application →
   Cookies → `token`. **1 saatlik** yaşar.
2. **`__Secure-owui_refresh` değeri** (owui) — aynı yerde, `__Secure-owui_refresh`
   cookie'si. **30 günlük** yaşar; token dolduğunda aracı owui'den otomatik
   yeniler. → **owui tek başına YETERLİDİR**.
3. **zai-orchestrator mağazası** (`accounts.json`): `login --accounts` hepsini
   içe aktarır (token + owui + cookie jar).

Token/owui araçta şu öncelik sırasıyla çözülür:
`--token` > `--account <ad>` > mağazadaki aktif hesap > `GLM_TOKEN` ortam değişkeni.

## 2) Kurulum (tek komut)

```bash
curl -fsSL -o glm_manager.py https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/GLM_Manager/glm_manager.py
python3 glm_manager.py --help
```

## 3) Hesap işlemleri (x1)

```bash
# GİRİŞ — üç yoldan biri:
python3 glm_manager.py login --token "eyJ..." --owui "Vlh_..."   # token + oturum
python3 glm_manager.py login --owui "Vlh_..."                    # SADECE 30 günlük cookie (önerilen)
python3 glm_manager.py login --accounts accounts.json           # orchestrator mağazasını içe aktar
python3 glm_manager.py login --accounts accounts.json --refresh  # ...ve hemen hepsini yenile

# DURUM / YENİLEME
python3 glm_manager.py status                # token bitişine kalan süre + owui var mı
python3 glm_manager.py status --live         # her hesap için CANLI doğrulama (1 istek/hesap)
python3 glm_manager.py refresh --all         # tüm token'ları 30 günlük oturumdan yenile
python3 glm_manager.py refresh               # aktif hesabın token'ını yenile
python3 glm_manager.py use "Hesap 1"         # aktif hesabı değiştir
python3 glm_manager.py logout --id "Hesap 1" # hesabı mağazadan sil (--all: hepsi)
```

**Otomatik yenileme:** her API isteğinden önce token'ın bitişine 5 dakikadan az
kalmışsa ve owui varsa sessizce yenilenir; 401/403 gelirse de bir kez
yenilenip istek tekrar edilir. Ajanın refresh --all çalıştırması çoğu zaman
gerekmez.

**CSRF notu:** z.ai Aralık 2026'da `auths/refresh` ucuna CSRF koruması ekledi
(403 `CSRF_HEADER_REQUIRED`). Araç her istekte `X-WebUI-CSRF: 1` başlığı
gönderir — orchestrator v2.14.1 bu yüzden artık yenileyemez; bu araç yeniler
(canlı test 12/12).

## 4) Sohbet işlemleri (x2)

```bash
# LİSTE
python3 glm_manager.py chats --limit 20              # son sohbetler (başlık + id + model)
python3 glm_manager.py chats --pages 3               # 3 sayfa gez
python3 glm_manager.py search "kELIME"               # başlıklarda ara (--deep: içerikte de)

# TAM DÖKÜM — Thought Process + Ran N Commands DAHİL, kronolojik sırada
python3 glm_manager.py chats --chat CHAT_ID                          # ekrana txt
python3 glm_manager.py chats --chat CHAT_ID --out sohbet.txt         # dosyaya
python3 glm_manager.py chats --chat CHAT_ID --clean                  # düşünce/komutlar HARİÇ
python3 glm_manager.py chats --chat CHAT_ID --format md  --out s.md  # Markdown
python3 glm_manager.py chats --chat CHAT_ID --format json --raw --out s.json  # ham düğümler dahil
python3 glm_manager.py chats --archive klasor/ --pages 5             # TÜM sohbetleri dosyalara dök
```

Döküm formatı orchestrator'ın `chats_txt` çıktısıyla uyumlu: `[KULLANICI]/[AI]`
blokları, `── Thought Process ──`, `── Ran N commands ──` (araç adı + argüman +
çıktı özeti), `── Plan ──` maddeleri, `── Dosyalar ──` ekleri. İçerik
`messages/batch` deposundan 30'luk paketlerle çekilir, ağaç sırası korunur,
zaman damgalarıyla kronolojik düzeltme yapılır (orchestrator v2.10 mantığı).

## 5) Dosya işlemleri (x3)

```bash
# GÖREV DOSYALARI — sohbette üretilenler (PDF, zip, exe... her şey)
python3 glm_manager.py taskfiles --chat CHAT_ID                     # listele
python3 glm_manager.py taskfiles --chat CHAT_ID --all-folders        # download/ dışını da gör (tool-results, worklog)
python3 glm_manager.py taskfiles --chat CHAT_ID --download --out dn/  # klasör yapısıyla indir

# WORKSPACE DOSYALARI — sandbox kod ağacı (web-dev)
python3 glm_manager.py wsfiles --chat CHAT_ID                       # dosya ağacı
python3 glm_manager.py wsfiles --chat CHAT_ID --download --out ws/  # tümünü indir
python3 glm_manager.py wsfiles --chat CHAT_ID --download --out ws/ --path src  # alt klasör filtresi

# SOHBET EKLERİ — kullanıcı/AI'ın mesaja eklediği dosyalar
python3 glm_manager.py download --file-id FILE_ID --out isim.png
python3 glm_manager.py download --url "https://chat.z.ai/api/v1/files/ID/content"
```

NOT (canlı test bulgusu): `/api/v1/files/{id}/content` soğuk OSS dosyasında
önce dosya KAYDINI (JSON) dönderebilir; araç içerik gelene kadar bekleyip
yeniden dener, yine gelmezse `OSS_SOGUK` hatası verir — birkaç saniye sonra
tekrar dene.

## 6) Sandbox işlemleri (x4)

```bash
python3 glm_manager.py sandbox list                                   # bağlı (sıcak) sandbox'lar
python3 glm_manager.py sandbox status --chat CHAT_ID                  # pod durumu
python3 glm_manager.py sandbox up   --chat CHAT_ID                    # bağla / yeniden bağla
python3 glm_manager.py sandbox down --chat CHAT_ID                    # kopar
python3 glm_manager.py sandbox history --chat CHAT_ID                 # git çalışma geçmişi

# EFSANE: sıfırlanmış/uyuyan sandbox'ı DİRİLT + dosyalarını kurtar
python3 glm_manager.py sandbox recover --chat CHAT_ID --out kurtarilan/
```

`recover` akışı (hepsi canlı kanıtlandı):
1. `user-fc` kontrolü — **yalnızca AYAKTA (sıcak) pod'lar listelenir**; listede
   yoksa soğuk/sıfırlanmış demektir.
2. `workspaces/up` — workspace kaydı sunucuda tutulur; "existing" ile saniyeler
   içinde dirilir, dosyalar son commit'ten geri yüklenir.
3. `ls-tree` → tüm dosyalar klasör yapısıyla indirilir (HEAD = son commit).
4. Git geçmişi (`history`) bilgi amaçlı gösterilir.

CANLI KANIT: 35 gün önce sıfırlanmış bir sandbox (24.11 tarihli son commit)
`recover` ile diriltildi, 34 dosya (109 KB python, 74 KB zip...) eksiksiz
kurtarıldı. Eski SÜRÜM içeriği alınamaz: z.ai `files/content` ucundaki `rev`
parametresini sessizce yok sayar (sahte rev bile aynı içeriği döndürür —
test edildi); kurtarma her zaman en son kayıtlı durumu getirir.

## 7) Kota ve modeller

```bash
python3 glm_manager.py quota      # kalan/limit/sıfırlanma (agent_mode)
python3 glm_manager.py models     # glm-5.4, glm-5.3-flash...
```

## 8) Sorun giderme (ajan karar tablosu)

| Belirti | Neden | Yapılacak |
|---|---|---|
| `OWUI_YOK` | hesapta 30 günlük cookie yok | kullanıcıdan `__Secure-owui_refresh` iste |
| `OTURUM_YOK` (401/409) | owui ölmüş (30 gün doldu / çıkış yapılmış) | yeni owui isteyip `login --owui` |
| `HESAP_UYUSMAZLIGI` | owui başka hesaptan kopyalanmış | doğru hesabın cookie'sini iste |
| `TOKEN_GECERSIZ` | token dolmuş + owui yok | owui iste |
| `SOHBET_YOK` | sohbet silinmiş | 404 — başka sohbetle dene |
| `WS_YOK` / ağaç boş | pod kapalı ya da sohbet web-dev değil | `sandbox up --chat` sonra tekrar |
| `OSS_SOGUK` | dosya kaydı geldi, ikili gelmedi | birkaç saniye sonra aynı komut |
| `SANDBOX_UP_HATA` sınır | eşzamanlı 3 (ücretsiz) / hız sınırı | `sandbox list` → birini `down` → tekrar |
| HTTP 405/429/502/503 | z.ai WAF nefesi | araç kendisi bekleyip dener; yine olursa bekle |

## 9) Komut yardımı

Her komutun `--help`'i ve tüm uç noktaların kaynağı araç dosyasının
başındaki docstring'de: `python3 glm_manager.py --help`
