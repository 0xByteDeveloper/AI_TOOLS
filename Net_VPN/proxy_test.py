#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
proxy_test.py — proxy listesi test aracı (tek dosya, sıfır bağımlılık).

Bedava/paylaşılan proxy listelerindeki yüzlerce ölü proxy'den çalışanları
ayırt eder. Her proxy için:
  1. Erişim testi    — proxy üzerinden ip-api.com'a istek
  2. Kimlik testi    — çıkış IP'si, ülke, datacenter mı?
  3. Hız             — milisaniye cinsinden gecikme
Sonuç: gecikmeye göre sıralı tablo (çalışanlar üstte).

Kullanım
--------
    python3 proxy_test.py socks5://1.2.3.4:1080 http://5.6.7.8:8080
    python3 proxy_test.py --file proxies.txt --top 10
    # dosya biçimi: satır başına bir proxy (scheme://sunucu:port; scheme yoksa http)
    python3 proxy_test.py --list   # bilinen güncel bedava listeler

Test edilmiş gerçekler (2026-12-01, Alibaba HK datacenter IP'den; detay: ../TEST_RESULTS.md):
  - 1419 bedava proxy örnekleminde 360'ı ayakta (ip-api geçti), ~%25.
  - Ayaktakilerden 1 TANESI YouTube innertube'ü geçti (FR, AS5065,
    datacenter OLMAYAN çıkış) -> youtube_transcript.py --proxy ile 65 dil
    altyazı çekildi. Isabet oranı ~1/1400; GÜNCEL innertube istemci
    parametreleri şart (eski clientVersion -> her yerde HTTP 400, sahte
    "0/300 geçti" bulgusu bundan gelmişti).
  - Bedava proxy'ler hızlı çürür; liste her seferinde yeniden test edilmeli.
  - Ağır kullanımda YouTube timedtext uç noktası o IP'ye 429 dönmeye başlar.
  - YouTube gibi sert engelli servislerde kalıcı çözüm: Cloudflare WARP
    (wgcf) veya ücretli residential proxy'dir. -> VPN_GUIDE.md
