#include "memory.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

#include "hardware/regs/addressmap.h"
#include "hardware/regs/sio.h"
#include "pico/stdlib.h"
#include "command.h"
#include "device.h"
#include "led.h"

extern char __flash_binary_start;
extern char __flash_binary_end;
extern char __boot2_start__;
extern char __boot2_end__;
extern char __etext;
extern char __data_start__;
extern char __data_end__;
extern char __bss_start__;
extern char __bss_end__;
extern char __HeapLimit;
extern char __StackBottom;
extern char __StackTop;
extern int main(void);

uint32_t data_variable = 100;
uint32_t bss_variable;

static uintptr_t region(const char *name, uintptr_t start, uintptr_t end)
{
    const uintptr_t size = end - start;
    printf("%-10s 0x%08" PRIxPTR " 0x%08" PRIxPTR " %8" PRIuPTR "\n",
           name, start, end, size);
    return size;
}

void mem_info(void)
{
    const uintptr_t flash_start = XIP_BASE;
    const uintptr_t flash_end = flash_start + PICO_FLASH_SIZE_BYTES;
    const uintptr_t image_end = (uintptr_t)&__flash_binary_end;
    const uintptr_t data_size = (uintptr_t)&__data_end__ - (uintptr_t)&__data_start__;
    puts("region          start        end     size");

    region("flash", flash_start, flash_end);
    region("sram", SRAM_BASE, (uintptr_t)&__StackTop);
    region("rom", ROM_BASE, ROM_BASE + 16u * 1024u);
    const uintptr_t image = region("image", (uintptr_t)&__flash_binary_start, image_end);
    const uintptr_t free_flash = region("free", image_end, flash_end);
    const uintptr_t boot = region("boot2", (uintptr_t)&__boot2_start__, (uintptr_t)&__boot2_end__);
    const uintptr_t text = region("text", (uintptr_t)&__boot2_end__, (uintptr_t)&__etext);
    region("data flash", (uintptr_t)&__etext, (uintptr_t)&__etext + data_size);
    region("data ram", (uintptr_t)&__data_start__, (uintptr_t)&__data_end__);
    const uintptr_t bss = region("bss", (uintptr_t)&__bss_start__, (uintptr_t)&__bss_end__);
    const uintptr_t heap = region("heap", (uintptr_t)&__bss_end__, (uintptr_t)&__HeapLimit);
    const uintptr_t stack = region("stack", (uintptr_t)&__StackBottom, (uintptr_t)&__StackTop);

    puts("total");
    printf("  flash image %8" PRIuPTR " = boot2 %" PRIuPTR " + text %" PRIuPTR " + data %" PRIuPTR "\n",
           image, boot, text, data_size);
    printf("  flash free  %8" PRIuPTR " of %u\n", free_flash, (unsigned)PICO_FLASH_SIZE_BYTES);
    printf("  ram used    %8" PRIuPTR " = data %" PRIuPTR " + bss %" PRIuPTR "\n",
           data_size + bss, data_size, bss);
    printf("  ram free    %8" PRIuPTR " for heap and %" PRIuPTR " for stack\n", heap, stack);
}

static void print_instruction(const char *name,
                              uintptr_t address,
                              uintptr_t code_address)
{
    const volatile uint16_t *instruction =
        (const volatile uint16_t *)code_address;

    printf("%-15s 0x%08" PRIxPTR "  0x%04x\n",
           name, address, (unsigned)*instruction);
}

static void print_value(const char *name, const uint32_t *value)
{
    printf("%-15s 0x%08" PRIxPTR "  %" PRIu32 "\n", name, (uintptr_t)value, *value);
}

void fw_info(void)
{
    const uintptr_t main_addr = (uintptr_t)main;
    const uintptr_t fw_addr = (uintptr_t)fw_info;

    print_instruction("main", main_addr, main_addr & ~1u);
    print_instruction("fw_info", fw_addr, fw_addr & ~1u);
    printf("commands        0x%08" PRIxPTR "\n", (uintptr_t)commands);
    for (uint i = 0; i < command_count; i++)
    {
        printf("- %-13s 0x%08" PRIxPTR "\n", commands[i].name, (uintptr_t)commands[i].handler);
    }
    const char *project = DEVICE_PROJECT;
    const char *board = DEVICE_BOARD;
    printf("DEVICE_PROJECT  0x%08" PRIxPTR "  %s\n", (uintptr_t)project, project);
    printf("DEVICE_BOARD    0x%08" PRIxPTR "  %s\n", (uintptr_t)board, board);

    data_variable++;
    bss_variable++;
    print_value("data_variable", &data_variable);
    print_value("bss_variable", &bss_variable);
    uint32_t stack_variable = 1946;
    print_value("stack_variable", &stack_variable);
    uint32_t *heap_variable = malloc(sizeof *heap_variable);
    if (heap_variable != NULL)
    {
        *heap_variable = 1951;
        print_value("heap_variable", heap_variable);
        free(heap_variable);
    }
    else
    {
        puts("heap_variable: out of memory");
    }
}

void boot_info(void)
{
    const uint32_t *vectors = (const uint32_t *)&__boot2_end__;
    const volatile uint32_t *gpio_in = (const volatile uint32_t *)(SIO_BASE + SIO_GPIO_IN_OFFSET);
    const uint32_t reset = vectors[1];
    const unsigned pin = led_pin();

    printf("vector table   0x%08" PRIxPTR "\n", (uintptr_t)vectors);
    printf("  stack top    0x%08" PRIx32 "\n", vectors[0]);
    printf("  reset        0x%08" PRIx32 "\n", reset);
    printf("  reset (even) 0x%08" PRIx32 "\n", reset & ~UINT32_C(1));
    printf("gpio in        0x%08" PRIxPTR "\n", (uintptr_t)gpio_in);
    printf("  led bit      %u\n", (unsigned)((*gpio_in >> pin) & 1u));
    printf("  gpio_get     %u\n", (unsigned)gpio_get(pin));
}
