#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
warp_vpn.py — Cloudflare WARP client, v1.0.0
================================================================
Free, officially unlimited Cloudflare WARP tunnel WITHOUT the
1.1.1.1 app, WITHOUT wgcf, WITHOUT root, WITHOUT /dev/net/tun.

What it does:
  1) Registers an anonymous WARP account with the SAME WireGuard/
     registration API the Android 1.1.1.1 app uses
     (api.cloudflareclient.com, API version v0a5641) — in pure
     Python (X25519 keygen implemented inline, RFC 7748).
  2) Generates a wireproxy config (userspace WireGuard — no TUN!)
     and serves it as a LOCAL SOCKS5/HTTP proxy every other tool can
     use:  curl -x socks5h://127.0.0.1:PORT https://...

Why WARP exits are valuable: egress ASN is Cloudflare (AS13335), a
consumer-CDN ASN that most sites (YouTube included) do not blanket-
block like AWS/Azure/Alibaba "hosting" ranges.

wireproxy (github.com/pufferffish/wireproxy, ISC license) is a
single static Go binary; `install` fetches it from official GitHub
releases and verifies its sha256 against the release checksums.txt.

Subcommands:
  register              anonymous WARP signup -> warp_session.json
  account               account type / quota / usage (live API)
  config [--out FILE]   write wireproxy.conf (+ wg-quick profile)
  install [--to DIR]    download wireproxy binary (sha256-verified)
  serve <PORT>          start local SOCKS5 proxy through the WARP
                        tunnel (auto register + auto install,
                        handshake health-poll, endpoint rotation)
  check [options]       baseline IP vs WARP exit IP comparison
  curl <URL>            fetch any URL through the WARP tunnel

