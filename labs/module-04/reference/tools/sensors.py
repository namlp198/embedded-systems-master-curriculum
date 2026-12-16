"""Tính toán tín hiệu analog cho cảm biến (lab 04.1-04.4, challenge 1, 3). Đơn vị SI; nhiệt độ °C nếu không nói khác."""
import math

K0 = 273.15


# ---------- NTC (lab 04.1) ----------
def ntc_resistance(temp_c, r0=10e3, t0_c=25.0, beta=3950.0):
    """Mô hình β: R = R0 · exp(β · (1/T - 1/T0)), T tính bằng Kelvin."""
    return r0 * math.exp(beta * (1.0 / (temp_c + K0) - 1.0 / (t0_c + K0)))


def ntc_temperature(r, r0=10e3, t0_c=25.0, beta=3950.0):
    """Nghịch đảo của ntc_resistance."""
    if r <= 0:
        raise ValueError("R phải dương")
    return 1.0 / (1.0 / (t0_c + K0) + math.log(r / r0) / beta) - K0


def steinhart_hart_fit(points):
    """Giải A, B, C của 1/T = A + B·ln R + C·(ln R)³ từ đúng 3 điểm [(R, T_celsius), ...]."""
    if len(points) != 3:
        raise ValueError("cần đúng 3 điểm")
    rows = []
    for r, t in points:
        x = math.log(r)
        rows.append([1.0, x, x ** 3, 1.0 / (t + K0)])
    for c in range(3):                                    # khử Gauss có chọn trụ
        p = max(range(c, 3), key=lambda i: abs(rows[i][c]))
        rows[c], rows[p] = rows[p], rows[c]
        if abs(rows[c][c]) < 1e-300:
            raise ValueError("các điểm suy biến")
        for i in range(c + 1, 3):
            f = rows[i][c] / rows[c][c]
            rows[i] = [a - f * b for a, b in zip(rows[i], rows[c])]
    coef = [0.0] * 3
    for i in (2, 1, 0):
        coef[i] = (rows[i][3] - sum(rows[i][j] * coef[j] for j in range(i + 1, 3))) / rows[i][i]
    return tuple(coef)


def steinhart_hart_temperature(r, a, b, c):
    x = math.log(r)
    return 1.0 / (a + b * x + c * x ** 3) - K0


def ntc_divider_vout(vcc, r_fixed, r_ntc, ntc_low=True):
    """Chia áp NTC + điện trở cố định. ntc_low=True: NTC nối xuống GND (nhiệt tăng -> Vout giảm)."""
    return vcc * r_ntc / (r_fixed + r_ntc) if ntc_low else vcc * r_fixed / (r_fixed + r_ntc)


def ntc_resistance_from_vout(vcc, r_fixed, vout, ntc_low=True):
    if not 0.0 < vout < vcc:
        raise ValueError("vout phải nằm trong (0, vcc)")
    return r_fixed * vout / (vcc - vout) if ntc_low else r_fixed * (vcc - vout) / vout


# ---------- ADC ----------
def adc_code(v, vref=3.3, bits=12):
    """ADC lý tưởng: floor(v / vref · 2^bits), kẹp vào [0, 2^bits - 1]."""
    return max(0, min((1 << bits) - 1, int(math.floor(v / vref * (1 << bits)))))


def adc_volts(code, vref=3.3, bits=12):
    """Điện áp đại diện cho mã: giữa bậc, (code + 0.5) · LSB, để sai số lượng tử đối xứng ±LSB/2."""
    return (code + 0.5) * vref / (1 << bits)


def adc_lsb(vref=3.3, bits=12):
    return vref / (1 << bits)


def adc_max_source_resistance(sample_cycles, f_adc, c_adc, r_adc, bits=12):
    """R_AIN tối đa của nguồn: T_s / (f_ADC · C_ADC · ln(2^(N+2))) - R_ADC  (công thức trong datasheet STM32).
    T_s tính bằng SỐ CHU KỲ xung ADC (ví dụ 480), không phải giây; f_ADC (Hz), C_ADC (F), R_ADC (Ω)."""
    return sample_cycles / (f_adc * c_adc * math.log(2 ** (bits + 2))) - r_adc


