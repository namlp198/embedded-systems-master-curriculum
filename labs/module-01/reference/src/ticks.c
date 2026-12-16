#include "ticks.h"

uint32_t tick_elapsed(uint32_t now, uint32_t start)
{
    return now - start;                     /* số học modulo 2^32 của uint32_t chính là điều ta cần */
}

bool tick_reached(uint32_t now, uint32_t deadline)
{
    /* Hiệu modulo 2^32 coi như số có dấu: >= 0 nghĩa là deadline nằm trong 2^31 tick phía sau.
     * Phép ép sang int32_t của giá trị > INT32_MAX do compiler định nghĩa (GCC/Clang: bù hai). */
    return (int32_t)(now - deadline) >= 0;
}
