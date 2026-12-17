#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_sweep_stats.py — DEEP FULL-SWEEP canlı istatistik üreteci.
state*.jsonl + repos.tsv + kb/ + harvest_stats.json → sweep_stats.json
(docs/FULL_DEEP_SWEEP.md üretiminde ve RAPOR/README sayılarında kullanılır)
"""
import json, glob, os, sys
from collections import Counter, defaultdict

BASE = os.path.dirname(os.path.abspath(__file__))
HARVEST = os.path.normpath(os.path.join(BASE, "..", "..", "harvest"))
OUT = os.path.normpath(os.path.join(BASE, "..", "sweep_stats.json"))

CAT_NAMES = {
    "1": "VMProtect", "2": "Themida / WinLicense", "3": "Enigma Protector",
    "4": "ConfuserEx", "5": "Eazfuscator", "6": ".NET Reactor",
    "7": "SmartAssembly", "8": "de4dot & .NET Deobfuscator", "9": "UPX",
    "10": "Klasik PE Protector/Packer", "11": "Generic PE Unpacker / Emulator",
    "12": "Packer Tespit & Analiz", "13": "Android / Mobil 脱壳 · APK/Dex",
    "14": "PyInstaller / Python Bytecode", "15": "Electron / asar / Node.js",
    "16": "JavaScript Deobfuscator", "17": "Java / JVM Deobfuscator",
    "18": "AutoIt / Script Packer",
    "19": "Kurulum Çıkarıcı (NSIS/Inno/InstallShield/MSI)",
    "20": "WeChat Mini-Program (wxapkg)", "21": "Firmware / IoT Çıkarıcı",
    "22": "Serbest — Devirt / Bilinmeyen VM",
    "23": "Serbest — Oyun (Motor/Script/Arşiv)", "24": "Serbest — Diğer",
}
STAT_ORDER = ["12", "18", "7", "5", "3", "6", "10", "2", "15", "22", "19",
              "17", "16", "9", "11", "21", "23", "14", "13", "20", "8", "1", "24"]

def main():
    # 1) repos.tsv → kategori büyüklükleri
    repo_cat = {}
    with open(os.path.join(HARVEST, "repos.tsv"), encoding="utf-8") as f:
        for line in f:
            p = line.rstrip("\n").split("\t")
            if len(p) == 3:
                repo_cat[p[0]] = p[2]
    total_repos = len(repo_cat)

    # 2) state → depo başına sonuç
    st = {}
    for sf in glob.glob(os.path.join(HARVEST, "state*.jsonl")):
        for line in open(sf, encoding="utf-8"):
            try:
                j = json.loads(line)
                st[j["repo"]] = j
            except Exception:
                pass

    # 3) kb sayıları
    sig_lines = 0
    sig_kind = Counter()
    sig_repos = set()
    for sf in glob.glob(os.path.join(HARVEST, "kb", "signals*.jsonl")):
        for line in open(sf, encoding="utf-8"):
            try:
                j = json.loads(line)
                sig_lines += 1
                sig_kind[j["k"]] += 1
                sig_repos.add(j["r"])
            except Exception:
                pass
    files_idx = 0
    hv_repos = set()
    for sf in glob.glob(os.path.join(HARVEST, "kb", "files_index*.jsonl")):
        for line in open(sf, encoding="utf-8"):
            try:
                j = json.loads(line)
                files_idx += 1
                hv_repos.add(j["r"])
            except Exception:
                pass

    # 4) kategori bazlı matris
    cat_stats = {}
    for c in sorted(CAT_NAMES, key=int):
        repos_c = {r for r, cats in repo_cat.items()
                   if c in cats.split(",")}
        done_c = [r for r in repos_c if r in st]
        ok_c = [r for r in done_c if st[r].get("st") in ("ok", "toobig_scan")]
        full_c = [r for r in done_c if st[r].get("st") == "ok"]
        part_c = [r for r in done_c if st[r].get("st") == "toobig_scan"]
        dead_c = [r for r in done_c if st[r].get("st") == "dead"]
        other_c = [r for r in done_c if st[r].get("st") not in
                   ("ok", "toobig_scan", "dead")]
        bytes_c = sum(st[r].get("z", 0) for r in done_c)
        files_c = sum(st[r].get("f", 0) for r in done_c)
        sigs_c = sum(st[r].get("sg", 0) for r in done_c)
        cat_stats[c] = {
            "name": CAT_NAMES[c], "total": len(repos_c), "done": len(done_c),
            "ok_full": len(full_c), "ok_partial": len(part_c), "dead": len(dead_c),
            "other": len(other_c), "left": len(repos_c) - len(done_c),
            "bytes": bytes_c, "files": files_c, "raw_signals": sigs_c,
        }

    # 5) toplamlar
    g = Counter()
    for j in st.values():
        g[j["st"]] += 1
        g["bytes"] += j.get("z", 0)
        g["files"] += j.get("f", 0)
        g["sg"] += j.get("sg", 0)
        g["sgn"] += j.get("sgn", 0)

    # 6) harvest_stats (dönüştürüm çıktısı)
    hs = {}
    hsf = os.path.join(BASE, "signatures", "harvest_stats.json")
    if os.path.exists(hsf):
        hs = json.load(open(hsf, encoding="utf-8"))

    out = {
        "total_repos": total_repos,
        "processed": len(st),
        "fully_scanned": g["ok"],
        "partially_scanned": g["toobig_scan"],
        "dead": g["dead"], "badtar": g["badtar"], "empty": g["empty"],
        "remaining": total_repos - len(st),
        "downloaded_gb": round(g["bytes"] / 1e9, 2),
        "text_files_scanned": g["files"],
        "raw_signals": g["sg"],
        "miner_new_unique_signals": g["sgn"],
        "kb_signal_lines": sig_lines,
        "kb_signal_kinds": dict(sig_kind),
        "kb_signal_repos": len(sig_repos),
        "kb_hv_files_indexed": files_idx,
        "kb_hv_file_repos": len(hv_repos),
        "per_category": cat_stats,
        "harvest_build": hs,
        "cat_order": STAT_ORDER,
    }
    with open(OUT, "w", encoding="utf-8") as f:
        json.dump(out, f, ensure_ascii=False, indent=1)
    # kısa özet
    print(f"toplam={out['total_repos']} işlenen={out['processed']} "
          f"tam={out['fully_scanned']} kısmi={out['partially_scanned']} "
          f"ölü={out['dead']} kalan={out['remaining']}")
    print(f"GB={out['downloaded_gb']} metin-dosya={out['text_files_scanned']} "
          f"kb-sinyal-satırı={sig_lines} ({dict(sig_kind)})")
    for c in STAT_ORDER:
        s = cat_stats[c]
        print(f"  {c:>2} {s['name'][:36]:<38} {s['ok_full']:>5}+{s['ok_partial']:<4}"
              f"/{s['total']:<6} kalan={s['left']}")

if __name__ == "__main__":
    main()
