#!/usr/bin/env python3
# ============================================================================
# PackerFinderGOD v1.1.1 — scripts/pf_upx_oracle.py
# UPX ORACLE: gerçek 'upx' (4.2.4) ile paketlenmiş GERÇEK örnekleri parr
# açıcılarıyla (upx_pe.cpp / upx_elf.cpp) açar; 'upx -d' çıktısıyla BAYT
# karşılaştırması yapar. "Bayt-özdeş" kanıtı = testin geçme koşulu.
#
# [v1.1.1 — denetim raporu §6] DÜZELTMELER:
#  * HER çalışmada TEMİZ geçici dizin (tempfile.mkdtemp): önceki koşudan kalan
#    .upx-d dosyaları UPX'in FileAlreadyExistsException'u ile yeniden koşuyu
#    bozamaz (eski kod sabit workdir'i yeniden kullanıyordu).
#  * --workdir verilmişse dahi her vakada önce eski çıktılar silinir.
#  * Fuzz sonucu ARTIK yalnız dönüş koduna bakmaz: stderr/stdout içinde
#    "AddressSanitizer" / "UndefinedBehaviorSanitizer" / "runtime error:"
#    taranır — beklenen decompression hatası (rc=1) ile sanitizer ölümü
#    KARIŞMAZ (eski kod rc=1'i sınırsız güvenli sayıyordu).
#  * Örnek bulunamayan vakalar FAIL değil SKIP olarak sayılır (dürüst ayrım).
#  * Her vakanın SHA-256 manifesti (kaynak/paketli/referans/bizimki) üretilir
#    ve workdir/sha256_manifest.json'a yazılır.
#  * Fuzz sonuçları özet listesinden AYRI raporlanır.
#  * Gömülü upx çalıştırılabilir değilse bir kez chmod denenir (ZIP izin sorunu).
#
# Kullanım:
#   python3 scripts/pf_upx_oracle.py [--upx DIR] [--workdir DIR]
#   python3 scripts/pf_upx_oracle.py --skip-download --skip-fuzz
# ============================================================================
import argparse
import hashlib
import json
import os
import random
import shutil
import subprocess
import sys
import tempfile
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
UPX_DEFAULT = os.path.join(ROOT, "tests", "oracle_upx", "upx")
SAMPLES = os.path.join(ROOT, "tests", "oracle_samples")
DRIVER_SRC = os.path.join(ROOT, "tests", "oracle_driver.cpp")

PASS, FAIL, SKIP = [], [], []
FUZZ_RESULTS = []
MANIFEST = {}

SAN_PATTERNS = ("AddressSanitizer:", "UndefinedBehaviorSanitizer:",
                "runtime error:", "SUMMARY: UndefinedBehaviorSanitizer",
                "SUMMARY: AddressSanitizer", "LeakSanitizer:")

def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)

def ok(name, detail=""):
    PASS.append(name)
    print(f"  [PASS] {name}" + (f" — {detail}" if detail else ""))

def bad(name, detail=""):
    FAIL.append(name)
    print(f"  [FAIL] {name} — {detail}")

def skip(name, detail=""):
    SKIP.append(name)
    print(f"  [SKIP] {name} — {detail} (örnek bu dağıtımda yok)")

