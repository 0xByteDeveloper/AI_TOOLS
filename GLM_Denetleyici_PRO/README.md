# GLM_Denetleyici_PRO v2.0

**chat.z.ai sohbet denetim kalesi: sohbetin tamamını çeker, teslimatları yakalar, döngüye takılan işleri mekanik olarak fişeler, bağımsız denetçiye (GOD MOD DENETÇİ) kanıt paketi üretir.**

v2.0, v1.0'ın kanıtlanmış tek-dosya motorunu **14 modüllük tam pakete** çevirir;
tek-dosya edisyonu `tools/build_single.py` ile paketten **otomatik üretilir**
(iki edisyon asla birbirinden kopamaz — parite derlemede doğrulanır).

| Parça | Ne işe yarar |
|---|---|
| `glm_denetci_pro/` | **Paket edisyonu** (14 modül): config · security (redaksiyon/JWT) · net (HTTP+retry) · auth (token+CSRF refresh+accounts.json) · zai_api (8 uç) · tree (ağaç) · render (TIP 1/2) · loopdetect (döngü-dedektörü) · deliverables (dosya+bütünlük) · githublab (repo tespit+klon+dev-guard) · sparse (blob-filtre+zip-carve) · auditpack · report · cli |
| `glm_denetci.py` | **Tek-dosya edisyonu** — stdlib-only, Python 3.8+, paketle birebir aynı CLI (`python3 -m glm_denetci_pro` = `python3 glm_denetci.py`) |
| `skills/GOD_MOD_DENETCI_SKILL.md` | Denetçi **BEYNİ** v2.0 — 6-faz hattı, 14 hata sınıfı, C/B/A/S/SSS/GOD-SSS tier kapıları, MOD-A/B/C/D, 1B çekim reçetesi + 1D döngü ön-fazı |
| `tests/` | 34 ünite testi (çevrimdışı — sentetik fixture, gerçek token YOK): redaksiyon, ağaç/pencere, TIP render, döngü sinyalleri, repo regex, zip-carve, accounts.json şemaları |
| `tools/build_single.py` | Paket → tek-dosya üretim hattı (parite + py_compile + duman testleriyle) |
| `results/canli_test_2026-12-23/` | **Uçtan uca canlı kanıtlar** — gerçek hesap/sohbet çıktıları |
| `MIMARI.md` · `KULLANIM_KILAVUZU.md` · `GUVENLIK.md` · `SSS.md` · `SSS` | Mimari + ters mühendis API tablosu · operatör kılavuzu · gizlilik kuralları · sorun giderme |
| `DEV_PROMPT.md` | Yeni sohbeye yapıştırılan **güçlendirilmiş görev talimatı** (sparse-checkout indirme + onarım zorunluluğu) |

## Ne yapar (5 + 2 güç)

1. **TOKEN**: Bearer JWT doğrular; bayatsa `__Secure-owui_refresh` ile
   `POST /api/v1/auths/refresh` + `X-WebUI-CSRF: 1` header'ıyla yeniler
   (z.ai'nin Aralık 2026 CSRF koruması — canlı doğrulandı, GLM_Manager'daki
   keşifle aynı). `--accounts accounts.json --account "Hesap 9"` ile
   glm-model-switcher v2 formatındaki 13 hesaplı deponuzdan seçim.
2. **ÇEKİM**: Chatlinkteki TÜM mesajlar (aktif yol + alternatif dallar):
   **TIP 1** (default: mesaj + planlar + görev listeleri) / **TIP 2**
   (+ düşünce süreci + çalıştırılan komutlar + her şey). `--last N` pencere
   kuralı: >N mesaj varsa analiz penceresi = son N (default 50) — TAM döküm
   her durumda yazılır.
3. **DOSYA**: AI'ın teslim ettiği zip/rar/dosyaları storage API'sinden tespit
   eder; `--files` indirir, `--filter` ile seçici indirir; inen ZIP'ler
   `testzip` ile **bütünlük doğrulanır + iç envanteri** (dosya sayısı, üst
   dizinler) çıkar — MOD-A'nın hazır girdisi.
4. **GITHUB**: Sohbet metnindeki repoları tespit + api.github.com varlık
   testi ("pushladım" ama repo yok → bulgu); klon; dev-repo koruması
   (`--max-repo-mb`, default 512: 541MB'lık AI_TOOLS'i saatlerce
   indirmeye çalışmaz); `--clone-mode sparse --sparse-dirs` ile blob-filtreli
   seçici indirme; git yoksa codeload-zip kurtarma hattı.
5. **ÇIKTI**: `denetim_girdisi.md` — kullanıcının SON isteği + AI'ın SON
   cevabı birebir + MOD yönlendirme + envanter → beyin bunu okur, 6-faz
   denetimi koşar.

