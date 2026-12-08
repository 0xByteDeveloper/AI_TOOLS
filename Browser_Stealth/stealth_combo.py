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
import re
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

VERSION = "2.0.0"

# ==========================================================================
# TUR-2 KATMAN ARAÇLARI: udpguard + winfonts (chrome env üstünden)
# ==========================================================================
# TEŞHİS (tur-2, iphey DERİN raporuyla kanıtlandı):
#   - Chrome 158'de TÜM WebRTC bayrakları ölü: --force-webrtc-ip-handling-policy
#     4 kombinasyonla test edildi → STUN yine gerçek IP'yi sızdırdı
#     (47.57.232.232 Alibaba). iphey "WebRTC IP" satırı bunu gördü.
#   - Chrome motorları Linux fontlarıyla render ediyordu: Client Rects hash'i
#     iki motorda BİREBİR AYNI (9d8fd6fcd4169946) = font metrikleri Linux.
#     camoufox'un C++ fontconfig beyaz listesi bunu C++'ta çözüyor.
# ÇÖZÜM (ortam seviyesi — patchright dahil TÜM motorlarda çalışır):
#   1. udpguard.so (LD_PRELOAD): UDP paketlerini (resolver hariç) yutar →
#      STUN yanıtı yok → srflx candidate yok → WebRTC IP sızıntısı BİTER.
#      QUIC de düşer → TCP/h2 kalır (TLS katmanı zaten h2 sunuyor).
#   2. fonts-win.conf (FONTCONFIG_FILE): Chrome SADECE Windows font
#      evrenini görür (51 font: gerçek MS corefonts + Tahoma/Marlett/Symbol/
#      Wingdings klonları + Segoe UI/Calibri/Cambria metrik klonları).

HERE = os.path.dirname(os.path.abspath(__file__))
UDPGUARD_SO = os.path.join(HERE, "native", "udpguard.so")
WINFONTS_CONF = os.path.expanduser(
    "~/.browser-stealth/fonts/fonts-win.conf")


def chrome_guard_env():
    """winfonts (FONTCONFIG_FILE) + opsiyonel udpguard (LD_PRELOAD).

    tur-2 VARSAYIMI DEĞİŞTİ: udpguard --no-sandbox istiyor ve sandbox'ın
    kapatılması performance.now çözünürlüğünü Windows kanoniğinden saptırıyor
    (0.09999999962747097 vs 0.09999999986030161) → whale/butterfly girdisi.
    WebRTC artık stealth_js_v3'ün candidate filtresiyle de kapanıyor →
    sandbox AÇIK kalır, timing kanonik kalır.
    udpguard'a dönmek için: STEALTH_UDPGUARD=1
    """
    env = {}
    if os.environ.get("STEALTH_NO_GUARD"):
        return env
    if os.path.exists(WINFONTS_CONF):
        env["FONTCONFIG_FILE"] = WINFONTS_CONF
    if os.environ.get("STEALTH_UDPGUARD") and os.path.exists(UDPGUARD_SO):
        env["LD_PRELOAD"] = UDPGUARD_SO
    return env


def chrome_guard_args():
    """udpguard açıkça istenirse sandbox'ı aç (LD_PRELOAD kilitlenmesin)."""
    if os.environ.get("STEALTH_UDPGUARD") and os.path.exists(UDPGUARD_SO) \
       and not os.environ.get("STEALTH_NO_GUARD"):
        return ["--no-sandbox"]
    return []


# ==========================================================================
# IP ülke → locale eşlemesi (iphey "Languages" tutarlılığı)
# ==========================================================================

LOCALE_BY_CC = {
    "US": "en-US", "GB": "en-GB", "HK": "en-HK", "SG": "en-SG",
    "CA": "en-CA", "AU": "en-AU", "TR": "tr-TR", "DE": "de-DE",
    "FR": "fr-FR", "NL": "nl-NL", "ES": "es-ES", "IT": "it-IT",
    "PL": "pl-PL", "SE": "sv-SE", "DK": "da-DK", "NO": "nb-NO",
    "FI": "fi-FI", "RU": "ru-RU", "UA": "uk-UA", "JP": "ja-JP",
    "KR": "ko-KR", "CN": "zh-CN", "TW": "zh-TW", "IN": "en-IN",
    "BR": "pt-BR", "PT": "pt-PT", "MX": "es-MX", "AE": "en-AE",
}


def ip_country(proxy):
    """Çıkış IP'sinin ülke kodu (ipwho.is; proxy'siz de çalışır)."""
    import urllib.request
    url = "https://ipwho.is/?fields=country_code"
    try:
        if not proxy:
            req = urllib.request.Request(url, headers={"User-Agent": "curl/8"})
            with urllib.request.urlopen(req, timeout=12) as r:
                return (json.loads(r.read().decode()) or {}).get("country_code")
        host, port, ptype = parse_proxy(proxy)
        if ptype.startswith("socks"):
            return (json.loads(sb.socks5_fetch(url, proxy)) or {}) \
                .get("country_code")
        # http proxy: urllib üstünden proxy desteği yok — requests dene
        import urllib.request as _u
        ph = urllib.request.ProxyHandler({
            "http": proxy, "https": proxy})
            # noqa — urlopen proxy ile
        opener = urllib.request.build_opener(ph)
        req = urllib.request.Request(url, headers={"User-Agent": "curl/8"})
        with opener.open(req, timeout=12) as r:
            return (json.loads(r.read().decode()) or {}).get("country_code")
    except Exception:
        return None