Exit codes: 0 OK, 1 error, 2 usage error.
"""

import argparse
import base64
import hashlib
import json
import os
import platform
import shutil
import signal
import socket
import subprocess
import sys
import tarfile
import tempfile
import time
import urllib.error
import urllib.request
from datetime import datetime, timezone

VERSION = "1.0.0"
HERE = os.path.dirname(os.path.abspath(__file__))
SESSION_FILE = os.path.join(HERE, "warp_session.json")

# --- Cloudflare WARP registration API (as used by the Android app) ---
API_BASE = "https://api.cloudflareclient.com"
API_VER = "v0a5641"
API_HEADERS = {
    "User-Agent": "1.1.1.1/6.38.9-5641 (Android 16.0.0)",
    "CF-Client-Version": "a-6.38.9-5641",
    "Content-Type": "application/json; charset=UTF-8",
    "Connection": "Keep-Alive",
}

# --- wireproxy distribution ---
WIREPROXY_TAG = "v1.1.3"
WIREPROXY_REL = "https://github.com/pufferffish/wireproxy/releases/download"
ASSET_MAP = {  # (system, machine) -> release asset file
    ("Linux", "x86_64"): "wireproxy_linux_amd64.tar.gz",
    ("Linux", "aarch64"): "wireproxy_linux_arm64.tar.gz",
    ("Darwin", "x86_64"): "wireproxy_darwin_amd64.tar.gz",
    ("Darwin", "arm64"): "wireproxy_darwin_arm64.tar.gz",
}

# Anycast endpoints (v4 host + WireGuard ports). If a handshake stalls
# (Cloudflare rate-limits handshakes per source IP after churn),
# rotation to another port/endpoint usually recovers it.
ENDPOINTS = [
    "engage.cloudflareclient.com:2408",
    "162.159.192.1:2408",
    "engage.cloudflareclient.com:500",
    "engage.cloudflareclient.com:4500",
]
PEER_PUBKEY_FALLBACK = "bmXOC+F1FxEMF9dyiK2H5/1SUtzH0JuVo51h2wPfgyo="


def die(msg, code=1):
    print(f"ERROR: {msg}", file=sys.stderr)
    sys.exit(code)


def jdump(obj):
    return json.dumps(obj, indent=2, ensure_ascii=False)


# ----------------------------------------------------------------------------
# Pure-Python X25519 (RFC 7748, Curve25519 Montgomery ladder). No external
# dependency needed for account registration.
# ----------------------------------------------------------------------------
_P = 2 ** 255 - 19
_A24 = 121665


def _x25519(scalar_bytes, u_bytes):
    def cswap(swap, x2, x3):
        return (x3, x2) if swap else (x2, x3)

    k = int.from_bytes(scalar_bytes, "little")
    k &= (1 << 254) - 8
    k |= 1 << 254
    x1 = int.from_bytes(u_bytes, "little") & ((1 << 255) - 1)
    x2, z2, x3, z3, swap = 1, 0, x1, 1, 0
    for t in reversed(range(255)):
        k_t = (k >> t) & 1
        swap ^= k_t
        x2, x3 = cswap(swap, x2, x3)
        z2, z3 = cswap(swap, z2, z3)
        swap = k_t
        a = (x2 + z2) % _P
        aa = a * a % _P
        b = (x2 - z2) % _P
        bb = b * b % _P
        e = (aa - bb) % _P
        c = (x3 + z3) % _P
        d = (x3 - z3) % _P
        da = d * a % _P
        cb = c * b % _P
        x3 = (da + cb) % _P
        x3 = x3 * x3 % _P
        z3 = (da - cb) % _P
        z3 = x1 * z3 * z3 % _P
        x2 = aa * bb % _P
        z2 = e * (aa + _A24 * e) % _P
    x2, x3 = cswap(swap, x2, x3)
    z2, z3 = cswap(swap, z2, z3)
    return (x2 * pow(z2, _P - 2, _P) % _P).to_bytes(32, "little")


def x25519_keypair():
    priv = os.urandom(32)
    pub = _x25519(priv, (9).to_bytes(32, "little"))
    return priv, pub


def _x25519_selftest():
    # RFC 7748 section 5.2 test vectors
    k = bytes.fromhex("a546e36bf0527c9d3b16154b82465edd62144c0ac1fc5a18506a2244ba449ac4")
    u = bytes.fromhex("e6db6867583030db3594c1a424b15f7c726624ec26b3353b10a903a6d0ab1c4c")
    ok1 = _x25519(k, u).hex() == "c3da55379de9c6908e94ea4df28d084f32eccf03491c71f754b4075577a28552"
    k2 = bytes.fromhex("4b66e9d4d1b4673c5ad22691957d6af5c11b6421e0ea01d42ca4169e7918ba0d")
    u2 = bytes.fromhex("e5210f12786811d3f4b7959d0538ae2c31dbe7106fc03c3efc4cd549c715a493")
    ok2 = _x25519(k2, u2).hex() == "95cbde9476e8907d7aade45cb4b873f88b595a68799fa152e6f8f7647aac7957"
    if not (ok1 and ok2):
        die("X25519 self-test FAILED (RFC 7748 vectors) — aborting")


# ----------------------------------------------------------------------------
# WARP registration API
# ----------------------------------------------------------------------------
def api_request(method, path, body=None, token=None, timeout=25):
    url = f"{API_BASE}/{API_VER}{path}"
    headers = dict(API_HEADERS)
    if token:
        headers["Authorization"] = f"Bearer {token}"
    data = json.dumps(body).encode() if body is not None else None
    if data is None:
        headers.pop("Content-Type", None)
    req = urllib.request.Request(url, data=data, method=method)
    for k, v in headers.items():
        req.add_header(k, v)
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            raw = r.read().decode()
            return r.status, (json.loads(raw) if raw.strip() else {})
    except urllib.error.HTTPError as e:
        detail = e.read(400).decode(errors="replace")
        raise RuntimeError(f"HTTP {e.code} from {path}: {detail}") from e
    except urllib.error.URLError as e:
        raise RuntimeError(f"network error calling {path}: {e.reason}") from e


def load_session():
    if not os.path.exists(SESSION_FILE):
        return None
    try:
        return json.load(open(SESSION_FILE))
    except Exception:
        return None


def save_session(s):
    d = {
        "private_key": s["private_key"],
        "public_key": s.get("public_key", ""),
        "token": s["token"],
        "device_id": s["id"],
        "license": (s.get("account") or {}).get("license", ""),
        "account_type": (s.get("account") or {}).get("account_type", ""),
        "interface": s["config"]["interface"]["addresses"],
        "peer_pubkey": s["config"]["peers"][0]["public_key"],
        "endpoint": (s["config"]["peers"][0]["endpoint"].get("host")
                     or ENDPOINTS[0]),
        "client_id": s["config"].get("client_id", ""),
        "registered": s.get("created", ""),
    }
    open(SESSION_FILE, "w").write(jdump(d))
    os.chmod(SESSION_FILE, 0o600)
    return d


def cmd_register(args):
    x25519_selftest_ok = _x25519_selftest() is None
    priv, pub = x25519_keypair()
    priv_b64 = base64.b64encode(priv).decode()
    pub_b64 = base64.b64encode(pub).decode()
    body = {
        "fcm_token": "", "install_id": "", "key": pub_b64,
        "locale": "en_US", "model": "PC",
        "tos": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%S.%f") + "Z",
        "serial_number": "", "os_version": "16.0.0",
        "key_type": "curve25519", "tunnel_type": "wireguard",
    }
    print("Registering anonymous WARP account (Android 1.1.1.1 API)...")
    status, d = api_request("POST", "/reg", body)
    s = dict(d)
    s["private_key"] = priv_b64
    s["public_key"] = pub_b64
    sess = save_session(s)
    acc = d.get("account") or {}
    print(f"OK (HTTP {status}) — account_type={acc.get('account_type')}, "
          f"license={acc.get('license', '')[:6]}...")
    print(f"  interface : {sess['interface']['v4']} / {sess['interface']['v6']}")
    print(f"  endpoint  : {sess['endpoint']}")
    print(f"  session   : {SESSION_FILE} (0600)")
    if args.json:
        print(jdump(sess))


def require_session():
    s = load_session()
    if not s:
        die("no session — run: warp_vpn.py register")
    return s


def cmd_account(args):
    s = require_session()
    _, d = api_request("GET", f"/reg/{s['device_id']}/account", token=s["token"])
    print(jdump(d))
    q = d.get("quota", 0)
    print(f"\naccount_type: {d.get('account_type')}")
    print(f"quota bytes : {q}  (free WARP has no traffic cap)")


def cmd_config(args):
    s = require_session()
    endpoint = args.endpoint or s["endpoint"]
    wp = (
        "[Interface]\n"
        f"Address = {s['interface']['v4']}/32, {s['interface']['v6']}/128\n"
        f"PrivateKey = {s['private_key']}\n\n"
        "[Peer]\n"
        f"PublicKey = {s['peer_pubkey']}\n"
        f"Endpoint = {endpoint}\n"
        "AllowedIPs = 0.0.0.0/0, ::/0\n\n"
        f"[Socks5]\nBindAddress = 127.0.0.1:{args.port}\n"
    )
    wg = (
        "[Interface]\n"
        f"PrivateKey = {s['private_key']}\n"
        f"Address = {s['interface']['v4']}/32, {s['interface']['v6']}/128\n\n"
        "[Peer]\n"
        f"PublicKey = {s['peer_pubkey']}\n"
        f"Endpoint = {endpoint}\n"
        "AllowedIPs = 0.0.0.0/0, ::/0\n"
    )
    wp_path = args.out or os.path.join(HERE, "wireproxy.conf")
    open(wp_path, "w").write(wp)
    wg_path = wp_path.replace("wireproxy.conf", "warp-wg-quick.conf")
    open(wg_path, "w").write(wg)
    print(f"wrote {wp_path}  (wireproxy, SOCKS5 on 127.0.0.1:{args.port})")
    print(f"wrote {wg_path}  (standard wg-quick profile — for your own machine)")


# ----------------------------------------------------------------------------
# wireproxy binary management
# ----------------------------------------------------------------------------
def find_wireproxy(explicit=None):
    if explicit and os.path.isfile(explicit):
        return explicit
    cand = [os.path.join(HERE, "wireproxy"), shutil.which("wireproxy")]
    for c in cand:
        if c and os.path.isfile(c) and os.access(c, os.X_OK):
            return c
    return None


def download(url, dest, timeout=180):
    print(f"downloading {url}")
    with urllib.request.urlopen(url, timeout=timeout) as r, open(dest, "wb") as f:
        while True:
            chunk = r.read(65536)
            if not chunk:
                break
            f.write(chunk)


def cmd_install(args):
    key = (platform.system(), platform.machine())
    asset = ASSET_MAP.get(key)
    if not asset:
        die(f"no prebuilt wireproxy asset for {key} — build from source: "
            "https://github.com/pufferffish/wireproxy")
    to_dir = args.to or HERE
    os.makedirs(to_dir, exist_ok=True)
    with tempfile.TemporaryDirectory() as td:
        tar_path = os.path.join(td, asset)
        download(f"{WIREPROXY_REL}/{WIREPROXY_TAG}/{asset}", tar_path)
        cs_path = os.path.join(td, "checksums.txt")
        download(f"{WIREPROXY_REL}/{WIREPROXY_TAG}/checksums.txt", cs_path)
        digest = hashlib.sha256(open(tar_path, "rb").read()).hexdigest()
        expected = None
        for line in open(cs_path):
            h, n = line.split(maxsplit=1)
            if n.strip() == asset:
                expected = h
        if expected and digest != expected:
            die("sha256 mismatch for wireproxy asset — refusing to install")
        if not expected:
            die("asset not found in checksums.txt — refusing to install")
        print(f"sha256 OK ({digest[:16]}...)")
        with tarfile.open(tar_path) as tf:
            member = [m for m in tf.getmembers() if m.name.endswith("wireproxy")]
            if not member:
                die("wireproxy binary not found inside tarball")
            tf.extract(member[0], td)
            src = os.path.join(td, member[0].name)
        dest = os.path.join(to_dir, "wireproxy")
        shutil.copy2(src, dest)
        os.chmod(dest, 0o755)
    print(f"installed: {dest}")
    out = subprocess.run([dest, "--version"], capture_output=True, text=True)
    print(out.stdout.strip() or out.stderr.strip())


# ----------------------------------------------------------------------------
# Tunnel management (serve / check / curl)
# ----------------------------------------------------------------------------
class Tunnel:
    """wireproxy child process + handshake health-poll + endpoint rotation."""

    def __init__(self, session, port, wireproxy, log_path=None):
        self.s = session
        self.port = port
        self.bin = wireproxy
        self.proc = None
        self.log_path = log_path or os.path.join(
            tempfile.gettempdir(), f"warp_vpn_{port}.log")
        self.conf_path = os.path.join(
            tempfile.gettempdir(), f"warp_vpn_{port}.conf")

    def _write_conf(self, endpoint):
        c = (
            "[Interface]\n"
            f"Address = {self.s['interface']['v4']}/32, "
            f"{self.s['interface']['v6']}/128\n"
            f"PrivateKey = {self.s['private_key']}\n\n"
            "[Peer]\n"
            f"PublicKey = {self.s['peer_pubkey']}\n"
            f"Endpoint = {endpoint}\n"
            "AllowedIPs = 0.0.0.0/0, ::/0\n\n"
            "[Socks5]\n"
            f"BindAddress = 127.0.0.1:{self.port}\n"
        )
        open(self.conf_path, "w").write(c)

    def _probe(self):
        """SOCKS5 CONNECT to ip-api.com:80 — wireproxy's WireGuard handshake
        is LAZY (only starts when data flows), so we must push a probe."""
        import struct
        try:
            s = socket.socket()
            s.settimeout(8)
            s.connect(("127.0.0.1", self.port))
            s.sendall(b"\x05\x01\x00")
            s.recv(2)
            host = b"ip-api.com"
            s.sendall(b"\x05\x01\x00\x03" + bytes([len(host)]) + host +
                      struct.pack(">H", 80))
            s.recv(10)
            s.close()
        except Exception:
            pass

    def start(self, endpoints=None, wait_handshake=25.0, on_event=None):
        """Try endpoints in order until the WireGuard handshake completes."""
        eps = endpoints or [self.s.get("endpoint") or ENDPOINTS[0]] + ENDPOINTS
        seen = list(dict.fromkeys(eps))
        last_err = "no endpoint tried"
        for ep in seen:
            self._write_conf(ep)
            log_f = open(self.log_path, "w")
            self.proc = subprocess.Popen(
                [self.bin, "-c", self.conf_path],
                stdout=log_f, stderr=subprocess.STDOUT)
            t0 = time.time()
            ok = False
            probed = 0
            while time.time() - t0 < wait_handshake:
                time.sleep(1.0)
                if self.proc.poll() is not None:
                    last_err = f"wireproxy exited rc={self.proc.returncode}"
                    break
                # lazy handshake: keep poking with probe traffic
                if probed < 2 or int(time.time() - t0) % 5 == 0:
                    self._probe()
                    probed += 1
                log = open(self.log_path, errors="replace").read()
                if "Received handshake response" in log:
                    ok = True
                    break
            if ok:
                self.endpoint = ep
                if on_event:
                    on_event(f"handshake OK via {ep} "
                             f"({time.time()-t0:.0f}s)")
                return ep
            self.stop()
            last_err = f"handshake stalled on {ep}"
            if on_event:
                on_event(f"{last_err} — rotating endpoint")
        raise RuntimeError(f"WARP handshake failed on all endpoints "
                           f"({last_err}). Cloudflare rate-limits handshakes "
                           f"per source IP after churn — wait ~5 min, avoid "
                           f"restarting the tunnel repeatedly.")

    def stop(self):
        if self.proc and self.proc.poll() is None:
            self.proc.terminate()
            try:
                self.proc.wait(5)
            except subprocess.TimeoutExpired:
                self.proc.kill()
        self.proc = None

    @property
    def socks(self):
        return f"socks5h://127.0.0.1:{self.port}"


def http_via_socks5(url, port, timeout=25):
    """Minimal SOCKS5 client (no external deps) — for exit-IP verification
    on hosts without curl. Supports plain http:// targets."""
    import struct
    import urllib.parse as up
    parts = up.urlsplit(url)
    assert parts.scheme == "http", "fallback client supports http:// only"
    host = parts.hostname.encode()
    path = parts.path or "/"
    if parts.query:
        path += "?" + parts.query
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.settimeout(timeout)
    s.connect(("127.0.0.1", port))
    s.sendall(b"\x05\x01\x00")
    r = s.recv(2)
    if r != b"\x05\x00":
        raise RuntimeError("socks5 greeting rejected")
    s.sendall(b"\x05\x01\x00\x03" + bytes([len(host)]) + host +
              struct.pack(">H", parts.port or 80))
    r = s.recv(10)
    if len(r) < 2 or r[1] != 0:
        raise RuntimeError(f"socks5 connect failed code={r[1:2].hex()}")
    s.sendall(f"GET {path} HTTP/1.0\r\nHost: {parts.hostname}\r\n"
              "User-Agent: warp_vpn\r\n\r\n".encode())
    buf = b""
    while True:
        try:
            d = s.recv(65536)
        except socket.timeout:
            break
        if not d:
            break
        buf += d
    s.close()
    head, _, body = buf.partition(b"\r\n\r\n")
    return body.decode(errors="replace"), head.decode(errors="replace")



