#!/usr/bin/env python3
"""Mô phỏng tải firmware qua CANopen SDO (Module 18A, 19). Chỉ dùng thư viện chuẩn.

Gồm: mã hóa/giải mã khung SDO (expedited, segmented, block có CRC-16), bootloader
mô hình hóa object 0x1F50/0x1F51/0x1F56/0x1F57 (CiA 302-3), chèn mất khung, và
bảng thời gian truyền theo tốc độ bus.

Chạy:  python tools/canopen_sdo_sim.py          (chạy test, rồi in bảng thời gian)
       python tools/canopen_sdo_sim.py --table  (chỉ in bảng)
Thoát mã 1 nếu có test hỏng.
"""
import random
import struct
import sys
import zlib

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

# --- hằng số --------------------------------------------------------------
ABORT_TIMEOUT = 0x05040000
ABORT_BAD_CS = 0x05040001
ABORT_BAD_BLKSIZE = 0x05040002
ABORT_BAD_SEQ = 0x05040003
ABORT_CRC = 0x05040004
ABORT_NO_OBJECT = 0x06020000
ABORT_NO_SUB = 0x06090011
ABORT_STATE = 0x08000022

FRAME_BITS_NOMINAL = 111      # 47 bit cố định + 64 bit dữ liệu, chưa bit-stuffing (Module 13)
FRAME_BITS_WORST = 135        # 111 + floor((34 + 64 - 1) / 4) bit stuffing xấu nhất


def crc16_xmodem(data, crc=0):
    """CRC-16 của SDO block (CiA 301): poly 0x1021, init 0, không phản chiếu."""
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


# --- mã hóa khung (8 byte) --------------------------------------------------
def idx(index, sub):
    return struct.pack("<HB", index, sub)


def expedited_download(index, sub, value_bytes):
    n = 4 - len(value_bytes)
    return bytes([0x20 | (n << 2) | 0x02 | 0x01]) + idx(index, sub) + value_bytes.ljust(4, b"\0")


def seg_initiate(index, sub, size):
    return bytes([0x21]) + idx(index, sub) + struct.pack("<I", size)


def seg_download(toggle, chunk, last):
    n = 7 - len(chunk)
    return bytes([(toggle << 4) | (n << 1) | int(last)]) + chunk.ljust(7, b"\0")


def blk_initiate(index, sub, size):
    return bytes([0xC0 | 0x04 | 0x02]) + idx(index, sub) + struct.pack("<I", size)   # cc=1 (CRC), s=1


def blk_segment(seq, chunk, last):
    return bytes([(0x80 if last else 0) | seq]) + chunk.ljust(7, b"\0")


def blk_end(unused, crc):
    return bytes([0xC1 | (unused << 2)]) + struct.pack("<H", crc) + bytes(5)


def abort(index, sub, code):
    return bytes([0x80]) + idx(index, sub) + struct.pack("<I", code)


class Bus:
    """Đếm khung và thời gian bus; có thể làm rơi khung do client gửi."""

    def __init__(self, bitrate, drop=0.0, seed=1, worst=False):
        self.bit_time = 1.0 / bitrate
        self.bits = FRAME_BITS_WORST if worst else FRAME_BITS_NOMINAL
        self.drop, self.rng = drop, random.Random(seed)
        self.frames = 0
        self.t = 0.0          # giây

    def send(self, frame, droppable=False):
        self.frames += 1
        self.t += self.bits * self.bit_time
        return None if droppable and self.rng.random() < self.drop else frame

    def wait(self, seconds):
        self.t += seconds


