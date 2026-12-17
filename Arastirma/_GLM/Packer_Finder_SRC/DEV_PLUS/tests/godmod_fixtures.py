#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""GOD MOD SSS TIER — test varlıkları üretici (sentetik düzeltmeler).
Gerçek örnekler tests/godmod_samples/ altında (repo kaynaklı); burada yalnız
sentetik biçim düzeltmeleri üretilir. Her düzeltme biçim spesifikasyonuna göre
INŞA edilir (kaynak repo spec_*.md dosyalarında kanıtlı)."""
import struct, os, sys, json, hashlib

OUT = sys.argv[1] if len(sys.argv) > 1 else "tests/godmod_fixtures"
os.makedirs(OUT, exist_ok=True)

def w(name, data):
    with open(os.path.join(OUT, name), "wb") as f:
        f.write(data)

# ---- uImage (64B BE başlık, os=1 Linux, cpu=2 ARM, comp=3 LZMA)
hdr = struct.pack('>IIIIIIIBBBB', 0x27051956, 0, 0, 16, 0x8000, 0x8000, 0, 1, 2, 1, 3)
hdr += b'godmod-test'.ljust(32, b'\0')
w('uImage.bin', hdr + b'\xde\xad\xbe\xef' * 4)

# ---- Android boot.img v3
b = b'ANDROID!' + struct.pack('<IIIIIIII', 16, 32, 0, 1580, 0, 0, 0, 3) + b'\0' * (1536) + struct.pack('<I', 0)
w('bootimg.bin', b + b'KERNEL!' + b'\0' * 9 + b'RAMDIS!' + b'\0' * 17)

# ---- AVB footer (son 64 bayt: magic AVBf, vbmeta@0x100, boyut 0x200)
img = b'\xde\xad' * 0x100 + b'AVB0' + struct.pack('>I', 1) + b'\0' * 0x1fc
foot = b'AVBf' + struct.pack('<II', 1, 0) + struct.pack('<QQ', 0x200, 0x100) + struct.pack('<Q', 0x200) + b'\0' * 28
w('avb.bin', img + foot)

# ---- D-Link SHRS (AES-128-CBC sabit anahtar — moria scheme.cpp; çözüm doğrulaması uImage)
# şifrele tarafını Python'un saf AES'i yok — onun yerine doğrulama yanlış anahtarla
# "çözülemedi" yolunu test eden bir düzeltme + gerçek anahtarla üretilmiş sabit
# (moria sabitleriyle üretmek için openssl kullanılamaz; bu düzeltme yalnız magic tespiti test eder)
w('shrs.bin', b'SHRS' + b'\0' * 4 + struct.pack('>I', 64) + b'\0' * 8 + b'\xde\xad' * 32)

# ---- Inno Setup sürüm dizgisi
w('inno.bin', b'\0' * 0x30 + struct.pack('>I', 0x6F6E6E49) + struct.pack('<I', 0x100) + struct.pack('<I', ~0x100 & 0xFFFFFFFF)
  + b'Inno Setup Setup Data (6.2.1) (u)' + b'\0' * 80)

# ---- NSIS firstheader
fh = struct.pack('<I', 0x03)  # flags: uninstall
fh += struct.pack('<I', 0xDEADBEEF)
fh += struct.pack('<III', 0x6C6C754E, 0x74666F73, 0x74736E49)
fh += struct.pack('<II', 0x400, 0x10000)
w('nsis.bin', b'\0' * 512 + fh + b'\xde\xad' * 64)

# ---- InstallShield CAB (ISc( + version)
isc = b'ISc(' + struct.pack('<I', (1 << 24) | (2 << 12) | 5) + struct.pack('<I', 0) + struct.pack('<II', 0x100, 0x50)
w('isc.cab', isc + b'\0' * 64)

# ---- MS Cabinet (MSCF)
mscf = b'MSCF' + struct.pack('<III', 0, 0x1000, 0) + struct.pack('<II', 0, 0) + struct.pack('<HH', 1, 0)
w('mscf.cab', mscf + b'\0' * 60)

# ---- InstallScript .inx (aLuZ)
w('inx.bin', b'aLuZ' + b'\0' * 120)

# ---- HBC 96 (magic + sürüm + SHA1 altbilgi dosya uzunluğu = fileLength)
body = struct.pack('<Q', 0x1F1903C103BC1FC6) + struct.pack('<I', 96) + b'\0' * 20 + struct.pack('<I', 0) + struct.pack('<I', 0)
body += b'\0' * 24  # ~64 bayt başlık
flen = len(body) + 20
body = body[:32] + struct.pack('<I', flen) + body[36:]
w('hbc.bin', body + hashlib.sha1(body).digest())

# ---- bytenode V8 cache (00 01 + DE C0)
w('jsc.bin', struct.pack('<H', 1) + struct.pack('<H', 0xC0DE) + struct.pack('<I', 0xDEADBEEF) + b'\0' * 40)

# ---- CRX3
w('crx3.crx', b'Cr24' + struct.pack('<I', 3) + struct.pack('<I', 16) + b'\x08\x01\x12\x04test' + b'PK\x03\x04' + b'\0' * 30)

# ---- UnityFS
u = b'UnityFS\x00' + struct.pack('<q', 0) + struct.pack('<i', 4) + struct.pack('<i', 8) + struct.pack('<I', 0x82)  # LZMA + info-sonda
w('unity.bundle', u + b'\0' * 64)

# ---- VPK
w('test.vpk', struct.pack('<III', 0x55AA1234, 2, 0x100) + b'\0' * 64)

# ---- Unreal pak footer (son 44 bayt)
pak = b'\0' * 0x100
pak += struct.pack('<I', 0x5A6F12E1) + struct.pack('<I', 7) + struct.pack('<qq', 0, 0x40) + b'\0' * 20
w('test.pak', pak)

# ---- Godot PCK v2 (GDPC + 2 + flags + filesBase)
g = b'GDPC' + struct.pack('<i', 2) + struct.pack('<iii', 3, 5, 2) + struct.pack('<I', 0) + struct.pack('<q', 0x30)
g += b'\0' * 64 + struct.pack('<i', 1) + struct.pack('<i', 4) + b'a.rs' + struct.pack('<qq', 0x40, 8) + b'\0' * 16 + struct.pack('<I', 0)
w('game.pck', g)

# ---- GameMaker data.win (FORM + GEN8)
w('data.win', b'FORM' + struct.pack('<I', 0x100) + b'GEN8' + struct.pack('<II', 0x40, 0x40) + b'\x0e' + b'\0' * 63)

# ---- RenPy RPA-3.0 + ALT-1.0
w('game.rpa', b'RPA-3.0 1234abcd 5678efab\n' + b'\0' * 64)
w('alt.rpa', b'ALT-1.0 12345678 abcdef01\n' + b'\0' * 64)

# ---- RGSSAD XP + VXAce
w('game.rgssad', b'RGSSAD\x00\x01' + b'\0' * 64)
w('game2.rgss3a', b'RGSS3A' + b'\0' * 64)

# ---- Wwise BNK
w('test.bnk', b'BKHD' + struct.pack('<I', 128) + b'\0' * 60)

# ---- V1MMWX şifreli wxapkg (PBKDF2-SHA1 + AES-256-CBC gerçek anahtarla üret)
try:
    from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes
    wxid = b'wx1234567890abcdef'
    salt = b'saltiest'
    iv = b'the iv: 16 bytes'
    key = hashlib.pbkdf2_hmac('sha1', wxid, salt, 1000, 32)
    # düz wxapkg (gerçek biçim)
    files = [(b'app.js', b'console.log(1);'), (b'big.bin', bytes(range(256)) * 6)]  # >=1023 bayt
    dataStart = 14
    index = struct.pack('>I', len(files))
    data = b''; entries = b''
    for name, content in files:
        off = dataStart + len(data)
        data += content
        entries += struct.pack('>I', len(name)) + name + struct.pack('>II', off, len(content))
    indexAll = index + entries
    plain = b'\xbe' + struct.pack('>I', 0) + struct.pack('>I', len(indexAll)) + struct.pack('>I', len(data)) + b'\xed' + indexAll + data
    # AES-256-CBC: ilk 1023 bayt (1024 blok = 1024 bayt şifreli, son bayt atılır)
    assert len(plain) >= 1023, len(plain)
    p = plain[:1023] + b'\x00'        # 1024 bayt (64 AES bloğu)
    c = Cipher(algorithms.AES(key), modes.CBC(iv)).encryptor()
    ct = c.update(p) + c.finalize()
    xor_key = wxid[-2]
    tail = bytes(b ^ xor_key for b in plain[1023:])
    w('enc.wxapkg', b'V1MMWX' + ct + tail)
    open(os.path.join(OUT, 'enc.wxid'), 'wb').write(wxid)
except ImportError:
    print('NOT: cryptography yok — V1MMWX düzeltmesi atlandı')

# ---- JS: obfuscator.io (dizi + çözücü + döndürme)
arr = ['hello', 'world', 'obfuscator.io', 'test']
js = 'var _0xabc = ' + json.dumps(arr) + ';\n'
js += 'function _0xdec(a, b) { a = a - 0x1a4; var r = _0xabc[a]; return r; }\n'
js += '(function(_0xarr, _0xstop){ while(true){ try { if (-parseInt(_0xdec(0x0))/1 === -parseInt("hello".length)*0) break; _0xarr.push(_0xarr.shift()); } catch(e) { _0xarr.push(_0xarr.shift()); } } })(_0xabc, 1234);\n'
js += 'console.log(_0xdec(0x1a4 + 0));\n'
w('obf_io.js', js.encode())

# ---- JS: p.a.c.k.e.r (radix-10)
k = ['var x=1;', 'console.log(x)', 'function f(){}', 'return f']
words = '|'.join(k)
payload = 'eval(function(p,a,c,k,e,d){}("0 1 2 3",10,4,"' + words + '".split("|"),0,{}))'
w('packer.js', payload.encode())

# ---- JS: jsfuck
jsf = '(![]+[])[+[]]' * 12 + '+([]+!+[])[+!+[]]' * 4
w('jsfuck.js', jsf.encode())

# ---- JS: akamai
w('akamai.js', b'var _cf = _cf || [], bmak = { ver: 1.7, ckie: "_abck" };')

# ---- JS: sojson
w('sojson.js', 'var jsjiami_com_v6 = ...;/* \xe5\x88\xa0\xe9\x99\xa4\xe7\x89\x88\xe6\x9c\xac\xe5\x8f\xb7 */'.encode('utf-8'))

# ---- JS: webpack
w('webpack.js', b'(function(__webpack_modules__){ function __webpack_require__(id){} })([]);')

# ---- VMP EP imza düzeltmesi: GERÇEK PE (autoit.exe) + EP bayt yaması (manuel RVA çözümü)
try:
    import struct
    raw = open('tests/godmod_samples/autoit.exe','rb').read()
    lfanew = struct.unpack('<I', raw[0x3C:0x40])[0]
    nsec = struct.unpack('<H', raw[lfanew+6:lfanew+8])[0]
    optSize = struct.unpack('<H', raw[lfanew+20:lfanew+22])[0]
    epRva = struct.unpack('<I', raw[lfanew+24+16:lfanew+24+20])[0]
    secTbl = lfanew + 24 + optSize
    epOff = None
    for i in range(nsec):
        e = secTbl + i*40
        vsz, va, rsz, rawoff = struct.unpack('<IIII', raw[e+8:e+24])
        if va <= epRva < va + max(vsz, rsz):
            epOff = rawoff + (epRva - va); break
    assert epOff is not None and epOff + 16 < len(raw)
    data = bytearray(raw)
    sig = bytes([0x68, 0x11, 0x22, 0x33, 0x44, 0xE9, 0x55, 0x66, 0x77, 0x88])
    data[epOff:epOff+len(sig)] = sig
    w('vmp_ep.exe', bytes(data))
    open(os.path.join(OUT, 'vmp_ep.off'), 'w').write(str(epOff))
except Exception as ex:
    print('NOT: VMP EP düzeltmesi atlandı:', ex)

# ---- VMP3 filigran (joker hex — DetectVMP3 kalıbının ilk 16 baytı)
wm_hex = "50F01FFDFD8??7926???B4??C2???07?4?????C?C??F?D2?6??19CBF0?9912?717??3635CA8A"
wm_bytes = bytearray()
for i in range(0, len(wm_hex) - 1, 2):
    hi, lo = wm_hex[i], wm_hex[i+1]
    try:
        b = int(hi + lo, 16) if hi != '?' and lo != '?' else 0
    except ValueError:
        b = 0
    wm_bytes.append(b)
    if len(wm_bytes) >= 24:
        break
w('vmp3_wm.bin', bytes(wm_bytes) + b'\0' * 32)

# ---- Themida makine kimliği (FISH32 id + FileVersionEncoded)
w('themida_vm.bin', struct.pack('<IIII', 0x92858B0A, 0xADE6C8D5, 0x12872829, 0) + b'\0' * 64)

# ---- ConfuserEx sabiti (0x3DBB2819)
w('confuserex.bin', struct.pack('<I', 0x3DBB2819) + b'\0' * 60)

# ---- Steam DRM (.bind bölümü + x64 stub deseni)
st = bytes([0xE8,0,0,0,0, 0x50,0x53,0x51,0x52,0x56,0x57,0x55,0x41,0x50])
w('steam_stub.bin', b'MZ' + b'\0' * 0x3E + st + b'\0' * (0x400 - 0x40 - len(st)) + b'.bind\0\0\0' + b'\0' * 32)

# ---- PyArmor PY0 blob
w('pyarmor.pydata', b'PY0' + b'123456' + b'\x03\x08\x00' + b'\0' * 128)

# ---- repkg TEX
w('pkg.tex', b'TEXV0005\0' + b'TEXI0001\0' + struct.pack('<iiiiii', 4, 0, 8, 8, 8, 8) + b'\0' * 32)

# ---- XPACK (aşama-2b magic)
w('xpack.bin', bytes([ord('X') ^ 0, ord('P') ^ 0, ord('A') ^ 0, ord('X') ^ 0, ord('C') ^ 0, ord('X') ^ 0, ord('K') ^ 0, ord('P') ^ 0]))

# ---- aPLib salt-okunur akış (yalnız düz değerler: bit=0 + bayt)
bits = ''
for b in b'hello aplib':
    bits += '0' + format(b, '08b')
by = bytearray()
for i in range(0, len(bits), 8):
    by.append(int(bits[i:i+8].ljust(8, '0'), 2))
w('aplib_lit.bin', bytes(by) + b'\x00')

# ---- EVB (EVB\0 + VFS)
evb = b'EVB\x00' + b'\0' * 60
evb += struct.pack('<I', 16 + 8) + b'\0' * 8 + struct.pack('<I', 1)  # ana düğüm
# kök klasör "%DEFAULT FOLDER%" tip 3
name = '%DEFAULT FOLDER%'.encode('utf-16-le') + b'\0\0'
evb += struct.pack('<I', 16) + b'\0' * 8 + struct.pack('<I', 1)
evb += name + bytes([3]) + b'\0' * 25
# dosya "test.txt" tip 2 (53 bayt opsiyonel)
fname = 'test.txt'.encode('utf-16-le') + b'\0\0'
opt = struct.pack('<H', 0) + struct.pack('<I', 5) + b'\0' * 4 + b'\0' * 24 + struct.pack('<I', 5) + b'\0' * 4
opt = b'\0\0' + struct.pack('<I', 5) + b'\0' * 43  # orig@+2, stored@+49
opt = opt[:49] + struct.pack('<I', 5)
evb += struct.pack('<I', 16) + b'\0' * 8 + struct.pack('<I', 0)
evb += fname + bytes([2]) + opt
evb += b'hello'
w('test.evb', evb)

# ---- MT/LAME bayt-akış sabitleri (autoit_ripper Python oracle'ından)
w('lame_vec.bin', bytes.fromhex('da8526f4b139bc287b0655e5376376b1'))
w('mt_vec.bin', bytes.fromhex('b924fc8bfde8ba7f87b0d1525830669c'))

# ---- MBR disk (bölüm tablosu geçerli)
part = bytes([0x80, 1, 0, 0, 0x83, 254, 255, 255]) + struct.pack('<II', 2048, 1000)  # 16 bayt
mbr = b'\0' * 0x1BE + part + b'\0' * 48 + b'\x55\xaa'
w('mbr.img', mbr)

# ---- IL2CPP global-metadata v24
meta = struct.pack('<II', 0xFAB11BAF, 24) + b'\0' * 0x100
w('global-metadata.dat', meta)

print("OK — GOD MOD düzeltmeleri:", len(os.listdir(OUT)), "->", OUT)
