#!/usr/bin/env python3
"""Kiểm tra kích thước firmware so với ngưỡng (Module 22, bước CI).

    python tools/size_check.py build/firmware.elf --flash-max 480K --ram-max 120K

Flash = text + data (data nằm trong flash dưới dạng LMA); RAM tĩnh = data + bss
(chưa tính heap/stack động). Thoát mã 1 nếu vượt ngưỡng.
Tìm `arm-none-eabi-size` qua biến ARM_SIZE hoặc PATH.
"""
import argparse
import os
import shutil
import subprocess
import sys


def parse_size(s):
    s = s.strip().upper()
    mult = {"K": 1024, "M": 1024 * 1024}.get(s[-1:], 1)
    return int(float(s[:-1] if s[-1:] in ("K", "M") else s) * mult)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("elf")
    ap.add_argument("--flash-max", required=True)
    ap.add_argument("--ram-max", required=True)
    a = ap.parse_args()

    tool = os.environ.get("ARM_SIZE") or shutil.which("arm-none-eabi-size")
    if not tool:
        print("Không tìm thấy arm-none-eabi-size (đặt ARM_SIZE hoặc thêm vào PATH)", file=sys.stderr)
        return 2
    out = subprocess.run([tool, a.elf], capture_output=True, text=True, check=True).stdout.splitlines()
    text, data, bss = (int(x) for x in out[1].split()[:3])
    flash, ram = text + data, data + bss
    fmax, rmax = parse_size(a.flash_max), parse_size(a.ram_max)
    print(f"flash {flash} / {fmax} B ({flash * 100 / fmax:.1f}%)   ram {ram} / {rmax} B ({ram * 100 / rmax:.1f}%)")
    bad = False
    if flash > fmax:
        print(f"LỖI: flash vượt ngưỡng {flash - fmax} B")
        bad = True
    if ram > rmax:
        print(f"LỖI: RAM vượt ngưỡng {ram - rmax} B")
        bad = True
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
