# -*- coding: utf-8 -*-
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

from .config import __VERSION__, BASE, DEFAULT_STATE, DEFAULT_OUTDIR, DEFAULT_LAST
from .security import log, redact, jwt_seconds_left, chmod600, mask_token
from .net import http, ApiError, gh_headers
from .auth import TokenStore, resolve_credentials
from .zai_api import ZaiClient
from .tree import parse_chat_ref, flatten_tree, merge_messages, select_window
from .render import render_messages
from .loopdetect import analyze_loop, render_loop_report
from .deliverables import harvest_files
from .githublab import harvest_github
from .auditpack import build_audit_input
from .report import build_summary, write_outputs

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
                from .auth import load_accounts_file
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
    from .sparse import sparse_fetch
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
