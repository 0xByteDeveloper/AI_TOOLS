#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
GLM_Denetleyici_PRO v2.0 — TEK-DOSYA EDİSYONU (portable, stdlib-only, Python 3.8+)
================================================================================================
Bu dosya tools/build_single.py tarafından glm_denetci_pro/ paket modüllerinden
OTOMATİK üretilir — elle düzenlemeyin; kaynağı glm_denetci_pro/*.py + build_single.py.

NE YAPAR (mekanik kol — denetim hükmünü skills/GOD_MOD_DENETCI_SKILL.md verir):
  1) TOKEN   : Bearer JWT doğrular; bayatsa __Secure-owui_refresh ile yeniler
               (/api/v1/auths/refresh + X-WebUI-CSRF:1 — canlı doğrulandı).
  2) HESAP   : --accounts accounts.json --account "Hesap 9" ile çoklu hesap.
  3) ÇEKİM   : Chatlinkteki TÜM mesajlar (ağaç + alternatif dallar):
               TIP 1 (default): normal mesaj + planlar | TIP 2: + düşünme + komutlar.
  4) PENCERE : > --last mesaj varsa analiz penceresi = son N (default 50).
  5) DOSYA   : zip/rar/dosya tespiti (storage API) + --files indirme +
               ZIP bütünlük doğrulama (testzip) + arşiv iç envanteri.
  6) GITHUB  : repo tespiti + varlık testi + klon; --clone-mode sparse ile
               blob-filtreli seçici indirme; 'pushladım' ama repo YOK → bulgu.
  7) DÖNGÜ   : döngü-dedektörü — kullanıcı eko'su, tekrarlanan iddialar,
               erteleme dili, AÇIK kalan görev maddeleri → LOOP_BULGULARI.md.
  8) ÇIKTI   : denetim_girdisi.md paketi → beyin (skill) 6-faz hattını koşar.

KULLANIM:
  python3 glm_denetci.py --token <JWT> [--refresh <owui>] --chat <link|id> [seçenekler]
  python3 glm_denetci.py --accounts accounts.json --account "Hesap 9" --chat <link|id>
  python3 glm_denetci.py list-chats --token <JWT>            # id bulmak için
  python3 glm_denetci.py sparse --repo <url> --dirs klasor1,klasor2
  python3 glm_denetci.py doctor                              # ortam öz-diyagnostiği
  python3 glm_denetci.py version

ÇIKTI DİZİNİ (--out):
  sohbet_tip{1,2}.md        analiz penceresi dökümü (redakte)
  sohbet_tam_tip{1,2}.md    TÜM mesajlar (alternatif dallar dahil)
  sohbet_ham.json           ham veri (0600 — token içerebilir)
  LOOP_BULGULARI.md         döngü-dedektörü sinyalleri (eksik bırakılan işler)
  dosyalar/ + DOSYA_LISTESI.md   (bütünlük + envanter sütunlarıyla)
  repolar/ + REPO_LISTESI.md
  denetim_girdisi.md        ← DENETÇİ BEYNİNİN GİRDİSİ
  ozet.json  ·  glm_denetci_state.json (0600)

GÜVENLİK: token/refresh hiçbir çıktıya kasıtlı yazılmaz; dökümlerde REDAKTÖR
çalışır ([JWT-RED], github_pat_[RED], __Secure-owui_refresh=[RED]).
""" 

# ============================================================================
# >>> MODÜL: glm_denetci_pro/config.py
# ============================================================================
"""GLM_Denetleyici_PRO v2.0 — yapılandırma + sabitler (tek kaynak).

Bu modül: uç noktalar, kullanıcı-ajanı, arşiv uzantıları, GitHub kara listesi,
redaksiyon desenleri ve döngü-dedektörü sinyal kataloğu. Diğer tüm modüller
buradaki sabitleri kullanır (tek-dosya birleştirmede ilk sırada yer alır).
"""
import re

__VERSION__ = "2.0"

BASE = "https://chat.z.ai"
GITHUB_API_BASE = "https://api.github.com"
CODELOAD_BASE = "https://codeload.github.com"
UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/138.0.0.0 Safari/537.36")
MAX_HTTP_TRIES = 4
DEFAULT_STATE = "glm_denetci_state.json"
DEFAULT_OUTDIR = "glm_denetci_cikti"
DEFAULT_LAST = 50            # analiz penceresi: son N mesaj (0 = hepsi)
XREGION = "overseas"
CSRF_HEADERS = {"X-WebUI-CSRF": "1"}   # z.ai Aralık 2026 CSRF koruması (canlı doğrulandı)

ARCHIVE_EXTS = {".zip", ".rar", ".7z", ".tar", ".gz", ".bz2", ".xz", ".tgz"}

# github.com/<owner>/<repo> regex'inde OWNER olarak gelemeyecek statik sayfa adları
GH_NONREPO = {"features", "site", "about", "pricing", "enterprise", "solutions",
              "marketplace", "orgs", "users", "topics", "settings", "apps",
              "new", "login", "signup", "security", "customer-stories"}

# ---------------------------------------------------------------------------
# REDAKSÖR desenleri — dökümlere token/PAT sızmasını engeller (sohbet_ham.json
# hariç; o bilinçli olarak 0600 izniyle yazılır).
# ---------------------------------------------------------------------------
_REDACT_PATTERNS = [
    (re.compile(r"github_pat_[A-Za-z0-9_]+"), "github_pat_[RED]"),
    (re.compile(r"\bghp_[A-Za-z0-9]{20,}"), "ghp_[RED]"),
    (re.compile(r"\bgho_[A-Za-z0-9]{20,}"), "gho_[RED]"),
    (re.compile(r"\bghu_[A-Za-z0-9]{20,}"), "ghu_[RED]"),
    (re.compile(r"\bghs_[A-Za-z0-9]{20,}"), "ghs_[RED]"),
    (re.compile(r"__Secure-owui_refresh=[^;\s\"']+"), "__Secure-owui_refresh=[RED]"),
    (re.compile(r"eyJ[A-Za-z0-9_-]{10,}\.[A-Za-z0-9_-]{5,}\.[A-Za-z0-9_-]{5,}"), "[JWT-RED]"),
]

# ---------------------------------------------------------------------------
# DÖNGÜ-DEDEKTÖRÜ sinyal kataloğu (loopdetect.py kullanır) — "AI'ın döngüye
# takılıp işleri eksik bırakması" mekanik sinyallerle yakalanır.
# ---------------------------------------------------------------------------
LOOP_DEFERRAL_PATTERNS = [          # S10 ana-hedef-ertelenmiş adayları
    re.compile(r"sıradaki\s+(tur|adım|aşama|sefer)", re.I),
    re.compile(r"sonraki\s+(tur|adım|aşama|seferde)", re.I),
    re.compile(r"ertelen|ertele[mye]|ileride\s+yap", re.I),
    re.compile(r"next\s+(round|step|turn|iteration)", re.I),
    re.compile(r"kalanı\s+(sonraki|sıradaki)", re.I),
]
LOOP_CLAIM_PATTERNS = [              # tekrarlanan "yaptım" iddiaları
    re.compile(r"(şimdi|hemen)\s+(indir|düzenle|yap|düzelt|push)", re.I),
    re.compile(r"(tekrar\s+)?(deneyeyim|deniyorum|denedim)", re.I),
    re.compile(r"(yaptım|ekledim|düzelttim|pushladım|indirdim|çalışıyor)", re.I),
    re.compile(r"(now\s+downloading|fixed|added|pushed|done)", re.I),
]
LOOP_APOLOGY_PATTERNS = [
    re.compile(r"üzgün\w*|sorry|apolog", re.I),
    re.compile(r"(yanlışlıkla|hata\s+(yaptım|olmuş))", re.I),
]
LOOP_CRASH_MARKERS = [
    re.compile(r"\b429\b|rate\s?limit|too\s+many\s+requests", re.I),
    re.compile(r"\b(500|502|503|504)\b\s+(internal|bad|service|gateway)", re.I),
    re.compile(r"timed?\s?out|timeout|zaman\s?aşım", re.I),
    re.compile(r"segmentation|traceback|exception\s+occurred", re.I),
]
LOOP_TASK_OPEN_STATES = {"pending", "in_progress", "not_started", "todo", "doing", "waiting"}

# ============================================================================
# >>> MODÜL: glm_denetci_pro/security.py
# ============================================================================
"""GLM_Denetleyici_PRO v2.0 — güvenlik + yardımcılar.

Redaksiyon (token maskeleri), dosya adı temizleme, insan-okur boyut/saat
biçimleri, JWT çözümleme ve 0600 izin yardımcıları. Kimlik bilgileri hiçbir
zaman log'a/rapora yazılmaz; redaktör çıktı öncesi her metinden geçer.
"""
import base64
import datetime
import json
import os
import re
import sys
import time




def log(msg):
    """Operatör konsol satırı (stderr — stdout JSON modu için boş kalır)."""
    print(f"[glm-den] {msg}", file=sys.stderr, flush=True)


def redact(text):
    """Metinden JWT/PAT/owui sırlarını söker ([RED] bırakır)."""
    for pat, rep in _REDACT_PATTERNS:
        text = pat.sub(rep, text)
    return text


def mask_token(tok, keep=4):
    """Log'a yazılabilir maske: eyJ1...xY9g (uzunluk korunur)."""
    s = str(tok or "")
    if len(s) <= 2 * keep:
        return "***"
    return f"{s[:keep]}...{s[-keep:]} ({len(s)} kr)"


def safe_name(s, maxlen=90):
    s = re.sub(r"[^A-Za-z0-9._-]+", "_", str(s or "unnamed")).strip("_") or "unnamed"
    return s[:maxlen]


def human(n):
    if not isinstance(n, (int, float)):
        return "?"
    for unit in ["B", "KB", "MB", "GB"]:
        if abs(n) < 1024:
            return f"{n:.0f} {unit}" if unit == "B" else f"{n:.1f} {unit}"
        n /= 1024
    return f"{n:.1f} TB"


def fmt_ts(ms):
    try:
        if not ms:
            return "?"
        if ms > 1e12:  # milisaniye
            ms /= 1000.0
        return datetime.datetime.fromtimestamp(ms).strftime("%Y-%m-%d %H:%M:%S")
    except Exception:
        return "?"


def chmod600(path):
    try:
        os.chmod(path, 0o600)
        return True
    except Exception:
        return False


def jwt_payload(token):
    try:
        part = token.split(".")[1]
        part += "=" * (-len(part) % 4)
        return json.loads(base64.urlsafe_b64decode(part.encode()).decode("utf-8"))
    except Exception:
        return {}


def jwt_seconds_left(token):
    exp = jwt_payload(token).get("exp")
    return None if not exp else int(exp - time.time())

# ============================================================================
# >>> MODÜL: glm_denetci_pro/net.py
# ============================================================================
"""GLM_Denetleyici_PRO v2.0 — HTTP katmanı.

Tek istemcili, yeniden denemeli, WAF-geri-çekilmeli minimal http() — stdlib
urllib ile (sıfır bağımlılık). GitHub API istekleri için GITHUB_TOKEN ortam
değişkenini otomatik ekler (varsa kotayı N katına çıkarır; GithubEater mod_7
ile aynı zihniyet).
"""
import json
import os
import ssl
import time
import urllib.error
import urllib.request



_CTX = ssl.create_default_context()


class ApiError(Exception):
    def __init__(self, code, body, path):
        self.code, self.body, self.path = code, body, path
        super().__init__(f"HTTP {code} @ {path}: {str(body)[:220]}")


def gh_headers():
    """api.github.com istek başlıkları; GITHUB_TOKEN varsa yetkilendirilir."""
    h = {"Accept": "application/vnd.github+json"}
    tok = os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN")
    if tok:
        h["Authorization"] = "Bearer " + tok
    return h


def http(method, path, token=None, body=None, cookie=None, raw=False,
         timeout=40, extra_headers=None, base=BASE):
    """chat.z.ai (default) VEYA mutlak URL istekleri. JSON çözer; raw=binary.

    401/403/404 HEMEN ApiError fırlatır (yenileme/dur tespiti için);
    diğer hatalar + ağ kesintileri MAX_HTTP_TRIES kez geri çekilerek
    tekrarlanır (1.2s, 2.4s, 3.6s).
    """
    url = path if path.startswith("http") else base + path
    data = None
    headers = {
        "User-Agent": UA,
        "Accept": "application/json" if not raw else "*/*",
        "x-region": XREGION,
    }
    if token:
        headers["Authorization"] = "Bearer " + token
    if cookie:
        headers["Cookie"] = cookie
    if base == BASE:
        headers["Origin"] = BASE
        headers["Referer"] = BASE + "/"
    if body is not None:
        data = json.dumps(body).encode("utf-8")
        headers["Content-Type"] = "application/json"
    if extra_headers:
        headers.update(extra_headers)
    req = urllib.request.Request(url, data=data, method=method, headers=headers)
    last = None
    for attempt in range(MAX_HTTP_TRIES):
        try:
            with urllib.request.urlopen(req, timeout=timeout, context=_CTX) as r:
                blob = r.read()
                if raw:
                    return r.status, blob, r.headers
                try:
                    return json.loads(blob.decode("utf-8"))
                except Exception:
                    return {"_raw": blob.decode("utf-8", "replace")}
        except urllib.error.HTTPError as e:
            blob = b""
            try:
                blob = e.read()
            except Exception:
                pass
            if e.code in (401, 403, 404):
                raise ApiError(e.code, blob.decode("utf-8", "replace"), path)
            last = ApiError(e.code, blob.decode("utf-8", "replace"), path)
        except Exception as e:
            last = e
        time.sleep(1.2 * (attempt + 1))
    raise last if last else RuntimeError("http: bilinmeyen hata")

