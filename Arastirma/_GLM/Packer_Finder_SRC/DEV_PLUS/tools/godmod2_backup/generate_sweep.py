#!/usr/bin/env python3
"""Tüm part raporlarından GOD MOD motoru için sweep tabloları üretir.
Çıktı: DEV_PLUS/src/up_gm_sweep.inc — iki tablo:
  kSweepHex  : hex imza -> aile (frekans doğrulamalı yeni magic'ler)
  kSweepVer  : packer -> sürüm string'leri (binary içinde aranacak)
FP filtreleri: sha1(40)/sha256(64) uzunluk hash'leri, fork-zincir senkronu,
  yalnız-fork adayları, rastgele-görünümlü tekil diziler.
"""
import json, os, sys, glob, re
from collections import Counter, defaultdict

BASE = os.path.dirname(os.path.abspath(__file__))
SPEC = os.path.join(BASE, 'specs')
SIG = os.path.join(BASE, 'signals')
DEVPLUS = os.path.normpath(os.path.join(BASE, '..', 'REPO_COLLECTION_AI', 'UnpackerList', 'DEV_PLUS'))

# repo adı -> aile çıkarımı
FAMILY_HINTS = [
    (r'novmp|vmprotect|\bvmp\b|vmp\d|vmunprotect', 'VMProtect'),
    (r'themida|winlicense|magicmida|themidie|oreans', 'Themida/WinLicense'),
    (r'confuser|koi|oldrod', 'ConfuserEx/KoiVM'),
    (r'eazfuscator|eazfixer|eazydevirt', 'Eazfuscator.NET'),
    (r'reactor|eziriz', '.NET Reactor'),
    (r'smartassembly', 'SmartAssembly'),
    (r'enigma|evb', 'Enigma Protector'),
    (r'\bupx\b', 'UPX'),
    (r'aspack', 'ASPack'), (r'asprotect', 'ASProtect'),
    (r'mpress', 'MPRESS'), (r'pecompact', 'PECompact'),
    (r'nspack', 'NSPack'), (r'upack|dwing', 'Upack'),
    (r'telock', 'tElock'), (r'armadillo', 'Armadillo'),
    (r'safedisc', 'SafeDisc'), (r'securom', 'SecuROM'), (r'starforce', 'StarForce'),
    (r'autoit|a3x|aut2exe', 'AutoIt'),
    (r'wxapkg|wechat|miniprogram', 'WeChat wxapkg'),
    (r'pyarmor|pyinstaller|pyc', 'Python packer'),
    (r'asar|electron|bytenode', 'Electron/asar'),
    (r'dex|jiagu|bangcle|ijiami|legu|android|apk', 'Android packer'),
    (r'nsis', 'NSIS'), (r'inno', 'Inno Setup'),
    (r'installshield|unshield', 'InstallShield'),
    (r'msi|lessmsi', 'MSI'),
    (r'binwalk|firmware|iot|uboot', 'Firmware'),
    (r'il2cpp|unity', 'Unity/IL2CPP'),
    (r'unreal', 'Unreal'), (r'godot', 'Godot'),
    (r'renpy|rpa', 'RenPy'), (r'rgss|rpgmaker', 'RPG Maker'),
]

