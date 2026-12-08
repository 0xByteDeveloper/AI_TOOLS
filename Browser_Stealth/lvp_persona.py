#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
lvp_persona.py — TUR-5: Chrome motorlarında iphey render duvarını kıran formül.

DİRENEN ŞEY (tur-3/4 kanıtı)
---------------------------
iphey'in whale/butterfly dedektörü: (1) WebGL hash'i getParameter CAPS
setinden hesaplanıyor (KANIT: apostate/SwiftShader ile lvp-v4/llvmpipe aynı
hash 7e27048b — caps sınıfı aynıydı; RTX caps iddiası dcc49d1a üretti);
(2) RENDER SINIFI ayrıca kontrol ediliyor — SwiftShader VE llvmpipe 'yazılım
rasterizer' sınıfına düşüyor → iddia edilen gerçek GPU ile çelişki = butterfly.

ANTİ (bu modülün formülü — 3 katman)
-----------------------------------
1) RENDER KAYNAĞI: Chrome'un GPU sürecini dahili SwiftShader yerine
   mesa LAVAPIPE'a yönlendir (vk_swiftshader_icd.json → libvulkan_lvp.so).
   Ölçü: maxTex 8192→16384, readback hash 2158560396→3811818736.
2) ZAYIF MAKİNE personası (şampiyon camoufox MX 100 profili): Intel HD
   Graphics 400 (Braswell — GERÇEK, maxTex 16384 = llvmpipe caps'ine
   TUTARLI), 4 çekirdek, 8GB — v3'ün 'RTX caps + 16GB' hikâyesinin aksine.
   CAPS SAHTELEMESİ YOK: llvmpipe doğal caps'leri zaten HD sınıfı.