def sha256_file(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for blk in iter(lambda: f.read(1 << 20), b""):
            h.update(blk)
    return h.hexdigest()

def sanitizer_report(text):
    """[v1.1.1] sanitizer izi varsa ilk eşleşen deseni döndür, yoksa None."""
    for p in SAN_PATTERNS:
        if p in text:
            return p
    return None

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
        print(f"  ELF derleme hatasi: {c.stderr}")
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
    """Bir örneği verilen upx yöntemiyle paketle; hem upx -d hem pfgod aç; cmp.

    [v1.1.1] Her vaka kendi çıktılarını ÖNCE temizler: aynı workdir'de yeniden
    koşularda eski .upx-d dosyaları UPX'i FileAlreadyExistsException ile
    düşürmez."""
    tag = f"{name}[{extra_upx or 'default'}]"
    extra = [extra_upx] if extra_upx else []
    pk = os.path.join(work, f"{tag}.packed")
    ref = os.path.join(work, f"{tag}.upx-d")
    mine = os.path.join(work, f"{tag}.mine")
    tmp = pk + ".tmp"
    for stale in (pk, ref, mine, tmp, os.path.join(work, "fuzz.bin"),
                  os.path.join(work, "fuzz.out")):
        if os.path.exists(stale):
            os.remove(stale)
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
    # [v1.1.1] SHA-256 kanıt zinceri: kaynak/paketli/referans/bizimki
    MANIFEST[tag] = {
        "source": os.path.basename(src), "source_sha256": sha256_file(src),
        "packed_sha256": sha256_file(pk), "upx_d_ref_sha256": sha256_file(ref),
        "pfgod_out_sha256": sha256_file(mine),
        "upx_method": extra_upx or "default",
    }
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

    [v1.1.1] Başarı ölçütü ARTIK çift kanaldan: (1) rc ∈ {0,1} VE (2)
    çıktıda sanitizer İZİ YOK. rc=1 beklenen decompression hatası olabilir;
    ASAN/UBSAN ise kendini stderr'e yazar — onu ayrı sayarız."""
    base = open(packed_path, "rb").read()
    rng = random.Random(20260218)
    crashes, san_hits, clean = 0, 0, 0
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
        out_all = (r.stderr or "") + (r.stdout or "")
        hit = sanitizer_report(out_all)
        if r.returncode not in (0, 1):
            crashes += 1
            print(f"  [CRASH] tur {t} mod {m}: rc={r.returncode} {(r.stderr or '')[:200]}")
        elif hit:
            san_hits += 1
            print(f"  [SAN] tur {t} mod {m}: {hit} {(r.stderr or '')[:200]}")
        else:
            clean += 1
    verdict = "PASS" if (crashes == 0 and san_hits == 0) else "FAIL"
    FUZZ_RESULTS.append({
        "label": label, "mode": mode, "iterations": FUZZ_N,
        "clean": clean, "sanitizer_hits": san_hits, "crashes": crashes,
        "verdict": verdict,
    })
    if verdict == "PASS":
        ok(f"fuzz-{label}", f"{FUZZ_N} mutasyon: {clean} temiz (rc∈0/1 VE sanitizer izi yok)")
    else:
        bad(f"fuzz-{label}", f"{crashes} çöküş + {san_hits} sanitizer raporu")

def ensure_upx_executable(upx):
    """[v1.1.1] ZIP dağıtımında gömülü upx'in +x izi kaybolabilir."""
    if os.path.exists(upx) and not os.access(upx, os.X_OK):
        try:
            os.chmod(upx, 0o755)
            print(f"  not: {upx} calistirilabilir degildi; chmod +x uygulandi")
        except OSError as e:
            print(f"  HATA: {upx} calistirilamaz (chmod basarisiz: {e})")
            return False
    return os.access(upx, os.X_OK)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--upx", default=UPX_DEFAULT)
    ap.add_argument("--workdir", default=None,
                    help="sabit calisma dizini (verilmezse her kosu icin TEMP dizin acilir)")
    ap.add_argument("--keep-workdir", action="store_true",
                    help="temp dizinini sonlandiginda silme")
    ap.add_argument("--skip-download", action="store_true")
    ap.add_argument("--skip-fuzz", action="store_true")
    args = ap.parse_args()

    upx = args.upx
    if not os.path.isabs(upx):
        upx = os.path.join(os.getcwd(), upx)
    if not os.path.exists(upx):
        print(f"upx bulunamadi: {upx}")
        return 2
    if not ensure_upx_executable(upx):
        return 2

    # [v1.1.1] HER çalışmada temiz çalışma dizini: workdir verilmediyse
    # tempfile ile AÇ; verildiyse içinde önce tüm vaka çıktılarını oracle_case
    # kendi başına temizler.
    if args.workdir:
        work = os.path.abspath(args.workdir)
        os.makedirs(work, exist_ok=True)
        own_workdir = False
    else:
        work = tempfile.mkdtemp(prefix="pf_upx_oracle_")
        own_workdir = True
    print(f"  calisma dizini: {work}")

    print("[1/5] parr acici driver derleniyor...")
    driver = build_driver(work)
    if not driver:
        print("driver derlenemedi")
        return 2

    print("[2/5] gercek PE ornekleri hazirlaniyor...")
    if not args.skip_download:
        ensure_samples()

    print("[3/5] PE oracle (paketle -> upx -d <-> pfgod ac -> cmp)...")
    methods = [None, "--nrv2b", "--nrv2d", "--nrv2e", "--lzma"]
    pes = [("fd64.exe", "PE32+ MinGW"), ("fd32.exe", "PE32 MSVC"),
           ("sqlite3.dll", "PE32+ DLL/export")]
    for fname, desc in pes:
        src = os.path.join(SAMPLES, fname)
        if not os.path.exists(src):
            skip(fname, desc)          # [v1.1.1] FAIL değil SKIP
            continue
        print(f"  -- {fname} ({desc})")
        for m in methods:
            oracle_case(driver, upx, work, fname, src, "upx-pe", m)

    print("[4/5] ELF oracle (hello64)...")
    if build_elf_samples(work):
        src = os.path.join(work, "hello64")
        for m in methods:
            oracle_case(driver, upx, work, "hello64", src, "upx-elf", m)
    else:
        skip("hello64", "yerel cc derlemesi yapilamadi")

    print("[5/5] ASAN+UBSAN bozuk-girdi füzesi (gerçek paketli örneklerde)...")
    if not args.skip_fuzz:
        dasan = build_driver_asan(work)
        if dasan:
            for mode, name in [("upx-pe", "fd64.exe"), ("upx-pe", "fd32.exe"),
                               ("upx-pe", "sqlite3.dll"), ("upx-elf", "hello64")]:
                pk = os.path.join(work, f"{name}[default].packed")
                if os.path.exists(pk):
                    fuzz_round(dasan, work, mode, pk, name)
                else:
                    skip(f"fuzz-{name}", "paketli ornek yok")
        else:
            skip("fuzz", "ASAN driver derlenemedi")

    # [v1.1.1] SHA-256 manifesti diske yaz (kanıt zinciri)
    mpath = os.path.join(work, "sha256_manifest.json")
    with open(mpath, "w") as f:
        json.dump({"upx": os.path.basename(upx), "cases": MANIFEST,
                   "fuzz": FUZZ_RESULTS}, f, indent=2)
    print(f"  SHA-256 manifest: {mpath}")

    total = len(PASS) + len(FAIL)
    print(f"\n=== ORACLE SONUC: {len(PASS)}/{total} bayt-ozdes PASS"
          + (f" | {len(FAIL)} FAIL" if FAIL else " (TUMU)")
          + (f" | {len(SKIP)} SKIP" if SKIP else "") + " ===")
    for f in FAIL:
        print(f"  FAIL: {f}")
    if FUZZ_RESULTS:
        print("=== FUZZ ÖZET (oracle'dan AYRI) ===")
        for fr in FUZZ_RESULTS:
            print(f"  {fr['verdict']} fuzz-{fr['label']} ({fr['mode']}): "
                  f"{fr['iterations']} tur → {fr['clean']} temiz, "
                  f"{fr['sanitizer_hits']} sanitizer izi, {fr['crashes']} çöküş")
    if own_workdir and not args.keep_workdir:
        print(f"  (gecici dizin temizlendi: {work})")
        shutil.rmtree(work, ignore_errors=True)
    elif SKIP:
        print("  NOT: SKIP = ornek korpusu bu ortamda yok; PASS/FAIL sayilmaz")
    return 1 if FAIL else 0

if __name__ == "__main__":
    sys.exit(main())
