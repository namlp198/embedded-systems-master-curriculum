"""Bộ phát dữ liệu giả cho lab 04.x: thay cho dữ liệu đo thật khi chưa có phần cứng. KHÔNG sửa."""
import math
import random


def adc_samples(n, mean_code, sigma_lsb, bits=12, seed=1, hum_lsb=0.0, hum_hz=50.0, fs=1000.0, lsb_offset=0.0):
    """Mã ADC nguyên: mean + nhiễu Gauss σ (LSB) + nhiễu hum hình sin, làm tròn rồi kẹp vào [0, 2^bits - 1]."""
    rng = random.Random(seed)
    top = (1 << bits) - 1
    out = []
    for k in range(n):
        v = mean_code + lsb_offset + rng.gauss(0.0, sigma_lsb) + hum_lsb * math.sin(2 * math.pi * hum_hz * k / fs)
        out.append(max(0, min(top, int(round(v)))))
    return out


def rc_bode_measurement(fc, freqs, noise_db=0.1, seed=1):
    """Số đo độ lợi (dB) của RC bậc 1 có nhiễu đo noise_db (σ, dB)."""
    rng = random.Random(seed)
    return [-10.0 * math.log10(1.0 + (f / fc) ** 2) + rng.gauss(0.0, noise_db) for f in freqs]


def quadrature_pattern(counts, forward=True, start=0, a_leads_on_forward=True):
    """Danh sách (A, B) sau mỗi bước Gray, bắt đầu từ trạng thái `start` (A<<1|B). Chuỗi thuận: 00,10,11,01,00..."""
    seq = [0, 2, 3, 1] if a_leads_on_forward else [0, 1, 3, 2]
    if not forward:
        seq = seq[::-1]
    i = seq.index(start)
    out = []
    for _ in range(counts):
        i = (i + 1) % 4
        out.append((seq[i] >> 1, seq[i] & 1))
    return out
