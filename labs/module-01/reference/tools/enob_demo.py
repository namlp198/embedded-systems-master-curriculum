"""ENOB của ADC 12 bit có nhiễu Gauss sigma = 2 LSB, và hiệu quả của oversampling 16x + lấy trung bình."""
import math
import random

BITS = 12
FULL = 1 << BITS
AMPL = 1900.0
MID = FULL / 2


def quantize(x):
    return max(0, min(FULL - 1, round(x)))


def enob(codes, ideal):
    """ENOB = (SINAD - 1.76 + 20log10(FULL/(2*A))) / 6.02 với SINAD tính từ sai số so với tín hiệu lý tưởng."""
    err = math.sqrt(sum((c - i) ** 2 for c, i in zip(codes, ideal)) / len(codes))
    sinad = 20 * math.log10((AMPL / math.sqrt(2)) / err)
    return (sinad - 1.76 + 20 * math.log10(FULL / (2 * AMPL))) / 6.02


def run(n=4096, sigma=2.0, osr=16, cycles=5, seed=7):
    rnd = random.Random(seed)

    def sig(t):                                   # t tính theo đơn vị "mẫu đầu ra"
        return MID + AMPL * math.sin(2 * math.pi * cycles * t / n)

    ideal = [sig(k) for k in range(n)]
    plain = [quantize(sig(k) + rnd.gauss(0, sigma)) for k in range(n)]
    over = []
    for k in range(n):
        # cửa sổ lấy trung bình đặt GIỮA mẫu k, nếu lệch nửa mẫu thì sai số tín hiệu lớn hơn cả nhiễu
        acc = sum(quantize(sig(k + (j - (osr - 1) / 2) / osr) + rnd.gauss(0, sigma)) for j in range(osr))
        over.append(acc / osr)                    # giữ phần thập phân: đó chính là bit thêm
    return enob(plain, ideal), enob(over, ideal)


def main():
    plain, over = run()
    print(f"ENOB khong oversampling : {plain:5.2f} bit (ADC {BITS} bit, nhieu 2 LSB)")
    print(f"ENOB oversampling 16x   : {over:5.2f} bit")
    print(f"Tang                    : {over - plain:5.2f} bit (ly thuyet: log2(sqrt(16)) = 2 bit)")


if __name__ == "__main__":
    main()
