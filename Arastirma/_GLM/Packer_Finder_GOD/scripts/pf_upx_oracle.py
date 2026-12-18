#!/usr/bin/env python3
# ============================================================================
# PackerFinderGOD — scripts/pf_upx_oracle.py
# UPX ORACLE: gerçek 'upx' (4.2.4) ile paketlenmiş GERÇEK örnekleri parr
# açıcılarıyla (upx_pe.cpp / upx_elf.cpp) açar; 'upx -d' çıktısıyla BAYT
# karşılaştırması yapar. "Bayt-özdeş" kanıtı = testin geçme koşulu.
#
# Kullanım:
#   python3 scripts/pf_upx_oracle.py [--upx DIR] [--workdir /tmp/pf_upx_oracle]
# Örnekler tests/oracle_samples/ altından; yoksa gerçek örnekler indirilir
# (fd.exe PE32+/PE32, sqlite3.dll PE32+ DLL) + yerel hello ELF derlemesi.
# ============================================================================
import argparse
import os
import shutil
import subprocess
import sys
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
UPX_DEFAULT = os.path.join(ROOT, "tests", "oracle_upx", "upx")
SAMPLES = os.path.join(ROOT, "tests", "oracle_samples")
DRIVER_SRC = os.path.join(ROOT, "tests", "oracle_driver.cpp")

PASS, FAIL = [], []

def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)

def ok(name, detail=""):
    PASS.append(name)
    print(f"  [PASS] {name}" + (f" — {detail}" if detail else ""))

def bad(name, detail=""):
    FAIL.append(name)
    print(f"  [FAIL] {name} — {detail}")

def fetch(url, dst):
    if os.path.exists(dst):
        return True
    try:
        print(f"  indiriliyor: {url}")
        urllib.request.urlretrieve(url, dst)
        return os.path.getsize(dst) > 10000
    except Exception as e:
        print(f"  indirme hatasi: {e}")
        return False

def extract_exe(zippath, dst, ext):
    import zipfile
    with zipfile.ZipFile(zippath) as f:
        for n in f.namelist():
            if n.endswith(ext):
                open(dst, "wb").write(f.read(n))
                return True
    return False

def ensure_samples():
    """Gerçek PE örneklerini indir (temiz lisanslı OSS sürümleri)."""
    os.makedirs(SAMPLES, exist_ok=True)
    base = "https://github.com/sharkdp/fd/releases/download/v10.5.2/"
    # fd PE32+ (MinGW) + PE32 (MSVC) — zip içinde
    for short, zname, url, ext in [
        ("fd64", "fd64.zip", base + "fd-v10.5.2-x86_64-pc-windows-gnu.zip", ".exe"),
        ("fd32", "fd32.zip", base + "fd-v10.5.2-i686-pc-windows-msvc.zip", ".exe"),
        ("sqlite3", "sqlite.zip", "https://www.sqlite.org/2024/sqlite-dll-win-x64-3450100.zip", ".dll"),
    ]:
        dst = os.path.join(SAMPLES, short if short.endswith((".exe", ".dll")) else short + (".dll" if short == "sqlite3" else ".exe"))
        if os.path.exists(dst):
            continue
        if fetch(url, os.path.join(SAMPLES, zname)):
            extract_exe(os.path.join(SAMPLES, zname), dst, ext)

def build_elf_samples(work):
    """Yerel ELF örnekleri: hello C."""
    src_c = os.path.join(work, "hello.c")
    open(src_c, "w").write(
        '#include <stdio.h>\nint main(void){ printf("merhaba pfgod\\n"); return 0; }\n')
    out = os.path.join(work, "hello64")
    c = run(["cc", src_c, "-o", out])
    if not os.path.exists(out):
        print(f"  ELF derleme hatası: {c.stderr}")
        return False
    return True

