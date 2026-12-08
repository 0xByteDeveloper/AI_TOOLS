#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
godmode_audit.py — SIZINTI PİLİ v2 (TUR-7 — 13 site + bypass skoru + teşhis)
===========================================================================
"Ne sızdırıyorsa parçala sızdırmasını engelle" emrinin ölçüm aracı.
Antibot.md §6-5'in kapanması: test süiti 8 → 13 site.

Siteler:
   1. bot.sannysoft.com        — WebDriver/Chrome/permissions klasik tablo
   2. iphey.com                — MX skor + whale/butterfly sinyalleri
   3. pixelscan.net            — general integrity / consistency
   4. creepjs                  — lies sayacı + trust score
   5. browserleaks.com/javascript
   6. browserleaks.com/webgl   — WebGL vendor/renderer/caps
   7. fingerprint.com          — visitorId
   8. coveryourtracks.eff.org  — tracker tutarlılık
   9. bot-detector.rebrowser.net (YENİ — davranış testi)
  10. cleantalk.org/blacklists (YENİ — IP karalistesi)
  11. fingerprint-scan.com     (YENİ — parmak izi taraması)
  12. deviceandbrowserinfo.com (YENİ — cihaz bilgi + bot tespiti)
  13. scamalytics.com/ip       (YENİ — APIVoid yerine IP dolandırıcılık skoru;
                                 APIVoid'un halka açık tek-tık testi yok — kanıt
                                 curl 404: /api/ip-threat-test/, /ip-threat-test/)

v2 ekstraları:
  - BYPASS-RATE skoru (pass/known oranı)
  - wafprobe tarzı TEŞHİS modu: hangi sitede hangi sinyal yakalandı
  - nodriver motorlarıyla uyum (page=None → tab adaptörü)

Kullanım:
  python3 godmode_audit.py --engine patchright-god --vpn opera
  python3 godmode_audit.py --engine nodriver-god --vpn opera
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
import lvp_persona                  # noqa: E402  (god motorları kayıtlı)
import browser_zoo                  # noqa: E402  (zoo motorları kayıtlı)
import tur9_zoo                     # noqa: E402  (TUR-9 motorları kayıtlı)

SITES = [
    # (anahtar, url, bekleme_sn, eylem) — eylem: tıklanacak düğme metni
    ("sannysoft", "https://bot.sannysoft.com/", 6, None),
    ("iphey", "https://iphey.com/", 45, None),
    ("pixelscan", "https://pixelscan.net/", 12, None),
    ("creepjs", "https://abrahamjuliot.github.io/creepjs/", 26, None),
    ("bleaks_js", "https://browserleaks.com/javascript", 8, None),
    ("bleaks_webgl", "https://browserleaks.com/webgl", 8, None),
    # TUR-8: fingerprint.com/playground 404 döndü ("Ooops" sayfası geldi) →
    # FingerprintJS AÇIK KAYNAK demosu: visitorId'i DOM'a basar.
    ("fingerprint", "https://fingerprintjs.github.io/fingerprintjs/", 12,
     None),
    ("eff_cyt", "https://coveryourtracks.eff.org/", 25, None),
    # ---- TUR-7: +5 site (antibot.md §6-5) ----
    ("rebrowser", "https://bot-detector.rebrowser.net/", 15, None),
    # TUR-8: doğrudan IP sayfaları — anti-crawler interstitial'i gerçek
    # tarayıcıda JS ile kendiliğinden geçer; verdict SUNUCU TARAFINDAN
    # render edilir (düğme tıklama + iç metin bekleme kuyruğu ÖLDÜ).
    ("cleantalk", "https://cleantalk.org/blacklists/{ip}", 16, None),
    ("fpscan", "https://fingerprint-scan.com/", 15, None),
    ("devbrowser", "https://deviceandbrowserinfo.com/are_you_a_bot", 15, None),
    ("scamalytics", "https://scamalytics.com/ip/{ip}", 12, None),
]