def locale_for_ip(proxy, fallback="en-US"):
    cc = ip_country(proxy)
    return LOCALE_BY_CC.get(cc, fallback), cc


def accept_language_for(locale):
    """'en-HK' -> 'en-HK,en' (Chrome ;q=0.9'u kendisi ekler — elle ekleyince
    'en-HK,en;q=0.9;q=0.9' gibi ÇİFT q çıkıyordu; iphey header'ı böyle gördü)."""
    if locale == "en-US":
        return "en-US,en"
    return f"{locale},en"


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

  // ---- 8. SCREENLOCK (TUR-8): monitör coğrafyası tek elden ----
  // Önceki sürüm yalnız availHeight'i (h-40) yamalıyordu; screen.height
  // viewport'a eşit kalınca (CDP deviceMetrics screenWidth/Height sızıntısı)
  // avail(1040) > height(860) İMKÂNSIZ geometri doğuyordu — sannysoft
  // PHANTOM_WINDOW_HEIGHT FAIL kanıtı. Şimdi PROTOTYPE seviyesinde
  // monitörün TÜM alanları persona ekranına sabitlenir:
  //   width=sw, height=sh, availWidth=sw, availHeight=sh-40 (görev çubuğu),
  //   availLeft=0, availTop=0 — Windows tek-masaüstü deseni.
  // Prototype yaması tüm realm'lerde (iframe'ler dahil) tutarlıdır ve
  // getOwnPropertyDescriptor şekli orijinalle aynı kalır.
  try {
    const SProto = window.Screen && Screen.prototype;
    if (SProto) {
      const pin = (key, val) => {
        const d = Object.getOwnPropertyDescriptor(SProto, key);
        try { if (d && d.get && d.get.call(screen) === val) return; }
        catch (e) {}                     // zaten persona değeri
        Object.defineProperty(SProto, key, {
          get: nat(function () { return val; },
                   'get ' + key),
          set: undefined, enumerable: true, configurable: true });
      };
      pin('width', FP.sw);
      pin('height', FP.sh);
      pin('availWidth', FP.sw);
      pin('availHeight', Math.max(FP.sh - 40, 600));
      pin('availLeft', 0);
      pin('availTop', 0);
    }
  } catch (e) {}
})();
""".replace("__FP_JSON__", json.dumps(
        {"cores": cores, "memory": memory, "vc": vc, "sw": sw, "sh": sh}))


def gen_fingerprint_valid(fp_mode, major, tries=12, profile=None):
    """BrowserForge'tan SAĞLAM parmak izi: video kartı dolu olana kadar dene.

    BrowserForge dağılımı gerçek ziyaretçilerden gelir → arada VM profilleri
    (SwiftShader/llvmpipe kartı, cores=None) düşer; bunlar tarama sitelerinde
    'bot' sinyalidir.

    profile: (tur-2) PROFİL KALICILIĞI. iphey GEÇMİŞ tutuyor: sabit sinyaller
    (audio hash, client rects) aynı kalarken GPU/ekran HER ZİYARETTE
    değişiyorsa 'inconsistent fingerprint' (whale/butterfly) basıyor
    (aliasmode analizi). Antidetect doğrusu da bu: kimlik profil başına
    SABİT olmalı, her launch'ta random değil. profile adı verilirse parmak
    izi ~/.browser-stealth/profiles/<ad>.json'a yazılır ve YENİDEN KULLANILIR.
    """
    pdir = os.path.expanduser("~/.browser-stealth/profiles")
    ppath = os.path.join(pdir, f"{profile or fp_mode}.json")
    if profile is not None and os.path.exists(ppath):
        try:
            with open(ppath) as f:
                fp = json.load(f)
            if fp.get("video_card", {}).get("vendor") and fp.get("user_agent"):
                # UA ana sürümünü binary ile eş tut (güncelleme durumu)
                if major:
                    fp["user_agent"] = re.sub(
                        r"Chrome/\d+\.", f"Chrome/{major}.", fp["user_agent"])
                return fp
        except Exception:
            pass
    last = None
    for _ in range(tries):
        last = gen_fingerprint(fp_mode, major)
        if last and last.get("video_card", {}).get("vendor") \
           and last.get("video_card", {}).get("renderer") \
           and last.get("cores") and last.get("memory"):
            # SwiftShader/llvmpipe kartları reddet (VM sinyali)
            r = (last["video_card"].get("renderer") or "").lower()
            if "swiftshader" not in r and "llvmpipe" not in r:
                break
    if profile is not None and last:
        try:
            os.makedirs(pdir, exist_ok=True)
            with open(ppath, "w") as f:
                json.dump(last, f, ensure_ascii=False, indent=1)
        except Exception:
            pass
    return last


# ==========================================================================
# STEALTH JS (v3) — tam profil: WebGL DERİN yama + mediaDevices + v2 seti
# ==========================================================================
# TEŞHİS (iphey): v2 yalnız vendor/renderer sabitliyordu; iphey'in "WebGL"
# hash'i (88106e7984aa0e8a) SwiftShader-yamalı ve yamamsız motorda BİREBİR
# AYNI kaldı → hash getParameter CAPS'lerinden hesaplanıyor → whale/butterfly
# "GPU=RTX derken caps=SwiftShader" tutarsızlığını yakalıyor.
# v3: NVIDIA D3D11 caps seti + gerçek kayıtlı uzantı listesi (fpgen: gerçek
# RTX 4090/Windows kaydı) + SwiftShader-only uzantılarının silinmesi.

NVIDIA_WEBGL2_REMOVE = [
    "WEBGL_compressed_texture_astc",     # ARM/soft render uzantısı — NVIDIA'da YOK
    "WEBGL_compressed_texture_etc",      # mobil — YOK
    "WEBGL_compressed_texture_etc1",      # mobil — YOK
    "WEBGL_shader_pixel_local_storage",  # ARM — YOK
]
NVIDIA_WEBGL2_ADD = [
    "KHR_parallel_shader_compile",        # masaüstü ANGLE'da hep var
    "EXT_disjoint_timer_query_webgl2",    # D3D11'de var (SwiftShader'da yok)
    "EXT_render_snorm",                   # D3D11
    "EXT_texture_norm16",                  # D3D11
    "WEBGL_blend_func_extended",          # D3D11
    "WEBGL_provoking_vertex",             # D3D11 (camoufox webgl.py de doğrular)
]
NVIDIA_WEBGL1_ADD = [
    "KHR_parallel_shader_compile",
    "EXT_disjoint_timer_query",
    "WEBGL_blend_func_extended",
]

# NVIDIA D3D11 caps (SwiftShader ölçümü → NVIDIA gerçek değeri)
NVIDIA_CAPS = {
    "3379": 32768,      # MAX_TEXTURE_SIZE        (SwiftShader: 8192)
    "3386": None,       # MAX_VIEWPORT_DIMS → Int32Array([32768,32768])
    "34024": 32768,     # MAX_RENDERBUFFER_SIZE    (8192)
    "34076": 32768,     # MAX_CUBE_MAP_TEXTURE_SIZE (16384)
    "36349": 1024,      # MAX_FRAGMENT_UNIFORM_VECTORS (4096)
    "35661": 32,        # MAX_COMBINED_TEXTURE_IMAGE_UNITS (64)
    "3415": 8,          # STENCIL_BITS (0)
    "36183": 16,        # MAX_SAMPLES (4)
    "34047": 16,        # MAX_TEXTURE_MAX_ANISOTROPY_EXT (1)
}


def stealth_js_v3(fp):
    """v2 + WebGL DERİN profili + mediaDevices (nodriver/playwright)."""
    base = stealth_js_v2(fp)
    extra = """
