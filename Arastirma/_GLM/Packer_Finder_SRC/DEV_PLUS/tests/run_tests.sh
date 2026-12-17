#!/usr/bin/env bash
# ============================================================================
# THANOS_PLUS_HARDCORE_FULL_C++ v4.0 test paketi — %100 Python'sız
#   1) Derleme (thanos + thanos_pipe — ikisi de C++)
#   2) Test örnekleri (thanos_pipe make-tests — MT19937 birebir Python random)
#   3) Temel tespitler + v1-bug regresyonları
#   4) HARDCORE motor doğrulamaları (T+/H+/A/N/S/O)
#   5) YANLIŞ POZİTİF kontrolü (sistem binary'leri)
#   6) Kenar durumları (crash koruması)
#   7) SÜREKLİLİK: thanos_pipe'ın imza DB'lerini bayt-özdeş yeniden ürettiğini
#      KANITLAR (yerleşik .sig/.inc dosyalarıyla cmp) — Python oracle'a gerek yok
# Kullanım: bash tests/run_tests.sh
# Gereksinimler: g++, upx (PATH'te veya tools altında) — Python GEREKMEZ
# ============================================================================
set -u
cd "$(dirname "$0")/.."
THANOS=./thanos
PIPE=./thanos_pipe
UPX=$(command -v upx || echo /home/z/my-project/scripts/upx-bin/upx)
PASS=0; FAIL=0

say() { printf "%s\n" "$*"; }
check() {  # check <beklenen> <açıklama> <gerçek çıktı dosyası>
    if grep -q "$1" "$3"; then PASS=$((PASS+1)); say "  ✓ $2"
    else FAIL=$((FAIL+1)); say "  ✗ HATA: $2 (beklenen: '$1')"; fi
}

say "=== THANOS_PLUS_HARDCORE_FULL_C++ v4.0 TEST PAKETİ ==="

# 1) derleme
say "[1/7] Derleme (Linux — thanos + thanos_pipe)"
make thanos >/dev/null 2>&1 || { say "  ✗ thanos derleme hatası"; exit 1; }
make thanos_pipe >/dev/null 2>&1 || { say "  ✗ thanos_pipe derleme hatası"; exit 1; }
say "  ✓ thanos (çözümleyici) derlendi"
say "  ✓ thanos_pipe (veri hattı) derlendi — saf C++, Python yok"

# 2) örnek üretimi (C++ MT19937 — Python random.seed(42) birebir)
say "[2/7] Test örnekleri (thanos_pipe make-tests)"
mkdir -p tests/samples
[ -f tests/samples/hello.c ] || cat > tests/samples/hello.c <<'EOF'
#include <stdio.h>
int main(void){ printf("THANOS test\n"); return 0; }
EOF
g++ -O2 tests/samples/hello.c -o tests/samples/hello_clean.elf 2>/dev/null
"$UPX" -q -o tests/samples/hello_upx.elf tests/samples/hello_clean.elf >/dev/null 2>&1
$PIPE make-tests --v2 --hardcore --out /tmp/thanos_plus_tests >/dev/null 2>&1
say "  ✓ örnekler hazır (v2 + HARDCORE — C++ MT19937 üretimi)"

# 3) temel tespitler
say "[3/7] Temel tespit doğrulamaları"
for f in tests/samples/hello_clean.elf /bin/ls; do
    [ -f "$f" ] && { $THANOS "$f" > /tmp/t_out.txt 2>&1; check "CLEAN" "temiz dosya: $f" /tmp/t_out.txt; }
done
$THANOS tests/samples/hello_upx.elf > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: UPX" "UPX paketli ELF tespiti" /tmp/t_out.txt
check "UPX" "UPX aile adı (ELF)" /tmp/t_out.txt