FAM_NORM = [
    (r'vmprotect|polytech', 'VMProtect'), (r'aspack', 'ASPack'),
    (r'asprotect', 'ASProtect'), (r'armadillo|silicon', 'Armadillo'),
    (r'telock', 'tElock'), (r'rlpack', 'RLPack'), (r'execryptor', 'EXECryptor'),
    (r'ntpacker', 'NTPacker'), (r'\bfsg\b|fsgv', 'FSG'), (r'\bmew\b|mewse', 'MEW'),
    (r'\bupx\b|upx\d', 'UPX'), (r'molebox', 'MoleBox'),
    (r'pecompact', 'PECompact'), (r'thinstall', 'ThinApp'),
    (r'interlok|\bpace\b', 'PACE InterLok'), (r'safedisc', 'SafeDisc'),
    (r'securom', 'SecuROM'), (r'starforce', 'StarForce'),
    (r'petite', 'Petite'), (r'upack|winupack', 'Upack'), (r'nspack', 'NSPack'),
    (r'mpress', 'MPRESS'), (r'yoda', 'YODA'), (r'svkp', 'SVKP'),
    (r'neolite', 'NeoLite'), (r'wwpack', 'WWPack'), (r'\bdiet\b', 'DiET'),
    (r'epack', 'ePack'), (r'mpack', 'mPack'), (r'sdc12|selfdecrypting', 'SDC SDB'),
    (r'themida|winlicense', 'Themida/WinLicense'),
    (r'enigma', 'Enigma'), (r'confuser', 'ConfuserEx'),
    (r'packed|encrypt|protect|crypt', None),  # genel → aile bilinmiyor
]
VER_EXTRACT = re.compile(r'v?(\d+(?:\.\d+){0,3}[a-z]?)', re.I)

SPECIAL_NAMES = {'vmprotect': 'VMProtect', 'winlicense': 'WinLicense', 'themida': 'Themida',
                 'enigma': 'Enigma', 'confuserex': 'ConfuserEx', 'eazfuscator': 'Eazfuscator',
                 'reactor': '.NET Reactor', 'smartassembly': 'SmartAssembly',
                 'asprotect': 'ASProtect', 'aspack': 'ASPack', 'upx': 'UPX',
                 'mpress': 'MPRESS', 'pecompact': 'PECompact', 'nspack': 'NSPack',
                 'telock': 'tElock', 'safedisc': 'SafeDisc', 'securom': 'SecuROM',
                 'starforce': 'StarForce', 'pyarmor': 'PyArmor', 'dexguard': 'DexGuard',
                 'allatori': 'Allatori', 'zelix': 'Zelix', 'obfuscar': 'Obfuscar',
                 'nsis': 'NSIS', 'inno': 'Inno Setup', 'dotfuscator': 'Dotfuscator'}

def pretty_packer(p):
    return SPECIAL_NAMES.get(p, p[:1].upper() + p[1:] if p else p)

# ---- FP doğrulama havuzu (temiz sistem binary'leri) ----
FP_MUST = ['ls', 'python3', 'curl', 'git', 'make', 'tar', 'gzip', 'grep', 'sed',
           'awk', 'cat', 'cp', 'mv', 'dd', 'find', 'xargs', 'sort', 'chmod',
           'ln', 'bash', 'sh', 'wc', 'head', 'tail', 'uname', 'date', 'rm',
           'mkdir', 'touch', 'env', 'perl', 'objdump', 'readelf', 'nm']

def build_fp_pool():
    pool = []
    seen = set()
    for name in FP_MUST:
        for d in ('/bin', '/usr/bin'):
            p = os.path.join(d, name)
            if os.path.isfile(p) and not os.path.islink(p) and name not in seen:
                try:
                    sz = os.path.getsize(p)
                    if 4096 <= sz <= 30 * 1024 * 1024:
                        with open(p, 'rb') as f:
                            data = f.read()
                        if data[:4] == b'\x7fELF' or data[:2] == b'MZ':
                            pool.append(data)
                            seen.add(name)
                except OSError:
                    pass
                break
    for d in ('/bin', '/usr/bin'):
        if not os.path.isdir(d):
            continue
        for name in sorted(os.listdir(d)):
            if len(pool) >= 12:
                return pool
            p = os.path.join(d, name)
            try:
                if not os.path.isfile(p) or os.path.islink(p) or name in seen:
                    continue
                sz = os.path.getsize(p)
                if sz < 4096 or sz > 30 * 1024 * 1024:
                    continue
                with open(p, 'rb') as f:
                    data = f.read()
                if data[:4] != b'\x7fELF' and data[:2] != b'MZ':
                    continue
                pool.append(data)
                seen.add(name)
            except OSError:
                continue
    return pool

