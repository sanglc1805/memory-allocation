#ifndef MEMORY_BLOCK_H
#define MEMORY_BLOCK_H

#include <stddef.h>

#define PROCESS_ID_MAX 31U

typedef enum {
    BLOCK_FREE = 0,
    BLOCK_USED = 1,
    BLOCK_RESERVED = 2
} BlockStatus;

typedef struct MemoryBlock {
    size_t start_address;
    size_t size;
    BlockStatus status;
    char process_id[PROCESS_ID_MAX + 1U];
    struct MemoryBlock *next;
} MemoryBlock;

MemoryBlock *memory_block_create(size_t start_address, size_t size,
                                 BlockStatus status, const char *process_id);
void memory_block_destroy_list(MemoryBlock *head);

#endif
