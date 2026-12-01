#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gdrive_tool.py — Google Drive komut satırı aracı (OAuth EKRANI YOK).

Google Drive dosya işlemlerini AI ajanlarına (GLM, Claude, GPT vb.) kod
yazmadan yaptıran tek dosyalık, SIFIR BAĞIMLILIKLI (yalnızca Python 3.7+
standart kütüphanesi) CLI.

Kimlik doğrulama (kullanıcıya OAuth client kurulumu YAPTIRMAZ):
  A) Hazır access token (ya29....)  — gdrive_token.txt / GDRIVE_TOKEN / --token
  B) Tarayıcı cookie'leri            — gdrive_cookies.txt / GDRIVE_COOKIES /
                                        --cookies-file
     Araç, cookie'yi accounts.google.com "iframerpc issueToken" çağrısıyla
     GERÇEK bir OAuth access token'a çevirir (Google Cloud SDK birinci parti
     client'ı + drive scope; canlı API testleriyle doğrulandı). İlk kullanımda
     tek seferlik "İzin ver" gerekebilir: `consent-url` komutuna bakın.
  Token sırası: --token > GDRIVE_TOKEN > gdrive_token.txt > önbellek > mint.

Çıkış kodları: 0 ok | 1 genel | 2 auth | 3 bulunamadı | 4 çakışma | 6 ağ/sunucu

Örnekler:
  python3 gdrive_tool.py auth-test
  python3 gdrive_tool.py info
  python3 gdrive_tool.py list /
  python3 gdrive_tool.py list /deneme --long
  python3 gdrive_tool.py mkdir /deneme
  python3 gdrive_tool.py upload deneme.zip /deneme/deneme.zip
  python3 gdrive_tool.py download /deneme/deneme.zip .
  python3 gdrive_tool.py rename /deneme/deneme.zip arsiv.zip
  python3 gdrive_tool.py move /deneme/arsiv.zip /yedekler
  python3 gdrive_tool.py rm /deneme/deneme.zip          # çöpe at
  python3 gdrive_tool.py rm /deneme/deneme.zip --hard   # kalıcı sil
  python3 gdrive_tool.py trash-list
  python3 gdrive_tool.py empty-trash
  python3 gdrive_tool.py consent-url
"""

import argparse
import json
import mimetypes
import os
import re
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

VERSION = "1.0.0"

V3 = "https://www.googleapis.com/drive/v3"
V2 = "https://www.googleapis.com/drive/v2"
UPLOAD_BASE = "https://www.googleapis.com/upload/drive/v3"
IFRAMERPC = "https://accounts.google.com/o/oauth2/iframerpc"
AUTHORIZE = "https://accounts.google.com/o/oauth2/auth"

# Google Cloud SDK (gcloud) birinci parti client'ı: "drive" scope'u
# iframerpc'de KAYITLI olan tek herkese açık Google client'ı (canlı test edildi).
# GDRIVE_CLIENT_ID / GDRIVE_ORIGIN ile değiştirilebilir.
DEFAULT_CLIENT_ID = "32555940559.apps.googleusercontent.com"
DEFAULT_ORIGIN = "https://developers.google.com"
SCOPE = "https://www.googleapis.com/auth/drive"

FOLDER_MIME = "application/vnd.google-apps.folder"
UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/138.0.7204.49 Safari/537.36")

TIMEOUT = 45
CHUNK = 1024 * 1024
CACHE_FILE = ".gdrive_token_cache.json"

_QUIET = False


# ---------------------------------------------------------------------------
# Hatalar
# ---------------------------------------------------------------------------

class ToolError(Exception):
    exit_code = 1


class AuthError(ToolError):
    exit_code = 2


class NotFoundError(ToolError):
    exit_code = 3


class ConflictError(ToolError):
    exit_code = 4


class NetworkError(ToolError):
    exit_code = 6


def say(msg):
    if not _QUIET:
        print(msg, file=sys.stderr)


# ---------------------------------------------------------------------------
# HTTP temel (yönlendirme izlemez)
# ---------------------------------------------------------------------------

class _NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None


_OPENER = urllib.request.build_opener(_NoRedirect)


def http(url, headers=None, data=None, method=None, timeout=TIMEOUT):
    """-> (status, headers_dict, body_bytes)."""
    req = urllib.request.Request(url, data=data, headers=headers or {}, method=method)
    try:
        r = _OPENER.open(req, timeout=timeout)
        return r.status, {k.lower(): v for k, v in r.headers.items()}, r.read()
    except urllib.error.HTTPError as e:
        return e.code, {k.lower(): v for k, v in e.headers.items()}, e.read()
    except urllib.error.URLError as e:
        raise NetworkError("Ağ hatası: %s" % e.reason)
    except TimeoutError:
        raise NetworkError("Zaman aşımı: %s" % url[:90])


def http_follow(url, headers=None, timeout=TIMEOUT):
    """Yönlendirmeleri izleyen GET (GAIA keşfi). -> (status, final_url, body)"""
    req = urllib.request.Request(url, headers=headers or {})
    try:
        r = urllib.request.build_opener().open(req, timeout=timeout)
        return r.status, r.url, r.read()
    except urllib.error.HTTPError as e:
        return e.code, getattr(e, "url", url), e.read()
    except Exception as e:
        return 0, url, str(e).encode()


# ---------------------------------------------------------------------------
# Kimlik: cookie yükleme / login_hint / mint
# ---------------------------------------------------------------------------

def cookie_header(d):
    return "; ".join("%s=%s" % (k, v) for k, v in d.items())


def parse_cookies(raw):
    """EditThisCookie JSON dizisi, {domain:{k:v}} JSON'u, k=v metni veya Netscape txt."""
    raw = raw.strip()
    if not raw:
        return {}
    if raw[0] in "[{":
        try:
            j = json.loads(raw)
            out = {}
            if isinstance(j, list):                      # EditThisCookie export
                for c in j:
                    n, v = c.get("name"), c.get("value")
                    if n and v is not None:
                        out[n] = v
            elif isinstance(j, dict):
                if j and all(isinstance(v, dict) for v in j.values()):
                    for dom in j.values():               # {"domain": {k: v}}
                        for k, v in dom.items():
                            out[k] = v
                else:
                    out = {k: str(v) for k, v in j.items()}
            if out:
                return out
        except Exception:
            pass
    out = {}
    for line in raw.splitlines():                        # Netscape txt
        if not line or line.startswith("#") or line.startswith("//"):
            continue
        parts = line.split("\t")
        if len(parts) >= 7:
            out[parts[5]] = parts[6]
    if not out and "=" in raw:                           # k=v; k=v
        for part in raw.split(";"):
            if "=" in part:
                k, v = part.split("=", 1)
                if k.strip():
                    out[k.strip()] = v.strip()
    return out