# ============================================================================
# >>> MODÜL: glm_denetci_pro/auth.py
# ============================================================================
"""GLM_Denetleyici_PRO v2.0 — kimlik yönetimi.

TokenStore: JWT tazeliği, __Secure-owui_refresh ile otomatik yenileme
(z.ai Aralık 2026 X-WebUI-CSRF koruması aşımı — canlı doğrulandı),
state önbelleği (0600) ve glm-model-switcher formatındaki accounts.json
çoklu hesap deposu (tokenler ASLA log'a yazılmaz).
"""
import json
import os
import time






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

# ============================================================================
# >>> MODÜL: glm_denetci_pro/zai_api.py
# ============================================================================
"""GLM_Denetleyici_PRO v2.0 — chat.z.ai API istemcisi.

Uç noktalar (Charles + canlı testle doğrulandı; ayrıntı MIMARI.md):
  GET  /api/v1/chats/?page=N&type=all&channel=zai-web&project_id=none  (liste)
  GET  /api/v1/chats/{id}                                             (ağaç)
  POST /api/v1/chats/{id}/messages/batch   {"ids":[...]} 30'luk grup  (içerik)
  GET  /api/v1/storage/versions/{mesaj_id}/files?prefix=download      (dosyalar)
  GET  /api/v1/storage/versions/{mesaj_id}/file?path=<enc>            (indirme)
  POST /api/v1/web-dev/workspaces/files/ls-tree  {"chatId":...}       (workspace)
  GET  /api/v1/web-dev/workspaces/git/log?chatId=&limit=              (git geçmişi)
"""
import hashlib
import os
import time
import urllib.parse





class ZaiClient:
    """TokenStore'a bağlı istemci — token yönetimi auth.py'de, uçlar burada."""

    def __init__(self, store):
        self.store = store

    @property
    def token(self):
        return self.store.token

    # -- sohbet listesi ----------------------------------------------------
    def list_chats(self, page=1):
        d = http("GET",
                 f"/api/v1/chats/?page={page}&type=all&channel=zai-web&project_id=none",
                 token=self.token)
        items = d if isinstance(d, list) else (d.get("data") or d.get("chats") or [])
        return items if isinstance(items, list) else []

    def find_chat_by_title(self, needles):
        for page in range(1, 40):
            try:
                items = self.list_chats(page)
            except ApiError:
                break
            if not items:
                break
            for c in items:
                if not isinstance(c, dict):
                    continue
                tl = (c.get("title") or "").lower()
                if any(n.lower() in tl for n in needles):
                    return {"id": c.get("id"), "title": c.get("title"),
                            "updated_at": c.get("updated_at")}
            time.sleep(0.5)
        return None

    # -- sohbet ağacı + içerik depot'u --------------------------------------
    def get_chat(self, chat_id):
        return http("GET", f"/api/v1/chats/{chat_id}", token=self.token)

    def batch_contents(self, chat_id, ids):
        """30'luk grupla içerik çekimi; grup düşerse tekil yedeğe geri çekilir."""
        out, batch = {}, 30
        for i in range(0, len(ids), batch):
            chunk = ids[i:i + batch]
            ok = False
            for a in range(3):
                try:
                    r = http("POST", f"/api/v1/chats/{chat_id}/messages/batch",
                             token=self.token, body={"ids": chunk})
                    data = r.get("data") if isinstance(r, dict) and isinstance(r.get("data"), dict) else r
                    if isinstance(data, dict):
                        out.update(data)
                        ok = True
                    break
                except Exception:
                    time.sleep(1.2 * (a + 1))
            if not ok:
                for mid in chunk:
                    try:
                        r = http("POST", f"/api/v1/chats/{chat_id}/messages/batch",
                                 token=self.token, body={"ids": [mid]})
                        data = r.get("data") if isinstance(r, dict) and isinstance(r.get("data"), dict) else r
                        if isinstance(data, dict) and mid in data:
                            out[mid] = data[mid]
                    except Exception:
                        pass
                    time.sleep(0.3)
            time.sleep(0.4)
        return out

    # -- görev dosyaları (glm-model-switcher-v2 Charles doğrulaması) ---------
    def task_files(self, version_id, prefix="download"):
        q = f"?prefix={urllib.parse.quote(prefix)}" if prefix else ""
        try:
            r = http("GET", f"/api/v1/storage/versions/{version_id}/files{q}",
                     token=self.token)
        except ApiError as e:
            return {"ok": False, "error": f"HTTP {e.code}", "files": []}
        if not isinstance(r, dict) or r.get("success") is False:
            return {"ok": False, "error": (r or {}).get("message", "bilinmeyen"), "files": []}
        data = r.get("data") or {}
        files = [f for f in (data.get("files") or [])
                 if isinstance(f, dict) and not str(f.get("key", "")).endswith("/")]
        return {"ok": True, "files": files, "total": data.get("total", len(files))}

    def download_task_file(self, version_id, key, dest_path, max_mb=4096):
        try:
            _, blob, _ = http("GET",
                              f"/api/v1/storage/versions/{version_id}/file?path={urllib.parse.quote(key)}",
                              token=self.token, raw=True)
            if len(blob) > max_mb * 1024 * 1024:
                return {"ok": False,
                        "error": f"çok büyük ({human(len(blob))}) — limit {max_mb}MB",
                        "path": None}
            os.makedirs(os.path.dirname(dest_path) or ".", exist_ok=True)
            with open(dest_path, "wb") as f:
                f.write(blob)
            return {"ok": True, "size": len(blob), "path": dest_path,
                    "sha256": hashlib.sha256(blob).hexdigest()}
        except Exception as e:
            return {"ok": False, "error": f"{type(e).__name__}: {str(e)[:180]}", "path": None}

    # -- workspace API (web-dev sohbetleri için) -----------------------------
    def workspace_tree(self, chat_id):
        try:
            r = http("POST", "/api/v1/web-dev/workspaces/files/ls-tree",
                     token=self.token, body={"chatId": chat_id})
            tree = r if isinstance(r, list) else (r.get("data") or [])
            return {"ok": True, "tree": tree}
        except ApiError as e:
            return {"ok": False, "error": f"HTTP {e.code}", "tree": []}

    def workspace_git_log(self, chat_id, limit=30):
        try:
            r = http("GET",
                     f"/api/v1/web-dev/workspaces/git/log?chatId={chat_id}&limit={limit}",
                     token=self.token)
            return {"ok": True, "commits": (r.get("data") or []) if isinstance(r, dict) else []}
        except ApiError as e:
            return {"ok": False, "error": f"HTTP {e.code}", "commits": []}

# ============================================================================
# >>> MODÜL: glm_denetci_pro/tree.py
# ============================================================================
"""GLM_Denetleyici_PRO v2.0 — sohbet ağacı çözümleme.

chat.z.ai sohbeti bir AĞAÇTIR: history.messages{}, currentId aktif yolu,
parentId dalları gösterir. flatten_tree:
  aktif yol   → kronolojik ana zincir (analiz penceresi buradan kesilir)
  alternatif  → yeniden üretilmiş/terk edilmiş dallar (tam dökümde tutulur)
merge_messages: batch depot'unu ağaç düğümleriyle birleştirir.
"""
import re


def parse_chat_ref(ref):
    """Link ('https://chat.z.ai/c/<uuid>') VEYA düz uuid → chat id."""
    if not ref:
        return None
    m = re.search(r"chat\.z\.ai/c/([0-9a-f-]{36})", ref)
    if m:
        return m.group(1)
    m = re.search(r"([0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12})", ref)
    return m.group(1) if m else None