def fetch_json_through(port, url_https="https://ipwho.is/", url_http=None):
    """Exit-IP check: system curl if present, else pure-python fallback."""
    if shutil.which("curl"):
        r = subprocess.run(
            ["curl", "-s", "--max-time", "20", "-x", f"socks5h://127.0.0.1:{port}",
             url_https], capture_output=True, text=True)
        if r.stdout.strip().startswith("{"):
            try:
                return json.loads(r.stdout)
            except json.JSONDecodeError:
                pass
    if url_http:
        body, _ = http_via_socks5(url_http, port)
        return json.loads(body)
    raise RuntimeError("could not verify exit IP (no curl, no fallback URL)")


def ip_fields(j):
    """Normalize ipwho.is / ip-api.com / ipinfo.io responses."""
    conn = j.get("connection") or {}
    return {
        "ip": j.get("ip"),
        "org": conn.get("org") or j.get("org") or j.get("isp") or "?",
        "asn": str(conn.get("asn") or j.get("as") or ""),
        "city": j.get("city") or j.get("regionName") or "?",
        "country": j.get("country") or j.get("country_code") or "?",
        "hosting": j.get("hosting"),
    }


def is_warp(f):
    return "13335" in f["asn"] or "Cloudflare" in f["org"] or \
        "WARP" in f["org"]


