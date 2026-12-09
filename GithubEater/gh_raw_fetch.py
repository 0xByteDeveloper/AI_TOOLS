#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_raw_fetch.py — raw CDN toplu dosya çeker (KOTA-DIŞI KANAL — anahtarsız bile).

Ölçüm (GITHUB_LIMITS.md): raw.githubusercontent.com API kotasına GİRMEZ;
tek istemci 62 dosya/sn, 16 thread 46 dosya/sn (flask: 236/236 dosya tamam).
API tarafında yalnız ağaç listesi (git/trees) için 1-2 istek yakar.

Kullanım:
  python3 gh_raw_fetch.py owner/repo --out-dir ./repo_files
  python3 gh_raw_fetch.py owner/repo --ref main --include "*.py" --threads 16
  python3 gh_raw_fetch.py owner/repo --list-only          # ağacı listele, indir
  python3 gh_raw_fetch.py owner/repo --files README.md LICENSE
"""
import argparse
import json
import os
import sys
import threading
import time

sys.path.insert(0, __file__.rsplit("/", 1)[0])
from gh_lib import GH, RAW_HOST, _conn_for, _UA  # noqa: E402
import http.client  # noqa: E402


def get_tree(gh, owner, repo, ref, log):
    """Dosya ağacını çek (recursive). 100K+ girdi kesilirse (truncated) klasör bazlı yürü."""
    st, d, _ = gh.get(f"/repos/{owner}/{repo}/git/trees/{ref}?recursive=1", pool="core")
    if st != 200:
        log(f"[ağaç] HTTP {st}: {str(d)[:120]}")
        return None, True
    if d.get("truncated"):
        log("[ağaç] TRUNCATED — dev repo; klasör bazlı derin yürüyüş gerekir (ör. --path)")
    tree = [t for t in d.get("tree", []) if t["type"] == "blob"]
    return tree, d.get("truncated", False)


class RawPool:
    """raw CDN için thread havuzu — her thread kendi keep-alive bağlantısı."""

    def __init__(self, gh, threads):
        self.gh = gh
        self.q = []
        self.lock = threading.Lock()
        self.done = [0]
        self.fail = [0]
        self.bytes = [0]
        self.n = threads
        self.stop = threading.Event()

    def _worker(self):
        import fnmatch
        while not self.stop.is_set():
            with self.lock:
                if not self.q:
                    return
                path, dest = self.q.pop(0)
            try:
                c = _conn_for(RAW_HOST)
                h = c.get()
                h.request("GET", "/" + path, headers={"User-Agent": _UA})
                r = h.getresponse()
                data = r.read()
                if r.status == 200:
                    os.makedirs(os.path.dirname(dest) or ".", exist_ok=True)
                    with open(dest, "wb") as f:
                        f.write(data)
                    self.bytes[0] += len(data)
                    self.done[0] += 1
                else:
                    self.fail[0] += 1
            except Exception:
                try:
                    _conn_for(RAW_HOST).reset()
                except Exception:
                    pass
                self.fail[0] += 1

    def run(self, jobs):
        self.q = list(jobs)
        ths = [threading.Thread(target=self._worker, daemon=True) for _ in range(self.n)]
        t0 = time.time()
        for t in ths:
            t.start()
        last = 0
        while any(t.is_alive() for t in ths):
            time.sleep(2.0)
            d = self.done[0]
            rate = (d - last) / 2.0
            last = d
            print(f"  [raw] {d}/{len(jobs)} dosya ({rate:.0f} dosya/sn, {self.fail[0]} hata)", flush=True)
        dt = time.time() - t0
        return self.done[0], self.fail[0], self.bytes[0], dt


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("repo", help="owner/repo")
    ap.add_argument("--ref", default="HEAD", help="dal/etiket (varsayılan HEAD)")
    ap.add_argument("--out-dir", default=None, help="çıktı dizini (varsayılan: repo adı)")
    ap.add_argument("--include", action="append", default=None, help="glob, örn '*.py' (tekrarlanabilir)")
    ap.add_argument("--exclude", action="append", default=None)
    ap.add_argument("--max-size", type=int, default=10_000_000, help="dosya boyut tavanı (bayt)")
    ap.add_argument("--threads", type=int, default=16)
    ap.add_argument("--list-only", action="store_true")
    ap.add_argument("--files", nargs="+", default=None, help="ağaç yerine doğrudan dosya listesi")
    ap.add_argument("--token", default=None)
    args = ap.parse_args()

    import fnmatch
    log = lambda m: print(m, flush=True)
    gh = GH(token=args.token, log=log)
    owner, repo = args.repo.split("/", 1)
    out_dir = args.out_dir or f"{repo}_files"
    ref = args.ref

    if not args.files:
        log(f"[ağaç] /repos/{args.repo}/git/trees/{ref}?recursive=1 çekiliyor...")
        # HEAD çözümle
        st, d, _ = gh.get(f"/repos/{owner}/{repo}/commits/{ref}", pool="core")
        if st == 200 and isinstance(d, dict) and "sha" in d:
            ref = d["sha"]
        tree, truncated = get_tree(gh, owner, repo, ref, log)
        if tree is None:
            return 1
        paths = [t["path"] for t in tree if t.get("size", 0) <= args.max_size]
        log(f"[ağaç] {len(tree)} dosya bulundu (boyut filtresi sonrası {len(paths)})")
    else:
        paths = list(args.files)
        log(f"[doğrudan] {len(paths)} dosya")

    if args.include:
        paths = [p for p in paths if any(fnmatch.fnmatch(p, pat) for pat in args.include)]
    if args.exclude:
        paths = [p for p in paths if not any(fnmatch.fnmatch(p, pat) for pat in args.exclude)]
    if args.list_only:
        for p in paths:
            print(p)
        return 0

    jobs = [(f"{owner}/{repo}/{ref}/{p}", os.path.join(out_dir, p)) for p in paths]
    log(f"[raw] {len(jobs)} dosya → {out_dir}/ ({args.threads} thread, KOTA-DIŞI)")
    pool = RawPool(gh, args.threads)
    done, fail, nbytes, dt = pool.run(jobs)
    print(f"\n=== {done}/{len(jobs)} dosya · {nbytes / 1e6:.1f} MB · {dt:.0f} sn "
          f"= {done / max(0.001, dt):.0f} dosya/sn · {fail} hata ===")
    print("Bu kanal api.github.com kotasına GİRMEZ (GITHUB_LIMITS.md §raw)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
