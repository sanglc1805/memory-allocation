#ifndef PROCESS_H
#define PROCESS_H

#include <stddef.h>
#include "memory_block.h"

typedef struct Process {
    char process_id[PROCESS_ID_MAX + 1U];
    size_t requested_size;
    size_t allocated_size;
    size_t start_address;
    struct Process *next;
} Process;

Process *process_create(const char *process_id, size_t requested_size,
                        size_t allocated_size, size_t start_address);
void process_destroy_list(Process *head);

#endif
