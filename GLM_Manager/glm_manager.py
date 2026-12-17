#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
glm_manager.py — chat.z.ai (GLM) hesap yöneticisi: tek dosya, sızır bağımlılık.

Ne işe yarar (senin hesabın, senin token'ın — her şey DOĞRUDAN chat.z.ai API'sine):
  x1) GİRİŞ   — token (JWT) VEYA __Secure-owui_refresh cookie'si ile hesaba girer;
                token 1 saatlik yaşar, __Secure-owui_refresh 30 günlüktür ve
                POST /api/v1/auths/refresh ile HER İSTEK ÖNCESİnde otomatik
                yenileme yapar (token dolsa bile oturum sürer).
  x2) SOHBET  — sohbet başlıklarını listeler; seçilen sohbetin TAM içeriğini
                kronolojik sırada çeker: Thought Process (düşünce) + Ran N
                Commands (araç çağrıları) + Plan kutuları + dosya ekleri dahil.
  x3) DOSYA   — görev dosyalarını (storage/versions/{msgId}) VE workspace
                dosyalarını (web-dev ls-tree + content) listeler + bilgisayara
                indirir; sohbet eklerini (/api/v1/files/{id}/content) de indirir.
  x4) SANDBOX — bağlı sandbox'ları listeler, bağlar (up) / koparır (down),
                git sürüm geçmişini çeker; SIFIRLANMIŞ sandbox'ı yeniden
                bağlayıp (revive) dosyalarını + eski sürümlerini KURTARIR.

API bilgisi kaynakları: zai-orchestrator v2.14.1 (auth/refresh, sohbet ağacı,
messages/batch, sandbox yaşam döngüsü — canlı kanıtlanmış) + glm-model-switcher
v2 (storage/versions, workspace ls-tree/content, git/log, deployments).

Örnekler
--------
    # Hesap ekle (token VEYA 30 günlük owui cookie'si ile)
    python3 glm_manager.py login --token "eyJ..." --owui "Vlh_..."
    python3 glm_manager.py login --owui "Vlh_..."                       # owui yeter
    python3 glm_manager.py login --accounts accounts.json              # orchestrator mağazasını içe aktar
    python3 glm_manager.py login --accounts accounts.json --refresh    # ... ve hepsini hemen yenile

    # Durum / yenileme (x1)
    python3 glm_manager.py status --live
    python3 glm_manager.py refresh --all
    python3 glm_manager.py use Hesap1

    # Sohbetler (x2)
    python3 glm_manager.py chats --limit 20
    python3 glm_manager.py chats --chat CHAT_ID                       # TAM döküm: düşünce + komutlar dahil
    python3 glm_manager.py chats --chat CHAT_ID --clean               # yalnız metin (düşünce/komut yok)
    python3 glm_manager.py chats --chat CHAT_ID --format md --out sohbet.md
    python3 glm_manager.py chats --chat CHAT_ID --format json --raw --out sohbet.json
    python3 glm_manager.py chats --archive cikti_klasoru --pages 5    # tüm sohbetleri dök
    python3 glm_manager.py search "MVPimgui"

    # Dosyalar (x3)
    python3 glm_manager.py taskfiles --chat CHAT_ID                    # görev dosyalarını listele
    python3 glm_manager.py taskfiles --chat CHAT_ID --download --out dosyalar/
    python3 glm_manager.py taskfiles --chat CHAT_ID --all-folders      # download/ dışını da gör (tool-results, worklog...)
    python3 glm_manager.py wsfiles --chat CHAT_ID                      # workspace ağacı
    python3 glm_manager.py wsfiles --chat CHAT_ID --download --out ws_yedek/
    python3 glm_manager.py download --file-id FILE_ID --out rapor.pdf  # sohbet eki indir
    python3 glm_manager.py download --url "https://chat.z.ai/api/v1/files/ID/content"

    # Sandbox (x4)
    python3 glm_manager.py sandbox list
    python3 glm_manager.py sandbox status --chat CHAT_ID
    python3 glm_manager.py sandbox up --chat CHAT_ID                   # bağla / yeniden bağla
    python3 glm_manager.py sandbox down --chat CHAT_ID                 # kopar
    python3 glm_manager.py sandbox history --chat CHAT_ID              # git sürüm geçmişi
    python3 glm_manager.py sandbox recover --chat CHAT_ID --out kurtarilan/        # sıfırlanmışı dirilt + indir
    python3 glm_manager.py sandbox history --chat CHAT_ID                    # çalışma geçmişi (git)

    # Ekstra
    python3 glm_manager.py quota          # mesaj hakkı
    python3 glm_manager.py models         # model listesi

Token öncelik sırası: --token > --account > aktif hesap (mağaza) > GLM_TOKEN ortam değişkeni.
Mağaza dosyası: --store / GLM_MANAGER_STORE / <araç klasörü>/glm_accounts.json
"""

import argparse
import base64
import binascii
import json
import os
import re
import ssl
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from datetime import datetime, timezone

try:
    sys.stdout.reconfigure(encoding="utf-8")
    sys.stderr.reconfigure(encoding="utf-8")
except Exception:
    pass

VERSION = "1.0.0"
PROG = "glm_manager.py"
SITE = "https://chat.z.ai"
USER_AGENT = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
              "(KHTML, like Gecko) Chrome/138.0.0.0 Safari/537.36")
REFRESH_COOKIE = "__Secure-owui_refresh"     # 30 günlük oturum cookie'si
REFRESH_PATH = "/api/v1/auths/refresh"
BATCH_SIZE = 30                              # messages/batch paket boyutu (orchestrator ile aynı)
AUTO_REFRESH_MARGIN = 300                    # token bitişine kalan bu kadar sn ise önceden yenile

TS = time.strftime("%d.%m.%Y %H:%M:%S")


class ToolError(Exception):
    def __init__(self, code, msg, hint=None):
        super().__init__(msg)
        self.code, self.msg, self.hint = code, msg, hint


def die(code, msg, hint=None, rc=1):
    print("HATA [%s]: %s" % (code, msg))
    if hint:
        print("  ipucu: %s" % hint)
    sys.exit(rc)


def log_ok(msg):
    print("  + %s" % msg)


def log_info(msg):
    print("  · %s" % msg)


def log_warn(msg):
    print("  ! %s" % msg)


def fmt_bytes(n):
    try:
        n = float(n)
    except (TypeError, ValueError):
        return ""
    if n < 1024:
        return "%d B" % n
    if n < 1024 * 1024:
        return "%.1f KB" % (n / 1024)
    if n < 1024 * 1024 * 1024:
        return "%.1f MB" % (n / 1024 / 1024)
    return "%.2f GB" % (n / 1024 / 1024 / 1024)


def fmt_clock(ms_or_s):
    """epoch sn/ms → '17.12.2026 13:45' (yerel saat)."""
    if not ms_or_s:
        return "?"
    try:
        v = float(ms_or_s)
    except (TypeError, ValueError):
        return "?"
    if v > 1e12:
        v = v / 1000.0
    try:
        return datetime.fromtimestamp(v).strftime("%d.%m.%Y %H:%M")
    except (OverflowError, OSError, ValueError):
        return "?"


def fmt_ago(ts):
    """epoch ms/sn → '3 saat önce' gibi."""
    if not ts:
        return "?"
    try:
        v = float(ts)
    except (TypeError, ValueError):
        return "?"
    if v > 1e12:
        v = v / 1000.0
    d = time.time() - v
    if d < -5:                      # gelecekte: 'x sonra'
        d = -d
        if d < 3600:
            return "%.0f dk sonra" % (d / 60)
        if d < 86400:
            return "%.1f saat sonra" % (d / 3600.0)
        return "%.1f gün sonra" % (d / 86400.0)
    if d < 0:
        d = 0
    if d < 60:
        return "%d sn önce" % d
    if d < 3600:
        return "%d dk önce" % (d / 60)
    if d < 86400:
        return "%.1f saat önce" % (d / 3600.0)
    return "%.1f gün önce" % (d / 86400.0)


def any_to_ms(v):
    """sayı (sn/ms) | ISO dizge | rakam-dizge → epoch ms."""
    if v is None:
        return 0
    if isinstance(v, (int, float)):
        if v <= 0:
            return 0
        return int(v * 1000) if v < 1e12 else int(v)
    if isinstance(v, str):
        if not v:
            return 0
        if v.replace(".", "").replace("-", "").isdigit():
            try:
                f = float(v)
                if f <= 0:
                    return 0
                return int(f * 1000) if f < 1e12 else int(f)
            except ValueError:
                return 0
        m = re.match(r"(\d{4})-(\d{2})-(\d{2})[T ](\d{2}):(\d{2}):(\d+(?:\.\d+)?)", v)
        if not m:
            return 0
        try:
            y, mo, d, h, mi = (int(m.group(i)) for i in range(1, 6))
            sec = float(m.group(6))
            import calendar
            base = calendar.timegm((y, mo, d, h, mi, int(sec), 0, 0, 0))
            off = 0
            m2 = re.search(r"([+-])(\d{2}):?(\d{2})$", v)
            if m2:
                off = int(m2.group(2)) * 3600 + int(m2.group(3)) * 60
                if m2.group(1) == "-":
                    off = -off
            elif v.rstrip().endswith("Z"):
                off = 0
            return int((base - off) * 1000)
        except (ValueError, OverflowError):
            return 0
    return 0


def safe_name(s, maxlen=80):
    s = re.sub(r'[<>:"/\\|?*\x00-\x1f]', "_", str(s or "dosya")).strip(" .")
    s = re.sub(r"\s+", " ", s)
    if not s:
        s = "dosya"
    return s[:maxlen]


def short_id(s, n=8):
    s = str(s or "")
    return (s[:n] + "…") if len(s) > n else s


def compact_json(obj, limit=400):
    try:
        s = json.dumps(obj, ensure_ascii=False, separators=(",", ":"))
    except (TypeError, ValueError):
        s = str(obj)
    if len(s) > limit:
        s = s[:limit] + "…(%d karakter)" % len(s)
    return s


def jwt_decode(token):
    """JWT payload'ı imzasız çözer (istemciyiz, doğrulamıyoruz). dict döner."""
    try:
        parts = token.strip().split(".")
        if len(parts) < 2:
            return {}
        pad = parts[1] + "=" * (-len(parts[1]) % 4)
        raw = base64.urlsafe_b64decode(pad.encode("ascii"))
        data = json.loads(raw.decode("utf-8"))
        return data if isinstance(data, dict) else {}
    except (binascii.Error, ValueError, UnicodeDecodeError, json.JSONDecodeError):
        return {}


# --------------------------------------------------------------------------- #
# HTTP katmanı — urllib, WAF'a saygılı yeniden denemeler                       #
# --------------------------------------------------------------------------- #

