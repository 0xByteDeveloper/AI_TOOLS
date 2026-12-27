#!/bin/bash
# vmp_env2.sh — yeniden kurulan rootless wine ortami (source ederek kullan)
export VMPROOT=/home/z/my-project/vmprotect
export WINEPREFIX=$VMPROOT/wineprefix
export WINEEXT=/home/z/my-project/toolchain/wine/ext
export LD_PRELOAD=/home/z/my-project/toolchain/wine/wineshim.so
export DISPLAY=:95
export WINEDEBUG=-all
export WINEDLLPATH=$WINEEXT/usr/lib/x86_64-linux-gnu/wine
WINE64=$WINEEXT/usr/lib/wine/wine64
export WINE64
# hedefin kendisi wine olmayan surecte LD_PRELOAD kalintisi yapmasin:
# (ayri baslatilan yerli exe'lerde env temizlenir)
