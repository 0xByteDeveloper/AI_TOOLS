# CANLI TEST KANITLARI — 2026-12-23 (GLM_Denetleyici_PRO v2.0)

Bu klasör v2.0'ın **uçtan uca canlı koşumlarının mekanik çıktılarıdır.**
Gizlilik kuralı (GUVENLIK.md): sohbet metinleri (`sohbet_*.md`,
`sohbet_ham.json`, `denetim_girdisi.md`) bilinçli olarak HARİÇTİR — yalnız
sayısal/mechanik envanterler ve redakte raporlar buradadır.

## Kanıt envanteri

| Dizin / dosya | Ne kanıtlar |
|---|---|
| `hesap13_glm_manager/ozet.json` | Hesap 13 (`accounts.json`'dan `--account "Hesap 13"` ile seçildi) · bayat token → `__Secure-owui_refresh` + `X-WebUI-CSRF:1` ile CANLİ yenilendi → 32/32 mesaj · 4 repo tespit · 2 klon (WorkSpace_2 + unicorn) · 2 dev-repo dürüst atlanma (AI_TOOLS 541 MB, reposeninicin 1431 MB > `--max-repo-mb 512`) · 61-63 sn |
| `hesap13_glm_manager/REPO_LISTESI.md` | Repo varlık tablosu: 4/4 EVET (reposeninicin v1.0 testindeki "HAYIR"dan bugün EVET'e dönmüş — dürüst yeniden ölçüm), klon yöntemleri (`codeload-zip(main)`), dev-repo atlama notları |
| `hesap9_aegisbox/ozet.json` | Hesap 9 · 93 ağaç düğümü · **pencere kuralı çalıştı: son 50/88 aktif mesaj** · 1119 dosya tespit · 20 arşiv · `--filter aegis` ile 24 seçici indirme · **19 zip testzip ile TEMİZ, 0 BOZUK** |
| `hesap9_aegisbox/DOSYA_LISTESI.md` | Bütünlük + envanter sütunları gerçek veriyle: `TEMİZ (testzip) · 36 dosya · üst: CMakeLists.txt, README.md, bin, include, src` |
| `hesap9_aegisbox/LOOP_BULGULARI.md` | **Döngü-dedektörü gerçek sohbette:** "çalışıyor" iddiası 17 farklı turda tekrarlanmış · 9 erteleme cümlesi ("Sıradaki adım", "sonraki tur") · 7 özür · 1 kullanıcı eko'su — 27 sinyal, hepsi mesaj numarasıyla kanıtlı |
| `sparse_altkomut/sparse_sonuc.json` | `sparse` alt komutu: AI_TOOLS'tan SADECE `GLM_Manager` klasörü — `mode: git-sparse`, 43 dosya (kullanıcının blob-filtre + cone reçetesi) |
| `doctor_cikti.txt` | Öz-diyagnostik: python/git/ağ/kota(state/accounts) tek tabloda |

## Tekrar-üretim komutları

```bash
# Hesap 13 (GitHub push'lı sohbet — repo tespit + klon + dev-guard):
python3 glm_denetci.py --accounts upload/accounts.json --account "Hesap 13" \
  --chat "https://chat.z.ai/c/6d952458-5e62-4e3f-926d-1c2b2952d8cd" \
  --clone --out denetim_h13 --json

# Hesap 9 (zip teslimatlı sohbet — seçici indirme + bütünlük):
python3 glm_denetci.py --accounts upload/accounts.json --account "Hesap 9" \
  --chat "https://chat.z.ai/c/a73f594f-e0e7-412c-9410-56a2889f3148" \
  --files --filter aegis --out denetim_h9 --json

# sparse alt komutu (tek klasör indirme — DEV_PROMPT'un 2. adımı):
python3 glm_denetci.py sparse --repo https://github.com/0xByteDeveloper/AI_TOOLS \
  --dirs GLM_Denetleyici_PRO --dest GLM_Denetleyici_PRO_indirilen
```

Notlar:
- Her iki hesabın tokeni de ~2 gündür bayattı; ikisinde de refresh akışı
  otomatik tetiklendi ve doğrulandı (state dosyası 0600).
- Çekim süresi: H13 62,8 sn · H9 65,1 sn (list + 24 indirme dahil).
- 34/34 offline ünite testi: `python3 tests/run_tests.py` (ağ gerektirmez).
- v1.0'ın 2026-12-22 canlı testleri (93 mesaj/9 AegisBox zip; 4 repo/3 klon)
  SURUM_NOTLARI.md'de özetlenmiştir.
