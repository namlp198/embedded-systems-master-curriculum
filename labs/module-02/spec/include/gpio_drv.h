#ifndef GPIO_DRV_H
#define GPIO_DRV_H

#include <stdbool.h>
#include <stdint.h>

#include "gpio_regs.h"

/* Giá trị trùng mã hóa phần cứng để ghi thẳng vào thanh ghi. */
typedef enum { GPIO_MODE_IN = 0, GPIO_MODE_OUT = 1, GPIO_MODE_AF = 2, GPIO_MODE_ANALOG = 3 } gpio_mode_t;
typedef enum { GPIO_OTYPE_PP = 0, GPIO_OTYPE_OD = 1 } gpio_otype_t;
typedef enum { GPIO_PULL_NONE = 0, GPIO_PULL_UP = 1, GPIO_PULL_DOWN = 2 } gpio_pull_t;
typedef enum { GPIO_SPEED_LOW = 0, GPIO_SPEED_MED = 1, GPIO_SPEED_FAST = 2, GPIO_SPEED_HIGH = 3 } gpio_speed_t;

typedef struct {
    gpio_mode_t mode;
    gpio_otype_t otype;
    gpio_pull_t pull;
    gpio_speed_t speed;
    uint8_t af;                 /* 0..15, chỉ ghi vào AFR khi mode == GPIO_MODE_AF */
} gpio_cfg_t;

/* Cấu hình chân `pin` (0..15). Chỉ được thay đổi các bit của CHÂN ĐÓ trong MODER/OTYPER/OSPEEDR/PUPDR/AFR.
 * Trả 0; trả -1 (và KHÔNG ghi thanh ghi nào) nếu g/cfg NULL, pin > 15, af > 15 hoặc giá trị enum không hợp lệ. */
int gpio_init_pin(gpio_regs_t *g, uint8_t pin, const gpio_cfg_t *cfg);

/* Ghi mức ra chân: chỉ ghi BSRR (nguyên tử), KHÔNG đọc-sửa-ghi ODR. pin > 15 hoặc g NULL: không làm gì. */
void gpio_set(gpio_regs_t *g, uint8_t pin);
void gpio_clear(gpio_regs_t *g, uint8_t pin);

/* Đảo mức dựa trên ODR nhưng vẫn chỉ ghi BSRR. */
void gpio_toggle(gpio_regs_t *g, uint8_t pin);

/* Đọc IDR. pin > 15 hoặc g NULL: false. */
bool gpio_read(const gpio_regs_t *g, uint8_t pin);

#endif
