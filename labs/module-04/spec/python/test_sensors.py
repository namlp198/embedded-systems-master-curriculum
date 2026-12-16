"""Đặc tả của sensors.py (lab 04.1-04.4, challenge 1). Chạy: python test_sensors.py -v
Đặt M04_TOOLS_DIR để trỏ tới thư mục chứa sensors.py của bạn (mặc định: cạnh file này)."""
import math
import os
import sys
import unittest
from pathlib import Path

sys.path.insert(0, os.environ.get("M04_TOOLS_DIR", str(Path(__file__).parent)))
from sensors import (adc_code, adc_lsb, adc_max_source_resistance, adc_volts, antialias_fc_max,  # noqa: E402
                     fits_adc, linear_map, lowpass_gain, lowpass_gain_db, lowpass_phase_deg,
                     ntc_divider_vout, ntc_resistance, ntc_resistance_from_vout, ntc_temperature,
                     opamp_inverting_gain, opamp_noninverting_gain, rc_cutoff, rc_for_cutoff,
                     sallen_key_fc_q, sallen_key_unity_butterworth, shunt_current, shunt_current_lsb,
                     shunt_design, steinhart_hart_fit, steinhart_hart_temperature)


class NtcTest(unittest.TestCase):
    def test_known_resistances_beta_3950(self):
        self.assertAlmostEqual(ntc_resistance(25.0), 10e3)
        self.assertAlmostEqual(ntc_resistance(0.0) / 1e3, 33.62, places=2)
        self.assertAlmostEqual(ntc_resistance(100.0), 697.5, delta=0.1)

    def test_roundtrip(self):
        for t in (-20, 0, 25, 60, 100):
            self.assertAlmostEqual(ntc_temperature(ntc_resistance(t)), t, places=9)

    def test_other_beta_and_r0(self):
        self.assertAlmostEqual(ntc_temperature(ntc_resistance(40, r0=100e3, beta=4250), r0=100e3, beta=4250), 40)
        with self.assertRaises(ValueError):
            ntc_temperature(0)

    def test_divider_both_orientations_and_inverse(self):
        for low in (True, False):
            for r in (2e3, 10e3, 50e3):
                v = ntc_divider_vout(3.3, 10e3, r, ntc_low=low)
                self.assertAlmostEqual(ntc_resistance_from_vout(3.3, 10e3, v, ntc_low=low), r, places=6)
        self.assertAlmostEqual(ntc_divider_vout(3.3, 10e3, 10e3), 1.65)
        self.assertGreater(ntc_divider_vout(3.3, 10e3, 2e3, ntc_low=False), ntc_divider_vout(3.3, 10e3, 2e3))
        with self.assertRaises(ValueError):
            ntc_resistance_from_vout(3.3, 10e3, 3.3)

    def test_steinhart_hart_fit_reproduces_beta_model(self):
        pts = [(ntc_resistance(t), t) for t in (0.0, 25.0, 50.0)]
        a, b, c = steinhart_hart_fit(pts)
        self.assertAlmostEqual(b, 1.0 / 3950.0, places=9)          # mô hình β chính là Steinhart–Hart với C = 0
        self.assertAlmostEqual(c, 0.0, delta=1e-12)
        for r, t in pts:
            self.assertAlmostEqual(steinhart_hart_temperature(r, a, b, c), t, places=6)
        self.assertAlmostEqual(steinhart_hart_temperature(ntc_resistance(80), a, b, c), 80, places=4)
        with self.assertRaises(ValueError):
            steinhart_hart_fit(pts[:2])


class AdcTest(unittest.TestCase):
    def test_codes(self):
        self.assertEqual(adc_code(0.0), 0)
        self.assertEqual(adc_code(3.3), 4095)                      # kẹp ở đỉnh
        self.assertEqual(adc_code(5.0), 4095)
        self.assertEqual(adc_code(-0.1), 0)
        self.assertEqual(adc_code(1.65), 2048)
        self.assertEqual(adc_code(1.0, vref=2.5, bits=10), 409)

    def test_volts_is_mid_step(self):
        self.assertAlmostEqual(adc_volts(0), 0.5 * 3.3 / 4096)
        self.assertAlmostEqual(adc_lsb(), 3.3 / 4096)
        for v in (0.1, 1.234, 3.0):
            self.assertLessEqual(abs(adc_volts(adc_code(v)) - v), adc_lsb() / 2 + 1e-12)

    def test_max_source_resistance(self):
        # 480 chu kỳ ở 30 MHz, C_ADC = 4 pF, R_ADC = 6 kΩ (đối chiếu datasheet F446 của bạn)
        r = adc_max_source_resistance(480, 30e6, 4e-12, 6e3)
        self.assertAlmostEqual(r, 480 / (30e6 * 4e-12 * math.log(2 ** 14)) - 6e3)
        self.assertGreater(r, 0)
        self.assertLess(adc_max_source_resistance(3, 30e6, 4e-12, 6e3), 0)   # 3 chu kỳ: không nguồn nào đủ nhanh


