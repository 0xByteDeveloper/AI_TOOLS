#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
iphey_diag.py — iphey.com DERİN TEŞHİS

parse_iphey() sadece verdict'i okuyordu ("Unreliable/Suspicious") — HANGİ
satırların bozuk olduğunu bilmiyorduk. Bu araç:
  1. iphey sayfasının TAMAMINI (tüm kontrol satırları + ikon durumları) alır
  2. arka plandaki API/JSON yanıtlarını yakalar (network dinleyici)
  3. ekran görüntüsü alır
  4. her motor için karşılaştırmalı tablo basar

Kullanım:
  python3 iphey_diag.py --engine patchright-hard --vpn warp
  python3 iphey_diag.py --engine camoufox --vpn warp
  python3 iphey_diag.py --compare   # tüm motorları koştur, farkları bas
"""

import argparse
import datetime
import json
import os
import re
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import stealth_combo as sc
import lvp_persona  # noqa: F401 — patchright-lvp kaydı


def log(msg):
    print(f"[{datetime.datetime.now().strftime('%H:%M:%S')}] {msg}", flush=True)


# iphey raporu DOM'da şöyle görünür (2026-12 ölçümü):
#   "WebRTC  Looks good", "Canvas  Warning: ..." gibi satır satır metin.
# innerText al + ikon durumlarını SVG/aria'dan topla.
EXTRACT_JS = """
() => {
  const out = {rows: [], verdict: null, score: null, text: null};
  // tüm kart/satır yapıları dene
  const sels = ['[class*="check"]', '[class*="row"]', '[class*="item"]',
                'li', 'tr'];
  for (const sel of sels) {
    document.querySelectorAll(sel).forEach(el => {
      const t = (el.innerText || '').trim();
      if (t && t.length > 3 && t.length < 300 && t.includes('\\n') === false)
        out.rows.push({sel, text: t});
    });
  }
  out.text = document.body.innerText || '';
  const sv = document.querySelector('.score-value, [class*="score"]');
  if (sv) out.score = sv.textContent.trim();
  return out;
}
"""


def diag_engine(engine, vpn, outdir, settle=22):
    os.makedirs(outdir, exist_ok=True)
    proxy = sc.VPNS.get(vpn, vpn) if vpn else None
    tag = f"{engine}_{vpn or 'none'}"
    eng_fn = sc.resolve_engine(engine)

    captured = []          # API/JSON yanıtları
    ws_frames = []        # WebSocket kareleri (iphey raporu wss://api.iphey.com'dan!)

    sess = eng_fn(proxy, "windows")
    try:
        page = sess.page
        # network yakalayıcı — JSON gövdeli yanıtları biriktir
        def on_response(resp):
            try:
                ct = (resp.headers or {}).get("content-type", "")
                if "json" in ct:
                    body = resp.text()
                    if body and len(body) < 200000:
                        captured.append({"url": resp.url, "status": resp.status,
                                         "body": body[:100000]})
            except Exception:
                pass
        try:
            page.on("response", on_response)
        except Exception:
            pass
        # websocket yakalayıcı — rapor kareleri buradan akıyor
        def on_websocket(ws):
            try:
                ws.on("framereceived",
                      lambda pl: ws_frames.append(
                          {"url": ws.url, "payload": str(pl)[:60000]}))
                ws.on("framesent",
                      lambda pl: ws_frames.append(
                          {"url": ws.url, "payload": str(pl)[:2000],
                           "sent": True}))
            except Exception:
                pass
        try:
            page.on("websocket", on_websocket)
        except Exception:
            pass

        log(f"{tag}: iphey.com'a gidiliyor...")
        sess.goto("https://iphey.com/", settle=settle)
        # rapor render olana kadar bekle (poll: verdict kelimesi çıkana dek)
        for i in range(10):
            try:
                body = page.evaluate("() => document.body.innerText") or ""
            except Exception:
                body = ""
            flat = " ".join(body.lower().split())
            if ("unreliable" in flat or "suspicious" in flat
                    or "reliable" in flat or "not a robot" in flat):
                log(f"{tag}: verdict render oldu ({(i+1)*3}s)")
                break
            time.sleep(3)
        try:
            body = page.evaluate("() => document.body.innerText") or ""
        except Exception:
            body = ""
        try:
            shot = os.path.join(outdir, f"{tag}.png")
            page.screenshot(path=shot, full_page=True)
        except Exception:
            shot = None
        # JSON API yanıtlarını kaydet
        jsons = []
        for c in captured:
            try:
                j = json.loads(c["body"])
                jsons.append({"url": c["url"], "data": j})
            except Exception:
                pass
        out = {
            "engine": engine, "vpn": vpn, "ts": datetime.datetime.now().isoformat(),
            "body": body[:30000], "api_json": jsons,
            "ws_frames": ws_frames,
        }
        path = os.path.join(outdir, f"{tag}.json")
        with open(path, "w") as f:
            json.dump(out, f, ensure_ascii=False, indent=1)
        log(f"{tag}: kayıt → {path} ({len(jsons)} JSON API yakalandı)")
        # hızlı özet
        flat = " ".join(body.lower().split())
        verdict = ("unreliable" if "looks unreliable" in flat else
                   "suspicious" if "looks suspicious" in flat else
                   "reliable" if ("looks reliable" in flat
                                  or "not a robot" in flat) else "?")
        print(f"  VERDICT: {verdict}")
        return out
    finally:
        sess.close()


def print_rows(out, max_rows=60):
    """iphey gövde metnini kontrol satırlarına ayır ve yazdır."""
    body = out["body"] or ""
    print("=" * 78)
    print(f" Motor: {out['engine']} + {out['vpn']}  — iphey tam gövde")
    print("=" * 78)
    print(body[:6000])
    for j in out.get("api_json", []):
        print("\n--- API JSON:", j["url"])
        print(json.dumps(j["data"], ensure_ascii=False, indent=1)[:3000])


def cmd_compare(args):
    outdir = args.outdir
    engines = args.engines.split(",")
    for eng in engines:
        try:
            diag_engine(eng, args.vpn, outdir)
        except Exception as e:
            log(f"{eng} HATA: {type(e).__name__}: {e}")


def main():
    ap = argparse.ArgumentParser(prog="iphey_diag.py")
    sub = ap.add_subparsers(dest="cmd", required=True)
    c = sub.add_parser("one", help="tek motor teşhis")
    c.add_argument("--engine", default="patchright-hard")
    c.add_argument("--vpn", default="warp")
    c.add_argument("--outdir", default="/tmp/iphey_diag")
    m = sub.add_parser("compare", help="motorları sırayla koştur")
    m.add_argument("--engines",
                   default="camoufox,patchright-hard,playwright-stealth,nodriver-hard")
    m.add_argument("--vpn", default="warp")
    m.add_argument("--outdir", default="/tmp/iphey_diag")
    args = ap.parse_args()
    if args.cmd == "one":
        out = diag_engine(args.engine, args.vpn, args.outdir)
        print_rows(out)
    else:
        cmd_compare(args)


if __name__ == "__main__":
    main()
