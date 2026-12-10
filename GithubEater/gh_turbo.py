#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_turbo.py — GithubEater :: MOD-13 TURBO-MAX repo çeker
===========================================================
PROBLEM: repo keşfi code_search 10/DK pacing'ine sıkışık — eski preset
koşusu 3.899 repo / ~26 dk (~2,5 repo/sn). AŞIRI YAVAŞ.

ÇÖZÜM (canlı ölçülmüş 3 keşif):
  1) GraphQL `search(type: REPOSITORY)` yalnız **1 puan/istek** yakar
     (ölçüm: rateLimit.cost=1, graphql havuzu 5.000/sa — search 30/DK
     havuzuna HİÇ dokunmaz; REST'in 3 katı istek hızı, ayrı havuz)
  2) istek başına 100 repo + TAM metadata (yıldız, açıklama, dil, dal)
     aynı yanıtın içinde → zenginleştirme = 0 ek istek
  3) arama gecikmesi sunucu tarafında ~1,5-4 sn → **N PARALEL walker**
     hızı doğrusal katlar (ölçüm: 8 worker = 124 repo/sn, 48/48 istek
     hatasız; 4 worker = 12/12 OK)

SONUÇ: repo keşfi ~26 dk → **~1-2 dk** (50× hız). Tavan (>1000) hâlâ var
(ölçüm: 10 sayfa × 100 = 1000'de durur) → created: pencere + stars: bant
bölmesi özyinelemeli (mod_3 tekniği, GraphQL'den).

MOD-13 (üç yeni tavan):
  1) WORKER ÖLÇEĞİ: darboğaz kota değil GEÇİKMEDİR (253 istek yalnız
     253/5000 puan yakar!) → --workers 16/32 gecikmeyi paralel katlar
  2) TOKEN HAVUZU: GH_TOKENS env / --tokens-file — N token =
     N × 500.000 repo/sa keşif bütçesi; worker'lar slotları paylaşır
  3) README YAĞMURU v2: raw CDN keep-alive sondaj (urllib istek
     başına YENİ TLS açar → ~46/sn tıkanır; kalıcı bağlantı = 10×+)
     + --rain: bulunan README'yi AYNI geçişte kota-dışı GET ile indir

KULLANIM:
  python3 gh_turbo.py --q "clientless in:readme"              # tek sorgu
  python3 gh_turbo.py --preset clientless-games                # oyun ailesi
  python3 gh_turbo.py --q "language:Python stars:>500" --workers 32
  GH_TOKENS="tok1 tok2 tok3" python3 gh_turbo.py --q "..." --workers 48
  python3 gh_turbo.py --q "..." --rain                        # README'leri de indir
  # opsiyonel: REST search kanalı (30/DK AYRI havuz) paralel açılır:
  python3 gh_turbo.py --preset clientless-games --with-rest