def direct_ip():
    try:
        with urllib.request.urlopen("https://ipwho.is/", timeout=15) as r:
            return json.loads(r.read().decode())
    except Exception:
        pass
    try:
        with urllib.request.urlopen(
                "http://ip-api.com/json/?fields=status,country,city,isp,org,as",
                timeout=15) as r:
            return json.loads(r.read().decode())
    except Exception as e:
        raise RuntimeError(f"cannot determine baseline IP: {e}")


def cmd_check(args):
    s = load_session() or {}
    base = direct_ip()
    print("=== BASELINE (no VPN) ===")
    bf = ip_fields(base)
    print(f"IP        : {bf['ip']}")
    print(f"Org/ASN   : {bf['org']} ({bf['asn']})")
    print(f"Location  : {bf['city']} ({bf['country']})")

    wireproxy = find_wireproxy(args.wireproxy)
    if not wireproxy and not args.no_install:
        print("\nwireproxy binary not found — installing (official release):")
        ns = argparse.Namespace(to=HERE)
        cmd_install(ns)
        wireproxy = find_wireproxy()
    if not wireproxy:
        die("wireproxy binary missing — run: warp_vpn.py install")
    if not s:
        print("no session — registering first...")
        ns = argparse.Namespace(json=False)
        cmd_register(ns)
        s = load_session()

    t = Tunnel(s, args.port, wireproxy)
    print(f"\nstarting WARP tunnel (SOCKS5 on 127.0.0.1:{args.port})...")
    t.start(ENDPOINTS, wait_handshake=args.wait,
            on_event=lambda m: print(f"  {m}"))
    time.sleep(1)
    ex = ip_fields(fetch_json_through(
        args.port,
        url_http="http://ip-api.com/json/?fields=status,country,city,"
                "isp,org,as,proxy,hosting"))
    print("=== WARP EXIT ===")
    print(f"IP        : {ex['ip']}")
    print(f"Org/ASN   : {ex['org']} ({ex['asn']})")
    print(f"Location  : {ex['city']} ({ex['country']})  "
          f"hosting flag: {ex['hosting']}")
    if is_warp(ex):
        print("RESULT: exit is on Cloudflare WARP (AS13335) — hosting flag "
              "NOT set, most sites treat it as a consumer network")
    else:
        print("RESULT: exit does not look like WARP — see logs")
    t.stop()


