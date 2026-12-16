#include "gpio_drv.h"

static void set_field(volatile uint32_t *reg, unsigned shift, uint32_t width_mask, uint32_t value)
{
    *reg = (*reg & ~(width_mask << shift)) | ((value & width_mask) << shift);
}

int gpio_init_pin(gpio_regs_t *g, uint8_t pin, const gpio_cfg_t *cfg)
{
    if (g == NULL || cfg == NULL || pin > 15u ||
        (unsigned)cfg->mode > 3u || (unsigned)cfg->otype > 1u ||
        (unsigned)cfg->pull > 2u || (unsigned)cfg->speed > 3u ||
        (cfg->mode == GPIO_MODE_AF && cfg->af > 15u)) {
        return -1;                          /* kiểm tra hết TRƯỚC khi ghi để không bao giờ cấu hình dở */
    }
    const unsigned two = (unsigned)pin * 2u;
    set_field(&g->MODER,   two, 0x3u, (uint32_t)cfg->mode);
    set_field(&g->OTYPER,  pin, 0x1u, (uint32_t)cfg->otype);
    set_field(&g->OSPEEDR, two, 0x3u, (uint32_t)cfg->speed);
    set_field(&g->PUPDR,   two, 0x3u, (uint32_t)cfg->pull);
    if (cfg->mode == GPIO_MODE_AF) {
        set_field(&g->AFR[pin >> 3], ((unsigned)pin & 7u) * 4u, 0xFu, cfg->af);
    }
    return 0;
}

void gpio_set(gpio_regs_t *g, uint8_t pin)
{
    if (g == NULL || pin > 15u) { return; }
    g->BSRR = 1u << pin;
}

void gpio_clear(gpio_regs_t *g, uint8_t pin)
{
    if (g == NULL || pin > 15u) { return; }
    g->BSRR = 1u << (pin + 16u);
}

void gpio_toggle(gpio_regs_t *g, uint8_t pin)
{
    if (g == NULL || pin > 15u) { return; }
    const uint32_t m = 1u << pin;
    const uint32_t odr = g->ODR;
    g->BSRR = ((odr & m) << 16) | (~odr & m);   /* đang 1 -> bit reset; đang 0 -> bit set */
}

bool gpio_read(const gpio_regs_t *g, uint8_t pin)
{
    if (g == NULL || pin > 15u) { return false; }
    return ((g->IDR >> pin) & 1u) != 0u;
}
