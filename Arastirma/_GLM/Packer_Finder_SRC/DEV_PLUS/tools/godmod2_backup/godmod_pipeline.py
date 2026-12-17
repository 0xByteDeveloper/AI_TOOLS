#!/usr/bin/env python3
"""GOD MOD SSS TIER faz-2 — dalga bazlı part pipeline'ı.
Kullanım:
  python3 godmod_pipeline.py --part P01            # part'ın tamamı
  python3 godmod_pipeline.py --part P01 --limit 50 # sadece 50 repo (test)
Akış (dalga başına ~300 repo): paralel indir (codeload tar.gz/HEAD, 32MB limit)
  -> tarball sil -> repo tara (godmod_scanner) -> JSONL append -> ağacı sil.
Süreklilik: manifest.json içindeki repo status alanları (pending/done/failed/skipped/empty).
"""
import os, sys, json, subprocess, shutil, time, argparse, hashlib
from multiprocessing import Pool
import godmod_scanner as gs

BASE = os.path.dirname(os.path.abspath(__file__))
DL = os.path.join(BASE, 'downloads')
EX = os.path.join(BASE, 'extracted')
SIG = os.path.join(BASE, 'signals')
LOG = os.path.join(BASE, 'logs')
for d in (DL, EX, SIG, LOG):
    os.makedirs(d, exist_ok=True)
MANIFEST = os.path.join(BASE, 'manifest.json')

MAX_TARBALL = 32 * 1024 * 1024
MAX_FILES_PER_REPO = 6000
MAX_BYTES_PER_REPO = 64 * 1024 * 1024

def load_manifest():
    with open(MANIFEST) as f:
        return json.load(f)

def save_manifest(m):
    tmp = MANIFEST + '.tmp'
    with open(tmp, 'w') as f:
        json.dump(m, f, ensure_ascii=False)
    os.replace(tmp, MANIFEST)

def safe_fn(fn):
    return fn.replace('/', '__')

def log(msg):
    print(msg, flush=True)

# ---------- İNDİRME ----------
def download_one(args):
    fn, tarpath = args
    url = f'https://codeload.github.com/{fn}/tar.gz/HEAD'
    try:
        r = subprocess.run(
            ['curl', '-sSL', '--max-time', '75', '--max-filesize', str(MAX_TARBALL),
             '--retry', '1', '-w', '%{http_code}', '-o', tarpath, url],
            capture_output=True, timeout=90)
        code = r.stdout.decode('ascii', 'ignore').strip()[-3:]
        if code == '200' and os.path.exists(tarpath) and 0 < os.path.getsize(tarpath) <= MAX_TARBALL:
            return fn, 'ok'
        if os.path.exists(tarpath):
            os.remove(tarpath)
        return fn, f'fail_{code or r.returncode}'
    except Exception as e:
        if os.path.exists(tarpath):
            try: os.remove(tarpath)
            except OSError: pass
        return fn, f'fail_exc'

def download_wave(repos):
    jobs = [(r['fn'], os.path.join(DL, safe_fn(r['fn']) + '.tar.gz')) for r in repos]
    results = {}
    with Pool(min(24, len(jobs))) as p:
        for fn, st in p.imap_unordered(download_one, jobs, chunksize=4):
            results[fn] = st
    return results

# ---------- EXTRACT ----------
def prune_repo(repo_dir):
    """Scanner'ın okumayacağı dosyaları sil: kaynak-dışı uzantı + >2MB dosya.
    Disk tepe kullanımını ve walk maliyetini düşürür."""
    keep_ext = gs.SRC_EXT
    keep_base = gs.SRC_BASENAMES
    n = 0
    for root, dirs, files in os.walk(repo_dir, topdown=False):
        for fn in files:
            p = os.path.join(root, fn)
            ext = os.path.splitext(fn)[1].lower()
            try:
                sz = os.path.getsize(p)
            except OSError:
                continue
            if (ext not in keep_ext and fn.lower() not in keep_base) or sz > 2 * 1024 * 1024:
                try:
                    os.remove(p)
                except OSError:
                    pass
            else:
                n += 1
    for root, dirs, files in os.walk(repo_dir, topdown=False):
        try:
            if not os.listdir(root):
                os.rmdir(root)
        except OSError:
            pass
    return n

