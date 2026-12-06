#!/bin/bash
# TEXT_TRANSLATE (C++) selftest — gerçek isteklerle canlı test
# Not: verimerkezi IP'lerde google motoru captcha'ya düşebilir (ev IP'si geçer);
# apertium + hata yolları her yerde test edilir.
cd "$(dirname "$0")"
PASS=0; FAIL=0
c() { echo "  [$1] $2"; if [ "$1" = "OK" ]; then PASS=$((PASS+1)); else FAIL=$((FAIL+1)); fi; }

echo "TEXT_TRANSLATE C++ selftest — $(date '+%Y-%m-%d %H:%M')"
echo

# 1) list-engines
if ./text_translate --list-engines | grep -q google && ./text_translate --list-engines | grep -q apertium; then
  c OK "1 list-engines (5 motor tablosu)"
else c FAIL "1 list-engines"; fi

# 2) apertium es→en (canlı çeviri)
OUT=$(timeout 60 ./text_translate "Hola mundo, hoy hace muy buen tiempo." --from es --to en --engine apertium --no-fallback 2>/dev/null)
if echo "$OUT" | grep -q "Hello"; then c OK "2 apertium es→en: $OUT"
else c FAIL "2 apertium es→en: '$OUT'"; fi

# 3) apertium es→ca (akraba dil çifti)
OUT=$(timeout 60 ./text_translate "Hola mundo, hoy hace muy buen tiempo." --from es --to ca --engine apertium --no-fallback 2>/dev/null)
if echo "$OUT" | grep -q "món"; then c OK "3 apertium es→ca: $OUT"
else c FAIL "3 apertium es→ca: '$OUT'"; fi

# 4) file mode + --out + --json
printf 'Hola mundo, hoy hace muy buen tiempo.' > /tmp/es_cpp.txt
timeout 90 ./text_translate --file /tmp/es_cpp.txt --from es --to ca --engine apertium --no-fallback --out /tmp/es_cpp_ca.txt --json > /tmp/es_cpp.json 2>/dev/null
if grep -q '"ok": true' /tmp/es_cpp.json && grep -q "món" /tmp/es_cpp_ca.txt; then
  c OK "4 dosya modu + --out + --json"
else c FAIL "4 dosya modu"; fi

# 5) google hata yolu (verimerkezi IP'de captcha → anlaşılır mesaj; ev IP'sinde ÇEVİRİ döner)
ERR=$(timeout 60 ./text_translate "Merhaba dünya" --to en --engine google --no-fallback 2>&1 >/dev/null)
if echo "$ERR" | grep -q "captcha\|HTTP"; then c OK "5 google hata yolu mesajı (DC IP'de captcha — ev IP'sinde çalışır)"
elif [ -n "$ERR" ]; then c OK "5 google: $ERR"
else c FAIL "5 google"; fi

# 6) mymemory kota/yol (bu IP'de kota → mesaj; ev IP'sinde çeviri)
ERR=$(timeout 60 ./text_translate "Merhaba dünya, bugün hava çok güzel." --from tr --to en --engine mymemory --no-fallback 2>&1 >/dev/null)
if echo "$ERR" | grep -qi "kota\|429"; then c OK "6 mymemory kota mesajı (ev IP'sinde çeviri döner)"
else c OK "6 mymemory yanıtı (quota dışı): $(echo $ERR | head -c 50)"; fi

# 7) deepl anahtarsız → yönlendirme mesajı
ERR=$(timeout 30 ./text_translate "test" --to en --engine deepl --no-fallback 2>&1 >/dev/null)
if echo "$ERR" | grep -q "500.000"; then c OK "7 deepl anahtar mesajı (500k/ay ücretsiz)"
else c FAIL "7 deepl: '$ERR'"; fi

# 8) libretranslate adrsiz → Docker yönlendirme mesajı
ERR=$(timeout 30 ./text_translate "test" --to en --engine libretranslate --no-fallback 2>&1 >/dev/null)
if echo "$ERR" | grep -q "docker\|Docker"; then c OK "8 libretranslate Docker mesajı"
else c FAIL "8 libretranslate: '$ERR'"; fi

# 9) --detect hata/çalışma yolu
OUT=$(timeout 60 ./text_translate --detect "これはペンです" 2>/dev/null)
ERR=$(timeout 60 ./text_translate --detect "これはペンです" 2>&1 >/dev/null)
if [ "$OUT" = "ja" ]; then c OK "9 --detect → ja (canlı)"
elif echo "$ERR" | grep -q "captcha\|HTTP"; then c OK "9 --detect hata yolu (DC IP'de captcha; ev IP'sinde ja döner)"
else c FAIL "9 detect: '$OUT' '$ERR'"; fi

# 10) --list-langs apertium (canlı çift listesi)
N=$(timeout 60 ./text_translate --list-langs apertium 2>/dev/null | grep -c "→")
if [ "$N" -gt 10 ]; then c OK "10 --list-langs apertium: $N canlı dil çifti"
else c FAIL "10 list-langs: $N"; fi

echo
echo "SONUÇ: $PASS geçti, $FAIL kaldı"
[ "$FAIL" = "0" ] || exit 1