class Http:
    def __init__(self, proxy=None, debug=False, timeout=20):
        self.proxy = proxy
        self.debug = debug
        self.timeout = timeout
        self.ctx = ssl.create_default_context()
        handlers = []
        if proxy:
            handlers.append(urllib.request.ProxyHandler(
                {"http": proxy, "https": proxy}))
        self.opener = urllib.request.build_opener(*handlers)

    def _headers(self, token=None, cookie=None, extra=None, length=0):
        h = {
            "User-Agent": USER_AGENT,
            "Accept": "application/json, text/event-stream, */*",
            "Accept-Language": "tr-TR,tr;q=0.9,en;q=0.8",
            "Origin": SITE,
            "Referer": SITE + "/",
            "x-region": "overseas",
            # z.ai (Open WebUI çatalı) Aralık 2026'da CSRF koruması ekledi:
            # auths/refresh uç noktası 403 CSRF_HEADER_REQUIRED döndürüyor.
            # Tarayıcı bootstrap'i her auth çağrısında bu başlığı gönderiyor
            # (chat.z.ai kök HTML'inden kanıtlandı). GET'lere eklenmesi zararsız.
            "X-WebUI-CSRF": "1",
        }
        if token:
            h["Authorization"] = "Bearer " + token
        if cookie:
            h["Cookie"] = cookie
        if extra:
            for k, v in extra.items():
                if v is not None:
                    h[k] = v
            if length and "Content-Type" not in h:
                h["Content-Type"] = "application/json"
        if length:
            h.setdefault("Content-Type", "application/json")
        return h

    def request(self, method, path, token=None, cookie=None, body=None,
                timeout=None, raw=False, retries=3, extra_headers=None):
        """path tam URL ya da '/api/...' (SITE'e göre). Yanıt: (status:int, headers, data).

        data: raw=True → bytes; raw=False → JSON (yoksa bytes).
        WAF geçici durumları (405/429/502/503/ağ) kısa nefeslerle yeniden denenir.
        """
        url = path if path.startswith("http") else SITE + path
        payload = None
        if body is not None:
            payload = body if isinstance(body, bytes) else \
                json.dumps(body, ensure_ascii=False).encode("utf-8")
        hdrs = self._headers(token, cookie, extra_headers,
                             length=len(payload) if payload else 0)
        last_err = None
        for attempt in range(retries):
            try:
                req = urllib.request.Request(url, data=payload, headers=hdrs, method=method)
                resp = self.opener.open(req, timeout=timeout or self.timeout)
                data = resp.read()
                st = resp.status
                rh = resp.headers
                resp.close()
                if self.debug:
                    print("[DEBUG] %s %s → %d (%s bayt)" % (method, url, st, len(data)))
                if raw:
                    return st, rh, data
                # JSON dene
                ct = (rh.get("Content-Type") or "").lower()
                if "json" in ct or (data[:1] in (b"{", b"[") and "text/html" not in ct):
                    try:
                        return st, rh, json.loads(data.decode("utf-8", "replace"))
                    except (ValueError, UnicodeDecodeError):
                        pass
                return st, rh, data
            except urllib.error.HTTPError as e:
                try:
                    data = e.read()
                except Exception:
                    data = b""
                st = e.code
                rh = e.headers
                if st in (405, 429, 502, 503) and attempt < retries - 1:
                    wait = 2.5 + attempt * 2.5
                    if self.debug:
                        print("[DEBUG] HTTP %d — %s sn sonra yeniden denenecek" % (st, wait))
                    time.sleep(wait)
                    last_err = "HTTP %d" % st
                    continue
                if self.debug:
                    print("[DEBUG] %s %s → HTTP %d: %s" % (
                        method, url, st, data[:300]))
                if raw:
                    return st, rh, data
                ct = (rh.get("Content-Type") or "").lower() if rh else ""
                if "json" in ct or data[:1] in (b"{", b"["):
                    try:
                        return st, rh, json.loads(data.decode("utf-8", "replace"))
                    except (ValueError, UnicodeDecodeError):
                        pass
                return st, rh, data
            except (urllib.error.URLError, OSError, TimeoutError) as e:
                last_err = str(e)
                if attempt < retries - 1:
                    time.sleep(2 + attempt * 2)
                    continue
                raise ToolError("AG_HATASI", "z.ai'ye ulaşılamadı: %s" % last_err,
                                "İnternet/DNS/proxy ayarlarını kontrol et.")
        raise ToolError("AG_HATASI", "istek başarısız: %s" % (last_err or "bilinmeyen"))

    def get(self, path, **kw):
        return self.request("GET", path, **kw)

    def post(self, path, body=None, **kw):
        return self.request("POST", path, body=body, **kw)

    def delete(self, path, **kw):
        return self.request("DELETE", path, **kw)


def setcookie_owui(headers):
    """Set-Cookie başlıklarından yeni __Secure-owui_refresh değerini yakalar."""
    try:
        vals = headers.get_all("Set-Cookie") or []
    except AttributeError:
        vals = []
    for v in vals:
        m = re.search(r"__Secure-owui_refresh=([^;\s]+)", v or "")
        if m:
            return m.group(1)
    return None


# --------------------------------------------------------------------------- #
# Hesap mağazası — glm_accounts.json (orchestrator accounts.json ile uyumlu)   #
# --------------------------------------------------------------------------- #

def default_store_path():
    p = os.environ.get("GLM_MANAGER_STORE")
    if p:
        return p
    return os.path.join(os.path.dirname(os.path.abspath(__file__)),
                        "glm_accounts.json")


class Store:
    def __init__(self, path):
        self.path = path
        self.data = {"version": 1, "active": None, "accounts": []}
        self.load()

    def load(self):
        if not os.path.exists(self.path):
            return
        try:
            with open(self.path, "r", encoding="utf-8") as f:
                raw = json.load(f)
            if not isinstance(raw, dict):
                return
            accs = raw.get("accounts")
            if isinstance(accs, list):
                self.data["accounts"] = [a for a in accs if isinstance(a, dict)]
            if isinstance(raw.get("active"), str):
                self.data["active"] = raw["active"]
            if isinstance(raw.get("version"), (int, float)):
                self.data["version"] = raw["version"]
        except (OSError, ValueError) as e:
            log_warn("mağaza okunamadı (%s): %s — boş mağaza ile devam" % (self.path, e))

    def save(self):
        d = os.path.dirname(os.path.abspath(self.path))
        os.makedirs(d, exist_ok=True)
        tmp = self.path + ".tmp"
        with open(tmp, "w", encoding="utf-8") as f:
            json.dump(self.data, f, ensure_ascii=False, indent=2)
        os.replace(tmp, self.path)
        try:
            os.chmod(self.path, 0o600)
        except OSError:
            pass

    @property
    def accounts(self):
        return self.data["accounts"]

    def find(self, ref):
        """id / isim / e-posta (alt dizge, BÜYÜK/küçük duyarsız) ile hesap bulur."""
        if not ref:
            return None
        r = str(ref).strip().lower()
        for a in self.accounts:
            if a.get("id", "").lower() == r or a.get("name", "").lower() == r:
                return a
        for a in self.accounts:
            if r in a.get("id", "").lower() or r in a.get("name", "").lower() or \
               r in a.get("email", "").lower():
                return a
        return None

    def by_token(self, token):
        for a in self.accounts:
            if a.get("token") == token:
                return a
        return None

    def upsert(self, acc):
        for i, a in enumerate(self.accounts):
            if a.get("id") == acc.get("id"):
                merged = dict(a)
                merged.update({k: v for k, v in acc.items() if v not in (None, "")})
                self.accounts[i] = merged
                return self.accounts[i]
        self.accounts.append(acc)
        return acc

    def active(self):
        a = self.find(self.data.get("active"))
        if a:
            return a
        return self.accounts[0] if len(self.accounts) == 1 else None

    def set_active(self, acc_id):
        self.data["active"] = acc_id

    def remove(self, acc_id):
        self.data["accounts"] = [a for a in self.accounts if a.get("id") != acc_id]
        if self.data.get("active") == acc_id:
            self.data["active"] = self.accounts[0]["id"] if self.accounts else None

    @staticmethod
    def from_orchestrator(raw, only=None):
        """zai-orchestrator accounts.json (v2 mağaza) hesaplarını içe aktarır."""
        out = []
        accs = raw.get("accounts") if isinstance(raw, dict) else raw
        if not isinstance(accs, list):
            raise ToolError("FORMAT_HATASI",
                           "accounts.json içinde 'accounts' dizisi yok — bu bir "
                           "zai-orchestrator mağaza dosyası değil.",
                           "login --token / --owui ile elle ekle.")
        for a in accs:
            if not isinstance(a, dict) or not (a.get("token") or a.get("owui")):
                continue
            if only and not any(o.lower() in str(a.get("name", "")).lower() or
                                o.lower() in str(a.get("email", "")).lower() or
                                o.lower() == str(a.get("id", "")).lower()
                                for o in only):
                continue
            owui = a.get("owui") or ""
            if not owui:
                for c in a.get("cookies") or []:
                    if isinstance(c, dict) and c.get("name") == REFRESH_COOKIE:
                        owui = c.get("value") or ""
                        break
            out.append({
                "id": a.get("id") or ("acc_" + short_uuid()),
                "name": a.get("name") or a.get("email") or "Hesap",
                "email": a.get("email") or "",
                "userId": a.get("userId") or a.get("user_id") or "",
                "region": a.get("region") or "global",
                "token": a.get("token") or "",
                "tokenType": a.get("tokenType") or "v2",
                "exp": a.get("exp") or 0,
                "iat": a.get("iat") or 0,
                "owui": owui,
                "cookies": [c for c in (a.get("cookies") or []) if isinstance(c, dict)],
                "sessionExpiresAt": a.get("sessionExpiresAt") or 0,
                "lastChatId": a.get("lastChatId") or "",
                "lastChatTitle": a.get("lastChatTitle") or "",
                "lastChatAt": a.get("lastChatAt") or 0,
                "lastRefreshAt": a.get("lastRefreshAt") or 0,
                "lastRefreshStatus": a.get("lastRefreshStatus") or "",
            })
        return out


def short_uuid():
    return "%08x%04x" % (int(time.time() * 1000) & 0xFFFFFFFF,
                         os.getpid() & 0xFFFF)
# --------------------------------------------------------------------------- #
# GLM yöneticisi — kimlik + API katmanı (x1)                                  #
# --------------------------------------------------------------------------- #

