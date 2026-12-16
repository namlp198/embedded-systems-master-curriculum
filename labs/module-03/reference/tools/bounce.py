"""Phân tích dội phím và mô hình RC + Schmitt (lab 03.1, challenge 3)."""


def edge_count(samples):
    return sum(1 for a, b in zip(samples, samples[1:]) if a != b)


def bounce_duration(samples, fs):
    """Thời gian dội (s): từ cạnh đầu tiên đến cạnh CUỐI CÙNG của đoạn có biến thiên. 0 nếu không có cạnh."""
    edges = [i for i in range(1, len(samples)) if samples[i] != samples[i - 1]]
    if not edges:
        return 0.0
    return (edges[-1] - edges[0]) / fs


def histogram(values, bin_width, vmax=None):
    """Đếm số giá trị theo ngăn [k·w, (k+1)·w). Trả list đếm từ ngăn 0 đến ngăn chứa giá trị lớn nhất (hoặc vmax)."""
    if bin_width <= 0:
        raise ValueError("bin_width phải dương")
    top = max(values) if vmax is None else vmax
    bins = [0] * (int(top // bin_width) + 1)
    for v in values:
        k = int(v // bin_width)
        if k < len(bins):
            bins[k] += 1
    return bins


def ascii_histogram(bins, bin_width, unit="ms", scale=1e3, width=40):
    peak = max(bins) or 1
    return "\n".join(f"{k * bin_width * scale:6.1f} {unit} | {'#' * round(width * c / peak)} {c}" for k, c in enumerate(bins))


def schmitt(analog, v_low, v_high, initial=1):
    """Trigger Schmitt: lên 1 khi v >= v_high, xuống 0 khi v <= v_low, giữa hai ngưỡng giữ nguyên."""
    state, out = initial, []
    for v in analog:
        if v >= v_high:
            state = 1
        elif v <= v_low:
            state = 0
        out.append(state)
    return out
