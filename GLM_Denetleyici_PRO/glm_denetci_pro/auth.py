# -*- coding: utf-8 -*-
"""GLM_Denetleyici_PRO v2.0 — kimlik yönetimi.

TokenStore: JWT tazeliği, __Secure-owui_refresh ile otomatik yenileme
(z.ai Aralık 2026 X-WebUI-CSRF koruması aşımı — canlı doğrulandı),
state önbelleği (0600) ve glm-model-switcher formatındaki accounts.json
çoklu hesap deposu (tokenler ASLA log'a yazılmaz).
"""
import json
import os
import time

from .config import DEFAULT_STATE, CSRF_HEADERS
from .security import log, jwt_seconds_left, mask_token, chmod600
from .net import http, ApiError


class TokenStore:
    """Token + refresh ikilisinin tek sahibi. Doğrulama gerçek uçla yapılır:
    GET /api/v1/chats/?page=1 (denetimin zaten ihtiyacı olan çağrı)."""

    def __init__(self, token=None, refresh=None, state_path=DEFAULT_STATE,
                 json_mode=False):
        self.token = None
        self.refresh_val = None
        self.token_source = None
        self.user_email = None
        self.state_path = state_path
        self.json_mode = json_mode
        if token:
            self.token, self.token_source = token, "--token"
        if refresh:
            self.refresh_val = refresh
        if not self.token:
            if os.path.exists(state_path):
                try:
                    st = json.load(open(state_path))
                    self.token = st.get("token")
                    self.token_source = f"state({state_path})"
                    if not self.refresh_val:
                        self.refresh_val = st.get("refresh")
                except Exception:
                    pass

    # -- yaşam döngüsü -----------------------------------------------------
    def ensure(self):
        """Token yoksa öl; varsa tazeliğini doğrula, bayatsa yenile."""
        if not self.token:
            self.die("Token yok. --token <JWT> ver, --accounts ile hesap seç "
                     "veya --state dosyası hazırla.")
        self.auth_check_and_refresh()

    def auth_check_and_refresh(self):
        left = jwt_seconds_left(self.token)
        if left is not None and left > 120:
            log(f"token taze görünüyor (~{left // 60} dk kaldı) — refresh gerekmiyor")
            return
        log("token bayat/süresiz — gerçek uçla deneniyor (chat listesi)...")
        try:
            d = http("GET", "/api/v1/chats/?page=1&type=all&channel=zai-web&project_id=none",
                     token=self.token)
            items = d if isinstance(d, list) else (d.get("data") or d.get("chats") or [])
            if isinstance(items, list):
                log("token ÇALIŞIYOR (chat listesi açıldı)")
                return
        except ApiError as e:
            if e.code not in (401, 403):
                raise
        self.do_refresh()
        try:
            http("GET", "/api/v1/chats/?page=1&type=all&channel=zai-web&project_id=none",
                 token=self.token)
            log("yenilenen token doğrulandı ✓")
        except ApiError as e:
            self.die(f"refresh döndü ama token yine reddedildi (HTTP {e.code}) — "
                     "refresh değeri bayat olabilir")

    def do_refresh(self):
        if not self.refresh_val:
            self.die("token bayat ve refresh (__Secure-owui_refresh) verilmedi — yenilenemez.")
        log("__Secure-owui_refresh ile token yenileniyor (X-WebUI-CSRF:1)...")
        cookie = f"__Secure-owui_refresh={self.refresh_val}"
        newtok = None
        # Deneme 1: cookie + X-WebUI-CSRF (chat.z.ai web akışı — Charles'tan doğrulandı)
        try:
            r = http("POST", "/api/v1/auths/refresh", cookie=cookie, body={},
                     extra_headers=CSRF_HEADERS)
            data = r.get("data") if isinstance(r, dict) else None
            if isinstance(r, dict):
                newtok = (data or {}).get("token") or r.get("token") or r.get("access_token")
                nr = (data or {}).get("refresh_token") or r.get("refresh_token")
                if nr:
                    self.refresh_val = nr
        except Exception as e:
            log(f"  deneme-1 ({type(e).__name__}: {str(e)[:100]}) — deneme-2: JSON gövde")
        # Deneme 2: JSON gövde + CSRF
        if not newtok:
            try:
                r = http("POST", "/api/v1/auths/refresh",
                         body={"refresh_token": self.refresh_val},
                         extra_headers=CSRF_HEADERS)
                data = r.get("data") if isinstance(r, dict) else None
                newtok = (data or {}).get("token") or r.get("token") or r.get("access_token")
                nr = (data or {}).get("refresh_token") or r.get("refresh_token")
                if nr:
                    self.refresh_val = nr
            except Exception as e:
                log(f"  deneme-2 başarısız: {type(e).__name__}: {str(e)[:160]}")
        if not newtok:
            self.die("refresh başarısız — __Secure-owui_refresh değeri bayat olabilir; "
                     "chat.z.ai'den TAZE token + refresh al.")
        self.token = newtok
        self.token_source = "refresh(X-WebUI-CSRF)"
        left = jwt_seconds_left(newtok) or 0
        log(f"token yenilendi (yeni ömür ~{max(0, left) // 60} dk) [{mask_token(newtok)}]")
        self.save_state()

    def save_state(self):
        try:
            sdir = os.path.dirname(os.path.abspath(self.state_path))
            if sdir:
                os.makedirs(sdir, exist_ok=True)
            with open(self.state_path, "w") as f:
                json.dump({"token": self.token, "refresh": self.refresh_val,
                           "updated": int(time.time() * 1000)}, f)
            chmod600(self.state_path)
        except Exception as e:
            log(f"uyarı: state kaydedilemedi: {e}")

    def die(self, msg):
        log("HATA: " + msg)
        if self.json_mode:
            import sys
            print(json.dumps({"ok": False, "error": msg}, ensure_ascii=False))
            sys.exit(2)
        raise SystemExit(2)


