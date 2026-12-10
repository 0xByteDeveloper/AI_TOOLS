#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_combo_audit.py — GithubEater :: KOMBİNASYON DENETİMİ (v5, NİHAİ)
==================================================================
Kural seti:
  EKO  — oyun-ekosistem adları (belirsizliksiz; sorgu kelimeleri hariç)
  İSİM — repo adı/yol/açıklamasında sniper-STRONG
  BAĞLAM — fragmanda ≥2 FARKLI oyun-kod kelimesi (regex \b; sorgu
           kelimeleri hariç — yankı zehrine karşı)
  ELLE — kalan 'unsure' repolar kanıtlarıyla dosyaya dökülür; insan
         denetimi results/manual_adjudication.json ile eklenir
         (repo -> "game" | "noise"), son rapora ELLE + otomatik birlikte
         işlenir.
"""

import argparse
import json
import os
import re
import sys
from collections import defaultdict

sys.path.insert(0, "/home/z/my-project/AI_TOOLS/GithubEater")
from gh_sniper_filter import STRONG  # noqa: E402

ECO = ["silkroad", "vsro", "isro", "sro_client", "joymax", "xigncode",
       "phbot", "oasisbot", "darkemu", "silkroadsecurity", "opentibia",
       "opentibiabr", "otclient", "otland", "otserv", "ot server",
       "tibiabr", "metin2", "coemu", "conqueronline", "rathena",
       "herculesrathena", "ragnarok online", "runescape", "zulrah",
       "runelite", "rsps", "nostale", "nosbazar", "dragonnest",
       "flyff", "kalonline", "kal online", "muonline", "mu online",
       "escape from tarkov", "escapefromtarkov", "albion online",
       "albiononline", "ankama", "sulake", "guild wars", "guildwars",
       "pathofexile", "l2j", "lineage2", "trinitycore", "azerothcore",
       "mangos", "warcraft", "battlenet", "ss13", "space station 13",
       "spacestation13", "tgstation", "byond", "wow server",
       "private server", "serverfiles", "l2off", "nwscript"]

CTX = [r"\bopcodes?\b", r"\bgameservers?\b", r"\bgame servers?\b",
       r"\bemulators?\b", r"\bserverfiles\b", r"\bbots?\b", r"\bnpcs?\b",
       r"\bmobs?\b", r"\bspawns?\b", r"\bloots?\b", r"\bprivate servers?\b",
       r"\bautohunt", r"\bautopot", r"\blooters?\b", r"\binventory\b",
       r"\bskills?\b", r"\bquests?\b", r"\blevels?\b", r"\bfarm(ing)?\b",
       r"\bgrind(ing)?\b", r"\bworldservers?\b", r"\bshards?\b",
       r"\bguilds?\b", r"\bresurrections?\b", r"\bmmorpgs?\b",
       r"\bpackets?\b", r"\bmovement speed\b", r"\bxp\b", r"\bhp\b",
       r"\bchar\b", r"\bcharacters?\b"]

NOISE_HINT = ["vpn", "rdp", "remote desktop", "remote access", "browser",
              "telegram", "dpi", "selfhosted", "self-hosted", "patent",
              "papers with", "arxiv", "citation", "corpus", "wordlist",
              "scrap", "awesome", "mib", "snmp", "scheduling", "workforce",
              "domain name", "stack exchange", "dictionary", "thesis",
              "course", "homework", "exam solutions", "leetcode",
              "algorithm exercises", "wordle", "hangman", "scrabble",
              "word square", "crossword", "freeForGeeks", "free-dev-resources"]


def classify(rec, qterms):
    name_blob = " ".join([rec["repo"], rec["desc"],
                          " ".join(rec["paths"])]).lower()
    frag_blob = " ".join(rec["frags"]).lower()

    if any(t in name_blob for t in STRONG):
        return "game", "İSİM"
    for t in ECO:
        if t in frag_blob and t not in qterms:
            return "game", "EKO:" + t
    hits = sorted({p for p in CTX
                   if re.search(p, frag_blob)
                   and p.strip("\\b").replace("(ing)?", "").replace("s?", "")
                   .replace("ers?", "").replace("s?", "") not in qterms})
    if len(hits) >= 2:
        return "game", "BAĞLAM:" + ",".join(
            h.replace("\\b", "").replace("(ing)?", "") for h in hits[:3])
    if len(hits) == 1:
        return "unsure", "zayıf:" + hits[0]
    blob_all = name_blob + " " + frag_blob
    for t in NOISE_HINT:
        if t in blob_all:
            return "noise", t
    return "unsure", "?"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--src", default="results/frag_probe.jsonl")
    ap.add_argument("--manual", default="results/manual_adjudication.json")
    args = ap.parse_args()

    by_q = defaultdict(dict)
    for line in open(args.src, encoding="utf-8"):
        r = json.loads(line)
        by_q[r["q"]].setdefault(r["repo"], r)

    manual = {}
    if os.path.exists(args.manual):
        manual = json.load(open(args.manual, encoding="utf-8"))

    print("%-38s %4s %5s %5s %5s %7s" % ("SORGU", "repo", "oyun",
                                         "gürült", "karar", "%oyun"))
    summary = []
    unsure_dump = []
    for q, repos in sorted(by_q.items()):
        qterms = [w for w in q.lower().replace(":", " ").split()
                  if len(w) > 2]
        stats = {"game": 0, "noise": 0, "unsure": 0}
        unsure_list = []
        for full, rec in sorted(repos.items()):
            v, why = classify(rec, qterms)
            if full in manual:                     # elle denetim kararı
                v = manual[full]
                why = "ELLE"
            stats[v] += 1
            if v == "unsure":
                unsure_list.append(full)
                unsure_dump.append((q, full, rec["desc"] or "-",
                                    " ~ ".join(rec["frags"])))
        n = len(repos)
        p = round(100.0 * stats["game"] / n, 1) if n else 0.0
        summary.append({"q": q, "n": n, "game": stats["game"],
                        "noise": stats["noise"], "unsure": stats["unsure"],
                        "p_game": p})
        print("%-38s %4d %5d %5d %5d %6.1f%%"
              % (q[:38], n, stats["game"], stats["noise"],
                 stats["unsure"], p))
        if unsure_list:
            print("    elle bak: %s" % ", ".join(unsure_list[:8]))

    with open("results/unsure_dump.txt", "w", encoding="utf-8") as f:
        for q, full, desc, fr in unsure_dump:
            f.write("[%s] %s\n  desc: %s\n  frag: %s\n\n"
                    % (q, full, desc[:90], fr[:200]))
    json.dump(summary, open("results/combo_audit.json", "w"), indent=1)
    print("\nyazıldı: results/combo_audit.json · "
          "results/unsure_dump.txt (%d kararsız, elle bakılacak)"
          % len(unsure_dump))


if __name__ == "__main__":
    main()