def load_cookies(path=None):
    """--cookies-file > GDRIVE_COOKIES (metin ya da dosya yolu) > gdrive_cookies.txt/cookies.json"""
    if path:
        try:
            return parse_cookies(open(path, encoding="utf-8").read())
        except Exception as e:
            raise ToolError("Cookie dosyası okunamadı (%s): %s" % (path, e))
    env = os.environ.get("GDRIVE_COOKIES", "").strip()
    if env:
        if os.path.isfile(env):
            return parse_cookies(open(env, encoding="utf-8").read())
        return parse_cookies(env)
    for cand in ("gdrive_cookies.txt", "cookies.json"):
        if os.path.isfile(cand):
            return parse_cookies(open(cand, encoding="utf-8").read())
    return {}


def find_login_hint(cookies):
    """login_hint (GAIA ya da e-posta): GDRIVE_GAIA > gdrive_gaia.txt > myaccount keşfi."""
    env = os.environ.get("GDRIVE_GAIA", "").strip()
    if env:
        return env
    if os.path.isfile("gdrive_gaia.txt"):
        for line in open("gdrive_gaia.txt"):
            line = line.strip()
            if line and not line.startswith("#"):
                return line
    if cookies:
        try:
            st, final, body = http_follow(
                "https://myaccount.google.com/",
                headers={"User-Agent": UA, "Cookie": cookie_header(cookies)})
            if st == 200 and "myaccount" in final:
                m = re.search(r"\b1\d{20}\b", body.decode("utf-8", "replace"))
                if m:
                    return m.group(1)
        except Exception:
            pass
    return None


def save_cache(token, expires_in):
    try:
        json.dump({"token": token,
                   "expires_at": time.time() + int(expires_in or 3599) - 120},
                  open(CACHE_FILE, "w"))
    except Exception:
        pass


def load_cache():
    try:
        d = json.load(open(CACHE_FILE))
        if d.get("token") and d.get("expires_at", 0) > time.time() + 60:
            return d["token"]
    except Exception:
        pass
    return None


