#include "allocation_algorithms.h"

MemoryBlock *allocate_first_fit(MemoryManager *manager, size_t requested_size)
{
    MemoryBlock *current;
    if (manager == NULL || requested_size == 0U) return NULL;
    for (current = manager->head; current != NULL; current = current->next) {
        manager->statistics.inspected_blocks++;
        if (current->status == BLOCK_FREE && current->size >= requested_size)
            return current;
    }
    return NULL;
}

MemoryResult memory_manager_allocate_first_fit(MemoryManager *manager,
                                               const char *process_id,
                                               size_t requested_size)
{
    return memory_manager_allocate_with(manager, allocate_first_fit,
                                        process_id, requested_size);
}
