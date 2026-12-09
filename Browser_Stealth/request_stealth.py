#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
request_stealth.py — Tarayıcı-TLS'li hızlı istek + JS-challenge portlama, v1.0.0
===============================================================================
AI ajan için tek dosya "request" silahı. Kullanıcı senaryosu:

  "ungoogled chromium + request yaparsın js challangeyi ungooglede
   portlayıp geçersin (ungooglede useragent user bilgileri fingerprint
   vpn falan ekleyip)"

Yani: JS CHALLENGE tarayıcıda çözülür → çerez+UA+TLS oturumu dışa
aktarılır → ardından binlerce sayfa İSTEK HIZIYLA (tarayıcısız) çekilir.

3 mod:
  check               IP/ASN + JA3/JA4 TLS imzası öz-diyagnostiği
  get <URL>          Chrome-TLS'li tek istek (curl_cffi, birebir JA4)
  solve <URL>        gizli tarayıcı (ungoogled/camoufox/...) JS challenge'ı
                      çözer, session.json yazar; sonra
                      get <URL> --session session.json ile hızlı devam

VPN zincirleri (Net_VPN): --proxy warp | opera | hola | <url>

Neden işe yarar (ölçülmüş):
  * TLS katmanı: JA4 t13d1517h2_8daaf6152771_cb7bf5808d99 = gerçek
    Chrome imzası (tls.peet.ws doğrulaması). Python-urllib'nin
    "...h1_..." imzası yok — bot ilk sinyal burada verilir.
  * Challenge katmanı: Cloudflare cf_clearance üçlüsü (IP, UA, TLS)
    tutarlı taşınır: tarayıcıda çöz, istekte taşı.
  * TCP katmanı (dürüst sınır): curl TCP p0f pencere boyutunu Chrome
    gibi yapamaz; TCP-level sahtecilik için ShardBrowser (bkz. METHODS
    §38) gerekir.

Örnekler:
  python3 request_stealth.py check --proxy opera
  python3 request_stealth.py get https://nowsecure.io --json
  python3 request_stealth.py solve https://scrapingcourse.com/challenge/1 \
         --engine ungoogled --proxy warp
  python3 request_stealth.py get https://scrapingcourse.com/challenge/1 \
         --session session.json --json
