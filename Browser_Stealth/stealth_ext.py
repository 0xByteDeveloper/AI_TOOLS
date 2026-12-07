#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
stealth_ext.py — Chrome MV3 stealth uzantısı (document_start, MAIN world).

NEDEN UZANTI?
-------------
Tur-2'de kanıtlandı (nodriver 0.50.8 + Chrome 158 + iphey):
  1. nodriver'da addScriptToEvaluateOnNewDocument KAYDI navigasyonlarda
     sessizce ölülüyor (script id=1 döner; example.com'da çalışıyor,
     yeni sayfada çalışmıyor — title/DOM testiyle kanıt).
  2. run_immediately=True ile yükleme sonrası enjekte çalışıyordu AMA
     iphey.com CSP'si CDP enjeksisyonunu engelliyor (__SC3__=false kaldı).
  3. patchright add_init_script + ham CDP script'i BİLİNÇLİ blokluyor.

ÇÖZÜM: uzantı. MV3 content script:
  - run_at: document_start → sayfa script'lerinden ÖNCE çalışır
    (iphey'in 'quick phase' WASM koleksiyonu bile görmez)
  - world: MAIN → sayfanın JS dünyasında (prototype yamaları sayfaya düşer)
  - content script'ler sayfa CSP'sinden MUAF
  - --load-extension ortam seviyesinde: patchright bile engelleyemez

KULLANIM (motolar otomatik yapar):
  python3 stealth_ext.py build --out /tmp/stealth_ext_XXX   # uzantı üret
  # Chrome bayrakları: --load-extension=DIR --disable-extensions-except=DIR
"""

import argparse
import json
import os
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)


def build_extension(outdir=None, fp=None, ext_js=None):
    """Bir 'fingerprint enjeksiyon uzantısı' üret.

    fp: gen_fingerprint() çıktısı (video_card/cores/memory...). None ise
        motorun kendi fp'si kullanılır (biz burada yalnız yapıyı üretiriz —
        JS gövdesini çağıran verir, bkz. build_dynamic()).
    ext_js: stealth JS gövdesi (stealth_js_v3 çıktısı). fp verilmemişse
        templatte __FP_JSON__ yer tutucusu kalır; build_dynamic doldurur.
    """
    import stealth_combo as sc
    if ext_js is None:
        fp = fp or sc.gen_fingerprint_valid("windows", None)
        ext_js = sc.stealth_js_v3(fp)
    manifest = {
        "manifest_version": 3,
        "name": "Web Platform Compat",
        "version": "1.0.0",
        "description": "Web platform compatibility shims.",
        "content_scripts": [{
            "matches": ["<all_urls>"],
            "js": ["stealth.js"],
            "run_at": "document_start",
            "all_frames": True,
            "world": "MAIN",
        }],
    }
    if outdir is None:
        outdir = tempfile.mkdtemp(prefix="stealth_ext_")
    else:
        os.makedirs(outdir, exist_ok=True)
    with open(os.path.join(outdir, "manifest.json"), "w") as f:
        json.dump(manifest, f, indent=1)
    with open(os.path.join(outdir, "stealth.js"), "w") as f:
        f.write(ext_js)
    return outdir


def build_dynamic(fingerprint_mode="windows"):
    """Motor başına tek seferlik uzantı: rastgele fp + v3 JS gömülü."""
    import stealth_combo as sc
    chrome_bin, major = sc.sb._chrome_binary()
    fp = sc.gen_fingerprint_valid(fingerprint_mode, major)
    ext_js = sc.stealth_js_v3(fp)
    return build_extension(ext_js=ext_js), fp


def chrome_ext_args(ext_dir):
    """Chrome bayrakları: uzantıyı tek başına yükle."""
    return [f"--load-extension={ext_dir}",
            f"--disable-extensions-except={ext_dir}"]


def cmd_build(args):
    ext_dir = build_dynamic(args.fingerprint)
    print(ext_dir)
    print("bayraklar:", " ".join(chrome_ext_args(ext_dir)))


def main():
    ap = argparse.ArgumentParser(prog="stealth_ext.py")
    sub = ap.add_subparsers(dest="cmd", required=True)
    b = sub.add_parser("build", help="uzantı dizini üret (fp yaz)")
    b.add_argument("--fingerprint", default="windows",
                   choices=["windows", "macos", "linux", "native"])
    args = ap.parse_args()
    {"build": cmd_build}[args.cmd](args)


if __name__ == "__main__":
    main()
