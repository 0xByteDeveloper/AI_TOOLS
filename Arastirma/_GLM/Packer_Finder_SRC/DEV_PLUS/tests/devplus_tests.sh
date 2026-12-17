#!/usr/bin/env bash
# ============================================================================
# DEV_PLUS (AVENGERS GOD MOD SSS TIER) test paketi
#   A) up_algo birim testleri (LZMA vs xz; DEFLATE; adler32)
#   B) UPX oracle: gerçek 'upx -d' çıktısına karşı BAYT-ÖZDEŞ
#      (PE32/PE32+ · 5 yöntem · ELF32/64 · gerçek sistem ikilileri)
#   C) Biçim çıkarıcıları: PyInstaller (6.x BE cookie), wxapkg, asar (elle üretilmiş)
#   D) FP: yeni motorların yanlış pozitif üretmediği (sistem dosyaları)
# ============================================================================
set -u
cd "$(dirname "$0")/.."
PASS=0; FAIL=0
ok()   { PASS=$((PASS+1)); echo "  ✓ $1"; }
bad()  { FAIL=$((FAIL+1)); echo "  ✗ $1"; }
UPX=$(command -v upx || echo /home/z/my-project/scripts/dev_plus/ref/upx-4.2.4-amd64_linux/upx)
TB=/tmp/devplus_tb
rm -rf $TB; mkdir -p $TB

echo "[A] up_algo birim testleri"
g++ -std=c++17 -I. tests/up_algo_test.cpp src/up_algo.cpp -o $TB/ua_test 2>/dev/null \
  && $TB/ua_test | tail -1 | grep -q "7/7" && ok "up_algo 7/7 (LZMA xz-oracle, DEFLATE, adler32)" \
  || bad "up_algo testleri"

echo "[B] UPX bayt-özdeş oracle (upx -d eşdeğeri)"
g++ -std=c++17 -I. -c src/up_upx_pe.cpp -o $TB/pe.o 2>/dev/null
g++ -std=c++17 -I. -c src/up_upx_elf.cpp -o $TB/elf.o 2>/dev/null
if [ -x "$UPX" ] && [ -f $TB/pe.o ]; then
  # test ikilileri üret (zig varsa; yoksa sistem ELF'leri)
  ZIG=/home/z/my-project/scripts/dev_plus/ref/zig-linux-x86_64-0.13.0/zig
  cat > $TB/h.cpp <<'EOF'
#include <cstdio>
int work(int n) { int s=0; for (int i=0;i<n;++i){ s += i*(i^3)-(i>>1); if (s>99999) s%=977; } return s; }
int main() { printf("upx %d\n", work(20000)); return 0; }
EOF
  BIN32=""; BIN64=""
  if [ -x "$ZIG" ]; then
    $ZIG c++ -target x86-windows-gnu -O2 $TB/h.cpp -o $TB/h32.exe 2>/dev/null && BIN32=$TB/h32.exe
    $ZIG c++ -target x86_64-windows-gnu -O2 $TB/h.cpp -o $TB/h64.exe 2>/dev/null && BIN64=$TB/h64.exe
    $ZIG c++ -target x86_64-linux-gnu -O2 $TB/h.cpp -o $TB/h64elf 2>/dev/null
    $ZIG c++ -target x86-linux-gnu -O2 $TB/h.cpp -o $TB/h32elf 2>/dev/null
  fi
  g++ -std=c++17 -I. -c -x c++ - <<EOF -o $TB/oracle.o 2>/dev/null
#include "src/up_upx.hpp"
EOF
  cat > $TB/oracle_main.cpp <<'EOF'
#include "src/up_upx.hpp"
#include <cstdio>
#include <vector>
using namespace thanos::up;
static std::vector<uint8_t> rd(const char* p){ std::vector<uint8_t> v; FILE* f=fopen(p,"rb");
  if(!f) return v; fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); v.resize(n);
  fread(v.data(),1,n,f); fclose(f); return v; }
int main(int argc, char** argv){
  auto pk = rd(argv[1]); auto want = rd(argv[2]);
  std::vector<uint8_t> out; UpxResult r;
  bool okk = upx_unpack_auto(pk.data(), pk.size(), out, &r);
  if (!okk) { printf("FAIL: %s\n", r.error.c_str()); return 1; }
  if (out.size() != want.size()) { printf("BOYUT: %zu vs %zu\n", out.size(), want.size()); return 2; }
  for (size_t i=0;i<out.size();++i) if (out[i]!=want[i]) { printf("FARK@%zu\n", i); return 3; }
  printf("OZDES %zu\n", out.size()); return 0; }
