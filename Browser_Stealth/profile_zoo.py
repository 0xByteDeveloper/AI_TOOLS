#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
profile_zoo.py — TUR-7: ÇOKLU PROFİL ORKESTRASYONU (botasaurus/pinchtab tarzı)
==============================================================================
antibot.md §6-7'nin kapanması: "botasaurus/pinchtab tarzı çoklu profil
orkestrasyonu (paralel ajanlar)".

Ne yapar:
  N tane PARALEL izole ajan açar; her ajanın:
    - kendi KALICI profili   (~/.browser-stealth/zoo_profiles/agent_K/)
      → returning-device çerezleri / localStorage kalır
    - kendi readback TOHUMU   (profil başına farklı canvas hash)
    - kendi Xvfb ekranı + CDP portu + (opsiyonel) proxy'si
    - kendi görev listesi     (URL'ler round-robin dağıtılır)
  Sonunda tek JSON rapor: zoo_results/profile_zoo_<tag>.json

Her ajan patchright-god yığınıyla koşar (lavapipe ICD + fakegpu katmanı +
SwiftShader shim + dawn bayrakları + v5 zayıf persona).

Kullanım:
  python3 profile_zoo.py demo --n 3 --vpn opera --url https://bot.sannysoft.com/
  python3 profile_zoo.py demo --n 4 --vpn warp \
      --url https://bot.sannysoft.com/ --url https://browserleaks.com/webgl
  python3 profile_zoo.py list          # profilleri ve kalıcılığı göster
"""
import argparse
import datetime
import json
import os
import random
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import stealth_combo as sc                # noqa: E402
import lvp_persona                         # noqa: E402

PROFILE_ROOT = os.path.expanduser("~/.browser-stealth/zoo_profiles")
OUT_DIR = os.path.join(HERE, "evidence", "zoo_results")


def log(tag, msg):
    print(f"[{datetime.datetime.now().strftime('%H:%M:%S')}] [{tag}] {msg}",
          flush=True)


def agent_dir(i):
    return os.path.join(PROFILE_ROOT, f"agent_{i:02d}")


def agent_seed(i):
    """Profil başına DETERMİNİSTİK tohum (profiller arası parmak izi farkı:
    iphey 'returning device' tutarlılığı korunur — her koşuda aynı hash)."""
    return (0x5EED_0000 + i * 0x13571101) & 0xFFFFFFFF


def agent_task(agent_id, profile_dir, seed, urls, vpn, results, lock):
    tag = f"agent{agent_id:02d}"
    proxy = sc.VPNS.get(vpn, vpn) if vpn else None
    t0 = time.time()
    rec = {"agent": agent_id, "profile": profile_dir,
           "seed": hex(seed), "urls": [], "ok": 0, "total": len(urls),
           "error": None}
    try:
        # her ajan kendi profili + kendi tohumuyla doğar
        sess = lvp_persona.launch_patchright_god(
            proxy, user_data_dir=profile_dir, seed=seed)
        try:
            for url in urls:
                try:
                    sess.goto(url, settle=4)
                    time.sleep(4)
                    page = sess.page
                    title = page.evaluate("() => document.title") or ""
                    ua = page.evaluate("() => navigator.userAgent") or ""
                    rec["urls"].append({"url": url, "title": title[:80],
                                        "ua": ua[:60], "ok": True})
                    rec["ok"] += 1
                except Exception as e:
                    rec["urls"].append(
                        {"url": url,
                         "error": f"{type(e).__name__}: {str(e)[:100]}"})
        finally:
            sess.close()
    except Exception as e:
        rec["error"] = f"{type(e).__name__}: {str(e)[:160]}"
    rec["elapsed"] = round(time.time() - t0, 1)
    with lock:
        results.append(rec)
    log(tag, f"bitti: {rec['ok']}/{rec['total']} url "
             f"({rec['elapsed']}s) {rec['error'] or ''}")


def spawn(n, urls, vpn, tag=None):
    os.makedirs(PROFILE_ROOT, exist_ok=True)
    os.makedirs(OUT_DIR, exist_ok=True)
    tag = tag or datetime.datetime.now().strftime("%H%M%S")
    log("zoo", f"{n} ajan doğuyor · vpn={vpn} · {len(urls)} url/ajan")
    results, lock = [], threading.Lock()
    threads = []
    for i in range(n):
        # URL'ler round-robin dağıtılır (botasaurus kuyruk modeli)
        mine = [urls[(i + k) % len(urls)] for k in range(len(urls))] \
            if urls else []
        t = threading.Thread(
            target=agent_task,
            args=(i, agent_dir(i), agent_seed(i), mine, vpn, results, lock),
            daemon=True)
        threads.append(t)
        t.start()
        time.sleep(2.0)          # profil kilitlenmesini ve port yarışını önle
    for t in threads:
        t.join()
    results.sort(key=lambda r: r["agent"])
    report = {"ts": datetime.datetime.now().isoformat(), "n": n, "vpn": vpn,
              "urls": urls, "agents": results,
              "summary": {
                  "agents_ok": sum(1 for r in results if not r["error"]),
                  "urls_ok": sum(r["ok"] for r in results),
                  "urls_total": sum(r["total"] for r in results)}}
    path = os.path.join(OUT_DIR, f"profile_zoo_{tag}.json")
    with open(path, "w") as f:
        f.write(json.dumps(report, ensure_ascii=False, indent=1))
    log("zoo", f"rapor → {path}")
    print("\n" + "=" * 70)
    print(f" PROFILE ZOO — {n} ajan × {len(urls)} url (vpn={vpn})")
    print("=" * 70)
    for r in results:
        mark = "OK " if not r["error"] else "HATA"
        print(f"  {mark} agent{r['agent']:02d}  {r['ok']}/{r['total']} url  "
              f"{r['elapsed']}s  seed={r['seed']}")
        if r["error"]:
            print(f"       └─ {r['error']}")
    s = report["summary"]
    print(f"\n  TOPLAM: {s['agents_ok']}/{n} ajan sağlıklı, "
          f"{s['urls_ok']}/{s['urls_total']} url tamam")
    return report


def list_profiles():
    if not os.path.isdir(PROFILE_ROOT):
        print(f"profil yok ({PROFILE_ROOT})")
        return
    for d in sorted(os.listdir(PROFILE_ROOT)):
        p = os.path.join(PROFILE_ROOT, d)
        size = sum(
            os.path.getsize(os.path.join(p, f))
            for f in os.listdir(p)) if os.path.isdir(p) else 0
        has_pref = os.path.exists(os.path.join(p, "Default", "Preferences"))
        print(f"  {d:12s} {size/1024:.0f} KB  "
              f"{'kalıcı profil VAR' if has_pref else 'boş/yeni'}")


def main():
    ap = argparse.ArgumentParser(prog="profile_zoo.py")
    sub = ap.add_subparsers(dest="cmd")
    d = sub.add_parser("demo", help="paralel ajan koşusu")
    d.add_argument("--n", type=int, default=3)
    d.add_argument("--vpn", default="opera")
    d.add_argument("--url", action="append", required=True)
    d.add_argument("--tag", default=None)
    sub.add_parser("list", help="profilleri göster")
    a = ap.parse_args()
    if a.cmd == "demo":
        spawn(a.n, a.url, a.vpn, a.tag)
    elif a.cmd == "list":
        list_profiles()
    else:
        ap.print_help()


if __name__ == "__main__":
    main()
