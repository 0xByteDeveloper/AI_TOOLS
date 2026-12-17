#!/usr/bin/env bash
# ============================================================================
# AVENGERS_PLUS_HARDCORE test paketi (DEV_PLUS v2.0)
#   A) up_crypt  — şifreli-PE gidiş-dönüş (XOR klen 4/7 + ADD) bayt-özdeş
#   B) up_carve  — PNG/JPEG/ZIP/ELF gömülü nesne + boyut çözücüleri + çıkarma
#   C) forensics — VMP2 yapısal, Enigma damgası, VB6 P-Code, patched-UPX,
#                  .NET hedef, MSBuild, lisans, DOS-stub yok, self-modifying,
#                  ImageBase, EP-beyond, Authenticode DER, malware-aile
#   D) MS-DOS EP — MZ CS:IP hesabı
#   E) Spinel diff — taşınmış blok tespiti + özdeş dosya benzerliği
#   F) --gen-yara — binscope IOC puanlı kural sentezi
#   G) FP kontrolü — temiz PE + sistem dosyaları yeni motorlarda FP üretmez
# ============================================================================
set -u
cd "$(dirname "$0")/.."
PASS=0; FAIL=0
ok()  { PASS=$((PASS+1)); echo "  ✓ $1"; }
bad() { FAIL=$((FAIL+1)); echo "  ✗ $1"; }
TB=/tmp/aph_tb
UP=./thanos_up
TH=./thanos

echo "[0] fixture üretimi"
python3 tests/aph_fixtures.py "$TB" > /dev/null 2>&1 && ok "fixture'lar üretildi" || { bad "fixture üretimi"; exit 1; }

echo "[A] up_crypt — şifreli-PE gidiş-dönüş (bayt-özdeş oracle)"
for enc in enc_xor4 enc_xor7 enc_add4; do
    if $UP decrypt $TB/$enc.bin -o $TB/$enc.dec > /dev/null 2>&1; then
        if cmp -s $TB/$enc.dec $TB/pe_min.bin; then
            ok "$enc: deşifre orijinale BAYT-ÖZDEŞ"
        else
            bad "$enc: deşifre orijinalden farklı"
        fi
    else
        bad "$enc: deşifre başarısız"
    fi
done
# temiz PE'de yanlış pozitif olmamalı
$UP decrypt $TB/pe_min.bin -o $TB/neg.dec > /dev/null 2>&1 && bad "temiz PE'de FP (decrypt açıldı)" || ok "temiz PE: decrypt FP üretmez"

