# -*- coding: utf-8 -*-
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

from .net import http
from .security import log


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