class GlmManager:
    """Tek hesabın tüm chat.z.ai API erişimi. Token/owui ikilisini yönetir."""

    def __init__(self, http, store=None, account=None, token=None, owui=None,
                 debug=False, name=None, auto_refresh=True):
        self.http = http
        self.store = store
        self.debug = debug
        self.auto_refresh = auto_refresh
        self._refreshed_at = 0.0
        if account:
            self.acc = dict(account)
        else:
            jwt = {}
            if token:
                jwt = jwt_decode(token)
            self.acc = {
                "id": "acc_adhoc",
                "name": name or "Hesap",
                "email": jwt.get("email") or "",
                "userId": jwt.get("id") or "",
                "region": jwt.get("region") or "global",
                "token": token or "",
                "exp": int(jwt.get("exp") or 0),
                "owui": owui or "",
                "cookies": [],
            }
        if token and token != self.acc.get("token"):
            self.acc["token"] = token
            j = jwt_decode(token)
            if j:
                self.acc["exp"] = int(j.get("exp") or 0)
                self.acc["email"] = j.get("email") or self.acc.get("email")
                self.acc["userId"] = j.get("id") or self.acc.get("userId")
        if owui:
            self.acc["owui"] = owui

    # ------------------------- yardımcılar ------------------------------ #

    @property
    def token(self):
        return self.acc.get("token") or ""

    @property
    def owui(self):
        return self.acc.get("owui") or ""

    def cookie_jar_header(self):
        """hesabın tüm cookie'lerini tek Cookie başlığına dizer (token dahil)."""
        parts = []
        seen = set()
        for c in self.acc.get("cookies") or []:
            n, v = c.get("name"), c.get("value")
            if n and v and n not in seen:
                seen.add(n)
                parts.append("%s=%s" % (n, v))
        if self.token and "token" not in seen:
            parts.insert(0, "token=" + self.token)
        if self.owui and REFRESH_COOKIE not in seen:
            parts.append(REFRESH_COOKIE + "=" + self.owui)
        return "; ".join(parts)

    def label(self):
        return "%s <%s>" % (self.acc.get("name") or "?", self.acc.get("email") or "?")

    def token_remaining(self):
        exp = self.acc.get("exp") or 0
        return exp - time.time() if exp else None

    def save_acc(self):
        if self.store and self.acc.get("id") != "acc_adhoc":
            self.store.upsert(self.acc)
            self.store.save()

    # ------------------------- x1: yenileme ------------------------------ #

    def refresh(self, save=True, force=False):
        """POST /api/v1/auths/refresh (Cookie: __Secure-owui_refresh).

        z.ai idiosynkrasisi (v2.14.1 kanıtı): Bearer başlığıyla çağırılırsa
        genç token aynen geri döner; Bearer'sız çağrı HER ZAMAN yeni basar.
        Bu yüzden önce Bearer'sız denenir. Yanıttan yeni owui yakalanır.
        """
        if not self.owui:
            raise ToolError("OWUI_YOK",
                           "%s: __Secure-owui_refresh cookie'si yok — token yenilenemez." % self.label(),
                           "login --owui ile 30 günlük oturumunu gir (chat.z.ai → F12 → Application → Cookies).")
        if time.time() - self._refreshed_at < 45 and not force:
            return self.acc   # döngü koruması (aynı koşuda tekrar tekrar yenileme)
        self._refreshed_at = time.time()
        variants = [("", False), ("?session_mode=token_v2", True), ("", True)]
        last_err = ""
        for path_suffix, with_bearer in variants:
            st, hdrs, body = self.http.post(
                REFRESH_PATH + path_suffix,
                token=(self.token if with_bearer and self.token else None),
                cookie=REFRESH_COOKIE + "=" + self.owui,
                body={}, timeout=15)
            if st != 200:
                last_err = "HTTP %d" % st
                if st in (401, 409):
                    raise ToolError(
                        "OTURUM_YOK",
                        "__Secure-owui_refresh reddedildi (HTTP %d) — 30 günlük oturum ölmüş." % st,
                        "chat.z.ai'de yeniden giriş yapıp yeni owui yakala (login --owui).")
                continue
            data = body.get("data") if isinstance(body, dict) else None
            new_token = ""
            sess_exp = 0
            if isinstance(data, dict):
                new_token = data.get("token") or ""
                sess_exp = data.get("session_expires_at") or data.get("sessionExpiresAt") or 0
            if not new_token:
                last_err = "yanıtta token yok"
                continue
            if new_token == self.token and with_bearer:
                last_err = "aynı token geri döndü"
                continue
            j = jwt_decode(new_token)
            uid = j.get("id") or ""
            if self.acc.get("userId") and uid and uid != self.acc.get("userId"):
                raise ToolError(
                    "HESAP_UYUSMAZLIGI",
                    "Yenilenen token başka kullanıcıya ait (%s ≠ %s) — owui cookie'si "
                    "yanlış hesaptan kopyalanmış." % (short_id(uid), short_id(self.acc.get("userId"))),
                    "Doğru hesabın __Secure-owui_refresh değerini gir.")
            self.acc["token"] = new_token
            self.acc["exp"] = int(j.get("exp") or 0)
            self.acc["iat"] = int(j.get("iat") or 0)
            self.acc["email"] = j.get("email") or self.acc.get("email")
            self.acc["userId"] = uid or self.acc.get("userId")
            self.acc["region"] = j.get("region") or self.acc.get("region")
            self.acc["lastRefreshAt"] = int(time.time() * 1000)
            self.acc["lastRefreshStatus"] = "ok"
            if sess_exp:
                self.acc["sessionExpiresAt"] = int(sess_exp)
            new_owui = setcookie_owui(hdrs)
            if new_owui:
                self.acc["owui"] = new_owui
                cookies = [c for c in (self.acc.get("cookies") or [])
                           if c.get("name") != REFRESH_COOKIE]
                cookies.append({"name": REFRESH_COOKIE, "value": new_owui,
                                "domain": "chat.z.ai", "path": "/api/v1/auths",
                                "secure": True, "httpOnly": True})
                self.acc["cookies"] = cookies
            if save:
                self.save_acc()
            return self.acc
        raise ToolError("YENILEME_BASARISIZ", "Token yenilenemedi: %s" % last_err,
                        "30 günlük oturum dolmuş olabilir; login --owui ile tazesini gir.")

    def ensure_token(self):
        """Token yoksa/expired yakınsa otomatik yeniler (owui varsa)."""
        if not self.token:
            if self.owui:
                self.refresh(save=True, force=True)
                return True
            raise ToolError("TOKEN_YOK", "Hesap için token yok.",
                            "login --token / --owui ile ekle ya da --account seç.")
        rem = self.token_remaining()
        if rem is not None and rem < AUTO_REFRESH_MARGIN and self.owui:
            try:
                self.refresh(save=True, force=True)
                log_info("token otomatik yenilendi (esnasına %d sn kalmıştı)" % max(0, int(rem)))
                return True
            except ToolError as e:
                if rem > 0:
                    log_warn("otomatik yenileme olmadı (%s) — kalan token ile devam: %s"
                             % (e.code, fmt_ago((time.time() + rem) * 1000)))
                else:
                    raise
        return False

    def req(self, method, path, body=None, raw=False, timeout=None, retries=3):
        """Kimlikli istek: 401/403 gelirse owui ile bir kez yenileyip tekrar dener."""
        self.ensure_token()
        kw = dict(token=self.token, cookie=self.cookie_jar_header() or None,
                  body=body, raw=raw, timeout=timeout, retries=retries)
        st, hdrs, data = self.http.request(method, path, **kw)
        if st in (401, 403) and self.owui:
            try:
                self.refresh(save=True, force=True)
                kw["token"] = self.token
                kw["cookie"] = self.cookie_jar_header() or None
                st, hdrs, data = self.http.request(method, path, **kw)
            except ToolError:
                pass   # yenileme olmadıysa ilk yanıtı olduğu gibi döndür
        return st, hdrs, data

    # ------------------------- canlı kanıt ------------------------------- #

    def verify(self):
        """Hesabın gerçekten açık olduğunu kanıtlar: 1 sayfa sohbet listesi.
        Başarılıysa mağazadaki son-sohbet bilgisini de tazeler."""
        st, _, body = self.req("GET", "/api/v1/chats/?page=1&type=all&channel=zai-web&project_id=none")
        if st == 200 and isinstance(body, list):
            if body and isinstance(body[0], dict):
                top = body[0]
                upd = any_to_ms(top.get("updated_at"))
                if not self.acc.get("lastChatAt") or upd > (self.acc.get("lastChatAt") or 0):
                    self.acc["lastChatId"] = top.get("id") or ""
                    self.acc["lastChatTitle"] = top.get("title") or ""
                    self.acc["lastChatAt"] = upd
                    self.save_acc()
            return len(body)
        if st in (401, 403):
            raise ToolError("TOKEN_GECERSIZ", "HTTP %d — token reddedildi." % st)
        raise ToolError("DOGRULAMA_HATASI", "HTTP %d" % st)

    # ------------------------- sohbet listesi (x2) ------------------------ #

    def chats_list(self, page=1):
        st, _, body = self.req(
            "GET", "/api/v1/chats/?page=%d&type=all&channel=zai-web&project_id=none" % page)
        if st != 200 or not isinstance(body, list):
            if st in (401, 403):
                raise ToolError("TOKEN_GECERSIZ", "HTTP %d — token reddedildi." % st)
            raise ToolError("SOHBET_LISTESI_HATASI", "HTTP %d" % st)
        out = []
        for c in body:
            if not isinstance(c, dict) or not c.get("id"):
                continue
            run = ""
            lr = c.get("last_run")
            if isinstance(lr, dict):
                run = lr.get("status") or ""
            model = ""
            ic = c.get("im_context")
            if isinstance(ic, dict):
                model = ic.get("model") or ""
            out.append({
                "id": c.get("id"),
                "title": c.get("title") or "(başlıksız)",
                "updated": any_to_ms(c.get("updated_at")),
                "created": any_to_ms(c.get("created_at")),
                "status": c.get("status") or "",
                "run": run,
                "model": model,
            })
        return out

    # ------------------------- sohbet içeriği (x2) ------------------------ #

    def chat_tree(self, chat_id):
        """GET /api/v1/chats/{id} → ağaç + meta (içerikler batch'ten ayrı gelir)."""
        st, _, body = self.req("GET", "/api/v1/chats/" + urllib.parse.quote(chat_id),
                               timeout=25)
        if st == 404:
            raise ToolError("SOHBET_YOK", "Sohbet z.ai'de bulunamadı (HTTP 404) — silinmiş olabilir.")
        if st in (401, 403):
            raise ToolError("TOKEN_GECERSIZ", "HTTP %d — token reddedildi." % st)
        if st != 200 or not isinstance(body, dict):
            raise ToolError("SOHBET_HATASI", "Sohbet getirilemedi: HTTP %s" % st)
        return body

    def messages_batch(self, chat_id, ids):
        """POST /api/v1/chats/{id}/messages/batch — 30'luk paket, 3 deneme, tekil yedek."""
        out = {}
        for i in range(0, len(ids), BATCH_SIZE):
            chunk = ids[i:i + BATCH_SIZE]
            ok = False
            for attempt in range(3):
                st, _, body = self.req("POST",
                                       "/api/v1/chats/%s/messages/batch" % chat_id,
                                       body={"ids": chunk}, timeout=25, retries=1)
                if st == 200 and isinstance(body, dict):
                    data = body.get("data") if isinstance(body.get("data"), dict) else body
                    if isinstance(data, dict):
                        for k, v in data.items():
                            if isinstance(v, dict):
                                out[k] = v
                        if any(k in out for k in chunk):
                            ok = True
                if ok:
                    break
                time.sleep(1.2 * (attempt + 1))
            if not ok:
                for mid in chunk:   # tekil yedek (orchestrator taktiği)
                    st, _, body = self.req("POST",
                                           "/api/v1/chats/%s/messages/batch" % chat_id,
                                           body={"ids": [mid]}, timeout=20, retries=1)
                    if st == 200 and isinstance(body, dict):
                        data = body.get("data") if isinstance(body.get("data"), dict) else body
                        if isinstance(data, dict) and isinstance(data.get(mid), dict):
                            out[mid] = data[mid]
        return out

    # ------------------------- dosya uçları (x3) --------------------------- #

    def task_files(self, msg_id, prefix="download"):
        """GET /api/v1/storage/versions/{msgId}/files → görev dosyaları listesi."""
        q = "?prefix=%s" % urllib.parse.quote(prefix) if prefix else ""
        st, _, body = self.req("GET", "/api/v1/storage/versions/%s/files%s"
                               % (urllib.parse.quote(msg_id), q))
        if st != 200 or not isinstance(body, dict):
            return None   # bu mesajta depo yok (normal)
        if body.get("success") is False:
            return None
        data = body.get("data") or {}
        files = data.get("files") or []
        return [f for f in files if isinstance(f, dict) and not str(f.get("key", "")).endswith("/")]

    def task_file_download(self, msg_id, path):
        """GET /api/v1/storage/versions/{msgId}/file?path=... → bytes."""
        st, hdrs, data = self.req(
            "GET", "/api/v1/storage/versions/%s/file?path=%s"
            % (urllib.parse.quote(msg_id), urllib.parse.quote(path, safe="/")),
            raw=True, timeout=60)
        if st != 200 or not data:
            raise ToolError("INDIRME_HATASI", "dosya indirilemedi (HTTP %s, %s bayt)" % (st, len(data or b"")))
        return data

    def ws_tree(self, chat_id):
        """POST /api/v1/web-dev/workspaces/files/ls-tree {chatId} → yol listesi."""
        st, _, body = self.req("POST", "/api/v1/web-dev/workspaces/files/ls-tree",
                               body={"chatId": chat_id}, timeout=25)
        if st != 200:
            return None
        tree = body if isinstance(body, list) else (body.get("data") or [] if isinstance(body, dict) else [])
        if isinstance(body, dict) and body.get("success") is False:
            return None
        return [str(p) for p in tree if isinstance(p, str)]

    def ws_file(self, chat_id, filepath, rev="HEAD"):
        """POST workspaces/files/content {chatId, rev, filepath} → bytes."""
        st, _, data = self.req(
            "POST", "/api/v1/web-dev/workspaces/files/content",
            body={"chatId": chat_id, "rev": rev, "filepath": filepath},
            raw=True, timeout=60)
        if st != 200:
            raise ToolError("INDIRME_HATASI", "workspace dosyası alınamadı: %s (HTTP %s)"
                           % (filepath, st))
        if not data:
            return b""          # HTTP 200 + boş gövde = sunucudaki 0 baytlık dosya
        return data

    @staticmethod
    def _looks_like_file_record(data):
        """/files/{id}/content soğuk OSS dosyasında önce KAYIT JSON'ı döndürür
        ({id, path, meta, ...}) — ısındıktan sonra gerçek baytlar gelir."""
        try:
            j = json.loads(data[:2048])
        except (ValueError, TypeError):
            return False
        return isinstance(j, dict) and "id" in j and ("path" in j or "meta" in j)

    def chat_file_download(self, file_id_or_url, out_path):
        """GET /api/v1/files/{id}/content → sohbet eki indirir.

        z.ai OSS katmanı: uzun süre dokunulmamış dosyada önce dosya KAYDI
        (JSON) döner; backend OSS'ten çekerken ısınır. Kısa beklemelerle
        yeniden denenir, hâlâ kayıt gelirse hata verilir (0 bayt yerine).
        """
        if isinstance(file_id_or_url, str) and file_id_or_url.startswith("http"):
            path = file_id_or_url
            if path.startswith(SITE):
                path = path[len(SITE):]
        else:
            path = "/api/v1/files/%s/content" % urllib.parse.quote(str(file_id_or_url))
        data = b""
        for attempt in range(4):
            st, _, data = self.req("GET", path, raw=True, timeout=60)
            if st != 200:
                raise ToolError("INDIRME_HATASI", "dosya alınamadı (HTTP %s)" % st)
            if not data:
                raise ToolError("BOS_YANIT", "z.ai boş içerik döndü — dosya silinmiş olabilir.")
            if not self._looks_like_file_record(data):
                return data
            if attempt == 0:
                log_info("dosya kayıtı döndü (soğuk OSS deposu) — içerik ısınırken bekleniyor…")
            time.sleep(2 + attempt * 2)
        try:
            meta = json.loads(data[:2048])
            name = meta.get("filename") or meta.get("id")
        except ValueError:
            name = "?"
        raise ToolError("OSS_SOGUK",
                        "z.ai yalnızca dosya KAYDINI döndürdü (ikili içerik gelmedi): %s" % name,
                        "Birkaç saniye sonra aynı komutu tekrar dene — backend OSS'ten "
                        "çektikçe içerik gelmeye başlar (canlı testle doğrulandı).")

    # ------------------------- sandbox (x4) -------------------------------- #

    def sandbox_list(self):
        st, _, body = self.req("GET", "/api/v1/web-dev/workspaces/user-fc")
        if st != 200 or not isinstance(body, dict):
            raise ToolError("SANDBOX_HATASI", "user-fc alınamadı: HTTP %s" % st)
        data = body.get("data") or body
        ws = data.get("workspaces") or data.get("items") or data.get("list") or []
        out = []
        for w in ws:
            if not isinstance(w, dict):
                continue
            cid = w.get("chat_id") or w.get("chatId") or ""
            if cid.startswith("chat-"):
                cid = cid[5:]
            out.append({
                "id": w.get("function_name") or w.get("id") or "",
                "chat_id": cid,
                "title": w.get("chat_title") or "",
                "is_active": w.get("is_active", True),
                "status": w.get("status") or w.get("pod_status") or "",
            })
        return out

    def sandbox_status(self, chat_id):
        st, _, body = self.req("POST", "/api/v1/web-dev/workspaces/status",
                               body={"chat_id": chat_id}, timeout=25)
        if st != 200:
            return {"http": st}
        return body if isinstance(body, dict) else {"raw": body}

    def sandbox_up(self, chat_id, timeout=90):
        """POST workspaces/up — SSE akışı sonuna dek okunur (checking → … → success/existing)."""
        st, _, body = self.req("POST", "/api/v1/web-dev/workspaces/up",
                               body={"chatId": chat_id, "flags": []},
                               raw=True, timeout=timeout)
        if st != 200:
            try:
                j = json.loads(body.decode("utf-8", "replace"))
            except (ValueError, AttributeError):
                j = {}
            msg = (j.get("detail") or j.get("message") or j.get("error")
                   if isinstance(j, dict) else "") or "HTTP %s" % st
            return {"ok": False, "status": "http_%s" % st, "message": msg}
        text = body.decode("utf-8", "replace")
        events = []
        final = ""
        msg = ""
        for line in text.splitlines():
            line = line.strip()
            if not line.startswith("data:"):
                continue
            try:
                ev = json.loads(line[5:].strip())
            except ValueError:
                continue
            if isinstance(ev, dict):
                events.append(ev)
                if ev.get("status"):
                    final = ev["status"]
                if ev.get("message"):
                    msg = ev["message"]
                if ev.get("status") == "error":
                    ec = ev.get("error_code")
                    et = str(ev.get("error_type") or "")
                    if ec == 429:
                        msg = "eşzamanlı sandbox sınırı (429) — bekleyip tekrar dene"
                    elif et == "user_limit_reached":
                        msg = "hesap sandbox sınırı doldu (ücretsiz katmanda 3) — önce birini kopar (sandbox down)"
                    elif et == "rate_limit_short":
                        msg = "kısa süreli hız sınırı — birkaç dakika sonra dene"
                    elif et == "global_limit_reached":
                        msg = "genel sistem sınırı — daha sonra dene"
        ok = final in ("success", "existing")
        if not msg:
            msg = {"success": "yeni pod hazır", "existing": "pod zaten ayaktaydı — yeniden bağlandı"}.get(final, final or "yanıt yok")
        return {"ok": ok, "status": final or "yanıt_yok", "message": msg, "events": events}

    def sandbox_down(self, chat_id):
        cid = chat_id[5:] if chat_id.startswith("chat-") else chat_id
        st, _, body = self.req("DELETE", "/api/v1/web-dev/workspaces/" + cid)
        msg = ""
        if isinstance(body, dict):
            msg = body.get("message") or body.get("detail") or ""
        return {"ok": st == 200, "status": st, "message": msg or ("HTTP %s" % st)}

    def sandbox_git_log(self, chat_id, limit=50):
        st, _, body = self.req("GET", "/api/v1/web-dev/workspaces/git/log?chatId=%s&limit=%d"
                               % (urllib.parse.quote(chat_id), limit))
        if st != 200 or not isinstance(body, dict):
            return None
        commits = body.get("data") or []
        return commits if isinstance(commits, list) else []

    # ------------------------- ekstra -------------------------------------- #

    def quota(self):
        st, _, body = self.req("GET", "/api/v1/dashboard/feature-quota/summary")
        if st != 200 or not isinstance(body, dict):
            raise ToolError("KOTA_HATASI", "HTTP %s" % st)
        data = body.get("data")
        items = data.get("items") if isinstance(data, dict) else (data if isinstance(data, list) else [])
        if not isinstance(items, list):
            items = []
        found = None
        for it in items:
            if not isinstance(it, dict):
                continue
            f = it.get("feature")
            if f == "agent_mode":
                found = it
                break
            if found is None and f in ("", "chat", None):
                found = it
        if found is None:
            found = {"feature": "?", "remaining": -1, "limit": -1, "status": "?"}
        out = {
            "feature": found.get("feature") or "chat",
            "remaining": found.get("remaining"),
            "used": found.get("used"),
            "limit": found.get("limit"),
            "status": found.get("status"),
            "reset_at": found.get("reset_at"),
        }
        if not out["reset_at"] and isinstance(data, dict):
            out["reset_at"] = data.get("reset_at")
        return out

    def models(self):
        st, _, body = self.req("GET", "/api/models")
        if st != 200 or not isinstance(body, dict):
            raise ToolError("MODELLER_HATASI", "HTTP %s" % st)
        out = []
        for m in body.get("data") or []:
            if not isinstance(m, dict):
                continue
            info = m.get("info") or {}
            out.append({
                "id": m.get("id") or "",
                "name": m.get("name") or m.get("id") or "",
                "is_active": info.get("is_active"),
                "tags": [t.get("name") for t in (info.get("tags") or []) if isinstance(t, dict)],
            })
        return out
