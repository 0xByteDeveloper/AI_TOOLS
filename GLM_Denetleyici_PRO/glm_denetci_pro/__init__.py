# -*- coding: utf-8 -*-
"""GLM_Denetleyici_PRO v2.0 — chat.z.ai sohbet denetim paketi.

Paket edisyonu: python3 -m glm_denetci_pro ... (veya kökten glm_denetci.py
tek-dosya edisyonu — aynı CLI, tools/build_single.py ile üretilir).
"""
__version__ = "2.0"

from .cli import main, SUBCOMMANDS  # noqa: F401