def log(msg):
    print(f"[{datetime.datetime.now().strftime('%H:%M:%S')}] {msg}", flush=True)


# --------------------------------------------------------------------------
# Ayrıştırıcılar — kırılırsa ham gövdeye düşer (aracın ölmemesi şart)
# --------------------------------------------------------------------------

def parse_sannysoft(body):
    out = []
    for line in re.split(r"[\n\r]+", re.sub(r"<[^>]+>", "\n", body)):
        s = line.strip()
        if 3 < len(s) < 60:
            out.append(s)
    keys = ["WebDriver", "Chrome", "Permissions", "Plugins", "Languages",
            "WebGL", "Broken Image", "cdp", "Advanced", "Lambda", "Notification",
            "Headless", "Detect", "Popup", "PHANTOM"]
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
    # TUR-8: FP ID + headless/stealth yüzde blokları (iç metin parçaları)
    m = re.search(r"FP ID:\s*([0-9a-f]{32,64})", body)
    if m:
        res["fp_id"] = m.group(1)
    m = re.search(r"(\d+)%\s*headless", body, re.I)
    if m:
        res["headless_pct"] = m.group(1)
    m = re.search(r"(\d+)%\s*stealth", body, re.I)
    if m:
        res["stealth_pct"] = m.group(1)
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
    # TUR-8: browserleaks UNMASKED satırlarının başındaki '!' ikonu TÜM
    # tarayıcılarda çıkan standart UI işareti (default.js: ico(3) tip
    # göstergesi) — sızıntı değil. Ayrıştırmadan önce temizlenir.
    body = re.sub(r"[\n\s]![\n\s]", "\n", body)
    res = {}
    for k in ["Unmasked Vendor", "Unmasked Renderer", "Max Texture Size",
              "Version", "Shading Language", "Supported Extensions"]:
        m = re.search(k + r"[:\s]+([^\n<]{1,120})", body)
        if m:
            res[k] = m.group(1).strip().lstrip("!?✔✖").strip()
    return res


def parse_fingerprint(body):
    """TUR-8: FingerprintJS açık kaynak demosu — visitorId 32 hex DOM'da."""
    m = re.search(r"\b([0-9a-f]{32})\b", body)
    if m:
        return {"visitorId": m.group(1)}
    m = re.search(r"\b([0-9a-f]{20})\b", body)   # eski playground formatı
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


# ---- TUR-7 yeni ayrıştırıcılar -------------------------------------------

def parse_rebrowser(body):
    """rebrowser-bot-detector: görev tıklaması ister; 'not a bot' / hata metni."""
    flat = " ".join(body.lower().split())
    res = {}
    for kw in ["not a bot", "is a bot", "bot detected", "automation",
               "webdriver", "error"]:
        i = flat.find(kw)
        if i >= 0:
            res.setdefault("hits", []).append(
                flat[max(0, i - 30):i + 50].strip()[:80])
    if "not a bot" in flat:
        res["verdict"] = "not a bot"
    return res or {"note": "gövde ayrıştırılamadı (etkileşim gerekebilir)"}


def parse_cleantalk(body):
    """TUR-8: doğrudan /blacklists/<ip> — verdict sunucuda render edilir.
    Eski 'düğme tıkla + spam activity bekle' akışı DB İSTATİSTİK metnini
    (genel sayfa tanıtımı) yanlış-pozitif YAKALIYORDU (tur-8 kanıtı)."""
    flat = " ".join(body.lower().split())
    res = {}
    m = re.search(r"ip address ([0-9a-f.:]{7,45})", flat)
    if m:
        res["ip"] = m.group(1)
    # yalnız KESİN kalıplar (genel DB istatistikleriyle karışmaz):
    if re.search(r"not in (the |our )?list", flat):
        res["verdict"] = "karalistede değil"
    elif re.search(r"\bblacklisted\b", flat) and \
            "blacklisted_text" not in flat:
        res["verdict"] = "karalistede"
    elif re.search(r"was found in (the |our )?(blacklist|database)", flat):
        res["verdict"] = "karalistede"
    return res


