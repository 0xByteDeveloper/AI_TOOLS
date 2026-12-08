#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
tur9_zoo.py — TUR-9 GOD MOD: yeni motor kayıt modülü
====================================================================
Kullanıcının direktifi: "tüm browserleri de dene brave, chrome, opera,
firefox bilindik browser. ve bilinmedik yani ai için anti bot browserler,
camoufox gibi araştır onları da dene."

Bu modül stealth_combo.ALL_ENGINES'e 6 YENİ motor kaydeder:

  ungoogled-god  : upstream ungoogled-chromium 158 + patchright sürücüsü
                   + TAM god yığını (SC2 v5, fakegpu katmanı+shim, win_fonts,
                   SCREENLOCK, WebRTC filtresi). Kullanıcı direktifi:
                   "ungooglede useragent user bilgileri fingerprint vpn
                   falan ekleyip".
  rebrowser-hard : rebrowser-playwright (CDP yamalı) + chromium-1248
                   + stealth_js_v5 init-script + SCREENLOCK + WebRTC eklentisi.
  sbase-uc       : SeleniumBase UC Mode (undetected-chromedriver) + zoo Chrome.
  shard-god      : ShardBrowser (C++ motor seviyesi parmak izi + p0f TCP
                   spoof ağ geçidi) — "tls tcp bağlanma" duvarının antisi.
  mullvad        : Mullvad Browser (Tor Browser soyu, RFP) — referans
                   "temiz insan" parmak izi (JS yaması YOK, bilinçli).
  invisible-fox  : invisible-playwright (Firefox motor seviyesi ~200 alan
                   parmak izi, headless güvenli).

Bilindik tarayıcılar (brave/chrome/opera/firefox) browser_zoo'nun mevcut
motorlarıyla (brave-vanilla/stealth, opera-vanilla/stealth,
firefox-vanilla, patchright-god) aynı pille yeniden ölçülür.

Kullanım:
  import tur9_zoo            # kayıt side-effect'i (browser_zoo'dan sonra)
  python3 tur9_zoo.py list
