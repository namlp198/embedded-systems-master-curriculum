"""In mức dùng Flash/RAM và các symbol lớn nhất của file ELF; thoát mã 1 nếu Flash vượt ngưỡng.

Dùng: python size_report.py build/blink.elf [--flash 524288] [--ram 131072] [--limit 80] [--top 10]
"""
import argparse
import subprocess
import sys


def parse_size(text):
    """Trả (flash, ram) tính bằng byte từ output mặc định của `size`."""
    text_sz, data, bss = (int(v) for v in text.splitlines()[1].split()[:3])
    return text_sz + data, data + bss


def parse_nm(text):
    """Trả [(size, type, name)] giảm dần từ `nm -S`; bỏ symbol không có kích thước."""
    symbols = []
    for line in text.splitlines():
        parts = line.split(maxsplit=3)
        if len(parts) == 4:
            symbols.append((int(parts[1], 16), parts[2], parts[3]))
    return sorted(symbols, reverse=True)


def over_limit(used, total, limit_percent):
    return used * 100 > total * limit_percent


def run(tool, *args):
    return subprocess.run([tool, *args], check=True, capture_output=True, text=True).stdout


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("elf")
    ap.add_argument("--flash", type=int, default=512 * 1024)
    ap.add_argument("--ram", type=int, default=128 * 1024)
    ap.add_argument("--limit", type=float, default=80)
    ap.add_argument("--top", type=int, default=10)
    ap.add_argument("--prefix", default="arm-none-eabi-")
    a = ap.parse_args()

    flash, ram = parse_size(run(a.prefix + "size", a.elf))
    print(f"Flash: {flash:7d} / {a.flash} byte ({100 * flash / a.flash:.1f}%)")
    print(f"RAM  : {ram:7d} / {a.ram} byte ({100 * ram / a.ram:.1f}%), chua tinh stack/heap")
    for size, kind, name in parse_nm(run(a.prefix + "nm", "-S", a.elf))[: a.top]:
        print(f"{size:7d}  {kind}  {name}")

    if over_limit(flash, a.flash, a.limit):
        print(f"CANH BAO: Flash vuot {a.limit:g}%", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
