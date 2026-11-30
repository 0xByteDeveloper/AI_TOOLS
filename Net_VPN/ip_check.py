#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
ip_check.py — "Nerden görünüyorum?" aracı (tek dosya, sıfır bağımlılık).

Şu anki IP'nizi (veya bir proxy arkasından çıkış IP'nizi) bot filtrelerinin
gözünden raporlar:

  - IP, ülke, şehir, ASN, kuruluş
  - DATACENTER mı? (AWS/Azure/GCP/Alibaba/... — bot filtreleri bunları
    "hosting" olarak işaretler ve engeller)
  - Proxy/Tor işareti, mobil ağ mı
  - Karar: temiz residential / datacenter / mobil + ne yapılmalı

Neden önemli? YouTube/Google/Cloudflare gibi servisler datacenter ASN'lerden
gelen istekleri "bot" kabul edip LOGIN_REQUIRED/403 döner. Bu araç tespitin
ilk adımıdır; çözüm AI_TOOLS/Net_VPN/VPN_GUIDE.md'de (WARP, proxy, ...).

Örnekler
--------
    python3 ip_check.py
    python3 ip_check.py --proxy socks5://127.0.0.1:1080
    python3 ip_check.py --json
"""

import argparse
import json
import os
import subprocess
import sys
import time
import urllib.error
import urllib.request

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

VERSION = "1.0.0"
PROG = "ip_check.py"

# ip-api.com alan adı bazlı tespit (boş bırakılırsa API'nin kendi hosting
# bayrağına güvenilir); JSON bayrak + bu liste birlikte değerlendirilir.
CLOUD_KEYWORDS = [
    "amazon", "aws", "microsoft", "azure", "google", "alibaba", "tencent",
    "digitalocean", "hetzner", "ovh", "linode", "akamai", "vultr", "oracle",
    "contabo", "choopa", "leaseweb", "m247", "g-core", "cloudflare",
    "scaleway", "hostinger", "godaddy", "namecheap", "datacamp", "colo",
    "server", "hosting", "santrex", "gigenet", "quadranet", "psychz",
    "packethub", "ipxo", "fra1", "datacamp", "cogent",
]

MOBILE_KEYWORDS = ["turkcell", "vodafone", "avea", "türk telekom", "turk telekom",
                   "t-mobile", "verizon", "at&t", "orange", "deutsche telekom",
                   "telefonica", "cellular", "mobile"]


def fetch(url, proxy=None, timeout=12, headers=None):
    """urllib; socks proxy ise curl'a düşer. (status, body) döner."""
    if proxy and proxy.startswith("socks"):
        cmd = ["curl", "-sS", "-m", str(int(timeout)), "--compressed",
               "-x", proxy, "-w", "\n__C__%{http_code}", url]
        p = subprocess.run(cmd, capture_output=True, timeout=timeout + 6)
        body = p.stdout.decode("utf-8", "replace")
        if p.returncode != 0:
            raise RuntimeError(f"curl rc={p.returncode}: {p.stderr.decode('utf-8','replace')[:120]}")
        code = int(body.rsplit("__C__", 1)[1] or 0) if "__C__" in body else 0
        return code, body.rsplit("\n__C__", 1)[0]
    handlers = [urllib.request.ProxyHandler({"http": proxy, "https": proxy})] if proxy else []
    opener = urllib.request.build_opener(*handlers)
    req = urllib.request.Request(url, headers=headers or {"User-Agent": "Mozilla/5.0"})
    try:
        with opener.open(req, timeout=timeout) as r:
            return r.status, r.read().decode("utf-8", "replace")
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode("utf-8", "replace")
    except urllib.error.URLError as e:
        raise RuntimeError(f"ağ hatası: {getattr(e, 'reason', e)}")


def query_ipinfo(proxy=None):
    """ip-api.com (ücretsiz, anahtar yok); düşerse ipwho.is (HTTPS)."""
    code, body = fetch("http://ip-api.com/json/?fields=status,message,query,country,"
                       "countryCode,city,isp,org,as,asname,reverse,mobile,proxy,hosting",
                       proxy=proxy)
    if code == 200 and body.strip().startswith("{"):
        d = json.loads(body)
        if d.get("status") == "success":
            d["_provider"] = "ip-api.com"
            return d
    code, body = fetch("https://ipwho.is/", proxy=proxy)
    if code == 200 and body.strip().startswith("{"):
        d = json.loads(body)
        if d.get("success") is not False:
            conn = d.get("connection") or {}
            out = {
                "status": "success", "query": d.get("ip"), "country": d.get("country"),
                "countryCode": d.get("country_code"), "city": d.get("city"),
                "isp": conn.get("isp"), "org": conn.get("org"),
                "as": f"AS{conn.get('asn','?')} {conn.get('org','')}".strip(),
                "asname": conn.get("domain"), "reverse": d.get("connection", {}).get("domain", ""),
                "mobile": False, "proxy": False,
                "hosting": any(k in str(conn.get("org", "")).lower()
                               for k in CLOUD_KEYWORDS),
                "_provider": "ipwho.is",
            }
            return out
    raise RuntimeError("IP bilgisi alınamadı (ip-api.com ve ipwho.is ikisi de yanıt vermedi)")


