#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
stealth_get.py — bota benzemeyen HTTP istemcisi (tek dosya).

Bir web sayfasına "gerçek kullanıcı" gibi istek atar:
  1. TUTARLI KİMLİK   — identity.py ile üretilen UA + client-hints + başlık seti
  2. TLS PARMAK İZİ    — curl_cffi kuruluysa Chrome'un TLS/HTTP2 imzası birebir
                        taklit edilir (JA3/JA4/ALPN/header-order). Kurulu değilse
                        curl, o da yoksa urllib kullanılır (daha zayıf taklit).
  3. PROXY            — http:// veya socks5:// (tüm backend'lerde)

Bot engellerinin %90'ı şu üç sinyalin ÇELİŞMESİNDEN yakalar:
  UA=Chrome + TLS=python/curl + IP=datacenter(AWS/Azure/...)
Bu araç 1. ve 2.'si düzeltir; 3.'sü için --proxy (residential/WARP en iyisi,
bkz. AI_TOOLS/Net_VPN).

Kendini teşhis et:
    python3 stealth_get.py --check
    → IP / ASN / datacenter mi? / TLS imzası Chrome mu? / nasıl görünüyorsun?

Örnekler
--------
    python3 stealth_get.py https://www.youtube.com/watch?v=VIDEO_ID
    python3 stealth_get.py URL --browser chrome --os windows --locale tr-TR
    python3 stealth_get.py URL --proxy socks5://127.0.0.1:1080 --out sayfa.html
    python3 stealth_get.py URL --method POST --data '{"q":"test"}' --content-type application/json
    python3 stealth_get.py URL --backend curl_cffi --dump-identity kimlik.json
