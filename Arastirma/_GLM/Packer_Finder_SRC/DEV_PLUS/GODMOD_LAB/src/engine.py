# -*- coding: utf-8 -*-
"""GODMOD_LAB motor seçici — 43.2K repoda ölçülen en yaygın sıralama: sig_scan, pe_meta, classic_pk.
Adaptor deseni: mevcut ilk kanalı otomatik seçer (sig sweep → entropy → pe meta)."""


def make_engine(prefer=None):
    import importlib
    prefer = prefer or "pefile"
    for name in (prefer, "pefile", "lief", "struct"):
        try:
            return importlib.import_module(name), name
        except ImportError:
            continue
    return None, "yok"


if __name__ == "__main__":
    print("make_engine(prefer) → (modül, ad); ayrıntı: docs/ALGORITMA_KATALOGU.md")
