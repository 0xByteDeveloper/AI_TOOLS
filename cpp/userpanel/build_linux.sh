#!/usr/bin/env bash
# ============================================================
#  YouTube Panel v1.2.3 — Linux derleme  (AI_TOOLS çekirdeğiyle)
#  Gereksinim: g++ (C++17), OpenSSL + libcurl başlıkları,
#              python3 (asset gömme)
#    Debian/Ubuntu: sudo apt install g++ libssl-dev libcurl4-openssl-dev
# ============================================================
set -e
cd "$(dirname "$0")"

# Ortak AI_TOOLS C++ çekirdeği (common/httpx.hpp, YouTube_Video/, YouTube_Transcript/)
# — panel bunları yt_wrap_*.cpp içinden include eder. Ağaç taşınırsa AITOOLS=/yol
# ile açıkça verilebilir; yoksa üst klasörler (AI_TOOLS/cpp/userpanel yerleşimi)
# ve bilinen sandbox yolu denenir.
AITOOLS="${AITOOLS:-}"
if [ -z "$AITOOLS" ]; then
    for c in "$(cd .. && pwd)" "$(cd ../.. && pwd)" /home/z/my-project/AI_TOOLS/cpp; do
        if [ -d "$c/YouTube_Video" ] && [ -d "$c/common" ]; then AITOOLS="$c"; break; fi
    done
fi
if [ -z "$AITOOLS" ] || [ ! -d "$AITOOLS/YouTube_Video" ]; then
    echo "HATA: AI_TOOLS C++ çekirdeği bulunamadı (YouTube_Video/ + common/). AITOOLS=/yol ile verin"
    exit 1
fi
echo "AI_TOOLS çekirdeği: $AITOOLS"

if command -v python3 >/dev/null 2>&1; then
    echo "[1/3] HTML varlıkları gömülüyor (html/ -> src/assets.h)..."
    python3 tools/embed_assets.py
elif [ -f src/assets.h ]; then
    echo "[1/3] python3 yok — hazır src/assets.h kullanılıyor"
else
    echo "HATA: python3 yok ve src/assets.h de yok (önce python3 kurun)"
    exit 1
fi

echo "[2/3] Derleniyor (C++17, -O2)..."
g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation \
    -I"$AITOOLS" \
    -o youtube_panel \
    src/main.cpp src/yt_search.cpp src/yt_comments.cpp src/yt_channel.cpp \
    src/yt_download.cpp src/yt_wrap_transcript.cpp src/yt_wrap_data.cpp \
    src/yt_wrap_likes.cpp src/yt_tts.cpp src/yt_net.cpp src/yt_bench.cpp src/yt_godmod.cpp src/yt_tags.cpp src/yt_ai.cpp \
    -lpthread -l:libcurl.so.4 -lssl -lcrypto -lz

echo "[3/3] Bitti: youtube_panel"
echo "Çalıştırma:  ./youtube_panel   →  http://127.0.0.1:8765/"
echo "             (port doluysa boş olana geçer; --port N ile zorla)"