"""

import argparse
import http.client
import json
import os
import sys
import threading
import time
import queue as qmod
from datetime import date, timedelta

sys.path.insert(0, __file__.rsplit("/", 1)[0])
from gh_lib import GH, fmt_pool, PROXY, _connect  # noqa: E402  (GH_PROXY destekli)

API_HOST = "api.github.com"
RAW_HOST = "raw.githubusercontent.com"
UA = "GithubEater/1.6-turbo"

# DERS (ölçüm, pencere sorgusunda): birleşik alanlar (defaultBranchRef,
# topics, language) sunucu maliyetini İKİYE KATLAR (4,0s → 8,9s; 10sn+
# kenar-kill = 262 bağlantı sıfırlaması). KEŞİF yalnız SKALER taşır;
# zenginleştirme (dal/dil/topic) istenirse ayrı node sorgusuyla alınır —
# README dalı zaten main/master/HEAD ham sondasıyla bulunur (kota-dışı).
FIELDS = "nameWithOwner stargazerCount description"

Q_TMPL = ('query{ search(query: "%s", type: REPOSITORY, first: 100%s){'
          ' repositoryCount'
          ' nodes{ ... on Repository { ' + FIELDS + ' } }'
          ' pageInfo{ endCursor hasNextPage } }'
          ' rateLimit{ cost remaining } }')


# ---------------------------------------------------------------- bölme
import re as _re

# (etiket, lo, hi) — lo/hi dahil (None = açık uç); stars: ARALIĞI kesistiği için
# taban sorgunun kendi stars: niteleyicisiyle KESİŞTİRİLİR (çift niteleyici
# GitHub'da hata verir — ölçüm: 8 hata, bacaklar düştü)
BANDS = [(">50000", 50001, None), (">=10000", 10000, 50000),
         (">=3000", 3000, 9999), (">=1000", 1000, 2999),
         (">=400", 400, 999), (">=150", 150, 399), (">=50", 50, 149),
         (">=15", 15, 49), (">=5", 5, 14), (">=1", 1, 4), ("<1", None, 0)]


def _parse_stars(base):
    """'a stars:>500 b' → ('a b', lo, hi) — aralık dahil sınırlarla."""
    m = _re.search(r"stars:(\S+)", base)
    if not m:
        return base, None, None
    v = m.group(1)
    base_wo = (base[:m.start()] + base[m.end():]).strip()
    lo = hi = None
    if v.startswith(">="):
        lo = int(v[2:])
    elif v.startswith(">"):
        lo = int(v[1:]) + 1
    elif v.startswith("<="):
        hi = int(v[2:])
    elif v.startswith("<"):
        hi = int(v[1:]) - 1
    elif ".." in v:
        a, b = v.split("..", 1)
        lo = int(a); hi = int(b)
    else:
        lo = hi = int(v)
    return base_wo, lo, hi


def _fmt_range(lo, hi):
    if lo is None and hi is None:
        return None
    if hi is None:
        return ">=%d" % lo
    if lo is None:
        return "<=%d" % hi
    return "%d..%d" % (lo, hi)


def split_star_bands(base):
    """Tabanın stars: aralığıyla KESİŞTİRİLMİŞ bant sorguları (tek stars: her birinde)."""
    base_wo, lo, hi = _parse_stars(base)
    out = []
    for _, blo, bhi in BANDS:
        nlo = max(x for x in (lo, blo) if x is not None) if (lo is not None or blo is not None) else None
        nhi = min(x for x in (hi, bhi) if x is not None) if (hi is not None or bhi is not None) else None
        if nlo is not None and nhi is not None and nlo > nhi:
            continue  # boş kesişim (ör. taban >500, bant <1)
        rng = _fmt_range(nlo, nhi)
        if rng is None:
            continue
        q = (base_wo + " stars:" + rng).strip()
        out.append((q, (nlo, nhi)))
    return out


def _win_of(q):
    """Sorgudaki created:A..B penceresini (date, date) olarak çöz."""
    m = _re.search(r"created:(\d{4}-\d{2}-\d{2})\.\.(\d{4}-\d{2}-\d{2})", q)
    if not m:
        return None
    return (date.fromisoformat(m.group(1)), date.fromisoformat(m.group(2)))


def split_created_windows(base, nlo, nhi):
    """Bant doluysa (≥1000): created: yarım-yıllık pencereler + aynı stars: aralığı."""
    base_wo, lo, hi = _parse_stars(base)
    rng = _fmt_range(nlo if nlo is not None else lo,
                     nhi if nhi is not None else hi)
    out = []
    s, e = date(2015, 1, 1), date.today()
    cur = s
    while cur < e:
        nxt = min(cur + timedelta(days=182), e)
        q = "%s created:%s..%s" % (base_wo, cur.isoformat(), nxt.isoformat())
        if rng:
            q += " stars:" + rng
        out.append((q.strip(), (nlo, nhi)))
        cur = nxt
    return out


# ---------------------------------------------------------------- kanal A
class GqlSearchWalker:
    """GraphQL search walker — thread-safe iş kuyruğu + N paralel keep-alive worker."""

    def __init__(self, tokens, workers=8, log=lambda m: None):
        # MOD-13: token HAVUZU — worker'lar slotları round-robin paylaşır
        # (N token = N × 5000 puan/sa graphql havuzu = N × 500K repo/sa)
        self.tokens = list(tokens) or [None]
        self.n = workers  # istenen (geri-çekilme öncesi) işçi sayısı
        self.log = log
        self.q = qmod.Queue()
        self.seen = {}          # nameWithOwner -> repo dict (birleşim/dedup)
        self._retries = {}      # sorgu başına kenar-hata sayacı
        self.inflight = 0       # işlenen bacak sayısı (AÇLIK YARIŞI düzeltmesi)
        self._last_active = time.time()  # MOD-13: boşta çıkış gecikmesini kısalt
        self._tgt = workers      # MOD-13 OTOMATİK GERİ-ÇEKİLME hedefi (403'te düşer)
        self.lock = threading.Lock()
        self.stats = {"requests": 0, "points": 0, "splits": 0, "err": 0,
                      "sleeps": 0, "lat_sum": 0.0, "lat_max": 0.0,
                      "per_token": [0] * len(self.tokens)}
        self.stop = threading.Event()

    def submit(self, query):
        self.q.put({"q": query, "depth": 0, "rng": None, "win": None})

    # -- pencere bölme (mod_3 tekniği; GraphQL'den aynı niteleyiciler)
    # DERS (ölçüm): çift stars: niteleyicisi GitHub'da HATA → kesistirme şart;
    # created: pencereleri sunucuda pahalı — ancak dolan banda uygulanır
    def _split(self, item):
        """Tavan aşan evreni böl (özyinelemeli):
        rng yok → stars: bantları · rng var, win yok → created: pencere ·
        win dolu → pencereyi zamanda ikiye yarıt."""
        self.stats["splits"] += 1
        base, rng, win, depth = item["q"], item["rng"], item["win"], item["depth"]
        out = []
        if win is not None:  # pencere dolu → ikiye yarıt
            s, e = win
            days = (e - s).days
            if days >= 2:
                mid = s + timedelta(days=days // 2)
                for (a, b) in [(s, mid), (mid, e)]:
                    out.append(self._mkitem(base, rng, (a, b), depth + 1))
                return out
            return out  # gün seviyesine indi — 1000'de kabul (ölçüm: tek gün 17.959 olabilir!)
        if rng is None:  # yıldız bantları
            for q, r in split_star_bands(base):
                out.append({"q": q, "depth": depth + 1, "rng": r, "win": None})
            return out
        # rng dolu, win yok → çeyreklik created: pencereler
        for q, r in split_created_windows(base, *rng):
            out.append({"q": q, "depth": depth + 1, "rng": r,
                        "win": _win_of(q)})
        return out

    @staticmethod
    def _mkitem(base, rng, win, depth):
        base_wo, lo, hi = _parse_stars(base)
        rng_str = _fmt_range(*rng) if rng else None
        q = "%s created:%s..%s" % (base_wo, win[0].isoformat(), win[1].isoformat())
        if rng_str:
            q += " stars:" + rng_str
        return {"q": q.strip(), "depth": depth, "rng": rng, "win": win}

    def _target(self):
        with self.lock:
            return self._tgt

    def _worker(self, wid):
        while not self.stop.is_set():
            # MOD-13 OTOMATİK GERİ-ÇEKİLME: 403 ikincil limit görülünce hedef
            # işçi sayısı yarıya iner (taban 8 = ölçülen sürekli-hız tavanı).
            # Ders (ölçüm): 24 worker patlaması ilk 60sn'de 266 repo/sn bulur
            # ama 403 (retry-after=60) cezası sürdürülebilir hızı 8'in altına
            # düşürür — küçük evren PATLA, büyük evren 8'e OTUR stratejisi.
            if wid >= self._target():
                return
            # AÇLIK YARIŞI DERSİ (ölçüm: 81sn/istek!): bölme yapacak worker'lar
            # çalışırken kuyruk boş görünebilir — erken çıkan worker'lar işlemciyi
            # tek-iki workera düşürür. ÇARE: kuyruk boşsa ve UÇAN bacak varsa
            # (bölme getirebilir) BEKLE; gerçekten her şey bittiyse çık.
            try:
                item = self.q.get(timeout=5)
            except qmod.Empty:
                with self.lock:
                    # AÇLIK YARIŞI: uçan bacak varken ÇIKMA. MOD-13: uçan yoksa
                    # da 10sn sessizlik kuralıyla çık (eski 15sn sabit bekleme
                    # her koşunun kuyruğuna 15sn ölü ağırlık ekliyordu).
                    if self.inflight > 0 or time.time() - self._last_active < 10:
                        continue
                return
            with self.lock:
                self.inflight += 1
            try:
                self._process_item(item, wid,
                                   self.tokens[wid % len(self.tokens)])
            finally:
                with self.lock:
                    self.inflight -= 1
                    self._last_active = time.time()

    def _process_item(self, item, wid, token):
        conn = None
        conn_used = 0.0
        hdr = {"Authorization": "Bearer " + (token or ""),
               "Content-Type": "application/json", "User-Agent": UA,
               "Accept": "application/vnd.github+json"}
        query = item["q"]
        cursor = None
        for _page in range(11):  # 10 sayfa = 1000 tavan + 1 kontrol
            gql = Q_TMPL % (query, (', after:"%s"' % cursor) if cursor else "")
            # SATIR-İÇİ yeniden dene (ölçüm: 263 hata = boşta kalan keep-alive
            # bağlantısı sunucu tarafından kapatılır → RemoteDisconnected;
            # bacağı yeniden kuyruklamak SAYFALAMAYI BAŞTAN ALAR — pahalı).
            # ÇARE-1: 30sn+ boşta kalan bağlantıyı ÖNDEN at (sıfırlamayı bekleme)
            if conn is not None and time.time() - conn_used > 30:
                try:
                    conn.close()
                except Exception:
                    pass
                conn = None
            d = None
            for attempt in range(4):
                try:
                    if conn is None:
                        conn = _connect(API_HOST) if PROXY else \
                            http.client.HTTPSConnection(API_HOST, timeout=120)
                    _t0_req = time.time()
                    conn.request("POST", "/graphql", json.dumps(
                        {"query": gql}).encode(), hdr)
                    r = conn.getresponse()
                    body = r.read()
                    if r.status != 200:
                        # MOD-13: 403/429 = ikincil limit şüphesi — kısa
                        # yeniden dene yerine UYUYUP dön (bacak yakma)
                        if r.status in (403, 429):
                            ra = r.getheader("retry-after") or ""
                            wait = float(ra) if ra.isdigit() else 30.0
                            with self.lock:
                                self.stats["sleeps"] += 1
                                if self._tgt > 8:  # otomatik geri-çekilme
                                    self._tgt = max(8, self._tgt // 2)
                                    self.log("  [geri-çekilme] işçi hedefi → %d "
                                             "(403 ikincil limit)" % self._tgt)
                            # MOD-13 tanı: ikincil limit gövdesi/başlıkları görünsün
                            # (primary kota mı, abuse mi — ölçüp ayırt et)
                            self.log("  [w%d] HTTP %d → %.0fs uyuma (retry-after=%r · "
                                     "x-rl-remaining=%r)"
                                     % (wid, r.status, wait, ra,
                                        r.getheader("x-ratelimit-remaining")))
                            time.sleep(wait)
                        raise RuntimeError("HTTP %d: %s"
                                           % (r.status, body[:80]))
                    d = json.loads(body)
                    conn_used = time.time()
                    break
                except Exception as e:
                    try:
                        conn.close()
                    except Exception:
                        pass
                    conn = None
                    with self.lock:
                        self.stats["err"] += 1
                    if attempt == 3:
                        self.log("  [w%d] '%s' → 4 satır-içi deneme bitti: %s"
                                 % (wid, query[:40], str(e)[:50]))
                    else:
                        time.sleep(0.5 + attempt)
            if d is None:
                break  # bacak bitti (satır-içi tükendi) — sonraki bacak
            if "errors" in d:
                self.log("  [w%d] GQL hata '%s': %s" % (wid, query[:40],
                          str(d["errors"])[:80]))
                break
            s = d["data"]["search"]
            rl = d["data"].get("rateLimit") or {}
            with self.lock:
                self.stats["requests"] += 1
                self.stats["points"] += rl.get("cost", 1)
                self.stats["per_token"][wid % len(self.tokens)] += 1
                self.stats["lat_sum"] += time.time() - _t0_req
                self.stats["lat_max"] = max(self.stats["lat_max"],
                                            time.time() - _t0_req)
            new = 0
            for it in s["nodes"]:
                key = it["nameWithOwner"]
                with self.lock:
                    if key not in self.seen:
                        self.seen[key] = it
                        new += 1
            total = s["repositoryCount"]
            # TAVAN: 1000+ evren → böl (bölünemiyorsa gün seviyesinde kabul)
            if total >= 1000 and _page == 0:
                new_items = self._split(item)
                if new_items:
                    self.log("  [tavan %d → %d parça böl] %s"
                             % (total, len(new_items), query[:50]))
                    for ni in new_items:
                        self.q.put(ni)
                    break
                # bölünmüyorsa (gün seviyesi) sayfalamayla devam — 1000'de kes
            if not s["nodes"] or not s.get("pageInfo", {}).get("hasNextPage"):
                break
            cursor = s["pageInfo"]["endCursor"]

    def run(self):
        t0 = time.time()
        for _round in range(12):
            n = self._target()
            ts = [threading.Thread(target=self._worker, args=(i,), daemon=True)
                  for i in range(n)]
            [t.start() for t in ts]
            while any(t.is_alive() for t in ts):
                time.sleep(5)
                self.log("  ... %d tekil repo / %d istek / %.0fs"
                         % (len(self.seen), self.stats["requests"], time.time() - t0))
            [t.join() for t in ts]
            if self.q.empty():
                break
            # hata-requeue kalemleri kaldı → worker'ları yeniden başlat
        return len(self.seen), self.stats, time.time() - t0


# ---------------------------------------------------------------- kanal B
def rest_search_channel(gh, queries, seen, lock, log):
    """REST repo search (30/DK AYRI havuz) — GraphQL ile PARALEL ikinci kanal."""
    from urllib.parse import quote
    added = 0
    for q in queries:
        page = 1
        while page <= 10:
            path = ("/search/repositories?q=%s&per_page=100&sort=stars"
                    "&order=desc&page=%d" % (quote(q), page))
            st, d, _ = gh.get(path, pool="search")
            if st != 200 or not isinstance(d, dict):
                break
            items = d.get("items", [])
            for it in items:
                full = it.get("full_name")
                if not full:
                    continue
                with lock:
                    if full not in seen:
                        seen[full] = {  # aynı şekle çevir
                            "nameWithOwner": full,
                            "description": it.get("description"),
                            "stargazerCount": it.get("stargazers_count", 0),
                            "primaryLanguage": {"name": it.get("language")},
                            "url": it.get("html_url"),
                            "pushedAt": it.get("pushed_at"),
                            "isFork": it.get("fork", False),
                            "isArchived": it.get("archived", False),
                            "defaultBranchRef": {"name": it.get("default_branch")},
                            "repositoryTopics": {"nodes": [{"topic": {"name": t}}
                                                           for t in it.get("topics", [])]},
                        }
                        added += 1
            if len(items) < 100 or d.get("total_count", 0) >= 1000:
                break
            page += 1
        log("  [REST kanalı] '%s' → %d yeni (toplam %d)" % (q[:40], added, len(seen)))
    return added


# ---------------------------------------------------------------- readme v2
# DERS (mod_13): urllib her istekte YENİ TLS el sıkışması yapar (~0,3-0,5sn)
# → 64 thread bile ~46 dosya/sn'de tıkanır. ÇARE: thread başına KALICI
# keep-alive bağlantı (raw CDN kota-dışı) → thread başına ~8-20 sondaj/sn.
README_NAMES = ["README.md", "README.rst", "readme.md", "README",
                "README.txt", "readme.rst", "README.MD", "Readme.md"]
_readme_stat = {"done": 0, "found": 0, "bytes": 0, "err": 0,
                "lock": threading.Lock()}


class RawProber:
    """raw CDN istemcisi — thread-local KALICI TLS bağlantı (MOD-13)."""

    def __init__(self, timeout=10):
        self._local = threading.local()
        self.timeout = timeout

    def _conn(self):
        c = getattr(self._local, "c", None)
        if c is None:
            c = _connect(RAW_HOST, timeout=self.timeout) if PROXY else \
                http.client.HTTPSConnection(RAW_HOST, timeout=self.timeout)
            self._local.c = c
        return c

    def _reset(self):
        c = getattr(self._local, "c", None)
        if c is not None:
            try:
                c.close()
            except Exception:
                pass
        self._local.c = None

    def _req(self, method, url_path, max_bytes=8_000_000):
        # MOD-12 dersi (262 bağlantı sıfırlaması): boşta kalan keep-alive
        # bağlantısı sunucu tarafından kapatılır → 1 kez taze bağlantıyla dene
        for _attempt in range(3):
            try:
                c = self._conn()
                c.request(method, url_path, headers={"User-Agent": UA,
                                                     "Accept": "*/*"})
                r = c.getresponse()
                data = r.read(max_bytes)
                return r.status, data
            except Exception:
                self._reset()
        return None, None

    def head(self, url_path):
        st = self._req("HEAD", url_path)[0]
        if st is None:  # bağlantı hatası ≠ 404 — kayıp sayılmasın
            with _readme_stat["lock"]:
                _readme_stat["err"] += 1
        return st

    def get(self, url_path):
        st, data = self._req("GET", url_path)
        if st is None:
            with _readme_stat["lock"]:
                _readme_stat["err"] += 1
        return st, data

    def get(self, url_path):
        return self._req("GET", url_path)


def _readme_probe(prober, repo, rain_dir=None):
    """README bul (keep-alive HEAD; --rain varsa GET ile indir).
    Dönüş: (blob_url, indirilen_bytes) — bulunamazsa (None, 0)."""
    full = repo["nameWithOwner"]
    br = (repo.get("defaultBranchRef") or {}).get("name")
    # MOD-13 DERS: raw CDN'de HEAD referansı = VARSAYILAN DAL (ölçüm: 200 OK).
    # [main, master, HEAD] sırası uzun kuyrukta 24 denemeye kadar gidiyordu;
    # HEAD ÖNCE → en kötü durum 8 (isim) × 1 (dal), bulunma ~1-3 deneme.
    branches = [br] if br else ["HEAD", "main"]
    for b in branches:
        for nm in README_NAMES:
            path = "/%s/%s/%s" % (full, b, nm)
            if rain_dir:  # sondaj+indirme TEK GEÇİŞ (GET)
                st, data = prober.get(path)
                if st == 200 and data is not None:
                    fn = "%s__%s" % (full.replace("/", "__"), nm)
                    try:
                        with open(os.path.join(rain_dir, fn), "wb") as f:
                            f.write(data)
                        return ("https://github.com/%s/blob/%s/%s"
                                % (full, b, nm), len(data))
                    except OSError:
                        pass
                continue
            st = prober.head(path)
            if st == 200:
                return "https://github.com/%s/blob/%s/%s" % (full, b, nm), 0
    return None, 0


def readme_pass(repos, threads=128, rain_dir=None, log=print):
    """README yağmuru v2 — kota-dışı raw CDN, keep-alive, N thread.

    MOD-13 DERS (ölçüm): tek IP'den sürekli ~100K+ raw isteği ardından CDN
    YUMUŞAK KISMASI devreye girer — hız düşer (221 → 56 repo/sn) VE sahte
    404'ler yağar (bulunan %99 → %55). Kısma dakikalar içinde gevşer
    (kanıt: soğumuş 5K dilim taze sondajda %99). ÇARE: 'bulunamayanlar'
    listesini topla → 30sn soğut → 32 thread'lik İKİNCİ GEÇİŞTE tekrar dene.
    """
    import concurrent.futures as cf
    out = {}
    t0 = time.time()

    def run_pass(items, prober, n_threads):
        def work(repo):
            url, nbytes = _readme_probe(prober, repo, rain_dir)
            out[repo["nameWithOwner"]] = url
            with _readme_stat["lock"]:
                _readme_stat["done"] += 1
                if url:
                    _readme_stat["found"] += 1
                _readme_stat["bytes"] += nbytes
                if _readme_stat["done"] % 2000 == 0:
                    dt = time.time() - t0
                    log("  readme: %d/%d (bulunan %d · %.0f/sn)"
                        % (_readme_stat["done"], len(repos),
                           _readme_stat["found"], _readme_stat["done"] / dt))
        with cf.ThreadPoolExecutor(max_workers=n_threads) as ex:
            list(ex.map(work, items))

    prober = RawProber()
    run_pass(repos, prober, threads)

    # ikinci geçiş: yumuşak kısma sahte-404'lerini soğuma ile toparla
    misses = [r for r in repos if not out.get(r["nameWithOwner"])]
    recovered = 0
    if misses and len(misses) < len(repos):  # tamamen boş evren: 1. geçiş zaten hiç dökmedi
        wait = max(5, min(30, len(misses) // 10))  # uyarlamalı soğuma
        log("  ikinci geçiş: %d bulunamayan → %dsn soğuma + 32 thread yeniden"
            % (len(misses), wait))
        time.sleep(wait)
        run_pass(misses, RawProber(), 32)
        recovered = sum(1 for r in misses if out.get(r["nameWithOwner"]))

    dt = time.time() - t0
    log("  readme v2: %d/%d bulundu%s · %.1f sn = %.0f repo/sn%s%s"
        % (_readme_stat["found"], len(repos),
           (" · %s indirildi" % _fmt_mb(_readme_stat["bytes"])) if rain_dir else "",
           dt, len(repos) / dt if dt else 0,
           " · ikinci geçiş +%d" % recovered if recovered else "",
           " · DİKKAT %d bağlantı hatası" % _readme_stat["err"]
           if _readme_stat["err"] else ""))
    return out


def _fmt_mb(n):
    return "%.1f MB" % (n / 1e6) if n >= 1e6 else "%.0f KB" % (n / 1e3)


# ---------------------------------------------------------------- oyun filtresi
# gh_sniper_filter.py puanlamasının repo-arama uyarlaması (ölçülmüş kurallar):
#   oyun adı/mmorpg/bot/emulator/server = +2/+1 · vpn/rdp/remote = -3
GAME_TOKENS = ("silkroad", "sro", "wow", "world of warcraft", "runescape",
               "rsbot", "tibia", "otclient", "ragnarok", "metin", "mu online",
               "lineage", "l2", "aion", "cabal", "flyff", "conquer",
               "dofus", "habbo", "kal online", "minecraft", "albion",
               "tarkov", "poe", "path of exile", "new world", "joymax",
               "azerothcore", "darkemu", "mmorpg", "mmo", "game", "games",
               "gaming", "bot", "emulator", "emulation", "private server",
               "playerbot", "d2bs", "oasisbot", "xigncode")
NOISE_TOKENS = ("vpn", "rdp", "remote desktop", "gateway", "citrix",
                "browsee", "browserless", "zero trust", "ssl vpn",
                "remote access", "vdi", "terminal", "ssh", "proxy")


def game_score(repo):
    """Oyun-isaret puanı: >0 = oyun ekosistemi, ≤0 = gürültü (VPN/RDP tarafsız 0)."""
    hay = " ".join(filter(None, [
        repo.get("nameWithOwner", ""),
        (repo.get("description") or ""),
        " ".join(t["topic"]["name"] for t in
                 (repo.get("repositoryTopics") or {}).get("nodes", [])
                 if t.get("topic")),
    ])).lower()
    score = sum(2 for t in GAME_TOKENS if t in hay)
    score -= 3 * sum(1 for t in NOISE_TOKENS if t in hay)
    return score


# ---------------------------------------------------------------- preset
PRESETS = {
    # Repo-search bacakları (in:readme = README İÇERİĞİNDE arar; oyun ailesi)
    # DERS (ölçüm): GENİŞ 'clientless in:readme' sorgusu sunucuda ~9sn/sayfa
    # (tam-metin taraması) — bacak bacak değilse ancak paralelleşir; oyun
    # bacakları ucuz (~0,5-2sn). Geniş tarama istenirse --q ile açık verilir.
    "clientless-games": {
        "legs": [
            "clientless in:name,description",
            "clientless bot in:name,description",
            "clientless mmorpg in:readme",
            "clientless game in:readme",
            "clientless silkroad in:readme",
            "clientless sro in:readme",
            "clientless wow in:readme",
            "clientless runescape in:readme",
            "clientless tibia in:readme",
            "clientless ragnarok in:readme",
            "clientless metin in:readme",
            "clientless mu online in:readme",
            "clientless l2 in:readme",
            "clientless aion in:readme",
            "clientless cabal in:readme",
            "clientless flyff in:readme",
            "clientless conquer in:readme",
            "clientless dofus in:readme",
            "clientless habbo in:readme",
            "clientless lineage in:readme",
            "clientless kal online in:readme",
            "clientless minecraft in:readme",
            "clientless albion in:readme",
            "clientless tarkov in:readme",
            "clientless poe in:readme",
            "clientless path of exile in:readme",
            "clientless new world in:readme",
            "clientless joymax in:readme",
            "clientless azerothcore in:readme",
            "clientless rsbot in:readme",
        ],
    },
}


def load_tokens(tokens_file=None):
    """MOD-13 token havuzu: --tokens-file → GH_TOKENS (boşluk/virgül/satır)
    → GITHUB_TOKEN/GH_TOKEN. Aynı token İKİ slot açmaz (kotası aynı!)."""
    toks = []
    if tokens_file:
        with open(tokens_file) as f:
            toks += [l.strip() for l in f
                     if l.strip() and not l.startswith("#")]
    toks += [t for t in _re.split(r"[\s,;]+", os.environ.get("GH_TOKENS") or "") if t]
    if not toks:
        t = os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN") or ""
        if t:
            toks.append(t)
    seen, out = set(), []
    for t in toks:            # dedup — aynı token = aynı havuz, slot açmak anlamsız
        if t not in seen:
            seen.add(t)
            out.append(t)
    return out


def main():
    ap = argparse.ArgumentParser(
        description="GithubEater MOD-13 TURBO-MAX repo çeker")
    ap.add_argument("--q", action="append", default=None,
                    help="sorgu (tekrarlanabilir)")
    ap.add_argument("--preset", default=None, choices=list(PRESETS))
    ap.add_argument("--split", action="store_true",
                    help="(artık varsayılan davranış — tavan görünce hep bölür; geriye uyumluluk için durur)")
    ap.add_argument("--workers", type=int, default=16,
                    help="paralel GraphQL worker (ölçüm: 8 = 142/sn; 16+ = "
                         "gecikme bağını katlar; kota değil İŞÇİ sayısı bağlar)")
    ap.add_argument("--tokens-file", default=None,
                    help="token havuzu dosyası (satır başına 1 token; "
                         "N token = N × 500K repo/sa keşif bütçesi)")
    ap.add_argument("--with-rest", action="store_true",
                    help="REST search kanalını DA paralel aç (30/DK ayrı havuz)")
    ap.add_argument("--game-filter", action="store_true",
                    help="oyun sniper puanlaması: _games.txt çıktısı da üret")
    ap.add_argument("--no-readme", action="store_true")
    ap.add_argument("--readme-threads", type=int, default=128,
                    help="README yağmuru thread sayısı (ölçülen tatlı nokta: "
                         "128 = sürekli GÜVENİLİR 85-97 repo/sn GET · 256 = "
                         "kısa örneklemde 513/sn ama 20K+ sürekli akışta CDN "
                         "reddeder → 78%% düşüş)")
    ap.add_argument("--rain", action="store_true",
                    help="bulunan README'leri kota-dışı GET ile İNDİR "
                         "(<out>_rain/ klasörüne)")
    ap.add_argument("-o", "--out", default="results/turbo",
                    help="çıktı kökü (jsonl + txt)")
    args = ap.parse_args()

    tokens = load_tokens(args.tokens_file)
    queries = list(args.q or [])
    if args.preset:
        queries += PRESETS[args.preset]["legs"]
    if not queries:
        ap.error("--q veya --preset ver")

    rain_dir = args.out + "_rain" if args.rain else None
    if rain_dir:
        os.makedirs(rain_dir, exist_ok=True)

    print("MOD-13 TURBO-MAX: %d sorgu · %d worker · token havuzu %d slot%s%s"
          % (len(queries), args.workers, len(tokens),
             "s" if len(tokens) > 1 else "",
             " · +REST kanalı" if args.with_rest else ""))
    t0 = time.time()

    walker = GqlSearchWalker(tokens, workers=args.workers,
                             log=lambda m: print(m, flush=True))
    for q in queries:
        walker.submit(q)  # tavan görünce _split özyinelemeli böler (--split yoksa bölmez)

    rest_seen_lock = threading.Lock()
    rest_thread = None
    if args.with_rest:
        gh_rest = GH(token=tokens[0] if tokens else None)
        rest_thread = threading.Thread(
            target=rest_search_channel,
            args=(gh_rest, queries, walker.seen, rest_seen_lock,
                  lambda m: print(m, flush=True)), daemon=True)
        rest_thread.start()

    n, stats, dt = walker.run()
    if rest_thread is not None:
        rest_thread.join()
    with walker.lock:
        repos = list(walker.seen.values())
    n = len(repos)

    print("\n=== GraphQL kanalı: %d istek · %d puan · %d bölme · %d hata · %d uyuma · ort %.1fs/max %.1fs istek ==="
          % (stats["requests"], stats["points"], stats["splits"], stats["err"],
             stats["sleeps"],
             (stats["lat_sum"] / stats["requests"]) if stats["requests"] else 0,
             stats["lat_max"]))
    if len(tokens) > 1:
        print("  token başına istek: %s (toplam %d)"
              % (stats["per_token"], stats["requests"]))
    if rest_thread is not None:
        print("search havuzu (REST): %s" % fmt_pool(gh_rest.pool_state("search")))

    # readme yağmuru v2 (kota-dışı, keep-alive, paralel; --rain ile İNDİR)
    readme = {}
    if not args.no_readme and n:
        print("readme yağmuru v2 (raw CDN keep-alive, kota-dışı)%s..."
              % (" + İNDİRME (--rain)" if args.rain else ""))
        readme = readme_pass(repos, threads=args.readme_threads,
                             rain_dir=rain_dir, log=lambda m: print(m, flush=True))
        if args.rain:
            print("  yağmur klasörü: %s (%d dosya · %s)"
                  % (rain_dir, _readme_stat["found"],
                     _fmt_mb(_readme_stat["bytes"])))

    total_t = time.time() - t0
    os.makedirs(os.path.dirname(args.out) or ".", exist_ok=True)
    with open(args.out + ".jsonl", "w", encoding="utf-8") as f:
        for r in sorted(repos, key=lambda x: -(x.get("stargazerCount") or 0)):
            f.write(json.dumps(r, ensure_ascii=False) + "\n")
    lines = []
    games = []
    for r in sorted(repos, key=lambda x: -(x.get("stargazerCount") or 0)):
        full = r["nameWithOwner"]
        stars = r.get("stargazerCount") or 0
        desc = (r.get("description") or "").replace("\n", " ").replace("|", "/")
        rm = readme.get(full) or ("https://github.com/%s" % full)
        line = "https://github.com/%s | %s | [★%d] %s" % (full, rm, stars, desc)
        lines.append(line)
        if game_score(r) > 0:
            games.append(line)
    with open(args.out + ".txt", "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    if args.game_filter:
        with open(args.out + "_games.txt", "w", encoding="utf-8") as f:
            f.write("\n".join(games) + "\n")
        print("oyun filtresi: %d/%d repo oyun işaretli → %s_games.txt"
              % (len(games), n, args.out))

    print("\n=== TURBO-MAX: %d TEKİL repo / %d sorgu / %.0f sn = %.1f repo/sn ==="
          % (n, len(queries), total_t, n / total_t if total_t else 0))
    print("(mod_12: 141,8 repo/sn · eski preset: 2,5 repo/sn ≈ 26 dk)")
    print("yazıldı: %s.jsonl + %s.txt%s"
          % (args.out, args.out,
             " + %s/ (%d README)" % (rain_dir, _readme_stat["found"])
             if rain_dir else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
