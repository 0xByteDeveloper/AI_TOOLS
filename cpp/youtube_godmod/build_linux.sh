#!/bin/bash
# GODMOD ENGINE (C++) — Linux derlemesi
set -e
cd "$(dirname "$0")"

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
    -I"$AITOOLS" -I. \
    -o youtube_godmod youtube_godmod.cpp \
    -lpthread -lssl -lcrypto -lz $(test -e /usr/lib/x86_64-linux-gnu/libcurl.so.4 && echo -l:libcurl.so.4 || echo -lcurl)

echo "[2/2] Bitti: youtube_godmod"
echo "Doğrulama:  ./youtube_godmod selftest   (17/17 beklenir)"
