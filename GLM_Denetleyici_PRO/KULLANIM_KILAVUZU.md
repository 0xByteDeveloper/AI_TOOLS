# KULLANIM KILAVUZU — GLM_Denetleyici_PRO v2.0

Operatör kılavuzu: kurulum, kimlik, tüm bayraklar, alt komutlar, senaryolar,
sorun giderme. (AI-yüzü özet: `SKILL.md`; hüküm hattı:
`skills/GOD_MOD_DENETCI_SKILL.md`.)

## 1. Kurulum (3 yol)

**A) sparse klasör indirme (önerilen — bütün repoyu indirme):**
```bash
git clone --filter=blob:none --no-checkout https://github.com/0xByteDeveloper/AI_TOOLS.git ai_tools
cd ai_tools && git sparse-checkout init --cone
git sparse-checkout set GLM_Denetleyici_PRO && git checkout main
```

**B) aracın kendi sparse'ı** (git yoksa zip-carve'a otomatik düşer):
```bash
python3 glm_denetci.py sparse --repo 0xByteDeveloper/AI_TOOLS --dirs GLM_Denetleyici_PRO
```
*(glm_denetci.py'yi önce raw'dan al: `curl -fsSL -o glm_denetci.py
https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/GLM_Denetleyici_PRO/glm_denetci.py`)*

**C) tek dosya (en kısa):** yukarıdaki curl tek komutu — 1 dosya, stdlib-only,
Python 3.8+; paket edisyonundaki HER bayrak aynı çalışır.

Kurulum sonrası doğrulama: `python3 glm_denetci.py version && python3 glm_denetci.py doctor`

## 2. Kimlik (3 kaynak, öncelik sırasıyla)

| Kaynak | Bayrak | Not |
|---|---|---|
| accounts.json deposu | `--accounts dosya --account SEÇİCİ` | glm-model-switcher v2 formatı; SEÇİCİ: `"Hesap 9"`, `"9"`, e-posta alt-dizesi |
| Elle token | `--token <JWT>` `--refresh <owui>` | token ~60 dk; bayatlayınca araç refresh ile yeniler (X-WebUI-CSRF:1) |
| Önbellek | `--state dosya` (default `glm_denetci_state.json`) | taze token 0600'a kaydedilir; sonraki koşumda otomatik |

