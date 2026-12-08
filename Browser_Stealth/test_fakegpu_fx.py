#!/usr/bin/env python3
"""test_fakegpu_fx.py — Firefox + fakegpu.so: native GL seviyesinde GPU sahteciliği.

Firefox Linux'ta WebGL'i SİSTEM libGL'iyle (Mesa) çalıştırır (Chrome gibi
dahili ANGLE/Vulkan-SwiftShader KULLANMAZ) → LD_PRELOAD fakegpu.so
WebGL kimliğini VE readback imzasını ÇEKİRDEK seviyesinde değiştirir.
"""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import browser_zoo as bz

SO = os.path.join(os.path.dirname(os.path.abspath(__file__)), "native", "fakegpu.so")

os.environ["LD_PRELOAD"] = SO
os.environ["FAKEGPU_LOG"] = "1"
os.environ["FAKEGPU_SEED"] = "abcd1234"
os.environ["LIBGL_ALWAYS_SOFTWARE"] = "1"

# Firefox'u fakegpu env'iyle başlat (zoo motoru env'i miras alır)
sess = bz.launch_firefox_vanilla(None)  # proxy yok — hızlı kimlik testi
try:
    sess.goto("about:blank", settle=1)
    info = sess.driver.execute_script("""
        var c = document.createElement('canvas');
        var gl = c.getContext('webgl');
        if (!gl) return {err: 'no-webgl'};
        var dbg = gl.getExtension('WEBGL_debug_renderer_info');
        var h1 = null;
        try {
            gl.clearColor(0.5, 0.25, 0.75, 1.0);
            gl.clear(gl.COLOR_BUFFER_BIT);
            h1 = c.toDataURL().length;
        } catch (e) { h1 = 'err'; }
        return {
            renderer: dbg ? gl.getParameter(dbg.UNMASKED_RENDERER_WEBGL)
                          : gl.getParameter(gl.RENDERER),
            vendor: dbg ? gl.getParameter(dbg.UNMASKED_VENDOR_WEBGL) : 'n/a',
            version: gl.getParameter(gl.VERSION),
            maxTex: gl.getParameter(gl.MAX_TEXTURE_SIZE),
            dataURL_len: h1
        };
    """)
    print("Firefox WebGL:", info)
finally:
    sess.close()