def mint_access_token(cookies=None, client_id=None, login_hint=None, origin=None,
                      interactive=True):
    """Cookie -> gerçek OAuth access token (iframerpc issueToken)."""
    cookies = cookies if cookies is not None else load_cookies()
    if not cookies:
        raise AuthError(
            "Cookie yok. gdrive_cookies.txt oluşturun (EditThisCookie JSON'u ya da\n"
            "k=v; k=v metni; SID, HSID, SSID, SAPISID, __Secure-1PSID... dahil)\n"
            "veya hazır token'ı gdrive_token.txt'e yazın.")
    client_id = client_id or os.environ.get("GDRIVE_CLIENT_ID") or DEFAULT_CLIENT_ID
    origin = origin or os.environ.get("GDRIVE_ORIGIN") or DEFAULT_ORIGIN
    login_hint = login_hint or find_login_hint(cookies)
    if not login_hint:
        raise AuthError(
            "login_hint (GAIA) bulunamadı. GDRIVE_GAIA ortam değişkenine hesap\n"
            "numaranızı (21 haneli, 1 ile başlayan sayı) ya da e-postanızı yazın.\n"
            "En kolayı: gpack_console.js çıktısındaki gaia değerini kullanın.")

    params = {
        "action": "issueToken",
        "response_type": "token id_token",
        "client_id": client_id,
        "scope": SCOPE,
        "ss_domain": origin,
        "origin": origin,
        "login_hint": login_hint,
    }
    url = IFRAMERPC + "?" + urllib.parse.urlencode(params)
    status, _, body = http(url, headers={
        "User-Agent": UA,
        "Cookie": cookie_header(cookies),
        "Referer": "https://accounts.google.com/o/oauth2/iframe",
        "X-Requested-With": "XmlHttpRequest",
        "Sec-Fetch-Mode": "cors",
        "Accept": "*/*",
    })
    text = body.decode("utf-8", "replace")
    try:
        j = json.loads(text)
    except Exception:
        j = {}
    tok = j.get("access_token") or j.get("accessToken") or j.get("token")
    if status == 200 and tok:
        save_cache(tok, j.get("expires_in") or j.get("expiresIn") or 3599)
        return tok

    err = "%s: %s" % (j.get("error", "HTTP %s" % status),
                      j.get("error_description") or j.get("detail") or text[:160])
    low = text.lower()
    if "login_hint" in low:
        msg = ("Mint başarısız — oturum cookie'si ölmüş ya da login_hint yanlış.\n"
               "  Hata: %s\n"
               "  → Güncel cookie export'u alın (tarayıcıdan ÇIKIŞ YAPMAYIN)." % err)
    elif "consent" in low or "authorized" in low or "grant" in low or "access_denied" in low:
        msg = ("Mint başarısız — bu hesap için tek seferlik izin gerekiyor.\n"
               "  Hata: %s\n"
               "  → `python3 gdrive_tool.py consent-url` adresini tarayıcıda açıp\n"
               "     İzin ver'e bir kez basın, sonra tekrar deneyin." % err)
    elif "restricted_client" in low:
        msg = ("Mint başarısız — client/scope kayıtlı değil (GDRIVE_CLIENT_ID "
               "değişmiş olabilir).\n  Hata: %s" % err)
    else:
        msg = "Mint başarısız: %s" % err
    if interactive:
        say(msg)
    raise AuthError(msg)


def get_access_token(token_arg=None):
    """Öncelik: --token > GDRIVE_TOKEN > gdrive_token.txt > önbellek > mint."""
    if token_arg:
        return token_arg
    env = os.environ.get("GDRIVE_TOKEN", "").strip()
    if env:
        return env
    for f in ("gdrive_token.txt", "token.txt"):
        if os.path.isfile(f):
            for line in open(f):
                line = line.strip()
                if line and not line.startswith("#"):
                    return line
    cached = load_cache()
    if cached:
        return cached
    return mint_access_token()


# ---------------------------------------------------------------------------
# Drive v3 istemcisi
# ---------------------------------------------------------------------------

def api_error_text(status, body):
    try:
        e = json.loads(body.decode("utf-8", "replace")).get("error", {})
        msg = e.get("message") or body.decode("utf-8", "replace")[:200]
        reason = (e.get("errors") or [{}])[0].get("reason", "")
        return "HTTP %s %s %s" % (status, reason, msg)
    except Exception:
        return "HTTP %s %s" % (status, body[:150])


def v3(method, path, token, params=None, body=None, content_type=None):
    url = V3 + path
    if params:
        url += "?" + urllib.parse.urlencode(params)
    headers = {"Authorization": "Bearer " + token, "User-Agent": UA}
    data = None
    if body is not None:
        data = body if isinstance(body, bytes) else json.dumps(body).encode()
        headers["Content-Type"] = content_type or "application/json; charset=UTF-8"
    status, _, resp = http(url, headers=headers, data=data, method=method)
    if status in (200, 201, 204):
        if not resp:
            return {}
        try:
            return json.loads(resp.decode("utf-8", "replace"))
        except Exception:
            return {"_raw": resp.decode("utf-8", "replace")}
    if status == 401:
        if load_cookies():                      # token ölmüş → bir kez yeniden mint
            say("token süresi dolmuş, cookie ile yenileniyor...")
            new = mint_access_token(interactive=False)
            return v3(method, path, new, params, body, content_type)
        raise AuthError("401 — token geçersiz/süresi dolmuş. Yeni token gerekli "
                        "(gdrive_token.txt ya da güncel cookie).")
    if status == 404:
        raise NotFoundError(api_error_text(status, resp))
    raise ToolError(api_error_text(status, resp))


