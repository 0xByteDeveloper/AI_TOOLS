#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
yandex_tool.py — Yandex Disk command-line tool (zero dependencies).

Single-file CLI for the Yandex Disk REST API, designed to be trivially usable
by AI agents (and humans). Pure Python 3.7+ standard library — no pip install.

Token discovery order (first hit wins):
  1. --token / -t argument
  2. YANDEX_DISK_TOKEN environment variable
  3. ./yandex_token.txt  or  ./token.txt   (first non-empty line)
  4. ./yandex_auth.json   (written by auth-code / auth-device / auth-refresh)
  5. ~/.yandex_disk_token , ~/.config/yandex-disk-tool/token.txt ,
     ~/.config/yandex-disk-tool/auth.json

Exit codes:
  0 ok | 1 usage/general | 2 auth error | 3 not found | 4 conflict/exists
  5 quota exceeded | 6 network/server error

Examples:
  python3 yandex_tool.py info
  python3 yandex_tool.py upload proje.zip
  python3 yandex_tool.py upload proje.zip --remote /yedekler/proje.zip --overwrite
  python3 yandex_tool.py download /deneme.zip
  python3 yandex_tool.py list /
  python3 yandex_tool.py mkdir /yedekler
  python3 yandex_tool.py delete /eski.zip --permanently
  python3 yandex_tool.py rename /deneme.zip yeni.zip
  python3 yandex_tool.py list / --recursive
  python3 yandex_tool.py trash-list
  python3 yandex_tool.py trash-restore trash:/deneme.zip
  python3 yandex_tool.py trash-delete trash:/deneme.zip
  python3 yandex_tool.py empty-trash
  python3 yandex_tool.py publish /proje.zip
  python3 yandex_tool.py save-url https://example.com/dosya.zip /arsiv/dosya.zip
  python3 yandex_tool.py auth-device
