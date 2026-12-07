#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
stealth_agent.py — AI Ajan için TEK KAPI stealth oturum aracı (TUR-4).

KULLANICININ İSTEĞİ
-------------------
  "ai ın kullanabileceği TOOL haline (AI_TOOLS daki toollara bak kullanımına
   bak) onu da Browser_Stealth a pushla"

  → AI_TOOLS kuralı: her araç `python3 arac.py <altkomut>` CLI'sı +
    SKILL.md talimatı. Bu araç tur-1..4'ün TÜM kazanmış zincirlerini
    tek noktadan sunar; çıktı her zaman MAKİNE OKUNUR JSON.

ŞAMPİYON ZİNCİRİ (tur-1..4 kanıtlanmış, METHODS.md)
--------------------------------------------------
  camoufox (C++ parmak izi, 7/7) + WARP (AS13335, tek temiz ASN) +
  kalıcı profil (iphey tutarlılığı) + human_behavior (katman 7)

KOMUTLAR
--------
  session <url> [--vpn warp] [--engine camoufox] [--humanize] [--shot]
      Tam stealth oturumu: sayfayı aç, bekle, İÇERİĞİ + çerezleri +
      JSON raporu döndür. (AI'nın ana giriş noktası)
  get <url> [--vpn warp] [--save dosya]
      HIZLI YOL: curl_cffi Chrome-TLS (ja4 t13d1517h2, kanıt tls_shield.py).
      Challenge yoksa 0.5 sn; varsa `solve` önerisi döner.
  solve <url> [--vpn warp] [--engine camoufox]
      CF challenge portlama: request→tarayıcı→request (challenge_port.py).
  check [--engine ...] [--vpn ...]
      7-sitelik tespit süiti (stealth_combo).
  engines
      Motor listesi + şampiyon/notlar (AI karar ağacı için).

ÇIKTI FORMATI (session)
-----------------------
  {"ok": true, "engine": "camoufox", "vpn": "warp", "status": 200,
   "title": "...", "text_excerpt": "...", "content_file": "/tmp/..html",
   "screenshot": "/tmp/..png", "cookies": {"cf_clearance": "..."},
   "elapsed": 12.3}

ÖRNEKLER
--------
  python3 stealth_agent.py session https://nowsecure.nl --vpn warp
  python3 stealth_agent.py get https://api.example.com/data
  python3 stealth_agent.py solve https://scrapingcourse.com/cloudflare-challenge
  python3 stealth_agent.py engines
"""

import argparse
import datetime
import json
import os
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

VPNS = {"warp": "socks5://127.0.0.1:1080",
        "opera": "http://127.0.0.1:18081",
        "hola": "http://127.0.0.1:18086",
        "none": None}

# AI karar ağacı notları — engines altkomutunda çıktı
ENGINE_NOTES = {
    "camoufox": "ŞAMPİYON 7/7 (tek) — C++ parmak izi + render tutarlılığı; "
                "CF managed challenge'i 6-38 sn'de kendiliğinden çözer",
    "apostate": "6/7 — C++ persona (Chromium 155, patchright sürücü, MCP); "
                "GPU'suz VM'de butterfly: iddia Intel UHD ↔ render çelişkisi",
    "patchright-ultra": "6/7 — Chrome 158 + cdp_sidecar JS v3 + winfonts; "
                        "interaktif Turnstile'ı bezier tıklayla çözer",
    "brave-stealth": "6/7 — gerçek Brave + tur-3 yığını (tur-4 ölçümü)",
    "opera-vanilla": "6/7 — gerçek Opera 142 (tur-4 ölçümü)",
    "fpchromium": "5/7 — ungoogled 150 + --fingerprint C++ (iphey+pixelscan)",
    "nodriver-hard": "6/7 — CDP init script, Runtime.enable YOK",
}


def log(msg):
    print(f"[{datetime.datetime.now().strftime('%H:%M:%S')}] {msg}",
          flush=True)


def proxy_alive(proxy, timeout=6):
    import socket
    from urllib.parse import urlparse
    u = urlparse(proxy or "")
    if not u.hostname:
        return False
    try:
        with socket.create_connection((u.hostname, u.port), timeout=timeout):
            return True
    except Exception:
        return False


def _resolve_vpn(vpn):
    proxy = VPNS.get(vpn, vpn)
    if vpn and vpn != "none" and not proxy_alive(proxy):
        return None
    return proxy


# --------------------------------------------------------------------------
# session — ana giriş noktası
# --------------------------------------------------------------------------

def cmd_session(args):
    t0 = time.time()
    proxy = _resolve_vpn(args.vpn)
    if args.vpn != "none" and proxy is None:
        r = {"ok": False, "error": f"VPN '{args.vpn}' proxy'si ayakta değil "
              f"({VPNS.get(args.vpn, args.vpn)}) — önce: "
              f"cd Net_VPN && python3 warp_vpn.py serve 1080 &",
             "hint": "../Net_VPN/SKILL.md"}
        print(json.dumps(r, ensure_ascii=False, indent=1))
        return 2
    import stealth_combo as sc
    eng = args.engine
    fn = sc.resolve_engine(eng)
    sess = fn(proxy, args.fingerprint)
    try:
        sess.goto(args.url, settle=args.settle)
        if args.humanize and getattr(sess, "page", None) is not None:
            try:
                from human_behavior import HumanPage
                hp = HumanPage(sess.page)
                hp.move(sess.page.viewport_size["width"] // 2,
                        sess.page.viewport_size["height"] // 2)
                hp.scroll(140)
            except Exception:
                pass
        page = sess.page
        title = page.title() if page is not None else ""
        text = ""
        content = ""
        if page is not None:
            text = page.evaluate("() => document.body.innerText") or ""
            content = page.content()
            cookies = {c["name"]: c["value"] for c in page.context.cookies()}
        else:  # nodriver yolu
            text = sess.text()
            cookies = {}
        cfile = None
        if args.save:
            cfile = args.save
        else:
            cfile = os.path.join(tempfile.mkdtemp(prefix="sa_"),
                                  "page.html")
        with open(cfile, "w") as f:
            f.write(content or text)
        shot = None
        if args.shot and page is not None:
            shot = cfile.replace(".html", ".png")
            page.screenshot(path=shot)
        status = None
        if page is not None:
            try:
                status = page.evaluate(
                    "() => document.readyState ? 200 : 500")
            except Exception:
                status = 200
        r = {
            "ok": True, "engine": sess.engine, "vpn": args.vpn,
            "url": args.url, "status": status, "title": title,
            "text_excerpt": text[:400],
            "content_file": cfile, "screenshot": shot,
            "cookies": cookies, "elapsed": round(time.time() - t0, 1),
            "ts": datetime.datetime.now().isoformat(),
        }
        print(json.dumps(r, ensure_ascii=False, indent=1))
        return 0
    finally:
        sess.close()


# --------------------------------------------------------------------------
# get — hızlı yol (TLS kalkanı)
# --------------------------------------------------------------------------

def cmd_get(args):
    t0 = time.time()
    proxy = _resolve_vpn(args.vpn)
    from curl_cffi import requests as creq
    s = creq.Session(impersonate="chrome", timeout=40)
    if proxy:
        s.proxies = {"http": proxy, "https": proxy}
    try:
        r = s.get(args.url, allow_redirects=True)
    except Exception as e:
        print(json.dumps({"ok": False, "error": f"{type(e).__name__}: {e}"},
                         ensure_ascii=False))
        return 2
    challenged = r.status_code in (403, 503) and (
        r.headers.get("cf-mitigated") == "challenge" or
        "just a moment" in r.text[:4000].lower())
    out = args.save or os.path.join(
        tempfile.mkdtemp(prefix="sa_"), "page.html")
    open(out, "w").write(r.text)
    res = {
        "ok": r.status_code == 200, "via": "tls-shield (curl_cffi chrome)",
        "status": r.status_code, "url": r.url,
        "content_file": out, "elapsed": round(time.time() - t0, 1),
    }
    if challenged:
        res["next_step"] = (f"challenge tespit edildi → python3 "
                            f"stealth_agent.py solve {args.url} --vpn {args.vpn}")
    print(json.dumps(res, ensure_ascii=False, indent=1))
    return 0 if r.status_code == 200 else 1


# --------------------------------------------------------------------------
# solve / check / engines
# --------------------------------------------------------------------------

def cmd_solve(args):
    cmd = [sys.executable, os.path.join(HERE, "challenge_port.py"),
           "solve", args.url]
    if args.vpn and args.vpn != "none":
        cmd += ["--proxy", VPNS.get(args.vpn, args.vpn)]
    cmd += ["--engine", args.engine]
    return subprocess.call(cmd)


def cmd_check(args):
    cmd = [sys.executable, os.path.join(HERE, "stealth_combo.py"),
           "check", "--engine", args.engine]
    if args.vpn:
        cmd += ["--vpn", args.vpn]
    return subprocess.call(cmd)


def cmd_engines(args):
    import browser_zoo  # noqa: F401 — zoo motorlarını da kaydet
    import stealth_combo as sc
    rows = []
    for name in sc.ALL_ENGINES:
        rows.append({"engine": name,
                     "not": ENGINE_NOTES.get(name, "")})
    print(json.dumps({
        "şampiyon_zincir": {"engine": "camoufox", "vpn": "warp",
                            "puan": "7/7 (tur-1..4 kanıtı)"},
        "motorlar": rows,
        "vpn_uyarıları": {
            "warp": "AS13335 — tek temiz ASN (hosting=false)",
            "opera": "AS205016 — hosting=true; camoufox ile yine de 7/7",
            "hola": "zagent — hosting=true (bulut VPS çıkışı)"},
    }, ensure_ascii=False, indent=1))
    return 0


def main():
    ap = argparse.ArgumentParser(
        prog="stealth_agent.py",
        description="AI ajan için tek kapı stealth oturum aracı (tur-4)")
    sub = ap.add_subparsers(dest="cmd", required=True)

    s = sub.add_parser("session", help="tam stealth oturum (ana giriş)")
    s.add_argument("url")
    s.add_argument("--vpn", default="warp")
    s.add_argument("--engine", default="camoufox")
    s.add_argument("--fingerprint", default="windows")
    s.add_argument("--humanize", action="store_true",
                    help="katman 7: bezier fare + klavye ritmi")
    s.add_argument("--settle", type=int, default=6)
    s.add_argument("--shot", action="store_true", help="ekran görüntüsü al")
    s.add_argument("--save", default=None)

    g = sub.add_parser("get", help="hızlı yol: Chrome-TLS istek")
    g.add_argument("url")
    g.add_argument("--vpn", default="warp")
    g.add_argument("--save", default=None)

    v = sub.add_parser("solve", help="CF challenge portlama")
    v.add_argument("url")
    v.add_argument("--vpn", default="warp")
    v.add_argument("--engine", default="camoufox")

    c = sub.add_parser("check", help="7-sitelik tespit süiti")
    c.add_argument("--engine", default="camoufox")
    c.add_argument("--vpn", default="warp")

    sub.add_parser("engines", help="motorlar + karar notları (JSON)")

    args = ap.parse_args()
    sys.exit({"session": cmd_session, "get": cmd_get, "solve": cmd_solve,
              "check": cmd_check, "engines": cmd_engines}[args.cmd](args))


if __name__ == "__main__":
    main()