# ---------------------------------------------------------------------------
# Yardımcılar: yol çözümleme
# ---------------------------------------------------------------------------

_ID_RE = re.compile(r"^[-_a-zA-Z0-9]{25,}$")


def is_drive_id(s):
    return bool(_ID_RE.match(s or "")) and ("-" in s)


def _q_escape(s):
    return s.replace("\\", "\\\\").replace("'", "\\'")


def resolve_path(token, path):
    """'/a/b/c' -> dosya/klasör ID'si. Son parça ID görünümündeyse doğrudan kullanılır."""
    path = (path or "/").strip()
    if path in ("", "/"):
        return "root"
    parts = [p for p in path.split("/") if p]
    cur = "root"
    for i, seg in enumerate(parts):
        if i == len(parts) - 1 and is_drive_id(seg):
            return seg
        q = "name = '%s' and '%s' in parents and trashed = false" % (_q_escape(seg), cur)
        d = v3("GET", "/files", token, params={
            "q": q, "fields": "files(id,name,mimeType)", "pageSize": 5,
            "supportsAllDrives": "true", "includeItemsFromAllDrives": "true"})
        files = d.get("files", [])
        if not files:
            raise NotFoundError("Bulunamadı: '%s' (yol: %s)" % (seg, path))
        if len(files) > 1:
            say("Uyarı: '%s' adında %d öğe var, ilki kullanılıyor." % (seg, len(files)))
        cur = files[0]["id"]
    return cur


def ensure_folder(token, path, create=True):
    """'/a/b' klasör ID'si; create=True ise eksik parçaları oluşturur."""
    path = (path or "/").strip()
    if path in ("", "/"):
        return "root"
    parts = [p for p in path.split("/") if p]
    cur = "root"
    for seg in parts:
        q = ("name = '%s' and mimeType = '%s' and '%s' in parents and trashed = false"
             % (_q_escape(seg), FOLDER_MIME, cur))
        d = v3("GET", "/files", token, params={
            "q": q, "fields": "files(id,name)", "pageSize": 2,
            "supportsAllDrives": "true", "includeItemsFromAllDrives": "true"})
        files = d.get("files", [])
        if files:
            cur = files[0]["id"]
        elif create:
            d2 = v3("POST", "/files", token, params={"supportsAllDrives": "true"},
                    body={"name": seg, "mimeType": FOLDER_MIME, "parents": [cur]})
            say("klasör oluşturuldu: %s" % "/".join(parts[:parts.index(seg) + 1]))
            cur = d2["id"]
        else:
            raise NotFoundError("Klasör bulunamadı: '%s' (%s)" % (seg, path))
    return cur


def human_size(n):
    try:
        n = int(n)
    except (TypeError, ValueError):
        return "-"
    for unit in ("B", "KB", "MB", "GB", "TB"):
        if n < 1024 or unit == "TB":
            return ("%d %s" % (n, unit)) if unit in ("B",) else ("%.1f %s" % (n, unit))
        n /= 1024.0
    return str(n)


# ---------------------------------------------------------------------------
# Komutlar
# ---------------------------------------------------------------------------

def cmd_auth_test(args):
    print("=== GDRIVE auth-test ===")
    tok = None
    print("[1] Hazır token   : ", end="")
    env = os.environ.get("GDRIVE_TOKEN", "").strip()
    f1 = os.path.isfile("gdrive_token.txt") or os.path.isfile("token.txt")
    if args.token or env or f1:
        try:
            tok = get_access_token(args.token)
            print("VAR (%s...)" % tok[:14])
        except ToolError as e:
            print("ALINAMADI: %s" % str(e).splitlines()[0][:120])
    else:
        print("yok")
    print("[2] Önbellek      : ", end="")
    c = load_cache()
    print("VAR (%s...)" % c[:14] if c else "yok")
    if not tok:
        tok = c
    print("[3] Cookie kaynağı: ", end="")
    ck = load_cookies(args.cookies_file)
    if ck:
        gerekli = [k for k in ("SID", "HSID", "SSID", "SAPISID", "__Secure-1PSID") if k in ck]
        print("VAR — %d çerez (oturum anahtarları: %s)" % (len(ck), ", ".join(gerekli) or "EKSİK!"))
    else:
        print("yok")
    print("[4] login_hint    : ", end="")
    hint = find_login_hint(ck)
    print(hint or "bulunamadı")
    if not tok and ck:
        print("[5] Cookie→token mint deneniyor...")
        try:
            tok = mint_access_token(ck)
            print("    BAŞARILI — token: %s..." % tok[:20])
        except ToolError as e:
            print("     " + str(e).replace("\n", "\n     ")[:700])
    if tok:
        print("[6] Drive v3 doğrulama:")
        try:
            d = v3("GET", "/about", tok, params={"fields": "user,storageQuota"})
            u = d.get("user", {})
            sq = d.get("storageQuota", {})
            print("    Kullanıcı : %s (%s)" % (u.get("emailAddress", "?"),
                                               u.get("displayName", "?")))
            limit = int(sq.get("limit", 0) or 0)
            print("    Depolama  : %s / %s" % (human_size(sq.get("usage", 0)),
                                               human_size(limit) if limit else "sınırsız"))
            print("\n>>> KİLİT AÇIK: tüm yetenekler kullanılabilir. <<<")
            return 0
        except ToolError as e:
            print("     " + str(e)[:300])
    print("\nSonuç: çalışan kimlik yok.")
    print("Yapılacaklar: 1) gpack_console.js'i accounts.google.com ve drive.google.com'da")
    print("çalıştırıp GPACK çıktısını verin; 2) ya da cookie export'unuzu")
    print("gdrive_cookies.txt'e kaydedin; 3) ya da token'ı gdrive_token.txt'e yazın.")
    return 2


