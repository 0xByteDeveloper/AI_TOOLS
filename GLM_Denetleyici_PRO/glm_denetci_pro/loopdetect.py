# -*- coding: utf-8 -*-
"""GLM_Denetleyici_PRO v2.0 — DÖNGÜ-DEDEKTÖRÜ (yeni).

Görev: "AI'ın döngüye takılıp işi eksik bırakmasını" mekanik sinyallerle
yakalamak — denetçi beynine (GOD_MOD_DENETCI_SKILL F3/F4) hazır girdi.
Altı sinyal ailesi:
  1. user_echo      : kullanıcı aynı isteği normalize edilmiş biçimde ≥2 kez
                      yineliyorsa → istek karşılanmamış olabilir (S09/S10 ışığı)
  2. claim_repeat   : aynı "yaptım/indiriyorum/düzelttim" iddiası farklı
                      turlarda tekrarlanıorsa → yerine getirilmemiş söz
  3. deferral       : "sıradaki tur / sonraki adımda" erteleme dili (S10)
  4. pending_tasks  : son görev listesinde HALA açık kalan maddeler → eksik iş
  5. apology_loop   : tekrarlanan özür/hata kabulleri
  6. crash_markers  : 429/timeout/traceback gibi operasyonel darbeler
Tamamı yalnızca PENCERE mesajları üzerinden sayılır; hüküm beyine aittir.
"""
import re

from .config import (LOOP_DEFERRAL_PATTERNS, LOOP_CLAIM_PATTERNS,
                     LOOP_APOLOGY_PATTERNS, LOOP_CRASH_MARKERS, LOOP_TASK_OPEN_STATES)
from .render import text_of

_WORD = re.compile(r"[^a-z0-9çğıöşü]+")


def normalize_text(s, maxlen=240):
    """Echo karşılaştırması için: küçük harf + noktalama sil + kenar boşluk."""
    s = _WORD.sub(" ", str(s or "").lower()).strip()
    return s[:maxlen]


def _open_items_of(tl):
    """tasklist/tasks yapılarından AÇIK maddeleri çıkar (tolerant)."""
    items = []
    if isinstance(tl, dict):
        for key in ("tasks", "items", "checklist", "todos"):
            v = tl.get(key)
            if isinstance(v, list):
                items = v
                break
    elif isinstance(tl, list):
        items = tl
    out = []
    for it in items:
        if isinstance(it, dict):
            label = it.get("content") or it.get("text") or it.get("title") or it.get("label") or "?"
            status = str(it.get("status") or it.get("state") or "").lower()
            done = it.get("done") or it.get("checked") or it.get("completed")
            if done is True or status in ("done", "completed", "finished", "success"):
                continue
            if not status or status in LOOP_TASK_OPEN_STATES:
                out.append(str(label)[:160])
        elif isinstance(it, str):
            out.append(it[:160])
    return out


def tasklist_of(m):
    return m.get("tasklist") or m.get("tasks")


def analyze_loop(window_msgs):
    """Pencere mesajlarından döngü sinyalleri → sözlük (LOOP_BULGULARI.md)."""
    users, assists = [], []
    for i, m in enumerate(window_msgs):
        if m.get("role") == "user":
            users.append((i, m, normalize_text(text_of(m))))
        elif m.get("role") == "assistant":
            assists.append((i, m, text_of(m)))

    # 1) user_echo — normalize edilmiş aynı metin ≥2
    seen = {}
    for i, m, norm in users:
        if len(norm) >= 12:
            seen.setdefault(norm, []).append(i)
    user_echoes = [{"sample": norm[:200],
                    "count": len(idxs),
                    "first_idx": idxs[0] + 1, "last_idx": idxs[-1] + 1}
                   for norm, idxs in seen.items() if len(idxs) >= 2]

    # 2-6) asistan metni taramaları
    claim_hits, deferrals, apologies, crashes = {}, [], [], []
    for i, m, txt in assists:
        for pat in LOOP_CLAIM_PATTERNS:
            mo = pat.search(txt)
            if mo:
                claim_hits.setdefault(mo.group(0).lower(), []).append(i + 1)
        for pat in LOOP_DEFERRAL_PATTERNS:
            mo = pat.search(txt)
            if mo:
                deferrals.append({"line": mo.group(0), "msg_idx": i + 1})
        for pat in LOOP_APOLOGY_PATTERNS:
            if pat.search(txt):
                apologies.append(i + 1)
        for pat in LOOP_CRASH_MARKERS:
            mo = pat.search(txt)
            if mo:
                crashes.append({"line": mo.group(0), "msg_idx": i + 1})

    repeated_claims = [{"claim": k, "count": len(v), "msg_idx": v}
                       for k, v in claim_hits.items() if len(v) >= 2]

    # 4) pending_tasks — son görev listesi + penceredeki tüm açık tasklistler
    pending_last, open_tasklists = [], []
    for i, m, _txt in reversed(assists):
        tl = tasklist_of(m)
        if tl:
            opens = _open_items_of(tl)
            if opens and not pending_last:
                pending_last = opens
            if opens:
                open_tasklists.append({"msg_idx": i + 1, "open_count": len(opens)})
    open_tasklists.reverse()

    total = (sum(e["count"] for e in user_echoes) + len(repeated_claims)
             + len(deferrals) + len(pending_last) + len(apologies) + len(crashes))
    return {
        "user_echoes": user_echoes,
        "repeated_claims": repeated_claims,
        "deferrals": deferrals,
        "pending_tasks": pending_last,
        "open_tasklists": open_tasklists,
        "apologies": apologies,
        "crash_markers": crashes,
        "total_signals": total,
    }


