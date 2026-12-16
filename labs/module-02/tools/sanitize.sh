#!/bin/sh
# Biên dịch từng ví dụ UB bằng gcc -fsanitize=address,undefined và in kết quả. Cần gcc Linux (WSL/Ubuntu); MinGW không có ubsan.
# Dùng: sh sanitize.sh <thư-mục-chứa-.c>   (mặc định: ../spec/ub)
dir="${1:-$(dirname "$0")/../spec/ub}"
for f in "$dir"/*.c; do
  echo "=== $(basename "$f")"
  gcc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer "$f" -o /tmp/ub_bin 2>&1 | head -5
  /tmp/ub_bin 2>&1 | grep -E "runtime error|ERROR: AddressSanitizer|SUMMARY" | head -3
done
