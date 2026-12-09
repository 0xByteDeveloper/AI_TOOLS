#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_repo_search.py — GitHub repo arama + 1000 SONUÇ TAVANINI KIRAN zaman-pencere motoru.

YouTube'daki 'arama pencere genişletme' (mod_8) tekniğinin GitHub uyarlaması:
GitHub araması sorgu başına yalnız ilk 1000 sonucu verir (sayfa 11 → 422, kanıtlı).
ÇARE: sorguyu ZAMAN PENCERELERİNE BÖL — her pencere kendi 1000 tavanına sahiptir.
Pencere dahi 1000'e çarparsa (ölçülen: tek günlük dilim 17.959 sonuç!) pencereyi
(i) yarı zaman aralığına böl, (ii) yıldız bandına böl — özyinelemeli, tavana kadar.

MODLAR:
  --mode classic  klasik sayfalama (10 sayfa = 1000 sonuç — hepsi burada TIKANIR)
  --mode window   zaman-pencere motoru (TAVAN KIRICI — kanıt: 2.566+ tekil sonuç)

Kullanım:
  python3 gh_repo_search.py "language:Python stars:>100" --mode window --token ghp_...
  python3 gh_repo_search.py "language:Rust topic:cli" --mode window --start 2015-01-01 --end 2026-01-01
  python3 gh_repo_search.py "tensorflow" --mode classic --max-pages 10
