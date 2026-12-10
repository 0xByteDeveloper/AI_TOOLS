#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_frag_probe.py — GithubEater :: TEXT-MATCH FRAGMAN SONDASI (v2 kesinlik)
=========================================================================
Kombinasyon kesinlik sondajının 2. aşaması. `clientless ragnarok` gibi
bir sorgunun vuruşlarında repo ADI/ açıklaması oyun belirtmeyebilir
(ROClientless, zulrah-rl, Single-RSC...) — kanıt DOSYA İÇERİĞİNDEDİR.
Bu sondaj `Accept: application/vnd.github.text-match+json` ile vuruşun
ETRAFINDAKİ metni (fragman) da getirir: her satır
  repo | açıklama | fragman
olarak basılır — insan denetimi (audit) için. Kesinlik = denetlenen
örneklemde oyun projesi çıkan repo oranı.
"""

import argparse
import json
import os
import sys
import time
import urllib.parse

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gh_lib import GH  # noqa: E402

TM = "application/vnd.github.text-match+json"


def compact(s, n=115):
    return " ".join(s.split())[:n]


def frag_probe(gh, q, cap):
    items, page = [], 1
    while len(items) < cap:
        path = "/search/code?" + urllib.parse.urlencode(
            {"q": q, "per_page": 100, "page": page})
        st, data, _e = gh.get(path, pool="code_search", accept=TM)
        if st != 200 or not data:
            break
        items.extend(data.get("items", []))
        if len(data.get("items", [])) < 100:
            break
        page += 1
    # repo başına birleştir (en fazla 2 fragman)
    out = {}
    for it in items:
        r = it.get("repository") or {}
        full = r.get("full_name", "?")
        rec = out.setdefault(full, {"desc": r.get("description") or "",
                                    "lang": r.get("language") or "",
                                    "paths": set(), "frags": []})
        rec["paths"].add(it.get("path", ""))
        for tm in (it.get("text_matches") or [])[:2]:
            fr = compact(tm.get("fragment", ""))
            if fr and fr not in rec["frags"]:
                rec["frags"].append(fr)
        if len(rec["frags"]) > 2:
            rec["frags"] = rec["frags"][:2]
    return out, len(items)


def main():
    ap = argparse.ArgumentParser(description="text-match fragman sondası")
    ap.add_argument("-q", "--queries", nargs="*", required=True)
    ap.add_argument("--cap", type=int, default=100)
    ap.add_argument("-o", "--out", default="results/frag_probe.jsonl")
    args = ap.parse_args()

    gh = GH()
    rows = []
    for q in args.queries:
        t0 = time.time()
        repos, fetched = frag_probe(gh, q, args.cap)
        print("### %s — %d repo (çekilen %d, %.0fs)"
              % (q, len(repos), fetched, time.time() - t0))
        for full, rec in sorted(repos.items()):
            paths = ",".join(sorted(rec["paths"])[:2])
            fr = " ~ ".join(rec["frags"])
            print("  %s | %s | %s" % (full, compact(rec["desc"], 55) or "-",
                                      fr or paths))
            rows.append({"q": q, "repo": full, "desc": rec["desc"],
                         "lang": rec["lang"], "paths": sorted(rec["paths"]),
                         "frags": rec["frags"]})
    with open(args.out, "w", encoding="utf-8") as f:
        for r in rows:
            f.write(json.dumps(r, ensure_ascii=False) + "\n")
    print("yazıldı: %s (%d satır)" % (args.out, len(rows)))


if __name__ == "__main__":
    main()