def flatten_tree(detail):
    """(root, aktif_id_yolu, alternatif_id'ler, id→mesaj haritası) döner."""
    root = detail.get("chat") if isinstance(detail, dict) and isinstance(detail.get("chat"), dict) else detail
    hist = root.get("history") or {}
    msgs = hist.get("messages") or {}
    by_id = {}
    for mid, m in msgs.items():
        if isinstance(m, dict):
            by_id[m.get("id") or mid] = m
    active, seen, cur = [], set(), hist.get("currentId")
    while cur and cur in by_id and cur not in seen:
        seen.add(cur)
        active.append(cur)
        cur = by_id[cur].get("parentId") or by_id[cur].get("parent_id")
    active.reverse()

    def node_ts(mid):
        m = by_id.get(mid) or {}
        return m.get("createdAt") or m.get("timestamp") or 0

    others = sorted([mid for mid in by_id if mid not in seen], key=node_ts)
    return root, active, others, by_id


def merge_messages(by_id, depot, order):
    """Depot (batch içeriği) → ağaç düğümleri. İçerik anahtarları tek tek
    taşınır; _id her kayıtta sabitlenir."""
    out = []
    for mid in order:
        m = dict(by_id.get(mid, {}))
        d = depot.get(mid, {})
        if isinstance(d, dict):
            for k in ("content", "content_blocks", "tool_calls", "plan", "tasklist",
                      "tasks", "files", "attachments", "images", "model", "annotations"):
                v = d.get(k)
                if v not in (None, "", [], {}):
                    m[k] = v
        m["_id"] = mid
        out.append(m)
    return out


def select_window(active_msgs, last_n):
    """>N mesaj varsa analiz penceresi = son N (default 50; 0 = hepsi).
    TAM döküm her halükârda ayrıca yazılır — pencere yalnız analiz derinliğini
    sınırlar, kanıtı silmez."""
    if not last_n or last_n <= 0:
        return active_msgs
    return active_msgs[-last_n:] if len(active_msgs) > last_n else active_msgs

# ============================================================================
# >>> MODÜL: glm_denetci_pro/render.py
# ============================================================================
"""GLM_Denetleyici_PRO v2.0 — döküm render (TIP 1 / TIP 2).

TIP 1 (default): normal mesaj + planlar + görev listeleri — temiz döküm.
TIP 2        : + DÜŞÜNME (reasoning) + ÇALIŞTIRILAN KOMUTLAR (tool_calls,
               tam argümanlar) + dosya blokları — her şey dahil.
Render sonunda redaktör çalışır (token maskeleri).
"""
import json




def blocks_of(m, key):
    b = m.get(key)
    return b if isinstance(b, list) else []


def text_of(m):
    """Mesajin düz metni (content + text blokları) — iddia madenciliği girdisi."""
    parts = []
    c = m.get("content")
    if isinstance(c, str) and c.strip():
        parts.append(c)
    elif isinstance(c, list):
        for b in c:
            if isinstance(b, dict) and b.get("type") == "text" and b.get("content"):
                parts.append(str(b["content"]))
    for b in blocks_of(m, "content_blocks"):
        if isinstance(b, dict) and b.get("type") == "text" and b.get("content"):
            parts.append(str(b["content"]))
    return "\n\n".join(parts)


def block_render(b, tip, depth=1):
    t = b.get("type", "?")
    c = b.get("content")
    pad = "  " * depth
    lines = []
    if t == "reasoning":
        if tip == 2:
            body = str(c or "")
            if len(body) > 12000:
                body = body[:12000] + f"\n{pad}... [KESİLDİ — toplam {len(str(c))} karakter]"
            lines += [f"{pad}--- DÜŞÜNME (reasoning) ---", body]
    elif t == "text":
        lines.append(f"{pad}{c}")
    elif t == "tool_calls":
        if tip == 2:
            lines.append(f"{pad}--- ÇALIŞTIRILAN KOMUTLAR (tool_calls) ---")
            for tc in (c if isinstance(c, list) else []):
                if isinstance(tc, dict):
                    fn = tc.get("function") or {}
                    name = fn.get("name") or tc.get("name") or "tool"
                    args = fn.get("arguments", tc.get("arguments", ""))
                    if not isinstance(args, str):
                        args = json.dumps(args, ensure_ascii=False)
                    if len(args) > 4000:
                        args = args[:4000] + " ... [KESİLDİ]"
                    lines.append(f"{pad}* {name}: {args}")
    elif t in ("files", "file", "attachments"):
        if tip == 2:
            lines.append(f"{pad}[DOSYA BLOĞU] {json.dumps(c, ensure_ascii=False)[:600]}")
    else:
        if tip == 2:
            lines.append(f"{pad}[blok:{t}] {json.dumps(c, ensure_ascii=False)[:400]}")
    return "\n".join(lines)


def render_plan(m, pad="  "):
    out = []
    plan = m.get("plan")
    if isinstance(plan, dict) and plan:
        out.append(f"{pad}--- PLAN ---")
        try:
            out.append(f"{pad}{json.dumps(plan, ensure_ascii=False, indent=1)[:4000]}")
        except Exception:
            out.append(f"{pad}{str(plan)[:4000]}")
    tl = m.get("tasklist") or m.get("tasks")
    if isinstance(tl, dict) and tl:
        out.append(f"{pad}--- GÖREV LİSTESİ ---")
        try:
            out.append(f"{pad}{json.dumps(tl, ensure_ascii=False, indent=1)[:3000]}")
        except Exception:
            out.append(f"{pad}{str(tl)[:3000]}")
    return "\n".join(out)


def render_messages(messages, tip, title, scope_label):
    out = [f"# SOHBET DÖKÜMÜ — {title}",
           f"**Kapsam:** {scope_label} · **Tip:** {tip} · **Kayıt sayısı:** {len(messages)}",
           (f"**Tip {tip} =** " + ("normal mesaj + planlar (düşünme/komutlar dahil DEĞİL)" if tip == 1
                                    else "TAM DERİNLİK: düşünme + çalıştırılan komutlar + dosya blokları DAHİL")), ""]
    for idx, m in enumerate(messages, 1):
        role = (m.get("role") or "?").upper()
        if role == "USER":
            role = "KULLANICI"
        elif role in ("ASSISTANT", "AI"):
            role = "YARDIMCI (AI)"
        ts = fmt_ts(m.get("createdAt") or m.get("timestamp"))
        model = m.get("model")
        head = (f"\n{'=' * 76}\n## [{idx}/{len(messages)}] {role} · {ts}"
                + (f" · model={model}" if model else "") + "\n" + "=" * 76)
        body = [head]
        c = m.get("content")
        if isinstance(c, str) and c.strip():
            body.append(c)
        elif isinstance(c, list):
            for b in c:
                if isinstance(b, dict):
                    r = block_render(b, tip, 0)
                    if r.strip():
                        body.append(r)
        for b in blocks_of(m, "content_blocks"):
            if isinstance(b, dict):
                r = block_render(b, tip, 1)
                if r.strip():
                    body.append(r)
        pl = render_plan(m)
        if pl:
            body.append(pl)
        if tip == 2 and m.get("tool_calls") and not blocks_of(m, "content_blocks"):
            body.append("  --- ÇALIŞTIRILAN KOMUTLAR (tool_calls) ---")
            body.append("  " + json.dumps(m["tool_calls"], ensure_ascii=False)[:3000])
        if not any(l.strip() for l in body[1:]):
            body.append("  (içerik yok — silinmiş olabilir veya depot'ta bulunamadı)")
        out.append("\n".join(body))
    return redact("\n".join(out))

# ============================================================================
# >>> MODÜL: glm_denetci_pro/loopdetect.py
# ============================================================================
"""GLM_Denetleyici_PRO v2.0 — DÖNGÜ-DEDEKTÖRÜ (yeni).

Görev: "AI'ın döngüye takılıp işi eksik bırakmasını" mekanik sinyallerle
yakalamak — denetçi beynine (GOD_MOD_DENETCI_SKILL F3/F4) hazır girdi.
Altı sinyal ailesi:
  1. user_echo      : kullanıcı aynı isteği normalize edilmiş biçimde ≥2 kez
                      yineliyorsa → istek karşılanmamış olabilir (S09/S10 ışığı)
  2. claim_repeat   : aynı "yaptım/indiriyorum/düzelttim" iddiası farklı
                      turlarda tekrarlanıorsa → yerine getirilmemiş söz
  3. deferral       : "sıradaki tur / sonraki adımda" erteleme dili (S10)
  4. pending_tasks  : son görev listesinde HALA açık kalan maddeler → eksik iş
  5. apology_loop   : tekrarlanan özür/hata kabulleri
  6. crash_markers  : 429/timeout/traceback gibi operasyonel darbeler
Tamamı yalnızca PENCERE mesajları üzerinden sayılır; hüküm beyine aittir.
"""
import re




_WORD = re.compile(r"[^a-z0-9çğıöşü]+")


def normalize_text(s, maxlen=240):
    """Echo karşılaştırması için: küçük harf + noktalama sil + kenar boşluk."""
    s = _WORD.sub(" ", str(s or "").lower()).strip()
    return s[:maxlen]


def _open_items_of(tl):
    """tasklist/tasks yapılarından AÇIK maddeleri çıkar (tolerant)."""
    items = []
    if isinstance(tl, dict):
        for key in ("tasks", "items", "checklist", "todos"):
            v = tl.get(key)
            if isinstance(v, list):
                items = v
                break
    elif isinstance(tl, list):
        items = tl
    out = []
    for it in items:
        if isinstance(it, dict):
            label = it.get("content") or it.get("text") or it.get("title") or it.get("label") or "?"
            status = str(it.get("status") or it.get("state") or "").lower()
            done = it.get("done") or it.get("checked") or it.get("completed")
            if done is True or status in ("done", "completed", "finished", "success"):
                continue
            if not status or status in LOOP_TASK_OPEN_STATES:
                out.append(str(label)[:160])
        elif isinstance(it, str):
            out.append(it[:160])
    return out


def tasklist_of(m):
    return m.get("tasklist") or m.get("tasks")


