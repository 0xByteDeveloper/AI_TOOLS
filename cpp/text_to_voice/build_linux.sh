#!/usr/bin/env bash
# ============================================================
#  TEXT_TO_VOICE v1.0.0 — Linux derleme (AI_TOOLS çekirdeğiyle)
#  Gereksinim: g++ (C++17), OpenSSL + libcurl başlıkları, zlib
#    Debian/Ubuntu: sudo apt install g++ libssl-dev libcurl4-openssl-dev zlib1g-dev
# ============================================================
set -e
cd "$(dirname "$0")"

# Ortak AI_TOOLS C++ çekirdeği (common/httpx.hpp + json.hpp + util.hpp + args.hpp)
AITOOLS="${AITOOLS:-}"
if [ -z "$AITOOLS" ]; then
    for c in "$(cd .. && pwd)" "$(cd ../.. && pwd)" /home/z/my-project/AI_TOOLS/cpp; do
        if [ -d "$c/common" ]; then AITOOLS="$c"; break; fi
    done
fi
if [ -z "$AITOOLS" ] || [ ! -d "$AITOOLS/common" ]; then
    echo "HATA: AI_TOOLS C++ çekirdeği bulunamadı (common/). AITOOLS=/yol ile verin"
    exit 1
fi
echo "AI_TOOLS çekirdeği: $AITOOLS"

echo "[1/2] Derleniyor (C++17, -O2)..."
g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation \
    -I"$AITOOLS" -Isrc \
    -o text_to_voice text_to_voice.cpp \
    -pthread -l:libcurl.so.4 -lssl -lcrypto -lz 2>/dev/null || \
g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation \
    -I"$AITOOLS" -Isrc \
    -o text_to_voice text_to_voice.cpp \
    -pthread -lcurl -lssl -lcrypto -lz

echo "[2/2] Bitti: text_to_voice"
echo 'Deneme:  ./text_to_voice "Merhaba dünya"          # edge / tr-TR-AhmetNeural'
echo '         ./text_to_voice --list-engines'
