#ifndef CRC8_H
#define CRC8_H

#include <stddef.h>
#include <stdint.h>

/* CRC-8 đa thức 0x07 (x^8 + x^2 + x + 1), giá trị đầu 0x00, không đảo bit, không XOR cuối.
 * Mẫu kiểm tra: crc8("123456789") = 0xF4. Hai hàm phải cho kết quả giống hệt nhau. */
uint8_t crc8_bitwise(const uint8_t *data, size_t len);
uint8_t crc8_table(const uint8_t *data, size_t len);

#endif
