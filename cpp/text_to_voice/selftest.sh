#!/usr/bin/env bash
# selftest.sh — TEXT_TO_VOICE C++ canlı öz-test (anahtarsız motorlar)
# Kullanım: ./selftest.sh [binary_yolu]   (öntanımlı: ./text_to_voice)
set -u
BIN="${1:-./text_to_voice}"
OUT=$(mktemp -d /tmp/ttv_cpp_XXXXXX)
pass=0; fail=0

t() {  # t <ad> <argümanlar...>
    local name="$1"; shift
    if timeout 120 "$BIN" "$@" --out "$OUT/$name" >"$OUT/$name.json" 2>"$OUT/$name.err"; then
        local b=$(stat -c%s "$OUT/$name" 2>/dev/null || echo 0)
        echo "  [OK ] $name ($b bayt)"
        pass=$((pass+1))
    else
        echo "  [HATA] $name — $(head -c120 "$OUT/$name.err")"
        fail=$((fail+1))
    fi
}

echo "TEXT_TO_VOICE C++ selftest — binary: $BIN"
echo "  [OK ] --list-engines:" && "$BIN" --list-engines | head -9 && true

t edge_tr   "Merhaba! Bu bir metin seste dönüştürme kalite testidir. Türkçe konuşuyoruz." --engine edge --voice tr-TR-AhmetNeural
t edge_en   "Hello! This is a quality test for free text to speech engines." --engine edge --voice en-US-AriaNeural
t gtrans_tr "Merhaba, Google klasik motor testi ücretsiz." --engine gtranslate --lang tr
t ttsmp3    "Merhaba, ttsmp3 Filiz ses testi." --engine ttsmp3 --voice Filiz
t espeak_en "Hello offline espeak test" --engine espeak
t auto_tr   "Merhaba! Otomatik motor seçim testi." # auto zinciri

echo
echo "SES LİSTESİ (edge):"
n=$("$BIN" --list-voices edge 2>/dev/null | wc -l)
if [ "$n" -gt 100 ]; then echo "  [OK ] $n ses listelendi"; else echo "  [HATA] yalnız $n ses listelendi"; fail=$((fail+1)); fi

echo
echo "SONUÇ: $pass başarılı, $fail hatalı — kanıt: $OUT"
[ "$fail" -eq 0 ]