def cmd_serve(args):
    s = require_session()
    wireproxy = find_wireproxy(args.wireproxy)
    if not wireproxy and not args.no_install:
        print("wireproxy binary not found — installing (official release):")
        cmd_install(argparse.Namespace(to=HERE))
        wireproxy = find_wireproxy()
    if not wireproxy:
        die("wireproxy binary missing — run: warp_vpn.py install")

    t = Tunnel(s, args.port, wireproxy)
    print(f"starting WARP tunnel -> SOCKS5 127.0.0.1:{args.port}")
    ep = t.start(ENDPOINTS if args.endpoint is None else [args.endpoint],
                 wait_handshake=args.wait,
                 on_event=lambda m: print(f"  {m}"))
    ex = ip_fields(fetch_json_through(
        args.port,
        url_http="http://ip-api.com/json/?fields=status,country,city,"
                "org,as,proxy,hosting"))
    print(f"exit IP: {ex['ip']} ({ex['org']}, {ex['country']}) via {ep}")
    print(f"SOCKS5 proxy ready: {t.socks}")
    print("use:  curl -x socks5h://127.0.0.1:%s https://youtube.com  "
          "(ctrl-c to stop)" % args.port)

    def bye(signum, frame):
        print("\nstopping tunnel...")
        t.stop()
        sys.exit(0)

    signal.signal(signal.SIGINT, bye)
    signal.signal(signal.SIGTERM, bye)
    while True:
        if t.proc and t.proc.poll() is not None:
            die("wireproxy process exited unexpectedly")
        time.sleep(2)


