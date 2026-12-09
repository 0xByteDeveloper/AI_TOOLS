#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
godmode_stack.py — TEK YUMRUK: tüm katmanları TEK komutta birleştiren orkestratör.

KULLANICININ TARİFİ (tur-10): "geken fingerprint, free vpn, ip sızdıran
şeyleri tek yumrukta deviren ... Konum, browser dili, head, user agent — ne
kadar bilgi çekiyorlarsa herşeyi kontrol edebildiğimiz yönetebildiğimiz yapı.
Browserli şekilde de, browsersiz şekilde de."

TEK YUMRUK NEDİR?
-----------------
Elimizdeki 31 çalışan aracın TÜMÜNÜ tek komutta zincirleyen üst katman:

  zincir (WARP/Opera/Hola — otomatik açılır)
    → win_fonts + fakegpu (C++ font/GPU personası — chrome_guard_env içinde)
    → webrtc_shield (DLL/eklenti) + SCREENLOCK geometri + API_SURFACE
    → stealth_js_v5 (ana=worker hizalı) + cdp_sidecar (runImmediately)
    → human_behavior (WindMouse bezier) + tls_shield (JA4 Chrome)
    → motor: 25+ başlatıcı TEK imzayla: (proxy, fp_mode, headed, locale, tz)

KONTROL YÜZEYİ (persona) — her vektör yönetilebilir:
  chain      : warp | opera | hola | none          (IP/ASN katmanı)
  fp_mode    : windows | mac | ...                 (UA ailesi + UA-CH + donanım)
  headed     : true (Xvfb'li gerçek görünüm) / false (headless)
  locale     : tr-TR, en-US, ...                   (dil + Accept-Language)
  tz         : Europe/Istanbul, ...                (konum saat-dilimi sinyali)
  seed       : sabit sayı → DETERMİNİSTİK parmak izi (aynı ajan = aynı PC)
  profile    : kalıcı profil dizini ("returning device" tutarlılığı)
  humanize   : true → insan faresi/klavye (WindMouse bezier)
  webrtc     : shield (DLL+eklenti) | ext | off    (IP sızıntı katmanı)
  gpu        : lvp (fakegpu_layer+vk v4) | off     (llvmpipe maskesi)
  impersonate: chrome131 / firefox135 ... (browserless TLS JA4'ü)

KULLANIM
--------
  # 1) TARAYICILI — tek komut = zincir + font + GPU + WebRTC + JS + motor
  python3 godmode_stack.py launch --engine camoufox --chain warp \\
      --persona persona.json --url https://www.facebook.com/ --humanize

  # 2) TARAYICISIZ — istek hızı (CF korumalı sitelere bile):
  python3 godmode_stack.py request https://chatgpt.com --chain opera

  # 3) CF SAVAŞ MATRİSİ — motor × zincir × canlı CF hedefleri:
  python3 godmode_stack.py cfmatrix --engines camoufox,ungoogled-god \\
      --chains warp,opera --sites nowsecure,scrapingcourse

  # 4) durum / kontrol yüzeyi:
  python3 godmode_stack.py status
  python3 godmode_stack.py manifest

PERSONA JSON ÖRNEĞİ (persona.json):
  {"chain": "warp", "fp_mode": "windows", "locale": "en-US",
   "tz": "America/New_York", "headed": true, "humanize": true, "seed": 42}
"""

import argparse
import json
import os
import socket
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
NET_VPN = os.path.abspath(os.path.join(HERE, "..", "Net_VPN"))
LOG_DIR = "/tmp/godmode_chains"
EVID_DIR = os.path.join(HERE, "evidence", "cf_matrix")

# ==========================================================================
# 1) ZİNCİR KAYDI — free VPN katmanı (tek yumruğun yumruk bileği)
# ==========================================================================

CHAINS = {
    "warp": {
        "proxy": "socks5h://127.0.0.1:1080",
        "host": "127.0.0.1", "port": 1080,
        "cmd": [sys.executable, "warp_vpn.py", "serve", "1080"],
        "note": "Cloudflare WARP — AS13335, hosting=false (EN TEMİZ ASN)",
    },
    "opera": {
        "proxy": "http://127.0.0.1:18081",
        "host": "127.0.0.1", "port": 18081,
        "cmd": [sys.executable, "opera_vpn.py", "serve", "18081", "EU",
                "--bind", "127.0.0.1"],
        "note": "Opera VPN — EU çıkışı (77.111.x, TUR-9 kayıtlı)",
    },
    "hola": {
        "proxy": "http://127.0.0.1:18086",
        "host": "127.0.0.1", "port": 18086,
        "cmd": [sys.executable, "hola_vpn.py", "serve", "--bind", "127.0.0.1:18086"],
        "note": "Hola zagent — US çıkışı (DigitalOcean ASN)",
    },
    "none": {"proxy": None, "host": None, "port": None, "cmd": None,
             "note": "zincirsiz — datacenter IP ile (test için)"},
}


def chain_up(name):
    """Zincir portu açık mı? (TCP el sıkışması yeterli sinyal)"""
    ch = CHAINS.get(name)
    if not ch or not ch.get("port"):
        return True     # 'none' hep 'up'
    try:
        with socket.create_connection((ch["host"], ch["port"]), timeout=3):
            return True
    except OSError:
        return False


def chain_start(name, wait=25):
    """Zinciri arka planda başlat + sağlıklı olana dek bekle."""
    ch = CHAINS[name]
    os.makedirs(LOG_DIR, exist_ok=True)
    log = os.path.join(LOG_DIR, f"{name}.log")
    proc = subprocess.Popen(ch["cmd"], cwd=NET_VPN, stdout=open(log, "a"),
                            stderr=subprocess.STDOUT,
                            start_new_session=True)
    for _ in range(wait * 2):
        if chain_up(name):
            return True, proc.pid
        time.sleep(0.5)
    return False, proc.pid


def chain_ensure(name):
    """Zincir ayaktaysa dokunma; değilse başlat. (pid, up) döner."""
    if chain_up(name):
        return None, True
    ok, pid = chain_start(name)
    return pid, ok


# ==========================================================================
# 2) MOTOR KAYDI — 25+ başlatıcı, TEK imza: (proxy, fp_mode, headed, locale, tz)
# ==========================================================================

_ENGINE_CACHE = {}


def engine_registry():
    """Tüm motorları tembel import ile tek sözlükte toplar."""
    if _ENGINE_CACHE:
        return _ENGINE_CACHE
    reg = {}
    import stealth_combo as sc
    reg.update(sc.ALL_ENGINES)                      # playwright-stealth, patchright-hard/ultra,
                                                    # nodriver-hard + baz: camoufox, chrome, patchright, nodriver, playwright
    import lvp_persona as lvp
    reg["patchright-lvp"] = lvp.launch_patchright_lvp
    reg["patchright-god"] = lvp.launch_patchright_god
    reg["nodriver-god"] = lvp.launch_nodriver_god
    import browser_zoo as bz
    for n in ("brave-vanilla", "brave-stealth", "opera-vanilla", "opera-stealth",
              "firefox-vanilla", "fpchromium", "apostate"):
        fn = getattr(bz, f"launch_{n.replace('-', '_')}", None)
        if fn:
            reg[n] = fn
    import tur9_zoo as t9
    for n in ("ungoogled_god", "rebrowser_hard", "sbase_uc", "shard_god",
              "mullvad", "invisible_fox"):
        fn = getattr(t9, f"launch_{n}", None)
        if fn:
            reg[n.replace("_", "-")] = fn
    _ENGINE_CACHE.update(reg)
    return reg


def pick_engine(name):
    reg = engine_registry()
    if name not in reg:
        sys.exit(f"bilinmeyen motor: {name} (var: {', '.join(sorted(reg))})")
    return reg[name]


# ==========================================================================
# 3) PERSONA — kontrol yüzeyi (her vektör tek yerden)
# ==========================================================================

PERSONA_KEYS = {
    "chain":       "warp | opera | hola | none — IP/ASN katmanı",
    "fp_mode":     "windows | mac | linux — UA ailesi + UA-CH + donanım",
    "headed":      "true/false — Xvfb'li gerçek görünüm mü headless mı",
    "locale":      "tr-TR, en-US... — dil, Accept-Language, navigator.languages",
    "tz":          "Europe/Istanbul... — saat dilimi (konum sinyali)",
    "humanize":    "true/false — WindMouse bezier insan faresi",
    "seed":        "sabit sayı — deterministik parmak izi (aynı ajan=aynı PC)",
    "profile":     "kalıcı profil dizini — returning-device tutarlılığı",
    "impersonate": "chrome131/firefox135 — browserless TLS JA4 şahsiyeti",
    "url":         "launch sonrası gidilecek adres",
    "solve":       "true/false — CF Turnstile bezier tıklayıcı",
    "settle":      "sayfa yerleşme süresi (sn)",
}

DEFAULT_PERSONA = {
    "chain": "warp", "fp_mode": "windows", "headed": True,
    "locale": None, "tz": None, "humanize": True, "seed": None,
    "profile": None, "impersonate": None, "url": None,
    "solve": True, "settle": 6,
}


def load_persona(path, sets):
    p = dict(DEFAULT_PERSONA)
    if path:
        p.update(json.load(open(path, encoding="utf-8")))
    for kv in sets or []:
        k, _, v = kv.partition("=")
        if k not in PERSONA_KEYS:
            sys.exit(f"persona anahtarı yok: {k} (var: {', '.join(PERSONA_KEYS)})")
        p[k] = (v.lower() in ("1", "true", "yes") if v.lower() in
                ("1", "true", "yes", "0", "false", "no") else
                (int(v) if v.isdigit() else v))
    return p


# ==========================================================================
# 4) LAUNCH — tarayıcılı tek yumruk
# ==========================================================================

def cmd_launch(args):
    p = load_persona(args.persona, args.set)
    chain = args.chain or p["chain"]
    pid, up = chain_ensure(chain)
    # tur-11 onarımı: tarayıcı motorları 'socks5h://' bilmez (Chromium
    # ERR_NO_SUPPORTED_PROXIES) → socks5'e normalize (curl tarafı dokunulmadı)
    proxy = (CHAINS[chain]["proxy"] or "").replace(
        "socks5h://", "socks5://") or None
    print(f"[yumruk] zincir={chain} {'AYAKTA' if up else 'AÇILAMADI!'}"
          f"{f' (pid {pid})' if pid else ''}")

    launcher = pick_engine(args.engine)
    kw = dict(proxy=proxy, fp_mode=args.fp_mode or p["fp_mode"],
              headed=(not args.headless) if args.headless is not None else p["headed"],
              locale=args.locale or p["locale"], tz=args.tz or p["tz"])
    if p.get("seed") is not None:
        kw["seed"] = p["seed"]
    if p.get("profile"):
        kw["user_data_dir"] = p["profile"]

    t0 = time.time()
    sess = launcher(**kw)
    print(f"[yumruk] motor={args.engine} AYAĞA KALKTI ({time.time()-t0:.1f} sn)")

    url = args.url or p.get("url")
    rep = {"engine": args.engine, "chain": chain, "proxy": proxy,
           "persona": {k: p[k] for k in ("fp_mode", "headed", "locale", "tz",
                                          "humanize", "seed")},
           "launch_sec": round(time.time() - t0, 1), "url": url, "ok": True}
    if url:
        t1 = time.time()
        sess.goto(url, settle=p.get("settle", 6))
        title = ""
        try:
            title = sess.page.title()
        except Exception:
            pass
        rep.update({"goto_sec": round(time.time() - t1, 1), "title": title,
                    "challenged": ("just a moment" in title.lower()
                                   or "verify" in title.lower())})
        print(f"[yumruk] {url} → '{title}' ({rep['goto_sec']} sn)")
    sess.close()
    print(json.dumps(rep, indent=1, ensure_ascii=False))


# ==========================================================================
# 5) REQUEST — browsersiz tek yumruk (JA4 Chrome istek hızı)
# ==========================================================================

def cmd_request(args):
    import tls_shield
    p = load_persona(args.persona, args.set)
    chain = args.chain or p["chain"]
    pid, up = chain_ensure(chain)
    proxy = CHAINS[chain]["proxy"]
    imp = args.impersonate or p.get("impersonate") or "chrome131"
    cli = tls_shield._client(proxy=proxy, impersonate=imp)
    t0 = time.time()
    r = cli.get(args.url, timeout=40,
                headers={"Accept-Language": "en-US,en;q=0.9"})
    dt = time.time() - t0
    cf = r.headers.get("cf-mitigated-header", "")
    print(json.dumps({
        "url": args.url, "chain": chain, "proxy": proxy,
        "status": r.status_code, "sec": round(dt, 1),
        "cf_mitigated": cf or None,
        "server": r.headers.get("server", ""),
        "len": len(r.text or ""),
        "challenge": "just a moment" in (r.text or "").lower()[:4000],
        "cookies": [c for c in (r.cookies or {}).keys()],
    }, indent=1, ensure_ascii=False))


# ==========================================================================
# 5b) TURNSTILE — interaktif CF Turnstile kırıcı (tur-12; tek yumruk komutu)
# ==========================================================================
# Merdiven: 1) oto-geçiş bekle  2) bezier insan tık (konteyner/iframe ikili
# tespit — 2025+ Turnstile kapalı shadow DOM'a render ediyor)  3) 2captcha
# hibrit (TWOCAPTCHA_API_KEY). Origin splash (wssplashchk tarzı) dansı dahil,
# session.json çıktısı request_stealth get --session uyumlu.

def cmd_turnstile(args):
    import turnstile_solver as ts
    R = ts.solve(args.url, engine=args.engine, proxy=args.proxy,
                 out=args.out, timeout=args.timeout,
                 want_click=not args.no_click, key=args.key)
    return 0 if R.get("ok") else 1


# ==========================================================================
# 6) CFMATRİX — motor × zincir × canlı CF hedefleri (kanıtlı liste üretir)
# ==========================================================================

CF_SITES = {
    "nowsecure":     "https://nowsecure.nl/",
    "scrapingcourse": "https://www.scrapingcourse.com/cloudflare-challenge",
    "nopecha":       "https://nopecha.com/demo/turnstile",
    "2captcha":      "https://2captcha.com/demo/cloudflare-turnstile",
    # tur-11: kullanıcının canlı hedefleri (Türk oyun forumları, CF korumalı)
    "turkmmo":       "https://forum.turkmmo.com/",
    "metin2hub":     "https://metin2hub.com/",
    "turkmmo-root":  "https://www.turkmmo.com/",
}


def cmd_cfmatrix(args):
    import cf_challenge as cfc
    import stealth_combo as sc
    # TEK YUMRUK motor kaydı → cf_challenge'a bağla (25+ motor artık matriste)
    sc.resolve_engine = pick_engine
    engines = [e.strip() for e in args.engines.split(",") if e.strip()]
    chains = [c.strip() for c in args.chains.split(",") if c.strip()]
    sites = [s.strip() for s in (args.sites.split(",") if args.sites
                                 else ["nowsecure", "scrapingcourse"])
             if s.strip()]
    for ch in chains:
        if ch != "none" and not chain_up(ch):
            pid, ok = chain_start(ch)
            print(f"[matris] zincir {ch}: {'OK' if ok else 'AÇILAMADI'} (pid {pid})")
    results = {}
    for eng in engines:
        for ch in chains:
            results[f"{eng}+{ch}"] = []
            for site in sites:
                url = CF_SITES[site]
                print(f"\n=== {eng} × {ch} × {site} ===")
                try:
                    rep = cfc.test_site(eng, ch if ch != "none" else None,
                                        site, url,
                                        solve=not args.no_solve,
                                        humanize=not args.no_humanize)
                except BaseException as e:   # sb.die() SystemExit fırlatır — ölmemek için
                    rep = {"site": site, "status": "ERROR", "detail": str(e)[:200]}
                results[f"{eng}+{ch}"].append(rep)
                print(f"→ {rep.get('status')}: {str(rep.get('detail'))[:80]}")
    os.makedirs(EVID_DIR, exist_ok=True)
    out = os.path.join(EVID_DIR, time.strftime("cf_matrix_%Y%m%d_%H%M%S.json"))
    json.dump({"ts": time.strftime("%Y-%m-%dT%H:%M:%S"), "results": results},
              open(out, "w"), indent=1, ensure_ascii=False)
    # özet
    print("\n" + "=" * 62)
    passers = 0
    for key, reps in results.items():
        okc = sum(1 for r in reps if str(r.get("status")) in
                  ("PASS", "AUTO-PASS", "SOLVED"))
        if okc:
            passers += 1
        print(f"{key:38s} {okc}/{len(reps)}")
    print(f"GEÇEN KOMBİNASYON: {passers}/{len(results)}  → {out}")


# ==========================================================================
# 7) STATUS + MANIFEST
# ==========================================================================

def cmd_status(args):
    print("ZİNCİRLER (free VPN):")
    for n in ("warp", "opera", "hola"):
        up = chain_up(n)
        print(f"  {n:6s} {'AYAKTA' if up else 'KAPALI'}  {CHAINS[n]['proxy']}"
              f"  — {CHAINS[n]['note']}")
    reg = engine_registry()
    print(f"\nMOTORLAR ({len(reg)}): " + ", ".join(sorted(reg)))
    nat = [f for f in ("native/fakegpu_vk.so", "native/fakegpu_layer.so",
                       "native/webrtc_shield.so", "native/udpguard.so",
                       "native/fakegpu_gl.so")
           if os.path.exists(os.path.join(HERE, f))]
    print(f"\nNATIVE .so ({len(nat)}/5): " + ", ".join(nat))


def cmd_manifest(args):
    print("TEK YUMRUK KONTROL YÜZEYİ — persona anahtarları:")
    for k, v in PERSONA_KEYS.items():
        print(f"  {k:13s} {v}")
    print("\nKatman zinciri (launch sırası):")
    print("  1. chain (WARP/Opera/Hola) → 2. chrome_guard_env (win_fonts +"
          " udpguard)\n  3. fakegpu (layer+vk v4) → 4. webrtc_shield (ext+dll)"
          " → 5. SCREENLOCK\n  6. stealth_js_v5 (ana=worker) → 7. API_SURFACE"
          " → 8. cdp_sidecar\n  9. motor başlatma → 10. human_behavior"
          " (WindMouse) → 11. CF solve")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[1])
    sub = ap.add_subparsers(dest="cmd", required=True)

    a = sub.add_parser("launch", help="tarayıcılı tek yumruk")
    a.add_argument("--engine", required=True)
    a.add_argument("--chain")
    a.add_argument("--persona")
    a.add_argument("--set", nargs="*", metavar="k=v")
    a.add_argument("--url")
    a.add_argument("--fp-mode")
    a.add_argument("--locale")
    a.add_argument("--tz")
    a.add_argument("--headless", action="store_true")
    a.set_defaults(fn=cmd_launch)

    a = sub.add_parser("request", help="browsersiz tek yumruk (JA4 Chrome)")
    a.add_argument("url")
    a.add_argument("--chain")
    a.add_argument("--persona")
    a.add_argument("--set", nargs="*", metavar="k=v")
    a.add_argument("--impersonate")
    a.set_defaults(fn=cmd_request)

    a = sub.add_parser("cfmatrix", help="motor × zincir × CF hedefleri")
    a.add_argument("--engines", default="camoufox")
    a.add_argument("--chains", default="warp")
    a.add_argument("--sites")
    a.add_argument("--no-solve", action="store_true")
    a.add_argument("--no-humanize", action="store_true")
    a.set_defaults(fn=cmd_cfmatrix)

    a = sub.add_parser("turnstile", help="interaktif Turnstile kırıcı "
                                        "(tur-12: bezier tık + 2captcha hibrit)")
    a.add_argument("url")
    a.add_argument("--engine", default="camoufox")
    a.add_argument("--proxy", default="warp")
    a.add_argument("--out", default=None, help="session.json çıktısı")
    a.add_argument("--timeout", type=int, default=90)
    a.add_argument("--no-click", action="store_true")
    a.add_argument("--key", default=os.environ.get("TWOCAPTCHA_API_KEY"))
    a.set_defaults(fn=cmd_turnstile)

    sub.add_parser("status").set_defaults(fn=cmd_status)
    sub.add_parser("manifest").set_defaults(fn=cmd_manifest)

    args = ap.parse_args()
    args.fn(args)


if __name__ == "__main__":
    main()
