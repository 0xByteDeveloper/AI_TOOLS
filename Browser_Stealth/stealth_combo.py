#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
stealth_combo.py — "başarısız motorları kurtarma" aracı (sıkılaştırılmış kombinasyonlar).

PROBLEM
-------
Ölçülen tablo (2026-12-07, Alibaba HK DC IP taban):

| Motor                       | Sonuç | Sebep                                   |
|-----------------------------|-------|-----------------------------------------|
| vanilla playwright (baz)    | 1/7   | headless_chrome, Robot, DC IP           |
| patchright                  | 3/7   | BrowserScan "Robot": platform=Linux ↔ UA=Windows çelişkisi |
| nodriver                    | 5/7   | tek fail: DC IP                          |
| camoufox                    | 6/7   | tek fail: DC IP                          |
| playwright + Opera VPN      | 2/7   | VPN tek başına yetmiyor (hosting=true)  |
| patchright + Opera VPN      | 4/7   | BrowserScan devam ediyor                 |

TEŞHİS (canlı, bu sandbox'ta kanıtlandı)
----------------------------------------
1. patchright'ta BrowserScan "Robot" verdiren şey UA/platform yalanı:
   new_context(user_agent=Windows) UA'yı değiştirir ama navigator.platform
   "Linux x86_64" kalır → BrowserScan genel verdict "Robot".
   ÇÖZÜM: CDP Emulation.setUserAgentOverride(platform="Win32",
   userAgentMetadata=...) — patchright'ta ÇALIŞIYOR (kanıtlandı).
2. patchright add_init_script'i BİLİNÇLİ çalıştırmıyor; route-fulfill ile
   gömülen script'leri de çalıştırmıyor (kanıtlandı). JS yaması = yok.
3. Chrome 139+ WebGL için --enable-unsafe-swiftshader ister (yoksa
   getContext('webgl') null döner — kanıtlandı).
4. nodriver ham CDP konuşur: Page.addScriptToEvaluateOnNewDocument
   (init script) Runtime.enable GEREKTİRMEZ → nodriver'da JS yaması yapılabilir.
5. Opera VPN (AS205016) ve Hola zagent'ları hosting=true; WARP (AS13335)
   hosting=false → ASN katmanının tek temiz çıkışı.

MOTORLAR (bu dosyanın katkısı — "başarısızları kurtarma")
---------------------------------------------------------
  playwright-stealth : vanilla playwright + TAM DIY stealth JS (native görünümlü
      getter'lar, WebGL/cores/RAM yaması) + CDP UA/platform + Xvfb + gerçek
      Chrome + BrowserForge. Beklenen: sannysoft/BotD temiz; BrowserScan CDP
      duvarına çarpar (vanilla playwright Runtime.enable'i kapatamaz — ölçülecek).
  patchright-hard    : patchright + CDP platform/UA-CH düzeltmesi (JS yaması yok
      — patchright'ın felsefesi). BrowserScan "Robot"→"Normal" hedefi.
  nodriver-hard      : nodriver + ham CDP init script (JS yaması) + UA/platform
      override. Runtime.enable yok + parmak izi yaması var = iki dünyanın iyisi.
  camoufox           : zaten C++ seviyesi (stealth_browser'dan re-import).

KULLANIM
--------
  python3 stealth_combo.py engines                       # motor listesi
  python3 stealth_combo.py check --engine nodriver-hard --vpn warp
  python3 stealth_combo.py check --engine playwright-stealth --vpn warp --json out.json
  python3 stealth_combo.py matrix                          # TAM matris (arka plan)
  python3 stealth_combo.py matrix --engines nodriver-hard,playwright-stealth \
                                    --vpns none,warp,hola,opera
  python3 stealth_combo.py open URL --engine nodriver-hard --vpn warp [--humanize]

VPN ADLARI: none | warp | opera | hola   (proxy ayakta değilse uyarır)
"""

import argparse
import asyncio
import datetime
import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

# stealth_browser'dan ortak parçalar (parser'lar, Xvfb, parmak izi...)
import stealth_browser as sb
from stealth_browser import (Xvfb, _chrome_binary, gen_fingerprint,
                             ip_timezone, parse_proxy)

VPNS = {
    "warp": "socks5://127.0.0.1:1080",     # Net_VPN/warp_vpn.py serve 1080
    "opera": "http://127.0.0.1:18081",    # Net_VPN/opera_vpn.py serve 18081
    "hola": "http://127.0.0.1:18086",     # Net_VPN/hola_vpn.py serve --cc us
}

VERSION = "1.0.0"


def log(msg):
    print(f"[{datetime.datetime.now().strftime('%H:%M:%S')}] {msg}", flush=True)


# ==========================================================================
# STEALTH JS (v2) — native görünümlü descriptor'lar
# ==========================================================================

def stealth_js_v2(fp):
    """Tam DIY parmak izi yaması (vanilla playwright / nodriver için).

    fp: gen_fingerprint() çıktısı (dict). Native görünümlü olmayan yamalar
    BotD 'descriptor override' tarafından yakalanır; bu sürüm:
      - prototype seviyesinde getter (instance değil),
      - getOwnPropertyDescriptor şekli orijinalle aynı,
      - getter.toString() native metni döner (toString proxy'si ile).

    DİKKAT: BrowserForge bazen videoCard.vendor=None üretir (VM ziyaretçi
    dağılımı) → WebGL yaması boş kart döndürür. Üretimde yeniden deneme
    (gen_fingerprint_valid), burada da son savunma.
    """
    vc = (fp or {}).get("video_card") or {}
    if not vc.get("vendor") or not vc.get("renderer"):
        vc = {"vendor": "Google Inc. (NVIDIA)",
              "renderer": "ANGLE (NVIDIA, NVIDIA GeForce GTX 1650 "
                          "Direct3D11 vs_5_0 ps_5_0, D3D11)"}
    cores = (fp or {}).get("cores") or 8
    memory = (fp or {}).get("memory") or 8
    sw, sh = (fp or {}).get("screen_w", 1920), (fp or {}).get("screen_h", 1080)
    return """
(() => {
  if (window.__SC2__) return; window.__SC2__ = true;
  const FP = __FP_JSON__;

  // ---- toString maskesi: yamalı fonksiyonlar native görünsün ----
  const nativeToStr = Function.prototype.toString;
  const masked = new WeakMap();
  Function.prototype.toString = function toString() {
    if (masked.has(this)) return masked.get(this);
    return nativeToStr.call(this);
  };
  masked.set(Function.prototype.toString,
             'function toString() { [native code] }');
  const nat = (fn, name) => {
    const s = 'function ' + name + '() { [native code] }';
    masked.set(fn, s);
    return fn;
  };

  // ---- 1. navigator.webdriver: prototype getter, native görünümlü ----
  try {
    const proto = Navigator.prototype;
    const desc = Object.getOwnPropertyDescriptor(proto, 'webdriver');
    if (desc && desc.get) {
      const getter = function webdriver() { return false; };
      nat(getter, 'get webdriver');
      Object.defineProperty(proto, 'webdriver', {
        get: getter, set: desc.set, enumerable: true, configurable: true });
    } else {
      Object.defineProperty(navigator, 'webdriver', {
        get: nat(function webdriver() { return false; }, 'get webdriver'),
        enumerable: true, configurable: true });
    }
  } catch (e) {}

  // ---- 2. cores / RAM ----
  try {
    const d = Object.getOwnPropertyDescriptor(Navigator.prototype,
                                              'hardwareConcurrency');
    Object.defineProperty(Navigator.prototype, 'hardwareConcurrency', {
      get: nat(function hardwareConcurrency() { return FP.cores; },
               'get hardwareConcurrency'),
      enumerable: true, configurable: true });
    Object.defineProperty(Navigator.prototype, 'deviceMemory', {
      get: nat(function deviceMemory() { return FP.memory; },
               'get deviceMemory'),
      enumerable: true, configurable: true });
  } catch (e) {}

  // ---- 3. WebGL vendor/renderer (SwiftShader → fp kartı) ----
  // DİKKAT: yama PROTOTYPE'e (window.WebGLRenderingContext.prototype),
  // constructor'a değil — aksi halde statik property yaratır, işe yaramaz.
  try {
    const patch = (proto) => {
      if (!proto) return;
      const orig = proto.getParameter;
      const fake = function getParameter(p) {
        if (p === 37445) return FP.vc.vendor;
        if (p === 37446) return FP.vc.renderer;
        return orig.apply(this, arguments);
      };
      nat(fake, 'getParameter');
      proto.getParameter = fake;
    };
    patch(window.WebGLRenderingContext && window.WebGLRenderingContext.prototype);
    patch(window.WebGL2RenderingContext && window.WebGL2RenderingContext.prototype);
  } catch (e) {}

  // ---- 4. plugins / mimeTypes (headless boş PluginArray klasik sızıntı) ----
  try {
    if (navigator.plugins.length === 0) {
      const mkPlugin = (name, fn, desc) => {
        const mimes = [
          {type: 'application/pdf', suffixes: 'pdf',
           description: 'Portable Document Format'},
          {type: 'text/pdf', suffixes: 'pdf', description: ''}];
        return {name, filename: fn, description: desc, length: mimes.length,
                item: (i) => mimes[i], namedItem: (n) => mimes[0],
                0: mimes[0], 1: mimes[1]};
      };
      const plugins = [
        mkPlugin('PDF Viewer', 'internal-pdf-viewer', 'Portable Document Format'),
        mkPlugin('Chrome PDF Viewer', 'internal-pdf-viewer', ''),
        mkPlugin('Chromium PDF Viewer', 'internal-pdf-viewer', ''),
        mkPlugin('Microsoft Edge PDF Viewer', 'internal-pdf-viewer', ''),
        mkPlugin('WebKit built-in PDF', 'internal-pdf-viewer', '')];
      Object.defineProperty(navigator, 'plugins', {
        get: nat(function plugins() { return plugins; }, 'get plugins'),
        enumerable: true, configurable: true });
    }
  } catch (e) {}

  // ---- 5. window.chrome.runtime (gerçek Chrome'ta var, chromium'da yok) ----
  try {
    if (!window.chrome) window.chrome = {};
    if (!window.chrome.runtime) {
      window.chrome.runtime = {
        OnInstalledReason: {CHROME_UPDATE: 'chrome_update'},
        PlatformOs: {MAC: 'mac', WIN: 'win'},
        RequestUpdateCheckStatus: {THROTTLED: 'throttled'},
        connect: function connect() {},
        sendMessage: function sendMessage() {},
      };
    }
  } catch (e) {}

  // ---- 6. Notification.permission (headless'te 'prompt' eksik kalır) ----
  try {
    if (window.Notification &&
        Notification.permission === 'default') {
      const origQ = Notification.requestPermission;
      Notification.requestPermission = nat(
        function requestPermission(cb) {
          return Promise.resolve('denied'); }, 'requestPermission');
    }
  } catch (e) {}

  // ---- 7. iframe contentWindow (headless yeni sürüm sızıntısı) ----
  try {
    const cwp = Object.getOwnPropertyDescriptor(
      HTMLIFrameElement.prototype, 'contentWindow');
    Object.defineProperty(HTMLIFrameElement.prototype, 'contentWindow', {
      get: nat(function contentWindow() {
        const w = cwp.get.call(this);
        return w; }, 'get contentWindow'),
      set: undefined, enumerable: true, configurable: true });
  } catch (e) {}

  // ---- 8. screen avail (Windows görev çubuğu: h-40) ----
  try {
    if (screen.availHeight === screen.height) {
      Object.defineProperty(screen, 'availHeight', {
        get: nat(function availHeight() { return FP.sh - 40; },
                 'get availHeight'),
        enumerable: true, configurable: true });
    }
  } catch (e) {}
})();
""".replace("__FP_JSON__", json.dumps(
        {"cores": cores, "memory": memory, "vc": vc, "sw": sw, "sh": sh}))


def gen_fingerprint_valid(fp_mode, major, tries=12):
    """BrowserForge'tan SAĞLAM parmak izi: video kartı dolu olana kadar dene.

    BrowserForge dağılımı gerçek ziyaretçilerden gelir → arada VM profilleri
    (SwiftShader/llvmpipe kartı, cores=None) düşer; bunlar tarama sitelerinde
    'bot' sinyalidir.
    """
    last = None
    for _ in range(tries):
        last = gen_fingerprint(fp_mode, major)
        if last and last.get("video_card", {}).get("vendor") \
           and last.get("video_card", {}).get("renderer") \
           and last.get("cores") and last.get("memory"):
            # SwiftShader/llvmpipe kartları reddet (VM sinyali)
            r = (last["video_card"].get("renderer") or "").lower()
            if "swiftshader" not in r and "llvmpipe" not in r:
                return last
    return last


# ==========================================================================
# UA-CH metadata (Emulation.setUserAgentOverride için)
# ==========================================================================

def ua_metadata(major):
    major = str(major or 158)
    full = f"{major}.0.0.0"
    brands = [("Chromium", major), ("Not.A/Brand", "24"),
              ("Google Chrome", major)]
    md = {
        "brands": [{"brand": b, "version": v} for b, v in brands],
        "fullVersionList": [{"brand": b, "version": (full if b != "Not.A/Brand"
                                                     else "24.0.0.0")}
                            for b, v in brands],
        "fullVersion": full, "platform": "Windows", "platformVersion": "15.0.0",
        "architecture": "x86", "model": "", "mobile": False, "bitness": "64",
        "wow64": False,
    }
    return md


def _playwright_ua_override(ctx, page, fp, major):
    """CDP ile UA + platform + UA-CH birlikte değiştir (tek doğruluk kaynağı).

    new_context(user_agent=...) platform'u DEĞİŞTİRMEZ (kanıtlandı —
    patchright'ta Linux kalarak BrowserScan 'Robot' verdirdi).
    """
    cdp = ctx.new_cdp_session(page)
    cdp.send("Emulation.setUserAgentOverride", {
        "userAgent": fp["user_agent"], "platform": "Win32",
        "userAgentMetadata": ua_metadata(major)})
    return cdp


# ==========================================================================
# Motor 1: playwright-stealth (vanilla + TAM DIY yama)
# ==========================================================================

def launch_playwright_stealth(proxy, fp_mode="windows", headed=True,
                              locale=None, tz=None):
    from playwright.sync_api import sync_playwright
    chrome_bin, major = _chrome_binary()
    if not chrome_bin:
        sb.die("Chrome binary yok → stealth_browser.py setup")
    fp = gen_fingerprint_valid(fp_mode, major)
    if tz is None:
        tz = ip_timezone(proxy) or (fp["timezone"] if fp else "Europe/Istanbul")
    w, h = (fp["screen_w"], fp["screen_h"]) if fp else (1366, 768)
    xvfb = Xvfb(w, h)
    if sb._pick_headed(headed):
        xvfb.start()
    pw = sync_playwright().start()
    args = ["--disable-blink-features=AutomationControlled",
            "--enable-unsafe-swiftshader",
            "--force-webrtc-ip-handling-policy=disable_non_proxied_udp"]
    lk = {"headless": not headed, "executable_path": chrome_bin,
          "ignore_default_args": ["--enable-automation"], "args": args}
    if proxy:
        lk["proxy"] = {"server": proxy}
    browser = pw.chromium.launch(**lk)

    def close():
        try:
            browser.close()
        except Exception:
            pass
        pw.stop()
        xvfb.stop()

    try:
        ctx = browser.new_context(locale=locale or (fp["locale"] if fp else None),
                                  timezone_id=tz,
                                  viewport={"width": w, "height": h})
        page = ctx.new_page()
        _playwright_ua_override(ctx, page, fp, major)
        ctx.add_init_script(stealth_js_v2(fp))
        return sb.Session(page=page, xvfb=xvfb, closer=close,
                           engine=f"playwright-stealth/chrome{major}")
    except Exception:
        close()
        raise


# ==========================================================================
# Motor 2: patchright-hard (CDP platform düzeltmesi, JS yaması YOK)
# ==========================================================================

def launch_patchright_hard(proxy, fp_mode="windows", headed=True,
                            locale=None, tz=None):
    from patchright.sync_api import sync_playwright
    chrome_bin, major = _chrome_binary()
    if not chrome_bin:
        sb.die("Chrome binary yok → stealth_browser.py setup")
    fp = gen_fingerprint_valid(fp_mode, major)
    if tz is None:
        tz = ip_timezone(proxy) or (fp["timezone"] if fp else "Europe/Istanbul")
    w, h = (fp["screen_w"], fp["screen_h"]) if fp else (1366, 768)
    xvfb = Xvfb(w, h)
    if sb._pick_headed(headed):
        xvfb.start()
    pw = sync_playwright().start()
    args = ["--enable-unsafe-swiftshader",
            "--force-webrtc-ip-handling-policy=disable_non_proxied_udp"]
    lk = {"headless": not headed, "executable_path": chrome_bin, "args": args}
    if proxy:
        lk["proxy"] = {"server": proxy}
    browser = pw.chromium.launch(**lk)

    def close():
        try:
            browser.close()
        except Exception:
            pass
        pw.stop()
        xvfb.stop()

    try:
        ctx = browser.new_context(locale=locale or (fp["locale"] if fp else None),
                                  timezone_id=tz,
                                  viewport={"width": w, "height": h})
        page = ctx.new_page()
        # TEŞHİS 1'in düzeltmesi: platform + UA-CH CDP override'ı.
        # (patchright add_init_script'i çalıştırmaz — bu bilinçli; JS yaması yok)
        _playwright_ua_override(ctx, page, fp, major)
        return sb.Session(page=page, xvfb=xvfb, closer=close,
                          engine=f"patchright-hard/chrome{major}")
    except Exception:
        close()
        raise


# ==========================================================================
# Motor 3: nodriver-hard (ham CDP init script + UA override)
# ==========================================================================

class NodriverHardSession(sb.NodriverSession):
    """nodriver + ham CDP init script + UA override (her sekme için).

    Not: nodriver'ın Browser.get() ilk sekmeyi kullanır; ama sekme yeniden
    yüklendiğinde/decached olduğunda init script kaybolabilir → her goto'da
    __SC2__ yokluğunu kontrol edip yeniden uygula (idempotent).
    """

    def __init__(self, loop, browser, xvfb=None, fp=None, major=None):
        super().__init__(loop, browser, xvfb=xvfb)
        self._fp = fp
        self._major = major
        from nodriver import cdp
        self._cdp = cdp
        self._armed = set()

    def _arm_tab(self, tab):
        """Init script + UA override'i sekmeye kur (bir kez)."""
        if tab is None or id(tab) in self._armed:
            return
        self._armed.add(id(tab))
        cdp = self._cdp
        try:
            self.loop.run_until_complete(tab.send(
                cdp.page.add_script_to_evaluate_on_new_document(
                    source=stealth_js_v2(self._fp), run_immediately=True)))
        except Exception as e:
            log(f"nodriver init script hatası: {type(e).__name__}: {e}")
        try:
            md = ua_metadata(self._major)
            uam = cdp.emulation.UserAgentMetadata(
                brands=[cdp.emulation.UserAgentBrandVersion(b["brand"], b["version"])
                        for b in md["brands"]],
                full_version_list=[
                    cdp.emulation.UserAgentBrandVersion(b["brand"], b["version"])
                    for b in md["fullVersionList"]],
                full_version=md["fullVersion"], platform=md["platform"],
                platform_version=md["platformVersion"],
                architecture=md["architecture"], model=md["model"],
                mobile=md["mobile"], bitness=md["bitness"],
                wow64=md["wow64"])
            self.loop.run_until_complete(tab.send(
                cdp.emulation.set_user_agent_override(
                    user_agent=self._fp["user_agent"],
                    accept_language="en-US",
                    platform="Win32", user_agent_metadata=uam)))
        except Exception as e:
            log(f"nodriver UA override hatası: {type(e).__name__}: {e}")

    def goto(self, url, settle=5):
        self.tab = self.loop.run_until_complete(self.browser.get(url))
        self._arm_tab(self.tab)
        self.loop.run_until_complete(self.tab.sleep(settle))
        # init script gerçekten uygulandı mı? (idempotent güvenlik ağı)
        try:
            armed = self.loop.run_until_complete(
                self.tab.evaluate("!!window.__SC2__"))
            if not armed:
                self._armed.discard(id(self.tab))
                self._arm_tab(self.tab)
                self.loop.run_until_complete(self.tab.sleep(1))
        except Exception:
            pass


def launch_nodriver_hard(proxy, fp_mode="windows", headed=True,
                         locale=None, tz=None):
    import nodriver
    chrome_bin, major = _chrome_binary()
    if not chrome_bin:
        sb.die("Chrome binary yok → stealth_browser.py setup")
    fp = gen_fingerprint_valid(fp_mode, major)
    xvfb = Xvfb()
    if sb._pick_headed(headed):
        xvfb.start()
    bargs = ["--enable-unsafe-swiftshader"]
    if proxy:
        bargs += [f"--proxy-server={proxy}",
                   "--force-webrtc-ip-handling-policy=disable_non_proxied_udp"]
    loop = asyncio.new_event_loop()
    browser = loop.run_until_complete(
        nodriver.start(headless=not headed, browser_executable_path=chrome_bin,
                       browser_args=bargs))
    return NodriverHardSession(loop, browser, xvfb=xvfb, fp=fp, major=major)


# ==========================================================================
# Motor kayıt tablosu
# ==========================================================================

# Sıkılaştırılmış motorlar + stealth_browser'ın baz motorları (karşılaştırma
# için). Böylece tek araçla HEM baz HEM hardened çalışır; matris tek yerden.
COMBO_ENGINES = {
    "playwright-stealth": launch_playwright_stealth,
    "patchright-hard": launch_patchright_hard,
    "nodriver-hard": launch_nodriver_hard,
}
ALL_ENGINES = dict(COMBO_ENGINES)          # + aşağıda baz motorlar eklenir
for _base in ("patchright", "chrome", "camoufox", "nodriver", "playwright"):
    if _base in getattr(sb, "ENGINES", {}):
        ALL_ENGINES[_base] = sb.ENGINES[_base]


def resolve_engine(name):
    if name in ALL_ENGINES:
        return ALL_ENGINES[name]
    sb.die(f"bilinmeyen motor: {name} (var: {', '.join(ALL_ENGINES)})")


# ==========================================================================
# check — stealth_browser'ın 7-sitelik süitiyle aynı format
# ==========================================================================

SUITES = [(n, u, p, s, a) for (n, u, p, s, a) in sb.CHECKS
          if n != "creepjs"]          # kullanıcı tablosuyla birebir: 7 site


def run_check(engine, proxy, fp_mode="windows", humanize=False):
    eng_fn = resolve_engine(engine)
    results = {}
    for name, url, parser, settle, action in SUITES:
        t0 = time.time()
        try:
            sess = eng_fn(proxy, fp_mode)
            try:
                sess.goto(url, settle=settle)
                if action == "scan_button":
                    sb._do_pixelscan_action(sess)
                if humanize and getattr(sess, "page", None) is not None:
                    try:
                        from human_behavior import HumanPage
                        hp = HumanPage(sess.page)
                        hp.move(sess.page.viewport_size["width"] // 2,
                                sess.page.viewport_size["height"] // 2)
                        hp.scroll(140)
                    except Exception:
                        pass
                if sess.page is not None:
                    res = parser(sess.page)
                else:
                    res = parser(sb._NodriverFakePage(sess))
            finally:
                sess.close()
            res["elapsed"] = round(time.time() - t0, 1)
            results[name] = res
            mark = "TAMAM" if res["ok"] is True else \
                   ("BİLİN" if res["ok"] is None else "FAIL ")
            log(f"  {name:12s} {mark} "
                f"{str(res.get('score'))[:34]:34s}({res['elapsed']}s)")
        except Exception as e:
            results[name] = {"ok": False, "score": "ERROR",
                             "detail": f"{type(e).__name__}: {e}"[:150],
                             "elapsed": round(time.time() - t0, 1)}
            log(f"  {name:12s} ERROR {type(e).__name__}: {str(e)[:80]}")
    return results


def cmd_check(args):
    proxy = VPNS.get(args.vpn, args.vpn) if args.vpn else None
    if args.vpn and args.vpn != "none" and not proxy_alive(proxy):
        sb.die(f"VPN '{args.vpn}' proxy'si ayakta değil: {proxy} "
               f"(örn. warp: cd Net_VPN && python3 warp_vpn.py serve 1080)")
    if args.vpn == "none":
        proxy = None
    print(f"Motor: {args.engine} | VPN: {args.vpn or 'YOK'} "
          f"| parmak izi: {args.fingerprint} | humanize: {args.humanize}")
    t0 = time.time()
    results = run_check(args.engine, proxy, args.fingerprint, args.humanize)
    ok_n = sum(1 for r in results.values() if r["ok"] is True)
    fail_n = sum(1 for r in results.values() if r["ok"] is False)
    unk_n = sum(1 for r in results.values() if r["ok"] is None)
    total = len(results)
    print("\n" + "=" * 78)
    print(f"SONUÇ: {ok_n}/{total} TAMAM | {fail_n} FAIL | {unk_n} bilinmez "
          f"({round(time.time()-t0,1)}s) — motor={args.engine} vpn={args.vpn}")
    print("=" * 78)
    if args.json:
        os.makedirs(os.path.dirname(os.path.abspath(args.json)), exist_ok=True)
        with open(args.json, "w") as f:
            json.dump({"engine": args.engine, "vpn": args.vpn,
                       "fingerprint": args.fingerprint,
                       "humanize": args.humanize,
                       "ts": datetime.datetime.now().isoformat(),
                       "results": results}, f, ensure_ascii=False, indent=1)
        print(f"JSON: {args.json}")


def proxy_alive(proxy, timeout=6):
    import urllib.request
    host, port, kind = parse_proxy(proxy)
    import socket
    try:
        with socket.create_connection((host, port), timeout=timeout):
            return True
    except Exception:
        return False


# ==========================================================================
# matrix — tüm kombinasyonlar (her biri ayrı süreçte: çökme izolasyonu)
# ==========================================================================

DEFAULT_MATRIX = [
    # (etiket, engine, vpn)
    ("playwright-baz", "playwright", None),
    ("playwright-stealth", "playwright-stealth", None),
    ("patchright", "patchright", None),
    ("patchright-hard", "patchright-hard", None),
    ("nodriver", "nodriver", None),
    ("nodriver-hard", "nodriver-hard", None),
    ("camoufox", "camoufox", None),
    ("playwright-stealth+warp", "playwright-stealth", "warp"),
    ("playwright-stealth+hola", "playwright-stealth", "hola"),
    ("playwright-stealth+opera", "playwright-stealth", "opera"),
    ("patchright-hard+warp", "patchright-hard", "warp"),
    ("patchright-hard+hola", "patchright-hard", "hola"),
    ("patchright-hard+opera", "patchright-hard", "opera"),
    ("nodriver-hard+warp", "nodriver-hard", "warp"),
    ("nodriver-hard+hola", "nodriver-hard", "hola"),
    ("nodriver-hard+opera", "nodriver-hard", "opera"),
    ("camoufox+warp", "camoufox", "warp"),
    ("camoufox+hola", "camoufox", "hola"),
    ("camoufox+opera", "camoufox", "opera"),
]


def cmd_matrix(args):
    import subprocess
    outdir = args.outdir or os.path.join(HERE, "matrix_results")
    os.makedirs(outdir, exist_ok=True)
    engines = set(args.engines.split(",")) if args.engines else None
    vpns = set(args.vpns.split(",")) if args.vpns else None
    combos = []
    for label, eng, vpn in DEFAULT_MATRIX:
        if engines and eng not in engines and \
           not any(e in label for e in engines):
            continue
        if vpns and vpn and vpn not in vpns:
            # istenen vpn listesinde değilse yine de motor+vpn kombinasyonu
            # filtresine takılmasın: label içinde arar
            if not any(f"+{v}" in label for v in vpns):
                continue
        if vpns and vpn is None and "none" not in vpns:
            continue
        combos.append((label, eng, vpn))

    log(f"matris: {len(combos)} kombinasyon → {outdir}")
    for i, (label, eng, vpn) in enumerate(combos, 1):
        out_json = os.path.join(outdir, f"{label.replace('+', '_')}.json")
        if os.path.exists(out_json) and not args.force:
            log(f"[{i}/{len(combos)}] {label}: VAR (atla) — {out_json}")
            continue
        log(f"[{i}/{len(combos)}] {label} çalışıyor...")
        t0 = time.time()
        r = subprocess.run(
            [sys.executable, os.path.abspath(__file__), "check",
             "--engine", eng, "--vpn", vpn or "none", "--json", out_json],
            capture_output=True, text=True, timeout=1200,
            cwd=HERE)
        dt = round(time.time() - t0, 1)
        ok = extract_score(out_json)
        log(f"[{i}/{len(combos)}] {label}: {ok} ({dt}s)"
            f"{' HATA: ' + r.stderr.strip()[-160:] if r.returncode else ''}")
    # özet
    summarize(outdir)


def extract_score(path):
    try:
        with open(path) as f:
            d = json.load(f)
        res = d["results"]
        ok = sum(1 for r in res.values() if r["ok"] is True)
        return f"{ok}/{len(res)}"
    except Exception:
        return "?"


def summarize(outdir):
    rows = []
    for fn in sorted(os.listdir(outdir)):
        if not fn.endswith(".json") or fn == "_summary.json":
            continue
        with open(os.path.join(outdir, fn)) as f:
            d = json.load(f)
        res = d.get("results", {})
        ok = sum(1 for r in res.values() if r["ok"] is True)
        fail = [k for k, r in res.items() if r["ok"] is False]
        rows.append((fn[:-5], d.get("engine", "?"), d.get("vpn", "?"),
                     ok, len(res), fail))
    print("\n" + "=" * 100)
    print(f"{'KOMBİNASYON':34s} {'MOTOR':20s} {'VPN':6s} {'SKOR':6s} FAİLLER")
    print("-" * 100)
    for label, eng, vpn, ok, total, fail in rows:
        print(f"{label:34s} {eng:20s} {str(vpn):6s} {ok}/{total:<4d} "
              f"{', '.join(fail) or '-'}")
    print("=" * 100)
    out = os.path.join(outdir, "_summary.json")
    with open(out, "w") as f:
        json.dump([{"label": r[0], "engine": r[1], "vpn": r[2],
                    "ok": r[3], "total": r[4], "fails": r[5]} for r in rows],
                  f, ensure_ascii=False, indent=1)
    print(f"özet: {out}")


# ==========================================================================
# open — tek sayfa testi (humanize dahil)
# ==========================================================================

def cmd_open(args):
    proxy = VPNS.get(args.vpn, args.vpn) if args.vpn else None
    if args.vpn == "none":
        proxy = None
    eng_fn = resolve_engine(args.engine)
    sess = eng_fn(proxy, args.fingerprint)
    try:
        if args.humanize and getattr(sess, "page", None) is not None:
            from human_behavior import HumanPage
            hp = HumanPage(sess.page)
            hp.navigate(args.url, settle=args.wait)
        else:
            sess.goto(args.url, settle=args.wait)
        txt = sess.text()
        if args.text == "-":
            print(txt[:8000])
        elif args.text:
            with open(args.text, "w") as f:
                f.write(txt)
        if getattr(sess, "page", None) is not None and args.shot:
            sess.page.screenshot(path=args.shot)
            print(f"shot: {args.shot}")
    finally:
        sess.close()


# ==========================================================================
# CLI
# ==========================================================================

def main():
    ap = argparse.ArgumentParser(
        prog="stealth_combo.py",
        description="sıkılaştırılmış anti-detect motor kombinasyonları")
    ap.add_argument("--version", action="version", version=VERSION)
    sub = ap.add_subparsers(dest="cmd", required=True)

    sub.add_parser("engines", help="motor listesi")

    c = sub.add_parser("check", help="7-sitelik tespit süiti")
    c.add_argument("--engine", default="nodriver-hard",
                   choices=list(ALL_ENGINES.keys()))
    c.add_argument("--vpn", default=None,
                   help="none | warp | opera | hola | socks5://... | http://...")
    c.add_argument("--fingerprint", default="windows",
                   choices=["windows", "macos", "linux", "native"])
    c.add_argument("--humanize", action="store_true",
                   help="insanlaştırılmış fare/kaydırma (katman 7)")
    c.add_argument("--json", default=None)

    m = sub.add_parser("matrix", help="tüm kombinasyon matrisi")
    m.add_argument("--engines", default=None, help="virgüllü motor filtresi")
    m.add_argument("--vpns", default=None,
                   help="virgüllü vpn filtresi: none,warp,opera,hola")
    m.add_argument("--outdir", default=None)
    m.add_argument("--force", action="store_true",
                   help="var olan sonuçları yeniden koştur")

    o = sub.add_parser("open", help="tek sayfa aç (hata ayıklama)")
    o.add_argument("url")
    o.add_argument("--engine", default="nodriver-hard",
                   choices=list(ALL_ENGINES.keys()))
    o.add_argument("--vpn", default=None)
    o.add_argument("--fingerprint", default="windows",
                   choices=["windows", "macos", "linux", "native"])
    o.add_argument("--humanize", action="store_true")
    o.add_argument("--text", default=None, help="'-' = stdout")
    o.add_argument("--shot", default=None, help="ekran görüntüsü PNG")
    o.add_argument("--wait", type=float, default=5)

    args = ap.parse_args()
    if args.cmd == "engines":
        print("motorlar:", ", ".join(COMBO_ENGINES.keys()))
        print("vpn'ler:", ", ".join(VPNS))
    elif args.cmd == "check":
        cmd_check(args)
    elif args.cmd == "matrix":
        cmd_matrix(args)
    elif args.cmd == "open":
        cmd_open(args)


if __name__ == "__main__":
    main()
