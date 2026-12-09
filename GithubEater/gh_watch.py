#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_watch.py — ETag koşullu izleyici: 304 = ÜCRETSİZ, kota hiç düşmez (kanıt GITHUB_LIMITS.md).

YouTube 'CHECKPOINT' zihniyetinin GitHub uyarlaması: değişmeyen kaynak bedava;
yalnız değişince veri + 1 kota. 100 kaynağı saatlerce izlemek 0 kota çeker.

Kullanım:
  python3 gh_watch.py repos/kubernetes/kubernetes/releases --interval 30
  python3 gh_watch.py repos/torvalds/linux/commits/main --interval 60 --loop
  python3 gh_watch.py --watch-list kaynaklar.txt --interval 45 --loop --jsonl degisim.jsonl
"""
import argparse
import json
import sys
import time

sys.path.insert(0, __file__.rsplit("/", 1)[0])
from gh_lib import GH, fmt_pool  # noqa: E402


def watch_one(gh, path, etags, log, jsonl=None):
    """Tek kaynağı ETag'le sorgula; 200 ise değişikliği raporla, 304 ise bedava geç."""
    etag = etags.get(path)
    st, data, new_etag = gh.get(path, pool="core", etag=etag)
    if st == 304:
        log(f"  [304 BEDAVA] {path} değişmedi (kota düşmedi)")
        return "unchanged", data
    if st != 200:
        log(f"  [HTTP {st}] {path}")
        return "error", data
    if new_etag:
        etags[path] = new_etag
    log(f"  [200 DEĞİŞTİ] {path}")
    if jsonl:
        with open(jsonl, "a", encoding="utf-8") as f:
            f.write(json.dumps({"path": path, "time": time.time(), "data": data},
                               ensure_ascii=False) + "\n")
    return "changed", data


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("path", nargs="?", default=None, help="API yolu (ör. repos/o/r/releases)")
    ap.add_argument("--watch-list", default=None, help="dosya: her satır bir API yolu")
    ap.add_argument("--interval", type=float, default=30.0)
    ap.add_argument("--loop", action="store_true")
    ap.add_argument("--jsonl", default=None)
    ap.add_argument("--token", default=None)
    args = ap.parse_args()

    if not args.path and not args.watch_list:
        ap.error("path ya da --watch-list ver")

    paths = []
    if args.path:
        paths.append(args.path if args.path.startswith("/") else "/" + args.path)
    if args.watch_list:
        with open(args.watch_list, encoding="utf-8") as f:
            paths.extend("/" + ln.strip() for ln in f if ln.strip() and not ln.startswith("#"))
    paths = list(dict.fromkeys(paths))

    log = lambda m: print(m, flush=True)
    gh = GH(token=args.token, log=log)
    etags = {}
    log(f"ETAG İZLEME: {len(paths)} kaynak · aralık {args.interval}s · 304=bedava (kanıt: GITHUB_LIMITS.md)")
    reqs = free = changed = 0
    try:
        while True:
            for p in paths:
                reqs += 1
                res, _ = watch_one(gh, p, etags, log, args.jsonl)
                if res == "unchanged":
                    free += 1
                elif res == "changed":
                    changed += 1
            print(f"[durum] {reqs} istek: {free} bedava(304) · {changed} değişiklik · "
                  f"core: {fmt_pool(gh.pool_state('core'))}", flush=True)
            if not args.loop:
                break
            time.sleep(args.interval)
    except KeyboardInterrupt:
        pass
    print(f"\nToplam {reqs} istek → {free} tanesi KOTA-DIŞI 304 "
          f"(gerçek kota tüketimi: {reqs - free - 0})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
