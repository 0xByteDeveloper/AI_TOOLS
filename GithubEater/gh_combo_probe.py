#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_combo_probe.py — GithubEater :: KOMBİNASYON KESİNLİK SONDASI
================================================================
"Her arayışta oyun çıkar mı?" sorusunu ÖLÇER: aday sorgu listesinin her
bacağı için tüm vuruşları çeker, her REPO'yu oyun-işaretleriyle puanlar
ve oyun kesinliği (precision) yüdesini hesaplar.

  precision_strong ... STRONG işaretli repo oranı (oyun adı / mmorpg /
                       bilinen bot adı — en katı tanım)
  precision_any ..... skor >= 1 (STRONG veya MEDIUM işaret)
  noise ............. skor < 1 (VPN/RDP/gürültü ağırlıklı)

Kural: precision_strong ~%100 olan sorgular "TIER-A: her arayışta oyun"
kombinasyonudur (aşağıdaki CANDIDATES içinde ölçülür).

ÖRNEK:
  python3 gh_combo_probe.py                    # yerleşik aday seti
  python3 gh_combo_probe.py -q "clientless sro" "clientless l2" --cap 300
"""

import argparse
import json
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gh_lib import GH                       # noqa: E402
from gh_clientless import paginate           # noqa: E402 (pacing dahil)
from gh_sniper_filter import STRONG, MEDIUM, NEG, score  # noqa: E402

# Aday kesinlik kombinasyonları — "clientless + <oyun evreni>" bacakları.
# Ölçüm amacı: hangisi %100 oyun getiriyor (TIER-A), hangisi gürültü?
CANDIDATES = [
    # --- oyun-adı bacakları (dar evrenler — kesinlik adayları) ---
    "clientless mmorpg",
    "clientless silkroad",
    "clientless sro",
    "clientless joymax",
    "clientless darkemu",
    "clientless phbot",
    "clientless l2",
    "clientless l2j",
    "clientless lineage",
    "clientless mu online",
    "clientless muonline",
    "clientless conquer",
    "clientless tibia",
    "clientless otclient",
    "clientless metin",
    "clientless ragnarok",
    "clientless runescape",
    "clientless osrs",
    "clientless rsbot",
    "clientless habbo",
    "clientless dofus",
    "clientless tarkov",
    "clientless albion",
    "clientless wow",
    "clientless world of warcraft",
    "clientless aion",
    "clientless cabal",
    "clientless flyff",
    "clientless kal online",
    # --- niteleyici kombinasyonları (readme'de kendini tanıtanlar) ---
    "clientless filename:readme mmorpg",
    "clientless filename:readme silkroad",
    "clientless filename:readme bot game",
    # --- KONTRAST: gürültü bacakları (MD tablosunda kaçınılacaklar) ---
    "clientless bot",
    "clientless proxy",
    "clientless vpn",
]


def classify(text):
    """Repo'yu sınıfla: strong / any(score>=1) / noise."""
    s = score(text)
    strong = any(t in text.lower() for t in STRONG)
    return strong, s >= 1, s


def probe_query(gh, q, cap, verbose=True):
    items, total, truncated = paginate(gh, q, cap=cap)
    repos = {}
    for it in items:
        r = it.get("repository") or {}
        full = r.get("full_name") or it["repository"]["full_name"]
        blob = " ".join([full, it.get("path", ""),
                         r.get("description") or "", r.get("language") or ""])
        rec = repos.setdefault(full, {"blob": blob, "desc": r.get("description") or "",
                                      "score": -99, "strong": False})
        # en güçlü sinyal kazanır (bir repo çok dosya vurabilir)
        strong, any_ok, s = classify(blob)
        if strong:
            rec["strong"] = True
        rec["score"] = max(rec["score"], s)
    n = len(repos)
    n_strong = sum(1 for v in repos.values() if v["strong"])
    n_any = sum(1 for v in repos.values() if v["score"] >= 1)
    noise = [f for f, v in repos.items()
             if not v["strong"] and v["score"] < 1][:3]
    res = {"q": q, "total": total, "fetched": len(items), "truncated": truncated,
           "repos": n, "strong": n_strong, "any": n_any,
           "p_strong": round(100.0 * n_strong / n, 1) if n else 0.0,
           "p_any": round(100.0 * n_any / n, 1) if n else 0.0,
           "noise_examples": noise}
    if verbose:
        flag = "TIER-A" if n and res["p_strong"] >= 95 else (
            "yakın" if n and res["p_strong"] >= 75 else "GÜRÜLTÜ")
        print("  %-45s total=%-6d repo=%-4d oyun_strong=%5.1f%% any=%5.1f%%  [%s]"
              % (q[:45], total, n, res["p_strong"], res["p_any"], flag))
        if noise:
            print("      noise örn: %s" % ", ".join(noise))
    return res


def main():
    ap = argparse.ArgumentParser(description="GithubEater kombinasyon kesinlik sondası")
    ap.add_argument("-q", "--queries", nargs="*", help="ölçülecek sorgular (varsayılan: yerleşik aday seti)")
    ap.add_argument("--cap", type=int, default=200,
                    help="sorgu başına çekilecek maksimum vuruş (varsayılan 200)")
    ap.add_argument("-o", "--out", default="results/combo_probe.json")
    args = ap.parse_args()

    queries = args.queries or CANDIDATES
    gh = GH()
    t0 = time.time()
    print("KOMBİNASYON KESİNLİK SONDASI — %d sorgu, sorgu başına ≤%d vuruş"
          % (len(queries), args.cap))
    results = [probe_query(gh, q, args.cap) for q in queries]
    dt = time.time() - t0

    tiers = [r for r in results if r["repos"] and r["p_strong"] >= 95]
    near = [r for r in results if r["repos"] and 75 <= r["p_strong"] < 95]
    print("\n== ÖZET: %.1f dk, %d istek ==" % (dt / 60, len(queries)))
    print("  TIER-A (≥%%95 oyun-kesin): %d sorgu" % len(tiers))
    for r in sorted(tiers, key=lambda r: -r["repos"]):
        print("    %-45s %d repo" % (r["q"][:45], r["repos"]))
    print("  yakın (%%75-95): %d sorgu" % len(near))
    for r in near:
        print("    %-45s %d repo (p_strong=%s%%)" % (r["q"][:45], r["repos"], r["p_strong"]))

    os.makedirs(os.path.dirname(args.out) or ".", exist_ok=True)
    with open(args.out, "w", encoding="utf-8") as f:
        json.dump({"duration_s": round(dt, 1), "queries": len(queries),
                   "results": results}, f, ensure_ascii=False, indent=1)
    print("yazıldı: %s" % args.out)


if __name__ == "__main__":
    main()
