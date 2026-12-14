#include "device.h"

#include <inttypes.h>
#include <stdio.h>
#include <stddef.h>

#include "hardware/regs/addressmap.h"
#include "hardware/regs/sysinfo.h"
#include "pico/unique_id.h"
#include "pico/version.h"

void device_info(void)
{
    puts("struct address size offset value");
    char serial[PICO_UNIQUE_BOARD_ID_SIZE_BYTES * 2 + 1];
    pico_get_unique_board_id_string(serial, sizeof(serial));

    const volatile uint32_t *chip_id =
        (const volatile uint32_t *)(SYSINFO_BASE + SYSINFO_CHIP_ID_OFFSET);
    const uint32_t id = *chip_id;
    const uint32_t manufacturer =
        (id & SYSINFO_CHIP_ID_MANUFACTURER_BITS) >> SYSINFO_CHIP_ID_MANUFACTURER_LSB;
    const uint32_t part =
        (id & SYSINFO_CHIP_ID_PART_BITS) >> SYSINFO_CHIP_ID_PART_LSB;
    const uint32_t revision =
        (id & SYSINFO_CHIP_ID_REVISION_BITS) >> SYSINFO_CHIP_ID_REVISION_LSB;

    printf("project: %s\n", DEVICE_PROJECT);
    printf("repo: %s\n", DEVICE_REPO);
    printf("board: %s\n", DEVICE_BOARD);
    printf("serial: %s\n", serial);
    printf("chip: manufacturer 0x%03" PRIx32 ", part 0x%04" PRIx32 ", revision %" PRIu32 "\n",
           manufacturer, part, revision);
    printf("pico-sdk: %s\n", PICO_SDK_VERSION_STRING);
}

struct info_t device_card = {
    .version = 0x00010000,
    .revision = 1,
    .name = DEVICE_NAME,
};

void dev_info(void)
{
    printf("struct address size offset value\n");
    printf("device_card 0x%08" PRIxPTR " %zu\n",
           (uintptr_t)&device_card, sizeof(device_card));
    printf("- %-13s 0x%08" PRIxPTR " %5zu %6zu 0x%08" PRIx32 "\n",
           "version", (uintptr_t)&device_card.version, sizeof(device_card.version),
           offsetof(struct info_t, version), device_card.version);
    printf("- %-13s 0x%08" PRIxPTR " %5zu %6zu %u\n",
           "revision", (uintptr_t)&device_card.revision, sizeof(device_card.revision),
           offsetof(struct info_t, revision), (unsigned)device_card.revision);
    printf("- %-13s 0x%08" PRIxPTR " %5zu %6zu %s\n",
           "name", (uintptr_t)&device_card.name, sizeof(device_card.name),
           offsetof(struct info_t, name), device_card.name);
    const size_t fields = sizeof(device_card.version) + sizeof(device_card.revision) + sizeof(device_card.name);
    printf("fields %zu, sizeof %zu, padding %zu\n",
           fields, sizeof(device_card), sizeof(device_card) - fields);
}
