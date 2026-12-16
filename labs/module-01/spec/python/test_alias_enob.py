"""Đặc tả của alias_demo.py (Lab 01.5) và enob_demo.py (Challenge 2). Chạy: python test_alias_enob.py -v"""
import os
import sys
import unittest
from pathlib import Path

sys.path.insert(0, os.environ.get("M01_TOOLS_DIR", str(Path(__file__).parent)))
import alias_demo as al  # noqa: E402


class AliasTest(unittest.TestCase):
    def test_apparent_frequency(self):
        self.assertEqual(al.apparent_frequency(1000, 1500), 500)
        self.assertEqual(al.apparent_frequency(1000, 2500), 1000)
        self.assertEqual(al.apparent_frequency(1000, 10000), 1000)
        self.assertEqual(al.apparent_frequency(1000, 1000), 0)
        self.assertEqual(al.apparent_frequency(1000, 1800), 800)
        self.assertEqual(al.apparent_frequency(1000, 2000), 1000)    # đúng Nyquist: còn nguyên (nếu pha không xấu)

    def test_dft_agrees_with_formula(self):
        for fs in (1500.0, 2500.0, 10000.0):
            n = int(fs * 0.1)
            got = al.dominant_frequency(al.sample_sine(1000.0, fs, n), fs)
            self.assertAlmostEqual(got, al.apparent_frequency(1000.0, fs), places=6, msg=f"fs={fs}")

    def test_only_below_nyquist_aliases(self):
        self.assertNotEqual(al.apparent_frequency(1000, 1500), 1000)
        self.assertEqual(al.apparent_frequency(1000, 2500), 1000)


class EnobTest(unittest.TestCase):
    def test_oversampling_gains_about_two_bits(self):
        import enob_demo as en
        plain, over = en.run()
        self.assertTrue(9.0 < plain < 9.5, plain)
        self.assertTrue(1.8 < over - plain < 2.3, over - plain)


if __name__ == "__main__":
    unittest.main()