"""

import argparse
import json
import os
import sys
import time

try:
    sys.stdout.reconfigure(encoding="utf-8")
    sys.stderr.reconfigure(encoding="utf-8")
except Exception:
    pass

VERSION = "1.0.0"
PROG = "request_stealth.py"
HERE = os.path.dirname(os.path.abspath(__file__))
SESSION_FILE = os.path.join(os.getcwd(), "session.json")

# Net_VPN zincir portları (Browser_Stealth/stealth_combo ile aynı harita)
VPN_CHAINS = {
    "warp":  "socks5h://127.0.0.1:1080",   # Net_VPN/warp_vpn.py serve 1080
    "opera": "http://127.0.0.1:18081",     # Net_VPN/opera_vpn.py serve 18081 EU
    "hola":  "http://127.0.0.1:18086",     # Net_VPN/hola_vpn.py serve --cc us
}

# tutarlı Windows-Chrome kimliği (sec-ch-ua + UA + diller birebir)
PERSONAS = {
    "chrome": {
        "impersonate": "chrome",
        "user_agent": ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
                       "AppleWebKit/537.36 (KHTML, like Gecko) "
                       "Chrome/158.0.0.0 Safari/537.36"),
        "sec_ch_ua": '"Chromium";v="158", "Google Chrome";v="158", "Not=A?Brand";v="99"',
        "sec_ch_ua_platform": '"Windows"',
        "accept_language": "en-US,en;q=0.9",
    },
    "firefox": {
        "impersonate": "firefox",
        "user_agent": ("Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:161.0) "
                       "Gecko/20100101 Firefox/161.0"),
        "sec_ch_ua": None,
        "sec_ch_ua_platform": None,
        "accept_language": "en-US,en;q=0.9",
    },
}


def log(msg):
    print(f"[*] {msg}", flush=True)


def proxy_url(name):
    if not name:
        return None
    return VPN_CHAINS.get(name, name)


def browser_proxy_url(name):
    """Tarayıcı motorları için proxy — socks5h → socks5 normalize (tur-11 onarımı:
    Chromium 'socks5h://' şemasını bilmez → ERR_NO_SUPPORTED_PROXIES)."""
    px = proxy_url(name)
    if px and px.startswith("socks5h://"):
        return "socks5://" + px[len("socks5h://"):]
    return px


def _session():
    from curl_cffi import requests as cr
    return cr


def build_headers(persona, locale=None):
    p = PERSONAS[persona]
    h = {
        "User-Agent": p["user_agent"],
        "Accept": ("text/html,application/xhtml+xml,application/xml;q=0.9,"
                   "image/avif,image/webp,*/*;q=0.8"),
        "Accept-Language": locale or p["accept_language"],
        "Cache-Control": "no-cache",
        "Pragma": "no-cache",
        "Sec-Fetch-Dest": "document",
        "Sec-Fetch-Mode": "navigate",
        "Sec-Fetch-Site": "none",
        "Sec-Fetch-User": "?1",
        "Upgrade-Insecure-Requests": "1",
    }
    if p["sec_ch_ua"]:
        h["sec-ch-ua"] = p["sec_ch_ua"]
        h["sec-ch-ua-mobile"] = "?0"
        h["sec-ch-ua-platform"] = p["sec_ch_ua_platform"]
    return h


# ---------------------------------------------------------------- check ----

def cmd_check(args):
    cr = _session()
    px = proxy_url(args.proxy)
    proxies = {"http": px, "https": px} if px else None
    log(f"proxy: {px or 'yok (doğrudan)'}")
    out = {"proxy": px or "direct"}

    r = cr.get("https://tls.peet.ws/api/all", impersonate="chrome",
               proxies=proxies, timeout=30)
    j = r.json()
    out["ip"] = j.get("ip")
    out["ja3"] = (j.get("tls") or {}).get("ja3_hash")
    out["ja4"] = j.get("ja4") or (j.get("tls") or {}).get("ja4")
    out["http_version"] = j.get("http_version", "?")
    log(f"IP          : {out['ip']}")
    log(f"JA3         : {out['ja3']}")
    log(f"JA4         : {out['ja4']}")
    log(f"HTTP        : {out['http_version']}")
    chrome_ja4 = out["ja4"] and out["ja4"].startswith("t13d15")
    out["tls_chrome"] = bool(chrome_ja4)
    log(f"TLS=Chrome? : {'EVET' if chrome_ja4 else 'HAYIR — impersonation başarısız!'}")

    r2 = cr.get("https://ipinfo.io/json", impersonate="chrome",
                proxies=proxies, timeout=30)
    ji = r2.json()
    out["asn"] = {"org": ji.get("org"), "country": ji.get("country"),
                  "city": ji.get("city")}
    out["hostname"] = ji.get("hostname")
    log(f"ASN         : {ji.get('org')} ({ji.get('country')}/{ji.get('city')})")
    if args.json:
        print(json.dumps(out, indent=2, ensure_ascii=False))
    return 0 if out["tls_chrome"] else 1


# ------------------------------------------------------------------ get ----

def cmd_get(args):
    cr = _session()
    px = proxy_url(args.proxy)
    proxies = {"http": px, "https": px} if px else None
    persona = args.persona
    headers = build_headers(persona, locale=args.locale)

    sess = None
    if args.session:
        with open(args.session, encoding="utf-8") as f:
            s = json.load(f)
        # çözdüğümüz tarayıcı oturumu: UA + çerezler + TLS hedefi birebir taşınır
        if s.get("user_agent"):
            headers["User-Agent"] = s["user_agent"]
        persona = s.get("impersonate", persona)
        if s.get("headers"):
            headers.update({k: v for k, v in s["headers"].items()
                            if k.lower() in ("accept-language", "sec-ch-ua",
                                             "sec-ch-ua-platform",
                                             "sec-ch-ua-mobile")})
        sess = cr.Session(impersonate=persona)
        for c in s.get("cookies", []):
            sess.cookies.set(c["name"], c["value"], domain=c.get("domain", ""))
        log(f"session: {args.session} — {len(s.get('cookies', []))} çerez, "
            f"impersonate={persona}")

    t0 = time.time()
    if sess is not None:
        r = sess.get(args.url, headers=headers, proxies=proxies,
                     timeout=args.timeout, allow_redirects=True)
    else:
        r = cr.get(args.url, headers=headers, impersonate=persona,
                   proxies=proxies, timeout=args.timeout,
                   allow_redirects=True)
    dt = time.time() - t0

    body = r.text
    if args.out:
        with open(args.out, "w", encoding="utf-8") as f:
            f.write(body)
        log(f"gövde -> {args.out} ({len(body)} bayt)")
    summary = {
        "url": args.url,
        "status": r.status_code,
        "seconds": round(dt, 2),
        "bytes": len(body),
        "ja4_expected_chrome": PERSONAS[persona]["impersonate"],
        "title": _title(body),
        "looks_like_challenge": _is_challenge(r.status_code, body),
    }
    log(f"HTTP {r.status_code} · {dt:.2f}s · {len(body)} bayt · {summary['title']!r}")
    if summary["looks_like_challenge"]:
        log("challenge duvarı algılandı → 'solve' moduyla çöz (bkz. --help)")
    if args.json:
        print(json.dumps(summary, indent=2, ensure_ascii=False))
    return 0 if r.status_code == 200 else 1


def _title(body):
    import re
    m = re.search(r"<title[^>]*>(.*?)</title>", body, re.S | re.I)
    return (m.group(1).strip()[:80] if m else "")


def _is_challenge(status, body):
    if status in (403, 429, 503):
        return True
    low = body[:4000].lower()
    return ("cf-challenge" in low or "just a moment" in low
            or "checking your browser" in low or "cf-browser-verification" in low)


# --------------------------------------------------------------- solve ----

def cmd_solve(args):
    """Gizli tarayıcı JS challenge'ı çözer; UA+çerez+TLS oturumunu yazar."""
    sys.path.insert(0, HERE)
    import browser_zoo  # noqa: F401 — zoo motorlarını kaydeder
    import tur9_zoo     # noqa: F401 — TUR-9 motorlarını kaydeder
    import stealth_combo as sc
    px = browser_proxy_url(args.proxy)   # tarayıcı: socks5h → socks5
    fn = sc.resolve_engine(args.engine)
    log(f"motor: {args.engine} · proxy: {px or 'yok'}")
    sess = fn(px, "windows")
    session = {"engine": args.engine, "proxy": px or "direct",
               "url": args.url, "ts": time.strftime("%Y-%m-%d %H:%M:%S")}
    try:
        log(f"goto: {args.url}")
        sess.goto(args.url, settle=6)
        ua = None
        cookies = {}
        deadline = time.time() + args.timeout
        while time.time() < deadline:
            try:
                if sess.page is not None:
                    ua = sess.page.evaluate("() => navigator.userAgent")
                    cookies = {c["name"]: c["value"]
                               for c in sess.page.context.cookies()}
                    nav_lang = sess.page.evaluate(
                        "() => navigator.language + ',' + (navigator.languages||[]).join(',')")
                else:  # nodriver yolu
                    ua = sess.loop.run_until_complete(
                        sess.tab.evaluate("navigator.userAgent"))
                    nav_lang = sess.loop.run_until_complete(
                        sess.tab.evaluate(
                            "(navigator.language||'') + ',' + "
                            "(navigator.languages||[]).join(',')"))
                    _cd = sess.loop.run_until_complete(sess.tab.send(
                        __import__("nodriver").cdp.network.get_cookies(
                            urls=[args.url])))
                    cookies = {c.name: c.value for c in (_cd or [])}
            except Exception:
                nav_lang = ""
            if ua and ("cf_clearance" in cookies or _solved(sess, args.url)):
                break
            try:
                if sess.page is not None:
                    sess.page.reload(timeout=20000)
            except Exception:
                pass
            time.sleep(4)
        if not ua:
            raise RuntimeError("UA alınamadı — motor hatası")
        # tur-12: ORIGIN SPLASH SETTLE — cf_clearance görünce hemen çıkma;
        # wssplashchk tarzı 5sn-reload kalkanı gerçek içeriğe düşene kadar
        # dansı bekle ki oturuma origin çerezi de katılsın (aksi halde curl
        # iki katmanlı hedeflerde origin kalkanına takılır — tur-11'de elle
        # çalışıp tur-12 sabahı kırılan şeyin kökü).
        t_settle = time.time() + 25
        while time.time() < t_settle and not _solved(sess, args.url):
            try:
                if sess.page is not None:
                    sess.page.wait_for_timeout(4000)
                    if _solved(sess, args.url):
                        break
                    sess.page.reload(timeout=20000)
            except Exception:
                time.sleep(3)
        # çerezleri curl_cffi formatına çevir
        cc = None
        try:
            if sess.page is not None:
                cc = sess.page.context.cookies()
        except Exception:
            pass
        if cc is None:  # nodriver
            _cd = sess.loop.run_until_complete(sess.tab.send(
                __import__("nodriver").cdp.network.get_cookies(urls=[args.url])))
            cc = [{"name": c.name, "value": c.value, "domain": c.domain}
                  for c in (_cd or [])]
        session.update({
            "user_agent": ua,
            "impersonate": "chrome" if "Chrome" in ua else "firefox",
            "cookies": cc,
            "headers": {"Accept-Language": nav_lang.split(",")[0] or "en-US"},
            "cf_clearance": cookies.get("cf_clearance") is not None,
        })
        with open(args.out, "w", encoding="utf-8") as f:
            json.dump(session, f, indent=2, ensure_ascii=False)
        log(f"session -> {args.out} · çerez {len(cc)} adet · "
            f"cf_clearance: {'VAR' if session['cf_clearance'] else 'yok'}")
        log(f"devam: python3 {PROG} get {args.url} --session {args.out} --proxy {args.proxy or 'warp'}")
        return 0
    finally:
        try:
            sess.close()
        except Exception:
            pass


