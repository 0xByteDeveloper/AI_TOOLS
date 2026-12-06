#!/bin/bash
# GODMOD ENGINE (C++) — Windows çapraz derleme (MinGW-w64, statik, DLL'siz tek exe)
# Kütüphaneler: userpanel'inkiyle aynı PREFIX (OpenSSL + libcurl + zlib statik)
set -e
cd "$(dirname "$0")"

AITOOLS="${AITOOLS:-}"
if [ -z "$AITOOLS" ]; then
    for c in "$(cd .. && pwd)" "$(cd ../.. && pwd)" /home/z/my-project/AI_TOOLS/cpp; do
        if [ -d "$c/common" ]; then AITOOLS="$c"; break; fi
    done
fi
[ -d "$AITOOLS/common" ] || { echo "HATA: common/ bulunamadı (AITOOLS=/yol)"; exit 1; }
echo "AI_TOOLS çekirdeği: $AITOOLS"

PREFIX="${PREFIX:-/home/z/my-project/xbuild/prefix}"
export PATH="/home/z/my-project/xbuild/xroot/usr/bin:$PATH"
# v1.1.0: sistem mingw yoksa yerel paket (xbuild/tc) — root gerekmez
TC="/home/z/my-project/xbuild/tc"
if ! command -v x86_64-w64-mingw32-g++ >/dev/null; then
    if [ -x "$TC/usr/bin/x86_64-w64-mingw32-g++-posix" ]; then
        export PATH="$TC/usr/bin:$PATH"
        export GCC_EXEC_PREFIX="$TC/usr/lib/gcc/"
        MGW="$TC/usr/bin/x86_64-w64-mingw32-g++-posix -B$TC/usr/x86_64-w64-mingw32/lib/"
    else
        echo "HATA: x86_64-w64-mingw32-g++ yok"; exit 1
    fi
else
    MGW="x86_64-w64-mingw32-g++"
fi

echo "[1/2] Windows PE derleniyor (statik)..."
$MGW -std=c++17 -O2 -Wall \
    -isystem "/home/z/my-project/xbuild/xroot/usr/share/mingw-w64/include" \
    -I"$AITOOLS" -DCURL_STATICLIB \
    -I"$PREFIX/ssl/include" -I"$PREFIX/curl/include" -I"$PREFIX/include" \
    -o youtube_godmod.exe youtube_godmod.cpp \
    -L"$PREFIX/ssl/lib" -L"$PREFIX/curl/lib" -L"$PREFIX/lib" \
    -static -lpthread -lcurl -lssl -lcrypto -lz \
    -lws2_32 -lcrypt32 -lgdi32 -liphlpapi -lbcrypt

echo "[2/2] Bitti: youtube_godmod.exe (tek dosya, DLL gerektirmez)"
echo "Doğrulama (wine ile):  wine youtube_godmod.exe selftest"
