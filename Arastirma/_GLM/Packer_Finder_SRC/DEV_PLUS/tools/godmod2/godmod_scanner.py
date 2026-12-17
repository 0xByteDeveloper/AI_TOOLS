#!/usr/bin/env python3
"""GOD MOD SSS TIER faz-2 — satır-satır sinyal tarayıcı.
Her repo ağacındaki her kaynak/metin dosyasının TAM İÇERİĞİ taranır.
Çıktı: repo başına bir JSON satırı (JSONL)."""
import os, re, sys, json, hashlib
from collections import Counter

# ---------- 1) MAGIC DB (hex-bytes -> isim) ----------
MAGIC_DB = {
    '504b0304': 'ZIP_PK', '504b0506': 'ZIP_EOCD', '504b0102': 'ZIP_CDIR',
    '4d5a': 'MZ', '7f454c46': 'ELF', 'cffaedfe': 'MACHO64', 'cefaedfe': 'MACHO',
    'feedface': 'MACHO_FAT', 'cafebabe': 'JAVA_CLASS',
    '6465780a': 'DEX', '56314d4d5758': 'WXAPKG_V1MMWX',
    '50595a00': 'PYZ_PYINSTALLER', '4d45490c0b': 'PY2EXE_MEI',
    '43723234': 'CRX', '1f8b': 'GZIP', '425a68': 'BZIP2', 'fd377a585a00': 'XZ',
    '28b52ffd': 'ZSTD', '04224d18': 'LZ4', '894c5a4f': 'LZOP',
    '526172211a07': 'RAR', '377abcaf271c': 'SEVENZ',
    'd0cf11e0a1b11ae1': 'OLE_MSI', '4d534346': 'CAB_MSCF',
    '7a6c621a': 'INNO_ZLB', '49536328': 'INSTALLSHIELD_ISC',
    '4e756c6c736f6674496e7374': 'NSIS_NULLSOFT', '55505821': 'UPX_BANG',
    '23407e5e': 'VBSENCODE', '25504446': 'PDF',
    '53514c697465': 'SQLITE', '0061736d': 'WASM',
    '1b4c7561': 'LUA_BYTECODE', '435753': 'SWF_CWS', '465753': 'SWF_FWS',
    '49545346': 'CHM_ITSF', '6b6f6c79': 'DMG_KOLY', '514649fb': 'QCOW',
    '73717368': 'SQUASHFS', '68737173': 'SQUASHFS_LE', '2d524f4d3166732d': 'ROMFS',
    '19852003': 'JFFS2_BE', '85190320': 'JFFS2_LE', '31181006': 'UBIFS_MAGIC',
    '27051956': 'UIMAGE', '414e44524f494421': 'ANDROID_BOOTIMG', '41564230': 'AVB0',
    '48445230': 'TRX_HDR0', '55424923': 'UBI', '4344303031': 'ISO9660',
    '50465330': 'NSP_PFS0', '4e434133': 'NCA3', '4e534f30': 'NSO0', '4e524f30': 'NRO0',
    '58424548': 'XBOX_XBEH', '50532d5820455845': 'PSX_EXE',
    '556e6974794653': 'UNITY_FS', '47445043': 'GODOT_PCK', '5250412d332e30': 'RPA3',
    '524753534144': 'RPGMAKER_RGSSAD', '464f524d': 'IFF_FORM',
    '80371240': 'N64_ROM', '5d1c9ea3': 'WII_WAD',
    '636f6e6563746978': 'VHD_CONECTIX', '4b444d56': 'VMDK_KDMV',
    '7f43504b47': 'PS4_PKG', '5343455546': 'PS_PUP', '434e544d': 'PS4_CNTM',
    '4d5052455353': 'MPRESS', '50454332': 'PECOMPACT_PEC2',
    '2e766d7030': 'VMP_SECTION', '2e7468656d696461': 'THEMIDA_SECTION',
    '2e656e69676d61': 'ENIGMA_SECTION', '2e61737061636b': 'ASPACK_SECTION',
    '2e6e7370': 'NSPACK_SECTION', '74656c6f636b': 'TELOCK_STR',
    '4d5a90': 'MZ_DOS', '414a52': 'ARJ', '7573746172': 'USTAR_TAR',
    '1a45dfa3': 'MATROSKA', '89504e470d0a1a0a': 'PNG', 'ffd8ff': 'JPEG',
    '47494638': 'GIF', '52494646': 'RIFF', '3c3f786d6c': 'XML',
    '4c5a4950': 'LZIP', '3c68746d6c': 'HTML',
}

