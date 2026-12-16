"""Đặc tả của adc_analysis.py (lab 04.2, 04.5, challenge 2). Chạy: python test_adc_analysis.py -v
Đặt M04_TOOLS_DIR để trỏ tới thư mục chứa adc_analysis.py của bạn."""
import math
import os
import sys
import unittest
from pathlib import Path

HERE = Path(__file__).parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, os.environ.get("M04_TOOLS_DIR", str(HERE)))
from adc_analysis import (block_average, bode_fc, enob, error_budget, histogram_codes, iir_alpha,  # noqa: E402
                          iir_filter, moving_average, rss, stats, thermal_noise_v, white_noise_reduction,
                          worst_case)
from analog_signals import adc_samples, rc_bode_measurement  # noqa: E402


class StatsTest(unittest.TestCase):
    def test_known_data(self):
        s = stats([2, 4, 4, 4, 5, 5, 7, 9])
        self.assertEqual(s["n"], 8)
        self.assertAlmostEqual(s["mean"], 5.0)
        self.assertAlmostEqual(s["sigma"], math.sqrt(32 / 7))      # độ lệch chuẩn mẫu (n-1)
        self.assertEqual(s["pkpk"], 7)

    def test_needs_two_samples(self):
        with self.assertRaises(ValueError):
            stats([1])

    def test_recovers_generated_noise(self):
        x = adc_samples(5000, 2000, 3.0, seed=7)
        s = stats(x)
        self.assertAlmostEqual(s["mean"], 2000, delta=0.2)
        self.assertAlmostEqual(s["sigma"], 3.0, delta=0.15)


class EnobTest(unittest.TestCase):
    def test_values(self):
        self.assertAlmostEqual(enob(1.0), 12 - math.log2(math.sqrt(12)))          # 10.21
        self.assertAlmostEqual(enob(2.0), 12 - math.log2(2 * math.sqrt(12)))      # 9.21
        self.assertAlmostEqual(enob(4.0) , enob(1.0) - 2.0)                       # σ ×4 mất 2 bit
        self.assertEqual(enob(0.0), 12.0)
        self.assertEqual(enob(0.1), 12.0)                                         # không vượt số bit danh định
        self.assertAlmostEqual(enob(1.0, bits=16), 16 - math.log2(math.sqrt(12)))


class HistogramTest(unittest.TestCase):
    def test_counts_sorted(self):
        self.assertEqual(histogram_codes([5, 3, 5, 4, 5, 3]), [(3, 2), (4, 1), (5, 3)])
        self.assertEqual(histogram_codes([]), [])

    def test_generated_histogram_is_bell_shaped(self):
        h = dict(histogram_codes(adc_samples(5000, 1000, 2.0, seed=2)))
        self.assertGreater(h[1000], h[1003])
        self.assertGreater(h[1000], h[997])
        self.assertAlmostEqual(h[1000] / 5000, 0.1995, delta=0.03)  # 1/(σ√2π) ≈ 0.199


class AveragingTest(unittest.TestCase):
    def test_block_and_moving_average(self):
        self.assertEqual(block_average([1, 2, 3, 4, 5], 2), [1.5, 3.5])
        self.assertEqual(moving_average([1, 2, 3, 4], 2), [1.5, 2.5, 3.5])
        self.assertEqual(moving_average([1, 2], 3), [])
        with self.assertRaises(ValueError):
            block_average([1], 0)

    def test_noise_drops_by_sqrt_n(self):
        x = adc_samples(16000, 2000, 4.0, seed=11)
        base = stats(x)["sigma"]
        for n in (4, 16):
            got = stats(block_average(x, n))["sigma"]
            self.assertAlmostEqual(base / got, white_noise_reduction(n), delta=0.15 * white_noise_reduction(n))
        self.assertAlmostEqual(white_noise_reduction(16), 4.0)

    def test_averaging_16_adds_2_bits(self):
        x = adc_samples(16000, 2000, 4.0, seed=12)
        gain = enob(stats(block_average(x, 16))["sigma"]) - enob(stats(x)["sigma"])
        self.assertAlmostEqual(gain, 2.0, delta=0.25)


