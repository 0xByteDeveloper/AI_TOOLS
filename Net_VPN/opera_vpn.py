#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
opera_vpn.py — Opera VPN (SurfEasy) free proxy client, v1.0.0
================================================================
Connects to Opera's built-in "browser VPN" network WITHOUT installing
Opera. No account, no signup, no root, no TUN device — because Opera's
"VPN" is actually an authenticated HTTPS CONNECT proxy network.

Protocol (reverse-engineered from the Opera browser, public since the
oprah-proxy / snawoot/opera-proxy projects):

  1) POST https://api2.sec-tunnel.com/v4/register_subscriber
         email    = <random>@se0316.best.vpn
         password = SHA1(email).upper()
     -> creates an anonymous subscriber (HTTP Digest auth, public keys)
  2) POST /v4/register_device
         client_type=se0316, device_hash=<random 40-hex>, device_name=Opera-Browser-Client
     -> returns device_id + device_password  (proxy login credentials)
  3) POST /v4/geo_list  (device_id = SHA1(device_id).upper())
     -> list of supported countries
  4) POST /v4/discover   (serial_no = SHA1(device_id).upper(), requested_geo = '"XX",,')
     -> list of proxy server IPs + ports
  5) CONNECT through  <ip>:443  (TLS, SNI = xx0.sec-tunnel.com)
     Proxy-Authorization: Basic base64(SHA1(device_id).upper() : device_password)

Subcommands:
  register [--proxy URL]     anonymous signup, saves opera_creds.json
  geos                      list supported countries
  discover <CC>             list proxy servers for a country
  check [CC] [--json]       baseline IP vs Opera-proxy IP comparison report
  curl <URL> <CC>           fetch any URL through the Opera VPN proxy

