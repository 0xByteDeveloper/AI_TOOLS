#!/bin/bash
# GOD MOD faz-2 süreklilik koşucusu: part'ları sırayla işler.
# Kullanım: nohup bash runner.sh > logs/runner.log 2>&1 &
cd "$(dirname "$0")"
PARTS="P01 P02 P03 P04 P05 P06 P07 P08 P09 P10 P11 P12 P13 P14 P15 P16 P17"
for P in $PARTS; do
  # part tamamen bitti mi? (pending kalmadıysa atla)
  LEFT=$(python3 -c "
import json
m=json.load(open('manifest.json'))
print(sum(1 for r in m if r['part']=='$P' and r['status']=='pending'))
")
  if [ "$LEFT" = "0" ]; then
    echo "$(date '+%H:%M:%S') [$P] zaten tamam, atlanıyor" >> logs/runner.log
    continue
  fi
  echo "$(date '+%H:%M:%S') [$P] BAŞLIYOR ($LEFT repo pending)" >> logs/runner.log
  python3 godmod_pipeline.py --part "$P" --wave 150 >> "logs/part_$P.log" 2>&1
  echo "$(date '+%H:%M:%S') [$P] BİTTİ" >> logs/runner.log
  df -h / | tail -1 >> logs/runner.log
done
echo "$(date '+%H:%M:%S') TÜM PARTLAR BİTTİ" >> logs/runner.log