# 4) v1-bug regresyonları + HARDCORE motorları
say "[4/7] v1 bug regresyonları + HARDCORE motor doğrulamaları"
# BUG-1: .vmp0/.vmp1/.vmp2 bölümleri hiç eşleşmiyordu (off-by-one)
$THANOS /tmp/thanos_plus_tests/pe_vmp.exe > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: VMProtect" "BUG-1 düzeltme: .vmp0 bölümü → VMProtect" /tmp/t_out.txt
# BUG-2: küçük harf bölüm adları eşleşmiyordu ('themida', '.mpress1', 'upx0'...)
$THANOS /tmp/thanos_plus_tests/pe_themida_case.exe > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: Themida" "BUG-2 düzeltme: küçük harf 'themida' bölümü" /tmp/t_out.txt
$THANOS /tmp/thanos_plus_tests/pe_mpress_case.exe > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: MPRESS" "BUG-2 düzeltme: küçük harf '.mpress1'" /tmp/t_out.txt
# BUG-3: yarım-bayt jokerli imzalar bozuluyordu (Aspack v2.12, Armadillo 4.40...)
$THANOS /tmp/thanos_plus_tests/pe_aspack_nibble.exe > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: ASPack" "BUG-3 düzeltme: yarım-bayt jokerli Aspack imzası" /tmp/t_out.txt
# BUG-4: deep tarama no-op'tu (extraBytes=1) — artık 3-mod çalışıyor
$THANOS --mode deep tests/samples/hello_upx.elf > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: UPX" "BUG-4 düzeltme: --mode deep çalışıyor" /tmp/t_out.txt
$THANOS --mode hardcore tests/samples/hello_upx.elf > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: UPX" "BUG-4 düzeltme: --mode hardcore çalışıyor" /tmp/t_out.txt
# BUG-5: bölüm-başı imzaları hiç taranmıyordu (ölü kod)
$THANOS --info > /tmp/t_out.txt 2>&1
check "İmza DB   : signatures/peid_master_v3.sig" "master DB v3 yüklendi" /tmp/t_out.txt
check "kripto sabit" "kripto sabit DB yüklendi" /tmp/t_out.txt
check "76 kural" "ThanosRules v2 (76 kural)" /tmp/t_out.txt
# v2 yeni: neoz VMP 3.x sezgiseli
$THANOS /tmp/thanos_plus_tests/pe_vmp3.exe > /tmp/t_out.txt 2>&1
check "VMProtect 3.x şüphesi" "v2 yeni: neoz VMP3 sezgiseli" /tmp/t_out.txt
# v2 yeni: imphash hesaplanıyor
$THANOS --json /tmp/thanos_plus_tests/pe_upx.exe > /tmp/t_out.txt 2>&1
grep -q '"imphash"' /tmp/t_out.txt && { PASS=$((PASS+1)); say "  ✓ v2 yeni: imphash raporlanıyor"; } || { FAIL=$((FAIL+1)); say "  ✗ HATA: imphash yok"; }
# v2 yeni: UPX PE magic kuralı (DIE InterestingThings)
$THANOS /tmp/thanos_plus_tests/pe_upx.exe > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: UPX" "v2 yeni: UPX PE tespiti" /tmp/t_out.txt

