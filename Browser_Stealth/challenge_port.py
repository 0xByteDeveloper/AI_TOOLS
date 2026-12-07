#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
challenge_port.py — request + tarayıcı HİBRİTİ: JS challenge portlama (TUR-4).

KULLANICININ TARİFİ (birebir uygulama)
--------------------------------------
  "belki ungoogled chromium + request yaparsın js challengeyi ungooglede
   portlayıp geçersin (ungooglede useragent user bilgileri fingerprint
   vpn falan ekleyip)"

AKIŞ (5 adım)
-------------
  1. İstek önce HIZLI yoldan: curl_cffi (Chrome TLS'i — tls_shield.py check
     ile kanıtlı: ja4=t13d1517h2..., h2) → 0.5 sn.
  2. Zorlanma tespiti: HTTP 403/503 + cf-mitigated: challenge başlığı veya
     'Just a moment...' gövdesi.
  3. Zorlanmayı tarayıcı ÇÖZER (varsayılan: fpchromium = ungoogled 150 +
     --fingerprint C++ sahteciliği; seçenekler: apostate, patchright-ultra,
     camoufox) — AYNI proxy üstünde; UA'yı tarayıcıdan OKUYORUZ (uyum şart).
  4. Çerezler (cf_clearance...) + UA tarayıcıdan toplanır.
  5. İstek TEKRARLANIR: curl_cffi + aynı UA + aynı çerez + aynı IP → 200?

NOTLAR
------
  * cf_clearance üçlüsüne bağlıdır: (IP, UA, kısmen TLS). Bu yüzden
    --proxy her iki adımda da AYNI olmalı ve UA birebir taşınmalı.
  * WARP (AS13335) ile test edildi; IP değişirse çerez ölür.
  * Çözülmezse (interaktif Turnstile) --engine patchright-ultra + CF
    araçları için cf_challenge.py'e bak.

KULLANIM
--------
  python3 challenge_port.py solve https://nowsecure.nl \\
      --proxy socks5://127.0.0.1:1080
  python3 challenge_port.py solve https://scrapingcourse.com/cloudflare-challenge \\
      --engine apostate --proxy socks5://127.0.0.1:1080 --save out.html
  python3 challenge_port.py solve <url> --json result.json
"""

import argparse
import datetime
import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from curl_cffi import requests as creq  # noqa: E402

CHALLENGE_MARKS = ("just a moment", "cf-chl", "challenge-platform",
                   "cf_chl", "enable javascript and cookies")


def log(msg):
    print(f"[{datetime.datetime.now().strftime('%H:%M:%S')}] {msg}",
          flush=True)


def is_challenge(resp):
    if resp.status_code in (403, 503, 429):
        if resp.headers.get("cf-mitigated") == "challenge":
            return True
        low = resp.text[:4000].lower()
        return any(m in low for m in CHALLENGE_MARKS)
    return False


def fast_get(url, proxy, impersonate="chrome"):
    s = creq.Session(impersonate=impersonate, timeout=40)
    if proxy:
        s.proxies = {"http": proxy, "https": proxy}
    return s.get(url, allow_redirects=True), s


def impersonate_for(ua):
    """UA'ya göre TLS taklidi seç — cf_clearance (IP, UA, TLS) üçlüsüne
    bağlıdır: tarayıcı Firefox ise request de Firefox TLS'i taşımalı
    (kanıt: tur-4 camoufox çözümü Chrome TLS ile 403 yedi)."""
    ua = (ua or "").lower()
    if "firefox" in ua:
        for cand in ("firefox135", "firefox133", "firefox", "ff"):
            try:
                creq.Session(impersonate=cand)
                return cand
            except Exception:
                continue
    return "chrome"


def solve_with_browser(url, engine, proxy, timeout_s, keep_open=False):
    """Tarayıcıyı aç, challenge'ın bitmesini bekle, UA + çerezleri döndür.

    keep_open=True: port denemesi başarısız olursa aynı oturumla İÇERİK
    çekmek için session açık tutulur (çağıran kapatır)."""
    import browser_zoo  # noqa: F401 — zoo motorlarını kayıt eder (fpchromium...)
    import stealth_combo as sc
    fn = sc.resolve_engine(engine)
    sess = fn(proxy, "windows")
    try:
        log(f"tarayıcı motoru: {sess.engine}")
        sess.goto(url, settle=6)
        ua = None
        cookies = {}
        deadline = time.time() + timeout_s
        while time.time() < deadline:
            try:
                if sess.page is not None:
                    ua = sess.page.evaluate("() => navigator.userAgent")
                    cookies = {c["name"]: c["value"]
                               for c in sess.page.context.cookies()}
                else:  # nodriver yolu
                    ua = sess.loop.run_until_complete(
                        sess.tab.evaluate("navigator.userAgent"))
                    _cd = sess.loop.run_until_complete(
                        sess.tab.send(
                            __import__("nodriver").cdp.network.get_cookies(
                                urls=[url])))
                    cookies = {c.name: c.value for c in (_cd or [])}
            except Exception:
                pass
            if ua and "cf_clearance" in cookies:
                break
            # sayfa kendini yenileyip 200'e düşmüş olabilir
            try:
                if sess.page is not None:
                    sess.page.reload(timeout=20000)
            except Exception:
                pass
            time.sleep(4)
        if keep_open:
            return ua, cookies, sess
        return ua, cookies, _closed(sess)
    except Exception:
        sess.close()
        raise


def _closed(sess):
    """Session.close'u bağla (Selenium/None sayfalarında sess=None döner)."""
    try:
        sess.close()
    except Exception:
        pass
    return None


