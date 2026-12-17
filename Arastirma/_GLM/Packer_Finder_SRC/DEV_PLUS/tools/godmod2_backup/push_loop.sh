#!/bin/bash
# GOD MOD faz-2 — 10 dakikalık otomatik senkron döngüsü (v2)
# pull --rebase -> progress_report (manifest+kod yedeği dahil) -> commit -> push
# push.log 256KB'ı aşarsa otomatik arşivlenir (MCP frame limiti koruması).
R=/home/z/my-project/scripts/REPO_COLLECTION_AI
G=/home/z/my-project/scripts/godmod2
LOG=$G/logs/push.log
mkdir -p "$G/logs"
touch "$LOG"
GH() { git -c credential.helper="store --file=$G/.gitcred" -C "$R" "$@"; }

while true; do
  TS=$(date '+%F %H:%M:%S')
  # log boyut emniyeti
  if [ -f "$LOG" ] && [ "$(stat -c%s "$LOG")" -gt 262144 ]; then
    mv "$LOG" "$LOG.old"; touch "$LOG"
  fi
  # 1) diğer oturumlarla senkron (rebase — ortak repo'da paralel çalışmalar var)
  if ! GH pull --rebase origin main >>"$LOG" 2>&1; then
    echo "$TS pull-rebase gecikmesi — 60s sonra tekrar" >>"$LOG"
    sleep 60; GH pull --rebase origin main >>"$LOG" 2>&1 || true
  fi
  # 2) durum raporu + part raporları + manifest/kod yedeği
  python3 "$G/progress_report.py" >>"$LOG" 2>&1 || true
  # 3) değişiklik varsa commit + push
  N=$(GH status --porcelain | wc -l)
  if [ "$N" -gt 0 ]; then
    D=$(python3 -c "import json;m=json.load(open('$G/manifest.json'));d=sum(1 for r in m if r['status']=='done');print(f'{d}/70864')" 2>/dev/null)
    GH add -A >>"$LOG" 2>&1
    if GH commit -m "faz-2 otomatik durum: $D repo — $(date '+%F %H:%M')" >>"$LOG" 2>&1; then
      if GH push origin HEAD:main >>"$LOG" 2>&1; then
        echo "$TS PUSH OK: $(GH log --oneline -1)" >>"$LOG"
      else
        GH pull --rebase origin main >>"$LOG" 2>&1
        GH push origin HEAD:main >>"$LOG" 2>&1 \
          && echo "$TS PUSH OK (2. deneme)" >>"$LOG" \
          || echo "$TS PUSH BAŞARISIZ — sonraki tur" >>"$LOG"
      fi
    fi
  else
    echo "$TS değişiklik yok — push atlandı" >>"$LOG"
  fi
  sleep 600
done
