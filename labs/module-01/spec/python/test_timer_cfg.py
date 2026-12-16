"""Đặc tả của timer_cfg.py (Lab 01.4). Chạy: python test_timer_cfg.py -v
Mặc định test file timer_cfg.py cạnh file này; đặt M01_TOOLS_DIR để test bản khác (ví dụ ../../reference/tools)."""
import os
import sys
import unittest
from pathlib import Path

sys.path.insert(0, os.environ.get("M01_TOOLS_DIR", str(Path(__file__).parent)))
from timer_cfg import ccr_for_duty, timer_cfg  # noqa: E402

# (f_timer, f_target) -> (PSC, ARR); cả chín ô đều chính xác tuyệt đối
EXPECTED = {
    (16e6, 1e3): (0, 15999), (16e6, 20e3): (0, 799), (16e6, 50.0): (4, 63999),
    (84e6, 1e3): (1, 41999), (84e6, 20e3): (0, 4199), (84e6, 50.0): (27, 59999),
    (180e6, 1e3): (2, 59999), (180e6, 20e3): (0, 8999), (180e6, 50.0): (59, 59999),
}


class TimerCfgTest(unittest.TestCase):
    def test_nine_cells(self):
        for (ft, tg), (psc, arr) in EXPECTED.items():
            with self.subTest(f_timer=ft, f_target=tg):
                c = timer_cfg(ft, tg)
                self.assertEqual((c.psc, c.arr), (psc, arr))
                self.assertEqual(c.error, 0.0)
                self.assertEqual(c.freq, tg)

    def test_formula_holds_and_in_range(self):
        for ft, tg in ((72e6, 7777.0), (84e6, 33.3), (48e6, 440.0), (16e6, 2.5)):
            c = timer_cfg(ft, tg)
            self.assertIsNotNone(c)
            self.assertTrue(0 <= c.psc <= 65535 and 1 <= c.arr <= 65535)
            self.assertAlmostEqual(c.freq, ft / ((c.psc + 1) * (c.arr + 1)), places=9)
            self.assertAlmostEqual(c.error, abs(c.freq - tg) / tg, places=12)

    def test_prefers_smallest_error_then_smallest_psc(self):
        c = timer_cfg(84e6, 7777.0)           # không chia hết: sai số phải rất nhỏ
        self.assertLess(c.error, 1e-4)

    def test_unreachable(self):
        self.assertIsNone(timer_cfg(16e6, 1e-3))      # cần chia > 2^32
        self.assertIsNone(timer_cfg(16e6, 17e6))      # target > f_timer
        self.assertIsNone(timer_cfg(16e6, 0))
        self.assertIsNone(timer_cfg(0, 1e3))

    def test_ccr(self):
        self.assertEqual(ccr_for_duty(63999, 0.075), 4800)     # servo 1.5 ms / 20 ms
        self.assertEqual(ccr_for_duty(799, 0.5), 400)
        self.assertEqual(ccr_for_duty(799, 0.0), 0)
        self.assertEqual(ccr_for_duty(799, 1.0), 800)           # > ARR: luôn ở mức tích cực
        with self.assertRaises(ValueError):
            ccr_for_duty(799, 1.2)


if __name__ == "__main__":
    unittest.main()