def cmd_info(args):
    tok = get_access_token(args.token)
    d = v3("GET", "/about", tok, params={"fields": "user,storageQuota"})
    u, sq = d.get("user", {}), d.get("storageQuota", {})
    print("Hesap    : %s (%s)" % (u.get("emailAddress", "?"), u.get("displayName", "?")))
    limit = int(sq.get("limit", 0) or 0)
    print("Depolama : %s kullanılıyor / %s" % (human_size(sq.get("usage", 0)),
                                               human_size(limit) if limit else "sınırsız"))
    if args.path and args.path.strip() not in ("", "/"):
        fid = resolve_path(tok, args.path)
        f = v3("GET", "/files/" + fid, tok, params={
            "fields": "id,name,mimeType,size,modifiedTime,createdTime,parents,trashed",
            "supportsAllDrives": "true"})
        print("\nDosya     : %s" % args.path)
        print("  ID      : %s" % f.get("id"))
        print("  Tür     : %s" % ("klasör" if f.get("mimeType") == FOLDER_MIME else f.get("mimeType")))
        print("  Boyut   : %s" % human_size(f.get("size")))
        print("  Değişim : %s" % f.get("modifiedTime"))
        print("  Çöpte   : %s" % ("EVET" if f.get("trashed") else "hayır"))
    return 0


def _print_tree(files, long_mode):
    if not files:
        print("(boş)")
        return
    w = max(len(f.get("name", "")) for f in files)
    for f in files:
        is_dir = f.get("mimeType") == FOLDER_MIME
        mark = "DIR  " if is_dir else "     "
        if long_mode:
            print("%s%-*s  %10s  %s  %s" % (
                mark, w, f.get("name", ""), human_size(f.get("size")),
                (f.get("modifiedTime") or "")[:19].replace("T", " "), f.get("id", "")))
        else:
            print("%s%s%s" % (mark, f.get("name", ""), "/" if is_dir else ""))


def _list_children(token, folder_id):
    out, page = [], None
    while True:
        params = {
            "q": "'%s' in parents and trashed = false" % folder_id,
            "fields": "files(id,name,mimeType,size,modifiedTime),nextPageToken",
            "pageSize": 200, "orderBy": "folder,name",
            "supportsAllDrives": "true", "includeItemsFromAllDrives": "true",
        }
        if page:
            params["pageToken"] = page
        d = v3("GET", "/files", token, params=params)
        out.extend(d.get("files", []))
        page = d.get("nextPageToken")
        if not page:
            return out


def cmd_list(args):
    tok = get_access_token(args.token)
    fid = resolve_path(tok, args.path)
    meta = v3("GET", "/files/" + fid, tok, params={"fields": "mimeType,name",
                                                   "supportsAllDrives": "true"})
    if meta.get("mimeType") != FOLDER_MIME:
        print("(dosya) %s" % meta.get("name"))
        return 0
    if args.recursive:
        def walk(folder_id, prefix, depth):
            if depth > 12:
                say("(derinlik sınırı)")
                return
            for it in _list_children(tok, folder_id):
                print("%s%s%s" % (prefix, it.get("name"),
                                  "/" if it.get("mimeType") == FOLDER_MIME else ""))
                if it.get("mimeType") == FOLDER_MIME:
                    walk(it["id"], prefix + "  ", depth + 1)
        print("%s/" % (args.path.rstrip("/") or "/"))
        walk(fid, "  ", 0)
    else:
        _print_tree(_list_children(tok, fid), args.long)
    return 0


def cmd_mkdir(args):
    tok = get_access_token(args.token)
    path = args.path.strip()
    if path in ("", "/"):
        raise ToolError("Kök klasör zaten var.")
    ensure_folder(tok, path, create=True)
    print("HAZIR: %s" % path)
    return 0