"""

import glob
import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import stealth_browser as sb
import stealth_combo as sc
import browser_zoo                      # zoo motorları (brave/opera/firefox/...)
from stealth_browser import Xvfb, Session
import lvp_persona as lp                # weak_fp, stealth_js_v5, GOD yığını

ZOO = os.path.join(sb.DATA_DIR, "zoo")

UNGOOGLED_GLOB = os.path.join(ZOO, "ungoogled",
                             "ungoogled-chromium-*", "chrome")
MULLVAD_BIN = os.path.join(ZOO, "mullvad", "mullvad-browser", "Browser",
                           "mullvadbrowser")
CHROME_BIN = os.path.join(ZOO, "chrome", "opt", "google", "chrome", "chrome")
GECKODRIVER = os.path.join(ZOO, "geckodriver", "geckodriver")


def _ungoogled_binary():
    hits = sorted(glob.glob(UNGOOGLED_GLOB), reverse=True)
    return hits[0] if hits else None


# ==========================================================================
# Motor 1: ungoogled-god — upstream ungoogled + TAM god yığını
# ==========================================================================

def launch_ungoogled_god(proxy, fp_mode="windows", headed=True,
                         locale=None, tz=None):
    """Upstream ungoogled-chromium (JS yaması YOK) üzerine bizim tüm
    yığını koy: patchright sürücüsü + SC2 v5 (sidecar) + fakegpu katmanı
    + shim + win_fonts + SCREENLOCK + VPN zinciri."""
    from patchright.sync_api import sync_playwright
    from cdp_sidecar import Sidecar, free_debug_port
    binp = _ungoogled_binary() or sb.die(
        "ungoogled binary yok → zoo/ungoogled/ (tarball aç)")
    major = 158
    lp.icd_swap(on=True)                # json → lavapipe (katman üstte)
    lp.layer_install()                   # XDG implicit layer json
    lp.shim_install()                    # libvk_swiftshader.so → v4 shim
    fp = lp.weak_fp(major)
    ip_loc, _ = sc.locale_for_ip(proxy) if proxy else (None, None)
    loc = locale or ip_loc or fp["locale"]
    if tz is None:
        tz = lp.tz_for_proxy(proxy) or fp["timezone"]
    w, h = fp["screen_w"], fp["screen_h"]
    vw, vh = max(w - 16, 1024), max(h - 220, 600)   # tur-7 geometri kuralı
    xvfb = Xvfb(w, h)
    if sb._pick_headed(headed):
        xvfb.start()
    pw = sync_playwright().start()
    port = free_debug_port()
    args = ["--enable-unsafe-swiftshader",
            f"--remote-debugging-port={port}",
            "--remote-allow-origins=*"] + lp.GOD_DAWN_FLAGS \
        + sc.chrome_guard_args()
    env = {**os.environ, **sc.chrome_guard_env(),
           "FAKEVK_SEED": f"{fp.get('noise_seed', 0x4C565032):08x}",
           "FAKEGPU_LAYER": "1",
           "XDG_DATA_HOME": os.path.abspath(lp.LAYER_XDG)}
    lk = {"headless": not headed, "executable_path": binp, "args": args,
          "env": env}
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
        ctx = browser.new_context(locale=loc, timezone_id=tz,
                                 viewport={"width": vw, "height": vh},
                                 screen={"width": w, "height": h})
        page = ctx.new_page()
        page.goto("about:blank#SCGOD", timeout=30000)
        sidecar = Sidecar.attach_by_url(port, "#SCGOD", timeout=25)
        md = sc.ua_metadata(major)
        sidecar.arm(script=lp.stealth_js_v5(fp),
                    user_agent=fp["user_agent"], platform="Win32",
                    accept_language=sc.accept_language_for(loc), timezone=tz,
                    user_agent_metadata=md)
        return sc.UltraSession(page=page, sidecar=sidecar, xvfb=xvfb,
                               closer=close,
                               engine=f"ungoogled-god/chromium{major}")
    except Exception:
        close()
        raise


# ==========================================================================
# Motor 2: rebrowser-hard — CDP-yamalı playwright + JS yığını
# ==========================================================================

def launch_rebrowser_hard(proxy, fp_mode="windows", headed=True,
                          locale=None, tz=None):
    """rebrowser-playwright: Runtime.enable sızıntısı C++ katmanında
    yamalı (rebrowser-patches) + bizim stealth_js_v5 init-script'i
    (rebrowser add_init_script'e İZİN VERİR) + WebRTC MV3 eklentisi."""
    from rebrowser_playwright.sync_api import sync_playwright
    from stealth_ext import build_extension
    fp = lp.weak_fp(158)
    ip_loc, _ = sc.locale_for_ip(proxy) if proxy else (None, None)
    loc = locale or ip_loc or fp["locale"]
    if tz is None:
        tz = lp.tz_for_proxy(proxy) or fp["timezone"]
    w, h = fp["screen_w"], fp["screen_h"]
    vw, vh = max(w - 16, 1024), max(h - 220, 600)
    xvfb = Xvfb(w, h)
    if sb._pick_headed(headed):
        xvfb.start()
    pw = sync_playwright().start()
    args = ["--disable-blink-features=AutomationControlled"] \
        + sc.chrome_guard_args()
    lk = {"headless": not headed, "args": args,
          "env": {**os.environ, **sc.chrome_guard_env()}}
    if proxy:
        lk["proxy"] = {"server": proxy}
    ext_dir = None
    try:
        ext_dir = build_extension()
        if ext_dir:
            args.append(f"--load-extension={ext_dir}")
            args.append(f"--disable-extensions-except={ext_dir}")
    except Exception:
        pass
    browser = pw.chromium.launch(**lk)

    def close():
        try:
            browser.close()
        except Exception:
            pass
        pw.stop()
        xvfb.stop()

    try:
        ctx = browser.new_context(locale=loc, timezone_id=tz,
                                  viewport={"width": vw, "height": vh},
                                  screen={"width": w, "height": h})
        page = ctx.new_page()
        ctx.add_init_script(lp.stealth_js_v5(fp))
        return Session(page=page, xvfb=xvfb, closer=close,
                       engine="rebrowser-hard/chromium158")
    except Exception:
        close()
        raise


# ==========================================================================
# Motor 3: sbase-uc — SeleniumBase UC Mode (undetected-chromedriver)
# ==========================================================================

class SbaseSession(browser_zoo.SeleniumSession):
    """UC Mode: sb.open() yeniden bağlanma akışını kendisi yönetir
    (uc_driver bağlantıyı bilinçli keser → ham driver.get ölür)."""

    def __init__(self, sbox, sbox_cm, xvfb=None):
        self._driver_ref = sbox.driver     # önce: property setter'ın yeri
        super().__init__(sbox.driver, xvfb=xvfb, engine="sbase-uc/chrome158")
        self._sbox = sbox
        self._cm = sbox_cm

    @property
    def driver(self):
        # UC Mode sb.open() sonrası sürücüyü YENİLER → her zaman canlıyı ver
        try:
            return self._sbox.driver
        except Exception:
            return self._driver_ref

    @driver.setter
    def driver(self, d):
        self._driver_ref = d

    def ensure(self):
        """UC Mode: uc_driver bağlantıyı sessizce kesmiş olabilir →
        seleniumbase'in kendi reconnect yardımcısını çağır."""
        try:
            from seleniumbase.fixtures import page_actions
            page_actions._reconnect_if_disconnected(self.driver)
        except Exception:
            pass

    def goto(self, url, settle=5):
        self.ensure()
        self._sbox.open(url)
        self.ensure()
        time.sleep(settle)

    def text(self):
        self.ensure()
        return super().text()


def launch_sbase_uc(proxy, fp_mode="windows", headed=True,
                    locale=None, tz=None):
    """SeleniumBase UC Mode: uc chromedriver (CDP-yamalı) + zoo Chrome.
    WebRTC/parmak izi katmanı: chrome_guard_env (win_fonts) + proxy."""
    from seleniumbase import SB
    ip_loc, _ = sc.locale_for_ip(proxy) if proxy else (None, None)
    loc = locale or ip_loc or "en-US"
    w, h = 1920, 1080
    xvfb = Xvfb(w, h)
    if sb._pick_headed(headed):
        xvfb.start()
    # Xvfb.start() DISPLAY'i zaten env'e yazar; SB alt-süreci miras alır
    # SB kendi xvfb'sini açmasın (çakışma):
    kw = dict(uc=True, headed=True, xvfb=False,
              binary_location=CHROME_BIN if os.path.exists(CHROME_BIN) else None,
              locale_code=loc)
    kw = {k: v for k, v in kw.items() if v is not None}
    if proxy:
        kw["proxy"] = proxy
    sbox_cm = SB(**kw)
    sbox = sbox_cm.__enter__()          # SB() context manager → SB nesnesi
    driver = sbox.driver

    def close():
        try:
            sbox_cm.__exit__(None, None, None)
        except Exception:
            pass
        xvfb.stop()

    try:
        sbox.open("about:blank")          # UC reconnect el sıkışması
        return SbaseSession(sbox, sbox_cm, xvfb=xvfb)
    except Exception:
        close()
        raise


# ==========================================================================
# Motor 4: shard-god — ShardBrowser (p0f TCP sahteciliği motor seviyesi)
# ==========================================================================

def launch_shard_god(proxy, fp_mode="windows", headed=True,
                     locale=None, tz=None):
    """ShardX SDK: motor-seviyesi parmak izi (220 profil) + p0f TCP
    parmak izi sahteciliği (socks5 çıkışında) + patchright CDP bağlantısı."""
    from shardx import ShardX
    from patchright.sync_api import sync_playwright
    w, h = 1920, 1080
    xvfb = Xvfb(w, h)
    if sb._pick_headed(headed):
        xvfb.start()
    sdk = ShardX()
    # windows-nvidia profilleri gerçek masaüstü dağılımına en yakın olanlar
    prof = sdk.create_profile("win-rtx4060")
    kw = dict(cdp=True)
    if proxy:
        kw["proxy"] = proxy
    bsess = sdk.launch(prof, **kw)

    pw = sync_playwright().start()
    browser = pw.chromium.connect_over_cdp(bsess.cdp_url)
    ctx = browser.contexts[0] if browser.contexts else browser.new_context()
    page = ctx.pages[0] if ctx.pages else ctx.new_page()

    def close():
        try:
            browser.close()
        except Exception:
            pass
        pw.stop()
        try:
            bsess.stop()
        except Exception:
            pass
        xvfb.stop()

    return Session(page=page, xvfb=xvfb, closer=close,
                   engine=f"shard-god/{prof}")


# ==========================================================================
# Motor 5: mullvad — Tor Browser soyu, RFP referansı (JS yaması YOK)
# ==========================================================================

def launch_mullvad(proxy, fp_mode="windows", headed=True,
                   locale=None, tz=None):
    """Mullvad Browser: 'herkes aynı parmak izi' (RFP) felsefesi —
    letterboxing, ilk-taraf izolasyon. Bizim JS yığını BİLİNÇLİ yok:
    referans ölçüm (temiz insan)."""
    from selenium import webdriver
    from selenium.webdriver.firefox.options import Options
    from selenium.webdriver.firefox.service import Service
    if not os.path.exists(MULLVAD_BIN):
        sb.die("mullvad binary yok → zoo/mullvad/")
    opts = Options()
    opts.binary_location = MULLVAD_BIN
    # geçici profil: tor-launcher benzeri ilk açılış diyaloglarını atla
    import tempfile
    prof_dir = tempfile.mkdtemp(prefix="mullvad_")
    prefs = {
        "marionette.port": 0,
        "browser.shell.checkDefaultBrowser": False,
        "browser.startup.homepage_override.mstone": "ignore",
        "app.update.enabled": False,
        "app.update.auto": False,
        "datareporting.policy.dataSubmissionEnabled": False,
        "browser.sessionstore.resume_from_crash": False,
        # Mullvad Browser özel: güvenlik seviyesi standard'da kalsın
        "extensions.torbutton.security_custom": False,
    }
    if proxy:
        px = sc.VPN_CHAINS.get(proxy, proxy) if hasattr(sc, "VPN_CHAINS") \
            else proxy
        # firefox proxy tercihi (http proxy zincirleri için)
        if px.startswith("socks"):
            host = px.split("//")[1].split(":")[0]
            port = px.split(":")[-1]
            prefs.update({
                "network.proxy.type": 1,
                "network.proxy.socks": host, "network.proxy.socks_port": int(port),
                "network.proxy.socks_version": 5,
                "network.proxy.socks_remote_dns": True,
            })
        else:
            host = px.split("//")[1].split(":")[0]
            port = px.split(":")[-1]
            prefs.update({
                "network.proxy.type": 1,
                "network.proxy.http": host, "network.proxy.http_port": int(port),
                "network.proxy.ssl": host, "network.proxy.ssl_port": int(port),
            })
    with open(os.path.join(prof_dir, "user.js"), "w") as f:
        for k, v in prefs.items():
            f.write(f'user_pref("{k}", {json.dumps(v)});\n')
    opts.add_argument("-profile")
    opts.add_argument(prof_dir)
    w, h = 1600, 900
    xvfb = Xvfb(w, h)
    if sb._pick_headed(headed):
        xvfb.start()
    svc = Service(GECKODRIVER, log_output=os.devnull)
    driver = webdriver.Firefox(options=opts, service=svc)

    def close():
        try:
            driver.quit()
        except Exception:
            pass
        xvfb.stop()

    try:
        return browser_zoo.SeleniumSession(driver, xvfb=xvfb,
                                           engine="mullvad/rfp")
    except Exception:
        close()
        raise


# ==========================================================================
# Motor 6: invisible-fox — Firefox motor-seviyesi parmak izi (headless-safe)
# ==========================================================================

def launch_invisible_fox(proxy, fp_mode="windows", headed=True,
                         locale=None, tz=None):
    """invisible-playwright: ~200 alan motor seviyesinde sahtelenir,
    headless'ta bile aynı değerler. proxy dict formatı playwright'ten."""
    from invisible_playwright import InvisiblePlaywright
    kw = dict(headless=not sb._pick_headed(headed))
    if proxy:
        kw["proxy"] = {"server": proxy}
    if locale:
        kw["locale"] = locale
    if tz:
        kw["timezone"] = tz
    w, h = 1920, 1080
    xvfb = Xvfb(w, h)
    if sb._pick_headed(headed):
        xvfb.start()
    ctx = InvisiblePlaywright(**kw).__enter__()
    # __enter__ Browser veya BrowserContext döner
    if hasattr(ctx, "new_page"):
        page = ctx.new_page()
    else:                                     # Browser nesnesi
        bctx = ctx.new_context()
        page = bctx.new_page()

    def close():
        try:
            if hasattr(ctx, "close"):
                ctx.close()
        except Exception:
            pass
        xvfb.stop()

    try:
        return Session(page=page, xvfb=xvfb, closer=close,
                       engine="invisible-fox/firefox159")
    except Exception:
        close()
        raise


# ==========================================================================
# Kayıt + CLI
# ==========================================================================

TUR9_ENGINES = {
    "ungoogled-god": launch_ungoogled_god,
    "rebrowser-hard": launch_rebrowser_hard,
    "sbase-uc": launch_sbase_uc,
    "shard-god": launch_shard_god,
    "mullvad": launch_mullvad,
    "invisible-fox": launch_invisible_fox,
}

sc.ALL_ENGINES.update(TUR9_ENGINES)
sc.COMBO_ENGINES.update(TUR9_ENGINES)


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "list":
        print("TUR-9 motorları:")
        for k in TUR9_ENGINES:
            print("  -", k)
        print("\nZoo (bilindik) motorları:", ", ".join(browser_zoo.ZOO_ONLY))
        print("sc motorları:", ", ".join(sc.COMBO_ENGINES.keys()))
    else:
        print(__doc__)
