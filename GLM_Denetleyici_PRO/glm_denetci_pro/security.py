# -*- coding: utf-8 -*-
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

from .config import _REDACT_PATTERNS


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
