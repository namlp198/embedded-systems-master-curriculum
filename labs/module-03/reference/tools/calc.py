"""Công thức thiết kế Module 03 (lab 03.1, 03.2, challenge 1, 2). Đơn vị SI: V, A, Ω, F, s, Hz."""
import math

E12 = [1.0, 1.2, 1.5, 1.8, 2.2, 2.7, 3.3, 3.9, 4.7, 5.6, 6.8, 8.2]
E24 = [1.0, 1.1, 1.2, 1.3, 1.5, 1.6, 1.8, 2.0, 2.2, 2.4, 2.7, 3.0,
       3.3, 3.6, 3.9, 4.3, 4.7, 5.1, 5.6, 6.2, 6.8, 7.5, 8.2, 9.1]
SERIES = {"E12": E12, "E24": E24}


def e_series(value, series="E12", mode="nearest"):
    """Giá trị chuẩn gần `value` nhất: mode 'nearest' (theo tỉ số), 'up' (>= value) hoặc 'down' (<= value)."""
    if value <= 0:
        raise ValueError("value phải dương")
    table = SERIES[series]
    decade = math.floor(math.log10(value))
    cands = [v * 10.0 ** d for d in (decade - 1, decade, decade + 1) for v in table]
    # tránh sai số nổi: so khớp với dung sai tương đối rất nhỏ
    eps = 1e-9
    if mode == "up":
        return min(c for c in cands if c >= value * (1 - eps))
    if mode == "down":
        return max(c for c in cands if c <= value * (1 + eps))
    return min(cands, key=lambda c: abs(math.log(c / value)))


def led_resistor(vcc, vf, i):
    """R lý tưởng để LED có dòng i: (Vcc - Vf) / i."""
    if vcc <= vf or i <= 0:
        raise ValueError("Vcc phải lớn hơn Vf và i > 0")
    return (vcc - vf) / i


def led_design(vcc, vf, i_target, series="E12"):
    """Chọn R chuẩn (làm tròn LÊN để dòng không vượt đích) và trả về dòng, công suất thực."""
    r = e_series(led_resistor(vcc, vf, i_target), series, "up")
    i = (vcc - vf) / r
    return {"R": r, "I": i, "P_R": i * i * r}


def base_resistor(v_drive, vbe, ic, forced_beta=10.0):
    """Bão hòa transistor: Ib = Ic / β_ép (β_ép ≈ 10, KHÔNG dùng hFE điển hình); R_b = (V_drive - Vbe) / Ib."""
    ib = ic / forced_beta
    return (v_drive - vbe) / ib


def gate_resistor_min(v_gpio, i_pin_max):
    """R gate nhỏ nhất để dòng nạp tức thời không vượt giới hạn chân GPIO."""
    return v_gpio / i_pin_max


def gate_tau(rg, ciss):
    """Hằng số thời gian nạp gate: τ = Rg · Ciss."""
    return rg * ciss


def pullup_i2c(vdd, vol, iol, cb, tr):
    """Khoảng pull-up hợp lệ cho bus open-drain: (R_min, R_max).
    R_min = (Vdd - VOL) / IOL;  R_max = tr / (0.8473 · Cb)  (thời gian lên 30% -> 70%)."""
    return (vdd - vol) / iol, tr / (0.8473 * cb)


def rc_voltage(vin, r, c, t, v0=0.0):
    """Điện áp tụ sau t giây khi sạc từ v0 tới vin qua R."""
    return vin + (v0 - vin) * math.exp(-t / (r * c))


def rc_time_to(vin, r, c, v_target, v0=0.0):
    """Thời gian để tụ đi từ v0 đến v_target (v_target phải nằm giữa v0 và vin, khác vin)."""
    return -r * c * math.log((vin - v_target) / (vin - v0))


def divider(vin, r1, r2, r_load=None):
    """Vout = Vin · R2/(R1+R2); r_load (nếu có) mắc song song R2."""
    r2e = r2 if r_load is None else r2 * r_load / (r2 + r_load)
    return vin * r2e / (r1 + r2e)


def divider_for(vin, vout, r_total):
    """(R1, R2) với R1+R2 = r_total và đầu ra không tải = vout."""
    r2 = r_total * vout / vin
    return r_total - r2, r2


def mtbf(t_r, tau, t0, f_clk, f_data):
    """MTBF = e^(t_r/τ) / (T0 · f_clk · f_data)  (giây)."""
    return math.exp(t_r / tau) / (t0 * f_clk * f_data)


def sync_resolution_time(t_clk, t_su, stages=2):
    """Thời gian còn lại để metastability tự giải của chuỗi `stages` flip-flop: (stages-1)·T_clk - t_su."""
    return (stages - 1) * t_clk - t_su