# ---------- Op-amp và dải tín hiệu (lab 04.4) ----------
def opamp_noninverting_gain(rf, rg):
    return 1.0 + rf / rg


def opamp_inverting_gain(rf, rin):
    return -rf / rin


def linear_map(s_min, s_max, t_min, t_max):
    """(gain, offset) để out = gain·in + offset ánh xạ [s_min, s_max] -> [t_min, t_max]."""
    if s_max == s_min:
        raise ValueError("dải vào suy biến")
    gain = (t_max - t_min) / (s_max - s_min)
    return gain, t_min - gain * s_min


def fits_adc(v_min, v_max, vref=3.3, margin=0.0):
    """True nếu cả dải nằm trong [margin, vref - margin] (chừa biên cho op-amp không chạm sát rail)."""
    eps = 1e-12
    return v_min >= margin - eps and v_max <= vref - margin + eps and v_min <= v_max


# ---------- Shunt (lab 04.3) ----------
def shunt_design(i_max, v_shunt_max):
    """Điện trở shunt để V = v_shunt_max ở dòng cực đại, và công suất tỏa tại đó."""
    r = v_shunt_max / i_max
    return {"R": r, "P": i_max ** 2 * r}


def shunt_current_lsb(r_shunt, gain, vref=3.3, bits=12):
    """I_LSB = LSB_ADC / (G · R_shunt)."""
    return adc_lsb(vref, bits) / (gain * r_shunt)


def shunt_current(code, r_shunt, gain, vref=3.3, bits=12, v_offset=0.0):
    """Dòng suy ra từ mã ADC (ngoại suy theo ADC lý tưởng, trừ offset điện áp của mạch)."""
    return (adc_volts(code, vref, bits) - v_offset) / (gain * r_shunt)


# ---------- Bộ lọc (lab 04.2, challenge 1) ----------
def rc_cutoff(r, c):
    return 1.0 / (2.0 * math.pi * r * c)


def rc_for_cutoff(fc, r=None, c=None):
    """Cho fc và một trong r, c: trả giá trị còn lại."""
    if (r is None) == (c is None):
        raise ValueError("đúng một trong r hoặc c")
    return 1.0 / (2.0 * math.pi * fc * (r if r is not None else c))


def lowpass_gain(f, fc, order=1):
    """Độ lợi biên độ (tuyến tính) của n bộ RC bậc 1 ghép (đã đệm) cùng fc."""
    return (1.0 / math.sqrt(1.0 + (f / fc) ** 2)) ** order


def lowpass_gain_db(f, fc, order=1):
    return 20.0 * math.log10(lowpass_gain(f, fc, order))


def lowpass_phase_deg(f, fc):
    return -math.degrees(math.atan(f / fc))


def antialias_fc_max(f_s, attenuation_db, f_alias_edge=None, order=1):
    """fc lớn nhất sao cho tại f_alias_edge (mặc định f_s/2) suy hao ít nhất attenuation_db."""
    edge = f_s / 2.0 if f_alias_edge is None else f_alias_edge
    a = 10.0 ** (attenuation_db / 20.0)                # tỉ số điện áp cần suy hao
    per = a ** (1.0 / order)
    return edge / math.sqrt(per ** 2 - 1.0)


def sallen_key_unity_butterworth(fc, r):
    """Sallen-Key thông thấp, độ lợi 1, R1 = R2 = r, Butterworth (Q = 1/√2): trả (C1 hồi tiếp, C2 xuống mass).
    fc = 1/(2π·r·√(C1·C2)); Q = 0.5·√(C1/C2)  =>  C1 = 2·C2."""
    c2 = 1.0 / (2.0 * math.pi * r * fc * math.sqrt(2.0))
    return 2.0 * c2, c2


def sallen_key_fc_q(r1, r2, c1, c2):
    """(fc, Q) của Sallen-Key độ lợi 1 với C1 (hồi tiếp) và C2 (xuống mass)."""
    fc = 1.0 / (2.0 * math.pi * math.sqrt(r1 * r2 * c1 * c2))
    q = math.sqrt(r1 * r2 * c1 * c2) / (c2 * (r1 + r2))
    return fc, q
