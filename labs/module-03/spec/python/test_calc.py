"""Đặc tả của calc.py (lab 03.1, 03.2, challenge 1-2). Chạy: python test_calc.py -v
Đặt M03_TOOLS_DIR để trỏ tới thư mục chứa calc.py của bạn (mặc định: cạnh file này)."""
import math
import os
import sys
import unittest
from pathlib import Path

sys.path.insert(0, os.environ.get("M03_TOOLS_DIR", str(Path(__file__).parent)))
from calc import (base_resistor, divider, divider_for, e_series, gate_resistor_min, gate_tau,  # noqa: E402
                  led_design, led_resistor, mtbf, pullup_i2c, rc_time_to, rc_voltage,
                  sync_resolution_time)


class SeriesTest(unittest.TestCase):
    def test_known_values(self):
        self.assertAlmostEqual(e_series(260, "E12"), 270)
        self.assertAlmostEqual(e_series(260, "E24"), 270)
        self.assertAlmostEqual(e_series(10000, "E12"), 10000)
        self.assertAlmostEqual(e_series(0.0047), 0.0047)
        self.assertAlmostEqual(e_series(95e3, "E12"), 100e3)

    def test_up_down_modes(self):
        self.assertAlmostEqual(e_series(271, "E12", "up"), 330)
        self.assertAlmostEqual(e_series(269, "E12", "down"), 220)
        self.assertAlmostEqual(e_series(270, "E12", "up"), 270)       # đúng giá trị chuẩn: không nhảy sang nấc khác
        self.assertAlmostEqual(e_series(270, "E12", "down"), 270)
        self.assertAlmostEqual(e_series(9.5e3, "E12", "up"), 10e3)    # qua ranh giới decade

    def test_rejects_non_positive(self):
        with self.assertRaises(ValueError):
            e_series(0)


class LedTest(unittest.TestCase):
    def test_document_example(self):
        self.assertAlmostEqual(led_resistor(3.3, 2.0, 5e-3), 260.0)

    def test_design_never_exceeds_target_current(self):
        d = led_design(3.3, 2.0, 5e-3)
        self.assertEqual(d["R"], 270)
        self.assertLessEqual(d["I"], 5e-3)
        self.assertAlmostEqual(d["I"], 1.3 / 270)
        self.assertAlmostEqual(d["P_R"], d["I"] ** 2 * 270)

    def test_invalid(self):
        with self.assertRaises(ValueError):
            led_resistor(1.8, 2.0, 5e-3)
        with self.assertRaises(ValueError):
            led_resistor(3.3, 2.0, 0)


class TransistorTest(unittest.TestCase):
    def test_base_resistor(self):
        # BC547 kéo LED/relay 20 mA từ GPIO 3.3 V: Ib = 2 mA (β ép = 10) -> R = (3.3-0.7)/2mA = 1.3 kΩ
        self.assertAlmostEqual(base_resistor(3.3, 0.7, 20e-3), 1300.0)
        self.assertAlmostEqual(base_resistor(3.3, 0.7, 20e-3, forced_beta=20), 2600.0)

    def test_gate(self):
        self.assertAlmostEqual(gate_resistor_min(3.3, 8e-3), 412.5)
        self.assertAlmostEqual(gate_tau(100.0, 1e-9), 1e-7)


class I2cPullupTest(unittest.TestCase):
    def test_standard_mode(self):
        rmin, rmax = pullup_i2c(3.3, 0.4, 3e-3, 100e-12, 1000e-9)
        self.assertAlmostEqual(rmin, 2.9 / 3e-3)
        self.assertAlmostEqual(rmax, 1000e-9 / (0.8473 * 100e-12))
        self.assertTrue(rmin < 10e3 < rmax)                          # 10 kΩ nằm trong khoảng
        self.assertTrue(rmin < 4.7e3 < rmax)

    def test_fast_mode_with_heavy_bus_has_no_valid_resistor(self):
        rmin, rmax = pullup_i2c(3.3, 0.4, 3e-3, 400e-12, 300e-9)
        self.assertGreater(rmin, rmax)                                # bus quá nặng: phải giảm Cb


class RcTest(unittest.TestCase):
    def test_voltage_and_time(self):
        tau = 10e3 * 100e-9                                           # 1 ms
        self.assertAlmostEqual(rc_voltage(3.3, 10e3, 100e-9, tau), 3.3 * (1 - math.exp(-1)))
        self.assertAlmostEqual(rc_voltage(3.3, 10e3, 100e-9, 5 * tau) / 3.3, 0.9933, places=3)
        self.assertAlmostEqual(rc_voltage(0.0, 10e3, 100e-9, tau, v0=3.3), 3.3 * math.exp(-1))

    def test_time_to_threshold_matches_voltage(self):
        t = rc_time_to(3.3, 10e3, 100e-9, 0.7 * 3.3)                  # tới VIH của STM32
        self.assertAlmostEqual(t, -1e-3 * math.log(0.3))
        self.assertAlmostEqual(rc_voltage(3.3, 10e3, 100e-9, t), 0.7 * 3.3)
        t_fall = rc_time_to(0.0, 10e3, 100e-9, 0.3 * 3.3, v0=3.3)      # nhả nút: tụ xả xuống VIL
        self.assertAlmostEqual(rc_voltage(0.0, 10e3, 100e-9, t_fall, v0=3.3), 0.3 * 3.3)


class DividerTest(unittest.TestCase):
    def test_divider(self):
        self.assertAlmostEqual(divider(5.0, 1e3, 2e3), 5 * 2 / 3)
        self.assertLess(divider(5.0, 1e3, 2e3, r_load=1e3), divider(5.0, 1e3, 2e3))   # tải kéo áp xuống

    def test_divider_for_5v_to_3v3(self):
        r1, r2 = divider_for(5.0, 3.3, 10e3)
        self.assertAlmostEqual(r1 + r2, 10e3)
        self.assertAlmostEqual(divider(5.0, r1, r2), 3.3)
        self.assertAlmostEqual(5.0 / (r1 + r2), 0.5e-3)               # dòng tĩnh 0.5 mA


class MtbfTest(unittest.TestCase):
    def test_formula(self):
        v = mtbf(t_r=5e-9, tau=0.2e-9, t0=0.1e-9, f_clk=100e6, f_data=1e6)
        self.assertAlmostEqual(v / (math.exp(25) / (0.1e-9 * 100e6 * 1e6)), 1.0)

    def test_extra_stage_multiplies_by_exp_tclk_over_tau(self):
        t_clk, t_su, tau = 10e-9, 0.5e-9, 0.25e-9
        r1 = sync_resolution_time(t_clk, t_su, 2)
        r2 = sync_resolution_time(t_clk, t_su, 3)
        self.assertAlmostEqual(r1, 9.5e-9)
        self.assertAlmostEqual(r2, 19.5e-9)
        ratio = mtbf(r2, tau, 1e-10, 1e8, 1e6) / mtbf(r1, tau, 1e-10, 1e8, 1e6)
        self.assertAlmostEqual(ratio / math.exp(t_clk / tau), 1.0)


if __name__ == "__main__":
    unittest.main()