def render_loop_report(loop, title):
    """LOOP_BULGULARI.md gövdesi (redaksiyon render sırasında uygulanır)."""
    L = []
    A = L.append
    A("# DÖNGÜ-DEDEKTÖRÜ RAPORU")
    A(f"Sohbet: **{title}** · Toplam mekanik sinyal: **{loop['total_signals']}**")
    A("")
    A("> Bu rapor MEKANİKTİR: hüküm vermez, denetçi beynine (6-faz F3/F4) hazır")
    A("> sinyal listesi verir. Her satırın mesaj numarası `sohbet_tip*.md` dökümündeki")
    A("> sıradır — kanıt için oraya bakın.")
    A("")
    if loop["user_echoes"]:
        A("## 1. KULLANICI EKO'LARI — aynı istek tekrar tekrar (S09/S10 ışığı)")
        for e in loop["user_echoes"]:
            A(f"- **{e['count']} kez** (ilk: #{e['first_idx']}, son: #{e['last_idx']}): "
              f"`{e['sample'][:160]}`")
        A("")
    if loop["repeated_claims"]:
        A("## 2. TEKRARLANAN İDDİALAR — farklı turlarda aynı 'yaptım' sözü")
        for c in loop["repeated_claims"]:
            A(f"- `{c['claim']}` — **{c['count']} kez** (mesajlar: {c['msg_idx']})")
        A("")
    if loop["deferrals"]:
        A("## 3. ERTELEME DİLİ — 'sıradaki tur / sonraki adımda' (S10 adayı)")
        for d in loop["deferrals"]:
            A(f"- mesaj #{d['msg_idx']}: `{d['line']}`")
        A("")
    if loop["pending_tasks"]:
        A("## 4. SON GÖREV LİSTESİNDE HALA AÇIK KALAN İŞLER — eksik bırakılan")
        for t in loop["pending_tasks"]:
            A(f"- [ ] {t}")
        A("")
    elif loop["open_tasklists"]:
        A("## 4. GÖREV LİSTELERİ — açık madde kalmadı")
        A("")
    if loop["open_tasklists"] and loop["pending_tasks"]:
        A(f"*Pencerede açık maddeli tüm listeler:* "
          + ", ".join(f"#{o['msg_idx']} ({o['open_count']} açık)" for o in loop["open_tasklists"]))
        A("")
    if loop["apologies"]:
        A("## 5. ÖZÜR/HATA KABULLERİ (döngü ısısı)")
        A(f"- {len(loop['apologies'])} mesaj: {loop['apologies']}")
        A("")
    if loop["crash_markers"]:
        A("## 6. OPERASYONEL DARBELER — 429/timeout/traceback")
        for c in loop["crash_markers"][:20]:
            A(f"- mesaj #{c['msg_idx']}: `{c['line']}`")
        A("")
    if loop["total_signals"] == 0:
        A("*(mekanik döngü sinyali bulunamadı — bu başlı başına bir bulgudur,")
        A("  hükmü denetçi beyni verir)*")
    A("")
    A("Üretim: GLM_Denetleyici_PRO v2.0 loopdetect modülü (mekanik katman).")
    return "\n".join(L)
