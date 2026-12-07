#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
win_fonts.py — Chrome'a GERÇEK Windows font evreni kur (fontconfig beyaz listesi).

PROBLEM (kanıtlandı)
--------------------
Chrome motorları (patchright-hard/playwright-stealth/nodriver-hard) UA'da
Windows derken host'un Linux fontlarıyla render ediyordu:
  - iphey "SVG Computed Style": 124.4063 (camoufox: 125.0000 — Windows metrik)
  - iphey "Client Rects" hash'i iki Chrome motorunda BİREBİR AYNI
    (9d8fd6fcd4169946) → font metrikleri Linux = tutarsızlık sinyali
    (whale/butterfly dedektörlerinin girdisi).

ÇÖZÜM (camoufox'un C++ fontconfig yönteminin port'u)
----------------------------------------------------
1. Gerçek MS corefonts (Arial, Times New Roman, ...) + Wine projesinin
   Tahoma/Marlett/Symbol/Wingding klonları + Selawik (Segoe UI metrik
   klonu) + Carlito (Calibri) + Caladea (Cambria).
2. Klon fontların ADI fonttools ile gerçek Windows adına ÇEVİRİLİR
   ("Carlito" → "Calibri") → font numaralandırma doğru isim görür.
3. Tek dizinlik FONTCONFIG_FILE: Chrome SADECE bu seti görür — Linux
   fontları (DejaVu/Noto/URW) tarayıcıdan tamamen KAYBOLUR.
4. fontconfig alias'ları eksik Windows fontlarını var eder (Consolas →
   Courier New vb.) → CSS genişlik ölçümü "kurulu" der.

KULLANIM
--------
  python3 win_fonts.py setup     # indir + kur (~/.browser-stealth/fonts)
  python3 win_fonts.py status    # kurulumu göster
  python3 win_fonts.py test      # Chrome'da font numaralandırma testi
