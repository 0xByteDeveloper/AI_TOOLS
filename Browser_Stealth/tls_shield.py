#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
tls_shield.py — TLS/TCP/HTTP2 katmanı kalkanı (TUR-4 "tls tcp bağlanma" cevabı).

DİRENEN ŞEY NEDİR?
------------------
TLS parmak izi (JA3/JA4) + HTTP/2 çerçeve düzeni (Akamai h2 fingerprint) +
HTTP başlık SIRASI. curl/requests'in TLS'i Python/openssl imzası taşır →
Cloudflare/Akamai ilk el sıkışmada DC-bot der (403). Tarayıcının TLS'i ile
request'in TLS'i farklıysa çerez (cf_clearance) tarayıcıdan request'e
TAŞINSA BİLE reddedilir — challenge portlamanın gizli şartı budur.

ANTİSİ (bu araç)
----------------
curl_cffi (Chrome'un BoringSSL'ini taklit eden istemci) üstünde:
  1. check  : tls.peet.ws/api/clean ile KENDİ parmak izini ölç —
              ja3, ja4, akamai h2, başlık sırası, HTTP sürümü
  2. get    : tarayıcı-TLS'li istek (impersonate=chrome) + proxy +
              istenen başlık sırası + tarayıcı çerezleri
  3. port-test: bir cf_clearance çerezi TLS uyumlu istemciden
              çalışıp çalışmadığını dener (challenge_port.py'nin diagnostiği)

KULLANIM
--------
  python3 tls_shield.py check [--proxy socks5://127.0.0.1:1080]
  python3 tls_shield.py get https://nowsecure.nl [--proxy ...] \\
         [--cookie-jar cookies.txt] [--save out.html]
  python3 tls_shield.py port-test https://nowsecure.nl cf_clearance=... \\
         --ua "Mozilla/5.0 ... Chrome/158 ..." [--proxy ...]

ÇIKI (get): durum kodu + ilk 400 bayt + TLS raporu.
"""

import argparse
import json
import sys

try:
    from curl_cffi import requests as creq
except ImportError:
    print("gerekli: pip install curl_cffi")
    sys.exit(2)

IMPERSONATE = "chrome"          # curl_cffi: en güncel Chrome TLS+H2 taklidi
PEET = "https://tls.peet.ws/api/clean"


def _client(proxy=None, impersonate=IMPERSONATE):
    kw = {"impersonate": impersonate, "timeout": 40}
    if proxy:
        kw["proxies"] = {"http": proxy, "https": proxy}
    return creq.Session(**kw)


def cmd_check(args):
    s = _client(args.proxy)
    r = s.get(PEET)
    d = r.json()
    # tls.peet.ws v2 şeması DÜZ: ja3/ja4/akamai/peetprint kök seviyede
    rep = {
        "ja3": d.get("ja3"),
        "ja3_hash": d.get("ja3_hash"),
        "ja4": d.get("ja4"),
        "peetprint": d.get("peetprint"),
        "http_version": d.get("http_version"),
        "akamai_fingerprint": d.get("akamai"),
        "akamai_hash": d.get("akamai_hash"),
        "user_agent": d.get("user_agent", "")[:70],
        "ip": d.get("ip"),
    }
    print(json.dumps(rep, indent=1, ensure_ascii=False))
    # Chrome kanonu ile hızlı karşılaştırma
    ja4 = rep["ja4"] or ""
    ok_tls = ja4.startswith("t13d1516") or ja4.startswith("t13d1517")
    ok_h2 = (rep["http_version"] or "").lower() in ("h2", "http/2", "http2")
    print(f"\nTLS tarayıcı-tutarlı : {'TAMAM' if ok_tls else 'FAIL'}"
          f" (ja4={ja4[:12]}...)")
    print(f"HTTP/2              : {'TAMAM' if ok_h2 else 'FAIL'}"
          f" ({rep['http_version']})")
    return 0 if (ok_tls and ok_h2) else 1


def cmd_get(args):
    s = _client(args.proxy)
    headers = {}
    if args.cookie_jar:
        try:
            raw = open(args.cookie_jar).read().strip()
            headers["Cookie"] = "; ".join(
                l.strip() for l in raw.splitlines()
                if l.strip() and not l.startswith("#"))
        except FileNotFoundError:
            pass
    r = s.get(args.url, headers=headers, allow_redirects=True)
    body = r.text[:400]
    print(f"HTTP {r.status_code} | {r.url}")
    for k in ("cf-mitigated", "server", "cf-ray"):
        if k in r.headers:
            print(f"  {k}: {r.headers[k]}")
    print(body)
    if args.save:
        open(args.save, "w").write(r.text)
        print(f"\n→ {args.save}")
    # TLS raporu ikinci istekte (aynı bağlantı havuzu)
    try:
        j = s.get(PEET).json()
        print(f"\nTLS: ja4={j.get('tls',{}).get('ja4')} "
              f"| h2={j.get('akamai_fingerprint_hash', '') or ''}"
              if False else
              f"\nTLS: ja4={j.get('tls',{}).get('ja4')}"
              f" | http={j.get('http_version')}")
    except Exception:
        pass
    return 0 if r.status_code < 400 else 1


def cmd_port_test(args):
    """cf_clearance çerezi + UA eşleşmesi → TLS uyumlu istemciden geçer mi?"""
    s = _client(args.proxy)
    if not args.ua:
        print("UYARI: --ua verilmedi; cf_clearance UA bağıdır (kanıt: CF "
              "çerezleri UA+IP çiftine bağlıdır) → büyük ihtimalle reddedilir")
    headers = {"Cookie": args.cookie,
               "User-Agent": args.ua or "curl"}
    r = s.get(args.url, headers=headers)
    print(f"HTTP {r.status_code} | cf-mitigated: "
          f"{r.headers.get('cf-mitigated', '-')} | "
          f"server: {r.headers.get('server', '-')}")
    print(r.text[:300])
    return 0 if r.status_code == 200 else 1


def main():
    ap = argparse.ArgumentParser(prog="tls_shield.py",
                                  description=__doc__.split("\n")[1])
    sub = ap.add_subparsers(dest="cmd", required=True)
    c = sub.add_parser("check", help="JA3/JA4/H2 parmak izini ölç")
    c.add_argument("--proxy", default=None)
    g = sub.add_parser("get", help="tarayıcı-TLS'li istek")
    g.add_argument("url")
    g.add_argument("--proxy", default=None)
    g.add_argument("--cookie-jar", default=None,
                   help="Netscape olmayan satır satır 'isim=değer' dosyası")
    g.add_argument("--save", default=None)
    p = sub.add_parser("port-test", help="portlanmış cf_clearance testi")
    p.add_argument("url")
    p.add_argument("cookie", help="örn. 'cf_clearance=...'")
    p.add_argument("--ua", default=None,
                   help="çerezi alan tarayıcının birebir UA'sı (ŞART)")
    p.add_argument("--proxy", default=None)
    args = ap.parse_args()
    sys.exit({"check": cmd_check, "get": cmd_get,
              "port-test": cmd_port_test}[args.cmd](args))


if __name__ == "__main__":
    main()
