# -*- coding: utf-8 -*-
"""GLM_Denetleyici_PRO v2.0 — sohbet ağacı çözümleme.

chat.z.ai sohbeti bir AĞAÇTIR: history.messages{}, currentId aktif yolu,
parentId dalları gösterir. flatten_tree:
  aktif yol   → kronolojik ana zincir (analiz penceresi buradan kesilir)
  alternatif  → yeniden üretilmiş/terk edilmiş dallar (tam dökümde tutulur)
merge_messages: batch depot'unu ağaç düğümleriyle birleştirir.
"""
import re


def parse_chat_ref(ref):
    """Link ('https://chat.z.ai/c/<uuid>') VEYA düz uuid → chat id."""
    if not ref:
        return None
    m = re.search(r"chat\.z\.ai/c/([0-9a-f-]{36})", ref)
    if m:
        return m.group(1)
    m = re.search(r"([0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12})", ref)
    return m.group(1) if m else None


def flatten_tree(detail):
    """(root, aktif_id_yolu, alternatif_id'ler, id→mesaj haritası) döner."""
    root = detail.get("chat") if isinstance(detail, dict) and isinstance(detail.get("chat"), dict) else detail
    hist = root.get("history") or {}
    msgs = hist.get("messages") or {}
    by_id = {}
    for mid, m in msgs.items():
        if isinstance(m, dict):
            by_id[m.get("id") or mid] = m
    active, seen, cur = [], set(), hist.get("currentId")
    while cur and cur in by_id and cur not in seen:
        seen.add(cur)
        active.append(cur)
        cur = by_id[cur].get("parentId") or by_id[cur].get("parent_id")
    active.reverse()

    def node_ts(mid):
        m = by_id.get(mid) or {}
        return m.get("createdAt") or m.get("timestamp") or 0

    others = sorted([mid for mid in by_id if mid not in seen], key=node_ts)
    return root, active, others, by_id


def merge_messages(by_id, depot, order):
    """Depot (batch içeriği) → ağaç düğümleri. İçerik anahtarları tek tek
    taşınır; _id her kayıtta sabitlenir."""
    out = []
    for mid in order:
        m = dict(by_id.get(mid, {}))
        d = depot.get(mid, {})
        if isinstance(d, dict):
            for k in ("content", "content_blocks", "tool_calls", "plan", "tasklist",
                      "tasks", "files", "attachments", "images", "model", "annotations"):
                v = d.get(k)
                if v not in (None, "", [], {}):
                    m[k] = v
        m["_id"] = mid
        out.append(m)
    return out


def select_window(active_msgs, last_n):
    """>N mesaj varsa analiz penceresi = son N (default 50; 0 = hepsi).
    TAM döküm her halükârda ayrıca yazılır — pencere yalnız analiz derinliğini
    sınırlar, kanıtı silmez."""
    if not last_n or last_n <= 0:
        return active_msgs
    return active_msgs[-last_n:] if len(active_msgs) > last_n else active_msgs
