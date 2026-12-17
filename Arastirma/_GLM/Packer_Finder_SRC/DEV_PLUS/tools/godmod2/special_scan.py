#!/usr/bin/env python3
"""Özel imza-DB taraması: DIE .sgdb, PEiD .txt/.xml, YARA .yara dosyalarını
uzantıdan bağımsız yakalar ve imza kayıtlarını (name + hex pattern) çıkarır.
Kullanım: python3 special_scan.py owner/repo [owner/repo ...]
Çıktı: signals/special_<safe_fn>.json — {repo, sigs: [{name, hex, size}]}
"""
import os, sys, json, subprocess, tempfile, shutil, re, hashlib

BASE = os.path.dirname(os.path.abspath(__file__))
EX = os.path.join(BASE, 'extracted')
SIG = os.path.join(BASE, 'signals')
os.makedirs(EX, exist_ok=True)
os.makedirs(SIG, exist_ok=True)

MAX_FILE = 4 * 1024 * 1024
SKIP_DIRS = {'.git', 'node_modules', '__pycache__'}

# imza-DB formatları:
#  DIE sgdb: [hex data]\nname=...\n[section]... — hex satırları boşluklu/escape'li
#  PEiD userdb: [name]\nsignature=hexstring (uzun hex, ?? maskeli)
#  YARA: rule isim { $x = { AA BB ?? CC } strings }
HEX_SPARSE = re.compile(rb'(?<![0-9A-Fa-f?])[0-9A-F?]{2}(?:[ ,]+[0-9A-F?]{2}){5,}')
HEX_LONG = re.compile(rb'(?<![0-9A-Fa-f?])[0-9A-F?]{24,}(?![0-9A-Fa-f?])')
DIE_NAME = re.compile(rb'^name=(.+)$', re.M)
PEID_NAME = re.compile(rb'^\[(.+?)\]\s*$', re.M)
YARA_RULE = re.compile(rb'(?i)rule\s+([\w]+)')
MASK_OK = re.compile(rb'^[0-9A-Fa-f?]+$')

def is_sigdb(path, name):
    low = name.lower()
    if low.endswith(('.sgdb', '.yara', '.yar', '.rules', '.sign', '.trid', '.pat')):
        return True
    if low.endswith(('.txt', '.xml', '.db', '.json', '.d', '.asc', '.ini')) and (
            'sign' in low or 'userdb' in low or 'peid' in low or 'db' in low
            or 'detect' in low or 'packer' in low or 'sig' in low):
        return True
    return False

def extract_sigs(data):
    """Tüm hex patternleri ve en yakın isimleri çıkar."""
    out = []
    # 1) boşluklu hex dizileri (DIE/YARA gövdesi)
    for m in HEX_SPARSE.finditer(data):
        raw = m.group(0)
        hx = re.sub(rb'[^0-9A-Fa-f?]', b'', raw).decode('ascii', 'ignore').lower()
        if len(hx) >= 12:
            out.append((hx, m.start()))
    # 2) uzun düz hex (PEiD signature=)
    for m in HEX_LONG.finditer(data):
        hx = m.group(0).decode('ascii', 'ignore').lower()
        if len(hx) >= 24:
            out.append((hx, m.start()))
    return out

def near_name(data, off):
    """Pattern'e en yakın önceki isim satırı (DIE name= / PEiD [name] / YARA rule)."""
    window = data[max(0, off - 4000):off]
    best = None
    for rx in (DIE_NAME, PEID_NAME, YARA_RULE):
        for m in rx.finditer(window):
            best = m.group(1).decode('utf-8', 'ignore').strip()
    if not best:
        m = re.search(rb'[\r\n]([A-Za-z0-9_.\- ]{3,60})[\r\n]', window[-300:])
        if m:
            best = m.group(1).decode('utf-8', 'ignore').strip()
    return best or '?'

def scan_repo(fn):
    tar = os.path.join(EX, 'special_' + fn.replace('/', '__') + '.tar.gz')
    d = os.path.join(EX, 'special_' + fn.replace('/', '__'))
    url = f'https://codeload.github.com/{fn}/tar.gz/HEAD'
    r = subprocess.run(['curl', '-sSL', '--max-time', '120', '-o', tar, url],
                       capture_output=True)
    if not os.path.exists(tar) or os.path.getsize(tar) == 0:
        return None
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    subprocess.run(['tar', 'xzf', tar, '--strip-components=1', '--no-same-owner', '-C', d],
                   capture_output=True)
    os.remove(tar)
    sigs = []
    for root, dirs, files in os.walk(d):
        dirs[:] = [x for x in dirs if x not in SKIP_DIRS]
        for name in files:
            p = os.path.join(root, name)
            try:
                if os.path.getsize(p) > MAX_FILE:
                    continue
                with open(p, 'rb') as f:
                    data = f.read()
                if b'\x00' in data[:2048]:
                    continue
            except OSError:
                continue
            if not is_sigdb(p, name):
                continue
            for hx, off in extract_sigs(data):
                nm = near_name(data, off)
                sigs.append({'name': nm, 'hex': hx[:160], 'file': name,
                             'repo': fn})
    shutil.rmtree(d, ignore_errors=True)
    return sigs

if __name__ == '__main__':
    for fn in sys.argv[1:]:
        sigs = scan_repo(fn)
        if sigs is None:
            print(f'{fn}: İNDİRİLEMEDİ')
            continue
        out = os.path.join(SIG, f'special_{fn.replace("/", "__")}.json')
        # dedupe: aynı hex
        seen = {}
        for s in sigs:
            seen.setdefault(s['hex'], s)
        json.dump(list(seen.values()), open(out, 'w'), ensure_ascii=False, indent=0)
        print(f'{fn}: {len(seen)} özgün imza -> {out}')