(() => {
  if (window.__SC3__) return; window.__SC3__ = true;
  const FP = __FP_JSON__;

  // ---------- WebGL DERİN yaması ----------
  // camoufox'un C++ webgl.py yönteminin JS portu: SADECE vendor/renderer
  // değil, caps + uzantı listesi de NVIDIA D3D11 profiliyle tutarlı.
  try {
    const CAPS = __CAPS_JSON__;
    const extsRemove1 = __ER1_JSON__;
    const extsAdd1 = __EA1_JSON__;
    const extsAdd2 = __EA2_JSON__;

    const nat = (fn, name) => {
      // v2'nin toString maskesi zaten kurulu; burada basit sar
      return fn;
    };
    const patchProto = (proto, isWebGL2) => {
      if (!proto) return;
      // getParameter: caps + kimlik
      const origGetParam = proto.getParameter;
      const fakeParam = function getParameter(p) {
        if (p === 37445) return FP.vc.vendor;        // UNMASKED_VENDOR
        if (p === 37446) return FP.vc.renderer;      // UNMASKED_RENDERER
        if (p === 3386) return new Int32Array([32768, 32768]);
        if (p in CAPS) return CAPS[p];
        return origGetParam.apply(this, arguments);
      };
      proto.getParameter = fakeParam;
      // uzantı listesi: SwiftShader-only sil + NVIDIA eksiklerini ekle
      const origExts = proto.getSupportedExtensions;
      if (origExts) {
        proto.getSupportedExtensions = function getSupportedExtensions() {
          let list = origExts.call(this) || [];
          list = list.filter(e => !extsRemove1.includes(e));
          const add = isWebGL2 ? extsAdd2 : extsAdd1;
          for (const e of add) if (!list.includes(e)) list.push(e);
          return list.sort();
        };
        // silinenler için getExtension null dönsün
        const origExt = proto.getExtension;
        proto.getExtension = function getExtension(n) {
          if (extsRemove1.includes(n)) return null;
          return origExt.call(this, n);
        };
      }
    };
    patchProto(window.WebGLRenderingContext &&
               window.WebGLRenderingContext.prototype, false);
    patchProto(window.WebGL2RenderingContext &&
               window.WebGL2RenderingContext.prototype, true);
  } catch (e) {}

  // ---------- WebGL/canvas READBACK randomizasyonu (Tor RFP emülasyonu) ----------
  // camoufox'un host_rendering.py sırrının JS portu: gerçek GPU ≠ iddia
  // edilen GPU iken canvas/WebGL readback'i RASTGELE veri döndürür
  // (privacy.resistFingerprinting canvas placeholder = Tor/LibreWord
  // davranışı). iphey bu deseni KABUL EDİYOR (camoufox MX 100 geçiyor).
  // Kanıt: tüm yamalara rağmen iphey WebGL hash'i SABİT 88106e7984aa0e8a
  // kaldı → hash RENDERED piksellerden geliyor → SwiftShader izi.
  // Çözüm: readback'i (toDataURL/toBlob/readPixels) rastgele-tohumlu
  // veriyle değiştir → hash SwiftShader'dan bağımsız, oturum içinde kararlı.
  try {
    const glCanvas = new WeakSet();
    // hangi canvas'lar WebGL'i işaretleyelim
    const origGetCtx = HTMLCanvasElement.prototype.getContext;
    HTMLCanvasElement.prototype.getContext = function (type, ...rest) {
      const ctx = origGetCtx.call(this, type, ...rest);
      if (ctx && (type === 'webgl' || type === 'webgl2' || type ===
          'experimental-webgl')) glCanvas.add(this);
      return ctx;
    };
    // tohumlu PRNG (mulberry32) — tohum PROFİLDEN gelir (ziyaretler
    // arası tutarlı canvas/WebGL hash — iphey 'returning device' modeli)
    let SEED = (FP.noise_seed || (Math.random() * 0xffffffff)) >>> 0;
    const rng = () => {
      SEED |= 0; SEED = (SEED + 0x6D2B79F5) | 0;
      let t = Math.imul(SEED ^ (SEED >>> 15), 1 | SEED);
      t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
      return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
    };
    // WebGL canvas'ı için sahte (ama oturum-kararlı) PNG üret
    const fakePngCache = new WeakMap();
    const fakeDataUrl = (canvas) => {
      const w = canvas.width, h = canvas.height;
      let pool = fakePngCache.get(canvas);
      if (!pool) {
        const c2 = document.createElement('canvas');
        c2.width = Math.min(w, 64); c2.height = Math.min(h, 64);
        const x2 = c2.getContext('2d');
        const img = x2.createImageData(c2.width, c2.height);
        for (let i = 0; i < img.data.length; i += 4) {
          img.data[i] = (rng() * 256) | 0;
          img.data[i + 1] = (rng() * 256) | 0;
          img.data[i + 2] = (rng() * 256) | 0;
          img.data[i + 3] = 255;
        }
        x2.putImageData(img, 0, 0);
        pool = c2.toDataURL('image/png');
        fakePngCache.set(canvas, pool);
      }
      return pool;
    };
    // toDataURL / toBlob intercept
    const origToDataURL = HTMLCanvasElement.prototype.toDataURL;
    HTMLCanvasElement.prototype.toDataURL = function (...a) {
      if (glCanvas.has(this)) return fakeDataUrl(this);
      return origToDataURL.apply(this, a);
    };
    const origToBlob = HTMLCanvasElement.prototype.toBlob;
    HTMLCanvasElement.prototype.toBlob = function (cb, ...a) {
      if (glCanvas.has(this)) {
        const url = fakeDataUrl(this);
        const parts = url.split(',');
        const bin = atob(parts[1]);
        const buf = new Uint8Array(bin.length);
        for (let i = 0; i < bin.length; i++) buf[i] = bin.charCodeAt(i);
        setTimeout(() => cb(new Blob([buf], {type: 'image/png'})), 0);
        return;
      }
      return origToBlob.apply(this, [cb, ...a]);
    };
    // readPixels intercept (WebGL/WebGL2 proto'ya kuruldu — patchProto'dan
    // sonra burada da sar)
    const rp = (proto) => {
      if (!proto) return;
      const orig = proto.readPixels;
      if (!orig) return;
      proto.readPixels = function (x, y, w, h, fmt, type, pixels) {
        orig.call(this, x, y, w, h, fmt, type, pixels);
        try {
          if (pixels && pixels.length) {
            // az sayıda deterministik-tohumlu bayt boz: hash değişsin,
            // içerik çıplak gözle yine 'render' görünsün
            const n = Math.min(pixels.length, 4096);
            for (let i = 0; i < n; i += 64) {
              pixels[i] = (rng() * 256) | 0;
              if (i + 1 < pixels.length) pixels[i + 1] = (rng() * 256) | 0;
              if (i + 2 < pixels.length) pixels[i + 2] = (rng() * 256) | 0;
            }
          }
        } catch (e) {}
      };
    };
    rp(window.WebGLRenderingContext && window.WebGLRenderingContext.prototype);
    rp(window.WebGL2RenderingContext && window.WebGL2RenderingContext.prototype);
  } catch (e) {}

  // ---------- WebRTC candidate filtresi (udpguard'sız yol) ----------
  // Chrome 158'de --force-webrtc-ip-handling-policy bayrakları ÖLDÜ (4
  // kombinasyonla kanıtlandı: STUN yine gerçek IP sızdırdı). Çözüm yolları:
  //   a) udpguard.so (LD_PRELOAD, UDP'yi yutar) — ama --no-sandbox ister ve
  //      performance.now çözünürlüğünü bozar (0.09999999962747097 ≠ Windows
  //      kanonik 0.09999999986030161) → whale/butterfly sinyali
  //   b) BU filtre (uBlock tarzı): srflx/relay candidate'ları hiç yayma →
  //      iphey 'WebRTC IP: null' görür (privacy kullanıcı deseni, kabul)
  try {
    if (window.RTCPeerConnection) {
      const OrigPC = window.RTCPeerConnection;
      const isPublicCand = (c) => !!(c && (c.includes(' typ srflx') ||
          c.includes(' typ relay') || (c.includes(' typ host') &&
          !c.includes('.local '))));
      const wrapCb = (cb) => (ev) => {
        if (ev && ev.candidate && isPublicCand(ev.candidate.candidate))
          return;   // gerçek IP içeren candidate: sessizce yut
        return cb(ev);
      };
      const wrapped = function (cfg, ...rest) {
        const pc = new OrigPC(cfg, ...rest);
        // 1) addEventListener('icecandidate') sarması
        const origAdd = pc.addEventListener.bind(pc);
        pc.addEventListener = function (type, cb, ...r) {
          if (type === 'icecandidate' && typeof cb === 'function')
            return origAdd(type, wrapCb(cb), ...r);
          return origAdd(type, cb, ...r);
        };
        // 2) onicecandidate = cb ataması sarması (öz descriptor ile)
        try {
          const holder = OrigPC.prototype;
          const desc = Object.getOwnPropertyDescriptor(
              Object.getPrototypeOf(pc), 'onicecandidate');
          let _cb = null;
          Object.defineProperty(pc, 'onicecandidate', {
            get: () => _cb,
            set: (cb) => {
              _cb = cb;
              if (desc && desc.set)
                desc.set.call(pc, cb ? wrapCb(cb) : cb);
            },
            configurable: true,
            enumerable: true,
          });
        } catch (e) {}
        return pc;
      };
      wrapped.prototype = OrigPC.prototype;
      // native görünümlü toString (v2 maskesi devrede ama emin olalım)
      const pcStr = 'function RTCPeerConnection() { [native code] }';
      const nativeToString = Function.prototype.toString;
      wrapped.toString = function toString() { return pcStr; };
      window.RTCPeerConnection = wrapped;
      void holder_unused;  // noqa (eski satır artığı)
    }
  } catch (e) {}

  // ---------- navigator.storage.estimate (sandbox kota anomalisi) ----------
  // iphey 'Storage' satırı sandbox'ta 10 (küçük kota) gösteriyordu; gerçek
  // Windows masaüstü ~hundreds of GB kota görür. 512GB tipik masaüstü.
  try {
    if (navigator.storage && navigator.storage.estimate) {
      navigator.storage.estimate = function estimate() {
        return Promise.resolve({
          quota: 549755813888,      // 512 GB
          usage: 96207267430,      // ~90 GB kullanımda
          usageDetails: {indexedDB: 40802189312, caches: 28204071424},
        });
      };
    }
  } catch (e) {}

  // ---------- speechSynthesis (Linux'ta 0 ses = Linux tell'i) ----------
  // Gerçek Windows 10 Chrome tipik ses listesi (SAPI): David/Mark/Zira/...
  try {
    if (window.speechSynthesis && speechSynthesis.getVoices &&
        speechSynthesis.getVoices().length === 0) {
      const mkVoice = (name, lang, def) => ({
        default: !!def, lang, localService: true,
        name, voiceURI: name});
      const winVoices = [
        mkVoice('Microsoft David - English (United States)', 'en-US', true),
        mkVoice('Microsoft Mark - English (United States)', 'en-US'),
        mkVoice('Microsoft Zira - English (United States)', 'en-US'),
        mkVoice('Microsoft George - English (United Kingdom)', 'en-GB'),
        mkVoice('Microsoft Hazel - English (Great Britain)', 'en-GB'),
        mkVoice('Microsoft Heami - Korean', 'ko-KR'),
      ];
      speechSynthesis.getVoices = function getVoices() {
        return winVoices.slice();
      };
      // voiceschanged olayı için de liste dolu görünmeli
      try {
        Object.defineProperty(speechSynthesis, 'voices', {
          get: function voices() { return winVoices.slice(); },
          configurable: true, enumerable: true});
      } catch (e) {}
    }
  } catch (e) {}

  // ---------- mediaDevices (iphey 'Media Devices' satırı boş kalmasın) ----------
  try {
    if (navigator.mediaDevices && navigator.mediaDevices.enumerateDevices) {
      const md = navigator.mediaDevices;
      const real = md.enumerateDevices.bind(md);
      md.enumerateDevices = function enumerateDevices() {
        return real().then(devs => {
          if (devs && devs.length) return devs;  // zaten doluysaydı gerçek kalsın
          // tipik masaüstü: 2 mikrofon + 1 hoparlör + 1 kamera
          return [
            {kind: 'audioinput',  label: '', deviceId: '', groupId: 'a1'},
            {kind: 'audioinput',  label: '', deviceId: '', groupId: 'a2'},
            {kind: 'audiooutput', label: '', deviceId: '', groupId: 'a3'},
            {kind: 'videoinput',  label: '', deviceId: '', groupId: 'v1'},
          ];
        });
      };
    }
  } catch (e) {}
})();
""".replace("__FP_JSON__", json.dumps(
        {"cores": (fp or {}).get("cores") or 8,
         "memory": (fp or {}).get("memory") or 8,
         "noise_seed": (fp or {}).get("noise_seed")
                       or 2337411893,
         "vc": ((fp or {}).get("video_card")
                if (fp or {}).get("video_card", {}).get("vendor")
                else {"vendor": "Google Inc. (NVIDIA)",
                      "renderer": "ANGLE (NVIDIA, NVIDIA GeForce GTX 1650 "
                                  "Direct3D11 vs_5_0 ps_5_0, D3D11)"})})) \
        .replace("__CAPS_JSON__", json.dumps(
            {k: v for k, v in NVIDIA_CAPS.items() if v is not None})) \
        .replace("__ER1_JSON__", json.dumps(NVIDIA_WEBGL2_REMOVE)) \
        .replace("__EA1_JSON__", json.dumps(NVIDIA_WEBGL1_ADD)) \
        .replace("__EA2_JSON__", json.dumps(NVIDIA_WEBGL2_ADD))
    return base + extra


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


def _playwright_ua_override(ctx, page, fp, major, accept_language=None):
    """CDP ile UA + platform + UA-CH birlikte değiştir (tek doğruluk kaynağı).

    new_context(user_agent=...) platform'u DEĞİŞTİRMEZ (kanıtlandı —
    patchright'ta Linux kalarak BrowserScan 'Robot' verdirdi).
    accept_language: iphey 'Languages' ↔ IP ülke tutarlılığı (en-HK gibi).
    """
    cdp = ctx.new_cdp_session(page)
    cdp.send("Emulation.setUserAgentOverride", {
        "userAgent": fp["user_agent"], "platform": "Win32",
        "acceptLanguage": accept_language or "en-US",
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
    fp = gen_fingerprint_valid(fp_mode, major, profile="ps_stealth")
    # tur-2: uzantı tabanlı document_start enjeksiyonu (stealth_ext.py —
    # CSP'ye takılmaz, add_init_script'ten önce çalışır, her çerçevede)
    ext_dir = None
    if not os.environ.get("STEALTH_NO_EXT"):
        try:
            import stealth_ext
            ext_dir = stealth_ext.build_extension(ext_js=stealth_js_v3(fp))
        except Exception as e:
            log(f"uzantı üretilemedi ({e}) — add_init_script'e düşülüyor")
    # tur-2: locale + saat dilimini ÇIKIŞ IP'sine senkronla (iphey en-HK gibi)
    ip_loc, ip_cc = locale_for_ip(proxy) if proxy else (None, None)
    loc = locale or ip_loc or (fp["locale"] if fp else "en-US")
    if tz is None:
        tz = ip_timezone(proxy) or (fp["timezone"] if fp else "Europe/Istanbul")
    w, h = (fp["screen_w"], fp["screen_h"]) if fp else (1366, 768)
    xvfb = Xvfb(w, h)
    if sb._pick_headed(headed):
        xvfb.start()
    pw = sync_playwright().start()
    args = ["--disable-blink-features=AutomationControlled",
            "--enable-unsafe-swiftshader"] + chrome_guard_args()
    if ext_dir:
        import stealth_ext
        args += stealth_ext.chrome_ext_args(ext_dir)
    lk = {"headless": not headed, "executable_path": chrome_bin,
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
        ctx = browser.new_context(locale=loc,
                                  timezone_id=tz,
                                  viewport={"width": w, "height": h},
                                  screen={"width": w, "height": h})
        page = ctx.new_page()
        _playwright_ua_override(ctx, page, fp, major,
                               accept_language=accept_language_for(loc))
        if not ext_dir:  # uzantı yoksa add_init_script yedek yol
            ctx.add_init_script(stealth_js_v3(fp))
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
    fp = gen_fingerprint_valid(fp_mode, major, profile="patchright_hard")
    # tur-2 DEV: uzantıyla patchright'a da parmak izi enjekte et (deneysel —
    # patchright add_init_script'i bloklar ama --load-extension ortam
    # seviyesi: bloklayamaz mı? ölçülecek. STEALTH_NO_EXT=1 ile kapatılır)
    ext_dir = None
    if not os.environ.get("STEALTH_NO_EXT"):
        try:
            import stealth_ext
            ext_dir = stealth_ext.build_extension(ext_js=stealth_js_v3(fp))
        except Exception as e:
            log(f"uzantı üretilemedi: {e}")
    # tur-2: locale'i çıkış IP'sine senkronla + udpguard/winfonts env'i
    # (patchright'ta JS yaması imkânsız — kanıtlandı: add_init_script VE ham
    #  CDP addScriptToEvaluateOnNewDocument ikisi de bloklu. Ama ENV düzeyi
    #  (LD_PRELOAD UDP yangın duvarı + FONTCONFIG Windows fontları) ÇALIŞIR.)
    ip_loc, ip_cc = locale_for_ip(proxy) if proxy else (None, None)
    loc = locale or ip_loc or (fp["locale"] if fp else "en-US")
    if tz is None:
        tz = ip_timezone(proxy) or (fp["timezone"] if fp else "Europe/Istanbul")
    w, h = (fp["screen_w"], fp["screen_h"]) if fp else (1366, 768)
    xvfb = Xvfb(w, h)
    if sb._pick_headed(headed):
        xvfb.start()
    pw = sync_playwright().start()
    args = ["--enable-unsafe-swiftshader"] + chrome_guard_args()
    if ext_dir:
        import stealth_ext
        args += stealth_ext.chrome_ext_args(ext_dir)
    lk = {"headless": not headed, "executable_path": chrome_bin, "args": args,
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
        ctx = browser.new_context(locale=loc,
                                  timezone_id=tz,
                                  viewport={"width": w, "height": h},
                                  screen={"width": w, "height": h})
        page = ctx.new_page()
        # TEŞHİS 1'in düzeltmesi: platform + UA-CH CDP override'ı.
        # (patchright add_init_script'i çalıştırmaz — bu bilinçli; JS yaması yok)
        _playwright_ua_override(ctx, page, fp, major,
                               accept_language=accept_language_for(loc))
        return sb.Session(page=page, xvfb=xvfb, closer=close,
                          engine=f"patchright-hard/chrome{major}")
    except Exception:
        close()
        raise


# ==========================================================================
# Motor 2b: patchright-ultra — patchright + CDP SIDECAR (tur-2 amiral gemisi)
# ==========================================================================
# KANIT ZİNCİRİ (ham websocket testleriyle ölçüldü):
#   * patchright kendi oturumundan init script'i bloklar (felsefe).
#   * Chrome 158: --load-extension KALDIRILDI → uzantı yolu ölü.
#   * Page.enable ÇAĞRILMADAN addScriptToEvaluateOnNewDocument çalışmıyor.
#   * Script, yalnız KAYIT YAPAN istemcinin açtığı navigasyonlarda çalışıyor
#     (playwright navigasyonunda değil — kanıt: __MINE__ testi).
#   * playwright evaluate izole dünyada çalışır ama DOM paylaşımlı →
#     okuma/tıklama patchright'ta kalabilir.
# ÇÖZÜM: patchright temiz başlat (hasCDP=false) + sidecar kendi
# websocket'inden Page.enable + script + UA/TZ kurar VE NAVİGASYONU
# SIDECAR yapar. Parse tıklama: patchright (DOM paylaşımlı).

class UltraSession(sb.Session):
    """patchright-ultra: goto sidecar'dan, DOM/tıklama patchright'tan."""

    def __init__(self, page, sidecar, xvfb, closer, engine):
        super().__init__(page=page, xvfb=xvfb, closer=closer, engine=engine)
        self.sidecar = sidecar
        self._sc = sidecar

    def goto(self, url, settle=5):
        # navigasyon SIDECAR'dan → init script document_start'ta ÇALIŞIR
        self.sidecar.navigate(url)
        time.sleep(settle)

    def text(self):
        return self.page.evaluate("() => document.body.innerText")

    def close(self):
        try:
            if self.sidecar:
                self.sidecar.close()
        except Exception:
            pass
        super().close()


def launch_patchright_ultra(proxy, fp_mode="windows", headed=True,
                           locale=None, tz=None):
    from patchright.sync_api import sync_playwright
    from cdp_sidecar import Sidecar, free_debug_port
    chrome_bin, major = _chrome_binary()
    if not chrome_bin:
        sb.die("Chrome binary yok → stealth_browser.py setup")
    fp = gen_fingerprint_valid(fp_mode, major, profile="patchright_ultra")
    ip_loc, ip_cc = locale_for_ip(proxy) if proxy else (None, None)
    loc = locale or ip_loc or (fp["locale"] if fp else "en-US")
    if tz is None:
        tz = ip_timezone(proxy) or (fp["timezone"] if fp else "Europe/Istanbul")
    w, h = (fp["screen_w"], fp["screen_h"]) if fp else (1366, 768)
    xvfb = Xvfb(w, h)
    if sb._pick_headed(headed):
        xvfb.start()
    pw = sync_playwright().start()
    port = free_debug_port()
    args = ["--enable-unsafe-swiftshader",
            f"--remote-debugging-port={port}"] + chrome_guard_args()
    lk = {"headless": not headed, "executable_path": chrome_bin, "args": args,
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
        ctx = browser.new_context(locale=loc,
                                  timezone_id=tz,
                                  viewport={"width": w, "height": h},
                                  screen={"width": w, "height": h})
        page = ctx.new_page()
        # marker: sidecar DOĞRU target'a bağlanabilsin
        page.goto("about:blank#SCARM", timeout=30000)
        sidecar = Sidecar.attach_by_url(port, "#SCARM", timeout=25)
        # UA-CH metadata ŞART (kanıt: 'Architecture' satırı boş kaldı → tutarsızlık)
        md = ua_metadata(major)
        sidecar.arm(script=stealth_js_v3(fp),
                    user_agent=fp["user_agent"], platform="Win32",
                    accept_language=accept_language_for(loc), timezone=tz,
                    user_agent_metadata=md)
        return UltraSession(page=page, sidecar=sidecar, xvfb=xvfb,
                            closer=close,
                            engine=f"patchright-ultra/chrome{major}")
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

    def __init__(self, loop, browser, xvfb=None, fp=None, major=None,
                 locale=None, tz=None):
        super().__init__(loop, browser, xvfb=xvfb)
        self._fp = fp
        self._major = major
        self._locale = locale
        self._tz = tz
        from nodriver import cdp
        self._cdp = cdp
        self._armed = set()

    def _arm_tab(self, tab):
        """Init script + UA override + TZ override'i sekmeye kur (bir kez)."""
        if tab is None or id(tab) in self._armed:
            return
        self._armed.add(id(tab))
        cdp = self._cdp
        try:
            self.loop.run_until_complete(tab.send(
                cdp.page.add_script_to_evaluate_on_new_document(
                    source=stealth_js_v3(self._fp), run_immediately=True)))
        except Exception as e:
            log(f"nodriver init script hatası: {type(e).__name__}: {e}")
        try:
            md = ua_metadata(self._major)
            loc = self._locale or "en-US"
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
                    accept_language=accept_language_for(loc),
                    platform="Win32", user_agent_metadata=uam)))
        except Exception as e:
            log(f"nodriver UA override hatası: {type(e).__name__}: {e}")
        # saat dilimi override (tur-2: nodriver'da TZ env'i çalışmıyor — kanıt:
        # iphey 'Timezone: UTC' gördü; CDP set_timezone_override şart)
        if self._tz:
            try:
                self.loop.run_until_complete(tab.send(
                    cdp.emulation.set_timezone_override(self._tz)))
            except Exception as e:
                log(f"nodriver TZ override hatası: {type(e).__name__}: {e}")

    def goto(self, url, settle=5):
        # DİKKAT (kanıtlandı, nodriver 0.50.8 + Chrome 158): addScript-
        # ToEvaluateOnNewDocument KAYDI navigasyonlarda çalışmıyor (title
        # testiyle kanıt: script id=1 döner ama yeni sayfada çalışmaz);
        # yalnız run_immediately=True mevcut dokümanda çalışıyor.
        # → git: yükle → run_immediately ile ŞU ANDA enjekte et.
        self.tab = self.loop.run_until_complete(self.browser.get(url))
        self._arm_tab(self.tab)
        self.loop.run_until_complete(self.tab.sleep(settle))
        try:
            armed = self.loop.run_until_complete(
                self.tab.evaluate("!!window.__SC2__ || !!window.__SC3__"))
            if not armed:
                # sayfa zaten yüklendi → run_immediately ile şu an uygula
                self.loop.run_until_complete(self.tab.send(
                    self._cdp.page.add_script_to_evaluate_on_new_document(
                        source=stealth_js_v3(self._fp), run_immediately=True)))
                self.loop.run_until_complete(self.tab.sleep(1))
        except Exception:
            pass