# ---------- 2) KRIPTO/FORMAT SABİTLERİ (int -> isim) ----------
CONST_DB = {
    0x67452301: 'MD5_SHA1_INIT_A', 0xEFCDAB89: 'MD5_SHA1_INIT_B',
    0x98BADCFE: 'MD5_SHA1_INIT_C', 0x10325476: 'MD5_SHA1_INIT_D',
    0xC3D2E1F0: 'SHA1_INIT_E', 0x5A827999: 'SHA1_K1', 0x6ED9EBA1: 'SHA1_K2',
    0x8F1BBCDC: 'SHA1_K3', 0xCA62C1D6: 'SHA1_K4',
    0x6A09E667: 'SHA256_H0', 0xBB67AE85: 'SHA256_H1', 0x3C6EF372: 'SHA256_H2',
    0xA54FF53A: 'SHA256_H3', 0x510E527F: 'SHA256_H4', 0x9B05688C: 'SHA256_H5',
    0x1F83D9AB: 'SHA256_H6', 0x5BE0CD19: 'SHA256_H7',
    0x428A2F98: 'SHA256_K0', 0x71374491: 'SHA256_K1', 0xB5C0FBCF: 'SHA256_K2',
    0xE9B5DBA5: 'SHA256_K3', 0x6A09E667F3BCC908: 'SHA512_H0',
    0xBB67AE8584CAA73B: 'SHA512_H1', 0x428A2F98D728AE22: 'SHA512_K0',
    0xD76AA478: 'MD5_K1', 0xE8C7B756: 'MD5_K2', 0x242070DB: 'MD5_K3',
    0xC1BDCEEE: 'MD5_K4', 0xF57C0FAF: 'MD5_K5', 0x4787C62A: 'MD5_K6',
    0xA8304613: 'MD5_K7', 0xFD469501: 'MD5_K8',
    0x9E3779B9: 'TEA_XTEA_DELTA', 0x61C88647: 'TEA_SUM_NEG',
    0xC6EF3720: 'TEA_DELTA_ALT', 0x9E3779B1: 'XXH32_PRIME1',
    0xEDB88320: 'CRC32', 0x82F63B78: 'CRC32C', 0x04C11DB7: 'CRC32_REVERSE',
    0x1021: 'CRC16_CCITT', 0xA001: 'CRC16_MODBUS',
    0x42F0E1EBA9EA3693: 'CRC64_ECMA', 0xC96C5795D7870F42: 'CRC64_XZ',
    0x243F6A88: 'BLOWFISH_P0', 0x85A308D3: 'BLOWFISH_P1',
    0x243F6A8885A308D3: 'BLOWFISH_P64',
    0x9908B0DF: 'MT19937_TEMPER', 0x6C078965: 'MT19937_INIT',
    0x100000001B3: 'FNV64_PRIME', 0x01000193: 'FNV32_PRIME',
    0x9E3779B185EBCA87: 'XXH64_PRIME1', 0xC2B2AE3D27D4EB4F: 'XXH64_PRIME2',
    0xFF51AFD7ED558CCD: 'MURMUR3_C1', 0xC4CEB9FE1A85EC53: 'MURMUR3_C2',
    0x5BD1E995: 'MURMUR2', 0x2545F4914F6CDD1D: 'SPLITMIX64',
    0x5851F42D4C957F2D: 'PCG_MULTIPLIER',
    0x63: 'AES_SBOX_FIRST',
    0xB7E15163: 'RC5_RC6_P', 0x9E3779B97F4A7C15: 'SPLITMIX_GOLDEN',
    0xA09E667F3BCC908B: 'CAMELLIA_SIGMA', 0xB5026F5AA96619E9: 'CAMELLIA_SIGMA2',
    0x736f6d6570736575: 'SIPHASH_K0', 0x646f72616e646f6d: 'SIPHASH_K1',
    0x637c777b: 'AES_SBOX_BE32', 0x7b777c63: 'AES_SBOX_LE32',
    0xD690E9FE: 'SM4_SBOX_LE32', 0xd690e9fe: 'SM4_SBOX_LE32',
    0x5A827999: 'SHA1_K1_DUP', 0x27220A94: 'AACS?',
    0xFFFFFFFF00000001: 'P256_N', 0xFFFFFFFEFFFFFFFF: 'P256_HALF?',
    0x7FFFFFFF: 'INT32_MAX', 0xFFFFFFFF: 'UINT32_MAX',
}
CONST_DB = {k: v for k, v in CONST_DB.items() if not v.endswith('?')}

