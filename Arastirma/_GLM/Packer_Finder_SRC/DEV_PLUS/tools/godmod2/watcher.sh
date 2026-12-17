#!/bin/bash
# faz-2 watcher v2: part bittiğinde aggregate + generate + derleme + retry kancası.
cd "$(dirname "$0")" || exit 1
WLOG=/home/z/my-project/scripts/godmod2/logs/watcher.log
while true; do
  for i in $(seq -w 1 17); do
    P="P$i"
    L="logs/part_$P.log"
    if [ -f "$L" ] && grep -q "BİTTİ" "$L" 2>/dev/null && [ ! -f "specs/.done_$P" ]; then
      echo "$(date '+%H:%M:%S') [$P] bitti — aggregate+generate" >> "$WLOG"
      python3 aggregate.py "$P" >> "$WLOG" 2>&1
      python3 generate_sweep.py >> "$WLOG" 2>&1
      echo "$(date '+%H:%M:%S') [$P] derleme başlıyor" >> "$WLOG"
      if make -C ../REPO_COLLECTION_AI/UnpackerList/DEV_PLUS thanos thanos_up >> "$WLOG" 2>&1; then
        touch "specs/.done_$P"
        echo "$(date '+%H:%M:%S') [$P] entegrasyon+derleme TAMAM" >> "$WLOG"
      else
        echo "$(date '+%H:%M:%S') [$P] DERLEME HATASI" >> "$WLOG"
      fi
    fi
  done
  # disk emniyeti
  FREE=$(df --output=avail -B1G / | tail -1 | tr -d ' ')
  if [ "$FREE" -lt 1 ]; then
    rm -rf extracted/* downloads/* 2>/dev/null
    echo "$(date '+%H:%M:%S') DİSK DÜŞÜK — temizlendi" >> "$WLOG"
  fi
  sleep 60
done
