# GOD_SSS_TIER — VMProtect 3.5.1 → 3.9.4 Yükseltme Projesi

**Sürüm:** V337 (2026-11-27) · **Temel:** universalObfusPublicSrc (3.5.1 temiz kaynak)
**Hedef:** 3.5.1 motorunu davranışsal olarak 3.9.4'e yaklaştırmak — askeri titizlikle,
her nokta izole + ölçülmüş + kapalı-döngü doğrulanmış.

## Bu depoda ne var

| Öğe | Açıklama |
|---|---|
| `src_patched/` | YAMALI TAM KAYNAK AĞACI (125 yama noktası) — temiz 3.5.1 + V312-V337 zinciri |
| `vmp_3.5.1_yamali_3.9.4_kaynak_V337.zip` | Aynı ağacın zip'i (sandbox recycle sigortası) |
| `bin/vmprotect_con` | DERLENMİŞ Linux-native konsol motoru (19,5 MB, g++ 14) |
| `build_v337.sh` | Derleme betiği (19 kaynak + üçüncü-parti) |
| `yama_kayitlari.json` | 125 noktalık yama envanteri (dosya+etiket) |
| `v337_kanit/` | Kapalı-döngü kanıtları (uretim + parite ölçümleri) |
| `V337_raporu.md` | Tur raporu |

## Derleme (Linux)

```bash
# üçüncü-parti (bir kez):
cd src_patched/third-party/lua && gcc -c -O2 -fPIC -DLUA_USE_LINUX <çekirdek *.c> && ar rcs liblua.a *.o
cd ../lzma && gcc -c -O2 -fPIC -D_7ZIP_ST Alloc.c LzFind.c LzmaEnc.c && g++ -c -O2 -fPIC -D_7ZIP_ST -w LzmaDecode.cc && ar rcs liblzma_vmp.a *.o
cd ../tinyxml && g++ -c -O2 -fPIC -DTIXML_USE_STL -include cassert -include cstring -include cstdlib -include sstream -w tinyxml.cpp tinyxmlparser.cpp tinyxmlerr.cpp tinystr.cpp && ar rcs libtinyxml.a *.o
cd ../demangle && gcc -c -O2 -fPIC -D_DEBUG -DBOOL=int -DTRUE=1 -DFALSE=0 -D_strdup=strdup -D_stricmp=strcasecmp -D_strnicmp=strncasecmp -include setjmp.h -include string.h -include stdlib.h -include stdio.h -include assert.h -include stdarg.h -include ctype.h -w undname.c unmangle.c cp-demangle.c && ar rcs libdemangle.a *.o
# motor:
bash build_v337.sh                    # 19/19 kaynak + core.a
# link (betiğin görece-yol hatası varsa elle):
g++ -std=c++11 -O2 -w -include vmpcompat/msvc_macros.h -include precompiled.h \
  -DTIXML_USE_STL -DSPV_LIBRARY -DFFI_BUILDING -DNDEBUG -DVMP_GNU -DDEMO \
  -Ivmpcompat -I. -I./core -I./third-party/libffi -I./runtime -o bin/vmprotect_con \
  VMProtectCon/console.cc VMProtectCon/main.cc sdk/sdk.cc vmpbuild_patched/bin/core.a \
  third-party/lua/liblua.a third-party/lzma/liblzma_vmp.a third-party/tinyxml/libtinyxml.a \
  third-party/demangle/libdemangle.a third-party/libcrypto64.a third-party/libffi/libffi64.a \
  -no-pie -ldl -lpthread -lzstd -lz
```

## Konsol anahtarları (3.9.4 parite seti)

```
-vm <0|1>   VM 2.X modu          -vi <1-10>  instances
-vc <0-100> VM Complexity        -rs <seed>  deterministik tohum
-ss <0|1>   Shadow Stack         -pd <0|1>   .pdata obfuscasyon (nokta 112/113)
-et <0|1>   early-thunk: veri-referanslı import gizleme (nokta 114)
-de <0|1>   bytecode şifresi zorla — cpEncryptBytecode (nokta 115; DEMO'da kapalı,
            resmî 3.9.4'te yalnız lisans başarısıyla açılır)
```

## Yama noktalarının haritası (88 → 125)

- **1-88 (V312-V335):** rastgele bölüm adları (maske), VM seçenekleri (Version/
  Instances/Complexity/RandomSeed), fonksiyon Complexity, determinizm (betik-sonrası
  tohum), Lua API, konsol anahtarları, Qt GUI property editor, Shadow Stack,
  mutasyon jmp→push/ret CET kapısı
- **112/113 (V336):** .pdata obfuscasyon kapısı + -pd
- **114 (V337):** ioValueThunk — `mov reg,[IAT]` veri-referansları da thunk'a girer
  (`-et 1`): **0x105A `48 8b 3d` → `e8`, 0x1E45 `48 8b 1d` → `55 e8`** — resmî 3.9.4
  early-thunk deseniyle birebir (V334'ün 66-blok analizindeki K5 ailesi kapandı)
- **115 (V337):** `-de 1` → `options.flags |= cpEncryptBytecode` — .FYP/loader
  şifrelemesinin ANAHTARI: resmî 3.9.4'te bu bit yalnız lisans kontrolü
  (`VMProtectGetSerialNumberState() == SERIAL_STATE_SUCCESS`, core.cc:1802) geçince
  açılıyordu; DEMO derlemelerde kapalıydı. -de 1 ile zorlanınca dosya +%52 büyür,
  .vmp0 şifre-çözme fazı kazanır (V323'ün "ilk ~46 komut = decrypt fazı" bulgusunun
  motor karşılığı)

## Kapalı döngü (her varyantta ölçüldü)

```
üretilen pack'li ALL → TersineCevirici unpack-tam → OEP 0x13B0 32/32 ✓
et0 = pd0 = a = b (MD5)      → yan etki sıfır (izolasyon)
pd1: 12.036 bayt fark (.vmp2 paketi içinde) — yalnız .pdata XOR
et1: 3 erken-bölge bloğu e8-thunk'a döndü (0x105A/0x1332/0x1E45) ✓
de1: 1.918.976 B (+%52) — şifreli bytecode; OEP 32/32 yine doğrulandı
```

## Dürüst eksikler (sonraki tur)

1. **e8+5e birebir üretim** (nokta 114-v2): 3.9.4 veri-thunk'ı `e8 rel32` + `5e` (pop)
   ile değeri yığından alır; bizim üretim push+call ailesini kullanıyor — semantik
   eşdeğer, bayt-birebir değil
2. **Rolling-key .pdata** (112-v2): 3.9.4 decode sonrası da rastgele görünür;
   bizim sabit-XOR decode'da kaybolur
3. **Qt GUI**: sandbox'ta qmake/moc yok — yamalı kaynakta hazır, derleme Windows/MSVC
   gerektirir
4. **sürüm dizesi**: temiz zip'in version.h'si "1.0.0" basıyor (3.5.1 değil) —
   kozmetik, işlevi etkilemiyor

## Kanıt zinciri

V312-V337 turlarının tamamı: MyRepo (`WORKLOG2.md` §50-§59) + MVP_REVERSE +
TersineCevirici (devirtualizer tarafı). Olgun vaka dosyası: `3_9_4_ALL.md`.