"""
import argparse
import json
import sys
import time
from datetime import date, timedelta

sys.path.insert(0, __file__.rsplit("/", 1)[0])
from gh_lib import GH, fmt_pool  # noqa: E402

STAR_BANDS = [(">50000",), (">=10000", "<=50000"), (">=3000", "<10000"), (">=1000", "<3000"),
              (">=400", "<1000"), (">=150", "<400"), (">=50", "<150"), (">=15", "<50"), (">=5", "<15"),
              (">=1", "<5"), ("<1",)]


def build_q(base, extra=None):
    parts = [p for p in base.split() if p]
    if extra:
        parts.extend(extra)
    return " ".join(parts)


def month_windows(start, end):
    """Başlangıç→bitiş aralığını aylık pencerelere böl (pencere başına 1000 tavanı)."""
    out = []
    cur = start
    while cur < end:
        nxt = (cur.replace(day=1) + timedelta(days=32)).replace(day=1)
        nxt = min(nxt, end)
        out.append((cur, min(nxt, end)))
        cur = nxt
    return out


class RepoSearch:
    def __init__(self, gh, log=lambda m: None):
        self.gh = gh
        self.log = log
        self.req_count = 0
        self.seen = {}

    def _search_page(self, q, page):
        from urllib.parse import quote
        path = f"/search/repositories?q={quote(q)}&per_page=100&sort=stars&order=desc&page={page}"
        st, d, _ = self.gh.get(path, pool="search")
        self.req_count += 1
        return st, d

    def search_all(self, q, max_pages=10):
        """Klasik arama: sayfa sayfa — 1000 tavanında 422 ile durur (kanıt modu)."""
        items = []
        for page in range(1, max_pages + 1):
            st, d = self._search_page(q, page)
            if st == 422:
                self.log(f"  [1000 TAVANI: sayfa {page} → 422]")
                break
            if st != 200:
                self.log(f"  [HTTP {st} sayfa {page}]")
                break
            got = d.get("items", [])
            items.extend(got)
            self.log(f"  sayfa {page}: +{len(got)} (total={d.get('total_count')})")
            if not got:
                break
        return items

    def search_window(self, base_q, start, end, depth=0, budget=None):
        """PENCERE MODU: bu pencerenin sonucu >=1000 ise pencereyi böl (özyinelemeli)."""
        results = []
        stack = [(start, end, depth, None)]
        while stack:
            s, e, dep, star = stack.pop(0)
            if budget is not None and self.req_count >= budget:
                break
            q = build_q(base_q, [f"created:{s.isoformat()}..{e.isoformat()}"] +
                        ([f"stars:{star[0]}"] if star else []))
            st, d = self._search_page(q, 1)
            if st != 200 or not isinstance(d, dict):
                self.log(f"  [{s}..{e}] HTTP {st} — atla")
                continue
            total = d.get("total_count", 0)
            got = d.get("items", [])
            new = 0
            for it in got:
                if it["id"] not in self.seen:
                    self.seen[it["id"]] = it
                    results.append(it)
                    new += 1
            tag = f"created:{s}..{e}" + (f" stars:{star[0]}" if star else "")
            self.log(f"  [{tag}] total={total} +{new} tekil (toplam tekil={len(self.seen)})")

            if total < 1000:
                continue  # pencere güvenli — tavan yok
            if total >= 1000 and len(got) < 1000:
                # sorgu tavana çarptı ama pencere küçük görünmüyor → BÖL
                pass
            if dep >= 8:
                self.log("    [derinlik tavanı — pencere atlandı]")
                continue
            # BÖLME STRATEJİSİ: önce zamanı yarıya, sonra yıldız bandına
            days = (e - s).days
            if days >= 2 and not star:
                mid = s + timedelta(days=days // 2)
                stack.append((s, mid, dep + 1, None))
                stack.append((mid, e, dep + 1, None))
                self.log(f"    → zaman bölme: {s}..{mid} / {mid}..{e}")
            elif days >= 2 and star is None:
                stack.append((s, s + timedelta(days=days // 2), dep + 1, star))
                stack.append((s + timedelta(days=days // 2), e, dep + 1, star))
            else:
                # zaman bitti ama hâlâ 1000+ → YILDIZ BANTLARI (ölçülen: tek gün 17.959 sonuç!)
                for band in STAR_BANDS:
                    if star is None or star[0] != band[0]:
                        stack.append((s, e, dep + 1, band))
                self.log(f"    → yıldız bandı bölme: {len(STAR_BANDS)} bant")
        return results


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("query", help="temel sorgu (ör. 'language:Python topic:cli')")
    ap.add_argument("--mode", choices=["classic", "window"], default="classic")
    ap.add_argument("--token", default=None)
    ap.add_argument("--start", default="2015-01-01")
    ap.add_argument("--end", default=None, help="varsayılan: bugün")
    ap.add_argument("--month-step", type=int, default=3, help="pencere modu başlangıç adımı (ay)")
    ap.add_argument("--budget", type=int, default=None, help="istek bütçesi tavanı")
    ap.add_argument("--out", default=None, help="çıktı JSONL")
    ap.add_argument("--quiet", action="store_true")
    args = ap.parse_args()

    log = (lambda m: None) if args.quiet else (lambda m: print(m, flush=True))
    gh = GH(token=args.token, log=log)
    rs = RepoSearch(gh, log)

    t0 = time.time()
    if args.mode == "classic":
        log(f"KLASİK MOD: '{args.query}' (1000 tavanında duracak — kanıt)")
        items = rs.search_all(args.query)
        log(f"\n→ {len(items)} sonuç / {rs.req_count} istek / {time.time() - t0:.0f}sn")
    else:
        end = date.fromisoformat(args.end) if args.end else date.today()
        start = date.fromisoformat(args.start)
        # başlangıç pencere adımı: month-step aylık
        wins = []
        cur = start
        step = timedelta(days=30 * args.month_step)
        while cur < end:
            nxt = min(cur + step, end)
            wins.append((cur, nxt))
            cur = nxt
        log(f"PENCERE MODU: '{args.query}' — {len(wins)} pencere "
            f"({start}..{end}, {args.month_step} aylık) [TAVAN KIRICI]")
        for s, e in wins:
            if args.budget and rs.req_count >= args.budget:
                break
            rs.search_window(args.query, s, e, budget=args.budget)
        items = list(rs.seen.values())
        log(f"\n→ {len(items)} TEKİL sonuç / {rs.req_count} istek / {time.time() - t0:.0f}sn "
            f"(klasik istemci 1000'de dururdu)")

    if items and args.out:
        with open(args.out, "w", encoding="utf-8") as f:
            for it in items:
                f.write(json.dumps({k: it.get(k) for k in
                                    ("id", "full_name", "html_url", "stargazers_count",
                                     "language", "created_at", "pushed_at", "description")},
                                   ensure_ascii=False) + "\n")
        log(f"→ {args.out} yazıldı")
    print(f"search havuzu: {fmt_pool(gh.pool_state('search'))}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
