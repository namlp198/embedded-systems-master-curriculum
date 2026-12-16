# Dùng: openocd đang chạy ở cửa sổ khác, rồi: arm-none-eabi-gdb -x debug.gdb build/blink.elf
target extended-remote :3333
monitor reset halt
break main
continue
info registers pc sp lr
print/x *(uint32_t*)0xE000ED08
print g_half_period_ms
