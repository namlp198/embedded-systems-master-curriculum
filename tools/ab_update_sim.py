#!/usr/bin/env python3
"""Mô phỏng cập nhật firmware A/B với mất điện tại MỌI thao tác flash (Module 19).

Mô hình flash: chỉ cho phép đổi bit 1 -> 0 khi ghi; xóa đưa cả slot về 0xFF.
Chạy:  python tools/ab_update_sim.py          (quy trình A/B, kỳ vọng: 0 lỗi)
       python tools/ab_update_sim.py --inplace (đè lên slot đang chạy, kỳ vọng: nhiều lỗi)
"""
import sys
import zlib


class PowerCut(Exception):
    pass


SLOT = 64


class Flash:
    def __init__(self, cut_at=None):
        self.slot = {"A": bytes([0xFF]) * SLOT, "B": bytes([0xFF]) * SLOT}
        self.meta = 0xFFFFFFFF          # bit0 = 0  <=>  "B đã commit"
        self.ops = 0
        self.cut_at = cut_at

    def _tick(self):
        self.ops += 1
        if self.cut_at is not None and self.ops == self.cut_at:
            raise PowerCut

    def erase(self, name):
        self._tick()
        self.slot[name] = bytes([0xFF]) * SLOT

    def program(self, name, off, data):
        for i, b in enumerate(data):
            self._tick()
            cur = bytearray(self.slot[name])
            cur[off + i] &= b            # chỉ 1 -> 0
            self.slot[name] = bytes(cur)

    def set_meta(self, v):
        self._tick()
        self.meta &= v


def make_image(ver, n=32):
    body = bytes([(ver * 7 + i) & 0xFF for i in range(n)])
    return bytes([ver, n]) + body + zlib.crc32(body).to_bytes(4, "little")


def valid(blob):
    if len(blob) < 2 or blob[0] == 0xFF:
        return False
    n = blob[1]
    if n == 0xFF or 2 + n + 4 > len(blob):
        return False
    return zlib.crc32(blob[2:2 + n]) == int.from_bytes(blob[2 + n:2 + n + 4], "little")


def boot(fl):
    a, b = fl.slot["A"], fl.slot["B"]
    committed = (fl.meta & 1) == 0
    if committed and valid(b) and (not valid(a) or b[0] >= a[0]):
        return "B", b[0]
    if valid(a):
        return "A", a[0]
    return None, None


def update_ab(fl, new):
    fl.erase("B")
    fl.program("B", 0, new)
    fl.set_meta(0xFFFFFFFE)              # commit SAU CÙNG


def update_inplace(fl, new):
    fl.erase("A")
    fl.program("A", 0, new)


def run(update):
    old, new = make_image(1), make_image(2)
    base = Flash()
    base.slot["A"] = old + bytes(SLOT - len(old))
    probe = Flash()
    probe.slot["A"] = base.slot["A"]
    update(probe, new)
    total = probe.ops
    bad, picks = 0, {}
    for cut in range(1, total + 2):
        fl = Flash(cut_at=cut)
        fl.slot["A"] = base.slot["A"]
        try:
            update(fl, new)
        except PowerCut:
            pass
        fl.cut_at = None
        who, ver = boot(fl)
        picks[(who, ver)] = picks.get((who, ver), 0) + 1
        if who is None:
            bad += 1
    print(f"{update.__name__}: {total} thao tác flash, {total + 1} điểm cắt điện, "
          f"{bad} lần không còn ảnh hợp lệ; phân bố: {picks}")
    return bad


if __name__ == "__main__":
    inplace = "--inplace" in sys.argv
    bad = run(update_inplace if inplace else update_ab)
    # Chế độ A/B phải không có lỗi; chế độ --inplace chỉ để minh họa nên luôn thoát 0.
    sys.exit(0 if inplace else (1 if bad else 0))