def _solved(sess, url):
    """cf_clearance olmasa da sayfa 200+gerçek içeriğe düştüyse tamam.

    tur-11 onarımı: eski sürüm html[:3000] içinde marker ARAMADIĞI için
    reload sırasındaki boş/geçiş sayfasını 'geçti' sanıp çerezsiz çıkıyordu.
    Artık (a) sayfa dolu olmalı (b) challenge-config'i HTML'de olmamalı
    (c) başlık temiz olmalı — üçü birden.

    tur-12 onarımı: ORIGIN splash (ör. turkmmo wssplashchk: 12KB '请稍候…'
    + setTimeout(location.reload, 5000)) _solved'a TAKILIYORDU — challenge
    marker'ı yok, başlık 'just a moment' değil → yanlış-POZİTİF 'geçti'
    sanılıp origin çerezi (wssplashchk) kaçırılıyordu; curl sonra origin
    kalkanına takılıyordu (tur-11 sabahı 2 çerez taşıyordu, regression'ın
    sebebi buydu). Artık splash imzaları da reddediliyor.
    """
    try:
        if sess.page is not None:
            html = sess.page.content()
            title = (sess.page.title() or "").lower()
            # tur-12: splash başlıkları (CF + origin)
            for m in ("请稍候", "請稍候", "just a moment", "checking your browser",
                      "verify you are human", "performing security"):
                if m in title:
                    return False
            # tur-12: küçük + 5sn-reload imzalı origin splash sayfası
            if (len(html) < 20000 and "location.reload" in html
                    and "setTimeout" in html):
                return False
            return (len(html) > 2000
                    and "_cf_chl_opt" not in html
                    and "just a moment" not in title
                    and "verify" not in title)
    except Exception:
        pass
    return False


