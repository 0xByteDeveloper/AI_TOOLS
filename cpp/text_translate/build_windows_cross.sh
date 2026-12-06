#!/bin/bash
# TEXT_TRANSLATE (C++) — Windows çapraz derlemesi (MinGW, tek dosya exe)
# Gereksinimler: bkz. text_to_voice/build_windows_cross.sh başlığı (aynı MinGW
# xbuild ortamı: statik openssl+curl+zlib).
set -e
cd "$(dirname "$0")"

AITOOLS="${AITOOLS:-}"
if [ -z "$AITOOLS" ]; then
    for c in "$(cd .. && pwd)" "$(cd ../.. && pwd)" /home/z/my-project/AI_TOOLS/cpp; do
        if [ -d "$c/common" ]; then AITOOLS="$c"; break; fi
    done
fi
if [ -z "$AITOOLS" ] || [ ! -d "$AITOOLS/common" ]; then
    echo "HATA: AI_TOOLS C++ çekirdeği bulunamadı (common/)"; exit 1
fi
echo "AI_TOOLS çekirdeği: $AITOOLS"

PREFIX="${PREFIX:-/home/z/my-project/xbuild/prefix}"
XROOT="${XROOT:-/home/z/my-project/xbuild/xroot}"
export PATH="$XROOT/usr/bin:$PATH"
# mingw-w64 basvurucu kitapligi (dpkg -x ile cikarildiysa mutlak yol yok -> -I/-L)
MINGW_INC=""; MINGW_LIB=""
if [ -d "$XROOT/usr/x86_64-w64-mingw32/include" ]; then
    MINGW_INC="-I$XROOT/usr/x86_64-w64-mingw32/include"
    MINGW_LIB="-L$XROOT/usr/x86_64-w64-mingw32/lib"
fi

command -v x86_64-w64-mingw32-g++ >/dev/null || ln -sf "$(dirname $(command -v x86_64-w64-mingw32-g++-posix))/x86_64-w64-mingw32-g++-posix" "$(dirname $(command -v x86_64-w64-mingw32-g++-posix))/x86_64-w64-mingw32-g++" 2>/dev/null || true; command -v x86_64-w64-mingw32-g++ >/dev/null || {
    echo "HATA: x86_64-w64-mingw32-g++ yok (Debian: sudo apt install g++-mingw-w64-x86-64)"; exit 1; }

echo "[1/3] CA demeti (src/ca_bundle.h hazır)..."
[ -f src/ca_bundle.h ] || cp ../text_to_voice/src/ca_bundle.h src/ca_bundle.h

echo "[2/3] Derleniyor (C++17, -O2, TÜM KÜTÜPHANELER STATİK)..."
x86_64-w64-mingw32-g++ -std=c++17 -O2 -Wall -Wextra \
    -Wno-unused-parameter -Wno-misleading-indentation -Wno-unknown-pragmas \
    -I"$AITOOLS" -Isrc -DCURL_STATICLIB \
    -I"$PREFIX/ssl/include" -I"$PREFIX/curl/include" -I"$PREFIX/include" $MINGW_INC \
    -o text_translate.exe text_translate.cpp \
    -L"$PREFIX/ssl/lib" -L"$PREFIX/curl/lib" -L"$PREFIX/lib" $MINGW_LIB \
    -static -lpthread -lcurl -lssl -lcrypto -lz \
    -lws2_32 -lcrypt32 -lgdi32 -liphlpapi -lbcrypt

echo "[3/3] Bitti: text_translate.exe (tek dosya, DLL gerektirmez)"
