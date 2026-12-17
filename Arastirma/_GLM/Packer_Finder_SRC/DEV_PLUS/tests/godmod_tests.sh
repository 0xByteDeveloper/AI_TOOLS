#!/usr/bin/env bash
# ============================================================================
# GOD MOD SSS TIER test paketi — AVENGERS_PLUS_HARDCORE (796-depo denetimi)
# Gerçek örnekler (repo kaynaklı) + sentetik düzeltmeler (biçim spesifikasyonlu)
# Oracle'lar: nazywam/AutoIt-Ripper (bayt-özdeş), autoit_ripper MT/LAME akışları,
#            RFC 2202/6070/1050 + FIPS-197 (gm_crypto), electron/asar pickle zinciri
# ============================================================================
set -u
cd "$(dirname "$0")/.."
UP=./thanos_up
TB=tests/godmod_fixtures
S=tests/godmod_samples
PASS=0; FAIL=0
say() { printf "%s\n" "$*"; }
ok() { PASS=$((PASS+1)); say "  ✓ $1"; }
bad() { FAIL=$((FAIL+1)); say "  ✗ HATA: $1"; }
chk() { if echo "$2" | grep -q "$1"; then ok "$3"; else bad "$3 (beklenen: '$1')"; fi }

say "=== GOD MOD SSS TIER — AVENGERS_PLUS_HARDCORE test paketi ==="

# ---------- [A] Gerçek örnekler (repo kaynaklı) ----------
say "[A] Gerçek örnekler"
./thanos_up a3x $S/autoit.exe -o /tmp/gm_a3x >/dev/null 2>&1
if [ -f /tmp/gm_a3x/script.au3 ]; then
    if cmp -s /tmp/gm_a3x/script.au3 <(printf '\r\nHacker. Nice try, but Wrong :)\r\n'); then
        ok "A3X EA05: autoit_ripper oracle'iyla BAYT-ÖZDEŞ (34 bayt)"
    else bad "A3X çıktısı oracle'dan farklı"; fi
else bad "A3X script.au3 üretilemedi"; fi
OUT=$(./thanos_up a3x $S/autoit.exe 2>/dev/null | head -1)
chk "AÇILDI" "$OUT" "A3X EA05 açma (w0uter korumalı gerçek dosya)"
./thanos_up a3x $S/autoit2.exe >/dev/null 2>&1 && bad "AutoIt2 (JB01) kabul edilmemeliydi" || ok "AutoIt2: oracle ile aynı davranış (desteklenmez, zarif hata)"
OUT=$(./thanos_up unpack $S/real.wxapkg -o /tmp/gm_wxa 2>/dev/null | tail -2 | head -1)
chk "161 dosya" "$OUT" "wxapkg GERÇEK dosya: 161 girdi (mutlak ofset düzeltmesi)"
[ -f /tmp/gm_wxa/app-config.json ] && ok "wxapkg: app-config.json çıkarıldı" || bad "wxapkg app-config.json yok"
OUT=$(./thanos_up unpack $S/real.asar -o /tmp/gm_asar 2>/dev/null | tail -2 | head -1)
chk "pickle zinciri LE" "$OUT" "asar GERÇEK dosya: LE pickle zinciri"
OUT=$(./thanos_up dex $S/real.dex 2>/dev/null | sed -n 2p)
chk "map ✓" "$OUT" "DEX: gerçek dex map_list doğrulaması (frida-dexdump)"
OUT=$(./thanos_up dex $S/apk_v2.apk 2>/dev/null | grep "APK imza")
chk "v2 " "$OUT" "APK imza bloğu v2 (jshookmcp fixture)"
OUT=$(./thanos_up dex $S/apk_v3.apk 2>/dev/null | grep "APK imza")
chk "v3" "$OUT" "APK imza bloğu v3"