# ---------- 3) PACKER / KORUYUCU İSİMLERİ ----------
PACKER_NAMES = [
    'vmprotect', 'vm protector', 'vmp0', 'vmp1', 'themida', 'winlicense', 'oreans',
    'code virtualizer', 'enigma protector', 'enigma virtual box', 'evbunpack',
    'confuserex', 'confuser ex', 'koivm', 'eazfuscator', 'eazfuscator.net',
    'net reactor', 'netreactor', 'eziriz', 'smartassembly', 'smart assembly',
    'asprotect', 'aspack', 'armadillo', 'execryptor', 'molebox', 'pecompact',
    'nspack', 'upack', 'telock', 'mpress', 'safedisc', 'securom', 'starforce',
    'hackshield', 'wellbia', 'xigncode', 'nprotect', 'vmetella',
    'dexguard', 'stringer', 'allatori', 'zelix', 'proguard', 'obfuscar',
    'dotfuscator', 'agile.net', 'spices.net', 'clisecure', 'obsidium',
    'maxtocode', 'crypto obfuscator', 'deepsea', 'xenocode', 'postbuild',
    'dnguard', 'deployx', 'initech', 'phantom', 'netguard',
    'upx', 'petite', 'fsg', 'mew', 'yoda', 'pezip', 'neolite', 'shrinker',
    'diet', 'wwpack', 'packwin', 'gzipexe', 'epack', 'lzx', 'pklite',
    'jiagu', '360加固', 'bangcle', '梆梆', '爱加密', 'ijiami', '腾讯加固',
    '乐固', 'legu', 'yidun', '易盾', 'dingxiang', '顶象', '通付盾', '娜迦',
    '几维', 'kiwi', 'apkprotect', 'baidu protector', '百度加固', '阿里聚安全',
    '娜迦nagain', 'nagain', 'secneo', 'apkshell', 'ijiami', 'qihoo',
    'pyarmor', 'pyminizer', 'cython', 'nuitka',
    'obfuscator.io', 'javascript-obfuscator', 'jscrambler', 'jscrambler',
    'defendjs', 'jsfuck', 'aaencode', 'jjencode', 'packer p.a.c.k.e.r',
    'sojson', 'obfuscatorio',
    'babel-obfuscator', 'babel obfuscator', 'netshield', 'goliath',
    'de4dot', 'dnspy', 'ilspy', 'dotpeek', 'reflector',
    'autoprotect', 'svkp', 'taz', 'morphism', 'pecrypt', 'pe-crypt',
    'semaphore', 'bundlebox', 'molebox',
    'isshield', 'installshield', 'wise', 'nsis', 'innosetup', 'inno setup',
    'lzma', 'lzham', 'zstd', 'brotli', 'lzfse', 'snappy',
]
PACKER_RE = re.compile('(' + '|'.join(re.escape(n) for n in
                     sorted(set(PACKER_NAMES), key=len, reverse=True)) + ')', re.I)

# sürüm çiftleri: (isim)(boşluk|_|-)?v?(sayı.sayı)
VER_RE = re.compile(rb'(?i)\b(vmprotect|winlicense|themida|enigma|confuserex|'
                    rb'eazfuscator|reactor|smartassembly|asprotect|aspack|upx|mpress|'
                    rb'pecompact|nspack|telock|safedisc|securom|starforce|pyarmor|'
                    rb'dexguard|allatori|zelix|obfuscar|nsis|inno|dotfuscator)\b'
                    rb'[ _\-]?v?(\d+(?:\.\d+){1,3}[a-z0-9]*)')

