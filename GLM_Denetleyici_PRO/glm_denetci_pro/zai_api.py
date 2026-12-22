# -*- coding: utf-8 -*-
"""GLM_Denetleyici_PRO v2.0 — chat.z.ai API istemcisi.

Uç noktalar (Charles + canlı testle doğrulandı; ayrıntı MIMARI.md):
  GET  /api/v1/chats/?page=N&type=all&channel=zai-web&project_id=none  (liste)
  GET  /api/v1/chats/{id}                                             (ağaç)
  POST /api/v1/chats/{id}/messages/batch   {"ids":[...]} 30'luk grup  (içerik)
  GET  /api/v1/storage/versions/{mesaj_id}/files?prefix=download      (dosyalar)
  GET  /api/v1/storage/versions/{mesaj_id}/file?path=<enc>            (indirme)
  POST /api/v1/web-dev/workspaces/files/ls-tree  {"chatId":...}       (workspace)
  GET  /api/v1/web-dev/workspaces/git/log?chatId=&limit=              (git geçmişi)
"""
import hashlib
import os
import time
import urllib.parse

from .net import http, ApiError
from .security import log, human


class ZaiClient:
    """TokenStore'a bağlı istemci — token yönetimi auth.py'de, uçlar burada."""

    def __init__(self, store):
        self.store = store

    @property
    def token(self):
        return self.store.token

    # -- sohbet listesi ----------------------------------------------------
    def list_chats(self, page=1):
        d = http("GET",
                 f"/api/v1/chats/?page={page}&type=all&channel=zai-web&project_id=none",
                 token=self.token)
        items = d if isinstance(d, list) else (d.get("data") or d.get("chats") or [])
        return items if isinstance(items, list) else []

    def find_chat_by_title(self, needles):
        for page in range(1, 40):
            try:
                items = self.list_chats(page)
            except ApiError:
                break
            if not items:
                break
            for c in items:
                if not isinstance(c, dict):
                    continue
                tl = (c.get("title") or "").lower()
                if any(n.lower() in tl for n in needles):
                    return {"id": c.get("id"), "title": c.get("title"),
                            "updated_at": c.get("updated_at")}
            time.sleep(0.5)
        return None

    # -- sohbet ağacı + içerik depot'u --------------------------------------
    def get_chat(self, chat_id):
        return http("GET", f"/api/v1/chats/{chat_id}", token=self.token)

    def batch_contents(self, chat_id, ids):
        """30'luk grupla içerik çekimi; grup düşerse tekil yedeğe geri çekilir."""
        out, batch = {}, 30
        for i in range(0, len(ids), batch):
            chunk = ids[i:i + batch]
            ok = False
            for a in range(3):
                try:
                    r = http("POST", f"/api/v1/chats/{chat_id}/messages/batch",
                             token=self.token, body={"ids": chunk})
                    data = r.get("data") if isinstance(r, dict) and isinstance(r.get("data"), dict) else r
                    if isinstance(data, dict):
                        out.update(data)
                        ok = True
                    break
                except Exception:
                    time.sleep(1.2 * (a + 1))
            if not ok:
                for mid in chunk:
                    try:
                        r = http("POST", f"/api/v1/chats/{chat_id}/messages/batch",
                                 token=self.token, body={"ids": [mid]})
                        data = r.get("data") if isinstance(r, dict) and isinstance(r.get("data"), dict) else r
                        if isinstance(data, dict) and mid in data:
                            out[mid] = data[mid]
                    except Exception:
                        pass
                    time.sleep(0.3)
            time.sleep(0.4)
        return out

    # -- görev dosyaları (glm-model-switcher-v2 Charles doğrulaması) ---------
    def task_files(self, version_id, prefix="download"):
        q = f"?prefix={urllib.parse.quote(prefix)}" if prefix else ""
        try:
            r = http("GET", f"/api/v1/storage/versions/{version_id}/files{q}",
                     token=self.token)
        except ApiError as e:
            return {"ok": False, "error": f"HTTP {e.code}", "files": []}
        if not isinstance(r, dict) or r.get("success") is False:
            return {"ok": False, "error": (r or {}).get("message", "bilinmeyen"), "files": []}
        data = r.get("data") or {}
        files = [f for f in (data.get("files") or [])
                 if isinstance(f, dict) and not str(f.get("key", "")).endswith("/")]
        return {"ok": True, "files": files, "total": data.get("total", len(files))}

    def download_task_file(self, version_id, key, dest_path, max_mb=4096):
        try:
            _, blob, _ = http("GET",
                              f"/api/v1/storage/versions/{version_id}/file?path={urllib.parse.quote(key)}",
                              token=self.token, raw=True)
            if len(blob) > max_mb * 1024 * 1024:
                return {"ok": False,
                        "error": f"çok büyük ({human(len(blob))}) — limit {max_mb}MB",
                        "path": None}
            os.makedirs(os.path.dirname(dest_path) or ".", exist_ok=True)
            with open(dest_path, "wb") as f:
                f.write(blob)
            return {"ok": True, "size": len(blob), "path": dest_path,
                    "sha256": hashlib.sha256(blob).hexdigest()}
        except Exception as e:
            return {"ok": False, "error": f"{type(e).__name__}: {str(e)[:180]}", "path": None}

    # -- workspace API (web-dev sohbetleri için) -----------------------------
    def workspace_tree(self, chat_id):
        try:
            r = http("POST", "/api/v1/web-dev/workspaces/files/ls-tree",
                     token=self.token, body={"chatId": chat_id})
            tree = r if isinstance(r, list) else (r.get("data") or [])
            return {"ok": True, "tree": tree}
        except ApiError as e:
            return {"ok": False, "error": f"HTTP {e.code}", "tree": []}

    def workspace_git_log(self, chat_id, limit=30):
        try:
            r = http("GET",
                     f"/api/v1/web-dev/workspaces/git/log?chatId={chat_id}&limit={limit}",
                     token=self.token)
            return {"ok": True, "commits": (r.get("data") or []) if isinstance(r, dict) else []}
        except ApiError as e:
            return {"ok": False, "error": f"HTTP {e.code}", "commits": []}