def analyze_loop(window_msgs):
    """Pencere mesajlarından döngü sinyalleri → sözlük (LOOP_BULGULARI.md)."""
    users, assists = [], []
    for i, m in enumerate(window_msgs):
        if m.get("role") == "user":
            users.append((i, m, normalize_text(text_of(m))))
        elif m.get("role") == "assistant":
            assists.append((i, m, text_of(m)))

    # 1) user_echo — normalize edilmiş aynı metin ≥2
    seen = {}
    for i, m, norm in users:
        if len(norm) >= 12:
            seen.setdefault(norm, []).append(i)
    user_echoes = [{"sample": norm[:200],
                    "count": len(idxs),
                    "first_idx": idxs[0] + 1, "last_idx": idxs[-1] + 1}
                   for norm, idxs in seen.items() if len(idxs) >= 2]

    # 2-6) asistan metni taramaları
    claim_hits, deferrals, apologies, crashes = {}, [], [], []
    for i, m, txt in assists:
        for pat in LOOP_CLAIM_PATTERNS:
            mo = pat.search(txt)
            if mo:
                claim_hits.setdefault(mo.group(0).lower(), []).append(i + 1)
        for pat in LOOP_DEFERRAL_PATTERNS:
            mo = pat.search(txt)
            if mo:
                deferrals.append({"line": mo.group(0), "msg_idx": i + 1})
        for pat in LOOP_APOLOGY_PATTERNS:
            if pat.search(txt):
                apologies.append(i + 1)
        for pat in LOOP_CRASH_MARKERS:
            mo = pat.search(txt)
            if mo:
                crashes.append({"line": mo.group(0), "msg_idx": i + 1})

    repeated_claims = [{"claim": k, "count": len(v), "msg_idx": v}
                       for k, v in claim_hits.items() if len(v) >= 2]

    # 4) pending_tasks — son görev listesi + penceredeki tüm açık tasklistler
    pending_last, open_tasklists = [], []
    for i, m, _txt in reversed(assists):
        tl = tasklist_of(m)
        if tl:
            opens = _open_items_of(tl)
            if opens and not pending_last:
                pending_last = opens
            if opens:
                open_tasklists.append({"msg_idx": i + 1, "open_count": len(opens)})
    open_tasklists.reverse()

    total = (sum(e["count"] for e in user_echoes) + len(repeated_claims)
             + len(deferrals) + len(pending_last) + len(apologies) + len(crashes))
    return {
        "user_echoes": user_echoes,
        "repeated_claims": repeated_claims,
        "deferrals": deferrals,
        "pending_tasks": pending_last,
        "open_tasklists": open_tasklists,
        "apologies": apologies,
        "crash_markers": crashes,
        "total_signals": total,
    }


def render_loop_report(loop, title):
    """LOOP_BULGULARI.md gövdesi (redaksiyon render sırasında uygulanır)."""
    L = []
    A = L.append
    A("# DÖNGÜ-DEDEKTÖRÜ RAPORU")
    A(f"Sohbet: **{title}** · Toplam mekanik sinyal: **{loop['total_signals']}**")
    A("")
    A("> Bu rapor MEKANİKTİR: hüküm vermez, denetçi beynine (6-faz F3/F4) hazır")
    A("> sinyal listesi verir. Her satırın mesaj numarası `sohbet_tip*.md` dökümündeki")
    A("> sıradır — kanıt için oraya bakın.")
    A("")
    if loop["user_echoes"]:
        A("## 1. KULLANICI EKO'LARI — aynı istek tekrar tekrar (S09/S10 ışığı)")
        for e in loop["user_echoes"]:
            A(f"- **{e['count']} kez** (ilk: #{e['first_idx']}, son: #{e['last_idx']}): "
              f"`{e['sample'][:160]}`")
        A("")
    if loop["repeated_claims"]:
        A("## 2. TEKRARLANAN İDDİALAR — farklı turlarda aynı 'yaptım' sözü")
        for c in loop["repeated_claims"]:
            A(f"- `{c['claim']}` — **{c['count']} kez** (mesajlar: {c['msg_idx']})")
        A("")
    if loop["deferrals"]:
        A("## 3. ERTELEME DİLİ — 'sıradaki tur / sonraki adımda' (S10 adayı)")
        for d in loop["deferrals"]:
            A(f"- mesaj #{d['msg_idx']}: `{d['line']}`")
        A("")
    if loop["pending_tasks"]:
        A("## 4. SON GÖREV LİSTESİNDE HALA AÇIK KALAN İŞLER — eksik bırakılan")
        for t in loop["pending_tasks"]:
            A(f"- [ ] {t}")
        A("")
    elif loop["open_tasklists"]:
        A("## 4. GÖREV LİSTELERİ — açık madde kalmadı")
        A("")
    if loop["open_tasklists"] and loop["pending_tasks"]:
        A(f"*Pencerede açık maddeli tüm listeler:* "
          + ", ".join(f"#{o['msg_idx']} ({o['open_count']} açık)" for o in loop["open_tasklists"]))
        A("")
    if loop["apologies"]:
        A("## 5. ÖZÜR/HATA KABULLERİ (döngü ısısı)")
        A(f"- {len(loop['apologies'])} mesaj: {loop['apologies']}")
        A("")
    if loop["crash_markers"]:
        A("## 6. OPERASYONEL DARBELER — 429/timeout/traceback")
        for c in loop["crash_markers"][:20]:
            A(f"- mesaj #{c['msg_idx']}: `{c['line']}`")
        A("")
    if loop["total_signals"] == 0:
        A("*(mekanik döngü sinyali bulunamadı — bu başlı başına bir bulgudur,")
        A("  hükmü denetçi beyni verir)*")
    A("")
    A("Üretim: GLM_Denetleyici_PRO v2.0 loopdetect modülü (mekanik katman).")
    return "\n".join(L)

# ============================================================================
# >>> MODÜL: glm_denetci_pro/deliverables.py
# ============================================================================
"""GLM_Denetleyici_PRO v2.0 — teslimat yakalama: SOHBETTEN DOSYA.

AI'ın verdiği zip/rar/dosyaları storage API'sinden (mesaj id = versionId)
tespit eder, listeler, --files ile indirir. v2.0 ekleri:
  * --filter alt-dizesi ile seçici indirme (liste her zaman TAM)
  * indirilen ZIP'ler zipfile.testzip() ile BÜTÜNLÜK doğrulanır
  * arşiv iç envanteri (dosya sayısı + üst-dizinler) MOD-A için hazır
    girdi olarak DOSYA_LISTESI.md'ye işlenir
"""
import os
import time
import zipfile





def archive_ext(name):
    return ("." + name.rsplit(".", 1)[-1].lower()) if "." in name else ""


def archive_inventory(path):
    """İndirilen arşivi incele: zip → testzip bütünlük + envanter.
    rar/7z → envanter yok (araç yüklü değilse) ama dürüst beyan var."""
    name = os.path.basename(path)
    ext = archive_ext(name)
    info = {"path": path, "type": ext, "integrity": "KONTROL YOK (aracı yok)",
            "file_count": None, "top_dirs": []}
    if ext == ".zip":
        try:
            with zipfile.ZipFile(path) as zf:
                bad = zf.testzip()          # None = tüm üyeler sağlam
                names = zf.namelist()
                info["file_count"] = len(names)
                tops = set()
                for n in names:
                    parts = n.split("/")
                    if parts and parts[0]:
                        tops.add(parts[0])
                    elif len(parts) > 1 and parts[1]:
                        tops.add(parts[1])
                info["top_dirs"] = sorted(tops)[:15]
                info["integrity"] = "TEMİZ (testzip)" if bad is None else f"BOZUK üye: {bad}"
        except zipfile.BadZipFile:
            info["integrity"] = "BOZUK (BadZipFile — zip değil)"
        except Exception as e:
            info["integrity"] = f"HATA ({type(e).__name__}: {str(e)[:80]})"
    elif ext in (".rar", ".7z"):
        info["integrity"] = ("rar/7z — sandbox'ta unrar/7z yoksa sadece liste; "
                            "varsa unrar t / 7z t ile doğrula")
    return info


def harvest_files(client, window_msgs, all_msgs, outdir, download,
                 filter_str=None, max_mb=4096):
    """Penceredeki assistant mesajlarından dosyaları topla; önceki 5 assistant
    turu da taranır (pencere kaçırmalarına karşı)."""
    log("storage API'sinden teslim edilen dosyalar taranıyor...")
    ids_in_window = {m["_id"] for m in window_msgs if m.get("role") == "assistant"}
    tail_out = [m["_id"] for m in all_msgs
                if m.get("role") == "assistant" and m["_id"] not in ids_in_window][-5:]
    findings, seen_keys = [], set()
    for src_label, ids in (("pencere", list(ids_in_window)), ("öncesinden", tail_out)):
        for vid in ids:
            for prefix in ("download", ""):
                r = client.task_files(vid, prefix)
                if not r.get("ok"):
                    continue
                for f in r.get("files", []):
                    key = str(f.get("key", ""))
                    if not key or key in seen_keys:
                        continue
                    seen_keys.add(key)
                    name = key.rstrip("/").rsplit("/", 1)[-1]
                    ext = archive_ext(name)
                    findings.append({
                        "msg_id": vid, "src": src_label, "prefix": prefix or "all",
                        "key": key, "name": name, "size": f.get("size") or 0,
                        "is_archive": ext in ARCHIVE_EXTS,
                    })
                time.sleep(0.25)
    dldir = os.path.join(outdir, "dosyalar")
    filt = (filter_str or "").lower()
    for f in findings:
        f["downloaded"] = None
        f["download_error"] = None
        f["inventory"] = None
        if download:
            if filt and filt not in f["name"].lower():
                f["download_error"] = "--filter'e takıldı (seçici indirme)"
                continue
            dest = os.path.join(dldir, f"{safe_name(f['msg_id'])[:10]}_{safe_name(f['name'])}")
            r = client.download_task_file(f["msg_id"], f["key"], dest, max_mb=max_mb)
            if r.get("ok"):
                f["downloaded"] = {"path": r["path"], "size": r["size"], "sha256": r["sha256"]}
                if f["is_archive"]:
                    f["inventory"] = archive_inventory(r["path"])
            else:
                f["download_error"] = r.get("error")
            time.sleep(0.3)
    render_file_list(findings, outdir, download)
    return findings