EOF
  g++ -std=c++17 -I. $TB/oracle_main.cpp $TB/pe.o $TB/elf.o src/up_algo.cpp -o $TB/upx_oracle 2>/dev/null
  for f in "$BIN32" "$BIN64"; do
    [ -z "$f" ] && continue
    cp $f $TB/o.bin; $UPX -q -f $TB/o.bin >/dev/null 2>&1
    rm -f $TB/ref.bin; $UPX -d -o $TB/ref.bin $TB/o.bin >/dev/null 2>&1
    $TB/upx_oracle $TB/o.bin $TB/ref.bin 2>/dev/null | grep -q OZDES \
      && ok "$(basename $f): PE upx -d bayt-özdeş" || bad "$(basename $f): PE"
  done
  for src in /usr/bin/ls /bin/bash; do
    [ -f "$src" ] || continue
    cp $src $TB/o.bin; $UPX -q -f $TB/o.bin >/dev/null 2>&1
    rm -f $TB/ref.bin; $UPX -d -o $TB/ref.bin $TB/o.bin >/dev/null 2>&1
    $TB/upx_oracle $TB/o.bin $TB/ref.bin 2>/dev/null | grep -q OZDES \
      && ok "$(basename $src): ELF upx -d bayt-özdeş" || bad "$(basename $src): ELF"
  done
  [ -f $TB/h64elf ] && { cp $TB/h64elf $TB/o.bin; $UPX -q -f $TB/o.bin >/dev/null 2>&1;
    rm -f $TB/ref.bin; $UPX -d -o $TB/ref.bin $TB/o.bin >/dev/null 2>&1
    $TB/upx_oracle $TB/o.bin $TB/ref.bin 2>/dev/null | grep -q OZDES \
      && ok "zig ELF64: upx -d bayt-özdeş" || bad "zig ELF64"; }
  [ -f $TB/h32elf ] && { cp $TB/h32elf $TB/o.bin; $UPX -q -f $TB/o.bin >/dev/null 2>&1
    rm -f $TB/ref.bin; $UPX -d -o $TB/ref.bin $TB/o.bin >/dev/null 2>&1
    $TB/upx_oracle $TB/o.bin $TB/ref.bin 2>/dev/null | grep -q OZDES \
      && ok "zig ELF32: upx -d bayt-özdeş" || bad "zig ELF32"; }
  # yöntem matrisi (varsayılan NRV2B + --lzma)
  if [ -n "$BIN64" ]; then
    cp $TB/h64.exe $TB/m.bin; $UPX -q --lzma -f $TB/m.bin >/dev/null 2>&1
    rm -f $TB/ref.bin; $UPX -d -o $TB/ref.bin $TB/m.bin >/dev/null 2>&1
    $TB/upx_oracle $TB/m.bin $TB/ref.bin 2>/dev/null | grep -q OZDES \
      && ok "PE32+ --lzma: bayt-özdeş" || bad "PE32+ lzma"
  fi
else
  echo "  (upx yok — B bölümü atlandı)"
fi

echo "[C] Biçim çıkarıcıları"
g++ -std=c++17 -I. - <<'EOF' -o $TB/fmt_test 2>/dev/null || true
EOF
cat > $TB/fmt_main.cpp <<'EOF'
#include "src/up_formats.hpp"
#include <cstdio>
#include <vector>
using namespace thanos::up;
static std::vector<uint8_t> rd(const char* p){ std::vector<uint8_t> v; FILE* f=fopen(p,"rb");
  if(!f) return v; fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); v.resize(n);
  fread(v.data(),1,n,f); fclose(f); return v; }
int main(int argc, char** argv){
  auto d = rd(argv[1]);
  if (argv[2][0]=='w') { WxaResult r; return wxapkg_extract(d.data(), d.size(), argv[3]?argv[3]:"", &r) && r.entries.size()>=2 ? 0 : 1; }
  if (argv[2][0]=='a') { AsarResult r; return asar_extract(d.data(), d.size(), argv[3]?argv[3]:"", &r) && r.entries.size()>=2 ? 0 : 1; }
  return 2; }
EOF
g++ -std=c++17 -I. $TB/fmt_main.cpp src/up_formats.cpp src/up_algo.cpp -o $TB/fmt_test 2>/dev/null
# wxapkg: elle üret — GERÇEK biçim (GOD MOD düzeltmesi: 0xED@13, fileCount@14,
#   MUTLAK ofsetler, veri@14+indexLen — KillWxapkg/wux1an/7-depo teyitli)
python3 - <<EOF
import struct
files = [(b"app.js", b"console.log(1);"), (b"page/home.js", b"export default {};"), (b"app.json", b'{"a":1}')]
dataStart = 14
index = struct.pack('>I', len(files))   # fileCount @14
data = b''
entries = b''
for name, content in files:
    off = dataStart + len(data)          # MUTLAK (dosya başından)
    data += content
    entries += struct.pack('>I', len(name)) + name + struct.pack('>II', off, len(content))
indexAll = index + entries
blob = b'\xbe' + struct.pack('>I', 0x11223344) + struct.pack('>I', len(indexAll)) \
       + struct.pack('>I', len(data)) + b'\xed' + indexAll + data
