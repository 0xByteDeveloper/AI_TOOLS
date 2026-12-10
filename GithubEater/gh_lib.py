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


def _parse_proxy(url):
    """'http://h:p' | 'socks5://h:p' | 'socks5h://h:p' → (scheme, host, port);
    boş/geçersiz → None. Kaynak: GH_PROXY ortam değişkeni (blok-fallback merdiveni)."""
    url = (url or "").strip()
    if not url:
        return None
    if "://" not in url:
        url = "http://" + url
    scheme, rest = url.split("://", 1)
    scheme = scheme.lower()
    if scheme not in ("http", "https", "socks5", "socks5h"):
        raise ValueError("GH_PROXY şeması http/https/socks5/socks5h olmalı: %r" % url)
    host, _, port = rest.partition(":")
    return ("http" if scheme in ("http", "https") else scheme,
            host, int(port) if port else (443 if scheme in ("https", "socks5", "socks5h") else 80))


PROXY = _parse_proxy(os.environ.get("GH_PROXY"))


def _connect(host, timeout=60):
    """GH_PROXY tanımlıysa bağlantıyı proxy'den kur; değilse doğrudan.

    http/https proxy  → CONNECT tüneli (Opera/Hola yerel proxy'si)
    socks5/socks5h    → PySocks el sıkışması + TLS sarması (WARP/wireproxy)
    Token KOTA'SI IP'ye değil token'a bağlı olduğundan VPN altında da
    5.000/saat çekilir; VPN yalnız GECİKME ekler (ölçüm: WARP ~+3,2sn,
    Opera ~+1,4sn / istek).
    """
    if PROXY is None:
        return http.client.HTTPSConnection(host, timeout=timeout, context=_TLS)
    scheme, phost, pport = PROXY
    if scheme == "http":
        c = http.client.HTTPSConnection(phost, pport, timeout=timeout, context=_TLS)
        c.set_tunnel(host)  # CONNECT tünelesi
        return c
    # socks5 / socks5h (socks5h = DNS'i proxy çözer)
    try:
        import socks  # PySocks — pip install pysocks
    except ImportError:
        raise RuntimeError("socks5 proxy için PySocks gerekli: pip install pysocks")
    s = socks.socksocket()
    s.set_proxy(socks.SOCKS5, phost, pport,
                rdns=(scheme == "socks5h"))
    s.settimeout(timeout)
    s.connect((host, 443))
    tls_sock = _TLS.wrap_socket(s, server_hostname=host)
    c = http.client.HTTPSConnection(host, timeout=timeout)
    c.sock = tls_sock  # önceden bağlanmış TLS soketi — connect() atlanır
    return c


class DeadlineExceeded(Exception):
    """İstek hard-deadline'ı aştı (GraphQL trickle-hang). Soket kapatıldı; küçük sayfayla tekrar dene."""


