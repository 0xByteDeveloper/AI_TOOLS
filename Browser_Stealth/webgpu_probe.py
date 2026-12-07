#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
webgpu_probe.py — gpuBench SKIPPED gizeminin canlı çözümü (tur-6 GOD MODE)

Hipotez: iphey gpuBench'i WebGPU (navigator.gpu) ile koşuyor; bizde
requestAdapter null/fallback döndüğü için "no_gpu" → SKIPPED.
Bu sonda:
  1. navigator.gpu var mı?
  2. requestAdapter({powerPreference:"high-performance"}) ne diyor?
  3. adapter.info (vendor/architecture/description) = ?  → P regex'e takılır mı?
  4. hangi flag kombinasyonu adapter'i canlandırır?
  5. canlanırsa mini fma benchmark → ms + tflops ölç (HD 400 ile tutarlı mı?)
Kullanım:
  python3 webgpu_probe.py [--flags "--enable-features=Vulkan,..."]
"""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import stealth_combo as sc          # noqa: E402
import lvp_persona                  # noqa: E402  (icd_swap, kayıtlar)
from stealth_browser import Xvfb, _chrome_binary  # noqa: E402

PROBE_JS = """
async () => {
  const out = {hasGPU: !!navigator.gpu};
  if (!navigator.gpu) return out;
  try {
    const ad = await navigator.gpu.requestAdapter({powerPreference: "high-performance"});
    if (!ad) { out.adapter = null; return out; }
    out.isFallback = !!ad.isFallbackAdapter;
    const info = ad.info || {};
    out.info = {vendor: info.vendor, architecture: info.architecture,
               device: info.device, description: info.description};
    // mini gpuBench (iphey'in fma çekirdeği): groups ölçekle, ms ölç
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
    let groups = 256, ms = null;
    for (let i = 0; i < 6 && groups <= 65535; i++) {
      const t0 = performance.now();
      const mod = dev.createShaderModule({code: CODE(8192)});
      const pipe = dev.createComputePipeline({layout: "auto", compute: {module: mod, entryPoint: "main"}});
      const buf = dev.createBuffer({size: groups * 256 * 4, usage: 0x80 | 0x8});
      const bind = dev.createBindGroup({layout: pipe.getBindGroupLayout(0),
        entries: [{binding: 0, resource: {buffer: buf}}]});
      const enc = dev.createCommandEncoder();
      const pass = enc.beginComputePass();
      pass.setPipeline(pipe); pass.setBindGroup(0, bind); pass.dispatchWorkgroups(groups);
      pass.end();
      dev.queue.submit([enc.finish()]);
      await dev.queue.onSubmittedWorkDone();
      ms = performance.now() - t0;
      out.groups = groups; out.ms = Number(ms.toFixed(2));
      out.tflops = Number((groups * 256 * 8192 * 8 / ms / 1e9).toFixed(2));
      if (ms > 25) break;
      groups = Math.min(65535, groups * 4);
    }
  } catch (e) { out.err = String(e); }
  return out;
}
"""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--flags", default="",
                    help="ek Chrome bayrakları (virgülle)")
    ap.add_argument("--headless", action="store_true")
    ap.add_argument("--no-icd-swap", action="store_true",
                    help="lavapipe ICD takma (SwiftShader kalır)")
    ap.add_argument("--binary", default=None, help="başka Chrome binary")
    args = ap.parse_args()

    if not args.no_icd_swap:
        n = lvp_persona.icd_swap(True)
        print(f"[probe] ICD lavapipe'a takıldı ({n} kurulum)")
    chrome_bin, major = _chrome_binary()
    if args.binary:
        chrome_bin = args.binary
    print(f"[probe] binary: {chrome_bin} (chrome {major})")

    from patchright.sync_api import sync_playwright
    xvfb = Xvfb()
    if not args.headless:
        xvfb.start()
    pw = sync_playwright().start()
    base = ["--enable-unsafe-swiftshader"] + sc.chrome_guard_args()
    if args.flags:
        base += [f.strip() for f in args.flags.split(",") if f.strip()]
    browser = pw.chromium.launch(headless=args.headless,
                                 executable_path=chrome_bin, args=base)
    try:
        page = browser.new_page()
        page.goto("about:blank", timeout=20000)
        try:
            r = page.evaluate(PROBE_JS)
        except Exception as e:
            r = {"eval_err": str(e)[:300]}
        print(json.dumps(r, indent=1, ensure_ascii=False))
        # WebGL renderer da al (ANGLE aynı ICD'yi kullanıyor mu kanıtı)
        try:
            gl = page.evaluate("""() => {
              const c = document.createElement('canvas');
              const g = c.getContext('webgl2') || c.getContext('webgl');
              if (!g) return null;
              const e = g.getExtension('WEBGL_debug_renderer_info');
              return {renderer: e ? g.getParameter(e.UNMASKED_RENDERER_WEBGL) : g.getParameter(g.RENDERER),
                      vendor: e ? g.getParameter(e.UNMASKED_VENDOR_WEBGL) : g.getParameter(g.VENDOR),
                      maxTex: g.getParameter(g.MAX_TEXTURE_SIZE)};
            }""")
            print("webgl:", json.dumps(gl, ensure_ascii=False))
        except Exception as e:
            print("webgl err:", e)
    finally:
        try:
            browser.close()
        except Exception:
            pass
        pw.stop()
        xvfb.stop()


if __name__ == "__main__":
    main()
