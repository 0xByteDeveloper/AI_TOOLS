#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
browser_zoo.py — bilindik + bilinmedik tarayıcı hayvanat bahçesi (TUR-4).

SORU (kullanıcı, tur-4)
-----------------------
  1. "başka browserleri de dene brave, chrome, opera, firefox bilindik browser"
  2. "bilinmedik yani ai için anti bot browserler, camoufox gibi araştır
      onları da dene"
  3. "belki ungoogled chromium + request yaparsın js challengeyi ungooglede
      portlayıp geçersin (ungooglede useragent user bilgileri fingerprint
      vpn falan ekleyip)"

ARAŞTIRMA SONUCU (2026-12-08, GitHub taraması — kanıt antibot.md §8):
  BILINDIK (gerçek binary, rootsuz kurulum):
    brave  158.1.100.62  — Chromium taban + kendi farbling/shield katmanı
    opera  142.0.6098.9  — Chromium taban + Opera VPN/telemetri eklentileri
    firefox 161.0.1     — Gecko motoru (vanilla binary + geckodriver/selenium)
  BILINMEDIK (AI anti-bot, C++ seviyesi):
    apostate 155.0.8059.31 (heretic-tech/apostate) — Chromium fork, C++'ta
      persona (platform/GPU/font/voice/locale/tz) üretir; Python paketi
      patchright üzerinden sürer; MCP sunucusu AI ajanlara bağlar.
      pip install apostate && apostate install && apostate fonts install windows
    fingerprint-chromium 150.0.7871.186 (adryfish) — UNGOOGLED Chromium +
      C++ parmak izi sahteciliği; CLI bayraklarıyla sürülür:
      --fingerprint=<seed> --fingerprint-platform=windows --fingerprint-brand=Chrome
      --lang --accept-lang --timezone --disable-non-proxied-udp (WebRTC!)
    fury v0.8.6 (furyteamtop) — Chromium 158 fork, C++ persona; Linux masaüstü
      core'u YOK (yalnız macOS/Windows) → belgelendi, test edilemedi.
    donut / aliasmode / clawbrowser — GUI profil yöneticileri → katalogda.