class ConditioningTest(unittest.TestCase):
    def test_opamp_gains(self):
        self.assertAlmostEqual(opamp_noninverting_gain(9e3, 1e3), 10.0)
        self.assertAlmostEqual(opamp_noninverting_gain(0.0, 1e3), 1.0)
        self.assertAlmostEqual(opamp_inverting_gain(10e3, 2e3), -5.0)

    def test_linear_map_three_points(self):
        g, off = linear_map(-1.0, 1.0, 0.3, 3.0)
        for s, t in [(-1.0, 0.3), (0.0, 1.65), (1.0, 3.0)]:
            self.assertAlmostEqual(g * s + off, t)
        g, off = linear_map(0.5, 2.5, 3.0, 0.0)                    # đảo chiều
        self.assertLess(g, 0)
        self.assertAlmostEqual(g * 0.5 + off, 3.0)
        with self.assertRaises(ValueError):
            linear_map(1.0, 1.0, 0, 3)

    def test_fits_adc(self):
        self.assertTrue(fits_adc(0.1, 3.2, margin=0.1))
        self.assertFalse(fits_adc(0.05, 3.2, margin=0.1))
        self.assertFalse(fits_adc(0.1, 3.25, margin=0.1))
        self.assertFalse(fits_adc(-0.1, 1.0))


class ShuntTest(unittest.TestCase):
    def test_design(self):
        d = shunt_design(1.0, 0.1)
        self.assertAlmostEqual(d["R"], 0.1)
        self.assertAlmostEqual(d["P"], 0.1)
        d = shunt_design(10.0, 0.05)
        self.assertAlmostEqual(d["R"], 0.005)
        self.assertAlmostEqual(d["P"], 0.5)

    def test_resolution_and_readback(self):
        # shunt 0.1 Ω, khuếch đại 20 -> 1 A cho 2 V; 1 LSB = 3.3/4096 / 2 ≈ 0.4 mA
        lsb = shunt_current_lsb(0.1, 20.0)
        self.assertAlmostEqual(lsb, 3.3 / 4096 / 2.0)
        for amps in (0.1, 0.5, 1.0):
            code = adc_code(amps * 0.1 * 20.0)
            self.assertAlmostEqual(shunt_current(code, 0.1, 20.0), amps, delta=lsb)

    def test_offset_is_subtracted(self):
        code = adc_code(0.1 + 0.5 * 0.1 * 20.0)
        self.assertAlmostEqual(shunt_current(code, 0.1, 20.0, v_offset=0.1), 0.5, delta=shunt_current_lsb(0.1, 20.0))


class FilterTest(unittest.TestCase):
    def test_cutoff(self):
        self.assertAlmostEqual(rc_cutoff(10e3, 100e-9), 159.1549, places=3)
        self.assertAlmostEqual(rc_cutoff(1e3, 1e-6), 159.1549, places=3)
        self.assertAlmostEqual(rc_for_cutoff(159.1549, r=10e3), 100e-9, delta=1e-12)
        self.assertAlmostEqual(rc_for_cutoff(1000.0, c=10e-9), 1.0 / (2 * math.pi * 1000 * 10e-9))
        with self.assertRaises(ValueError):
            rc_for_cutoff(1000.0)
        with self.assertRaises(ValueError):
            rc_for_cutoff(1000.0, r=1.0, c=1.0)

    def test_gain_and_phase(self):
        self.assertAlmostEqual(lowpass_gain_db(1000, 1000), -3.0103, places=3)
        self.assertAlmostEqual(lowpass_gain_db(10000, 1000), -20.043, places=2)     # −20 dB/decade
        self.assertAlmostEqual(lowpass_gain(0.0, 1000), 1.0)
        self.assertAlmostEqual(lowpass_gain_db(1000, 1000, order=2), 2 * lowpass_gain_db(1000, 1000))
        self.assertAlmostEqual(lowpass_phase_deg(1000, 1000), -45.0)

    def test_antialias(self):
        fc = antialias_fc_max(10e3, 40.0)                          # fs = 10 kHz, cần -40 dB tại 5 kHz
        self.assertAlmostEqual(fc, 50.0, delta=0.01)               # bậc 1 buộc fc chỉ bằng 1% fs/2: lý do dùng bậc cao
        self.assertAlmostEqual(lowpass_gain_db(5e3, fc), -40.0, places=3)
        fc2 = antialias_fc_max(10e3, 40.0, order=2)
        self.assertGreater(fc2, 10 * fc)
        self.assertAlmostEqual(lowpass_gain_db(5e3, fc2, order=2), -40.0, places=3)

    def test_sallen_key(self):
        c1, c2 = sallen_key_unity_butterworth(1000.0, 10e3)
        self.assertAlmostEqual(c1 / c2, 2.0)
        fc, q = sallen_key_fc_q(10e3, 10e3, c1, c2)
        self.assertAlmostEqual(fc, 1000.0, places=6)
        self.assertAlmostEqual(q, 1 / math.sqrt(2), places=9)
        fc, q = sallen_key_fc_q(10e3, 10e3, 10e-9, 10e-9)           # C1 = C2: Q = 0.5
        self.assertAlmostEqual(q, 0.5)


if __name__ == "__main__":
    unittest.main()