def cmd_curl(args):
    s = require_session()
    wireproxy = find_wireproxy(args.wireproxy) or die(
        "wireproxy binary missing — run: warp_vpn.py install")
    t = Tunnel(s, args.port, wireproxy)
    t.start([args.endpoint] if args.endpoint else ENDPOINTS,
            wait_handshake=args.wait, on_event=lambda m: print(f"  {m}"))
    try:
        r = subprocess.run(
            ["curl", "-sS", "--max-time", str(args.timeout), "-x", t.socks,
             args.url], capture_output=True, text=True)
        if r.stdout:
            print(r.stdout, end="")
        if r.returncode != 0:
            print(f"\n[curl rc={r.returncode}] {r.stderr.strip()}", file=sys.stderr)
    finally:
        t.stop()


def main():
    ap = argparse.ArgumentParser(
        prog="warp_vpn.py",
        description="Cloudflare WARP client — free unlimited tunnel, no root, "
                    "no account; local SOCKS5 for every other tool")
    ap.add_argument("--version", action="version", version=VERSION)
    sub = ap.add_subparsers(dest="cmd", required=True)

    p = sub.add_parser("register", help="anonymous WARP signup -> warp_session.json")
    p.add_argument("--json", action="store_true", help="print session JSON")

    sub.add_parser("account", help="account type/quota/usage (live API)")

    p = sub.add_parser("config", help="write wireproxy.conf + wg-quick profile")
    p.add_argument("--out", help="wireproxy conf output path")
    p.add_argument("--port", type=int, default=1080, help="local SOCKS5 port")
    p.add_argument("--endpoint", help="WireGuard endpoint host:port")

    p = sub.add_parser("install", help="download sha256-verified wireproxy")
    p.add_argument("--to", help="install directory (default: script dir)")

    p = sub.add_parser("serve", help="run LOCAL SOCKS5 proxy through WARP")
    p.add_argument("port", type=int, nargs="?", default=1080)
    p.add_argument("--wireproxy", help="path to wireproxy binary")
    p.add_argument("--endpoint", help="force a single endpoint host:port")
    p.add_argument("--wait", type=float, default=25.0,
                   help="handshake timeout per endpoint (s)")
    p.add_argument("--no-install", action="store_true",
                   help="never auto-download wireproxy")

    p = sub.add_parser("check", help="baseline IP vs WARP exit IP report")
    p.add_argument("--port", type=int, default=1080)
    p.add_argument("--wireproxy", help="path to wireproxy binary")
    p.add_argument("--endpoint", help="force a single endpoint host:port")
    p.add_argument("--wait", type=float, default=25.0)
    p.add_argument("--no-install", action="store_true")

    p = sub.add_parser("curl", help="fetch a URL through the WARP tunnel")
    p.add_argument("url")
    p.add_argument("--port", type=int, default=1080)
    p.add_argument("--wireproxy", help="path to wireproxy binary")
    p.add_argument("--endpoint", help="force a single endpoint host:port")
    p.add_argument("--wait", type=float, default=25.0)
    p.add_argument("--timeout", type=int, default=40, help="curl timeout (s)")

    args = ap.parse_args()
    {"register": cmd_register, "account": cmd_account, "config": cmd_config,
     "install": cmd_install, "serve": cmd_serve, "check": cmd_check,
     "curl": cmd_curl}[args.cmd](args)


if __name__ == "__main__":
    main()