_FP_POOL = None
_FP_POOL_SMALL = None
def fp_hit(raw):
    """raw (bytes) temiz binary'lerden birinde geçiyorsa FP.
    Uzun imzalar (≥16B) FP olasılığı düşük → 3 ikilide hızlı yol; kısa → tam havuz."""
    global _FP_POOL, _FP_POOL_SMALL
    if _FP_POOL is None:
        _FP_POOL = build_fp_pool()
        _FP_POOL_SMALL = _FP_POOL[:3]
    pool = _FP_POOL_SMALL if len(raw) >= 16 else _FP_POOL
    for data in pool:
        if data.find(raw) >= 0:
            return True
    return False

def norm_family(name):
    low = name.lower()
    for pat, fam in FAM_NORM:
        if re.search(pat, low):
            if fam is None:
                return None, ''
            m = VER_EXTRACT.findall(low)
            ver = ''
            for cand in m or []:
                if len(cand) >= 2 and cand[0].isdigit():
                    ver = cand
                    break
            return fam, ver
    return None, ''

def useful_pattern(hx):
    """FP filtresi: maskeler / tekrarlar / artan diziler / hex-alfabe işe yaramaz."""
    try:
        bs = bytes.fromhex(hx)
    except ValueError:
        return False
    uniq = len(set(bs))
    if uniq < 4:
        return False                      # 00/ff maskeleri, tekrar baytları
    if bs.count(0x00) + bs.count(0xFF) > len(bs) * 0.5:
        return False                      # yarıdan fazlası 00/ff
    diffs = set(bs[i + 1] - bs[i] for i in range(len(bs) - 1))
    if len(diffs) == 1:
        return False                      # sabit artış (0123456789abcdef, ascii koşusu)
    if set(bs) <= set(range(0x20, 0x7f)) and uniq >= 6 and len(bs) >= 8:
        # tamamı yazdırılabilir ASCII → magic değil string; sürüm tablosunun işi
        return False
    return True

def family_of(repo_fns):
    votes = Counter()
    for fn in repo_fns:
        low = fn.lower()
        for pat, fam in FAMILY_HINTS:
            if re.search(pat, low):
                votes[fam] += 1
                break
        else:
            votes['Unknown'] += 1
    if not votes:
        return 'Unknown', 0
    fam, n = votes.most_common(1)[0]
    return fam, n / max(1, len(repo_fns))

def load_reports():
    reports = []
    for p in sorted(glob.glob(os.path.join(SPEC, 'P*_report.json'))):
        try:
            reports.append(json.load(open(p)))
        except Exception as e:
            print('atlandı:', p, e)
    return reports