# ---------- 4) ALGORİTMA UYGULAMA KANITLARI ----------
ALGO_IMPL_RE = re.compile(
    rb'(?i)\b(def|function|fn|func|sub|void|int|uint|static|inline|class|struct|enum|public|private|protected|internal|pub|impl|extern)\b'
    rb'[\s:<>\[\]=*&]*[\w$]{0,24}?'
    rb'(aes\d{0,3}|rijndael|rc4|arcfour|xtea|\btea\b|blowfish|twofish|serpent|camellia|sm4|des3des|tripledes|'
    rb'md5|sha1|sha256|sha512|sha3|keccak|hmac|pbkdf2|salsa|chacha|poly1305|'
    rb'lzma|lzss|lz77|lz78|lzw|deflate|inflate|aplib|a_plib|huffman|brotli|lzfse|'
    rb'base64|base32|base58|z85|uuencode|'
    rb'crc32|crc16|crc64|adler32|fnv1|murmur|xxhash|siphash|md2|md4|rc2|rc5|rc6|'
    rb'mt19937|mersenne|ranrot|xorshift|pcg|splitmix)\w*[\s]*[\(\{]', re.I)
ALGO_WORDS = ('aes', 'rijndael', 'rc4', 'arcfour', 'xtea', 'blowfish', 'twofish',
              'serpent', 'camellia', 'sm4', 'md5', 'sha1', 'sha256', 'sha512',
              'keccak', 'hmac', 'pbkdf2', 'chacha', 'salsa', 'lzma', 'lzss',
              'lz77', 'lzw', 'deflate', 'aplib', 'huffman', 'brotli', 'base64',
              'crc32', 'adler32', 'murmur', 'xxhash', 'siphash', 'mt19937',
              'ranrot', 'xorshift', 'rc5', 'rc6')

# ---------- 5) PATTERNLER ----------
HEX_ESCAPE_RE = re.compile(rb'(?:\\x[0-9a-fA-F]{2}){3,}')
HEX_INT_RE = re.compile(rb'0[xX][0-9a-fA-F]{6,16}\b')
HEX_STR_RE = re.compile(rb'(?<![0-9A-Fa-f])[0-9A-F]{16,64}(?![0-9A-Fa-f])')
B64_RE = re.compile(rb'ABCDEFGHIJKLMNOPQRSTUVWKYZ?')  # placeholder; gerçek kontrol string ile

AES_SBOX_ROW_RE = re.compile(rb'0x63,?\s*0x7[cC],?\s*0x77,?\s*0x7[bB]')
SM4_SBOX_ROW_RE = re.compile(rb'0x[dD]6,?\s*0x90,?\s*0x[eE]9,?\s*0x[fF][eE]')
BF_P_ROW_RE = re.compile(rb'0x24,?\s*0x3[fF],?\s*0x6[aA],?\s*0x88')
# boşluklu hex dizisi (YARA/DIE/PEiD imza db formatı: "4D 5A 90 00 03 00 ...")
HEX_SPARSE_RE = re.compile(rb'(?<![0-9A-Fa-f])[0-9A-F]{2}(?:[ ,]+[0-9A-F]{2}){7,}')

def magic_prefix_lookup(hx, max_try=None):
    """Uzun hex dizisi için MAGIC_DB'de en uzun prefix eşleşmesi."""
    if max_try is None:
        max_try = len(hx)
    L = min(len(hx) - (len(hx) % 2), max_try)
    while L >= 6:
        nm = MAGIC_DB.get(hx[:L])
        if nm:
            return nm, hx[:L]
        L -= 2
    if len(hx) >= 4 and not (len(hx) % 2):
        nm = MAGIC_DB.get(hx[:4])
        if nm:
            return nm, hx[:4]
    return None, None

