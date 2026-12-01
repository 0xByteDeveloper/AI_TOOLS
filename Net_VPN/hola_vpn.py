#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
hola_vpn.py — Hola VPN (hola.org) free proxy client, v1.0.0
============================================================
Connects to Hola's free "unblocker" network WITHOUT installing Hola —
no client, no extension, no account, no root, no TUN device. Works even
from datacenter IPs that Hola's API blocks directly (via --bootstrap).

REVERSE-ENGINEERED PROTOCOL (verified live 2026-12-01; matches the
open-source hola-proxy client by Snawoot):

  1) POST https://client.hola.org/client_cgi/background_init?uuid=<32hex>
         body: login=1&ver=<extension version>
     -> {"ver":..., "key":<session key>, "country":"<your exit CC>"}
     -> "blocked":true = your IP/ASN is temporarily banned from the API
        (datacenter ASNs: Alibaba, Vultr, ... are banned) -> use --bootstrap
  2) POST https://client.hola.org/client_cgi/zgettunnels
            ?country=<cc>&limit=3&ping_id=<rand>&ext_ver=<ver>
            &browser=chrome&product=cws&uuid=<uuid>
            &session_key=<key>&is_premium=0
     -> {"agent_key": "<proxy password>",
         "ip_list": {"zagentNNN.hola.org": "<ip>", ...},
         "port": {"direct":22222,"peer":22223,"hola":22224,
                  "trial":22225,"trial_peer":22226},
         "vendor": {"zagentNNN.hola.org": "digitalocean", ...}}
     NOTE: rate-limited — a few rapid calls get your exit IP temporarily
     "blocked". Pace calls and cache the result (this tool does both).
  3) CONNECT <zagent ip>:<port>  (outer TLS with NO SNI, cert=*.hola.org)
         Proxy-Authorization: basic base64("user-uuid-<uuid>-is_prem-0"
                                           ":" "<agent_key>")
     -> HTTP/1.1 200 = raw TCP tunnel to any host:port
     peer/trial_peer ports (Hola's P2P residential exits) answer
     "407 Auth Failed suspicious" for free sessions — trial/direct only.

CREDENTIAL-REPUTATION FINDING (live-tested): if the IP that CREATED the
session (bg_init) has a bad reputation (e.g. a shared free proxy), the
zagent rejects the CONNECT with "407 Auth Failed suspicious". Creating
the session through Opera VPN (clean AS205016 exits) makes zagent accept
even DIRECT connections. Hence --bootstrap opera.

SUBCOMMANDS
  init   [--cc us] [-b auto]   full session + tunnel list -> hola_session.json
  countries [-b auto]         supported country list (vpn_countries.json)
  check  [--cc us,nl,de] [-b auto] [--json]
                               baseline IP vs Hola exit IP/country matrix
  curl   <URL> [--cc us] [-b auto]
                               fetch any URL through the Hola tunnel
  serve  [--bind 127.0.0.1:18086] [--cc us] [-b auto]
                               local HTTP proxy -> Hola (browsers, curl, ...)

  --bootstrap / -b: auto (default) | none | opera | http://... | socks5://...
    auto = direct first; if the API says blocked, retry through opera_vpn.py
    (sibling tool — free, unlimited anonymous registrations) if available.

SECURITY NOTES (why endpoint-only, no-client usage is the right call):
  * Hola free clients are P2P: your bandwidth/IP gets resold (Luminati/
    Bright Data heritage). This tool is consumer-only — it never offers
    your IP to the P2P pool.
  * Feb-Mar 2026: Hola's own Windows client/update chain shipped
    cryptomining malware (zagent + BunnyCDN compromise; see
    hola.org/blog "supply chain security notice", 2026-05-18). Not
    installing their client avoids that class of risk entirely.
  * Hola exits are datacenter IPs (Vultr/DO) — fine for geo tests, but
    YouTube etc. may still flag them (see TEST_RESULTS.md).

Exit codes: 0 OK, 1 error, 2 usage.
"""

import argparse
import base64
import json
import os
import random
import re
import secrets
import socket
import ssl
import sys
import threading
import time
import urllib.parse
import urllib.request

try:
    from curl_cffi import requests as creq
    HAVE_CFFI = True
except ImportError:
    HAVE_CFFI = False

VERSION = "1.0.0"
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
SESSION_FILE = os.path.join(SCRIPT_DIR, "hola_session.json")
OPERA_CREDS = os.path.join(SCRIPT_DIR, "opera_creds.json")

CCGI = "https://client.hola.org/client_cgi/"
CCGI_HOST = "client.hola.org"
STORE_ID = "gkojfkhlekighikafcpjkiklfbnlmeio"  # Hola ext: cws product
DEFAULT_EXTVER = "1.263.77"                     # refreshed from CWS if possible
UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/159.0.0.0 Safari/537.36")
TIMEOUT = 25
COPY_BUF = 65536

IP_SITES = [
    ("ipinfo.io", "https://ipinfo.io/json", "ipinfo"),
    ("ip-api.com", "http://ip-api.com/json/?fields=query,country,countryCode,city,isp,org,as,proxy,hosting", "ip-api"),
    ("ipwho.is", "https://ipwho.is/", "ipwho"),
]


def log(msg, quiet=False):
    if not quiet:
        print(msg, file=sys.stderr)


def die(msg, code=1):
    print(f"ERROR: {msg}", file=sys.stderr)
    sys.exit(code)


class HolaError(Exception):
    pass


class HolaBlockedError(HolaError):
    """IP/ASN temporarily banned at the API level."""


class Zagent407Error(HolaError):
    """zagent rejected CONNECT — bad credentials or bad session-IP reputation."""


# --------------------------------------------------------------------------
# transports for the client.hola.org API
# --------------------------------------------------------------------------
def _api_post_plain(path_qs, body, proxies=None):
    """curl_cffi (Chrome TLS) with optional proxy; urllib fallback.
    body=None -> GET (vpn_countries.json is a GET endpoint)."""
    url = f"https://{CCGI_HOST}{path_qs}"
    headers = {"User-Agent": UA}
    if body is not None:
        headers["Content-Type"] = "application/x-www-form-urlencoded"
    if HAVE_CFFI:
        if body is None:
            r = creq.get(url, headers=headers, timeout=TIMEOUT,
                         impersonate="chrome", proxies=proxies)
        else:
            r = creq.post(url, data=body, headers=headers, timeout=TIMEOUT,
                          impersonate="chrome", proxies=proxies)
        if r.status_code != 200:
            raise HolaError(f"background API: HTTP {r.status_code}")
        return r.content
    if proxies:
        raise HolaError("curl_cffi not installed — proxy bootstrap unavailable "
                        "(pip install curl_cffi)")
    req = urllib.request.Request(url, data=body, method="POST" if body is not None else "GET",
                                 headers=headers)
    with urllib.request.urlopen(req, timeout=TIMEOUT) as resp:
        return resp.read()


class OperaTunnel:
    """Raw TCP tunnels through Opera VPN (SurfEasy) — sibling opera_vpn.py."""

    def __init__(self):
        try:
            sys.path.insert(0, SCRIPT_DIR)
            from opera_vpn import OperaVPN
        except ImportError:
            raise HolaError(
                "--bootstrap opera needs opera_vpn.py + opera_creds.json "
                "in the same folder (run: python3 opera_vpn.py register)")
        self.ovp = OperaVPN(quiet=True)
        self.ovp.login()  # re-establish session cookie
        self.geo = "EU"
        self.rotate_count = 0
        self.srv = self.ovp.discover(self.geo)[0]
        self.creds = self.ovp.creds

    def rotate_geo(self):
        """Switch opera exit region (EU -> AM -> AS) for a fresh exit IP."""
        self.rotate_count += 1
        geos = ["EU", "AM", "AS"]
        self.geo = geos[self.rotate_count % len(geos)]
        self.srv = self.ovp.discover(self.geo)[0]

    def open(self, host, port):
        sni = f"{self.geo.lower()}0.sec-tunnel.com"
        raw = socket.create_connection((self.srv["ip"], self.srv["port"]),
                                        timeout=TIMEOUT)
        ctx = ssl.create_default_context()
        tls = ctx.wrap_socket(raw, server_hostname=sni)
        b64 = base64.b64encode(
            f"{self.creds['proxy_user']}:{self.creds['device_password']}"
            .encode()).decode()
        req = (f"CONNECT {host}:{port} HTTP/1.1\r\nHost: {host}:{port}\r\n"
               f"Proxy-Authorization: Basic {b64}\r\n\r\n")
        tls.sendall(req.encode())
        buf = b""
        while b"\r\n\r\n" not in buf:
            chunk = tls.recv(4096)
            if not chunk:
                raise HolaError("opera proxy closed during CONNECT")
            buf += chunk
        if b" 200 " not in buf.split(b"\r\n")[0]:
            raise HolaError(f"opera CONNECT rejected: "
                            f"{buf.split(b'\r\n')[0].decode('utf-8', 'replace')}")
        return tls

    def api_post(self, path_qs, body):
        """POST (GET when body=None) to client.hola.org through the opera
        tunnel (inner TLS via memory BIOs)."""
        sock = self.open(CCGI_HOST, 443)
        hdr = (f"POST {path_qs} HTTP/1.1\r\nHost: {CCGI_HOST}\r\n"
               f"User-Agent: {UA}\r\nAccept: */*\r\n"
               "Accept-Encoding: identity\r\nConnection: close\r\n")
        method = "POST"
        if body is None:
            method = "GET"
            hdr = (f"GET {path_qs} HTTP/1.1\r\nHost: {CCGI_HOST}\r\n"
                   f"User-Agent: {UA}\r\nAccept: */*\r\n"
                   "Accept-Encoding: identity\r\nConnection: close\r\n")
        if body is not None:
            hdr += (f"Content-Type: application/x-www-form-urlencoded\r\n"
                   f"Content-Length: {len(body)}\r\n")
        hdr += "\r\n"
        req = hdr + (body.decode() if body is not None else "")
        resp = _tls_roundtrip_bio(sock, CCGI_HOST, req)
        head, _, rest = resp.partition(b"\r\n\r\n")
        if b" 200 " not in head.split(b"\r\n")[0]:
            raise HolaError(f"API via opera: "
                            f"{head.split(b'\r\n')[0].decode('utf-8', 'replace')}")
        return rest


class ApiTransport:
    """Chooses direct / proxy URL / opera transport for API calls.
    Can escalate when the API reports an IP-level temporary ban."""

    OPERA_GEOS = ["EU", "AM", "AS"]

    def __init__(self, bootstrap="auto", quiet=False):
        self.requested = bootstrap
        self.quiet = quiet
        self.mode = None       # None (direct) | "opera" | URL string
        self.proxies = None
        self.opera = None
        self.candidates = []
        if bootstrap == "none":
            self.candidates = [None]
        elif bootstrap == "opera":
            self.candidates = ["opera"]
        elif bootstrap and bootstrap != "auto":
            self.candidates = [bootstrap, None]
        else:  # auto: direct first, then opera
            self.candidates = [None, "opera"]
        self.idx = -1
        last_err = None
        for i, cand in enumerate(self.candidates):
            try:
                self._select(cand)
                self._probe()
                self.idx = i
                return
            except (HolaBlockedError, HolaError) as e:
                last_err = e
                log(f"[bootstrap] {cand or 'direct'} failed: "
                    f"{str(e)[:140]}", quiet)
        raise HolaError(f"no working transport to {CCGI_HOST}: {last_err}")

    def _select(self, cand):
        if cand is None:
            self.proxies = None
            self.opera = None
        elif cand == "opera":
            self.opera = OperaTunnel()
            self.proxies = None
        else:
            if not HAVE_CFFI:
                raise HolaError("curl_cffi not installed (pip install curl_cffi)")
            p = cand if "://" in cand else f"http://{cand}"
            self.proxies = {"http": p, "https": p}
            self.opera = None

    def _probe(self):
        # NOTE: vpn_countries.json is open even for banned IPs — it only
        # proves the transport itself works, not that bg_init is allowed.
        self.post_api("/client_cgi/vpn_countries.json?browser=chrome", None)

    def post_api(self, path_qs, body):
        """POST (GET when body=None) through the selected transport."""
        if self.opera is not None:
            return self.opera.api_post(path_qs, body)
        return _api_post_plain(path_qs, body, proxies=self.proxies)

    def can_escalate(self):
        if self.mode == "opera" and self.opera is not None:
            return self.opera.rotate_count < len(self.OPERA_GEOS) - 1
        return self.idx + 1 < len(self.candidates)

    def escalate(self, quiet=False):
        """Next best transport after an IP-level temporary ban.
        opera -> rotate geo (EU -> AM -> AS); else next candidate."""
        if self.mode == "opera" and self.opera is not None:
            if self.opera.rotate_count < len(self.OPERA_GEOS) - 1:
                self.opera.rotate_geo()
                log(f"[bootstrap] rotated opera exit -> {self.opera.srv['ip']}",
                    quiet)
                return True
            raise HolaError("opera bootstrap exhausted (all geos rate-limited)")
        for i in range(self.idx + 1, len(self.candidates)):
            cand = self.candidates[i]
            try:
                self._select(cand)
                self._probe()
                self.idx = i
                self.mode = cand
                log(f"[bootstrap] escalated to {self.label}", quiet)
                return True
            except (HolaBlockedError, HolaError) as e:
                log(f"[bootstrap] escalate to {cand or 'direct'} failed: "
                    f"{str(e)[:140]}", quiet)
        raise HolaError("no more bootstrap candidates after IP-level ban")

    @property
    def label(self):
        if self.mode is None:
            return "direct"
        if self.mode == "opera":
            return f"opera:{self.opera.srv['ip']}"
        return str(self.mode)


# --------------------------------------------------------------------------
# Hola protocol steps
# --------------------------------------------------------------------------
def get_extver(quiet=False):
    """Latest Hola extension version from the Chrome Web Store update API."""
    try:
        q = urllib.parse.urlencode({"prodversion": "113.0",
                                    "acceptformat": "crx2,crx3"})
        x = urllib.parse.urlencode({"id": STORE_ID, "uc": ""})
        url = ("https://clients2.google.com/service/update2/crx?"
               f"{q}&x={urllib.parse.quote(x)}")
        req = urllib.request.Request(url, headers={"User-Agent": UA})
        with urllib.request.urlopen(req, timeout=15) as r:
            xml = r.read().decode("utf-8", "replace")
        m = re.search(r'status="ok" version="([0-9][0-9.]*)"', xml)
        if m:
            return m.group(1)
    except Exception as e:
        log(f"[extver] auto-detect failed ({e}); using default", quiet)
    return DEFAULT_EXTVER


def check_blocked(j):
    if j.get("blocked"):
        kind = "PERMANENT" if j.get("permanent") else "temporary"
        raise HolaBlockedError(
            f"client.hola.org says blocked:true ({kind} ban) — your exit "
            f"IP/ASN is banned at the API level. Use --bootstrap opera "
            f"or --bootstrap http://user:pass@host:port")


def bg_init(transport, extver, quiet=False):
    uuid_hex = secrets.token_hex(16)
    body = urllib.parse.urlencode({"login": "1", "ver": extver}).encode()
    raw = transport.post_api(f"/client_cgi/background_init?uuid={uuid_hex}", body)
    j = json.loads(raw)
    check_blocked(j)
    if "key" not in j:
        raise HolaError(f"background_init unexpected reply: {raw[:200]}")
    log(f"[bg_init] OK key={j['key']} exit-country={j.get('country', '?')}",
        quiet)
    return uuid_hex, j["key"], j.get("country", "?")


def zgettunnels(transport, uuid_hex, key, extver, country, limit=3, quiet=False):
    params = {
        "country": country, "limit": str(limit),
        "ping_id": repr(random.random()),
        "ext_ver": extver, "browser": "chrome", "product": "cws",
        "uuid": uuid_hex, "session_key": str(key), "is_premium": "0",
    }
    path = "/client_cgi/zgettunnels?" + urllib.parse.urlencode(params)
    raw = transport.post_api(path, b"")
    t = json.loads(raw)
    check_blocked(t)
    if not t.get("ip_list"):
        raise HolaError(f"zgettunnels: no ip_list: {raw[:200]}")
    log(f"[zgettunnels] {country}: {len(t['ip_list'])} zagents, "
        f"agent_key={t['agent_key'][:10]}...", quiet)
    return t


# --------------------------------------------------------------------------
# zagent tunnel (CONNECT proxy)
# --------------------------------------------------------------------------
def _cert_names(cert):
    sans = [v for typ, v in ((cert or {}).get("subjectAltName") or [])
            if typ in ("DNS", "DNS Name")]
    cns = [v for rdn in (cert or {}).get("subject", ())
           for k, v in rdn if k == "commonName"]
    return sans + cns


def zagent_tls_connect(ip, port, hostname, insecure=False):
    """TCP -> TLS with NO SNI (like the real client), cert checked vs hostname."""
    raw = socket.create_connection((ip, port), timeout=TIMEOUT)
    ctx = ssl.create_default_context()
    if insecure:
        ctx.check_hostname = False
        ctx.verify_mode = ssl.CERT_NONE
        return ctx.wrap_socket(raw)
    ctx.check_hostname = False
    ctx.verify_mode = ssl.CERT_REQUIRED
    tls = ctx.wrap_socket(raw)          # no server_hostname -> no SNI sent
    names = _cert_names(tls.getpeercert())
    if not any(hostname == s or
               (s.startswith("*.") and hostname.endswith(s[1:]))
               for s in names):
        raise HolaError(f"zagent cert mismatch: {hostname} not in {names[:6]}")
    return tls


def zagent_connect(zagent, login, password, t_host, t_port, port_field="trial",
                   insecure=False):
    """Authenticated CONNECT through a Hola zagent -> raw TCP tunnel."""
    auth = "basic " + base64.b64encode(f"{login}:{password}".encode()).decode()
    tls = zagent_tls_connect(zagent["ip"], zagent["port"], zagent["host"],
                             insecure=insecure)
    req = (f"CONNECT {t_host}:{t_port} HTTP/1.1\r\n"
           f"Host: {t_host}:{t_port}\r\n"
           f"Proxy-Authorization: {auth}\r\n\r\n")
    tls.sendall(req.encode())
    buf = b""
    while b"\r\n\r\n" not in buf:
        chunk = tls.recv(4096)
        if not chunk:
            raise HolaError("zagent closed connection during CONNECT")
        buf += chunk
    head = buf.split(b"\r\n")[0].decode("utf-8", "replace")
    if " 200 " not in head:
        extra = buf.decode("utf-8", "replace")[:200]
        if " 407 " in head:
            raise Zagent407Error(
                f"zagent 407: {head} | {extra}")
        raise HolaError(f"zagent CONNECT rejected: {head} | {extra}")
    return tls


def _tls_bio_handshake(sock, host):
    """Inner TLS handshake over a tunnel using memory BIOs."""
    ictx = ssl.create_default_context()
    inb, outb = ssl.MemoryBIO(), ssl.MemoryBIO()
    obj = ictx.wrap_bio(inb, outb, server_hostname=host)
    sock.settimeout(TIMEOUT)
    while True:
        try:
            obj.do_handshake()
            return obj, inb, outb
        except ssl.SSLWantReadError:
            pending = outb.read()
            if pending:
                sock.sendall(pending)
            chunk = sock.recv(65536)
            if not chunk:
                raise HolaError(f"tunnel closed during inner TLS handshake ({host})")
            inb.write(chunk)
        except ssl.SSLWantWriteError:
            pending = outb.read()
            if pending:
                sock.sendall(pending)


def _tls_roundtrip_bio(sock, host, req, idle=12):
    """Inner TLS handshake + full HTTPS roundtrip over a tunnel socket
    via memory BIOs (SSLSocket-in-SSLSocket double-wrap is unreliable)."""
    obj, inb, outb = _tls_bio_handshake(sock, host)
    obj.write(req.encode())
    parts = []
    sock.settimeout(idle)
    while True:
        try:
            data = obj.read(65536)
            if not data:
                break                       # clean TLS close — stop
            parts.append(data)
            pending = outb.read()
            if pending:
                sock.sendall(pending)
        except ssl.SSLWantReadError:
            pending = outb.read()
            if pending:
                sock.sendall(pending)
            try:
                chunk = sock.recv(65536)
            except (socket.timeout, OSError):
                break
            if not chunk:
                break
            inb.write(chunk)
        except (ssl.SSLZeroReturnError, ssl.SSLEOFError):
            break
        except ssl.SSLWantWriteError:
            pending = outb.read()
            if pending:
                sock.sendall(pending)
    try:
        sock.close()
    except OSError:
        pass
    return b"".join(parts)


def _parse_http_response(data):
    head, _, body = data.partition(b"\r\n\r\n")
    lines = head.decode("utf-8", "replace").split("\r\n")
    status_line = lines[0] if lines else ""
    p = status_line.split(" ")
    code = int(p[1]) if len(p) > 1 and p[1].isdigit() else 0
    headers = {}
    for ln in lines[1:]:
        if ":" in ln:
            k, v = ln.split(":", 1)
            headers[k.strip().lower()] = v.strip()
    if headers.get("transfer-encoding", "").lower() == "chunked":
        out = b""
        rest = body
        while True:
            e = rest.find(b"\r\n")
            if e < 0:
                break
            size = int(rest[:e].split(b";")[0] or b"0", 16)
            if size == 0:
                break
            out += rest[e + 2:e + 2 + size]
            rest = rest[e + 2 + size + 2:]
        body = out
    return code, headers, body


def hola_fetch(url, zagent, login, password, insecure=False,
               port_field="trial"):
    """GET any http(s) URL through a Hola zagent tunnel."""
    p = urllib.parse.urlsplit(url if "//" in url else f"https://{url}")
    host = p.hostname
    if not host:
        raise HolaError(f"bad URL: {url}")
    scheme = p.scheme or "https"
    t_port = p.port or (443 if scheme == "https" else 80)
    path = p.path or "/"
    if p.query:
        path += "?" + p.query
    sock = zagent_connect(zagent, login, password, host, t_port,
                          port_field=port_field, insecure=insecure)
    get = (f"GET {path} HTTP/1.1\r\nHost: {host}\r\n"
           f"User-Agent: {UA}\r\nAccept: */*\r\n"
           "Accept-Encoding: identity\r\nConnection: close\r\n\r\n")
    if scheme == "https":
        data = _tls_roundtrip_bio(sock, host, get)
    else:
        sock.sendall(get.encode())
        sock.settimeout(12)
        parts = []
        while True:
            try:
                chunk = sock.recv(65536)
            except (socket.timeout, OSError):
                break
            if not chunk:
                break
            parts.append(chunk)
        data = b"".join(parts)
        try:
            sock.close()
        except OSError:
            pass
    code, headers, body = _parse_http_response(data)
    if code in (301, 302, 303, 307, 308) and headers.get("location"):
        loc = urllib.parse.urljoin(url, headers["location"])
        return hola_fetch(loc, zagent, login, password, insecure, port_field)
    return code, body


# --------------------------------------------------------------------------
# session cache (rate-limit friendly)
# --------------------------------------------------------------------------
def load_session():
    if os.path.exists(SESSION_FILE):
        try:
            with open(SESSION_FILE, encoding="utf-8") as f:
                return json.load(f)
        except (ValueError, OSError):
            return None
    return None


def save_session(sess):
    with open(SESSION_FILE, "w", encoding="utf-8") as f:
        json.dump(sess, f, indent=2)
    os.chmod(SESSION_FILE, 0o600)


def ensure_session(transport, extver, cc, quiet=False, fresh=False):
    """Return a session with tunnels for cc (cached unless fresh).
    Escalates the transport on IP-level temporary bans."""
    sess = None if fresh else load_session()
    if sess and cc in sess.get("tunnels", {}) and not fresh:
        sess["extver"] = extver
        return sess
    if not sess:
        try:
            uuid_hex, key, country = bg_init(transport, extver, quiet)
        except HolaBlockedError:
            if transport.can_escalate():
                transport.escalate(quiet)
                uuid_hex, key, country = bg_init(transport, extver, quiet)
            else:
                raise
        sess = {"uuid": uuid_hex, "key": key, "created": time.time(),
                "extver": extver, "tunnels": {}}
    try:
        t = zgettunnels(transport, sess["uuid"], sess["key"], extver, cc,
                       quiet=quiet)
    except HolaBlockedError:
        if transport.can_escalate():
            transport.escalate(quiet)
            # fresh bg_init through the new transport (new uuid + clean key)
            uuid_hex, key, _ = bg_init(transport, extver, quiet)
            sess["uuid"], sess["key"] = uuid_hex, key
            t = zgettunnels(transport, uuid_hex, key, extver, cc, quiet=quiet)
        else:
            raise
    sess["tunnels"][cc] = t
    sess["login"] = f"user-uuid-{sess['uuid']}-is_prem-0"
    sess["password"] = t["agent_key"]
    save_session(sess)
    return sess


def pick_zagent(tunnels, port_field="trial", index=0, insecure_ok=True):
    """Choose a zagent entry + port from a zgettunnels response."""
    entries = sorted(tunnels.get("ip_list", {}).items())
    if not entries:
        raise HolaError("no zagents in tunnels")
    host, ip = entries[index % len(entries)]
    ports = tunnels.get("port", {})
    port = ports.get(port_field) or ports.get("trial") or ports.get("direct")
    if not port:
        raise HolaError(f"no usable port in {ports}")
    return {"host": host, "ip": ip, "port": port}


# --------------------------------------------------------------------------
# IP info helpers (whatismyip-style verification)
# --------------------------------------------------------------------------
def refresh_session(transport, extver, cc, quiet=False):
    """Force a brand-new bg_init + zgettunnels (after 407s / bad reputation)."""
    return ensure_session(transport, extver, cc, quiet=quiet, fresh=True)


def fetch_with_refresh(transport, extver, cc, url, port_field="trial",
                       insecure=False, quiet=False):
    """hola_fetch + one automatic session refresh on zagent 407."""
    sess = load_session()
    if not sess or cc not in sess.get("tunnels", {}):
        sess = ensure_session(transport, extver, cc, quiet=quiet)
    z = pick_zagent(sess["tunnels"][cc], port_field)
    try:
        return hola_fetch(url, z, sess["login"], sess["password"],
                          insecure, port_field=port_field)
    except Zagent407Error:
        log(f"[407] refreshing session (uuid reputation/rotation) ...", quiet)
        sess = refresh_session(transport, extver, cc, quiet=quiet)
        z = pick_zagent(sess["tunnels"][cc], port_field)
        return hola_fetch(url, z, sess["login"], sess["password"],
                          insecure, port_field=port_field)


def my_ip_direct():
    """Baseline: what the web sees WITHOUT any VPN/proxy."""
    out = {}
    for name, url, _tag in IP_SITES:
        try:
            req = urllib.request.Request(url, headers={"User-Agent": UA})
            with urllib.request.urlopen(req, timeout=12) as r:
                j = json.loads(r.read())
            out[name] = {
                "ip": j.get("ip") or j.get("query"),
                "country": j.get("country") or j.get("country_name"),
                "cc": (j.get("countryCode") or j.get("country_code")
                       or (j.get("country") or "")[:2]),
                "city": j.get("city"),
                "org": j.get("org") or j.get("isp") or j.get("connection", {}).get("org"),
                "proxy": j.get("proxy"), "hosting": j.get("hosting"),
            }
        except Exception as e:
            out[name] = {"error": str(e)[:100]}
    return out


def exit_ip_via(zagent, login, password, insecure=False):
    """What the web sees THROUGH the Hola zagent tunnel."""
    out = {}
    for name, url, _tag in IP_SITES:
        try:
            code, body = hola_fetch(url, zagent, login, password, insecure)
            j = json.loads(body)
            out[name] = {
                "ip": j.get("ip") or j.get("query"),
                "country": j.get("country") or j.get("country_name"),
                "cc": (j.get("countryCode") or j.get("country_code")
                       or (j.get("country") or "")[:2]),
                "city": j.get("city"),
                "org": j.get("org") or j.get("isp"),
                "proxy": j.get("proxy"), "hosting": j.get("hosting"),
            }
        except Exception as e:
            out[name] = {"error": str(e)[:100]}
    return out


# --------------------------------------------------------------------------
# local proxy server (serve mode)
# --------------------------------------------------------------------------
def _splice(a, b):
    try:
        while True:
            data = a.recv(COPY_BUF)
            if not data:
                break
            b.sendall(data)
    except OSError:
        pass
    finally:
        try:
            a.close()
        except OSError:
            pass
        try:
            b.shutdown(socket.SHUT_WR)
        except OSError:
            pass


class ServeConn(threading.Thread):
    def __init__(self, client, state):
        super().__init__(daemon=True)
        self.client = client
        self.state = state

    def run(self):
        try:
            self.client.settimeout(60)
            data = b""
            while b"\r\n" not in data:
                chunk = self.client.recv(65536)
                if not chunk:
                    return
                data += chunk
            line = data.split(b"\r\n")[0].decode("utf-8", "replace")
            parts = line.split()
            if len(parts) < 3:
                self.client.sendall(b"HTTP/1.1 400 Bad Request\r\n\r\n")
                return
            method, target = parts[0].upper(), parts[1]
            if method == "CONNECT":
                host, _, port = target.rpartition(":")
                if not port.isdigit():
                    host, port = target, "443"
                up = None
                for attempt in (1, 2):        # one automatic refresh on 407
                    try:
                        z = self.state["zagent"]
                        up = zagent_connect(z, self.state["login"],
                                            self.state["password"], host,
                                            int(port),
                                            port_field=self.state["port_field"],
                                            insecure=self.state["insecure"])
                        break
                    except Zagent407Error as e:
                        if attempt == 1 and self.state.get("refresh"):
                            with self.state["lock"]:
                                self.state["refresh"]()   # fresh session in-place
                            continue
                        self.client.sendall(
                            (f"HTTP/1.1 502 Bad Gateway (hola: {e})\r\n\r\n"
                             .encode())[:300])
                        return
                    except HolaError as e:
                        self.client.sendall(
                            f"HTTP/1.1 502 Bad Gateway (hola: {e})\r\n\r\n"
                            .encode()[:300])
                        return
                if up is None:
                    return
                self.client.sendall(b"HTTP/1.1 200 Connection established\r\n\r\n")
                t1 = threading.Thread(target=_splice, args=(self.client, up),
                                      daemon=True)
                t2 = threading.Thread(target=_splice, args=(up, self.client),
                                      daemon=True)
                t1.start()
                t2.start()
                t1.join()
                t2.join()
            else:
                # plain HTTP: absolute-URI request through the zagent
                p = urllib.parse.urlsplit(target)
                host = p.hostname or target.split("/")[0]
                port = p.port or 80
                z = self.state["zagent"]
                auth = "basic " + base64.b64encode(
                    f"{self.state['login']}:{self.state['password']}"
                    .encode()).decode()
                tls = zagent_tls_connect(z["ip"], z["port"], z["host"],
                                         insecure=self.state["insecure"])
                req = (f"{method} {target} HTTP/1.1\r\nHost: {host}\r\n"
                       f"Proxy-Authorization: {auth}\r\n"
                       f"User-Agent: {UA}\r\nAccept: */*\r\n"
                       "Accept-Encoding: identity\r\n"
                       "Connection: close\r\n\r\n").encode()
                if b"\r\n\r\n" in data and not data.endswith(b"\r\n\r\n"):
                    req += data.split(b"\r\n\r\n", 1)[1]
                tls.sendall(req)
                tls.settimeout(30)
                parts = []
                while True:
                    try:
                        chunk = tls.recv(65536)
                    except (socket.timeout, OSError):
                        break
                    if not chunk:
                        break
                    parts.append(chunk)
                try:
                    self.client.sendall(b"".join(parts))
                except OSError:
                    pass
                finally:
                    try:
                        tls.close()
                    except OSError:
                        pass
        except OSError:
            pass
        finally:
            try:
                self.client.close()
            except OSError:
                pass


def serve_forever(bind, state):
    host, _, port = bind.rpartition(":")
    host = host or "127.0.0.1"
    srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    srv.bind((host, int(port)))
    srv.listen(64)
    z = state["zagent"]
    print(f"[serve] listening on http://{host}:{port} "
          f"(Hola exit: {z['host']} {z['ip']}:{z['port']}, cc={state['cc']})",
          file=sys.stderr)
    print(f"[serve] use: curl -x http://{host}:{port} https://ipinfo.io/json",
          file=sys.stderr)
    while True:
        client, addr = srv.accept()
        ServeConn(client, state).start()


# --------------------------------------------------------------------------
# commands
# --------------------------------------------------------------------------
def cmd_init(args):
    extver = args.ext_ver or get_extver(args.quiet)
    transport = ApiTransport(args.bootstrap, args.quiet)
    log(f"[transport] {transport.label}", args.quiet)
    sess = ensure_session(transport, extver, args.cc, args.quiet, fresh=True)
    t = sess["tunnels"][args.cc]
    z = pick_zagent(t, args.port_field)
    print(f"uuid        : {sess['uuid']}")
    print(f"login       : {sess['login']}")
    print(f"password    : {sess['password']}")
    print(f"zagents     :")
    for host, ip in sorted(t["ip_list"].items()):
        vendor = t.get("vendor", {}).get(host, "?")
        print(f"  {host:28s} {ip:16s} vendor={vendor}")
    print(f"ports       : {json.dumps(t['port'])}")
    print(f"chosen      : {z['host']} {z['ip']}:{z['port']} "
          f"(field={args.port_field})")
    print(f"session file: {os.path.basename(SESSION_FILE)}")
    if args.json:
        print(json.dumps(sess, indent=2))
    return 0


def cmd_countries(args):
    transport = ApiTransport(args.bootstrap, args.quiet)
    log(f"[transport] {transport.label}", args.quiet)
    raw = transport.post_api("/client_cgi/vpn_countries.json?browser=chrome",
                             None)
    countries = json.loads(raw)
    print(f"{len(countries)} countries: " + ", ".join(countries))
    return 0


def cmd_check(args):
    ccs = [c.strip().lower() for c in args.cc.split(",") if c.strip()]
    if not ccs:
        die("--cc needs at least one country code")
    extver = args.ext_ver or get_extver(args.quiet)
    transport = ApiTransport(args.bootstrap, args.quiet)
    log(f"[transport] {transport.label}", args.quiet)

    baseline = my_ip_direct()
    b = next((v for v in baseline.values() if v.get("ip")), {})
    print(f"\nBASELINE (no VPN, direct): ip={b.get('ip')} "
          f"country={b.get('cc')} city={b.get('city')} org={b.get('org')}")
    results = {}
    print(f"\n{'cc':4s} {'zagent':22s} {'exit IP':16s} {'country':22s} "
          f"{'city':14s} expected  verdict")
    print("-" * 100)
    ok_all = True
    for i, cc in enumerate(ccs):
        if i:
            time.sleep(args.pace)          # let zgettunnels rate-limit breathe
        row_ok = False
        try:
            sess = ensure_session(transport, extver, cc, args.quiet)
            t = sess["tunnels"][cc]
            z = pick_zagent(t, args.port_field)
            exit_info = exit_ip_via(z, sess["login"], sess["password"],
                                    args.insecure)
            e = next((v for v in exit_info.values() if v.get("ip")), {})
            got_cc = (e.get("cc") or "??").upper()
            expected = cc.upper()
            # uk -> gb normalization (hola uses uk, ISO says gb)
            if expected == "GB":
                expected = {"GB", "UK"}
                row_ok = got_cc in expected
            else:
                row_ok = got_cc == expected
            print(f"{cc:4s} {z['host']:22s} {str(e.get('ip')):16s} "
                  f"{str(e.get('country'))[:22]:22s} "
                  f"{str(e.get('city'))[:14]:14s} {cc.upper():8s}  "
                  f"{'MATCH' if row_ok else 'MISMATCH'}")
            results[cc] = {"zagent": z, "exit": exit_info,
                          "match": row_ok}
        except (HolaError, Zagent407Error) as e:
            print(f"{cc:4s} {'ERROR':22s} {str(e)[:80]}")
            results[cc] = {"error": str(e)}
            ok_all = False
    print("-" * 100)
    matched = sum(1 for r in results.values() if r.get("match"))
    print(f"RESULT: {matched}/{len(ccs)} countries verified "
          f"(exit IP country == requested country)")
    if args.json:
        print(json.dumps({"baseline": baseline, "results": results,
                          "matched": matched, "total": len(ccs)},
                         indent=2, default=str))
    return 0 if ok_all and matched == len(ccs) else (0 if matched else 1)


def cmd_curl(args):
    extver = args.ext_ver or get_extver(args.quiet)
    transport = ApiTransport(args.bootstrap, args.quiet)
    log(f"[transport] {transport.label}", args.quiet)
    code, body = fetch_with_refresh(transport, extver, args.cc, args.url,
                                     args.port_field, args.insecure,
                                     args.quiet)
    sys.stdout.write(body.decode("utf-8", "replace"))
    sys.stdout.write("\n")
    sess = load_session()
    z = pick_zagent(sess["tunnels"][args.cc], args.port_field) \
        if sess and args.cc in sess.get("tunnels", {}) else {"host": "?"}
    log(f"\n[curl] HTTP {code} via {z['host']} (cc={args.cc})", args.quiet)
    return 0 if code == 200 else 1


def cmd_serve(args):
    extver = args.ext_ver or get_extver(args.quiet)
    transport = ApiTransport(args.bootstrap, args.quiet)
    log(f"[transport] {transport.label}", args.quiet)
    sess = ensure_session(transport, extver, args.cc, args.quiet)
    t = sess["tunnels"][args.cc]
    z = pick_zagent(t, args.port_field)
    lock = threading.Lock()

    def refresh():
        """In-place session refresh (called on zagent 407)."""
        nonlocal sess, z
        sess = refresh_session(transport, extver, args.cc, args.quiet)
        t2 = sess["tunnels"][args.cc]
        z = pick_zagent(t2, args.port_field)
        state["zagent"] = z
        state["login"] = sess["login"]
        state["password"] = sess["password"]
        print(f"[serve] session refreshed -> {z['host']} {z['ip']}:{z['port']}",
              file=sys.stderr)

    state = {"zagent": z, "login": sess["login"], "password": sess["password"],
             "port_field": args.port_field, "insecure": args.insecure,
             "cc": args.cc, "refresh": refresh, "lock": lock}
    serve_forever(args.bind, state)
    return 0


def main():
    ap = argparse.ArgumentParser(
        description="hola_vpn.py — Hola VPN free proxy client, no install "
                    f"(v{VERSION})",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog=__doc__.split("SUBCOMMANDS")[0].split("REVERSE-ENGINEERED")[0])
    ap.add_argument("--version", action="version", version=VERSION)
    sub = ap.add_subparsers(dest="cmd", required=True)

    def common(p):
        p.add_argument("-b", "--bootstrap", default="auto",
                       help="auto | none | opera | http://[user:pass@]host:port "
                            "| socks5://... (default: auto = direct, then opera)")
        p.add_argument("--ext-ver", default=None,
                       help="Hola extension version (default: auto from "
                            "Chrome Web Store)")
        p.add_argument("--port-field", default="trial",
                       choices=["trial", "direct", "hola"],
                       help="zagent port field (default: trial)")
        p.add_argument("--insecure", action="store_true",
                       help="skip zagent TLS certificate verification")
        p.add_argument("--quiet", action="store_true")

    p = sub.add_parser("init", help="create session + list zagent tunnels")
    common(p)
    p.add_argument("--cc", default="us", help="country code (default: us)")
    p.add_argument("--json", action="store_true")
    p.set_defaults(func=cmd_init)

    p = sub.add_parser("countries", help="list supported countries")
    common(p)
    p.set_defaults(func=cmd_countries)

    p = sub.add_parser("check", help="baseline vs Hola exit IP/country matrix")
    common(p)
    p.add_argument("--cc", default="us,nl,de",
                   help="comma-separated country codes (default: us,nl,de)")
    p.add_argument("--pace", type=float, default=8.0,
                   help="seconds between countries (rate-limit friendly)")
    p.add_argument("--json", action="store_true")
    p.set_defaults(func=cmd_check)

    p = sub.add_parser("curl", help="fetch URL through the Hola tunnel")
    common(p)
    p.add_argument("url", help="URL to fetch")
    p.add_argument("--cc", default="us", help="country code (default: us)")
    p.set_defaults(func=cmd_curl)

    p = sub.add_parser("serve", help="local HTTP proxy -> Hola tunnel")
    common(p)
    p.add_argument("--bind", default="127.0.0.1:18086",
                   help="listen address (default: 127.0.0.1:18086)")
    p.add_argument("--cc", default="us", help="country code (default: us)")
    p.set_defaults(func=cmd_serve)

    args = ap.parse_args()
    if not HAVE_CFFI:
        log("[warn] curl_cffi missing — TLS fingerprint will be plain Python "
            "(pip install curl_cffi for Chrome TLS)", args.quiet)
    try:
        sys.exit(args.func(args) or 0)
    except (HolaBlockedError, Zagent407Error, HolaError) as e:
        die(str(e))
    except KeyboardInterrupt:
        sys.exit(130)


if __name__ == "__main__":
    main()