"""

import argparse
import http.client
import json
import os
import socket
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

VERSION = "1.1.0"

API_BASE = "https://cloud-api.yandex.net/v1/disk"
OAUTH_BASE = "https://oauth.yandex.ru"
OAUTH_AUTHORIZE = OAUTH_BASE + "/authorize"
OAUTH_TOKEN_URL = OAUTH_BASE + "/token"
OAUTH_DEVICE_CODE_URL = OAUTH_BASE + "/device/code"

# App credentials of the "AI_TOOLS" Yandex OAuth app.
# These identify the APPLICATION, not the user account; they are only used
# for the OAuth flows (auth-url/auth-code, auth-device, auth-refresh).
# Override at any time with --client-id/--client-secret or the
# YANDEX_CLIENT_ID / YANDEX_CLIENT_SECRET environment variables.
DEFAULT_CLIENT_ID = "86b6fc45ef624e86a7cae043eb78aa60"
DEFAULT_CLIENT_SECRET = "fc392e0e93b74f6b99a2d1fc1301f530"

CHUNK = 1024 * 1024
DEFAULT_TIMEOUT = 30          # seconds, per API call
DEFAULT_RETRIES = 3           # attempts for JSON API calls
DEFAULT_OP_TIMEOUT = 300      # seconds, waiting for async Yandex operations

USER_AGENT = "ai-tools-yandex/" + VERSION

_QUIET = False                # set from --quiet


# --------------------------------------------------------------------------
# Errors
# --------------------------------------------------------------------------

class ToolError(Exception):
    exit_code = 1


class AuthError(ToolError):
    exit_code = 2


class NetworkError(ToolError):
    exit_code = 6


class ApiError(ToolError):
    """HTTP error returned by the Yandex API."""

    def __init__(self, status, error_code, message):
        self.status = status
        self.error_code = error_code or ("HTTP_%s" % status)
        text = message or ("HTTP %s %s" % (status, self.error_code))
        if error_code and error_code not in str(text):
            text = "%s [%s]" % (text, error_code)
        super(ApiError, self).__init__(text)
        self.exit_code = {401: 2, 403: 2, 404: 3, 409: 4, 412: 4, 507: 5}.get(
            status, 6 if status >= 500 else 1)


# --------------------------------------------------------------------------
# Small helpers
# --------------------------------------------------------------------------

def eprint(*args):
    print(*args, file=sys.stderr, flush=True)


def out_json(obj):
    print(json.dumps(obj, ensure_ascii=False, indent=2))


def human_size(n):
    if n is None:
        return "-"
    f = float(n)
    for unit in ("B", "KB", "MB", "GB", "TB"):
        if abs(f) < 1024 or unit == "TB":
            return ("%d B" % f) if unit == "B" else ("%.2f %s" % (f, unit))
        f /= 1024.0


class Progress(object):
    """Streams transfer progress to stderr (skipped with --quiet)."""

    def __init__(self, total, label):
        self.total = total or 0
        self.label = label
        self.done = 0
        self._next = 0
        self._t0 = time.time()

    def update(self, n):
        self.done += n
        if self.total:
            step = max(self.total // 10, 1)
            if self.done >= self._next or self.done >= self.total:
                self._next = ((self.done // step) + 1) * step
                self._log()
        elif self.done >= self._next:                 # unknown total size
            self._next = self.done + 5 * 1024 * 1024
            self._log()

    def _log(self):
        if _QUIET:
            return
        elapsed = max(time.time() - self._t0, 1e-6)
        speed = human_size(self.done / elapsed)
        if self.total:
            eprint("  %s: %s / %s (%.0f%%, %s/s)" % (
                self.label, human_size(self.done), human_size(self.total),
                100.0 * self.done / self.total, speed))
        else:
            eprint("  %s: %s (%s/s)" % (self.label, human_size(self.done),
                                        speed))


def clean_token(t):
    if not t:
        return t
    t = str(t).strip().strip('"').strip("'").strip()
    if t.lower().startswith("oauth "):
        t = t[6:].strip()
    return t


# --------------------------------------------------------------------------
# Token discovery
# --------------------------------------------------------------------------

def _read_token_file(path):
    try:
        if path.endswith(".json"):
            with open(path, "r", encoding="utf-8") as f:
                d = json.load(f)
            return d.get("access_token") or d.get("token")
        with open(path, "r", encoding="utf-8") as f:
            for line in f:
                line = line.strip()
                if line and not line.startswith("#"):
                    return line
    except (OSError, ValueError):
        pass
    return None


def token_search_paths():
    here = os.getcwd()
    script_dir = os.path.dirname(os.path.abspath(__file__))
    names = ("yandex_token.txt", "token.txt", "yandex_auth.json")
    paths = [os.path.join(here, n) for n in names]
    paths += [os.path.join(script_dir, n) for n in names]
    paths += [os.path.expanduser(p) for p in
              ("~/.yandex_disk_token",
               "~/.config/yandex-disk-tool/token.txt",
               "~/.config/yandex-disk-tool/auth.json")]
    return paths


def find_token(explicit):
    if explicit:
        t = clean_token(explicit)
        if t:
            return t, "--token"
    env = os.environ.get("YANDEX_DISK_TOKEN")
    if env:
        t = clean_token(env)
        if t:
            return t, "env YANDEX_DISK_TOKEN"
    for p in token_search_paths():
        if os.path.isfile(p):
            t = clean_token(_read_token_file(p))
            if t:
                return t, p
    return None, None


def require_token(a):
    t, src = find_token(getattr(a, "token", None))
    if not t:
        raise AuthError(
            "No Yandex OAuth token. Pass --token TOKEN, set YANDEX_DISK_TOKEN, "
            "or put the token in yandex_token.txt (see SKILL.md / README.md).")
    return t, src


def client_credentials(a):
    cid = (getattr(a, "client_id", None) or
           os.environ.get("YANDEX_CLIENT_ID") or DEFAULT_CLIENT_ID)
    sec = (getattr(a, "client_secret", None) or
           os.environ.get("YANDEX_CLIENT_SECRET") or DEFAULT_CLIENT_SECRET)
    return cid, sec


# --------------------------------------------------------------------------
# HTTP core
# --------------------------------------------------------------------------

def _qs(params):
    return "&".join("%s=%s" % (k, urllib.parse.quote(str(v), safe=""))
                    for k, v in params.items() if v is not None)


def http_request(method, url, headers=None, form=None, data=None,
                 timeout=DEFAULT_TIMEOUT, retries=DEFAULT_RETRIES):
    """Plain HTTP with retry/backoff. Returns (status, body_bytes)."""
    hdrs = {"User-Agent": USER_AGENT, "Accept": "application/json"}
    hdrs.update(headers or {})
    body = None
    if form is not None:
        body = urllib.parse.urlencode(form).encode("utf-8")
        hdrs.setdefault("Content-Type", "application/x-www-form-urlencoded")
    elif data is not None:
        body = data if isinstance(data, bytes) else json.dumps(data).encode("utf-8")
        hdrs.setdefault("Content-Type", "application/json")

    last = None
    for attempt in range(1, max(1, retries) + 1):
        req = urllib.request.Request(url, data=body, method=method)
        for k, v in hdrs.items():
            req.add_header(k, v)
        try:
            with urllib.request.urlopen(req, timeout=timeout) as r:
                return r.status, r.read()
        except urllib.error.HTTPError as e:
            raw = e.read()
            if e.code in (429, 500, 502, 503, 504) and attempt < retries:
                wait = e.headers.get("Retry-After") or (attempt * 2)
                time.sleep(min(float(wait), 30))
                continue
            return e.code, raw
        except (urllib.error.URLError, socket.timeout,
                ConnectionError, OSError) as e:
            last = e
            if attempt < retries:
                time.sleep(attempt * 2)
                continue
            raise NetworkError("Network error: %s" % e)
    raise NetworkError("Request failed after %d attempts: %s" % (retries, last))


def api(method, path, params=None, token=None,
        timeout=DEFAULT_TIMEOUT, retries=DEFAULT_RETRIES):
    """Call the Yandex Disk JSON API. Returns parsed JSON (dict)."""
    url = path if path.startswith("http") else API_BASE + path
    if params:
        url += ("&" if "?" in url else "?") + _qs(params)
    headers = {"Authorization": "OAuth " + token} if token else {}
    status, raw = http_request(method, url, headers=headers,
                               timeout=timeout, retries=retries)
    if status >= 400:
        try:
            err = json.loads(raw.decode("utf-8", "replace") or "{}")
        except ValueError:
            err = {}
        raise ApiError(status, err.get("error", ""),
                       err.get("message") or err.get("description") or "")
    if not raw:
        return {}
    try:
        return json.loads(raw.decode("utf-8"))
    except ValueError:
        return {"_raw": raw.decode("utf-8", "replace")[:1000]}


def put_file_stream(href, fh, size, label, timeout):
    """PUT a file object to the upload href with progress and streaming."""
    u = urllib.parse.urlsplit(href)
    target = u.path or "/"
    if u.query:
        target += "?" + u.query
    if u.scheme == "https":
        conn = http.client.HTTPSConnection(u.hostname, u.port, timeout=timeout)
    else:
        conn = http.client.HTTPConnection(u.hostname, u.port, timeout=timeout)
    try:
        conn.blocksize = CHUNK
    except Exception:
        pass
    prog = Progress(size, label)

    class Reader(object):
        def read(self, n=-1):
            chunk = fh.read(n if n and n > 0 else CHUNK)
            if chunk:
                prog.update(len(chunk))
            return chunk

    try:
        conn.request("PUT", target, body=Reader(),
                     headers={"Content-Length": str(size)})
        resp = conn.getresponse()
        raw = resp.read()
        status = resp.status
    finally:
        conn.close()
    if status not in (200, 201, 204):
        raise ApiError(status, "", "Upload failed (HTTP %s): %s" % (
            status, raw.decode("utf-8", "replace")[:300]))
    return prog.done


def get_file_stream(href, out_path, label, timeout, overwrite, retries=3):
    """GET the download href and stream it to out_path (via *.part)."""
    if os.path.exists(out_path) and not overwrite:
        raise ToolError("Local file already exists: %s (use --overwrite to "
                        "replace it)" % out_path)
    tmp = out_path + ".part"
    req = urllib.request.Request(href, method="GET",
                                 headers={"User-Agent": USER_AGENT})
    last = None
    for attempt in range(1, max(1, retries) + 1):
        try:
            with urllib.request.urlopen(req, timeout=timeout) as r:
                total = int(r.headers.get("Content-Length") or 0)
                prog = Progress(total, label)
                with open(tmp, "wb") as f:
                    while True:
                        chunk = r.read(CHUNK)
                        if not chunk:
                            break
                        f.write(chunk)
                        prog.update(len(chunk))
                got = prog.done
            os.replace(tmp, out_path)
            return got
        except urllib.error.HTTPError:
            raise
        except (urllib.error.URLError, socket.timeout,
                ConnectionError, OSError) as e:
            last = e
            if attempt < retries:
                eprint("  transfer interrupted (%s); retrying %d/%d" %
                       (e, attempt, retries - 1))
                time.sleep(attempt * 2)
    if os.path.exists(tmp):
        try:
            os.remove(tmp)
        except OSError:
            pass
    raise NetworkError("Download failed after %d attempts: %s" % (retries, last))


def wait_operation(op_href, token, timeout=DEFAULT_OP_TIMEOUT, interval=1.0):
    """Wait for an async Yandex operation to finish."""
    if not op_href or "/operations/" not in op_href:
        return {}                       # not an async operation link
    start = time.time()
    while True:
        op = api("GET", op_href, token=token)
        status = op.get("status", "")
        if status == "success":
            return op
        if status == "failed":
            raise ToolError("Yandex operation failed: %s" %
                            json.dumps(op, ensure_ascii=False)[:300])
        if time.time() - start > timeout:
            raise NetworkError("Timed out waiting for Yandex operation "
                               "(last status: %s)" % (status or "unknown"))
        time.sleep(interval)


# --------------------------------------------------------------------------
# Path helpers
# --------------------------------------------------------------------------

def normalize_remote(p):
    s = (p or "").strip()
    if s.startswith("disk:"):
        s = s[5:]
    s = "/" + s.lstrip("/")
    s = s.rstrip("/")
    return s or "/"


def remote_parent(remote):
    parent = remote.rsplit("/", 1)[0]
    return parent if parent.startswith("/") else None


def normalize_trash(p):
    """Normalize a trash path to 'trash:/...' ('' or '/' -> 'trash:/')."""
    s = (p or "").strip()
    if s.startswith("trash:"):
        s = s[6:]
    elif s.startswith("disk:"):
        s = s[5:]
    s = "/" + s.lstrip("/")
    s = s.rstrip("/")
    return "trash:" + (s or "/")


def resolve_trash_path(path, token, timeout, retries):
    """Resolve a user-friendly trash path to the real (hashed) trash path.

    Yandex renames trashed items to '<name>_<40-hex-hash>' (e.g. deleting
    'deneme.zip' produces 'deneme.zip_df5142ff...'), so a plain path like
    'trash:/deneme.zip' usually 404s. This tries the literal path first;
    if not found, it lists the parent trash folder and matches items whose
    name equals the requested one or starts with '<name>_'.
    Returns the resolved path; raises ApiError/ToolError if nothing matches.
    """
    try:
        api("GET", "/trash/resources", {"path": path, "fields": "type,name"},
            token=token, timeout=timeout, retries=retries)
        return path                                   # literal path works
    except ApiError as e:
        if e.status != 404:
            raise
    rest = path[6:].strip("/")                        # part after 'trash:/'
    if "/" in rest:
        parent = "trash:/" + rest.rsplit("/", 1)[0]
        want = rest.rsplit("/", 1)[1]
    else:
        parent, want = "trash:/", rest
    if not want:
        raise ToolError("Pick a specific item; see trash-list")
    r = api("GET", "/trash/resources",
            {"path": parent, "limit": 1000, "fields":
             "_embedded.items.name,_embedded.items.path,_embedded.items.type,"
             "_embedded.items.modified"},
            token=token, timeout=timeout, retries=retries)
    items = (r.get("_embedded") or {}).get("items") or []
    exact = [i for i in items if (i.get("name") or "") == want]
    hashed = [i for i in items
              if (i.get("name") or "").startswith(want + "_")]
    cands = exact or hashed
    if not cands:
        raise ToolError("No trash item matches '%s' under %s — run "
                        "trash-list to see the exact paths" % (want, parent))
    if len(cands) > 1:                                # newest deletion wins
        cands.sort(key=lambda i: i.get("modified") or "", reverse=True)
    real = cands[0].get("path")
    if not real:
        raise ToolError("Trash item has no path; run trash-list")
    return real


def ensure_dir(path, token, timeout, retries):
    """Create a remote folder (and its parents); ignores 'already exists'."""
    path = normalize_remote(path)
    if path == "/":
        return
    cur = ""
    for seg in path.split("/"):
        if not seg:
            continue
        cur += "/" + seg
        try:
            api("PUT", "/resources", {"path": cur}, token=token,
                timeout=timeout, retries=retries)
        except ApiError as e:
            if e.status != 409:          # 409 -> already exists
                raise


# --------------------------------------------------------------------------
# OAuth helpers
# --------------------------------------------------------------------------

def oauth_post(url, form, retries=2):
    status, raw = http_request("POST", url, form=form, retries=retries)
    try:
        d = json.loads(raw.decode("utf-8") or "{}")
    except ValueError:
        d = {"error": "invalid_response",
             "error_description": raw.decode("utf-8", "replace")[:200]}
    return status, d


def handle_oauth_result(a, d, source):
    token = d.get("access_token")
    if not token:
        raise AuthError("OAuth response has no access_token: %s" %
                        json.dumps(d, ensure_ascii=False)[:300])
    refresh = d.get("refresh_token")
    if getattr(a, "no_save", False):
        saved = []
    else:
        with open("yandex_token.txt", "w", encoding="utf-8") as f:
            f.write(token + "\n")
        with open("yandex_auth.json", "w", encoding="utf-8") as f:
            json.dump({"access_token": token,
                       "refresh_token": refresh,
                       "expires_in": d.get("expires_in"),
                       "token_type": d.get("token_type"),
                       "scope": d.get("scope"),
                       "obtained_via": source,
                       "saved_at": time.strftime("%Y-%m-%d %H:%M:%S")},
                      f, indent=2)
        saved = [os.path.abspath("yandex_token.txt"),
                 os.path.abspath("yandex_auth.json")]
    if getattr(a, "json", False):
        out_json({"ok": True, "access_token": token,
                  "refresh_token": refresh,
                  "expires_in": d.get("expires_in"), "saved_to": saved})
    else:
        print("Access token:  %s" % token)
        if refresh:
            print("Refresh token: %s" % refresh)
        if d.get("expires_in"):
            print("Expires in:    %s s" % d.get("expires_in"))
        if saved:
            print("Saved to: %s" % ", ".join(saved))


# --------------------------------------------------------------------------
# Commands
# --------------------------------------------------------------------------

def cmd_info(a):
    token, _ = require_token(a)
    d = api("GET", "/", token=token, timeout=a.timeout, retries=a.retries)
    total = d.get("total_space")
    used = d.get("used_space")
    trash = d.get("trash_size")
    free = total - used if (total is not None and used is not None) else None
    user = d.get("user") or {}
    if a.json:
        out_json({"ok": True,
                  "user": {"login": user.get("login"),
                           "display_name": user.get("display_name"),
                           "uid": user.get("uid")},
                  "total_space": total, "used_space": used,
                  "free_space": free, "trash_size": trash})
    else:
        if user.get("login"):
            print("User:   %s (%s)" % (user.get("display_name") or "?",
                                       user.get("login")))
        if total is not None:
            print("Total:  %s" % human_size(total))
        if used is not None:
            pct = (" (%.1f%%)" % (100.0 * used / total)) if total else ""
            print("Used:   %s%s" % (human_size(used), pct))
        if free is not None:
            note = "   [LOW]" if free < 1024 ** 3 else ""
            print("Free:   %s%s" % (human_size(free), note))
        if trash:
            print("Trash:  %s" % human_size(trash))
    return 0


def cmd_upload(a):
    local = a.local
    if not os.path.isfile(local):
        raise ToolError("Local file not found: %s" % local)
    remote = (normalize_remote(a.remote) if a.remote
              else "/" + os.path.basename(local))
    if remote == "/":
        raise ToolError("Remote path cannot be the disk root")
    token, _ = require_token(a)

    # If remote is an existing folder -> append the local file name.
    try:
        meta = api("GET", "/resources", {"path": remote, "fields": "type"},
                   token=token, timeout=a.timeout, retries=a.retries)
        if meta.get("type") == "dir":
            remote = remote.rstrip("/") + "/" + os.path.basename(local)
        elif not a.overwrite:
            raise ToolError("Remote already exists: %s (use --overwrite to "
                            "replace)" % remote)
    except ApiError as e:
        if e.status != 404:
            raise

    parent = remote_parent(remote)
    if parent:
        ensure_dir(parent, token, a.timeout, a.retries)

    link = api("GET", "/resources/upload",
               {"path": remote,
                "overwrite": "true" if a.overwrite else "false"},
               token=token, timeout=a.timeout, retries=a.retries)
    href = link.get("href")
    if not href:
        raise ToolError("No upload href returned by the API")

    size = os.path.getsize(local)
    with open(local, "rb") as fh:
        put_file_stream(href, fh, size, "Uploading %s -> %s" % (local, remote),
                        a.timeout)

    meta = api("GET", "/resources", {"path": remote, "fields": "size"},
               token=token, timeout=a.timeout, retries=a.retries)
    rsize = meta.get("size")
    if a.json:
        out_json({"ok": True, "local": local, "remote": remote,
                  "bytes": size, "remote_size": rsize})
    else:
        print("Uploaded: %s -> %s (%s)" % (local, remote, human_size(size)))
        if rsize is not None and rsize != size:
            eprint("WARNING: remote size differs (local %s / remote %s)" %
                   (size, rsize))
    return 0


def cmd_download(a):
    token, _ = require_token(a)
    remote = normalize_remote(a.remote)
    if remote == "/":
        raise ToolError("Remote path must be a file, not the disk root")
    out_path = a.out or os.path.basename(remote)
    link = api("GET", "/resources/download", {"path": remote},
               token=token, timeout=a.timeout, retries=a.retries)
    href = link.get("href")
    if not href:
        raise ToolError("No download href returned by the API")
    got = get_file_stream(href, out_path, "Downloading %s" % remote,
                          a.timeout, a.overwrite)
    if a.json:
        out_json({"ok": True, "remote": remote, "local": out_path,
                  "bytes": got})
    else:
        print("Downloaded: %s -> %s (%s)" % (remote, out_path, human_size(got)))
    return 0


def _list_item(i):
    d = {"name": i.get("name"), "type": i.get("type")}
    if i.get("size") is not None:
        d["size"] = i.get("size")
    if i.get("modified"):
        d["modified"] = i.get("modified")
    if i.get("path"):
        d["path"] = i.get("path")
    if i.get("public_url"):
        d["public_url"] = i.get("public_url")
    return d


def _list_recursive(a, token, root):
    """Depth-first listing of every subfolder (100 items per page)."""
    rows = []
    queue = [(root, 0)]
    listed_dirs = 0
    while queue and listed_dirs < 300 and len(rows) < 10000:
        cur, depth = queue.pop(0)
        listed_dirs += 1
        offset = 0
        while True:
            r = api("GET", "/resources",
                    {"path": cur, "limit": 100, "offset": offset},
                    token=token, timeout=a.timeout, retries=a.retries)
            if r.get("type") == "file":
                if offset == 0:
                    rows.append((depth, r))
                break
            emb = r.get("_embedded") or {}
            items = emb.get("items") or []
            for i in items:
                rows.append((depth + 1, i))
                if i.get("type") == "dir":
                    queue.append((i.get("path"), depth + 1))
            if len(items) < 100:
                break
            offset += 100
    if a.json:
        out_json({"ok": True, "path": root, "recursive": True,
                  "total": len(rows),
                  "items": [dict(_list_item(i), depth=d) for d, i in rows]})
    else:
        print("Recursive contents of %s (%s items):" % (root, len(rows)))
        for d, i in rows:
            name = i.get("name") or "?"
            if i.get("type") == "dir":
                print("%s[DIR]   %s/" % ("  " * d, name))
            else:
                print("%s%-8s %s" % ("  " * d, human_size(i.get("size")),
                                     name))
    return 0


def cmd_list(a):
    token, _ = require_token(a)
    path = normalize_remote(a.path or "/")
    if getattr(a, "recursive", False):
        return _list_recursive(a, token, path)
    r = api("GET", "/resources", {"path": path, "limit": a.limit,
                                  "offset": a.offset},
            token=token, timeout=a.timeout, retries=a.retries)
    if r.get("type") == "file":
        if a.json:
            out_json({"ok": True, "path": path, "items": [_list_item(r)]})
        else:
            i = _list_item(r)
            print("%s  %s  %s" % (i["name"], human_size(i.get("size")),
                                  i.get("modified") or ""))
        return 0
    emb = r.get("_embedded") or {}
    items = emb.get("items") or []
    total = emb.get("total", len(items))
    if a.json:
        out_json({"ok": True, "path": path, "total": total,
                  "items": [_list_item(i) for i in items]})
    else:
        print("Contents of %s (%s items):" % (path, total))
        for i in sorted(items, key=lambda x: (x.get("type") != "dir",
                                              (x.get("name") or "").lower())):
            name = i.get("name") or "?"
            if i.get("type") == "dir":
                print("  [DIR]   %-40s" % (name + "/"))
            else:
                print("  %-8s %-40s %s" % (human_size(i.get("size")), name,
                                          (i.get("modified") or "")[:19]))
    return 0


def cmd_mkdir(a):
    token, _ = require_token(a)
    path = normalize_remote(a.path)
    if path == "/":
        raise ToolError("Remote path cannot be the disk root")
    ensure_dir(path, token, a.timeout, a.retries)
    if a.json:
        out_json({"ok": True, "created": path})
    else:
        print("Folder ready: %s" % path)
    return 0


def cmd_delete(a):
    token, _ = require_token(a)
    path = normalize_remote(a.path)
    if path == "/":
        raise ToolError("Refusing to delete the disk root")
    r = api("DELETE", "/resources",
            {"path": path,
             "permanently": "true" if a.permanently else "false"},
            token=token, timeout=a.timeout, retries=a.retries)
    if isinstance(r, dict) and r.get("href"):
        wait_operation(r["href"], token)
    if a.json:
        out_json({"ok": True, "deleted": path,
                  "permanently": bool(a.permanently)})
    else:
        dest = "permanently" if a.permanently else "to trash"
        print("Deleted (%s): %s" % (dest, path))
    return 0


def cmd_exists(a):
    token, _ = require_token(a)
    path = normalize_remote(a.path)
    try:
        r = api("GET", "/resources",
                {"path": path, "fields": "type,size,modified"},
                token=token, timeout=a.timeout, retries=a.retries)
        if a.json:
            out_json({"ok": True, "exists": True, "path": path,
                      "type": r.get("type"), "size": r.get("size"),
                      "modified": r.get("modified")})
        else:
            print("EXISTS: %s (%s, %s)" % (path, r.get("type"),
                                           human_size(r.get("size"))))
        return 0
    except ApiError as e:
        if e.status != 404:
            raise
        if a.json:
            out_json({"ok": True, "exists": False, "path": path})
        else:
            print("MISSING: %s" % path)
        return 3


def cmd_publish(a):
    token, _ = require_token(a)
    path = normalize_remote(a.path)
    api("PUT", "/resources/publish", {"path": path}, token=token,
        timeout=a.timeout, retries=a.retries)
    meta = api("GET", "/resources", {"path": path, "fields": "public_url"},
               token=token, timeout=a.timeout, retries=a.retries)
    url = meta.get("public_url")
    if a.json:
        out_json({"ok": True, "path": path, "public_url": url})
    else:
        print("Public URL: %s" % url)
    return 0


def cmd_unpublish(a):
    token, _ = require_token(a)
    path = normalize_remote(a.path)
    api("PUT", "/resources/unpublish", {"path": path}, token=token,
        timeout=a.timeout, retries=a.retries)
    if a.json:
        out_json({"ok": True, "path": path, "public_url": None})
    else:
        print("Unpublished: %s" % path)
    return 0


def cmd_move(a):
    token, _ = require_token(a)
    src, dst = normalize_remote(a.src), normalize_remote(a.dst)
    parent = remote_parent(dst)
    if parent:
        ensure_dir(parent, token, a.timeout, a.retries)
    r = api("POST", "/resources/move",
            {"from": src, "path": dst,
             "overwrite": "true" if a.overwrite else "false"},
            token=token, timeout=a.timeout, retries=a.retries)
    if isinstance(r, dict) and r.get("href"):
        wait_operation(r["href"], token)
    if a.json:
        out_json({"ok": True, "from": src, "to": dst})
    else:
        print("Moved: %s -> %s" % (src, dst))
    return 0


def cmd_copy(a):
    token, _ = require_token(a)
    src, dst = normalize_remote(a.src), normalize_remote(a.dst)
    parent = remote_parent(dst)
    if parent:
        ensure_dir(parent, token, a.timeout, a.retries)
    r = api("POST", "/resources/copy",
            {"from": src, "path": dst,
             "overwrite": "true" if a.overwrite else "false"},
            token=token, timeout=a.timeout, retries=a.retries)
    if isinstance(r, dict) and r.get("href"):
        wait_operation(r["href"], token)
    if a.json:
        out_json({"ok": True, "from": src, "to": dst})
    else:
        print("Copied: %s -> %s" % (src, dst))
    return 0


def cmd_rename(a):
    token, _ = require_token(a)
    path = normalize_remote(a.path)
    if path == "/":
        raise ToolError("Cannot rename the disk root")
    new_name = (a.new_name or "").strip().strip("/")
    if not new_name:
        raise ToolError("New name must not be empty")
    if "/" in new_name or "\\" in new_name:
        raise ToolError("New name must be a plain name without '/' "
                        "(use move for relocation): %r" % a.new_name)
    parent = remote_parent(path) or "/"
    dst = (parent if parent.endswith("/") else parent + "/") + new_name
    r = api("POST", "/resources/move",
            {"from": path, "path": dst,
             "overwrite": "true" if a.overwrite else "false"},
            token=token, timeout=a.timeout, retries=a.retries)
    if isinstance(r, dict) and r.get("href"):
        wait_operation(r["href"], token)
    if a.json:
        out_json({"ok": True, "from": path, "to": dst, "name": new_name})
    else:
        print("Renamed: %s -> %s" % (path, dst))
    return 0


def _trash_item(i):
    d = {"name": i.get("name"), "type": i.get("type")}
    if i.get("path"):
        d["trash_path"] = i.get("path")
    if i.get("origin_path"):
        d["origin_path"] = i.get("origin_path")
    if i.get("size") is not None:
        d["size"] = i.get("size")
    if i.get("modified"):
        d["modified"] = i.get("modified")
    return d


def cmd_trash_list(a):
    token, _ = require_token(a)
    path = normalize_trash(a.path or "/")
    r = api("GET", "/trash/resources",
            {"path": path, "limit": a.limit, "offset": a.offset},
            token=token, timeout=a.timeout, retries=a.retries)
    if r.get("type") == "file":
        if a.json:
            out_json({"ok": True, "path": path, "items": [_trash_item(r)]})
        else:
            i = _trash_item(r)
            print("%s  %s  from: %s" % (i.get("name"),
                                        human_size(i.get("size")),
                                        i.get("origin_path") or "?"))
        return 0
    emb = r.get("_embedded") or {}
    items = emb.get("items") or []
    total = emb.get("total", len(items))
    if a.json:
        out_json({"ok": True, "path": path, "total": total,
                  "items": [_trash_item(i) for i in items]})
    else:
        print("Trash contents %s (%s items):" % (path, total))
        if not items:
            print("  (empty)")
        for i in sorted(items, key=lambda x: (x.get("type") != "dir",
                                              (x.get("name") or "").lower())):
            name = i.get("name") or "?"
            tpath = i.get("path") or (path.rstrip("/") + "/" + name)
            origin = i.get("origin_path") or "-"
            if i.get("type") == "dir":
                print("  [DIR]   %-40s at %s  (from %s)" %
                      (name + "/", tpath, origin))
            else:
                print("  %-8s %-40s at %s  (from %s)" %
                      (human_size(i.get("size")), name, tpath, origin))
        if items:
            print("(permanently delete: trash-delete <path>; "
                  "restore: trash-restore <path>)")
    return 0


def cmd_trash_delete(a):
    token, _ = require_token(a)
    path = normalize_trash(a.path)
    if path == "trash:/":
        raise ToolError("Refusing to delete the whole trash; use empty-trash")
    real = resolve_trash_path(path, token, a.timeout, a.retries)
    r = api("DELETE", "/trash/resources", {"path": real},
            token=token, timeout=a.timeout, retries=a.retries)
    if isinstance(r, dict) and r.get("href"):
        wait_operation(r["href"], token)
    if a.json:
        out_json({"ok": True, "requested": path, "deleted_permanently": real})
    else:
        note = "" if real == path else "  (resolved from %s)" % path
        print("Deleted permanently from trash: %s%s" % (real, note))
    return 0


def cmd_trash_restore(a):
    token, _ = require_token(a)
    path = normalize_trash(a.path)
    if path == "trash:/":
        raise ToolError("Pick a specific item; see trash-list")
    real = resolve_trash_path(path, token, a.timeout, a.retries)
    params = {"path": real,
              "overwrite": "true" if a.overwrite else "false"}
    if a.name:
        params["name"] = a.name
    r = api("PUT", "/trash/resources/restore", params,
            token=token, timeout=a.timeout, retries=a.retries)
    if isinstance(r, dict) and r.get("href"):
        wait_operation(r["href"], token)
    if a.json:
        out_json({"ok": True, "restored_from": real, "requested": path,
                  "new_name": a.name, "overwritten": bool(a.overwrite)})
    else:
        extra = " as '%s'" % a.name if a.name else ""
        note = " (overwrote existing)" if a.overwrite else ""
        print("Restored from trash%s: %s%s" % (extra, real, note))
    return 0


def cmd_empty_trash(a):
    token, _ = require_token(a)
    r = api("DELETE", "/trash/resources", None,
            token=token, timeout=a.timeout, retries=a.retries)
    if isinstance(r, dict) and r.get("href"):
        wait_operation(r["href"], token)
    if a.json:
        out_json({"ok": True, "emptied": True})
    else:
        print("Trash emptied.")
    return 0


def cmd_save_url(a):
    token, _ = require_token(a)
    remote = normalize_remote(a.remote)
    if remote == "/":
        raise ToolError("Remote path cannot be the disk root")
    parent = remote_parent(remote)
    if parent:
        ensure_dir(parent, token, a.timeout, a.retries)
    r = api("POST", "/resources/upload",
            {"url": a.url, "path": remote,
             "overwrite": "true" if a.overwrite else "false"},
            token=token, timeout=a.timeout, retries=a.retries)
    if isinstance(r, dict) and r.get("href"):
        eprint("Waiting for Yandex to fetch the URL ...")
        wait_operation(r["href"], token, timeout=a.wait)
    if a.json:
        out_json({"ok": True, "url": a.url, "remote": remote})
    else:
        print("Saved from URL: %s -> %s" % (a.url, remote))
    return 0


def cmd_auth_url(a):
    cid, _ = client_credentials(a)
    url = ("%s?response_type=code&client_id=%s"
           % (OAUTH_AUTHORIZE, cid))
    if getattr(a, "scope", None):
        url += "&scope=" + urllib.parse.quote(a.scope, safe="")
    if a.json:
        out_json({"ok": True, "authorization_url": url})
    else:
        print("1) Open this URL and log in with the Yandex account that owns "
              "the Disk:")
        print("   %s" % url)
        print("2) Allow access, copy the one-time code from the redirect URL "
              "(?code=...) and run:")
        print("   python3 %s auth-code <CODE>" % os.path.basename(sys.argv[0]))
        print("Note: the app must have a Redirect URI configured. Otherwise "
              "use: auth-device")
    return 0


def cmd_auth_code(a):
    cid, sec = client_credentials(a)
    status, d = oauth_post(OAUTH_TOKEN_URL, {
        "grant_type": "authorization_code",
        "code": a.code, "client_id": cid, "client_secret": sec})
    if status >= 400 or d.get("error"):
        raise AuthError("Code exchange failed: HTTP %s %s %s" % (
            status, d.get("error", ""), d.get("error_description", "")))
    handle_oauth_result(a, d, "authorization_code")
    return 0


def cmd_auth_device(a):
    cid, sec = client_credentials(a)
    status, d = oauth_post(OAUTH_DEVICE_CODE_URL, {"client_id": cid})
    if status >= 400 or d.get("error"):
        raise AuthError("Device flow could not start: HTTP %s %s %s" % (
            status, d.get("error", ""), d.get("error_description", "")))
    device_code = d.get("device_code")
    user_code = d.get("user_code")
    vurl = d.get("verification_url") or "https://ya.ru/device"
    interval = int(d.get("interval") or 5)
    expires_in = int(d.get("expires_in") or 300)
    if not user_code:
        raise ToolError("Unexpected device-code response: %s" %
                        json.dumps(d, ensure_ascii=False)[:200])
    eprint("1) Open: %s" % vurl)
    eprint("2) Enter code: %s" % user_code)
    eprint("3) Log in with the Yandex account that owns the Disk and allow "
           "access.")
    eprint("Waiting for approval (code valid for %s s) ..." % expires_in)
    deadline = time.time() + expires_in
    polls = 0
    while time.time() < deadline:
        time.sleep(interval)
        status, td = oauth_post(OAUTH_TOKEN_URL, {
            "grant_type": "device_code", "code": device_code,
            "client_id": cid, "client_secret": sec}, retries=1)
        if status == 200 and td.get("access_token"):
            handle_oauth_result(a, td, "device_code")
            return 0
        err = td.get("error", "")
        if err == "authorization_pending":
            polls += 1
            if polls % 6 == 0:
                eprint("  ... still waiting for approval")
            continue
        if err == "slow_down":
            interval += 5
            continue
        if err in ("expired_token", "invalid_grant"):
            raise AuthError("Device code expired; run auth-device again.")
        raise AuthError("Device flow failed: HTTP %s %s %s" % (
            status, err, td.get("error_description", "")))
    raise NetworkError("Timed out waiting for user approval "
                       "(device code expired).")


def _load_refresh_token(a):
    rt = getattr(a, "refresh_token", None)
    if rt:
        return rt
    env = os.environ.get("YANDEX_REFRESH_TOKEN")
    if env:
        return env
    for p in (os.path.join(os.getcwd(), "yandex_auth.json"),
              os.path.expanduser("~/.config/yandex-disk-tool/auth.json")):
        if os.path.isfile(p):
            try:
                with open(p, "r", encoding="utf-8") as f:
                    d = json.load(f)
                if d.get("refresh_token"):
                    return d["refresh_token"]
            except (OSError, ValueError):
                pass
    return None


def cmd_auth_refresh(a):
    cid, sec = client_credentials(a)
    rt = _load_refresh_token(a)
    if not rt:
        raise AuthError("No refresh token found. Pass --refresh-token TOKEN "
                        "or store yandex_auth.json first (auth-code / "
                        "auth-device).")
    status, d = oauth_post(OAUTH_TOKEN_URL, {
        "grant_type": "refresh_token", "refresh_token": rt,
        "client_id": cid, "client_secret": sec})
    if status >= 400 or d.get("error"):
        raise AuthError("Refresh failed: HTTP %s %s %s" % (
            status, d.get("error", ""), d.get("error_description", "")))
    if not d.get("refresh_token"):
        d["refresh_token"] = rt          # Yandex may return the same one
    handle_oauth_result(a, d, "refresh_token")
    return 0


# --------------------------------------------------------------------------
# CLI
# --------------------------------------------------------------------------

DISPATCH = {
    "info": cmd_info, "upload": cmd_upload, "download": cmd_download,
    "list": cmd_list, "mkdir": cmd_mkdir, "delete": cmd_delete,
    "exists": cmd_exists, "publish": cmd_publish, "unpublish": cmd_unpublish,
    "move": cmd_move, "copy": cmd_copy, "rename": cmd_rename,
    "save-url": cmd_save_url, "trash-list": cmd_trash_list,
    "trash-delete": cmd_trash_delete, "trash-restore": cmd_trash_restore,
    "empty-trash": cmd_empty_trash,
    "auth-url": cmd_auth_url, "auth-code": cmd_auth_code,
    "auth-device": cmd_auth_device, "auth-refresh": cmd_auth_refresh,
}

EPILOG = """examples:
  %(prog)s info
  %(prog)s upload proje.zip
  %(prog)s upload proje.zip --remote /yedekler/proje.zip --overwrite
  %(prog)s download /deneme.zip
  %(prog)s list /
  %(prog)s mkdir /yedekler
  %(prog)s delete /eski.zip --permanently
  %(prog)s rename /deneme.zip yeni.zip
  %(prog)s list / --recursive
  %(prog)s trash-list
  %(prog)s trash-restore trash:/deneme.zip
  %(prog)s trash-delete trash:/deneme.zip
  %(prog)s empty-trash
  %(prog)s publish /proje.zip
  %(prog)s save-url https://example.com/dosya.zip /arsiv/dosya.zip
  %(prog)s auth-device

