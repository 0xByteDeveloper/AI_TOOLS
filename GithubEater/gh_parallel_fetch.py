#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_parallel_fetch.py — GithubEater :: ÇOK BAĞLANTILI TEK DOSYA İNDİRİCİ
=====================================================================
Tek büyük dosyayı HTTP Range istekleriyle PARALEL parçalar halinde indirir
(raw CDN + release asset'ler `accept-ranges: bytes` destekler — ölçüm:
raw.githubusercontent.com ve objects.githubusercontent.com = DESTEKLİ,
codeload.github.com = DESTEKSİZ, tek akış).

GitHub tarafında kota YAKMAZ (raw CDN ve release CDN API kotası dışıdır);
yalnız 1 ağaç isteği = core'dan düşer.

ÖRNEKLER:
  python3 gh_parallel_fetch.py https://github.com/o/r/releases/download/v1/big.zip
  python3 gh_parallel_fetch.py <url> -t 32 -o dosya.bin
  python3 gh_parallel_fetch.py <url> --probe     # Range desteğini söyler
"""

import argparse
import os
import sys
import threading
import time
import urllib.request

UA = "GithubEater/1.0"


def head(url, token=None):
    req = urllib.request.Request(url, method="HEAD",
                                 headers={"user-agent": UA})
    if token:
        req.add_header("authorization", "token " + token)
    with urllib.request.urlopen(req, timeout=15) as r:
        return (r.headers.get("accept-ranges", ""),
                int(r.headers.get("content-length") or 0),
                r.status)


def fetch_part(url, start, end, out_path, idx, state, token=None):
    """Bir byte aralığını çek, dosyanın yerine yaz (pwrite tarzı: ayrı seek)."""
    req = urllib.request.Request(url, headers={
        "user-agent": UA, "range": "bytes=%d-%d" % (start, end)})
    if token:
        req.add_header("authorization", "token " + token)
    tries = 0
    while True:
        try:
            with urllib.request.urlopen(req, timeout=60) as r, \
                    open(out_path, "r+b") as f:
                f.seek(start)
                while True:
                    chunk = r.read(262144)
                    if not chunk:
                        break
                    f.write(chunk)
            with state["lock"]:
                state["done"] += 1
            return
        except Exception as e:
            tries += 1
            if tries >= 4:
                with state["lock"]:
                    state["errors"] += 1
                    state["err_msgs"].append("part%d:%s" % (idx, e))
                return
            time.sleep(1.0 * tries)


def parallel_fetch(url, out_path, threads, token=None, verbose=True):
    ranges_ok, size, _ = head(url, token)
    if not ranges_ok:
        print("Range DESTEKSİZ — tek akışa düşülüyor (codeload gibi)")
        t0 = time.time()
        req = urllib.request.Request(url, headers={"user-agent": UA})
        with urllib.request.urlopen(req, timeout=300) as r, \
                open(out_path, "wb") as f:
            while True:
                chunk = r.read(1 << 18)
                if not chunk:
                    break
                f.write(chunk)
        return size, time.time() - t0, threads
    # dosyayı önceden ayır
    with open(out_path, "wb") as f:
        f.truncate(size)
    step = max(1, size // threads)
    parts = []
    pos = 0
    while pos < size:
        end = min(pos + step - 1, size - 1)
        parts.append((pos, end))
        pos = end + 1
    state = {"lock": threading.Lock(), "done": 0, "errors": 0,
             "err_msgs": []}
    t0 = time.time()
    ts = [threading.Thread(target=fetch_part,
                           args=(url, s, e, out_path, i, state, token))
          for i, (s, e) in enumerate(parts)]
    for t in ts:
        t.start()
    for t in ts:
        t.join()
    dt = time.time() - t0
    if verbose:
        print("  %d parça · %d hata · %.2f sn" % (len(parts), state["errors"], dt))
        if state["err_msgs"][:3]:
            print("  hata örn: %s" % state["err_msgs"][:3])
    return size, dt, threads


def main():
    ap = argparse.ArgumentParser(
        description="GithubEater çok bağlantılı tek dosya indirici")
    ap.add_argument("url", help="indirilecek URL")
    ap.add_argument("-o", "--out", default=None, help="çıktı dosyası")
    ap.add_argument("-t", "--threads", type=int, default=16,
                    help="paralel bağlantı sayısı (varsayılan 16)")
    ap.add_argument("--probe", action="store_true",
                    help="indirmeden Range desteğini söyle")
    args = ap.parse_args()

    token = os.environ.get("GITHUB_TOKEN")
    if args.probe:
        ranges_ok, size, st = head(args.url, token)
        print("HTTP %d · accept-ranges=%r · content-length=%s (%.1f MB)"
              % (st, ranges_ok, size, size / 1e6))
        return
    out = args.out or args.url.rsplit("/", 1)[-1] or "indirilen"
    size, dt, n = parallel_fetch(args.url, out, args.threads, token)
    if dt > 0 and size:
        print("=== %s: %.1f MB / %.2f sn = %.1f MB/sn (%d bağlantı) ==="
              % (out, size / 1e6, dt, size / 1e6 / dt, n))


if __name__ == "__main__":
    main()
