#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
turnstile_solver.py — İnteraktif Cloudflare Turnstile kırıcı (tur-12).

SORU: "(b) interaktif Turnstile kırıcı (bezier tık + solver hibrit,
'her zaman challenge' modunun kilidi)" — seçilen duvar.

YAKLAŞIM (3 aşamalı merdiven — insandan makineye):
  1. BEKLE: temiz oturum + temiz IP çoğu managed challenge'ı otomatik geçirir
     (tur-3 dersi: "challenge çözmek değil challenge'a düşmemek").
  2. BEZIER TIK: widget sunulduysa insan fare yolu (human_behavior bezier +
     mikro titreşim + çoklu hedef noktası) ile checkbox'a tıkla.
  3. SOLVER HİBRİT: tık yetmediyse 2captcha API (method=turnstile) ile
     token al, sayfaya inject et. (env TWOCAPTCHA_API_KEY ya da --key)

tur-12 keşfi — İKİ KATMANLI kalkan (turkmmo gerçek hedefte çözüldü):
  Katman-1 CF managed challenge (cf_clearance) → auto-geçiş (~4sn, zoo camoufox)
  Katman-2 ORIGIN splash (ör. wssplashchk): JS 5sn-reload dansı + çerez;
     tarayıcıda dans edip çerezi oturuma katmak ŞART — curl tek başına
     asla geçemez, ama çerez oturuma katılınca curl istek hızında akar.

KULLANIM
--------
  # tam hat: launch → challenge merdiveni → origin splash → session.json
  python3 turnstile_solver.py solve https://forum.turkmmo.com/ \
      --engine camoufox --proxy warp --out session.json

  # tarayıcısız 2captcha token (böylece hibritin 3. basamağı ayrı ölçülür)
  python3 turnstile_solver.py token https://forum.turkmmo.com/giris-yap/register \
      --sitekey 0x4AAAAAAA9xm6jQMi2e88Rv

  # sayfada widget/sitekey keşfi (browsersiz, mevcut oturumla)
  python3 turnstile_solver.py probe https://forum.turkmmo.com/giris-yap/register \
      --session session.json --proxy warp

