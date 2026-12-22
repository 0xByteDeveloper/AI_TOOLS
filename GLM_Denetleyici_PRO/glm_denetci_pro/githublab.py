# -*- coding: utf-8 -*-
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

from .config import GH_NONREPO
from .net import http, ApiError, gh_headers
from .security import log, redact
from .render import text_of
from .sparse import sparse_fetch, normalize_repo_url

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
