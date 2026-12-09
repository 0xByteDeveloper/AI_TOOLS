#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_code_search.py — GitHub CODE arama: AND + istemci-tarafı OR + dosya arama.

ÖNEMLİ ARAŞTIRMA SONUCU (GITHUB_LIMITS.md §GraphQL):
  GitHub API'de kod araması YALNIZ REST /search/code'da var; GraphQL'de CODE tipi YOK.
  OR / regex yalnız web Blackbird'de (oturum ister) → API tarafında OR = İSTEMCİ-TARAFI BİRLEŞİM:
  her OR terimi ayrı sorgu, sonuçlar client'ta union + dedupe (ölçüm: çalışır).

code_search havuzu 10/DK — pacing şart (araç otomatik duvar-farkında bekler).

Kullanım:
  python3 gh_code_search.py "def main" --filename main.py --language python --token ghp_...
  python3 gh_code_search.py --and "SELECT" "FROM" --filename "*.sql"      # AND
  python3 gh_code_search.py --or "BEGIN RSA" "BEGIN OPENSSH" --filename authorized_keys  # OR (birleşim)
  python3 gh_code_search.py "TODO FIXME" --repo owner/repo                # tek repo içinde
"""
import argparse
import json
import sys
import time
from urllib.parse import quote

sys.path.insert(0, __file__.rsplit("/", 1)[0])
from gh_lib import GH, fmt_pool  # noqa: E402

CODE_POOL = "code_search"


def run_search(gh, q, log):
    """Tek kod sorgusu: sayfa yürüyüşü (1000 tavanına kadar; kod araması 100/istek * 10 sayfa)."""
    items = []
    page = 1
    while page <= 10:
        st, d, _ = gh.get(f"/search/code?q={quote(q)}&per_page=100&page={page}", pool=CODE_POOL)
        if st == 422:
            log(f"    [1000 tavanı: sayfa {page} → 422]")
            break
        if st != 200:
            log(f"    [HTTP {st}: {str(d)[:120]}]")
            break
        got = d.get("items", [])
        items.extend(got)
        log(f"    sayfa {page}: +{len(got)} (total={d.get('total_count')})")
        if not got:
            break
        page += 1
    return items


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("query", nargs="?", default=None, help="tek sorgu (terimler AND'lenir)")
    ap.add_argument("--and", dest="and_terms", nargs="+", help="AND'lenecek terimler")
    ap.add_argument("--or", dest="or_terms", nargs="+", help="OR'lanacak terimler (istemci-tarafı birleşim)")
    ap.add_argument("--filename", default=None, help="dosya adı filtresi (ör. main.py, *.sql)")
    ap.add_argument("--path", default=None, help="yol filtresi (ör. src/lib/)")
    ap.add_argument("--language", default=None, help="dil (python, go, rust...)")
    ap.add_argument("--extension", default=None, help="uzantı (py, go, rs...)")
    ap.add_argument("--size", default=None, help="boyut (ör. <10000)")
    ap.add_argument("--repo", default=None, help="tek repo (owner/repo)")
    ap.add_argument("--user", default=None, help="kullanıcı kapsamı")
    ap.add_argument("--org", default=None, help="org kapsamı")
    ap.add_argument("--token", default=None)
    ap.add_argument("--out", default=None)
    ap.add_argument("--quiet", action="store_true")
    args = ap.parse_args()

    log = (lambda m: None) if args.quiet else (lambda m: print(m, flush=True))
    gh = GH(token=args.token, log=log)

    # sorgu kur
    base = []
    if args.query:
        base.append(args.query)
    if args.and_terms:
        base.extend(args.and_terms)
    quals = []
    if args.filename:
        quals.append(f"filename:{args.filename}")
    if args.path:
        quals.append(f"path:{args.path}")
    if args.language:
        quals.append(f"language:{args.language}")
    if args.extension:
        quals.append(f"extension:{args.extension}")
    if args.size:
        quals.append(f"size:{args.size}")
    if args.repo:
        quals.append(f"repo:{args.repo}")
    if args.user:
        quals.append(f"user:{args.user}")
    if args.org:
        quals.append(f"org:{args.org}")

    # OR modu: her terim ayrı sorgu, istemcide birleşim
    if args.or_terms:
        terms = args.or_terms
        log(f"OR MODU: {len(terms)} terim → istemci-tarafı birleşim (API'de OR yok — kanıt GITHUB_LIMITS §GraphQL)")
        seen = {}
        for i, t in enumerate(terms):
            q = " ".join([t] + base + quals)
            log(f"  [{i + 1}/{len(terms)}] sorgu: {q}")
            for it in run_search(gh, q, log):
                key = (it["repository"]["full_name"], it["path"])
                if key not in seen:
                    seen[key] = it
        items = list(seen.values())
        log(f"\n→ OR birleşimi: {len(items)} TEKİL dosya")
    else:
        if not base and not quals:
            ap.error("en az bir sorgu/terim/filtre ver")
        q = " ".join(base + quals)
        log(f"AND MODU: {q}")
        items = run_search(gh, q, log)
        log(f"\n→ {len(items)} dosya")

    if items and args.out:
        with open(args.out, "w", encoding="utf-8") as f:
            for it in items:
                f.write(json.dumps({
                    "repo": it["repository"]["full_name"],
                    "path": it["path"],
                    "url": it["html_url"],
                    "sha": it.get("sha"),
                }, ensure_ascii=False) + "\n")
        log(f"→ {args.out} yazıldı")
    print(f"code_search havuzu: {fmt_pool(gh.pool_state(CODE_POOL))} (10/DK — pacing otomatik)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
