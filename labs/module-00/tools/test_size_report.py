"""Đặc tả của size_report.py (Engineering Challenge 2). Chạy: python test_size_report.py -v

Mặc định test file size_report.py cạnh file này; đặt biến môi trường
SIZE_REPORT_DIR để test một bản khác (ví dụ ../reference/tools).
"""
import os
import sys
import unittest
from pathlib import Path

sys.path.insert(0, os.environ.get("SIZE_REPORT_DIR", str(Path(__file__).parent)))
import size_report as sr  # noqa: E402

SIZE_OUT = """   text\t   data\t    bss\t    dec\t    hex\tfilename
   3120\t     24\t   1056\t   4200\t   1068\tfirmware.elf
"""
NM_OUT = """08000010 00000004 T tiny
08000100 00000200 T big_function
20000000 00000100 b buffer
         U extern_symbol
08000000 T no_size
"""


class SizeReportTest(unittest.TestCase):
    def test_usage_counts_data_in_both_memories(self):
        self.assertEqual(sr.parse_size(SIZE_OUT), (3144, 1080))  # text+data, data+bss

    def test_symbols_sorted_and_entries_without_size_skipped(self):
        self.assertEqual(
            sr.parse_nm(NM_OUT),
            [(512, "T", "big_function"), (256, "b", "buffer"), (4, "T", "tiny")],
        )

    def test_over_limit_is_strict(self):
        self.assertFalse(sr.over_limit(80, 100, 80))
        self.assertTrue(sr.over_limit(81, 100, 80))


if __name__ == "__main__":
    unittest.main()
