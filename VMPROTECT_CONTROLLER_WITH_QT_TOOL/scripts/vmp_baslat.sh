#!/bin/bash
# vmp_baslat.sh — VMP'i taze surec olarak baslat (giris exe argv ile), PID dondur.
source /home/z/my-project/scripts/vmp_env2.sh
pkill -f 'VMProtect.exe' 2>/dev/null; sleep 0.5
pkill -f 'wineserver64' 2>/dev/null; sleep 0.5
cd "$WINEPREFIX/drive_c/work/VMP" || exit 1
# eski ciktiyi sil (temiz derleme)
rm -f "$WINEPREFIX/drive_c/work/KonsolHelloworld_x64.vmp.exe"
( DISPLAY=:95 nohup $WINE64 VMProtect.exe 'C:\work\KonsolHelloworld_x64.exe' > /home/z/my-project/vmprotect/vmp_run_yeni.log 2>&1 & ) 
for i in $(seq 1 20); do
  sleep 1
  PID=$(ps -eo pid,comm | awk '$2 ~ /^VMProtect/ {print $1}' | head -1)
  [ -n "$PID" ] && break
done
echo "PID=$PID"
sleep 6
DISPLAY=:95 /home/z/my-project/scripts/xwinlist 2>/dev/null | grep -a MAP
