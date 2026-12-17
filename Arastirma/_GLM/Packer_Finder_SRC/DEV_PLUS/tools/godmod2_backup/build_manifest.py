#!/usr/bin/env python3
"""GOD MOD SSS TIER faz-2: 70,864 repo'luk part manifest üretimi.
Askeri düzen: öncelik = koruyucu-özel kategoriler önce, SRB (Serbest-Diğer) en son.
Her part ~3.000-5.000 repo (kullanıcı ölçüsü). Süreklilik: manifest bir kere üretilir,
pipeline state dosyasıyla kaldığı yerden devam eder."""
import json, os

BASE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(BASE)
keeps = json.load(open(os.path.join(ROOT, 'classified.json')))['keeps']

# Kategori -> DEEP kodu eşlemesi (kullanıcının listesi)
CAT2CODE = {
    'VMProtect': 'VMP', 'Themida / WinLicense': 'THM', 'Enigma Protector': 'ENG',
    'ConfuserEx': 'CFX', 'Eazfuscator': 'EAZ', '.NET Reactor': 'NTR',
    'SmartAssembly': 'SMA', 'de4dot & .NET Deobfuscator': 'D4',
    'UPX': 'UPX', 'Klasik PE Protector/Packer': 'KPE',
    'Generic PE Unpacker / Emulator': 'EMU', 'Android / Mobil 脱壳 · APK/Dex': 'DRX',
    'PyInstaller / Python Bytecode': 'PYC', 'Electron / asar / Node.js': 'ASR',
    'JavaScript Deobfuscator': 'JS', 'Java / JVM Deobfuscator': 'JVM',
    'AutoIt / Script Packer': 'A3X', 'Kurulum Çıkarıcı (NSIS/Inno/InstallShield/MSI)': 'KUR',
    'WeChat Mini-Program (wxapkg)': 'WXA', 'Firmware / IoT Çıkarıcı': 'IOT',
    'Serbest — Devirt / Bilinmeyen VM': 'DEV', 'Serbest — Oyun (Motor/Script/Arşiv)': 'OYN',
    'Serbest — Diğer': 'SRB', 'Packer Tespit & Analiz': 'DET',
}

def split_half(items, n=2):
    """Yıldız sıralı listeyi n parçaya interleave-ederek böl (her parçada iyi repolar dengeli)."""
    s = sorted(items, key=lambda r: -(r.get('stars') or 0))
    return [s[i::n] for i in range(n)]

by_cat = {}
for r in keeps:
    by_cat.setdefault(r.get('_cat', 'SRB'), []).append(r)

# --- PART PLANI (öncelik sırası) ---
parts = []
p01 = by_cat.get('VMProtect', []) + by_cat.get('Themida / WinLicense', []) + \
      by_cat.get('Enigma Protector', []) + by_cat.get('AutoIt / Script Packer', []) + \
      by_cat.get('Packer Tespit & Analiz', [])
parts.append(('P01', 'VMP+THM+ENG+A3X+DET', p01))
p02 = by_cat.get('ConfuserEx', []) + by_cat.get('Eazfuscator', []) + \
      by_cat.get('.NET Reactor', []) + by_cat.get('SmartAssembly', [])
parts.append(('P02', 'CFX+EAZ+NTR+SMA', p02))
d4 = split_half(by_cat.get('de4dot & .NET Deobfuscator', []), 2)
parts.append(('P03', 'D4-A', d4[0])); parts.append(('P04', 'D4-B', d4[1]))
p05 = by_cat.get('UPX', []) + by_cat.get('Klasik PE Protector/Packer', []) + \
      by_cat.get('Generic PE Unpacker / Emulator', [])
parts.append(('P05', 'UPX+KPE+EMU', p05))
drx = split_half(by_cat.get('Android / Mobil 脱壳 · APK/Dex', []), 2)
parts.append(('P06', 'DRX-A+ASR', drx[0] + by_cat.get('Electron / asar / Node.js', [])))
parts.append(('P07', 'DRX-B', drx[1]))
parts.append(('P08', 'PYC+JS', by_cat.get('PyInstaller / Python Bytecode', []) +
              by_cat.get('JavaScript Deobfuscator', [])))
wxa = split_half(by_cat.get('WeChat Mini-Program (wxapkg)', []), 2)
parts.append(('P09', 'JVM+KUR+WXA-A', by_cat.get('Java / JVM Deobfuscator', []) +
              by_cat.get('Kurulum Çıkarıcı (NSIS/Inno/InstallShield/MSI)', []) + wxa[0]))
parts.append(('P10', 'WXA-B+IOT+DEV', wxa[1] + by_cat.get('Firmware / IoT Çıkarıcı', []) +
              by_cat.get('Serbest — Devirt / Bilinmeyen VM', [])))
oyn = split_half(by_cat.get('Serbest — Oyun (Motor/Script/Arşiv)', []), 2)
parts.append(('P11', 'OYN-A', oyn[0]))
srb = sorted(by_cat.get('Serbest — Diğer', []), key=lambda r: -(r.get('stars') or 0))
rest = oyn[1] + srb
CH = 5000
i = 12
while rest:
    chunk, rest = rest[:CH], rest[CH:]
    parts.append((f'P{i:02d}', (f'OYN-B+SRB-{i-11}' if i == 12 else f'SRB-{i-11}'), chunk))
    i += 1

total = 0
manifest = []
for pid, desc, repos in parts:
    total += len(repos)
    for r in repos:
        manifest.append({
            'fn': r['fn'], 'cat': r.get('_cat', ''), 'code': CAT2CODE.get(r.get('_cat', ''), '???'),
            'stars': r.get('stars') or 0, 'lang': r.get('lang') or '', 'fork': bool(r.get('fork')),
            'part': pid, 'status': 'pending',
        })
    print(f'{pid}  {desc:16s}  {len(repos):6d} repo')
print(f'TOPLAM: {total}')
json.dump(manifest, open(os.path.join(BASE, 'manifest.json'), 'w'), ensure_ascii=False)
print('manifest.json yazıldı')
