#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
GithubEater çekirdeği — GitHub API için DUVAR-FARKINDA HTTP istemci (sıfır bağımlılık, yalnız stdlib).

Önceki oturumların canlı ölçülmüş dersleri (hepsi GITHUB_LIMITS.md'de kanıtlı):
  1. Havuzlar AYRI: core 5000/saat · search 30/DK · code_search 10/DK · graphql 5000/saat (AYRI havuz!).
  2. Liste uçlarında 100 sayfa / 30.000 öğe TAVANI var (301. istek → 422).
  3. ETag 304 = ÜCRETSİZ (kota hiç düşmez) — izleme kanalı.
  4. GraphQL ikincil limiti: 4-5 paralel kanal 403 + retry-after tetikler; CEZA YAPIŞKAN (soğuma şart).
  5. GraphQL TRICKLE-HANG: ağır iç içe sayfa (50 issue × 30 yorum) SUNUCU TARAFINDAN sonsuz damla damla
     gönderilir, hiç dönmez. ÇARE: istek başına HARD-DEADLINE (thread + join) + sayfa küçültme.

Mimari:
  - _Conn thread-lokal (her iş parçacığı kendi keep-alive bağlantısını kullanır — çok thread bozulmaz).
  - Havuz izleme: x-ratelimit-* başlıkları küçük harfe normalize edilir, reset-farkında bekleme
    (meşgul döngü yok: reset zamanına kadar tek sleep).
  - 403 ikincil limit → retry-after uyku + devam; 502/503 → üstel geri çekilme.
  - rest()/graphql() çağrıları deadline parametresi alır: istek arka plan thread'inde koşar,
    join(timeout) ile beklenir; aşılırsa soket kapatılır (trickle-hang ölür) ve
    DeadlineExceeded fırlatılır → çağıran sayfayı küçültüp yeniden dener.
"""
import http.client
import json
import os
import ssl
import threading
import time

API_HOST = "api.github.com"
RAW_HOST = "raw.githubusercontent.com"

_UA = "GithubEater/1.1 (+https://github.com/0xByteDeveloper/AI_TOOLS)"
_TLS = ssl.create_default_context()
_API_VER = "2022-11-28"


class DeadlineExceeded(Exception):
    """İstek hard-deadline'ı aştı (GraphQL trickle-hang). Soket kapatıldı; küçük sayfayla tekrar dene."""


class _Conn:
    """Tek bir host için keep-alive HTTPS bağlantısı (thread-lokal kullanılır)."""

    def __init__(self, host):
        self.host = host
        self.conn = None

    def get(self):
        if self.conn is None:
            self.conn = http.client.HTTPSConnection(self.host, timeout=60, context=_TLS)
        return self.conn

    def reset(self):
        try:
            if self.conn is not None:
                self.conn.close()
        except Exception:
            pass
        self.conn = None


_tls = threading.local()


def _conn_for(host):
    """Bu thread'in host bağlantısını döndür (yoksa yarat)."""
    key = "c_" + host
    d = _tls.__dict__
    if key not in d:
        d[key] = _Conn(host)
    return d[key]


class GH:
    """GitHub istemcisi: havuz-farkında rate-limit + geri çekilme + ETag + hard-deadline."""

    def __init__(self, token=None, log=None, max_retry=8):
        self.token = token or os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN")
        self.log = log or (lambda *a: None)
        self.max_retry = max_retry
        self.lock = threading.Lock()
        # havuz -> {"remaining": int|None, "limit": int|None, "reset": epoch|None}
        self.pools = {}
        # ikincil limit sayaçları (kanıt/istatistik için)
        self.stats = {"rest_403_wait": 0, "gql_403_wait": 0, "backoff_502": 0,
                     "deadline_kill": 0, "etag_304": 0, "requests": 0}

    # ------------------------------------------------------------- başlıklar

    def _headers(self, accept="application/vnd.github+json", etag=None, raw=False):
        h = {"User-Agent": _UA, "Accept": accept}
        if self.token:
            h["Authorization"] = "Bearer " + self.token
        if raw:
            h.pop("X-GitHub-Api-Version", None)
            h.pop("Accept", None)
        else:
            h["X-GitHub-Api-Version"] = _API_VER
        if etag:
            h["If-None-Match"] = etag
        return h

    # ------------------------------------------------------------- havuzlar

    def _absorb(self, pool, hdrs):
        """x-ratelimit-* başlıklarını havuza yaz (başlık anahtarları küçük harfe normalize)."""
        rem = hdrs.get("x-ratelimit-remaining")
        lim = hdrs.get("x-ratelimit-limit")
        rst = hdrs.get("x-ratelimit-reset")
        if rem is None:
            return
        with self.lock:
            p = self.pools.setdefault(pool, {})
            try:
                p["remaining"] = int(rem)
                p["limit"] = int(lim) if lim else p.get("limit")
                p["reset"] = int(rst) if rst else p.get("reset")
            except (TypeError, ValueError):
                pass

    def _pool_wait(self, pool):
        """Havuz tükendiyse reset zamanına kadar UYU (meşgul döngü yok)."""
        while True:
            with self.lock:
                p = self.pools.get(pool)
            if not p or p.get("remaining") is None or p["remaining"] > 0 or p.get("reset") is None:
                return
            now = time.time()
            sleep_s = p["reset"] - now + 2.0
            if sleep_s > 0:
                self.log(f"[pool:{pool} tükendi — reset'e kadar {sleep_s:.0f}s uyu]")
                time.sleep(min(sleep_s, 3600))
            else:
                return

    def pool_state(self, pool="core"):
        with self.lock:
            p = dict(self.pools.get(pool) or {})
        return p

    # ------------------------------------------------------------- ham istek

    def _raw_request(self, host, method, path, headers, body=None, conn=None):
        """Keep-alive istek; hata olursa bağlantıyı yeniler ve BİR kez tekrar dener."""
        c = conn or _conn_for(host)
        for attempt in (0, 1):
            try:
                h = c.get()
                h.request(method, path, body=body, headers=headers)
                r = h.getresponse()
                data = r.read()
                return r.status, dict(r.getheaders()), data
            except Exception:
                c.reset()
                if attempt == 1:
                    raise
        raise RuntimeError("ulaşılmaz")

    def _with_deadline(self, fn, deadline):
        """fn'i arka plan thread'inde koştur, join(timeout); aşılırsa soketi kapat + DeadlineExceeded.

        trickle-hang dersi (canlı ölçüm): GitHub GraphQL ağır iç içe sayfayı sonsuz
        damla damla gönderir; tek thread'de beklemek donma demek. Soketi kapatmak
        hem bu isteği öldürür hem de arka plan thread'ini bağlantı hatasıyla bitirir.
        """
        if not deadline:
            return fn()
        holder = {}

        def run():
            try:
                holder["res"] = fn()
            except BaseException as e:  # noqa: BLE001 — thread sınırından taşır
                holder["err"] = e

        t = threading.Thread(target=run, daemon=True)
        t.start()
        t.join(deadline)
        if t.is_alive():
            with self.lock:
                self.stats["deadline_kill"] += 1
            # soketleri kapat → thread'in read() çağrısı hata alıp ölür
            for key in list(_tls.__dict__.keys()):
                if key.startswith("c_"):
                    try:
                        _tls.__dict__[key].reset()
                    except Exception:
                        pass
            raise DeadlineExceeded(f"{deadline}s deadline aşıldı (trickle-hang)")
        if "err" in holder:
            raise holder["err"]
        return holder["res"]

    # ------------------------------------------------------------- REST

    def rest(self, method, path, body=None, accept="application/vnd.github+json",
             pool="core", etag=None, deadline=None, retry_wait=1.0):
        """REST çağrısı: havuz bekleme + ikincil limit uykusu + 502 geri çekilme.

        Dönüş: (status, json_veri, etag)
          - 304 (ETag) → (304, None, etag) ve KOTA DÜŞMEZ.
          - 422 sayfalama tavanı vb. → çağıran bilir; biz yine döndürürüz.
        """
        payload = json.dumps(body).encode() if body is not None else None
        if payload is not None:
            headers = self._headers(accept, etag)
            headers["Content-Type"] = "application/json"
        else:
            headers = self._headers(accept, etag)

        retry = 0
        while True:
            self._pool_wait(pool)
            fn = lambda: self._raw_request(API_HOST, method, path, headers, payload)  # noqa: E731
            status, hdrs, data = self._with_deadline(fn, deadline)
            # başlık anahtarlarını küçük harfe normalize et (https sunucusu karışık gönderir)
            hdrs = {k.lower(): v for k, v in hdrs.items()}
            self.stats["requests"] += 1
            if pool == "core" and "x-ratelimit-remaining" in hdrs and "search" not in path:
                self._absorb(pool, hdrs)
            else:
                self._absorb(pool, hdrs)

            if status == 304:
                self.stats["etag_304"] += 1
                return 304, None, (hdrs.get("etag") or etag)
            if status == 403 and (b"secondary rate limit" in data.lower()
                                  or b"rate limit" in data.lower()
                                  or "retry-after" in hdrs):
                # ikincil limit: retry-after kadar uyu ve AYNI istekle devam
                wait = float(hdrs.get("retry-after") or retry_wait)
                wait = max(wait, 5.0)
                with self.lock:
                    self.stats["rest_403_wait"] += 1
                self.log(f"[403 ikincil limit — {wait:.0f}s uyu, devam]")
                time.sleep(wait)
                retry_wait = min(wait * 2, 300)
                retry += 1
                if retry > self.max_retry:
                    return 403, {"message": data.decode("utf-8", "replace")}, None
                continue
            if status in (502, 503):
                # GraphQL kapısı bazen 502 verir — üstel geri çekilme
                with self.lock:
                    self.stats["backoff_502"] += 1
                back = retry_wait * 2 if retry_wait >= 1 else 2.0
                self.log(f"[{status} — {back:.0f}s geri çekilme]")
                time.sleep(back)
                retry += 1
                if retry > self.max_retry:
                    return status, None, None
                continue

            try:
                parsed = json.loads(data) if data else None
            except ValueError:
                parsed = {"_raw": data.decode("utf-8", "replace")[:500]}
            return status, parsed, hdrs.get("etag")

    def get(self, path, **kw):
        return self.rest("GET", path, **kw)

    # ------------------------------------------------------------- GraphQL

    def graphql(self, query, variables=None, deadline=45.0, retry_wait=2.0, shrink_cb=None):
        """GraphQL çağrısı (AYRI havuz). İkincil limitte uyu + devam (ceza yapışkan: min 60s).

        trickle-hang: ağır sorgu sonsuz sürebilir → deadline zorunlu (varsayılan 45s).
        shrink_cb: 502 kapı hatasında çağrılır — çağıran SAYFA BOYUTUNU KÜÇÜLTÜR
        (ölçüm dersi: 50-issue'luk bodyText'li ağır sayfa 502'yi tetikler; küçük
        sayfa aynı veriyi kotasız ve uykusuz taşır).
        """
        body = json.dumps({"query": query, "variables": variables or {}}).encode()
        headers = self._headers("application/json")
        headers["Content-Type"] = "application/json"

        retry = 0
        while True:
            self._pool_wait("graphql")
            fn = lambda: self._raw_request(API_HOST, "POST", "/graphql", headers, body)  # noqa: E731
            status, hdrs, data = self._with_deadline(fn, deadline)
            hdrs = {k.lower(): v for k, v in hdrs.items()}
            self.stats["requests"] += 1
            self._absorb("graphql", hdrs)

            if status == 200 and data:
                try:
                    return json.loads(data)
                except ValueError:
                    return {"errors": [{"message": "bozuk JSON"}]}
            if status == 403 or (status == 200 and not data):
                msg = data[:200].decode("utf-8", "replace") if isinstance(data, (bytes, bytearray)) else ""
                wait = float(hdrs.get("retry-after") or 0) or retry_wait
                wait = max(wait, 60.0 if "secondary" in msg or status == 403 else wait)
                with self.lock:
                    self.stats["gql_403_wait"] += 1
                self.log(f"[GraphQL 403 ikincil — {wait:.0f}s uyu (ceza yapışkan), devam]")
                time.sleep(wait)
                retry += 1
                if retry > self.max_retry:
                    return {"errors": [{"message": f"403 ikincil limit {retry} deneme sonrası", "status": 403}]}
                continue
            if status in (502, 503, 504):
                # 502/503/504 = ağır sorgu kapıyı boğuyor → BEKLEME BÜYÜMEZ (tavan 15s),
                # gerçek çare shrink_cb ile sayfa küçültme (ölçüm dersi)
                with self.lock:
                    self.stats["backoff_502"] += 1
                back = min(max(retry_wait * 2, 5.0), 15.0)
                self.log(f"[GraphQL {status} — {back:.0f}s geri çekilme + sayfa küçültme]")
                if shrink_cb:
                    try:
                        shrink_cb()
                    except Exception:
                        pass
                time.sleep(back)
                retry += 1
                if retry > self.max_retry:
                    return {"errors": [{"message": f"{status} kapı hatası", "status": status}]}
                continue
            return {"errors": [{"message": f"HTTP {status}", "status": status}]}

    # ------------------------------------------------------------- raw CDN

    def raw(self, path, with_token=False, deadline=30.0):
        """raw.githubusercontent.com — ANAHTARSIZ çalışır, KOTA-DIŞI kanal (ölçüm: 62 dosya/sn).

        path: 'owner/repo/ref/dosya/yolu'
        """
        headers = {"User-Agent": _UA, "Accept": "application/vnd.github.raw"}
        if self.token:
            headers["Authorization"] = "Bearer " + self.token
        fn = lambda: self._raw_request(RAW_HOST, "GET", "/" + path, headers)  # noqa: E731
        status, hdrs, data = self._with_deadline(fn, deadline)
        return status, data


def fmt_pool(p):
    if not p or p.get("remaining") is None:
        return "?"
    r = p.get("reset")
    if r:
        left = max(0, int(r - time.time()))
        return f"{p['remaining']}/{p.get('limit','?')} (reset {left}s)"
    return f"{p['remaining']}/{p.get('limit','?')}"