def cmd_upload(args):
    tok = get_access_token(args.token)
    local = args.local
    if not os.path.isfile(local):
        raise NotFoundError("Yerel dosya yok: %s" % local)
    remote = (args.remote or "").strip() or "/"
    name = os.path.basename(local)
    if remote.endswith("/"):
        parent_path, fname = remote, name
    elif "/" in remote:
        parent_path, fname = remote.rsplit("/", 1)
    else:
        parent_path, fname = "", remote
    if not fname:
        fname = name
    parent_id = ensure_folder(tok, parent_path, create=args.mkdirs)
    size = os.path.getsize(local)
    mime = mimetypes.guess_type(fname)[0] or "application/octet-stream"
    meta = {"name": fname, "parents": [parent_id]}
    dest = (("/" + parent_path.strip("/") + "/" + fname) if parent_path.strip("/")
            else "/" + fname)

    t0 = time.time()
    if size <= 5 * 1024 * 1024:
        data = open(local, "rb").read()
        boundary = "gdriveToolBoundary%d" % int(time.time())
        body = (("--%s\r\nContent-Type: application/json; charset=UTF-8\r\n\r\n" % boundary).encode()
                + json.dumps(meta).encode()
                + ("\r\n--%s\r\nContent-Type: %s\r\n\r\n" % (boundary, mime)).encode()
                + data
                + ("\r\n--%s--\r\n" % boundary).encode())
        status, _, resp = http(
            UPLOAD_BASE + "/files?" + urllib.parse.urlencode(
                {"uploadType": "multipart", "supportsAllDrives": "true"}),
            headers={"Authorization": "Bearer " + tok, "User-Agent": UA,
                     "Content-Type": "multipart/related; boundary=" + boundary},
            data=body, method="POST")
        if status not in (200, 201):
            raise ToolError("Yükleme başarısız: " + api_error_text(status, resp))
        try:
            jid = json.loads(resp.decode("utf-8", "replace")).get("id")
        except Exception:
            jid = "?"
    else:
        status, hdrs, resp = http(
            UPLOAD_BASE + "/files?" + urllib.parse.urlencode(
                {"uploadType": "resumable", "supportsAllDrives": "true"}),
            headers={"Authorization": "Bearer " + tok, "User-Agent": UA,
                     "Content-Type": "application/json; charset=UTF-8",
                     "X-Upload-Content-Type": mime,
                     "X-Upload-Content-Length": str(size)},
            data=json.dumps(meta).encode(), method="POST")
        if status not in (200, 201):
            raise ToolError("Yükleme oturumu açılamadı: " + api_error_text(status, resp))
        session_url = hdrs.get("location")
        if not session_url:
            raise ToolError("Yükleme oturum URL'si alınamadı.")
        jid = None
        sent = 0
        step = 8 * 1024 * 1024
        with open(local, "rb") as fh:
            while True:
                chunk = fh.read(step)
                if not chunk:
                    break
                last = sent + len(chunk) == size
                status, _, resp = http(
                    session_url,
                    headers={"Authorization": "Bearer " + tok, "User-Agent": UA,
                             "Content-Type": mime,
                             "Content-Range": "bytes %d-%d/%d" % (sent, sent + len(chunk) - 1, size),
                             "Content-Length": str(len(chunk))},
                    data=chunk, method="PUT")
                if status not in ((200, 201) if last else (200, 201, 308)):
                    raise ToolError("Yükleme kesildi: " + api_error_text(status, resp))
                if status in (200, 201):
                    try:
                        jid = json.loads(resp.decode("utf-8", "replace")).get("id")
                    except Exception:
                        jid = "?"
                sent += len(chunk)
                if not _QUIET:
                    print("\r  %.1f%% (%s / %s)" % (100.0 * sent / size,
                                                    human_size(sent), human_size(size)), end="")
        if not _QUIET:
            print()
    dt = max(time.time() - t0, 0.001)
    print("YÜKLENDİ: %s  (%s, %.1f sn, ~%s/sn)  id=%s" % (
        dest, human_size(size), dt, human_size(size / dt), jid))
    return 0


_EXPORT_MAP = {
    "application/vnd.google-apps.document": (
        "application/vnd.openxmlformats-officedocument.wordprocessingml.document", ".docx"),
    "application/vnd.google-apps.spreadsheet": (
        "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet", ".xlsx"),
    "application/vnd.google-apps.presentation": (
        "application/vnd.openxmlformats-officedocument.presentationml.presentation", ".pptx"),
    "application/vnd.google-apps.drawing": ("image/png", ".png"),
}