3) READBACK TOHUMU (camoufox'un host_rendering sırrının JS portu):
   toDataURL/toBlob/readPixels tohumlu deterministik gürültü → hash
   bilinen yazılım-rasterizer DB'lerinden AYRIŞIR + profil başına sabit
   (iphey 'returning device' tutarlılığı). iphey bu deseni KABUL EDİYOR
   (camoufox MX 100 kanıtı — Tor-RFP privacy deseni).

+ v3'ün ÇALIŞAN WebRTC candidate filtresi (v4'teki el yapımı hatalıydı —
  gerçek IP 47.57.242.119 sızdı; v3 filtresi ultra+LVP'de null üretti).
+ mediaDevices/storage/voices DOĞAL Windows değerleri.

KULLANIM
--------
  python3 lvp_persona.py icd --check | --swap | --restore
  python3 lvp_persona.py check --proxy http://127.0.0.1:18081
  import: 'patchright-lvp' motoru ALL_ENGINES'e kayıtlı gelir
"""

import asyncio
import glob
import json
import os
import re
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import stealth_browser as sb
import stealth_combo as sc
from stealth_browser import Xvfb

VERSION = "1.1.0"

# --------------------------------------------------------------------------
# 1) ICD takası — SwiftShader → lavapipe
# --------------------------------------------------------------------------
LVP_DIR = os.path.expanduser("~/.browser-stealth/zoo/vulkan/usr")
LVP_SO = os.path.join(LVP_DIR, "lib", "x86_64-linux-gnu", "libvulkan_lvp.so")
LVP_API = "1.4.305"
FAKEVK_SO = os.path.join(HERE, "native", "fakegpu_vk.so")   # vekil ICD (dll)


def _icd_files():
    """Sistemdeki TÜM Chromium kurulumlarının ICD json'ları
    (chrome-opt, zoo brave/opera/fpchromium, apostate, playwright
    chromium-12xx, puppeteer/nodriver chrome-158, agent-browser …)."""
    out = []
    for base in ("~/.browser-stealth", "~/.cache", "~/.agent-browser"):
        out += glob.glob(os.path.join(os.path.expanduser(base),
                                      "**", "vk_swiftshader_icd.json"),
                         recursive=True)
    return out


def _icd_dirs():
    return sorted(set(os.path.dirname(p) for p in _icd_files()))


def lvp_icd_json():
    """ICD json metni: TUR-6'dan itibaren DOĞRUDAN lavapipe (Intel
    personasını üstteki fakegpu KATMANI verir — layer --install).
    fakegpu_vk.so v2'nin ABI hataları (deviceName@+16, Properties2
    void dönüş kodu, interface-3 tavanı) hem ANGLE hem dawn zincirini
    çökertiyordu — KANIT: 2026-12-08 loader izi (LDP_DRIVER_7 + hex)."""
    return ('{\n    "file_format_version" : "1.0.0",\n'
            f'    "ICD": {{\n'
            f'        "library_path" : "{LVP_SO}",\n'
            f'        "api_version" : "{LVP_API}"\n'
            f'    }}\n}}\n')


def icd_status():
    out = []
    for d in _icd_dirs():
        icd = os.path.join(d, "vk_swiftshader_icd.json")
        try:
            body = open(icd).read()
        except Exception:
            continue
        if LVP_SO in body:
            mode = "LAVAPIPE"
        elif FAKEVK_SO in body:
            mode = "VEKIL-ICD"      # fakegpu_vk.dll → lavapipe
        else:
            mode = "SwiftShader"
        out.append((d, mode))
    return out


def icd_swap(on=True):
    """on=True → lavapipe, False → orijinal SwiftShader."""
    if on and not os.path.exists(LVP_SO):
        raise SystemExit(f"lavapipe yok: {LVP_SO} — mesa-vulkan-drivers "
                         "kurulu değil (apt-get download mesa-vulkan-drivers)")
    n = 0
    for d in _icd_dirs():
        icd = os.path.join(d, "vk_swiftshader_icd.json")
        orig = icd + ".orig"
        if not os.path.exists(icd):
            continue
        if not os.path.exists(orig):            # ilk yedek
            with open(icd) as f:
                o = f.read()
            if LVP_SO not in o:                 # gerçek SwiftShader metni
                with open(orig, "w") as f:
                    f.write(o)
        want = lvp_icd_json() if on else (
            open(orig).read() if os.path.exists(orig) else None)
        if want is None:
            continue
        with open(icd, "w") as f:
            f.write(want)
        n += 1
    return n


# --------------------------------------------------------------------------
# 2) ZAYIF MAKİNE personası (kalıcı — iphey 'returning device' modeli)
# --------------------------------------------------------------------------
# camoufox şampiyon kanıtı (MX 100): Intel HD Graphics 400 + 4 çekirdek.
# 'HD Graphics 400' GERÇEK bir ürün (Braswell) ve maxTex 16384 =
# llvmpipe'ın doğal değeri → caps hikâyesi TUTARLI.
WEAK_GPU_VENDOR = "Google Inc. (Intel)"
WEAK_GPU_RENDERER = ("ANGLE (Intel, Intel(R) HD Graphics 400 Direct3D11 "
                     "vs_5_0 ps_5_0, D3D11)")

PROFILE_DIR = os.path.expanduser("~/.browser-stealth/profiles")


def weak_fp(major, profile="lvp_weak"):
    """Sabit zayıf-makine profili; bir kez üretilir, sonra AYNI makine."""
    os.makedirs(PROFILE_DIR, exist_ok=True)
    ppath = os.path.join(PROFILE_DIR, f"{profile}.json")
    if os.path.exists(ppath):
        try:
            fp = json.load(open(ppath))
            if major:
                fp["user_agent"] = re.sub(r"Chrome/\d+\.",
                                          f"Chrome/{major}.", fp["user_agent"])
            return fp
        except Exception:
            pass
    fp = {
        "video_card": {"vendor": WEAK_GPU_VENDOR, "renderer": WEAK_GPU_RENDERER},
        "screen_w": 1920, "screen_h": 1080,
        "cores": 4, "memory": 8,
        "timezone": "Europe/Amsterdam",
        "locale": "en-US",
        "user_agent": ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
                       "AppleWebKit/537.36 (KHTML, like Gecko) "
                       f"Chrome/{major or 158}.0.0.0 Safari/537.36"),
        # canvas/WebGL readback tohumu: profil başına sabit
        "noise_seed": 0x4C565032,
    }
    with open(ppath, "w") as f:
        json.dump(fp, f, ensure_ascii=False, indent=1)
    return fp


# --------------------------------------------------------------------------
# 3) tz yedeği — geoip çökerse ülke→timezone
# --------------------------------------------------------------------------
COUNTRY_TZ = {
    "NL": "Europe/Amsterdam", "HK": "Asia/Hong_Kong", "US": "America/New_York",
    "GB": "Europe/London", "DE": "Europe/Berlin", "FR": "Europe/Paris",
    "TR": "Europe/Istanbul", "SG": "Asia/Singapore", "JP": "Asia/Tokyo",
    "SE": "Europe/Stockholm", "PL": "Europe/Warsaw", "CA": "America/Toronto",
    "NO": "Europe/Oslo", "DK": "Europe/Copenhagen", "FI": "Europe/Helsinki",
}


def tz_for_proxy(proxy):
    if not proxy:
        return None
    tz = sc.ip_timezone(proxy)
    if tz:
        return tz
    try:
        loc, cc = sc.locale_for_ip(proxy)
        return COUNTRY_TZ.get(cc)
    except Exception:
        return None


# --------------------------------------------------------------------------
# 4) stealth v5 — v2 tabanı + tohumlu readback + WebRTC filtresi
#    (caps SAHTELEMESİZ: llvmpipe doğal caps'leri HD sınıfı)
# --------------------------------------------------------------------------
V5_EXTRA = r"""
(() => {
  if (window.__SC5__) return; window.__SC5__ = true;
  const FP = __FP_JSON__;

  // ---------- WebGL/canvas READBACK tohumu (camoufox host_rendering portu)
  // Tor-RFP privacy deseni: hash bilinen yazılım-rasterizer imzalarından
  // AYRIŞIR + tohum profilden gelir (ziyaretler arası TUTARLI).
  try {
    const glCanvas = new WeakSet();
    const origGetCtx = HTMLCanvasElement.prototype.getContext;
    HTMLCanvasElement.prototype.getContext = function (type, ...rest) {
      const ctx = origGetCtx.call(this, type, ...rest);
      if (ctx && (type === 'webgl' || type === 'webgl2' || type ===
          'experimental-webgl')) glCanvas.add(this);
      return ctx;
    };
    let SEED = (FP.noise_seed || 2337411893) >>> 0;
    const rng = () => {
      SEED |= 0; SEED = (SEED + 0x6D2B79F5) | 0;
      let t = Math.imul(SEED ^ (SEED >>> 15), 1 | SEED);
      t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
      return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
    };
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
    const rp = (proto) => {
      if (!proto) return;
      const orig = proto.readPixels;
      if (!orig) return;
      proto.readPixels = function (x, y, w, h, fmt, type, pixels) {
        orig.call(this, x, y, w, h, fmt, type, pixels);
        try {
          if (pixels && pixels.length) {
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
    rp(window.WebGLRenderingContext &&
       window.WebGLRenderingContext.prototype);
    rp(window.WebGL2RenderingContext &&
       window.WebGL2RenderingContext.prototype);
  } catch (e) {}

  // ---------- WebRTC candidate filtresi (v3'ün KANITLANMIŞ hali) ----------
  // srflx/relay candidate sessizce yutulur → 'WebRTC IP: null'
  // (kanıt: ultra+LVP null; v4'ün el yapımı filtresi 47.57.242.199 sızdırdı)
  try {
    if (window.RTCPeerConnection) {
      const OrigPC = window.RTCPeerConnection;
      const isPublicCand = (c) => !!(c && (c.includes(' typ srflx') ||
          c.includes(' typ relay') || (c.includes(' typ host') &&
          !c.includes('.local '))));
      const wrapCb = (cb) => (ev) => {
        if (ev && ev.candidate && isPublicCand(ev.candidate.candidate))
          return;
        return cb(ev);
      };
      const wrapped = function (cfg, ...rest) {
        const pc = new OrigPC(cfg, ...rest);
        const origAdd = pc.addEventListener.bind(pc);
        pc.addEventListener = function (type, cb, ...r) {
          if (type === 'icecandidate' && typeof cb === 'function')
            return origAdd(type, wrapCb(cb), ...r);
          return origAdd(type, cb, ...r);
        };
        try {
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
      const pcStr = 'function RTCPeerConnection() { [native code] }';
      wrapped.toString = function toString() { return pcStr; };
      window.RTCPeerConnection = wrapped;
    }
  } catch (e) {}

  // ---------- API_SURFACE (TUR-8): Windows Chrome 158 bitmask kapanışı ----
  // fpscan Browser +68 (High) kökü: Linux Chromium'da bulunmayan ama
  // gerçek Windows Chrome'da olan masaüstü API'leri. fpscan ölçümü
  // (godmode_audit, 13-site pili): Audio Session=false, Select Audio
  // Output=false — kalan false'lar (Buffer/ShowModalDialog/BarcodeDetector/
  // ApplePay) gerçek Windows Chrome'da da false → DOKUNMA (aşırı yamalama
  // yeni tutarsızlık yaratır).
  // Not: nat() SC2 IIFE'i içindeydi → buraya YEREL masker gerekli.
  const __nmask = new WeakMap();
  const __nat = (fn, name) => {
    const s = 'function ' + name + '() { [native code] }';
    __nmask.set(fn, s);
    return fn;
  };
  const __ts = Function.prototype.toString;
  if (!__ts.__sc5mask) {
    Function.prototype.toString = function toString() {
      if (__nmask.has(this)) return __nmask.get(this);
      return __ts.call(this);
    };
    __nmask.set(Function.prototype.toString,
                'function toString() { [native code] }');
    Function.prototype.toString.__sc5mask = 1;
  }
  try {
    // 1) navigator.audioSession — AudioSession API (Chrome 129+ masaüstü).
    //    'in navigator' kontrolü prototype zincirine bakar → prototype'a
    //    tanımlamak yeterli; instance'a defineProperty YAPMA (BotD yakalar).
    if (!('audioSession' in navigator)) {
      Object.defineProperty(Navigator.prototype, 'audioSession', {
        get: __nat(function audioSession() {
          if (!window.__SCAS) {
            window.__SCAS = {
              state: 'running', suspended: false,
              defaultTransferralState: 'running',
              onstatechange: null, onended: null,
              addEventListener: __nat(function addEventListener() {},
                                     'addEventListener'),
              removeEventListener: __nat(function removeEventListener() {},
                                       'removeEventListener'),
              dispatchEvent: __nat(function dispatchEvent() { return true; },
                                 'dispatchEvent'),
            };
          }
          return window.__SCAS;
        }, 'get audioSession'),
        enumerable: true, configurable: true });
    }
  } catch (e) {}
  try {
    // 2) navigator.mediaDevices.selectAudioOutput — masaüstü Chrome'da
    //    VAR, Linux Chromium'da YOK. Varlık taraması için native görünümlü
    //    fonksiyon yeterli (gerçek çağrı kullanıcı hareketi ister →
    //    NotAllowedError reddi Windows davranışının aynısı).
    const __md = navigator.mediaDevices;
    if (__md && !__md.selectAudioOutput) {
      Object.defineProperty(__md, 'selectAudioOutput', {
        value: __nat(function selectAudioOutput() {
          return Promise.reject(new DOMException(
            'The request is denied by the user agent or the platform ' +
            'in the current context.', 'NotAllowedError'));
        }, 'selectAudioOutput'),
        writable: true, enumerable: true, configurable: true });
    }
  } catch (e) {}

  // ---------- storage.estimate: gerçek dizüstü (~121GB kota) ----------
  try {
    if (navigator.storage && navigator.storage.estimate) {
      navigator.storage.estimate = function estimate() {
        return Promise.resolve({
          quota: 129822490624,     // ~121 GB
          usage: 34359738368,       // ~32 GB kullanımda
          usageDetails: {indexedDB: 12884901888, caches: 21474836480},
        });
      };
    }
  } catch (e) {}

  // ---------- speechSynthesis: Windows SAPI doğal liste ----------
  try {
    if (window.speechSynthesis && speechSynthesis.getVoices &&
        speechSynthesis.getVoices().length === 0) {
      const mkVoice = (name, lang, def) => ({
        default: !!def, lang, localService: true,
        name, voiceURI: name});
      const winVoices = [
        mkVoice('Microsoft David - English (United States)', 'en-US', true),
        mkVoice('Microsoft Zira - English (United States)', 'en-US'),
        mkVoice('Microsoft George - English (United Kingdom)', 'en-GB'),
      ];
      speechSynthesis.getVoices = function getVoices() {
        return winVoices.slice();
      };
    }
  } catch (e) {}

  // ---------- mediaDevices: doğal 3 cihaz (mic+hoparlör+kamera) ----------
  try {
    if (navigator.mediaDevices && navigator.mediaDevices.enumerateDevices) {
      const md = navigator.mediaDevices;
      const real = md.enumerateDevices.bind(md);
      md.enumerateDevices = function enumerateDevices() {
        return real().then(devs => {
          if (devs && devs.length) return devs;
          return [
            {kind: 'audioinput',  label: '', deviceId: '', groupId: 'a1'},
            {kind: 'audiooutput', label: '', deviceId: '', groupId: 'a2'},
            {kind: 'videoinput',  label: '', deviceId: '', groupId: 'v1'},
          ];
        });
      };
    }
  } catch (e) {}

  // ---------- WORKER KALKANI (TUR-7 — fpscan "Is Same As Main JS Context:
  // false" + devbrowser "hasInconsistentWorkerValues" sinyalinin ÖLDÜRÜCÜSÜ)
  // Worker'ın AYRI global scope'unda yamalar çalışmıyordu → gerçek host
  // değerleri sızıyordu (ölçüm: worker platform='Linux x86_64',
  // languages='en-US,en', hc=2/dm=4 vs ana Win32/nl-NL/4/8).
  // ÇÖZÜM: Worker/SharedWorker constructor sarmalanır; worker script'ine
  // ANA SAYFANIN O ANKİ persona değerlerini yazan bir önyazı enjekte
  // edilir (kaynak okuma: blob:/data:/same-origin senkron — module
  // worker'lar ve CSP engeli olursa sorunsuz ham yola düşer). ----------
  try {
    const __scPlatform = navigator.platform;
    const __scHc = navigator.hardwareConcurrency;
    const __scDm = navigator.deviceMemory;
    const __scLangs = JSON.stringify(navigator.languages ||
                                     [navigator.language || 'en-US']);
    const __glVendor = 'Google Inc. (Intel)';
    const __glRenderer = ('ANGLE (Intel, Intel(R) HD Graphics 400 '
                          + 'Direct3D11 vs_5_0 ps_5_0, D3D11)');
    const __workerPatch = function () {
      try {
        const pin = (obj, key, val) => {
          try {
            Object.defineProperty(obj, key,
              {get: function () { return val; },
               configurable: true});
          } catch (e) {}
        };
        pin(navigator, 'platform', __SC_WP.platform);
        pin(navigator, 'hardwareConcurrency', __SC_WP.hc);
        if (navigator.deviceMemory !== undefined)
          pin(navigator, 'deviceMemory', __SC_WP.dm);
        pin(navigator, 'language', __SC_WP.lang);
        pin(navigator, 'languages', __SC_WP.langs);
        // OffscreenCanvas/WebGL worker render'ı da D3D11 personaya sabitle
        const patchGetParam = (proto) => {
          if (!proto || proto.getParameter.__scwp) return;
          const orig = proto.getParameter;
          const fake = function getParameter(p) {
            if (p === 37445) return __SC_WP.glv;   // UNMASKED_VENDOR_WEBGL
            if (p === 37446) return __SC_WP.glr;   // UNMASKED_RENDERER_WEBGL
            return orig.apply(this, arguments);
          };
          Object.defineProperty(fake, '__scwp', {value: 1});
          proto.getParameter = fake;
        };
        patchGetParam(self.WebGLRenderingContext &&
                      self.WebGLRenderingContext.prototype);
        patchGetParam(self.WebGL2RenderingContext &&
                      self.WebGL2RenderingContext.prototype);
      } catch (e) {}
    };
    const __SC_WP = {platform: __scPlatform, hc: __scHc, dm: __scDm,
                     lang: JSON.parse(__scLangs)[0], langs: JSON.parse(__scLangs),
                     glv: __glVendor, glr: __glRenderer};
    // worker önyazısı: ÖNCE __SC_WP tanımı, SONRA patch çağrısı
    // (__workerPatch gövdesi __SC_WP'ye referans verir — toString ile
    // serileştirildiği için tanım sırası kritik)
    const __WP = ('var __SC_WP=' + JSON.stringify(__SC_WP) + ';' +
                  ';(' + __workerPatch.toString() + ')();');
    const __readSync = (u) => {
      try {
        const x = new XMLHttpRequest();
        x.open('GET', u, false);
        x.send(null);
        return x.responseText;
      } catch (e) { return null; }
    };
    const __wrapSrc = (u) => {
      try {
        const s = String(u);
        if (s.startsWith('data:')) {
          const m = s.match(/^data:[^,]*,(.*)$/s);
          if (!m) return null;
          let body = m[1];
          if (/;base64,/i.test(s)) {
            try { body = atob(body); } catch (e) { return null; }
          } else {
            try { body = decodeURIComponent(body); } catch (e) {}
          }
          return body;
        }
        return __readSync(new URL(s, self.location.href).href);
      } catch (e) { return null; }
    };
    const __RealWorker = self.Worker;
    if (__RealWorker) {
      class Worker extends __RealWorker {
        constructor(url, opts) {
          try {
            if (opts && opts.type === 'module') throw 0;
            const body = __wrapSrc(url);
            if (body !== null) {
              const blob = new Blob([__WP + '\n;' + body],
                                    {type: 'application/javascript'});
              super(URL.createObjectURL(blob), opts);
              return;
            }
          } catch (e) {}
          super(url, opts);
        }
      }
      Worker.toString = function toString() {
        return __RealWorker.toString();
      };
      self.Worker = Worker;
    }
    const __RealSW = self.SharedWorker;
    if (__RealSW) {
      class SharedWorker extends __RealSW {
        constructor(url, opts) {
          try {
            if (opts && opts.type === 'module') throw 0;
            const body = __wrapSrc(url);
            if (body !== null) {
              const blob = new Blob([__WP + '\n;' + body],
                                    {type: 'application/javascript'});
              super(URL.createObjectURL(blob), opts);
              return;
            }
          } catch (e) {}
          super(url, opts);
        }
      }
      SharedWorker.toString = function toString() {
        return __RealSW.toString();
      };
      self.SharedWorker = SharedWorker;
    }
  } catch (e) {}
})();
""".replace("__FP_JSON__", "__FP5_JSON__")


def stealth_js_v5(fp):
    """v2 tabanı + tohumlu readback + WebRTC + doğal cihazlar.
    CAPS/extension SAHTELEMESİ YOK — llvmpipe gerçek caps'leri zaten
    HD Graphics 400 (Braswell, maxTex 16384) hikâyesiyle tutarlı."""
    base = sc.stealth_js_v2(fp)
    extra = V5_EXTRA.replace("__FP5_JSON__", json.dumps(
        {"noise_seed": (fp or {}).get("noise_seed") or 2337411893}))
    return base + "\n" + extra


# --------------------------------------------------------------------------
# 5) Motor: patchright-lvp
# --------------------------------------------------------------------------

def launch_patchright_lvp(proxy, fp_mode="windows", headed=True,
                          locale=None, tz=None):
    from patchright.sync_api import sync_playwright
    from cdp_sidecar import Sidecar, free_debug_port
    icd_swap(on=True)                    # render = lavapipe
    chrome_bin, major = sb._chrome_binary()
    if not chrome_bin:
        sb.die("Chrome binary yok → stealth_browser.py setup")
    fp = weak_fp(major)
    ip_loc, ip_cc = sc.locale_for_ip(proxy) if proxy else (None, None)
    loc = locale or ip_loc or fp["locale"]
    if tz is None:
        tz = tz_for_proxy(proxy) or fp["timezone"]
    w, h = fp["screen_w"], fp["screen_h"]
    xvfb = Xvfb(w, h)
    if sb._pick_headed(headed):
        xvfb.start()
    pw = sync_playwright().start()
    port = free_debug_port()
    args = ["--enable-unsafe-swiftshader",
            f"--remote-debugging-port={port}"] + sc.chrome_guard_args()
    env = {**os.environ, **sc.chrome_guard_env()}
    if os.path.exists(FAKEVK_SO):
        env["FAKEVK_SEED"] = f"{fp.get('noise_seed', 0x4C565032):08x}"
        env["FAKEVK_LOG"] = os.environ.get("FAKEVK_LOG", "")
    lk = {"headless": not headed, "executable_path": chrome_bin, "args": args,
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
        # TUR-8 SCREENLOCK: viewport Emulation.setDeviceMetricsOverride
        # screenWidth/Height'ini de YAZAR → screen.* = viewport oluyor ve
        # availHeight (h-40) > screen.height IMKÂNSIZ geometri doğuruyordu
        # (sannysoft PHANTOM_WINDOW_HEIGHT FAIL kanıtı). screen= parametresi
        # bunu kökten çözer: monitör = persona ekranı, pencere = viewport.
        ctx = browser.new_context(locale=loc, timezone_id=tz,
                                  viewport={"width": w, "height": h},
                                  screen={"width": w, "height": h})
        page = ctx.new_page()
        page.goto("about:blank#SCARM", timeout=30000)
        sidecar = Sidecar.attach_by_url(port, "#SCARM", timeout=25)
        md = sc.ua_metadata(major)
        sidecar.arm(script=stealth_js_v5(fp),
                    user_agent=fp["user_agent"], platform="Win32",
                    accept_language=sc.accept_language_for(loc), timezone=tz,
                    user_agent_metadata=md)
        return sc.UltraSession(page=page, sidecar=sidecar, xvfb=xvfb,
                               closer=close,
                               engine=f"patchright-lvp/chrome{major}")
    except Exception:
        close()
        raise


sc.ALL_ENGINES["patchright-lvp"] = launch_patchright_lvp
sc.COMBO_ENGINES["patchright-lvp"] = launch_patchright_lvp

# --------------------------------------------------------------------------
# 6) Kayıt + CLI
# --------------------------------------------------------------------------
# --------------------------------------------------------------------------
# 5b) Motor: patchright-god (TUR-6 — GOD MODE yığını)
#     ICD→lavapipe + fakegpu KATMANI (Intel personası) + SwiftShader SHIMİ
#     + WebGPU dawn bayrakları + v5 zayıf persona JS.
# --------------------------------------------------------------------------

# Dawn bayrakları: WebGPU yüzeyini canlandır (gpuBench SKIPPED iken bile
# navigator.gpu EXPOSED olur; iphey'in P regex'i swiftshader'ı görürse
# no_gpu der — camoufox da SKIPPED'la 7/7 aldığı için bu katman kozmetik+
# tutarlılık). Asıl iş katmanda: ANGLE/WebGL zinciri artık SADE Intel.
GOD_DAWN_FLAGS = [
    "--ignore-gpu-blocklist",           # chrome://gpu: "WebGPU disabled via
                                        # blocklist" (software only) ÖLDÜRÜR
    "--enable-unsafe-webgpu",
    "--enable-features=Vulkan",
    "--use-angle=vulkan",
    "--disable-vulkan-surface",
    "--disable-gpu-sandbox",
    # dawn'ın KENDİ adapter blocklist'i --ignore-gpu-blocklist'i TANIMAZ
    # (kanıt: tigerabrodi.blog 2025 ölçümü):
    "--enable-dawn-features=allow_unsafe_apis,disable_adapter_blocklist",
    "--disable-dawn-features=disallow_unsafe_apis",
]

# XDG keşif yolu: fakegpu implicit layer json'u burada aranır
LAYER_XDG = os.path.join(LVP_DIR, "..", "vulkan", "xdg")
LAYER_SO = os.path.join(HERE, "native", "fakegpu_layer.so")
SHIM_SO = os.path.join(HERE, "native", "fakegpu_vk.so")     # v4 (çift arayüz)
CHROME_LIB_DIR = None  # kuruluşta doldurulur


def layer_install():
    """fakegpu implicit layer json'unu XDG yoluna kur (FAKEGPU_LAYER=1 kapılı)."""
    os.makedirs(os.path.join(LAYER_XDG, "vulkan", "implicit_layer.d"),
                exist_ok=True)
    p = os.path.join(LAYER_XDG, "vulkan", "implicit_layer.d", "fakegpu.json")
    with open(p, "w") as f:
        f.write(json.dumps({
            "file_format_version": "1.2.0",
            "layer": {
                "name": "VK_LAYER_fakegpu",
                "type": "GLOBAL",
                "library_path": LAYER_SO,
                "api_version": "1.3.0",
                "implementation_version": "3",
                "description": "Intel HD 400 persona layer (GOD MODE)",
                "enable_environment": {"FAKEGPU_LAYER": "1"},
                "disable_environment": {"FAKEGPU_LAYER_DISABLE": "1"},
            }}, indent=4))
    return p


def shim_install():
    """Chrome dizininde libvk_swiftshader.so → v4 shim (gerçek → _real).
    Chrome GPU süreci bu kütüphaneyi DOĞRUDAN 'Vulkan kütüphanesi' gibi
    kullanır (vkGetInstanceProcAddr arayüzü!) — shim her iki arayüzü de
    sunar (v4). vendorID/deviceID SwiftShader kalır (Chrome bunları birebir
    doğrular — bisect kanıtı), deviceName/apiVersion/maxTex/deviceType
    Intel'e döner; readback pertürbasyonu shim'de devrede."""
    if not os.path.exists(SHIM_SO):
        return 0
    n = 0
    for d in _icd_dirs():
        real = os.path.join(d, "libvk_swiftshader_real.so")
        cur = os.path.join(d, "libvk_swiftshader.so")
        if not os.path.exists(cur):
            continue
        # gerçek kütüphaneyi bir kez yedekle (shim değilse)
        if not os.path.exists(real):
            with open(cur, "rb") as f:
                head = f.read(64)
            if b"vk_icdGetInstanceProcAddr" in head and \
               os.path.getsize(cur) > 1000000:
                # gerçek (shim ~22KB, gerçek ~4MB)
                shutil.copy2(cur, real)
            elif os.path.getsize(cur) > 1000000:
                shutil.copy2(cur, real)
        if os.path.exists(real):
            shutil.copy2(SHIM_SO, cur)
            n += 1
    return n


def shim_restore():
    """libvk_swiftshader.so'yu gerçek kütüphaneye geri koy."""
    n = 0
    for d in _icd_dirs():
        real = os.path.join(d, "libvk_swiftshader_real.so")
        cur = os.path.join(d, "libvk_swiftshader.so")
        if os.path.exists(real):
            shutil.copy2(real, cur)
            os.remove(real)
            n += 1
    return n


def launch_patchright_god(proxy, fp_mode="windows", headed=True,
                         locale=None, tz=None, user_data_dir=None, seed=None):
    """TUR-7 eki: user_data_dir verilirse kalıcı profil (returning device)
    ile launch_persistent_context; seed verilirse profil başına ayrı
    readback tohumu (her ajan parmak izi farklı)."""
    from patchright.sync_api import sync_playwright
    from cdp_sidecar import Sidecar, free_debug_port
    icd_swap(on=True)                    # json → lavapipe (katman üstte)
    layer_install()                      # XDG implicit layer json
    shim_install()                       # libvk_swiftshader.so → v4 shim
    chrome_bin, major = sb._chrome_binary()
    if not chrome_bin:
        sb.die("Chrome binary yok → stealth_browser.py setup")
    fp = weak_fp(major)
    if seed is not None:                 # profil başına tohum (profile_zoo)
        fp["noise_seed"] = seed
    ip_loc, ip_cc = sc.locale_for_ip(proxy) if proxy else (None, None)
    loc = locale or ip_loc or fp["locale"]
    if tz is None:
        tz = tz_for_proxy(proxy) or fp["timezone"]
    w, h = fp["screen_w"], fp["screen_h"]
    # TUR-7 geometri düzeltmesi: fpscan 'outer 1928x1165 > screen 1920x1080'
    # anomalisini öldürür — pencere EKRANIN İÇİNDE kalır (headed Chrome
    # UI'ıyla birlikte), inner ≠ screen olur (gerçek tarayıcı deseni).
    vw, vh = max(w - 16, 1024), max(h - 220, 600)
    xvfb = Xvfb(w, h)
    if sb._pick_headed(headed):
        xvfb.start()
    pw = sync_playwright().start()
    port = free_debug_port()
    args = ["--enable-unsafe-swiftshader",
            f"--remote-debugging-port={port}"] + GOD_DAWN_FLAGS \
        + sc.chrome_guard_args()
    env = {**os.environ, **sc.chrome_guard_env(),
           "FAKEVK_SEED": f"{fp.get('noise_seed', 0x4C565032):08x}",
           # katman: loader-arayüzü (ANGLE/WebGL json yolu) Intel personası
           "FAKEGPU_LAYER": "1",
           "XDG_DATA_HOME": os.path.abspath(LAYER_XDG)}
    if user_data_dir:
        lk = {"headless": not headed, "executable_path": chrome_bin,
              "args": args, "env": env, "user_data_dir": user_data_dir}
        if proxy:
            lk["proxy"] = {"server": proxy}
        ctx = pw.chromium.launch_persistent_context(**lk)
        page = ctx.pages[0] if ctx.pages else ctx.new_page()
        browser = _CtxAsBrowser(ctx)      # .close() → context.close()
    else:
        lk = {"headless": not headed, "executable_path": chrome_bin, "args": args,
              "env": env}
        if proxy:
            lk["proxy"] = {"server": proxy}
        browser = pw.chromium.launch(**lk)
        # TUR-8 SCREENLOCK: screen.* persona monitörü olur (1920x1080),
        # pencere (vw,vh) ekranın içinde kalır → outer(1912x945) <=
        # screen(1920x1080), avail(1040) < height(1080) — fizik tutarlı.
        ctx = browser.new_context(locale=loc, timezone_id=tz,
                                  viewport={"width": vw, "height": vh},
                                  screen={"width": w, "height": h})
        page = ctx.new_page()

    def close():
        try:
            browser.close()
        except Exception:
            pass
        pw.stop()
        xvfb.stop()

    try:
        if not user_data_dir:
            pass                          # ctx yukarıda açıldı
        else:
            # persistent context'te locale/tz CDP ile ayarlanır (aşağıda)
            pass
        page.goto("about:blank#SCGOD", timeout=30000)
        sidecar = Sidecar.attach_by_url(port, "#SCGOD", timeout=25)
        md = sc.ua_metadata(major)
        sidecar.arm(script=stealth_js_v5(fp),
                    user_agent=fp["user_agent"], platform="Win32",
                    accept_language=sc.accept_language_for(loc), timezone=tz,
                    user_agent_metadata=md)
        return sc.UltraSession(page=page, sidecar=sidecar, xvfb=xvfb,
                               closer=close,
                               engine=f"patchright-god/chrome{major}")
    except Exception:
        close()
        raise


class _CtxAsBrowser:
    """launch_persistent_context dönen context'i .close() arayüzüne uyarlar."""

    def __init__(self, ctx):
        self._ctx = ctx

    @property
    def new_context(self):
        raise AttributeError("persistent context zaten var")

    def close(self):
        self._ctx.close()


sc.ALL_ENGINES["patchright-god"] = launch_patchright_god
sc.COMBO_ENGINES["patchright-god"] = launch_patchright_god


# --------------------------------------------------------------------------
# 5c) Motor: nodriver-god (TUR-7 / x3 — kurtarma: 5/7'den 7/7'ye)
#     Tur-4'te nodriver-hard_opera 5/7 idi (sannysoft WebDriver LEAK +
#     iphey). God yığını (lavapipe ICD + fakegpu KATMANI + SwiftShader
#     SHIMİ + dawn bayrakları + v5 zayıf persona) nodriver'a taşınır.
#     nodriver'ın JS yolu: ham CDP init script yerine UZANTI
#     (tur-2 kanıtı: nodriver'da init script kaydı navigasyonlarda ölür).
# --------------------------------------------------------------------------

class NodriverGodSession(sc.NodriverHardSession):
    """nodriver + GOD yığını + v5 zayıf-makine personası."""

    def _arm_tab(self, tab):
        """v5 persona JS + UA/TZ override (NodriverHardSession'ın aynısı,
        tek fark: init script ve uzanti JS'i stealth_js_v5)."""
        if tab is None or id(tab) in self._armed:
            return
        self._armed.add(id(tab))
        cdp = self._cdp
        try:
            self.loop.run_until_complete(tab.send(
                cdp.page.add_script_to_evaluate_on_new_document(
                    source=stealth_js_v5(self._fp), run_immediately=True)))
        except Exception as e:
            sc.log(f"nodriver-god init script hatası: {type(e).__name__}: {e}")
        try:
            md = sc.ua_metadata(self._major)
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
                    accept_language=sc.accept_language_for(loc),
                    platform="Win32", user_agent_metadata=uam)))
        except Exception as e:
            sc.log(f"nodriver-god UA override hatası: {type(e).__name__}: {e}")
        if self._tz:
            try:
                self.loop.run_until_complete(tab.send(
                    cdp.emulation.set_timezone_override(self._tz)))
            except Exception as e:
                sc.log(f"nodriver-god TZ override hatası: {type(e).__name__}: {e}")

    def goto(self, url, settle=5):
        self.tab = self.loop.run_until_complete(self.browser.get(url))
        self._arm_tab(self.tab)
        self.loop.run_until_complete(self.tab.sleep(settle))
        try:
            armed = self.loop.run_until_complete(
                self.tab.evaluate("!!window.__SC2__ || !!window.__SC5__"))
            if not armed:
                self.loop.run_until_complete(self.tab.send(
                    self._cdp.page.add_script_to_evaluate_on_new_document(
                        source=stealth_js_v5(self._fp), run_immediately=True)))
                self.loop.run_until_complete(self.tab.sleep(1))
        except Exception:
            pass


def launch_nodriver_god(proxy, fp_mode="windows", headed=True,
                        locale=None, tz=None):
    import nodriver
    from cdp_sidecar import free_debug_port          # noqa: F401 (port uyumlu)
    icd_swap(on=True)                    # json → lavapipe (katman üstte)
    layer_install()                      # XDG implicit layer json
    shim_install()                       # libvk_swiftshader.so → v4 shim
    chrome_bin, major = sb._chrome_binary()
    if not chrome_bin:
        sb.die("Chrome binary yok → stealth_browser.py setup")
    fp = weak_fp(major)
    # uzantı: v5 personasıyla (nodriver'da güvenilir yol uzantıdır)
    ext_dir = None
    try:
        import stealth_ext
        ext_dir = stealth_ext.build_extension(ext_js=stealth_js_v5(fp))
    except Exception as e:
        sc.log(f"uzantı üretilemedi: {e}")
    ip_loc, ip_cc = sc.locale_for_ip(proxy) if proxy else (None, None)
    loc = locale or ip_loc or fp["locale"]
    if tz is None:
        tz = tz_for_proxy(proxy) or fp["timezone"]
    guard = sc.chrome_guard_env()
    saved_env = {k: os.environ.get(k) for k in guard}
    for k, v in guard.items():
        os.environ[k] = v
    # GOD yığını env'i (nodriver çocuk süreçlere os.environ miras bırakır)
    os.environ["FAKEGPU_LAYER"] = "1"
    os.environ["XDG_DATA_HOME"] = os.path.abspath(LAYER_XDG)
    os.environ["FAKEVK_SEED"] = f"{fp.get('noise_seed', 0x4C565032):08x}"
    xvfb = Xvfb()
    if sb._pick_headed(headed):
        xvfb.start()
    bargs = ["--enable-unsafe-swiftshader"] + GOD_DAWN_FLAGS \
        + sc.chrome_guard_args()
    # TUR-7 geometri: pencere Xvfb ekranının İÇİNDE (nodriver Xvfb 1280x720)
    bargs += ["--window-size=1264,640"]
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
    sess = NodriverGodSession(loop, browser, xvfb=xvfb, fp=fp, major=major,
                              locale=loc, tz=tz)

    orig_close = sess.close

    def close_god(*a, **kw):
        try:
            orig_close(*a, **kw)
        finally:
            for k, v in saved_env.items():
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v
    try:
        sess.close = close_god
    except Exception:
        pass
    return sess


sc.ALL_ENGINES["nodriver-god"] = launch_nodriver_god
sc.COMBO_ENGINES["nodriver-god"] = launch_nodriver_god


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return
    cmd = sys.argv[1]
    if cmd == "icd":
        if "--swap" in sys.argv:
            print(f"{icd_swap(True)} ICD lavapipe'a takıldı")
        elif "--restore" in sys.argv:
            print(f"{icd_swap(False)} ICD SwiftShader'a döndü")
        else:
            for d, mode in icd_status():
                print(f"  [{mode:11s}] {d}")
            print(f"lavapipe: {LVP_SO} "
                  f"({'VAR' if os.path.exists(LVP_SO) else 'YOK'})")
    elif cmd == "layer":
        if "--uninstall" in sys.argv:
            p = os.path.join(LAYER_XDG, "vulkan", "implicit_layer.d",
                             "fakegpu.json")
            os.path.exists(p) and os.remove(p)
            print("katman json kaldırıldı")
        else:
            print("katman json →", layer_install())
    elif cmd == "shim":
        if "--restore" in sys.argv:
            print(f"{shim_restore()} kurulumda gerçek SwiftShader geri kondu")
        else:
            print(f"{shim_install()} kurulumda v4 shim takıldı")
    elif cmd == "check":
        proxy = None
        if "--proxy" in sys.argv:
            proxy = sys.argv[sys.argv.index("--proxy") + 1]
        res = sc.run_check("patchright-lvp", proxy)
        ok = sum(1 for v in res.values() if v.get("ok") is True)
        print(f"\npatchright-lvp: {ok}/7")
    else:
        print(__doc__)


if __name__ == "__main__":
    main()
