#include "allocation_algorithms.h"

MemoryBlock *allocate_worst_fit(MemoryManager *manager, size_t requested_size)
{
    MemoryBlock *current;
    MemoryBlock *worst = NULL;
    if (manager == NULL || requested_size == 0U) return NULL;
    for (current = manager->head; current != NULL; current = current->next) {
        manager->statistics.inspected_blocks++;
        if (current->status == BLOCK_FREE && current->size >= requested_size &&
            (worst == NULL || current->size > worst->size)) {
            worst = current;
        }
    }
    return worst;
}

MemoryResult memory_manager_allocate_worst_fit(MemoryManager *manager,
                                               const char *process_id,
                                               size_t requested_size)
{
    MemoryBlock *block;
    MemoryResult validation;
    if (manager == NULL) return MEMORY_INVALID_ARGUMENT;
    manager->statistics.allocation_requests++;
    validation = memory_manager_validate_allocation_request(manager, process_id,
                                                            requested_size);
    if (validation != MEMORY_OK) {
        manager->statistics.failed_allocations++;
        return validation;
    }
    block = allocate_worst_fit(manager, requested_size);
    if (block == NULL) {
        manager->statistics.failed_allocations++;
        return MEMORY_NO_SUITABLE_BLOCK;
    }
    return memory_manager_allocate_from_block(manager, block, process_id,
                                              requested_size);
}