def launch_nodriver_hard(proxy, fp_mode="windows", headed=True,
                         locale=None, tz=None):
    import nodriver
    chrome_bin, major = _chrome_binary()
    if not chrome_bin:
        sb.die("Chrome binary yok → stealth_browser.py setup")
    fp = gen_fingerprint_valid(fp_mode, major, profile="nodriver_hard")
    # tur-2: uzantı tabanlı enjeksiyon (nodriver'da CDP init script
    # kaydı ölü — kanıtlandı; run_immediate ise CSP'ye takılıyor — kanıt)
    ext_dir = None
    if not os.environ.get("STEALTH_NO_EXT"):
        try:
            import stealth_ext
            ext_dir = stealth_ext.build_extension(ext_js=stealth_js_v3(fp))
        except Exception as e:
            log(f"uzantı üretilemedi: {e}")
    # tur-2: IP senkron locale/tz + udpguard/winfonts (env'i nodriver'a
    # os.environ üzerinden veriyoruz — çocuk süreç miras alır)
    ip_loc, ip_cc = locale_for_ip(proxy) if proxy else (None, None)
    loc = locale or ip_loc or (fp["locale"] if fp else "en-US")
    tz = tz or ip_timezone(proxy) or (fp["timezone"] if fp else None)
    guard = chrome_guard_env()
    for k, v in guard.items():
        os.environ[k] = v
    xvfb = Xvfb()
    if sb._pick_headed(headed):
        xvfb.start()
    bargs = ["--enable-unsafe-swiftshader"] + chrome_guard_args()
    # tur-2: --lang → navigator.language + Intl locale (CDP acceptLanguage
    # yalnız navigator.languages'i değiştirir, Language Tag en-US kalıyordu)
    if loc:
        bargs += [f"--lang={loc}"]
    if ext_dir:
        import stealth_ext
        bargs += stealth_ext.chrome_ext_args(ext_dir)
    if proxy:
        bargs += [f"--proxy-server={proxy}"]
    loop = asyncio.new_event_loop()
    browser = loop.run_until_complete(
        nodriver.start(headless=not headed, browser_executable_path=chrome_bin,
                       browser_args=bargs))
    sess = NodriverHardSession(loop, browser, xvfb=xvfb, fp=fp, major=major,
                               locale=loc, tz=tz)
    # temizlik: guard env'ini ana süreçten geri al
    orig_close = sess.close
    def close_with_env(*a, **kw):
        try:
            orig_close(*a, **kw)
        finally:
            for k in guard:
                os.environ.pop(k, None)
    try:
        sess.close = close_with_env
    except Exception:
        pass
    return sess


