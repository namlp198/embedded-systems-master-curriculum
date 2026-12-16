/* Blink LD2 (PA5) trên NUCLEO-F446RE, chạy HSI 16 MHz mặc định sau reset.
 * Module 00 chỉ dùng file này để học build/nạp/debug; GPIO và clock học ở Module 09. */
#include "stm32f446xx.h"

/* DEMO_NO_VOLATILE: cố tình bỏ volatile cho Engineering Challenge 4. */
#ifdef DEMO_NO_VOLATILE
uint32_t g_ms;
#else
volatile uint32_t g_ms;
#endif

volatile uint32_t g_blink_count;                 /* quan sát bằng GDB (.bss) */
volatile uint32_t g_half_period_ms = 500u;       /* đổi được bằng GDB (.data) */

void SysTick_Handler(void)
{
    g_ms++;
}

static void delay_ms(uint32_t ms)
{
    uint32_t start = g_ms;
    while ((g_ms - start) < ms) {
    }
}

int main(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    (void)RCC->AHB1ENR;                          /* chờ clock ngoại vi có hiệu lực */
    GPIOA->MODER = (GPIOA->MODER & ~GPIO_MODER_MODER5) | GPIO_MODER_MODER5_0;

    (void)SysTick_Config(SystemCoreClock / 1000u);

    for (;;) {
        GPIOA->BSRR = GPIO_BSRR_BS5;
        delay_ms(g_half_period_ms);
        GPIOA->BSRR = GPIO_BSRR_BR5;
        delay_ms(g_half_period_ms);
        g_blink_count++;
    }
}
