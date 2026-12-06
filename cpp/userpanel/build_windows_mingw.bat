@echo off
REM ============================================================
REM  YouTube Panel v1.2.1 - Windows (MinGW-w64) derleme
REM  Gereksinim: g++ (C++17), OpenSSL, libcurl, zlib  (statik)
REM  (vcpkg: vcpkg install curl:x64-mingw-static openssl:x64-mingw-static zlib:x64-mingw-static
REM   ya da MSYS2: pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-curl
REM                 mingw-w64-x86_64-openssl mingw-w64-x86_64-zlib)
REM
REM  NOT: Hazir derlenmis youtube_panel.exe zaten ZIP icinde gelir
REM       (tek dosya, hicbir DLL gerektirmez). Bu betik sadece
REM       kendin derlemek istersen gereklidir.
REM ============================================================
setlocal
cd /d "%~dp0"

echo [1/3] HTML varliklari gomuluyor (html/ -^> src/assets.h)...
python tools/embed_assets.py 2>nul
if errorlevel 1 (
    if exist src\assets.h (
        echo python yok - hazir src/assets.h kullaniliyor
    ) else (
        echo HATA: python yok ve src/assets.h de yok
        goto :err
    )
)

echo [2/3] CA demeti gomuluyor (Windows icin sertifika dogrulamasi)...
if exist src\ca_bundle.h (
    echo hazir src/ca_bundle.h kullaniliyor ^(148 kok sertifikasi^)
) else (
    python tools\embed_ca.py 2>nul
    if errorlevel 1 (
        echo UYARI: src/ca_bundle.h uretilemedi - sistemde hazir olmali
    )
)

echo [3/3] Derleniyor (C++17, -O2, TUM KUTUPHANELER STATIK)...
g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation -Wno-unknown-pragmas ^
    -I.. -DCURL_STATICLIB ^
    -o youtube_panel.exe ^
    src/main.cpp src/yt_search.cpp src/yt_comments.cpp src/yt_channel.cpp ^
    src/yt_download.cpp src/yt_wrap_transcript.cpp src/yt_wrap_data.cpp ^
    src/yt_wrap_likes.cpp src/yt_tts.cpp src/yt_net.cpp src/yt_bench.cpp src/yt_godmod.cpp ^
    -static -lpthread -lcurl -lssl -lcrypto -lz ^
    -lws2_32 -lcrypt32 -lgdi32 -liphlpapi -lbcrypt || goto :err

echo Bitti: youtube_panel.exe  ^(tek dosya, DLL gerektirmez^)
echo Calistirma:  youtube_panel.exe  -^>  http://127.0.0.1:8765/
echo             (cift tikla - tarayici otomatik acilir; port doluysa
echo              bos olana gecer; --port N ile zorla; --no-open ile tarayiciyi kapat)
goto :eof

:err
echo DERLEME HATASI
exit /b 1
