#!/bin/bash
# ============================================================================
# package_v5.sh — THANOS v5.0 GOD MOD SSS TIER final paket üretimi
# (harvest sürerken de çalıştırılabilir; final için harvest bitince koş)
# ============================================================================
set -e
cd /home/z/my-project/scripts/sss_tier/DEV
export PATH="/home/z/my-project/scripts/llvm-mingw-20261202-ucrt-ubuntu-22.04-x86_64/bin:$PATH"
echo "=== [1/6] harvest-build (KB → imza DB) ==="
./thanos_pipe harvest-build --kb ../harvest --root . 2>&1 | tail -6

echo "=== [2/6] 4 ikili yeniden derle (linux + windows) ==="
make -j2 thanos thanos_pipe thanos.exe thanos_pipe.exe 2>&1 | grep -E "error:" && exit 1 || true
ls -la thanos thanos_pipe thanos.exe thanos_pipe.exe | awk '{print "  ", $NF, $5}'

echo "=== [3/6] canlı istatistik + kanıt belgesi ==="
python3 tools/gen_sweep_stats.py
python3 tools/gen_full_sweep_doc.py

echo "=== [4/6] tam test paketi ==="
bash tests/run_tests.sh > /tmp/final_tests.log 2>&1 || true
grep -E "SONUÇ" /tmp/final_tests.log | tail -2
./thanos sss --selftest 2>&1 | tail -1

echo "=== [5/6] paket zip ==="
STAGE=/tmp/thanos_v5_stage
rm -rf "$STAGE" && mkdir -p "$STAGE/thanos_v5.0"
cp -r README.md RAPOR.md Makefile build.sh docs signatures src tests tools web \
      thanos thanos_pipe thanos.exe thanos_pipe.exe "$STAGE/thanos_v5.0/"
rm -f "$STAGE/thanos_v5.0/rebuild.log" "$STAGE/thanos_v5.0/rebuild_loop.sh"
# tests/samples yeniden üretilebilir — zip'e koyma
rm -rf "$STAGE/thanos_v5.0/tests/samples"
(cd "$STAGE" && zip -r -q THANOS_PLUS_HARDCORE_FULL_CPP_v5.0_win-linux.zip thanos_v5.0)
cp "$STAGE/THANOS_PLUS_HARDCORE_FULL_CPP_v5.0_win-linux.zip" /home/z/my-project/download/
echo "  → /home/z/my-project/download/THANOS_PLUS_HARDCORE_FULL_CPP_v5.0_win-linux.zip"

echo "=== [6/6] Linux binary kopyaları (download/) ==="
cp thanos /home/z/my-project/download/thanos_linux_v5.0
cp thanos_pipe /home/z/my-project/download/thanos_pipe_linux_v5.0
cp thanos.exe /home/z/my-project/download/thanos_windows_v5.0.exe
cp thanos_pipe.exe /home/z/my-project/download/thanos_pipe_windows_v5.0.exe
echo "PAKET TAMAM $(date '+%F %T')"