def parse_fpscan(body):
    """fingerprint-scan.com: 'Bot score | N | /100 | Looks like a bot' +
    kategori skorları (Hardware/OS, Browser, Network/proxy)."""
    flat = " ".join(body.split())
    res = {}
    m = re.search(r"Bot score\s+(\d+)\s*/\s*100", flat)
    if m:
        res["bot_score"] = int(m.group(1))
    res["looks_like_bot"] = "looks like a bot" in flat.lower()
    for cat, key in [("Hardware / OS", "hardware_os"),
                     ("Browser", "browser_pts"),
                     ("Network / proxy", "network_proxy")]:
        m = re.search(re.escape(cat) + r"\s*\+(\d+)\s*(\w+)", flat)
        if m:
            res[key] = {"points": int(m.group(1)), "level": m.group(2)}
    # sunucu tarafı proxy tespiti
    m = re.search(r"Live proxy activity\s*(True|False)", flat)
    if m:
        res["live_proxy"] = m.group(1) == "True"
    m = re.search(r"Recent proxy activity\s*([^A-Z]{3,60}?)\s*Live", flat)
    if m:
        res["recent_proxy"] = m.group(1).strip()[:60]
    return res


def parse_devbrowser(body):
    """deviceandbrowserinfo.com/are_you_a_bot: bot tespit sonucu."""
    flat = " ".join(body.lower().split())
    res = {}
    for kw in ["you are not a bot", "not a bot", "you are a bot",
               "automation detected", "webdriver", "headless", "bot"]:
        i = flat.find(kw)
        if i >= 0:
            res.setdefault("hits", []).append(
                flat[max(0, i - 40):i + 60].strip()[:90])
    if "not a bot" in flat:
        res["verdict"] = "not a bot"
    elif "you are a bot" in flat:
        res["verdict"] = "bot"
    return res


def parse_scamalytics(body):
    """TUR-8: doğrudan /ip/<ip> — 'Fraud Score: N' sunucuda render."""
    flat = " ".join(body.lower().split())
    res = {}
    m = re.search(r"fraud score:\s*(\d+)", flat)
    if m:
        res["fraud_score"] = int(m.group(1))
    m = re.search(r"risk(?: level)?:?\s*(low|moderate|high|very high)", flat)
    if m:
        res["risk"] = m.group(1)
    for kw in ["operating system", "browser", "country"]:
        m = re.search(kw + r"[:\s]+([^\n<]{2,60})", flat)
        if m:
            res[kw] = m.group(1).strip()
    return res


PARSERS = {
    "sannysoft": parse_sannysoft, "iphey": parse_iphey,
    "pixelscan": parse_pixelscan, "creepjs": parse_creepjs,
    "bleaks_js": parse_bleaks_js, "bleaks_webgl": parse_bleaks_webgl,
    "fingerprint": parse_fingerprint, "eff_cyt": parse_eff,
    "rebrowser": parse_rebrowser, "cleantalk": parse_cleantalk,
    "fpscan": parse_fpscan, "devbrowser": parse_devbrowser,
    "scamalytics": parse_scamalytics,
}


# --------------------------------------------------------------------------
# TUR-7: VERDICT + TEŞHİS (wafprobe tarzı "hangi sinyal yakalandı")
# --------------------------------------------------------------------------