def build_driver(work):
    """oracle_driver'ı parr kaynaklarıyla derle."""
    out = os.path.join(work, "pf_oracle_driver")
    cmd = ["g++", "-std=c++17", "-O2", "-Wall", "-I" + os.path.join(ROOT, "src"),
           DRIVER_SRC,
           os.path.join(ROOT, "src/parr/up_algo.cpp"),
           os.path.join(ROOT, "src/parr/upx_elf.cpp"),
           os.path.join(ROOT, "src/parr/upx_pe.cpp"),
           "-o", out]
    r = run(cmd)
    if r.returncode != 0:
        print(r.stderr[:4000])
        return None
    return out

def oracle_case(driver, upx, work, name, src, mode, extra_upx=None):
    """Bir örneği verilen upx yöntemiyle paketle; hem upx -d hem pfgod aç; cmp."""
    tag = f"{name}[{extra_upx or 'default'}]"
    extra = [extra_upx] if extra_upx else []
    pk = os.path.join(work, f"{tag}.packed")
    ref = os.path.join(work, f"{tag}.upx-d")
    mine = os.path.join(work, f"{tag}.mine")
    tmp = pk + ".tmp"
    if os.path.exists(tmp):
        os.remove(tmp)
    shutil.copyfile(src, pk)
    os.chmod(pk, 0o755)   # upx 'file not executable' istememesi için
    r = run([upx, "-q", "-o", tmp] + extra + [pk])
    if r.returncode != 0 or not os.path.exists(tmp):
        bad(tag, f"upx paketleyemedi: {r.stderr.strip()[:120]}")
        return
    os.replace(tmp, pk)
    r = run([upx, "-q", "-d", "-o", ref, pk])
    if r.returncode != 0:
        bad(tag, f"upx -d hatasi: {r.stderr.strip()[:120]}")
        return
    r = run([driver, mode, pk, mine])
    if r.returncode != 0:
        bad(tag, f"pfgod acamadi: {r.stdout.strip()[:160]}")
        return
    c = run(["cmp", "-s", ref, mine])
    if c.returncode == 0:
        ok(tag, f"upx -d ile BAYT-OZDES ({os.path.getsize(mine)} bayt) | {r.stdout.strip()[:80]}")
    else:
        a = os.path.getsize(ref); b = os.path.getsize(mine)
        bad(tag, f"bayt farki: ref={a} mine={b}")

def build_driver_asan(work):
    """ASAN+UBSAN sürümü: bozuk-girdi füzesi bunu kullanır."""
    out = os.path.join(work, "pf_oracle_driver_asan")
    cmd = ["g++", "-std=c++17", "-O1", "-g",
           "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
           "-I" + os.path.join(ROOT, "src"), DRIVER_SRC,
           os.path.join(ROOT, "src/parr/up_algo.cpp"),
           os.path.join(ROOT, "src/parr/upx_elf.cpp"),
           os.path.join(ROOT, "src/parr/upx_pe.cpp"),
           "-o", out]
    r = run(cmd)
    if r.returncode != 0:
        print(r.stderr[:4000])
        return None
    return out

FUZZ_N = 400

