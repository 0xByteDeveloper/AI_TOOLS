# -*- coding: utf-8 -*-
"""GODMOD_LAB çekirdek — 43.2K repodan ölçülmüş en yaygın packer-tespit zinciri.
Evren taraması: entropy 2.8K repo, pe_meta 5.8K, sig_scan 12.0K, vmp 1.0K."""
import math, struct


def entropy(data: bytes) -> float:
    """Shannon bayt entropisi — ölçülen 1 numaralı aile: entropy_an.
    Packed bölüm > 7.0 bits/byte güçlü packer göstergesi."""
    if not data:
        return 0.0
    freq = [0] * 256
    for b in data:
        freq[b] += 1
    n = len(data)
    e = 0.0
    for c in freq:
        if c:
            p = c / n
            e -= p * math.log2(p)
    return e


def sections(data: bytes):
    """PE bölüm tablosu — ölçülen 2 numaralı aile: pe_meta (e_lfanew → section header)."""
    if len(data) < 0x40 or data[:2] != b"MZ":
        return []
    off = struct.unpack_from("<I", data, 0x3C)[0]
    if data[off:off + 4] != b"PE" + bytes((0, 0)):
        return []
    nsec = struct.unpack_from("<H", data, off + 6)[0]
    optsz = struct.unpack_from("<H", data, off + 20)[0]
    base = off + 24 + optsz
    out = []
    for i in range(nsec):
        p = base + 40 * i
        if p + 40 > len(data):
            break
        name = data[p:p + 8].rstrip(bytes((0,))).decode("latin1", "ignore")
        vsz, va, rsz = struct.unpack_from("<III", data, p + 8)
        raw = data[va:va + min(rsz, 1 << 20)] if va < len(data) else b""
        out.append((name, va, vsz, round(entropy(raw), 3)))
    return out


def detect(data: bytes) -> dict:
    """Birleşik sezgi: yüksek entropi + UPX/VMP bölüm adları → packer.
    Ölçülen çekirdek aileler: entropy_an + pe_meta (bkz. docs/ALGORITMA_KATALOGU.md)."""
    secs = sections(data)
    names = {s[0].lower() for s in secs}
    marker = any(n in names for n in ("upx0", "upx1", ".vmp0", ".vmp1", "aspack", ".themida"))
    hi = max((s[3] for s in secs), default=0.0)
    return {"sections": secs, "max_entropy": hi, "marker": marker,
            "packed": marker or hi > 7.2}