# 4b) HARDCORE motor doğrulamaları
say "[4b/7] HARDCORE motor doğrulamaları"
# T+ import-hash: NFD referansı d4fdcab1 = UPX 0.59-0.93 (LoadLibraryA+GetProcAddress)
$THANOS /tmp/thanos_plus_tests/pe_imphash_upx.exe > /tmp/t_out.txt 2>&1
check "d4fdcab1" "HARDCORE T+: NFD-doğrulanmış import konum-hash (UPX 0.59-0.93)" /tmp/t_out.txt
check "Import" "HARDCORE T+: import-hash motoru raporlanıyor" /tmp/t_out.txt
# H+ DosX UPX-yaşı yapı kuralı
$THANOS /tmp/thanos_plus_tests/pe_upxstruct.exe > /tmp/t_out.txt 2>&1
check "UPX" "HARDCORE H+: DosX UPX-yaşı bölüm düzeni" /tmp/t_out.txt
# pe-anomaly GERÇEK 5× formülü (v2'de 10× yanlıştı)
$THANOS /tmp/thanos_plus_tests/pe_size_mismatch.exe > /tmp/t_out.txt 2>&1
check "pe-anomaly formülü" "HARDCORE: pe-anomaly 5× formül düzeltmesi" /tmp/t_out.txt
# şifreli-PE kriptoanalizi (XOR anahtar kurtarma)
$THANOS /tmp/thanos_plus_tests/pe_encrypted.exe > /tmp/t_out.txt 2>&1
check "XOR-XNOR" "HARDCORE H+: şifreli gömülü PE kriptoanaliz (anahtar kurtarma)" /tmp/t_out.txt
check "kriptoanaliz" "HARDCORE H+: kriptoanaliz bulgusu" /tmp/t_out.txt
# FLOSS Go pclntab tespiti
$THANOS /tmp/thanos_plus_tests/go_pclntab.elf > /tmp/t_out.txt 2>&1
check "Go 1.18" "HARDCORE N+: Go pclntap tespiti (FLOSS)" /tmp/t_out.txt
# FLOSS Rust rustc tespiti
$THANOS /tmp/thanos_plus_tests/rust_marker.elf > /tmp/t_out.txt 2>&1
check "Rust 1.75.0" "HARDCORE N+: Rust rustc sürüm tespiti (FLOSS)" /tmp/t_out.txt
# kripto sabit katmanı (AES S-box)
$THANOS /tmp/thanos_plus_tests/crypto_aes.bin > /tmp/t_out.txt 2>&1
check "Kripto sabitleri tespit edildi" "HARDCORE T: kripto sabit katmanı (AES)" /tmp/t_out.txt
# DosX 227 girişli bölüm sözlüğü
$THANOS /tmp/thanos_plus_tests/pe_dosx_themida.exe > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: Themida" "HARDCORE H+: DosX bölüm sözlüğü (.themida)" /tmp/t_out.txt
# risk skoru raporlanıyor
$THANOS /tmp/thanos_plus_tests/pe_upxstruct.exe > /tmp/t_out.txt 2>&1
check "binscope modeli" "HARDCORE O+: binscope risk skoru" /tmp/t_out.txt
# --diff (Spinel)
$THANOS --diff tests/samples/hello_clean.elf tests/samples/hello_upx.elf > /tmp/t_out.txt 2>&1
check "toplam-varyasyon" "HARDCORE: --diff Spinel histogram uzaklığı" /tmp/t_out.txt
check "benzerlik" "HARDCORE: --diff blok raporu" /tmp/t_out.txt
# --gen-sig (packing-box)
$THANOS --gen-sig /tmp/thanos_plus_tests/pe_imphash_upx.exe /tmp/thanos_plus_tests/pe_imphash_upx.exe > /tmp/t_out.txt 2>&1
check "ÖNERİLEN İMZA" "HARDCORE: --gen-sig packing-box imza üretimi" /tmp/t_out.txt
# JSON'da HARDCORE alanları — thanos_pipe jsoncheck (python3 -c karşılığı)
$THANOS --json /tmp/thanos_plus_tests/pe_imphash_upx.exe > /tmp/t_out.txt 2>&1
$PIPE jsoncheck /tmp/t_out.txt --has risk_score --ge risk_score 0 --in-array engines key T+ --in-array engines key H+ --len votes 8 --has sss 2>/dev/null \
    && { PASS=$((PASS+1)); say "  ✓ JSON v5 alanları (risk/T+/H+/8 oy/sss)"; } \
    || { FAIL=$((FAIL+1)); say "  ✗ JSON v5 alanları eksik"; }

# 4b) GOD MOD SSS TIER öz-denetimi (56 vaka / 24 DEEP kategorisi)
say "[4b] GOD MOD SSS TIER öz-denetimi"
sss_out=$($THANOS sss --selftest 2>&1)
if echo "$sss_out" | grep -q "0 FAIL"; then
    sss_cnt=$(echo "$sss_out" | grep -oE "[0-9]+/56 PASS" | head -1)
    PASS=$((PASS+1)); say "  ✓ GOD MOD SSS TIER: $sss_cnt (DEEP 24 kategori)"
else
    FAIL=$((FAIL+1)); say "  ✗ SSS öz-denetiminde başarısız vaka var:"; echo "$sss_out" | grep FAIL | head -5
fi

