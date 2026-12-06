@echo off
REM ============================================================
REM  TEXT_TO_VOICE v1.0.0 - Windows (MinGW-w64) derleme
REM  Gereksinim: g++ (C++17), OpenSSL, libcurl, zlib  (statik)
REM  (vcpkg: vcpkg install curl:x64-mingw-static openssl:x64-mingw-static zlib:x64-mingw-static
REM   ya da MSYS2: pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-curl
REM                 mingw-w64-x86_64-openssl mingw-w64-x86_64-zlib)
REM
REM  NOT: Hazir derlenmis text_to_voice.exe zaten dagitimda gelir
REM       (tek dosya, hicbir DLL gerektirmez). Bu betik sadece
REM       kendin derlemek istersen gereklidir.
REM ============================================================
setlocal
cd /d "%~dp0"

echo [1/3] CA demeti gomuluyor (Windows icin sertifika dogrulamasi)...
if exist src\ca_bundle.h (
    echo hazir src/ca_bundle.h kullaniliyor ^(148 kok sertifikasi^)
) else (
    python tools\embed_ca.py 2>nul
    if errorlevel 1 (
        echo HATA: src/ca_bundle.h uretilemedi - once python ile uretin
        goto :err
    )
)

echo [2/3] Derleniyor (C++17, -O2, TUM KUTUPHANELER STATIK)...
g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation -Wno-unknown-pragmas ^
    -I.. -Isrc -DCURL_STATICLIB ^
    -o text_to_voice.exe ^
    text_to_voice.cpp ^
    -static -lpthread -lcurl -lssl -lcrypto -lz ^
    -lws2_32 -lcrypt32 -lgdi32 -liphlpapi -lbcrypt
if errorlevel 1 goto :err

echo [3/3] Bitti: text_to_voice.exe
echo Deneme:  text_to_voice.exe "Merhaba dunya"
echo          text_to_voice.exe --list-engines
goto :end

:err
echo DERLEME HATASI
exit /b 1

:end
endlocal
