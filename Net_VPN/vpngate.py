#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
vpngate.py — VPN Gate bedava VPN sunucu aracı (tek dosya, sıfır bağımlılık).

VPN Gate (vpngate.net, Tsukuba Üniversitesi) gönüllü OpenVPN sunucu ağı.
Bu araç sunucu listesini çeker, filtreler ve hazır .ovpn config üretir.

CANLI TEST BULGULARI (2026-12-01, Alibaba HK datacenter IP'den):
  - API (www.vpngate.net/api/iphone/) datacenter IP'ye HTML engel sayfası
    döndürür (636 bayt). ÇÖZÜM: --proxy ile franchise/residential IP
    arkasından istek atın (doğrulandı: FR proxy arkasından tam CSV geldi).
  - Sunucu listesi ~1000 sunucu içerir (JP/KR/US/DE/...; hızlar Mbps).
  - .ovpn config'leri base64 olarak CSV içinde gelir, ek indirme gerekmez.
  - BAĞLANMA (openvpn) root + /dev/net/tun ister; konteyner/sandbox'larda
    yoktur → 'connect' alt komutu ortamı teşhis eder ve net raporlar.

Örnekler
--------
    python3 vpngate.py list --top 10
    python3 vpngate.py list --country DE --min-speed 20 --json
    python3 vpngate.py list --proxy http://kullanici:sifre@sunucu:port
    python3 vpngate.py get-config --index 3 --out vpn_de.ovpn
    python3 vpngate.py get-config --index 3 --out vpn.ovpn --proxy http://...
    python3 vpngate.py connect vpn_de.ovpn

Çıkış kodları
-------------
    0 başarı   1 ağ/veri hatası   2 geçersiz argüman   3 bağımlılık/ortam eksik
"""

import argparse
import base64
import csv
import io
import json
import os
import shutil
import subprocess
import sys
import urllib.request

try:
    sys.stdout.reconfigure(encoding="utf-8")
    sys.stderr.reconfigure(encoding="utf-8")
except Exception:
    pass

VERSION = "1.0.0"
PROG = "vpngate.py"

# Datacenter IP'ye kapalı olabilen kaynaklar (sırayla denenir)
API_CANDIDATES = [
    "https://www.vpngate.net/api/iphone/",
    "http://www.vpngate.net/api/iphone/",
    "http://www.vpngate.jp/api/iphone/",
]

FIELDS = ["HostName", "IP", "Score", "Ping", "Speed", "CountryLong", "CountryShort",
          "NumVpnSessions", "Uptime", "TotalUsers", "TotalTraffic", "LogType",
          "Operator", "Message", "OpenVPN_ConfigData_Base64"]


class ToolError(Exception):
    def __init__(self, code, msg, hint=None):
        super().__init__(msg)
        self.code, self.msg, self.hint = code, msg, hint


# --------------------------------------------------------------------------- #
# API katmanı                                                                 #
# --------------------------------------------------------------------------- #

def fetch_csv(proxy=None, timeout=30):
    """VPN Gate CSV'sini döndürür; tüm kaynakları dener, proxy opsiyonel."""
    last_err = None
    for api in API_CANDIDATES:
        handlers = []
        if proxy:
            handlers.append(urllib.request.ProxyHandler({"http": proxy, "https": proxy}))
        opener = urllib.request.build_opener(*handlers)
        req = urllib.request.Request(
            api, headers={"User-Agent": "Mozilla/5.0 (Windows NT 10.0; Win64; x64)"})
        try:
            with opener.open(req, timeout=timeout) as r:
                raw = r.read().decode("utf-8", "replace")
        except Exception as e:
            last_err = f"{api}: {type(e).__name__}: {str(e)[:150]}"
            continue
        if not raw.lstrip().startswith("*"):
            last_err = f"{api}: HTML/engel sayfası döndü ({len(raw)} bayt)"
            continue
        return raw
    raise ToolError(1, "VPN Gate API'ye erişilemedi: " + last_err,
                    "Kaynak datacenter IP'lerinizi engelliyor olabilir: "
                    "--proxy http://... ile tekrar deneyin (doğrulanmış çözüm)")


def parse_rows(raw):
    lines = [l for l in raw.splitlines() if l.strip()]
    if lines and lines[0].startswith("*"):
        lines = lines[1:]                      # *vpn_servers / #HostName satırı
    if lines and lines[0].startswith("#"):
        lines = lines[1:]
    rows = []
    for r in csv.reader(io.StringIO("\n".join(lines))):
        if len(r) < 15:
            continue
        d = dict(zip(FIELDS, r))
        try:
            d["Speed"] = float(d["Speed"])
            d["Ping"] = float(d["Ping"])
        except ValueError:
            continue
        rows.append(d)
    return rows


def to_int(v):
    try:
        return int(v)
    except (TypeError, ValueError):
        return 0


# --------------------------------------------------------------------------- #
# Alt komutlar                                                                #
# --------------------------------------------------------------------------- #

def cmd_list(args):
    rows = parse_rows(fetch_csv(proxy=args.proxy, timeout=args.timeout))
    if args.country:
        rows = [r for r in rows
                if args.country.upper() in (r["CountryShort"].upper(),
                                            r["CountryLong"].upper())]
    if args.min_speed:
        rows = [r for r in rows if r["Speed"] / 1e6 >= args.min_speed]
    rows.sort(key=lambda r: r["Speed"], reverse=True)
    rows = rows[:args.top]
    if not rows:
        raise ToolError(1, "Filtreye uyan sunucu yok",
                        "--country/--min-speed değerlerini gevşetin")
    if args.json:
        print(json.dumps(
            [{"index": i, "host": r["HostName"], "ip": r["IP"],
              "country": r["CountryLong"], "country_code": r["CountryShort"],
              "ping_ms": r["Ping"], "speed_mbps": round(r["Speed"] / 1e6, 1),
              "sessions": to_int(r["NumVpnSessions"]),
              "openvpn_config": bool(r["OpenVPN_ConfigData_Base64"])}
             for i, r in enumerate(rows, 1)], ensure_ascii=False, indent=2))
    else:
        print(f"{'#':>3} {'ÜLKE':14} {'IP':16} {'PING':>6} {'HIZ':>10} {'OTURUM':>7}  HOST")
        print("-" * 74)
        for i, r in enumerate(rows, 1):
            print(f"{i:>3} {r['CountryLong'][:14]:14} {r['IP']:16} "
                  f"{r['Ping']:>5.0f}m {r['Speed']/1e6:>8.1f}M {r['NumVpnSessions']:>7}  {r['HostName']}")
        print(f"\nconfig için: python3 {PROG} get-config --index <#> --out dosya.ovpn")
    return 0


def cmd_get_config(args):
    rows = parse_rows(fetch_csv(proxy=args.proxy, timeout=args.timeout))
    if args.country:
        rows = [r for r in rows
                if args.country.upper() in (r["CountryShort"].upper(),
                                            r["CountryLong"].upper())]
    rows.sort(key=lambda r: r["Speed"], reverse=True)
    if args.index < 1 or args.index > len(rows):
        raise ToolError(2, f"--index 1..{len(rows)} aralığında olmalı"
                       + (f" (--country {args.country} filtresi sonrası)" if args.country else ""))
    r = rows[args.index - 1]
    b64 = r.get("OpenVPN_ConfigData_Base64", "")
    if not b64:
        raise ToolError(3, "Bu sunucunun config verisi yok", "list'ten başka sunucu seçin")
    try:
        cfg = base64.b64decode(b64 + "=" * (-len(b64) % 4)).decode("utf-8", "replace")
    except Exception as e:
        raise ToolError(3, f"config base64 çözülemedi: {e}")
    with open(args.out, "w", encoding="utf-8") as f:
        f.write(cfg)
    meta = [l for l in cfg.splitlines()
            if l.startswith(("proto ", "remote ", "dev ", "cipher ", "auth "))][:5]
    print(f"Yazıldı: {args.out} ({len(cfg)} bayt)")
    print(f"Sunucu : {r['HostName']} — {r['CountryLong']} ({r['IP']})")
    print("Config :", " | ".join(meta))
    print(f"Bağlanmak için: python3 {PROG} connect {args.out}")
    return 0


def cmd_connect(args):
    problems = []
    if os.geteuid() != 0:
        problems.append("root değilsiniz (openvpn TUN cihazı açmak için root ister)")
    if not os.path.exists("/dev/net/tun"):
        problems.append("/dev/net/tun YOK — konteyner/sandbox ortamı (VPN kurulamaz)")
    ov = shutil.which("openvpn")
    if not ov:
        problems.append("openvpn BİNARISI YOK — kurun: apt/dnf install openvpn")
    if problems:
        print("=== BAĞLANMA ÖNÜNDEKİ ENGELLER ===")
        for p in problems:
            print("  -", p)
        raise ToolError(3, "Bu ortamda OpenVPN bağlantısı kurulamaz (üstteki nedenler)",
                        "Bu aracı kendi makinenizde/VM'inizde root ile çalıştırın; "
                        "sandbox'ta IP değiştirmek için proxy kullanın "
                        "(AI_TOOLS/Net_VPN/proxy_test.py)")
    print("openvpn başlatılıyor (15 sn...)...")
    p = subprocess.run([ov, "--config", args.file, "--connect-timeout", "15"],
                       capture_output=True, timeout=60)
    out = (p.stdout + p.stderr).decode("utf-8", "replace")
    print(out[-800:])
    return p.returncode


# --------------------------------------------------------------------------- #
# CLI                                                                         #
# --------------------------------------------------------------------------- #

def main(argv=None):
    ap = argparse.ArgumentParser(
        prog=PROG, description="VPN Gate bedava VPN sunucu aracı (sıfır bağımlılık).",
        epilog=f"Örnek: python3 {PROG} list --top 10")
    sub = ap.add_subparsers(dest="cmd", required=True)

    p_list = sub.add_parser("list", help="sunucuları listele")
    p_list.add_argument("--top", type=int, default=10, help="en hızlı N sunucu (varsayılan 10)")
    p_list.add_argument("--country", help="ülke filtresi (kod veya ad: TR, DE, Japan)")
    p_list.add_argument("--min-speed", type=float, default=0, help="min hız Mbps")
    p_list.add_argument("--proxy", help="http://... — API engelliyse çözüm (doğrulandı)")
    p_list.add_argument("--timeout", type=int, default=30)
    p_list.add_argument("--json", action="store_true")

    p_get = sub.add_parser("get-config", help=".ovpn config dosyası üret")
    p_get.add_argument("--index", type=int, required=True, help="list'teki sıra numarası")
    p_get.add_argument("--out", required=True, help="çıktı .ovpn yolu")
    p_get.add_argument("--country", help="ülke filtresi (index bu filtre sonrası sayılır)")
    p_get.add_argument("--proxy", help="http://... ile indir")
    p_get.add_argument("--timeout", type=int, default=30)

    p_con = sub.add_parser("connect", help="openvpn ile bağlanmayı dene + teşhis")
    p_con.add_argument("file", help=".ovpn dosyası")

    args = ap.parse_args(argv)
    try:
        if args.cmd == "list":
            return cmd_list(args)
        if args.cmd == "get-config":
            return cmd_get_config(args)
        return cmd_connect(args)
    except ToolError as e:
        print(f"HATA (exit {e.code}): {e.msg}", file=sys.stderr)
        if e.hint:
            print(f"Çözüm: {e.hint}", file=sys.stderr)
        return e.code
    except KeyboardInterrupt:
        return 130


if __name__ == "__main__":
    sys.exit(main())
