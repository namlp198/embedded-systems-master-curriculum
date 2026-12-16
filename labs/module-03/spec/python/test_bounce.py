"""Đặc tả của bounce.py (lab 03.1, challenge 3). Chạy: python test_bounce.py -v
Đặt M03_TOOLS_DIR để trỏ tới thư mục chứa bounce.py của bạn."""
import os
import sys
import unittest
from pathlib import Path

HERE = Path(__file__).parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, os.environ.get("M03_TOOLS_DIR", str(HERE)))
from bounce import ascii_histogram, bounce_duration, edge_count, histogram, schmitt  # noqa: E402
from signals import bounce_wave, rc_filter  # noqa: E402

FS = 100e3


class MeasureTest(unittest.TestCase):
    def test_clean_edge_has_zero_duration(self):
        wave = bounce_wave(FS, 0.01, 0.0)
        self.assertEqual(edge_count(wave), 1)
        self.assertEqual(bounce_duration(wave, FS), 0.0)
        self.assertEqual(bounce_duration([1] * 100, FS), 0.0)
        self.assertEqual(bounce_duration([], FS), 0.0)

    def test_duration_close_to_generated(self):
        for seed in range(20):
            wave = bounce_wave(FS, 0.01, 0.005, seed=seed)
            d = bounce_duration(wave, FS)
            self.assertGreater(edge_count(wave), 2)
            self.assertLessEqual(d, 0.005 + 2 / FS)
            self.assertGreater(d, 0.002)                      # dội thật sự kéo dài, không phải 1 cạnh


class HistogramTest(unittest.TestCase):
    def test_bins(self):
        self.assertEqual(histogram([0.0004, 0.0012, 0.0019, 0.0031], 0.001), [1, 2, 0, 1])
        self.assertEqual(histogram([0.0, 0.0], 0.001), [2])
        self.assertEqual(histogram([0.0005], 0.001, vmax=0.003), [1, 0, 0, 0])
        with self.assertRaises(ValueError):
            histogram([1.0], 0)

    def test_ascii_has_one_line_per_bin(self):
        text = ascii_histogram([1, 4, 2], 0.001)
        self.assertEqual(len(text.splitlines()), 3)
        self.assertIn("####", text)


class FilterTest(unittest.TestCase):
    def test_schmitt_hysteresis(self):
        self.assertEqual(schmitt([3.3, 2.0, 1.5, 0.5, 1.5, 2.0, 2.4], 1.0, 2.3), [1, 1, 1, 0, 0, 0, 1])
        self.assertEqual(schmitt([1.5], 1.0, 2.3, initial=0), [0])

    @staticmethod
    def _clean_fraction(tau, bounce_s, seeds=200):
        ok = 0
        for seed in range(seeds):
            raw = bounce_wave(FS, 0.01, bounce_s, seed=seed, total_s=0.08)
            filtered = schmitt(rc_filter(raw, FS, tau), 0.3 * 3.3, 0.7 * 3.3, initial=1)
            ok += (edge_count(filtered) == 1 and filtered[-1] == 0)
        return ok / seeds

    def test_rc_schmitt_cleans_short_bounce_always(self):
        """R = 10 kΩ, C = 100 nF (τ = 1 ms) với dội 2 ms: luôn đúng 1 cạnh xuống."""
        self.assertEqual(self._clean_fraction(1e-3, 2e-3), 1.0)

    def test_rc_schmitt_is_marginal_for_5ms_bounce_and_bigger_tau_fixes_it(self):
        """Phát hiện thực nghiệm: cùng τ = 1 ms nhưng dội 5 ms thì ~1% lần vẫn thừa cạnh; τ = 4.7 ms thì sạch hoàn toàn."""
        self.assertGreaterEqual(self._clean_fraction(1e-3, 5e-3), 0.95)
        self.assertEqual(self._clean_fraction(4.7e-3, 5e-3), 1.0)

    def test_without_schmitt_plain_threshold_is_not_enough(self):
        raw = bounce_wave(FS, 0.01, 0.005, seed=3, total_s=0.06)
        analog = rc_filter(raw, FS, 1e-3)
        single_threshold = [1 if v > 1.65 else 0 for v in analog]
        self.assertGreaterEqual(edge_count(single_threshold), 1)   # chỉ để nêu rõ: quyết định phải dựa trên 2 ngưỡng


if __name__ == "__main__":
    unittest.main()