# --- bootloader (server) -----------------------------------------------------
class Bootloader:
    """SDO server tối thiểu: 0x1F50:1 (DOMAIN, ghi), 0x1F51:1 (điều khiển), 0x1F56:1, 0x1F57:1."""

    def __init__(self, slot_size=192 * 1024, blksize=127, flash_ms_per_kb=0.0, erase_ms=0.0):
        self.slot_size, self.max_blk = slot_size, blksize
        self.flash_ms_per_kb, self.erase_ms = flash_ms_per_kb, erase_ms
        self.staging = bytearray()
        self.erased = False
        self.running = False
        self.flash_time = 0.0
        self.reset_transfer()

    def reset_transfer(self):
        self.mode = None
        self.block = []        # (seq, bytes) đã nhận đúng thứ tự trong block hiện tại
        self.expect = 1
        self.crc = 0
        self.blk_data = bytearray()
        self.size = 0
        self.toggle = 0
        self.awaiting_end = False

    # CiA 302-3: ghi 0x1F51:1  (0 stop, 1 start, 2 reset, 3 clear)
    def program_control(self, value):
        if value == 3:
            self.staging = bytearray()
            self.erased = True
            self.flash_time += self.erase_ms / 1000
            return 0
        if value == 1:
            if not self.valid_image():
                return ABORT_STATE
            self.running = True
            return 0
        if value == 0:
            self.running = False
            return 0
        return 0 if value == 2 else ABORT_STATE

    def valid_image(self):
        """Kiểm tra hdr như Module 19: 8 byte đầu = size, crc32; phần thân theo sau."""
        if len(self.staging) < 8:
            return False
        size, crc = struct.unpack_from("<II", self.staging)
        body = bytes(self.staging[8:8 + size])
        return len(body) == size and zlib.crc32(body) == crc

    def sw_id(self):                 # 0x1F56:1 = CRC32 phần thân (dạng "software identification")
        return struct.unpack_from("<I", self.staging, 4)[0] if len(self.staging) >= 8 else 0

    def flash_write(self, data):
        if not self.erased:
            raise RuntimeError("ghi flash khi chưa xóa (0x1F51 = 3)")
        if len(self.staging) + len(data) > self.slot_size:
            return False
        self.staging += data
        self.flash_time += len(data) / 1024 * self.flash_ms_per_kb / 1000
        return True

    # xử lý một khung SDO; trả về khung đáp (hoặc None khi đang gom block)
    def handle(self, f):
        if f is None:
            return None
        cmd = f[0]
        ccs = cmd >> 5
        index, sub = struct.unpack_from("<HB", f, 1)
        if self.mode == "block_data":
            return self._block_segment(f)
        if cmd == 0x80:
            self.reset_transfer()
            return None
        if ccs == 1 and cmd & 2:          # expedited download (đặt 0x1F51:1)
            n = (cmd >> 2) & 3
            if (index, sub) == (0x1F51, 1):
                code = self.program_control(f[4])
                return abort(index, sub, code) if code else bytes([0x60]) + idx(index, sub) + bytes(4)
            return abort(index, sub, ABORT_NO_OBJECT)
        if (index, sub) != (0x1F50, 1) and ccs in (0, 6) and self.mode is None and cmd != 0xC1:
            return abort(index, sub, ABORT_NO_OBJECT)
        if cmd == 0x21:                   # segmented initiate
            if not self.erased:
                return abort(index, sub, ABORT_STATE)
            self.reset_transfer()
            self.mode, self.size = "seg", struct.unpack_from("<I", f, 4)[0]
            self.index = (index, sub)
            return bytes([0x60]) + idx(index, sub) + bytes(4)
        if self.mode == "seg" and ccs == 0:
            t = (cmd >> 4) & 1
            n = (cmd >> 1) & 7
            if t != self.toggle:
                return abort(*self.index, 0x05030000)
            data = f[1:8 - n]
            self.flash_write(data)
            self.toggle ^= 1
            last = cmd & 1
            if last:
                self.mode = None
            return bytes([0x20 | (t << 4)]) + bytes(7)
        if (cmd & 0xE3) == 0xC2 or (cmd & 0xE3) == 0xC6:     # block initiate (client)
            if not self.erased:
                return abort(index, sub, ABORT_STATE)
            self.reset_transfer()
            self.mode, self.index = "block_data", (index, sub)
            self.size = struct.unpack_from("<I", f, 4)[0]
            self.blk_all = bytearray()
            return bytes([0xA4]) + idx(index, sub) + bytes([self.max_blk]) + bytes(3)
        return abort(index, sub, ABORT_BAD_CS)

    def _block_segment(self, f):
        cmd = f[0]
        if cmd == 0x80:
            self.reset_transfer()
            return None
        if self.awaiting_end:                    # sau segment cuối chỉ còn khung end (tránh nhầm 0x80|seq)
            if not (cmd >> 5 == 6 and cmd & 1):
                return abort(*self.index, ABORT_BAD_CS)
            unused = (cmd >> 2) & 7
            crc = struct.unpack_from("<H", f, 1)[0]
            data = bytes(self.blk_all)           # đã bỏ đệm khi ghi block cuối
            ok = len(data) == self.size and unused == (-self.size) % 7 and crc == crc16_xmodem(data)
            self.reset_transfer()
            return bytes([0xA1]) + bytes(7) if ok else abort(*self.index, ABORT_CRC)
        seq, last = cmd & 0x7F, bool(cmd & 0x80)
        if seq == self.expect:                   # chỉ nhận đúng thứ tự; segment sau chỗ mất bị bỏ
            self.block.append(f[1:8])
            self.expect += 1
        if seq != self.max_blk and not last:
            return None                          # chưa hết block, không phản hồi
        ackseq = self.expect - 1
        good = b"".join(self.block)[:self.size - len(self.blk_all)]   # bỏ phần đệm của segment cuối
        # chỉ ghi flash sau khi cả block đã nằm trong RAM: lúc flash chặn CPU không có khung đến
        self.flash_write(good)
        self.blk_all += good
        self.block, self.expect = [], 1
        self.awaiting_end = last and ackseq == seq
        return bytes([0xA2, ackseq, self.max_blk]) + bytes(5)