# --------------------------------------------------------------------------- #
# Sohbet çözümleme + döküm (x2) — orchestrator v2.10 birebir mantık            #
# --------------------------------------------------------------------------- #

EXTRA_SKIP = {"text", "reasoning", "files", "file", "attachment", "attachments"}


def content_of(v):
    """content alanı: string → kendisi; dizi → text/content alanları birleşir."""
    if v is None:
        return ""
    if isinstance(v, str):
        return v
    if isinstance(v, list):
        out = []
        for p in v:
            if isinstance(p, str):
                out.append(p)
            elif isinstance(p, dict):
                t = p.get("text")
                if not isinstance(t, str):
                    t = p.get("content")
                if isinstance(t, str):
                    out.append(t)
        return "\n".join(out)
    if isinstance(v, (dict, int, float, bool)):
        return compact_json(v, 100000)
    return ""


def files_from_val(v, out):
    """files/attachments değerlerinden [{name,id,url,kind,size}] listesi üretir."""
    if isinstance(v, list):
        for f in v:
            files_from_val(f, out)
        return
    if isinstance(v, dict):
        if "url" in v or "id" in v or "name" in v:
            out.append({
                "name": v.get("name") or v.get("filename") or v.get("id") or "dosya",
                "id": v.get("id") or "",
                "url": v.get("url") or "",
                "kind": v.get("kind") or v.get("type") or "",
                "size": v.get("size") or 0,
            })
        elif "files" in v or "attachments" in v:
            files_from_val(v.get("files"), out)
            files_from_val(v.get("attachments"), out)


def files_of_node(m):
    out = []
    for k in ("files", "attachments", "fileObjects"):
        v = m.get(k)
        if v:
            files_from_val(v, out)
    blocks = m.get("content_blocks")
    if isinstance(blocks, list):
        for b in blocks:
            if isinstance(b, dict) and b.get("type") in EXTRA_SKIP | {"artifacts"}:
                for key in ("content", "files"):
                    if b.get(key):
                        files_from_val(b[key], out)
    return out


def parts_of_node(m):
    """content_blocks dizisi AKIŞ SIRASIDIR: [reasoning, tool_calls, text, …].
    → [{k:'r'|'t'|'c'|'f'|'x', v:…, t:blokTipi}] üretir (orchestrator v2.10)."""
    out = []
    cv = m.get("content")
    legacy = isinstance(cv, str) and bool(cv.strip())
    blocks = m.get("content_blocks")
    if not isinstance(blocks, list) or legacy:
        if isinstance(cv, str) and cv.strip():
            out.append({"k": "t", "v": cv})
        if isinstance(blocks, list):   # legacy string + blocks → blocks'u ekstradan koy
            out.extend(parts_of_node({**m, "content": None}))
        if isinstance(m.get("tool_calls"), list) and m["tool_calls"]:
            out.append({"k": "c", "v": m["tool_calls"]})
        return out
    for b in blocks:
        if not isinstance(b, dict):
            continue
        t = b.get("type") or ""
        c = b.get("content")
        if t == "text":
            if isinstance(c, str) and c.strip():
                out.append({"k": "t", "v": c})
        elif t == "reasoning":
            if isinstance(c, str) and c.strip():
                out.append({"k": "r", "v": c})
        elif t == "tool_calls":
            if isinstance(c, list) and c:
                out.append({"k": "c", "v": c})
        elif t in ("files", "file", "attachment", "attachments", "artifacts"):
            fl = []
            if c:
                files_from_val(c, fl)
            if isinstance(b.get("files"), (list, dict)):
                files_from_val(b["files"], fl)
            if fl:
                out.append({"k": "f", "v": fl})
        elif t in ("text_delta", "reasoning_delta"):
            pass
        else:
            out.append({"k": "x", "t": t, "v": c if c is not None else b})
    if isinstance(m.get("tool_calls"), list) and m["tool_calls"]:
        out.append({"k": "c", "v": m["tool_calls"]})
    for k in ("plan", "tasklist", "task_list", "tasks"):
        if m.get(k):
            out.append({"k": "x", "t": "plan", "v": m[k]})
    return out


