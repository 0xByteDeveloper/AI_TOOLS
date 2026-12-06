#!/usr/bin/env bash
# ============================================================
#  TEXT_TO_VOICE v1.0.0 — Linux → Windows ÇAPRAZ DERLEME
#  (text_to_voice.exe üretir: tek dosya, hiçbir DLL gerektirmez)
#
#  Bu betik, dağıtılan text_to_voice.exe'nin birebir üretimidir.
#  Toolchain: x86_64-w64-mingw32-g++ (Debian: g++-mingw-w64-x86-64)
#  Kütüphaneler (statik): OpenSSL + libcurl + zlib
#
#  Kullanım:
#    ./build_windows_cross.sh                     # normal derleme
#    PREFIX=/yol/xbuild ./build_windows_cross.sh # hazır kütüphane öneki
#
#  Kütüphaneleri sıfırdan kurmak için (Debian/Ubuntu, root):
#    sudo apt install g++-mingw-w64-x86-64
#    # zlib:
#    cd zlib-1.3.1 && CC=x86_64-w64-mingw32-gcc make -f win32/Makefile.gcc libz.a
#    # openssl:
#    cd openssl-3.5.10 && ./Configure mingw64 --cross-compile-prefix=x86_64-w64-mingw32- \
#        --prefix=$PREFIX/ssl --libdir=lib no-shared no-tests no-docs no-asm && make -j2 && make install_sw
#    # curl:
#    cd curl-8.16.0 && LIBS="-lcrypt32" ./configure --host=x86_64-w64-mingw32 \
#        --prefix=$PREFIX/curl --with-openssl=$PREFIX/ssl --with-zlib=$PREFIX \
#        --disable-shared --enable-static --without-libpsl --without-libidn2 \
#        --without-brotli --without-zstd --without-nghttp2 --disable-ldap \
#        --without-ca-bundle --without-ca-path && make -j2 && make install
# ============================================================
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

PREFIX="${PREFIX:-/home/z/my-project/xbuild/prefix}"
export PATH="/home/z/my-project/xbuild/xroot/usr/bin:$PATH"

command -v x86_64-w64-mingw32-g++ >/dev/null || {
    echo "HATA: x86_64-w64-mingw32-g++ yok (Debian: sudo apt install g++-mingw-w64-x86-64)"; exit 1; }

echo "[1/3] CA demeti gömülüyor (Windows sertifika doğrulaması)..."
python3 tools/embed_ca.py 2>/dev/null || echo "  hazır src/ca_bundle.h kullanılıyor"

echo "[2/3] Derleniyor (C++17, -O2, TÜM KÜTÜPHANELER STATİK)..."
x86_64-w64-mingw32-g++ -std=c++17 -O2 -Wall -Wextra \
    -Wno-unused-parameter -Wno-misleading-indentation -Wno-unknown-pragmas \
    -I"$AITOOLS" -Isrc -DCURL_STATICLIB \
    -I"$PREFIX/ssl/include" -I"$PREFIX/curl/include" -I"$PREFIX/include" \
    -o text_to_voice.exe text_to_voice.cpp \
    -L"$PREFIX/ssl/lib" -L"$PREFIX/curl/lib" -L"$PREFIX/lib" \
    -static -lpthread -lcurl -lssl -lcrypto -lz \
    -lws2_32 -lcrypt32 -lgdi32 -liphlpapi -lbcrypt

echo "[3/3] Bitti: text_to_voice.exe (tek dosya, DLL gerektirmez)"
echo 'Deneme:  text_to_voice.exe "Merhaba dünya"'
echo '         text_to_voice.exe --list-engines'
