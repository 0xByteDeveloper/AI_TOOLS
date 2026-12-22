# -*- coding: utf-8 -*-
"""GLM_Denetleyici_PRO v2.0 — HTTP katmanı.

Tek istemcili, yeniden denemeli, WAF-geri-çekilmeli minimal http() — stdlib
urllib ile (sıfır bağımlılık). GitHub API istekleri için GITHUB_TOKEN ortam
değişkenini otomatik ekler (varsa kotayı N katına çıkarır; GithubEater mod_7
ile aynı zihniyet).
"""
import json
import os
import ssl
import time
import urllib.error
import urllib.request

from .config import BASE, UA, XREGION, MAX_HTTP_TRIES

_CTX = ssl.create_default_context()


class ApiError(Exception):
    def __init__(self, code, body, path):
        self.code, self.body, self.path = code, body, path
        super().__init__(f"HTTP {code} @ {path}: {str(body)[:220]}")


def gh_headers():
    """api.github.com istek başlıkları; GITHUB_TOKEN varsa yetkilendirilir."""
    h = {"Accept": "application/vnd.github+json"}
    tok = os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN")
    if tok:
        h["Authorization"] = "Bearer " + tok
    return h


def http(method, path, token=None, body=None, cookie=None, raw=False,
         timeout=40, extra_headers=None, base=BASE):
    """chat.z.ai (default) VEYA mutlak URL istekleri. JSON çözer; raw=binary.

    401/403/404 HEMEN ApiError fırlatır (yenileme/dur tespiti için);
    diğer hatalar + ağ kesintileri MAX_HTTP_TRIES kez geri çekilerek
    tekrarlanır (1.2s, 2.4s, 3.6s).
    """
    url = path if path.startswith("http") else base + path
    data = None
    headers = {
        "User-Agent": UA,
        "Accept": "application/json" if not raw else "*/*",
        "x-region": XREGION,
    }
    if token:
        headers["Authorization"] = "Bearer " + token
    if cookie:
        headers["Cookie"] = cookie
    if base == BASE:
        headers["Origin"] = BASE
        headers["Referer"] = BASE + "/"
    if body is not None:
        data = json.dumps(body).encode("utf-8")
        headers["Content-Type"] = "application/json"
    if extra_headers:
        headers.update(extra_headers)
    req = urllib.request.Request(url, data=data, method=method, headers=headers)
    last = None
    for attempt in range(MAX_HTTP_TRIES):
        try:
            with urllib.request.urlopen(req, timeout=timeout, context=_CTX) as r:
                blob = r.read()
                if raw:
                    return r.status, blob, r.headers
                try:
                    return json.loads(blob.decode("utf-8"))
                except Exception:
                    return {"_raw": blob.decode("utf-8", "replace")}
        except urllib.error.HTTPError as e:
            blob = b""
            try:
                blob = e.read()
            except Exception:
                pass
            if e.code in (401, 403, 404):
                raise ApiError(e.code, blob.decode("utf-8", "replace"), path)
            last = ApiError(e.code, blob.decode("utf-8", "replace"), path)
        except Exception as e:
            last = e
        time.sleep(1.2 * (attempt + 1))
    raise last if last else RuntimeError("http: bilinmeyen hata")
