"""Bộ phát tín hiệu mô phỏng cho các lab 03.x: thay cho logic analyzer khi chưa có phần cứng. KHÔNG sửa.

Mọi dạng sóng là list số nguyên 0/1 (hoặc float với rc_filter), lấy mẫu đều ở tần số fs (Hz).
"""
import random


def uart_wave(data, baud, fs, gap_bits=3.0, lead_bits=2.0, baud_error=0.0):
    """UART 8N1, LSB trước. baud_error: sai số tương đối của đồng hồ BÊN PHÁT (0.02 = nhanh hơn 2%)."""
    bit = fs / (baud * (1.0 + baud_error))        # số mẫu mỗi bit
    levels = [(1, lead_bits)]
    for byte in data:
        levels.append((0, 1))                     # start
        for i in range(8):
            levels.append(((byte >> i) & 1, 1))
        levels.append((1, 1 + gap_bits))          # stop + khoảng nghỉ
    out, t, acc = [], 0.0, 0.0
    for level, nbits in levels:
        acc += nbits * bit
        n = int(round(acc - t))
        out.extend([level] * n)
        t += n
    return out


def spi_wave(mosi_bytes, miso_bytes, cpol, cpha, fclk, fs_mult=16, lead=8):
    """Một giao dịch SPI (MSB trước). fs = fs_mult * fclk (fs_mult chẵn để nửa chu kỳ là số nguyên mẫu).
    Trả về (fs, {'cs','sck','mosi','miso'}). Dữ liệu đổi tại cạnh dịch, lấy mẫu tại cạnh còn lại."""
    assert fs_mult % 2 == 0 and len(mosi_bytes) == len(miso_bytes)
    h = fs_mult // 2
    nbits = 8 * len(mosi_bytes)
    bits_m = [(b >> (7 - i)) & 1 for b in mosi_bytes for i in range(8)]
    bits_s = [(b >> (7 - i)) & 1 for b in miso_bytes for i in range(8)]
    idle = cpol
    cs, sck, mosi, miso = [], [], [], []

    def emit(c, k, m, s, n):
        cs.extend([c] * n); sck.extend([k] * n); mosi.extend([m] * n); miso.extend([s] * n)

    emit(1, idle, 0, 0, lead)
    for i in range(nbits):
        # CPHA=0: dữ liệu đúng từ đầu nửa-chu-kỳ idle; CPHA=1: đổi tại cạnh dẫn (đầu nửa active)
        if cpha == 0:
            m, s = bits_m[i], bits_s[i]
            emit(0, idle, m, s, h)
            emit(0, 1 - idle, m, s, h)
        else:
            pm = bits_m[i - 1] if i else 0
            ps = bits_s[i - 1] if i else 0
            emit(0, idle, pm, ps, h)
            emit(0, 1 - idle, bits_m[i], bits_s[i], h)
    if cpha == 1:
        emit(0, idle, bits_m[-1], bits_s[-1], h)
    else:
        emit(0, idle, bits_m[-1], bits_s[-1], h // 2 or 1)
    emit(1, idle, 0, 0, lead)
    return fs_mult * fclk, {"cs": cs, "sck": sck, "mosi": mosi, "miso": miso}


def bounce_wave(fs, t_press, bounce_s, toggle_s=(0.0002, 0.0008), total_s=0.05, seed=1, idle=1):
    """Nút nhấn kéo lên: idle=1; từ t_press dội ngẫu nhiên trong bounce_s giây rồi giữ 0 (đã nhấn)."""
    rng = random.Random(seed)
    out = []
    n_total = int(total_s * fs)
    t = 0.0
    level = idle
    next_toggle = t_press
    pressed_at = t_press + bounce_s
    for k in range(n_total):
        t = k / fs
        if t < t_press:
            level = idle
        elif t >= pressed_at:
            level = 1 - idle
        elif t >= next_toggle:
            level = 1 - level
            next_toggle = t + rng.uniform(*toggle_s)
        out.append(level)
    return out


def rc_filter(samples, fs, tau, vdd=3.3, v0=None):
    """Mạch RC bậc 1 (sai phân hậu): đầu vào số 0/1 -> điện áp tại tụ."""
    a = (1.0 / fs) / (tau + 1.0 / fs)
    v = vdd * samples[0] if v0 is None else v0
    out = []
    for s in samples:
        v += a * (vdd * s - v)
        out.append(v)
    return out
