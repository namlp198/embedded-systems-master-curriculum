"""Mô phỏng lấy mẫu sin 1 kHz ở nhiều f_s và chỉ ra aliasing (chỉ dùng thư viện chuẩn)."""
import cmath
import math


def apparent_frequency(f, fs):
    """Tần số thấy được sau khi lấy mẫu: khoảng cách từ f tới bội số gần nhất của fs."""
    return abs(f - round(f / fs) * fs)


def sample_sine(f, fs, n):
    return [math.sin(2 * math.pi * f * k / fs) for k in range(n)]


def dominant_frequency(samples, fs):
    """Tần số (Hz) của bin DFT mạnh nhất trong [0, fs/2]."""
    n = len(samples)
    best_bin, best_mag = 0, -1.0
    for k in range(n // 2 + 1):
        acc = sum(x * cmath.exp(-2j * math.pi * k * i / n) for i, x in enumerate(samples))
        if abs(acc) > best_mag + 1e-9:
            best_bin, best_mag = k, abs(acc)
    return best_bin * fs / n


def main():
    f = 1000.0
    print(f"Tin hieu {f:.0f} Hz, cua so 0.1 s")
    print(f"{'fs (Hz)':>8} {'Nyquist':>8} {'N':>5} {'tinh duoc':>10} {'DFT do':>8}  ket luan")
    for fs in (1500.0, 2500.0, 10000.0):
        n = int(fs * 0.1)
        measured = dominant_frequency(sample_sine(f, fs, n), fs)
        calc = apparent_frequency(f, fs)
        verdict = "ALIASING" if fs < 2 * f else "dung"
        print(f"{fs:8.0f} {fs / 2:8.0f} {n:5d} {calc:10.1f} {measured:8.1f}  {verdict}")


if __name__ == "__main__":
    main()