def tool_call_line(entry):
    """Bir araç çağrısından okunabilir tek satır üretir: 'ad: kısa argüman'."""
    if not isinstance(entry, dict):
        return str(entry)[:200]
    fn = entry.get("function") if isinstance(entry.get("function"), dict) else {}
    name = (fn.get("name") or entry.get("name") or entry.get("tool")
            or entry.get("command_name") or entry.get("type") or "komut")
    args = (fn.get("arguments") or entry.get("arguments") or entry.get("args")
            or entry.get("command") or entry.get("content") or entry.get("input"))
    if isinstance(args, str):
        s = args
    elif args is not None:
        s = compact_json(args, 100000)
    else:
        s = ""
    s = re.sub(r"\s+", " ", s).strip()
    if len(s) > 220:
        s = s[:220] + "…"
    line = str(name)
    if s:
        line += ": " + s
    outp = entry.get("output") or entry.get("result") or entry.get("response")
    if outp is not None:
        o = outp if isinstance(outp, str) else compact_json(outp, 100000)
        o = re.sub(r"\s+", " ", o).strip()
        if o:
            line += "  ⟶  " + (o[:200] + "…" if len(o) > 200 else o)
    return line


def plan_lines(v):
    """plan/görev listesi verisinden okunabilir maddeler üretir (best-effort)."""
    lines = []
    def walk(x, depth=0):
        if isinstance(x, list):
            for it in x:
                walk(it, depth)
        elif isinstance(x, dict):
            txt = x.get("content") or x.get("text") or x.get("description") or x.get("title")
            st = x.get("status") or x.get("state")
            kids = x.get("steps") or x.get("children") or x.get("tasks") or x.get("subtasks")
            if txt:
                mark = {"done": "✓", "completed": "✓", "in_progress": "◐",
                        "pending": "◻", "todo": "◻"}.get(str(st), "·")
                lines.append("  " * depth + mark + " " + str(txt))
            if kids:
                walk(kids, depth + 1)
    walk(v)
    return lines


class ChatParser:
    """GET /api/v1/chats/{id} ağacı + messages/batch deposu → kronolojik döküm."""

    def __init__(self, mgr, chat_id, debug=False):
        self.mgr = mgr
        self.chat_id = chat_id
        self.debug = debug

    def fetch(self):
        raw = self.mgr.chat_tree(self.chat_id)
        payload = raw.get("chat") if isinstance(raw.get("chat"), dict) else raw
        if not isinstance(payload, dict):
            raise ToolError("FORMAT_HATASI", "sohbet yanıtında 'chat' yok")
        hist = payload.get("history")
        if not isinstance(hist, dict):
            hist = raw.get("history") if isinstance(raw.get("history"), dict) else {}
        current = hist.get("currentId") or ""
        messages = hist.get("messages")
        nodes = {}
        if isinstance(messages, dict):
            for k, v in messages.items():
                if isinstance(v, dict):
                    mid = v.get("id") or k
                    nodes[mid] = v
        elif isinstance(messages, list):
            for v in messages:
                if isinstance(v, dict):
                    mid = v.get("id")
                    if mid:
                        nodes[mid] = v
        meta = {
            "id": raw.get("id") or self.chat_id,
            "title": raw.get("title") or "(başlıksız)",
            "userId": raw.get("user_id") or "",
            "updated": any_to_ms(raw.get("updated_at") or payload.get("updated_at")),
            "created": any_to_ms(raw.get("created_at") or payload.get("created_at")),
        }
        order, recs = self._order(nodes, current)
        depot = self.mgr.messages_batch(self.chat_id, [r["id"] for r in recs])
        for r in recs:
            d = depot.get(r["id"])
            if isinstance(d, dict):
                r["node"] = {**r.get("node", {}), **d}   # depo kazanır (içerik orada)
                self._reindex(r)
        return meta, recs, raw

    # ---- ağaç sıralama: currentId zinciri → DFS → kronolojik düzeltme ---- #

    def _order(self, nodes, current):
        parent = {}
        children = {}
        for nid, n in nodes.items():
            p = n.get("parentId") or n.get("parent_id") or ""
            ch = n.get("childrenIds") or n.get("children") or []
            parent[nid] = p if isinstance(p, str) else ""
            children[nid] = [c for c in ch if isinstance(c, str)]

        def ts_of(n):
            for k in ("createdAt", "created_at", "timestamp", "updatedAt", "updated_at"):
                v = any_to_ms(n.get(k))
                if v:
                    return v
            return 0

        recs = []
        for nid, n in nodes.items():
            recs.append({
                "id": nid, "role": n.get("role") or "user",
                "ts": ts_of(n), "parent": parent[nid],
                "children": children[nid], "node": n,
            })
        by = {r["id"]: r for r in recs}

        order, seen = [], set()
        cur = current if current in by else ""
        chain = []
        while cur and cur not in seen and cur in by:
            seen.add(cur)
            chain.append(cur)
            cur = by[cur]["parent"]
        if chain:
            order = chain[::-1]     # kökten current'a
        if not order:
            for r in recs:
                if r["parent"] and r["parent"] in by:
                    continue
                stack = [r["id"]]
                while stack:
                    nid = stack.pop()
                    if nid in seen or nid not in by:
                        continue
                    seen.add(nid)
                    order.append(nid)
                    stack.extend(reversed([c for c in by[nid]["children"] if c in by]))
        for r in recs:
            if r["id"] not in seen:
                order.append(r["id"])

        out = [by[i] for i in order if i in by]

        # kronolojik düzeltme (orchestrator zaiChronoSort): eksik ts öne-doldur
        tss = [r["ts"] for r in out]
        if any(tss):
            fill = 0
            for i, t in enumerate(tss):
                if t:
                    fill = t
                else:
                    tss[i] = fill
            first = next((t for t in tss if t), 0)
            for i, t in enumerate(tss):
                if not t:
                    tss[i] = first
            idx = sorted(range(len(out)), key=lambda i: (tss[i],))
            out = [out[i] for i in idx]
        for r in out:
            self._reindex(r)
        return order, out

    def _reindex(self, r):
        n = r.get("node") or {}
        r["content"] = content_of(n.get("content"))
        r["parts"] = parts_of_node(n)
        r["files"] = files_of_node(n)
        r["has_content"] = bool(r["content"].strip() or r["parts"] or r["files"])

    # ---- döküm biçimleri ---- #

    def render_txt(self, meta, recs, clean=False, header_extra=""):
        L = []
        sep = "─" * 46
        L.append("%s · %s" % (self.mgr.label(), meta["title"]))
        L.append("çekilme: %s · %d mesaj" % (fmt_clock(time.time() * 1000), len(recs)))
        if clean:
            L.append("TEMİZ kopya — Thought Process / Ran commands hariç")
        else:
            L.append("TAM kopya — Thought Process + Ran commands dahil (kronolojik)")
        if header_extra:
            L.append(header_extra)
        L.append("")
        for r in recs:
            who = "KULLANICI" if r["role"] == "user" else ("AI" if r["role"] == "assistant" else r["role"].upper())
            L.append(sep)
            L.append("[%s] %s" % (who, fmt_clock(r["ts"])))
            body = []
            for p in r["parts"]:
                k = p["k"]
                if k == "t":
                    body.append(p["v"].rstrip())
                elif k == "r":
                    if not clean:
                        body.append("── Thought Process " + "─" * 24)
                        body.append(p["v"].rstrip())
                elif k == "c":
                    if not clean:
                        calls = p["v"] if isinstance(p["v"], list) else [p["v"]]
                        body.append("── Ran %d command%s " % (len(calls), "s" if len(calls) != 1 else "") + "─" * 20)
                        for i, c in enumerate(calls, 1):
                            body.append("  %d) %s" % (i, tool_call_line(c)))
                elif k == "f":
                    body.append("── Dosyalar " + "─" * 32)
                    for f in p["v"]:
                        sz = " (%s)" % fmt_bytes(f.get("size")) if f.get("size") else ""
                        body.append("  • %s%s  %s" % (f.get("name"), sz, f.get("url") or f.get("id") or ""))
                elif k == "x":
                    if not clean:
                        t = p.get("t") or "blok"
                        if t == "plan":
                            lines = plan_lines(p["v"])
                            if lines:
                                body.append("── Plan " + "─" * 36)
                                body.extend(lines)
                                continue
                        body.append("── %s " % t + "─" * (38 - min(len(t), 30)))
                        body.append(compact_json(p["v"], 600))
            if not body and r["content"]:
                body = [r["content"].rstrip()]
            elif not body and not r["files"]:
                body = ["(bu mesajın içeriği z.ai deposunda boş — muhtemelen yine çalışıyor)"]
            L.extend(body)
            L.append("")
        L.append(sep)
        L.append("son — %s" % fmt_clock(time.time() * 1000))
        return "\n".join(L)

    def render_md(self, meta, recs, clean=False):
        L = ["# %s" % meta["title"], ""]
        L.append("*Hesap: %s · çekilme: %s · %d mesaj*" % (
            self.mgr.label(), fmt_clock(time.time() * 1000), len(recs)))
        L.append("")
        for r in recs:
            who = "Kullanıcı" if r["role"] == "user" else "AI"
            L.append("## [%s] %s" % (who, fmt_clock(r["ts"])))
            L.append("")
            for p in r["parts"]:
                k = p["k"]
                if k == "t":
                    L.append(p["v"].rstrip())
                    L.append("")
                elif k == "r" and not clean:
                    L.append("> **Thought Process**")
                    L.append(">")
                    for ln in p["v"].rstrip().splitlines():
                        L.append("> " + ln)
                    L.append("")
                elif k == "c" and not clean:
                    calls = p["v"] if isinstance(p["v"], list) else [p["v"]]
                    L.append("**Ran %d command%s:**" % (len(calls), "s" if len(calls) != 1 else ""))
                    L.append("")
                    for c in calls:
                        L.append("- `%s`" % tool_call_line(c))
                    L.append("")
                elif k == "f":
                    L.append("**Dosyalar:**")
                    L.append("")
                    for f in p["v"]:
                        sz = " (%s)" % fmt_bytes(f.get("size")) if f.get("size") else ""
                        L.append("- %s%s — %s" % (f.get("name"), sz, f.get("url") or f.get("id") or ""))
                    L.append("")
                elif k == "x" and not clean:
                    t = p.get("t") or "blok"
                    lines = plan_lines(p["v"]) if t == "plan" else []
                    if lines:
                        L.append("**Plan:**")
                        L.append("")
                        L.extend("- " + x.strip() for x in lines)
                        L.append("")
                    else:
                        L.append("**%s:** `%s`" % (t, compact_json(p["v"], 600)))
                        L.append("")
            if not any(p["k"] in ("t", "f") for p in r["parts"]) and r["content"]:
                L.append(r["content"].rstrip())
                L.append("")
        return "\n".join(L)

    def render_json(self, meta, recs, raw=None):
        msgs = []
        for r in recs:
            m = {
                "id": r["id"], "role": r["role"],
                "ts": r["ts"], "ts_iso": datetime.fromtimestamp(r["ts"] / 1000).isoformat() if r["ts"] else None,
                "parent": r["parent"], "children": r["children"],
                "content": r["content"],
                "parts": r["parts"],
                "files": r["files"],
            }
            if raw is not None:
                m["raw_node"] = raw.get(r["id"])
            msgs.append(m)
        return json.dumps({
            "account": self.mgr.label(),
            "chat": meta, "message_count": len(recs), "messages": msgs,
        }, ensure_ascii=False, indent=2)