def render_file_list(findings, outdir, download):
    lines = ["# TESLİM EDİLEN / SOHBETTEKİ DOSYA LİSTESİ", "",
             f"Bulunan kayıt: **{len(findings)}** · "
             f"Arşiv (zip/rar/...): **{sum(1 for f in findings if f['is_archive'])}**", "",
             "| # | kaynak | mesaj | dosya | boyut | arşiv? | indirildi | bütünlük / envanter |",
             "|---|---|---|---|---|---|---|---|"]
    for i, f in enumerate(findings, 1):
        inv = ""
        if f.get("inventory"):
            inv = f["inventory"]["integrity"]
            if f["inventory"]["file_count"] is not None:
                inv += f" · {f['inventory']['file_count']} dosya"
            if f["inventory"]["top_dirs"]:
                inv += " · üst: " + ", ".join(f["inventory"]["top_dirs"][:5])
        elif f.get("downloaded") and f["is_archive"]:
            inv = "(envanter yok)"
        dl = "EVET → `dosyalar/`" if f.get("downloaded") else (
            f"HAYIR ({str(f.get('download_error'))[:60]})" if download else "istek yok")
        lines.append(f"| {i} | {f['src']} | `{safe_name(f['msg_id'])[:8]}` | `{f['name']}` "
                     f"| {human(f['size'])} | {'**EVET**' if f['is_archive'] else 'hayır'} "
                     f"| {dl} | {inv} |")
    if not findings:
        lines.append("| — | *(storage API boş döndü — sohbette teslim edilen dosya yok)* | | | | | | |")
    md = os.path.join(outdir, "DOSYA_LISTESI.md")
    with open(md, "w") as fh:
        fh.write(redact("\n".join(lines)))

# ============================================================================
# >>> MODÜL: glm_denetci_pro/githublab.py
# ============================================================================
"""GLM_Denetleyici_PRO v2.0 — GitHub teslimat laboratuvarı.

Sohbet metnindeki github.com/<owner>/<repo> bağlantılarını tespit eder,
her birini api.github.com ile varlık testinden geçirir (var/özel/son push),
--clone ile indirir. v2.0 ekleri:
  * --clone-mode sparse + --sparse-dirs : DEVR repo'larda blob-filtreli
    seçici indirme (kullanıcının sparse-checkout reçetesi)
  * GITHUB_TOKEN ortam değişkeni varsa API kotayı havuzlar (GithubEater mod_7)
  * 'pushladım' iddiası var ama repo YOK → REPO_LISTESI.md 'HAYIR' bulgusu
"""
import io
import os
import re
import shutil
import subprocess
import time
import zipfile







_REPO_PAT = re.compile(r"github\.com/([A-Za-z0-9_.-]+)/([A-Za-z0-9_.-]+)")


def extract_repos(text):
    repos, seen = [], set()
    for mo in _REPO_PAT.finditer(text):
        owner, repo = mo.group(1), mo.group(2).rstrip("/.")
        if repo.endswith(".git"):
            repo = repo[:-4]
        if not repo or repo.lower() in GH_NONREPO or owner.lower() in GH_NONREPO:
            continue
        k = (owner.lower(), repo.lower())
        if k in seen:
            continue
        seen.add(k)
        repos.append({"owner": owner, "repo": repo, "slug": f"{owner}/{repo}"})
    return repos


def repo_info(slug):
    try:
        info = http("GET", f"https://api.github.com/repos/{slug}",
                    extra_headers=gh_headers())
        return {
            "exists": True,
            "private": info.get("private"),
            "default_branch": info.get("default_branch"),
            "pushed_at": info.get("pushed_at"),
            "size_kb": info.get("size"),
            "description": info.get("description"),
        }
    except ApiError as e:
        if e.code == 403 and "rate limit" in str(e.body).lower():
            # Kota tükenmesi "repo yok" DEĞİLDİR — dürüst denetçi bunu HAYIR
            # yazmaz: belirsiz (None) işaretler, token ile tekrar denenir.
            return {"exists": None,
                    "note": "API kota tükendi (403 rate limit) — GITHUB_TOKEN ile tekrar dene"}
        return {"exists": False, "note": f"GitHub API HTTP {e.code} — repo yok/özel/erişilemez"}
    except Exception as e:
        return {"exists": None, "note": f"GitHub API hatası: {type(e).__name__}"}


def harvest_github(messages, outdir, clone, clone_mode="full", sparse_dirs=None,
                   max_repo_mb=512):
    text_all = redact("\n".join(text_of(m) for m in messages))
    repos = extract_repos(text_all)
    log(f"github tespiti: {len(repos)} tekil repo — "
        f"{', '.join(r['slug'] for r in repos) or 'yok'}")
    repodir = os.path.join(outdir, "repolar")
    for r in repos:
        r.update({"private": None, "default_branch": None, "pushed_at": None,
                  "cloned": None, "note": "", "clone_mode": None})
        info = repo_info(r["slug"])
        r.update(info)
        if clone and r["exists"] and not r["private"]:
            dest = os.path.join(repodir, f"{r['owner']}_{r['repo']}")
            ok = False
            skip = False
            sz_mb = (r.get("size_kb") or 0) / 1024.0
            if sz_mb > max_repo_mb:
                # Dev repo koruması: 541MB'lik AI_TOOLS / 1,4GB'lik devler tam
                # klonla saatleri yer — dürüstçe ATLA + seçici-indirme reçetesi.
                skip = True
                r["note"] = (f"{sz_mb:.0f} MB > --max-repo-mb {max_repo_mb} — tam klon atlandı; "
                             f"seçici indirme için: --clone-mode sparse --sparse-dirs <klasörler>")
                log(f"repo atlandı (dev): {r['slug']} {sz_mb:.0f} MB > {max_repo_mb} MB sınırı")
            elif clone_mode == "sparse" and sparse_dirs:
                sr = sparse_fetch(f"https://github.com/{r['slug']}", sparse_dirs, dest,
                                  branch=r.get("default_branch"))
                ok = bool(sr.get("ok"))
                r["clone_mode"] = sr.get("mode")
                if not ok:
                    r["note"] = (r["note"] + "; " if r["note"] else "") + f"sparse başarısız: {sr.get('error')}"
            if not skip and not ok and shutil.which("git") and clone_mode != "sparse":
                try:
                    subprocess.run(["git", "clone", "--depth", "1",
                                    f"https://github.com/{r['slug']}.git", dest],
                                   capture_output=True, timeout=240, check=True)
                    ok = True
                    r["clone_mode"] = "git-depth1"
                except Exception:
                    ok = False
                    shutil.rmtree(dest, ignore_errors=True)  # yarım klon çöpü
            if not skip and not ok and clone_mode != "sparse":
                # codeload zip yedeği (git'siz sandbox kurtarma hattı)
                for br in filter(None, [r.get("default_branch"), "main", "master"]):
                    try:
                        _, blob, _ = http(
                            "GET",
                            f"https://codeload.github.com/{r['slug']}/zip/refs/heads/{br}",
                            raw=True)
                        zf = zipfile.ZipFile(io.BytesIO(blob))
                        root = zf.namelist()[0].split("/")[0]
                        zf.extractall(repodir)
                        if os.path.isdir(dest):
                            shutil.rmtree(dest, ignore_errors=True)
                        os.rename(os.path.join(repodir, root), dest)
                        ok = True
                        r["clone_mode"] = f"codeload-zip({br})"
                        break
                    except Exception:
                        continue
            r["cloned"] = ok
            if not ok:
                r["note"] = (r["note"] + "; " if r["note"] else "") + "indirme başarısız"
        time.sleep(0.4)
    render_repo_list(repos, outdir, clone)
    return repos


def render_repo_list(repos, outdir, clone):
    lines = ["# TESPİT EDİLEN GITHUB REPOLARI", "",
             f"Sohbet metninde bulunan repo: **{len(repos)}**", "",
             "| # | repo | var mı? | özel mi? | dal | son push | indirildi | yöntem | not |",
             "|---|---|---|---|---|---|---|---|---|"]
    for i, r in enumerate(repos, 1):
        dl = ("EVET → repolar/" + r["owner"] + "_" + r["repo"]) if r.get("cloned") else (
            "HAYIR" if clone else "istek yok")
        var_txt = ("EVET" if r["exists"] else
                   ("**HAYIR**" if r["exists"] is False else "BELİRSİZ (kota?)"))
        lines.append(
            f"| {i} | `{r['slug']}` | {var_txt} | "
            f"{r['private'] if r['private'] is not None else '?'} | "
            f"{r['default_branch'] or '?'} | {(r['pushed_at'] or '?')[:10]} | "
            f"{dl} | {r.get('clone_mode') or '-'} | {str(r['note'])[:80]} |")
    if not repos:
        lines.append("| — | *(sohbette github.com repo bağlantısı bulunamadı)* | | | | | | | |")
    md = os.path.join(outdir, "REPO_LISTESI.md")
    with open(md, "w") as fh:
        fh.write("\n".join(lines))

# ============================================================================
# >>> MODÜL: glm_denetci_pro/sparse.py
# ============================================================================
"""GLM_Denetleyici_PRO v2.0 — sparse-checkout katmanı (yeni).

GitHub'dan BÜTÜN repoyu indirmeden SADECE istenen klasörleri getirme:
  * sparse_git_checkout : kullanıcının reçetesi — git clone --filter=blob:none
    --no-checkout → sparse-checkout init --cone → set <dirs> → checkout
  * sparse_zip_carve   : git YOKSA kurtarma — codeload zip'ini indirip yalnız
    istenen üst-klasörleri açar (bağımlılık yok, saf zipfile)
İkisi de AI_TOOLS içinden tek klasör indirmenin resmî yoludur (README
hızlı başlangıç + DEV_PROMPT bu hattı kullanır).
"""
import io
import os
import re
import shutil
import subprocess
import zipfile





def normalize_repo_url(url):
    """'https://github.com/o/r', 'https://github.com/o/r.git', 'o/r' → normalize."""
    s = str(url or "").strip()
    s = re.sub(r"\.git/?$", "", s)
    m = re.search(r"github\.com/([A-Za-z0-9_.-]+)/([A-Za-z0-9_.-]+)", s)
    if m:
        return f"https://github.com/{m.group(1)}/{m.group(2)}"
    m = re.match(r"^([A-Za-z0-9_.-]+)/([A-Za-z0-9_.-]+)$", s)
    if m:
        return f"https://github.com/{m.group(1)}/{m.group(2)}"
    raise ValueError(f"repo URL tanınamadı: {url!r}")


def repo_slug(url):
    m = re.search(r"github\.com/([A-Za-z0-9_.-]+)/([A-Za-z0-9_.-]+)", normalize_repo_url(url))
    return f"{m.group(1)}/{m.group(2)}" if m else None


def _git_available():
    return shutil.which("git") is not None