# ---------------------------------------------------------------- main ----

def main():
    ap = argparse.ArgumentParser(prog=PROG, description=__doc__.split("\n")[1])
    ap.add_argument("--version", action="version", version=VERSION)
    sub = ap.add_subparsers(dest="cmd", required=True)

    c = sub.add_parser("check", help="IP/ASN + JA3/JA4 TLS öz-diyagnostiği")
    c.add_argument("--proxy", default=None,
                   help="warp | opera | hola | http://... | socks5://...")
    c.add_argument("--json", action="store_true")
    c.set_defaults(fn=cmd_check)

    g = sub.add_parser("get", help="Chrome-TLS'li hızlı istek")
    g.add_argument("url")
    g.add_argument("--proxy", default=None)
    g.add_argument("--persona", default="chrome", choices=list(PERSONAS))
    g.add_argument("--locale", default=None, help="Accept-Language override")
    g.add_argument("--session", default=None, help="solve çıktısı session.json")
    g.add_argument("--timeout", type=int, default=30)
    g.add_argument("--out", default=None, help="gövdeyi dosyaya yaz")
    g.add_argument("--json", action="store_true")
    g.set_defaults(fn=cmd_get)

    s = sub.add_parser("solve", help="JS challenge'ı gizli tarayıcıda çöz")
    s.add_argument("url")
    s.add_argument("--engine", default="ungoogled",
                   help="ungoogled | camoufox | patchright-god | nodriver-god ...")
    s.add_argument("--proxy", default=None)
    s.add_argument("--timeout", type=int, default=90)
    s.add_argument("--out", default=SESSION_FILE)
    s.set_defaults(fn=cmd_solve)

    args = ap.parse_args()
    rc = args.fn(args)
    sys.exit(rc or 0)


if __name__ == "__main__":
    main()