Exit codes: 0 OK, 1 error, 2 usage error.
"""

import argparse
import base64
import hashlib
import json
import os
import secrets
import sys
import urllib.parse

try:
    import requests
    from requests.auth import HTTPDigestAuth
except ImportError:
    print("ERROR: pip install requests", file=sys.stderr)
    sys.exit(1)

VERSION = "1.0.0"
CREDS_FILE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "opera_creds.json")

# --- SurfEasy / Opera public constants (from Opera browser binary) ---
API_BASE = "https://api2.sec-tunnel.com/v4"
API_USER = "se0316"
API_PASS = "SILrMEPBmJuhomxWkfm3JalqHX2Eheg1YhlEZiMh8II"
CLIENT_TYPE = "se0316"
CLIENT_VERSION = "Stable 114.0.5282.21"
DEVICE_NAME = "Opera-Browser-Client"
OPERA_UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
            "(KHTML, like Gecko) Chrome/128.0.0.0 Safari/537.36 OPR/114.0.0.0")
PROXY_SUFFIX = "sec-tunnel.com"
TIMEOUT = 25

IP_SITES = [
    ("ipinfo.io", "https://ipinfo.io/json", "json"),
    ("ip-api.com", "http://ip-api.com/json/?fields=query,country,countryCode,city,isp,org,as,asname,proxy,hosting,mobile", "json"),
    ("ipwho.is", "https://ipwho.is/", "json"),
]

def log(msg, quiet=False):
    if not quiet:
        print(msg, file=sys.stderr)

def sha1_upper(s):
    return hashlib.sha1(s.encode("ascii")).hexdigest().upper()

class OperaVPN:
    def __init__(self, proxy=None, insecure=False, quiet=False):
        self.proxy = proxy
        self.insecure = insecure
        self.quiet = quiet
        self.s = requests.Session()
        self.s.auth = HTTPDigestAuth(API_USER, API_PASS)
        self.s.headers.update({
            "SE-Client-Version": CLIENT_VERSION,
            "SE-Operating-System": "Windows",
            "User-Agent": OPERA_UA,
            "Accept": "application/json",
        })
        if proxy:
            self.s.proxies = {"http": proxy, "https": proxy}
        if insecure:
            self.s.verify = False
            import urllib3
            urllib3.disable_warnings()
        self.creds = None

    # ---------- low-level ----------
    def _post(self, endpoint, data):
        url = f"{API_BASE}/{endpoint}"
        r = self.s.post(url, data=data, timeout=TIMEOUT)
        if r.status_code != 200:
            raise RuntimeError(f"{endpoint}: HTTP {r.status_code} — {r.text[:300]}")
        try:
            j = r.json()
        except ValueError:
            raise RuntimeError(f"{endpoint}: non-JSON reply: {r.text[:300]}")
        rc = j.get("return_code", {})
        code = next(iter(rc.keys()), "?")
        if code != "0":
            raise RuntimeError(f"{endpoint}: API error {code} = {rc[code]}")
        return j

    # ---------- protocol steps ----------
    def register(self):
        """Anonymous registration -> proxy credentials."""
        localpart = secrets.token_hex(32)
        email = f"{localpart}@{CLIENT_TYPE}.best.vpn"
        password = sha1_upper(email)
        log(f"[1/3] register_subscriber (anon e-mail: {email})", self.quiet)
        self._post("register_subscriber", {"email": email, "password": password})

        device_hash = secrets.token_hex(20).upper()
        log("[2/3] register_device ...", self.quiet)
        res = self._post("register_device", {
            "client_type": CLIENT_TYPE,
            "device_hash": device_hash,
            "device_name": DEVICE_NAME,
        })
        data = res.get("data", {})
        device_id = data.get("device_id", "")
        device_password = data.get("device_password", "")
        if not device_id or not device_password:
            raise RuntimeError(f"register_device: unexpected reply: {res}")

        self.creds = {
            "email": email,
            "password": password,
            "device_id": device_id,
            "device_password": device_password,
            "proxy_user": sha1_upper(device_id),
        }
        log(f"[3/3] OK — device_id={device_id}", self.quiet)
        with open(CREDS_FILE, "w", encoding="utf-8") as f:
            json.dump(self.creds, f, indent=2)
        os.chmod(CREDS_FILE, 0o600)
        log(f"saved -> {os.path.basename(CREDS_FILE)}", self.quiet)
        return self.creds

    def load_creds(self):
        if self.creds:
            return self.creds
        if not os.path.exists(CREDS_FILE):
            raise RuntimeError("no credentials — run 'register' first")
        with open(CREDS_FILE, encoding="utf-8") as f:
            self.creds = json.load(f)
        return self.creds

    def login(self):
        """subscriber_login — re-establish session cookie (needed after
        register_device in a previous process)."""
        if getattr(self, "_logged_in", False):
            return
        c = self.load_creds()
        self.s.cookies.clear()
        log("[0] subscriber_login ...", self.quiet)
        self._post("subscriber_login", {
            "login": c["email"],
            "password": c["password"],
            "client_type": CLIENT_TYPE,
        })
        self._logged_in = True

    def geo_list(self):
        c = self.load_creds()
        self.login()
        res = self._post("geo_list", {"device_id": c["proxy_user"]})
        geos = res.get("data", {}).get("geos", [])
        return [(g.get("country_code", "?"), g.get("country", "?")) for g in geos]

    def discover(self, country):
        c = self.load_creds()
        self.login()
        # requested_geo format used by the Opera browser: '"XX",,'
        res = self._post("discover", {
            "serial_no": c["proxy_user"],
            "requested_geo": f'"{country}",,',
        })
        ips = []
        for e in res.get("data", {}).get("ips", []):
            geo = e.get("geo", {})
            port = (e.get("ports") or [443])[0]
            ips.append({"geo": geo.get("country_code", country),
                        "ip": e.get("ip"), "port": port,
                        "hostname": f"{str(geo.get('country_code', country)).lower()}0.{PROXY_SUFFIX}"})
        if not ips:
            raise RuntimeError(f"discover: no servers returned for '{country}'")
        return ips

    def server_for(self, geo):
        """Cached best proxy server for a geo (auto-discover)."""
        if not hasattr(self, "_srv_cache"):
            self._srv_cache = {}
        if geo not in self._srv_cache:
            self._srv_cache[geo] = self.discover(geo)[0]
        return self._srv_cache[geo]

    def proxy_url(self, ip=None, port=443):
        """HTTPS-proxy URL with basic auth (usable by requests/curl)."""
        c = self.load_creds()
        u = urllib.parse.quote(c["proxy_user"], safe="")
        p = urllib.parse.quote(c["device_password"], safe="")
        host = ip or f"{self._geo.lower()}0.{PROXY_SUFFIX}"
        return f"https://{u}:{p}@{host}:{port}"

    def _geo(self):
        return getattr(self, "_geo_cc", "")

    # ---------- proxy usage ----------
    @staticmethod
    def _dechunk(body):
        out = b""
        while True:
            e = body.find(b"\r\n")
            if e < 0:
                break
            size = int(body[:e].split(b";")[0] or b"0", 16)
            if size == 0:
                break
            out += body[e + 2:e + 2 + size]
            body = body[e + 2 + size + 2:]
        return out

    def _connect_tunnel(self, ip, port, geo, t_host, t_port):
        """TCP -> outer TLS (SNI=xx0.sec-tunnel.com, CA verified) -> CONNECT."""
        import socket
        import ssl
        sni = f"{geo.lower()}0.{PROXY_SUFFIX}"
        raw = socket.create_connection((ip, port), timeout=TIMEOUT)
        ctx = ssl.create_default_context()
        if self.insecure:
            ctx.check_hostname = False
            ctx.verify_mode = ssl.CERT_NONE
        try:
            tls = ctx.wrap_socket(raw, server_hostname=sni)
        except ssl.SSLCertVerificationError as e:
            raise RuntimeError(f"proxy TLS verify failed ({sni}): {e}")
        c = self.load_creds()
        b64 = base64.b64encode(
            f"{c['proxy_user']}:{c['device_password']}".encode()).decode()
        req = (f"CONNECT {t_host}:{t_port} HTTP/1.1\r\n"
               f"Host: {t_host}:{t_port}\r\n"
               f"Proxy-Authorization: Basic {b64}\r\n\r\n")
        tls.sendall(req.encode())
        buf = b""
        while b"\r\n\r\n" not in buf:
            chunk = tls.recv(4096)
            if not chunk:
                raise RuntimeError("proxy closed connection during CONNECT")
            buf += chunk
        status = buf.split(b"\r\n")[0].decode("utf-8", "replace")
        if not status.split(" ")[1:2] == ["200"]:
            raise RuntimeError(f"CONNECT rejected: {status}")
        return tls

    def _tls_handshake_bio(self, sock, host):
        """Inner TLS handshake over the tunnel using memory BIOs
        (SSLSocket-in-SSLSocket double wrap is unreliable in Python)."""
        import socket
        import ssl
        ictx = ssl.create_default_context()
        inb, outb = ssl.MemoryBIO(), ssl.MemoryBIO()
        obj = ictx.wrap_bio(inb, outb, server_hostname=host)
        sock.settimeout(TIMEOUT)
        while True:
            try:
                obj.do_handshake()
                return obj, inb, outb, sock
            except ssl.SSLWantReadError:
                pending = outb.read()
                if pending:
                    sock.sendall(pending)
                try:
                    chunk = sock.recv(65536)
                except socket.timeout:
                    raise RuntimeError(f"inner TLS handshake timeout ({host})")
                if not chunk:
                    raise RuntimeError(f"proxy closed tunnel during inner TLS handshake ({host})")
                inb.write(chunk)
            except ssl.SSLWantWriteError:
                pending = outb.read()
                if pending:
                    sock.sendall(pending)

    def _tls_roundtrip(self, obj, inb, outb, sock, req_bytes):
        """Send an HTTP request over the inner TLS object, return raw response."""
        import socket
        import ssl
        sock.settimeout(10)   # short idle timeout: JSON APIs respond fast
        obj.write(req_bytes)
        parts = []
        while True:
            try:
                data = obj.read(65536)
                if not data:
                    break   # clean TLS close (close_notify) — STOP, no busy loop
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
                    break   # idle timeout — we have what the server sent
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
            pending = outb.read()
            if pending:
                sock.sendall(pending)
        except OSError:
            pass
        try:
            sock.close()
        except OSError:
            pass
        return b"".join(parts)

    def through_proxy(self, url, ip=None, port=443, geo=None, _depth=0):
        """GET any URL through the Opera VPN proxy (manual HTTPS CONNECT)."""
        import socket
        import ssl
        if _depth > 5:
            raise RuntimeError("too many redirects")
        geo = geo or self._geo_cc or "EU"
        p = urllib.parse.urlsplit(url if "//" in url else f"https://{url}")
        t_host = p.hostname
        if not t_host:
            raise RuntimeError(f"bad URL: {url}")
        t_scheme = p.scheme or "https"
        t_port = p.port or (443 if t_scheme == "https" else 80)
        path = p.path or "/"
        if p.query:
            path += "?" + p.query

        if not ip:
            srv = self.server_for(geo)
            ip, port = srv["ip"], srv["port"]
        sock = self._connect_tunnel(ip, port, geo, t_host, t_port)
        get = (f"GET {path} HTTP/1.1\r\nHost: {t_host}\r\n"
               f"User-Agent: {OPERA_UA}\r\nAccept: */*\r\n"
               f"Accept-Encoding: identity\r\nConnection: close\r\n\r\n").encode()
        if t_scheme == "https":
            obj, inb, outb, sock = self._tls_handshake_bio(sock, t_host)
            data = self._tls_roundtrip(obj, inb, outb, sock, get)
        else:
            sock.sendall(get)
            sock.settimeout(10)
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
        head, _, body = data.partition(b"\r\n\r\n")
        lines = head.decode("utf-8", "replace").split("\r\n")
        status_line = lines[0]
        parts = status_line.split(" ")
        code = int(parts[1]) if len(parts) > 1 and parts[1].isdigit() else 0
        headers = {}
        for ln in lines[1:]:
            if ":" in ln:
                k, v = ln.split(":", 1)
                headers[k.strip().lower()] = v.strip()
        if code in (301, 302, 303, 307, 308) and headers.get("location"):
            loc = urllib.parse.urljoin(url, headers["location"])
            return self.through_proxy(loc, ip, port, geo, _depth + 1)
        if "chunked" in headers.get("transfer-encoding", ""):
            body = self._dechunk(body)
        elif headers.get("content-length"):
            body = body[:int(headers["content-length"])]
        if code >= 400:
            raise RuntimeError(f"HTTP {code} from {t_host}: {body[:200]!r}")
        if code == 0:
            raise RuntimeError(f"bad response: {status_line[:120]}")
        return body.decode("utf-8", "replace")


# ----------------------------------------------------------------- CLI ---
def fetch_ip_info(sess_get, quiet=True):
    """Query the 'what is my IP' services; returns dict."""
    out = {}
    for name, url, kind in IP_SITES:
        try:
            txt = sess_get(url)
            if kind == "json":
                j = json.loads(txt)
                out[name] = j
            else:
                out[name] = {"ip": txt.strip()}
        except Exception as e:
            out[name] = {"error": str(e)[:120]}
    return out

def summarize(info):
    """Compact one-line summary from multi-service query."""
    line = {}
    for name, j in info.items():
        if "error" in j:
            continue
        ip = (j.get("ip") or j.get("query") or j.get("query_ip")
              or j.get("ip_addr") or j.get("ipAddress") or "?")
        cc = (j.get("countryCode") or j.get("country_code")
              or (j.get("country") or "?")[:2].upper())
        line[name] = f"{ip} ({cc})"
    return line

def cmd_check(ovpn, country=None, json_out=False, all_regions=False):
    # --- baseline (no proxy) ---
    plain = requests.Session()
    plain.headers["User-Agent"] = OPERA_UA
    base = fetch_ip_info(lambda u: plain.get(u, timeout=TIMEOUT).text)
    base_line = summarize(base)

    geos = [cc for cc, _ in ovpn.geo_list()]
    if country:
        regions = [country]
    elif all_regions:
        regions = geos
    else:
        regions = [geos[0]] if geos else ["EU"]

    vpn_data = {}   # geo -> {"server": ..., "ips": {service: json}}
    vpn_lines = {}
    for geo in regions:
        ovpn._geo_cc = geo
        srv = ovpn.server_for(geo)
        vinfo = {}
        for name, url, kind in IP_SITES:
            try:
                txt = ovpn.through_proxy(url, ip=srv["ip"], port=srv["port"], geo=geo)
                vinfo[name] = json.loads(txt)
            except Exception as e:
                vinfo[name] = {"error": str(e)[:100]}
        vpn_data[geo] = {"server": srv, "ips": vinfo}
        vpn_lines[geo] = summarize(vinfo)

    if json_out:
        print(json.dumps({"baseline": base, "opera_vpn": vpn_data},
                         indent=2, ensure_ascii=False))
        return 0

    print("\n=============== WHAT IS MY IP — KARŞILAŞTIRMA ===============")
    hdr = f"{'servis':<16}{'VPNsiz (gerçek IP)':<34}" + "".join(f"{'Opera ' + g:<32}" for g in regions)
    print(hdr)
    print("-" * len(hdr))
    for name, url, kind in IP_SITES:
        row = f"{name:<16}{base_line.get(name, '—'):<34}"
        for geo in regions:
            row += f"{vpn_lines[geo].get(name, 'ERROR'):<32}"
        print(row)
    print("-" * len(hdr))
    b_ip = (base.get("ipinfo.io") or {}).get("ip")
    b_cc = (base.get("ipinfo.io") or {}).get("country")
    b_as = (base.get("ipinfo.io") or {}).get("org")
    print(f"VPNsiz        : {b_ip} ({b_cc}, {b_as})")
    bflags = base.get("ip-api.com", {})
    print(f"ip-api işaret : proxy={bflags.get('proxy')}, hosting={bflags.get('hosting')}")
    ok_all = True
    for geo in regions:
        srv = vpn_data[geo]["server"]
        j = vpn_data[geo]["ips"].get("ipinfo.io", {})
        fl = vpn_data[geo]["ips"].get("ip-api.com", {})
        print(f"Opera {geo:<4}      : {j.get('ip')} ({j.get('country')}, {j.get('org')})  "
              f"[sunucu {srv['ip']}:{srv['port']}]  ip-api: proxy={fl.get('proxy')}, hosting={fl.get('hosting')}")
        if not j.get("ip") or j.get("ip") == b_ip:
            ok_all = False
    print(f"SONUÇ         : {'TÜM BÖLGELERDE IP DEĞİŞTİ ✔' if ok_all else 'BAZI BÖLGELER DEĞİŞMEDİ ✗'}")
    return 0 if ok_all else 1


def cmd_serve(ovpn, port, geo, bind="127.0.0.1"):
    """Local HTTP proxy forwarding everything through Opera VPN.
    Use with any tool:  curl -x http://127.0.0.1:<port> https://site"""
    import select
    import socket
    import threading

    srv = ovpn.server_for(geo)
    log(f"[*] Opera VPN ({geo}) upstream: {srv['ip']}:{srv['port']}")

    def pipe(a, b):
        socks = [a, b]
        while True:
            r, _, x = select.select(socks, [], socks, 90)
            if x or not r:
                break
            for s in r:
                other = b if s is a else a
                try:
                    data = s.recv(65536)
                except OSError:
                    return
                if not data:
                    return
                try:
                    other.sendall(data)
                except OSError:
                    return

    def handle(client):
        try:
            req = b""
            while b"\r\n\r\n" not in req:
                chunk = client.recv(65536)
                if not chunk:
                    return
                req += chunk
            head, _, rest = req.partition(b"\r\n\r\n")
            first = head.split(b"\r\n")[0].decode("latin-1")
            parts = first.split(" ")
            if len(parts) < 3:
                return
            method, target = parts[0], parts[1]
            if method == "CONNECT":
                host, _, p = target.partition(":")
                t_port = int(p or 443)
                upstream = ovpn._connect_tunnel(srv["ip"], srv["port"], geo, host, t_port)
                client.sendall(b"HTTP/1.1 200 Connection established\r\n\r\n")
                if rest:
                    upstream.sendall(rest)
                pipe(client, upstream)
            else:
                u = urllib.parse.urlsplit(target)
                host = u.hostname
                if not host:
                    client.sendall(b"HTTP/1.1 400 Bad Request\r\n\r\n")
                    return
                t_port = u.port or 80
                path = u.path or "/"
                if u.query:
                    path += "?" + u.query
                upstream = ovpn._connect_tunnel(srv["ip"], srv["port"], geo, host, t_port)
                new_head = head.replace(target.encode("latin-1"), path.encode("latin-1"), 1)
                upstream.sendall(new_head + b"\r\n\r\n" + rest)
                pipe(client, upstream)
        except Exception as e:
            log(f"[!] {e}")
        finally:
            try:
                client.close()
            except OSError:
                pass

    server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server.bind((bind, port))
    server.listen(16)
    log(f"[*] Local proxy ready: http://{bind}:{port}  (CTRL+C to stop)")
    while True:
        client, _ = server.accept()
        threading.Thread(target=handle, args=(client,), daemon=True).start()