ÇIKTI (session.json, request_stealth.py get --session uyumlu):
  user_agent, impersonate, cookies (cf_clearance + origin splash çerezi
  DAHİL — tur-11 regression'ının tamircisi), headers, ja3.

KANIT (tur-12): forum.turkmmo.com iki katman → 8 çerez → curl_cffi
HTTP 200 · 1.038.426 bayt 'Oyun Forumu | Turkmmo' (evidence/turnstile/).
"""

import argparse
import json
import os
import random
import re
import sys
import time
from datetime import datetime

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import human_behavior as hb  # bezier fare (repo içi, tur-2 kanıtlı)

PROG = "turnstile_solver.py"
VERSION = "1.0.0"
EVIDIR = os.path.join(HERE, "evidence", "turnstile")

# ---------------------------------------------------------------- yardım --

def log(msg):
    print(f"[{datetime.now().strftime('%H:%M:%S')}] {msg}", flush=True)


def _save_evidence(tag, data):
    os.makedirs(EVIDIR, exist_ok=True)
    out = os.path.join(EVIDIR, f"{tag}.json")
    with open(out, "w", encoding="utf-8") as f:
        json.dump(data, f, ensure_ascii=False, indent=1)
    return out

# ------------------------------------------------- teşhis (dil bağımsız) --

SPLASH_MARKERS = ["请稍候", "請稍候", "just a moment", "verify you are human",
                  "checking your browser", "performing security verification",
                  "bir saniye", "doğrulanıyor"]


def page_kind(page):
    """Sayfanin anlık durumu: 'challenge' | 'splash' | 'gercek' | 'bilinmiyor'."""
    try:
        title = (page.title() or "").lower()
        html = page.content()
    except Exception:
        return "bilinmiyor", 0, ""
    n = len(html)
    if any(m in title for m in SPLASH_MARKERS):
        return "splash", n, title
    if ("_cf_chl_opt" in html or "challenge-platform" in html
            or "cf-mitigated" in html[:2000]):
        return "challenge", n, title
    # 5sn-reload origin splash imzası (setTimeout + location.reload)
    if n < 20000 and "location.reload" in html and "setTimeout" in html:
        return "splash", n, title
    if n > 40000:
        return "gercek", n, title
    return "bilinmiyor", n, title


def widget_state(page):
    """Turnstile widget durumu: (kutu_var_mi, kutu, sitekey, token_uzunluk).

    tur-12 dersi: 2025+ Turnstile iframe'i KAPALI shadow root'a render eder →
    document.querySelectorAll('iframe') onu GÖREMEZ (2captcha demo başarısızlığının
    nedeni). Bu yüzden ikili strateji:
      1. açık iframe (eski/uyumlu siteler)
      2. .cf-turnstile / [data-sitekey] KONTEYNER kutusu — kapalı shadow
         içinden görsel widget'ın koordinatını konteyner taşır (kanıt:
         lokal 3x test anahtarı — 300x69 kutu @ t+2.5sn)
    """
    box = None
    try:
        loc = page.locator("iframe[src*='challenges.cloudflare.com']").first
        box = loc.bounding_box(timeout=1200)
    except Exception:
        box = None
    if not box:
        try:
            loc = page.locator(".cf-turnstile, [data-sitekey]").first
            box = loc.bounding_box(timeout=1200)
            # konteyner gerçekten render olmuş mu? (0x0 = script henüz çalışmadı)
            if box and (box.get("width", 0) < 100 or box.get("height", 0) < 20):
                box = None
        except Exception:
            box = None
    sitekey = None
    token_len = -1
    try:
        sitekey = page.evaluate("""() => {
            const el = document.querySelector('[data-sitekey]');
            if (el) return el.getAttribute('data-sitekey');
            const m = document.documentElement.outerHTML
                .match(/sitekey["'\\s:=]+(0x[0-9A-Za-z_-]{15,45})/);
            return m ? m[1] : null;
        }""")
    except Exception:
        pass
    try:
        token_len = page.evaluate(
            "() => { const i = document.querySelector('[name=\"cf-turnstile-response\"]');"
            " return i ? (i.value||'').length : -1; }")
    except Exception:
        pass
    return box is not None, box, sitekey, token_len


# --------------------------------------------- 2. BASAMAK: bezier tıklama --

def human_click_widget(page, box, max_round=3):
    """Widget'a insan tıklaması — çoklu hedef + bekleme + tekrar.

    cf_challenge.py'de kanıtlanmış Theyka yaklaşımının üretimleştirilmiş
    hali: birincil hedef checkbox SOL-orta (~27px içeriden); tur-12'de
    genişletildi: rastgele giriş noktası + insan duraklamaları + 3 tur.
    """
    targets = [
        (box["x"] + 27, box["y"] + box["height"] / 2),          # checkbox (kanıtlı)
        (box["x"] + box["width"] / 2, box["y"] + box["height"] / 2),
        (box["x"] + 27 + random.uniform(-4, 4), box["y"] + box["height"] / 2
         + random.uniform(-3, 3)),
    ]
    for tur in range(1, max_round + 1):
        for (tx, ty) in targets:
            try:
                # önce rastgele bir noktaya süzül (insanlar widget'ı öyle bulur)
                rx = box["x"] + random.uniform(-60, box["width"] + 60)
                ry = box["y"] + random.uniform(-40, box["height"] + 40)
                hb.human_move_sync(page, rx, ry)
                time.sleep(random.uniform(0.2, 0.7))
                hb.human_move_sync(page, tx, ty)
                time.sleep(random.uniform(0.05, 0.25))
                page.mouse.click(tx, ty)
            except Exception as e:
                log(f"  tık hatası: {type(e).__name__} {str(e)[:60]}")
                continue
            log(f"  tur-{tur} tık @ ({tx:.0f},{ty:.0f}) → bekle")
            t0 = time.time()
            while time.time() - t0 < 12:
                _, _, _, tok = widget_state(page)
                kind, n, _ = page_kind(page)
                if tok and tok > 20:
                    return True, f"token alındı (tur-{tur} tık @ {tx:.0f},{ty:.0f})"
                if kind == "gercek":
                    return True, f"tık sonrası sayfa geçti (tur-{tur})"
                time.sleep(1.2)
        # yeni tur öncesi taze widget: sayfayı yeniden yükle
        try:
            page.reload(timeout=30000)
            time.sleep(2.5)
        except Exception:
            pass
    return False, f"{max_round} tur tık yetersiz kaldı"


# ------------------------------------------- 3. BASAMAK: 2captcha hibrit --

def twocaptcha_turnstile(sitekey, pageurl, api_key, timeout=150, proxies=None):
    """Browsersız Turnstile token (2captcha in.php/res.php).

    Döndürdüğü token form POST'unda cf-turnstile-response alanına konur ya
    da sayfada turnstile callback'i ile inject edilir. Anahtar kaynakları:
    env TWOCAPTCHA_API_KEY ya da argüman.
    """
    import requests
    if not api_key:
        api_key = os.environ.get("TWOCAPTCHA_API_KEY", "")
    if not api_key:
        return None, "TWOCAPTCHA_API_KEY yok — 3. basamak pasif"
    try:
        r = requests.post("https://2captcha.com/in.php", data={
            "key": api_key, "method": "turnstile", "sitekey": sitekey,
            "pageurl": pageurl, "json": 1}, timeout=30, proxies=proxies)
        j = r.json()
        if j.get("status") != 1:
            return None, f"in.php ret: {j}"
        cid = j["request"]
        log(f"  2captcha görevi: {cid} → poll")
        t0 = time.time()
        while time.time() - t0 < timeout:
            time.sleep(6)
            r2 = requests.get("https://2captcha.com/res.php", params={
                "key": api_key, "action": "get", "id": cid, "json": 1},
                timeout=30, proxies=proxies)
            j2 = r2.json()
            if j2.get("status") == 1:
                return j2["request"], f"2captcha token {round(time.time()-t0)}sn"
            if "CAPCHA_NOT_READY" not in str(j2.get("request")):
                return None, f"res.php ret: {j2}"
        return None, "2captcha zaman aşımı"
    except Exception as e:
        return None, f"2captcha hatası: {type(e).__name__} {str(e)[:80]}"


def inject_token(page, token, sitekey=None):
    """Token'ı sayfaya inject et + görünür işaretleme (callback tetikle)."""
    try:
        page.evaluate("""(tok) => {
            let i = document.querySelector('[name="cf-turnstile-response"]');
            if (!i) { i = document.createElement('input');
                      i.name = 'cf-turnstile-response'; i.type = 'hidden';
                      document.body.appendChild(i); }
            i.value = tok;
            i.dispatchEvent(new Event('input', {bubbles: true}));
            i.dispatchEvent(new Event('change', {bubbles: true}));
            if (window.turnstile) { try { window.turnstile
                .getResponse && (window.__inj = window.turnstile.getResponse()); } catch(e){} }
        }""", token)
        return True, "token inject edildi (input+change event)"
    except Exception as e:
        return False, f"inject hatası: {type(e).__name__} {str(e)[:60]}"

# -------------------------------------------- origin splash dansı (kat-2) --

def wait_origin_splash(page, timeout=30):
    """Origin splash (wssplashchk tarzı) 5sn-reload dansını bekle ve bitir.

    Başarı = gerçek içerik (>40KB) VEYA 12sn stabil durum VEYA
    location.reload imzası kayboldu. Bu katmanı curl ASLA geçemez;
    çerezin oturuma katılması burada olur (tur-12 dersi).
    """
    t0 = time.time()
    last = None
    stable_since = None
    while time.time() - t0 < timeout:
        kind, n, title = page_kind(page)
        ck = [c["name"] for c in page.context.cookies()]
        if kind == "gercek":
            return True, f"gerçek içerik ({n} bayt · {len(ck)} çerez)"
        if last == (kind, n):
            if stable_since is None:
                stable_since = time.time()
            elif time.time() - stable_since > 12:
                return True, f"splash stabil bitti ({kind}/{n} bayt · {len(ck)} çerez)"
        else:
            stable_since = None
            last = (kind, n)
        time.sleep(3)
    return False, f"splash zaman aşımı (son: {last})"

# --------------------------------------------------- tam çözüm hattı ------

def solve(url, engine="camoufox", proxy="warp", out=None, timeout=90,
          want_click=True, key=None, headless_default=None):
    """Full pipeline: launch → challenge merdiveni → splash → session."""
    import stealth_combo as sc
    import request_stealth as rs
    if proxy in ("", "none", None):
        px = None
    else:
        px = rs.browser_proxy_url(proxy)
    log(f"motor: {engine} · proxy: {px or 'yok'} · hedef: {url}")
    eng_fn = sc.resolve_engine(engine)
    sess = eng_fn(px, "windows")
    page = getattr(sess, "page", None)
    if page is None:
        try:
            sess.close()
        except Exception:
            pass
        return {"ok": False, "detail": "motor playwright-page vermiyor"}

    R = {"url": url, "engine": engine, "proxy": px or "direct", "tur": 12,
         "basamaklar": []}
    t0 = time.time()
    try:
        page.goto(url, timeout=90000, wait_until="domcontentloaded")
        # --- 1. BASAMAK: bekle (auto-geçiş) ---
        t1 = time.time()
        auto = False
        while time.time() - t1 < min(30, timeout / 2):
            kind, n, title = page_kind(page)
            ck = [c["name"] for c in page.context.cookies()]
            if kind == "gercek" or ("cf_clearance" in ck and kind != "challenge"):
                auto = True
                break
            time.sleep(2)
        kind, n, _ = page_kind(page)
        if auto:
            R["basamaklar"].append({"basamak": 1, "ad": "oto-geçiş",
                                     "sonuc": f"OK ({round(time.time()-t1)}sn)"})
            log(f"[1] oto-geçiş OK ({round(time.time()-t1)}sn · {kind}/{n} bayt)")
        else:
            R["basamaklar"].append({"basamak": 1, "ad": "oto-geçiş",
                                     "sonuc": f"yetersiz ({kind}/{n} bayt)"})
            log(f"[1] oto-geçiş yetersiz → basamak-2 tık")
            # --- 2. BASAMAK: bezier tık ---
            if want_click:
                var, box, sitekey, tok = widget_state(page)
                if var and box:
                    log(f"[2] widget VAR · kutu={box['width']:.0f}x{box['height']:.0f} · sitekey={sitekey}")
                    ok, detay = human_click_widget(page, box)
                    R["basamaklar"].append({"basamak": 2, "ad": "bezier-tık",
                                             "sonuc": detay, "ok": ok})
                    log(f"[2] bezier-tık: {detay}")
                    if not ok:
                        # --- 3. BASAMAK: 2captcha ---
                        if not sitekey:
                            _, _, sitekey, _ = widget_state(page)
                        if sitekey and (key or os.environ.get("TWOCAPTCHA_API_KEY")):
                            tokk, det = twocaptcha_turnstile(sitekey, url, key)
                            log(f"[3] 2captcha: {det}")
                            if tokk:
                                iok, idet = inject_token(page, tokk)
                                R["basamaklar"].append(
                                    {"basamak": 3, "ad": "2captcha-hibrit",
                                     "sonuc": f"{det}; {idet}", "ok": True})
                        else:
                            log("[3] 2captcha pasif (anahtar yok ya da sitekey yok)")
                            R["basamaklar"].append(
                                {"basamak": 3, "ad": "2captcha-hibrit",
                                 "sonuc": "pasif: anahtar/sitekey yok"})
                else:
                    log("[2] widget sunulmadı — 40sn'ye kadar bekleyip tekrar bak")
                    for _ in range(8):
                        time.sleep(5)
                        var, box, sitekey, tok = widget_state(page)
                        kind2, n2, _ = page_kind(page)
                        if var and box:
                            ok, detay = human_click_widget(page, box)
                            R["basamaklar"].append({"basamak": 2, "ad": "bezier-tık (geç geldi)",
                                                     "sonuc": detay, "ok": ok})
                            log(f"[2] geç gelen widget'a tık: {detay}")
                            if ok:
                                break
                        if kind2 == "gercek":
                            break
        # --- form-içi widget süpürmesi (kayıt formu / demo sayfası) ---
        # Sayfa "gerçek" olabilir ama içinde henüz çözülmemiş bir Turnstile
        # form widget'ı duruyor olabilir (ör. turkmmo kayıt formu) → tıkla.
        var, box, sitekey, tok = widget_state(page)
        if var and box and (tok is None or tok < 20):
            log(f"[form] açık widget var · sitekey={sitekey} · token boş → tık")
            ok2, det2 = human_click_widget(page, box)
            R["basamaklar"].append({"basamak": 2, "ad": "form-widget-tık",
                                     "sonuc": det2, "ok": ok2})
            log(f"[form] {det2}")
            if not ok2 and sitekey and (key or os.environ.get("TWOCAPTCHA_API_KEY")):
                tokk, det = twocaptcha_turnstile(sitekey, url, key)
                log(f"[3] 2captcha: {det}")
                if tokk:
                    iok, idet = inject_token(page, tokk)
                    R["basamaklar"].append({"basamak": 3, "ad": "2captcha-hibrit",
                                             "sonuc": f"{det}; {idet}", "ok": True})
        else:
            var2, box2, sk2, tok2 = widget_state(page)
            if tok2 and tok2 > 20:
                log(f"[form] widget zaten token'lı (uzunluk {tok2}) — tık gerekmedi")

        # --- origin splash dansı ---
        kind, n, _ = page_kind(page)
        if kind != "gercek":
            log(f"[splash] origin kalkanı dansı ({kind}/{n} bayt)...")
            ok, det = wait_origin_splash(page, timeout=35)
            log(f"[splash] {det}")
            R["origin_splash"] = det
        else:
            R["origin_splash"] = "gerekmedi"

        # --- oturum yakala ---
        kind, n, title = page_kind(page)
        cookies = page.context.cookies()
        ua = page.evaluate("() => navigator.userAgent")
        navlang = page.evaluate("() => navigator.language")
        ck_names = [c["name"] for c in cookies]
        ok = kind == "gercek" or len(cookies) >= 2
        R.update({
            "ok": ok, "durum": kind, "boyut": n, "baslik": title[:60],
            "user_agent": ua, "impersonate": "chrome" if "Chrome" in ua else "firefox",
            "nav_lang": navlang, "cookie_adlari": ck_names,
            "cf_clearance": "cf_clearance" in ck_names, "sn": round(time.time() - t0, 1),
        })
        if out:
            with open(out, "w", encoding="utf-8") as f:
                json.dump({
                    "engine": engine, "proxy": px or "direct", "url": url,
                    "ts": time.strftime("%Y-%m-%d %H:%M:%S"),
                    "user_agent": ua,
                    "impersonate": "chrome" if "Chrome" in ua else "firefox",
                    "cookies": cookies,
                    "headers": {"Accept-Language": navlang or "tr-TR"},
                    "cf_clearance": "cf_clearance" in ck_names,
                    "solver": f"{PROG} v{VERSION} tur-12",
                }, f, ensure_ascii=False, indent=1)
            log(f"session -> {out} ({len(cookies)} çerez)")
        ev = _save_evidence(
            f"SOLVE_{re.sub(r'[^a-z0-9]+', '_', url.split('//')[1])[:40]}_{int(time.time())}",
            R)
        log(f"[sonuç] durum={kind} · boyut={n} · çerez={len(cookies)} · "
            f"cf_clearance={R['cf_clearance']} · {R['sn']}sn")
        log(f"[kanıt] {ev}")
        return R
    finally:
        try:
            sess.close()
        except Exception:
            pass


# --------------------------------------------------------------- CLI ------

def cmd_token(args):
    tok, det = twocaptcha_turnstile(args.sitekey, args.url, args.key)
    print(f"sonuç: {det}")
    if tok:
        print(f"token: {tok[:40]}... (uzunluk {len(tok)})")
    return 0 if tok else 1


def cmd_probe(args):
    """Sayfada widget/sitekey keşfi — mevcut oturumla browsersız."""
    import requests
    from curl_cffi import requests as creq
    h = {}
    ck = {}
    if args.session:
        s = json.load(open(args.session, encoding="utf-8"))
        h = {"User-Agent": s["user_agent"],
             "Accept-Language": s.get("headers", {}).get("Accept-Language", "tr-TR")}
        ck = {c["name"]: c["value"] for c in s.get("cookies", [])}
    px = None
    if args.proxy == "warp":
        px = {"http": "socks5h://127.0.0.1:1080", "https": "socks5h://127.0.0.1:1080"}
    r = creq.get(args.url, headers=h, cookies=ck, proxies=px,
                 impersonate=s.get("impersonate", "firefox") if args.session else "firefox",
                 timeout=45)
    t = r.text
    keys = re.findall(r'data-sitekey="([^"]+)"', t) or \
        re.findall(r'(0x[0-9A-Za-z_-]{15,45})', t)
    print(f"HTTP {r.status_code} · {len(t)} bayt · widget-sitekey: {keys[:3]}")
    return 0


def cmd_solve(args):
    R = solve(args.url, engine=args.engine, proxy=args.proxy, out=args.out,
              timeout=args.timeout, want_click=not args.no_click, key=args.key)
    return 0 if R.get("ok") else 1


def main():
    ap = argparse.ArgumentParser(prog=PROG, description=__doc__.split("\n")[1])
    ap.add_argument("--version", action="version", version=VERSION)
    sub = ap.add_subparsers(dest="cmd", required=True)

    s = sub.add_parser("solve", help="tam hat: challenge merdiveni + session.json")
    s.add_argument("url")
    s.add_argument("--engine", default="camoufox")
    s.add_argument("--proxy", default="warp")
    s.add_argument("--timeout", type=int, default=90)
    s.add_argument("--out", default=None)
    s.add_argument("--no-click", action="store_true", help="sadece bekle, tıklama")
    s.add_argument("--key", default=os.environ.get("TWOCAPTCHA_API_KEY"))
    s.set_defaults(fn=cmd_solve)

    t = sub.add_parser("token", help="browsersız 2captcha Turnstile token")
    t.add_argument("url")
    t.add_argument("--sitekey", required=True)
    t.add_argument("--key", default=os.environ.get("TWOCAPTCHA_API_KEY"))
    t.set_defaults(fn=cmd_token)

    p = sub.add_parser("probe", help="sayfada widget/sitekey keşfi")
    p.add_argument("url")
    p.add_argument("--session", default=None)
    p.add_argument("--proxy", default="warp")
    p.set_defaults(fn=cmd_probe)

    a = ap.parse_args()
    return a.fn(a)


if __name__ == "__main__":
    sys.exit(main() or 0)