"""

import os
import subprocess
import sys
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
FONTS_DIR = os.path.expanduser("~/.browser-stealth/fonts/win")
CACHE_DIR = os.path.expanduser("~/.browser-stealth/fonts/cache")
CONF_PATH = os.path.expanduser("~/.browser-stealth/fonts/fonts-win.conf")
DL_CACHE = os.path.expanduser("~/.browser-stealth/fonts/_dl")

# ---------------------------------------------------------------- indirme

COREFONT_CABS = [
    "arial32", "arialb32", "comic32", "courie32", "georgi32", "impact32",
    "times32", "trebuc32", "verdan32", "webdin32",
]
SF_URL = "https://downloads.sourceforge.net/corefonts/{}.exe"
SELAWIK_URL = ("https://github.com/microsoft/Selawik/releases/download/"
               "1.01/Selawik_Release.zip")
# Debian havuzundan (apt download root istemez, dpkg -x yeterli)
DEB_PKGS = ["fonts-crosextra-carlito", "fonts-crosextra-caladea", "fonts-wine"]

# Klon → gerçek Windows aile adı (fonttools ile ad tablosu yeniden yazılır)
RENAME_MAP = {
    "Selawik": "Segoe UI",
    "Carlito": "Calibri",
    "Caladea": "Cambria",
}
# Wine fontlarının zaten doğru isimleri var (Tahoma, Marlett, Symbol,
# Wingdings, MS Sans Serif, Small Fonts, System).

# Eksik Windows fontları — fontconfig alias'ları (CSS varlık testini geçer)
ALIASES = [
    ("Consolas", "Courier New"),
    ("Consola", "Courier New"),
    ("Candara", "Calibri"),
    ("Corbel", "Calibri"),
    ("Constantia", "Cambria"),
    ("Bahnschrift", "Segoe UI"),
    ("Segoe MDL2 Assets", "Webdings"),
    ("Segoe Fluent Icons", "Webdings"),
    ("Segoe Print", "Segoe UI"),
    ("Segoe Script", "Segoe UI"),
    ("Segoe UI Symbol", "Segoe UI"),
    ("Segoe UI Emoji", "Segoe UI"),
    ("Segoe UI Historic", "Segoe UI"),
    ("Sitka Small", "Cambria"),
    ("Sitka Text", "Cambria"),
    ("Sitka Heading", "Cambria"),
    ("Sitka Subheading", "Cambria"),
    ("Sitka Display", "Cambria"),
    ("Sitka Banner", "Cambria"),
    ("Ebrima", "Segoe UI"),
    ("Gadugi", "Segoe UI"),
    ("Gabriola", "Cambria"),
    ("Ink Free", "Segoe Print"),
    ("Javanese Text", "Segoe UI"),
    ("Leelawadee UI", "Segoe UI"),
    ("Lucida Console", "Courier New"),
    ("Lucida Sans Unicode", "Arial"),
    ("Lucida Sans", "Arial"),
    ("Franklin Gothic Medium", "Arial"),
    ("Franklin Gothic Book", "Arial"),
    ("Franklin Gothic Demi", "Arial"),
    ("Franklin Gothic Heavy", "Arial"),
    ("Microsoft Sans Serif", "Arial"),
    ("Microsoft New Tai Lue", "Segoe UI"),
    ("Microsoft PhagsPa", "Segoe UI"),
    ("Microsoft Tai Le", "Segoe UI"),
    ("Microsoft Himalaya", "Segoe UI"),
    ("Microsoft Yi Baiti", "Segoe UI"),
    ("Microsoft JhengHei", "Segoe UI"),
    ("Microsoft YaHei", "Segoe UI"),
    ("MV Boli", "Segoe UI"),
    ("Nirmala UI", "Segoe UI"),
    ("Palatino Linotype", "Georgia"),
    ("Bookshelf Symbol 7", "Webdings"),
    ("Marlett", "Marlett"),      # wine'da VAR (gerçek)
    ("Wingdings 2", "Wingdings"),
    ("Wingdings 3", "Wingdings"),
]


# ----------------------------------------------------------------------------
# GERÇEK MS fontları (tur-2b): metrik birebir Windows için ŞART.
# Selawik/Carlito 'metric-compatible' idi ama client-rects ölçümleri
# birebir Windows'tan sapıyordu. Kaynak (GitHub LFS aynası):
#   https://github.com/aaronlee09-max/datatronics  (fonts/ dizini)
# İlgililer: calibri*, candara*, consola*, corbel*, constan*, segoeui*,
# segmdl2, tahoma*, trebuc*, pala*, symbol, wingding, gadugi...
WINREAL_REPO = "aaronlee09-max/datatronics"
WINREAL_FILES = [
    "Candara.ttf", "Candarab.ttf", "Candarai.ttf", "Candaraz.ttf",
    "corbel.ttf", "corbelb.ttf", "corbeli.ttf", "corbelz.ttf",
    "constan.ttf", "constanb.ttf", "constani.ttf", "constanz.ttf",
    "consola.ttf", "consolab.ttf", "consolai.ttf", "consolaz.ttf",
    "calibri.ttf", "calibrib.ttf", "calibrii.ttf", "calibriz.ttf",
    "calibril.ttf", "calibrili.ttf",
    "segoeui.ttf", "segoeuib.ttf", "segoeuii.ttf", "segoeuiz.ttf",
    "segmdl2.ttf", "tahoma.ttf", "tahomabd.ttf",
    "trebuc.ttf", "trebucbd.ttf", "trebucbi.ttf", "trebucit.ttf",
    "pala.ttf", "palab.ttf", "palai.ttf", "palabi.ttf",
    "symbol.ttf", "wingding.ttf", "gadugi.ttf", "segoepr.ttf",
    "segoesc.ttf", "lfax.ttf", "lucon.ttf", "monotype.ttf", "msoutlook.ttf",
]


def download_winreal(dl_dir):
    """Gerçek MS fontlarını LFS media ucundan indir (fontconfig whitelist'e)."""
    import urllib.parse
    import urllib.request
    os.makedirs(dl_dir, exist_ok=True)
    ok = 0
    for f in WINREAL_FILES:
        dst = os.path.join(dl_dir, f)
        if os.path.exists(dst) and os.path.getsize(dst) > 50000:
            ok += 1
            continue
        url = ("https://media.githubusercontent.com/media/"
               + WINREAL_REPO + "/main/fonts/" + urllib.parse.quote(f))
        req = urllib.request.Request(url, headers={"User-Agent": "curl/8"})
        try:
            with urllib.request.urlopen(req, timeout=150) as r, open(dst, "wb") as o:
                o.write(r.read())
            if os.path.getsize(dst) > 50000:
                ok += 1
            else:
                os.remove(dst)
        except Exception:
            pass
    return ok


FONTCONFIG_CONF = """<?xml version="1.0"?>
<!DOCTYPE fontconfig SYSTEM "fonts.dtd">
<!--
  fonts-win.conf — Chrome'a SADECE Windows font evrenini göster.
  Kullanım: FONTCONFIG_FILE=~/.browser-stealth/fonts/fonts-win.conf
  (Linux fontları DejaVu/Noto/URW bu konfigle tarayıcıdan kaybolur)
-->
<fontconfig>
  <dir>{fonts_dir}</dir>
  <cachedir>{cache_dir}</cachedir>

  <!-- Varsayılan genel aileler Windows karşılıklarına -->
  <alias><family>serif</family><prefer><family>Times New Roman</family></prefer></alias>
  <alias><family>sans-serif</family><prefer><family>Segoe UI</family></prefer></alias>
  <alias><family>monospace</family><prefer><family>Consolas</family></prefer></alias>
  <alias><family>cursive</family><prefer><family>Comic Sans MS</family></prefer></alias>
  <alias><family>fantasy</family><prefer><family>Impact</family></prefer></alias>

  <!-- Varsayılan font: Segoe UI (gerçek Windows'taki gibi) -->
  <match target="pattern">
    <test qual="any" name="family"><string>sans</string></test>
    <edit name="family" mode="assign" binding="same"><string>Segoe UI</string></edit>
  </match>
{alias_block}
</fontconfig>
"""


def sh(cmd, **kw):
    return subprocess.run(cmd, shell=isinstance(cmd, str), check=True,
                          capture_output=True, text=True, **kw)


def log(msg):
    print(f"[win_fonts] {msg}", flush=True)


def download_setup():
    os.makedirs(FONTS_DIR, exist_ok=True)
    os.makedirs(DL_CACHE, exist_ok=True)
    os.makedirs(CACHE_DIR, exist_ok=True)

    # 1) mscorefonts
    need_cab = any(not os.path.exists(os.path.join(DL_CACHE, f"{n}.exe"))
                   for n in COREFONT_CABS)
    if need_cab:
        for name in COREFONT_CABS:
            dst = os.path.join(DL_CACHE, f"{name}.exe")
            if os.path.exists(dst):
                continue
            log(f"indir: corefonts/{name}.exe")
            req = urllib.request.Request(SF_URL.format(name),
                                          headers={"User-Agent": "curl/8"})
            with urllib.request.urlopen(req, timeout=120) as r, \
                    open(dst, "wb") as f:
                f.write(r.read())

    # 2) Selawik zip
    selawik_zip = os.path.join(DL_CACHE, "Selawik_Release.zip")
    if not os.path.exists(selawik_zip):
        log("indir: Selawik_Release.zip")
        req = urllib.request.Request(SELAWIK_URL,
                                     headers={"User-Agent": "curl/8"})
        with urllib.request.urlopen(req, timeout=120) as r, \
                open(selawik_zip, "wb") as f:
            f.write(r.read())

    # 3) Debian paketleri (carlito/caladea/wine) — apt download root'suz
    for pkg in DEB_PKGS:
        if os.path.exists(os.path.join(DL_CACHE, pkg + ".done")):
            continue
        log(f"indir: apt {pkg}")
        sh(["apt", "download", pkg], cwd=DL_CACHE)
        # .deb'leri aç
        for fn in os.listdir(DL_CACHE):
            if fn.startswith(pkg) and fn.endswith(".deb"):
                sh(["dpkg", "-x", os.path.join(DL_CACHE, fn),
                    os.path.join(DL_CACHE, pkg + "_x")])
        open(os.path.join(DL_CACHE, pkg + ".done"), "w").write("ok")


def _copy_tree(src, dst, renames=None):
    """src'ten dst'ye .ttf/.otf kopyala; renames: {family_lower: new_family}"""
    import shutil
    n = 0
    for root, _dirs, files in os.walk(src):
        for fn in files:
            if not fn.lower().endswith((".ttf", ".otf")):
                continue
            srcf = os.path.join(root, fn)
            # aile adını oku
            try:
                from fontTools.ttLib import TTFont
                f = TTFont(srcf, lazy=True)
                fam = (f["name"].getDebugName(1) or "")
                sub = (f["name"].getDebugName(2) or "")
                f.close()
            except Exception:
                fam, sub = "", ""
            new_fam = None
            if renames:
                for k, v in renames.items():
                    if k.lower() == fam.lower():
                        new_fam = v
                        break
            base = os.path.basename(fn)
            dstf = os.path.join(dst, base)
            if new_fam:
                _rename_font(srcf, dstf, new_fam, fam, sub)
            else:
                shutil.copy2(srcf, dstf)
            n += 1
    return n


def _rename_font(srcf, dstf, new_family, old_family, old_sub):
    """fonttools ile aile adını değiştir (tüm name kayıtları)."""
    from fontTools.ttLib import TTFont
    f = TTFont(srcf)
    name = f["name"]
    # nameID: 1 aile, 2 alt aile, 4 tam ad, 6 postscript, 16 tipo. aile, 17 tipo. alt
    ps_new = new_family.replace(" ", "") + "-" + \
        (old_sub or "Regular").replace(" ", "")
    for rec in name.names:
        if rec.nameID == 1:
            rec.string = new_family
        elif rec.nameID == 2:
            pass  # alt aile (Bold/Italic) aynı kalsın
        elif rec.nameID == 4:
            rec.string = f"{new_family} {old_sub or ''}".strip()
        elif rec.nameID == 6:
            rec.string = ps_new
        elif rec.nameID == 16:
            rec.string = new_family
        elif rec.nameID == 17:
            pass
    f.save(dstf)
    f.close()


def build_font_dir():
    import shutil
    if os.path.exists(FONTS_DIR):
        shutil.rmtree(FONTS_DIR)
    os.makedirs(FONTS_DIR, exist_ok=True)
    os.makedirs(CACHE_DIR, exist_ok=True)

    total = 0
    # a) corefonts (cab → ttf) — cabextract yoksa: python'un cab desteği yok;
    #    indirilen .exe'leri /tmp/cabx cabextract ile aç (kurulumda varsa)
    cabx = "/tmp/cabx/usr/bin/cabextract"
    ttf_out = os.path.join(DL_CACHE, "core_ttf")
    os.makedirs(ttf_out, exist_ok=True)
    if shutil.which("cabextract") or os.path.exists(cabx):
        env = dict(os.environ)
        if os.path.exists("/tmp/cabx/usr/lib/x86_64-linux-gnu"):
            env["LD_LIBRARY_PATH"] = "/tmp/cabx/usr/lib/x86_64-linux-gnu"
        for name in COREFONT_CABS:
            sh([cabx, "-q", "-d", ttf_out, "-L",
                os.path.join(DL_CACHE, f"{name}.exe")], env=env)
        total += _copy_tree(ttf_out, FONTS_DIR)
    else:
        log("UYARI: cabextract yok — corefonts atlandı (setup'ı tekrar koştur)")

    # b) Selawik → "Segoe UI" olarak yeniden adlandır
    sel_ttf = os.path.join(DL_CACHE, "selawik_ttf")
    os.makedirs(sel_ttf, exist_ok=True)
    import zipfile
    with zipfile.ZipFile(os.path.join(DL_CACHE, "Selawik_Release.zip")) as z:
        for n in z.namelist():
            if n.endswith(".ttf"):
                z.extract(n, sel_ttf)
    total += _copy_tree(sel_ttf, FONTS_DIR, renames=RENAME_MAP)

    # c) Carlito → Calibri, Caladea → Cambria
    total += _copy_tree(os.path.join(DL_CACHE,
                                     "fonts-crosextra-carlito_x"),
                        FONTS_DIR, renames=RENAME_MAP)
    total += _copy_tree(os.path.join(DL_CACHE,
                                     "fonts-crosextra-caladea_x"),
                        FONTS_DIR, renames=RENAME_MAP)
    # c2) GERÇEK MS fontları (metrik birebir — candara/consola/corbel/...)
    winreal_dir = os.path.join(DL_CACHE, "winreal")
    os.makedirs(winreal_dir, exist_ok=True)
    n_winreal = download_winreal(winreal_dir)
    log(f"gerçek MS font indirildi: {n_winreal}/{len(WINREAL_FILES)}")
    total += _copy_tree(winreal_dir, FONTS_DIR)
    # Carlito/Caladea klonları ARTIK GEREKSİZ (gerçekleri var) → temizle
    for stale in ("Carlito-Regular.ttf", "Carlito-Bold.ttf",
                  "Carlito-Italic.ttf", "Carlito-BoldItalic.ttf",
                  "Caladea-Regular.ttf", "Caladea-Bold.ttf",
                  "Caladea-Italic.ttf", "Caladea-BoldItalic.ttf"):
        p = os.path.join(FONTS_DIR, stale)
        if os.path.exists(p) and n_winreal >= 20:
            os.remove(p)
    # d) Wine fontları (Tahoma, Marlett, Symbol, Wingdings, MS Sans Serif...)
    wine_dir = os.path.join(DL_CACHE, "fonts-wine_x", "usr", "share",
                            "wine", "fonts")
    for keep in ("tahoma.ttf", "tahomabd.ttf", "marlett.ttf", "symbol.ttf",
                 "wingding.ttf", "ms_sans_serif.ttf", "system.ttf",
                 "small_fonts.ttf", "courier.ttf"):
        p = os.path.join(wine_dir, keep)
        if os.path.exists(p):
            shutil.copy2(p, os.path.join(FONTS_DIR, keep))
            total += 1
    log(f"font dizini: {FONTS_DIR} ({total} font)")


def build_conf():
    parts = []
    for alias_from, alias_to in ALIASES:
        if alias_from == alias_to:
            continue
        parts.append(
            f'  <alias binding="same"><family>{alias_from}</family>'
            f'<accept><family>{alias_to}</family></accept></alias>')
    conf = FONTCONFIG_CONF.format(fonts_dir=FONTS_DIR, cache_dir=CACHE_DIR,
                                  alias_block="\n".join(parts))
    with open(CONF_PATH, "w") as f:
        f.write(conf)
    log(f"fontconfig: {CONF_PATH}")
    # cache'i tazele
    env = dict(os.environ)
    env["FONTCONFIG_FILE"] = CONF_PATH
    sh(["fc-cache", "-f"], env=env)
    out = sh(["fc-list", ": family"], env=env).stdout
    fams = sorted(set(l.strip() for l in out.splitlines() if l.strip()))
    log(f"Chrome göreceği font aileleri ({len(fams)}):")
    for fam in fams:
        print("   ", fam)


def cmd_setup(_args):
    download_setup()
    build_font_dir()
    build_conf()
    print("\nKULLANIM: Chrome'u şu env ile başlat:")
    print(f"  FONTCONFIG_FILE={CONF_PATH}")


def cmd_status(_args):
    print("font dizini :", FONTS_DIR,
          "VAR" if os.path.isdir(FONTS_DIR) else "YOK")
    print("fontconfig   :", CONF_PATH,
          "VAR" if os.path.exists(CONF_PATH) else "YOK")
    if os.path.isdir(FONTS_DIR):
        n = len([f for f in os.listdir(FONTS_DIR)
                 if f.lower().endswith((".ttf", ".otf"))])
        print("font sayısı :", n)


def cmd_test(_args):
    """Chrome'u whitelist config'iyle aç; font varlık testi yap."""
    sys.path.insert(0, HERE)
    import stealth_browser as sb
    from playwright.sync_api import sync_playwright
    xvfb = sb.Xvfb(1366, 768)
    xvfb.start()
    env = dict(os.environ)
    env["FONTCONFIG_FILE"] = CONF_PATH
    pw = sync_playwright().start()
    try:
        # env'i launch ile aktar — playwright env'i devralır (subprocess)
        b = pw.chromium.launch(
            headless=False, executable_path=sb._chrome_binary()[0],
            args=["--enable-unsafe-swiftshader"], env=env)
        pg = b.new_page()
        pg.goto("about:blank")
        res = pg.evaluate("""
() => {
  // 1) document.fonts.check ile varlık testi
  // 2) genişlik farkı testi (düzgün: metin + gerçek fallback)
  const probes = ['Arial','Segoe UI','Calibri','Cambria','Consolas','Tahoma',
    'Times New Roman','Verdana','Courier New','Wingdings','Marlett','Candara',
    'Corbel','Bahnschrift','Impact','Georgia','Lucida Console','Palatino',
    'Comic Sans MS','Nirmala UI','Sitka Text','Symbol','MS Sans Serif',
    'Segoe MDL2 Assets','Ink Free','Ebrima','Gadugi','Gabriola','Javanese Text',
    'Leelawadee UI','Franklin Gothic Medium','MV Boli','Constantia',
    'Segoe UI Emoji','Segoe Print','Segoe Script','Segoe UI Symbol',
    'DejaVu Sans','Noto Sans','Noto Serif','Liberation Sans','Ubuntu',
    'Cantarell','FreeSans','URW Bookman','P052','Nimbus Roman','Cousine',
    'Arimo','Tinos','Carlito','Selawik','Caladea'];
  const span = document.createElement('span');
  span.textContent = 'mmmmmmmmmmlliWWW@#0123';
  span.style.cssText = 'position:absolute;left:-9999px;top:0;font-size:72px;' +
    'visibility:hidden;white-space:nowrap;';
  document.body.appendChild(span);
  const probe = (font) => {
    // fallback: gerçekten VAROLMAYAN bir aile
    span.style.fontFamily = "'__missing_font_xyz__', serif";
    const baseSerif = span.offsetWidth;
    span.style.fontFamily = "'__missing_font_xyz__', monospace";
    const baseMono = span.offsetWidth;
    span.style.fontFamily = `'${font}', '__missing_font_xyz__', serif`;
    const w = span.offsetWidth;
    // 3 durum: serif fallback'a eşit → yok; farklı → var (font devrede)
    return { font, w, baseSerif, baseMono,
             present: w !== baseSerif && w !== baseMono };
  };
  const out = { present: [], details: [] };
  for (const f of probes) {
    const r = probe(f);
    if (r.present) out.present.push(f);
    else out.details.push(r);
  }
  out.check = {};
  for (const f of ['Arial','Segoe UI','Calibri','Consolas','DejaVu Sans']) {
    try { out.check[f] = document.fonts.check(`12px '${f}'`); } catch(e) {}
  }
  return out;
}""")
        print("BULUNAN fontlar:", res.get("present"))
        print("document.fonts.check:", res.get("check"))
        linux = [f for f in res.get("present", []) if f in (
            'DejaVu Sans','Noto Sans','Noto Serif','Liberation Sans','Ubuntu',
            'Cantarell','FreeSans','URW Bookman','P052','Nimbus Roman',
            'Cousine','Arimo','Tinos','Carlito','Selawik','Caladea')]
        print("LINUX SIZINTISI:", linux if linux else "YOK ✓")
        b.close()
    finally:
        pw.stop()
        xvfb.stop()


def main():
    import argparse
    ap = argparse.ArgumentParser(prog="win_fonts.py")
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("setup")
    sub.add_parser("status")
    sub.add_parser("test")
    args = ap.parse_args()
    {"setup": cmd_setup, "status": cmd_status, "test": cmd_test}[args.cmd](args)


if __name__ == "__main__":
    main()
