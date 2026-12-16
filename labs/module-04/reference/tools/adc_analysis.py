"""Phân tích dữ liệu ADC, nhiễu, bộ lọc số và ngân sách sai số (lab 04.2, 04.5, challenge 2)."""
import math
from collections import Counter

K_B = 1.380649e-23


def stats(samples):
    """{'n','mean','sigma' (ddof=1),'pkpk'}. Cần ít nhất 2 mẫu."""
    n = len(samples)
    if n < 2:
        raise ValueError("cần ít nhất 2 mẫu")
    mean = math.fsum(samples) / n
    var = math.fsum((x - mean) ** 2 for x in samples) / (n - 1)
    return {"n": n, "mean": mean, "sigma": math.sqrt(var), "pkpk": max(samples) - min(samples)}


def enob(sigma_lsb, bits=12):
    """ENOB ≈ N - log2(σ·√12): so nhiễu đo được với nhiễu lượng tử lý tưởng σ_q = 1/√12 LSB.
    Không bao giờ vượt N (σ nhỏ hơn σ_q chỉ có nghĩa là mẫu đã bị lượng tử hóa)."""
    if sigma_lsb <= 0:
        return float(bits)
    return min(float(bits), bits - math.log2(sigma_lsb * math.sqrt(12.0)))


def histogram_codes(samples):
    """Danh sách (mã, số lần) tăng theo mã."""
    return sorted(Counter(samples).items())


def block_average(samples, n):
    """Trung bình từng khối n mẫu liên tiếp (bỏ phần dư cuối)."""
    if n < 1:
        raise ValueError("n >= 1")
    return [math.fsum(samples[i:i + n]) / n for i in range(0, len(samples) - n + 1, n)]


def moving_average(samples, n):
    """Trung bình trượt n mẫu; trả len(samples) - n + 1 giá trị."""
    if n < 1:
        raise ValueError("n >= 1")
    out, acc = [], math.fsum(samples[:n])
    if len(samples) < n:
        return []
    out.append(acc / n)
    for i in range(n, len(samples)):
        acc += samples[i] - samples[i - n]
        out.append(acc / n)
    return out


def iir_alpha(fc, fs):
    """Hệ số của bộ lọc RC số y += α(x - y) tương đương RC tương tự: α = 1 - exp(-2π·fc/fs)."""
    return 1.0 - math.exp(-2.0 * math.pi * fc / fs)


def iir_filter(samples, alpha, y0=None):
    y = samples[0] if y0 is None else y0
    out = []
    for x in samples:
        y += alpha * (x - y)
        out.append(y)
    return out


def white_noise_reduction(n):
    """Trung bình n mẫu độc lập làm σ giảm √n lần."""
    return math.sqrt(n)


def bode_fc(freqs, gains_db):
    """Tìm tần số cắt -3 dB từ số đo (tần số tăng dần, độ lợi giảm): nội suy tuyến tính theo log f. None nếu không cắt."""
    target = -10.0 * math.log10(2.0)
    for (f1, g1), (f2, g2) in zip(zip(freqs, gains_db), zip(freqs[1:], gains_db[1:])):
        if g1 >= target >= g2 and g1 != g2:
            u = (g1 - target) / (g1 - g2)
            return math.exp(math.log(f1) + u * (math.log(f2) - math.log(f1)))
    return None


def thermal_noise_v(r, bandwidth, temp_k=300.0):
    """Điện áp nhiễu nhiệt hiệu dụng: √(4·k·T·R·Δf)."""
    return math.sqrt(4.0 * K_B * temp_k * r * bandwidth)


def rss(terms):
    """Căn tổng bình phương: cho các sai số độc lập."""
    return math.sqrt(math.fsum(t * t for t in terms))


def worst_case(terms):
    return math.fsum(abs(t) for t in terms)


def error_budget(terms):
    """terms: {tên: sai số cùng đơn vị}. Trả {'rss','worst','dominant'}; dominant = tên nguồn lớn nhất."""
    if not terms:
        raise ValueError("ngân sách rỗng")
    return {"rss": rss(terms.values()), "worst": worst_case(terms.values()),
            "dominant": max(terms, key=lambda k: abs(terms[k]))}