# ---------------------------------------------------------------------------
# accounts.json — glm-model-switcher v2 formatı (canlı şema):
#   {"version":2, "accounts":[{"name":"Hesap 9","email":...,"token":JWT,
#                              "owui":"__Secure-owui_refresh değeri",...}]}
# Tolerant yükleme: liste/dict, owui|refresh|secure anahtarları hepsi kabul.
# ---------------------------------------------------------------------------
def load_accounts_file(path):
    try:
        with open(path) as f:
            data = json.load(f)
    except Exception as e:
        raise SystemExit(f"accounts dosyası okunamadı ({path}): {e}")
    raw = data.get("accounts") if isinstance(data, dict) else data
    if not isinstance(raw, list):
        raise SystemExit("accounts dosyası formatı tanınamadı: 'accounts' listesi yok")
    out = []
    for i, el in enumerate(raw, 1):
        if not isinstance(el, dict):
            continue
        tok = el.get("token") or el.get("jwt") or ""
        ref = (el.get("owui") or el.get("refresh") or el.get("secure")
               or el.get("__Secure-owui_refresh") or "")
        if not tok and not ref:
            continue
        out.append({
            "index": len(out) + 1,
            "name": el.get("name") or f"Hesap {i}",
            "email": el.get("email") or "",
            "token": tok, "refresh": ref,
        })
    if not out:
        raise SystemExit("accounts dosyasında token/refresh taşıyan hesap yok")
    return out


def pick_account(accounts, selector):
    """Seçici: 'Hesap 9' / '9' (sıra) / e-posta alt-dizesi / acc id."""
    s = str(selector).strip().lower()
    for acc in accounts:
        if s == str(acc["index"]) or s == (acc["name"] or "").lower():
            return acc
    for acc in accounts:
        if s and s in (acc["email"] or "").lower():
            return acc
        if s and s in (acc["name"] or "").lower():
            return acc
    raise SystemExit(f"hesap bulunamadı: {selector!r} — "
                     f"mevcut: {', '.join(a['name'] for a in accounts)}")


def resolve_credentials(args):
    """--token/--refresh VEYA --accounts/--account → TokenStore. Tokenler
    seçildikten sonra bile maskelenerek loglanır, asla bütünüyle yazılmaz."""
    if getattr(args, "account", None):
        path = getattr(args, "accounts", None) or "accounts.json"
        accounts = load_accounts_file(path)
        acc = pick_account(accounts, args.account)
        log(f"hedef seçildi: {acc['name']} <{acc['email']}> — token: {mask_token(acc['token'])}")
        return TokenStore(token=acc["token"] or None,
                          refresh=acc["refresh"] or None,
                          state_path=getattr(args, "state", None) or DEFAULT_STATE,
                          json_mode=getattr(args, "json", False))
    return TokenStore(token=getattr(args, "token", None),
                      refresh=getattr(args, "refresh", None),
                      state_path=getattr(args, "state", None) or DEFAULT_STATE,
                      json_mode=getattr(args, "json", False))