token discovery: --token | YANDEX_DISK_TOKEN env | yandex_token.txt |
  token.txt | yandex_auth.json | ~/.yandex_disk_token |
  ~/.config/yandex-disk-tool/token.txt
exit codes: 0 ok | 1 usage | 2 auth | 3 not found | 4 conflict/exists |
  5 quota | 6 network"""


def add_common(p):
    # default=SUPPRESS: a flag given BEFORE the subcommand is not clobbered
    # by subparser defaults (standard argparse parents pitfall).
    p.add_argument("-t", "--token", default=argparse.SUPPRESS,
                   help="Yandex OAuth token (default: $YANDEX_DISK_TOKEN or "
                        "yandex_token.txt)")
    p.add_argument("--json", action="store_true", default=argparse.SUPPRESS,
                   help="print machine-readable JSON to stdout")
    p.add_argument("--timeout", type=int, default=argparse.SUPPRESS,
                   help="per-call timeout in seconds (default: %s)"
                        % DEFAULT_TIMEOUT)
    p.add_argument("--retries", type=int, default=argparse.SUPPRESS,
                   help="API call attempts (default: %s)" % DEFAULT_RETRIES)
    p.add_argument("--client-id", default=argparse.SUPPRESS,
                   help="OAuth client id (default: built-in app id)")
    p.add_argument("--client-secret", default=argparse.SUPPRESS,
                   help="OAuth client secret (default: built-in app secret)")
    p.add_argument("-q", "--quiet", action="store_true",
                   default=argparse.SUPPRESS,
                   help="suppress progress output on stderr")


def build_parser():
    common = argparse.ArgumentParser(add_help=False)
    add_common(common)

    parser = argparse.ArgumentParser(
        prog="yandex_tool.py",
        description="Yandex Disk CLI (upload / download / manage files), "
                    "zero dependencies, AI-agent friendly.",
        epilog=EPILOG, parents=[common],
        formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--version", action="version",
                        version="%(prog)s " + VERSION)
    sub = parser.add_subparsers(dest="cmd", metavar="COMMAND")

    sp = sub.add_parser("info", parents=[common],
                        help="show disk quota (total/used/free) and user")
    sp = sub.add_parser("upload", parents=[common],
                        help="upload a local file to the Disk")
    sp.add_argument("local", help="local file path (e.g. proje.zip)")
    sp.add_argument("-r", "--remote", default=None,
                    help="remote path (default: /<local file name>)")
    sp.add_argument("--overwrite", action="store_true",
                    help="overwrite the remote file if it exists")

    sp = sub.add_parser("download", parents=[common],
                        help="download a file from the Disk")
    sp.add_argument("remote", help="remote path (e.g. /deneme.zip)")
    sp.add_argument("-o", "--out", default=None,
                    help="local output path (default: file name in cwd)")
    sp.add_argument("--overwrite", action="store_true",
                    help="overwrite the local file if it exists")

    sp = sub.add_parser("list", parents=[common],
                        help="list a remote folder")
    sp.add_argument("path", nargs="?", default="/", help="remote folder path")
    sp.add_argument("-R", "--recursive", action="store_true",
                    help="also list every subfolder (tree view)")
    sp.add_argument("--limit", type=int, default=100)
    sp.add_argument("--offset", type=int, default=0)

    sp = sub.add_parser("mkdir", parents=[common],
                        help="create a remote folder (with parents)")
    sp.add_argument("path", help="remote folder path")

    sp = sub.add_parser("delete", parents=[common],
                        help="delete a remote file/folder (to trash)")
    sp.add_argument("path", help="remote path")
    sp.add_argument("--permanently", action="store_true",
                    help="skip the trash and delete permanently")

    sp = sub.add_parser("exists", parents=[common],
                        help="check whether a remote path exists")
    sp.add_argument("path", help="remote path")

    sp = sub.add_parser("publish", parents=[common],
                        help="publish a file/folder and print its public URL")
    sp.add_argument("path", help="remote path")

    sp = sub.add_parser("unpublish", parents=[common],
                        help="remove public access from a file/folder")
    sp.add_argument("path", help="remote path")

    sp = sub.add_parser("move", parents=[common],
                        help="move/rename a remote file/folder")
    sp.add_argument("src", help="source path")
    sp.add_argument("dst", help="destination path")
    sp.add_argument("--overwrite", action="store_true")

    sp = sub.add_parser("copy", parents=[common],
                        help="copy a remote file/folder")
    sp.add_argument("src", help="source path")
    sp.add_argument("dst", help="destination path")
    sp.add_argument("--overwrite", action="store_true")

    sp = sub.add_parser("rename", parents=[common],
                        help="rename a remote file/folder in place")
    sp.add_argument("path", help="remote path")
    sp.add_argument("new_name", help="new name (plain name, no '/')")
    sp.add_argument("--overwrite", action="store_true",
                    help="replace an existing item with the new name")

    sp = sub.add_parser("trash-list", parents=[common],
                        help="list the trash contents")
    sp.add_argument("path", nargs="?", default="/",
                    help="path inside the trash (default: trash root)")
    sp.add_argument("--limit", type=int, default=100)
    sp.add_argument("--offset", type=int, default=0)

    sp = sub.add_parser("trash-delete", parents=[common],
                        help="permanently delete one item from the trash")
    sp.add_argument("path", help="trash path (e.g. trash:/deneme.zip -- "
                                 "see trash-list)")

    sp = sub.add_parser("trash-restore", parents=[common],
                        help="restore an item from the trash")
    sp.add_argument("path", help="trash path (e.g. trash:/deneme.zip)")
    sp.add_argument("--name", default=None,
                    help="restore under a different name")
    sp.add_argument("--overwrite", action="store_true",
                    help="replace an existing item at the restore location")

    sp = sub.add_parser("empty-trash", parents=[common],
                        help="permanently delete EVERYTHING in the trash")

    sp = sub.add_parser("save-url", parents=[common],
                        help="fetch a web URL directly onto the Disk "
                             "(no local download)")
    sp.add_argument("url", help="http(s) URL to fetch")
    sp.add_argument("remote", help="remote path to create, e.g. /arsiv/x.zip")
    sp.add_argument("--overwrite", action="store_true")
    sp.add_argument("--wait", type=int, default=DEFAULT_OP_TIMEOUT,
                    help="seconds to wait for the server-side fetch")

    sp = sub.add_parser("auth-url", parents=[common],
                        help="print the OAuth authorization URL")
    sp.add_argument("--scope", default=None,
                    help="extra OAuth scopes (e.g. cloud_api.disk)")

    sp = sub.add_parser("auth-code", parents=[common],
                        help="exchange a one-time OAuth code for tokens")
    sp.add_argument("code", help="code from the redirect URL (?code=...)")
    sp.add_argument("--no-save", action="store_true",
                    help="do not write yandex_token.txt / yandex_auth.json")

    sp = sub.add_parser("auth-device", parents=[common],
                        help="device-code flow: user approves in a browser, "
                             "this waits and stores the token")
    sp.add_argument("--no-save", action="store_true",
                    help="do not write yandex_token.txt / yandex_auth.json")

    sp = sub.add_parser("auth-refresh", parents=[common],
                        help="refresh the access token using the refresh "
                             "token")
    sp.add_argument("--refresh-token", default=None)
    sp.add_argument("--no-save", action="store_true")

    return parser


def main(argv):
    global _QUIET
    parser = build_parser()
    a = parser.parse_args(argv)
    # defaults for SUPPRESS-ed common flags
    a.token = getattr(a, "token", None)
    a.json = getattr(a, "json", False)
    a.timeout = getattr(a, "timeout", DEFAULT_TIMEOUT)
    a.retries = getattr(a, "retries", DEFAULT_RETRIES)
    a.client_id = getattr(a, "client_id", None)
    a.client_secret = getattr(a, "client_secret", None)
    a.quiet = getattr(a, "quiet", False)
    _QUIET = a.quiet

    if not a.cmd:
        parser.print_help()
        return 1
    try:
        return DISPATCH[a.cmd](a)
    except ToolError as e:
        if a.json:
            out_json({"ok": False, "error": {"message": str(e),
                                             "exit_code": e.exit_code}})
        else:
            eprint("ERROR: %s" % e)
        return e.exit_code
    except KeyboardInterrupt:
        eprint("Interrupted.")
        return 130


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