def fuzz_round(driver_asan, work, mode, packed_path, label):
    """Gerçek paketli örnek üzerinde kesme/mutasyon füzesi.
    Başarı ölçütü: çöküş YOK (her çalıştemiz FAIL veya OK döner)."""
    base = open(packed_path, "rb").read()
    import random
    rng = random.Random(20260218)
    crashes = 0
    for t in range(FUZZ_N):
        b = bytearray(base)
        m = t % 4
        if m == 0:      # kesik dosya
            b = b[:rng.randrange(1, len(b))]
        elif m == 1:    # rastgele bayt çevir
            for _ in range(rng.randrange(1, 48)):
                b[rng.randrange(len(b))] = rng.randrange(256)
        elif m == 2:    # PackHeader bölgesinde yoğun bozma
            for _ in range(16):
                q = rng.randrange(max(1, len(b) - 4096), len(b))
                b[q] = rng.randrange(256)
        else:           # başlık alanında bozma
            for _ in range(16):
                b[rng.randrange(0, min(4096, len(b)))] = rng.randrange(256)
        mut = os.path.join(work, "fuzz.bin")
        open(mut, "wb").write(bytes(b))
        r = subprocess.run([driver_asan, mode, mut, os.path.join(work, "fuzz.out")],
                           capture_output=True, text=True, timeout=60)
        if r.returncode not in (0, 1):     # 0/1 dışı = sinyal/ASAN ölümü
            crashes += 1
            print(f"  [CRASH] tur {t} mod {m}: rc={r.returncode} {r.stderr[:200]}")
    if crashes == 0:
        ok(f"fuzz-{label} ({FUZZ_N} kesme/mutasyon, ASAN+UBSAN) → sıfır çöküş")
    else:
        bad(f"fuzz-{label}", f"{crashes} çöküş")

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--upx", default=UPX_DEFAULT)
    ap.add_argument("--workdir", default="/tmp/pf_upx_oracle")
    ap.add_argument("--skip-download", action="store_true")
    ap.add_argument("--skip-fuzz", action="store_true")
    args = ap.parse_args()

    upx = args.upx
    if not os.path.isabs(upx):
        upx = os.path.join(os.getcwd(), upx)
    if not os.path.exists(upx):
        print(f"upx bulunamadi: {upx}")
        return 2
    os.makedirs(args.workdir, exist_ok=True)

    print("[1/4] parr acici driver derleniyor...")
    driver = build_driver(args.workdir)
    if not driver:
        print("driver derlenemedi")
        return 2

    print("[2/4] gercek PE ornekleri hazirlaniyor...")
    if not args.skip_download:
        ensure_samples()

    print("[3/4] PE oracle (paketle -> upx -d <-> pfgod ac -> cmp)...")
    methods = [None, "--nrv2b", "--nrv2d", "--nrv2e", "--lzma"]
    pes = [("fd64.exe", "PE32+ MinGW"), ("fd32.exe", "PE32 MSVC"),
           ("sqlite3.dll", "PE32+ DLL/export")]
    for fname, desc in pes:
        src = os.path.join(SAMPLES, fname)
        if not os.path.exists(src):
            print(f"  [SKIP] {fname} ({desc}) — ornek yok")
            continue
        print(f"  -- {fname} ({desc})")
        for m in methods:
            oracle_case(driver, upx, args.workdir, fname, src, "upx-pe", m)

    print("[4/5] ELF oracle (hello64)...")
    if build_elf_samples(args.workdir):
        src = os.path.join(args.workdir, "hello64")
        for m in methods:
            oracle_case(driver, upx, args.workdir, "hello64", src, "upx-elf", m)

    print("[5/5] ASAN+UBSAN bozuk-girdi füzesi (gerçek paketli örneklerde)...")
    if not args.skip_fuzz:
        dasan = build_driver_asan(args.workdir)
        if dasan:
            for mode, name in [("upx-pe", "fd64.exe"), ("upx-pe", "fd32.exe"),
                               ("upx-pe", "sqlite3.dll"), ("upx-elf", "hello64")]:
                pk = os.path.join(args.workdir, f"{name}[default].packed")
                if os.path.exists(pk):
                    fuzz_round(dasan, args.workdir, mode, pk, name)
                else:
                    print(f"  [SKIP] {name} — paketli örnek yok")

    total = len(PASS) + len(FAIL)
    print(f"\nSONUC: {len(PASS)}/{total} bayt-ozdes oracle PASS"
          + (f" | {len(FAIL)} FAIL" if FAIL else " (TUMU)"))
    for f in FAIL:
        print(f"  FAIL: {f}")
    return 1 if FAIL else 0

if __name__ == "__main__":
    sys.exit(main())
