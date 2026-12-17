#!/bin/bash
# SÜREKLİ DEEP süpürme koşucusu — 4 parça (shard) paralel, dalga dalga.
# Durdurmak için: touch /home/z/my-project/scripts/sss_tier/harvest/STOP
# Kalıcı arka planda: nohup bash run_forever.sh >> runner.log 2>&1 &
cd /home/z/my-project/scripts/sss_tier/harvest || exit 1
WS=${1:-480}     # dalga süresi (sn)
WK=${2:-10}      # parça başına işçi
SHARDS=${3:-4}

if [ -f STOP ]; then echo "$(date '+%F %T') STOP dosyası var, çıkılıyor"; exit 0; fi

while [ ! -f STOP ]; do
  echo "=== DALGA BAŞI $(date '+%F %T') ===" >> runner.log
  PIDS=()
  for S in $(seq 0 $((SHARDS-1))); do
    SWEEP_SHARD=$S SWEEP_SHARDS=$SHARDS timeout $((WS+170)) \
      python3 pipeline.py --max-seconds $WS --workers $WK 2>&1 \
      | sed "s/^/[S$S] /" >> runner.log &
    PIDS+=($!)
  done
  for P in "${PIDS[@]}"; do wait "$P"; done
  # durum YEDEKLE (dönüşümlü 3 kopya) — felaket sigortası
  BK="state_backup_$(date +%H%M)"
  mkdir -p "$BK" && cp state*.jsonl rescan.list "$BK"/ 2>/dev/null
  ls -d state_backup_* 2>/dev/null | head -n -3 | xargs -r rm -rf
  # kısa durum raporu
  python3 - <<'EOF' >> runner.log 2>&1
import json, glob
from collections import Counter
done = {}; st = Counter(); sg = sgn = by = 0
for sf in glob.glob("state*.jsonl"):
    for line in open(sf, encoding="utf-8"):
        try:
            j = json.loads(line); done[j["repo"]] = j; st[j["st"]] += 1
            sg += j.get("sg",0); sgn += j.get("sgn",0); by += j.get("z",0)
        except Exception: pass
total = 70866
ok_like = st["ok"] + st["toobig_scan"]
print(f"DURUM {len(done)}/{total} (%.1f%%) tam-taranan={ok_like} ham-sinyal={sg} benzersiz={sgn} GB={by/1e9:.1f} {dict(st)}" % (100*len(done)/total))
EOF
  sleep 3
done
echo "$(date '+%F %T') run_forever döngüden çıktı" >> runner.log
