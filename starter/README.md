# Starter

- `cmake/arm-none-eabi.cmake`: toolchain file cho NUCLEO-F446RE (Cortex-M4F). Dùng từ Module 00.
- `host-test/`: project mẫu chạy unit test trên PC bằng Unity (CMake + FetchContent, cần kết nối mạng lần đầu).

```bash
cd starter/host-test
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

Mọi lab có logic thuần (ring buffer, parser, CRC, filter, PID) nên đặt trong thư viện như `bits` ở đây, để test được trên host trước khi chạy trên MCU.
