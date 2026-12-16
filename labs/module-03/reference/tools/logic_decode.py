"""Giải mã UART 8N1 và SPI từ mẫu logic analyzer (lab 03.4, 03.5). Mẫu là list 0/1 lấy đều ở tần số fs."""
from statistics import median


def runs(samples):
    """[(mức, độ dài, vị trí bắt đầu)] của các đoạn liên tiếp bằng nhau."""
    out, start = [], 0
    for i in range(1, len(samples) + 1):
        if i == len(samples) or samples[i] != samples[start]:
            out.append((samples[start], i - start, start))
            start = i
    return out


def estimate_baud(samples, fs):
    """Ước lượng baud từ độ dài các đoạn: đoạn ngắn nhất ≈ 1 bit; mỗi đoạn dài k bit.
    Bỏ đoạn cuối và đầu (không biết độ dài thật)."""
    rs = runs(samples)[1:-1]
    if not rs:
        raise ValueError("không đủ cạnh để ước lượng")
    unit = min(length for _, length, _ in rs)
    total_bits = total_len = 0
    for _, length, _ in rs:
        k = max(1, round(length / unit))
        total_bits += k
        total_len += length
    return fs * total_bits / total_len


def uart_decode(samples, fs, baud):
    """Giải mã UART 8N1 (LSB trước). Trả list (byte, ok); ok=False nếu bit stop không phải 1 (lỗi khung)."""
    bit = fs / baud
    out, i, n = [], 0, len(samples)
    while i < n:
        if samples[i] == 1:
            i += 1
            continue
        start = i                                     # cạnh xuống đầu tiên của start bit
        if start + 9.5 * bit >= n:
            break
        value = 0
        for k in range(8):
            if samples[int(start + (1.5 + k) * bit)]:
                value |= 1 << k
        ok = samples[int(start + 9.5 * bit)] == 1
        out.append((value, ok))
        i = int(start + 9.5 * bit)                    # nhảy tới giữa bit stop rồi tìm cạnh xuống kế
        while i < n and samples[i] == 0:
            i += 1
        while i < n and samples[i] == 1:
            i += 1
        i = _find_falling(samples, max(start + 1, i - 1))
        if i is None:
            break
    return out


def _find_falling(samples, i):
    for j in range(max(i, 1), len(samples)):
        if samples[j - 1] == 1 and samples[j] == 0:
            return j
    return None


def _edges(samples):
    return [i for i in range(1, len(samples)) if samples[i] != samples[i - 1]]


def spi_decode(cs, sck, mosi, miso, cpol, cpha):
    """Giải mã một hoặc nhiều giao dịch (CS thấp). Trả list (mosi_bytes, miso_bytes), MSB trước."""
    out, n = [], len(cs)
    i = 0
    while i < n:
        if cs[i] == 1:
            i += 1
            continue
        j = i
        while j < n and cs[j] == 0:
            j += 1
        bm, bs = [], []
        for k in range(max(i, 1), j):
            if sck[k] == sck[k - 1]:
                continue
            leading = (sck[k - 1] == cpol)                # cạnh rời trạng thái idle
            if leading == (cpha == 0):                    # CPHA=0 lấy mẫu ở cạnh dẫn; CPHA=1 ở cạnh sau
                bm.append(mosi[k])
                bs.append(miso[k])
        out.append((_pack(bm), _pack(bs)))
        i = j
    return out


def _pack(bits):
    return bytes(sum(b << (7 - i) for i, b in enumerate(bits[o:o + 8])) for o in range(0, len(bits) - len(bits) % 8, 8))


def spi_detect(cs, sck, mosi, fs):
    """Suy ra (cpol, cpha, f_clk) từ sóng: CPOL = mức sck khi CS xuống; CPHA suy ra từ việc MOSI đổi
    tại cạnh dẫn (CPHA=1) hay cạnh sau (CPHA=0)."""
    fall = next(i for i in range(1, len(cs)) if cs[i - 1] == 1 and cs[i] == 0)
    cpol = sck[fall]
    rise = next((i for i in range(fall, len(cs)) if cs[i] == 1), len(cs))
    sck_edges = [i for i in _edges(sck) if fall <= i < rise]
    mosi_edges = [i for i in _edges(mosi) if fall < i < rise]
    lead = trail = 0
    for t in mosi_edges:
        e = min(sck_edges, key=lambda x: abs(x - t))
        if abs(e - t) <= 1:
            if sck[e - 1] == cpol:
                lead += 1
            else:
                trail += 1
    cpha = 1 if lead > trail else 0
    same_dir = [b - a for a, b in zip(sck_edges, sck_edges[2:])]
    f_clk = fs / median(same_dir)
    return cpol, cpha, f_clk
