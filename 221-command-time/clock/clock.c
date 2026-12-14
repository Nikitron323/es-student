#include "clock.h"
#include "log.h"

#include <inttypes.h>
#include <stdio.h>

#include "hardware/clocks.h"
#include "pico/stdlib.h"

#define CLK_SYS_LOW_KHZ 62500

static void clock_row(const char *name, clock_handle_t clock, uint source)
{
    const uint32_t configured = clock_get_hz(clock) / 1000u;
    const uint32_t measured = frequency_count_khz(source);
    printf("%-8s %9" PRIu32 " %12" PRIu32 "\n", name, configured, measured);
}

void clk_info(void)
{
    puts("signal     set_khz measured_khz");
    clock_row("clk_ref", clk_ref, CLOCKS_FC0_SRC_VALUE_CLK_REF);
    clock_row("clk_sys", clk_sys, CLOCKS_FC0_SRC_VALUE_CLK_SYS);
    clock_row("clk_peri", clk_peri, CLOCKS_FC0_SRC_VALUE_CLK_PERI);
    clock_row("clk_usb", clk_usb, CLOCKS_FC0_SRC_VALUE_CLK_USB);
    clock_row("clk_adc", clk_adc, CLOCKS_FC0_SRC_VALUE_CLK_ADC);
    printf("%-8s %9s %12" PRIu32 "\n", "rosc", "-",
           frequency_count_khz(CLOCKS_FC0_SRC_VALUE_ROSC_CLKSRC));
}

void uptime(void)
{
    printf("uptime: %llu ms\n", (unsigned long long)(time_us_64() / 1000u));
}

// set_sys_clock_pll() defaults clk_peri to the 48 MHz USB PLL.
// PICO_CLOCK_ADJUST_PERI_CLOCK_WITH_SYS_CLOCK makes it follow clk_sys instead.
static void clk_sys_set(uint32_t khz)
{
    if (set_sys_clock_khz(khz, false))
    {
        printf("clk_sys: %" PRIu32 " kHz\n", khz);
    }
    else
    {
        LOG_ERR("cannot set clk_sys to %" PRIu32 " kHz\n", khz);
    }
}

void clk_sys_low(void)
{
    clk_sys_set(CLK_SYS_LOW_KHZ);
}

void clk_sys_default(void)
{
    clk_sys_set(SYS_CLK_KHZ);
}
