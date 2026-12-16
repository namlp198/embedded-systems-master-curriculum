#ifndef GPIO_REGS_H
#define GPIO_REGS_H

#include <stddef.h>
#include <stdint.h>

/* Bố cục thanh ghi GPIO của STM32F4 (RM0390 mục 8.4). */
typedef struct {
    volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, LCKR;
    volatile uint32_t AFR[2];
} gpio_regs_t;

_Static_assert(offsetof(gpio_regs_t, ODR)  == 0x14u, "ODR phai o 0x14");
_Static_assert(offsetof(gpio_regs_t, BSRR) == 0x18u, "BSRR phai o 0x18");
_Static_assert(offsetof(gpio_regs_t, AFR)  == 0x20u, "AFR phai o 0x20");

#ifdef HOST_TEST
extern gpio_regs_t fake_gpioa;                       /* test định nghĩa biến này */
#define GPIOA (&fake_gpioa)
#else
#define GPIOA ((gpio_regs_t *)0x40020000u)
#endif

#endif
