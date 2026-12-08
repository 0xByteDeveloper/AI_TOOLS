#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""test_webrtc_shield.py — WebRTC Shield kanıt testi (tur-5).

Üç yol karşılaştırması (gerçek STUN probe):
  A) korumasız Chrome          → public IP sızar (beklenen: srflx>0)
  B) + webrtc_shield.so (DLL)  → STUN UDP yutulur → srflx=0 (PASS)
  C) + webrtc_shield eklentisi → JS candidate filtresi → srflx=0 (PASS)

ÖNEMLİ KURALLAR (ölçüldü, METHODS.md tur-5):
  * Gerçek Google Chrome (brand build) --load-extension'u REDDEDİYOR
    ("--disable-extensions-except is not allowed in Google Chrome").
  * Chrome 137+ EPHEMERAL profilde uzantı YÜKLEMEZ → eklenti testi
    launch_persistent_context + ignore_default_args=['--disable-extensions']
    ister (playwright default'u --disable-extensions içeriyor!).
  * DLL yolu marka bağımsız çalışır: LD_PRELOAD + --no-sandbox.
"""
import json
import os
import sys
import tempfile
import threading
import http.server
import socketserver

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import stealth_browser as sb
from stealth_browser import Xvfb
from playwright.sync_api import sync_playwright

HERE = os.path.dirname(os.path.abspath(__file__))
SO = os.path.join(HERE, "native", "webrtc_shield.so")
EXT = os.path.join(HERE, "native", "webrtc_shield_ext")

PROBE = """async () => {
  const pc = new RTCPeerConnection({iceServers: [
      {urls: 'stun:stun.l.google.com:19302'},
      {urls: 'stun:stun.cloudflare.com:3478'}]});
  pc.createDataChannel('x');
  const cands = [];
  pc.onicecandidate = (e) => { if (e.candidate) cands.push(e.candidate.candidate); };
  await pc.setLocalDescription(await pc.createOffer());
  for (let i = 0; i < 25 && cands.length < 6; i++)
    await new Promise(r => setTimeout(r, 200));
  const srflx = cands.filter(c => c.includes(' typ srflx'));
  const relay = cands.filter(c => c.includes(' typ relay'));
  const host = cands.filter(c => c.includes(' typ host'));
  return {toplam: cands.length, srflx: srflx.length, relay: relay.length,
          host: host.length,
          ornek: (srflx[0] || host[0] || '').slice(0, 60)};
}"""


class _Page(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        self.send_response(200)
        self.send_header("Content-Type", "text/html")
        self.end_headers()
        self.wfile.write(b"<html><body>webrtc shield probe</body></html>")

    def log_message(self, *a):
        pass


def _serve(port):
    class _Srv(socketserver.TCPServer):
        allow_reuse_address = True
    srv = _Srv(("127.0.0.1", port), _Page)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    return srv


def probe_a():
    """A) korumasız: gerçek sızıntıyı göster."""
    srv = _serve(0)
    xvfb = Xvfb(1366, 768)
    xvfb.start()
    pw = sync_playwright().start()
    try:
        b = pw.chromium.launch(headless=False,
                               executable_path=sb._chrome_binary()[0],
                               args=["--enable-unsafe-swiftshader"])
        p = b.new_page()
        p.goto("http://127.0.0.1:%d/" % srv.server_address[1])
        r = p.evaluate(PROBE)
        b.close()
        return r
    finally:
        pw.stop(); xvfb.stop(); srv.shutdown()


def probe_dll():
    """B) LD_PRELOAD DLL: STUN UDP çekirdek seviyede yutulur."""
    srv = _serve(0)
    xvfb = Xvfb(1366, 768)
    xvfb.start()
    pw = sync_playwright().start()
    try:
        b = pw.chromium.launch(headless=False,
                               executable_path=sb._chrome_binary()[0],
                               args=["--enable-unsafe-swiftshader",
                                     "--no-sandbox"],
                               env={**os.environ, "LD_PRELOAD": SO,
                                    "WEBSHIELD_LOG": "1"})
        p = b.new_page()
        p.goto("http://127.0.0.1:%d/" % srv.server_address[1])
        r = p.evaluate(PROBE)
        b.close()
        return r
    finally:
        pw.stop(); xvfb.stop(); srv.shutdown()


def probe_ext():
    """C) eklenti: MV3 + persistent context (Chrome 137+ kuralı).

    NOT: gerçek Google Chrome (brand build) --load-extension'u REDDEDİYOR
    → eklenti testi playwright'in KENDİ chromium build'i ile yapılır
    (brand değil → uzantı bayrakları geçerli). Gerçek Chrome'da eklenti
    için: profil-seeding / enterprise policy / kullanıcı kurulumu gerekir
    (METHODS.md §15)."""
    srv = _serve(0)
    xvfb = Xvfb(1366, 768)
    xvfb.start()
    pw = sync_playwright().start()
    udd = tempfile.mkdtemp(prefix="ws_shield_")
    try:
        ctx = pw.chromium.launch_persistent_context(
            udd, headless=False,
            args=["--disable-extensions-except=" + EXT,
                  "--load-extension=" + EXT],
            ignore_default_args=["--disable-extensions"])
        p = ctx.pages[0] if ctx.pages else ctx.new_page()
        p.goto("http://127.0.0.1:%d/" % srv.server_address[1])
        p.wait_for_timeout(800)
        r = p.evaluate(PROBE)
        ctx.close()
        return r
    finally:
        pw.stop(); xvfb.stop(); srv.shutdown()


def main():
    a = probe_a()
    print(f"[A korumasız          ] {json.dumps(a)}")
    b = probe_dll()
    print(f"[B + webrtc_shield.so ] {json.dumps(b)}")
    c = probe_ext()
    print(f"[C + eklenti          ] {json.dumps(c)}")
    ok_b = b.get("srflx", 1) == 0 and b.get("relay", 1) == 0
    ok_c = c.get("srflx", 1) == 0 and c.get("relay", 1) == 0
    print(f"\nSONUÇ: DLL srflx/relay=0: {'PASS' if ok_b else 'FAIL'} | "
          f"eklenti srflx/relay=0: {'PASS' if ok_c else 'FAIL'}")
    return 0 if (ok_b and ok_c) else 1


if __name__ == "__main__":
    sys.exit(main())
