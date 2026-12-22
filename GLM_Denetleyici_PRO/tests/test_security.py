# -*- coding: utf-8 -*-
"""security.py + auth.py ünite testleri — redaksiyon, maske, JWT, accounts."""
import json
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from glm_denetci_pro.security import redact, mask_token, safe_name, jwt_payload, jwt_seconds_left  # noqa: E402
from glm_denetci_pro.auth import load_accounts_file, pick_account  # noqa: E402


class TestRedact(unittest.TestCase):
    def test_jwt_masked(self):
        # gerçekçi JWT (imza >= 5 kr — kısa imza redaktör tarafından JWT sayılmaz)
        tok = "eyJhbGciOiJFUzI1NiJ9.eyJleHAiOjk5OTl9.c2lnbmF0dXJlMTIzNDU2Nzg5MA"
        self.assertEqual(redact(f"token {tok} son"), "token [JWT-RED] son")

    def test_owui_masked(self):
        s = "Cookie: __Secure-owui_refresh=abc123secret; path=/"
        self.assertNotIn("abc123secret", redact(s))
        self.assertIn("__Secure-owui_refresh=[RED]", redact(s))

    def test_github_pat_masked(self):
        self.assertIn("github_pat_[RED]",
                      redact("kullanıcı: github_pat_11AAA0aaaaBBBB1234_zz"))

    def test_normal_text_untouched(self):
        self.assertEqual(redact("merhaba dünya 123"), "merhaba dünya 123")


class TestMaskToken(unittest.TestCase):
    def test_mask_keeps_ends_only(self):
        m = mask_token("eyJ0123456789", keep=4)
        self.assertTrue(m.startswith("eyJ0"))
        self.assertTrue(m.endswith("6789 (13 kr)"))
        self.assertNotIn("12345", m)

    def test_mask_short(self):
        self.assertEqual(mask_token("ab"), "***")


class TestSafeName(unittest.TestCase):
    def test_strips_weird(self):
        self.assertEqual(safe_name("a/b:c*d"), "a_b_c_d")

    def test_empty(self):
        self.assertEqual(safe_name(""), "unnamed")


class TestJwt(unittest.TestCase):
    # elle üretilmiş JWT: {"exp": 4102444800} (2100-01-01) — sırra içerik yok
    def test_payload(self):
        import base64
        payload = base64.urlsafe_b64encode(b'{"exp":4102444800}').decode().rstrip("=")
        tok = f"AAAA.{payload}.BBBB"
        self.assertEqual(jwt_payload(tok).get("exp"), 4102444800)
        self.assertGreater(jwt_seconds_left(tok), 0)

    def test_garbage(self):
        self.assertEqual(jwt_payload("çöp"), {})
        self.assertIsNone(jwt_seconds_left("çöp"))


class TestAccounts(unittest.TestCase):
    def _write(self, obj):
        f = tempfile.NamedTemporaryFile("w", suffix=".json", delete=False,
                                         encoding="utf-8")
        json.dump(obj, f, ensure_ascii=False)
        f.close()
        self.addCleanup(os.unlink, f.name)
        return f.name

    def test_switcher_v2_schema(self):
        p = self._write({"version": 2, "accounts": [
            {"name": "Hesap 9", "email": "a@x.com", "token": "t9", "owui": "r9"},
            {"name": "Hesap 13", "email": "b@y.com", "token": "t13", "owui": "r13"},
        ]})
        accs = load_accounts_file(p)
        self.assertEqual(len(accs), 2)
        self.assertEqual(accs[0]["refresh"], "r9")

    def test_pick_by_name_number_email(self):
        accs = [{"index": 1, "name": "Hesap 9", "email": "tala@x.com",
                 "token": "t", "refresh": "r"},
                {"index": 2, "name": "Hesap 13", "email": "hyet@y.com",
                 "token": "t2", "refresh": "r2"}]
        self.assertEqual(pick_account(accs, "9")["name"], "Hesap 9")
        self.assertEqual(pick_account(accs, "Hesap 13")["email"], "hyet@y.com")
        self.assertEqual(pick_account(accs, "tala")["name"], "Hesap 9")
        with self.assertRaises(SystemExit):
            pick_account(accs, "yok")

    def test_tolerant_schema(self):
        p = self._write({"accounts": [{"email": "z@z", "refresh": "only-refresh"}]})
        accs = load_accounts_file(p)
        self.assertEqual(accs[0]["token"], "")
        self.assertEqual(accs[0]["refresh"], "only-refresh")


if __name__ == "__main__":
    unittest.main()
