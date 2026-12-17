#!/usr/bin/env bash
# ============================================================================
# THANOS_PLUS_HARDCORE_FULL_C++ v4.0 derleme (Linux + Windows çapraz)
# %100 C++ — veri hattı da (thanos_pipe) C++: HİÇ Python yok.
#
# Tam sıfırdan üretim (95 depo erişimi olan makinede):
#   THANOS_DEV=<95 depo kökü> THANOS_DIE=<taze DIE klonu> THANOS_SPEC=<SpecAbstract> \
#   ./build.sh --pipeline
# Depo içindeki imzalar zaten saf C++ hattıyla üretilmiş halde gelir
# (bayt-düzeyinde doğrulandı — bkz. docs/FULL_CPP_MIGRATION.md).
# ============================================================================
set -e
cd "$(dirname "$0")"
WITH_PIPELINE=0
[ "$1" = "--pipeline" ] && WITH_PIPELINE=1

echo "[1/5] Veri hattı ikilisi (thanos_pipe)..."
make thanos_pipe

if [ "$WITH_PIPELINE" = "1" ]; then
    echo "[2/5] 95 depo → imza DB'leri + .inc tabloları (saf C++ hattı)..."
    ./thanos_pipe all --root .
else
    echo "[2/5] imza DB'leri hazır (saf C++ hattıyla üretilmiş — atlandı; --pipeline ile yeniden üret)"
fi

echo "[3/5] WebGUI gömme (web/ → src/web_assets.cpp)..."
./thanos_pipe embed-web --root .

echo "[4/5] Linux çözümleyici (thanos)..."
make thanos

echo "[5/5] Windows çapraz-derleme (llvm-mingw varsa)..."
M=""
for c in /home/z/my-project/scripts/llvm-mingw-*-ubuntu-*-x86_64 /home/z/my-project/scripts/deep_build/llvm-mingw; do
  if [ -x "$c/bin/x86_64-w64-mingw32-g++" ] || [ -x "$c/bin/x86_64-w64-mingw32-clang++" ]; then
    M=$c; export PATH="$c/bin:$PATH"; break
  fi
done
if command -v x86_64-w64-mingw32-g++ >/dev/null 2>&1; then
  make thanos.exe thanos_pipe.exe
elif [ -n "$M" ]; then
  $M/bin/x86_64-w64-mingw32-clang++ -std=c++17 -O2 -Wno-unused-parameter -Wno-missing-field-initializers \
    -nostdinc++ -isystem $M/generic-w64-mingw32/include/c++/v1 -isystem $M/generic-w64-mingw32/include \
    src/*.cpp -o thanos.exe -lws2_32 -lc++ -lunwind
  $M/bin/x86_64-w64-mingw32-clang++ -std=c++17 -O2 -Wno-missing-field-initializers \
    -nostdinc++ -isystem $M/generic-w64-mingw32/include/c++/v1 -isystem $M/generic-w64-mingw32/include \
    tools/pipe/*.cpp -o thanos_pipe.exe -lc++ -lunwind
else
  echo "  (Windows çapraz-derleyici yok — atlandı)"
fi
echo "Bitti: ./thanos ./thanos_pipe$( [ -f thanos.exe ] && echo ' ./thanos.exe ./thanos_pipe.exe' )"
./thanos --info
