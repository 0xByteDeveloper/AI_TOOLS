#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_repos_readme.py — GithubEater :: REPO + README TEK SATIR LİSTESİ
===================================================================
Sniper çıktısındaki oyun repolarını REPO başına tek satıra indirger:
  github.com/owner/repo | github.com/owner/repo/blob/<dal>/README.md | [S3 ★155] açıklama
README yolu ve dal: raw CDN HEAD sondasıyla ÜCRETSİZ tespit edilir
(sık görülen dosya adları + main/master dalları denenir; api kotası
YAKMAZ — raw.githubusercontent.com kota dışı, ölçüm mod_5).
"""

import argparse
import concurrent.futures as cf
import json
import os
import re
import sys
import threading
import urllib.request

UA = {"user-agent": "GithubEater/1.0"}
README_NAMES = ["README.md", "readme.md", "README.MD", "Readme.md",
                "README.rst", "README.txt", "readme.rst", "README"]
BRANCHES = ["main", "master", "HEAD"]

_stat = {"lock": threading.Lock(), "found": 0, "miss": 0, "n": 0}


def probe_readme(full):
    """(readme_url_html, readme_raw) döndür; yoksa (None, None)."""
    for br in BRANCHES:
        for nm in README_NAMES:
            url = "https://raw.githubusercontent.com/%s/%s/%s" % (full, br, nm)
            try:
                req = urllib.request.Request(url, method="HEAD", headers=UA)
                with urllib.request.urlopen(req, timeout=6) as r:
                    if r.status == 200:
                        return ("https://github.com/%s/blob/%s/%s"
                                % (full, br, nm), url)
            except Exception:
                continue
    return (None, None)


def probe_repo_thread(full, out):
    html, raw = probe_readme(full)
    with _stat["lock"]:
        _stat["n"] += 1
        if html:
            _stat["found"] += 1
        else:
            _stat["miss"] += 1
        out[full] = html
        if _stat["n"] % 200 == 0:
            print("  readme sondası: %d/%d (bulunan %d)"
                  % (_stat["n"], _stat["total"], _stat["found"]))


def main():
    ap = argparse.ArgumentParser(
        description="repo+readme tek satır listesi üreteci")
    ap.add_argument("--from", dest="src", default="results/clientless_GAMES_MASTER.txt")
    ap.add_argument("--out", default="results/clientless_GAMES_REPOS.txt")
    ap.add_argument("--json-out", default="results/repos_readme_map.json")
    ap.add_argument("--threads", type=int, default=16)
    args = ap.parse_args()

    # 1) sniper dosyasından repo başına en iyi (skor, yıldız, açıklama)
    repos = {}
    pat = re.compile(
        r"^https://github\.com/([^/| ]+/[^/| ]+) \|[^\|]*\| ?(?:\[S(\d+)"
        r"(?: ★(\d+))?\] )?(.*)$")
    for line in open(args.src, encoding="utf-8"):
        m = pat.match(line.rstrip("\n"))
        if not m:
            continue
        full, score, stars, desc = (m.group(1), int(m.group(2) or 1),
                                    int(m.group(3) or 0), m.group(4))
        r = repos.get(full)
        if r is None or (score, stars) > (r[0], r[1]):
            repos[full] = (score, stars, desc.strip())
    print("kaynak: %d oyun repo'su (sniper birleşimi)" % len(repos))
    _stat["total"] = len(repos)

    # 2) paralel readme sondası (raw CDN, kota-dışı)
    readme = {}
    with cf.ThreadPoolExecutor(max_workers=args.threads) as ex:
        futs = {ex.submit(probe_repo_thread, f, readme): f for f in repos}
        for f in cf.as_completed(futs):
            f.result()
    print("  readme: %d bulundu, %d yok (boş/adsız repo)"
          % (_stat["found"], _stat["miss"]))

    # 3) tek satır: repo | readme | [S3 ★155] açıklama
    lines = []
    for full, (score, stars, desc) in sorted(
            repos.items(), key=lambda kv: (-kv[1][0], -kv[1][1])):
        rm = readme.get(full)
        line = "https://github.com/%s | %s | [S%d%s] %s" % (
            full, rm or ("https://github.com/%s" % full), score,
            " ★%d" % stars if stars else "",
            desc.replace("\n", " ").replace("|", "/"))
        lines.append(line)
    with open(args.out, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    with open(args.json_out, "w", encoding="utf-8") as f:
        json.dump({k: v for k, v in readme.items()}, f)
    print("yazıldı: %s (%d satır, repo başına 1)" % (args.out, len(lines)))


if __name__ == "__main__":
    main()
