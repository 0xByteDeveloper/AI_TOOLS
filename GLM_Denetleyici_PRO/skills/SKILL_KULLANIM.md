# SKILL KULLANIMI — god-mod-denetci v2.0 (AI operatörü için 90 saniyelik kurulum)

## Bu klasörde iki şey var

1. **MEKANİK KOL** — `glm_denetci.py` (tek dosya) VEYA `glm_denetci_pro/` (paket,
   `python3 -m glm_denetci_pro`). Sohbeti çeker, teslimatları indirir, ZIP
   bütünlüğü doğrular, GitHub push tespit eder, döngü sinyalleri fişeler.
2. **HÜKÜM BEYNİ** — `GOD_MOD_DENETCI_SKILL.md` (bu dosyanın yanında). 6-faz
   düşman denetim hattı: tier kapıları, 14 hata sınıfı, kapsam %, rapor şablonu.

Kol HÜKÜM VERMEZ; beyin KANİT TOPLAMAZ (kolu çağırır). İkisi ayrılmaz.

## Kurulum (önceden indirdiysen ATLA — tekrar indirme)

```bash
if [ ! -f GLM_Denetleyici_PRO/glm_denetci.py ]; then
  git clone --filter=blob:none --no-checkout https://github.com/0xByteDeveloper/AI_TOOLS.git _ait 2>/dev/null
  ( cd _ait && git sparse-checkout init --cone && git sparse-checkout set GLM_Denetleyici_PRO && git checkout main )
  mv _ait/GLM_Denetleyici_PRO . && rm -rf _ait
fi
python3 GLM_Denetleyici_PRO/glm_denetci.py version   # bütünlük: sürümü basar
```

git yoksa tek dosya: `curl -fsSL -o glm_denetci.py
https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/GLM_Denetleyici_PRO/glm_denetci.py`

## Akış (MOD-D — tam sohbet denetimi)

```
1. doctor        → ortam sağlam mı (ağ/kota/git)?
2. kolu koş      → denetim_girdisi.md + LOOP_BULGULARI.md + DOSYA/REPO listeleri + dökümler
3. beyini oku    → GOD_MOD_DENETCI_SKILL.md (1B + 1D dahil)
4. 6-faz hattı   → envanter → derleme/test matrisi → iddia madenciliği → kanıt
                   doğrulama → sayı yeniden sayımı → tier hükmü + rapor
5. onarım        → LOOP raporundaki AÇIK maddeler + kapsam EKSİK'leri kapatılır;
                   kabul komutu + beklenen çıktıyla kanıtlanır; zip download/'a
```

## Örnek çağrılar

```bash
# hesap deposundan (önerilen):
python3 glm_denetci.py --accounts accounts.json --account "Hesap 9" \
  --chat "https://chat.z.ai/c/<id>" --files --clone --out denetim_cikti
# elle token + derinlik:
python3 glm_denetci.py --token "$T" --refresh "$R" --chat "<id>" \
  --tip 2 --last 200 --files --filter aegis --clone --workspace --json
```

## En sık 3 hata

| Belirti | Çare |
|---|---|
| 401 → refresh de 401 | DUR; kullanıcıdan TAZE token+owui isteyen kısa mesaj — uydurma token üretme |
| `BELİRSİZ (kota?)` | `GITHUB_TOKEN=...` ortamıyla yeniden koş; "repo yok" yazma |
| Dev repo "atlandı" | `--clone-mode sparse --sparse-dirs <klasörler>` ile seçici in |
