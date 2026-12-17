#!/usr/bin/env python3
"""faz-2 durum raporu üretir + part raporlarını repo'ya kopyalar + PROGRESS yazar.
push_loop.sh her 10 dakikada bir çağırır. Sandbox-kaybına karşı manifest ve pipeline
kodunu da DEV_PLUS/tools/godmod2_backup/ altına kopyalar (repo = yedek)."""
import json, os, shutil, subprocess
from datetime import datetime

BASE = os.path.dirname(os.path.abspath(__file__))
M = os.path.join(BASE, 'manifest.json')
SPEC = os.path.join(BASE, 'specs')
SIG = os.path.join(BASE, 'signals')
LOGS = os.path.join(BASE, 'logs')
DEVPLUS = os.path.normpath(os.path.join(BASE, '..', 'REPO_COLLECTION_AI', 'UnpackerList', 'DEV_PLUS'))
FAZ2DIR = os.path.join(DEVPLUS, 'docs', 'faz2')
PROGRESS = os.path.join(FAZ2DIR, 'FAZ2_PROGRESS.md')
BKDIR = os.path.join(DEVPLUS, 'tools', 'godmod2_backup')
os.makedirs(FAZ2DIR, exist_ok=True)
os.makedirs(BKDIR, exist_ok=True)

PARTS = ['P%02d' % i for i in range(1, 18)]
PART_NAMES = {
    'P01': 'VMP+THM+ENG+A3X+DET', 'P02': 'CFX+EAZ+NTR+SMA', 'P03': 'D4-A',
    'P04': 'D4-B', 'P05': 'D4-C', 'P06': 'UPX+KPE', 'P07': 'EMU',
    'P08': 'DRX-A', 'P09': 'DRX-B', 'P10': 'PYC+ASR', 'P11': 'JS+JVM',
    'P12': 'KUR', 'P13': 'WXA-A', 'P14': 'WXA-B', 'P15': 'WXA-C',
    'P16': 'IOT+DEV+OYN', 'P17': 'SRB',
}

def main():
    m = json.load(open(M))
    rows = []
    total_done = total_pending = 0
    for p in PARTS:
        pend = sum(1 for r in m if r['part'] == p and r['status'] == 'pending')
        done = sum(1 for r in m if r['part'] == p and r['status'] == 'done')
        other = sum(1 for r in m if r['part'] == p and r['status'] not in ('pending', 'done'))
        total_done += done; total_pending += pend
        doneflag = os.path.exists(os.path.join(SPEC, f'.done_{p}'))
        lines = ''
        rp = os.path.join(SPEC, f'{p}_report.json')
        if os.path.exists(rp):
            try:
                rj = json.load(open(rp))
                lines = f"{rj.get('total_lines', 0):,} satır"
            except Exception:
                pass
        st = '✅ entegre' if doneflag else ('🔄 koşuyor' if pend else ('⏳ sırada' if done == 0 else 'beklemede'))
        rows.append((p, PART_NAMES.get(p, ''), done, pend, other, lines, st))

    def tail(f, n=3):
        try:
            return [l.rstrip() for l in open(os.path.join(LOGS, f))][-n:]
        except Exception:
            return []

    # part raporlarını repo'ya kopyala
    copied = []
    for p in PARTS:
        src = os.path.join(SPEC, f'{p}_report.md')
        if os.path.exists(src):
            dst = os.path.join(FAZ2DIR, f'{p}_report.md')
            if not os.path.exists(dst) or os.path.getmtime(src) > os.path.getmtime(dst):
                shutil.copy2(src, dst); copied.append(p)

    # SANDBOX-KAYBI YEDEĞİ: manifest + pipeline kodu + runner/watcher/push_loop -> repo
    for f in ('manifest.json', 'godmod_pipeline.py', 'godmod_scanner.py', 'aggregate.py',
              'generate_sweep.py', 'build_manifest.py', 'runner.sh', 'watcher.sh',
              'push_loop.sh', 'progress_report.py'):
        src = os.path.join(BASE, f)
        if os.path.exists(src):
            dst = os.path.join(BKDIR, f)
            if not os.path.exists(dst) or os.path.getmtime(src) > os.path.getmtime(dst):
                shutil.copy2(src, dst)

    sweep_inc = os.path.join(DEVPLUS, 'src', 'up_gm_sweep.inc')
    sweep_sz = os.path.getsize(sweep_inc) if os.path.exists(sweep_inc) else 0

    pct = 100.0 * total_done / max(1, len(m))
    head = [
        '# GOD MOD SSS TIER — FAZ 2 (70.864 repo) CANLI DURUM',
        '',
        f'> Son güncelleme: {datetime.now().strftime("%Y-%m-%d %H:%M:%S")} (otomatik — her 10 dk)',
        '',
        "> **23:15 sandbox recycle**: P03 bugunku kosusu geri alindi — pipeline kodu v2 (inode-adaptif dalga + retry) yeniden kuruldu ve `tools/godmod2_backup/` altinda repo uzerine yedeklendi. Bundan sonra recycle olsa bile GitHub uzerinden tek komutla geri donulur.",
        '',
        f'- **Taranan repo:** {total_done:,} / {len(m):,} (%{pct:.1f})',
        f'- **Bekleyen:** {total_pending:,}',
        f'- **Entegre part:** {sum(1 for r in rows if r[6] == "✅ entegre")} / 17',
        f'- **Sweep tablosu:** {sweep_sz:,} bayt (up_gm_sweep.inc)',
        '',
        '| Part | Kategori | done | pending | diğer | satır | durum |',
        '|---|---|---|---|---|---|---|',
    ]
    for p, nm, d, pend, o, ln, st in rows:
        head.append(f'| {p} | {nm} | {d} | {pend} | {o} | {ln or "—"} | {st} |')

    head += ['', '## Son pipeline olayları', '']
    for l in tail('runner.log', 6):
        head.append(f'- `{l}`')
    for p in PARTS:
        for l in tail(f'part_{p}.log', 2):
            head.append(f'- `{l}`')
    head += ['', '## Push döngüsü', '']
    for l in tail('push.log', 5):
        head.append(f'- `{l}`')
    head += ['', '---', '_Bu dosya otomatik üretilir; kill etmeyin._']

    with open(PROGRESS, 'w') as f:
        f.write('\n'.join(head) + '\n')
    print(f"PROGRESS yazıldı: {total_done:,}/{len(m):,} (%{pct:.1f}) | raporlar: {copied}")

if __name__ == '__main__':
    main()
