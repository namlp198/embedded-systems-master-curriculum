"""Đặc tả của logic_decode.py (lab 03.4 UART, 03.5 SPI). Chạy: python test_logic_decode.py -v
Đặt M03_TOOLS_DIR để trỏ tới thư mục chứa logic_decode.py của bạn."""
import itertools
import os
import sys
import unittest
from pathlib import Path

HERE = Path(__file__).parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, os.environ.get("M03_TOOLS_DIR", str(HERE)))
from logic_decode import estimate_baud, spi_decode, spi_detect, uart_decode  # noqa: E402
from signals import spi_wave, uart_wave  # noqa: E402


class UartTest(unittest.TestCase):
    def test_hello_at_common_bauds(self):
        for baud, fs in [(9600, 1e6), (115200, 2e6), (115200, 8e6), (921600, 24e6)]:
            with self.subTest(baud=baud, fs=fs):
                wave = uart_wave(b"Hello, STM32!\r\n", baud, fs)
                got = uart_decode(wave, fs, baud)
                self.assertEqual(bytes(b for b, _ in got), b"Hello, STM32!\r\n")
                self.assertTrue(all(ok for _, ok in got))

    def test_every_byte_value(self):
        data = bytes(range(256))
        got = uart_decode(uart_wave(data, 115200, 4e6), 4e6, 115200)
        self.assertEqual(bytes(b for b, _ in got), data)

    def test_back_to_back_bytes_no_gap(self):
        wave = uart_wave(b"\x00\xff\x55\xaa", 57600, 2e6, gap_bits=0.0)
        self.assertEqual(bytes(b for b, _ in uart_decode(wave, 2e6, 57600)), b"\x00\xff\x55\xaa")

    def test_estimate_baud(self):
        for baud in (9600, 19200, 115200, 460800):
            fs = max(2e6, baud * 40)
            wave = uart_wave(b"UUab\x7f\x80", baud, fs)
            self.assertAlmostEqual(estimate_baud(wave, fs) / baud, 1.0, delta=0.01)

    def test_estimate_real_clock_error(self):
        wave = uart_wave(b"Measure me", 115200, 4e6, baud_error=0.03)   # đồng hồ phát nhanh 3%
        self.assertAlmostEqual(estimate_baud(wave, 4e6) / 115200, 1.03, delta=0.01)

    def test_small_clock_error_still_decodes(self):
        for err in (-0.03, 0.03):
            wave = uart_wave(b"Hello", 115200, 4e6, baud_error=err)
            self.assertEqual(bytes(b for b, _ in uart_decode(wave, 4e6, 115200)), b"Hello")

    def test_large_clock_error_is_not_silently_accepted(self):
        data = b"Hello world"
        wave = uart_wave(data, 115200, 4e6, baud_error=0.10)
        got = uart_decode(wave, 4e6, 115200)
        self.assertFalse(bytes(b for b, _ in got) == data and all(ok for _, ok in got),
                         "sai số 10% phải gây byte sai hoặc lỗi khung (cờ ok=False)")

    def test_wrong_baud_flags_framing_errors(self):
        wave = uart_wave(b"\x00\x00\x00\x00", 9600, 1e6)
        got = uart_decode(wave, 1e6, 4800)
        self.assertTrue(any(not ok for _, ok in got) or bytes(b for b, _ in got) != b"\x00\x00\x00\x00")

    def test_idle_line_and_empty(self):
        self.assertEqual(uart_decode([1] * 1000, 1e6, 9600), [])
        self.assertEqual(uart_decode([], 1e6, 9600), [])


MODES = list(itertools.product((0, 1), (0, 1)))


class SpiTest(unittest.TestCase):
    def test_decode_all_four_modes(self):
        mosi, miso = b"\x9f\x00\xA5\x3C", b"\xC3\x12\x34\x56"
        for cpol, cpha in MODES:
            with self.subTest(cpol=cpol, cpha=cpha):
                fs, w = spi_wave(mosi, miso, cpol, cpha, fclk=1e6)
                got = spi_decode(w["cs"], w["sck"], w["mosi"], w["miso"], cpol, cpha)
                self.assertEqual(got, [(mosi, miso)])

    def test_wrong_mode_gives_wrong_data(self):
        fs, w = spi_wave(b"\x9f\xA5", b"\x00\x00", 0, 0, fclk=1e6)
        # mode 0 và mode 3 cùng lấy mẫu ở cạnh LÊN nên cho dữ liệu giống nhau; mode 1 lấy ở cạnh xuống => sai
        got = spi_decode(w["cs"], w["sck"], w["mosi"], w["miso"], 0, 1)
        self.assertNotEqual(got, [(b"\x9f\xA5", b"\x00\x00")])

    def test_detect_mode_and_frequency(self):
        for cpol, cpha in MODES:
            for fclk in (500e3, 2.25e6, 10e6):
                with self.subTest(cpol=cpol, cpha=cpha, fclk=fclk):
                    fs, w = spi_wave(b"\x5A\xA5\x0F\xF0", b"\x00\x00\x00\x00", cpol, cpha, fclk)
                    c, p, f = spi_detect(w["cs"], w["sck"], w["mosi"], fs)
                    self.assertEqual((c, p), (cpol, cpha))
                    self.assertAlmostEqual(f / fclk, 1.0, delta=0.01)

    def test_two_transactions(self):
        fs, a = spi_wave(b"\x01\x02", b"\xAA\xBB", 0, 1, 1e6)
        _, b = spi_wave(b"\x03", b"\xCC", 0, 1, 1e6)
        cat = {k: a[k] + b[k] for k in a}
        got = spi_decode(cat["cs"], cat["sck"], cat["mosi"], cat["miso"], 0, 1)
        self.assertEqual(got, [(b"\x01\x02", b"\xAA\xBB"), (b"\x03", b"\xCC")])


if __name__ == "__main__":
    unittest.main()
