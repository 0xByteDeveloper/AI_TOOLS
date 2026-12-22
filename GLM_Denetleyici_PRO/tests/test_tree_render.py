# -*- coding: utf-8 -*-
"""tree.py + render.py ünite testleri — ağaç, pencere, TIP 1/TIP 2 render."""
import json
import os
import sys
import unittest

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, HERE)

from glm_denetci_pro.tree import parse_chat_ref, flatten_tree, merge_messages, select_window  # noqa: E402
from glm_denetci_pro.render import render_messages, text_of  # noqa: E402

FIXTURE = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                       "fixtures", "chat_fixture.json")


class TestParseChatRef(unittest.TestCase):
    def test_link(self):
        self.assertEqual(parse_chat_ref("https://chat.z.ai/c/a73f594f-e0e7-412c-9410-56a2889f3148"),
                         "a73f594f-e0e7-412c-9410-56a2889f3148")

    def test_bare_uuid(self):
        self.assertEqual(parse_chat_ref("6d952458-5e62-4e3f-926d-1c2b2952d8cd"),
                         "6d952458-5e62-4e3f-926d-1c2b2952d8cd")

    def test_garbage(self):
        self.assertIsNone(parse_chat_ref("selam"))
        self.assertIsNone(parse_chat_ref(""))


class TestFlattenTree(unittest.TestCase):
    def setUp(self):
        with open(FIXTURE, encoding="utf-8") as f:
            self.detail = json.load(f)

    def test_active_path_and_orphans(self):
        root, active, others, by_id = flatten_tree(self.detail)
        self.assertEqual(active, ["m1", "m2", "m3", "m4", "m5"])  # kronolojik
        self.assertEqual(others, ["m5x"])                          # terk edilmiş dal
        self.assertEqual(len(by_id), 6)

    def test_merge_with_depot(self):
        root, active, others, by_id = flatten_tree(self.detail)
        depot = {"m4": {"content_blocks": [
            {"type": "text", "content": "depottan gelen"}]}}
        msgs = merge_messages(by_id, depot, active)
        m4 = [m for m in msgs if m["_id"] == "m4"][0]
        self.assertEqual(m4["content_blocks"][0]["content"], "depottan gelen")

    def test_window(self):
        root, active, _, _ = flatten_tree(self.detail)
        self.assertEqual(len(select_window(active, 3)), 3)      # son 3
        self.assertEqual(select_window(active, 0), active)       # 0 = hepsi
        self.assertEqual(select_window(active, 50), active)     # kısa sohbet


class TestRenderTips(unittest.TestCase):
    def setUp(self):
        with open(FIXTURE, encoding="utf-8") as f:
            self.detail = json.load(f)
        _, active, _, by_id = flatten_tree(self.detail)
        self.msgs = merge_messages(by_id, {}, active)   # ID → mesaj sözlüğü

    def test_tip1_excludes_hidden_layers(self):
        md = render_messages(self.msgs, 1, "T", "test")
        self.assertNotIn("DÜŞÜNME (reasoning)", md)
        self.assertNotIn("ÇALIŞTIRILAN KOMUTLAR", md)
        self.assertIn("GÖREV LİSTESİ", md)   # plan/tasklist TIP 1'de görünür
        self.assertIn("KULLANICI", md)

    def test_tip2_includes_everything(self):
        md = render_messages(self.msgs, 2, "T", "test")
        self.assertIn("DÜŞÜNME (reasoning)", md)
        self.assertIn("ÇALIŞTIRILAN KOMUTLAR (tool_calls)", md)
        self.assertIn("unzip -t aegis.zip", md)
        self.assertIn("gizli düşünce satırı", md)

    def test_text_of_flattens_blocks(self):
        m4 = [m for m in self.msgs if m["_id"] == "m4"][0]
        txt = text_of(m4)
        self.assertIn("github.com/0xByteDeveloper/AI_TOOLS", txt)


if __name__ == "__main__":
    unittest.main()
