---
name: glm-denetleyici-pro
description: "chat.z.ai SOHBET DENETİM ARAÇ SETİ (mekanik kol). Given a chat link + token (+ __Secure-owui_refresh), pulls the ENTIRE conversation (TIP 1 clean / TIP 2 everything incl. thinking + ran commands), enforces the last-50 analysis window, detects and downloads delivered zip/rar files (with zip integrity verification), detects GitHub pushes and clones repos (with dev-repo guard + sparse selective download), mechanically flags loop/deferral/pending-task patterns (LOOP_BULGULARI.md), and produces denetim_girdisi.md — the evidence package the companion brain (GOD_MOD_DENETCI_SKILL.md) audits with. Also: accounts.json multi-account store (glm-model-switcher v2 format), chat listing, sparse-checkout single-folder download from any GitHub repo, environment self-diagnostics (doctor). Use when the user gives a chat.z.ai chat link and/or token and asks to pull/dump/audit/review the conversation or the delivered project (zip/rar/github), check what tier was achieved, or find what was left unfinished. Türkçe tetikler: sohbet çek, sohbet dökümü, chatlinki denetle, sohbeti denetle, teslimatları indir, zip'leri indir, github push kontrol, hangi tier, döngü, eksik işler, son 50 mesaj, tip 2 çek."
compatibility: "chat.z.ai GLM-5.3 ajanı için tasarlandı; Python 3.8+ (stdlib-only) olan her ortamda koşar. Tek dosya (glm_denetci.py) VEYA paket (python3 -m glm_denetci_pro) edisyonu — aynı CLI."
metadata:
  author: GODMOD-project
  version: "2.0"
  source: "GOD_MOD_SKILL.md v3.0 B15-B16 denetim kültürü + 3 sohbet/49 denetim raporu geçmişi + v1.0 canlı testleri 2026-12-22 + v2.0 canlı testleri 2026-12-23 (Hesap9: 93 düğüm/pencere 50/1119 dosya/19 zip testzip TEMİZ; Hesap13: 4 repo/2 klon/2 dev-guard atlama; refresh X-WebUI-CSRF canlı; sparse 43 dosya)"
companion-brain: "skills/GOD_MOD_DENETCI_SKILL.md — HÜKÜM veren denetçi beyin; bu araç yalnız MEKANİK koldur."
allowed-tools: Read Bash Write Grep Glob LS Task WebFetch WebSearch
---

# GLM DENETLEYİCİ PRO v2.0 — SOHBET DENETİM ARAÇ SETİ (AI KULLANIMI)

Sen bir AI ajansın. Bu skill seni iki modda çalıştırır:

## MOD 1 — MEKANİK (sen bu dosyayla yaparsın)
Kullanıcı chat linki + token verip "çek/indir/dök" dediğinde:

```bash
# 0) ARAÇ — önceden indirdiysen TEKRAR İNDİRME; dosya var mı diye bak:
D=GLM_Denetleyici_PRO
if [ ! -f "$D/glm_denetci.py" ]; then
  git clone --filter=blob:none --no-checkout https://github.com/0xByteDeveloper/AI_TOOLS.git _ait 2>/dev/null
  ( cd _ait && git sparse-checkout init --cone && git sparse-checkout set GLM_Denetleyici_PRO && git checkout main )
  mv _ait/GLM_Denetleyici_PRO "$D" && rm -rf _ait
  # git yoksa: python3'le zip-carve — ya da doğrudan tek dosya:
  # curl -fsSL -o glm_denetci.py https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/GLM_Denetleyici_PRO/glm_denetci.py
fi
python3 "$D/glm_denetci.py" version          # bütünlük: sürüm basar
python3 "$D/glm_denetci.py" doctor            # ortamı doğrula (ağ/kota/git)

# 1) ÇEKİM (default TIP 1; >50 mesajsa pencere=son 50; liste+döküm+teslimat):
python3 "$D/glm_denetci.py" --accounts accounts.json --account "Hesap 9" \
  --chat "https://chat.z.ai/c/<id>" --files --clone --out denetim_cikti
# token doğrudan da olur: --token "$JWT" --refresh "$OWUI"
# derinlik isterse: --tip 2 --last 200 · workspace: --workspace · seçili zip: --filter aegis
# dev repoda yalnız klasör: --clone-mode sparse --sparse-dirs src,docs

# 2) YARDIMCI ALT KOMUTLAR:
python3 "$D/glm_denetci.py" list-chats --accounts accounts.json --account "Hesap 9"   # id bul
python3 "$D/glm_denetci.py" sparse --repo github.com/o/r --dirs klasor1,klasor2       # tek klasör indirme
```

**Ne DÖNENEK / ne dönmeli:**
- `denetim_girdisi.md` — OKU: kullanıcının SON isteği + AI'ın SON cevabı birebir + MOD yönlendirme.
- `LOOP_BULGULARI.md` — döngü-dedektörü: tekrarlanan iddialar, erteleme dili, AÇIK kalan görev maddeleri.
- `DOSYA_LISTESI.md`/`dosyalar/` — teslimat; ZIP bütünlük sütunu (`TEMİZ (testzip)`).
- `REPO_LISTESI.md`/`repolar/` — push kanıtı; `HAYIR` satırı = push iddiası kanıtsız (P0 adayı).
- `sohbet_tip*.md`/`sohbet_tam_tip*.md` — döküm; `ozet.json` — mekanik sayılar.

**Sert kurallar:** token/PAT hiçbir dosyaya/loga yazılmaz (araç maskeler,
sen de alıntılarken maskele) · 401+refresh 401 = DUR, taze kimlik isteyen
kısa mesaj yaz · sohbet bulunamazsa `--find-title` veya `list-chats` ·
araç kırılırsa hatayı oku, yamala, tekrar koş (stdlib-only, tek dosya).

## MOD 2 — HÜKÜM (beyne devir)
Çekim bitince MEKANİK işin BİTTİ. Hüküm (hangi tier / ne hatası / ne olmalıydı
/ ne yapmalı / ne kadarı yapıldı) **skills/GOD_MOD_DENETCI_SKILL.md** beyninin
6-faz hattıdır — onu oku, `denetim_girdisi.md` + `LOOP_BULGULARI.md` +
`DOSYA/REPO_LISTESI` paketiyle koş, raporu şablonuna birebir ver.
