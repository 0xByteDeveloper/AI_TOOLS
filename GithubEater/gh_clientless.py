#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_clientless.py — GithubEater :: MOD-9 DERİN KOD-ARAMA MOTORU
================================================================
`gh_code_search.py`'nin klasik AND/OR yetenekleri üzerindeki DERİNLEŞTİRME
katmanı: GitHub kod aramasının 1000 sonuç tavanını KIRAN fragmentasyon +
oyun clientless nişancı preset'i + bacak-başı checkpoint.

ÖLÇÜLMÜŞ DUVARLAR (kanıtlar: BENCHMARKS.md §9):
  * /search/code ............ 10 istek/DK (ayrı havuz, en pahalı)
  * sonuç tavanı ............ 1000 (11. sayfa → 422)
  * ikincil limit cezası .... 403 + YAPIŞKAN Retry-After — sprint etme
    (ölçüm: 6,0sn aralık bile pencere taşmasında duvara çarpar → 7,5sn
     istek-bazlı küresel pacing = 8/DK = cezasız sürekli akış)

KIRMA YÖNTEMİ — üç eksenli fragmentasyon:
  EKSEN-1  language: (44 dil) — dil dilimi 1000 altına düşünce TAM çekilir
  EKSEN-2  extension: — dil dilimi 1000+ ise uzantıya böl
  EKSEN-3  size: (REKÜRSİF ikili bölme) — uzantı dilimi bile aşarsa byte
           aralığını yarıla (ölçüm: markdown.md 8KB+ dilimi 2.452 idi;
           sabit aralık 1.452'sini kaybediyordu → ikili bölme tamamen iner)
  SINIR: aynı boyutlu fork kümesi (c.c 37.501-38.438B = 1.039 sonuç)
  boyut ekseninde ASLA ayrılamaz → 512B tabanında kabul.

ÖRNEKLER:
  python3 gh_clientless.py --preset clientless-games --enrich --stars \\
      -o results/clientless_games
  python3 gh_clientless.py --deep clientless --enrich -o results/clientless_all
  python3 gh_clientless.py --deep "docker compose" --deep-langs md,yaml,sh
"""

import argparse
import json
import os
import sys
import time
import urllib.parse
import urllib.request

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gh_lib import GH  # noqa: E402

PER_PAGE = 100
HARD_CAP = 1000
CODE_SEARCH_PACE = 7.5          # ölçülmüş güvenli tempo (8/DK < 10/DK)
_PACE_STATE = {"last": 0.0}


def _pace_code_search():
    """İSTEK BAZLI küresel pacing: bacak/silime sınırlarında istekler 0sn
    aralıkla patlamasın (ölçüm: bu, 403 + yapışkan cezayı tetikliyordu)."""
    wait = CODE_SEARCH_PACE - (time.time() - _PACE_STATE["last"])
    if wait > 0:
        time.sleep(wait)
    _PACE_STATE["last"] = time.time()


def paginate(gh, q, cap=HARD_CAP):
    """Tek sorgu + sayfalama. Dönüş: (items, total, truncated)."""
    items, total, page = [], None, 1
    truncated = False
    while (page - 1) * PER_PAGE < cap:
        _pace_code_search()
        path = "/search/code?" + urllib.parse.urlencode(
            {"q": q, "per_page": PER_PAGE, "page": page})
        st, data, _e = gh.get(path, pool="code_search")
        if st == 422:
            truncated = True
            break
        if st != 200 or data is None:
            break
        total = data.get("total_count", 0)
        batch = data.get("items", [])
        items.extend(batch)
        if len(batch) < PER_PAGE or len(items) >= min(cap, total):
            break
        page += 1
    # DERS: total > toplanan = TAVAN AŞIMI (total=3004, toplanan=1000 gibi)
    truncated = truncated or (total is not None and len(items) < total)
    return items, total or len(items), truncated


class Ckpt:
    """Bacak başına disk kaydı; restart kaldığı bacaktan sürer.
    Bacak istatistikleri (total/truncated) de kaydedilir — restart sonrası
    tavan kırılımı kararı kaybolmasın."""

    def __init__(self, path=None):
        self.path = path
        self.merged = {}
        self.done = set()
        self.stats = {}
        if path and os.path.exists(path):
            try:
                with open(path, encoding="utf-8") as f:
                    d = json.load(f)
                self.merged = {(m[0], m[1]): m[2] for m in d["m"]}
                self.done = set(d["d"])
                self.stats = d.get("s", {})
                print("  [ckpt] %s yüklendi: %d vuruş, %d bacak tamam"
                      % (path, len(self.merged), len(self.done)))
            except (ValueError, OSError):
                print("  [ckpt] bozuk dosya, sıfırdan")

    def save(self):
        if self.path:
            with open(self.path, "w", encoding="utf-8") as f:
                json.dump({"m": [[k[0], k[1], v] for k, v in self.merged.items()],
                           "d": sorted(self.done),
                           "s": self.stats}, f)


def _slim(it):
    r = it.get("repository") or {}
    return {"path": it.get("path", ""), "html_url": it.get("html_url", ""),
            "description": r.get("description") or "",
            "language": r.get("language") or ""}


def or_merge(gh, queries, ckpt=None, verbose=True):
    """İstemci-tarafı OR: her bacak kendi AND semantiğiyle, birleşim
    istemcide (GitHub'da OR yok). Her bacak sonrası diske yazar.
    total/truncated istatistikleri de ckpt'e — restart-güvenli tavan kırılımı."""
    merged = ckpt.merged if ckpt else {}
    for q in queries:
        if q in (ckpt.done if ckpt else set()):
            if verbose:
                print("  OR-bacak %-55s [ckpt: atlandı]" % q[:55])
            continue
        items, total, truncated = paginate(gh, q)
        new = 0
        for it in items:
            key = (it["repository"]["full_name"], it["path"])
            if key not in merged:
                merged[key] = _slim(it)
                new += 1
        if ckpt:
            ckpt.done.add(q)
            ckpt.stats[q] = {"total": total, "truncated": truncated}
            ckpt.save()
        if verbose:
            print("  OR-bacak %-55s total=%-6d yeni=%-5d (%s)" %
                  (q[:55], total, new,
                   "TAVAN! fragment gerekli" if truncated else "tam"))
    return merged


LANG_AXIS = ["markdown", "cpp", "csharp", "python", "java", "javascript",
             "go", "php", "ruby", "c", "rust", "typescript", "kotlin", "lua",
             "perl", "haskell", "elixir", "dart", "swift", "scala", "julia",
             "powershell", "shell", "objective-c", "vbnet",
             "clojure", "erlang", "fsharp", "groovy", "r", "ocaml",
             "pascal", "actionscript", "vhdl", "mupad", "nix",
             "cmake", "makefile", "dockerfile", "html", "css", "tex",
             "yaml", "json", "xml"]

EXT_AXIS = ["cpp", "h", "hpp", "cc", "c", "cs", "py", "java", "js", "ts",
            "go", "rs", "php", "rb", "lua", "md", "txt", "csproj", "sln"]

SIZE_AXIS = [(0, 2000), (2001, 8000), (8001, 30000), (30001, 150000),
             (150001, 1000000), (1000001, 50000000)]


def _paginate_until(gh, q, results, verbose, tag, ckpt=None, ckpt_key=None):
    items, total, truncated = paginate(gh, q)
    for it in items:
        results.setdefault((it["repository"]["full_name"], it["path"]),
                           _slim(it))
    if verbose:
        print("  frag %-34s total=%-7s alındı=%-5d %s" %
              (tag, total, len(items),
               "TAVAN → böl" if (truncated and items) else
               "GEÇERSİZ niteleyici (atla)" if truncated else "tam"))
    if ckpt is not None and ckpt_key:
        ckpt.done.add(ckpt_key)
        ckpt.save()
    return truncated and bool(items)


def _frag_size(gh, base_q, lang, ext, lo, hi, results, verbose, ckpt, key):
    """Size eksenini REKÜRSİF ikili böl (ölçüm: sabit merdiven dilimleri
    1000+ kalın Kayıp veriyordu). 512B tabanında kabul."""
    q3 = "%s language:%s extension:%s size:%d..%d" % (base_q, lang, ext, lo, hi)
    k = "%s:s%d-%d" % (key, lo, hi)
    if k in (ckpt.done if ckpt else set()):
        return
    if not _paginate_until(gh, q3, results, verbose,
                           "%s.%s %d-%dB" % (lang, ext, lo, hi), ckpt, k):
        return
    if hi - lo >= 512:
        mid = (lo + hi) // 2
        _frag_size(gh, base_q, lang, ext, lo, mid, results, verbose, ckpt, key)
        _frag_size(gh, base_q, lang, ext, mid + 1, hi, results, verbose,
                   ckpt, key)


def fragment(gh, base_q, langs=None, ckpt=None, verbose=True):
    """Üç eksenli fragmentasyon: language → extension → size(rekürsif)."""
    langs = langs or LANG_AXIS
    results = ckpt.merged if ckpt else {}
    for lang in langs:
        ck = "lang:" + lang
        if ck in (ckpt.done if ckpt else set()):
            print("  frag dil=%-29s [ckpt: atlandı]" % lang)
            continue
        # dil anahtarı ancak ALT DİLİMLER de bitince işaretlenir
        q = "%s language:%s" % (base_q, lang)
        if not _paginate_until(gh, q, results, verbose, "dil=" + lang):
            if ckpt:
                ckpt.done.add(ck)
                ckpt.save()
            continue
        for ext in EXT_AXIS:
            ck2 = ck + "." + ext
            if ck2 in (ckpt.done if ckpt else set()):
                continue
            q2 = "%s language:%s extension:%s" % (base_q, lang, ext)
            if not _paginate_until(gh, q2, results, verbose,
                                   "%s.%s" % (lang, ext), ckpt, ck2):
                continue
            _frag_size(gh, base_q, lang, ext, SIZE_AXIS[0][0],
                       SIZE_AXIS[-1][1], results, verbose, ckpt, ck2)
        if ckpt:
            ckpt.done.add(ck)
            ckpt.save()
    return results


def enrich_repos(gh, repos, merged, verbose=True, with_stars=False):
    """Açıklama kanalları (ucuzdan pahalıya): 1) arama sonucuna gömülü
    repository.description (0 istek) 2) raw CDN README ilk paragrafı
    (ücretsiz) 3) yıldızlar core havuzundan (yalnız --stars; bütçe
    koruması: kalan < 50'de yıldızsız devam)."""
    out = {}
    for (full, _p), it in merged.items():
        r = out.setdefault(full, {"description": "", "stars": 0,
                                  "language": "", "default_branch": "main",
                                  "files_with_hit": 0})
        r["files_with_hit"] += 1
        if not r["description"] and it.get("description"):
            r["description"] = str(it["description"]).replace("\n", " ")
        if not r["language"] and it.get("language"):
            r["language"] = it["language"]
    missing = [f for f, v in out.items() if not v["description"]]
    if verbose:
        print("    gömülü açıklama: %d/%d → raw CDN README %d repo için"
              % (len(out) - len(missing), len(out), len(missing)))
    for full in missing[:600]:
        for cand in ("README.md", "readme.md", "README.MD", "Readme.md"):
            try:
                url = "https://raw.githubusercontent.com/%s/HEAD/%s" % (full, cand)
                req = urllib.request.Request(
                    url, headers={"user-agent": "GithubEater/1.0"})
                with urllib.request.urlopen(req, timeout=8) as r:
                    text = r.read(4096).decode("utf-8", "replace")
                first = ""
                for line in text.splitlines():
                    line = line.strip().lstrip("#").strip()
                    if len(line) >= 12 and not line.startswith(("[!", "<", "---")):
                        first = line[:180]
                        break
                if first:
                    out[full]["description"] = "(README) " + first
                break
            except Exception:
                continue
    if with_stars:
        by_relevance = sorted(
            repos, key=lambda f: -out.get(f, {}).get("files_with_hit", 0))
        done = 0
        for full in by_relevance:
            p = gh.pool_state("core")
            if p and p.get("remaining") is not None and p["remaining"] < 50:
                print("    core bütçesi yıldız için tükendi — kalan repo yıldızsız")
                break
            st, data, _e = gh.get("/repos/" + full, pool="core")
            if st == 200 and data:
                out[full]["stars"] = data.get("stargazers_count", 0)
                out[full]["pushed_at"] = data.get("pushed_at", "")
                if data.get("description") and not out[full]["description"]:
                    out[full]["description"] = data["description"].replace("\n", " ")
            done += 1
            if verbose and done % 100 == 0:
                print("    yıldız çekimi %d/%d" % (done, len(repos)))
    return out


def github_file_url(item):
    u = item.get("html_url", "")
    if "/blob/" in u:
        pre, post = u.split("/blob/", 1)
        return pre + "/" + post.split("/", 1)[1] if "/" in post else u
    return u


def write_txt(path, merged, enrich, max_files_per_repo=6):
    """Kullanıcı biçimi: HER satır tek dosya vuruşu —
       github.com/o/r | github.com/o/r/path/dosya | açıklama"""
    by_repo = {}
    for (full, _p), it in merged.items():
        by_repo.setdefault(full, []).append(it)
    lines = []
    for full in sorted(by_repo, key=lambda f: -enrich.get(f, {}).get("stars", 0)):
        info = enrich.get(full, {})
        desc = (info.get("description") or "").replace("\n", " ").replace("|", "/")
        for it in by_repo[full][:max_files_per_repo]:
            lines.append("https://github.com/%s | %s | %s" %
                         (full, github_file_url(it), desc))
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + ("\n" if lines else ""))
    return len(lines), len(by_repo)


PRESETS = {
    # Oyun/MMORPG clientless avcısı — KESKİN NİŞANCI tasarımı:
    #  A) oyun-adı bacakları: bilinen clientless bot ekosistemleri (dar,
    #     oyun-ağırlıklı — bir vuruş = oyun botu olasılığı yüksek)
    #  B) bağlam bacakları: mmorpg + game (bonus tarama; tam evren --deep'te)
    #  C) readme kanalı: 'clientless' README'de = proje KENDİNİ tanıtıyor
    #  D) tavana takılan OYUN bacakları otomatik dil kırılımı alır
    #     (ölçüm: sro 1.920 · l2 4.976 · new world 5.416 · mu 3.004)
    "clientless-games": {
        "game_legs": [
            "clientless silkroad", "clientless sro", "clientless conquer",
            "clientless tibia", "clientless wow", "clientless metin",
            "clientless flyff", "clientless cabal", "clientless ragnarok",
            "clientless runescape", "clientless habbo", "clientless dofus",
            "clientless lineage", "clientless mu online",
            "clientless kal online", "clientless aion", "clientless l2",
            "clientless minecraft", "clientless albion",
            "clientless tarkov", "clientless poe",
            "clientless path of exile", "clientless new world",
        ],
        "context_legs": ["clientless mmorpg", "clientless game"],
        "readme_channel": "clientless in:file filename:readme",
        "langs": ["cpp", "csharp", "python", "java", "markdown", "lua"],
        "frag_if_truncated": True,
    },
}


def main():
    ap = argparse.ArgumentParser(description="GithubEater derin kod arama (MOD-9)")
    ap.add_argument("--deep", help="fragmentasyonla 1000 tavanını kır")
    ap.add_argument("--deep-langs", help="dil ekseni (virgüllü; varsayılan 44 dil)")
    ap.add_argument("--preset", choices=list(PRESETS),
                    help="hazır nişancı kombinasyonu (clientless-games)")
    ap.add_argument("--enrich", action="store_true",
                    help="repo açıklamaları: gömülü + ücretsiz raw CDN")
    ap.add_argument("--stars", action="store_true",
                    help="yıldızları da çek (core havuzu)")
    ap.add_argument("-o", "--out", default="code_deep",
                    help="çıktı kökü: <out>.jsonl + <out>.txt")
    args = ap.parse_args()

    gh = GH()
    t0 = time.time()

    if args.preset:
        p = PRESETS[args.preset]
        print("MOD-9 preset: %s — %d oyun bacağı + %d bağlam bacağı + readme kanalı"
              % (args.preset, len(p["game_legs"]), len(p["context_legs"])))
        ck = Ckpt(os.path.join(os.path.dirname(args.out) or ".",
                               "ckpt_preset_%s.json" % args.preset))
        merged = or_merge(gh, p["game_legs"] + p["context_legs"], ckpt=ck)
        # tavana takılan OYUN bacakları → dil kırılımıyla TAM çek
        # (ckpt'teki bacak istatistikleriyle restart-güvenli)
        if p.get("frag_if_truncated"):
            for q, s in ck.stats.items():
                if s.get("truncated"):
                    print("  TAVAN oyun bacağı, dil kırılımı: %r" % q)
                    for lang in p["langs"]:
                        ckq = "leg:%s:%s" % (q, lang)
                        if ckq in ck.done:
                            continue
                        items, _t, _tr = paginate(
                            gh, "%s language:%s" % (q, lang))
                        for one in items:
                            merged.setdefault(
                                (one["repository"]["full_name"],
                                 one["path"]), _slim(one))
                        ck.done.add(ckq)
                        ck.save()
        print("  readme kanalı (proje kendini tanıtıyor):", p["readme_channel"])
        if "readme" not in ck.done:
            items, total, truncated = paginate(gh, p["readme_channel"])
            for it in items:
                merged.setdefault((it["repository"]["full_name"],
                                   it["path"]), _slim(it))
            ck.done.add("readme")
            ck.save()
            print("  readme bacağı total=%d %s"
                  % (total, "TAVAN → dil kırılımı devrede" if truncated else "tam"))
        for lang in p["langs"]:
            ckq = "readme:" + lang
            if ckq in ck.done:
                continue
            sub, _st, _tr = paginate(gh, p["readme_channel"] + " language:" + lang)
            for one in sub:
                merged.setdefault((one["repository"]["full_name"],
                                   one["path"]), _slim(one))
            ck.done.add(ckq)
            ck.save()
        print("  TOPLAM benzersiz vuruş: %d (repo: %d)"
              % (len(merged), len({f for f, _p in merged})))

    elif args.deep:
        print("MOD-9 fragmentasyon:", args.deep)
        ck = Ckpt(os.path.join(os.path.dirname(args.out) or ".",
                               "ckpt_deep_%s.json"
                               % os.path.basename(args.deep).replace(" ", "_")))
        langs = args.deep_langs.split(",") if args.deep_langs else None
        merged = fragment(gh, args.deep, langs=langs, ckpt=ck)
        print("  TOPLAM benzersiz vuruş: %d (repo: %d)"
              % (len(merged), len({f for f, _p in merged})))
    else:
        ap.print_help()
        return

    enrich = {}
    if args.enrich or args.stars:
        repos = sorted({f for f, _ in merged})
        print("zenginleştirme: %d repo (gömülü + raw CDN ücretsiz%s)"
              % (len(repos), ", yıldız=core havuzu" if args.stars else ""))
        enrich = enrich_repos(gh, repos, merged, verbose=True,
                              with_stars=args.stars)

    print("\n== SONUÇ: %d benzersiz vuruş, %d benzersiz repo — %.1f dk =="
          % (len(merged), len({f for f, _ in merged}),
             (time.time() - t0) / 60))
    with open(args.out + ".jsonl", "w", encoding="utf-8") as f:
        for (full, path), it in merged.items():
            rec = {"repo": full, "path": path,
                   "file_url": github_file_url(it),
                   "html_url": it.get("html_url"),
                   "repo_url": "https://github.com/" + full}
            if enrich:
                rec.update(enrich.get(full, {}))
            f.write(json.dumps(rec, ensure_ascii=False) + "\n")
    n_lines, n_repos = write_txt(args.out + ".txt", merged, enrich)
    print("yazıldı: %s.txt (%d satır, %d repo) ve %s.jsonl"
          % (args.out, n_lines, n_repos, args.out))
    print("NOT: oyun-dışı gürültüyü ayırmak için: "
          "python3 gh_sniper_filter.py --from %s.jsonl" % args.out)


if __name__ == "__main__":
    main()
