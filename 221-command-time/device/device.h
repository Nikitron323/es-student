#pragma once

#include <stdint.h>

#define DEVICE_NAME "es-led-module"
#define FIRMWARE_VERSION "1.0.0"
#define DEVICE_PROJECT "221-command-time"
#define DEVICE_REPO "https://github.com/Nikitron323/es-student"

#ifndef DEVICE_BOARD
#define DEVICE_BOARD "unknown"
#endif

void device_info(void);

struct info_t
{
    uint32_t version;
    uint8_t revision;
    char name[13];
};

extern struct info_t device_card;
void dev_info(void);
