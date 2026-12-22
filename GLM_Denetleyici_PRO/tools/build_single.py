#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""GLM_Denetleyici_PRO v2.0 — tek-dosya üretim hattı.

Paket modüllerini (glm_denetci_pro/*) bağımlılık sırasıyla birleştirip
bağımsız çalışan glm_denetci.py ÜRETİR (kaynak kod tek elden — paket ve
tek-dosya asla birbirinden kopmaz):

  1) modüller sırayla okunur (MANIFEST)
  2) `from .x import y` (paket-içi) satırları sökülür — birleşik dosyada tüm
     adlar küresel ad alanında zaten mevcut; stdlib import'ları yerinde
     kalır (tekrarları zararsızdır)
  3) satır-koruma: çok satırlı parantezli paket-içi import'lar da sökülür
  4) py_compile + `--help` + `version` parite dumanı testi

Kullanım:  python3 tools/build_single.py [--check]
  --check : yalnız doğrular (dosyayı yeniden yazmaz) — CI/Makefile için.
"""
import os
import py_compile
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
PKG = os.path.join(ROOT, "glm_denetci_pro")
OUT = os.path.join(ROOT, "glm_denetci.py")

# bağımlılık sırası: config önce (sabitler), cli en sonda (main)
MANIFEST = [
    "config", "security", "net", "auth", "zai_api", "tree", "render",
    "loopdetect", "deliverables", "githublab", "sparse", "auditpack",
    "report", "cli",
]

REL_IMPORT = re.compile(r"^\s*from\s+\.[\w.]*\s*import\b")

HEADER = '''#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
GLM_Denetleyici_PRO v%s — TEK-DOSYA EDİSYONU (portable, stdlib-only, Python 3.8+)
================================================================================================
Bu dosya tools/build_single.py tarafından glm_denetci_pro/ paket modüllerinden
OTOMATİK üretilir — elle düzenlemeyin; kaynağı glm_denetci_pro/*.py + build_single.py.

NE YAPAR (mekanik kol — denetim hükmünü skills/GOD_MOD_DENETCI_SKILL.md verir):
  1) TOKEN   : Bearer JWT doğrular; bayatsa __Secure-owui_refresh ile yeniler
               (/api/v1/auths/refresh + X-WebUI-CSRF:1 — canlı doğrulandı).
  2) HESAP   : --accounts accounts.json --account "Hesap 9" ile çoklu hesap.
  3) ÇEKİM   : Chatlinkteki TÜM mesajlar (ağaç + alternatif dallar):
               TIP 1 (default): normal mesaj + planlar | TIP 2: + düşünme + komutlar.
  4) PENCERE : > --last mesaj varsa analiz penceresi = son N (default 50).
  5) DOSYA   : zip/rar/dosya tespiti (storage API) + --files indirme +
               ZIP bütünlük doğrulama (testzip) + arşiv iç envanteri.
  6) GITHUB  : repo tespiti + varlık testi + klon; --clone-mode sparse ile
               blob-filtreli seçici indirme; 'pushladım' ama repo YOK → bulgu.
  7) DÖNGÜ   : döngü-dedektörü — kullanıcı eko'su, tekrarlanan iddialar,
               erteleme dili, AÇIK kalan görev maddeleri → LOOP_BULGULARI.md.
  8) ÇIKTI   : denetim_girdisi.md paketi → beyin (skill) 6-faz hattını koşar.

KULLANIM:
  python3 glm_denetci.py --token <JWT> [--refresh <owui>] --chat <link|id> [seçenekler]
  python3 glm_denetci.py --accounts accounts.json --account "Hesap 9" --chat <link|id>
  python3 glm_denetci.py list-chats --token <JWT>            # id bulmak için
  python3 glm_denetci.py sparse --repo <url> --dirs klasor1,klasor2
  python3 glm_denetci.py doctor                              # ortam öz-diyagnostiği
  python3 glm_denetci.py version

ÇIKTI DİZİNİ (--out):
  sohbet_tip{1,2}.md        analiz penceresi dökümü (redakte)
  sohbet_tam_tip{1,2}.md    TÜM mesajlar (alternatif dallar dahil)
  sohbet_ham.json           ham veri (0600 — token içerebilir)
  LOOP_BULGULARI.md         döngü-dedektörü sinyalleri (eksik bırakılan işler)
  dosyalar/ + DOSYA_LISTESI.md   (bütünlük + envanter sütunlarıyla)
  repolar/ + REPO_LISTESI.md
  denetim_girdisi.md        ← DENETÇİ BEYNİNİN GİRDİSİ
  ozet.json  ·  glm_denetci_state.json (0600)

GÜVENLİK: token/refresh hiçbir çıktıya kasıtlı yazılmaz; dökümlerde REDAKTÖR
çalışır ([JWT-RED], github_pat_[RED], __Secure-owui_refresh=[RED]).
""" '''

TAIL = '''

if __name__ == "__main__":
    sys.exit(main())
'''


def strip_relative_imports(src):
    """Paket-içi import satırlarını (çok satırlı parantez dahil) söker."""
    lines = src.split("\n")
    out, i = [], 0
    while i < len(lines):
        if REL_IMPORT.match(lines[i]):
            # parantezler açık mı? kapanana kadar yut
            depth = lines[i].count("(") - lines[i].count(")")
            out.append("")
            i += 1
            while depth > 0 and i < len(lines):
                depth += lines[i].count("(") - lines[i].count(")")
                i += 1
            continue
        out.append(lines[i])
        i += 1
    return "\n".join(out)


def module_body(path):
    with open(path, encoding="utf-8") as f:
        src = f.read()
    # shebang + coding satırlarını at (tek-dosyada header var)
    lines = src.split("\n")
    while lines and (lines[0].startswith("#!") or
                     lines[0].startswith("# -*- coding")):
        lines = lines[1:]
    src = "\n".join(lines)
    return strip_relative_imports(src)


def build():
    parts = []
    for name in MANIFEST:
        p = os.path.join(PKG, name + ".py")
        if not os.path.exists(p):
            sys.exit(f"eksik modül: {p}")
        parts.append(f"# " + "=" * 76)
        parts.append(f"# >>> MODÜL: glm_denetci_pro/{name}.py")
        parts.append(f"# " + "=" * 76)
        parts.append(module_body(p))
    body = "\n".join(parts)
    from glm_denetci_pro import config as _cfg  # sadece sürüm almak için
    return HEADER % _cfg.__VERSION__ + "\n\n" + body + TAIL


def verify():
    r = subprocess.run([sys.executable, "-m", "py_compile", OUT],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print("py_compile BAŞARISIZ:\n" + r.stderr[:2000])
        return False
    for args in (["--help"], ["version"], ["doctor"]):
        r = subprocess.run([sys.executable, OUT] + args,
                           capture_output=True, text=True, timeout=60)
        if r.returncode != 0 and args != ["doctor"]:
            print(f"{args} duman testi BAŞARISIZ (rc={r.returncode}):\n{r.stderr[:600]}")
            return False
    # paket ile parite: sürüm aynı mı
    a = subprocess.run([sys.executable, OUT, "version"], capture_output=True, text=True)
    b = subprocess.run([sys.executable, "-m", "glm_denetci_pro", "version"],
                       capture_output=True, text=True, cwd=ROOT)
    if a.stdout.strip() != b.stdout.strip():
        print("PARİTE hatası: paket/tek-dosya sürümleri farklı:\n"
              f"  tek-dosya: {a.stdout.strip()}\n  paket    : {b.stdout.strip()}")
        return False
    print("TEK-DOSYA doğrulandı: py_compile OK · --help OK · version OK · paket paritesi OK")
    return True


def main():
    if "--check" in sys.argv:
        return 0 if verify() else 1
    blob = build()
    with open(OUT, "w", encoding="utf-8") as f:
        f.write(blob)
    n_lines = blob.count("\n") + 1
    print(f"üretildi: {OUT} ({n_lines} satır, {len(blob)} bayt)")
    return 0 if verify() else 1


if __name__ == "__main__":
    sys.path.insert(0, ROOT)
    sys.exit(main())