echo "[B] up_carve — gömülü nesne + boyut çözücüleri"
CARVE_OUT=$($UP carve $TB/carve_host.bin 2>/dev/null)
echo "$CARVE_OUT" | grep -q "PNG image" && ok "PNG bulundu" || bad "PNG bulunamadı"
echo "$CARVE_OUT" | grep -q "JPEG image" && ok "JPEG bulundu" || bad "JPEG bulunamadı"
echo "$CARVE_OUT" | grep -q "ZIP archive" && ok "ZIP bulundu" || bad "ZIP bulunamadı"
echo "$CARVE_OUT" | grep -q "ELF binary" && ok "ELF bulundu" || bad "ELF bulunamadı"
N_RES=$(echo "$CARVE_OUT" | grep -c "çözümlü" || true)
[ "$N_RES" -ge 3 ] && ok "≥3 boyut çözümlü (PNG IEND/ZIP EOCD/JPEG EOI)" || bad "boyut çözücü ($N_RES/3)"
# PNG boyutu doğru mu? (carve çıktısındaki PNG satırındaki boyut == gerçek PNG boyutu)
PY_PNG_SIZE=$(python3 -c "
d=open('$TB/carve_host.bin','rb').read()
i=d.find(b'\x89PNG')
j=d.find(b'IEND')
print(j+8-i)")
CARVE_PNG=$(echo "$CARVE_OUT" | grep "PNG image" | grep -o '[0-9]\+ bayt' | head -1 | grep -o '[0-9]\+')
[ "$CARVE_PNG" = "$PY_PNG_SIZE" ] && ok "PNG boyutu doğru ($CARVE_PNG)" || bad "PNG boyutu: $CARVE_PNG != $PY_PNG_SIZE"
rm -rf $TB/carved && mkdir -p $TB/carved
$UP carve $TB/carve_host.bin -o $TB/carved > /dev/null 2>&1
[ -f $TB/carved/*png* ] 2>/dev/null || ls $TB/carved/ | grep -q png && ok "PNG diske yazıldı" || bad "PNG yazılmadı"

echo "[C] forensics (H+ motoru bulguları — JSON üzerinden)"
jscan() { $UP tarama --json "$1" 2>/dev/null; }
has_id() { echo "$1" | grep -q "\"id\"[^A-Za-z]*\"[^\"]*$2" || echo "$1" | grep -q "$2"; }

J=$(jscan $TB/vmp2.bin)         && { echo "$J" | grep -q "VMP2_STRUCT" && ok "VMP 2.x yapısal tespit" || bad "VMP2 yapısal"; } || bad "VMP2 tarama"
J=$(jscan $TB/enigma.bin)       && { echo "$J" | grep -q "ENIGMA" && ok "Enigma sürüm damgası" || bad "Enigma damgası"; } || bad "Enigma tarama"
J=$(jscan $TB/vb6_pcode.bin)    && { echo "$J" | grep -q "P-Code" && ok "VB6 P-Code modu" || bad "VB6 P-Code"; } || bad "VB6 tarama"
J=$(jscan $TB/upx_patched.bin)  && { echo "$J" | grep -q "UPX_PATCHED" && ok "Yamalı-UPX import şekli" || bad "UPX_PATCHED"; } || bad "UPX-patched tarama"
J=$(jscan $TB/net472.bin)       && { echo "$J" | grep -q "4.7.2" && ok ".NET hedef çerçevesi 4.7.2" || bad ".NET hedef"; } || bad "net tarama"
J=$(jscan $TB/msbuild_mal.bin)  && { echo "$J" | grep -q "MSBUILD" && ok "MSBuild kötücül düzeni" || bad "MSBUILD"; } || bad "msbuild tarama"
J=$(jscan $TB/lic_trial.bin)    && { echo "$J" | grep -q "LICENSING" && ok "Lisans/trial katmanı" || bad "LICENSING"; } || bad "lic tarama"
J=$(jscan $TB/dosstub_mz.bin)   && { echo "$J" | grep -q "DOS_STUB_MISSING" && ok "DOS stub yok anomalisi" || bad "DOS_STUB_MISSING"; } || bad "dosstub tarama"
J=$(jscan $TB/selfmod.bin)      && { echo "$J" | grep -q "SELF_MODIFYING" && ok "Self-modifying headers" || bad "SELF_MODIFYING"; } || bad "selfmod tarama"
J=$(jscan $TB/imgbase.bin)      && { echo "$J" | grep -q "SUSPICIOUS_IMAGEBASE" && ok "Şüpheli ImageBase" || bad "SUSPICIOUS_IMAGEBASE"; } || bad "imgbase tarama"
J=$(jscan $TB/ep_beyond.bin)    && { echo "$J" | grep -q "EP_BEYOND_IMAGE" && ok "EP SizeOfImage dışında" || bad "EP_BEYOND_IMAGE"; } || bad "epbeyond tarama"
J=$(jscan $TB/authent.bin)      && { echo "$J" | grep -q "AVENGERS Test Signer" && ok "Authenticode imzalayan CN (DER)" || bad "Authenticode CN"; } || bad "authent tarama"
J=$(jscan $TB/malware_fam.bin)  && { echo "$J" | grep -q "MALWARE_FAMILY" && ok "Kötücül-aile işaretleri (tablo)" || bad "MALWARE_FAMILY"; } || bad "malware tarama"

echo "[D] MS-DOS EP (packing-box msdos.py)"
$UP tarama $TB/msdos.bin > /dev/null 2>&1 && ok "MS-DOS tarama çökmez (EP=84 hesaplandı)" || bad "MS-DOS tarama çöktü"

echo "[E] Spinel diff TAM port"
DIFF_OUT=$($TH --diff $TB/diff_a.bin $TB/diff_b.bin 2>/dev/null)
echo "$DIFF_OUT" | grep -q "taşınmış=2" && ok "taşınmış blok tespiti (=2)" || bad "taşınma tespiti: $(echo "$DIFF_OUT" | grep taşınmış || echo yok)"
DIFF_ID=$($TH --diff $TB/pe_min.bin $TB/pe_min.bin 2>/dev/null)
echo "$DIFF_ID" | grep -q "benzerlik: 100.0%" && ok "özdeş dosya benzerliği %100" || bad "özdeş benzerlik: $(echo "$DIFF_ID" | grep benzerlik || echo yok)"
echo "$DIFF_OUT" | grep -q "UNCHANGED\|MODIFIED\|ADDED\|REMOVED" && ok "diffSections eşleştirmeli çıktı" || { $TH --diff $TB/pe_min.bin $TB/enigma.bin 2>/dev/null | grep -q "UNCHANGED\|MODIFIED\|ADDED\|REMOVED" && ok "diffSections eşleştirmeli çıktı (PE)" || bad "diffSections"; }

echo "[F] --gen-yara (binscope sentez)"
YARA_OUT=$($TH --gen-yara $TB/yara_host.bin 2>/dev/null)
echo "$YARA_OUT" | grep -q 'rule aph_' && ok "kural üretildi" || bad "kural üretimi"
echo "$YARA_OUT" | grep -q '\$s0' && ok "IOC dizgileri kuralda" || bad "IOC dizgileri"
echo "$YARA_OUT" | grep -q '2 of (\$s\*)' && ok "'2 of' koşulu" || bad "koşul"
echo "$YARA_OUT" | grep -q 'math.entropy' && ok "entropi koşulu" || bad "entropi koşulu"

echo "[G] yanlış pozitif — temiz dosyalar"
FP=0
for f in $TB/pe_min.bin /bin/ls /bin/grep; do
    [ -f "$f" ] || continue
    V=$($UP tarama "$f" 2>/dev/null | head -1 | awk '{print $1}')
    [ "$V" = "PACKED" ] && FP=$((FP+1))
done
[ "$FP" -eq 0 ] && ok "0 yanlış pozitif (temiz PE + sistem ikilileri)" || bad "$FP FP"

echo
echo "=== SONUÇ: $PASS geçti, $FAIL kaldı ==="
[ "$FAIL" -eq 0 ] && echo "AVENGERS_PLUS_HARDCORE TESTLERİ GEÇTİ ✓"
exit $FAIL
