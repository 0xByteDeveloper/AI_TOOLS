#!/usr/bin/env python3
# -*- coding: utf-8 -*-
r"""
whale_probe.py — iphey'in whale dedektörünü (mv.js deobfuscate) birebir
kopyalayıp motorlarda çalıştırır: HANGİ sinyal sızıyor?

Deobfuscate edilmiş mv.js'den (2026-12-08):
  a5: window anahtar taraması — puppeteer_X/X çiftleri + tüm window
      fonksiyonlarının toString'inde 'callPuppeteer'/'callBinding(bindingName'
  a6: console.context('mv').debug(new ProbeError) — Error getter/stack yığını
      + Object.getOwnPropertyNames(window) =~ /^(cdc_|\$cdc_|\$wdc_|__webdriver|
      __selenium|__fxdriver|__driver_|_Selenium|callPhantom|_phantom|__nightmare|
      domAutomation|__playwright|__pw|__puppeteer)/
"""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import stealth_combo as sc          # noqa: E402
import lvp_persona                  # noqa: E402  (patchright-lvp kaydı)

WHALE_JS = """
async () => {
  const out = {};
  // ---- 1) iphey a5: window fonksiyon toString taraması
  try {
    const ts = Function.prototype.toString;
    const desc = (n) => { try { const d = Object.getOwnPropertyDescriptor(window, n);
      return d && typeof d.value === 'function' ? d.value : undefined; } catch { return; } };
    const s = (f) => { try { return ts.call(f); } catch { return ''; } };
    let pf = null, wf = null;
    for (const n of Object.getOwnPropertyNames(window)) {
      try {
        const f = desc(n);
        if (typeof f !== 'function' || f.length || Object.prototype.hasOwnProperty.call(f, 'prototype')) continue;
        const str = s(f);
        if (str.includes('callPuppeteer')) pf = n;
        if (str.includes('callBinding(bindingName')) wf = n;
      } catch {}
    }
    out.ts_puppeteer = pf; out.ts_callBinding = wf;
  } catch (e) { out.ts_err = String(e); }

  // ---- 2) iphey a6: window anahtar marker taraması
  try {
    const re = /^(cdc_|\\$cdc_|\\$wdc_|__webdriver|__selenium|__fxdriver|__driver_|_Selenium|callPhantom|_phantom|__nightmare|domAutomation|__playwright|__pw|__puppeteer)/;
    out.marker_keys = Object.getOwnPropertyNames(window).filter(n => re.test(n));
  } catch (e) { out.mk_err = String(e); }

  // ---- 3) puppeteer_X/X çift taraması
  try {
    const names = Object.getOwnPropertyNames(window);
    const pairs = [];
    for (const n of names) {
      if (!n.startsWith('puppeteer_')) continue;
      const base = n.slice(10);
      if (names.includes(base)) pairs.push([n, base]);
    }
    out.puppeteer_pairs = pairs;
  } catch (e) { out.pp_err = String(e); }

  // ---- 4) console.context Error yığını sondası
  try {
    let probeCount = 0;
    if (typeof console.context === 'function') {
      class ProbeError extends Error { get name() { probeCount += 1; return 'ProbeError'; } }
      const ctx = console.context.call(console, 'mv');
      ctx.debug(new ProbeError('mv'));
      out.console_probe_count = probeCount;
    } else out.console_context = 'yok';
  } catch (e) { out.cc_err = String(e); }

  // ---- 5) toString zinciri kendisi native mi?
  out.fpts = Function.prototype.toString.toString();
  try {
    out.fpts_call = Function.prototype.toString.call.call.name;
  } catch (e) {}
  // ---- 6) descriptor şekilleri (navigator.webdriver klasik)
  try {
    const d = Object.getOwnPropertyDescriptor(Navigator.prototype, 'webdriver');
    out.webdriver_desc = d ? {get: typeof d.get, configurable: d.configurable,
                              enumerable: d.enumerable} : 'yok';
    out.webdriver = navigator.webdriver;
  } catch (e) { out.wd_err = String(e); }
  // ---- 7) temiz iframe diff (pristine window)
  try {
    const f = document.createElement('iframe');
    f.style.display = 'none';
    document.body.appendChild(f);
    await new Promise(r => setTimeout(r, 60));
    const iw = f.contentWindow;
    out.iframe_diff = [];
    for (const k of ['hardwareConcurrency', 'platform', 'deviceMemory', 'userAgent']) {
      try { out.iframe_diff.push(k + ':' + String(iw.navigator[k] === navigator[k])); } catch {}
    }
    try {
      const ialias = iw.navigator.webdriver;
      out.iframe_diff.push('webdriver:' + String(ialias === navigator.webdriver));
    } catch {}
    out.iframe_keys = (Object.getOwnPropertyNames(iw).length ===
                       Object.getOwnPropertyNames(window).length);
    f.remove();
  } catch (e) { out.if_err = String(e); }
  return out;
}
"""


def probe_engine(engine, vpn):
    proxy = sc.VPNS.get(vpn, vpn) if vpn else None
    eng = sc.resolve_engine(engine)
    sess = eng(proxy, "windows")
    try:
        page = sess.page
        page.goto("about:blank#whale", timeout=30000)
        r = page.evaluate(WHALE_JS)
        return r
    finally:
        sess.close()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--engine", default="patchright-lvp")
    ap.add_argument("--vpn", default="opera")
    args = ap.parse_args()
    print(json.dumps(probe_engine(args.engine, args.vpn),
                     indent=1, ensure_ascii=False))


if __name__ == "__main__":
    main()