class IirTest(unittest.TestCase):
    def test_alpha_limits(self):
        self.assertAlmostEqual(iir_alpha(1.0, 1e6), 2 * math.pi * 1e-6, places=9)
        self.assertGreater(iir_alpha(100.0, 1000.0), iir_alpha(10.0, 1000.0))
        self.assertLess(iir_alpha(100.0, 1000.0), 1.0)

    def test_step_response_reaches_63_percent_at_tau(self):
        fs, fc = 10e3, 100.0
        a = iir_alpha(fc, fs)
        y = iir_filter([0.0] + [1.0] * 5000, a, y0=0.0)
        k = int(round(fs / (2 * math.pi * fc)))                    # τ mẫu sau bước (y[0] ứng với x = 0, y[k] sau k mẫu bước)
        self.assertAlmostEqual(y[k], 1 - math.exp(-1), delta=0.02)
        self.assertAlmostEqual(y[-1], 1.0, places=6)

    def test_dc_passes_and_noise_shrinks(self):
        x = adc_samples(20000, 2000, 4.0, seed=5)
        y = iir_filter(x, iir_alpha(20.0, 1000.0))[2000:]
        self.assertAlmostEqual(stats(y)["mean"], 2000, delta=0.5)
        self.assertLess(stats(y)["sigma"], 0.5 * stats(x)["sigma"])

    def test_rejects_50hz_hum(self):
        hum = adc_samples(4000, 2000, 0.0, hum_lsb=100.0, fs=1000.0, seed=1)
        y = iir_filter(hum, iir_alpha(5.0, 1000.0))[1000:]
        self.assertLess(stats(y)["pkpk"], 0.2 * stats(hum)["pkpk"])


class BodeTest(unittest.TestCase):
    FREQS = [10 * 10 ** (k / 8) for k in range(0, 33)]             # 10 Hz .. 100 kHz

    def test_finds_cutoff_within_15_percent(self):
        for fc in (159.0, 1000.0, 7234.0):
            for seed in range(5):
                gains = rc_bode_measurement(fc, self.FREQS, noise_db=0.1, seed=seed)
                self.assertAlmostEqual(bode_fc(self.FREQS, gains) / fc, 1.0, delta=0.15)

    def test_noiseless_is_accurate(self):
        gains = rc_bode_measurement(1000.0, self.FREQS, noise_db=0.0)
        self.assertAlmostEqual(bode_fc(self.FREQS, gains) / 1000.0, 1.0, delta=0.02)

    def test_no_crossing_returns_none(self):
        self.assertIsNone(bode_fc([1, 10, 100], [0.0, -0.1, -0.2]))


class NoiseBudgetTest(unittest.TestCase):
    def test_thermal_noise(self):
        # 10 kΩ, 10 kHz, 300 K ≈ 1.29 µV
        self.assertAlmostEqual(thermal_noise_v(10e3, 10e3) * 1e6, 1.287, places=2)
        self.assertAlmostEqual(thermal_noise_v(40e3, 10e3) / thermal_noise_v(10e3, 10e3), 2.0)

    def test_rss_and_worst(self):
        self.assertAlmostEqual(rss([3.0, 4.0]), 5.0)
        self.assertAlmostEqual(worst_case([3.0, -4.0]), 7.0)
        self.assertEqual(rss([]), 0.0)

    def test_budget(self):
        b = error_budget({"cảm biến": 0.5, "Vref": 0.2, "ADC": 0.1, "điện trở": 0.3})
        self.assertAlmostEqual(b["rss"], math.sqrt(0.25 + 0.04 + 0.01 + 0.09))
        self.assertAlmostEqual(b["worst"], 1.1)
        self.assertEqual(b["dominant"], "cảm biến")
        with self.assertRaises(ValueError):
            error_budget({})


if __name__ == "__main__":
    unittest.main()
