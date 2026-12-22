# -*- coding: utf-8 -*-
"""GLM_Denetleyici_PRO v2.0 — döküm render (TIP 1 / TIP 2).

TIP 1 (default): normal mesaj + planlar + görev listeleri — temiz döküm.
TIP 2        : + DÜŞÜNME (reasoning) + ÇALIŞTIRILAN KOMUTLAR (tool_calls,
               tam argümanlar) + dosya blokları — her şey dahil.
Render sonunda redaktör çalışır (token maskeleri).
"""
import json

from .security import redact, fmt_ts


def blocks_of(m, key):
    b = m.get(key)
    return b if isinstance(b, list) else []


def text_of(m):
    """Mesajin düz metni (content + text blokları) — iddia madenciliği girdisi."""
    parts = []
    c = m.get("content")
    if isinstance(c, str) and c.strip():
        parts.append(c)
    elif isinstance(c, list):
        for b in c:
            if isinstance(b, dict) and b.get("type") == "text" and b.get("content"):
                parts.append(str(b["content"]))
    for b in blocks_of(m, "content_blocks"):
        if isinstance(b, dict) and b.get("type") == "text" and b.get("content"):
            parts.append(str(b["content"]))
    return "\n\n".join(parts)


def block_render(b, tip, depth=1):
    t = b.get("type", "?")
    c = b.get("content")
    pad = "  " * depth
    lines = []
    if t == "reasoning":
        if tip == 2:
            body = str(c or "")
            if len(body) > 12000:
                body = body[:12000] + f"\n{pad}... [KESİLDİ — toplam {len(str(c))} karakter]"
            lines += [f"{pad}--- DÜŞÜNME (reasoning) ---", body]
    elif t == "text":
        lines.append(f"{pad}{c}")
    elif t == "tool_calls":
        if tip == 2:
            lines.append(f"{pad}--- ÇALIŞTIRILAN KOMUTLAR (tool_calls) ---")
            for tc in (c if isinstance(c, list) else []):
                if isinstance(tc, dict):
                    fn = tc.get("function") or {}
                    name = fn.get("name") or tc.get("name") or "tool"
                    args = fn.get("arguments", tc.get("arguments", ""))
                    if not isinstance(args, str):
                        args = json.dumps(args, ensure_ascii=False)
                    if len(args) > 4000:
                        args = args[:4000] + " ... [KESİLDİ]"
                    lines.append(f"{pad}* {name}: {args}")
    elif t in ("files", "file", "attachments"):
        if tip == 2:
            lines.append(f"{pad}[DOSYA BLOĞU] {json.dumps(c, ensure_ascii=False)[:600]}")
    else:
        if tip == 2:
            lines.append(f"{pad}[blok:{t}] {json.dumps(c, ensure_ascii=False)[:400]}")
    return "\n".join(lines)


def render_plan(m, pad="  "):
    out = []
    plan = m.get("plan")
    if isinstance(plan, dict) and plan:
        out.append(f"{pad}--- PLAN ---")
        try:
            out.append(f"{pad}{json.dumps(plan, ensure_ascii=False, indent=1)[:4000]}")
        except Exception:
            out.append(f"{pad}{str(plan)[:4000]}")
    tl = m.get("tasklist") or m.get("tasks")
    if isinstance(tl, dict) and tl:
        out.append(f"{pad}--- GÖREV LİSTESİ ---")
        try:
            out.append(f"{pad}{json.dumps(tl, ensure_ascii=False, indent=1)[:3000]}")
        except Exception:
            out.append(f"{pad}{str(tl)[:3000]}")
    return "\n".join(out)


def render_messages(messages, tip, title, scope_label):
    out = [f"# SOHBET DÖKÜMÜ — {title}",
           f"**Kapsam:** {scope_label} · **Tip:** {tip} · **Kayıt sayısı:** {len(messages)}",
           (f"**Tip {tip} =** " + ("normal mesaj + planlar (düşünme/komutlar dahil DEĞİL)" if tip == 1
                                    else "TAM DERİNLİK: düşünme + çalıştırılan komutlar + dosya blokları DAHİL")), ""]
    for idx, m in enumerate(messages, 1):
        role = (m.get("role") or "?").upper()
        if role == "USER":
            role = "KULLANICI"
        elif role in ("ASSISTANT", "AI"):
            role = "YARDIMCI (AI)"
        ts = fmt_ts(m.get("createdAt") or m.get("timestamp"))
        model = m.get("model")
        head = (f"\n{'=' * 76}\n## [{idx}/{len(messages)}] {role} · {ts}"
                + (f" · model={model}" if model else "") + "\n" + "=" * 76)
        body = [head]
        c = m.get("content")
        if isinstance(c, str) and c.strip():
            body.append(c)
        elif isinstance(c, list):
            for b in c:
                if isinstance(b, dict):
                    r = block_render(b, tip, 0)
                    if r.strip():
                        body.append(r)
        for b in blocks_of(m, "content_blocks"):
            if isinstance(b, dict):
                r = block_render(b, tip, 1)
                if r.strip():
                    body.append(r)
        pl = render_plan(m)
        if pl:
            body.append(pl)
        if tip == 2 and m.get("tool_calls") and not blocks_of(m, "content_blocks"):
            body.append("  --- ÇALIŞTIRILAN KOMUTLAR (tool_calls) ---")
            body.append("  " + json.dumps(m["tool_calls"], ensure_ascii=False)[:3000])
        if not any(l.strip() for l in body[1:]):
            body.append("  (içerik yok — silinmiş olabilir veya depot'ta bulunamadı)")
        out.append("\n".join(body))
    return redact("\n".join(out))