def verdict_of(key, parsed, body):
    """True=geçti, False=yakalandı, None=bilinmiyor (bilgi sitesi)."""
    b = body or ""
    flat = " ".join(b.lower().split())
    if key == "sannysoft":
        # TUR-8: '(failed)' + PHANTOM_* 'FAIL' blokları — sannysoft tur-7'de
        # PHANTOM_WINDOW_HEIGHT FAIL'i tablo ayrıştırıcısında görünüyordu
        # ama verdict'e taşınmıyordu (yalnız '(failed)' bakılıyordu).
        fails = [s for s in parsed.get("table", [])
                 if ("(failed)" in s or s.endswith("failed")
                     or re.search(r"\bFAIL\b", s))]
        return {"pass": len(fails) == 0, "signals": fails}
    if key == "iphey":
        v = parsed.get("verdict")
        return {"pass": v == "reliable",
                "signals": (parsed.get("inconsistent_signals")
                             or ([v] if v not in ("reliable", None) else []))}
    if key == "pixelscan":
        sig = []
        for kw in ["masking detected", "inconsistent", "proxy detected",
                   "spoofed", "automation detected"]:
            if kw in flat:
                sig.append(kw)
        hard = any(kw in flat for kw in
                   ["automation detected", "bot detected", "you are a bot"])
        return {"pass": (not hard) if flat else None, "signals": sig}
    if key == "creepjs":
        # TUR-8: headless/stealth yüzdesi + lies → verdict'e gerçek veri
        sig = []
        for k in ["fp_id", "headless_pct", "stealth_pct", "lies", "trust"]:
            if k in parsed:
                sig.append(f"{k}={parsed[k]}")
        hl = int(parsed.get("headless_pct", 0) or 0)
        return {"pass": (hl < 40) if "headless_pct" in parsed else None,
                "signals": sig}
    if key == "bleaks_webgl":
        r = parsed.get("Unmasked Renderer", "")
        bad = [w for w in ["llvmpipe", "swiftshader", "swrast", "mesa",
                           "software"] if w in r.lower()]
        return {"pass": (not bad) if r else None,
                "signals": [f"renderer={r[:60]}"] + bad}
    if key == "bleaks_js":
        return {"pass": None, "signals": []}
    if key == "fingerprint":
        vid = parsed.get("visitorId")
        return {"pass": (vid is not None) if vid else None,
                "signals": [f"visitorId={vid}"] if vid else ["visitorId yok"]}
    if key == "eff_cyt":
        v = parsed.get("verdict", "")
        return {"pass": None, "signals": [v] if v else []}
    if key == "rebrowser":
        v = parsed.get("verdict")
        sig = [h for h in parsed.get("hits", [])
               if any(w in h.lower() for w in ("bot", "error", "webdriver"))]
        return {"pass": (v == "not a bot") if v else None, "signals": sig[:4]}
    if key == "cleantalk":
        v = parsed.get("verdict")
        if v == "karalistede değil":
            return {"pass": True, "signals": [v]}
        if v == "karalistede":
            return {"pass": False, "signals": [v]}
        return {"pass": None,
                "signals": ["sonuç render olmadı — ekran görüntüsüne bak"]}
    if key == "fpscan":
        bs = parsed.get("bot_score")
        if bs is None:
            return {"pass": None, "signals": []}
        sig = [f"bot_score={bs}",
               f"looks_like_bot={parsed.get('looks_like_bot')}"]
        for cat in ["hardware_os", "browser_pts", "network_proxy"]:
            if cat in parsed:
                sig.append(f"{cat}=+{parsed[cat]['points']}({parsed[cat]['level']})")
        return {"pass": bs < 30 and not parsed.get("looks_like_bot"),
                "signals": sig}
    if key == "devbrowser":
        v = parsed.get("verdict")
        if v is None:
            return {"pass": None,
                    "signals": parsed.get("hits", [])[:2]}
        return {"pass": v == "not a bot", "signals": [v] + parsed.get("hits", [])[:2]}
    if key == "scamalytics":
        fs = parsed.get("fraud_score")
        risk = parsed.get("risk", "")
        ok = fs is not None and (fs < 25 or risk == "low")
        return {"pass": ok if fs is not None else None,
                "signals": ([f"fraud_score={fs}", f"risk={risk}"]
                            if fs is not None else [])}
    return {"pass": None, "signals": []}


