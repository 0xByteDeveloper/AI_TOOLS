#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_sniper_filter.py — GithubEater :: KESKİN NİŞANCI FİLTRESİ
============================================================
"clientless" gibi bir kelime GitHub'da İKİ evrede yaşar:
  1. OYUN botu (clientless bot/manager — istemcisiz oyun istemcisi)
  2. Uzaktan erişim (clientless VPN/RDP — tarayıcıdan erişim)
Bir arama sonucunu oyun-dışı gürültüden ayırmak için puanlama:

  +2  güçlü oyun işareti: oyun adı (silkroad, conquer, tibia, l2, poe...),
      mmorpg, bilinen bot adları (rsbot, phbot, edx, darkemu...)
  +1  orta bağlam: bot, packet, emulator, game, npc, mob, loot...
  -3  uzak-erişim işareti: vpn, rdp, citrix, gateway, guacamole,
      html5, thin client...

  skor >= 1 → sniper (oyun) dosyası; diğerleri noise dosyası.
  Sniper dosyası skora, sonra yıldıza göre sıralı; satırlar kullanıcı
  biçimindedir: github.com/o/r | github.com/o/r/path/dosya | [S3 ★155] açıklama

ÖRNEK:
  python3 gh_sniper_filter.py --from results/clientless_games.jsonl
  python3 gh_sniper_filter.py --from results/clientless_all.jsonl \\
      --topic clientless --out-prefix results/clientless_all
"""

import argparse
import json
import os

STRONG = ["silkroad", "sro ", "_sro", "sro_", "/sro", "rsbot", "conquer",
          "tibia", "otclient", "otland", "mu online", "muonline",
          "kal online", "flyff", "cabal", "ragnarok", "runescape", "habbo",
          "dofus", "lineage", "aion", "tarkov", "albion", "path of exile",
          "poe ", "metin", "world of warcraft", "minecraft",
          "mmorpg", "mmog", "guild wars", "osrs", "oldschool",
          "joymax", "phbot", "mbot", "edx", "darkemu", "silk"]
MEDIUM = ["bot", "packet", "emulator", "player", "farm", "grinder",
          "autoit", "hack", "cheat", "server emulator", "gameserver",
          "game server", "game", "gaming", "mmo", "npc", "mob", "loot",
          "level", "skill", "quest"]
NEG = ["vpn", "rdp", "citrix", "remote access", "remote desktop", "gateway",
       "html5", "web app", "webapp", "browser-based", "browser based",
       "zero client", "thin client", "vmware", "horizon",
       "apache guacamole", "guacamole", "ssl", "citrix gateway", "paloalto",
       "globalprotect", "pam", "bastion", "selfhosted", "self-hosted"]


def score(text):
    t = text.lower()
    s = 0
    for tok in STRONG:
        if tok in t:
            s += 2
            break
    for tok in MEDIUM:
        if tok in t:
            s += 1
            break
    for tok in NEG:
        if tok in t:
            s -= 3
    return s


def main():
    ap = argparse.ArgumentParser(description="GithubEater sniper filtresi")
    ap.add_argument("--from", dest="src", required=True,
                    help="gh_code_search çıktısı (.jsonl)")
    ap.add_argument("--out-prefix", default=None,
                    help="çıktı kökü (varsayılan: girdi adı)")
    args = ap.parse_args()

    prefix = args.out_prefix or os.path.splitext(args.src)[0]
    recs = [json.loads(l) for l in open(args.src, encoding="utf-8")]
    sniper, noise = [], []
    for r in recs:
        blob = " ".join([r.get("repo", ""), r.get("path", ""),
                         str(r.get("description", "")),
                         str(r.get("language", ""))])
        r["_score"] = score(blob)
        (sniper if r["_score"] >= 1 else noise).append(r)

    sniper.sort(key=lambda r: (-r["_score"], -(r.get("stars") or 0)))

    with open(prefix + "_sniper.txt", "w", encoding="utf-8") as f:
        for r in sniper:
            f.write("https://github.com/%s | %s | [S%d%s] %s\n" % (
                r["repo"], r.get("file_url", ""), r["_score"],
                " ★%d" % r["stars"] if r.get("stars") else "",
                (r.get("description") or "").replace("\n", " ")
                .replace("|", "/")))
    with open(prefix + "_noise.txt", "w", encoding="utf-8") as f:
        for r in noise:
            f.write("https://github.com/%s | %s | %s\n" % (
                r["repo"], r.get("file_url", ""),
                (r.get("description") or "").replace("\n", " ")
                .replace("|", "/")))

    sn_repos = {r["repo"] for r in sniper}
    nz_repos = {r["repo"] for r in noise}
    print("toplam vuruş:  %d" % len(recs))
    print("SNIPER:        %d vuruş / %d repo (güçlü S2+: %d)"
          % (len(sniper), len(sn_repos),
             sum(1 for r in sniper if r["_score"] >= 2)))
    print("noise:         %d vuruş / %d repo"
          % (len(noise), len(nz_repos - sn_repos)))
    print("yazıldı: %s_sniper.txt / %s_noise.txt" % (prefix, prefix))


if __name__ == "__main__":
    main()
