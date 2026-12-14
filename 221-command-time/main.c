#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "clock.h"
#include "command.h"
#include "device.h"
#include "led.h"
#include "log.h"
#include "memory.h"
#include "profiling.h"

#define BLINK_INTERVAL_US 500000
// At roughly 500 cycles per term and 125 MHz, a million terms take about 4 s.
#define CALC_PI_TERMS 1000000

static double calc_pi(void)
{
    double sum = 0.0;

    for (unsigned term = 0; term < CALC_PI_TERMS; term += 2)
    {
        sum += 1.0 / (2u * term + 1u) - 1.0 / (2u * term + 3u);
    }

    return 4.0 * sum;
}

static void cmd_calc_pi(void)
{
    const uint64_t started = time_us_64();

    volatile double pi = calc_pi();

    const uint64_t elapsed = time_us_64() - started;

    printf("pi: %.8f\ntime: %llu ms\n",
           pi, (unsigned long long)(elapsed / 1000u));
}

static void main_time_exec(void)
{
    printf("iteration avg %.2f us, max %u us\n",
           profiling_avg_us(), (unsigned)profiling_max_us());
}

static void main_time_reset(void)
{
    puts("max reset");
    profiling_reset_max();
}

static void ping(void)
{
    puts("pong");
}

const struct command_t commands[] = {
    {"info", device_info},
    {"version", log_version},
    {"ping", ping},
    {"clk_info", clk_info},
    {"uptime", uptime},
    {"calc_pi", cmd_calc_pi},
    {"main_time_exec", main_time_exec},
    {"main_time_reset", main_time_reset},
    {"clk_sys_low", clk_sys_low},
    {"clk_sys_default", clk_sys_default},
    {"mem_info", mem_info},
    {"fw_info", fw_info},
    {"dev_info", dev_info},
    {"boot_info", boot_info},
};

const uint command_count = sizeof commands / sizeof commands[0];

static void handle_command(const char *command)
{
    for (size_t index = 0; index < command_count; index++)
    {
        if (strcmp(command, commands[index].name) == 0)
        {
            command_handler_t handler = commands[index].handler;
            if (handler != NULL)
            {
                handler();
            }
            return;
        }
    }
    LOG_ERR("unknown command: %s\n", command);
}

static void poll_command(void)
{
    static char line[64];
    static size_t length;
    static bool overflow;

    int input = getchar_timeout_us(0);
    while (input != PICO_ERROR_TIMEOUT)
    {
        if (input == '\r' || input == '\n')
        {
            if (length != 0 || overflow)
            {
                puts("");
                if (overflow)
                {
                    LOG_ERR("command too long\n");
                }
                else
                {
                    line[length] = '\0';
                    handle_command(line);
                }
                length = 0;
                overflow = false;
            }
        }
        else if (input >= ' ' && input <= '~')
        {
            putchar(input);
            if (length < sizeof line - 1)
            {
                line[length++] = (char)input;
            }
            else
            {
                overflow = true;
            }
        }
        input = getchar_timeout_us(0);
    }
}

int main(void)
{
    led_init();
    stdio_init_all();
    uint64_t next_blink = time_us_64() + BLINK_INTERVAL_US;
    profiling_init();

    while (true)
    {
        profiling_iteration();
        const uint64_t now = time_us_64();
        if (now >= next_blink)
        {
            led_toggle();
            next_blink = now + BLINK_INTERVAL_US;
        }
        poll_command();
    }
}
