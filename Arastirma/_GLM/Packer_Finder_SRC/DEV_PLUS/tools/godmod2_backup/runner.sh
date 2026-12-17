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

# ---- FAZ-2 FINAL RETRY TURU (append v2): kalıcı olmayan statüler + yeniden aggregate ----
echo "$(date '+%H:%M:%S') FINAL RETRY TURU başlıyor" >> logs/runner.log
for P in $PARTS; do
  LEFT=$(python3 -c "
import json
m=json.load(open('manifest.json'))
print(sum(1 for r in m if r['part']=='$P' and r['status'] in ('pending','failed_scan','fail_tar','fail_dl')))
" 2>/dev/null)
  if [ -n "$LEFT" ] && [ "$LEFT" -gt 0 ]; then
    echo "$(date '+%H:%M:%S') [$P] RETRY ($LEFT repo)" >> logs/runner.log
    python3 godmod_pipeline.py --part "$P" --wave 75 >> "logs/part_$P.log" 2>&1
    echo "$(date '+%H:%M:%S') [$P] retry bitti — yeniden aggregate+derleme" >> logs/runner.log
    python3 aggregate.py "$P" >> "logs/part_$P.log" 2>&1
    python3 generate_sweep.py >> "logs/part_$P.log" 2>&1
  fi
done
if make -C ../REPO_COLLECTION_AI/UnpackerList/DEV_PLUS thanos thanos_up >> logs/runner.log 2>&1; then
  echo "$(date '+%H:%M:%S') RETRY-TUR derleme TAMAM" >> logs/runner.log
else
  echo "$(date '+%H:%M:%S') RETRY-TUR DERLEME HATASI" >> logs/runner.log
fi
echo "$(date '+%H:%M:%S') FAZ-2 TAMAMI (retry dahil)" >> logs/runner.log