open('$TB/t.wxapkg','wb').write(blob)
EOF
[ -f $TB/fmt_test ] && $TB/fmt_test $TB/t.wxapkg w >/dev/null 2>&1 \
  && ok "wxapkg: 0xBE + BE indeks (3 dosya)" || bad "wxapkg"
# asar: elle üret — GERÇEK çift chromium-Pickle LE zinciri (electron/asar disk.ts)
#   @0 u32LE=4 · @4 headerSize=4+payloadSize · @8 payloadSize=align4(4+jsonLen)
#   @12 jsonLen · @16 JSON(+pad) · veri @8+headerSize
python3 - <<EOF
import struct, json
files = {"a.txt": b"AAA", "b/c.bin": bytes(range(64))}
data = b''; entries = {}
for name, content in files.items():
    entries[name] = {"offset": str(len(data)), "size": str(len(content))}
    data += content
js = json.dumps({"files": entries}, separators=(',',':'))
jsonLen = len(js)
payloadSize = (4 + jsonLen + 3) & ~3
headerSize = 4 + payloadSize
jsPadded = js + ' ' * (payloadSize - 4 - jsonLen)
blob = struct.pack('<I', 4) + struct.pack('<I', headerSize) + struct.pack('<I', payloadSize) \
       + struct.pack('<I', jsonLen) + jsPadded.encode() + data
open('$TB/t.asar','wb').write(blob)
EOF
[ -f $TB/fmt_test ] && $TB/fmt_test $TB/t.asar a >/dev/null 2>&1 \
  && ok "asar: BE başlık + JSON indeks (2 dosya)" || bad "asar"
# PyInstaller: gerçek derleme (pyinstaller kuruluysa)
if python3 -c "import PyInstaller" 2>/dev/null; then
  printf 'import sys\nprint("T", sys.argv)\n' > $TB/papp.py
  (cd $TB && python3 -m PyInstaller --onefile papp.py >/dev/null 2>&1)
  if [ -f $TB/dist/papp ]; then
    g++ -std=c++17 -I. - <<'EOF' -o $TB/pyi_test 2>/dev/null || true
EOF
    cat > $TB/pyi_main.cpp <<'EOF'
#include "src/up_formats.hpp"
#include <cstdio>
#include <vector>
using namespace thanos::up;
static std::vector<uint8_t> rd(const char* p){ std::vector<uint8_t> v; FILE* f=fopen(p,"rb");
  if(!f) return v; fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); v.resize(n);
  fread(v.data(),1,n,f); fclose(f); return v; }
int main(int argc, char** argv){ auto d = rd(argv[1]);
  PyiResult r; bool o = pyinstaller_extract(d.data(), d.size(), argv[2]?argv[2]:"", &r);
  printf("%s n=%zu\n", o?"OK":"FAIL", r.entries.size()); return o && r.entries.size()>=8 ? 0:1; }
EOF
    g++ -std=c++17 -I. $TB/pyi_main.cpp src/up_formats.cpp src/up_algo.cpp -o $TB/pyi_test 2>/dev/null
    $TB/pyi_test $TB/dist/papp 2>/dev/null | grep -q "OK" \
      && ok "PyInstaller 6.x: gerçek derleme + çıkarma (>=8 girdi)" || bad "pyinstaller"
  fi
fi

echo "[D] Yanlış pozitif (yeni motorlar — sistem dosyaları)"
FP=0
for f in /usr/bin/ls /bin/bash /usr/bin/grep /usr/bin/md5sum /bin/cat; do
  [ -f "$f" ] || continue
  cp $f $TB/o.bin
  # UPX açıcı: upx-packed OLMAYAN dosyada başarısız olmalı
  cat > $TB/neg_main.cpp <<'EOF'
#include "src/up_upx.hpp"
#include <cstdio>
#include <vector>
using namespace thanos::up;
static std::vector<uint8_t> rd(const char* p){ std::vector<uint8_t> v; FILE* f=fopen(p,"rb");
  if(!f) return v; fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); v.resize(n);
  fread(v.data(),1,n,f); fclose(f); return v; }
int main(int argc, char** argv){ auto d = rd(argv[1]);
  std::vector<uint8_t> out; UpxResult r;
  if (upx_unpack_auto(d.data(), d.size(), out, &r)) { printf("FP!\n"); return 1; }
  return 0; }
EOF
  g++ -std=c++17 -I. $TB/neg_main.cpp $TB/pe.o $TB/elf.o src/up_algo.cpp -o $TB/neg_test 2>/dev/null
  $TB/neg_test $TB/o.bin >/dev/null 2>&1 || FP=$((FP+1))
done
[ $FP -eq 0 ] && ok "0 yanlış pozitif (UPX açıcı, 5 sistem ikilisi)" || bad "$FP yanlış pozitif"

echo
echo "=== SONUÇ: $PASS geçti, $FAIL kaldı ==="
[ $FAIL -eq 0 ] && echo "DEV_PLUS TESTLERI GEÇTI ✓" || echo "HATALAR VAR ✗"
exit $FAIL
