#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""webrtc_flag_test.py — Chrome 158'de WebRTC leak bayrakları işe yarıyor mu?

Test: her bayrak kombinasyonuyla Chrome aç, iphey'in STUN sunucusuna ICE
candidate topla, gerçek IP sızıyor mu bak (beklenen: boş candidate listesi
veya proxy IP'si; KÖTÜ: 47.57.x.x Alibaba).
"""
import subprocess, time, json, sys, os
sys.path.insert(0, "/home/z/my-project/AI_TOOLS/Browser_Stealth")
import stealth_browser as sb

STUN = "stun:95.217.213.32:3478"   # iphey'in kullandığı STUN
JS = """
(async () => {
  const pc = new RTCPeerConnection({iceServers: [{urls: %s}]});
  const cands = [];
  pc.createDataChannel('x');
  pc.onicecandidate = e => { if (e.candidate) cands.push(e.candidate.candidate); };
  await pc.createOffer().then(o => pc.setLocalDescription(o));
  await new Promise(r => setTimeout(r, 4000));
  pc.close();
  return JSON.stringify(cands);
})()
"""

FLAG_SETS = {
    "kontrol (baysız)": [],
    "disable_non_proxied_udp": ["--force-webrtc-ip-handling-policy=disable_non_proxied_udp"],
    "default_public_interface_only": ["--force-webrtc-ip-handling-policy=default_public_interface_only"],
    "disable-webrtc": ["--disable-webrtc"],
}

from playwright.sync_api import sync_playwright

proxy = "socks5://127.0.0.1:1080"
for name, extra in FLAG_SETS.items():
    xvfb = sb.Xvfb(1920, 1080)
    xvfb.start()
    pw = sync_playwright().start()
    args = ["--enable-unsafe-swiftshader"] + extra
    try:
        b = pw.chromium.launch(headless=False, executable_path=sb._chrome_binary()[0],
                               args=args, proxy={"server": proxy})
        pg = b.new_page()
        pg.goto("about:blank")
        cands = pg.evaluate(JS % json.dumps(STUN))
        ips = [c for c in json.loads(cands) if "typ srflx" in c or "typ relay" in c]
        has_real = any("47." in c for c in cands)
        print(f"{name:32s} -> {len(json.loads(cands))} candidate, gerçek IP sızıntısı: {has_real}")
        for c in json.loads(cands)[:6]:
            print("   ", c[:110])
        b.close()
    except Exception as e:
        print(f"{name:32s} -> HATA {type(e).__name__}: {str(e)[:100]}")
    finally:
        pw.stop()
        xvfb.stop()