**Token/refresh nereden alınır:** chat.z.ai'de oturum açıkken tarayıcı
DevTools → Application → Cookies → `__Secure-owui_refresh`; Network sekmesinde
herhangi bir `/api/v1/` isteğinin `Authorization: Bearer eyJ...` başlığı →
token. (Ayrıca `list-chats` alt komutu token'i 15 saniyede doğrular.)

GÜVENLİK: tokenler yalnız state dosyasına (0600) yazılır; döküm/raporlara
REDAKTÖR ile maske girer ([JWT-RED], github_pat_[RED], owui=[RED]).

## 3. Ana akış bayrakları

| Bayrak | Default | İş |
|---|---|---|
| `--chat` | — | sohbet linki VEYA chat id (`https://chat.z.ai/c/<uuid>`) |
| `--find-title` | — | linke erişilemiyorsa başlıkta kelime tara (virgülle) |
| `--tip` | 1 | 1 = mesaj+planlar; 2 = + düşünme + çalıştırılan komutlar + her şey |
| `--last` | 50 | analiz penceresi son N mesaj (0 = hepsi); TAM döküm her durumda yazılır |
| `--out` | glm_denetci_cikti | çıktı dizini |
| `--files` | kapalı | teslim edilen dosyaları İNDİR |
| `--filter` | — | `--files` ile: yalnız adında bu dize geçenler iner (liste yine TAM) |
| `--max-file-mb` | 4096 | dosya indirme üst sınırı |
| `--clone` | kapalı | tespit edilen repoları indir |
| `--clone-mode` | full | full = depth-1; sparse = `--sparse-dirs` klasörlerini seçici indir |
| `--sparse-dirs` | — | sparse modda virgüllü klasör listesi (ör: `src,docs`) |
| `--max-repo-mb` | 512 | üstündeki repolar tam klon yerine dürüstçe atlanır + reçete yazar |
| `--workspace` | kapalı | web-dev workspace ağacı + git log da çıkar |
| `--json` | kapalı | stdout tek JSON (AI zincirleri için) |
| `--state` | glm_denetci_state.json | token önbelleği |

## 4. Alt komutlar

```bash
glm_denetci.py sparse     --repo <url|o/r> --dirs a,b [--dest d] [--branch b] [--prefer zip|git]
glm_denetci.py list-chats --token ... [--refresh ...] [--limit 100] [--json]     # id bul
glm_denetci.py doctor     [--state f] [--accounts f]                             # öz-diyagnostik
glm_denetci.py version
```

`sparse` notu: `--cone` modu GitHub davranışı gereği kök-dosyaları da
getirir (README.md, .gitignore); yalnız klasör ağaçları seçilir.

## 5. Çıktı dosyaları (`--out`)

| Dosya | İçerik |
|---|---|
| `denetim_girdisi.md` | BEYNİN GİRDİSİ: son istek + son cevap birebir + MOD yönlendirme + envanter |
| `sohbet_tip{1,2}.md` | analiz penceresi dökümü (redakte) |
| `sohbet_tam_tip{1,2}.md` | TÜM kayıtlar (alternatif dallar dahil) |
| `sohbet_ham.json` | ham veri (0600 — token içerebilir; rapora alıntılanırken maskele!) |
| `LOOP_BULGULARI.md` | döngü-dedektörü: eko / tekrarlı iddia / erteleme / AÇIK maddeler / özür / 429 |
| `DOSYA_LISTESI.md` + `dosyalar/` | bütünlük sütunu: `TEMİZ (testzip) · N dosya · üst: ...` |
| `REPO_LISTESI.md` + `repolar/` | varlık/özel/dal/son push + klon yöntemi + dev-guard notları |
| `WORKSPACE_ENVANTERI.md` | `--workspace` ile: ls-tree + git log |
| `ozet.json` | mekanik sayılar (AI tüketime hazır) |

## 6. Senaryolar

**Tam MOD-D denetimi (önerilen ilk koşum):**
```bash
python3 glm_denetci.py --accounts accounts.json --account "Hesap 9" \
  --chat "https://chat.z.ai/c/<id>" --files --clone --out denetim_x
```
→ beyne: "skills/GOD_MOD_DENETCI_SKILL.md ile 6-faz denetimini koş, girdi:
denetim_x/denetim_girdisi.md"

**Hızlı tarama (indirmeler kapalı):** `--files`/`--clone` vermeksizin aynı
komut — liste + döküm + döngü raporu 1 dakikada iner.

**Derin denetim:** `--tip 2 --last 200 --workspace` (düşünce süreci + komutlar;
sohbet çok büyükse pencereyi artır).

**Yalnız belli zipler:** `--files --filter aegis` (seçici indirme; liste yine
tam).

**Dev repoda yalnız kaynak:** `--clone --clone-mode sparse --sparse-dirs src,include`

**Sohbet id bilinmiyorsa:** `glm_denetci.py list-chats --accounts ... --account "Hesap 9" | grep -i başlık`

## 7. Sorun giderme

| Belirti | Ne yap |
|---|---|
| `401` + "refresh başarısız" | owui ~30 günde bayatlar → chat.z.ai'den TAZE `__Secure-owui_refresh` (+ token) al; `doctor` state'i gösterir |
| "başlık eşleşmesi yok" | `list-chats` ile id'yi bul, `--chat` ile ver |
| GitHub API "BELİRSİZ (kota?)" | sandbox IP'si 60 ist/sa anonim kotayı tüketmiş → `GITHUB_TOKEN=... ` ortamıyla koş (araca yazma!) |
| Klon "çok büyük atlandı" | kasıt: 512MB+ devler saatleri yerir → `--clone-mode sparse --sparse-dirs <klasörler>` veya `--max-repo-mb` yükselt |
| ZIP satırı "BOZUK" | teslimat bozuk demektir — bulgu; yeniden indirmeyi dene: `--files --filter <ad>` |
| rar listesi "aracı yok" | sandbox'ta `unrar`/`7z` kurulu değilse rar yalnız listelenir; kur: `apt install unrar-free` vb. |
| Disk şişmesi | `--filter` kullan; büyük sohbetlerde `--files`'ı seçici tut (H9: 1119 dosya/6+GB olabilir) |
| Tekrarlanan kısa 403'ler | WAF geri çekilmesi: araç 1.2/2.4/3.6 sn uykular; 403 sürüyorsa IP değişimi (Net_VPN araçları) |

## 8. Beyne devir (mutlak kural)

Araç HÜKÜM VERMEZ. "Hangi tier / ne hatası / ne olmalıydı / ne yapmalı /
istediğimizin ne kadarı yapıldı" cevabı `skills/GOD_MOD_DENETCI_SKILL.md`
6-faz hattının işidir; girdisi `denetim_girdisi.md` + `LOOP_BULGULARI.md` +
envanterlerdir. Rapor şablonu, 14 hata sınıfı ve tier kapıları oradadır.
