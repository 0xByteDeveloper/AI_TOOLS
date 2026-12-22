# -*- coding: utf-8 -*-
"""loopdetect.py ünite testleri — döngü-dedektörünün altı sinyal ailesi."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from glm_denetci_pro.loopdetect import analyze_loop, render_loop_report  # noqa: E402


def mk(role, content, tasklist=None):
    m = {"role": role}
    if isinstance(content, str):
        m["content"] = content
    else:
        m["content"] = [{"type": "text", "content": content}]
    if tasklist is not None:
        m["tasklist"] = tasklist
    return m


class TestLoopDetect(unittest.TestCase):
    def test_user_echo(self):
        msgs = [mk("user", "projeyi bitir ve zip ver"),
                mk("assistant", "yaptım"),
                mk("user", "projeyi bitir ve zip ver")]
        loop = analyze_loop(msgs)
        self.assertEqual(len(loop["user_echoes"]), 1)
        self.assertEqual(loop["user_echoes"][0]["count"], 2)

    def test_deferral_and_claim_repeat(self):
        msgs = [mk("assistant", "Şimdi indiriyorum, hemen düzeltiyorum."),
                mk("assistant", "Sıradaki turda kalan bölümü yapacağım. Şimdi indiriyorum."),
                mk("assistant", "tekrar deneyeyim, üzgünüm rate limit geldi")]
        loop = analyze_loop(msgs)
        self.assertTrue(loop["deferrals"])
        self.assertTrue(loop["repeated_claims"])
        self.assertTrue(loop["crash_markers"])
        self.assertTrue(loop["apologies"])

    def test_pending_tasks(self):
        msgs = [mk("assistant", "bitti sayılır", tasklist={
            "tasks": [{"content": "çekirdek", "status": "done"},
                      {"content": "test", "status": "in_progress"},
                      {"content": "dokümantasyon", "status": "pending"}]})]
        loop = analyze_loop(msgs)
        self.assertEqual(len(loop["pending_tasks"]), 2)
        self.assertIn("test", loop["pending_tasks"][0])

    def test_clean_chat_low_signal(self):
        msgs = [mk("user", "merhaba"),
                mk("assistant", "hoş geldin, nasıl yardımcı olabilirim?")]
        loop = analyze_loop(msgs)
        self.assertEqual(loop["total_signals"], 0)

    def test_report_renders_sections(self):
        msgs = [mk("user", "projeyi bitir ve zip ver"),
                mk("assistant", "Şimdi indiriyorum. Sıradaki turda kalan bölümü yapacağım.",
                   tasklist={"tasks": [{"content": "eksik", "status": "pending"}]}),
                mk("user", "projeyi bitir ve zip ver")]
        loop = analyze_loop(msgs)
        md = render_loop_report(loop, "Test Sohbeti")
        self.assertIn("KULLANICI EKO", md)
        self.assertIn("ERTELEME DİLİ", md)
        self.assertIn("AÇIK KALAN İŞLER", md)
        self.assertIn("- [ ] eksik", md)


if __name__ == "__main__":
    unittest.main()
