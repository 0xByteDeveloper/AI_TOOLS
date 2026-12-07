#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
godmode_audit.py — TUR-6 SIZINTI PİLİ (GOD MODE denetimi)
=========================================================
"Ne sızdırıyorsa parçala sızdırmasını engelle" emrinin ölçüm aracı.
Tek komutla SEKİZ sızıntı sitesini koşturur, her biri için:
  - verdit/skor anahtarlarını ayrıştırır
  - ham gövdeyi kaydeder
  - tam sayfa ekran görüntüsü alır
  - tek JSON raporuna yazar (godmode_audit_<engine>_<vpn>.json)

Siteler:
  1. bot.sannysoft.com      — WebDriver/Chrome/permissions/lambda klasik tablo
  2. iphey.com              — MX skor + sinyal listesi (whale/butterfly)
  3. pixelscan.net          — general integrity / consistency
  4. creepjs (abrahamjuliot)— lies sayacı + trust score
  5. browserleaks.com/javascript — JS parmak izi anahtarları
  6. browserleaks.com/webgl — WebGL vendor/renderer/caps
  7. fingerprint.com/demo   — visitorId (kalıcı kimlik)
  8. coveryourtracks.eff.org — tracker tutarlılık skoru

Kullanım:
  python3 godmode_audit.py --engine patchright-god --vpn opera
  python3 godmode_audit.py --engine camoufox --vpn warp --full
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

import stealth_combo as sc          # noqa: E402
import lvp_persona                  # noqa: E402  (patchright-lvp/god kayıtlı)

SITES = [
    # (anahtar, url, bekleme_sn)
    ("sannysoft", "https://bot.sannysoft.com/", 6),
    ("iphey", "https://iphey.com/", 45),
    ("pixelscan", "https://pixelscan.net/", 12),
    ("creepjs", "https://abrahamjuliot.github.io/creepjs/", 18),
    ("bleaks_js", "https://browserleaks.com/javascript", 8),
    ("bleaks_webgl", "https://browserleaks.com/webgl", 8),
    ("fingerprint", "https://fingerprint.com/playground", 12),
    ("eff_cyt", "https://coveryourtracks.eff.org/", 25),
]


def log(msg):
    print(f"[{datetime.datetime.now().strftime('%H:%M:%S')}] {msg}", flush=True)


# --------------------------------------------------------------------------
# Ayrıştırıcılar — kırılırsa ham gövdeye düşer (aracın ölmemesi şart)
# --------------------------------------------------------------------------

def parse_sannysoft(body):
    """Tablo satırları: 'WebDriver' → kırmızı/yeşil + 'chrome detected' vs."""
    rows = []
    for m in re.finditer(
            r"<td[^>]*>\s*([^<]{2,40}?)\s*</td>\s*<td[^>]*(class=\"[^\"]*\")?",
            body):
        pass  # HTML tablo regex yerine metin satırları:
    out = []
    for line in re.split(r"[\n\r]+", re.sub(r"<[^>]+>", "\n", body)):
        s = line.strip()
        if 3 < len(s) < 60:
            out.append(s)
    # sannysoft satırları 'X: (yes/no)' kalıbında değil — ikili kolonları eşle
    keys = ["WebDriver", "Chrome", "Permissions", "Plugins", "Languages",
            "WebGL", "Broken Image", "cdp", "Advanced", "Lambda", "Notification",
            "Headless", "Detect", "Popup"]
    hits = [s for s in out if any(k.lower() in s.lower() for k in keys)]
    return {"table": hits[:40]}


def parse_iphey(body):
    flat = " ".join(body.lower().split())
    verdict = ("unreliable" if "looks unreliable" in flat else
               "suspicious" if "looks suspicious" in flat else
               "reliable" if ("looks reliable" in flat or "not a robot" in flat)
               else "?")
    score = re.search(r"(\d+)\s*MX SCORE", body, re.I)
    signals = []
    i = body.find("SIGNALS")
    if i > 0:
        chunk = body[i:i + 1400]
        for m in re.finditer(
                r"Detected an inconsistent browser fingerprint \((\w+)\)", chunk):
            signals.append(m.group(1))
    return {"verdict": verdict,
            "mx": score.group(1) if score else None,
            "inconsistent_signals": signals}


def parse_pixelscan(body):
    flat = " ".join(body.lower().split())
    res = {}
    for kw, key in [("native", "native_app"), ("detected", "detected"),
                    ("consisten", "consistency"), ("matches", "matches")]:
        for m in re.finditer(r"([A-Za-z ]{0,40}" + kw + r"[A-Za-z ]{0,40})",
                             flat):
            res.setdefault(key, m.group(1).strip()[:80])
            break
    return res or {"note": "metin ayrıştırılamadı — gövde/ekran görüntüsüne bak"}


def parse_creepjs(body):
    res = {}
    m = re.search(r"(\d+)\s*lies", body, re.I)
    if m:
        res["lies"] = int(m.group(1))
    m = re.search(r"trust score:\s*([0-9.]+%?)", body, re.I)
    if m:
        res["trust"] = m.group(1)
    m = re.search(r"(NOS)\s*[:\s]+([0-9.]+)", body)
    if m:
        res["nos"] = m.group(2)
    return res or {"note": "creepjs gövdesi ayrıştırılamadı (SPA?)"}


