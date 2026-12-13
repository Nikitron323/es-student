#include "api/api.h"
#include "api/api-commands.h"

#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <errno.h>
#include <string.h>
#include <stdint.h>

void api_handle(const command_t *command)
{
    if (command->truncated)
    {
        printf("error: command longer than %d characters or %d arguments\n",
               STDIO_TEXT_PROTOCOL_QUOTED_LINE_SIZE - 1, STDIO_TEXT_PROTOCOL_QUOTED_MAX_ARGS);
        return;
    }

    for (uint32_t i = 0; i < api_commands_count; i++)
    {
        if (strcmp(command->name, api_commands[i].name) == 0)
        {
            if (api_commands[i].callback != NULL)
            {
                api_commands[i].callback(command);
            }

            return;
        }
    }
    printf("error: unknown command '%s', try help\n", command->name);
}
