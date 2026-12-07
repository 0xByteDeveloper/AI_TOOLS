#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
god_probe.py — TUR-6 GOD MODE kanıt sondası.

fakegpu KATMANI (implicit Vulkan layer) + lavapipe ICD + WebGPU dawn
bayrakları altında Chrome'ta ölçer:
  1. navigator.gpu var mı (WebGPU açıldı mı)
  2. requestAdapter → adapter.info (vendor/architecture/description)
     → iphey P regex'ine (swiftshader|llvmpipe|lavapipe|softpipe|
       basic render|software) takılır mı?
  3. WebGL UNMASKED_RENDERER (ANGLE artık ne diyor)
  4. mini fma gpuBench (iphey'in WGSL çekirdeği) → ms + tflops
     → HD 400 sınıfıyla tutarlı mı?
"""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import stealth_combo as sc          # noqa: E402
import lvp_persona                  # noqa: E402
from stealth_browser import Xvfb, _chrome_binary  # noqa: E402

XDG = "/home/z/.browser-stealth/zoo/vulkan/xdg"

PROBE = r"""
async () => {
  const out = {};
  // WebGPU
  if (!navigator.gpu) return { hasGPU: false, webgl: out.gl };
  const P = /swiftshader|llvmpipe|lavapipe|softpipe|basic render|software/i;
  try {
    const ad = await navigator.gpu.requestAdapter({powerPreference: "high-performance"});
    if (!ad) { out.adapter = null; }
    else {
      const i = ad.info || {};
      out.adapter = { fallback: !!ad.isFallbackAdapter,
                      vendor: i.vendor, arch: i.architecture,
                      desc: i.description, device: i.device,
                      P_match: P.test([i.vendor, i.architecture, i.description].join(' ')) };
      // mini gpuBench (iphey'in fma WGSL çekirdeği)
      const dev = await ad.requestDevice();
      const CODE = (it) => `
        @group(0) @binding(0) var<storage, read_write> out: array<f32>;
        @compute @workgroup_size(256)
        fn main(@builtin(global_invocation_id) id: vec3<u32>) {
          var a = f32(id.x) * 1e-6 + 1.0; var b = 0.999; var c = 1.001;
          for (var i = 0u; i < ${it}u; i = i + 1u) {
            a = fma(a, b, c); b = fma(b, c, a * 1e-7); c = fma(c, a, b * 1e-7);
          }
          out[id.x] = a + b + c;
        }`;
      let groups = 256, ms = null, t0;
      for (let k = 0; k < 6 && groups <= 65535; k++) {
        t0 = performance.now();
        const mod = dev.createShaderModule({code: CODE(8192)});
        const pipe = dev.createComputePipeline({layout: "auto",
          compute: {module: mod, entryPoint: "main"}});
        const buf = dev.createBuffer({size: groups * 256 * 4,
          usage: 0x80 | 0x8});
        const bind = dev.createBindGroup({layout: pipe.getBindGroupLayout(0),
          entries: [{binding: 0, resource: {buffer: buf}}]});
        const enc = dev.createCommandEncoder();
        const pass = enc.beginComputePass();
        pass.setPipeline(pipe); pass.setBindGroup(0, bind);
        pass.dispatchWorkgroups(groups); pass.end();
        dev.queue.submit([enc.finish()]);
        await dev.queue.onSubmittedWorkDone();
        ms = performance.now() - t0;
        out.bench = { groups, ms: Number(ms.toFixed(2)),
                      tflops: Number((groups * 256 * 8192 * 8 / ms / 1e9).toFixed(2)) };
        if (ms > 25) break;
        groups = Math.min(65535, groups * 4);
      }
    }
  } catch (e) { out.wgpu_err = String(e); }
  return out;
}
"""

WEBGL_JS = """
() => {
  const c = document.createElement('canvas');
  const g = c.getContext('webgl2') || c.getContext('webgl');
  if (!g) return null;
  const e = g.getExtension('WEBGL_debug_renderer_info');
  return { renderer: e ? g.getParameter(e.UNMASKED_RENDERER_WEBGL)
                       : g.getParameter(g.RENDERER),
           vendor: e ? g.getParameter(e.UNMASKED_VENDOR_WEBGL) : g.getParameter(g.VENDOR),
           maxTex: g.getParameter(g.MAX_TEXTURE_SIZE),
           maxComp: g.getParameter(g.MAX_COMPUTE... 0) };
}
"""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--no-layer", action="store_true")
    ap.add_argument("--no-dawn-flags", action="store_true")
    args = ap.parse_args()

    lvp_persona.icd_swap(True)
    xvfb = Xvfb(); xvfb.start()
    from patchright.sync_api import sync_playwright
    pw = sync_playwright().start()
    bin_, major = _chrome_binary()
    DAWN = [] if args.no_dawn_flags else [
        "--ignore-gpu-blocklist", "--enable-unsafe-webgpu",
        "--enable-features=Vulkan", "--use-angle=vulkan",
        "--disable-vulkan-surface", "--disable-gpu-sandbox",
        "--enable-dawn-features=allow_unsafe_apis,disable_adapter_blocklist",
        "--disable-dawn-features=disallow_unsafe_apis"]
    env = {**os.environ, "FAKEVK_SEED": "2337411893"}
    if not args.no_layer:
        env["XDG_DATA_HOME"] = XDG
        env["FAKEGPU_LAYER"] = "1"
    try:
        b = pw.chromium.launch(headless=False, executable_path=bin_,
                               args=["--enable-unsafe-swiftshader"] + DAWN,
                               env=env)
        pg = b.new_page()
        pg.goto("https://example.com", timeout=25000)
        gl = pg.evaluate("""() => {
          const c=document.createElement('canvas'); const g=c.getContext('webgl2');
          if (!g) return 'webgl2 null';
          const e=g.getExtension('WEBGL_debug_renderer_info');
          return {renderer: e?g.getParameter(e.UNMASKED_RENDERER_WEBGL):null,
                  vendor: e?g.getParameter(e.UNMASKED_VENDOR_WEBGL):null,
                  maxTex: g.getParameter(g.MAX_TEXTURE_SIZE)}; }""")
        print("WebGL:", json.dumps(gl, ensure_ascii=False))
        r = pg.evaluate(PROBE)
        print("WebGPU:", json.dumps(r, indent=1, ensure_ascii=False))
        b.close()
    finally:
        pw.stop(); xvfb.stop()


if __name__ == "__main__":
    main()
