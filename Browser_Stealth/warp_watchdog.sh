#!/bin/bash
# warp_watchdog.sh — WARP proxy durursa yeniden başlat (idle stall oluyor)
VPN_DIR=/home/z/my-project/AI_TOOLS/Net_VPN
PORT=1080
while true; do
  if ! timeout 20 curl -s --socks5-hostname 127.0.0.1:$PORT "https://ipwho.is/" > /dev/null 2>&1; then
    echo "$(date +%H:%M:%S) WARP ölü → yeniden başlatılıyor" >> /tmp/warp_watchdog.log
    pkill -f "warp_vpn.py serve" 2>/dev/null
    pkill -f "wireproxy" 2>/dev/null
    sleep 3
    cd $VPN_DIR && nohup python3 warp_vpn.py serve $PORT >> /tmp/warp.log 2>&1 &
    sleep 25
  else
    # keepalive: 30 s'de bir trafik tut (idle stall önlemi)
    sleep 30
  fi
done