# --- client -------------------------------------------------------------------
class SdoError(Exception):
    pass


def client_control(bus, boot, value):
    r = boot.handle(bus.send(expedited_download(0x1F51, 1, bytes([value]))))
    bus.send(r or b"\0" * 8)
    if r and r[0] == 0x80:
        raise SdoError(hex(struct.unpack_from("<I", r, 4)[0]))


def client_segmented(bus, boot, data):
    r = boot.handle(bus.send(seg_initiate(0x1F50, 1, len(data))))
    bus.send(r)
    t = 0
    for i in range(0, len(data), 7):
        chunk = data[i:i + 7]
        r = boot.handle(bus.send(seg_download(t, chunk, i + 7 >= len(data))))
        bus.send(r)
        if r[0] == 0x80:
            raise SdoError("abort")
        t ^= 1


def client_block(bus, boot, data, corrupt_crc=False):
    """Client SDO block download. Segment bị rơi được gửi lại trong block kế tiếp (CiA 301)."""
    r = boot.handle(bus.send(blk_initiate(0x1F50, 1, len(data))))
    bus.send(r)
    if r[0] == 0x80:
        raise SdoError(hex(struct.unpack_from("<I", r, 4)[0]))
    blksize = r[4]
    segs = [data[i:i + 7] for i in range(0, len(data), 7)]
    pos, retx_blocks = 0, 0
    while pos < len(segs):
        n = min(blksize, len(segs) - pos)
        ack = None
        for k in range(n):
            last = pos + k == len(segs) - 1
            frame = bus.send(blk_segment(k + 1, segs[pos + k], last), droppable=not last and k + 1 != n)
            ack = boot.handle(frame) or ack
        bus.send(ack)
        got = ack[1]
        if got < n:
            retx_blocks += 1
        pos += got
        blksize = ack[2]
    unused = 7 - len(segs[-1])
    crc = crc16_xmodem(data) ^ (1 if corrupt_crc else 0)
    r = boot.handle(bus.send(blk_end(unused, crc)))
    bus.send(r)
    if r[0] == 0x80:
        raise SdoError(hex(struct.unpack_from("<I", r, 4)[0]))
    return retx_blocks


def make_image(n, seed=7):
    body = random.Random(seed).randbytes(n)
    return struct.pack("<II", len(body), zlib.crc32(body)) + body