def _download_to(url, headers, dest_path, size=None):
    req = urllib.request.Request(url, headers=headers)
    try:
        r = _OPENER.open(req, timeout=TIMEOUT)
    except urllib.error.HTTPError as e:
        raise ToolError("İndirme başarısız: " + api_error_text(e.code, e.read()))
    total = 0
    t0 = time.time()
    with open(dest_path, "wb") as fh:
        while True:
            chunk = r.read(CHUNK)
            if not chunk:
                break
            fh.write(chunk)
            total += len(chunk)
            if size and not _QUIET:
                print("\r  %.1f%% (%s / %s)" % (100.0 * total / int(size),
                                                human_size(total), human_size(size)), end="")
    if size and not _QUIET:
        print()
    return total, time.time() - t0


def cmd_download(args):
    tok = get_access_token(args.token)
    fid = resolve_path(tok, args.remote)
    meta = v3("GET", "/files/" + fid, tok, params={
        "fields": "id,name,mimeType,size", "supportsAllDrives": "true"})
    name = meta.get("name", "dosya")
    dest = args.local or "."
    if os.path.isdir(dest):
        dest = os.path.join(dest, name)
    headers = {"Authorization": "Bearer " + tok, "User-Agent": UA}
    mime = meta.get("mimeType", "")
    if mime in _EXPORT_MAP:
        exp_mime, ext = _EXPORT_MAP[mime]
        if not os.path.splitext(dest)[1]:
            dest += ext
        url = "%s/files/%s/export?%s" % (V3, fid, urllib.parse.urlencode({"mimeType": exp_mime}))
    else:
        url = "%s/files/%s?%s" % (V3, fid, urllib.parse.urlencode(
            {"alt": "media", "supportsAllDrives": "true"}))
    total, dt = _download_to(url, headers, dest, meta.get("size"))
    print("İNDİRİLDİ: %s  (%s, %.1f sn)" % (dest, human_size(total), dt))
    return 0


def cmd_rename(args):
    tok = get_access_token(args.token)
    fid = resolve_path(tok, args.path)
    v3("PATCH", "/files/" + fid, tok, params={"supportsAllDrives": "true"},
       body={"name": args.new_name})
    print("AD DEĞİŞTİ: %s -> %s" % (args.path, args.new_name))
    return 0


def cmd_move(args):
    tok = get_access_token(args.token)
    fid = resolve_path(tok, args.path)
    meta = v3("GET", "/files/" + fid, tok, params={"fields": "parents,name",
                                                   "supportsAllDrives": "true"})
    dest_id = ensure_folder(tok, args.dest, create=False)
    old = ",".join(meta.get("parents", []))
    v3("PATCH", "/files/" + fid, tok, params={
        "addParents": dest_id, "removeParents": old, "supportsAllDrives": "true"}, body={})
    print("TAŞINDI: %s -> %s/" % (args.path, args.dest.rstrip("/")))
    return 0


def cmd_rm(args):
    tok = get_access_token(args.token)
    fid = resolve_path(tok, args.path)
    if args.hard:
        v3("DELETE", "/files/" + fid, tok, params={"supportsAllDrives": "true"})
        print("KALICI SİLİNDİ: %s" % args.path)
    else:
        v3("PATCH", "/files/" + fid, tok, params={"supportsAllDrives": "true"},
           body={"trashed": True})
        print("ÇÖPE ATILDI: %s" % args.path)
    return 0


def cmd_trash_list(args):
    tok = get_access_token(args.token)
    d = v3("GET", "/files", tok, params={
        "q": "trashed = true", "fields": "files(id,name,mimeType,size,trashedTime)",
        "pageSize": 200, "supportsAllDrives": "true",
        "includeItemsFromAllDrives": "true"})
    files = d.get("files", [])
    if not files:
        print("Çöp kutusu boş.")
        return 0
    for f in files:
        print("%s  %10s  %s" % (f.get("trashedTime", "")[:19].replace("T", " "),
                                human_size(f.get("size")), f.get("name")))
    print("Toplam: %d öğe" % len(files))
    return 0


def cmd_empty_trash(args):
    tok = get_access_token(args.token)
    status, _, resp = http(V2 + "/files/trash",
                           headers={"Authorization": "Bearer " + tok, "User-Agent": UA},
                           method="DELETE")
    if status in (200, 204):
        print("ÇÖP KUTUSU BOŞALTILDI.")
        return 0
    say("v2 toplu boşaltma olmadı (HTTP %s), tek tek siliniyor..." % status)
    n = 0
    while True:
        d = v3("GET", "/files", tok, params={
            "q": "trashed = true", "fields": "files(id,name)", "pageSize": 100,
            "supportsAllDrives": "true", "includeItemsFromAllDrives": "true"})
        files = d.get("files", [])
        if not files:
            break
        for f in files:
            v3("DELETE", "/files/" + f["id"], tok, params={"supportsAllDrives": "true"})
            n += 1
            say("  silindi: %s" % f.get("name"))
    print("ÇÖP KUTUSU BOŞALTILDI (%d öğe)." % n)
    return 0


