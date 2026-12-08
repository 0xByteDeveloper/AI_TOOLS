#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
stealth_browser.py — AI ajanı için bot sanılmayan tarayıcı (anti-detect browser).

PROBLEM
-------
AI ajanları sanal PC'lerinde (datacenter IP + headless Chrome) site açınca anında
"bot" muamelesi görür: Cloudflare 403, YouTube "Login to confirm", iphey
"Unreliable"... Sebep 3 katman, tek tek yakalanır:

  1) IP/ASN katmanı    : datacenter IP (Alibaba/AWS/...) → anında blacklist
  2) Browser sızıntıları: headless Chrome UA'sında "HeadlessChrome" yazar,
     navigator.userAgentData YOKTUR, navigator.webdriver=True olur, Playwright'ın
     CDP Runtime.enable + Console.enable sızıntısı olur, --enable-automation
     bayrağı görünür
  3) Kimliksizlik      : default viewport 1280x720, bozuk sec-ch-ua, tutarsız
     saat dilimi/dil/ekran → parmak izi havuzunda "bot" kümesine düşer

ÇÖZÜM (bu araç — üç katmanın hepsi)
-----------------------------------
  KATMAN 1 (IP)    : --proxy socks5://127.0.0.1:1080
      → Net_VPN/warp_vpn.py serve 1080   (Cloudflare WARP: AS13335,
        hosting=FALSE — datacenter damgası kalkar, üyeliksiz/sınırsız)
      → Net_VPN/opera_vpn.py serve 18080 (http://127.0.0.1:18080)
      → Net_VPN/hola_vpn.py serve 18086 us
  KATMAN 2 (motor) : GERÇEK Google Chrome binary (dpkg -x, root YOK) +
      Xvfb'de HEADED çalışır:
        - UA'da "HeadlessChrome" olmaz (headless'in klasik tell'i)
        - navigator.userAgentData gerçek olur (secure context'te)
        - patchright: Playwright API + Runtime.enable sızıntısı yok +
          webdriver=False + enable-automation yok (5,4k yıldız, Apache-2.0)
        - camoufox : Firefox motoru, C++ seviyesinde parmak izi üretir;
          proxy verince saat dilimi + WebRTC IP'yi çıkış IP'sinden OTOMATİK
          türetir (Chrome TLS'i engellenen siteler için)
        - nodriver : Playwright'sız saf CDP (bazı süitlerde en temiz motor)
  KATMAN 3 (kimlik): BrowserForge parmak izi (milyonlarca gerçek ziyaretçi
      dağılımından: UA+platform+ekran+dil birlikte üretilir). KRİTİK ince
      ayar: UA'daki ana sürüm GERÇEK binary ile eşitlenir — "UA 156 /
      brands 158" uyumsuzluğu klasik bot sinyalidir. Xvfb çözünürlüğü
      parmak izinin ekranıyla eşleşir; --tz-auto ile saat dilimi çıkış
      IP'sinden öğrenilir.

KULLANIM
--------
  python3 stealth_browser.py doctor                     # ne eksik?
  python3 stealth_browser.py setup                      # gerçek Chrome'u kur
  python3 stealth_browser.py ipcheck [--proxy ...]      # IP/ASN katmanı
  python3 stealth_browser.py open https://iphey.com --text -
  python3 stealth_browser.py open URL --proxy socks5://127.0.0.1:1080
  python3 stealth_browser.py eval URL "navigator.userAgent"
  python3 stealth_browser.py check                      # 8 sitelik tespit süiti
  python3 stealth_browser.py check --proxy socks5://127.0.0.1:1080 --json out.json

  # Python içinden (ajan bunu kullanır):
  #   from stealth_browser import launch_stealth
  #   with launch_stealth(proxy="socks5://127.0.0.1:1080") as page:
  #       page.goto("https://www.google.com/search?q=test")
  #       print(page.evaluate("() => document.title"))

KARAR AĞACI (SKILL.md'de geniş anlatım)
---------------------------------------
  1. Önce HTTP:  ../Net_Stealth/stealth_get.py URL --proxy ...   (ucuz + hızlı)
  2. JS/cookie gerekiyorsa: bu araç (patchright + WARP proxy)
  3. Chrome yine duvara çarpıyorsa: --engine camoufox (Firefox TLS'i)
  4. En sert duvar: --engine nodriver --fingerprint native
"""

import argparse
import asyncio
import datetime
import glob as _glob
import json
import os
import random
import re
import shutil
import subprocess
import sys
import time
import urllib.request

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

VERSION = "1.0.0"
PROG = "stealth_browser.py"

HOME = os.path.expanduser("~")
DATA_DIR = os.environ.get("STEALTH_BROWSER_HOME",
                          os.path.join(HOME, ".browser-stealth"))
CHROME_DIR = os.path.join(DATA_DIR, "chrome-opt")
CHROME_BIN = os.path.join(CHROME_DIR, "opt", "google", "chrome", "chrome")
CHROME_DEB_URL = ("https://dl.google.com/linux/direct/"
                  "google-chrome-stable_current_amd64.deb")
DEB_CACHE = os.path.join(DATA_DIR, "google-chrome.deb")

NAV_TIMEOUT_MS = 60_000

# --------------------------------------------------------------------------
# Küçük yardımcılar
# --------------------------------------------------------------------------


def log(msg):
    print(f"[{datetime.datetime.now().strftime('%H:%M:%S')}] {msg}",
          flush=True)


def die(msg, code=1):
    print(f"HATA: {msg}", file=sys.stderr)
    sys.exit(code)


def have(module):
    try:
        __import__(module)
        return True
    except Exception:
        return False


def http_get(url, timeout=25):
    req = urllib.request.Request(url, headers={"User-Agent": "curl/8.5.0"})
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return r.read()


def parse_proxy(proxy):
    """'socks5://h:p' | 'http://h:p' -> (host, port, tip)."""
    m = re.match(r"(socks5h?|http)://([^:/]+):(\d+)", proxy)
    if not m:
        raise ValueError(f"proxy anlaşılamadı: {proxy}")
    return m.group(2), int(m.group(3)), m.group(1)


def free_display(tries=40):
    """Boş Xvfb display numarası bul (X lock dosyalarına bakar)."""
    for _ in range(tries):
        n = random.randint(50, 250)
        if not os.path.exists(f"/tmp/.X{n}-lock") and \
           not os.path.exists(f"/tmp/.X11-unix/X{n}"):
            return n
    return None


class Xvfb:
    """Kullanıcı-space sanal ekran: headless sızıntılarını kökten bitirir.

    Chrome HEADED çalışır → UA'da 'HeadlessChrome' olmaz, userAgentData gerçek
    olur, canvas/WebGL gerçek değerler üretir. Çözünürlük parmak izinin
    ekranıyla eşlenir (katman-3 tutarlılığı).
    """

    def __init__(self, width=1920, height=1080):
        self.proc = None
        self._prev_display = os.environ.get("DISPLAY")
        self.w, self.h = width, height

    def start(self):
        if shutil.which("Xvfb") is None:
            return False
        n = free_display()
        if n is None:
            return False
        try:
            self.proc = subprocess.Popen(
                ["Xvfb", f":{n}", "-screen", "0",
                 f"{self.w}x{self.h}x24", "-nolisten", "tcp"],
                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        except Exception:
            return False
        for _ in range(25):
            if os.path.exists(f"/tmp/.X11-unix/X{n}"):
                os.environ["DISPLAY"] = f":{n}"
                return True
            time.sleep(0.2)
        return False

    def stop(self):
        if self.proc:
            try:
                self.proc.terminate()
                self.proc.wait(timeout=5)
            except Exception:
                try:
                    self.proc.kill()
                except Exception:
                    pass
            self.proc = None
        if self._prev_display is not None:
            os.environ["DISPLAY"] = self._prev_display
        elif "DISPLAY" in os.environ:
            del os.environ["DISPLAY"]


# --------------------------------------------------------------------------
# Kurulum (setup): gerçek Google Chrome — dpkg -x, root yok
# --------------------------------------------------------------------------


def chrome_major(bin_path):
    """Chrome binary'nin ana sürümü (UA eşleştirmesi için)."""
    try:
        out = subprocess.run([bin_path, "--version"], capture_output=True,
                             text=True, timeout=30).stdout
        m = re.search(r"(\d+)\.", out)
        return int(m.group(1)) if m else None
    except Exception:
        return None


def cmd_setup(args):
    os.makedirs(DATA_DIR, exist_ok=True)
    print(f"Kurulum dizini: {DATA_DIR}")

    # 1) Xvfb
    print("Xvfb          : " + ("OK (headed mod → headless sızıntısı YOK)"
          if shutil.which("Xvfb") else
          "YOK → headless kalır (Debian/Ubuntu: apt install xvfb)"))

    # 2) Gerçek Google Chrome
    done = False
    if os.environ.get("STEALTH_CHROME_BIN") and \
       os.path.exists(os.environ["STEALTH_CHROME_BIN"]):
        major = chrome_major(os.environ["STEALTH_CHROME_BIN"])
        print(f"Google Chrome : OK (env) {major} → "
              f"{os.environ['STEALTH_CHROME_BIN']}")
        done = True
    elif os.path.exists(CHROME_BIN) and chrome_major(CHROME_BIN):
        print(f"Google Chrome : OK {chrome_major(CHROME_BIN)} → {CHROME_BIN}")
        done = True

    if not done:
        if shutil.which("dpkg") is None:
            print("dpkg YOK → Chrome kurulamıyor. Alternatif: STEALTH_CHROME_BIN "
                  "env değişkeniyle kendi Chrome'unu göster, ya da "
                  "'patchright install chromium' ile yedek binary kur.")
        else:
            print("Google Chrome indiriliyor (dpkg -x; root GEREKMEZ)...")
            try:
                with open(DEB_CACHE, "wb") as f:
                    f.write(http_get(CHROME_DEB_URL, timeout=180))
            except Exception as e:
                die(f"Chrome indirilemedi: {e}\nElle: {CHROME_DEB_URL}")
            if os.path.exists(CHROME_DIR):
                shutil.rmtree(CHROME_DIR)
            subprocess.run(["dpkg", "-x", DEB_CACHE, CHROME_DIR], check=True)
            os.chmod(CHROME_BIN, 0o755)
            major = chrome_major(CHROME_BIN)
            if not major:
                die("Chrome kuruldu ama çalışmıyor: " + CHROME_BIN)
            print(f"Google Chrome : OK {major} → {CHROME_BIN}")

    print("\nPython motorları (pip):")
    print("  pip install patchright browserforge nodriver")
    print("  pip install 'camoufox[geoip]' && python3 -m camoufox fetch")
    print("VPN katmanı (../Net_VPN/):")
    print("  python3 warp_vpn.py register && python3 warp_vpn.py serve 1080 &")


# --------------------------------------------------------------------------
# Parmak izi (BrowserForge) — katman 3
# --------------------------------------------------------------------------

TZ_BY_PREFIX = [
    ("tr-", "Europe/Istanbul"), ("de-", "Europe/Berlin"),
    ("fr-", "Europe/Paris"), ("es-", "Europe/Madrid"),
    ("it-", "Europe/Rome"), ("nl-", "Europe/Amsterdam"),
    ("pl-", "Europe/Warsaw"), ("en-gb", "Europe/London"),
    ("pt-br", "America/Sao_Paulo"), ("en-au", "Australia/Sydney"),
    ("en-ca", "America/Toronto"), ("ja-", "Asia/Tokyo"),
    ("ko-", "Asia/Seoul"), ("zh-", "Asia/Shanghai"),
    ("ru-", "Europe/Moscow"), ("ar-", "Africa/Cairo"),
    ("id-", "Asia/Jakarta"), ("vi-", "Asia/Ho_Chi_Minh"),
]


def locale_to_timezone(locale):
    lo = (locale or "").lower()
    for pref, tz in TZ_BY_PREFIX:
        if lo.startswith(pref):
            return tz
    return "Europe/Istanbul" if lo.startswith("tr") else "America/New_York"


def socks5_fetch(url, proxy, timeout=15):
    """ SOCKS5 proxy üzerinden ham HTTP GET (PySocks ile, DNS de proxy'den)."""
    import socks
    host, port, ptype = parse_proxy(proxy)
    if not ptype.startswith("socks"):
        raise ValueError("sadece socks5 destekleniyor")
    s = socks.socksocket()
    s.set_proxy(socks.SOCKS5, host, port, rdns=True)
    s.settimeout(timeout)
    s.connect((url.split("/")[2], 80))
    path = "/" + "/".join(url.split("/")[3:])
    s.sendall(f"GET /{path} HTTP/1.1\r\nHost: {url.split('/')[2]}\r\n"
              f"Connection: close\r\nUser-Agent: curl/8.5.0\r\n\r\n".encode())
    raw = b""
    while True:
        chunk = s.recv(65536)
        if not chunk:
            break
        raw += chunk
    return raw.split(b"\r\n\r\n", 1)[1].decode("utf-8", "ignore")


def ip_timezone(proxy):
    """Çıkış IP'sinin saat dilimi — tutarlılık için (İstanbul IP = tz İstanbul)."""
    url = "http://ip-api.com/json?fields=timezone"
    try:
        if not proxy:
            return json.loads(http_get(url).decode()).get("timezone")
        host, port, ptype = parse_proxy(proxy)
        if ptype.startswith("socks"):
            return json.loads(socks5_fetch(url, proxy)).get("timezone")
        return None  # http proxy: tarayıcı içinden çözülür
    except Exception:
        return None


def gen_fingerprint(fp_mode, real_major):
    """BrowserForge parmak izi + gerçek binary sürüm eşleştirmesi.

    fp_mode: 'windows' | 'macos' | 'linux' | 'native' (override yok)
    """
    if fp_mode == "native":
        return None
    from browserforge.fingerprints import FingerprintGenerator
    gen = FingerprintGenerator(
        browser="chrome",
        os={"windows": "windows", "macos": "macos",
            "linux": "linux"}.get(fp_mode, "windows"),
        locale="en-US")
    fp = gen.generate()
    ua = fp.navigator.userAgent
    if real_major:
        # KRİTİK ince ayar: UA ana sürümünü gerçek binary ile eşitle.
        # (BrowserForge'un UA'sı 156, binary 158 → uyumsuzluk = bot sinyali)
        ua = re.sub(r"Chrome/\d+\.", f"Chrome/{real_major}.", ua)
    screen = getattr(fp.screen, "screen", fp.screen)
    w = int(getattr(screen, "width", 0) or 1920)
    h = int(getattr(screen, "height", 0) or 1080)
    return {"user_agent": ua,
            "locale": fp.navigator.language or "en-US",
            "timezone": locale_to_timezone(fp.navigator.language),
            "screen_w": w, "screen_h": h,
            "platform": fp.navigator.platform,
            "video_card": {"vendor": getattr(fp.videoCard, "vendor", None),
                           "renderer": getattr(fp.videoCard, "renderer", None)},
            "cores": int(getattr(fp.navigator, "hardwareConcurrency", 8) or 8),
            "memory": int(getattr(fp.navigator, "deviceMemory", 8) or 8)}


# --------------------------------------------------------------------------
# Oturum soyutlaması — hepsi .goto/.text/.close bilir
# --------------------------------------------------------------------------


class Session:
    """Playwright page (patchright/playwright/camoufox) veya nodriver tab."""

    def __init__(self, page=None, tab=None, xvfb=None, closer=None, engine=""):
        self.page = page
        self.tab = tab
        self.xvfb = xvfb
        self.closer = closer
        self.engine = engine

    def goto(self, url, settle=5):
        last = None
        for _ in range(3):
            try:
                self.page.goto(url, timeout=NAV_TIMEOUT_MS,
                               wait_until="domcontentloaded")
                last = None
                break
            except Exception as e:
                if "interrupted by another navigation" in str(e):
                    time.sleep(2)  # camoufox parmak izi kurulumu yarışabilir
                    continue
                raise
        if last:
            raise last
        time.sleep(settle)

    def text(self):
        return self.page.evaluate("() => document.body.innerText")

    def close(self):
        if self.closer:
            try:
                self.closer()
            except Exception:
                pass
        if self.xvfb:
            self.xvfb.stop()


class NodriverSession(Session):
    def __init__(self, loop, browser, xvfb=None):
        super().__init__(tab=None, xvfb=xvfb, engine="nodriver/cdp")
        self.loop = loop
        self.browser = browser

    def goto(self, url, settle=5):
        self.tab = self.loop.run_until_complete(self.browser.get(url))
        self.loop.run_until_complete(self.tab.sleep(settle))

    def text(self):
        return self.loop.run_until_complete(
            self.tab.evaluate("document.body.innerText"))

    def close(self):
        try:
            self.loop.run_until_complete(self.browser.close())
        except Exception:
            pass
        if self.xvfb:
            self.xvfb.stop()


def _chrome_binary():
    """Gerçek Chrome: env > kurulu > patchright chromium'u (yedek)."""
    env = os.environ.get("STEALTH_CHROME_BIN")
    if env and os.path.exists(env):
        return env, chrome_major(env)
    if os.path.exists(CHROME_BIN) and chrome_major(CHROME_BIN):
        return CHROME_BIN, chrome_major(CHROME_BIN)
    base = os.path.join(HOME, ".cache", "ms-playwright")
    # tur-11 onarımı: playwright >=1.57 layout 'chrome-linux64' de olabilir
    subdirs = ("chrome-linux", "chrome-linux64")
    cands = [d for d in _glob.glob(os.path.join(base, "chromium-*"))
             if any(os.path.isdir(os.path.join(d, s)) for s in subdirs)]
    for d in sorted(cands, reverse=True):
        for s in subdirs:
            binp = os.path.join(d, s, "chrome")
            if os.path.exists(binp):
                return binp, chrome_major(binp)
    return None, None


def _pick_headed(headed):
    """headed iste; Xvfb yoksa headless'e düş ve UYAR."""
    xvfb_ok = shutil.which("Xvfb") is not None
    if headed and not xvfb_ok:
        print("UYARI: Xvfb yok → headless kullanılıyor (UA'da "
              "'HeadlessChrome' sızıntısı olabilir; 'apt install xvfb' öner)")
        return False
    return headed


# --------------------------------------------------------------------------
# Motorlar
# --------------------------------------------------------------------------


# --- WebGL / donanım yaması (katman 3) -------------------------------------

WEBGL_PATCH = """
(() => {
  const VC = __VC_JSON__;
  const patch = (proto) => {
    if (!proto) return;
    const orig = proto.getParameter;
    proto.getParameter = function (p) {
      if (p === 37445) return VC.vendor;    // UNMASKED_VENDOR_WEBGL
      if (p === 37446) return VC.renderer;  // UNMASKED_RENDERER_WEBGL
      if (p === 7936) return 'WebKit';
      if (p === 7937) return 'WebKit WebGL';
      return orig.apply(this, arguments);
    };
  };
  patch(window.WebGLRenderingContext);
  patch(window.WebGL2RenderingContext);
  try {
    Object.defineProperty(navigator, 'hardwareConcurrency',
                          {get: () => __HC__});
    Object.defineProperty(navigator, 'deviceMemory',
                          {get: () => __DM__});
  } catch (e) {}
})();
"""


def webgl_init_script(fp):
    """WebGL ANGLE değerlerini parmak izinin kartıyla eşleştir.

    Konteynerde GPU yok → Chrome 'SwiftShader' rapor eder; UA Windows derken
    WebGL Linux SwiftShader derse pixelscan 'masking detected' der. Bu yama
    ANGLE değerlerini fp['video_card'] ile eşitler (botright yöntemi) +
    cores/RAM'ı parmak iziyle eşitler (creepjs 'Windows (Linux x86_64)' gibi
    aykırılıkları da kapatmaya yardım eder).
    """
    vc = (fp or {}).get("video_card") if isinstance(fp, dict) \
        else getattr(fp, "videoCard", None)
    if isinstance(vc, dict):
        vc = type("VC", (), vc)()  # attribute erişimi için sar
    if not vc or not getattr(vc, "vendor", None) or \
       not getattr(vc, "renderer", None):
        return None
    js = WEBGL_PATCH.replace(
        "__VC_JSON__",
        json.dumps({"vendor": vc.vendor, "renderer": vc.renderer}))
    if isinstance(fp, dict):
        hc = fp.get("cores", 8)
        dm = fp.get("memory", 8)
    else:
        nav = getattr(fp, "navigator", None)
        hc = getattr(nav, "hardwareConcurrency", 8) or 8
        dm = getattr(nav, "deviceMemory", 8) or 8
    return (js.replace("__HC__", str(hc))
              .replace("__DM__", str(dm)))


def launch_patchright(proxy, fp_mode, headed=True, locale=None, tz=None):
    """VARSAYILAN motor: gerçek Chrome + patchright + Xvfb + parmak izi."""
    from patchright.sync_api import sync_playwright
    chrome_bin, major = _chrome_binary()
    if not chrome_bin:
        die("Chrome binary yok → 'python3 stealth_browser.py setup' çalıştır")
    fp = gen_fingerprint(fp_mode, major)
    # SAAT DİLİMİ TUTARLILIĞI (pixelscan 'Timezone spoofed' telafisi):
    # tarayıcı tz = çıkış IP'sinin gerçek tz'si; bulunamazsa fp varsayılanı
    if tz is None and fp:
        tz = ip_timezone(proxy) or fp["timezone"]
    elif tz is None:
        tz = ip_timezone(proxy)
    w, h = (fp["screen_w"], fp["screen_h"]) if fp else (1366, 768)
    xvfb = Xvfb(w, h)
    if _pick_headed(headed):
        xvfb.start()
    pw = sync_playwright().start()
    launch_kwargs = {"headless": not headed, "executable_path": chrome_bin}
    if proxy:
        launch_kwargs["proxy"] = {"server": proxy}
        # WebRTC sızıntısı: STUN UDP'si proxy'siz gider ve GERÇEK DC IP'yi
        # ele verir (HTTP IP'si ≠ WebRTC IP'si = 'proxy detected').
        # Bu bayrak proxy'ye gitmeyen UDP'yi kapatır (camoufox bunu içte yapar)
        launch_kwargs["args"] = [
            "--force-webrtc-ip-handling-policy=disable_non_proxied_udp"]
    browser = pw.chromium.launch(**launch_kwargs)

    def close():
        try:
            browser.close()
        except Exception:
            pass
        pw.stop()

    try:
        ctx_kwargs = {"viewport": {"width": w, "height": h}}
        if fp:
            # setUserAgentOverride → UA + appVersion + platform birlikte
            # değişir; brands gerçek binary'den gelir (sürüm eşitlendi)
            ctx_kwargs.update({
                "user_agent": fp["user_agent"],
                "locale": locale or fp["locale"]})
            if tz:
                ctx_kwargs["timezone_id"] = tz
        else:
            if locale:
                ctx_kwargs["locale"] = locale
            if tz:
                ctx_kwargs["timezone_id"] = tz
        ctx = browser.new_context(**ctx_kwargs)
        patch_js = webgl_init_script(fp) if fp else None
        if patch_js:
            ctx.add_init_script(patch_js)
        page = ctx.new_page()
        return Session(page=page, xvfb=xvfb, closer=close,
                       engine=f"patchright/chrome{major}")
    except Exception:
        close()
        xvfb.stop()
        raise


def launch_camoufox(proxy, fp_mode, headed=True, locale=None, tz=None):
    """Firefox motoru: C++ seviyesinde parmak izi; proxy varsa saat dilimi +
    WebRTC IP'yi çıkış IP'sinden OTOMATİK türetir (geoip)."""
    from camoufox.sync_api import Camoufox
    kwargs = {"i_know_what_im_doing": True}  # canvas-noise kasıtlı
    if _pick_headed(headed) and shutil.which("Xvfb"):
        kwargs["headless"] = "virtual"   # kendi Xvfb'sini kendi açar
    else:
        kwargs["headless"] = True
    if proxy:
        kwargs["proxy"] = {"server": proxy}
    # geoip=True: saat dilimi + WebRTC IP + konumu ÇIKIŞ IP'sine göre
    # senkronlar (proxy arkasındayken proxy IP'sinden; WARP ile AS13335)
    kwargs["geoip"] = True
    if fp_mode in ("windows", "macos", "linux"):
        kwargs["os"] = fp_mode
    if locale:
        kwargs["locale"] = [locale, "en-US"] if not locale.startswith("en") \
            else [locale]
    camoufox_cm = Camoufox(**kwargs)
    # Camoufox bir context manager'dır: __enter__ gerçek playwright
    # Browser'ı döndürür (new_page onun üstünde)
    browser = camoufox_cm.__enter__()

    def close():
        try:
            camoufox_cm.__exit__(None, None, None)
        except Exception:
            pass

    page = browser.new_page()
    return Session(page=page, closer=close,
                   engine="camoufox/firefox")


def launch_nodriver(proxy, fp_mode, headed=True, locale=None, tz=None):
    """Saf CDP motoru (Playwright yok): süitlerde en temiz sonuç veren yol."""
    import nodriver
    chrome_bin, major = _chrome_binary()
    if not chrome_bin:
        die("Chrome binary yok → 'python3 stealth_browser.py setup' çalıştır")
    xvfb = Xvfb()
    if _pick_headed(headed):
        xvfb.start()
    kwargs = {"headless": not headed,
              "browser_executable_path": chrome_bin}
    if proxy:
        # nodriver Config'de proxy parametresi YOK → Chrome bayrağı olarak:
        kwargs["browser_args"] = [
            f"--proxy-server={proxy}",
            "--force-webrtc-ip-handling-policy=disable_non_proxied_udp"]
    loop = asyncio.new_event_loop()
    browser = loop.run_until_complete(nodriver.start(**kwargs))
    return NodriverSession(loop, browser, xvfb=xvfb)


def launch_playwright(proxy, fp_mode, headed=True, locale=None, tz=None):
    """BAZ motor — karşılaştırma/debug için (sızıntılı olduğu bilinir)."""
    from playwright.sync_api import sync_playwright
    chrome_bin, major = _chrome_binary()
    xvfb = Xvfb()
    if _pick_headed(headed):
        xvfb.start()
    pw = sync_playwright().start()
    kwargs = {"headless": not headed}
    if chrome_bin:
        kwargs["executable_path"] = chrome_bin
    else:
        kwargs["channel"] = "chromium"
    if proxy:
        kwargs["proxy"] = {"server": proxy}
    browser = pw.chromium.launch(**kwargs)

    def close():
        try:
            browser.close()
        except Exception:
            pass
        pw.stop()

    ctx_kw = {"viewport": {"width": 1366, "height": 768}}
    if locale:
        ctx_kw["locale"] = locale
    if tz:
        ctx_kw["timezone_id"] = tz
    ctx = browser.new_context(**ctx_kw)
    page = ctx.new_page()
    return Session(page=page, xvfb=xvfb, closer=close,
                   engine=f"playwright/chrome{major or ''}")


STEALTH_INIT_JS = """
(() => {
  // navigator.webdriver — Playwright'ın klasik sızıntısı
  try {
    Object.defineProperty(navigator, 'webdriver',
                          {get: () => false, configurable: true});
  } catch (e) {}
  // CPU/RAM — parmak iziyle eşitle (creepjs 'Windows (Linux x86_64)' kapatma)
  try {
    Object.defineProperty(navigator, 'hardwareConcurrency',
                          {get: () => __HC__});
    Object.defineProperty(navigator, 'deviceMemory', {get: () => __DM__});
  } catch (e) {}
  // WebGL — konteynerin SwiftShader'ı yerine parmak izinin kartı
  const VC = __VC_JSON__;
  const patch = (proto) => {
    if (!proto) return;
    const orig = proto.getParameter;
    proto.getParameter = function (p) {
      if (p === 37445) return VC.vendor;    // UNMASKED_VENDOR_WEBGL
      if (p === 37446) return VC.renderer;  // UNMASKED_RENDERER_WEBGL
      if (p === 7936) return 'WebKit';
      if (p === 7937) return 'WebKit WebGL';
      return orig.apply(this, arguments);
    };
  };
  patch(window.WebGLRenderingContext);
  patch(window.WebGL2RenderingContext);
  // plugins — headless'ta boş PluginArray klasik sızıntısı
  try {
    if (navigator.plugins.length === 0) {
      Object.defineProperty(navigator, 'plugins', {
        get: () => [
          {name: 'PDF Viewer', filename: 'internal-pdf-viewer',
           description: 'Portable Document Format'},
          {name: 'Chrome PDF Viewer', filename: 'internal-pdf-viewer',
           description: 'Portable Document Format'},
          {name: 'Chromium PDF Viewer', filename: 'internal-pdf-viewer',
           description: 'Portable Document Format'},
          {name: 'Microsoft Edge PDF Viewer', filename: 'internal-pdf-viewer',
           description: 'Portable Document Format'},
          {name: 'WebKit built-in PDF', filename: 'internal-pdf-viewer',
           description: 'Portable Document Format'}],
        configurable: true});
    }
  } catch (e) {}
})();
"""


def stealth_init_script(fp):
    """DIY init script: webdriver + CPU/RAM + WebGL + plugins (chrome motoru)."""
    vc = (fp or {}).get("video_card") if isinstance(fp, dict) else None
    if not vc:
        return None
    js = (STEALTH_INIT_JS
          .replace("__VC_JSON__",
                   json.dumps({"vendor": vc["vendor"],
                               "renderer": vc["renderer"]})))
    if isinstance(fp, dict):
        hc, dm = fp.get("cores", 8), fp.get("memory", 8)
    else:
        nav = getattr(fp, "navigator", None)
        hc = getattr(nav, "hardwareConcurrency", 8) or 8
        dm = getattr(nav, "deviceMemory", 8) or 8
    return (js.replace("__HC__", str(hc)).replace("__DM__", str(dm)))


def launch_chrome(proxy, fp_mode, headed=True, locale=None, tz=None):
    """'chrome' motoru (DIY): vanilla Playwright + gerçek Chrome + Xvfb +
    kendi init script'lerimiz.

    Patchright tüm add_init_script'leri bilinçli düşürür (CDP sızıntısı
    yok ama parmak izi yaması da yok). Bu motor tersini seçer: Playwright'ın
    --enable-automation bayrağını ignore_default_args ile söker + webdriver/
    WebGL/plugins'i init script'le yamar. Kural: ne sızarsa yama!
    """
    from playwright.sync_api import sync_playwright
    chrome_bin, major = _chrome_binary()
    if not chrome_bin:
        die("Chrome binary yok → 'python3 stealth_browser.py setup' çalıştır")
    fp = gen_fingerprint(fp_mode, major)
    if tz is None and fp:
        tz = ip_timezone(proxy) or fp["timezone"]
    elif tz is None:
        tz = ip_timezone(proxy)
    w, h = (fp["screen_w"], fp["screen_h"]) if fp else (1366, 768)
    xvfb = Xvfb(w, h)
    if _pick_headed(headed):
        xvfb.start()
    pw = sync_playwright().start()
    launch_kwargs = {
        "headless": not headed,
        "executable_path": chrome_bin,
        # Playwright'ın klasik otomasyon sızıntısı bayrağını at:
        "ignore_default_args": ["--enable-automation"],
        "args": ["--disable-blink-features=AutomationControlled"],
    }
    if proxy:
        launch_kwargs["proxy"] = {"server": proxy}
        launch_kwargs["args"].append(
            "--force-webrtc-ip-handling-policy=disable_non_proxied_udp")
    browser = pw.chromium.launch(**launch_kwargs)

    def close():
        try:
            browser.close()
        except Exception:
            pass
        pw.stop()

    try:
        ctx_kwargs = {"viewport": {"width": w, "height": h}}
        if fp:
            ctx_kwargs.update({
                "user_agent": fp["user_agent"],
                "locale": locale or fp["locale"]})
            if tz:
                ctx_kwargs["timezone_id"] = tz
        else:
            if locale:
                ctx_kwargs["locale"] = locale
            if tz:
                ctx_kwargs["timezone_id"] = tz
        ctx = browser.new_context(**ctx_kwargs)
        init_js = stealth_init_script(fp)
        if init_js:
            ctx.add_init_script(init_js)
        page = ctx.new_page()
        return Session(page=page, xvfb=xvfb, closer=close,
                       engine=f"chrome(chrome{major})")
    except Exception:
        close()
        xvfb.stop()
        raise


ENGINES = {
    "patchright": launch_patchright,
    "chrome": launch_chrome,
    "camoufox": launch_camoufox,
    "nodriver": launch_nodriver,
    "playwright": launch_playwright,
}


def resolve_engine(name):
    if name and name != "auto":
        if name not in ENGINES:
            die(f"bilinmeyen motor: {name} (var: {', '.join(ENGINES)})")
        return name
    for cand in ("patchright", "chrome", "camoufox", "nodriver", "playwright"):
        if have(cand):
            return cand
    die("hiç motor yok → pip install patchright browserforge")


def launch_stealth(engine="patchright", proxy=None, fingerprint="windows",
                   headless=False, locale=None, timezone=None):
    """Kütüphane girişi: with launch_stealth(...) as page: ...

    engine     : patchright (önerilen) | camoufox | nodriver | playwright
    proxy      : socks5://127.0.0.1:1080 (WARP) | http://... (Opera/Hola)
    fingerprint: windows | macos | linux | native (override yok)
    headless   : False (Xvfb headed — önerilen) | True
    """
    fn = ENGINES[resolve_engine(engine)]
    return fn(proxy, fingerprint, headed=not headless, locale=locale,
              tz=timezone)


# --------------------------------------------------------------------------
# Tespit süiti (check) — 8 hedef, her biri kendi parser'ıyla
# --------------------------------------------------------------------------

def parse_sannysoft(page):
    rows = page.evaluate(
        """() => {const out=[];document.querySelectorAll('tr').forEach(tr=>{
        const tds=tr.querySelectorAll('td');
        if(tds.length>=2)out.push([tds[0].innerText.trim(),
        tds[1].innerText.trim()]);});return out;}""") or []
    ua = page.evaluate("() => navigator.userAgent") or ""
    firefox_ua = "Firefox" in ua
    fails = []
    for row in rows or []:
        if not isinstance(row, (list, tuple)) or len(row) < 2:
            continue
        name, val = row[0], (row[1] or "").lower()
        if "passed" in val:
            continue
        if "failed" in val or "missing" in val or "detected" in val:
            # Firefox'ta Chrome'a özgü satırların 'missing' olması normaldir
            if firefox_ua and ("chrome" in name.lower() or "chrome" in val):
                continue
            fails.append(f"{name}: {val.strip()}")
    return {"detail": f"{len(rows)} satır, {len(fails)} hata: "
                      + "; ".join(fails)[:90],
            "ok": not fails, "score": f"{len(rows)-len(fails)}/{len(rows)}"}


def parse_botd(page):
    body = (page.evaluate("() => document.body.innerText") or "")[:6000]
    low = body.lower()
    bot = '"bot": true' in low or '"bot":true' in low
    kind = ""
    i = low.find("botkind")
    if i >= 0:
        kind = body[i:i + 40].replace("\n", " ")
    return {"detail": kind or ("bot=false" if not bot else "bot=true"),
            "ok": not bot, "score": "bot=false" if not bot else kind[:36]}


def parse_browserscan(page):
    body = (page.evaluate("() => document.body.innerText") or "")[:8000]
    lines = [l.strip() for l in body.splitlines() if l.strip()]
    wd_pair, nav_wd = None, None
    for i, l in enumerate(lines):
        if l == "WebDriver" and i + 1 < len(lines):
            wd_pair = lines[i + 1]
        if l == "webdriver" and i + 1 < len(lines):
            nav_wd = lines[i + 1].lower()
    ok = (wd_pair == "Normal" and nav_wd in ("false", None)) or \
         (wd_pair is None and nav_wd == "false")
    return {"detail": f"WebDriver={wd_pair} navigator.webdriver={nav_wd}",
            "ok": ok, "score": "Normal" if ok else str(wd_pair or "?")}


def parse_tlspeet(page):
    raw = (page.evaluate("() => document.body.innerText") or "")
    try:
        d = json.loads(raw)
        h2 = str(d.get("http_version")) == "h2"
        return {"detail": f"JA4={d.get('ja4')} HTTP/{d.get('http_version')}",
                "ok": h2, "score": str(d.get("ja4"))[:34]}
    except Exception:
        return {"detail": "JSON parse edilemedi", "ok": False, "score": "-"}


DC_ORG_PATTERNS = [  # bilinen datacenter/bulut sağlayıcı işaretleri
    "alibaba", "amazon", "google cloud", "digitalocean", "ovh",
    "hetzner", "linode", "leaseweb", "akamai", "microsoft azure",
    "choopa", "vultr", "oracle cloud", "tencent", "contabo",
]


def parse_ipwho(page):
    """IP/ASN katmanı — ipwho.is (https + IPv6 uyumlu; ip-api tarayıcı
    IPv6'sında boş dönüyor). WARP (AS13335) = tüketici VPN = temiz."""
    raw = (page.evaluate("() => document.body.innerText") or "")
    try:
        d = json.loads(raw)
        conn = d.get("connection") or {}
        asn = str(conn.get("asn", ""))
        org = str(conn.get("org", conn.get("isp", "")))[:40]
        ip = d.get("ip")
        country = d.get("country", "")
        low = org.lower()
        is_dc = any(p in low for p in DC_ORG_PATTERNS)
        is_warp = asn == "13335" or "cloudflare" in low
        ok = (not is_dc) and is_warp if "warp" in low else not is_dc
        # özet: DC değil → temiz (WARP'ın kendisi 'hosting=false' verir;
        # ip-api curl'la da doğrulanabilir: warp_vpn.py check)
        return {"detail": f"{ip} | AS{asn} {org} | {country} "
                          f"{'(DC!)' if is_dc else '(tüketici/WARP çıkışı)' if is_warp else ''}",
                "ok": not is_dc,
                "score": "temiz" if not is_dc else "DATACENTER"}
    except Exception:
        return {"detail": "parse hatası", "ok": False, "score": "-"}


def parse_creepjs(page):
    trust, lies = None, None
    # creepjs sonuçları KAPALI akordeonlardadır → innerText değil textContent
    for _ in range(24):  # ~120 sn — CreepJS ağır hesap yapar
        body = (page.evaluate("() => document.body.textContent") or "")
        flat = " ".join(body.lower().split())
        m = re.search(r"trust score\s*:([^,.]{1,25})", flat)
        if m:
            trust = "trust score:" + m.group(1).strip()
        m2 = re.search(r"lies?\s*[:=]\s*(\d+)", flat)
        if m2:
            lies = f"lies:{m2.group(1)}"
        if trust and lies:
            break
        time.sleep(5)
    ok = None
    if trust:
        tl = trust.split(":")[-1].lower()
        if "n/a" in tl:
            ok = True
        else:
            m = re.search(r"([0-9.]+)\s*%", trust)
            if m:
                ok = float(m.group(1)) >= 50
    return {"detail": f"trust={trust} | {lies}", "ok": ok,
            "score": (trust or "")[:38]}


def parse_iphey(page):
    body = (page.evaluate("() => document.body.innerText") or "")[:6000]
    flat = " ".join(body.lower().split())
    # iphey verdict kelimesi boş render olursa sitenin puan API'si IP'yi
    # reddediyordur (datacenter) → MX skorunu DOM'dan dene
    score = None
    try:
        score = page.evaluate(
            "() => (document.querySelector('.score-value')||{})"
            ".innerText || ''")
    except Exception:
        pass
    if "looks unreliable" in flat or "looks suspicious" in flat:
        ok, verdict = False, "Unreliable/Suspicious"
    elif "looks reliable" in flat or "not a robot" in flat:
        ok, verdict = True, "Reliable"
    elif score and score.strip().isdigit():
        val = int(score.strip())
        ok, verdict = (val >= 50), f"MX skor={val}"
    else:
        ok, verdict = None, "? (verdict boş — sitenin puanlama API'si " \
                            "IP'yi reddediyor olabilir)"
    return {"detail": verdict, "ok": ok, "score": verdict[:38]}


def parse_pixelscan(page):
    body = (page.evaluate("() => document.body.innerText") or "")[:12000]
    flat = " ".join(body.lower().split())
    if "you are not a robot" in flat:
        ok, score = True, "not-a-robot"
    elif "you are a robot" in flat or "blocked" in flat:
        ok, score = False, "robot/blocked"
    elif "no automated behavior detected" in flat:
        ok, score = True, "otomasyon yok"
    else:
        ok, score = None, "?"
    # tutarlılık ipuçları: 'masking detected' / 'inconsistent'
    warns = []
    for kw in ["masking detected", "inconsistent", "timezone spoofed",
               "proxy detected"]:
        if kw in flat:
            warns.append(kw)
    if ok is True and warns:
        score += " [uyarı: " + ", ".join(warns[:3]) + "]"
    return {"detail": score + (" | uyarılar: " + "; ".join(warns)
                               if warns else ""),
            "ok": ok, "score": score[:60]}


CHECKS = [
    ("sannysoft", "https://bot.sannysoft.com/", parse_sannysoft, 6, None),
    ("botd", "https://fingerprintjs.github.io/BotD/main", parse_botd, 6, None),
    ("browserscan", "https://www.browserscan.net/bot-detection",
     parse_browserscan, 10, None),
    ("tlspeet", "https://tls.peet.ws/api/clean", parse_tlspeet, 5, None),
    ("ipwho", "https://ipwho.is/", parse_ipwho, 5, None),
    ("creepjs", "https://abrahamjuliot.github.io/creepjs/", parse_creepjs,
     8, None),
    ("iphey", "https://iphey.com/", parse_iphey, 14, None),
    ("pixelscan", "https://pixelscan.net/", parse_pixelscan, 12,
     "scan_button"),
]


def _do_pixelscan_action(sess):
    """pixelscan taraması otomatik başlamaz → 'Scan My Browser' tıkla."""
    try:
        if sess.page is not None:
            btn = sess.page.get_by_text("Scan My Browser", exact=False).first
            btn.click(timeout=12000)
            time.sleep(22)
        elif getattr(sess, "tab", None) is not None:
            async def _click():
                el = await sess.tab.find("Scan My Browser", best_match=True)
                if el:
                    await el.click()
            sess.loop.run_until_complete(_click())
            time.sleep(22)
    except Exception:
        pass  # buton yoksa tarama zaten otomatik başlamıştır


class _NodriverFakePage:
    """nodriver'ı page.evaluate arayüzüne uydurur (parser'lar değişmez)."""

    def __init__(self, sess):
        self._s = sess

    def evaluate(self, js):
        # DİKKAT: satır sorgusu 'td.innerText' içerir → önce kontrol et,
        # yoksa gövde metnine düşer (13650 'satır' = 13650 karakter!)
        if "querySelectorAll" in js and "'tr'" in js:
            rows = self._run(
                "JSON.stringify(Array.from("
                "document.querySelectorAll('tr')).map(tr=>"
                "Array.from(tr.querySelectorAll('td')).map("
                "td=>td.innerText.trim())))")
            return [r for r in json.loads(rows or "[]") if len(r) >= 2]
        if "navigator.userAgent" in js:
            return self._run("navigator.userAgent")
        if "textContent" in js:
            return self._run("document.body.textContent")
        if "innerText" in js:
            return self._run("document.body.innerText")
        if "querySelector" in js:
            return None  # DOM sorguları nodriver yolunda desteklenmez
        return None

    def _run(self, js):
        return self._s.loop.run_until_complete(self._s.tab.evaluate(js))


def run_check(engine, proxy, fp_mode, only=None, skip=(), headed=True,
              locale=None, tz=None):
    eng_fn = ENGINES[engine]
    results = {}
    for name, url, parser, settle, action in CHECKS:
        if name in skip or (only and name not in only):
            continue
        t0 = time.time()
        try:
            sess = eng_fn(proxy, fp_mode, headed=headed, locale=locale, tz=tz)
            try:
                sess.goto(url, settle=settle)
                if action == "scan_button":
                    _do_pixelscan_action(sess)
                if sess.page is not None:
                    res = parser(sess.page)
                else:
                    res = parser(_NodriverFakePage(sess))
            finally:
                sess.close()
            res["elapsed"] = round(time.time() - t0, 1)
            results[name] = res
            mark = "TAMAM" if res["ok"] is True else \
                   ("BİLİN" if res["ok"] is None else "FAIL ")
            log(f"  {name:12s} {mark} {str(res.get('score'))[:34]:34s}"
                f"({res['elapsed']}s)")
        except Exception as e:
            results[name] = {"ok": False, "score": "ERROR",
                             "detail": f"{type(e).__name__}: {e}"[:150],
                             "elapsed": round(time.time() - t0, 1)}
            log(f"  {name:12s} ERROR {type(e).__name__}: {str(e)[:80]}")
    return results


def cmd_check(args):
    engine = resolve_engine(args.engine)
    print(f"Motor: {engine} | parmak izi: {args.fingerprint} | "
          f"proxy: {args.proxy or 'YOK (direkt IP)'} | "
          f"mod: {'HEADLESS' if args.headless else 'headed (Xvfb)'}")
    if args.headless:
        print("UYARI: headless — UA'da 'HeadlessChrome' sızıntısı olabilir; "
              "Xvfb kuruluysa headed (varsayılan) kullan")
    only = set(args.only.split(",")) if args.only else None
    skip = set(args.skip.split(",")) if args.skip else set()
    if args.fast:
        skip.add("creepjs")
    tz = args.timezone
    if args.tz_auto and not tz:
        tz = ip_timezone(args.proxy)
        if tz:
            print(f"Saat dilimi çıkış IP'sinden: {tz}")
    t0 = time.time()
    results = run_check(engine, args.proxy, args.fingerprint, only, skip,
                        headed=not args.headless, locale=args.locale, tz=tz)
    ok_n = sum(1 for r in results.values() if r["ok"] is True)
    fail_n = sum(1 for r in results.values() if r["ok"] is False)
    unk_n = sum(1 for r in results.values() if r["ok"] is None)
    total = len(results)
    print("\n" + "=" * 78)
    print(f"SONUÇ: {ok_n}/{total} TAMAM | {fail_n} FAIL | {unk_n} bilinmez "
          f"({round(time.time()-t0,1)}s) — motor={engine} "
          f"proxy={args.proxy or 'yok'}")
    print("=" * 78)
    ip_res = results.get("ipwho", {})
    if ip_res.get("ok") is False and "DC!" in str(ip_res.get("detail")):
        print("IP KATMANI ÇÖKTÜ (datacenter): → "
              "../Net_VPN/warp_vpn.py serve 1080 && --proxy "
              "socks5://127.0.0.1:1080")
    elif fail_n == 0 and ok_n > 0:
        print("Bot teşhisi yok: bu profil + çıkışla 'insan' görünümü sağlandı")
    elif fail_n:
        print("Tarayıcı katmanı sızıntısı: --engine camoufox / nodriver dene, "
              "headed bırakma (--headless KULLANMA), ya da parmak izini "
              "native yap")
    if args.json:
        with open(args.json, "w") as f:
            json.dump({"engine": engine, "proxy": args.proxy,
                       "fingerprint": args.fingerprint,
                       "ts": datetime.datetime.now().isoformat(),
                       "results": results}, f, ensure_ascii=False, indent=1)
        print(f"JSON: {args.json}")


# --------------------------------------------------------------------------
# ipcheck — IP katmanı
# --------------------------------------------------------------------------


def cmd_ipcheck(args):
    url = ("http://ip-api.com/json?fields=query,country,city,as,org,isp,"
           "hosting,proxy,mobile,timezone")
    if args.proxy and parse_proxy(args.proxy)[2].startswith("socks"):
        d = json.loads(socks5_fetch(url, args.proxy))
    elif args.proxy:
        die("http proxy için: curl -x " + args.proxy + " '" + url + "'")
    else:
        d = json.loads(http_get(url).decode())
    print(f"IP        : {d.get('query')}")
    print(f"Konum     : {d.get('city')} / {d.get('country')} "
          f"(tz={d.get('timezone')})")
    print(f"ASN       : {d.get('as')}")
    print(f"Org/ISP   : {d.get('org')} / {d.get('isp')}")
    print(f"Datacenter: {'EVET' if d.get('hosting') else 'HAYIR'} "
          f"(hosting={d.get('hosting')} proxy={d.get('proxy')})")
    print("SONUÇ     : " + ("DATACENTER → VPN gerekiyor (Net_VPN/warp_vpn.py)"
          if d.get("hosting") else "IP katmanı temiz görünüyor"))


# --------------------------------------------------------------------------
# open / eval
# --------------------------------------------------------------------------


def cmd_open(args):
    engine = resolve_engine(args.engine)
    tz = args.timezone or (ip_timezone(args.proxy) if args.tz_auto else None)
    sess = launch_stealth(engine, args.proxy, args.fingerprint,
                          headless=args.headless, locale=args.locale,
                          timezone=tz)
    try:
        sess.goto(args.url, settle=args.wait)
        if args.shot:
            sess.page.screenshot(path=args.shot, full_page=args.full)
            print(f"Ekran görüntüsü: {args.shot}")
        if args.links:
            for l in sess.page.eval_on_selector_all(
                    "a", "els => els.map(e => e.href)")[:500]:
                print(l)
        if args.html:
            html = sess.page.content()
            if args.html == "-":
                print(html)
            else:
                with open(args.html, "w") as f:
                    f.write(html)
                print(f"HTML: {args.html}")
        if args.text or not (args.shot or args.links or args.html):
            text = sess.text()
            if args.text == "-":
                print(text)
            elif args.text:
                with open(args.text, "w") as f:
                    f.write(text)
                print(f"Metin: {args.text} ({len(text)} karakter)")
            else:
                print(text[:3000])
    finally:
        sess.close()


def cmd_eval(args):
    engine = resolve_engine(args.engine)
    tz = args.timezone or (ip_timezone(args.proxy) if args.tz_auto else None)
    sess = launch_stealth(engine, args.proxy, args.fingerprint,
                          headless=args.headless, locale=args.locale,
                          timezone=tz)
    try:
        sess.goto(args.url, settle=args.wait)
        if sess.page is not None:
            res = sess.page.evaluate(args.js)
        else:
            res = sess.loop.run_until_complete(sess.tab.evaluate(args.js))
        if isinstance(res, (dict, list)):
            print(json.dumps(res, ensure_ascii=False, indent=1)[:8000])
        else:
            print(res)
    finally:
        sess.close()


# --------------------------------------------------------------------------
# doctor
# --------------------------------------------------------------------------


def cmd_doctor(args):
    print(f"stealth_browser.py v{VERSION} — teşhis\n" + "-" * 56)
    rows = [("Xvfb", bool(shutil.which("Xvfb")),
             "headed mod → HeadlessChrome sızıntısı YOK"),
            ("dpkg", bool(shutil.which("dpkg")),
             "gerçek Chrome kurulumu (dpkg -x, root yok)")]
    chrome_bin, major = _chrome_binary()
    rows.append(("Chrome binary", bool(chrome_bin),
                 f"sürüm {major} — {str(chrome_bin)[:46]}"))
    for mod, desc in [("patchright", "birincil motor (Playwright uyumlu API)"),
                      ("browserforge", "gerçekçi parmak izleri (katman 3)"),
                      ("camoufox", "Firefox motoru"),
                      ("nodriver", "saf CDP motoru"),
                      ("playwright", "baz motor (sızıntılı, karşılaştırma)")]:
        rows.append((mod, have(mod), desc))
    try:
        import camoufox.pkgman as pm
        cf = pm.camoufox_path(download_if_missing=False)
        rows.append(("camoufox binary", bool(cf), str(cf or "")[:46]))
    except Exception:
        rows.append(("camoufox binary", False,
                     "python3 -m camoufox fetch"))
    for name, ok, desc in rows:
        print(f"  [{'OK   ' if ok else 'EKSİK'}] {name:18s} {desc}")
    print("-" * 56)
    print("Eksikler için : python3 stealth_browser.py setup")
    print("Motorlar      : pip install patchright browserforge nodriver")
    print("camoufox      : pip install 'camoufox[geoip]' && "
          "python3 -m camoufox fetch")


# --------------------------------------------------------------------------

def main():
    ap = argparse.ArgumentParser(
        prog=PROG,
        description="AI ajanı için bot sanılmayan tarayıcı — gerçek Chrome + "
                    "Xvfb + parmak izi + VPN zinciri (AI_TOOLS/Net_VPN ile "
                    "birlikte)")
    ap.add_argument("--version", action="version", version=VERSION)
    sub = ap.add_subparsers(dest="cmd")

    sub.add_parser("doctor", help="bağımlılık teşhisi")
    sub.add_parser("setup", help="gerçek Google Chrome'u kur (dpkg -x)")

    c = sub.add_parser("check", help="8 sitelik bot tespit süiti")
    c.add_argument("--engine", default="auto",
                   help="patchright|camoufox|nodriver|playwright|auto")
    c.add_argument("--proxy", default=None,
                   help="socks5://127.0.0.1:1080 (WARP) — Net_VPN'den")
    c.add_argument("--fingerprint", default="windows",
                   choices=["windows", "macos", "linux", "native"],
                   help="katman-3 parmak izi (native = override yok)")
    c.add_argument("--headless", action="store_true",
                   help="Xvfb headed yerine headless (sızıntı riski!)")
    c.add_argument("--json", default=None, help="sonuç JSON dosyası")
    c.add_argument("--only", default=None, help="sadece bu testler (virgüllü)")
    c.add_argument("--skip", default=None, help="atlanacak testler")
    c.add_argument("--fast", action="store_true", help="creepjs'i atla")
    c.add_argument("--locale", default=None)
    c.add_argument("--timezone", default=None)
    c.add_argument("--tz-auto", action="store_true",
                   help="saat dilimini çıkış IP'sinden öğren (tutarlılık)")

    o = sub.add_parser("open", help="URL aç, içerik dök")
    o.add_argument("url")
    o.add_argument("--engine", default="auto")
    o.add_argument("--proxy", default=None)
    o.add_argument("--fingerprint", default="windows",
                   choices=["windows", "macos", "linux", "native"])
    o.add_argument("--headless", action="store_true")
    o.add_argument("--text", default=None, help="metni yaz ('-' = stdout)")
    o.add_argument("--html", default=None, help="ham HTML'i yaz")
    o.add_argument("--shot", default=None, help="ekran görüntüsü PNG")
    o.add_argument("--full", action="store_true", help="tam sayfa görüntü")
    o.add_argument("--links", action="store_true", help="linkleri listele")
    o.add_argument("--wait", type=float, default=5, help="settle (sn)")
    o.add_argument("--locale", default=None)
    o.add_argument("--timezone", default=None)
    o.add_argument("--tz-auto", action="store_true")

    e = sub.add_parser("eval", help="URL'de JavaScript çalıştır")
    e.add_argument("url")
    e.add_argument("js", help="JS ifadesi")
    e.add_argument("--engine", default="auto")
    e.add_argument("--proxy", default=None)
    e.add_argument("--fingerprint", default="windows",
                   choices=["windows", "macos", "linux", "native"])
    e.add_argument("--headless", action="store_true")
    e.add_argument("--wait", type=float, default=5)
    e.add_argument("--locale", default=None)
    e.add_argument("--timezone", default=None)
    e.add_argument("--tz-auto", action="store_true")

    i = sub.add_parser("ipcheck", help="IP/ASN/datacenter katmanı")
    i.add_argument("--proxy", default=None)

    args = ap.parse_args()
    if not args.cmd:
        ap.print_help()
        return
    {"doctor": cmd_doctor, "setup": cmd_setup, "check": cmd_check,
     "open": cmd_open, "eval": cmd_eval, "ipcheck": cmd_ipcheck}[args.cmd](args)


if __name__ == "__main__":
    main()
