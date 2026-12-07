#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
cf_challenge.py — Cloudflare challenge / Turnstile geçiş aracı.

SORU: "sitelere girerkenki cloudflare'yi geçebilecek misin?"

HEDEF SİTELER (2026-12-07 canlı doğrulandı)
-------------------------------------------
  nowsecure.nl                          → CF korumalı (turnstile işaretli)
  scrapingcourse.com/cloudflare-challenge → AKTİF managed challenge (403)
  nopecha.com/demo/turnstile            → Turnstile demo (interaktif)
  2captcha.com/demo/cloudflare-turnstile → Turnstile demo

YÖNTEM (Katman 5+7 kombinasyonu)
--------------------------------
1. Motoru (stealth_combo motorları) WARP/VPN üzerinden başlat
2. Sayfayı İNSANLAŞTIRILMIŞ gezinmeyle aç (human_behavior)
3. Teşhis: "Just a moment..." / "Verify you are human" /
   challenges.cloudflare.com iframe / HTTP 403-503 + cf-mitigated
4. Managed challenge ise: bekle (temiz profil çoğunu otomatik geçirir)
5. Turnstile widget'ı varsa (--solve): iframe konumunu bul, bezier fare
   hamlesiyle checkbox'a tıkla (Theyka/Turnstile-Solver yaklaşımı), bekle,
   tekrar kontrol et
6. Rapor: PASS | AUTO-PASS | CHALLENGE | BLOCKED | ERROR

KULLANIM
--------
  python3 cf_challenge.py check --engine camoufox --vpn warp
  python3 cf_challenge.py check --engine nodriver-hard --vpn warp --solve
  python3 cf_challenge.py check --engine patchright-hard --vpn warp --json cf.json
  python3 cf_challenge.py check --engine ALL --vpn warp        # tüm motorlar