def extract_one(fn):
    tarpath = os.path.join(DL, safe_fn(fn) + '.tar.gz')
    repo_dir = os.path.join(EX, safe_fn(fn))
    try:
        os.makedirs(repo_dir, exist_ok=True)
        r = subprocess.run(['tar', 'xzf', tarpath, '--strip-components=1',
                            '--no-same-owner', '--no-same-permissions', '-C', repo_dir],
                           capture_output=True, timeout=120)
        os.remove(tarpath)
        if r.returncode != 0:
            if not any(os.scandir(repo_dir)):
                shutil.rmtree(repo_dir, ignore_errors=True)
                return fn, 'fail_tar'
        prune_repo(repo_dir)
        if not any(os.scandir(repo_dir)):
            shutil.rmtree(repo_dir, ignore_errors=True)
            return fn, 'fail_tar'
        return fn, 'ok'
    except Exception:
        if os.path.exists(tarpath):
            try: os.remove(tarpath)
            except OSError: pass
        shutil.rmtree(repo_dir, ignore_errors=True)
        return fn, 'fail_exc'

def extract_wave(repos):
    jobs = [r['fn'] for r in repos]
    results = {}
    with Pool(6) as p:
        for fn, st in p.imap_unordered(extract_one, jobs, chunksize=2):
            results[fn] = st
    return results

# ---------- TARAMA ----------

def scan_one(meta):
    repo_dir = os.path.join(EX, safe_fn(meta['fn']))
    if not os.path.isdir(repo_dir):
        return meta, None
    # dosya/boyut sınırları: aşırı dev repolarda tarama yine yapılır ama sınırlı
    try:
        res = gs.scan_repo(repo_dir, meta)
    except Exception as e:
        return meta, None
    return meta, res

def scan_wave(repos):
    out = []
    metas = [dict(r) for r in repos]
    with Pool(2) as p:
        for meta, res in p.imap_unordered(scan_one, metas, chunksize=1):
            if res is not None:
                out.append(res)
    return out

# ---------- TEMİZLİK ----------
def clean_wave(repos):
    for r in repos:
        d = os.path.join(EX, safe_fn(r['fn']))
        shutil.rmtree(d, ignore_errors=True)
    # kalan artıklar
    for e in os.listdir(EX):
        shutil.rmtree(os.path.join(EX, e), ignore_errors=True)
    for e in os.listdir(DL):
        try: os.remove(os.path.join(DL, e))
        except OSError: pass

