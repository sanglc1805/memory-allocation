#include "process.h"

#include <stdlib.h>
#include <string.h>

Process *process_create(const char *process_id, size_t requested_size,
                        size_t allocated_size, size_t start_address)
{
    Process *process = malloc(sizeof(*process));
    if (process == NULL) {
        return NULL;
    }

    strncpy(process->process_id, process_id, PROCESS_ID_MAX);
    process->process_id[PROCESS_ID_MAX] = '\0';
    process->requested_size = requested_size;
    process->allocated_size = allocated_size;
    process->start_address = start_address;
    process->next = NULL;
    return process;
}

void process_destroy_list(Process *head)
{
    while (head != NULL) {
        Process *next = head->next;
        free(head);
        head = next;
    }
}
