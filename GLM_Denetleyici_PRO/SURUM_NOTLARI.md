# SÜRÜM NOTLARI — GLM_Denetleyici_PRO

## v2.0 — 2026-12-23 (bu sürüm)

**Yapı devrimi:** tek dosya → 14 modüllük paket + otomatik üretilen tek-dosya
edisyonu (parite derlemede doğrulanır).

### Yeni yetenekler
- **Döngü-dedektörü** (`loopdetect.py`): kullanıcı eko'su, tekrarlanan
  iddialar, erteleme dili, görev listesinde açık kalan maddeler, özür/429
  sinyalleri → `LOOP_BULGULARI.md` (her sinyal mesaj numarasıyla kanıtlı).
  Gerçek sohbet testi: 27 sinyal (17× "çalışıyor", 9 erteleme, 7 özür).
- **Sparse-checkout** (`sparse.py` + `sparse` alt komutu + `--clone-mode
  sparse`): GitHub'dan yalnız seçilen klasörler — blob-filtre+cone reçetesi;
  git engelliyse codeload zip-carve yedeği (kök şeridi soyulmuş).
- **accounts.json çoklu hesap**: `--account "Hesap 9"|"9"|e-posta` —
  glm-model-switcher v2 şeması + toleranslı varyantlar.
- **ZIP bütünlük + envanter**: inen her zip `testzip`'ten geçer
  (`TEMİZ/BOZUK`) + dosya sayısı + üst dizinler DOSYA_LISTESI.md'ye işlenir.
- **Dev-repo guard**: `--max-repo-mb` (default 512) — 541MB/1,4GB devler
  klon saati yemek yerine dürüstçe atlanır + sparse reçetesi yazılır
  (canlı: 500sn tıkanma → 62,8sn'e indi).
- **GitHub kota dürüstlüğü**: 403 rate-limit "repo yok" sanılmaz → BELİRSİZ +
  `GITHUB_TOKEN` reçetesi; `doctor` kota göstergesi (anonim/tokenlı).
- **Alt komutlar**: `sparse` · `list-chats` (id bulma) · `doctor` (ortam
  öz-diyagnostiği) · `version`.
- **Klon zinciri sağlamlığı**: yarım klon çöpü temizlenir; zip-yedeği
  rename çakışması giderildi; `codeload-zip(dal)` yöntem kaydı.

### Test altyapısı
- 34 ünite testi (offline; sentetik fixture + stub'lı zip-carve + şema
  toleransları) — `python3 tests/run_tests.py`.
- `tools/build_single.py`: üretim + doğrulama zinciri (py_compile, --help,
  version, paket paritesi).
- Canlı uçtan-uca koşumlar `results/canli_test_2026-12-23/` (H13: 4 repo/2
  klon/2 dev-guard; H9: pencere 50, 19 zip TEMİZ; sparse 43 dosya).

### Dokümantasyon
- Yeni: MIMARI (modül haritası + API tablosu + üretim hattı), GUVENLIK, SSS,
  SURUM_NOTLARI, TEST_KANITLARI, SKILL.md (AI-yüzü), skills/SKILL_KULLANIM.md;
  KULLANIM_KILAVUZU ve README baştan yazıldı; DEV_PROMPT v2 (sparse indirme +
  onarım zorunluluğu); GOD_MOD_DENETCI_SKILL.md v1.1 → v2.0 (1B sparse-checkout
  reçetesi + 1D döngü ön-fazı + paket modu).

## v1.0 — 2026-12-22

İlk sürüm: tek dosya `glm_denetci.py` (stdlib-only) + 3 MD + skill v1.1.
Kanıtlanmış temel: token refresh (X-WebUI-CSRF:1 — z.ai Aralık 2026 CSRF
koruması aşımı), ağaç+alternatif dal çekimi, TIP 1/2, 30'luk batch + tekil
yedek, storage tespit/indirme, GitHub tespit/klon + var-HAYIR bulgusu,
`denetim_girdisi.md` paketi, redaksiyon + 0600. Canlı: Hesap9 93 mesaj/9
AegisBox zip (unzip -t temiz); Hesap13 4 repo/3 klon; `--files --filter
--clone --workspace --json --last` bayrakları.