# ---------- ANA AKIŞ ----------
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--part', required=True)
    ap.add_argument('--limit', type=int, default=0)
    ap.add_argument('--wave', type=int, default=300)
    args = ap.parse_args()

    manifest = load_manifest()
    pending = [r for r in manifest if r['part'] == args.part and r['status'] == 'pending']
    pending.sort(key=lambda r: -r.get('stars', 0))
    if args.limit:
        pending = pending[:args.limit]
    total_part = sum(1 for r in manifest if r['part'] == args.part)
    done_part = sum(1 for r in manifest if r['part'] == args.part and r['status'] != 'pending')
    log(f'[{args.part}] toplam={total_part} önceceden-bitti={done_part} bu-koşu={len(pending)}')

    jsonl_path = os.path.join(SIG, f'{args.part}.jsonl')
    status_idx = {r['fn']: r for r in manifest}
    t0 = time.time()
    ndone = nfail = nempty = 0
    WAVE = args.wave
    # disk emniyeti: dalga extract'i 9.9G kökte 2G marj bırakacak şekilde kırpılır
    import shutil as _sh
    try:
        free_b = _sh.disk_usage(BASE).free
    except Exception:
        free_b = 4 * 1024**3
    try:
        import os as _os
        _sv = _os.statvfs(BASE)
        free_ino = _sv.f_ffree
    except Exception:
        free_ino = 400000
    # her repo worst-case 6000 dosya (MAX_FILES_PER_REPO); 150K inode rezerviyle dalga tavanlanır
    if free_ino > 150000:
        WAVE = min(WAVE, max(20, (free_ino - 150000) // 6000))
    else:
        WAVE = min(WAVE, 20)
    if free_b < 5 * 1024**3:            # <5G boşsa dalgayı yarıya indir
        WAVE = min(WAVE, 75)
    if free_b < 3 * 1024**3:            # <3G boşsa 40'a indir
        WAVE = min(WAVE, 40)
    if WAVE < 20:
        WAVE = 20
    if WAVE != args.wave:
        log(f'[dalga-boyut] disk free={free_b/1024**3:.1f}G inode={free_ino} — dalga {args.wave}->{WAVE}')
    for wi in range(0, len(pending), WAVE):
        wave = pending[wi:wi + WAVE]
        # 1) indir
        tw = time.time()
        dl = download_wave(wave)
        ok_fns = [fn for fn, st in dl.items() if st == 'ok']
        nfail_w = sum(1 for st in dl.values() if st != 'ok')
        tw1 = time.time()
        # 2) extract
        ok_repos = [r for r in wave if dl.get(r['fn']) == 'ok']
        ex = extract_wave(ok_repos)
        ok_repos = [r for r in ok_repos if ex.get(r['fn']) == 'ok']
        tw2 = time.time()
        # 3) tara
        results = scan_wave(ok_repos)
        tw3 = time.time()
        # 4) JSONL + manifest güncelle
        with open(jsonl_path, 'a') as f:
            for res in results:
                f.write(json.dumps(res, ensure_ascii=False) + '\n')
        scanned_fns = {res['fn'] for res in results}
        for r in wave:
            st = dl.get(r['fn'], 'fail')
            if st == 'ok':
                if ex.get(r['fn']) == 'ok':
                    if r['fn'] in scanned_fns:
                        res = next(x for x in results if x['fn'] == r['fn'])
                        status_idx[r['fn']]['status'] = 'empty' if res['files'] == 0 else 'done'
                        if res['files'] == 0: nempty += 1
                        else: ndone += 1
                    else:
                        status_idx[r['fn']]['status'] = 'failed_scan'
                        nfail += 1
                else:
                    status_idx[r['fn']]['status'] = 'fail_tar'
                    nfail += 1
            else:
                status_idx[r['fn']]['status'] = 'fail_dl'
                nfail += 1
        save_manifest(manifest)
        # 5) temizle
        clean_wave(wave)
        el = time.time() - t0
        log(f'[{args.part}] dalga {wi // WAVE + 1}: inen={len(ok_fns)}/{len(wave)} '
            f'(dl:{tw1 - tw:.0f}s ex:{tw2 - tw1:.0f}s tara:{tw3 - tw2:.0f}s) | '
            f'part-toplam: done={ndone} empty={nempty} fail={nfail} | {el:.0f}s')
    log(f'[{args.part}] BİTTİ: done={ndone} empty={nempty} fail={nfail} süre={time.time() - t0:.0f}s')

    # ---- RETRY geçişi: kalıcı olmayan statülerdeki repoları pending'e çevir, tekrar koş ----
    if getattr(main, '_retry_n', 0) < 2 and args.limit == 0:
        m2 = load_manifest()
        retryable = ('pending', 'failed_scan', 'fail_tar', 'fail_dl')
        left = [r for r in m2 if r['part'] == args.part and r['status'] in retryable]
        if left:
            for r in m2:
                if r['part'] == args.part and r['status'] in retryable:
                    r['status'] = 'pending'
            save_manifest(m2)
            main._retry_n = getattr(main, '_retry_n', 0) + 1
            log(f'[{args.part}] RETRY: {len(left)} repo yeniden denenecek ({main._retry_n}. geçiş)')
            return main()
    return None

if __name__ == '__main__':
    main()