# kaynak/metin uzantıları
SRC_EXT = {
    '.py', '.pyw', '.pyx', '.js', '.mjs', '.cjs', '.ts', '.tsx', '.jsx', '.vue', '.svelte',
    '.cs', '.cpp', '.cc', '.cxx', '.c', '.h', '.hpp', '.hh', '.hxx', '.inl', '.ipp',
    '.java', '.kt', '.kts', '.scala', '.rs', '.go', '.rb', '.php', '.phtml', '.lua',
    '.pl', '.pm', '.sh', '.bash', '.zsh', '.bat', '.cmd', '.ps1', '.psm1', '.psd1',
    '.asm', '.s', '.S', '.sql', '.r', '.swift', '.m', '.mm', '.dart', '.groovy',
    '.gradle', '.json', '.json5', '.yaml', '.yml', '.toml', '.ini', '.cfg', '.conf',
    '.xml', '.html', '.htm', '.css', '.scss', '.less', '.md', '.txt', '.rst',
    '.cmake', '.mk', '.dockerfile', '.csproj', '.vbproj', '.fsproj', '.props',
    '.targets', '.def', '.rc', '.idl', '.ino', '.clj', '.ex', '.exs', '.erl',
    '.hs', '.ml', '.fs', '.fsi', '.vb', '.bas', '.ahk', '.au3', '.bms', '.idc',
    '.osc', '.tcl', '.awk', '.nim', '.zig', '.v', '.d', '.pas', '.pp', '.ada',
    '.adb', '.ads', '.pro', '.smali', '.il', '.gitignore', '.gitattributes',
    '.editorconfig', '.properties', '.lock', '.plist', '.iml', '.podspec',
    '.gemspec', '.cabal', '.opam', '.dub.json', '.vapi',
    '.sgdb', '.yara', '.yar', '.rules', '.sign', '.trid', '.pat',
}
SRC_BASENAMES = {'makefile', 'dockerfile', 'rakefile', 'gemfile', 'cmakelists.txt',
                 'meson.build', 'cargo.toml', 'pom.xml', 'build.gradle',
                 'settings.gradle', 'webpack.config.js', 'vite.config.ts'}
SKIP_DIRS = {'.git', 'node_modules', '__pycache__', '.svn', '.hg', 'vendor',
             'third_party', 'thirdparty', 'dist', 'build', 'target', 'obj',
             'bin', 'Debug', 'Release', 'packages', '.idea', '.vs', '.vscode',
             'deps', 'external'}

MAX_FILE = 2 * 1024 * 1024

def hexseq_to_hexstr(m):
    """b'\\\\x4d\\\\x5a' -> '4d5a'"""
    try:
        bs = bytes(int(m[i + 2:i + 4], 16) for i in range(0, len(m), 4))
        return bs.hex()
    except Exception:
        return None