"""

import argparse
import random
import datetime
import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import stealth_browser as sb
import stealth_combo as sc
from human_behavior import human_move, human_click
import asyncio

SITES = {
    "nowsecure": "https://nowsecure.nl/",
    "scrapingcourse": "https://www.scrapingcourse.com/cloudflare-challenge",
    "nopecha": "https://nopecha.com/demo/turnstile",
    "2captcha": "https://2captcha.com/demo/cloudflare-turnstile",
}

# Teşhis işaretleri — DİLE BAĞIMSIZ yapısal marker'lar (HTML kaynağında
# aranır; CF challenge metni ziyaretçi diline göre Çince/İspanyolca da olabilir!
# 2026-12-07 canlı yakalandı: camoufox'ta sayfa '正在執行安全驗證' gösterdi).
# DİKKAT: 'cdn-cgi/challenge-platform' GEÇİLMİŞ sayfalarda da VAR (CF
# beacon script'i) → false-positive verir; buraya KOYULMAZ. Yalnız challenge
# sayfasında görünen yapılar kullanılır:
MARKERS_HTML = [
    "_cf_chl_opt",                          # challenge sayfası config'i
    # NOT: 'cf-chl-widget' GEÇİLMİŞ sayfada DOM'da kalıyor (nowsecure.nl
    # canlı testinde kanıtlandı: içerik gelmiş ama div duruyor) → kullanma!
]
MARKERS_TEXT = [
    "just a moment", "verify you are human", "checking your browser",
    "attention required", "verify you are human",
    "正在执行安全验证", "正在執行安全驗證",          # zh-CN / zh-TW
    "realizando una verificación",        # es
    "vérification de sécurité",           # fr
    "güvenlik doğrulaması",               # tr
]


def _is_challenge(page):
    """(True, hint) — challenge var mı? Dile bağımsız."""
    try:
        html = page.content()
    except Exception:
        html = ""
    for m in MARKERS_HTML:
        if m in html:
            return True, f"html:{m[:28]}"
    try:
        flat = (page.title() or "").lower() + "\n" + \
            (page.evaluate("() => document.body.innerText") or "")[:4000].lower()
    except Exception:
        flat = ""
    for m in MARKERS_TEXT:
        if m in flat:
            return True, f"text:{m[:28]}"
    return False, "içerik"


def _turnstile_token(page):
    """Turnstile çözüldüyse token dolu olur (demo sayfaları için kanıt)."""
    try:
        val = page.locator("[name=cf-turnstile-response]").first \
            .input_value(timeout=2000)
        return bool(val)
    except Exception:
        return False


def log(msg):
    print(f"[{datetime.datetime.now().strftime('%H:%M:%S')}] {msg}", flush=True)


def page_state(page):
    """Sayfanın challenge durumu: (is_challenge, hint) — dile bağımsız."""
    return _is_challenge(page)


def solve_turnstile(page, timeout=40, demo=False):
    """Theyka/Turnstile-Solver yaklaşımı: iframe konumuna insan tıklaması.

    demo=True → başarı kanıtı: [name=cf-turnstile-response] token'ı dolar
    demo=False → başarı kanıtı: challenge marker'ları HTML'den kaybolur
    """
    t0 = time.time()
    try:
        loc = page.locator("iframe[src*='challenges.cloudflare.com']").first
        box = loc.bounding_box(timeout=10000)
        if not box:
            return False, "iframe kutusu yok"
        # Turnstile checkbox konumu: widget'ın SOL-ortası (~27px içeriden),
        # alt-orta DEĞİL (2026-12-07 canlı: alt-orta tıkı token üretmedi)
        targets = [
            (box["x"] + 27, box["y"] + box["height"] / 2),
            (box["x"] + box["width"] / 2, box["y"] + box["height"] / 2),
        ]
        from human_behavior import human_move_sync
        for (tx, ty) in targets:
            human_move_sync(page, tx, ty)
            time.sleep(0.25)
            page.mouse.click(tx, ty)
            t_click = time.time()
            while time.time() - t_click < 15:
                if demo and _turnstile_token(page):
                    return True, f"token alındı (tık @ {tx:.0f},{ty:.0f})"
                if not demo:
                    ok, _ = _is_challenge(page)
                    if not ok:
                        return True, "tık sonrası geçildi"
                time.sleep(1.5)
            if demo and _turnstile_token(page):
                return True, f"token alındı (tık @ {tx:.0f},{ty:.0f})"
        return False, "iki konum da yeterli olmadı"
    except Exception as e:
        return False, f"solve hatası: {type(e).__name__}: {str(e)[:80]}"


def wait_auto(page, timeout=45, demo=False):
    """Managed challenge otomatik geçer mi? Bekle (dil bağımsız teşhis).

    demo=True → token dolmasını bekle; değilse marker'ların kaybolmasını.
    """
    t0 = time.time()
    while time.time() - t0 < timeout:
        if demo:
            if _turnstile_token(page):
                return True, f"token otomatik geldi ({round(time.time()-t0)}s)"
        else:
            ok, hint = _is_challenge(page)
            if not ok:
                return True, f"otomatik geçti ({round(time.time()-t0)}s)"
        time.sleep(2)
    return False, "zaman aşımı"


# Turnstile DEMO sayfaları: sayfanın kendisi challenge'dır; başarı = token
DEMO_SITES = {"nopecha", "2captcha"}


def test_site(engine_name, vpn, site_key, url, solve=True, humanize=True):
    eng_fn = sc.resolve_engine(engine_name)
    proxy = sc.VPNS.get(vpn, vpn) if vpn and vpn != "none" else None
    t0 = time.time()
    sess = None
    demo = site_key in DEMO_SITES
    try:
        sess = eng_fn(proxy, "windows")
        page = getattr(sess, "page", None)
        if page is None:
            return {"site": site_key, "status": "SKIP",
                    "detail": "motor playwright-page API vermiyor (nodriver)",
                    "sec": round(time.time() - t0, 1)}
        # 1) insanlaştırılmış açılış (hata olursa düz goto)
        #    NOT: sync playwright page'i asyncio.run içinde kullanılamaz
        #    (camoufox sync API kendi loop'unu kurar) → sync insanlaştırma
        try:
            from human_behavior import HumanPage
            hp = HumanPage(page)
            page.goto(url, wait_until="domcontentloaded", timeout=90000)
            hp.move(page.viewport_size["width"] // 2,
                    page.viewport_size["height"] // 2)
            hp.scroll(random.randint(80, 200))
            time.sleep(3)
        except Exception:
            sess.goto(url, settle=6)
        # 2) teşhis
        ok, hint = page_state(page)
        if demo:
            # demo sayfası: token gelmiş mi?
            if _turnstile_token(page):
                return {"site": site_key, "status": "AUTO-PASS",
                        "detail": "token otomatik geldi", "sec": round(time.time() - t0, 1)}
        elif not ok:
            return {"site": site_key, "status": "PASS",
                    "detail": f"direkt içerik ({hint})",
                    "sec": round(time.time() - t0, 1)}
        # 3) çözüm denemeleri
        passed, how = wait_auto(page, 45, demo=demo)
        if passed:
            status, detail = "AUTO-PASS", how
        elif solve:
            solved, how = solve_turnstile(page, demo=demo)
            status, detail = ("SOLVED", how) if solved else \
                ("CHALLENGE", f"turnstile: {how}")
        else:
            status, detail = "BLOCKED", f"{hint} — otomatik geçemedi"
        return {"site": site_key, "status": status, "detail": detail,
                "sec": round(time.time() - t0, 1)}
    except Exception as e:
        return {"site": site_key, "status": "ERROR",
                "detail": f"{type(e).__name__}: {str(e)[:120]}",
                "sec": round(time.time() - t0, 1)}
    finally:
        if sess:
            try:
                sess.close()
            except Exception:
                pass


async def _human_nav(page, url):
    from human_behavior import humanize_navigate
    await humanize_navigate(page, url, settle=4)


def _nav_ok(sess, url):
    return True


# ---------------------------------------------------------------------------
# playwright-captcha ClickSolver (2026-12 güncel, PyPI 0.1.5, 376★)
# Ücretsiz + LOKAL: tarayıcının stealth'ine güvenerek widget'ı tıklar.
# Cloudflare Interstitial + Turnstile destekli; camoufox/patchright/playwright
# FrameworkType'ları var. NOT: async_api sayfası ister → async oturum açar.
# ---------------------------------------------------------------------------

async def _async_token(page):
    """cf-turnstile-response token dolu mu? (async sayfa)"""
    try:
        val = await page.locator("[name=cf-turnstile-response]").first \
            .input_value(timeout=2000)
        return bool(val)
    except Exception:
        return False


def test_site_pwcaptcha(engine_name, vpn, site_key, url, base_engine="camoufox"):
    """Async oturum + playwright-captcha ClickSolver ile challenge çözümü."""
    proxy = sc.VPNS.get(vpn, vpn) if vpn and vpn != "none" else None
    t0 = time.time()
    try:
        from playwright_captcha import (CaptchaType, ClickSolver,
                                        FrameworkType)
    except ImportError:
        return {"site": site_key, "status": "SKIP",
                "detail": "pip install playwright-captcha", "sec": 0}

    async def run():
        import asyncio as aio
        fw = {"camoufox": FrameworkType.CAMOUFOX,
              "patchright-hard": FrameworkType.PATCHRIGHT,
              "patchright": FrameworkType.PATCHRIGHT}.get(engine_name,
                                                           FrameworkType.PLAYWRIGHT)
        if base_engine == "camoufox":
            from camoufox.async_api import AsyncCamoufox
            cm_kwargs = {"i_know_what_im_doing": True, "geoip": True,
                         "os": "windows", "headless": "virtual"}
            if proxy:
                cm_kwargs["proxy"] = {"server": proxy}
            async with AsyncCamoufox(**cm_kwargs) as browser:
                page = await browser.new_page()
                async with ClickSolver(framework=FrameworkType.CAMOUFOX,
                                      page=page) as solver:
                    await page.goto(url, wait_until="domcontentloaded")
                    await page.wait_for_timeout(4000)
                    try:
                        res1 = await solver.solve_captcha(
                            captcha_container=page,
                            captcha_type=CaptchaType.CLOUDFLARE_INTERSTITIAL)
                    except Exception:
                        res1 = None
                    title = await page.title()
                    token = await _async_token(page)
                    return res1, title, (await page.content())[:3000], token
        else:
            from patchright.async_api import async_playwright
            xvfb = sb.Xvfb(1920, 1080)
            xvfb.start()
            try:
                async with async_playwright() as pw:
                    chrome_bin, _ = sb._chrome_binary()
                    args = ["--enable-unsafe-swiftshader",
                            "--force-webrtc-ip-handling-policy="
                            "disable_non_proxied_udp"]
                    lk = {"headless": False, "executable_path": chrome_bin,
                          "args": args}
                    if proxy:
                        lk["proxy"] = {"server": proxy}
                    browser = await pw.chromium.launch(**lk)
                    page = await browser.new_page(
                        locale="en-US", timezone_id="Europe/Istanbul")
                    async with ClickSolver(framework=fw, page=page) as solver:
                        await page.goto(url, wait_until="domcontentloaded")
                        await page.wait_for_timeout(4000)
                        try:
                            res1 = await solver.solve_captcha(
                                captcha_container=page,
                                captcha_type=CaptchaType.CLOUDFLARE_INTERSTITIAL)
                        except Exception:
                            res1 = None
                        title = await page.title()
                        token = await _async_token(page)
                        return res1, title, (await page.content())[:3000], token
            finally:
                xvfb.stop()

    try:
        res1, title, content, token = asyncio.run(run())
        # SERT sınıflandırma (demo = token kanıtı şart):
        if res1 is True or token:
            status = "SOLVED" if res1 is True else "AUTO-PASS"
        elif site_key in DEMO_SITES:
            status = "CHALLENGE"   # token yok → çözülmemiş
        else:
            content_chl = "_cf_chl_opt" in (content or "") or \
                "正在执行安全验证" in (content or "") or \
                "正在執行安全驗證" in (content or "") or \
                "just a moment" in (title or "").lower()
            status = "CHALLENGE" if content_chl else "AUTO-PASS"
        return {"site": site_key, "status": status,
                "detail": f"pw-captcha: {res1} | token: {token} | "
                          f"title: {title[:36]}",
                "sec": round(time.time() - t0, 1)}
    except Exception as e:
        # CaptchaDetectionError: iframe yok = çözülecek challenge yok;
        # sayfa içeriği zaten gelmiş olabilir → AUTO-PASS say
        msg = str(e)
        if "iframes not found" in msg or "CaptchaDetection" in type(e).__name__:
            return {"site": site_key, "status": "AUTO-PASS",
                    "detail": "challenge bulunamadı (zaten geçilmiş)",
                    "sec": round(time.time() - t0, 1)}
        return {"site": site_key, "status": "ERROR",
                "detail": f"{type(e).__name__}: {msg[:120]}",
                "sec": round(time.time() - t0, 1)}


def cmd_check(args):
    engines = list(sc.ALL_ENGINES.keys()) if args.engine == "ALL" \
        else [args.engine]
    sites = list(SITES.keys()) if args.sites == "all" \
        else args.sites.split(",")
    all_results = {}
    for engine in engines:
        print(f"\n===== {engine} @ {args.vpn or 'direkt'} =====")
        all_results[engine] = []
        for key in sites:
            url = SITES.get(key, key)
            if args.solver == "pwcaptcha":
                base = "camoufox" if engine in ("camoufox", "camoufox-hard") \
                    else "chromium"
                r = test_site_pwcaptcha(engine, args.vpn, key, url, base)
            else:
                r = test_site(engine, args.vpn, key, url, solve=args.solve)
            mark = {"PASS": "TAMAM", "AUTO-PASS": "OTOMATİK", "SOLVED": "ÇÖZÜLDÜ",
                    "CHALLENGE": "ENGEL", "BLOCKED": "BLOCKED",
                    "SKIP": "ATLA", "ERROR": "HATA"}[r["status"]]
            log(f"  {key:16s} {mark:10s} {r['detail'][:60]} ({r['sec']}s)")
            all_results[engine].append(r)
        ok = sum(1 for r in all_results[engine]
                 if r["status"] in ("PASS", "AUTO-PASS", "SOLVED"))
        print(f"  → {engine}: {ok}/{len(sites)} geçti")
    if args.json:
        os.makedirs(os.path.dirname(os.path.abspath(args.json)), exist_ok=True)
        with open(args.json, "w") as f:
            json.dump({"ts": datetime.datetime.now().isoformat(),
                       "results": all_results}, f, ensure_ascii=False, indent=1)
        print(f"JSON: {args.json}")


def main():
    ap = argparse.ArgumentParser(prog="cf_challenge.py")
    ap.add_argument("cmd", choices=["check"], help="challenge testi")
    ap.add_argument("--engine", default="camoufox",
                    help="stealth_combo motoru | ALL")
    ap.add_argument("--vpn", default=None,
                    help="none | warp | opera | hola")
    ap.add_argument("--sites", default="all",
                    help="all | nowsecure,scrapingcourse,nopecha,2captcha")
    ap.add_argument("--solve", action="store_true",
                    help="Turnstile'e insan tıklaması dene")
    ap.add_argument("--solver", default="human",
                    choices=["human", "pwcaptcha"],
                    help="human: kendi bezier tıklayıcımız | pwcaptcha: "
                         "playwright-captcha ClickSolver")
    ap.add_argument("--json", default=None)
    args = ap.parse_args()
    cmd_check(args)


if __name__ == "__main__":
    main()