def cmd_solve(args):
    t0 = time.time()
    log(f"1) hızlı istek: {args.url}")
    try:
        resp, sess = fast_get(args.url, args.proxy)
    except Exception as e:
        print(f"istek hatası: {type(e).__name__}: {e}")
        return 2
    log(f"   → HTTP {resp.status_code}"
        f" (cf-mitigated: {resp.headers.get('cf-mitigated', '-')})")
    if not is_challenge(resp):
        print(f"2) challenge YOK — doğrudan geçildi ({time.time()-t0:.1f}s)")
        if args.save:
            open(args.save, "w").write(resp.text)
        result = {"url": args.url, "solved": True, "via": "request-only",
                  "status": resp.status_code, "elapsed":
                  round(time.time() - t0, 1)}
        if args.json:
            json.dump(result, open(args.json, "w"), indent=1)
        print(json.dumps(result, indent=1))
        return 0

    log("2) challenge TESPİT EDİLDİ — tarayıcıya portlanıyor")
    ua, cookies, bsess = solve_with_browser(args.url, args.engine,
                                             args.proxy, args.timeout,
                                             keep_open=True)
    log(f"   tarayıcı: UA={ua and ua[:48]}... "
        f"çerez={len(cookies)} adet"
        + (" (cf_clearance ✓)" if "cf_clearance" in cookies else
           " (cf_clearance YOK)"))

    log("3) çerez + UA request katmanına TAŞINIYOR")
    imp = impersonate_for(ua)
    log(f"   TLS taklidi: {imp} (UA ailesiyle eşleşti)")
    s2 = creq.Session(impersonate=imp, timeout=40)
    if args.proxy:
        s2.proxies = {"http": args.proxy, "https": args.proxy}
    header = {"User-Agent": ua or "curl"}
    if cookies:
        header["Cookie"] = "; ".join(f"{k}={v}" for k, v in cookies.items())
    resp2 = s2.get(args.url, headers=header, allow_redirects=True)
    solved = resp2.status_code == 200 and not is_challenge(resp2)
    log(f"   → HTTP {resp2.status_code}"
        f" ({'GEÇTİ' if solved else 'GEÇİLEMEDİ'}, "
        f"{time.time()-t0:.1f}s toplam)")
    body = None
    via = f"port:{args.engine}"
    if not solved and bsess is not None:
        # İÇERİK GÜVENCESİ: port reddedilse bile çözülmüş tarayıcı oturumu
        # AÇIK — sayfayı orada çek (cf_clearance tarayıcıya bağlı; CF'in
        # katı TLS-bağlama yapılandırmalarında request katmanı geçemez,
        # kanıt: scrapingcourse 403 — JA4 birebir gerekir).
        log("4) port reddedildi → içerik TARAYICIDAN çekiliyor")
        try:
            bsess.goto(args.url, settle=4)
            if bsess.page is not None:
                body = bsess.page.content()
            solved2 = body and "just a moment" not in body[:2000].lower()
            if solved2:
                solved = True
                via = f"browser-fallback:{args.engine}"
                log(f"   → tarayıcıda GEÇTİ ({time.time()-t0:.1f}s toplam)")
        except Exception as e:
            log(f"   tarayıcı fallback hatası: {type(e).__name__}")
    if bsess is not None:
        try:
            bsess.close()
        except Exception:
            pass
    if args.save:
        if body is not None:
            open(args.save, "w").write(body)
        else:
            open(args.save, "w").write(resp2.text)
    result = {
        "url": args.url, "solved": solved,
        "via": via, "status": resp2.status_code,
        "ua": ua, "impersonate": imp,
        "cookies": sorted(cookies.keys()),
        "elapsed": round(time.time() - t0, 1), "ts":
        datetime.datetime.now().isoformat(),
    }
    if args.json:
        json.dump(result, open(args.json, "w"), indent=1,
                  ensure_ascii=False)
    print(json.dumps(result, indent=1, ensure_ascii=False))
    return 0 if solved else 1


def main():
    ap = argparse.ArgumentParser(
        prog="challenge_port.py", description=__doc__.split("\n")[1])
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("solve", help="istek → challenge → tarayıcı → istek")
    s.add_argument("url")
    s.add_argument("--proxy", default=None,
                   help="örn. socks5://127.0.0.1:1080 (her iki adımda aynı)")
    s.add_argument("--engine", default="fpchromium",
                   help="fpchromium|apostate|patchright-ultra|camoufox|...")
    s.add_argument("--timeout", type=int, default=90)
    s.add_argument("--save", default=None)
    s.add_argument("--json", default=None)
    args = ap.parse_args()
    sys.exit(cmd_solve(args))


if __name__ == "__main__":
    main()
