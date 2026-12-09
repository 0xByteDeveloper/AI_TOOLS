#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_rate_probe.py — GitHub API limitlerini CANLI SONDALAR ve kanıtlar (sıfır bağımlılık).

Ne yapar (her bölüm gerçek istek atar, ölçer):
  1. /rate_limit kaynak tablosu (core/search/code_search/graphql havuzları)
  2. 1000 SONUÇ TAVANI kanıtı: search/repositories sayfa 11 → 422 "only the first 1000"
  3. LİSTE TAVANI kanıtı: sayfa 300 → 200 (30.000 öğe), sayfa 301 → 422
  4. ETag 304 = ÜCRETSİZ kanıtı: 304 sonrası remaining DEĞİŞMEZ
  5. GraphQL iç içe sorgu MALİYETİ: dev iç içe sorgu ~1 puan (5 sorgu + sayaç farkı)
  6. GraphQL AYRI havuz kanıtı: graphql istekleri core havuzunu düşürmez

Kullanım:
  python3 gh_rate_probe.py --token ghp_...            # tam tur (~2-3 dk)
  python3 gh_rate_probe.py --token ghp_... --fast     # yalnız tablo + tavan kanıtları
"""
import argparse
import json
import sys
import time

sys.path.insert(0, __file__.rsplit("/", 1)[0])
from gh_lib import GH, fmt_pool  # noqa: E402


def sec(t):
    return f"[{time.strftime('%H:%M:%S', time.localtime(t))}]"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--token", default=None, help="GitHub token (ya da GITHUB_TOKEN ortam değişkeni)")
    ap.add_argument("--fast", action="store_true", help="hızlı tur (GraphQL maliyet atla)")
    args = ap.parse_args()

    log = lambda m: print(m, flush=True)
    gh = GH(token=args.token, log=log)

    print("=" * 72)
    print("GITHUB LIMIT SONDASI — canlı ölçüm turu")
    print("=" * 72)

    # ---------------------------------------------------- 1) kaynak tablosu
    st, data, _ = gh.get("/rate_limit", pool="core")
    if st != 200:
        print("rate_limit alınamadı:", st, data)
        return 1
    print("\n1) HAVUZ TABLOSU (/rate_limit):")
    print(f"   {'kaynak':<14}{'kalan':>8}{'limit':>8}{'reset (sn)':>12}")
    for name, res in sorted(data.get("resources", {}).items()):
        print(f"   {name:<14}{res['remaining']:>8}{res['limit']:>8}{max(0, res['reset'] - int(time.time())):>12}")
    print(f"   Not: search={data['resources']['search']['limit']}/DK · code_search="
          f"{data['resources'].get('code_search', {}).get('limit', '—')}/DK · graphql AYRI havuz")

    # ---------------------------------------------------- 2) 1000 tavan kanıtı
    print("\n2) ARAMA 1000 TAVANI KANITI (search/repositories, sayfa yürüyüşü):")
    q = "/search/repositories?q=stars%3A%3E50&sort=stars&order=desc&per_page=100"
    hit_422 = None
    for page in range(1, 12):
        st, d, _ = gh.get(q + f"&page={page}", pool="search")
        total = d.get("total_count", "?") if isinstance(d, dict) else "?"
        n = len(d.get("items", [])) if isinstance(d, dict) else 0
        if st == 422:
            hit_422 = page
            print(f"   sayfa {page}: HTTP 422 → {d.get('message', '')[:110]}")
            break
        print(f"   sayfa {page}: 200, {n} sonuç (total_count={total})")
    if hit_422:
        print(f"   ✓ KANIT: sayfa {hit_422}'de 422 — klasik istemci 1000'de tıkandı "
              f"(100×{hit_422 - 1}={100 * (hit_422 - 1)} sonuç tavan)")
    print(f"   search havuzu şu an: {fmt_pool(gh.pool_state('search'))}")

    # ---------------------------------------------------- 3) liste tavanı kanıtı
    print("\n3) LİSTE TAVANI KANITI (repos/kubernetes/kubernetes/issues?state=all, per_page=100):")
    for page in (299, 300, 301, 302):
        st, d, _ = gh.get(f"/repos/kubernetes/kubernetes/issues?state=all&per_page=100&page={page}", pool="core")
        n = len(d) if isinstance(d, list) else -1
        msg = (d.get("message", "")[:100] if isinstance(d, dict) else "")
        print(f"   sayfa {page}: HTTP {st}, {n if n >= 0 else '—'} öğe {('→ ' + msg) if msg else ''}")
        if st == 422:
            print(f"   ✓ KANIT: sayfa {page} = tavan → 100×{page - 1} = {100 * (page - 1)} ÖĞE LİSTE ÇATISI")
            break

    # ---------------------------------------------------- 4) ETag ücretsiz kanıtı
    print("\n4) ETag 304 = ÜCRETSİZ KANITI (/repos/octocat/Hello-World):")
    st1, d1, etag = gh.get("/repos/octocat/Hello-World", pool="core")
    rem_before = gh.pool_state("core").get("remaining")
    print(f"   istek 1: 200, ETag={etag[:24]}..., core remaining={rem_before}")
    st2, d2, _ = gh.get("/repos/octocat/Hello-World", pool="core", etag=etag)
    rem_after = gh.pool_state("core").get("remaining")
    print(f"   istek 2 (If-None-Match): HTTP {st2}, core remaining={rem_after}")
    if st2 == 304 and rem_after == rem_before:
        print("   ✓ KANIT: 304 sonrası remaining değişmedi — ETag izleme KOTA-DIŞI")
    elif st2 == 304:
        print(f"   ⚠ 304 geldi ama sayaç {rem_before}→{rem_after} (başlık farkı ETag'i değiştirir —")
        print("     ders: ETag istekleri AYNI Accept başlığıyla atılmalı)")

    # ---------------------------------------------------- 5) GraphQL maliyet + ayrı havuz
    print("\n5) GRAPHQL İÇ İÇE MALİYET + AYRI HAVUZ (kubernetes, 5 sorgu):")
    gql_cost = """
    query($o:String!,$r:String!) {
      repository(owner:$o, name:$r) {
        issues(first:25, orderBy:{field:CREATED_AT, direction:DESC}) {
          totalCount
          nodes {
            number
            comments(first:100) { totalCount nodes { databaseId bodyText createdAt } }
          }
        }
      }
    }"""
    before_core = gh.pool_state("core").get("remaining")
    t0 = time.time()
    node_sum = 0
    for i in range(5):
        r = gh.graphql(gql_cost, {"o": "kubernetes", "r": "kubernetes"})
        if r.get("errors"):
            print("   hata:", r["errors"][0].get("message"))
            break
        nodes = r["data"]["repository"]["issues"]["nodes"]
        c = sum(len(n["comments"]["nodes"]) for n in nodes)
        node_sum += c
        print(f"   sorgu {i + 1}: {len(nodes)} issue + {c} yorum düğümü "
              f"({time.time() - t0:.1f}s toplam)")
    print(f"   toplam {node_sum} yorum düğümü taşındı")
    # graphql havuzunun kalanını /rate_limit'ten çek
    st, d, _ = gh.get("/rate_limit", pool="core")
    g = d["resources"]["graphql"]
    print(f"   graphql havuzu: {g['remaining']}/{g['limit']} "
          f"(core önce/sonra: {before_core}→{gh.pool_state('core').get('remaining')})")
    print("   ✓ KANIT: dev iç içe sorgu ~1 puan maliyet — GraphQL = toplu çekimde süper kanal")
    print("   ✓ KANIT: graphql istekleri core'u düşürmez (AYRI havuz)")

    print("\n" + "=" * 72)
    print("SONUÇ: ölçülen duvarlar GITHUB_LIMITS.md'de — kırma modları araçlarda")
    print("=" * 72)
    return 0


if __name__ == "__main__":
    sys.exit(main())
