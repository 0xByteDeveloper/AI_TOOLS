#!/usr/bin/env python3
"""test_fakegpu.py — Chrome --use-angle=gl + LD_PRELOAD fakegpu.so kanıtı.

Soru: Chrome'un WebGL'i sistem Mesa'ya (llvmpipe) gider mi ve fakegpu
hook'ları UNMASKED_RENDERER'e düşer mi?
"""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import stealth_browser as sb
from stealth_browser import Xvfb
from playwright.sync_api import sync_playwright

USE_ANGLE = sys.argv[1] if len(sys.argv) > 1 else "gl"
SO = os.path.join(os.path.dirname(os.path.abspath(__file__)), "native", "fakegpu.so")

xvfb = Xvfb(1366, 768)
xvfb.start()
pw = sync_playwright().start()
chrome_bin, major = sb._chrome_binary()
print(f"Chrome {major} → {chrome_bin} | use-angle={USE_ANGLE}")
env = {**os.environ,
       "LD_PRELOAD": SO,
       "FAKEGPU_LOG": "1",
       "FAKEGPU_SEED": "abcd1234"}
try:
    browser = pw.chromium.launch(
        headless=False, executable_path=chrome_bin,
        args=[f"--use-angle={USE_ANGLE}", "--no-sandbox",
              "--enable-unsafe-swiftshader"],
        env=env)
    page = browser.new_page()
    page.goto("about:blank")
    info = page.evaluate("""() => {
        const c = document.createElement('canvas');
        const gl = c.getContext('webgl2') || c.getContext('webgl');
        if (!gl) return {err: 'no webgl'};
        const dbg = gl.getExtension('WEBGL_debug_renderer_info');
        return {
            vendor: dbg ? gl.getParameter(dbg.UNMASKED_VENDOR_WEBGL)
                        : gl.getParameter(gl.VENDOR),
            renderer: dbg ? gl.getParameter(dbg.UNMASKED_RENDERER_WEBGL)
                          : gl.getParameter(gl.RENDERER),
            version: gl.getParameter(gl.VERSION),
            maxTex: gl.getParameter(gl.MAX_TEXTURE_SIZE),
            stencil: gl.getParameter(gl.STENCIL_BITS),
        };
    }""")
    print("WebGL:", info)
    # readback pertürbasyon kanıtı: aynı canvas iki kez okunmalı
    h = page.evaluate("""() => {
        const c = document.createElement('canvas'); c.width=64; c.height=64;
        const gl = c.getContext('webgl');
        gl.clearColor(0.5, 0.25, 0.75, 1.0); gl.clear(gl.COLOR_BUFFER_BIT);
        return c.toDataURL().length;
    }""")
    print("canvas readback uzunluğu:", h)
finally:
    try: browser.close()
    except Exception: pass
    pw.stop(); xvfb.stop()
