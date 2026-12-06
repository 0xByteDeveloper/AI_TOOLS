#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""TEXT_TRANSLATE selftest — gerçek isteklerle canlı test + kalite kanıtı.

Çalıştır:  python3 selftest.py [--proxy socks5h://127.0.0.1:1080]

Testler (hepsi gerçek ağ istekleri):
 1  google TR→EN (metin doğruluğu)
 2  google dil algılama (JA)
 3  google sözlük (star → tr) + alternatifler
 4  google okunuş/transliterasyon (RU → Latin)
 5  google dosya modu (--file + -o)
 6  google JSON modu
 7  google uzun metin (çok parça birleştirme)
 8  mymemory hata yolu (kota mesajı ya da çeviri — IP'ye bağlı)
 9  apertium es→en (kural tabanlı canlı)
10  apertium es→ca (akraba dil çifti)
11  deepl anahtarsız hata mesajı
12  libretranslate adrssiz hata mesajı
13  auto zincir (google tek başına yeter → zincirde 1 adım)
14  ROUND-TRIP kalite: TR→EN→TR benzerlik skoru (google)
15  ROUND-TRIP kalite: ES→CA→ES benzerlik skoru (apertium)
"""
import difflib
import json
import os
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from text_translate import (translate, google_detect, apertium_pairs,
                            EngineError)  # noqa: E402

PROXY = None
for i, a in enumerate(sys.argv):
    if a == "--proxy" and i + 1 < len(sys.argv):
        PROXY = sys.argv[i + 1]

PASS, FAIL = [], []


def check(name, ok, detail=""):
    tag = "OK  " if ok else "FAIL"
    print("  [%s] %s%s" % (tag, name, (" — " + detail) if detail else ""))
    (PASS if ok else FAIL).append(name)


def sim(a, b):
    """Karakter benzerliği (0..1) — round-trip kalite ölçütü."""
    return difflib.SequenceMatcher(None, a.lower(), b.lower()).ratio()


def main():
    t0 = time.time()
    print("TEXT_TRANSLATE selftest v1.0.0 — %s" % time.strftime("%Y-%m-%d %H:%M"))
    print("proxy: %s\n" % (PROXY or "yok (direkt)"))

    # 1) google TR→EN
    r = translate("Merhaba dünya, bugün hava çok güzel ve biz parkta "
                  "yürüyüş yapıyoruz.", engine="google", target="en",
                  proxy=PROXY)
    ok1 = r["ok"] and "weather" in r["text"] and "park" in r["text"]
    check("1 google TR→EN", ok1, r.get("text", "")[:70])

    # 2) detect JA
    d = google_detect("これはペンです。今日はとても良い天気ですね。", proxy=PROXY)
    check("2 google dil algıla (ja)", d == "ja", "algılanan: %s" % d)

    # 3) dict + alternates
    r3 = translate("star", engine="google", source="en", target="tr",
                   want=("t", "at", "bd"), proxy=PROXY)
    ok3 = r3["ok"] and r3.get("dictionary") and r3.get("alternates")
    check("3 google sözlük+alternatif", ok3,
          "sözlük=%s alternatif=%s" % (bool(r3.get("dictionary")),
                                       (r3.get("alternates") or [])[:3]))

    # 4) translit
    r4 = translate("Привет мир, как дела", engine="google", target="en",
                   want=("t", "rm"), proxy=PROXY)
    ok4 = r4["ok"] and r4.get("translit") and "Privet" in r4["translit"]
    check("4 google okunuş (ru→latin)", ok4,
          "okunuş: %s" % (r4.get("translit") or "?"))

    # 5) file mode
    with tempfile.NamedTemporaryFile("w", suffix=".txt", delete=False,
                                      encoding="utf-8") as f:
        f.write("Bu bir test dosyasıdır. İkinci cümle burada.")
        fin = f.name
    fout = fin + ".en"
    p = subprocess.run([sys.executable, os.path.join(HERE, "text_translate.py"),
                        "--file", fin, "-t", "en", "-o", fout,
                        "--proxy", PROXY] if PROXY else
                       [sys.executable, os.path.join(HERE, "text_translate.py"),
                        "--file", fin, "-t", "en", "-o", fout],
                       capture_output=True, text=True, timeout=120)
    ok5 = p.returncode == 0 and os.path.exists(fout) and "test file" in open(
        fout, encoding="utf-8").read()
    check("5 dosya modu --file -o", ok5, open(fout, encoding="utf-8").read()[:60]
          if os.path.exists(fout) else "dosya yok")
    os.unlink(fin)
    if os.path.exists(fout):
        os.unlink(fout)

    # 6) JSON mode
    pj = subprocess.run([sys.executable, os.path.join(HERE, "text_translate.py"),
                         "Merhaba", "-t", "en", "--json"] +
                        (["--proxy", PROXY] if PROXY else []),
                        capture_output=True, text=True, timeout=120)
    try:
        j = json.loads(pj.stdout)
        ok6 = j.get("ok") and j.get("engine") == "google" and j.get("text")
    except Exception:
        ok6, j = False, {}
    check("6 JSON modu", ok6, "engine=%s ms=%s" % (j.get("engine"), j.get("ms")))

    # 7) long text (multi-chunk)
    long_text = ("Bu çok uzun bir metin testidir ve motorla birden fazla "
                 "parçaya bölünmesi gerekir. ") * 12
    r7 = translate(long_text.strip(), engine="google", target="en", proxy=PROXY)
    ok7 = r7["ok"] and len(r7["text"].split()) > 120
    check("7 uzun metin (çok parça)", ok7,
          "%d kelime döndü" % len(r7["text"].split()))

    # 8) mymemory — bu IP'de kota bitmişse anlaşılır hata, değilse çeviri
    r8 = translate("Merhaba dünya, bugün hava çok güzel.",
                   engine="mymemory", source="tr", target="en",
                   fallback=False)
    if r8["ok"]:
        check("8 mymemory TR→EN", True, r8["text"][:60])
    else:
        e8 = (r8.get("tried") or [{}])[0].get("error", "")
        ok8 = ("kota" in e8.lower() or "429" in e8 or "MYMEMORY" in e8)
        check("8 mymemory (kota hata yolu)", ok8, e8[:70])

    # 9) apertium es→en
    r9 = translate("Hola mundo, hoy hace muy buen tiempo.",
                   engine="apertium", source="es", target="en", fallback=False)
    ok9 = r9["ok"] and "Hello" in r9["text"]
    check("9 apertium es→en", ok9, r9.get("text", "?")[:60])

    # 10) apertium es→ca (akraba dil)
    r10 = translate("Hola mundo, hoy hace muy buen tiempo.",
                    engine="apertium", source="es", target="ca", fallback=False)
    ok10 = r10["ok"] and "món" in r10["text"]
    check("10 apertium es→ca", ok10, r10.get("text", "?")[:60])

    # 11) deepl keyless error
    r11 = translate("test", engine="deepl", target="en", fallback=False)
    e11 = (r11.get("tried") or [{}])[0].get("error", "") if not r11["ok"] else ""
    check("11 deepl anahtar yok → anlaşılır hata",
          (not r11["ok"]) and ("anahtar" in e11.lower() or "500.000" in e11),
          e11[:70])

    # 12) libretranslate url-less error
    os.environ.pop("LIBRETRANSLATE_URL", None)
    r12 = translate("test", engine="libretranslate", target="en",
                    fallback=False)
    e12 = (r12.get("tried") or [{}])[0].get("error", "") if not r12["ok"] else ""
    check("12 libretranslate adrsiz → anlaşılır hata",
          (not r12["ok"]) and ("docker" in e12.lower() or "adres" in e12.lower()),
          e12[:70])

    # 13) auto chain (google → ...)
    r13 = translate("Bugün hava çok güzel, dışarı çıkıyoruz.", target="de",
                    proxy=PROXY)
    ok13 = r13["ok"] and r13["engine"] == "google"
    check("13 auto zincir", ok13,
          "motor=%s tried=%d" % (r13.get("engine"), len(r13.get("tried", []))))

    # 14) round-trip google TR→EN→TR
    src = ("Merhaba dünya, bugün hava çok güzel ve biz parkta "
           "yürüyüş yapıyoruz.")
    r14a = translate(src, engine="google", target="en", proxy=PROXY)
    r14b = translate(r14a["text"], engine="google", target="tr", proxy=PROXY)
    s14 = sim(src, r14b["text"])
    check("14 round-trip google TR→EN→TR", r14b["ok"] and s14 >= 0.80,
          "benzerlik %.2f | %s" % (s14, r14b["text"][:60]))

    # 15) round-trip apertium ES→CA→ES
    src15 = "Hola mundo, hoy hace muy buen tiempo en el parque."
    r15a = translate(src15, engine="apertium", source="es", target="ca",
                     fallback=False)
    r15b = translate(r15a["text"], engine="apertium", source="ca", target="es",
                     fallback=False)
    s15 = sim(src15, r15b["text"])
    check("15 round-trip apertium ES→CA→ES", r15b["ok"] and s15 >= 0.60,
          "benzerlik %.2f | %s" % (s15, r15b["text"][:60]))

    print("\nSONUÇ: %d/%d geçti (%.1f sn)" % (len(PASS), len(PASS) + len(FAIL),
                                              time.time() - t0))
    if FAIL:
        print("KALANLAR: " + ", ".join(FAIL))
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
