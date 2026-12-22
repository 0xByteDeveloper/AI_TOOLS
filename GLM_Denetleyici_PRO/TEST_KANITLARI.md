# TEST KANITLARI — GLM_Denetleyici_PRO

## v2.0 — 2026-12-23 (uçtan uca, gerçek hesap/sohbet)

| # | Test | Kanıt | Sonuç |
|---|---|---|---|
| 1 | Bayat token oto-yenileme (2 gün eski JWT, `--account` ile) | H13+H9 stderr: `token yenilendi (yeni ömür ~59 dk)` + `doğrulandı ✓` | 2/2 PASS |
| 2 | accounts.json'dan hesap seçimi + maskeleme | `hedef seçildi: Hesap 13 <hyet...> — token: eyJh...51tw (530 kr)` | PASS |
| 3 | Ağaç + alternatif dal çözümleme | H13: 32 düğüm/32 aktif/0 dal · H9: 93 düğüm | PASS |
| 4 | İçerik depot (30'luk batch) | H13 32/32 · H9 88 aktif/93 (pencere 50) | PASS |
| 5 | Pencere kuralı (`--last 50`) | H9: `analiz penceresi: son 50/88 aktif mesaj` | PASS |
| 6 | Storage tarama + arşiv tespiti | H13: 1119 dosya/26 arşiv (liste) · H9: 1119/20 | PASS |
| 7 | Seçici indirme (`--filter aegis`) | H9: 24 dosya indi, listede filtre notu düştü | PASS |
| 8 | ZIP bütünlük doğrulama | H9: **19 zip `TEMİZ (testzip)`, 0 BOZUK** + envanter sütunu | PASS |
| 9 | GitHub tespit + varlık testi | H13: 4 repo (AI_TOOLS, reposeninicin, WorkSpace_2, unicorn) — reposeninicin v1.0'daki "HAYIR" bugün EVET (dürüst yeniden ölçüm) | PASS |
| 10 | Dev-repo guard | AI_TOOLS 541 MB + reposeninicin 1431 MB `> --max-repo-mb 512` → dürüst atlama + sparse reçetesi (500sn tıkanma ölçüldü, guard'la 62,8sn) | PASS |
| 11 | Klon zinciri | WorkSpace_2 + unicorn indi (`codeload-zip(main)`); yarım klon çöpü temizlendi | PASS |
| 12 | Döngü-dedektörü gerçek sohbette | H9: **27 sinyal** — 17× "çalışıyor" iddiası, 9 erteleme, 7 özür, 1 kullanıcı eko'su; H13: 18 sinyal (7 erteleme) | PASS |
| 13 | sparse alt komutu | AI_TOOLS'tan yalnız `GLM_Manager`: git-sparse, 43 dosya | PASS |
| 14 | doctor | chat.z.ai 200 + GitHub kota 0/60 tespiti (bu IP tüketmiş) + token yok doğru beyan | PASS |
| 15 | 34 ünite testi | `python3 tests/run_tests.py` → 34/34 OK (redaksiyon/JWT/ağaç/pencere/TIP render/loop sinyalleri/repo regex/zip-carve stub/accounts şemaları/import sökümü) | PASS |
| 16 | Tek-dosya ↔ paket paritesi | build_single: py_compile + --help + version + sürüm eşitliği | PASS |

Çıktılar: `results/canli_test_2026-12-23/` (sohbet metinleri gizlilik
nedeniyle HARİÇ — yalnız mekanik envanterler).

## v1.0 — 2026-12-22 (temel motorun ilk kanıtı)

- Hesap 9 (tala): 93 ağaç düğümü / 93 mesaj içeriği / 1057 sohbet dosyası
  tespit / **9 AegisBox arşivi (v5.0.11→v6.0.7) indirildi**, `unzip -t`
  hepsi temiz.
- Hesap 13 (hyet): 32 düğüm / **4 GitHub repo tespit** (AI_TOOLS,
  reposeninicin, WorkSpace_2, unicorn) / 3 klon (WorkSpace_2 = pushlanan
  proje, git geçmişiyle) / reposeninicin "var: HAYIR" bulgusu (o günkü
  ölçüm; 2026-12-23'te EVET'e dönmüştü — veri değişimi dürüstçe
  yansıtılmıştır).
- Refresh: bozuk token → `__Secure-owui_refresh` + `X-WebUI-CSRF: 1` →
  59 dk'lık taze token → doğrulandı → çekim tamamlandı.

## Giderilen bulgular (v2.0 geliştirme sırasında — dürüstlük defteri)

| Bulgu | Sınıf | Düzeltme |
|---|---|---|
| 6,2GB'lık kısmi indirme diski doldurdu (H13 storage dev çıktı) | operasyonel | `--filter` vurgusu + KULLANIM notu; liste modu varsayılan kanıt yolu |
| Dev repo klonu 500sn+ tıkandı (AI_TOOLS/reposeninicin) | S10-benzeri | `--max-repo-mb` guard + sparse reçetesi |
| Kota 403'ü "repo yok" sanma riski | S05-benzeri (yanlış-PASS) | exists=BELİRSİZ + token reçetesi; doctor kota göstergesi |
| Yarım git klonu zip-yedeği rename'ini çökertti | S06-benzeri | rmtree(dest) + isdir kontrolü |
| zip-carve kök şeridini soymuyordu (test yakaladı) | S05 | rest-relative yazım; test: yalnız istenen klasör iner |
| githublab.py diske yazım sırasında kesildi (disk dolu) | operasyonel | yeniden onarıldı; 34/34 test + canlı H13 tur-3 doğruladı |