"""

import argparse
import concurrent.futures
import json
import os
import subprocess
import sys
import time

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

VERSION = "1.0.0"
PROG = "proxy_test.py"
TARGET = "http://ip-api.com/json/?fields=status,query,country,city,org,hosting,proxy"

FREE_LISTS = [
    "https://raw.githubusercontent.com/monosans/proxy-list/main/proxies/http.txt",
    "https://raw.githubusercontent.com/monosans/proxy-list/main/proxies/socks5.txt",
    "https://raw.githubusercontent.com/TheSpeedX/PROXY-List/master/http.txt",
    "https://raw.githubusercontent.com/proxifly/free-proxy-list/main/proxies/all/data.txt",
]


def normalize(p):
    p = p.strip()
    if not p or p.startswith("#"):
        return None
    if "://" not in p:
        p = "http://" + p
    return p


def test_one(proxy, timeout):
    """Tek proxy testi: (proxy, ok, detay dict veya hata mesajı, gecikme ms)"""
    t0 = time.time()
    cmd = ["curl", "-sS", "-m", str(int(timeout)), "--compressed",
           "-x", proxy, "-H", "User-Agent: Mozilla/5.0", "-w", "\n__C__%{http_code}", TARGET]
    try:
        p = subprocess.run(cmd, capture_output=True, timeout=timeout + 8)
    except subprocess.TimeoutExpired:
        return proxy, False, "zaman asimi", int((time.time() - t0) * 1000)
    ms = int((time.time() - t0) * 1000)
    body = p.stdout.decode("utf-8", "replace")
    if p.returncode != 0 or "__C__" not in body:
        err = p.stderr.decode("utf-8", "replace").strip().splitlines()
        msg = err[-1][:60] if err else f"curl rc={p.returncode}"
        return proxy, False, msg, ms
    code = int(body.rsplit("__C__", 1)[1] or 0)
    body = body.rsplit("\n__C__", 1)[0]
    if code != 200 or not body.strip().startswith("{"):
        return proxy, False, f"HTTP {code}", ms
    try:
        d = json.loads(body)
    except Exception:
        return proxy, False, "bozuk yanit", ms
    if d.get("status") != "success":
        return proxy, False, f"yanit: {d.get('message', 'hata')}", ms
    return proxy, True, {
        "exit_ip": d.get("query"), "country": d.get("country"),
        "city": d.get("city"), "org": (d.get("org") or "")[:32],
        "hosting": bool(d.get("hosting")), "flagged_proxy": bool(d.get("proxy")),
    }, ms


def main():
    ap = argparse.ArgumentParser(
        prog=PROG, description="Proxy listesi test aracı (erişim + kimlik + hız).",
        epilog="Örnek: python3 proxy_test.py --file proxies.txt --top 10")
    ap.add_argument("proxies", nargs="*", help="proxy'ler (scheme://sunucu:port)")
    ap.add_argument("--file", help="proxy listesi dosyası (satır başına bir proxy)")
    ap.add_argument("--top", type=int, default=20, help="en hızlı N taneyi göster")
    ap.add_argument("--timeout", type=float, default=8.0, help="proxy başına saniye")
    ap.add_argument("--workers", type=int, default=30, help="paralel test sayısı")
    ap.add_argument("--list", action="store_true", help="bilinen bedava liste kaynakları")
    ap.add_argument("--download", help="bedava listeleri indirip bu dosyaya yaz (test sonrası)")
    ap.add_argument("--json", action="store_true", help="JSON çıktısı")
    ap.add_argument("--version", action="version", version="%(prog)s " + VERSION)
    args = ap.parse_args()

    if args.list:
        print("Bilinen güncel bedava proxy listeleri:")
        for u in FREE_LISTS:
            print(f"  {u}")
        return 0

    proxies = [normalize(p) for p in args.proxies]
    proxies = [p for p in proxies if p]
    if args.file:
        with open(args.file, encoding="utf-8") as f:
            proxies += [normalize(l) for l in f]
        proxies = [p for p in proxies if p]
    if args.download:
        total = 0
        with open(args.download, "w", encoding="utf-8") as out:
            for url in FREE_LISTS:
                try:
                    p = subprocess.run(["curl", "-sS", "-m", "25", url],
                                       capture_output=True, text=True, timeout=30)
                    lines = [l.strip() for l in p.stdout.splitlines() if l.strip()]
                    out.write("\n".join(lines) + "\n")
                    total += len(lines)
                    print(f"  {len(lines):5d}  {url}", file=sys.stderr)
                except Exception as e:
                    print(f"  hata  {url}: {e}", file=sys.stderr)
        proxies = total and [normalize(l) for l in open(args.download, encoding="utf-8").read().splitlines()] or proxies
        proxies = [p for p in proxies if p]
        print(f"indirildi: {total} proxy -> {args.download}", file=sys.stderr)

    if not proxies:
        ap.print_usage()
        print("\nHATA: proxy verilmedi (argüman, --file veya --download)", file=sys.stderr)
        return 2

    seen, uniq = set(), []
    for p in proxies:
        if p not in seen:
            seen.add(p)
            uniq.append(p)
    proxies = uniq
    print(f"{len(proxies)} proxy test ediliyor (timeout {args.timeout}s)...", file=sys.stderr)

    results_ok, results_fail = [], []
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as ex:
        futs = {ex.submit(test_one, p, args.timeout): p for p in proxies}
        done = 0
        for fut in concurrent.futures.as_completed(futs):
            proxy, ok, detail, ms = fut.result()
            done += 1
            if ok:
                results_ok.append((ms, proxy, detail))
            else:
                results_fail.append((proxy, detail))
            if done % 25 == 0 or done == len(proxies):
                print(f"  ... {done}/{len(proxies)} (çalışan: {len(results_ok)})",
                      file=sys.stderr)

    results_ok.sort(key=lambda r: r[0])
    if args.json:
        print(json.dumps({
            "ok": True, "tool": PROG, "version": VERSION,
            "tested": len(proxies), "alive": len(results_ok),
            "best": [{"proxy": p, "latency_ms": ms, **d} for ms, p, d in results_ok[:args.top]],
        }, ensure_ascii=False, indent=2))
        return 0

    print(f"\n=== ÇALIŞANLAR: {len(results_ok)}/{len(proxies)} (gecikmeye göre) ===")
    print(f"{'#':>3} {'ms':>6}  {'PROXY':44} {'ÇIKIŞ IP':16} {'ÜLKE':4} TİP")
    print("-" * 90)
    for i, (ms, proxy, d) in enumerate(results_ok[:args.top], 1):
        tip = "DC" if d["hosting"] else ("PROXY" if d["flagged_proxy"] else "temiz")
        print(f"{i:>3} {ms:>6}  {proxy:44} {str(d['exit_ip']):16} {str(d['country'])[:4]:4} {tip}")
    if len(results_ok) > args.top:
        print(f"... ve {len(results_ok) - args.top} çalışan proxy daha (--top ile artırın)")
    # hata dağılımı
    from collections import Counter
    kinds = Counter()
    for _, detail in results_fail:
        kinds[str(detail)[:30]] += 1
    if kinds:
        print(f"\nÖlü proxy hata dağılımı: {dict(kinds.most_common(5))}")
    if results_ok:
        print("\nNot: 'DC' = datacenter çıkışı (bot filtreleri yine engelleyebilir);")
        print("'temiz' = datacenter değil. YouTube gibi sert engelli servisler için")
        print("bkz. VPN_GUIDE.md (WARP/wgcf veya residential proxy).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
