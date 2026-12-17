#!/usr/bin/env python3
"""Part JSONL sinyallerini agregat rapora dönüştürür.
Kullanım: python3 aggregate.py P01
Çıktılar:
  specs/P01_report.json — makine okur tam rapor
  specs/P01_report.md   — insan okur özet
"""
import json, sys, os
from collections import Counter, defaultdict

BASE = os.path.dirname(os.path.abspath(__file__))
SIG = os.path.join(BASE, 'signals')
SPEC = os.path.join(BASE, 'specs')
os.makedirs(SPEC, exist_ok=True)

def agg(part):
    path = os.path.join(SIG, f'{part}.jsonl')
    if not os.path.exists(path):
        print(f'{part}: sinyal dosyası yok'); return None
    repos = []
    seen_fn = set()  # retry duplicate koruması: aynı repo tek kez sayılır
    for line in open(path):
        try:
            r = json.loads(line)
        except json.JSONDecodeError:
            continue
        fn = r.get('fn')
        if fn in seen_fn:
            continue
        seen_fn.add(fn)
        repos.append(r)

    sig_freq = Counter()          # sinyal -> kaç repo
    ver_ladder = defaultdict(Counter)  # packer -> sürüm -> repo sayısı
    newmagic_freq = Counter()     # yeni magic hex -> repo sayısı
    newmagic_repos = defaultdict(set)  # yeni magic hex -> hangi repolar
    newmagic_orig = defaultdict(set)   # yeni magic hex -> non-fork repolar
    cat_signals = defaultdict(Counter)  # kategori -> sinyal frekans
    algo_by_cat = defaultdict(Counter)  # kategori -> algoritma
    total_files = total_lines = 0
    empty = 0
    top_repos = []

    for r in repos:
        total_files += r.get('files', 0)
        total_lines += r.get('lines', 0)
        if r.get('files', 0) == 0: empty += 1
        cat = r.get('code', '?')
        nhits = 0
        for sig, cnt in r.get('hits', {}).items():
            sig_freq[sig] += 1
            cat_signals[cat][sig] += 1
            nhits += cnt
            if sig.startswith('ALGOIMPL:'):
                algo_by_cat[cat][sig.split(':', 1)[1]] += 1
        for pv, cnt in r.get('versions', {}).items():
            p, _, v = pv.partition(':')
            ver_ladder[p][v] += 1
        for hx, cnt in r.get('new_magics', {}).items():
            newmagic_freq[hx] += 1
            newmagic_repos[hx].add(r['fn'])
            if not r.get('fork'):
                newmagic_orig[hx].add(r['fn'])
        top_repos.append((r['fn'], r['code'], r.get('stars', 0), nhits, r.get('files', 0)))
    top_repos.sort(key=lambda x: -x[3])

    report = {
        'part': part, 'repos_scanned': len(repos), 'empty': empty,
        'files_scanned': total_files, 'lines_scanned': total_lines,
        'signal_freq': dict(sig_freq.most_common(400)),
        'version_ladders': {p: dict(vs.most_common(80)) for p, vs in ver_ladder.items()},
        'new_magic_candidates': {hx: {'repos': n, 'orig': len(newmagic_orig[hx]),
                                      'in': sorted(newmagic_repos[hx])[:8]}
                                 for hx, n in newmagic_freq.most_common(300)},
        'category_signals': {c: dict(s.most_common(120)) for c, s in cat_signals.items()},
        'algo_by_category': {c: dict(a.most_common(60)) for c, a in algo_by_cat.items()},
        'top_repos_by_hits': top_repos[:60],
    }
    with open(os.path.join(SPEC, f'{part}_report.json'), 'w') as f:
        json.dump(report, f, ensure_ascii=False, indent=1)

    md = [f'# {part} Sinyal Raporu\n',
          f'- taranan repo: **{len(repos)}** (boş: {empty})',
          f'- taranan dosya: **{total_files:,}** | satır: **{total_lines:,}**\n',
          '## En sık sinyaller\n']
    for sig, n in sig_freq.most_common(40):
        md.append(f'- `{sig}` — {n} repo')
    md.append('\n## Sürüm merdivenleri\n')
    for p, vs in sorted(ver_ladder.items(), key=lambda x: -sum(x[1].values())):
        tops = ', '.join(f'{v}({n})' for v, n in vs.most_common(12))
        md.append(f'- **{p}**: {tops}')
    md.append('\n## Yeni magic adayları (≥3 repo)\n')
    for hx, n in newmagic_freq.most_common(80):
        if n >= 3:
            ex = sorted(newmagic_repos[hx])[:3]
            md.append(f'- `{hx}` — {n} repo ({", ".join(ex)})')
    md.append('\n## Kategori bazlı algoritma uygulamaları\n')
    for c, a in algo_by_cat.items():
        md.append(f'- **{c}**: ' + ', '.join(f'{k}({v})' for k, v in a.most_common(15)))
    with open(os.path.join(SPEC, f'{part}_report.md'), 'w') as f:
        f.write('\n'.join(md) + '\n')
    print(f'{part}: {len(repos)} repo, {total_files:,} dosya, {total_lines:,} satır, '
          f'{len(sig_freq)} farklı sinyal, {len(ver_ladder)} packer sürüm merdiveni')

if __name__ == '__main__':
    for p in sys.argv[1:]:
        agg(p)