class _Conn:
    """Tek bir host için keep-alive HTTPS bağlantısı (thread-lokal kullanılır)."""

    def __init__(self, host):
        self.host = host
        self.conn = None

    def get(self):
        if self.conn is None:
            self.conn = _connect(self.host)  # GH_PROXY varsa VPN'den, yoksa doğrudan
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
    """GitHub istemcisi: havuz-farkında rate-limit + TOKEN HAVUZU + geri çekilme + ETag + hard-deadline.

    TOKEN HAVUZU (YouTube mod_7 IP-rotasyonu muadili): her token kendi
    5.000+5.000/saat çift havuzuna sahiptir → N token = N kat kota.
    Token tükenince UYUMAK YERİNE bütçesi olan sonraki tokene geçilir.
    Kaynaklar: --token (tek) · GH_TOKENS (virgülle ayrılmış) · GITHUB_TOKEN.
    """

    def __init__(self, token=None, tokens=None, log=None, max_retry=8):
        toks = list(tokens) if tokens else []
        if not toks:
            env_multi = os.environ.get("GH_TOKENS", "")
            if env_multi.strip():
                toks = [t.strip() for t in env_multi.split(",") if t.strip()]
        single = token or os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN")
        if single and single not in toks:
            toks.append(single)
        self.tokens = toks or [None]  # anonim = tek 'None' elemanı
        self.token = self.tokens[0]
        self.log = log or (lambda *a: None)
        self.max_retry = max_retry
        self.lock = threading.Lock()
        self._ti = 0  # round-robin imleç
        # token başına havuz haritası: pools[token_idx][havuz] = {remaining, limit, reset}
        self._pools = [{} for _ in self.tokens]
        # ikincil limit sayaçları (kanıt/istatistik için)
        self.stats = {"rest_403_wait": 0, "gql_403_wait": 0, "backoff_502": 0,
                     "deadline_kill": 0, "etag_304": 0, "requests": 0,
                     "token_rotate": 0}

    # ------------------------------------------------------------- başlıklar

    def _headers(self, accept="application/vnd.github+json", etag=None, raw=False, token=None):
        h = {"User-Agent": _UA, "Accept": accept}
        tok = token or self.token
        if tok:
            h["Authorization"] = "Bearer " + tok
        if raw:
            h.pop("X-GitHub-Api-Version", None)
            h.pop("Accept", None)
        else:
            h["X-GitHub-Api-Version"] = _API_VER
        if etag:
            h["If-None-Match"] = etag
        return h

    # ------------------------------------------------------------- havuzlar

    def _absorb(self, ti, pool, hdrs):
        """x-ratelimit-* başlıklarını token-in havuzuna yaz (anahtarlar küçük harfe normalize)."""
        rem = hdrs.get("x-ratelimit-remaining")
        lim = hdrs.get("x-ratelimit-limit")
        rst = hdrs.get("x-ratelimit-reset")
        if rem is None:
            return
        with self.lock:
            p = self._pools[ti].setdefault(pool, {})
            try:
                p["remaining"] = int(rem)
                p["limit"] = int(lim) if lim else p.get("limit")
                p["reset"] = int(rst) if rst else p.get("reset")
            except (TypeError, ValueError):
                pass

    def _pick(self, pool):
        """Bu havuzda bütçesi olan token seç (round-robin); token bitti → ROTASYON (uyku değil).
        Hepsi tükendiyse en erken reset'e kadar uyu ve round-robin'den devam et."""
        while True:
            with self.lock:
                n = len(self.tokens)
                for k in range(n):
                    ti = (self._ti + k) % n
                    p = self._pools[ti].get(pool)
                    if not p or p.get("remaining") is None or p["remaining"] > 0:
                        if ti != self._ti and n > 1:
                            self.stats["token_rotate"] += 1
                            self.log(f"[token rotasyonu: #{self._ti}→#{ti} ({pool} bütçesi vardı)]")
                        self._ti = ti
                        return ti
                # hepsi tükendi: en erken reset'i bekle
                resets = [self._pools[i][pool].get("reset") for i in range(n)
                          if self._pools[i].get(pool) and self._pools[i][pool].get("reset")]
                if not resets:
                    return self._ti
                sleep_s = min(resets) - time.time() + 2.0
            if sleep_s > 0:
                self.log(f"[pool:{pool} TÜM tokenller tükendi — reset'e kadar {sleep_s:.0f}s uyu]")
                time.sleep(min(sleep_s, 3600))
            else:
                return self._ti

    def pool_state(self, pool="core"):
        """Tüm tokenlerin TOPLAM görünümü (görüntüleme için)."""
        with self.lock:
            rem = lim = 0
            resets = []
            known = False
            for tp in self._pools:
                p = tp.get(pool)
                if p and p.get("remaining") is not None:
                    known = True
                    rem += p["remaining"]
                    lim += p.get("limit") or 0
                    if p.get("reset"):
                        resets.append(p["reset"])
        if not known:
            return {}
        out = {"remaining": rem, "limit": lim}
        if resets:
            out["reset"] = min(resets)
        return out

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

        retry = 0
        while True:
            ti = self._pick(pool)
            headers = self._headers(accept, etag, token=self.tokens[ti])
            if payload is not None:
                headers["Content-Type"] = "application/json"
            fn = lambda: self._raw_request(API_HOST, method, path, headers, payload)  # noqa: E731
            status, hdrs, data = self._with_deadline(fn, deadline)
            # başlık anahtarlarını küçük harfe normalize et (https sunucusu karışık gönderir)
            hdrs = {k.lower(): v for k, v in hdrs.items()}
            self.stats["requests"] += 1
            # İKİ ÇEŞİT 403 VAR (ölçüm dersi 2026-12-10):
            #   primary   = kota bitti → x-ratelimit-remaining GERÇEKTEN 0 → ABSORB ET
            #   secondary = kötüye kullanım dedektörü → başlıklar YALAN SÖYLER
            #     (ölçüm: secondary 403 'remaining: 0' derken gerçek havuz 1834/5000 idi
            #      — /rate_limit ile kanıt) → POISON ETMESİN diye absorb ATLANIR
            secondary_403 = (status == 403 and ("retry-after" in hdrs
                                               or b"secondary rate limit" in data.lower()))
            if not secondary_403:
                self._absorb(ti, pool, hdrs)

            if status == 304:
                self.stats["etag_304"] += 1
                return 304, None, (hdrs.get("etag") or etag)
            if secondary_403:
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

        retry = 0
        while True:
            ti = self._pick("graphql")
            headers = self._headers("application/json", token=self.tokens[ti])
            headers["Content-Type"] = "application/json"
            fn = lambda: self._raw_request(API_HOST, "POST", "/graphql", headers, body)  # noqa: E731
            status, hdrs, data = self._with_deadline(fn, deadline)
            hdrs = {k.lower(): v for k, v in hdrs.items()}
            self.stats["requests"] += 1
            # 403-ikincil başlıkları havuza YAZMA (rest() ile aynı zehir dersi)
            if not (status == 403):
                self._absorb(ti, "graphql", hdrs)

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
