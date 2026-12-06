#!/usr/bin/env python3
# embed_ca.py — Windows derlemesi için CA demetini (Mozilla kök sertifikaları)
# src/ca_bundle.h başlığına gömer. Linux makinesinde /etc/ssl/certs/ca-certificates.crt
# kullanılır; yoksa curl.se'den indirilir. Linux derlemesinde gerekmez (sistem yolu var).
import os, sys, urllib.request

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(HERE, "src", "ca_bundle.h")
SRC = "/etc/ssl/certs/ca-certificates.crt"
FALLBACK_URL = "https://curl.se/ca/cacert.pem"

pem = ""
try:
    with open(SRC, "r", encoding="utf-8", errors="ignore") as f:
        pem = f.read()
except OSError:
    pass
if "BEGIN CERTIFICATE" not in pem:
    print("sistem CA demeti yok/bos — curl.se/cacert.pem indiriliyor...")
    with urllib.request.urlopen(FALLBACK_URL, timeout=30) as r:
        pem = r.read().decode("utf-8", "ignore")

certs = pem.count("BEGIN CERTIFICATE")
if certs < 10:
    print("HATA: CA demeti cok kucuk (%d sertifika)" % certs)
    sys.exit(1)

# C string literal parçalarına böl (satır satır — derleyici dostu)
lines = pem.splitlines()
chunks = []
cur = []
n = 0
for ln in lines:
    esc = ln.replace("\\", "\\\\").replace('"', '\\"')
    cur.append('"%s\\n"' % esc)
    n += 1
    if n >= 200:
        chunks.append("\n".join(cur)); cur = []; n = 0
if cur:
    chunks.append("\n".join(cur))

hdr = []
hdr.append("// ca_bundle.h — GOMULU CA DEMETI (auto-uretilmistir: tools/embed_ca.py)")
hdr.append("// Windows derlemesi icin: SSL_CTX_set_default_verify_paths Windows'ta")
hdr.append("// sistem CA bulamaz; httpx.hpp gomulu demeti X509_STORE'a yukler.")
hdr.append("// %d kok sertifikasi (Mozilla/Microsoft guven deposu)." % certs)
hdr.append("#pragma once")
hdr.append("static const char CA_BUNDLE_PEM[] =")
hdr.append("\n".join(chunks))  # string literal'ler BİTİŞİK birleşir (virgül YOK)
hdr.append(";")

with open(OUT, "w", encoding="utf-8") as f:
    f.write("\n".join(hdr) + "\n")
print("OK: %s (%d sertifika, %.1f KB)" % (OUT, certs, os.path.getsize(OUT) / 1024.0))