def write_out(content, out_path=None):
    if out_path:
        os.makedirs(os.path.dirname(os.path.abspath(out_path)) or ".", exist_ok=True)
        with open(out_path, "w", encoding="utf-8") as f:
            f.write(content)
        log_ok("yazıldı: %s (%s)" % (out_path, fmt_bytes(os.path.getsize(out_path))))
    else:
        sys.stdout.write(content)
        if not content.endswith("\n"):
            sys.stdout.write("\n")


def safe_rel_path(p):
    """workspace/depot yolundan GÜVENLİ göreli yol üretir (.. ve sürücü hariç)."""
    parts = [seg for seg in re.split(r"[/\\]", str(p)) if seg not in ("", ".", "..")]
    return os.path.join(*parts) if parts else "dosya"


def save_bytes(data, out_dir, name, keep_tree=False):
    """çakışmayı önleyerek dosya yazar; yazılan yolu döner.
    keep_tree=True → 'a/b/c.txt' klasör yapısıyla yazılır (workspace indirmesi)."""
    rel = safe_rel_path(name) if keep_tree else safe_name(os.path.basename(name))
    full = os.path.join(out_dir, rel)
    os.makedirs(os.path.dirname(full) or out_dir, exist_ok=True)
    root, ext = os.path.splitext(full)
    cand = full
    i = 1
    while os.path.exists(cand):
        cand = "%s_(%d)%s" % (root, i, ext)
        i += 1
    with open(cand, "wb") as f:
        f.write(data)
    return cand


def _save_flat(data, out_dir, name):
    root, ext = os.path.splitext(base)
    cand = os.path.join(out_dir, base)
    i = 1
    while os.path.exists(cand):
        cand = os.path.join(out_dir, "%s_(%d)%s" % (root, i, ext))
        i += 1
    with open(cand, "wb") as f:
        f.write(data)
    return cand
# --------------------------------------------------------------------------- #
# Komutlar                                                                    #
# --------------------------------------------------------------------------- #

def adhoc_acc(token, owui=None, name=None):
    """--token ile mağaza dışı (adhoc) hesap sözlüğü üretir."""
    j = jwt_decode(token or "")
    return {
        "id": "acc_adhoc",
        "name": name or (j.get("email") or "--token"),
        "email": j.get("email") or "",
        "userId": j.get("id") or "",
        "region": j.get("region") or "global",
        "token": token or "",
        "exp": int(j.get("exp") or 0),
        "owui": owui or "",
        "cookies": [],
    }


def resolve_account(args, store):
    """--token > --account > mağaza aktifi > GLM_TOKEN > mağazadaki tek hesap."""
    if getattr(args, "token", None):
        return adhoc_acc(args.token, getattr(args, "owui", None))
    if getattr(args, "account", None):
        acc = store.find(args.account)
        if not acc:
            die("HESAP_YOK", "'%s' ile eşleşen hesap yok — status ile listeye bak." % args.account)
        return acc
    env = os.environ.get("GLM_TOKEN")
    if env:
        found = store.by_token(env)
        if found:
            return found
        return adhoc_acc(env)
    act = store.active()
    if act:
        return act
    if len(store.accounts) == 1:
        return store.accounts[0]
    if store.accounts:
        ids = ", ".join("%s(%s)" % (a.get("name"), a.get("email")) for a in store.accounts)
        die("HESAP_SECILMEDI", "Birden çok hesap var, hangisi? use <ad> ile seç ya da --account ver.\n  hesaplar: %s" % ids)
    die("HESAP_YOK", "Hiç hesap yok — önce login yap.",
        "python3 glm_manager.py login --token JWT [--owui OWUI]  ya da  login --accounts accounts.json")


def make_mgr(args, store):
    acc = resolve_account(args, store)
    http = Http(proxy=getattr(args, "proxy", None),
                debug=getattr(args, "debug", False),
                timeout=getattr(args, "timeout", 20))
    mgr = GlmManager(http, store=store, account=acc,
                     debug=getattr(args, "debug", False))
    mgr.auto_refresh = not getattr(args, "no_refresh", False)
    return mgr


# ------------------------- login / status / refresh ------------------------- #

def cmd_login(args, store):
    n = 0
    if args.accounts:
        try:
            with open(args.accounts, "r", encoding="utf-8") as f:
                raw = json.load(f)
        except (OSError, ValueError) as e:
            die("DOSYA_HATASI", "accounts.json okunamadı: %s" % e)
        only = args.only or None
        accs = Store.from_orchestrator(raw, only=only)
        if not accs:
            die("HESAP_BULUNAMADI", "içe aktarılacak hesap yok%s." % (
                " (only=%s)" % args.only if args.only else ""))
        print("içe aktarılıyor: %s" % args.accounts)
        for a in accs:
            store.upsert(a)
            n += 1
            rem = (a.get("exp") or 0) - time.time()
            if a.get("exp"):
                tok = "DOLMUŞ" if rem <= 0 else ("%s kaldı" % fmt_ago((time.time() + rem) * 1000))
            else:
                tok = "?"
            print("  + %s <%s>  token:%s  owui:%s" % (
                a.get("name"), a.get("email"), tok,
                "var" if a.get("owui") else "YOK"))
        if not store.data.get("active") and store.accounts:
            store.set_active(accs[0]["id"])
        store.save()
        print("\n%d hesap mağazaya eklendi." % n)
        if args.refresh:
            print("\notomatik yenileme (--refresh):")
            _refresh_all(args, store)
        return
    if not (args.token or args.owui):
        die("GIRIS_YOK", "login için --token, --owui ya da --accounts gerek.")
    if args.owui and not args.token:
        print("owui cookie ile giriş — 30 günlük oturumdan token basılıyor…")
        stub = adhoc_acc("", args.owui, name=args.name)
        mgr = GlmManager(Http(), account=stub)
        mgr.refresh(save=False, force=True)
        args.token = mgr.token
        print("  + token alındı (%s)" % short_id(args.token))
    jwt = jwt_decode(args.token)
    if not jwt:
        die("TOKEN_BOZUK", "JWT çözülemedi — token'ı eksiksiz kopyaladığından emin ol.")
    if args.email and jwt.get("email") and jwt["email"] != args.email:
        log_warn("token e-postası (%s) verdiğin --email ile uyuşmuyor — token kazanır." % jwt["email"])
    acc = {
        "id": "acc_" + short_uuid(),
        "name": args.name or jwt.get("email") or "Hesap",
        "email": jwt.get("email") or args.email or "",
        "userId": jwt.get("id") or "",
        "region": jwt.get("region") or "global",
        "token": args.token,
        "tokenType": "v2",
        "exp": int(jwt.get("exp") or 0),
        "iat": int(jwt.get("iat") or 0),
        "owui": args.owui or "",
        "cookies": [],
        "lastRefreshStatus": "",
    }
    mgr = GlmManager(Http(), store=store, account=acc)
    print("doğrulanıyor (1 sayfa sohbet çekiliyor)…")
    try:
        cnt = mgr.verify()
        print("  + giriş KANITLANDI: %d sohbet listelendi" % cnt)
    except ToolError as e:
        die(e.code, e.msg, e.hint)
    acc = store.upsert(acc)
    store.set_active(acc["id"])
    store.save()
    print("hesap eklendi ve aktif yapıldı: %s <%s>" % (acc["name"], acc["email"]))


def _refresh_all(args, store):
    ok = fail = 0
    for a in store.accounts:
        http = Http(proxy=getattr(args, "proxy", None), debug=getattr(args, "debug", False))
        try:
            mgr = GlmManager(http, store=store, account=a)
            mgr.refresh(save=True, force=True)
            ok += 1
            print("  + %s: yeni token (%s), oturum bitişi %s" % (
                a.get("name"), short_id(a["token"], 12), fmt_clock(a.get("sessionExpiresAt"))))
        except ToolError as e:
            fail += 1
            print("  ! %s: %s — %s" % (a.get("name"), e.code, e.msg))
    print("\nyenileme: %d ok, %d hatalı" % (ok, fail))
    return fail


def cmd_refresh(args, store):
    if args.all:
        fail = _refresh_all(args, store)
        sys.exit(1 if fail else 0)
    mgr = make_mgr(args, store)
    try:
        mgr.refresh(save=True, force=True)
    except ToolError as e:
        die(e.code, e.msg, e.hint)
    print("yenilendi: %s" % mgr.label())
    print("  yeni token: %s (bitiş %s)" % (short_id(mgr.token, 16), fmt_clock(mgr.acc.get("exp") * 1000)))
    if mgr.acc.get("sessionExpiresAt"):
        print("  30 günlük oturum bitişi: %s" % fmt_clock(mgr.acc.get("sessionExpiresAt") * 1000))


def cmd_status(args, store):
    if not store.accounts and not getattr(args, "token", None):
        die("HESAP_YOK", "Hiç hesap yok — login yap.")
    accs = [ {"id": "acc_adhoc", "name": "(--token)", "email": "",
              "token": args.token or "", "owui": args.owui or "",
              "exp": int(jwt_decode(args.token or "").get("exp") or 0)} ] \
        if getattr(args, "token", None) else store.accounts
    print("mağaza: %s · %d hesap%s\n" % (
        store.path, len(accs),
        (" · aktif: %s" % store.active().get("name")) if store.active() else ""))
    hdr = "%-14s %-34s %-16s %-10s %s" % ("AD", "E-POSTA", "TOKEN", "OWUI", "DURUM")
    print(hdr)
    print("-" * len(hdr))
    for a in accs:
        rem = (a.get("exp") or 0) - time.time()
        tok = ("bitmiş" if rem <= 0 else fmt_ago((time.time() + rem) * 1000)) \
            if a.get("exp") else "?"
        if not a.get("token"):
            tok = "yok"
        live = ""
        if args.live:
            try:
                mgr = GlmManager(Http(proxy=getattr(args, "proxy", None)),
                                 store=store, account=a)
                cnt = mgr.verify()
                live = "CANLI ✓ (%d sohbet)" % cnt
                a = mgr.acc          # otomatik yenileme sonrası taze değerler
                rem = (a.get("exp") or 0) - time.time()
                if a.get("exp"):
                    tok = "bitmiş" if rem <= 0 else fmt_ago((time.time() + rem) * 1000)
            except ToolError as e:
                live = "ÖLÜ ✗ (%s)" % e.code
        print("%-14s %-34s %-16s %-10s %s%s" % (
            safe_name(a.get("name"), 14), safe_name(a.get("email"), 34), tok,
            "var" if a.get("owui") else "YOK",
            ("aktif · " if store.active() and a.get("id") == store.active().get("id") else ""),
            live))
        if a.get("lastChatTitle") and args.live:
            print("    ↳ son sohbet: %s (%s)" % (a.get("lastChatTitle"), fmt_clock(a.get("lastChatAt") or 0)))
    if not args.live:
        print("\n(gerçek canlı test için: status --live)")


def cmd_use(args, store):
    acc = store.find(args.account)
    if not acc:
        die("HESAP_YOK", "'%s' bulunamadı" % args.account)
    store.set_active(acc["id"])
    store.save()
    print("aktif hesap: %s <%s>" % (acc.get("name"), acc.get("email")))


def cmd_logout(args, store):
    if args.all:
        store.data["accounts"] = []
        store.data["active"] = None
        store.save()
        print("tüm hesaplar mağazadan silindi (%s)" % store.path)
        return
    if not args.id:
        die("ID_GEREKLI", "--id <hesap-adı-veya-id> ya da --all ver.")
    acc = store.find(args.id)
    if not acc:
        die("HESAP_YOK", "'%s' bulunamadı" % args.id)
    store.remove(acc["id"])
    store.save()
    print("silindi: %s <%s>" % (acc.get("name"), acc.get("email")))


# ------------------------- sohbetler (x2) ---------------------------------- #

