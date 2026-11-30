#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
identity.py — tutarlı, gerçekçi tarayıcı kimliği (fingerprint) üreteci.

Tek dosya, sıfır bağımlılık. Bir web tarayıcısının göndereceği TÜM kimlik
sinyallerini (UA, client-hints, başlık sırası, Accept-Language, ekran, saat
dilimi, donanım) birbirleriyle ÇELİŞMEYECEK şekilde birlikte üretir.

Neden önemli? Siteler tutarsız kimlikleri anında yakalar:
  - "Chrome" UA + Firefox başlıkları          → bot
  - Accept-Language: tr ama timezone: America  → şüpheli
  - Chrome 131 UA + sec-ch-ua "v=99"           → sahte

Üretilen kimlik tek bir JSON'da toplanır; header bloğu, hazır curl komutu
veya Python kodu olarak da basılabilir.

Örnekler
--------
    python3 identity.py                          # rastgele 1 kimlik (JSON)
    python3 identity.py --browser chrome --os windows --locale tr-TR
    python3 identity.py --count 5 --format headers
    python3 identity.py --browser firefox --os linux --format curl
    python3 identity.py --list                   # ağırlık tablosu
"""

import argparse
import json
import os
import random
import re
import sys
import urllib.request

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

VERSION = "1.0.0"
PROG = "identity.py"

# Güncel sürümler (canlıdan alınamazsa bu değerler kullanılır; 2026-12 doğrulandı)
FALLBACKS = {
    "chrome": "159",
    "edge": "159",
    "firefox": "161",
    "safari": "17.6",
    "ios_safari": "18.1",
}

# --- Platform profilleri (UA platform parçası, client-hints platform, ekranlar, DPR)
PLATFORMS = {
    "windows": {
        "ua_platform": "Windows NT 10.0; Win64; x64",
        "ch_platform": '"Windows"',
        "screens": [(1920, 1080), (1366, 768), (1536, 864), (2560, 1440), (1440, 900)],
        "dpr": [1.0, 1.25, 1.5],
        "cores": [4, 6, 8, 12, 16],
        "memory": [4, 8, 8, 16],
        "mobile": False,
        "tz": ["Europe/Istanbul", "Europe/Berlin", "America/New_York", "America/Chicago"],
    },
    "macos": {
        "ua_platform": "Macintosh; Intel Mac OS X 10_15_7",   # Chrome donmuş değer
        "ch_platform": '"macOS"',
        "screens": [(1512, 982), (1728, 1117), (1920, 1080), (2560, 1600)],
        "dpr": [2.0, 2.0, 1.0],
        "cores": [8, 10, 12, 16],
        "memory": [8, 16, 16, 32],
        "mobile": False,
        "tz": ["Europe/Istanbul", "Europe/London", "America/New_York", "Europe/Berlin"],
    },
    "linux": {
        "ua_platform": "X11; Linux x86_64",
        "ch_platform": '"Linux"',
        "screens": [(1920, 1080), (2560, 1440), (1366, 768), (3840, 2160)],
        "dpr": [1.0, 1.0, 2.0],
        "cores": [4, 8, 12, 16],
        "memory": [8, 16, 32],
        "mobile": False,
        "tz": ["Europe/Istanbul", "Europe/Berlin", "America/New_York", "UTC"],
    },
    "android": {
        "ua_platform": None,  # model bazlı üretilir (aşağıda)
        "ch_platform": '"Android"',
        "screens": [(1080, 2400), (1080, 2340), (1440, 3120), (1080, 2220), (1170, 2532)],
        "dpr": [2.625, 2.75, 3.375, 2.0, 3.0],
        "cores": [8],
        "memory": [6, 8, 12],
        "mobile": True,
        "tz": ["Europe/Istanbul", "Europe/Berlin", "America/New_York"],
        "android_versions": ["14", "14", "13", "12", "11"],
        "models": ["SM-S928B", "SM-S918B", "SM-A546B", "SM-A146B", "Pixel 8",
                   "Pixel 8 Pro", "Pixel 7", "CPH2451", "M2101K6G", "SM-F731B",
                   "SM-A155F", "2201123G", "CPH2513", "SM-X200"],  # S24U, S23U, A54...
    },
    "ios": {
        "ua_platform": None,  # Safari özel format
        "ch_platform": '"iOS"',
        "screens": [(1170, 2532), (1179, 2556), (844, 390), (1284, 2778)],
        "dpr": [3.0, 3.0, 2.0],
        "cores": [6],
        "memory": [6, 8],
        "mobile": True,
        "tz": ["Europe/Istanbul", "Europe/London", "America/New_York"],
        "ios_versions": ["18_1", "18_0", "17_6_1", "17_5"],
        "models": ["iPhone", "iPhone"],
    },
}

# --- Tarayıcı destek matrisi ve gerçek dünya ağırlıkları (yaklaşık pay)
BROWSERS = {
    "chrome": {"oses": ["windows", "macos", "linux", "android"], "weight": 0.60},
    "edge": {"oses": ["windows", "macos"], "weight": 0.13},
    "safari": {"oses": ["macos", "ios"], "weight": 0.16},
    "firefox": {"oses": ["windows", "macos", "linux", "android"], "weight": 0.05},
}

# locale -> saat dilimi (locale belirtilirse saat dilimi ondan gelir)
LOCALE_TZ = {
    "tr-TR": "Europe/Istanbul",
    "de-DE": "Europe/Berlin", "de-AT": "Europe/Vienna", "de-CH": "Europe/Zurich",
    "en-US": "America/New_York", "en-GB": "Europe/London",
    "fr-FR": "Europe/Paris", "es-ES": "Europe/Madrid", "it-IT": "Europe/Rome",
    "nl-NL": "Europe/Amsterdam", "pl-PL": "Europe/Warsaw", "ru-RU": "Europe/Moscow",
    "pt-BR": "America/Sao_Paulo", "ja-JP": "Asia/Tokyo", "ko-KR": "Asia/Seoul",
    "ar-SA": "Asia/Riyadh",
}


def fetch_latest_versions(timeout=4):
    """Chrome/Edge/Firefox güncel ana sürümlerini canlıdan dener; olmazsa None."""
    out = {}
    try:
        with urllib.request.urlopen(
                "https://versionhistory.googleapis.com/v1/chrome/platforms/win/"
                "channels/stable/versions?pageSize=1", timeout=timeout) as r:
            d = json.loads(r.read().decode())
            v = d.get("versions", [{}])[0].get("version", "")
            m = re.match(r"(\d+)", v)
            if m:
                out["chrome"] = out["edge"] = m.group(1)
    except Exception:
        pass
    try:
        with urllib.request.urlopen(
                "https://product-details.mozilla.org/1.0/firefox_versions.json",
                timeout=timeout) as r:
            d = json.loads(r.read().decode())
            m = re.match(r"(\d+)", d.get("LATEST_FIREFOX_VERSION", ""))
            if m:
                out["firefox"] = m.group(1)
    except Exception:
        pass
    return out


def build_accept_language(locale):
    """locale'den gerçekçi Accept-Language üretir: tr-TR,tr;q=0.9,en-US;q=0.8,en;q=0.7
    İlk değer daima tam locale'dir (en-GB kullanıcısı en-US göndermez)."""
    primary = locale.split("-")[0]
    if locale == "en-US":
        return "en-US,en;q=0.9"
    return f"{locale},{primary};q=0.9,en-US;q=0.8,en;q=0.7"


