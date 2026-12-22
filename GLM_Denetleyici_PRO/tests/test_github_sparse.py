# -*- coding: utf-8 -*-
"""githublab.py + sparse.py ünite testleri — repo regex'i, URL normalizasyonu,
zip-carve (stub'lanmış http ile çevrimdışı), paket-içi import sökümü."""
import io
import os
import sys
import tempfile
import unittest
import zipfile

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import glm_denetci_pro.sparse as sparse_mod  # noqa: E402
from glm_denetci_pro.githublab import extract_repos  # noqa: E402
from glm_denetci_pro.sparse import normalize_repo_url, repo_slug  # noqa: E402


class TestExtractRepos(unittest.TestCase):
    def test_basic_and_dedupe(self):
        txt = ("baktım: github.com/0xByteDeveloper/AI_TOOLS ve tekrar "
               "https://github.com/0xByteDeveloper/AI_TOOLS.git ayrıca github.com/a/b")
        repos = extract_repos(txt)
        slugs = [r["slug"] for r in repos]
        self.assertEqual(slugs, ["0xByteDeveloper/AI_TOOLS", "a/b"])

    def test_blacklist_and_noise(self):
        repos = extract_repos("github.com/about github.com/features github.com/login/x")
        self.assertEqual(repos, [])

    def test_trailing_dot_stripped(self):
        repos = extract_repos("(github.com/o/r).")
        self.assertEqual(repos[0]["repo"], "r")


class TestNormalizeUrl(unittest.TestCase):
    def test_variants(self):
        self.assertEqual(normalize_repo_url("https://github.com/o/r.git"),
                         "https://github.com/o/r")
        self.assertEqual(normalize_repo_url("github.com/o/r"),
                         "https://github.com/o/r")
        self.assertEqual(normalize_repo_url("o/r"),
                         "https://github.com/o/r")
        with self.assertRaises(ValueError):
            normalize_repo_url("https://gitlab.com/x")

    def test_slug(self):
        self.assertEqual(repo_slug("https://github.com/o/r.git"), "o/r")


class TestZipCarveOffline(unittest.TestCase):
    """http stub'ı: codeload yerine yerelde üretilmiş zip döner — ağ YOK."""

    def test_carve_only_requested_dirs(self):
        buf = io.BytesIO()
        with zipfile.ZipFile(buf, "w") as zf:
            zf.writestr("root/README.md", "merhaba")
            zf.writestr("root/GLM_Denetleyici_PRO/glm_denetci.py", "print(1)")
            zf.writestr("root/GLM_Denetleyici_PRO/skills/brain.md", "# beyin")
            zf.writestr("root/GithubEater/gh_lib.py", "x")
        blob = buf.getvalue()

        def fake_http(method, path, raw=False, **kw):
            return 200, blob, {}

        orig = sparse_mod.http
        sparse_mod.http = fake_http
        try:
            dest = tempfile.mkdtemp(prefix="carve_")
            r = sparse_mod.sparse_zip_carve("github.com/o/r",
                                            ["GLM_Denetleyici_PRO"], dest)
            self.assertTrue(r["ok"], r)
            self.assertIn("glm_denetci.py",
                          os.listdir(os.path.join(dest, "GLM_Denetleyici_PRO")))
            self.assertIn("skills", os.listdir(os.path.join(dest, "GLM_Denetleyici_PRO")))
            self.assertFalse(os.path.exists(os.path.join(dest, "GithubEater")))
            self.assertFalse(os.path.exists(os.path.join(dest, "README.md")))
        finally:
            sparse_mod.http = orig


class TestBuildStripper(unittest.TestCase):
    def test_multiline_relative_import_stripped(self):
        from tools.build_single import strip_relative_imports
        src = ("from .config import (A,\n B)\nimport os\nx = 1\n"
               "    from .net import http  # iç içe\ny = 2\n")
        out = strip_relative_imports(src)
        self.assertNotIn("from .", out)
        self.assertIn("import os", out)
        self.assertIn("x = 1", out)
        self.assertIn("y = 2", out)


if __name__ == "__main__":
    unittest.main()