# ==========================================================================
# Motor kayıt tablosu
# ==========================================================================

# Sıkılaştırılmış motorlar + stealth_browser'ın baz motorları (karşılaştırma
# için). Böylece tek araçla HEM baz HEM hardened çalışır; matris tek yerden.
COMBO_ENGINES = {
    "playwright-stealth": launch_playwright_stealth,
    "patchright-hard": launch_patchright_hard,
    "patchright-ultra": launch_patchright_ultra,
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
                       "tools": {
                           "udpguard": os.path.exists(UDPGUARD_SO)
                                       and not os.environ.get("STEALTH_NO_GUARD"),
                           "winfonts": os.path.exists(WINFONTS_CONF)
                                       and not os.environ.get("STEALTH_NO_GUARD"),
                           "stealth_js": "v3",
                       },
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
    ("patchright-ultra+warp", "patchright-ultra", "warp"),
    ("patchright-ultra+hola", "patchright-ultra", "hola"),
    ("patchright-ultra+opera", "patchright-ultra", "opera"),
    ("nodriver-hard+warp", "nodriver-hard", "warp"),
    ("nodriver-hard+hola", "nodriver-hard", "hola"),
    ("nodriver-hard+opera", "nodriver-hard", "opera"),
    ("camoufox+warp", "camoufox", "warp"),
    ("camoufox+hola", "camoufox", "hola"),
    ("camoufox+opera", "camoufox", "opera"),
]


def cmd_matrix(args):
    import subprocess
    outdir = args.outdir or os.path.join(HERE, "evidence", "matrix_results")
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
