# -*- coding: utf-8 -*-
"""UNPACKER_LAB orkestratör — pe_info → is_packed → engine zinciri.
Ölçüm: dbg motorları 16 repoda görüldü (x64dbg/scylla/...).
Evren: 29.8K repo · Yaygın ekosistem: @types/node, typescript, @vitejs, @types/react, numpy, @types/react-dom, react, vite"""
from unpacker import pe_info, is_packed
from engine import make_engine


def run(data: bytes):
    info = pe_info(data)
    if is_packed(info):
        mod, name = make_engine()
        return {"packed": True, "engine": name, "info": info}
    return {"packed": False, "info": info}
