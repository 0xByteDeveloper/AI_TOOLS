#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_comments_fast.py — GitHub'da DEVASA issue/PR yorum çekimi (YouTube 100K-300K yorum muadili).

İKİ KANAL (ölçümle ayrılmış işler — GITHUB_LIMITS.md):
  --mode rest    REST /issues/comments global akış yürüyüşü: 100 yorum/istek, ~97/sn,
                 ama LİSTE TAVANI 30.000 (301. istek → 422) — mod_1 kanıtı.
  --mode graphql GraphQL iç içe sorgu: cursor yürüyüşü SINIRSIZ (ayrı havuz),
                 dev iç içe sorgu ~1 puan. TRICKLE-HANG'e karşı: istek başına
                 HARD-DEADLINE (thread+join, soket kapatma) + OTOMATİK SAYFA KÜÇÜLTME
                 (25 issue → asla dönmeyen 50 issue sayfası küçülür, kanıtlanmış reçete).

Ölçülmüş dersler (araçta uygulanmış):
  - 4-5 paralel GraphQL kanal 403 ikincil limit tetikler → varsayılan 2 yürüyücü (issues + pulls)
  - GraphQL cezası YAPIŞKAN → gh_lib uyu+devam yapar (min 60s)
  - REST 30K tavanı aşamaz → tavan görünce kanal kapanır, öneri GraphQL'e geç

Kullanım:
  python3 gh_comments_fast.py kubernetes/kubernetes --mode rest --limit 5000 --out y.jsonl
  python3 gh_comments_fast.py kubernetes/kubernetes --mode graphql --limit 60000 --out y.jsonl
  python3 gh_comments_fast.py --expand-org kubernetes --mode graphql --limit 100000   # org'ın TÜM repoları
