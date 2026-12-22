# -*- coding: utf-8 -*-
"""GLM_Denetleyici_PRO v2.0 — özet + çıktı yazımı (ozet.json / --json / konsol)."""
import json
import os

from .config import __VERSION__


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
