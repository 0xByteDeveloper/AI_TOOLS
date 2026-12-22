# -*- coding: utf-8 -*-
"""GLM_Denetleyici_PRO v2.0 — denetim girdi paketi üretimi.

denetim_girdisi.md: denetçi beyninin (GOD_MOD_DENETCI_SKILL.md) okuduğu ANA
paket — kullanıcının SON isteği + denetlenen AI'ın SON cevabı BİREBİR +
teslimat envanteri + döngü-dedektörü özeti. v2.0: MOD yönlendirme tablosu
ve eksik-iş sinyalleri de pakete işlenir.
"""
import datetime
import os

from .config import __VERSION__
from .security import redact, human
from .render import text_of


def build_audit_input(store, chat_meta, window, tip, findings_files,
                      findings_repos, loop, outdir):
    users = [m for m in window if m.get("role") == "user"]
    assists = [m for m in window if m.get("role") == "assistant"]
    last_user = users[-1] if users else {}
    last_ai = assists[-1] if assists else {}
    req = redact(text_of(last_user)) or "(bulunamadı)"
    ans = redact(text_of(last_ai)) or "(bulunamadı)"
    if len(req) > 40000:
        req = req[:40000] + "\n... [KESİLDİ]"
    if len(ans) > 60000:
        ans = ans[:60000] + "\n... [KESİLDİ]"
    arcs = [f for f in findings_files if f["is_archive"]]
    verified = [f for f in arcs if f.get("inventory")]
    dirty = [f for f in verified if "BOZUK" in str(f["inventory"].get("integrity"))]

    L = []
    A = L.append
    A(f"# DENETİM GİRDİ PAKETİ — {chat_meta.get('title') or chat_meta.get('id')}")
    A(f"Üretici: GLM_Denetleyici_PRO v{__VERSION__} · "
      f"{datetime.datetime.now().strftime('%Y-%m-%d %H:%M')} · chat_id: `{chat_meta.get('id')}`")
    A("")
    A("## 0. MEKANİK ÖZET")
    A(f"- Analiz penceresi: **son {len(window)} mesaj** (tip {tip}) · "
      f"toplam ağaç kaydı: {chat_meta.get('node_count')}")
    A(f"- Teslim edilen dosya: **{len(findings_files)}** · arşiv: **{len(arcs)}** · "
      f"bütünlük doğrulanan arşiv: **{len(verified)}**"
      + (f" · BOZUK: **{len(dirty)}**" if dirty else ""))
    A(f"- GitHub repo: **{len(findings_repos)}** · "
      f"var olmayan (HAYIR): **{sum(1 for r in findings_repos if r['exists'] is False)}**")
    A(f"- Döngü-dedektörü sinyali: **{loop['total_signals']}** "
      f"(detay: `LOOP_BULGULARI.md`)")
    A(f"- Token kaynağı: {store.token_source}"
      + (f" · kullanıcı: {store.user_email}" if store.user_email else ""))
    A("")
    A("## 0B. MOD YÖNLENDİRME")
    if arcs and any(f.get("downloaded") for f in arcs):
        A("- Arşiv teslimatı İNDİRİLDİ → **MOD-A** (`dosyalar/` altındaki zip; sha256 + "
          "bütünlük DOSYA_LISTESI.md'de) — 6-fazı arşiv üzerinden koş.")
    elif findings_files:
        A("- Dosya VAR ama inmedi → önce indir (`--files`), sonra MOD-A.")
    else:
        A("- Dosya teslimatı YOK.")
    if any(r.get("cloned") for r in findings_repos):
        A("- GitHub push İNDİRİLDİ → **MOD-B** (`repolar/` altındaki klon) — SOURCE_COMMIT "
          "olarak klonun HEAD'ini kaydet, 6-fazı klon üzerinden koş.")
    elif findings_repos:
        A("- GitHub repo TESPİT EDİLDİ ama inmedi/indirilemedi → `REPO_LISTESI.md`'de not; "
          "var-HAYIR satırları S09/S13 adayıdır.")
    else:
        A("- GitHub teslimatı YOK → teslimat sohbet-metninde kaldıysa MOD-D tam dökümle "
          "hüküm ver.")
    if loop["pending_tasks"]:
        A(f"- **DÖNGÜ-DEDEKTÖRÜ:** son görev listesinde **{len(loop['pending_tasks'])} AÇIK madde** "
          "var — onarım planının (şablon bölüm 7) girişi burası (`LOOP_BULGULARI.md` bölüm 4).")
    A("")
    A("## 1. KULLANICININ SON İSTEĞİ (birebir)")
    A("```")
    A(req)
    A("```")
    A("")
    A("## 2. YAPAY ZEKÂNIN SON CEVABI (birebir)")
    A("```")
    A(ans)
    A("```")
    A("")
    A("## 3. TESLİMAT ENVANTERİ")
    if findings_files:
        A("**Dosyalar** (tam liste: `DOSYA_LISTESI.md`):")
        for f in findings_files[:40]:
            inv = ""
            if f.get("inventory") and f["inventory"].get("file_count") is not None:
                inv = f" · {f['inventory']['file_count']} dosya · {f['inventory']['integrity']}"
            A(f"- `{f['name']}` · {human(f['size'])}"
              + (" · **ARŞİV**" if f["is_archive"] else "")
              + (" · indi: `dosyalar/`" if f.get("downloaded") else " · (indirilmedi)")
              + inv)
    else:
        A("**Dosya:** sohbette teslim edilen dosya bulunamadı (storage API boş döndü).")
    A("")
    if findings_repos:
        A("**GitHub repoları** (tam liste: `REPO_LISTESI.md`):")
        for r in findings_repos:
            var_txt = ("EVET" if r["exists"] else
                       ("**HAYIR**" if r["exists"] is False else "BELİRSİZ (kota?)"))
            A(f"- `{r['slug']}` · var: {var_txt}"
              + (f" · dal: {r['default_branch']} · son push: {(r['pushed_at'] or '')[:10]}"
                 if r["exists"] else "")
              + (" · indirildi: `repolar/`" if r.get("cloned") else " · (indirilmedi)"))
    else:
        A("**GitHub:** sohbette repo bağlantısı bulunamadı.")
    A("")
    A("## 4. SOHBET DÖKÜMLERİ")
    A(f"- Analiz penceresi: `sohbet_tip{tip}.md` · Tüm mesajlar: `sohbet_tam_tip{tip}.md` · "
      "Ham veri: `sohbet_ham.json` (0600) · Döngü sinyalleri: `LOOP_BULGULARI.md`")
    A("")
    A("## 5. DENETÇİ BEYNİNE TALİMAT")
    A("Bu paketi oku; ardından `GOD_MOD_DENETCI_SKILL.md` denetçi hattını koş:")
    A("- Teslimat zip/rar ise → **MOD-A** (`dosyalar/`) — sha256 + bütünlük kaydet, aç, 6-faz koş.")
    A("- Teslimat GitHub repo ise → **MOD-B** (`repolar/`) — SOURCE_COMMIT kaydet, 6-faz koş.")
    A("- Kullanıcının son isteği (bölüm 1) = İSTEK; AI'ın son cevabı (bölüm 2) = İDDİA "
      "madenciliğinin ana kaynağı.")
    A("- `LOOP_BULGULARI.md`'deki açık maddeler + erteleme/eko sinyalleri = eksik bırakılan "
      "işler; onarım planı bunları kapatmalı.")
    A("- Hedef: **hangi tier, ne hatası, ne olmalıydı, ne yapmalı, istediğin ne kadarı "
      "yapıldı** — hepsi KANITLI.")
    path = os.path.join(outdir, "denetim_girdisi.md")
    with open(path, "w") as fh:
        fh.write("\n".join(L))
    return path