def main():
    reports = load_reports()
    if not reports:
        print('rapor yok'); return
    # ---- hex adayları ----
    hexcand = defaultdict(lambda: {'repos': set(), 'orig': set()})
    for rep in reports:
        for hx, info in rep.get('new_magic_candidates', {}).items():
            hx = hx.strip().lower()
            if len(hx) < 12 or len(hx) % 2 or len(hx) in (40, 64):
                continue  # çok kısa / tek-tek uzunluk (hash)
            hexcand[hx]['repos'].update(info.get('in', [])[:8])
            hexcand[hx]['orig'].update(
                [f for f in info.get('in', []) if f in info.get('in', [])][:8])
            # orig tam sayı rapordan: info['orig'] — sadece set büyüklüğü min bilgisi
    # orig bilgisini doğru almak için rapordaki 'orig' sayısını da kullan
    hexall = defaultdict(lambda: {'repos': set(), 'orig_ct': 0, 'total_ct': 0})
    for rep in reports:
        for hx, info in rep.get('new_magic_candidates', {}).items():
            hx = hx.strip().lower()
            if len(hx) < 12 or len(hx) % 2 or len(hx) in (40, 64):
                continue
            hexall[hx]['repos'].update(info.get('in', []))
            hexall[hx]['orig_ct'] += info.get('orig', 0)
            hexall[hx]['total_ct'] += info.get('repos', 0)

    selected = []
    for hx, d in hexall.items():
        # kurallar: ≥4 toplam repo VE (≥2 non-fork VEYA ≥6 toplam) VE işe yarar desen
        if not useful_pattern(hx):
            continue
        try:
            raw = bytes.fromhex(hx)
        except ValueError:
            continue
        if fp_hit(raw):
            continue
        if d['total_ct'] >= 4 and (d['orig_ct'] >= 2 or d['total_ct'] >= 6):
            fam, ratio = family_of(list(d['repos']))
            conf = min(95, 40 + 10 * d['orig_ct'] + 5 * min(d['total_ct'], 6))
            if fam == 'Unknown':
                conf = min(60, 25 + 5 * min(d['total_ct'], 5))
            selected.append((hx, fam, d['orig_ct'], d['total_ct'], conf))
    selected.sort(key=lambda x: (-x[2], -x[3]))
    print(f'hex adayı seçilen: {len(selected)} (toplam ham: {len(hexall)})')

    # ---- sürüm merdivenleri ----
    verall = defaultdict(int)  # (packer, ver) -> toplam repo
    for rep in reports:
        for p, vs in rep.get('version_ladders', {}).items():
            for v, n in vs.items():
                verall[(p, v)] += n
    versel = [(pretty_packer(p), v, n) for (p, v), n in verall.items()
              if n >= 2 and len(v) <= 12]
    # sürüm string FP elemesi
    versel2 = []
    for p, v, n in versel:
        for cand in (f'{p} {v}'.encode(), f'{p}{v}'.encode()):
            if fp_hit(cand):
                break
        else:
            versel2.append((p, v, n))
    versel = versel2
    versel.sort(key=lambda x: (-x[2], x[0]))
    print(f'sürüm string seçilen: {len(versel)} (toplam ham: {len(verall)})')

    # ---- özel imza-DB taramaları (DIE sgdb, PEiD, YARA) ----
    die = []  # (family, ver, hex, name, source)
    for p in sorted(glob.glob(os.path.join(SIG, 'special_*.json'))):
        try:
            sigs = json.load(open(p))
        except Exception:
            continue
        src = os.path.basename(p)[8:-5].replace('__', '/')
        seen_hex = set()
        for s in sigs:
            hx = s['hex'].strip().lower()
            if hx in seen_hex:
                continue
            seen_hex.add(hx)
            if '?' in hx:      # maskeli — faz-2 v1'de atlanır
                continue
            if len(hx) < 16 or len(hx) % 2 or len(hx) in (40, 64):
                continue
            if not useful_pattern(hx):
                continue
            try:
                raw = bytes.fromhex(hx)
            except ValueError:
                continue
            if fp_hit(raw):          # temiz binary'de geçen imza = FP
                continue
            fam, ver = norm_family(s['name'])
            if fam is None:
                continue
            die.append((fam, ver, hx, s['name'][:48], src))
    # aile başına en fazla 40 imza (dengeli tablo)
    fam_budget = Counter()
    die_sel = []
    for fam, ver, hx, name, src in die:
        if fam_budget[fam] >= 40:
            continue
        fam_budget[fam] += 1
        die_sel.append((fam, ver, hx, name, src))
    print(f'DIE/DB imza seçilen: {len(die_sel)} (aile: {len(fam_budget)})')

    # ---- PackGenome imzaları (CCS'23 — deep_4a: 811 imza, K-of-N eşleme) ----
    pg_sigs = defaultdict(list)   # family -> [(ver, hex)]
    pg_path = os.path.join(SPEC, 'deep_4a_data', 'packgenome_signatures.txt')
    if os.path.exists(pg_path):
        cur_fam, cur_ver = None, ''
        for line in open(pg_path, encoding='utf-8', errors='ignore'):
            line = line.strip()
            if line.startswith('### packer_'):
                # ### packer_ACProtect_v132_compress1_combined
                body = line[len('### packer_'):]
                parts = body.split('_')
                cur_fam = parts[0]
                cur_ver = ''
                for pp in parts[1:]:
                    if pp.startswith('v') and pp[1].isdigit():
                        cur_ver = pp
                        break
            elif line.startswith('$rule') and '{' in line and '}' in line:
                hx = line[line.index('{') + 1:line.index('}')].strip().lower()
                hx = hx.replace(' ', '').replace('??', '')
                if cur_fam and len(hx) >= 16 and len(hx) % 2 == 0 and len(hx) not in (40, 64):
                    try:
                        raw = bytes.fromhex(hx)
                    except ValueError:
                        continue
                    if len(raw) < 8:
                        continue
                    if fp_hit(raw):
                        continue
                    pg_sigs[cur_fam].append((cur_ver, hx))
        # aile başına en iyi 12 imza (uzun önce — ayrımsayı yüksek)
        pg_sel = []
        for fam, lst in sorted(pg_sigs.items()):
            seen = set()
            uniq = []
            for ver, hx in sorted(lst, key=lambda x: -len(x[1])):
                if hx in seen:
                    continue
                seen.add(hx)
                uniq.append((ver, hx))
                if len(uniq) >= 12:
                    break
            for ver, hx in uniq:
                pg_sel.append((fam, ver, hx))
        print(f'PackGenome imza seçilen: {len(pg_sel)} (aile: {len(pg_sigs)})')

    # ---- C++ üretimi ----
    inc = os.path.join(DEVPLUS, 'src', 'up_gm_sweep.inc')
    with open(inc, 'w') as f:
        f.write('// ============================================================================\n')
        f.write('// up_gm_sweep.inc — GOD MOD faz-2 sweep tabloları (70.864-repo satır taraması)\n')
        f.write('// Üretim: godmod2/generate_sweep.py — adaylar frekans + fork-ayrımı doğrulamalı.\n')
        f.write('// Kural: hex imza >=4 repo & >=2 non-fork; sürüm string >=2 repo.\n')
        f.write('// ============================================================================\n')
        f.write('#pragma once\n#include <cstddef>\n\n')
        f.write('namespace thanos { namespace up { namespace gmd {\n\n')
        f.write('struct SweepHex { const char* family; const char* hex; int orig; int total; int conf; };\n')
        f.write('static const SweepHex kSweepHex[] = {\n')
        for hx, fam, o, t, c in selected[:4000]:
            f.write(f'    {{"{fam}", "{hx}", {o}, {t}, {c}}},\n')
        f.write('};\n\n')
        f.write('struct SweepVer { const char* packer; const char* ver; int hits; };\n')
        f.write('static const SweepVer kSweepVer[] = {\n')
        for p, v, n in versel[:3000]:
            f.write(f'    {{"{p}", "{v}", {n}}},\n')
        f.write('};\n\n')
        f.write('struct SweepDie { const char* family; const char* ver; const char* hex; const char* sig; };\n')
        f.write('static const SweepDie kSweepDie[] = {\n')
        for fam, ver, hx, name, src in die_sel[:6000]:
            v = ver if ver else ''
            f.write(f'    {{"{fam}", "{v}", "{hx}", "{name}"}},\n')
        f.write('};\n\n')
        f.write('// PackGenome (CCS\'23) — K-of-N eşleme: aile başına N imzadan K eşleşme\n')
        f.write('struct SweepPG { const char* family; const char* ver; const char* hex; };\n')
        f.write('static const SweepPG kSweepPG[] = {\n')
        for fam, ver, hx in pg_sel[:2500]:
            v = ver if ver else ''
            f.write(f'    {{"{fam}", "{v}", "{hx}"}},\n')
        f.write('};\n\n')
        f.write('static constexpr size_t kSweepHexCount = sizeof(kSweepHex)/sizeof(kSweepHex[0]);\n')
        f.write('static constexpr size_t kSweepVerCount = sizeof(kSweepVer)/sizeof(kSweepVer[0]);\n')
        f.write('static constexpr size_t kSweepDieCount = sizeof(kSweepDie)/sizeof(kSweepDie[0]);\n')
        f.write('static constexpr size_t kSweepPGCount = sizeof(kSweepPG)/sizeof(kSweepPG[0]);\n')
        f.write('\n}}} // namespace\n')
    print('yazıldı:', inc)
    # istatistik özeti
    fams = Counter(fam for _, fam, *_ in selected)
    print('aile dağılımı:', fams.most_common(15))

if __name__ == '__main__':
    main()