def sec_ch_ua(browser, major, rng):
    """Chromium sec-ch-ua değeri; greasy-brand sırası gerçek tarayıcılarda da değişkendir."""
    if browser == "edge":
        top = f'"Microsoft Edge";v="{major}", "Chromium";v="{major}", "Not_A Brand";v="24"'
    else:
        top = rng.choice([
            f'"Google Chrome";v="{major}", "Chromium";v="{major}", "Not_A Brand";v="24"',
            f'"Chromium";v="{major}", "Google Chrome";v="{major}", "Not_A Brand";v="24"',
            f'"Google Chrome";v="{major}", "Not_A Brand";v="24", "Chromium";v="{major}"',
        ])
    return top


def generate(browser=None, os_name=None, locale=None, seed=None, versions=None):
    """Tek tutarlı kimlik üretir. Argüman verilmezse gerçekçi rastgele seçim yapar."""
    rng = random.Random(seed if seed is not None else random.getrandbits(64))
    vers = versions or {}

    if os_name and os_name not in PLATFORMS:
        raise SystemExit(f"HATA: bilinmeyen --os '{os_name}' (geçerli: {', '.join(PLATFORMS)})")
    # tarayıcı seç (OS uyumlu)
    if not browser:
        cand = [(b, meta) for b, meta in BROWSERS.items()
                if (not os_name) or (os_name in meta["oses"])]
        total = sum(m["weight"] for _, m in cand)
        pick, acc = rng.random() * total, 0.0
        for b, m in cand:
            acc += m["weight"]
            if pick <= acc:
                browser = b
                break
        browser = browser or "chrome"
    if browser not in BROWSERS:
        raise SystemExit(f"HATA: bilinmeyen --browser '{browser}' (geçerli: {', '.join(BROWSERS)})")
    if not os_name:
        os_name = rng.choice(BROWSERS[browser]["oses"])
    if os_name not in BROWSERS[browser]["oses"]:
        raise SystemExit(f"HATA: {browser} tarayıcısı {os_name} üzerinde çalışmaz "
                        f"(geçerli: {', '.join(BROWSERS[browser]['oses'])})")
    if not locale:
        locale = rng.choice(list(LOCALE_TZ))

    p = PLATFORMS[os_name]
    chrome_major = vers.get("chrome") or FALLBACKS["chrome"]
    firefox_major = vers.get("firefox") or FALLBACKS["firefox"]
    safari_v = FALLBACKS["safari"]
    ios_v = FALLBACKS["ios_safari"]
    accept_language = build_accept_language(locale)

    # --- UA üretimi
    ch_ua = None
    sec_fetch = None
    if browser in ("chrome", "edge"):
        base_plat = p["ua_platform"] or f"Linux; Android {rng.choice(p['android_versions'])}; {rng.choice(p['models'])}"
        name = "Chrome" if browser == "chrome" else "Edge"
        ua = (f"Mozilla/5.0 ({base_plat}) AppleWebKit/537.36 (KHTML, like Gecko) "
              f"Chrome/{chrome_major}.0.0.0 Safari/537.36")
        if browser == "edge":
            ua += f" Edg/{chrome_major}.0.0.0"
        ch_ua = sec_ch_ua(browser, chrome_major, rng)
    elif browser == "firefox":
        if os_name == "android":
            ua = (f"Mozilla/5.0 (Android {rng.choice(p['android_versions'])}; Mobile; "
                  f"rv:{firefox_major}.0) Gecko/{firefox_major}.0 Firefox/{firefox_major}.0")
        else:
            ua = (f"Mozilla/5.0 ({p['ua_platform']}; rv:{firefox_major}.0) "
                  f"Gecko/20100101 Firefox/{firefox_major}.0")
    else:  # safari
        if os_name == "ios":
            iv = rng.choice(PLATFORMS["ios"]["ios_versions"])
            ua = (f"Mozilla/5.0 (iPhone; CPU iPhone OS {iv} like Mac OS X) "
                  f"AppleWebKit/605.1.15 (KHTML, like Gecko) Version/{iv.split('_')[0]}.{iv.split('_')[1] if '_' in iv else 0} "
                  f"Mobile/15E148 Safari/604.1")
        else:
            ua = (f"Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 "
                  f"(KHTML, like Gecko) Version/{safari_v} Safari/605.1.15")

    screen_w, screen_h = rng.choice(p["screens"])
    identity = {
        "tool": PROG, "version": VERSION,
        "browser": browser,
        "browser_version": chrome_major if browser in ("chrome", "edge") else
        (firefox_major if browser == "firefox" else (ios_v if os_name == "ios" else safari_v)),
        "os": os_name,
        "platform": p["ch_platform"].strip('"') if p["ch_platform"] else "Android/iOS",
        "locale": locale,
        "timezone": LOCALE_TZ.get(locale) or rng.choice(p["tz"]),
        "mobile": p["mobile"],
        "screen": {"width": screen_w, "height": screen_h, "dpr": rng.choice(p["dpr"])},
        "hardware_concurrency": rng.choice(p["cores"]),
        "device_memory_gb": rng.choice(p["memory"]),
        "accept_language": accept_language,
        "user_agent": ua,
    }

    # --- Navigasyon başlık seti (gönderim sırası gerçek tarayıcı taklit edilir)
    headers = {"User-Agent": ua}
    if browser in ("chrome", "edge"):
        headers["sec-ch-ua"] = ch_ua
        headers["sec-ch-ua-mobile"] = "?1" if p["mobile"] else "?0"
        headers["sec-ch-ua-platform"] = p["ch_platform"]
    headers["Accept"] = ("text/html,application/xhtml+xml,application/xml;q=0.9,"
                         "image/avif,image/webp,image/apng,*/*;q=0.8,"
                         "application/signed-exchange;v=b3;q=0.7") if browser != "firefox" else \
                        "text/html,application/xhtml+xml,application/xml;q=0.9,image/avif,image/webp,*/*;q=0.8"
    headers["Accept-Language"] = accept_language
    headers["sec-fetch-dest"] = "document"
    headers["sec-fetch-mode"] = "navigate"
    headers["sec-fetch-site"] = "none"
    headers["sec-fetch-user"] = "?1"
    headers["Upgrade-Insecure-Requests"] = "1"
    identity["nav_headers"] = headers
    # API (fetch/XHR) başlık seti
    api_headers = {"User-Agent": ua, "Accept": "application/json, text/plain, */*",
                   "Accept-Language": accept_language}
    if ch_ua:
        api_headers.update({"sec-ch-ua": ch_ua,
                            "sec-ch-ua-mobile": "?1" if p["mobile"] else "?0",
                            "sec-ch-ua-platform": p["ch_platform"]})
    api_headers.update({"sec-fetch-dest": "empty", "sec-fetch-mode": "cors",
                         "sec-fetch-site": "same-origin"})
    identity["api_headers"] = api_headers
    return identity