def cmd_chats(args, store):
    mgr = make_mgr(args, store)
    if args.archive:
        return _cmd_archive(args, mgr)
    if args.chat:
        return _cmd_chat_dump(args, mgr)
    page = args.page
    total = 0
    while True:
        chats = mgr.chats_list(page)
        if not chats:
            if page == args.page:
                print("(sohbet yok)")
            break
        if page == args.page:
            print("%-4s %-14s %-6s %-44s %s" % ("#", "GÜNCEL", "MODEL", "BAŞLIK", "CHAT_ID"))
            print("-" * 100)
        for c in chats[: args.limit if args.limit and page == args.page else None]:
            total += 1
            print("%-4d %-14s %-6s %-44s %s" % (
                total, fmt_ago(c["updated"]), c["model"][:6] or "-", safe_name(c["title"], 44), c["id"]))
        if args.json:
            print(json.dumps(chats, ensure_ascii=False, indent=2))
        if not args.pages or page >= args.pages or not chats:
            break
        page += 1
        time.sleep(0.6)


def _cmd_chat_dump(args, mgr):
    p = ChatParser(mgr, args.chat, debug=getattr(args, "debug", False))
    print("sohbet çekiliyor: %s" % args.chat)
    meta, recs, raw = p.fetch()
    empty = sum(1 for r in recs if not r["has_content"])
    print("  + %d mesaj çözümlendi (%d ağaç düğümü, %d boş)" % (
        len(recs), len(recs), empty))
    fmt = args.format
    if fmt == "txt":
        out = p.render_txt(meta, recs, clean=args.clean)
    elif fmt == "md":
        out = p.render_md(meta, recs, clean=args.clean)
    elif fmt == "json":
        out = p.render_json(meta, recs, raw=raw.get("chat", {}).get("history", {}).get("messages") if args.raw else None)
    else:
        die("FORMAT_BILINMIYOR", "--format txt|md|json")
    if args.out:
        write_out(out, args.out)
        print("başlık: %s · %d mesaj · %s" % (meta["title"], len(recs), fmt_clock(meta["updated"])))
    else:
        print("\n" + out)


def _cmd_archive(args, mgr):
    outdir = args.archive
    os.makedirs(outdir, exist_ok=True)
    pages = args.pages or 1
    done = skip = fail = 0
    index = []
    for page in range(args.page, args.page + pages):
        chats = mgr.chats_list(page)
        if not chats:
            break
        for c in chats:
            fn = os.path.join(outdir, "%s__%s.txt" % (safe_name(c["title"]), c["id"][:8]))
            if os.path.exists(fn) and not args.force:
                skip += 1
                continue
            try:
                p = ChatParser(mgr, c["id"])
                meta, recs, _ = p.fetch()
                write_out(p.render_txt(meta, recs, clean=args.clean), fn)
                done += 1
                index.append({"id": c["id"], "title": meta["title"], "file": os.path.basename(fn),
                              "messages": len(recs), "updated": meta["updated"]})
            except ToolError as e:
                fail += 1
                print("  ! %s: %s" % (c["title"], e.msg))
            time.sleep(0.5)
    if index:
        write_out(json.dumps(index, ensure_ascii=False, indent=2),
                  os.path.join(outdir, "_index.json"))
    print("\narşiv: %d çekildi, %d atlandı (var), %d hata → %s" % (done, skip, fail, outdir))


def cmd_search(args, store):
    mgr = make_mgr(args, store)
    q = args.query.lower()
    pages = args.pages or 2
    hits = 0
    print("başlıklarda aranıyor: '%s' (sayfa 1-%d)…" % (args.query, pages))
    for page in range(1, pages + 1):
        chats = mgr.chats_list(page)
        if not chats:
            break
        for c in chats:
            if q in c["title"].lower():
                hits += 1
                print("  [sayfa %d] %-52s %s (%s)" % (page, safe_name(c["title"], 52), c["id"], fmt_ago(c["updated"])))
        time.sleep(0.4)
    if args.deep:
        print("derin arama: sohbet İÇERİKLERİ taranıyor (sayfa 1-%d)… bu biraz sürebilir." % (args.deep_pages or 2))
        for page in range(1, (args.deep_pages or 2) + 1):
            chats = mgr.chats_list(page)
            if not chats:
                break
            for c in chats:
                if q in c["title"].lower():
                    continue
                try:
                    p = ChatParser(mgr, c["id"])
                    meta, recs, _ = p.fetch()
                    for r in recs:
                        blob = " ".join([r["content"]] +
                                        [str(x.get("v", "")) for x in r["parts"]]).lower()
                        if q in blob:
                            hits += 1
                            i = blob.index(q)
                            ctx = blob[max(0, i - 60):i + 90].replace("\n", " ")
                            print("  [içerik] %-42s %s\n      …%s…" % (safe_name(c["title"], 42), c["id"], ctx))
                            break
                except ToolError:
                    pass
                time.sleep(0.4)
    print("\n%d eşleşme." % hits)


# ------------------------- dosyalar (x3) ----------------------------------- #

def cmd_taskfiles(args, store):
    mgr = make_mgr(args, store)
    print("sohbet ağacı çekiliyor: %s" % args.chat)
    p = ChatParser(mgr, args.chat)
    meta, recs, _ = p.fetch()
    asst = [r for r in recs if r["role"] == "assistant"]
    if args.msg:
        asst = [r for r in asst if r["id"] == args.msg] or [{"id": args.msg, "ts": 0}]
    if not asst:
        die("MESAJ_YOK", "bu sohbette assistant mesajı yok")
    scan = asst[-args.scan:] if args.scan else asst
    print("%d assistant mesajı taranıyor (storage/versions depoları)…" % len(scan))
    prefix = "" if args.all_folders else "download"
    found_total = 0
    groups = []
    for r in scan:
        files = mgr.task_files(r["id"], prefix=prefix)
        if not files:
            continue
        found_total += len(files)
        groups.append((r, files))
        print("\n─ mesaj %s (%s) — %d dosya" % (short_id(r["id"]), fmt_clock(r["ts"]), len(files)))
        for f in files:
            print("   %-58s %10s  %s" % (
                safe_name(str(f.get("key", "dosya")), 58),
                fmt_bytes(f.get("size")),
                fmt_clock(any_to_ms(f.get("last_modified") or f.get("lastModified") or 0))))
    if not groups:
        print("\nhiç dosya bulunamadı.%s" % (
            "" if args.all_folders else "  (görev üretimi 'download' klasörüne değilse: --all-folders dene)"))
        return
    print("\nTOPLAM: %d dosya / %d mesajda" % (found_total, len(groups)))
    if args.download:
        outdir = args.out or "task_files"
        n = 0
        for r, files in groups:
            for f in files:
                key = str(f.get("key") or f.get("name") or "dosya")
                try:
                    data = mgr.task_file_download(r["id"], key)
                except ToolError as e:
                    print("  ! %s: %s" % (key, e.msg))
                    continue
                sub = os.path.join(outdir, safe_name(short_id(r["id"], 6)))
                path = save_bytes(data, sub, os.path.basename(key))
                n += 1
                print("  + %s ← %s (%s)" % (path, short_id(key, 40), fmt_bytes(len(data))))
        print("\nindirilen: %d dosya → %s" % (n, outdir))


def cmd_wsfiles(args, store):
    mgr = make_mgr(args, store)
    tree = mgr.ws_tree(args.chat)
    if tree is None:
        die("WS_YOK", "workspace ağacı alınamadı — bu sohbet web-dev tipinde olmayabilir "
                      "ya da pod kapalı. Önce: sandbox up --chat %s" % args.chat)
    paths = [t for t in tree if not t.endswith("/")]
    if args.path:
        paths = [t for t in paths if t.startswith(args.path)]
    if not paths:
        print("workspace boş (0 dosya).")
        return
    if args.download:
        outdir = args.out or "ws_files"
        n = size_total = 0
        for i, fp in enumerate(paths, 1):
            try:
                data = mgr.ws_file(args.chat, fp)
            except ToolError as e:
                print("  ! %s: %s" % (fp, e.msg))
                continue
            dst = save_bytes(data, outdir, fp, keep_tree=True)
            n += 1
            size_total += len(data)
            print("  [%d/%d] %s (%s)" % (i, len(paths), fp, fmt_bytes(len(data))))
        print("\nindirilen: %d dosya (%s) → %s" % (n, fmt_bytes(size_total), outdir))
        return
    if args.json:
        print(json.dumps(tree, ensure_ascii=False, indent=2))
        return
    print("workspace ağacı — %d dosya\n" % len(paths))
    for t in tree:
        mark = "📁" if t.endswith("/") else "📄"
        print("  %s %s" % (mark, t))


def cmd_download(args, store):
    mgr = make_mgr(args, store)
    if not (args.file_id or args.url):
        die("KAYNAK_YOK", "--file-id VEYA --url ver.")
    try:
        data = mgr.chat_file_download(args.file_id or args.url, None)
    except ToolError as e:
        die(e.code, e.msg, e.hint)
    out = args.out or ("dosya_" + short_uuid())
    path = save_bytes(data, os.path.dirname(os.path.abspath(out)) or ".", os.path.basename(out))
    print("indirildi: %s (%s)" % (path, fmt_bytes(len(data))))


# ------------------------- sandbox (x4) ------------------------------------ #

def _strip_chat(cid):
    return cid[5:] if cid.startswith("chat-") else cid


def cmd_sandbox(args, store):
    mgr = make_mgr(args, store)
    act = args.action
    if act in ("status", "up", "down", "history", "recover") and not args.chat:
        die("CHAT_GEREKLI", "sandbox %s için --chat CHAT_ID gerekli." % act)
    if act == "list":
        lst = mgr.sandbox_list()
        if not lst:
            print("bağlı sandbox yok.")
            return
        print("%-26s %-40s %-10s %s" % ("SANDBOX", "SOHBET", "AKTİF", "DURUM"))
        print("-" * 96)
        for w in lst:
            print("%-26s %-40s %-10s %s" % (
                short_id(w["id"], 24), safe_name("%s (%s)" % (w["title"], _strip_chat(w["chat_id"])), 40),
                "evet" if w["is_active"] else "hayır", w["status"]))
    elif act == "status":
        st = mgr.sandbox_status(args.chat)
        print(json.dumps(st, ensure_ascii=False, indent=2))
    elif act == "up":
        print("sandbox bağlanıyor (up) — bu birkaç saniye sürebilir…")
        res = mgr.sandbox_up(_strip_chat(args.chat))
        if res["ok"]:
            print("  + HAZIR: %s (%s)" % (res["message"], res["status"]))
            if res.get("events"):
                print("  · akış: %s" % " → ".join(e.get("status") or "?" for e in res["events"] if isinstance(e, dict)))
        else:
            die("SANDBOX_UP_HATA", "%s (%s)" % (res["message"], res["status"]))
    elif act == "down":
        res = mgr.sandbox_down(args.chat)
        if res["ok"]:
            print("  + KOPTU: %s" % (res["message"] or "workspace silindi"))
        else:
            die("SANDBOX_DOWN_HATA", "%s (HTTP %s)" % (res.get("message"), res.get("status")))
    elif act == "history":
        commits = mgr.sandbox_git_log(_strip_chat(args.chat), limit=args.limit or 50)
        if commits is None:
            die("GITLOG_YOK", "sürüm geçmişi alınamadı — workspace hiç açılmamış olabilir.")
        if not commits:
            print("(sürüm geçmişi boş)")
            return
        print("%d sürüm:\n" % len(commits))
        for c in commits:
            if not isinstance(c, dict):
                continue
            rev = c.get("commit_hash") or c.get("rev") or c.get("hash") or c.get("id") or "?"
            short = c.get("short_hash") or str(rev)[:8]
            ts = any_to_ms(c.get("committed_at") or c.get("timestamp") or c.get("time"))
            msg = c.get("message") or c.get("subject") or ""
            print("  %-10s %s  %s" % (short, fmt_clock(ts), safe_name(str(msg), 70)))
    elif act == "recover":
        _cmd_sandbox_recover(args, mgr)
    else:
        die("EYLEM_BILINMIYOR", "sandbox list|status|up|down|history|recover")


