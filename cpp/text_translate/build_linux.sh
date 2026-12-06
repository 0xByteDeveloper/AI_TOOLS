#!/bin/bash
# TEXT_TRANSLATE (C++) — Linux derlemesi
set -e
cd "$(dirname "$0")"

# Ortak AI_TOOLS C++ çekirdeği (common/)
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
    -o text_translate text_translate.cpp \
    -pthread -lssl -lcrypto -lz 2>/dev/null || \
g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation \
    -I"$AITOOLS" -Isrc \
    -o text_translate text_translate.cpp \
    -pthread -lcurl -lssl -lcrypto -lz

echo "[2/2] Bitti: text_translate"
echo 'Deneme:  ./text_translate "Merhaba dünya" --to en'
echo '         ./text_translate --list-engines'
