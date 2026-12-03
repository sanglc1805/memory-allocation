#include "input.h"

#include "memory_block.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

bool input_read_line(const char *prompt, char *buffer, size_t buffer_size)
{
    size_t length;
    if (prompt == NULL || buffer == NULL || buffer_size < 2U) return false;
    fputs(prompt, stdout);
    if (fgets(buffer, (int)buffer_size, stdin) == NULL) return false;
    length = strlen(buffer);
    if (length > 0U && buffer[length - 1U] == '\n') {
        buffer[length - 1U] = '\0';
    } else {
        int character;
        while ((character = getchar()) != '\n' && character != EOF) { }
    }
    return true;
}

bool input_read_size(const char *prompt, size_t *value)
{
    char buffer[64];
    char *end;
    unsigned long long parsed;
    if (value == NULL || !input_read_line(prompt, buffer, sizeof(buffer))) return false;
    errno = 0;
    parsed = strtoull(buffer, &end, 10);
    if (errno != 0 || end == buffer || *end != '\0' || parsed == 0U ||
        parsed > (unsigned long long)SIZE_MAX) return false;
    *value = (size_t)parsed;
    return true;
}

bool input_read_process_id(const char *prompt, char *process_id,
                           size_t buffer_size)
{
    if (!input_read_line(prompt, process_id, buffer_size)) return false;
    return process_id[0] != '\0' && strlen(process_id) <= PROCESS_ID_MAX;
}

bool input_read_menu_choice(int *choice)
{
    size_t value;
    if (!input_read_size("Choose: ", &value) || value > (size_t)INT_MAX) return false;
    *choice = (int)value;
    return true;
}
