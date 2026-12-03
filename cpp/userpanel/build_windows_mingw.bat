@echo off
REM ============================================================
REM  YouTube Panel v1.0.0 - Windows (MinGW-w64) derleme
REM  Gereksinim: g++ (C++17), OpenSSL, libcurl, zlib
REM  (vcpkg: vcpkg install openssl curl zlib
REM   ya da MSYS2: pacman -S mingw-w64-x86_64-curl mingw-w64-x86_64-openssl)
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

echo [2/3] Derleniyor (C++17, -O2)...
g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation ^
    -I.. ^
    -o youtube_panel.exe ^
    src/main.cpp src/yt_search.cpp src/yt_comments.cpp src/yt_channel.cpp ^
    src/yt_download.cpp src/yt_wrap_transcript.cpp src/yt_wrap_data.cpp ^
    src/yt_wrap_likes.cpp src/yt_net.cpp ^
    -lpthread -lcurl -lssl -lcrypto -lz -lws2_32 || goto :err

echo [3/3] Bitti: youtube_panel.exe
echo Calistirma:  youtube_panel.exe  -^>  http://127.0.0.1:8765/
echo             (port doluysa bos olana gecer; --port N ile zorla; --open ile tarayici)
goto :eof

:err
echo DERLEME HATASI
exit /b 1
