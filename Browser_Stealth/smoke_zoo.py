#!/usr/bin/env python3
"""smoke_zoo.py — her zoo motorunu tek siteyle (sannysoft) dumanla."""
import sys, os, json, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import browser_zoo as bz
import stealth_combo as sc
import stealth_browser as sb

PROXY = "socks5://127.0.0.1:1080"  # WARP

engines = sys.argv[1:] or ["brave-vanilla", "brave-stealth", "opera-vanilla",
                           "opera-stealth", "firefox-vanilla", "fpchromium",
                           "apostate", "camoufox"]
site = ("sannysoft", "https://bot.sannysoft.com/", sb.parse_sannysoft, 6, None)

for eng in engines:
    fn = sc.resolve_engine(eng)
    t0 = time.time()
    try:
        sess = fn(PROXY, "windows")
        try:
            sess.goto(site[1], settle=site[3])
            if sess.page is not None:
                res = sb.parse_sannysoft(sess.page)
            else:
                res = sb.parse_sannysoft(sb._NodriverFakePage(sess))
            ua = ""
            try:
                ua = sess.page.evaluate("() => navigator.userAgent")[:60] if sess.page else ""
            except Exception:
                pass
            plat = ""
            try:
                plat = sess.page.evaluate("() => navigator.platform") if sess.page else ""
            except Exception:
                pass
            print(f"[{eng}] OK {res.get('ok')} | {time.time()-t0:.0f}s | "
                  f"UA={ua} | platform={plat}")
        finally:
            sess.close()
    except Exception as e:
        print(f"[{eng}] LAUNCH-FAIL {type(e).__name__}: {str(e)[:200]}")