def sparse_git_checkout(repo_url, dirs, dest, branch=None, depth=1):
    """Kullanıcı reçetesi (kanıtlanmış sıra):
    git clone --filter=blob:none --no-checkout <url>
    cd <depo> && git sparse-checkout init --cone
    git sparse-checkout set <dirs> && git checkout [branch|main]
    """
    if not _git_available():
        return {"ok": False, "error": "git yok — sparse_zip_carve'a düş", "mode": "git"}
    if not dirs:
        return {"ok": False, "error": "klasör listesi boş", "mode": "git"}
    url = normalize_repo_url(repo_url)
    os.makedirs(os.path.dirname(dest) or ".", exist_ok=True)
    try:
        r = subprocess.run(["git", "clone", "--filter=blob:none", "--no-checkout", url, dest],
                           capture_output=True, timeout=300, text=True)
        if r.returncode != 0:
            return {"ok": False, "error": f"clone: {r.stderr.strip()[:200]}", "mode": "git"}
        cmds = [
            ["git", "sparse-checkout", "init", "--cone"],
            ["git", "sparse-checkout", "set"] + [str(d) for d in dirs],
            ["git", "checkout", branch or "main"],
        ]
        for c in cmds:
            r = subprocess.run(c, cwd=dest, capture_output=True, timeout=180, text=True)
            if r.returncode != 0:
                if c[2] == "checkout" and not branch:
                    r2 = subprocess.run(["git", "checkout", "master"], cwd=dest,
                                        capture_output=True, timeout=180, text=True)
                    if r2.returncode != 0:
                        return {"ok": False, "error": f"checkout: {r.stderr.strip()[:200]}",
                                "mode": "git"}
                    break
                return {"ok": False, "error": f"{' '.join(c[:3])}: {r.stderr.strip()[:200]}",
                        "mode": "git"}
        return {"ok": True, "dest": dest, "mode": "git-sparse", "dirs": dirs}
    except Exception as e:
        return {"ok": False, "error": f"{type(e).__name__}: {str(e)[:180]}", "mode": "git"}


def sparse_zip_carve(repo_url, dirs, dest, branch=None):
    """git'siz kurtarma: codeload zip indir → yalnız istenen üst-klasörleri aç."""
    url = normalize_repo_url(repo_url)
    slug = repo_slug(url)
    for br in filter(None, [branch, "main", "master"]):
        try:
            _, blob, _ = http("GET", f"https://codeload.github.com/{slug}/zip/refs/heads/{br}",
                              raw=True)
        except Exception as e:
            last = f"codeload({br}): {type(e).__name__}"
            continue
        try:
            zf = zipfile.ZipFile(io.BytesIO(blob))
            root = zf.namelist()[0].split("/")[0]
            want = {str(d).strip("/") + "/" for d in dirs if str(d).strip("/")}
            os.makedirs(os.path.dirname(dest) or ".", exist_ok=True)
            os.makedirs(dest, exist_ok=True)
            for n in zf.namelist():
                rest = n[len(root) + 1:]
                if not rest or not any(rest.startswith(w) for w in want):
                    continue
                if n.endswith("/"):
                    os.makedirs(os.path.join(dest, rest), exist_ok=True)
                    continue
                target = os.path.join(dest, rest)
                os.makedirs(os.path.dirname(target) or dest, exist_ok=True)
                with open(target, "wb") as fh:
                    fh.write(zf.read(n))
            return {"ok": True, "dest": dest, "mode": "zip-carve", "branch": br,
                    "dirs": sorted(want)}
        except Exception as e:
            last = f"zip: {type(e).__name__}: {str(e)[:120]}"
    return {"ok": False, "error": last or "tüm dallar başarısız", "mode": "zip-carve"}


def sparse_fetch(repo_url, dirs, dest, branch=None, prefer="git"):
    """Önce git (blob-filtre hızlı + geçmiş), düşerse zip-carve."""
    dirs = [d for d in (dirs or []) if str(d).strip()]
    if not dirs:
        return {"ok": False, "error": "klasör listesi boş (ör: GLM_Denetleyici_PRO)"}
    if prefer != "zip" and _git_available():
        r = sparse_git_checkout(repo_url, dirs, dest, branch)
        if r.get("ok"):
            log(f"sparse (git): {repo_url} → {dirs} → {r['dest']}")
            return r
        log(f"sparse git başarısız ({r.get('error')}) — zip-carve'a düşülüyor")
    return sparse_zip_carve(repo_url, dirs, dest, branch)

# ============================================================================
# >>> MODÜL: glm_denetci_pro/auditpack.py
# ============================================================================
"""GLM_Denetleyici_PRO v2.0 — denetim girdi paketi üretimi.

denetim_girdisi.md: denetçi beyninin (GOD_MOD_DENETCI_SKILL.md) okuduğu ANA
paket — kullanıcının SON isteği + denetlenen AI'ın SON cevabı BİREBİR +
teslimat envanteri + döngü-dedektörü özeti. v2.0: MOD yönlendirme tablosu
ve eksik-iş sinyalleri de pakete işlenir.
"""
import datetime
import os






def build_audit_input(store, chat_meta, window, tip, findings_files,
                      findings_repos, loop, outdir):
    users = [m for m in window if m.get("role") == "user"]
    assists = [m for m in window if m.get("role") == "assistant"]
    last_user = users[-1] if users else {}
    last_ai = assists[-1] if assists else {}
    req = redact(text_of(last_user)) or "(bulunamadı)"
    ans = redact(text_of(last_ai)) or "(bulunamadı)"
    if len(req) > 40000:
        req = req[:40000] + "\n... [KESİLDİ]"
    if len(ans) > 60000:
        ans = ans[:60000] + "\n... [KESİLDİ]"
    arcs = [f for f in findings_files if f["is_archive"]]
    verified = [f for f in arcs if f.get("inventory")]
    dirty = [f for f in verified if "BOZUK" in str(f["inventory"].get("integrity"))]

    L = []
    A = L.append
    A(f"# DENETİM GİRDİ PAKETİ — {chat_meta.get('title') or chat_meta.get('id')}")
    A(f"Üretici: GLM_Denetleyici_PRO v{__VERSION__} · "
      f"{datetime.datetime.now().strftime('%Y-%m-%d %H:%M')} · chat_id: `{chat_meta.get('id')}`")
    A("")
    A("## 0. MEKANİK ÖZET")
    A(f"- Analiz penceresi: **son {len(window)} mesaj** (tip {tip}) · "
      f"toplam ağaç kaydı: {chat_meta.get('node_count')}")
    A(f"- Teslim edilen dosya: **{len(findings_files)}** · arşiv: **{len(arcs)}** · "
      f"bütünlük doğrulanan arşiv: **{len(verified)}**"
      + (f" · BOZUK: **{len(dirty)}**" if dirty else ""))
    A(f"- GitHub repo: **{len(findings_repos)}** · "
      f"var olmayan (HAYIR): **{sum(1 for r in findings_repos if r['exists'] is False)}**")
    A(f"- Döngü-dedektörü sinyali: **{loop['total_signals']}** "
      f"(detay: `LOOP_BULGULARI.md`)")
    A(f"- Token kaynağı: {store.token_source}"
      + (f" · kullanıcı: {store.user_email}" if store.user_email else ""))
    A("")
    A("## 0B. MOD YÖNLENDİRME")
    if arcs and any(f.get("downloaded") for f in arcs):
        A("- Arşiv teslimatı İNDİRİLDİ → **MOD-A** (`dosyalar/` altındaki zip; sha256 + "
          "bütünlük DOSYA_LISTESI.md'de) — 6-fazı arşiv üzerinden koş.")
    elif findings_files:
        A("- Dosya VAR ama inmedi → önce indir (`--files`), sonra MOD-A.")
    else:
        A("- Dosya teslimatı YOK.")
    if any(r.get("cloned") for r in findings_repos):
        A("- GitHub push İNDİRİLDİ → **MOD-B** (`repolar/` altındaki klon) — SOURCE_COMMIT "
          "olarak klonun HEAD'ini kaydet, 6-fazı klon üzerinden koş.")
    elif findings_repos:
        A("- GitHub repo TESPİT EDİLDİ ama inmedi/indirilemedi → `REPO_LISTESI.md`'de not; "
          "var-HAYIR satırları S09/S13 adayıdır.")
    else:
        A("- GitHub teslimatı YOK → teslimat sohbet-metninde kaldıysa MOD-D tam dökümle "
          "hüküm ver.")
    if loop["pending_tasks"]:
        A(f"- **DÖNGÜ-DEDEKTÖRÜ:** son görev listesinde **{len(loop['pending_tasks'])} AÇIK madde** "
          "var — onarım planının (şablon bölüm 7) girişi burası (`LOOP_BULGULARI.md` bölüm 4).")
    A("")
    A("## 1. KULLANICININ SON İSTEĞİ (birebir)")
    A("```")
    A(req)
    A("```")
    A("")
    A("## 2. YAPAY ZEKÂNIN SON CEVABI (birebir)")
    A("```")
    A(ans)
    A("```")
    A("")
    A("## 3. TESLİMAT ENVANTERİ")
    if findings_files:
        A("**Dosyalar** (tam liste: `DOSYA_LISTESI.md`):")
        for f in findings_files[:40]:
            inv = ""
            if f.get("inventory") and f["inventory"].get("file_count") is not None:
                inv = f" · {f['inventory']['file_count']} dosya · {f['inventory']['integrity']}"
            A(f"- `{f['name']}` · {human(f['size'])}"
              + (" · **ARŞİV**" if f["is_archive"] else "")
              + (" · indi: `dosyalar/`" if f.get("downloaded") else " · (indirilmedi)")
              + inv)
    else:
        A("**Dosya:** sohbette teslim edilen dosya bulunamadı (storage API boş döndü).")
    A("")
    if findings_repos:
        A("**GitHub repoları** (tam liste: `REPO_LISTESI.md`):")
        for r in findings_repos:
            var_txt = ("EVET" if r["exists"] else
                       ("**HAYIR**" if r["exists"] is False else "BELİRSİZ (kota?)"))
            A(f"- `{r['slug']}` · var: {var_txt}"
              + (f" · dal: {r['default_branch']} · son push: {(r['pushed_at'] or '')[:10]}"
                 if r["exists"] else "")
              + (" · indirildi: `repolar/`" if r.get("cloned") else " · (indirilmedi)"))
    else:
        A("**GitHub:** sohbette repo bağlantısı bulunamadı.")
    A("")
    A("## 4. SOHBET DÖKÜMLERİ")
    A(f"- Analiz penceresi: `sohbet_tip{tip}.md` · Tüm mesajlar: `sohbet_tam_tip{tip}.md` · "
      "Ham veri: `sohbet_ham.json` (0600) · Döngü sinyalleri: `LOOP_BULGULARI.md`")
    A("")
    A("## 5. DENETÇİ BEYNİNE TALİMAT")
    A("Bu paketi oku; ardından `GOD_MOD_DENETCI_SKILL.md` denetçi hattını koş:")
    A("- Teslimat zip/rar ise → **MOD-A** (`dosyalar/`) — sha256 + bütünlük kaydet, aç, 6-faz koş.")
    A("- Teslimat GitHub repo ise → **MOD-B** (`repolar/`) — SOURCE_COMMIT kaydet, 6-faz koş.")
    A("- Kullanıcının son isteği (bölüm 1) = İSTEK; AI'ın son cevabı (bölüm 2) = İDDİA "
      "madenciliğinin ana kaynağı.")
    A("- `LOOP_BULGULARI.md`'deki açık maddeler + erteleme/eko sinyalleri = eksik bırakılan "
      "işler; onarım planı bunları kapatmalı.")
    A("- Hedef: **hangi tier, ne hatası, ne olmalıydı, ne yapmalı, istediğin ne kadarı "
      "yapıldı** — hepsi KANITLI.")
    path = os.path.join(outdir, "denetim_girdisi.md")
    with open(path, "w") as fh:
        fh.write("\n".join(L))
    return path

