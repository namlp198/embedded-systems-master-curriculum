"""Tính PSC/ARR/CCR cho timer 16 bit của STM32.  f_out = f_timer / ((PSC + 1) * (ARR + 1)).

Chọn cặp có sai số tần số nhỏ nhất; nếu bằng nhau thì PSC nhỏ nhất (ARR lớn nhất = độ phân giải duty tốt nhất).
LƯU Ý: f_timer là clock đưa vào timer (kernel clock), KHÔNG nhất thiết là SYSCLK. Trên F446 ở 180 MHz,
timer trên APB1 chạy 90 MHz và timer trên APB2 chạy 180 MHz (APB prescaler != 1 thì nhân đôi).
"""
from collections import namedtuple

TimerCfg = namedtuple("TimerCfg", "psc arr freq error")


def timer_cfg(f_timer, f_target, arr_max=65535, psc_max=65535):
    """Trả TimerCfg(psc, arr, freq, error) hoặc None nếu không đạt được. error = |freq - target| / target."""
    if f_timer <= 0 or f_target <= 0 or f_target > f_timer:
        return None
    ticks = f_timer / f_target                   # tổng (PSC+1)*(ARR+1) lý tưởng
    best = None
    for psc in range(psc_max + 1):
        arr = round(ticks / (psc + 1)) - 1
        if arr < 1 or arr > arr_max:             # ARR = 0 thì không còn ý nghĩa PWM
            continue
        freq = f_timer / ((psc + 1) * (arr + 1))
        err = abs(freq - f_target) / f_target
        if best is None or err < best.error - 1e-15:
            best = TimerCfg(psc, arr, freq, err)
            if err == 0:
                break
    return best


def ccr_for_duty(arr, duty):
    """CCR cho PWM mode 1: mức tích cực trong CCR/(ARR+1) chu kỳ. duty trong [0, 1]."""
    if not 0.0 <= duty <= 1.0:
        raise ValueError("duty ngoai [0, 1]")
    return round(duty * (arr + 1))


def main():
    clocks = (16e6, 84e6, 180e6)
    targets = (1e3, 20e3, 50.0)
    print(f"{'f_timer':>10} {'f_target':>9} {'PSC':>6} {'ARR':>6} {'f_thuc (Hz)':>14} {'sai so':>10}")
    for ft in clocks:
        for tg in targets:
            c = timer_cfg(ft, tg)
            if c is None:
                print(f"{ft:10.0f} {tg:9.0f}   khong dat duoc")
            else:
                print(f"{ft:10.0f} {tg:9.0f} {c.psc:6d} {c.arr:6d} {c.freq:14.6f} {c.error:10.2e}")


if __name__ == "__main__":
    main()
