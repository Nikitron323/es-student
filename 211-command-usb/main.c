#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "command.h"
#include "device.h"
#include "led.h"
#include "log.h"
#include "memory.h"

static const uint BUTTON_PIN = 24;
static const uint DEBOUNCE_MS = 20;

static void enable_led(void)
{
    led_set(true);
    LOG_INF("led on\n");
}

static void disable_led(void)
{
    led_set(false);
    LOG_INF("led off\n");
}

static void ping(void)
{
    puts("pong");
}

const struct command_t commands[] = {
    {"enable", enable_led},
    {"disable", disable_led},
    {"info", device_info},
    {"version", log_version},
    {"ping", ping},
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
    static size_t line_length;
    static bool overflow;

    int input = getchar_timeout_us(0);
    while (input != PICO_ERROR_TIMEOUT)
    {
        if (input == '\r' || input == '\n')
        {
            if (line_length != 0 || overflow)
            {
                puts("");
                if (overflow)
                {
                    LOG_ERR("command too long\n");
                }
                else
                {
                    line[line_length] = '\0';
                    handle_command(line);
                }
                line_length = 0;
                overflow = false;
            }
        }
        else if (input >= ' ' && input <= '~')
        {
            putchar(input);
            if (line_length < sizeof line - 1)
            {
                line[line_length++] = (char)input;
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
    gpio_init(BUTTON_PIN);
    gpio_set_dir(BUTTON_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_PIN);
    stdio_init_all();

    bool pressed = false;
    while (true)
    {
        bool sampled = !gpio_get(BUTTON_PIN);
        if (sampled != pressed)
        {
            sleep_ms(DEBOUNCE_MS);
            if (sampled == !gpio_get(BUTTON_PIN))
            {
                pressed = sampled;
                if (pressed)
                {
                    led_toggle();
                }
            }
        }
        poll_command();
    }
}
