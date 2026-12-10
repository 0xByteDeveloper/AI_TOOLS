#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_turbo.py — GithubEater :: MOD-12 TURBO repo çeker (MVP)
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

KULLANIM:
  python3 gh_turbo.py --q "clientless in:readme"              # tek sorgu
  python3 gh_turbo.py --preset clientless-games                # oyun ailesi
  python3 gh_turbo.py --q "language:Python stars:>500" --split # dev evren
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
UA = "GithubEater/1.4-turbo"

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

    def __init__(self, token, workers=8, log=lambda m: None):
        self.token = token
        self.n = workers
        self.log = log
        self.q = qmod.Queue()
        self.seen = {}          # nameWithOwner -> repo dict (birleşim/dedup)
        self._retries = {}      # sorgu başına kenar-hata sayacı
        self.inflight = 0       # işlenen bacak sayısı (AÇLIK YARIŞI düzeltmesi)
        self.lock = threading.Lock()
        self.stats = {"requests": 0, "points": 0, "splits": 0, "err": 0,
                      "lat_sum": 0.0, "lat_max": 0.0}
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

    def _worker(self, wid):
        conn = None
        hdr = {"Authorization": "Bearer " + (self.token or ""),
               "Content-Type": "application/json", "User-Agent": UA,
               "Accept": "application/vnd.github+json"}
        while not self.stop.is_set():
            # AÇLIK YARIŞI DERSİ (ölçüm: 81sn/istek!): bölme yapacak worker'lar
            # çalışırken kuyruk boş görünebilir — erken çıkan worker'lar işlemciyi
            # tek-iki workera düşürür. ÇARE: kuyruk boşsa ve UÇAN bacak varsa
            # (bölme getirebilir) BEKLE; gerçekten her şey bittiyse çık.
            try:
                item = self.q.get(timeout=15)
            except qmod.Empty:
                with self.lock:
                    if self.inflight > 0:
                        continue
                return
            with self.lock:
                self.inflight += 1
            try:
                self._process_item(item, wid)
            finally:
                with self.lock:
                    self.inflight -= 1

    def _process_item(self, item, wid):
        conn = None
        conn_used = 0.0
        hdr = {"Authorization": "Bearer " + (self.token or ""),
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
                        raise RuntimeError("HTTP %d: %s" % (r.status, body[:80]))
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
            ts = [threading.Thread(target=self._worker, args=(i,), daemon=True)
                  for i in range(self.n)]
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


# ---------------------------------------------------------------- readme
README_NAMES = ["README.md", "readme.md", "README.MD", "Readme.md",
                "README.rst", "README.txt", "readme.rst", "README"]
_raw_sem = threading.Semaphore(64)  # ölçüm: 32 → 64 çakışıklık readme turunu ~2× hızlendirir
_readme_stat = {"done": 0, "found": 0, "lock": threading.Lock()}


def _readme_url(full, branch):
    """raw CDN HEAD sondası (kota-dışı) — dalı biliyorsak tek atış."""
    import urllib.request
    branches = [branch] if branch else ["main", "master", "HEAD"]
    with _raw_sem:
        for br in branches:
            for nm in README_NAMES:
                url = "https://raw.githubusercontent.com/%s/%s/%s" % (full, br, nm)
                try:
                    req = urllib.request.Request(url, method="HEAD",
                                                 headers={"user-agent": UA})
                    with urllib.request.urlopen(req, timeout=6) as r:
                        if r.status == 200:
                            return "https://github.com/%s/blob/%s/%s" % (full, br, nm)
                except Exception:
                    continue
    return None


def readme_pass(repos, threads=64):
    import concurrent.futures as cf
    out = {}
    with cf.ThreadPoolExecutor(max_workers=threads) as ex:
        futs = {ex.submit(_readme_url, r["nameWithOwner"],
                          (r.get("defaultBranchRef") or {}).get("name")): r
                for r in repos}
        for f in cf.as_completed(futs):
            r = futs[f]
            url = f.result()
            out[r["nameWithOwner"]] = url
            with _readme_stat["lock"]:
                _readme_stat["done"] += 1
                if url:
                    _readme_stat["found"] += 1
                if _readme_stat["done"] % 300 == 0:
                    print("  readme: %d/%d (bulunan %d)"
                          % (_readme_stat["done"], len(repos), _readme_stat["found"]))
    return out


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


def main():
    ap = argparse.ArgumentParser(description="GithubEater MOD-12 TURBO repo çeker")
    ap.add_argument("--q", action="append", default=None,
                    help="sorgu (tekrarlanabilir)")
    ap.add_argument("--preset", default=None, choices=list(PRESETS))
    ap.add_argument("--split", action="store_true",
                    help="(artık varsayılan davranış — tavan görünce hep bölür; geriye uyumluluk için durur)")
    ap.add_argument("--workers", type=int, default=8,
                    help="paralel GraphQL worker (ölçüm: 8 = 124 repo/sn, 0 hata)")
    ap.add_argument("--with-rest", action="store_true",
                    help="REST search kanalını DA paralel aç (30/DK ayrı havuz)")
    ap.add_argument("--game-filter", action="store_true",
                    help="oyun sniper puanlaması: _games.txt çıktısı da üret")
    ap.add_argument("--no-readme", action="store_true")
    ap.add_argument("-o", "--out", default="results/turbo",
                    help="çıktı kökü (jsonl + txt)")
    args = ap.parse_args()

    token = (os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN") or "")
    queries = list(args.q or [])
    if args.preset:
        queries += PRESETS[args.preset]["legs"]
    if not queries:
        ap.error("--q veya --preset ver")

    print("MOD-12 TURBO: %d sorgu · %d worker%s"
          % (len(queries), args.workers,
             " · +REST kanalı" if args.with_rest else ""))
    t0 = time.time()

    walker = GqlSearchWalker(token or None, workers=args.workers,
                             log=lambda m: print(m, flush=True))
    for q in queries:
        walker.submit(q)  # tavan görünce _split özyinelemeli böler (--split yoksa bölmez)

    rest_seen_lock = threading.Lock()
    rest_thread = None
    if args.with_rest:
        gh_rest = GH(token=token or None)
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

    print("\n=== GraphQL kanalı: %d istek · %d puan · %d bölme · %d hata · ort %.1fs/max %.1fs istek ==="
          % (stats["requests"], stats["points"], stats["splits"], stats["err"],
             (stats["lat_sum"] / stats["requests"]) if stats["requests"] else 0,
             stats["lat_max"]))
    if rest_thread is not None:
        print("search havuzu (REST): %s" % fmt_pool(gh_rest.pool_state("search")))

    # readme sondası (kota-dışı, paralel)
    readme = {}
    if not args.no_readme and n:
        print("readme sondası (raw CDN, kota-dışı)...")
        readme = readme_pass(repos)
        print("  readme: %d/%d bulundu" % (_readme_stat["found"], n))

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

    print("\n=== TURBO: %d TEKİL repo / %d sorgu / %.0f sn = %.1f repo/sn ==="
          % (n, len(queries), total_t, n / total_t if total_t else 0))
    print("(eski preset koşusu: 3.899 repo / ~26 dk ≈ 2,5 repo/sn)")
    print("yazıldı: %s.jsonl + %s.txt" % (args.out, args.out))
    return 0


if __name__ == "__main__":
    sys.exit(main())