# --------------------------------------------------------------------------
# Motor uyumluluğu: nodriver (page=None) → tab adaptörü
# --------------------------------------------------------------------------

def body_of(sess):
    try:
        if getattr(sess, "page", None) is not None:
            return sess.page.evaluate("() => document.body.innerText") or ""
        return sess.loop.run_until_complete(
            sess.tab.evaluate("document.body.innerText")) or ""
    except Exception:
        return ""


def shot_of(sess, path):
    try:
        if getattr(sess, "page", None) is not None:
            sess.page.screenshot(path=path, full_page=True)
            return True
        sess.loop.run_until_complete(sess.tab.save_screenshot(path))
        return True
    except Exception:
        return False


# --------------------------------------------------------------------------
# Ana koşu
# --------------------------------------------------------------------------

def do_action(sess, action, wait):
    """Site içi etkileşim: düğme tıkla, sonra bekle (cleantalk 'trigger',
    scamalytics 'agree' çerez düğmesi)."""
    if not action:
        return
    try:
        if getattr(sess, "page", None) is not None:
            page = sess.page
            for sel, text in [("button", action), ("a", action),
                              ("[role=button]", action)]:
                try:
                    for el in page.query_selector_all(sel):
                        t = (el.inner_text() or "").strip().lower()
                        if text in t:
                            el.click()
                            log(f"    eylem: '{text}' tıklandı")
                            time.sleep(min(wait, 8))
                            return
                except Exception:
                    continue
        else:
            js = (f"[...document.querySelectorAll('button,a')]."
                  f"find(e=>(e.innerText||'').toLowerCase().includes('{action}'))")
            found = sess.loop.run_until_complete(sess.tab.evaluate(js))
            if found:
                sess.loop.run_until_complete(sess.tab.evaluate(
                    f"[...document.querySelectorAll('button,a')]."
                    f"find(e=>(e.innerText||'').toLowerCase().includes('{action}')).click()"))
                log(f"    eylem: '{action}' tıklandı (nodriver)")
                time.sleep(min(wait, 8))
    except Exception as e:
        log(f"    eylem hatası: {type(e).__name__}: {e}")


def _exit_ip(proxy):
    """TUR-8: çıkış IP'si (ipwho.is; proxy destekli) — scamalytics/cleantalk
    doğrudan IP sayfaları için."""
    import urllib.request
    from stealth_browser import parse_proxy
    url = "https://ipwho.is/?fields=ip"
    try:
        if not proxy:
            req = urllib.request.Request(url, headers={"User-Agent": "curl/8"})
            with urllib.request.urlopen(req, timeout=12) as r:
                return (json.loads(r.read().decode()) or {}).get("ip")
        host, port, ptype = parse_proxy(proxy)
        if ptype.startswith("socks"):
            return (json.loads(sb.socks5_fetch(url, proxy)) or {}).get("ip")
        ph = urllib.request.ProxyHandler({"http": proxy, "https": proxy})
        opener = urllib.request.build_opener(ph)
        req = urllib.request.Request(url, headers={"User-Agent": "curl/8"})
        with opener.open(req, timeout=12) as r:
            return (json.loads(r.read().decode()) or {}).get("ip")
    except Exception:
        return None


