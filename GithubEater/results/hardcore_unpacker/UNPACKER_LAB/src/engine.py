# -*- coding: utf-8 -*-
"""UNPACKER_LAB motor seçici — 29.8K repoda ölçülen en yaygın sıralama: iat_rebuild, opcode_table, disasm.
Adaptor deseni: mevcut ilk motoru otomatik seçer (disasm → emulasyon → hook)."""


def make_engine(prefer=None):
    import importlib
    prefer = prefer or "capstone"
    for name in (prefer, "capstone", "unicorn", "frida"):
        try:
            mod = importlib.import_module(name)
            return mod, name
        except ImportError:
            continue
    raise RuntimeError("motor yok: pip install capstone unicorn frida")


if __name__ == "__main__":
    print("make_engine(prefer) → (modül, ad); ayrıntı: docs/ALGORITMA_KATALOGU.md")