def classify(info):
    """Rapor için karar üretir: (tip, risk, notlar)"""
    orgtext = " ".join(str(info.get(k) or "") for k in ("org", "isp", "as", "asname")).lower()
    notes = []
    if info.get("hosting"):
        kind, risk = "datacenter", "yüksek"
        notes.append("ip-api bu IP'yi 'hosting' olarak işaretledi")
    elif any(k in orgtext for k in CLOUD_KEYWORDS):
        kind, risk = "datacenter", "yüksek"
        notes.append("kuruluş adı bulut/barındırma sağlayıcısına benziyor")
    elif info.get("mobile") or any(k in orgtext for k in MOBILE_KEYWORDS):
        kind, risk = "mobil", "düşük-orta"
    elif info.get("proxy"):
        kind, risk = "proxy", "yüksek"
        notes.append("herkese açık proxy olarak işaretlenmiş")
    else:
        kind, risk = "residential", "düşük"
    return kind, risk, notes


def main():
    ap = argparse.ArgumentParser(
        prog=PROG, description="IP/ASN/datacenter tespiti (bot filtrelerinin gözünden).",
        epilog="Örnek: python3 ip_check.py --proxy socks5://127.0.0.1:1080")
    ap.add_argument("--proxy", help="http:// veya socks5:// — bu proxy arkasından görünüm")
    ap.add_argument("--json", action="store_true", help="yapılandırılmış JSON çıktısı")
    ap.add_argument("--version", action="version", version="%(prog)s " + VERSION)
    args = ap.parse_args()

    try:
        info = query_ipinfo(args.proxy)
    except Exception as e:
        if args.json:
            print(json.dumps({"ok": False, "tool": PROG, "error": str(e)}, ensure_ascii=False))
        else:
            print(f"HATA: {e}", file=sys.stderr)
        return 1

    kind, risk, notes = classify(info)
    if args.json:
        print(json.dumps({"ok": True, "tool": PROG, "version": VERSION,
                          "proxy": args.proxy, "provider": info.get("_provider"),
                          "ip": info.get("query"), "country": info.get("country"),
                          "city": info.get("city"), "isp": info.get("isp"),
                          "org": info.get("org"), "asn": info.get("as"),
                          "reverse": info.get("reverse"),
                          "mobile": bool(info.get("mobile")),
                          "flagged_proxy": bool(info.get("proxy")),
                          "hosting": bool(info.get("hosting")),
                          "classification": kind, "risk": risk, "notes": notes},
                         ensure_ascii=False, indent=2))
        return 0

    print("=== IP / ÇIKIŞ GÖRÜNÜMÜ ===")
    print(f"IP        : {info.get('query')}")
    print(f"Konum     : {info.get('country')} / {info.get('city')}"
          f"  ({info.get('countryCode')})")
    print(f"ASN       : {info.get('as')}")
    print(f"Kuruluş   : {info.get('org')}")
    print(f"ISP       : {info.get('isp')}")
    if info.get("reverse"):
        print(f"Ters DNS  : {info.get('reverse')}")
    print(f"Mobil ağ  : {'evet' if info.get('mobile') else 'hayır'}")
    print(f"Proxy iş.: {'EVET' if info.get('proxy') else 'hayır'}")
    print(f"Datacenter: {'EVET' if info.get('hosting') else 'hayır'}")
    print()
    verdict = {
        "datacenter": ("DATA CENTER IP — bot filtreleri bu IP'den gelen otomatik istekleri "
                       "yoğun engeller (YouTube 'Login to confirm', Cloudflare 403). "
                       "Çözüm: VPN_GUIDE.md → Cloudflare WARP (wgcf) veya residential proxy."),
        "proxy": ("HERKESE AÇIK PROXY — riskli kategori; birçok site doğrudan reddeder. "
                  "Özel/residential proxy tercih edin."),
        "mobil": ("MOBİL AĞ — genelde datacenter'dan daha temiz görünür; yine de hız sınırlıdır."),
        "residential": ("RESIDENTIAL — temiz profil; bot filtreleri genelde sorun çıkarmaz."),
    }[kind]
    print(f"SONUÇ: {kind.upper()} (risk: {risk})")
    for n in notes:
        print(f"  - {n}")
    print(f"  {verdict}")
    print(f"\n(kaynak: {info.get('_provider')})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