def format_headers(identity):
    lines = [f"# {identity['browser']} / {identity['os']} — {identity['locale']}"]
    for k, v in identity["nav_headers"].items():
        lines.append(f"{k}: {v}")
    return "\n".join(lines)


def format_curl(identity, url="https://ornek.com/"):
    parts = [f'curl -sSL "{url}" \\\n  --compressed \\']
    for k, v in identity["nav_headers"].items():
        # başlık değerleri çift tırnak içerebilir (sec-ch-ua) → tek tırnakla sarmala
        parts.append(f"  -H '{k}: {v}' \\")
    return "\n".join(parts).rstrip("\\").strip() + "\n"


def format_python(identity, url="https://ornek.com/"):
    hh = json.dumps(identity["nav_headers"], ensure_ascii=False, indent=4)
    return (f"import urllib.request\n"
            f"req = urllib.request.Request({url!r}, headers={hh})\n"
            f"with urllib.request.urlopen(req, timeout=20) as r:\n"
            f"    body = r.read().decode('utf-8', 'replace')\n")


def main():
    ap = argparse.ArgumentParser(
        prog=PROG, description="Tutarlı, gerçekçi tarayıcı kimliği üreteci (sıfır bağımlılık).",
        epilog="Örnek: python3 identity.py --browser chrome --os windows --locale tr-TR")
    ap.add_argument("--browser", choices=list(BROWSERS) + ["auto"],
                    help="tarayıcı (varsayılan: ağırlıklı rastgele)")
    ap.add_argument("--os", choices=list(PLATFORMS) + ["auto"],
                    help="işletim sistemi (varsayılan: rastgele)")
    ap.add_argument("--locale", help="yerel ayar, ör. tr-TR (varsayılan: rastgele)")
    ap.add_argument("--count", type=int, default=1, help="kaç kimlik üret (varsayılan: 1)")
    ap.add_argument("--seed", type=int, help="belirlenimci üretim (test için)")
    ap.add_argument("--format", choices=["json", "headers", "curl", "python"],
                    default="json", help="çıktı biçimi")
    ap.add_argument("--list", action="store_true", help="tarayıcı ağırlık tablosunu göster")
    ap.add_argument("--no-live", action="store_true",
                    help="sürüm sorgulamasını atla (yerleşik değerler)")
    ap.add_argument("--version", action="version", version="%(prog)s " + VERSION)
    args = ap.parse_args()

    if args.list:
        print(f"{'tarayıcı':10s} {'ağırlık':8s} desteklenen OS")
        print("-" * 46)
        for b, m in BROWSERS.items():
            print(f"{b:10s} {m['weight']:<8.2f} {', '.join(m['oses'])}")
        return 0

    versions = {} if args.no_live else fetch_latest_versions()
    results = []
    for i in range(args.count):
        seed = (args.seed + i) if args.seed is not None else None
        ident = generate(args.browser if args.browser != "auto" else None,
                         args.os if args.os != "auto" else None,
                         args.locale, seed, versions)
        results.append(ident)
        if args.format == "json":
            print(json.dumps(ident, ensure_ascii=False, indent=2))
        elif args.format == "headers":
            print(format_headers(ident))
        elif args.format == "curl":
            print(format_curl(ident))
        else:
            print(format_python(ident))
        if args.count > 1 and args.format == "json":
            print()
    return 0


if __name__ == "__main__":
    sys.exit(main())