def _cmd_sandbox_recover(args, mgr):
    """EFSANE kurtarma: sıfırlanan/uyuyan sandbox'ı yeniden bağla + dosyaları indir."""
    cid = _strip_chat(args.chat)
    outdir = args.out or ("sandbox_recover_%s" % short_uuid())
    print("KURTARMA — sohbet: %s" % cid)
    # 1) bağlı mı?
    try:
        attached = any(_strip_chat(w["chat_id"]) == cid for w in mgr.sandbox_list())
    except ToolError as e:
        log_warn("user-fc alınamadı (%s) — yine de 'up' denenecek" % e.code)
        attached = False
    if attached:
        print("  + sandbox ZATEN bağlı (pod sıcak) — indirmeye geçiliyor")
    else:
        if args.no_up:
            die("SANDBOX_BAGLI_DEGIL", "pod user-fc'de görünmüyor ve --no-up verildi — bağlanmadan dosya çekilemez.",
                "Not: user-fc yalnızca AYAKTA (sıcak) pod'ları listeler; 'up' ile kayıt anında dirilir.")
        print("  · pod listede yok (soğuk/sıfırlanmış olabilir) — yeniden bağlanıyor (workspaces/up)…")
        res = mgr.sandbox_up(cid)
        if res["ok"]:
            print("  + bağlandı: %s (%s)" % (res["message"], res["status"]))
        else:
            die("SANDBOX_UP_HATA", "yeniden bağlanamadı: %s (%s)" % (res["message"], res["status"]),
                "sınır doluysa önce 'sandbox list' ile görünmez birini 'sandbox down' ile kopar.")
    # 2) ağaç
    tree = mgr.ws_tree(cid)
    if tree is None:
        commits = mgr.sandbox_git_log(cid)
        die("WS_AGAC_YOK", "workspace ağacı alınamadı (pod ayakta değil ya da sohbet web-dev değil)."
            + (" git geçmişinde %d sürüm var ama dosya listesi çekilemiyor — birkaç dakika sonra tekrar dene." % len(commits)
               if commits else ""))
    files = [t for t in tree if not t.endswith("/")]
    if not files:
        print("  ! workspace ağacı BOŞ — dosya kalmamış.")
        commits = mgr.sandbox_git_log(cid) or []
        if commits:
            print("    ama git geçmişinde %d sürüm var — dosya yolları bilinmediği için "
                  "eski revlerden yalnız bilinen adlar çekilebilir." % len(commits))
        return
    # 3) HEAD indirme
    print("  · %d dosya indiriliyor (HEAD)…" % len(files))
    n = 0
    for i, fp in enumerate(files, 1):
        try:
            data = mgr.ws_file(cid, fp, rev="HEAD")
            save_bytes(data, outdir, fp, keep_tree=True)
            n += 1
            print("    [%d/%d] %s (%s)" % (i, len(files), fp, fmt_bytes(len(data))))
        except ToolError as e:
            print("    ! %s: %s" % (fp, e.msg))
    print("  + HEAD: %d/%d dosya → %s" % (n, len(files), outdir))
    # 4) not: eski SÜRÜM içerik indirme — z.ai files/content 'rev' parametresini
    # sessizce yok sayıyor (canlı test: sahte rev bile HEAD içeriğini döndürür);
    # bu yüzden kurtarma her zaman son commit = en güncel dosya durumudur.
    # Sürüm listesi bilgi amaçlı: sandbox history --chat ...
    commits = mgr.sandbox_git_log(cid) or []
    if commits:
        print("  · çalışma geçmişi: %d sürüm (liste: sandbox history) — kurtarılan "
              "içerik = son commit" % len(commits))
    print("\nKURTARMA TAMAM → %s" % outdir)


# ------------------------- kota / modeller ---------------------------------- #

def cmd_quota(args, store):
    mgr = make_mgr(args, store)
    q = mgr.quota()
    print("kota [%s] — %s" % (q["feature"], mgr.label()))
    print("  kalan : %s / %s" % (q["remaining"], q["limit"]))
    print("  kullanılan: %s · durum: %s" % (q["used"], q["status"]))
    if q.get("reset_at"):
        print("  sıfırlanma: %s (%s)" % (fmt_clock(any_to_ms(q["reset_at"])), fmt_ago(any_to_ms(q["reset_at"]))))


def cmd_models(args, store):
    mgr = make_mgr(args, store)
    ms = mgr.models()
    print("%d model:\n" % len(ms))
    for m in ms:
        print("  %-28s %-34s %s  %s" % (
            m["id"], safe_name(m["name"], 34),
            "AKTİF" if m["is_active"] else "kapalı",
            ",".join(m["tags"])))


# --------------------------------------------------------------------------- #
# CLI                                                                         #
# --------------------------------------------------------------------------- #

def build_cli():
    ap = argparse.ArgumentParser(
        prog=PROG,
        description="glm_manager.py v%s — chat.z.ai (GLM) hesap yöneticisi: giriş (x1), "
                    "sohbet dökümü (x2), dosya indirme (x3), sandbox kurtarma (x4)." % VERSION,
        epilog="Örnekler için: python3 %s --help  |  dosya başındaki docstring" % PROG)
    ap.add_argument("--store", default=None, help="hesap mağazası dosyası (öntanımlı: yanındaki glm_accounts.json)")
    ap.add_argument("--token", default=None, help="JWT token (mağazayı atlar)")
    ap.add_argument("--owui", default=None, help="__Secure-owui_refresh değeri (token'a eşlik eder)")
    ap.add_argument("--account", default=None, help="hesap adı/e-posta/id (mağazadan seç)")
    ap.add_argument("--proxy", default=None, help="http://... veya socks5://... proxy")
    ap.add_argument("--debug", action="store_true", help="ayrıntılı istek günlüğü")
    ap.add_argument("--timeout", type=int, default=20, help="HTTP zaman aşımı sn (öntanımlı 20)")
    sub = ap.add_subparsers(dest="cmd")

    p = sub.add_parser("login", help="hesap ekle: --token / --owui / --accounts dosyası")
    p.add_argument("--token", default=None, help="JWT token (1 saatlik)")
    p.add_argument("--owui", default=None, help="30 günlük __Secure-owui_refresh")
    p.add_argument("--accounts", default=None, help="zai-orchestrator accounts.json'u içe aktar")
    p.add_argument("--only", nargs="*", help="--accounts ile yalnız bu isimleri al")
    p.add_argument("--name", default=None, help="hesaba ad ver")
    p.add_argument("--email", default=None, help="e-posta (doğrulamada karşılaştırılır)")
    p.add_argument("--refresh", action="store_true", help="içe aktarmadan sonra hepsini yenile")
    p.set_defaults(fn=cmd_login)

    p = sub.add_parser("status", help="hesapları ve token durumunu listele")
    p.add_argument("--live", action="store_true", help="canlı doğrulama (her hesaba 1 istek)")
    p.set_defaults(fn=cmd_status)

    p = sub.add_parser("refresh", help="token'ı 30 günlük oturumdan yenile")
    p.add_argument("--all", action="store_true", help="tüm hesapları yenile")
    p.set_defaults(fn=cmd_refresh)

    p = sub.add_parser("use", help="aktif hesabı seç")
    p.add_argument("account", help="hesap adı/e-posta/id")
    p.set_defaults(fn=cmd_use)

    p = sub.add_parser("logout", help="hesabı mağazadan sil")
    p.add_argument("--id", default=None, help="hesap adı/e-posta/id")
    p.add_argument("--all", action="store_true", help="tümünü sil")
    p.set_defaults(fn=cmd_logout)

    p = sub.add_parser("chats", help="sohbet listesi VEYA tek sohbetin TAM dökümü")
    p.add_argument("--page", type=int, default=1, help="başlangıç sayfası")
    p.add_argument("--pages", type=int, default=None, help="toplam sayfa sayısı (liste)")
    p.add_argument("--limit", type=int, default=None, help="liste: en fazla bu kadar satır")
    p.add_argument("--json", action="store_true", help="liste: ham JSON bas")
    p.add_argument("--chat", default=None, help="chatId → TAM döküm (thought + commands dahil)")
    p.add_argument("--clean", action="store_true", help="döküm: düşünce/komutlar HARİÇ yalnız metin")
    p.add_argument("--format", default="txt", choices=["txt", "md", "json"], help="döküm biçimi")
    p.add_argument("--out", default=None, help="dosyaya yaz")
    p.add_argument("--raw", action="store_true", help="json: ham düğümleri de ekle")
    p.add_argument("--archive", default=None, help="KLASÖR: tüm sohbetleri txt olarak dök")
    p.add_argument("--force", action="store_true", help="arşiv: mevcut dosyaların üzerine yaz")
    p.set_defaults(fn=cmd_chats)

    p = sub.add_parser("search", help="başlıkta (ve isteğe bağlı içerikte) ara")
    p.add_argument("query")
    p.add_argument("--pages", type=int, default=2)
    p.add_argument("--deep", action="store_true", help="sohbet içeriklerini de tara")
    p.add_argument("--deep-pages", type=int, default=2)
    p.set_defaults(fn=cmd_search)

    p = sub.add_parser("taskfiles", help="görev dosyaları: listele + indir (x3)")
    p.add_argument("--chat", required=True, help="chatId")
    p.add_argument("--all-folders", action="store_true", help="'download' dışındaki klasörleri de gör")
    p.add_argument("--download", action="store_true", help="dosyaları indir")
    p.add_argument("--out", default=None, help="indirme klasörü")
    p.add_argument("--msg", default=None, help="yalnız bu mesaj id'sini tara")
    p.add_argument("--scan", type=int, default=25, help="en yeni N assistant mesajını tara")
    p.set_defaults(fn=cmd_taskfiles)

    p = sub.add_parser("wsfiles", help="workspace dosyaları: ağaç + indir (x3)")
    p.add_argument("--chat", required=True, help="chatId")
    p.add_argument("--download", action="store_true", help="tüm dosyaları indir")
    p.add_argument("--out", default=None, help="indirme klasörü")
    p.add_argument("--path", default=None, help="yalnız bu önek altındakiler")
    p.add_argument("--json", action="store_true", help="ham ağacı JSON bas")
    p.set_defaults(fn=cmd_wsfiles)

    p = sub.add_parser("download", help="sohbet eki indir (/api/v1/files/{id}/content)")
    p.add_argument("--file-id", default=None)
    p.add_argument("--url", default=None, help="chat.z.ai dosya URL'i")
    p.add_argument("--out", default=None, help="hedef dosya yolu")
    p.set_defaults(fn=cmd_download)

    p = sub.add_parser("sandbox", help="sandbox yaşam döngüsü + KURTARMA (x4)")
    p.add_argument("action", choices=["list", "status", "up", "down", "history", "recover"])
    p.add_argument("--chat", default=None, help="chatId")
    p.add_argument("--out", default=None, help="recover: indirme klasörü")
    p.add_argument("--limit", type=int, default=50, help="history: sürüm sayısı")
    p.add_argument("--no-up", action="store_true", help="recover: otomatik 'up' yapma")
    p.set_defaults(fn=cmd_sandbox)

    p = sub.add_parser("quota", help="mesaj hakkı")
    p.set_defaults(fn=cmd_quota)

    p = sub.add_parser("models", help="model listesi")
    p.set_defaults(fn=cmd_models)

    return ap


def main(argv=None):
    ap = build_cli()
    args = ap.parse_args(argv)
    if not getattr(args, "fn", None):
        ap.print_help()
        sys.exit(2)
    store_path = args.store or default_store_path()
    store = Store(store_path)
    try:
        args.fn(args, store)
    except ToolError as e:
        die(e.code, e.msg, e.hint)
    except KeyboardInterrupt:
        print("\nkesildi.")
        sys.exit(130)


if __name__ == "__main__":
    main()
