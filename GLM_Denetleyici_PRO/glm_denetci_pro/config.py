# -*- coding: utf-8 -*-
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