def audit(engine_name, vpn, outdir, settle=None):
    os.makedirs(outdir, exist_ok=True)
    proxy = sc.VPNS.get(vpn, vpn) if vpn else None
    tag = f"{engine_name}_{vpn or 'none'}"
    eng = sc.resolve_engine(engine_name)
    report = {"engine": engine_name, "vpn": vpn,
              "ts": datetime.datetime.now().isoformat(), "sites": {}}
    sess = eng(proxy, "windows")
    # TUR-8: dinamik IP sayfaları için çıkış IP'si (bir kez)
    eip = _exit_ip(proxy) if proxy else None
    log(f"çıkış IP: {eip}")
    try:
        for key, url, wait, action in SITES:
            if "{ip}" in url:
                if not eip:
                    report["sites"][key] = {
                        "url": url, "error": "çıkış IP alınamadı",
                        "verdict": {"pass": None, "signals": ["ip_yok"]}}
                    continue
                url = url.replace("{ip}", eip)
            if settle is not None:
                wait = settle
            try:
                log(f"{key}: {url}")
                sess.goto(url, settle=0)
                for _ in range(wait):
                    time.sleep(1)
                do_action(sess, action, wait)
                body = body_of(sess)
                # TUR-8: CleanTalk anti-crawler interstitial — JS çalışıp
                # kendiliğinden reload edene kadar bekle
                if key == "cleantalk" and \
                        "anti-crawler is checking" in body.lower():
                    log("    cleantalk anti-crawler — JS geçişi bekleniyor")
                    time.sleep(12)
                    body = body_of(sess)
                shot = os.path.join(outdir, f"{tag}_{key}.png")
                if not shot_of(sess, shot):
                    shot = None
                parsed = {}
                if key in PARSERS and body:
                    try:
                        parsed = PARSERS[key](body)
                    except Exception as e:
                        parsed = {"parse_err": str(e)[:120]}
                verdict = verdict_of(key, parsed, body)
                report["sites"][key] = {
                    "url": url, "parsed": parsed, "verdict": verdict,
                    "body": body[:20000], "shot": shot,
                }
                log(f"  → {json.dumps(parsed, ensure_ascii=False)[:140]}")
                log(f"    verdict: {verdict}")
            except Exception as e:
                report["sites"][key] = {"url": url,
                                        "error": f"{type(e).__name__}: {e}",
                                        "verdict": {"pass": None, "signals": ["site_error"]}}
                log(f"  HATA: {e}")
    finally:
        sess.close()

    # ---- bypass skoru + teşhis ----
    passed = sum(1 for s in report["sites"].values()
                 if s.get("verdict", {}).get("pass") is True)
    known = sum(1 for s in report["sites"].values()
                if s.get("verdict", {}).get("pass") is not None)
    report["bypass"] = {
        "passed": passed, "known": known,
        "rate": round(passed / known, 3) if known else None,
        "total_sites": len(SITES)}
    diag = {}
    for k, s in report["sites"].items():
        sig = s.get("verdict", {}).get("signals") or []
        if s.get("verdict", {}).get("pass") is False or sig:
            diag[k] = sig
    report["diagnosis"] = diag

    path = os.path.join(outdir, f"godmode_audit_{tag}.json")
    with open(path, "w") as f:
        f.write(json.dumps(report, ensure_ascii=False, indent=1))
    log(f"rapor → {path}")

    print("\n" + "=" * 74)
    print(f" GOD MODE DENETİMİ v2 — {engine_name} + {vpn} "
          f"(13 site)")
    print("=" * 74)
    for k in report["sites"]:
        v = report["sites"][k].get("verdict", {})
        mark = {"True": "PASS", "False": "FAIL"}.get(str(v.get("pass")), " ·  ")
        print(f"  {mark}  {k:12s} {', '.join(v.get('signals') or [])[:60]}")
    b = report["bypass"]
    print(f"\n  BYPASS ORANI: {b['passed']}/{b['known']} "
          f"({b['rate']*100 if b['rate'] is not None else '?'}%) "
          f"— {b['total_sites']} siteden {b['known']}'i kesin verdictli")
    return report


def main():
    ap = argparse.ArgumentParser(prog="godmode_audit.py")
    ap.add_argument("--engine", default="patchright-god")
    ap.add_argument("--vpn", default="opera")
    ap.add_argument("--outdir", default="evidence/godmode_audit")
    ap.add_argument("--settle", type=int, default=None,
                    help="tüm sitelerde sabit bekleme (hızlı tarama)")
    args = ap.parse_args()
    audit(args.engine, args.vpn, args.outdir, args.settle)


if __name__ == "__main__":
    main()
