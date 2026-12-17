#!/usr/bin/env bash
# v329 — VMProtect 3.5.1 console (Linux-native) derleme — srcfull (rar'dan kurtarılan tam kaynak)
# build_vmpcon.sh'in (V13'te yazılmış, vmpcompat recycle'da kayboldu) yeniden yazımı.
set -u
P=/home/z/my-project/work/v337/src_patched
W=/home/z/my-project/work/v337/vmpbuild_patched
rm -rf $W && mkdir -p $W/bin $W/obj
cd $P

DEF="-DTIXML_USE_STL -DSPV_LIBRARY -DFFI_BUILDING -DNDEBUG -DVMP_GNU -DDEMO"
INC="-I/home/z/my-project/work/v337/vmpcompat -I. -I./core -I./third-party/libffi -I./runtime"

SRC="core/core.cc core/files.cc core/inifile.cc core/dotnetfile.cc core/dwarf.cc core/elffile.cc core/intel.cc core/il.cc core/lang.cc core/objc.cc core/macfile.cc core/objects.cc core/osutils.cc core/packer.cc core/pefile.cc core/processors.cc core/script.cc core/streams.cc runtime/crypto.cc"

echo "kaynak sayısı: $(echo $SRC | wc -w)"
ok=0; fail=0
for f in $SRC; do
  [ -f "$f" ] || { echo "YOK: $f"; fail=$((fail+1)); continue; }
  o="$W/obj/$(basename $f).o"
  if g++ -c -std=c++11 -O2 -w -fPIC -include cstring -include cstdint -include cstdio -include cstdlib -include cassert -include climits -include cstddef -include cwchar -include algorithm -include string -include vector -include list -include map -include set -include utility -include functional -include /home/z/my-project/work/v337/vmpcompat/msvc_macros.h -include precompiled.h $DEF $INC -o "$o" "$f" 2> "$W/obj/$(basename $f).log"; then
    ok=$((ok+1))
  else
    fail=$((fail+1)); echo "FAIL: $f"; tail -4 "$W/obj/$(basename $f).log"
  fi
done
echo "derlendi ok=$ok fail=$fail"
if [ $fail -eq 0 ]; then
  ar crs $W/bin/core.a $W/obj/*.o && echo CORE_A_OK
  g++ -std=c++11 -O2 -w -include /home/z/my-project/work/v337/vmpcompat/msvc_macros.h -include precompiled.h $DEF $INC -o $W/bin/vmprotect_con VMProtectCon/console.cc VMProtectCon/main.cc sdk/vmp_sdk_stub.cc $W/bin/core.a third-party/lua/liblua.a third-party/lzma/liblzma_vmp.a third-party/tinyxml/libtinyxml.a third-party/demangle/libdemangle.a ./third-party/libcrypto64.a ./third-party/libffi/libffi64.a -no-pie -ldl -lpthread -lzstd -lz && echo CON_OK || echo CON_FAIL
fi