**+ GÜÇ 1 — DÖNGÜ-DEDEKTÖRÜ (yeni):** "AI döngüye takılıp işi eksik bıraktı
mı?" sorusunun mekanik cevabı — kullanıcı eko'ları (aynı istek tekrarı),
farklı turlarda tekrarlanan "yaptım" iddiaları, "sıradaki tur" erteleme
dili, görev listesinde **hala açık kalan maddeler**, özür yoğunluğu,
429/timeout darbeleri → `LOOP_BULGULARI.md` (her sinyal mesaj numarasıyla
kanıtlı). Gerçek sohbet testi: 27 sinyal (17× "çalışıyor" iddiası, 9
erteleme, 7 özür, 1 eko).

**+ GÜÇ 2 — SPARSE-CHECKOUT (yeni):** GitHub'dan bütün repoyu değil SADECE
istediğiniz klasörü indirin — `python3 glm_denetci.py sparse --repo
github.com/0xByteDeveloper/AI_TOOLS --dirs GLM_Denetleyici_PRO` (kullanıcının
reçetesi: `clone --filter=blob:none --no-checkout` + `sparse-checkout init
--cone` + `set` + `checkout`; git yoksa zip-carve yedeği).

## Hızlı başlangıç (önerilen: sparse klasör indirme)

```bash
# SADECE bu klasörü indir (yol: AI_TOOLS repodan blob-filtreyle):
git clone --filter=blob:none --no-checkout https://github.com/0xByteDeveloper/AI_TOOLS.git ai_tools
cd ai_tools && git sparse-checkout init --cone
git sparse-checkout set GLM_Denetleyici_PRO && git checkout main
cd GLM_Denetleyici_PRO

# veya aracın kendi sparse'ıyla (git yoksa zip-carve'a düşer):
python3 glm_denetci.py sparse --repo 0xByteDeveloper/AI_TOOLS --dirs GLM_Denetleyici_PRO

# Doğrulama + hızlı çekim:
python3 -m py_compile glm_denetci.py && python3 glm_denetci.py doctor
python3 glm_denetci.py --accounts accounts.json --account "Hesap 9" \
  --chat "https://chat.z.ai/c/<id>" --files --clone --out denetim_cikti
```

Çıktı (`denetim_cikti/`): `denetim_girdisi.md` · `sohbet_tip1.md` +
`sohbet_tam_tip1.md` · `LOOP_BULGULARI.md` · `DOSYA_LISTESI.md` + `dosyalar/`
· `REPO_LISTESI.md` + `repolar/` · `sohbet_ham.json` (0600) · `ozet.json` →
beyin (`skills/GOD_MOD_DENETCI_SKILL.md`) 6-faz hattını koşar →
**hangi tier, ne hatası, ne olmalıydı, ne yapmalı, istediğin ne kadarı
yapıldı** — hepsi kanıtlı.

## Kanıtlanmış durum (canlı, 2026-12-23 — detay: TEST_KANITLARI.md + results/)

- **Hesap 13** (`--account` ile accounts.json'dan): bayat token canlı
  yenilendi → 32/32 mesaj · 4 repo tespit · WorkSpace_2 + unicorn KLON ·
  AI_TOOLS (541 MB) + reposeninicin (1431 MB) dürüst atlandı — 62,8 sn.
- **Hesap 9**: 93 düğüm, pencere=50 · 1119 dosya tespit, 20 arşiv ·
  `--filter aegis` ile 24 seçili indirme · **19 zip testzip TEMİZ, 0 BOZUK** —
  65,1 sn.
- **Döngü-dedektörü**: gerçek sohbette 27 sinyal (17 tekrarlı iddia, 9
  erteleme, 7 özür, 1 kullanıcı eko'su).
- **sparse**: AI_TOOLS'tan yalnız GLM_Manager klasörü — 43 dosya (git-sparse).
- **34/34** offline ünite testi; tek-dosya↔paket paritesi her derlemede.

## Kardeş projeler (AI_TOOLS içinde)

- **GLM_Manager** — hesap yönetimi: bu araç onun auth/refresh keşfini (CSRF)
  paylaşır; GLM_Manager sandbox kurtarma/quota/arşive odaklanır,
  GLM_Denetleyici_PRO **denetime** odaklanır (döngü-dedektörü + denetim
  girdisi paketi + MOD-A/B/C/D hattı).
- **GithubEater** — GitHub taraflı uçlar; bu aracın `githublab.py` +
  `sparse.py`'si GithubEater'ın partial-clone/zip reçetelerini denetim
  senaryosuna taşır.

## Lisans
GLM-GODMOD-3.0 (MIT benzeri; GOD_MOD_SKILL.md v3.0 ile aynı koşullar).
