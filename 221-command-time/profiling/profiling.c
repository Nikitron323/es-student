#include "profiling.h"

#include "pico/time.h"

// At about 2 us per iteration, N = 2^19 iterations cover roughly 1 second.
#define AVG_SHIFT 19
#define FRACTION_SHIFT 8

static uint32_t previous_us;
static uint32_t max_us;
static uint64_t average_accumulator;

void profiling_init(void)
{
    previous_us = time_us_32();
    max_us = 0;
    average_accumulator = 0;
}

void profiling_iteration(void)
{
    const uint32_t now = time_us_32();
    const uint32_t elapsed = now - previous_us;
    previous_us = now;
    if (elapsed > max_us)
    {
        max_us = elapsed;
    }
    average_accumulator -= average_accumulator >> AVG_SHIFT;
    average_accumulator += (uint64_t)elapsed << FRACTION_SHIFT;
}

float profiling_avg_us(void)
{
    return (float)(average_accumulator >> AVG_SHIFT) / (1u << FRACTION_SHIFT);
}

uint32_t profiling_max_us(void)
{
    return max_us;
}

void profiling_reset_max(void)
{
    max_us = 0;
}