# 5) yanlış pozitif kontrolü (sistem binary'leri)
say "[5/7] Yanlış pozitif kontrolü"
FP=0; N=0
for f in $(ls /usr/bin/* 2>/dev/null | head -60); do
    [ -f "$f" ] && { N=$((N+1)); c=$($THANOS "$f" 2>/dev/null | grep -c "PAKETLENMİŞ"); FP=$((FP+c)); }
done
if [ "$FP" -eq 0 ]; then PASS=$((PASS+1)); say "  ✓ sıfır yanlış pozitif ($N sistem dosyası)"
else FAIL=$((FAIL+1)); say "  ✗ HATA: $FP yanlış pozitif / $N dosya"; fi

# 6) kenar durumları
say "[6/7] Kenar durumları (crash koruması)"
printf '' > /tmp/t_empty.bin
head -c 100 /dev/urandom > /tmp/t_rand.bin
echo "metin" > /tmp/t_text.txt
head -c 2000000 /dev/urandom > /tmp/t_big.bin
for f in /tmp/t_empty.bin /tmp/t_rand.bin /tmp/t_text.txt /tmp/t_big.bin; do
    $THANOS "$f" > /tmp/t_out.txt 2>&1
    if [ $? -le 2 ]; then PASS=$((PASS+1)); say "  ✓ crash yok: $(basename $f)"
    else FAIL=$((FAIL+1)); say "  ✗ HATA: $(basename $f) crash"; fi
done
# JSON çıktı geçerliliği — thanos_pipe jsoncheck (Python'sız)
$THANOS --json tests/samples/hello_upx.elf > /tmp/t_out.txt 2>&1
$PIPE jsoncheck /tmp/t_out.txt 2>/dev/null && { PASS=$((PASS+1)); say "  ✓ JSON çıktısı geçerli (thanos_pipe jsoncheck)"; } || { FAIL=$((FAIL+1)); say "  ✗ JSON bozuk"; }
grep -q "imphash" /tmp/t_out.txt && { PASS=$((PASS+1)); say "  ✓ JSON v2 alanları (imphash)"; } || { FAIL=$((FAIL+1)); say "  ✗ JSON'da imphash yok"; }
grep -q "seg_profile" /tmp/t_out.txt && { PASS=$((PASS+1)); say "  ✓ JSON v2 alanları (seg_profile)"; } || { FAIL=$((FAIL+1)); say "  ✗ JSON'da seg_profile yok"; }
grep -q "protections" /tmp/t_out.txt && { PASS=$((PASS+1)); say "  ✓ JSON v2 alanları (protections)"; } || { FAIL=$((FAIL+1)); say "  ✗ JSON'da protections yok"; }

# 7) SÜREKLİLİK KANITI: C++ veri hattı yerleşik DB'leri birebir üretiyor mu?
#    (95 depo erişimi yoksa bu bölüm atlanır — PASS sayısını etkilemez)
say "[7/7] Süreklilik: saf C++ hattı ↔ yerleşik imza DB'leri"
if [ -d "${THANOS_DEV:-/nonexistent}" ]; then
    TMPD=$(mktemp -d)
    THANOS_DEV="$THANOS_DEV" $PIPE merge-userdb --dev "$THANOS_DEV" --thanos "$TMPD" \
        --yara-zip "$THANOS_DEV/K-atc__PEiD/data/rules.zip" >/dev/null 2>&1
    THANOS_DEV="$THANOS_DEV" $PIPE die-ep --dev "$THANOS_DEV" \
        --master "$TMPD/signatures/peid_master.sig" --out "$TMPD/signatures/die_ep_sigs.txt" >/dev/null 2>&1
    THANOS_DEV="$THANOS_DEV" $PIPE merge-userdb --dev "$THANOS_DEV" --thanos "$TMPD" \
        --yara-zip "$THANOS_DEV/K-atc__PEiD/data/rules.zip" >/dev/null 2>&1
    ok=1; n=0
    for f in die_ep_sigs.txt master_stats.json peid_master.sig; do
        n=$((n+1))
        cmp -s "$TMPD/signatures/$f" "signatures/$f" \
            || { ok=0; say "  ✗ süreklilik: $f farklı"; }
    done
    [ "$ok" = "1" ] && { PASS=$((PASS+n)); say "  ✓ $n DB bayt-özdeş yeniden üretildi (saf C++ hattı)"; } \
        || FAIL=$((FAIL+n))
    rm -rf "$TMPD"
else
    say "  (THANOS_DEV ayarlı değil — imza yeniden üretim kanıtı atlandı)"
    say "  (NOT: bayt-özdeşlik docs/FULL_CPP_MIGRATION.md'de Python-oracle'e karşı kanıtlandı)"
fi

say ""
say "=== SONUÇ: $PASS geçti, $FAIL kaldı ==="
[ $FAIL -eq 0 ] && say "TÜM TESTLER GEÇTİ ✓" || exit 1