def cmd_mint(args):
    tok = mint_access_token()
    print("TOKEN: %s" % tok)
    say("(önbelleğe yazıldı: %s — yaklaşık 1 saat geçerli)" % CACHE_FILE)
    return 0


def cmd_consent_url(args):
    hint = os.environ.get("GDRIVE_GAIA", "").strip()
    if not hint:
        ck = load_cookies(args.cookies_file)
        hint = find_login_hint(ck) or ""
    params = {
        "client_id": os.environ.get("GDRIVE_CLIENT_ID") or DEFAULT_CLIENT_ID,
        "response_type": "code",
        "scope": SCOPE,
        "access_type": "offline",
        "prompt": "consent",
        "redirect_uri": "http://localhost:8080/",
    }
    if hint:
        params["login_hint"] = hint
    url = AUTHORIZE + "?" + urllib.parse.urlencode(params)
    print("AŞAĞIDAKİ ADRESİ TARAYICINIZDA AÇIN (giriş yapılı hesap ile):")
    print()
    print(url)
    print()
    print("1) 'Google Cloud SDK' izin ekranı gelecek (Drive erişimi ister).")
    print("2) İZİN VER'e bir kez basın. Bu işlem TEK SEFERLİK ve kalıcıdır.")
    print("3) Tarayıcı localhost:8080'e yönlenip HATA VEREBİLİR — ÖNEMSİZ; izin")
    print("   o anda kaydedilmiş olur. Sonra bu aracı tekrar çalıştırın:")
    print("   python3 gdrive_tool.py auth-test")
    return 0


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------

def main():
    global _QUIET
    p = argparse.ArgumentParser(
        prog="gdrive_tool.py",
        description="Google Drive aracı — cookie→token mint ile OAuth ekranı olmadan.")
    p.add_argument("--token", "-t", help="ya29... access token")
    p.add_argument("--cookies-file", help="cookie dosyası (JSON ya da k=v metni)")
    p.add_argument("--quiet", "-q", action="store_true")
    sub = p.add_subparsers(dest="cmd")

    sub.add_parser("auth-test", help="kimlik durumunu test et")
    sub.add_parser("consent-url", help="tek seferlik izin adresini yazdır")
    sub.add_parser("mint", help="cookie'den token üret")

    sp = sub.add_parser("info", help="hesap/kota bilgisi (ve dosya bilgisi)")
    sp.add_argument("path", nargs="?", default="/")

    sp = sub.add_parser("list", help="klasör içeriğini listele")
    sp.add_argument("path", nargs="?", default="/")
    sp.add_argument("--long", "-l", action="store_true")
    sp.add_argument("--recursive", "-r", action="store_true")

    sp = sub.add_parser("mkdir", help="klasör oluştur (ara yollar dahil)")
    sp.add_argument("path")

    sp = sub.add_parser("upload", help="dosya yükle")
    sp.add_argument("local")
    sp.add_argument("remote", nargs="?", default="/")
    sp.add_argument("--mkdirs", action="store_true", help="hedef klasörleri oluştur")

    sp = sub.add_parser("download", help="dosya indir")
    sp.add_argument("remote")
    sp.add_argument("local", nargs="?", default=".")

    sp = sub.add_parser("rename", help="yeniden adlandır")
    sp.add_argument("path")
    sp.add_argument("new_name")

    sp = sub.add_parser("move", help="başka klasöre taşı")
    sp.add_argument("path")
    sp.add_argument("dest")

    sp = sub.add_parser("rm", help="sil (varsayılan: çöpe at)")
    sp.add_argument("path")
    sp.add_argument("--hard", action="store_true", help="kalıcı sil")

    sub.add_parser("trash-list", help="çöp kutusunu listele")
    sub.add_parser("empty-trash", help="çöp kutusunu boşalt")

    args = p.parse_args()
    _QUIET = args.quiet
    if not args.cmd:
        p.print_help()
        return 1
    try:
        return {
            "auth-test": cmd_auth_test, "info": cmd_info, "list": cmd_list,
            "mkdir": cmd_mkdir, "upload": cmd_upload, "download": cmd_download,
            "rename": cmd_rename, "move": cmd_move, "rm": cmd_rm,
            "trash-list": cmd_trash_list, "empty-trash": cmd_empty_trash,
            "mint": cmd_mint, "consent-url": cmd_consent_url,
        }[args.cmd](args)
    except ToolError as e:
        say("HATA: %s" % e)
        return e.exit_code
    except KeyboardInterrupt:
        say("İptal edildi.")
        return 1


if __name__ == "__main__":
    sys.exit(main())
