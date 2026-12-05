#!/usr/bin/env python3
"""html/ klasörünü C++ src/assets.h başlığına gömer (ham string olarak).
Lab sayfaları (html/lab/*) v1.3.0'dan itibaren gömülür:
/1/ … /10/ lab sayfaları + /lab hub + /lab.css + /lab.js.
Kullanım: python3 tools/embed_assets.py  (çıkış: src/assets.h)"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HTML = os.path.join(ROOT, "html")
OUT = os.path.join(ROOT, "src", "assets.h")

# (dosya, C++ sembolü) — sembol adı sunucudaki rota ile eşleşir
ASSETS = [
    ("index.html", "ASSET_INDEX_HTML"),
    ("app.js", "ASSET_APP_JS"),
    ("style.css", "ASSET_STYLE_CSS"),
    ("godmod.js", "ASSET_GODMOD_JS"),
    ("godmod.css", "ASSET_GODMOD_CSS"),
    ("lab/lab.css", "ASSET_LAB_CSS"),
    ("lab/lab.js", "ASSET_LAB_JS"),
    ("lab/hub.html", "ASSET_LAB_HUB"),
]
for i in range(1, 11):
    ASSETS.append((f"lab/{i}.html", f"ASSET_LAB_{i}"))

def raw_string(data: str, delim: str) -> str:
    while f"){delim}\"" in data:  # çakışma olursa uzat
        delim += "X"
    return f'R"{delim}({data}){delim}"'

def main():
    parts = [
        "/* assets.h — ÜRETİLMİŞ dosya (tools/embed_assets.py).\n",
        " * HTML kontrol paneli kaynakları EXE'ye gömülüdür.\n",
        " * Değiştirmek için html/ içinde düzenle ve bu scripti yeniden çalıştır.\n",
        " */\n",
        "#ifndef YTPANEL_ASSETS_H\n#define YTPANEL_ASSETS_H\n\n",
    ]
    for fname, var in ASSETS:
        path = os.path.join(HTML, fname)
        if not os.path.exists(path):
            print(f"EKSIK: {path}")
            raise SystemExit(1)
        with open(path, "r", encoding="utf-8") as f:
            data = f.read()
        parts.append(f"/* {fname} — {len(data.encode('utf-8'))} bayt */\n")
        parts.append(f"static const char *const {var} =\n    ")
        # sınırlayıcı olarak değişken adının kendisi: dosya adında . / olmayacağı için güvenli
        parts.append(raw_string(data, var.lower()) + ";\n\n")
    parts.append("#endif // YTPANEL_ASSETS_H\n")
    with open(OUT, "w", encoding="utf-8") as f:
        f.write("".join(parts))
    print(f"OK -> {OUT} ({len(ASSETS)} varlık)")

if __name__ == "__main__":
    main()
