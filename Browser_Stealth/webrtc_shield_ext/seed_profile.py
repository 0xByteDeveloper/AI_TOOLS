#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
seed_profile.py — branded Chrome'a eklenti profil-seeding (TUR-6)

Problem (tur-5 §15 kanıtı): gerçek Google Chrome `--load-extension` /
`--disable-extensions-except` reddediyor. Çözüm: Chromium-tabanlı bir
build ile KALICI profil bir kez açılır (--load-extension), eklenti
profilin Secure Preferences'ına gömülür; ardından BRANDED Chrome aynı
--user-data-dir ile açılır — eklenti profilde yaşar (tarayıcı sürümü
uyumluysa aynı anahtarla yüklenir).

Kullanım:
  python3 seed_profile.py --seed --profile ~/.browser-stealth/profiles/extseed
  python3 seed_profile.py --check --profile ... --chrome /yol/branded-chrome
"""
import argparse
import glob
import json
import os
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
EXT_DIR = os.path.dirname(os.path.abspath(__file__))  # webrtc_shield_ext/


def _chromium_build():
    """--load-extension kabul eden bir Chromium build'i bul (patchright)."""
    for base in ("~/.cache/ms-playwright",):
        for d in sorted(glob.glob(os.path.join(
                os.path.expanduser(base), "chromium-*", "chrome-linux64",
                "chrome")), reverse=True):
            if os.path.exists(d):
                return d
    return None


def seed(profile, ext_dir=None):
    """Chromium + --load-extension ile kalıcı profili bir kez aç."""
    if ext_dir is None:
        ext_dir = HERE
    manifest = os.path.join(ext_dir, "manifest.json")
    if not os.path.exists(manifest):
        sys.exit(f"manifest yok: {manifest}")
    chromium = _chromium_build()
    if not chromium:
        sys.exit("Chromium build yok → python3 -m patchright install chromium")
    os.makedirs(profile, exist_ok=True)
    env = {**os.environ, "DISPLAY": os.environ.get("DISPLAY", ":0")}
    print(f"[seed] {chromium} --user-data-dir={profile} --load-extension")
    p = subprocess.Popen([
        chromium,
        f"--user-data-dir={profile}",
        "--no-first-run", "--no-default-browser-check",
        f"--load-extension={ext_dir}",
        "--disable-features=ChromeWhatsNewUI", "about:blank",
    ], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    # eklentinin Secure Preferences'a yazılması için yeterince bekle
    time.sleep(12)
    p.terminate()
    try:
        p.wait(timeout=8)
    except Exception:
        p.kill()
    # kanıt: profil içinde eklenti anahtarları
    hits = []
    for pref in ("Default/Preferences", "Default/Secure Preferences"):
        pf = os.path.join(profile, pref)
        if not os.path.exists(pf):
            continue
        body = open(pf, errors="ignore").read()
        for kw in ("webrtc_shield", "WebRTC Shield", "offscreen"):
            if kw in body:
                hits.append((pref, kw))
    print("[seed] profil anahtarları:", hits or "bulunamadı (kontrol et)")
    return hits


def check(profile, chrome_bin):
    """Branded Chrome aynı profille eklentiyi görüyor mu?"""
    manifest = os.path.join(profile, "Default", "Extensions")
    p = subprocess.Popen([
        chrome_bin,
        f"--user-data-dir={profile}",
        "--no-first-run", "--no-default-browser-check", "about:blank",
    ], env={**os.environ, "DISPLAY": os.environ.get("DISPLAY", ":0")},
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(10)
    p.terminate()
    try:
        p.wait(timeout=8)
    except Exception:
        p.kill()
    # Secure Preferences'ta eklenti hâlâ kayıtlı mı + devre dışı bırakılmış mı
    for pref in ("Default/Secure Preferences", "Default/Preferences"):
        pf = os.path.join(profile, pref)
        if os.path.exists(pf):
            body = open(pf, errors="ignore").read()
            if "webrtc_shield" in body:
                disabled = '"state": 0' in body
                print(f"[check] {pref}: eklenti MEVCUT "
                      f"({'devre dışı riski' if disabled else 'etkin görünüyor'})")
                return True
    print("[check] eklenti profilde bulunamadı")
    return False


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--seed", action="store_true")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--profile",
                    default=os.path.expanduser(
                        "~/.browser-stealth/profiles/extseed"))
    ap.add_argument("--ext-dir", default=None,
                    help="eklenti kökü (varsayılan: bu dosyanın dizini)")
    ap.add_argument("--chrome", default=None, help="check için branded Chrome")
    args = ap.parse_args()
    if args.seed:
        seed(args.profile, args.ext_dir)
    elif args.check:
        sys.path.insert(0, os.path.dirname(HERE))
        import stealth_browser as sb
        chrome = args.chrome or sb._chrome_binary()[0]
        if not chrome:
            sys.exit("branded Chrome yok")
        check(args.profile, chrome)
    else:
        ap.print_help()


if __name__ == "__main__":
    main()
