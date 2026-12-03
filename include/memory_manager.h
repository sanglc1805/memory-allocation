#ifndef MEMORY_MANAGER_H
#define MEMORY_MANAGER_H

#include <stdbool.h>
#include <stddef.h>

#include "memory_block.h"
#include "process.h"
#include "statistics.h"

typedef enum {
    MEMORY_OK = 0,
    MEMORY_INVALID_ARGUMENT,
    MEMORY_INVALID_SIZE,
    MEMORY_DUPLICATE_PROCESS,
    MEMORY_PROCESS_NOT_FOUND,
    MEMORY_NO_SUITABLE_BLOCK,
    MEMORY_ALLOCATION_FAILED,
    MEMORY_INCONSISTENT_STATE
} MemoryResult;

typedef struct {
    size_t total_memory;
    MemoryBlock *head;
    Process *process_head;
    size_t next_search_address;
    bool next_search_initialized;
    Statistics statistics;
} MemoryManager;

MemoryResult memory_manager_init(MemoryManager *manager, size_t total_memory);
void memory_manager_destroy(MemoryManager *manager);
MemoryResult memory_manager_clone(const MemoryManager *source,
                                  MemoryManager *clone);

MemoryBlock *memory_manager_find_process_block(const MemoryManager *manager,
                                               const char *process_id);
Process *memory_manager_find_process(const MemoryManager *manager,
                                     const char *process_id);
MemoryResult memory_manager_validate_allocation_request(const MemoryManager *manager,
                                                        const char *process_id,
                                                        size_t requested_size);

MemoryResult memory_manager_allocate_from_block(MemoryManager *manager,
                                                MemoryBlock *block,
                                                const char *process_id,
                                                size_t requested_size);
MemoryResult memory_manager_deallocate(MemoryManager *manager,
                                       const char *process_id);
MemoryResult memory_manager_reserve_range(MemoryManager *manager,
                                          size_t start_address, size_t size);
size_t memory_manager_coalesce_free_blocks(MemoryManager *manager);

bool memory_manager_validate(const MemoryManager *manager);
size_t memory_manager_used_bytes(const MemoryManager *manager);
size_t memory_manager_free_bytes(const MemoryManager *manager);
size_t memory_manager_reserved_bytes(const MemoryManager *manager);
size_t memory_manager_largest_free_block(const MemoryManager *manager);
size_t memory_manager_free_block_count(const MemoryManager *manager);
size_t memory_manager_used_block_count(const MemoryManager *manager);
size_t memory_manager_reserved_block_count(const MemoryManager *manager);

#endif