def parse_bleaks_js(body):
    res = {}
    for k in ["userAgent", "WebGL Vendor", "WebGL Renderer", "Languages",
              "Platform", "Hardware Concurrency", "Device Memory",
              "Touch Support", "Timezone", "Screen Size", "Fonts"]:
        m = re.search(k + r"[:\s]+([^\n<]{1,90})", body)
        if m:
            res[k] = m.group(1).strip()
    return res


def parse_bleaks_webgl(body):
    res = {}
    for k in ["Unmasked Vendor", "Unmasked Renderer", "Max Texture Size",
              "Version", "Shading Language", "Supported Extensions"]:
        m = re.search(k + r"[:\s]+([^\n<]{1,120})", body)
        if m:
            res[k] = m.group(1).strip()
    return res


def parse_fingerprint(body):
    m = re.search(r"\b([0-9a-f]{20})\b", body)
    return {"visitorId": m.group(1) if m else None}


def parse_eff(body):
    flat = " ".join(body.lower().split())
    res = {}
    m = re.search(r"(\d+)%", flat[:2000])
    if m:
        res["first_pct"] = m.group(1)
    for kw in ["partial protection", "no protection", "your browser has"]:
        if kw in flat:
            res["verdict"] = kw
            break
    return res


PARSERS = {
    "sannysoft": parse_sannysoft, "iphey": parse_iphey,
    "pixelscan": parse_pixelscan, "creepjs": parse_creepjs,
    "bleaks_js": parse_bleaks_js, "bleaks_webgl": parse_bleaks_webgl,
    "fingerprint": parse_fingerprint, "eff_cyt": parse_eff,
}


# --------------------------------------------------------------------------
# Ana koşu
# --------------------------------------------------------------------------

def audit(engine_name, vpn, outdir, settle=None):
    os.makedirs(outdir, exist_ok=True)
    proxy = sc.VPNS.get(vpn, vpn) if vpn else None
    tag = f"{engine_name}_{vpn or 'none'}"
    eng = sc.resolve_engine(engine_name)
    report = {"engine": engine_name, "vpn": vpn,
               "ts": datetime.datetime.now().isoformat(), "sites": {}}
    sess = eng(proxy, "windows")
    try:
        page = sess.page
        for key, url, wait in SITES:
            if settle is not None:
                wait = settle
            try:
                log(f"{key}: {url}")
                sess.goto(url, settle=0)       # motorun goto'su
                for _ in range(wait):
                    time.sleep(1)
                try:
                    body = page.evaluate("() => document.body.innerText") or ""
                except Exception:
                    body = ""
                try:
                    shot = os.path.join(outdir, f"{tag}_{key}.png")
                    page.screenshot(path=shot, full_page=True)
                except Exception:
                    shot = None
                parsed = {}
                if key in PARSERS and body:
                    try:
                        parsed = PARSERS[key](body)
                    except Exception as e:
                        parsed = {"parse_err": str(e)[:120]}
                report["sites"][key] = {
                    "url": url, "parsed": parsed,
                    "body": body[:6000], "shot": shot,
                }
                log(f"  → {json.dumps(parsed, ensure_ascii=False)[:160]}")
            except Exception as e:
                report["sites"][key] = {"url": url,
                                        "error": f"{type(e).__name__}: {e}"}
                log(f"  HATA: {e}")
    finally:
        sess.close()

    path = os.path.join(outdir, f"godmode_audit_{tag}.json")
    with open(path, "w") as f:
        json.dump(report, f, ensure_ascii=False, indent=1)
    log(f"rapor → {path}")

    # hızlı özet
    print("\n" + "=" * 74)
    print(f" GOD MODE DENETİMİ — {engine_name} + {vpn}")
    print("=" * 74)
    iph = report["sites"].get("iphey", {}).get("parsed", {})
    print(f" iphey        : verdict={iph.get('verdict')} MX={iph.get('mx')} "
          f"ikizler={iph.get('inconsistent_signals')}")
    crj = report["sites"].get("creepjs", {}).get("parsed", {})
    print(f" creepjs      : lies={crj.get('lies')} trust={crj.get('trust')}")
    ss = report["sites"].get("sannysoft", {}).get("parsed", {})
    print(f" sannysoft    : {len(ss.get('table', []))} satır (json'da)")
    bl = report["sites"].get("bleaks_webgl", {}).get("parsed", {})
    print(f" webgl        : {bl.get('Unmasked Renderer', '?')[:60]}")
    fp = report["sites"].get("fingerprint", {}).get("parsed", {})
    print(f" fingerprint  : {fp.get('visitorId')}")
    return report


def main():
    ap = argparse.ArgumentParser(prog="godmode_audit.py")
    ap.add_argument("--engine", default="patchright-god")
    ap.add_argument("--vpn", default="opera")
    ap.add_argument("--outdir", default="godmode_audit")
    ap.add_argument("--settle", type=int, default=None,
                    help="tüm sitelerde sabit bekleme (hızlı tarama)")
    args = ap.parse_args()
    audit(args.engine, args.vpn, args.outdir, args.settle)


if __name__ == "__main__":
    main()