"""

import argparse
import json
import os
import re
import subprocess
import sys
import urllib.error
import urllib.request

try:
    sys.stdout.reconfigure(encoding="utf-8")
    sys.stderr.reconfigure(encoding="utf-8")
except Exception:
    pass

VERSION = "1.0.0"
PROG = "stealth_get.py"

CURL_CFFI_HINT = ("curl_cffi kurulu DEĞİL — TLS imzası Chrome değil, python/curl "
                  "kalır. Kurmak için: pip install curl_cffi  (önerilir; en etkili katman)")

try:
    from curl_cffi import requests as cffi_requests
    HAS_CURL_CFFI = True
except ImportError:
    cffi_requests = None
    HAS_CURL_CFFI = False

# identity.py aynı klasörde aranır (raw indirilen tek dosya kullanımı için
# araçlar beraber indirilmelidir; yoksa sade UA setine düşer)
try:
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from identity import generate as gen_identity, fetch_latest_versions
    HAS_IDENTITY = True
except ImportError:
    HAS_IDENTITY = False

BASIC_UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
            "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36")


class ToolError(Exception):
    def __init__(self, code, msg, hint=None):
        super().__init__(msg)
        self.code, self.msg, self.hint = code, msg, hint


# --------------------------------------------------------------------------- #
# Kimlik                                                                      #
# --------------------------------------------------------------------------- #

def make_identity(args):
    """CLI tercihine göre identity üret; identity.py yoksa sade sete düş."""
    if args.identity:
        with open(args.identity, encoding="utf-8") as f:
            return json.load(f)
    if HAS_IDENTITY:
        versions = {} if args.no_live else fetch_latest_versions()
        return gen_identity(args.browser if args.browser != "auto" else None,
                            args.os if args.os != "auto" else None,
                            args.locale, args.seed, versions)
    sys.stderr.write("[uyarı] identity.py bulunamadı — sade kimlik seti kullanılıyor\n")
    return {"browser": "chrome", "os": "windows", "user_agent": BASIC_UA,
            "nav_headers": {"User-Agent": BASIC_UA,
                            "Accept": "text/html,application/xhtml+xml,*/*;q=0.8",
                            "Accept-Language": "en-US,en;q=0.9",
                            "Upgrade-Insecure-Requests": "1"}}


def nav_headers(ident, referer=None):
    h = dict(ident.get("nav_headers") or {})
    if referer:
        h["Referer"] = referer
    return h


# --------------------------------------------------------------------------- #
# Backend 1: curl_cffi (Chrome TLS taklidi)                                   #
# --------------------------------------------------------------------------- #

def fetch_curl_cffi(url, headers, args, data=None, method=None):
    kw = {"impersonate": "chrome", "headers": headers, "timeout": args.timeout,
          "allow_redirects": True}
    if args.proxy:
        kw["proxies"] = {"http": args.proxy, "https": args.proxy}
    if data is not None:
        kw["data"] = data
    http_method = method or ("POST" if data is not None else "GET")
    r = cffi_requests.request(http_method, url, **kw)
    return r.status_code, r.text, dict(r.headers)


# --------------------------------------------------------------------------- #
# Backend 2: curl alt süreç                                                    #
# --------------------------------------------------------------------------- #

def fetch_curl(url, headers, args, data=None, method=None):
    cmd = ["curl", "-sSL", "-m", str(int(args.timeout)), "--compressed",
           "--http2", "-w", "\n__STELTH__%{http_code}"]
    if args.proxy:
        cmd += ["-x", args.proxy]
    for k, v in headers.items():
        cmd += ["-H", f"{k}: {v}"]
    if data is not None:
        cmd += ["-X", method or "POST", "--data-binary", data]
    elif method and method != "GET":
        cmd += ["-X", method]
    cmd.append(url)
    try:
        p = subprocess.run(cmd, capture_output=True, timeout=args.timeout + 10)
    except subprocess.TimeoutExpired:
        raise ToolError(5, f"zaman aşımı: {url}")
    body = p.stdout.decode("utf-8", "replace")
    m = re.search(r"\n__STELTH__(\d{3})$", body)
    code = int(m.group(1)) if m else 0
    body = re.sub(r"\n__STELTH__\d{3}$", "", body)
    if p.returncode == 28:
        raise ToolError(5, "zaman aşımı (curl 28)")
    if p.returncode != 0 and not body:
        raise ToolError(5, f"curl rc={p.returncode}: {p.stderr.decode('utf-8','replace')[:200]}")
    return code, body, {}


# --------------------------------------------------------------------------- #
# Backend 3: urllib (son çare; TLS imzası Python kalır)                        #
# --------------------------------------------------------------------------- #

def fetch_urllib(url, headers, args, data=None, method=None):
    # urllib brotli/zstd çözemez → bu başlıkları asla isteme
    headers = {k: v for k, v in headers.items()
               if k.lower() not in ("accept-encoding", "sec-ch-ua-full-version-list")}
    headers.setdefault("Accept-Encoding", "gzip, deflate")
    handlers = []
    if args.proxy:
        handlers.append(urllib.request.ProxyHandler({"http": args.proxy, "https": args.proxy}))
    opener = urllib.request.build_opener(*handlers)
    body_b = data.encode("utf-8") if isinstance(data, str) else data
    req = urllib.request.Request(url, headers=headers, data=body_b,
                                 method=method or ("POST" if data is not None else "GET"))
    try:
        with opener.open(req, timeout=args.timeout) as resp:
            return resp.status, resp.read().decode("utf-8", "replace"), dict(resp.headers)
    except urllib.error.HTTPError as e:
        try:
            return e.code, e.read().decode("utf-8", "replace"), dict(e.headers)
        except Exception:
            return e.code, "", {}
    except urllib.error.URLError as e:
        raise ToolError(5, f"ağ hatası: {getattr(e, 'reason', e)}")


BACKENDS = {"curl_cffi": fetch_curl_cffi, "curl": fetch_curl, "urllib": fetch_urllib}


def pick_backend(want):
    order = [want] if want and want != "auto" else \
        (["curl_cffi", "curl", "urllib"] if HAS_CURL_CFFI else ["curl", "urllib"])
    if want == "curl_cffi" and not HAS_CURL_CFFI:
        raise ToolError(2, "curl_cffi kurulu değil.", "pip install curl_cffi")
    for name in order:
        if name == "curl_cffi" and not HAS_CURL_CFFI:
            continue
        if name == "curl":
            from shutil import which
            if not which("curl"):
                continue
        return name
    return "urllib"


# --------------------------------------------------------------------------- #
# --check: bot tespit öz-diyagnostiği                                          #
# --------------------------------------------------------------------------- #

CLOUD_ORG_HINTS = ["amazon", "microsoft", "google", "alibaba", "digitalocean", "hetzner",
                   "ovh", "linode", "vultr", "oracle", "contabo", "choopa", "leaseweb",
                   "m247", "g-core", "cloudflare", "scaleway", "server", "hosting",
                   "datacamp", "colo", "tencent", "huawei", "ovh SAS"]


def check_mode(args):
    """IP + TLS imzası + başlık setinin bot filtrelerine nasıl göründüğünü raporlar."""
    print("=== BOT TESPİT ÖZ-DİYAGNOSTİĞİ ===\n")

    # 1) IP / ASN (ip-api aracı kullanan Net_VPN/ip_check ile aynı kaynak)
    ip_info, asn_bad = {}, None
    try:
        code, body, _ = fetch_urllib("http://ip-api.com/json/?fields=status,query,country,city,isp,org,as,asname,mobile,proxy,hosting",
                                     {"User-Agent": BASIC_UA}, args)
        ip_info = json.loads(body)
    except Exception as e:
        print(f"[IP] sorgulanamadı: {e}")
    if ip_info.get("status") == "success":
        print(f"IP        : {ip_info.get('query')} ({ip_info.get('country')}, {ip_info.get('city')})")
        print(f"ASN       : {ip_info.get('as')} — {ip_info.get('asname')}")
        print(f"Kuruluş   : {ip_info.get('org')} / {ip_info.get('isp')}")
        hosting = bool(ip_info.get("hosting"))
        proxy = bool(ip_info.get("proxy"))
        mobile = bool(ip_info.get("mobile"))
        print(f"Datacenter mi (hosting): {'EVET' if hosting else 'hayır'}   "
              f"Proxy/Tor işareti: {'EVET' if proxy else 'hayır'}   Mobil: {'evet' if mobile else 'hayır'}")
        asn_bad = hosting or proxy

    # 2) TLS / HTTP2 parmak izi (tls.peet.ws)
    print()
    tls = {}
    try:
        code, body, _ = (BACKENDS["curl_cffi"] if HAS_CURL_CFFI else fetch_urllib)(
            "https://tls.peet.ws/api/all", {"User-Agent": BASIC_UA, "Accept": "*/*"}, args)
        tls = json.loads(body) if code == 200 else {}
    except Exception as e:
        print(f"[TLS] sorgulanamadı: {e}")
    if tls:
        ja3 = (tls.get("tls") or {}).get("ja3_hash", "?")
        ja4 = (tls.get("tls") or {}).get("ja4", "?")
        print(f"HTTP sürüm: {tls.get('http_version', '?')}")
        print(f"JA3       : {ja3}")
        print(f"JA4       : {ja4}")
        uagent = tls.get("user_agent", "?")

    # 3) Değerlendirme
    print("\n--- DEĞERLENDİRME ---")
    backend = pick_backend(args.backend)
    print(f"Aktif backend : {backend}" +
          ("  (Chrome TLS taklidi ✓)" if backend == "curl_cffi" else "  (TLS taklidi YOK)"))
    if backend != "curl_cffi":
        print(f"  ! {CURL_CFFI_HINT}")
    if asn_bad:
        print("  ! IP'niz datacenter/proxy olarak işaretli — YouTube, Google, Cloudflare")
        print("    gibi servisler bu IP'den gelen bot-engelini (LOGIN_REQUIRED/403)")
        print("    TLS'ten bağımsız uygular. Çözüm: residential proxy veya Cloudflare WARP")
        print("    (bkz. AI_TOOLS/Net_VPN) — örn: --proxy socks5://127.0.0.1:1080")
    elif asn_bad is False:
        print("  + IP datacenter olarak işaretli değil — iyi.")
    if HAS_IDENTITY:
        print("  + identity.py mevcut — tutarlı başlık setleri üretilebiliyor.")
    else:
        print("  ! identity.py yok — yanına indirin (aynı klasör).")
    return 0


# --------------------------------------------------------------------------- #
# Ana akış                                                                     #
# --------------------------------------------------------------------------- #

def main():
    ap = argparse.ArgumentParser(
        prog=PROG, description="Bota benzemeyen HTTP istemcisi (kimlik + TLS taklidi + proxy).",
        epilog="Örnek: python3 stealth_get.py https://site.com --browser chrome --os windows")
    ap.add_argument("url", nargs="?", help="istek atılacak URL")
    ap.add_argument("--method", help="HTTP metodu (varsayılan GET; --data varsa POST)")
    ap.add_argument("--data", help="POST gövdesi (metin)")
    ap.add_argument("--content-type", default="application/json", help="--data içerik türü")
    ap.add_argument("--referer", help="Referer başlığı (site içi gezinme taklidi)")
    ap.add_argument("--browser", default="auto", help="chrome|edge|firefox|safari (varsayılan: ağırlıklı rastgele)")
    ap.add_argument("--os", default="auto", help="windows|macos|linux|android|ios")
    ap.add_argument("--locale", help="örn. tr-TR (varsayılan: rastgele)")
    ap.add_argument("--seed", type=int, help="belirlenimci kimlik")
    ap.add_argument("--identity", help="hazır kimlik JSON'u (identity.py çıktısı)")
    ap.add_argument("--dump-identity", help="kullanılan kimliği dosyaya yaz")
    ap.add_argument("--backend", choices=["auto", "curl_cffi", "curl", "urllib"], default="auto")
    ap.add_argument("--proxy", help="http:// | socks5://kullanici:sifre@sunucu:port")
    ap.add_argument("--timeout", type=int, default=25)
    ap.add_argument("--out", help="gövdeyi dosyaya yaz")
    ap.add_argument("--headers", help="ek başlıklar JSON olarak: '{\"X\":\"y\"}'")
    ap.add_argument("--json", action="store_true", help="özet JSON çıktısı")
    ap.add_argument("--check", action="store_true", help="bot tespit öz-diyagnostiği")
    ap.add_argument("--no-live", action="store_true", help="sürüm sorgulamasını atla")
    ap.add_argument("--version", action="version", version="%(prog)s " + VERSION)
    args = ap.parse_args()

    if args.check:
        return check_mode(args)
    if not args.url:
        ap.print_usage()
        print("\nHATA: URL gerekli (veya --check kullanın)", file=sys.stderr)
        return 2

    try:
        ident = make_identity(args)
        headers = nav_headers(ident, args.referer)
        if args.headers:
            headers.update(json.loads(args.headers))
        headers.setdefault("Accept-Encoding", "gzip, deflate, br, zstd")
        data = None
        if args.data is not None:
            data = args.data
            headers["Content-Type"] = args.content_type

        if args.dump_identity:
            with open(args.dump_identity, "w", encoding="utf-8") as f:
                json.dump(ident, f, ensure_ascii=False, indent=2)

        backend = pick_backend(args.backend)
        if not HAS_CURL_CFFI and backend != "curl_cffi":
            sys.stderr.write(f"[uyarı] {CURL_CFFI_HINT}\n")

        code, body, resp_h = BACKENDS[backend](args.url, headers, args, data=data,
                                               method=args.method)
        ok = 200 <= code < 300
        if args.out:
            with open(args.out, "w", encoding="utf-8") as f:
                f.write(body)
            print(f"yazıldı: {args.out} ({len(body)} bayt, HTTP {code})", file=sys.stderr)
        elif not args.json:
            print(body)
        if args.json:
            print(json.dumps({"ok": ok, "tool": PROG, "version": VERSION,
                              "url": args.url, "status": code, "backend": backend,
                              "identity": {"browser": ident.get("browser"),
                                           "os": ident.get("os"),
                                           "locale": ident.get("locale")},
                              "proxy": bool(args.proxy),
                              "length": len(body)}, ensure_ascii=False, indent=2))
        else:
            print(f"\n[HTTP {code} | backend={backend} | {len(body)} bayt]", file=sys.stderr)
        # 403/429 → bot engeli olasılığı bilgisi
        if code in (401, 403, 429):
            print("[!] Bot engeli olabilir: --proxy deneyin (Net_VPN), tarayıcı kullanan",
                  "arkadaşlar için identity.py'yi yeniden üretin (--seed).", file=sys.stderr)
        return 0 if ok else 1
    except ToolError as e:
        print(f"HATA (exit {e.code}): {e.msg}", file=sys.stderr)
        if e.hint:
            print(f"Çözüm: {e.hint}", file=sys.stderr)
        return e.code
    except KeyboardInterrupt:
        return 130


if __name__ == "__main__":
    sys.exit(main())