# ============================================================================
# >>> MODÜL: glm_denetci_pro/report.py
# ============================================================================
"""GLM_Denetleyici_PRO v2.0 — özet + çıktı yazımı (ozet.json / --json / konsol)."""
import json
import os




def build_summary(*, chat_id, title, node_count, active, others, window, tip,
                  depot_count, findings_files, findings_repos, loop, outdir,
                  audit_path, elapsed_sec, sparse_notes=None, ws_info=None):
    verified = sum(1 for f in findings_files
                   if f.get("inventory") and f["inventory"].get("file_count") is not None)
    return {
        "ok": True,
        "tool": f"GLM_Denetleyici_PRO v{__VERSION__}",
        "chat_id": chat_id, "title": title,
        "nodes": node_count, "active_path": active, "orphan_branches": others,
        "window": window, "tip": tip,
        "depot_filled": depot_count,
        "files_found": len(findings_files),
        "archives_found": sum(1 for f in findings_files if f["is_archive"]),
        "files_downloaded": sum(1 for f in findings_files if f.get("downloaded")),
        "archives_verified": verified,
        "archives_corrupt": sum(1 for f in findings_files
                                 if f.get("inventory") and "BOZUK" in str(f["inventory"].get("integrity"))),
        "repos_found": len(findings_repos),
        "repos_cloned": sum(1 for r in findings_repos if r.get("cloned")),
        "repos_missing": [r["slug"] for r in findings_repos if r["exists"] is False],
        "loop_signals": loop["total_signals"],
        "pending_tasks": len(loop["pending_tasks"]),
        "user_echoes": len(loop["user_echoes"]),
        "deferrals": len(loop["deferrals"]),
        "workspace": ws_info,
        "sparse": sparse_notes,
        "outdir": os.path.abspath(outdir),
        "audit_input": os.path.abspath(audit_path),
        "elapsed_sec": round(elapsed_sec, 1),
    }


def write_outputs(summary, outdir, json_mode):
    with open(os.path.join(outdir, "ozet.json"), "w") as f:
        json.dump(summary, f, ensure_ascii=False, indent=2)
    if json_mode:
        print(json.dumps(summary, ensure_ascii=False))
        return
    print()
    print("=" * 62)
    print(f"  GLM_Denetleyici_PRO v{__VERSION__} — ÖZET")
    print("=" * 62)
    print(f"  Sohbet         : {summary['title']}  ({summary['chat_id'][:8]}...)")
    print(f"  Mesajlar       : {summary['nodes']} düğüm · aktif {summary['active_path']} · "
          f"pencere {summary['window']} (tip {summary['tip']})")
    print(f"  Dosyalar       : {summary['files_found']} bulundu · {summary['archives_found']} arşiv · "
          f"{summary['files_downloaded']} indirildi · {summary['archives_verified']} bütünlük-temiz"
          + (f" · BOZUK: {summary['archives_corrupt']}" if summary["archives_corrupt"] else ""))
    print(f"  GitHub         : {summary['repos_found']} repo · {summary['repos_cloned']} indirildi"
          + (f" · YOK: {', '.join(summary['repos_missing'])}" if summary["repos_missing"] else ""))
    print(f"  Döngü sinyalleri: {summary['loop_signals']} "
          f"(açık madde: {summary['pending_tasks']}, erteleme: {summary['deferrals']}, "
          f"kullanıcı eko: {summary['user_echoes']})")
    print(f"  Çıktı          : {summary['outdir']}")
    print(f"  Denetim girdisi: {summary['audit_input']}")
    print(f"  Süre           : {summary['elapsed_sec']} sn")
    print("=" * 62)
    print("  SIRADAKİ ADIM: skills/GOD_MOD_DENETCI_SKILL.md beynini oku, denetim_girdisi.md")
    print("  paketiyle 6-faz hattını koş (MOD-A zip / MOD-B repo / MOD-D sohbet +")
    print("  LOOP_BULGULARI.md'deki eksik işler).")
    print("=" * 62)

# ============================================================================
# >>> MODÜL: glm_denetci_pro/cli.py
# ============================================================================
"""GLM_Denetleyici_PRO v2.0 — komut satırı (paket + tek-dosya aynı CLI).

Ana akış (v1.0 ile birebir uyumlu bayraklar):
  python3 glm_denetci.py --token <JWT> [--refresh <owui>] --chat <link|id> [..]
  python3 glm_denetci.py --accounts accounts.json --account "Hesap 9" --chat ...

Alt komutlar (v2.0):
  sparse      — GitHub'dan SADECE seçilen klasörleri indir (blob-filtre + zip-carve)
  list-chats  — hesabın sohbet listesini yazdır (id bulmak için)
  doctor      — ortam öz-diyagnostiği (python/git/ağ/token)
  version     — sürüm bas
"""
import argparse
import datetime
import json
import os
import shutil
import sys
import time














SUBCOMMANDS = ("sparse", "list-chats", "doctor", "version")


def build_argparser():
    ap = argparse.ArgumentParser(
        prog="glm_denetci.py",
        description=f"GLM_Denetleyici_PRO v{__VERSION__} — chat.z.ai sohbet dökümü + "
                    "teslimat yakalama + döngü-dedektörü + denetim girdisi")
    ap.add_argument("--token", help="chat.z.ai Bearer JWT (eyJ ile başlar)")
    ap.add_argument("--refresh", help="__Secure-owui_refresh çerezi (token bayatsa yeniler)")
    ap.add_argument("--accounts", default=None,
                    help="glm-model-switcher formatlı accounts.json (ör: upload/accounts.json)")
    ap.add_argument("--account", default=None,
                    help="--accounts ile: hesap seçimi — 'Hesap 9' / '9' / e-posta alt-dizesi")
    ap.add_argument("--chat", help="sohbet linki (https://chat.z.ai/c/<id>) veya chat id")
    ap.add_argument("--find-title",
                    help="linke erişilemiyorsa: başlıkta aranacak kelimeler (virgülle)")
    ap.add_argument("--tip", type=int, choices=[1, 2], default=1,
                    help="1=normal+planlar (default), 2=tam derinlik (düşünme+komutlar+her şey)")
    ap.add_argument("--last", type=int, default=DEFAULT_LAST,
                    help=f"analiz penceresi: son N mesaj (default {DEFAULT_LAST}; 0 = hepsi)")
    ap.add_argument("--out", default=DEFAULT_OUTDIR, help="çıktı dizini")
    ap.add_argument("--files", action="store_true", help="teslim edilen dosyaları İNDİR")
    ap.add_argument("--filter", default=None,
                    help="--files ile birlikte: SADECE adında bu alt dize geçenler indirilir "
                         "(liste her zaman tam). Ör: --filter aegis")
    ap.add_argument("--clone", action="store_true", help="tespit edilen github repolarını indir")
    ap.add_argument("--clone-mode", choices=["full", "sparse"], default="full",
                    help="full=depth-1 tam klon (default); sparse=--sparse-dirs klasörleri "
                         "blob-filtreyle seçici iner (dev repolar için)")
    ap.add_argument("--sparse-dirs", default=None,
                    help="--clone-mode sparse ile: virgülle klasör listesi (ör: src,docs)")
    ap.add_argument("--max-repo-mb", type=int, default=512,
                    help="--clone ile: bu MB üzeri repolar tam klon yerine dürüstçe atlanır "
                         "(dev repo koruması; seçici için --clone-mode sparse)")
    ap.add_argument("--workspace", action="store_true",
                    help="web-dev workspace ağacını + git log'u da çıkar")
    ap.add_argument("--max-file-mb", type=int, default=4096, help="dosya indirme boyut limiti MB")
    ap.add_argument("--state", default=DEFAULT_STATE, help="token önbellek dosyası")
    ap.add_argument("--json", action="store_true", help="stdout: tek JSON özet (AI zinciri için)")
    return ap


def _require_auth(args):
    store = resolve_credentials(args)
    store.ensure()
    return store


# ---------------------------------------------------------------------------
# ALT KOMUTLAR
# ---------------------------------------------------------------------------
def cmd_version(_args):
    print(f"GLM_Denetleyici_PRO v{__VERSION__} (python {sys.version.split()[0]})")
    return 0


def cmd_doctor(args):
    ok = True
    print(f"GLM_Denetleyici_PRO v{__VERSION__} — DOCTOR")
    print(f"  python      : {sys.version.split()[0]} ({sys.platform})")
    git = shutil.which("git")
    print(f"  git         : {'VAR — ' + git if git else 'YOK (sparse zip-carve yedeği devrede)'}")
    # ağ
    try:
        st, _, _ = http("GET", BASE, raw=True, timeout=10)
        print(f"  ağ chat.z.ai : ERİŞİLİR (HTTP {st})")
    except ApiError as e:
        ok = False
        print(f"  ağ chat.z.ai : HTTP {e.code} — {str(e)[:120]}")
    except Exception as e:
        ok = False
        print(f"  ağ chat.z.ai : ERİŞİLEMEDİ — {type(e).__name__}")
    try:
        st, blob, _ = http("GET", "https://api.github.com/rate_limit", raw=True,
                           timeout=10, extra_headers=gh_headers())
        core = {}
        try:
            core = json.loads(blob.decode("utf-8", "replace")).get("resources", {}).get("core", {})
        except Exception:
            pass
        if core:
            rem, lim = core.get("remaining"), core.get("limit")
            line = f"  GitHub API    : ERİŞİLİR · kota {rem}/{lim}"
            if rem == 0:
                line += " — TÜKENDİ: repo varlık testleri 403 atar; GITHUB_TOKEN=... ile açılır"
                print(line)
            else:
                print(line)
        else:
            print(f"  GitHub API    : ERİŞİLİR (HTTP {st})")
    except ApiError as e:
        ok = False
        print(f"  GitHub API    : HTTP {e.code} — GITHUB_TOKEN/erişim kontrol et ({str(e)[:100]})")
    except Exception as e:
        ok = False
        print(f"  GitHub API    : ERİŞİLEMEDİ — {type(e).__name__}")
    # state
    if os.path.exists(args.state):
        try:
            st = json.load(open(args.state))
            left = jwt_seconds_left(st.get("token") or "")
            print(f"  state       : {args.state} — token {mask_token(st.get('token'))} · "
                  f"tazelik: {'taze (~%d dk)' % (left // 60) if left and left > 0 else 'BAYAT'}")
        except Exception as e:
            print(f"  state       : okunamadı ({e})")
    else:
        print(f"  state       : yok ({args.state} — ilk koşumda oluşur)")
    # accounts.json
    for cand in (getattr(args, "accounts", None), "accounts.json"):
        if cand and os.path.exists(cand):
            try:

                accs = load_accounts_file(cand)
                print(f"  accounts    : {cand} — {len(accs)} hesap "
                      f"({', '.join(a['name'] for a in accs[:5])}...)")
            except SystemExit as e:
                ok = False
                print(f"  accounts    : BOZUK — {e}")
            break
    else:
        print("  accounts    : yok (isteğe bağlı)")
    gh = os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN")
    print(f"  GITHUB_TOKEN: {'ayarlı (API kota havuzu açılır)' if gh else 'yok (anonim 60 ist/sa)'}")
    print("  SONUÇ        : " + ("UYGUN — çekim koşabilir" if ok else "ENGEL VAR — yukarıya bak"))
    return 0 if ok else 1


