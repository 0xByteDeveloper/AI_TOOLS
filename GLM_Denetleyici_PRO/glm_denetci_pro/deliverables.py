# -*- coding: utf-8 -*-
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

from .config import ARCHIVE_EXTS
from .security import log, human, safe_name, redact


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
