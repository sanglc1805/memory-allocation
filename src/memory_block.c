#include "memory_block.h"

#include <stdlib.h>
#include <string.h>

MemoryBlock *memory_block_create(size_t start_address, size_t size,
                                 BlockStatus status, const char *process_id)
{
    MemoryBlock *block = malloc(sizeof(*block));
    if (block == NULL) {
        return NULL;
    }

    block->start_address = start_address;
    block->size = size;
    block->status = status;
    block->process_id[0] = '\0';
    if (process_id != NULL) {
        strncpy(block->process_id, process_id, PROCESS_ID_MAX);
        block->process_id[PROCESS_ID_MAX] = '\0';
    }
    block->next = NULL;
    return block;
}

void memory_block_destroy_list(MemoryBlock *head)
{
    while (head != NULL) {
        MemoryBlock *next = head->next;
        free(head);
        head = next;
    }
}