def main():
    ap = argparse.ArgumentParser(
        prog="opera_vpn.py",
        description="Opera VPN (SurfEasy) free proxy client — no Opera browser needed")
    ap.add_argument("--version", action="version", version=f"opera_vpn.py v{VERSION}")
    ap.add_argument("--proxy", help="bootstrap proxy for the API calls (http://user:pass@host:port)")
    ap.add_argument("--insecure", action="store_true", help="skip TLS verification on proxy connect")
    sub = ap.add_subparsers(dest="cmd", required=True)

    sub.add_parser("register", help="anonymous signup -> opera_creds.json")
    sub.add_parser("geos", help="list supported countries")
    d = sub.add_parser("discover", help="list proxy servers for a country")
    d.add_argument("country", help="country code, e.g. US, DE, JP (or region: EU/AM/AS)")
    c = sub.add_parser("check", help="baseline vs VPN IP comparison report")
    c.add_argument("country", nargs="?", help="country/region code (default: first available)")
    c.add_argument("--json", action="store_true")
    c.add_argument("--all-regions", action="store_true", help="test every region (EU/AM/AS)")
    g = sub.add_parser("curl", help="fetch a URL through the Opera VPN proxy")
    g.add_argument("url")
    g.add_argument("country", nargs="?", help="country code (default: first available)")
    s = sub.add_parser("serve", help="run a LOCAL HTTP proxy forwarding through Opera VPN")
    s.add_argument("port", nargs="?", type=int, default=18080)
    s.add_argument("country", nargs="?", help="region code (EU/AM/AS, default: EU)")
    s.add_argument("--bind", default="127.0.0.1")

    a = ap.parse_args()
    ovpn = OperaVPN(proxy=a.proxy, insecure=a.insecure)

    try:
        if a.cmd == "register":
            creds = ovpn.register()
            print(json.dumps({"ok": True, "proxy_user": creds["proxy_user"],
                              "device_password": creds["device_password"],
                              "saved": CREDS_FILE}, indent=2))
        elif a.cmd == "geos":
            for cc, name in ovpn.geo_list():
                print(f"{cc:<6} {name}")
        elif a.cmd == "discover":
            ovpn._geo_cc = a.country
            for s in ovpn.discover(a.country):
                print(f"{s['ip']}:{s['port']}  ({s['hostname']}, geo={s['geo']})")
        elif a.cmd == "check":
            sys.exit(cmd_check(ovpn, getattr(a, "country", None), a.json,
                               getattr(a, "all_regions", False)))
        elif a.cmd == "serve":
            geo = a.country or "EU"
            try:
                cmd_serve(ovpn, a.port, geo, a.bind)
            except KeyboardInterrupt:
                log("\n[*] stopped")
        elif a.cmd == "curl":
            geos = ovpn.geo_list()
            country = a.country or (geos[0][0] if geos else "US")
            ovpn._geo_cc = country
            srv = ovpn.discover(country)[0]
            log(f"[*] Opera VPN proxy: {srv['ip']}:{srv['port']} ({country})")
            print(ovpn.through_proxy(a.url, ip=srv["ip"], port=srv["port"]))
    except RuntimeError as e:
        print(f"ERROR: {e}", file=sys.stderr)
        sys.exit(1)
    except Exception as e:
        print(f"ERROR: {e}", file=sys.stderr)
        sys.exit(1)

if __name__ == "__main__":
    main()