MOTORLAR
--------
  brave-vanilla    : gerçek Brave + playwright, otomasyon işaretleri temiz
                     (--enable-automation yok) — Brave'in KENDİ farbling'i
                     tek başına ne veriyor, onu ölçer
  brave-stealth    : Brave + tur-3 yığını (stealth_ext v3 + winfonts + CDP
                     platform/UA + IP-senkron locale/tz)
  opera-vanilla    : aynı ölçüm Opera 142 için
  opera-stealth    : Opera + tur-3 yığını
  firefox-vanilla  : GERÇEK Firefox 161.0.1 tarball + geckodriver/selenium
                     (playwright juggler yaması YOK — saf binary)
  fpchromium       : ungoogled 150 + --fingerprint C++ sahteciliği
                     (JS yaması YOK — hepsi C++ katmanında)
  apostate         : apostate C++ persona (fingerprint=seed → her açılışta
                     AYNI makine — iphey tutarlılık ister) + geoip locale/tz
  (+ stealth_combo'nun tüm motorları da kullanılabilir: camoufox vb.)

KULLANIM
--------
  python3 browser_zoo.py setup                # eksik tarayıcıları indir/kur
  python3 browser_zoo.py list                # motor + binary durumları
  python3 browser_zoo.py check --engine apostate --vpn warp
  python3 browser_zoo.py check --engine fpchromium --vpn warp --json z.json
  python3 browser_zoo.py matrix --engines apostate,fpchromium,brave-stealth \
                                 --vpns warp
  python3 browser_zoo.py matrix --engines all-zoo --vpns warp

NOTLAR
------
  * Kurulum ROOTSUZ: .deb → dpkg-deb -x, tarball → tar.
  * GITHUB_TOKEN ortam değişkeni varsa GitHub indirmeleri onunla yapılır
    (rate limit aşımı için — camoufox fetch'in yaşadığı sorun).
  * Zoo FP seed'i sabittir (20261208): aynı makine her açılışta →
    iphey 'inconsistent' tuzağına karşı (METHODS.md §6).
  * opera-stealth: Opera 142 (chromium 142) + playwright 1.57 (chromium ~158
    protokolü) → protokol sürüklenmesi görülürse nodriver'a düşülecek.
"""

import argparse
import datetime
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import tarfile
import time
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import stealth_browser as sb
import stealth_combo as sc
from stealth_browser import Session, Xvfb
from stealth_combo import (chrome_guard_env, locale_for_ip, ip_timezone,
                           accept_language_for, gen_fingerprint_valid,
                           stealth_js_v3, _playwright_ua_override, log, VPNS,
                           proxy_alive)

VERSION = "1.0.0"
ZOO_DIR = os.environ.get("ZOO_HOME", os.path.join(sb.DATA_DIR, "zoo"))
ZOO_FP_SEED = 20261208          # iphey tutarlılığı: sabit makine
TOKEN = os.environ.get("GITHUB_TOKEN", "")

# --------------------------------------------------------------------------
# Binary konumları
# --------------------------------------------------------------------------

BRAVE_BIN = os.path.join(ZOO_DIR, "brave", "opt", "brave.com", "brave", "brave")
OPERA_DIR = os.path.join(ZOO_DIR, "opera")
FIREFOX_BIN = os.path.join(ZOO_DIR, "firefox", "firefox")
FPCHROME_GLOB = os.path.join(ZOO_DIR, "fpchromium",
                             "ungoogled-chromium-*-x86_64_linux", "chrome")
GECKODRIVER = os.path.join(ZOO_DIR, "geckodriver", "geckodriver")


def opera_binary():
    # /usr/bin/opera bir sarmalayıcıdır — gerçek binary usr/lib altındadır
    for pat in (os.path.join(OPERA_DIR, "usr", "lib", "x86_64-linux-gnu",
                             "opera-stable", "opera"),
                os.path.join(OPERA_DIR, "usr", "lib", "x86_64-linux-gnu",
                             "opera", "opera"),
                os.path.join(OPERA_DIR, "usr", "lib", "opera", "opera")):
        if os.path.exists(pat):
            return pat
    hits = [h for h in glob.glob(os.path.join(OPERA_DIR, "usr", "lib", "**",
                                                 "opera"),
                                 recursive=True) if os.access(h, os.X_OK)]
    return hits[0] if hits else None


def fpchromium_binary():
    hits = sorted(glob.glob(FPCHROME_GLOB), reverse=True)
    return hits[0] if hits else None


# --------------------------------------------------------------------------
# Kurulum (rootsuz)
# --------------------------------------------------------------------------

def http_get(url, timeout=600):
    req = urllib.request.Request(url, headers={"User-Agent": "curl/8"})
    if TOKEN and ("github.com" in url or "api.github" in url):
        req.add_header("Authorization", f"Bearer {TOKEN}")
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return r.read()


def latest_gh_asset(repo, pattern):
    """GitHub latest release içinde desene uyan ilk asset URL'i."""
    data = json.loads(http_get(f"https://api.github.com/repos/{repo}/"
                               "releases/latest", 60))
    for a in data.get("assets", []):
        if re.search(pattern, a["name"]):
            return a["browser_download_url"], a["name"]
    return None, None


def _download(url, dest):
    if os.path.exists(dest) and os.path.getsize(dest) > 10_000_000:
        log(f"  zaten var: {os.path.basename(dest)}")
        return dest
    log(f"  iniyor: {url}")
    req = urllib.request.Request(url, headers={"User-Agent": "curl/8"})
    if TOKEN and "github.com" in url:
        req.add_header("Authorization", f"Bearer {TOKEN}")
    with open(dest + ".part", "wb") as f, \
            urllib.request.urlopen(req, timeout=900) as r:
        while True:
            chunk = r.read(1 << 20)
            if not chunk:
                break
            f.write(chunk)
    os.rename(dest + ".part", dest)
    return dest


def setup_brave():
    if os.path.exists(BRAVE_BIN):
        return log(f"Brave          : OK → {BRAVE_BIN}")
    pkgs = http_get("https://brave-browser-apt-release.s3.brave.com/"
                    "dists/stable/main/binary-amd64/Packages", 60).decode()
    m = re.search(r"Filename: (\S+brave-browser\S+_amd64\.deb)", pkgs)
    if not m:
        return log("Brave          : Packages içinde .deb bulunamadı")
    deb = _download("https://brave-browser-apt-release.s3.brave.com/"
                    + m.group(1), os.path.join(ZOO_DIR, "brave.deb"))
    out = os.path.join(ZOO_DIR, "brave")
    subprocess.run(["dpkg-deb", "-x", deb, out], check=True)
    log(f"Brave          : OK v{sb.chrome_major(BRAVE_BIN)} → {BRAVE_BIN}")


def setup_opera():
    if opera_binary():
        return log(f"Opera          : OK → {opera_binary()}")
    idx = http_get("https://get.opera.com/ftp/pub/opera/desktop/", 60).decode()
    vers = re.findall(r'href="(\d+\.\d+\.\d+\.\d+)/"', idx)
    if not vers:
        return log("Opera          : sürüm listesi alınamadı")
    ver = sorted(vers, key=lambda v: [int(x) for x in v.split(".")])[-1]
    deb = _download(f"https://get.opera.com/ftp/pub/opera/desktop/{ver}/linux/"
                    f"opera-stable_{ver}_amd64.deb",
                    os.path.join(ZOO_DIR, "opera.deb"))
    subprocess.run(["dpkg-deb", "-x", deb, OPERA_DIR], check=True)
    log(f"Opera          : OK v{ver} → {opera_binary()}")


def setup_firefox():
    global FIREFOX_BIN
    if os.path.exists(FIREFOX_BIN):
        return log(f"Firefox        : OK → {FIREFOX_BIN}")
    blob = _download("https://download.mozilla.org/?product=firefox-latest&"
                     "os=linux64&lang=en-US", os.path.join(ZOO_DIR, "ff.tar"))
    with open(blob, "rb") as f:
        magic = f.read(6)
    out = os.path.join(ZOO_DIR, "firefox")
    os.makedirs(out, exist_ok=True)
    mode = "r:xz" if magic == b"\xfd7zXZ\x00" else "r:bz2"
    with tarfile.open(blob, mode) as tf:
        tf.extractall(out)
    fx = glob.glob(os.path.join(out, "firefox", "firefox"))
    if not fx:
        return log("Firefox        : binary bulunamadı")
    FIREFOX_BIN = fx[0]
    log(f"Firefox        : OK → {FIREFOX_BIN}")


def setup_fpchromium():
    if fpchromium_binary():
        return log(f"fpchromium     : OK → {fpchromium_binary()}")
    url, _ = latest_gh_asset("adryfish/fingerprint-chromium", r"linux\.tar\.xz$")
    if not url:
        return log("fpchromium     : asset bulunamadı (GITHUB_TOKEN gerekir)")
    blob = _download(url, os.path.join(ZOO_DIR, "fpchromium.tar.xz"))
    out = os.path.join(ZOO_DIR, "fpchromium")
    os.makedirs(out, exist_ok=True)
    with tarfile.open(blob, "r:xz") as tf:
        tf.extractall(out)
    log(f"fpchromium     : OK → {fpchromium_binary()}")


def setup_geckodriver():
    if os.path.exists(GECKODRIVER):
        return log("geckodriver    : OK")
    url, _ = latest_gh_asset("mozilla/geckodriver", r"linux64\.tar\.gz$")
    if not url:
        return log("geckodriver    : asset bulunamadı")
    blob = _download(url, os.path.join(ZOO_DIR, "gd.tar.gz"))
    out = os.path.join(ZOO_DIR, "geckodriver")
    os.makedirs(out, exist_ok=True)
    with tarfile.open(blob, "r:gz") as tf:
        tf.extractall(out)
    os.chmod(GECKODRIVER, 0o755)
    log("geckodriver    : OK")


def setup_apostate():
    try:
        import apostate  # noqa
    except ImportError:
        return log("apostate       : YOK → pip install apostate")
    r = subprocess.run([sys.executable, "-m", "apostate", "info"],
                       capture_output=True, text=True, timeout=60)
    if r.returncode == 0 and "linux-x64" in (r.stdout or ""):
        return log("apostate       : OK (kurulu)")
    log("apostate       : tarayıcı indiriliyor (~190MB)...")
    env = {**os.environ, **({"GITHUB_TOKEN": TOKEN} if TOKEN else {})}
    subprocess.run([sys.executable, "-m", "apostate", "install"],
                   check=False, env=env)
    subprocess.run([sys.executable, "-m", "apostate", "fonts", "install",
                    "windows"], check=False, env=env)
    log("apostate       : OK")


def setup_gschemas():
    """Opera için GNOME şemaları (kanıt: /tmp/opr-a.log GLib-GIO-ERROR)."""
    gsd = os.path.join(ZOO_DIR, "gschemas", "usr", "share",
                       "glib-2.0", "schemas")
    if os.path.exists(os.path.join(gsd, "gschemas.compiled")):
        return log("gsettings-schemas: OK (opera için)")
    idx = http_get("https://deb.debian.org/debian/pool/main/g/"
                   "gsettings-desktop-schemas/", 60).decode()
    m = re.findall(r"gsettings-desktop-schemas_[0-9.]+-[0-9]+_all\.deb", idx)
    if not m:
        return log("gsettings-schemas: paket bulunamadı")
    deb = _download("https://deb.debian.org/debian/pool/main/g/"
                    "gsettings-desktop-schemas/" + sorted(m)[-1],
                    os.path.join(ZOO_DIR, "gschemas.deb"))
    out = os.path.join(ZOO_DIR, "gschemas")
    subprocess.run(["dpkg-deb", "-x", deb, out], check=True)
    subprocess.run(["glib-compile-schemas", gsd], check=False)
    log("gsettings-schemas: OK")


def cmd_setup(args):
    os.makedirs(ZOO_DIR, exist_ok=True)
    log(f"zoo dizini: {ZOO_DIR}")
    setup_brave()
    setup_opera()
    setup_firefox()
    setup_fpchromium()
    setup_geckodriver()
    setup_apostate()
    setup_gschemas()
    log("kurulum bitti → python3 browser_zoo.py list")


# --------------------------------------------------------------------------
# Motor A: Chromium-ilesi (brave / opera) — vanilla | stealth
# --------------------------------------------------------------------------

def launch_chromium_family(binpath, label, proxy=None, fp_mode="windows",
                           headed=True, locale=None, tz=None, variant="stealth"):
    """Gerçek brave/opera binary'si + playwright sürücüsü.

    vanilla : --enable-automation temizlenir; başka yama yok (tarayıcının
              kendi savunması tek başına ölçülür)
    stealth : tur-3 yığını — stealth_ext (MV3 MAIN world document_start) +
              winfonts env + CDP platform/UA-CH + IP-senkron locale/tz
    """
    from playwright.sync_api import sync_playwright
    major = sb.chrome_major(binpath)
    if not major:
        sc.sb.die(f"{label} binary çalışmıyor: {binpath}")
    xvfb = Xvfb(1366, 768)
    if sb._pick_headed(headed):
        xvfb.start()
    pw = sync_playwright().start()
    env = {**os.environ, **(chrome_guard_env() if variant == "stealth" else {})}
    # TEŞHİS (tur-4, kanıt: /tmp/opr-a.log): Opera 142 açılışta GNOME
    # 'org.gnome.desktop.background' şemasını sorgular; konteynerde yok →
    # GLib-GIO-ERROR → SIGTRAP çöküş. gsettings-desktop-schemas deb'i
    # rootsuz çıkarıldı → GSETTINGS_SCHEMA_DIR ile verilir.
    gsd = os.path.join(ZOO_DIR, "gschemas", "usr", "share",
                       "glib-2.0", "schemas")
    if os.path.exists(os.path.join(gsd, "gschemas.compiled")):
        env["GSETTINGS_SCHEMA_DIR"] = gsd
    if "opera" in label:
        env.setdefault("GSETTINGS_SCHEMA_DIR", env.get("GSETTINGS_SCHEMA_DIR", gsd))
    args = ["--disable-blink-features=AutomationControlled"]
    fp = None
    ext_dir = None
    locale = locale
    if variant == "stealth":
        args += ["--enable-unsafe-swiftshader"] + sc.chrome_guard_args()
        fp = gen_fingerprint_valid(fp_mode, major,
                                   profile=label.replace("-", "_"))
        try:
            import stealth_ext
            ext_dir = stealth_ext.build_extension(ext_js=stealth_js_v3(fp))
            args += stealth_ext.chrome_ext_args(ext_dir)
        except Exception as e:
            log(f"  uzantı üretilemedi ({e}) — add_init_script'e düşülüyor")
        ip_loc, _ = locale_for_ip(proxy) if proxy else (None, None)
        locale = locale or ip_loc or (fp["locale"] if fp else "en-US")
        tz = tz or ip_timezone(proxy) or (fp["timezone"] if fp else None)
    lk = {"headless": not headed, "executable_path": binpath,
          "ignore_default_args": ["--enable-automation"], "args": args,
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
        kw = {}
        if variant == "stealth":
            w, h = fp["screen_w"], fp["screen_h"]
            kw = {"locale": locale, "timezone_id": tz,
                  "viewport": {"width": w, "height": h}}
        ctx = browser.new_context(**kw)
        page = ctx.new_page()
        if variant == "stealth":
            _playwright_ua_override(ctx, page, fp, major,
                                    accept_language=accept_language_for(locale))
            if not ext_dir:
                ctx.add_init_script(stealth_js_v3(fp))
        return Session(page=page, xvfb=xvfb, closer=close,
                       engine=f"{label}/{major}")
    except Exception:
        close()
        raise


def launch_brave_vanilla(proxy, fp_mode="windows", headed=True,
                         locale=None, tz=None):
    return launch_chromium_family(BRAVE_BIN, "brave-vanilla", proxy, fp_mode,
                                   headed, locale, tz, variant="vanilla")


def launch_brave_stealth(proxy, fp_mode="windows", headed=True,
                         locale=None, tz=None):
    return launch_chromium_family(BRAVE_BIN, "brave-stealth", proxy, fp_mode,
                                   headed, locale, tz, variant="stealth")


def launch_opera_vanilla(proxy, fp_mode="windows", headed=True,
                         locale=None, tz=None):
    b = opera_binary() or sc.sb.die("opera binary yok → browser_zoo.py setup")
    return launch_chromium_family(b, "opera-vanilla", proxy, fp_mode, headed,
                                   locale, tz, variant="vanilla")


def launch_opera_stealth(proxy, fp_mode="windows", headed=True,
                         locale=None, tz=None):
    b = opera_binary() or sc.sb.die("opera binary yok → browser_zoo.py setup")
    return launch_chromium_family(b, "opera-stealth", proxy, fp_mode, headed,
                                   locale, tz, variant="stealth")


# --------------------------------------------------------------------------
# Motor B: GERÇEK Firefox 161 + geckodriver/selenium (vanilla)
# --------------------------------------------------------------------------

class _SelRef:
    """page.get_by_text(...).first.click() arayüzünü selenium'a uydurur."""

    def __init__(self, driver, text):
        self._d = driver
        self._t = text

    def click(self, timeout=None, **kw):
        el = self._d.find_element(
            "xpath", f"//*[contains(normalize-space(.), '{self._t}')]")
        self._d.execute_script(
            "arguments[0].scrollIntoView({block:'center'});", el)
        el.click()


class _SeleniumFakePage:
    """selenium'u page.evaluate arayüzüne uydurur (parser'lar değişmez).

    playwright JS'leri '() => ...' arrow formatında → `var __f = <js>;
    return __f();` sarması (blok ve ifade gövdeleri de çalışır).
    """

    def __init__(self, sess):
        self._s = sess

    def evaluate(self, js):
        try:
            # UC tarayıcılar (sbase-uc): bağlantı kesikse yeniden bağlan
            if hasattr(self._s, "ensure"):
                self._s.ensure()
            return self._s.driver.execute_script(f"var __f = {js}; return __f();")
        except Exception:
            return None

    def content(self):
        return self._s.driver.page_source

    def screenshot(self, path=None, full_page=False, **kw):
        # selenium: viewport görüntüsü (full_page yok — kanıt için yeterli)
        return self._s.driver.save_screenshot(path)

    def get_by_text(self, text, exact=False):
        return _SelRef(self._s.driver, text)

    @property
    def viewport_size(self):
        return {"width": 1280, "height": 720}


class SeleniumSession(Session):
    """Firefox'ı 7-sitelik süite bağleyen adaptör (playwright YOK)."""

    def __init__(self, driver, xvfb=None, engine="firefox"):
        super().__init__(page=None, xvfb=xvfb, engine=engine)
        self.driver = driver
        self.page = _SeleniumFakePage(self)

    def goto(self, url, settle=5):
        self.driver.get(url)
        time.sleep(settle)

    def text(self):
        return self.driver.execute_script("return document.body.innerText")

    def close(self):
        try:
            self.driver.quit()
        except Exception:
            pass
        if self.xvfb:
            self.xvfb.stop()


def launch_firefox_vanilla(proxy, fp_mode="windows", headed=True,
                           locale=None, tz=None):
    from selenium import webdriver
    from selenium.webdriver.firefox.options import Options
    from selenium.webdriver.firefox.service import Service
    if not os.path.exists(FIREFOX_BIN):
        sc.sb.die("firefox binary yok → browser_zoo.py setup")
    ip_loc, _ = locale_for_ip(proxy) if proxy else (None, None)
    loc = locale or ip_loc or "en-US"
    xvfb = Xvfb(1280, 720)
    if sb._pick_headed(headed):
        xvfb.start()
    opts = Options()
    opts.binary_location = FIREFOX_BIN
    prefs = {
        "browser.shell.checkDefaultBrowser": False,
        "browser.aboutwelcome.enabled": False,
        "toolkit.telemetry.enabled": False,
        "app.update.enabled": False,
        "intl.accept_languages": accept_language_for(loc).split(",")[0],
        "intl.locale.requested": loc,
        "privacy.trackingprotection.enabled": False,
        "dom.webdriver.enabled": False,
        "useAutomationExtension": False,
    }
    if proxy:
        host, port, kind = sb.parse_proxy(proxy)
        if kind.startswith("socks"):
            prefs.update({"network.proxy.type": 1,
                          "network.proxy.socks": host,
                          "network.proxy.socks_port": int(port),
                          "network.proxy.socks_version": 5,
                          "network.proxy.socks_remote_dns": True})
        else:
            prefs.update({"network.proxy.type": 1,
                          "network.proxy.http": host,
                          "network.proxy.http_port": int(port),
                          "network.proxy.ssl": host,
                          "network.proxy.ssl_port": int(port)})
    for k, v in prefs.items():
        opts.set_preference(k, v)
    # LD_PRELOAD/fakegpu gibi env'in geckodriver→firefox'a GEÇMESİ için
    # Service(env=...) şart (yoksa sürücü ortamı sıfırlar — kanıt: tur-4
    # test_fakegpu_fx.py'de hook logu hiç çıkmadı).
    svc_env = {**os.environ}
    driver = webdriver.Firefox(
        options=opts,
        service=Service(executable_path=GECKODRIVER, log_output=os.devnull,
                        env=svc_env))

    def close():
        try:
            driver.quit()
        except Exception:
            pass
        xvfb.stop()

    return SeleniumSession(driver, xvfb=xvfb, engine="firefox/161")


# --------------------------------------------------------------------------
# Motor C: fingerprint-chromium (ungoogled 150 + C++ parmak izi)
# --------------------------------------------------------------------------

def launch_fpchromium(proxy, fp_mode="windows", headed=True, locale=None,
                      tz=None):
    """Ungoogled Chromium + --fingerprint bayrakları (JS yaması YOK).

    C++ katmanı hallediyor: platform/UA-CH/GPU/canvas/audio/font metrikleri +
    WebRTC non-proxied UDP kapalı. Biz yalnız IP-senkron locale/tz ekliyoruz.
    """
    from playwright.sync_api import sync_playwright
    binp = fpchromium_binary() or sc.sb.die(
        "fpchromium binary yok → browser_zoo.py setup")
    ip_loc, _ = locale_for_ip(proxy) if proxy else (None, None)
    loc = locale or ip_loc or "en-US"
    tzv = tz or ip_timezone(proxy) or None
    xvfb = Xvfb(1366, 768)
    if sb._pick_headed(headed):
        xvfb.start()
    pw = sync_playwright().start()
    args = [f"--fingerprint={ZOO_FP_SEED}",
            "--fingerprint-platform=windows",
            "--fingerprint-brand=Chrome",
            "--fingerprint-brand-version=150",
            "--disable-blink-features=AutomationControlled",
            f"--lang={loc}",
            f"--accept-lang={accept_language_for(loc)}"]
    if tzv:
        args.append(f"--timezone={tzv}")
    lk = {"headless": not headed, "executable_path": binp,
          "ignore_default_args": ["--enable-automation"], "args": args,
          "env": {**os.environ, **chrome_guard_env()}}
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
        ctx = browser.new_context(locale=loc, timezone_id=tzv,
                                  viewport={"width": 1366, "height": 768},
                                  screen={"width": 1366, "height": 768})
        page = ctx.new_page()
        return Session(page=page, xvfb=xvfb, closer=close,
                       engine="fpchromium/150")
    except Exception:
        close()
        raise


# --------------------------------------------------------------------------
# Motor D: apostate (C++ persona, patchright sürücüsü, MCP'li)
# --------------------------------------------------------------------------

def launch_apostate(proxy, fp_mode="windows", headed=True, locale=None,
                    tz=None):
    from apostate import launch as ap_launch
    xvfb = Xvfb(1366, 768)
    if sb._pick_headed(headed):
        xvfb.start()
    kw = {"fingerprint": ZOO_FP_SEED,     # sabit seed → sabit makine (iphey)
          "fingerprint_platform": "windows",
          "headless": not headed}
    if proxy:
        kw["proxy"] = proxy
    browser = ap_launch(**kw)

    def close():
        try:
            browser.close()
        except Exception:
            pass
        xvfb.stop()

    try:
        page = browser.new_page()
        return Session(page=page, xvfb=xvfb, closer=close,
                       engine="apostate/155")
    except Exception:
        close()
        raise


# --------------------------------------------------------------------------
# Kayıt + CLI
# --------------------------------------------------------------------------

ZOO_ENGINES = {
    "brave-vanilla": launch_brave_vanilla,
    "brave-stealth": launch_brave_stealth,
    "opera-vanilla": launch_opera_vanilla,
    "opera-stealth": launch_opera_stealth,
    "firefox-vanilla": launch_firefox_vanilla,
    "fpchromium": launch_fpchromium,
    "apostate": launch_apostate,
}

# stealth_combo kayıt defterine ekle → sc.run_check doğrudan çalışır
sc.ALL_ENGINES.update(ZOO_ENGINES)

ZOO_ONLY = list(ZOO_ENGINES.keys())


def cmd_list(args):
    print(f"browser_zoo {VERSION} — motorlar")
    print("=" * 66)
    rows = [
        ("brave-vanilla", "gerçek Brave, otomasyon işareti temiz", BRAVE_BIN),
        ("brave-stealth", "Brave + tur-3 yığını (ext+winfonts+CDP+IP-senkron)",
         BRAVE_BIN),
        ("opera-vanilla", "gerçek Opera 142", opera_binary() or "-"),
        ("opera-stealth", "Opera + tur-3 yığını", opera_binary() or "-"),
        ("firefox-vanilla", "gerçek Firefox 161 (geckodriver)", FIREFOX_BIN),
        ("fpchromium", "ungoogled 150 + --fingerprint C++ sahteciliği",
         fpchromium_binary() or "-"),
        ("apostate", "C++ persona (patchright, geoip, MCP)", "apostate pkg"),
    ]
    for name, desc, binp in rows:
        ok = "OK " if (binp != "-" and os.path.exists(binp)) or \
            (name == "apostate" and shutil.which("apostate")) else "YOK"
        print(f"  [{ok}] {name:16s} {desc}")
        if binp != "-":
            print(f"        binary: {binp}")
    print("\n  + stealth_combo motorları: " + ", ".join(sc.COMBO_ENGINES))


def cmd_check(args):
    proxy = VPNS.get(args.vpn, args.vpn) if args.vpn else None
    if args.vpn and args.vpn != "none" and not proxy_alive(proxy):
        sc.sb.die(f"VPN '{args.vpn}' proxy'si ayakta değil: {proxy}")
    if args.vpn == "none":
        proxy = None
    print(f"Motor: {args.engine} | VPN: {args.vpn or 'YOK'}")
    t0 = time.time()
    results = sc.run_check(args.engine, proxy, args.fingerprint, args.humanize)
    ok_n = sum(1 for r in results.values() if r["ok"] is True)
    fail_n = sum(1 for r in results.values() if r["ok"] is False)
    unk_n = sum(1 for r in results.values() if r["ok"] is None)
    total = len(results)
    print("\n" + "=" * 78)
    print(f"SONUÇ: {ok_n}/{total} TAMAM | {fail_n} FAIL | {unk_n} bilinmez "
          f"({round(time.time()-t0,1)}s) — motor={args.engine} vpn={args.vpn}")
    print("=" * 78)
    if args.json:
        d = os.path.dirname(os.path.abspath(args.json))
        os.makedirs(d, exist_ok=True)
        with open(args.json, "w") as f:
            json.dump({"engine": args.engine, "vpn": args.vpn,
                       "ts": datetime.datetime.now().isoformat(),
                       "results": results}, f, ensure_ascii=False, indent=1)
        print(f"JSON: {args.json}")


def cmd_matrix(args):
    engines = ZOO_ONLY if args.engines == "all-zoo" else args.engines.split(",")
    for e in engines:
        sc.resolve_engine(e)  # erken hata
    vpns = args.vpns.split(",")
    outdir = args.out or os.path.join(HERE, "evidence", "zoo_results")
    os.makedirs(outdir, exist_ok=True)
    summary = []
    for eng in engines:
        for vpn in vpns:
            label = f"{eng}_{vpn}"
            proxy = VPNS.get(vpn, vpn) if vpn != "none" else None
            if vpn != "none" and not proxy_alive(proxy):
                log(f"SKIP {label}: proxy ayakta değil")
                continue
            out_json = os.path.join(outdir, label + ".json")
            if os.path.exists(out_json) and not args.redo:
                with open(out_json) as f:
                    prev = json.load(f)
                ok_n = sum(1 for r in prev.get("results", {}).values()
                           if r.get("ok") is True)
                log(f"VAR {label}: {ok_n}/7 (atla — --redo ile ezilir)")
                summary.append({"label": label, "engine": eng, "vpn": vpn,
                                "ok": ok_n, "total": 7,
                                "fails": [k for k, r in
                                          prev.get("results", {}).items()
                                          if r.get("ok") is False]})
                continue
            log(f"KOŞ {label} ...")
            results = sc.run_check(eng, proxy, args.fingerprint)
            with open(out_json, "w") as f:
                json.dump({"engine": eng, "vpn": vpn,
                           "fingerprint": args.fingerprint,
                           "ts": datetime.datetime.now().isoformat(),
                           "results": results}, f, ensure_ascii=False, indent=1)
            ok_n = sum(1 for r in results.values() if r["ok"] is True)
            fails = [k for k, r in results.items() if r["ok"] is False]
            summary.append({"label": label, "engine": eng, "vpn": vpn,
                            "ok": ok_n, "total": len(results), "fails": fails})
            log(f"BİTTİ {label}: {ok_n}/{len(results)}" +
                (f" FAIL: {','.join(fails)}" if fails else ""))
    with open(os.path.join(outdir, "_summary.json"), "w") as f:
        json.dump(summary, f, ensure_ascii=False, indent=1)
    print("\n" + "=" * 66)
    for s in summary:
        mark = "🏆" if s["ok"] == s["total"] else " "
        print(f" {mark} {s['label']:28s} {s['ok']}/{s['total']}"
              f"  {','.join(s['fails']) or '—'}")
    n7 = sum(1 for s in summary if s["ok"] == s["total"])
    print(f"\n{n7} tam puan kombinasyon — detay: {outdir}/_summary.json")


def main():
    ap = argparse.ArgumentParser(
        prog="browser_zoo.py",
        description="bilindik + bilinmedik tarayıcıların anti-bot süiti (tur-4)")
    ap.add_argument("--version", action="version", version=VERSION)
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("setup", help="tüm zoo tarayıcılarını indir/kur (rootsuz)")
    sub.add_parser("list", help="motor + binary durumları")
    c = sub.add_parser("check", help="tek motor süit çalıştır")
    c.add_argument("--engine", required=True)
    c.add_argument("--vpn", default=None,
                   help="none|warp|opera|hola|<proxy-url>")
    c.add_argument("--fingerprint", default="windows")
    c.add_argument("--humanize", action="store_true")
    c.add_argument("--json", default=None)
    m = sub.add_parser("matrix", help="motor × VPN matrisi")
    m.add_argument("--engines", default="all-zoo")
    m.add_argument("--vpns", default="warp")
    m.add_argument("--fingerprint", default="windows")
    m.add_argument("--out", default=None)
    m.add_argument("--redo", action="store_true")
    args = ap.parse_args()
    {"setup": cmd_setup, "list": cmd_list, "check": cmd_check,
     "matrix": cmd_matrix}[args.cmd](args)


if __name__ == "__main__":
    main()
