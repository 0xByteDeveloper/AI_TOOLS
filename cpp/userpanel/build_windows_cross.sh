#!/usr/bin/env bash
# ============================================================
#  YouTube Panel v1.2.3 — Linux → Windows ÇAPRAZ DERLEME
#  (youtube_panel.exe üretir: tek dosya, hiçbir DLL gerektirmez)
#
#  Bu betik, dağıtılan youtube_panel.exe'nin birebir üretimidir.
#  Toolchain: x86_64-w64-mingw32-g++ (Debian: g++-mingw-w64-x86-64)
#  Kütüphaneler (statik): OpenSSL 3.5.10 + libcurl 8.16.0 + zlib 1.3.1
#
#  Kullanım:
#    ./build_windows_cross.sh                 # normal derleme
#    PREFIX=/yol/xbuild ./build_windows_cross.sh   # hazır kütüphane öneki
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

# Ortak AI_TOOLS C++ çekirdeği (common/httpx.hpp, YouTube_Video/, YouTube_Transcript/)
# — panel bunları yt_wrap_*.cpp içinden include eder. Ağaç taşınırsa AITOOLS=/yol
# ile açıkça verilebilir; yoksa üst klasörler ve bilinen sandbox yolu denenir.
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

PREFIX="${PREFIX:-/home/z/my-project/xbuild/prefix}"
export PATH="/home/z/my-project/xbuild/xroot/usr/bin:$PATH"

# ---- v1.7.0: DERLENMİŞ YEREL ARAÇ ZİNCİRİ DESTEĞİ (süpersüz ortam) ----
# Sandbox yenilendiğinde sistem mingw paketleri düşebilir. Root gerekmeden
# geri getirme: apt-get download binutils-mingw-w64-x86-64 mingw-w64-x86-64-dev
# mingw-w64-common g++-mingw-w64-x86-64-posix gcc-mingw-w64-x86-64-posix
# gcc-mingw-w64-x86-64-posix-runtime gcc-mingw-w64-base → dpkg -x ile
# /home/z/my-project/xbuild/tc içine aç. GCC_EXEC_PREFIX + -B ile yeniden
# konumlandırılır (driver /usr altına bakar, biz kendi kopyamıza yönlendiririz).
TC="/home/z/my-project/xbuild/tc"
MGW=""
if ! command -v x86_64-w64-mingw32-g++ >/dev/null; then
    if [ -x "$TC/usr/bin/x86_64-w64-mingw32-g++-posix" ]; then
        export PATH="$TC/usr/bin:$PATH"
        export GCC_EXEC_PREFIX="$TC/usr/lib/gcc/"
        MGW="$TC/usr/bin/x86_64-w64-mingw32-g++-posix -B$TC/usr/x86_64-w64-mingw32/lib/"
        echo "araç zinciri: YEREL paketten (xbuild/tc — GCC 14-posix)"
    else
        echo "HATA: x86_64-w64-mingw32-g++ yok (Debian: sudo apt install g++-mingw-w64-x86-64)"
        echo "  ya da root'suz: yukarıdaki apt-get download + dpkg -x tarifi ile $TC kur"
        exit 1
    fi
else
    MGW="x86_64-w64-mingw32-g++"
fi

echo "[1/4] HTML varlıkları gömülüyor..."
python3 tools/embed_assets.py 2>/dev/null || echo "  hazır src/assets.h kullanılıyor"

echo "[2/4] CA demeti gömülüyor (Windows sertifika doğrulaması)..."
python3 tools/embed_ca.py 2>/dev/null || echo "  hazır src/ca_bundle.h kullanılıyor"

echo "[3/4] Derleniyor (C++17, -O2, TÜM KÜTÜPHANELER STATİK)..."
$MGW -std=c++17 -O2 -Wall -Wextra \
    -isystem "/home/z/my-project/xbuild/xroot/usr/share/mingw-w64/include" \
    -Wno-unused-parameter -Wno-misleading-indentation -Wno-unknown-pragmas \
    -I"$AITOOLS" -DCURL_STATICLIB \
    -I"$PREFIX/ssl/include" -I"$PREFIX/curl/include" -I"$PREFIX/include" \
    -o youtube_panel.exe \
    src/main.cpp src/yt_search.cpp src/yt_comments.cpp src/yt_channel.cpp \
    src/yt_download.cpp src/yt_wrap_transcript.cpp src/yt_wrap_data.cpp \
    src/yt_wrap_likes.cpp src/yt_tts.cpp src/yt_net.cpp src/yt_bench.cpp src/yt_godmod.cpp src/yt_tags.cpp src/yt_ai.cpp \
    -L"$PREFIX/ssl/lib" -L"$PREFIX/curl/lib" -L"$PREFIX/lib" \
    -static -lpthread -lcurl -lssl -lcrypto -lz \
    -lws2_32 -lcrypt32 -lgdi32 -liphlpapi -lbcrypt

echo "[4/4] Bitti: youtube_panel.exe (tek dosya, DLL gerektirmez)"
echo "Kullanım: çift tıkla → tarayıcı otomatik açılır → http://127.0.0.1:8765/"
echo "          (--port N ile zorla, --no-open ile tarayıcıyı kapat)"