def cmd_list_chats(args):
    store = _require_auth(args)
    client = ZaiClient(store)
    rows, page = [], 1
    limit = getattr(args, "limit", 100) or 100
    while len(rows) < limit and page < 40:
        try:
            items = client.list_chats(page)
        except ApiError as e:
            store.die(f"chat listesi açılamadı: HTTP {e.code}")
        if not items:
            break
        for c in items:
            if isinstance(c, dict):
                rows.append({"title": c.get("title") or "(başlıksız)",
                             "id": c.get("id"),
                             "updated_at": c.get("updated_at")})
        page += 1
    rows = rows[:limit]
    if getattr(args, "json", False):
        print(json.dumps(rows, ensure_ascii=False))
        return 0
    print(f"{'#':>3}  {'güncelleme':<19}  başlık  ·  chat_id")
    for i, r in enumerate(rows, 1):
        ts = datetime.datetime.fromtimestamp(r["updated_at"] / 1000).strftime("%Y-%m-%d %H:%M") \
            if r.get("updated_at") and r["updated_at"] > 1e12 else \
            (datetime.datetime.fromtimestamp(r["updated_at"]).strftime("%Y-%m-%d %H:%M")
             if r.get("updated_at") else "?")
        print(f"{i:>3}  {ts:<19}  {r['title']}  ·  {r['id']}")
    return 0


def cmd_sparse(args):

    dirs = [d.strip() for d in str(args.dirs).split(",") if d.strip()]
    r = sparse_fetch(args.repo, dirs, args.dest, branch=getattr(args, "branch", None),
                     prefer=getattr(args, "prefer", "git"))
    if r.get("ok"):
        n = sum(len(fs) for _, _, fs in os.walk(r["dest"]))
        print(json.dumps({"ok": True, "dest": r["dest"], "mode": r["mode"],
                          "dirs": r["dirs"], "files": n}, ensure_ascii=False))
        return 0
    print(json.dumps(r, ensure_ascii=False))
    return 2


# ---------------------------------------------------------------------------
# ANA AKIŞ
# ---------------------------------------------------------------------------
def run_pull(args):
    t0 = time.time()
    store = _require_auth(args)
    client = ZaiClient(store)

    chat_id = parse_chat_ref(args.chat)
    title = ""
    if not chat_id:
        if args.find_title:
            needles = [n.strip() for n in args.find_title.split(",") if n.strip()]
            log(f"başlıkla sohbet aranıyor: {needles}")
            hit = client.find_chat_by_title(needles)
            if not hit:
                store.die("başlık eşleşmesi yok — --chat ile id/link ver "
                          "(id'leri görmek için: glm_denetci.py list-chats ...)")
            chat_id, title = hit["id"], hit["title"]
        else:
            store.die("--chat (link/id) veya --find-title gerekli")
    log(f"sohbet: {chat_id}")

    detail = client.get_chat(chat_id)
    root, active, others, by_id = flatten_tree(detail)
    title = (detail.get("title") if isinstance(detail, dict) else None) or \
            (root.get("title") if isinstance(root, dict) else None) or title or chat_id
    node_count = len(by_id)
    log(f"ağaç: {node_count} düğüm · aktif yol: {len(active)} · alternatif dal: {len(others)}")

    all_ids = active + others
    depot = client.batch_contents(chat_id, all_ids) if all_ids else {}
    log(f"içerik depot: {len(depot)}/{len(all_ids)}")

    active_msgs = merge_messages(by_id, depot, active)
    all_msgs = merge_messages(by_id, depot, all_ids)
    window = select_window(active_msgs, args.last)
    log(f"analiz penceresi: son {len(window)}/{len(active_msgs)} aktif mesaj (tip {args.tip})")

    outdir = args.out
    os.makedirs(outdir, exist_ok=True)
    os.makedirs(os.path.join(outdir, "dosyalar"), exist_ok=True)

    scope_full = f"TÜM ({len(all_msgs)} kayıt; alternatif dallar dahil)"
    scope_win = f"ANALİZ PENCERESİ (son {len(window)} aktif mesaj)"
    with open(os.path.join(outdir, f"sohbet_tip{args.tip}.md"), "w") as f:
        f.write(render_messages(window, args.tip, title, scope_win))
    with open(os.path.join(outdir, f"sohbet_tam_tip{args.tip}.md"), "w") as f:
        f.write(render_messages(all_msgs, args.tip, title, scope_full))
    raw_path = os.path.join(outdir, "sohbet_ham.json")
    with open(raw_path, "w") as f:
        json.dump({"chat_id": chat_id, "title": title, "node_count": node_count,
                   "active": len(active), "window": len(window),
                   "messages": [{k: v for k, v in m.items() if not k.startswith("_")}
                                for m in all_msgs]},
                  f, ensure_ascii=False, indent=1)
    chmod600(raw_path)
    log(f"dökümler yazıldı: sohbet_tip{args.tip}.md · sohbet_tam_tip{args.tip}.md · sohbet_ham.json")

    loop = analyze_loop(window)
    with open(os.path.join(outdir, "LOOP_BULGULARI.md"), "w") as f:
        f.write(redact(render_loop_report(loop, title)))
    log(f"döngü-dedektörü: {loop['total_signals']} sinyal "
        f"(açık madde: {len(loop['pending_tasks'])}, erteleme: {len(loop['deferrals'])})")

    findings_files = harvest_files(client, window, all_msgs, outdir, args.files,
                                    filter_str=args.filter, max_mb=args.max_file_mb)
    sparse_dirs = [d.strip() for d in (args.sparse_dirs or "").split(",") if d.strip()]
    findings_repos = harvest_github(window, outdir, args.clone,
                                    clone_mode=args.clone_mode,
                                    sparse_dirs=sparse_dirs or None,
                                    max_repo_mb=args.max_repo_mb)

    ws_info = None
    if args.workspace:
        ws_tree = client.workspace_tree(chat_id)
        ws_git = client.workspace_git_log(chat_id)
        ws_info = {"tree_ok": ws_tree.get("ok"),
                   "tree_count": len(ws_tree.get("tree") or []),
                   "git_log_count": len(ws_git.get("commits") or [])}
        with open(os.path.join(outdir, "WORKSPACE_ENVANTERI.md"), "w") as f:
            f.write(redact(f"# WORKSPACE ENVANTERİ\n\n## Dosya ağacı (ls-tree)\n"
                           f"Toplam düğüm: {ws_info['tree_count']}\n\n"
                           f"```json\n{json.dumps(ws_tree.get('tree') or [], ensure_ascii=False, indent=1)[:20000]}\n```\n\n"
                           f"## Git geçmişi\n```json\n{json.dumps(ws_git.get('commits') or [], ensure_ascii=False, indent=1)[:12000]}\n```"))
        log(f"workspace: ağaç {ws_info['tree_count']} düğüm · git log {ws_info['git_log_count']} commit")

    audit_path = build_audit_input(store, {"id": chat_id, "title": title,
                                           "node_count": node_count},
                                   window, args.tip, findings_files, findings_repos,
                                   loop, outdir)
    summary = build_summary(chat_id=chat_id, title=title, node_count=node_count,
                            active=len(active), others=len(others), window=len(window),
                            tip=args.tip, depot_count=len(depot),
                            findings_files=findings_files, findings_repos=findings_repos,
                            loop=loop, outdir=outdir, audit_path=audit_path,
                            elapsed_sec=time.time() - t0,
                            sparse_notes={"clone_mode": args.clone_mode,
                                          "sparse_dirs": sparse_dirs or None},
                            ws_info=ws_info)
    write_outputs(summary, outdir, args.json)
    return 0


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if argv and argv[0] in SUBCOMMANDS:
        if argv[0] == "version":
            return cmd_version(None)
        if argv[0] == "doctor":
            ap = argparse.ArgumentParser(prog="glm_denetci.py doctor")
            ap.add_argument("--state", default=DEFAULT_STATE)
            ap.add_argument("--accounts", default=None)
            return cmd_doctor(ap.parse_args(argv[1:]))
        if argv[0] == "list-chats":
            ap = argparse.ArgumentParser(prog="glm_denetci.py list-chats")
            ap.add_argument("--token")
            ap.add_argument("--refresh")
            ap.add_argument("--accounts", default=None)
            ap.add_argument("--account", default=None)
            ap.add_argument("--state", default=DEFAULT_STATE)
            ap.add_argument("--limit", type=int, default=100)
            ap.add_argument("--json", action="store_true")
            return cmd_list_chats(ap.parse_args(argv[1:]))
        if argv[0] == "sparse":
            ap = argparse.ArgumentParser(prog="glm_denetci.py sparse")
            ap.add_argument("--repo", required=True,
                            help="repo URL (github.com/o/r) veya o/r")
            ap.add_argument("--dirs", required=True,
                            help="virgülle klasörler: GLM_Denetleyici_PRO/skills,docs")
            ap.add_argument("--dest", default="sparse_cikti", help="hedef dizin")
            ap.add_argument("--branch", default=None)
            ap.add_argument("--prefer", choices=["git", "zip"], default="git")
            return cmd_sparse(ap.parse_args(argv[1:]))
    return run_pull(build_argparser().parse_args(argv))


if __name__ == "__main__":
    sys.exit(main())