"""
import argparse
import json
import sys
import threading
import time

sys.path.insert(0, __file__.rsplit("/", 1)[0])
from gh_lib import GH, DeadlineExceeded, fmt_pool  # noqa: E402

GQL_PAGE = """
query($o:String!,$r:String!,$iss:Int!,$prs:Int!,$ic:String,$pc:String) {
  repository(owner:$o, name:$r) {
    i: issues(first:$iss, after:$ic, orderBy:{field:CREATED_AT, direction:ASC}, states:[OPEN,CLOSED]) {
      pageInfo { hasNextPage endCursor }
      nodes { number comments(first:100) {
        totalCount pageInfo { hasNextPage endCursor }
        nodes { databaseId author{login} createdAt bodyText reactions{totalCount} } } }
    }
    p: pullRequests(first:$prs, after:$pc, orderBy:{field:CREATED_AT, direction:ASC}, states:[OPEN,CLOSED,MERGED]) {
      pageInfo { hasNextPage endCursor }
      nodes { number comments(first:100) {
        totalCount pageInfo { hasNextPage endCursor }
        nodes { databaseId author{login} createdAt bodyText reactions{totalCount} } } }
    }
  }
}"""


class Sink:
    def __init__(self, out_path):
        self.lock = threading.Lock()
        self.f = open(out_path, "a", encoding="utf-8") if out_path else None
        self.seen = set()
        self.rows = 0

    def add(self, kind, number, node):
        cid = node.get("databaseId")
        if cid is not None:
            if cid in self.seen:
                return False
            self.seen.add(cid)
        row = {"kind": kind, "number": number, "id": cid,
               "author": (node.get("author") or {}).get("login"),
               "created_at": node.get("createdAt"),
               "reactions": (node.get("reactions") or {}).get("totalCount", 0),
               "body": node.get("bodyText", "")}
        with self.lock:
            self.rows += 1
            if self.f:
                self.f.write(json.dumps(row, ensure_ascii=False) + "\n")
                if self.rows % 500 == 0:
                    self.f.flush()
        return True

    def close(self):
        if self.f:
            self.f.close()


# ---------------------------------------------------------------- REST kanalı

def walk_rest(gh, owner, repo, sink, limit, log, stop):
    """Global yorum akışı: 100/istek — 30.000 liste tavanında 422 (mod_1 kanıtı)."""
    t0 = time.time()
    page = 1
    ceiling = False
    while not stop.is_set() and (limit is None or sink.rows < limit):
        st, d, _ = gh.get(f"/repos/{owner}/{repo}/issues/comments?per_page=100&sort=created&direction=asc&page={page}",
                          pool="core")
        if st == 422:
            ceiling = True
            log(f"  [REST {owner}/{repo}] 422 @ sayfa {page} → 100×{page - 1} = {100 * (page - 1)} ÖĞE LİSTE TAVANI")
            break
        if st != 200:
            log(f"  [REST] HTTP {st}")
            break
        if not d:
            break
        for c in d:
            num = int(c.get("issue_url", "/issues/0").rsplit("/", 1)[-1])
            node = {"databaseId": c["id"], "author": {"login": (c.get("user") or {}).get("login")},
                    "createdAt": c["created_at"], "bodyText": c.get("body", ""),
                    "reactions": {"totalCount": c.get("reactions", {}).get("total_count", 0)}}
            sink.add("issue_rest", num, node)
            if limit is not None and sink.rows >= limit:
                break
        if page % 25 == 0:
            rate = sink.rows / max(0.001, time.time() - t0)
            log(f"  [REST {owner}/{repo}] sayfa {page}: {sink.rows} yorum ({rate:.1f}/sn)")
        if len(d) < 100:
            break
        page += 1
    rate = sink.rows / max(0.001, time.time() - t0)
    log(f"  [REST {owner}/{repo} bitti] {sink.rows} yorum, {rate:.1f}/sn"
        + (" — TAVAN ÇARPTI (GraphQL moduna geç)" if ceiling else ""))
    return ceiling


# ---------------------------------------------------------------- GraphQL kanalı

class GqlWalker(threading.Thread):
    """issues ya da pullRequests connection'ını yürüyen imleç yürüyüçüsü.

    Sayfa boyutu OTOMATİK UYARLAMALI: deadline aşılırsa (trickle-hang) sayfa yarıya iner,
    sayfa hızlı dönerse büyür (min 5, maks 50). Hard-deadline gh_lib'de thread+join ile.
    """

    def __init__(self, gh, owner, repo, kind, sink, limit, log, stop, start_page=25):
        super().__init__(daemon=True)
        self.gh, self.owner, self.repo, self.kind = gh, owner, repo, kind
        self.sink, self.limit, self.log, self.stop = sink, limit, log, stop
        self.page = start_page
        self.cursor = None
        self.pages = 0
        self.shrinks = 0
        self.deadline_hits = 0

    def _emit(self, kind, nodes):
        for n in nodes:
            for c in n["comments"]["nodes"]:
                self.sink.add(kind, n["number"], c)

    def _overflow_walk(self, kind, node):
        """Bir issue'da 100'den çok yorum varsa kalanını ayrı yürü."""
        cur = node["comments"]["pageInfo"]
        guard = 0
        while cur.get("hasNextPage") and not self.stop.is_set() and guard < 200:
            guard += 1
            q = """
            query($o:String!,$r:String!,$n:Int!,$c:String!,$kind:Boolean!) {
              repository(owner:$o, name:$r) {
                ... on Repository @include(if:$kind) {
                  issueOrPr1: issue(number:$n) { number comments(first:100, after:$c) {
                    pageInfo { hasNextPage endCursor }
                    nodes { databaseId author{login} createdAt bodyText reactions{totalCount} } } }
                }
                ... on Repository @skip(if:$kind) {
                  issueOrPr2: pullRequest(number:$n) { number comments(first:100, after:$c) {
                    pageInfo { hasNextPage endCursor }
                    nodes { databaseId author{login} createdAt bodyText reactions{totalCount} } } }
                }
              }
            }"""
            r = self.gh.graphql(q, {"o": self.owner, "r": self.repo, "n": node["number"],
                                    "c": cur["endCursor"], "kind": kind == "issue"},
                                deadline=40.0)
            conn = ((r.get("data") or {}).get("repository") or {}).get("issueOrPr1") \
                   or ((r.get("data") or {}).get("repository") or {}).get("issueOrPr2")
            if not conn:
                break
            self._emit(kind, [conn])
            cur = conn["comments"]["pageInfo"]

    def run(self):
        t0 = time.time()
        self._last_shrink_page = 0

        def shrink():
            new = max(5, self.page // 2)
            self.log(f"  [GQL {self.kind}] 502 kapı → sayfa {self.page}→{new} (küçük sayfa = uykusuz geçiş)")
            self.page = new
            self.shrinks += 1
            self._last_shrink_page = self.pages

        while not self.stop.is_set():
            if self.limit is not None and self.sink.rows >= self.limit:
                break
            iss = self.page if self.kind == "issue" else 1
            prs = self.page if self.kind == "pull" else 1
            try:
                r = self.gh.graphql(GQL_PAGE, {"o": self.owner, "r": self.repo,
                                               "iss": iss, "prs": prs,
                                               "ic": self.cursor if self.kind == "issue" else None,
                                               "pc": self.cursor if self.kind == "pull" else None},
                                    deadline=35.0, shrink_cb=shrink)
            except DeadlineExceeded:
                self.deadline_hits += 1
                self.shrinks += 1
                new = max(5, self.page // 2)
                self.log(f"  [GQL {self.kind}] TRICKLE-HANG deadline → sayfa {self.page}→{new}")
                self.page = new
                self._last_shrink_page = self.pages
                continue
            if r.get("errors") or not r.get("data"):
                self.log(f"  [GQL {self.kind}] hata: {str(r.get('errors'))[:120]}")
                if any("403" in str(e) for e in r.get("errors", [])):
                    break
                # 5xx ailesi: küçült + devam (kapı ağır sayfayı sevmiyor)
                if any("50" in str(e.get("status", "")) for e in r.get("errors", [])):
                    shrink()
                time.sleep(5)
                continue
            repo = r["data"]["repository"]
            conn = repo["i"] if self.kind == "issue" else repo["p"]
            nodes = conn["nodes"] or []
            self._emit(self.kind, nodes)
            for n in nodes:
                if n["comments"]["pageInfo"].get("hasNextPage"):
                    self._overflow_walk(self.kind, n)
            self.pages += 1
            if not conn["pageInfo"]["hasNextPage"]:
                break
            self.cursor = conn["pageInfo"]["endCursor"]
            # sayfa boyutu uyarlaması: hızlıysa büyü (kademeli), yavaşsa küçült
            # (GraphQL ölçümü: k8s'te iç içe ~0,36 sn/issue — sayfa kritik)
            if self.pages % 4 == 0:
                rate = self.sink.rows / max(0.001, time.time() - t0)
                self.log(f"  [GQL {self.kind}] sayfa {self.pages} "
                         f"(boyut {self.page}): {self.sink.rows} yorum ({rate:.1f}/sn)")
                # büyüme yalnız son 8 sayfadır küçültme olmadıysa
                if self.page < 50 and self.pages - self._last_shrink_page >= 8:
                    self.page = min(50, int(self.page * 1.5))
        rate = self.sink.rows / max(0.001, time.time() - t0)
        self.log(f"  [GQL {self.kind} bitti] sayfa={self.pages} küçültme={self.shrinks} "
                 f"deadline_kill={self.deadline_hits} → {self.sink.rows} toplam ({rate:.1f}/sn)")


def walk_graphql(gh, owner, repo, sink, limit, log, walkers=("issue", "pull")):
    stop = threading.Event()
    ths = []
    for k in walkers:
        t = GqlWalker(gh, owner, repo, k, sink, limit, log, stop)
        t.start()
        ths.append(t)
        time.sleep(1.0)  # ikincil limit: patlama başlangıcı yok
    try:
        while any(t.is_alive() for t in ths):
            if limit is not None and sink.rows >= limit:
                stop.set()
            time.sleep(1.0)
    except KeyboardInterrupt:
        stop.set()
    for t in ths:
        t.join(timeout=10)
    return sink.rows


# ---------------------------------------------------------------- main

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("repo", nargs="?", default=None, help="owner/repo (ya da --expand-org)")
    ap.add_argument("--expand-org", default=None, help="org'ın TÜM repolarında gez (çok-video muadili)")
    ap.add_argument("--mode", choices=["rest", "graphql"], default="rest")
    ap.add_argument("--limit", type=int, default=None, help="toplam yorum tavanı")
    ap.add_argument("--walkers", choices=["2", "1"], default="2", help="GraphQL yürüyücü sayısı (2=güvenli)")
    ap.add_argument("--token", default=None)
    ap.add_argument("--out", default=None)
    args = ap.parse_args()

    if not args.repo and not args.expand_org:
        ap.error("owner/repo ya da --expand-org ver")

    log = lambda m: print(m, flush=True)
    gh = GH(token=args.token, log=log)
    sink = Sink(args.out)
    repos = []

    if args.expand_org:
        page = 1
        while True:
            st, d, _ = gh.get(f"/orgs/{args.expand_org}/repos?per_page=100&sort=pushed&page={page}", pool="core")
            if st != 200 or not d:
                break
            repos.extend(x["full_name"] for x in d)
            if len(d) < 100:
                break
            page += 1
        log(f"[--expand-org {args.expand_org}] {len(repos)} repo bulundu")
    else:
        repos.append(args.repo)

    t0 = time.time()
    log(f"MOD: {args.mode.upper()} · {len(repos)} repo · limit={args.limit or '∞'} · kanal: "
        + ("REST 100/istek (30K tavan kanıtı)" if args.mode == "rest"
           else "GraphQL imleç (SINIRSIZ + trickle-hang deadline)"))
    for full in repos:
        owner, repo = full.split("/", 1)
        if args.mode == "rest":
            walk_rest(gh, owner, repo, sink, args.limit, log, threading.Event())
        else:
            wl = ("issue",) if args.walkers == "1" else ("issue", "pull")
            walk_graphql(gh, owner, repo, sink, args.limit, log, walkers=wl)
        if args.limit is not None and sink.rows >= args.limit:
            break
    dt = time.time() - t0
    sink.close()
    print(f"\n=== ÖZET === {sink.rows} yorum / {dt:.0f} sn = {sink.rows / max(0.001, dt):.1f} yorum/sn ===")
    print(f"core havuzu: {fmt_pool(gh.pool_state('core'))} · graphql: {fmt_pool(gh.pool_state('graphql'))}")
    print(f"istek: {gh.stats['requests']} · 403-uyku: {gh.stats['rest_403_wait'] + gh.stats['gql_403_wait']} "
          f"· deadline_kill: {gh.stats['deadline_kill']} · 502-geriçekilme: {gh.stats['backoff_502']}")
    if args.out:
        print(f"çıktı: {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