def run(bitrate, kind, size, drop=0.0, worst=False, blksize=127, flash_ms_per_kb=0.0, erase_ms=0.0, corrupt=False):
    boot = Bootloader(blksize=blksize, flash_ms_per_kb=flash_ms_per_kb, erase_ms=erase_ms)
    bus = Bus(bitrate, drop=drop, worst=worst)
    img = make_image(size)
    client_control(bus, boot, 3)
    retx = 0
    if kind == "seg":
        client_segmented(bus, boot, img)
    else:
        retx = client_block(bus, boot, img, corrupt_crc=corrupt)
    bus.wait(boot.flash_time)
    client_control(bus, boot, 1)
    return boot, bus, img, retx


# --- test ---------------------------------------------------------------------
def check(cond, msg):
    print(("PASS  " if cond else "FAIL  ") + msg)
    return cond


def tests():
    ok = True
    ok &= check(crc16_xmodem(b"123456789") == 0x31C3, "CRC-16 XMODEM('123456789') = 0x31C3")
    ok &= check([expedited_download(0x1F51, 1, b"x" * k)[0] for k in (4, 3, 2, 1)] == [0x23, 0x27, 0x2B, 0x2F],
                "lệnh expedited ghi 4/3/2/1 byte = 0x23/0x27/0x2B/0x2F")
    ok &= check(blk_initiate(0x1F50, 1, 100).hex() == "c6501f0164000000", "block initiate = C6 50 1F 01 size")
    ok &= check(blk_end(3, 0x1234).hex() == "cd34120000000000", "block end n=3: byte0 = 0xCD")
    boot, bus, img, _ = run(500_000, "block", 64 * 1024)
    ok &= check(boot.running and bytes(boot.staging) == img, "block 64 KiB, không mất khung: ảnh đúng, start được")
    for drop in (0.01, 0.05):
        boot, bus, img, retx = run(500_000, "block", 64 * 1024, drop=drop)
        ok &= check(bytes(boot.staging) == img and boot.running,
                    f"block 64 KiB, mất {drop:.0%} segment: ảnh đúng ({retx} block phải gửi lại một phần)")
    boot, bus, img, _ = run(500_000, "seg", 64 * 1024)
    ok &= check(bytes(boot.staging) == img and boot.running, "segmented 64 KiB: ảnh đúng")
    try:
        run(500_000, "block", 4096, corrupt=True)
        ok &= check(False, "CRC block sai phải bị abort")
    except SdoError as e:
        ok &= check(e.args[0] == hex(ABORT_CRC), f"CRC block sai → abort {e.args[0]}")
    boot = Bootloader()
    bad = bytearray(make_image(1000)); bad[100] ^= 1
    bus = Bus(500_000)
    client_control(bus, boot, 3)
    client_block(bus, boot, bytes(bad))
    try:
        client_control(bus, boot, 1)
        ok &= check(False, "ảnh sai CRC32 phải bị từ chối khi start")
    except SdoError as e:
        ok &= check(e.args[0] == hex(ABORT_STATE) and not boot.running, "ảnh sai CRC32 → start bị từ chối (0x08000022)")
    return ok


def table():
    print("\nThời gian tải (s), tải gồm cả khung ACK; chưa tính thời gian xóa/ghi flash")
    print("%-9s %-9s %-10s %10s %10s" % ("kbit/s", "ảnh", "kiểu", "danh định", "xấu nhất"))
    for br in (250_000, 500_000, 1_000_000):
        for kb in (64, 128):
            for kind, bs in (("seg", 127), ("block", 127), ("block", 20)):
                t = [run(br, kind, kb * 1024, worst=w, blksize=bs)[1].t for w in (False, True)]
                name = kind if kind == "seg" else f"block/{bs}"
                print("%-9d %-9s %-10s %10.2f %10.2f" % (br // 1000, f"{kb} KiB", name, *t))
    print("\nTốc độ hiệu dụng ở 500 kbit/s, 64 KiB, danh định:")
    for kind in ("seg", "block"):
        b = run(500_000, kind, 64 * 1024)[1]
        print(f"  {kind:<6} {b.frames} khung, {b.t:.2f} s, {64 * 1024 / b.t / 1000:.1f} kB/s")


if __name__ == "__main__":
    good = True if "--table" in sys.argv else tests()
    table()
    sys.exit(0 if good else 1)