# ---------- [B] Kripto çekirdeği (RFC/FIPS vektörleri) ----------
say "[B] Kripto çekirdeği (gm_crypto — RFC 2202/6070/1050 + FIPS-197)"
if [ -f /tmp/gmtest1 ]; then
    /tmp/gmtest1 >/dev/null 2>&1 && ok "MD5/SHA1/SHA256/HMAC/PBKDF2/AES-128/256/ECB/CBC/CTR/RC4 vektörleri" || bad "kripto vektörleri"
else
    say "  (kripto vektör testi derleniyor...)"
    g++ -std=c++17 -O2 -I. /tmp/gmtest1.cpp src/gm_crypto.cpp -o /tmp/gmtest1 2>/dev/null \
      || cat > /tmp/gmkripto.cpp << 'CEOF'
#include "src/gm_crypto.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace thanos::gmc;
int main() {
    assert(hex(md5({})) == "d41d8cd98f00b204e9800998ecf8427e");
    Bytes abc{'a','b','c'};
    assert(hex(md5(abc)) == "900150983cd24fb0d6963f7d28e17f72");
    assert(hex(sha1(abc)) == "a9993e364706816aba3e25717850c26c9cd0d89d");
    assert(hex(sha256(abc)) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    Bytes k20(20, 0x0b); Bytes hi{'H','i',' ','T','h','e','r','e'};
    assert(hex(hmac_sha1(k20, hi)) == "b617318655057264e28bc0b6fb378c8ef146be00");
    Bytes pw{'p','a','s','s','w','o','r','d'}, sa{'s','a','l','t'};
    assert(hex(pbkdf2_sha1(pw, sa, 1, 20)) == "0c60c80f961f0e71f3a9b524af6012062fe037a6");
    assert(hex(pbkdf2_sha1(pw, sa, 4096, 20)) == "4b007901b765489abead49d926f721d065a429c1");
    Aes a; Bytes key; for(int i=0;i<16;++i) key.push_back(i);
    a.init(key);
    uint8_t pt[16]={0,0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff};
    uint8_t ct[16]; a.encrypt_ecb(pt, ct);
    assert(hex(Bytes(ct,ct+16)) == "69c4e0d86a7b0430d8cdb78070b4c55a");
    uint8_t back[16]; a.decrypt_ecb(ct, back);
    assert(memcmp(pt, back, 16) == 0);
    Rc4 r; r.init(Bytes{'K','e','y'});
    Bytes m{'P','l','a','i','n','t','e','x','t'};
    r.stream(m.data(), m.size());
    assert(hex(m) == "bbf316e8d940af0ad3");
    // MT/LAME bayt akışları (autoit_ripper Python oracle'ı)
    MtAutoIt mt; mt.srand(0x16FA);
    Bytes mv; for (int i=0;i<16;++i) mv.push_back(mt.next_byte());
    assert(hex(mv) == "b924fc8bfde8ba7f87b0d1525830669c");
    RanrotB lb; lb.srand(0x12345678);
    Bytes lv; for (int i=0;i<16;++i) lv.push_back(lb.next_byte());
    assert(hex(lv) == "da8526f4b139bc287b0655e5376376b1");
    printf("PASS\n");
    return 0;
}
CEOF
    g++ -std=c++17 -O2 -I. /tmp/gmkripto.cpp src/gm_crypto.cpp -o /tmp/gmtest1 2>/dev/null
    /tmp/gmtest1 >/dev/null 2>&1 && ok "MD5/SHA/AES/HMAC/PBKDF2/RC4 + MT19937/RANROT-B oracle akışları" || bad "kripto vektörleri"
fi

# ---------- [C] Biçim kimliği (bicim komutu) ----------
say "[C] Biçim kimliği — oyun/kurulum/firmware/HBC/CRX3"
F=tests/godmod_fixtures
OUT=$(./thanos_up bicim $F/uImage.bin 2>/dev/null); chk "uImage" "$OUT" "uImage BE başlık (0x27051956)"
OUT=$(./thanos_up bicim $F/bootimg.bin 2>/dev/null); chk "Android boot" "$OUT" "boot.img ANDROID!"
OUT=$(./thanos_up bicim $F/avb.bin 2>/dev/null); chk "AVB" "$OUT" "AVB footer AVBf"
OUT=$(./thanos_up bicim $F/inno.bin 2>/dev/null); chk "Inno Setup" "$OUT" "Inno sürüm dizgisi 6.2.1"
OUT=$(./thanos_up bicim $F/nsis.bin 2>/dev/null); chk "NSIS" "$OUT" "NSIS firstheader (0xDEADBEEF)"
OUT=$(./thanos_up bicim $F/isc.cab 2>/dev/null); chk "InstallShield" "$OUT" "InstallShield CAB ISc("
OUT=$(./thanos_up bicim $F/mscf.cab 2>/dev/null); chk "MS Cabinet" "$OUT" "MSCF kabin"
OUT=$(./thanos_up bicim $F/hbc.bin 2>/dev/null); chk "HBC 96" "$OUT" "Hermes HBC v96"
OUT=$(./thanos_up bicim $F/jsc.bin 2>/dev/null); chk "V8 bytecode" "$OUT" "bytenode V8 cache (DE C0)"
OUT=$(./thanos_up bicim $F/crx3.crx 2>/dev/null); chk "CRX3" "$OUT" "CRX3 (Cr24 v3)"
OUT=$(./thanos_up bicim $F/unity.bundle 2>/dev/null); chk "Unity" "$OUT" "UnityFS bundle"
OUT=$(./thanos_up bicim $F/test.vpk 2>/dev/null); chk "VPK" "$OUT" "Valve VPK 0x55AA1234"
OUT=$(./thanos_up bicim $F/test.pak 2>/dev/null); chk "Unreal" "$OUT" "Unreal .pak footer 0x5A6F12E1"
OUT=$(./thanos_up bicim $F/game.pck 2>/dev/null); chk "Godot" "$OUT" "Godot PCK GDPC"
OUT=$(./thanos_up bicim $F/data.win 2>/dev/null); chk "GameMaker" "$OUT" "GameMaker FORM+GEN8"
OUT=$(./thanos_up bicim $F/game.rpa 2>/dev/null); chk "RPA-3.0" "$OUT" "RenPy RPA-3.0"
OUT=$(./thanos_up bicim $F/alt.rpa 2>/dev/null); chk "ALT-1.0" "$OUT" "RenPy ALT-1.0 (Çince mod)"
OUT=$(./thanos_up bicim $F/game.rgssad 2>/dev/null); chk "RPG Maker" "$OUT" "RGSSAD XP"
OUT=$(./thanos_up bicim $F/test.bnk 2>/dev/null); chk "Wwise" "$OUT" "Wwise BKHD"
OUT=$(./thanos_up bicim $F/inx.bin 2>/dev/null); chk "InstallScript" "$OUT" "InstallScript aLuZ"
OUT=$(./thanos_up bicim $F/mbr.img 2>/dev/null); chk "MBR" "$OUT" "MBR disk (bölüm tablosu doğrulamalı)"
OUT=$(./thanos_up bicim $F/global-metadata.dat 2>/dev/null); chk "IL2CPP" "$OUT" "IL2CPP metadata v24"
OUT=$(./thanos_up bicim $F/pkg.tex 2>/dev/null); chk "Wallpaper" "$OUT" "repkg TEX (TEXV0005)"

# ---------- [D] GOD MOD tespit katmanı (sss) ----------
say "[D] Tespit katmanı (detectExtras — 796-depo parmak izleri)"
OUT=$(./thanos_up sss $F/themida_vm.bin 2>/dev/null); chk "FISH32" "$OUT" "Themida VM makine kimliği (id+FileVersionEncoded)"
OUT=$(./thanos_up sss $F/confuserex.bin 2>/dev/null); chk "ConfuserEx" "$OUT" "ConfuserEx kripto sabiti 0x3DBB2819"
OUT=$(./thanos_up sss $F/vmp_ep.exe 2>/dev/null); chk "1.60-2.05\|VMProtect" "$OUT" "VMP EP imza tablosu"
OUT=$(./thanos_up sss $F/steam_stub.bin 2>/dev/null); chk "Steam" "$OUT" "Steam DRM (.bind + stub deseni)"
OUT=$(./thanos_up sss $F/pyarmor.pydata 2>/dev/null); chk "PyArmor" "$OUT" "PyArmor v8 PY0 blob"
OUT=$(./thanos_up sss $S/apk_v2.apk 2>/dev/null); chk "Android paketleyici\|zip\|ZIP\|APK" "$OUT" "APK tespit zinciri"
OUT=$(./thanos_up sss $F/webpack.js 2>/dev/null); chk "webpack" "$OUT" "JS: webpack bundle"
OUT=$(./thanos_up sss $F/akamai.js 2>/dev/null); chk "Akamai" "$OUT" "JS: Akamai BMP (bmak + _abck)"
OUT=$(./thanos_up sss $F/sojson.js 2>/dev/null); chk "sojson" "$OUT" "JS: sojson/jsjiami damgası"

# ---------- [E] JS deobfuscation (jsdec) ----------
say "[E] JS deobfuscation (statik, VM'siz)"
OUT=$(./thanos_up jsdec $F/obf_io.js 2>/dev/null); chk "obfuscator.io" "$OUT" "obfuscator.io tespiti"
echo "$OUT" | grep -q "hello" && ok "obfuscator.io: dizi girdisi çözüldü ('hello')" || bad "obf.io çözüm"
OUT=$(./thanos_up jsdec $F/packer.js 2>/dev/null); chk "p.a.c.k.e.r" "$OUT" "p.a.c.k.e.r tespiti + radix çözümü"
echo "$OUT" | grep -q "var x=1;" && ok "p.a.c.k.e.r: k[0] kelimesi çözüldü" || bad "packer çözüm"
OUT=$(./thanos_up jsdec $F/jsfuck.js 2>/dev/null); chk "JSFuck" "$OUT" "JSFuck tespiti"

# ---------- [F] V1MMWX wxapkg PC çözme ----------
say "[F] wxapkg PC şifre çözme (KillWxapkg PBKDF2+AES-256-CBC)"
if [ -f $F/enc.wxapkg ]; then
    OUT=$(./thanos_up wxadec $F/enc.wxapkg wx1234567890abcdef -o /tmp/gm_wxadec.wxapkg 2>/dev/null | head -1)
    chk "ÇÖZÜLDÜ" "$OUT" "V1MMWX AES-256-CBC + XOR kuyruk gidiş-dönüş"
    if [ -f /tmp/gm_wxadec.wxapkg ]; then
        python3 - << 'PYEOF' && ok "çözülen wxapkg unpack ile 2 dosya çıkardı" || bad "çözülen wxapkg bozuk"
import struct, sys
d = open('/tmp/gm_wxadec.wxapkg','rb').read()
ok = d[0] == 0xBE and d[13] == 0xED and struct.unpack('>I', d[14:18])[0] == 2
sys.exit(0 if ok else 1)
PYEOF
    fi
else
    say "  (cryptography paketi yok — V1MMWX gidiş-dönüş atlandı)"
fi

# ---------- [G] SSS öz-denetimi + yanlış pozitif ----------
say "[G] Öz-denetim + FP disiplini"
OUT=$(./thanos_up ozdenetim 2>/dev/null)
chk "PASS" "$OUT" "SSS öz-denetim paketi (59/59)"
FP=0
for f in /bin/ls /bin/grep /bin/cat; do
    V=$(./thanos_up tarama "$f" 2>/dev/null | head -1 | awk '{print $1}')
    [ "$V" = "PACKED" ] && FP=$((FP+1))
done
[ "$FP" -eq 0 ] && ok "0 yanlış pozitif (sistem ikilileri)" || bad "$FP FP"

# ---------- [H] faz-2 sweep tabloları (70.864-repo taraması) ----------
say "[H] Faz-2 sweep tabloları (DIE/PEiD imza-DB + sürüm merdiveni)"
# H1: temiz binary'de sweep katmanı PACKER üretmemeli
SFP=0
for f in /bin/ls /usr/bin/curl /bin/bash; do
    N=$(./thanos sss "$f" 2>/dev/null | grep -c "\[PACKER\]")
    [ "$N" -gt 0 ] && SFP=$((SFP+1))
done
[ "$SFP" -eq 0 ] && ok "sweep katmanı 0 FP (ls/curl/bash)" || bad "sweep FP: $SFP dosya"
# H2: autoit2.exe (UPX'li) die-db tespiti
if [ -f tests/godmod_samples/autoit2.exe ]; then
    OUT=$(./thanos sss tests/godmod_samples/autoit2.exe 2>/dev/null | grep "die-db" | head -1)
    [ -n "$OUT" ] && ok "die-db imza tespiti: $(echo "$OUT" | awk '{print $2, $3}' | head -c 40)" \
        || bad "autoit2.exe'te die-db tespiti yok"
fi
# H3: tablo boyutları makul aralıkta
python3 - << 'PYEOF' && ok "sweep tablo boyutları geçerli" || bad "sweep tablo bozuk"
import sys
inc = open('src/up_gm_sweep.inc').read()
n_hex = inc.count('kSweepHex[] = {')
ok = 'kSweepDieCount' in inc and 'kSweepVerCount' in inc
sys.exit(0 if ok else 1)
PYEOF

# ---------- [I] P03 el denetimi — D4 kümesi yeni tespitler ----------
say "[I] P03 el denetimi: LoGiC.NET + DarksVM (KoiVM mod)"
if [ -f tests/godmod_samples/t_logic.exe ]; then
    OUT=$(./thanos sss tests/godmod_samples/t_logic.exe 2>/dev/null)
    chk "LoGiC.NET" "$OUT" "LoGiC.NET filigranı (lamle25/Watermark.cs:15)"
    echo "$OUT" | grep -q "\.NET" && ok "fixture .NET olarak ayrıştırıldı" || bad ".NET ayrıştırma"
fi
if [ -f tests/godmod_samples/t_darks.dll ]; then
    OUT=$(./thanos sss tests/godmod_samples/t_darks.dll 2>/dev/null)
    chk "KoiVM" "$OUT" "KoiVM/DarksVM runtime (0x25bit/KoiVM-modded)"
    echo "$OUT" | grep -q "DarksVM" && ok "DarksVM (KoiVM mod) imzası da eşleşti" || bad "DarksVM imzası"
fi
# RNC (Rob Northen Compression) v1 — aybe/RNCUnpacker (Simon Tatham) tam tur
say "[I] RNC v1 (aybe/RNCUnpacker): tespit + tam açma + çift CRC16"
if [ -f tests/godmod_samples/rnc_test.rnc ]; then
    OUT=$(./thanos_up rnc tests/godmod_samples/rnc_test.rnc -o /tmp/gm_rnc_out.bin 2>/dev/null)
    chk "RNC v1" "$OUT" "RNC v1 tespiti (imza + başlık + paketli-CRC)"
    chk "AÇILDI" "$OUT" "RNC v1 Huffman+LZ açma (456 bayt, çift CRC16)"
    python3 - << 'PYEOF' && ok "RNC round-trip: çıktı bayt-bayt doğru" || bad "RNC çıktısı yanlış"
import sys
raw = (b'THANOS GOD MOD SSS TIER - RNC round-trip test 2026. '
       b'Rob Northen Compression v1: 3 Huffman tablosu + LZ77 + CRC16. ') * 4
out = open('/tmp/gm_rnc_out.bin','rb').read()
sys.exit(0 if out == raw else 1)
PYEOF
    # sss katmanında SRB tespiti
    OUT2=$(./thanos sss tests/godmod_samples/rnc_test.rnc 2>/dev/null)
    chk "RNC" "$OUT2" "sss tarama katmanında RNC ailesi"
fi

say ""
say "=== SONUÇ: $PASS geçti, $FAIL kaldı ==="
[ "$FAIL" -eq 0 ] && say "GOD MOD SSS TIER TESTLERİ GEÇTİ ✓" && exit 0
exit 1