def scan_file(path, rel, hits, new_magics, versions, sha_cache):
    try:
        with open(path, 'rb') as f:
            data = f.read(MAX_FILE + 1)
        if len(data) > MAX_FILE:
            return 0, 0
        if b'\x00' in data[:4096]:
            return 0, 0  # binary
    except Exception:
        return 0, 0
    h = hashlib.sha1(data).hexdigest()
    if h in sha_cache:
        for k, v in sha_cache[h].items():
            hits[k] += v
        return 1, 0  # dosya sayıldı, satır zaten taranmış (aynı içerik)
    fh = Counter()
    nl = data.count(b'\n') + 1
    # 1) magic: escape dizileri (prefix-azaltmalı lookup)
    for m in HEX_ESCAPE_RE.findall(data):
        hx = hexseq_to_hexstr(m)
        if not hx:
            continue
        name, matched = magic_prefix_lookup(hx)
        if name:
            fh['MAGIC:' + name] += 1
        elif len(hx) >= 6:
            new_magics[hx[:32]] += 1
            fh['NEWMAGIC'] += 1
    # 2) magic: uzun hex string literal
    for m in HEX_STR_RE.findall(data):
        hx = m.decode('ascii', 'ignore').lower()
        name, matched = magic_prefix_lookup(hx)
        if name:
            fh['MAGIC:' + name] += 1
        elif len(hx) >= 8:
            new_magics[hx[:32]] += 1
            fh['NEWMAGIC'] += 1
    # 2b) magic: boşluklu hex imza dizileri (YARA/DIE sgdb)
    for m in HEX_SPARSE_RE.findall(data):
        hx = re.sub(rb'[^0-9A-Fa-f]', b'', m).decode('ascii', 'ignore').lower()
        if len(hx) < 16:
            continue
        name, matched = magic_prefix_lookup(hx)
        if name:
            fh['MAGIC:' + name] += 1
        else:
            new_magics[hx[:48]] += 1
            fh['NEWMAGIC'] += 1
    # 3) sabitler
    for m in HEX_INT_RE.findall(data):
        try:
            v = int(m, 16)
        except Exception:
            continue
        nm = CONST_DB.get(v)
        if nm:
            fh['CONST:' + nm] += 1
    # 4) packer isimleri
    for m in PACKER_RE.findall(data.decode('utf-8', 'ignore')[:4 * 1024 * 1024]):
        fh['NAME:' + m.lower()] += 1
    # 5) sürümler
    for m in VER_RE.finditer(data):
        try:
            nm = m.group(1).decode('ascii', 'ignore').lower()
            vv = m.group(2).decode('ascii', 'ignore').lower()
            versions[f'{nm}:{vv}'] += 1
            fh['VER:' + nm] += 1
        except Exception:
            pass
    # 6) algoritma uygulama kanıtı
    seen_algo = set()
    for m in ALGO_IMPL_RE.finditer(data):
        s = m.group(0).decode('ascii', 'ignore').lower()
        for w in ALGO_WORDS:
            if w in s and w not in seen_algo:
                seen_algo.add(w)
                fh['ALGOIMPL:' + w] += 1
    # 6b) S-box / P-array satır desenleri
    if AES_SBOX_ROW_RE.search(data):
        fh['CONST:AES_SBOX_ROW'] += 1
    if SM4_SBOX_ROW_RE.search(data):
        fh['CONST:SM4_SBOX_ROW'] += 1
    if BF_P_ROW_RE.search(data):
        fh['CONST:BLOWFISH_P_ROW'] += 1
    # 7) dosya adı sinyalleri
    low = rel.lower()
    for w in ALGO_WORDS:
        if w in low:
            fh['FILENAME:' + w] += 1
            break
    for pn in ('vmprotect', 'themida', 'confuserex', 'unpac', 'deobfusc', 'unpack',
               'decrypt', 'devirt', 'wxapkg', 'asar', 'pyinstaller', 'autoit'):
        if pn in low:
            fh['FNAME_PACKER:' + pn] += 1
            break
    sha_cache[h] = dict(fh)
    for k, v in fh.items():
        hits[k] += v
    return 1, nl

def scan_repo(repo_dir, meta):
    hits = Counter()
    new_magics = Counter()
    versions = Counter()
    sha_cache = {}
    nfiles = nlines = 0
    top_files = []
    for root, dirs, files in os.walk(repo_dir):
        dirs[:] = [d for d in dirs if d not in SKIP_DIRS and not d.startswith('.git')]
        for fn in files:
            p = os.path.join(root, fn)
            rel = os.path.relpath(p, repo_dir)
            ext = os.path.splitext(fn)[1].lower()
            if ext not in SRC_EXT and fn.lower() not in SRC_BASENAMES:
                continue
            try:
                if os.path.getsize(p) > MAX_FILE:
                    continue
            except OSError:
                continue
            n, l = scan_file(p, rel, hits, new_magics, versions, sha_cache)
            nfiles += n
            nlines += l
    dedup = len(sha_cache)
    return {
        'fn': meta['fn'], 'cat': meta['cat'], 'code': meta['code'],
        'stars': meta.get('stars', 0), 'fork': meta.get('fork', False),
        'files': nfiles, 'lines': nlines, 'unique_contents': dedup,
        'hits': dict(hits.most_common(64)),
        'versions': dict(versions.most_common(32)),
        'new_magics': dict(new_magics.most_common(24)),
    }

if __name__ == '__main__':
    repo_dir, meta_json, out_json = sys.argv[1], sys.argv[2], sys.argv[3]
    meta = json.loads(meta_json)
    res = scan_repo(repo_dir, meta)
    with open(out_json, 'w') as f:
        json.dump(res, f, ensure_ascii=False)
    print(json.dumps({'fn': meta['fn'], 'files': res['files'],
                      'lines': res['lines'], 'hits': len(res['hits'])}))
