#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""GLM_Denetleyici_PRO v2.0 — ünite test koşucusu (sıfır bağımlılık).

  python3 tests/run_tests.py            # tüm paket modüllerini keşfedip koş
  python3 tests/run_tests.py -v         # ayrıntılı
Çevrimdışıdır: gerçek token/URL KULLANMAZ; ağ gerektiren yollar stub'lanır.
"""
import os
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, ROOT)


def main():
    loader = unittest.TestLoader()
    suite = loader.discover(os.path.dirname(os.path.abspath(__file__)),
                            pattern="test_*.py")
    runner = unittest.TextTestRunner(verbosity=2 if "-v" in sys.argv else 1)
    result = runner.run(suite)
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    sys.exit(main())
